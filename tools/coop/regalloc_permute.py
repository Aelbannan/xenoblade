#!/usr/bin/env python3
"""Regalloc permuter: compute-driven search for faithful source rewrites that
turn register-allocation-only near-misses into byte matches.

Pipeline per function
---------------------
1. **Target**: ``docs/evidence/regalloc/explain.json`` (coloring_model replay of
   the real Wii/1.1 allocator) names the webs whose birth order is inverted
   (``required_reversals``) and the source objects/lines behind them.  Those
   names/lines are the *locus*: mutations touching them are tried first.
2. **Mutate**: a small C/C++ statement/expression parser (no regexes over raw
   text) enumerates rewrites a human could have written and that preserve
   semantics:
     - ``move``      move a statement across independent neighbours (decl/
                     first-init reorder, init sinking/hoisting);
     - ``commute``   swap side-effect-free operands of ``+ * & | ^ == !=``;
     - ``flip``      ``a < b`` -> ``b > a`` (and ``<=``/``>=``);
     - ``compound``  ``x = x op e`` <-> ``x op= e``;
     - ``declorder`` reorder declarators in ``T a, b;``;
     - ``sink``      ``T x; ... x = e;`` -> ``T x = e;`` at the first assignment.
   Edits are text splices on the original TU, so they compose.
3. **Prune**: candidates are compiled lock-free *outside the tree* with the
   unit's exact MWCC command (``tools/coop/probe.py`` machinery), in parallel,
   and scored by hexdiff ``--decomp-obj``.  Candidates that compile to the
   same function bytes as the baseline (no effect) or add structural diffs
   are pruned; distinct outputs are deduplicated.  Single edits seed a beam
   search over edit *combinations* (depth <= ``--depth``).
4. **Verify**: an exact match is re-checked in the real tree with
   ``hexdiff --all`` under the repo build lock (TU restored byte-for-byte in
   ``finally``), rejected if any other function in the unit loses its mark,
   and rejected if any faithful/ban counter rises.  Winners are written as
   unified diffs to ``/tmp/xb/plans/RA-<short>.patch``.

Safety: the tool refuses a TU with unledgered changes (in-flight agent edits)
or in ``--exclude-unit``; before each in-tree verification it re-checks that
the TU still has the bytes it read and skips it otherwise.

Usage::

    .venv/bin/python3 tools/coop/regalloc_permute.py census [--jobs 8]
    .venv/bin/python3 tools/coop/regalloc_permute.py run --unit U --symbol S
    .venv/bin/python3 tools/coop/regalloc_permute.py run --census FILE --patterns p1,p2 [--limit N]
    .venv/bin/python3 tools/coop/regalloc_permute.py report   # -> docs/evidence/regalloc/permute_results.md
"""
from __future__ import annotations

import argparse
import difflib
import fcntl
import hashlib
import itertools
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Iterable, Sequence

REPO = Path(__file__).resolve().parents[2]
if str(REPO) not in sys.path:
    sys.path.insert(0, str(REPO))

from tools.coop import probe as _probe  # noqa: E402
from tools.coop.regalloc_plan import find_function_span  # noqa: E402

PY = str(REPO / ".venv" / "bin" / "python3")
HEXDIFF = str(REPO / "tools" / "coop" / "hexdiff.py")
EXPLAIN = REPO / "docs" / "evidence" / "regalloc" / "explain.json"
WORK = Path("/tmp/xb/regalloc_permute")
PLANS = Path("/tmp/xb/plans")
RESULTS_JSONL = REPO / "docs" / "evidence" / "regalloc" / "permute_results.jsonl"
RESULTS_MD = REPO / "docs" / "evidence" / "regalloc" / "permute_results.md"

# Units other agents own (coordinator scope update 2026-12-05).
DEFAULT_EXCLUDE = (
    "kyoshin/cf/CBattleManager", "kyoshin/CItemBoxInfo", "kyoshin/CItemBoxGrid",
    "kyoshin/CFloorMap", "kyoshin/cf/CfObjectManager", "kyoshin/CCol6System",
    "kyoshin/cf/CfGameManager",
)

PILOT_PATTERNS = (
    "volatile_named_locals_order", "fpr_volatile_eval_order",
    "volatile_eval_order_temp_vs_temp", "saved_named_locals_birth_order",
    "fpr_saved_birth_order",
)


# --------------------------------------------------------------------------- units / files

_UNITS: dict[str, dict] | None = None


def units() -> dict[str, dict]:
    global _UNITS
    if _UNITS is None:
        _UNITS = {u["name"]: u for u in json.loads((REPO / "objdiff.json").read_text())["units"]}
    return _UNITS


def unit_entry(name: str) -> dict:
    u = units()
    if name in u:
        return u[name]
    if f"main/{name}" in u:
        return u[f"main/{name}"]
    return _probe._resolve_unit(name)


def source_path(unit: dict) -> Path:
    sp = (unit.get("metadata") or {}).get("source_path")
    if not sp:
        raise LookupError(f"{unit['name']}: no source_path in objdiff.json")
    return REPO / sp


def is_excluded(unit_name: str, exclude: Sequence[str]) -> bool:
    n = unit_name.removeprefix("main/")
    return any(n == e.removeprefix("main/") for e in exclude)


def unledgered_set() -> set[str]:
    from tools.coop.land import ledger
    return set(ledger.unledgered())


def sha(data: bytes) -> str:
    return hashlib.sha1(data).hexdigest()


# --------------------------------------------------------------------------- compile + score

_CMD_CACHE: dict[str, list[str]] = {}


def _compile_cmd(unit: dict) -> list[str]:
    bp = unit["base_path"]
    if bp not in _CMD_CACHE:
        _CMD_CACHE[bp] = _probe._compile_command(bp)
    return list(_CMD_CACHE[bp])


@dataclass
class Score:
    ok: bool                    # compiled and symbol present
    match: bool = False
    mismatch: int = 10**6
    structural: int = 10**6
    reg_swap: int = 10**6
    size_ok: bool = False
    fn_hash: str = ""           # hash of decomp instruction words (dedupe)
    error: str = ""

    def key(self) -> tuple:
        return (not self.ok, not self.size_ok, self.structural, self.mismatch)


def _hexdiff_obj(unit_name: str, obj: Path, symbol: str | None) -> dict:
    args = [PY, HEXDIFF, unit_name, "--decomp-obj", str(obj), "--json", "--no-baseline"]
    args += ["--symbol", symbol] if symbol else ["--all"]
    proc = subprocess.run(args, cwd=REPO, capture_output=True, text=True, check=False)
    try:
        return json.loads(proc.stdout)
    except json.JSONDecodeError:
        return {"error": (proc.stderr or proc.stdout)[-800:]}


def probe_compile(unit: dict, text: bytes | None, workdir: Path) -> tuple[Path | None, str]:
    """Compile *text* (or the working-tree source when None) outside the tree."""
    workdir.mkdir(parents=True, exist_ok=True)
    src = None
    if text is not None:
        src = workdir / source_path(unit).name
        src.write_bytes(text)
    cmd, orig_src = _probe._rewrite(_compile_cmd(unit), src, workdir, [])
    proc = subprocess.run(cmd, cwd=REPO, capture_output=True, text=True, check=False)
    obj = workdir / (Path(orig_src).stem + ".o")
    if proc.returncode != 0 or not obj.is_file():
        return None, (proc.stdout + proc.stderr)[-600:]
    return obj, ""


def score_symbol(unit: dict, text: bytes, symbol: str, workdir: Path) -> Score:
    try:
        obj, err = probe_compile(unit, text, workdir)
        if obj is None:
            return Score(ok=False, error="compile: " + err.strip().splitlines()[-1] if err.strip() else "compile")
        d = _hexdiff_obj(unit["name"], obj, symbol)
        if "error" in d or "instructions" not in d:
            return Score(ok=False, error=str(d.get("error", "no-symbol"))[-200:])
        words = "".join(i.get("decomp_hex") or "-" for i in d["instructions"])
        sc = d.get("size_check") or {}
        size_ok = d.get("retail_size") == d.get("decomp_size")
        return Score(
            ok=True, match=bool(d.get("match")), mismatch=int(d.get("mismatch_count", 0)),
            structural=int(d.get("structural_count", 0)), reg_swap=int(d.get("reg_swap_count", 0)),
            size_ok=size_ok, fn_hash=sha(words.encode()),
            error="" if sc is not None else "",
        )
    finally:
        shutil.rmtree(workdir, ignore_errors=True)


# --------------------------------------------------------------------------- census

def load_explain() -> list[dict]:
    return json.loads(EXPLAIN.read_text())["results"]


def cmd_census(args: argparse.Namespace) -> int:
    """Refresh the current state of every explain.json function (lock-free probe)."""
    res = load_explain()
    if args.classes:
        keep = set(args.classes.split(","))
        res = [r for r in res if r.get("class") in keep]
    by_unit: dict[str, list[dict]] = {}
    for r in res:
        by_unit.setdefault(r["unit"], []).append(r)
    unl = unledgered_set()
    WORK.mkdir(parents=True, exist_ok=True)

    def one(unit_name: str) -> list[dict]:
        rows = []
        try:
            u = unit_entry(unit_name)
            spath = source_path(u)
            rel = str(spath.relative_to(REPO))
        except Exception as exc:  # noqa: BLE001
            return [dict(unit=unit_name, symbol=r["symbol"], status="no_unit", note=str(exc)) for r in by_unit[unit_name]]
        skip = None
        if is_excluded(unit_name, args.exclude):
            skip = "excluded_unit"
        elif rel in unl:
            skip = "unledgered_tu"
        d = {}
        if not skip:
            wd = Path(tempfile.mkdtemp(prefix="census-", dir=WORK))
            try:
                obj, err = probe_compile(u, None, wd)
                d = _hexdiff_obj(unit_name, obj, None) if obj else {"error": err}
            finally:
                shutil.rmtree(wd, ignore_errors=True)
        fns = {f["symbol"]: f for f in d.get("functions", [])}
        for r in by_unit[unit_name]:
            row = dict(unit=unit_name, symbol=r["symbol"], source=rel, cls=r.get("class"),
                       pattern=r.get("pattern"), rule=r.get("rule"), size=r.get("size"),
                       explain_pct=r.get("tsv_pct"))
            if skip:
                row["status"] = skip
            elif "error" in d:
                row["status"] = "compile_failed"
                row["note"] = str(d["error"])[-200:]
            elif r["symbol"] not in fns:
                row["status"] = "symbol_missing"
            else:
                f = fns[r["symbol"]]
                row.update(mismatch=f["mismatch"], structural=f["structural"], reg_swap=f["reg_swap"],
                           objdiff=f.get("objdiff_percent"), mark=f.get("mark"))
                if f.get("match"):
                    row["status"] = "already_match"
                elif f["structural"] or f.get("retail_size") != f.get("decomp_size"):
                    row["status"] = "structural_now"
                else:
                    row["status"] = "regalloc_only"
            rows.append(row)
        return rows

    out: list[dict] = []
    with ThreadPoolExecutor(max_workers=args.jobs) as ex:
        for rows in ex.map(one, sorted(by_unit)):
            out.extend(rows)
    path = Path(args.out)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(out, indent=1))
    from collections import Counter
    c = Counter(r["status"] for r in out)
    print(json.dumps(dict(c), indent=1))
    print(f"census -> {path}")
    return 0



# --------------------------------------------------------------------------- mutations

from tools.coop.lib import cmini  # noqa: E402
from tools.coop.lib.cmini import Node, ParseError, Stmt  # noqa: E402

Edit = tuple[int, int, str]  # (abs_start, abs_end, replacement) on the original TU text


@dataclass
class Mutation:
    kind: str
    desc: str
    edits: list[Edit]
    locus: int = 0          # how many target-web names / lines the edit touches
    line_delta: int = 0

    @property
    def mid(self) -> str:
        return sha(json.dumps([self.kind, self.edits]).encode())[:12]


COMMUTATIVE = frozenset({"+", "*", "&", "|", "^", "==", "!="})
FLIP = {"<": ">", ">": "<", "<=": ">=", ">=": "<="}
COMPOUNDABLE = frozenset({"+", "-", "*", "/", "&", "|", "^", "<<", ">>"})
KIND_PRIORITY = {"move": 0, "declorder": 0, "commute": 1, "flip": 2, "compound": 2, "sink": 3, "inline": 3,
                 "callee": 4}


@dataclass
class Effects:
    reads: set = field(default_factory=set)
    writes: set = field(default_factory=set)
    call: bool = False
    mem_read: bool = False
    mem_write: bool = False
    jump: bool = False       # contains return/break/continue/goto/label/case
    opaque: bool = False     # could not parse: treat as full barrier

    def merge(self, o: "Effects") -> None:
        self.reads |= o.reads
        self.writes |= o.writes
        self.call |= o.call
        self.mem_read |= o.mem_read
        self.mem_write |= o.mem_write
        self.jump |= o.jump
        self.opaque |= o.opaque

    @property
    def pure(self) -> bool:
        return not (self.call or self.writes or self.mem_write or self.opaque)


def _const_like(name: str) -> bool:
    base = name.split("::")[-1]
    return base.isupper() or base in ("NULL", "nullptr", "true", "false", "TRUE", "FALSE")


class FnModel:
    """Parsed target function + effect analysis + mutation generation."""

    def __init__(self, src: str, span: tuple[int, int], locus_names: set[str]):
        self.src = src
        self.a = cmini.analyze_function(src, span[0], span[1])
        self.values = set(self.a.params) | set(self.a.locals)
        self.typenames = self.a.typenames
        self.locus_names = locus_names
        self._ast: dict[tuple[int, int, int], Node | None] = {}

    # -- helpers
    def tok_text(self, lo: int, hi: int) -> str:
        return self.a.text(lo, hi)

    def node_text(self, n: Node) -> str:
        return self.a.text(n.lo, n.hi)

    def ast(self, rng: tuple[int, int, int]) -> Node | None:
        if rng not in self._ast:
            lo, hi, prec = rng
            try:
                self._ast[rng] = cmini.parse_expr(self.a.toks, lo, hi, self.typenames, self.values, prec) if hi > lo else None
            except (ParseError, IndexError, RecursionError):
                self._ast[rng] = None
        return self._ast[rng]

    def expr_effects(self, n: Node, e: Effects) -> None:
        k = n.kind
        if k == "id":
            if n.name in self.values:
                e.reads.add(n.name)
                if n.name in self.a.addr_taken:
                    e.mem_read = True
            elif not _const_like(n.name):
                e.mem_read = True
            return
        if k in ("num", "str", "this", "sizeof", "initlist"):
            return
        if k == "call":
            e.call = True
            callee, *args = n.kids
            if callee.kind == "member":
                self.expr_effects(callee.kids[0], e)
            elif callee.kind != "id":
                self.expr_effects(callee, e)
            for x in args:
                self.expr_effects(x, e)
            return
        if k in ("assign", "post") or (k == "pre" and n.op in ("++", "--")):
            lhs = n.kids[0]
            if lhs.kind == "paren":
                lhs = lhs.kids[0]
            if lhs.kind == "id" and lhs.name in self.values and lhs.name not in self.a.addr_taken:
                e.writes.add(lhs.name)
                if k != "assign" or n.op != "=":
                    e.reads.add(lhs.name)
            else:
                e.mem_write = True
                self.expr_effects(lhs, e)
            for x in n.kids[1:]:
                self.expr_effects(x, e)
            return
        if k in ("member", "index") or (k == "pre" and n.op == "*"):
            # `a.b` on a local struct value is still memory (stack object)
            e.mem_read = True
        for x in n.kids:
            self.expr_effects(x, e)

    def stmt_effects(self, s: Stmt) -> Effects:
        e = Effects()
        if s.kind in ("pp",):
            e.opaque = True
            return e
        if s.kind in ("jump", "label"):
            e.jump = True
        if s.kind == "decl":
            if s.static:
                e.opaque = True
            e.writes |= set(s.decl_names)
        if s.kind in ("for",):
            e.writes |= set(s.decl_names)
        for rng in s.exprs:
            n = self.ast(rng)
            if n is None:
                e.opaque = True
            else:
                self.expr_effects(n, e)
        # `break`/`continue` inside a loop are local to it; anything else propagates
        for kid in s.kids:
            ke = self.stmt_effects(kid)
            e.merge(ke)
        if s.kind in ("for", "while", "do", "switch"):
            pass
        return e

    @staticmethod
    def independent(x: Effects, y: Effects) -> bool:
        if x.opaque or y.opaque:
            return False
        if x.writes & (y.reads | y.writes) or y.writes & x.reads:
            return False
        if x.call and y.call:
            return False
        if x.call and (y.mem_read or y.mem_write):
            return False
        if y.call and (x.mem_read or x.mem_write):
            return False
        if (x.mem_write and (y.mem_read or y.mem_write)) or (y.mem_write and x.mem_read):
            return False
        # crossing control flow: only side-effect/fault-free code may cross a jump
        if x.jump and not (y.pure and not y.mem_read):
            return False
        if y.jump and not (x.pure and not x.mem_read):
            return False
        return True

    def line_span(self, s: Stmt) -> tuple[int, int] | None:
        """Whole-line span of a statement that owns its lines."""
        src = self.src
        a, b = self.a.toks[s.lo].start, self.a.toks[s.hi - 1].end
        ls = src.rfind("\n", 0, a) + 1
        if src[ls:a].strip():
            return None
        le = src.find("\n", b)
        tail = src[b:le]
        ts = tail.strip()
        if ts and not ts.startswith("//"):
            return None
        return ls, le + 1

    def locus_of(self, lo: int, hi: int) -> int:
        if not self.locus_names:
            return 0
        names = {t.text for t in self.a.toks[lo:hi] if t.kind == "id"}
        return len(names & self.locus_names)

    # -- generators
    def blocks(self) -> Iterable[list[Stmt]]:
        def rec(items: list[Stmt]):
            yield items
            for s in items:
                for k in s.kids:
                    if k.kind == "block":
                        yield from rec(k.kids)
                    else:
                        yield from rec([k])
        yield from rec(self.a.body)

    def all_stmts(self) -> Iterable[Stmt]:
        def rec(items):
            for s in items:
                yield s
                yield from rec(s.kids)
        yield from rec(self.a.body)

    def gen_moves(self, max_dist: int = 8) -> list[Mutation]:
        out = []
        for items in self.blocks():
            if any(s.kind == "pp" for s in items):
                continue
            eff = [self.stmt_effects(s) for s in items]
            for i, s in enumerate(items):
                if s.kind not in ("simple", "decl") or (s.kind == "decl" and s.static):
                    continue
                span = self.line_span(s)
                if span is None or eff[i].opaque:
                    continue
                text = self.src[span[0]:span[1]]
                for direction in (-1, 1):
                    j = i
                    for _ in range(max_dist):
                        j += direction
                        if j < 0 or j >= len(items):
                            break
                        o = items[j]
                        if o.kind in ("empty",):
                            continue
                        if not self.independent(eff[i], eff[j]):
                            break
                        ospan = self.line_span(o)
                        if ospan is None:
                            break
                        if direction < 0:
                            edits = [(ospan[0], ospan[0], text), (span[0], span[1], "")]
                            where = "above"
                        else:
                            edits = [(span[0], span[1], ""), (ospan[1], ospan[1], text)]
                            where = "below"
                        desc = (f"move `{self.tok_text(s.lo, s.hi)}` {where} "
                                f"`{self.tok_text(o.lo, min(o.hi, o.lo + 12))}`")
                        loc = self.locus_of(s.lo, s.hi)
                        out.append(Mutation("move", desc, edits, loc))
        return out

    def _exprs(self) -> Iterable[Node]:
        for s in self.all_stmts():
            for rng in s.exprs:
                n = self.ast(rng)
                if n is not None:
                    yield from n.walk()

    def _pure(self, n: Node) -> bool:
        e = Effects()
        self.expr_effects(n, e)
        return e.pure

    def _wrap(self, n: Node, ctx_prec: int, right: bool) -> str:
        t = self.node_text(n)
        p = None
        if n.kind == "bin":
            p = cmini.BIN_PREC[n.op]
        elif n.kind in ("tern", "assign", "comma"):
            p = 0
        if p is not None and (p < ctx_prec or (right and p == ctx_prec)):
            return f"({t})"
        return t

    def gen_commutes(self) -> list[Mutation]:
        out = []
        for n in self._exprs():
            if n.kind != "bin":
                continue
            if n.op not in COMMUTATIVE and n.op not in FLIP:
                continue
            l, r = n.kids
            if l.kind in ("num", "str") and r.kind in ("num", "str"):
                continue
            if self.node_text(l) == self.node_text(r):
                continue
            if not (self._pure(l) and self._pure(r)):
                continue
            prec = cmini.BIN_PREC[n.op]
            toks = self.a.toks
            mid = self.src[toks[l.hi - 1].end:toks[r.lo].start]
            new_op = FLIP.get(n.op, n.op)
            if new_op != n.op:
                mid = mid.replace(n.op, new_op, 1)
            new = self._wrap(r, prec, right=False) + mid + self._wrap(l, prec, right=True)
            kind = "commute" if n.op in COMMUTATIVE else "flip"
            out.append(Mutation(kind, f"{kind} `{self.node_text(n)}` -> `{new}`",
                                [(toks[n.lo].start, toks[n.hi - 1].end, new)], self.locus_of(n.lo, n.hi)))
        return out

    def gen_compound(self) -> list[Mutation]:
        out = []
        toks = self.a.toks
        for n in self._exprs():
            if n.kind != "assign":
                continue
            lhs, rhs = n.kids
            if not self._pure(lhs):
                continue
            a, b = toks[n.lo].start, toks[n.hi - 1].end
            lt = self.node_text(lhs)
            if n.op == "=" and rhs.kind == "bin" and rhs.op in COMPOUNDABLE:
                x, y = rhs.kids
                if self.node_text(x) == lt:
                    new = f"{lt} {rhs.op}= {self.node_text(y)}"
                elif rhs.op in COMMUTATIVE and self.node_text(y) == lt:
                    new = f"{lt} {rhs.op}= {self.node_text(x)}"
                else:
                    continue
                out.append(Mutation("compound", f"`{self.node_text(n)}` -> `{new}`", [(a, b, new)],
                                    self.locus_of(n.lo, n.hi)))
            elif n.op != "=" and n.op[:-1] in COMPOUNDABLE:
                op = n.op[:-1]
                new = f"{lt} = {lt} {op} {self._wrap(rhs, cmini.BIN_PREC[op], right=True)}"
                out.append(Mutation("compound", f"`{self.node_text(n)}` -> `{new}`", [(a, b, new)],
                                    self.locus_of(n.lo, n.hi)))
                if op in COMMUTATIVE:
                    new2 = f"{lt} = {self._wrap(rhs, cmini.BIN_PREC[op], right=False)} {op} {lt}"
                    out.append(Mutation("compound", f"`{self.node_text(n)}` -> `{new2}`", [(a, b, new2)],
                                        self.locus_of(n.lo, n.hi)))
        return out

    def gen_declorder(self) -> list[Mutation]:
        out = []
        toks = self.a.toks
        for s in self.all_stmts():
            if s.kind != "decl" or s.static or len(s.declarators) < 2 or len(s.declarators) > 4:
                continue
            ok = True
            for (_, _, _, init) in s.declarators:
                if init is not None:
                    n = self.ast((init[0], init[1], cmini.PREC_ASSIGN))
                    if n is None or not self._pure(n):
                        ok = False
            names_used_in_inits = set()
            for (_, _, _, init) in s.declarators:
                if init:
                    names_used_in_inits |= {t.text for t in toks[init[0]:init[1]] if t.kind == "id"}
            if not ok or names_used_in_inits & set(s.decl_names):
                continue
            texts = [self.tok_text(lo, hi) for (lo, hi, _, _) in s.declarators]
            a, b = toks[s.declarators[0][0]].start, toks[s.declarators[-1][1] - 1].end
            orig = self.src[a:b]
            for perm in itertools.permutations(range(len(texts))):
                if list(perm) == list(range(len(texts))):
                    continue
                new = ", ".join(texts[k] for k in perm)
                out.append(Mutation("declorder", f"`{orig}` -> `{new}`", [(a, b, new)],
                                    self.locus_of(s.lo, s.hi)))
        return out

    def gen_sink(self) -> list[Mutation]:
        """`T x;` ... `x = e;` -> `T x = e;` (first assignment, same block, x unused before)."""
        out = []
        toks = self.a.toks
        for items in self.blocks():
            for i, s in enumerate(items):
                if s.kind != "decl" or s.static or len(s.declarators) != 1 or s.declarators[0][3] is not None:
                    continue
                dlo, dhi, name, _ = s.declarators[0]
                span = self.line_span(s)
                if span is None or toks[dlo].text in ("*", "&") and False:
                    continue
                if any(t.text == "[" for t in toks[dlo:dhi]):
                    continue
                for j in range(i + 1, len(items)):
                    o = items[j]
                    ids = {t.text for t in toks[o.lo:o.hi] if t.kind == "id"}
                    if o.kind == "simple" and name in ids:
                        n = self.ast(o.exprs[0])
                        if (n is not None and n.kind == "assign" and n.op == "=" and n.kids[0].kind == "id"
                                and n.kids[0].name == name and name not in {t.text for t in toks[n.kids[1].lo:n.kids[1].hi]}):
                            tytext = self.tok_text(s.decl_type[0], s.decl_type[1])
                            ptr = self.tok_text(dlo, dhi)  # e.g. "* p"
                            start = toks[o.lo].start
                            end = toks[n.kids[0].hi - 1].end
                            out.append(Mutation("sink", f"sink `{self.tok_text(s.lo, s.hi)}` into `{self.tok_text(o.lo, o.hi)}`",
                                                [(span[0], span[1], ""), (start, end, f"{tytext} {ptr}")],
                                                self.locus_of(s.lo, s.hi) + 1, line_delta=-1))
                        break
                    if name in ids:
                        break
        return out

    def _item_index(self, items: list[Stmt], tok: int) -> int | None:
        for j, s in enumerate(items):
            if s.lo <= tok < s.hi:
                return j
        return None

    def gen_inline_local(self) -> list[Mutation]:
        """`T x = e; ...; use(x)` (x used once, later in the same block) -> `use(e)`."""
        out = []
        toks = self.a.toks
        for items in self.blocks():
            if any(s.kind == "pp" for s in items):
                continue
            for i, s in enumerate(items):
                if s.kind != "decl" or s.static or len(s.declarators) != 1:
                    continue
                dlo, dhi, name, init = s.declarators[0]
                if init is None or any(t.text in ("&", "[", "(") for t in toks[dlo:dhi] if t.text != name):
                    continue
                if toks[init[0] - 1].text != "=":
                    continue  # ctor-style T x(args)
                if name in self.a.addr_taken:
                    continue
                span = self.line_span(s)
                e = self.ast((init[0], init[1], cmini.PREC_ASSIGN))
                if span is None or e is None or e.kind in ("initlist", "comma"):
                    continue
                uses = [k for k in range(s.hi, len(toks))
                        if toks[k].kind == "id" and toks[k].text == name
                        and toks[k - 1].text not in (".", "->", "::")]
                if len(uses) != 1:
                    continue
                u = uses[0]
                nxt = toks[u + 1].text if u + 1 < len(toks) else ""
                prv = toks[u - 1].text
                if nxt in cmini.ASSIGN_OPS or nxt in ("++", "--") or prv in ("&", "++", "--"):
                    continue
                j = self._item_index(items, u)
                if j is None or j <= i:
                    continue
                ee = Effects()
                self.expr_effects(e, ee)
                if ee.opaque or ee.writes or ee.mem_write:
                    continue
                if any(not self.independent(ee, self.stmt_effects(items[k])) for k in range(i + 1, j)):
                    continue
                tgt = items[j]
                in_header = any(lo <= u < hi for lo, hi, _ in tgt.exprs)
                if tgt.kind in ("for", "while", "do"):
                    # loop-invariant read moved into the loop header only
                    le = self.stmt_effects(tgt)
                    if not in_header or ee.call or le.call or le.mem_write or le.writes & ee.reads:
                        continue
                if tgt.kind in ("if", "switch") and not in_header and (ee.call or ee.mem_read):
                    continue
                te = self.stmt_effects(tgt)
                te.reads.discard(name)
                if ee.call and (te.call or te.mem_write):
                    continue
                etext = self.node_text(e)
                if e.kind not in ("id", "num", "str", "call", "member", "index", "paren", "this"):
                    etext = f"({etext})"
                out.append(Mutation("inline", f"inline `{self.tok_text(s.lo, s.hi)}` into `{self.tok_text(tgt.lo, min(tgt.hi, tgt.lo + 14))}`",
                                    [(span[0], span[1], ""), (toks[u].start, toks[u].end, etext)],
                                    self.locus_of(s.lo, s.hi) + 1, line_delta=-1))
        return out

    def _indent(self, s: Stmt) -> str:
        a = self.a.toks[s.lo].start
        ls = self.src.rfind("\n", 0, a) + 1
        return self.src[ls:a]

    def gen_hoist(self, max_back: int = 6) -> list[Mutation]:
        """Split `T x = e;` into `T x;` (hoisted earlier in the block) + `x = e;`; same for a
        `for (T i = 0; ...)` loop variable.  A pure declaration has no effect, so only scope
        (name not used/shadowed in between) matters."""
        out = []
        toks = self.a.toks
        all_ids = [t.text for t in toks if t.kind == "id"]
        for items in self.blocks():
            if any(s.kind == "pp" for s in items):
                continue
            for i, s in enumerate(items):
                if s.kind not in ("decl", "for") or s.static or len(s.declarators) != 1 or s.decl_type is None:
                    continue
                dlo, dhi, name, init = s.declarators[0]
                if init is None or toks[init[0] - 1].text != "=":
                    continue
                dtoks = toks[dlo:dhi]
                if any(t.text in ("&", "[") for t in dtoks):
                    continue
                name_k = next((k for k in range(dlo, dhi) if toks[k].kind == "id" and toks[k].text == name), None)
                if name_k is None:
                    continue
                ptrs = self.tok_text(dlo, name_k) if name_k > dlo else ""
                tytoks = toks[s.decl_type[0]:s.decl_type[1]]
                if s.kind == "for":
                    tytoks = toks[s.decl_type[0]:s.decl_type[1]]
                ty = " ".join(t.text for t in tytoks)
                if not ty or (tytoks[0].text == "const" and "*" not in ptrs):
                    continue
                if s.kind == "for":
                    inside = sum(1 for t in toks[s.lo:s.hi] if t.kind == "id" and t.text == name)
                    if all_ids.count(name) != inside:
                        continue
                    rep_lo = toks[s.decl_type[0]].start
                else:
                    rep_lo = toks[s.lo].start
                rep = (rep_lo, toks[name_k].end, name)
                decl_line = f"{ty} {ptrs}{name};".replace("* ", "*").replace(" *", "* ", 1) if ptrs else f"{ty} {name};"
                first = max(0, i - max_back)
                stop = i + 1 if s.kind == "for" else i
                for k in range(first, stop):
                    tgt = items[k]
                    if any(t.kind == "id" and t.text == name for t in toks[tgt.lo:tgt.lo] ):
                        pass
                    between = [t for t in toks[tgt.lo:s.lo] if t.kind == "id" and t.text == name]
                    if between:
                        continue
                    span = self.line_span(tgt)
                    if span is None:
                        continue
                    ins = (span[0], span[0], self._indent(tgt) + decl_line + "\n")
                    where = "block start" if k == 0 else f"above `{self.tok_text(tgt.lo, min(tgt.hi, tgt.lo + 8))}`"
                    out.append(Mutation("hoist", f"split `{self.tok_text(s.lo, min(s.hi, s.lo + 12))}`: decl `{decl_line}` at {where}",
                                        [ins, rep], self.locus_of(s.lo, s.hi), line_delta=1))
        return out

    def generate(self) -> list[Mutation]:
        muts = (self.gen_moves() + self.gen_declorder() + self.gen_commutes() + self.gen_compound()
                + self.gen_sink() + self.gen_inline_local() + self.gen_hoist())
        seen, out = set(), []
        for m in muts:
            key = tuple(sorted(m.edits))
            if key in seen:
                continue
            seen.add(key)
            out.append(m)
        out.sort(key=lambda m: (-m.locus, KIND_PRIORITY.get(m.kind, 9)))
        return out


def edits_compatible(edits: Sequence[Edit]) -> bool:
    ev = sorted(edits)
    for (a0, a1, _), (b0, b1, _) in zip(ev, ev[1:]):
        if b0 < a1 or (a0 == a1 == b0 == b1) or (b0 == a0 and (a0 == a1 or b0 == b1)):
            return False
    return True


def apply_edits(text: str, edits: Sequence[Edit]) -> str:
    out = text
    for a, b, rep in sorted(edits, key=lambda e: (e[0], e[1]), reverse=True):
        out = out[:a] + rep + out[b:]
    return out


# --------------------------------------------------------------------------- tree safety

def tu_deps(unit: dict) -> list[str]:
    proc = subprocess.run([str(REPO / "ninja"), "-t", "deps", unit["base_path"]], cwd=REPO,
                          capture_output=True, text=True, check=False)
    out = []
    for line in proc.stdout.splitlines()[1:]:
        p = line.strip()
        if not p:
            continue
        pp = Path(p)
        try:
            out.append(str(pp.relative_to(REPO)) if pp.is_absolute() else p)
        except ValueError:
            out.append(p)
    return out


def tree_guard(unit: dict, exclude: Sequence[str]) -> str | None:
    """Reason to refuse this TU, or None."""
    if is_excluded(unit["name"], exclude):
        return "excluded_unit"
    unl = unledgered_set()
    rel = str(source_path(unit).relative_to(REPO))
    if rel in unl:
        return "unledgered_tu"
    bad = [d for d in tu_deps(unit) if d in unl]
    if bad:
        return "unledgered_dep:" + ",".join(bad[:3])
    return None


def faithful_counts(text: str) -> dict[str, int]:
    from tools.coop import faithful
    from tools.coop.land import bans
    hard, soft = faithful.count_smells(text)
    out = {f"ban:{k}": v for k, v in bans.count(text).items()}
    out.update({f"hard:{k}": v for k, v in hard.items()})
    out.update({f"soft:{k}": v for k, v in soft.items()})
    return out


def faithful_delta(before: str, after: str) -> dict[str, int]:
    a, b = faithful_counts(before), faithful_counts(after)
    return {k: b.get(k, 0) - a.get(k, 0) for k in sorted(set(a) | set(b)) if b.get(k, 0) != a.get(k, 0)}


# --------------------------------------------------------------------------- search

def locus_names(rec: dict | None) -> set[str]:
    names: set[str] = set()
    if not rec:
        return names
    for pc in (rec.get("per_class") or {}).values():
        for t in pc.get("target_details") or []:
            n = t.get("object_name")
            if n and not n.startswith("@"):
                names.add(n)
        for rv in pc.get("required_reversals") or []:
            for side in ("before", "after"):
                n = (rv.get(side) or {}).get("object_name")
                if n and not n.startswith("@"):
                    names.add(n)
    return names


@dataclass
class Trial:
    muts: tuple[int, ...]
    score: Score


class Searcher:
    def __init__(self, unit: dict, symbol: str, text: str, span: tuple[int, int], rec: dict | None,
                 jobs: int, budget: int, depth: int, beam: int, log=print):
        self.unit, self.symbol, self.text = unit, symbol, text
        self.model = FnModel(text, span, locus_names(rec))
        self.muts = self.model.generate()
        self.jobs, self.budget, self.depth, self.beam = jobs, budget, depth, beam
        self.log = log
        self.seen_text: dict[str, Trial] = {}
        self.trials: list[Trial] = []
        self.compiles = 0
        self.root = Path(tempfile.mkdtemp(prefix="rp-", dir=WORK))

    def text_for(self, combo: Sequence[int]) -> str | None:
        edits = [e for k in combo for e in self.muts[k].edits]
        if not edits_compatible(edits):
            return None
        return apply_edits(self.text, edits)

    def evaluate(self, combos: list[tuple[int, ...]]) -> list[Trial]:
        todo: list[tuple[tuple[int, ...], str]] = []
        for c in combos:
            t = self.text_for(c)
            if t is None or t in self.seen_text or any(t == x for _, x in todo):
                continue
            todo.append((c, t))
        room = self.budget - self.compiles
        todo = todo[:max(0, room)]
        self.compiles += len(todo)

        def run(item):
            c, t = item
            wd = self.root / sha(t.encode("latin-1"))[:16]
            return c, t, score_symbol(self.unit, t.encode("latin-1"), self.symbol, wd)

        out = []
        with ThreadPoolExecutor(max_workers=self.jobs) as ex:
            for c, t, s in ex.map(run, todo):
                tr = Trial(c, s)
                self.seen_text[t] = tr
                self.trials.append(tr)
                out.append(tr)
        return out

    def run(self) -> dict:
        t0 = time.time()
        base = score_symbol(self.unit, self.text.encode("latin-1"), self.symbol, self.root / "base")
        self.compiles += 1
        res: dict[str, Any] = dict(n_mutations=len(self.muts), base_mismatch=base.mismatch,
                                   base_structural=base.structural)
        if not base.ok:
            res.update(status="base_compile_failed", note=base.error)
            return res
        if base.match:
            res.update(status="already_match")
            return res
        if not self.muts:
            res.update(status="no_mutations")
            return res

        def good(tr: Trial) -> bool:
            s = tr.score
            return s.ok and s.size_ok and s.structural <= base.structural and s.fn_hash != base.fn_hash

        singles = self.evaluate([(k,) for k in range(len(self.muts))])
        effect: dict[str, Trial] = {}
        for tr in singles:
            if good(tr):
                cur = effect.get(tr.score.fn_hash)
                if cur is None or tr.score.mismatch < cur.score.mismatch:
                    effect[tr.score.fn_hash] = tr
        res["n_neutral"] = sum(1 for tr in singles if tr.score.ok and tr.score.fn_hash == base.fn_hash)
        res["n_effect"] = len(effect)
        res["n_bad"] = sum(1 for tr in singles if not good(tr) and not (tr.score.ok and tr.score.fn_hash == base.fn_hash))
        ranked = sorted(effect.values(), key=lambda tr: (tr.score.key(), len(tr.muts)))
        single_ids = [tr.muts[0] for tr in ranked]
        frontier = ranked[:self.beam]
        for d in range(2, self.depth + 1):
            if any(tr.score.match for tr in self.trials) or self.compiles >= self.budget:
                break
            cands: list[tuple[tuple[int, ...], tuple]] = []
            for parent in frontier:
                for k in single_ids[: self.beam * 2]:
                    if k in parent.muts:
                        continue
                    combo = tuple(sorted(parent.muts + (k,)))
                    cands.append((combo, parent.score.key()))
            # cheapest parents first; dedupe
            uniq, seen = [], set()
            for combo, key in sorted(cands, key=lambda x: x[1]):
                if combo not in seen:
                    seen.add(combo)
                    uniq.append(combo)
            new = self.evaluate(uniq)
            nxt = {}
            for tr in new:
                if good(tr):
                    cur = nxt.get(tr.score.fn_hash)
                    if cur is None or tr.score.mismatch < cur.score.mismatch:
                        nxt[tr.score.fn_hash] = tr
            frontier = sorted(nxt.values(), key=lambda tr: tr.score.key())[: self.beam]
            if not frontier:
                break
        # neutral pairing: if still nothing, try neutral moves paired with the best effects
        matches = [tr for tr in self.trials if tr.score.match]
        if not matches and self.compiles < self.budget and ranked:
            neutral = [tr.muts[0] for tr in singles if tr.score.ok and tr.score.fn_hash == base.fn_hash]
            combos = [tuple(sorted((n, e.muts[0]))) for e in ranked[:4] for n in neutral]
            self.evaluate(combos)
            matches = [tr for tr in self.trials if tr.score.match]
        res["compiles"] = self.compiles
        res["seconds"] = round(time.time() - t0, 1)
        if matches:
            def pref(tr: Trial):
                ks = [self.muts[k] for k in tr.muts]
                return (len(ks), sum(KIND_PRIORITY.get(m.kind, 9) for m in ks),
                        sum(abs(m.line_delta) for m in ks))
            matches.sort(key=pref)
            res["status"] = "match"
            res["matches"] = [list(tr.muts) for tr in matches[:5]]
            best = matches[0]
        else:
            res["status"] = "no_match"
            okt = [tr for tr in self.trials if tr.score.ok and tr.score.size_ok]
            best = min(okt, key=lambda tr: (tr.score.key(), len(tr.muts))) if okt else None
        if best is not None:
            res["best"] = dict(mismatch=best.score.mismatch, structural=best.score.structural,
                               edits=[f"{self.muts[k].kind}: {self.muts[k].desc}" for k in best.muts],
                               combo=list(best.muts))
        shutil.rmtree(self.root, ignore_errors=True)
        return res


# --------------------------------------------------------------------------- in-tree verification

def _lock():
    lock_path = REPO / "build" / "us" / ".hexdiff.lock"
    fd = open(lock_path, "a+")
    fcntl.flock(fd, fcntl.LOCK_EX)
    return fd


def _ninja(obj_rel: str) -> subprocess.CompletedProcess:
    return subprocess.run([str(REPO / "ninja"), obj_rel], cwd=REPO, capture_output=True, text=True,
                          check=False, timeout=900)


def verify_in_tree(unit: dict, symbol: str, orig: bytes, new: bytes, outdir: Path) -> dict:
    """Build *new* in the real tree under the repo build lock, restore, compare the whole unit."""
    spath = source_path(unit)
    obj_rel = unit["base_path"]
    obj = REPO / obj_rel
    outdir.mkdir(parents=True, exist_ok=True)
    base_obj, cand_obj = outdir / "base.o", outdir / "cand.o"
    lock = _lock()
    try:
        if spath.read_bytes() != orig:
            return dict(ok=False, why="tu_changed_since_read")
        r = _ninja(obj_rel)
        if r.returncode != 0:
            return dict(ok=False, why="base_build_failed")
        shutil.copy2(obj, base_obj)
        try:
            spath.write_bytes(new)
            r = _ninja(obj_rel)
            built = r.returncode == 0 and obj.is_file()
            if built:
                shutil.copy2(obj, cand_obj)
        finally:
            spath.write_bytes(orig)
            r2 = _ninja(obj_rel)
        if spath.read_bytes() != orig:
            return dict(ok=False, why="RESTORE_FAILED")
        if r2.returncode != 0 or obj.read_bytes() != base_obj.read_bytes():
            return dict(ok=False, why="restore_rebuild_differs")
        if not built:
            return dict(ok=False, why="cand_build_failed")
    finally:
        fcntl.flock(lock, fcntl.LOCK_UN)
        lock.close()
    b = _hexdiff_obj(unit["name"], base_obj, None)
    c = _hexdiff_obj(unit["name"], cand_obj, None)
    if "functions" not in b or "functions" not in c:
        return dict(ok=False, why="hexdiff_failed")
    bm = {f["symbol"]: f for f in b["functions"]}
    cm = {f["symbol"]: f for f in c["functions"]}
    lost = [s for s, f in bm.items() if f.get("match") and not (cm.get(s) or {}).get("match")]
    gained = [s for s, f in cm.items() if f.get("match") and not (bm.get(s) or {}).get("match")]
    tgt = cm.get(symbol) or {}
    ok = bool(tgt.get("match")) and not lost
    return dict(ok=ok, why="" if ok else ("lost:" + ",".join(lost) if lost else "target_not_match"),
                lost=lost, gained=gained, target_mark=tgt.get("mark"),
                matched_before=b.get("matched"), matched_after=c.get("matched"))


# --------------------------------------------------------------------------- driver

def short_name(symbol: str) -> str:
    base = symbol.split("__F")[0] if not symbol.startswith("__") else symbol
    if base.startswith("__") and "__" in base[2:]:
        base = base[2:].split("__")[0] + "_" + base.split("__")[2][:20]
    base = "".join(ch if ch.isalnum() or ch == "_" else "_" for ch in base)
    return base.strip("_")[:48] or sha(symbol.encode())[:8]


def unified(rel: str, a: str, b: str) -> str:
    return "".join(difflib.unified_diff(a.splitlines(True), b.splitlines(True), f"a/{rel}", f"b/{rel}", n=3))


def run_one(unit_name: str, symbol: str, rec: dict | None, args: argparse.Namespace, log=print) -> dict:
    row: dict[str, Any] = dict(unit=unit_name, symbol=symbol, pattern=(rec or {}).get("pattern"),
                               cls=(rec or {}).get("class"), time=time.strftime("%Y-%m-%dT%H:%M:%S"))
    try:
        unit = unit_entry(unit_name)
    except SystemExit as exc:
        row.update(status="no_unit", note=str(exc))
        return row
    why = tree_guard(unit, args.exclude)
    if why:
        row.update(status="refused", note=why)
        return row
    spath = source_path(unit)
    rel = str(spath.relative_to(REPO))
    orig = spath.read_bytes()
    text = orig.decode("latin-1")
    span = find_function_span(text, symbol)
    if span is None:
        row.update(status="no_span")
        return row
    try:
        s = Searcher(unit, symbol, text, (span[0], span[1]), rec, args.jobs, args.budget, args.depth, args.beam, log)
    except (ParseError, IndexError, RecursionError) as exc:
        row.update(status="parse_failed", note=str(exc)[:200])
        return row
    res = s.run()
    row.update(res)
    if res.get("status") != "match":
        return row
    # pick the first candidate that is faithful-neutral and survives in-tree verification
    for combo in res["matches"]:
        new_text = s.text_for(tuple(combo))
        delta = faithful_delta(text, new_text)
        rises = {k: v for k, v in delta.items() if v > 0 and not k.startswith("soft:")}
        cand = dict(edits=[f"{s.muts[k].kind}: {s.muts[k].desc}" for k in combo], faithful_delta=delta)
        if rises:
            cand["rejected"] = f"faithful rise {rises}"
            row.setdefault("rejected", []).append(cand)
            continue
        if args.no_verify:
            v = dict(ok=True, why="unverified")
        else:
            if spath.read_bytes() != orig:
                row.update(status="skipped_tu_changed")
                return row
            v = verify_in_tree(unit, symbol, orig, new_text.encode("latin-1"),
                               WORK / "verify" / short_name(symbol))
        cand["verify"] = v
        if not v.get("ok"):
            cand["rejected"] = v.get("why")
            row.setdefault("rejected", []).append(cand)
            continue
        patch = unified(rel, text, new_text)
        name = f"RA-{short_name(symbol)}"
        PLANS.mkdir(parents=True, exist_ok=True)
        (PLANS / f"{name}.patch").write_bytes(patch.encode("latin-1"))
        row.update(status="kept", patch=str(PLANS / f"{name}.patch"), winner=cand)
        return row
    row["status"] = "match_rejected"
    return row


def cmd_run(args: argparse.Namespace) -> int:
    explain = {(r["unit"], r["symbol"]): r for r in load_explain()}
    targets: list[tuple[str, str]] = []
    if args.unit and args.symbol:
        u = args.unit if args.unit.startswith("main/") else f"main/{args.unit}"
        targets.append((u, args.symbol))
    else:
        census = json.loads(Path(args.census).read_text())
        pats = set(args.patterns.split(",")) if args.patterns else None
        classes = set(args.classes.split(","))
        done = set()
        if args.resume and RESULTS_JSONL.is_file():
            for line in RESULTS_JSONL.read_text().splitlines():
                r = json.loads(line)
                done.add((r["unit"], r["symbol"]))
        for r in census:
            if r.get("status") != "regalloc_only" or r.get("cls") not in classes:
                continue
            if pats and r.get("pattern") not in pats:
                continue
            if args.skip_patterns and r.get("pattern") in set(args.skip_patterns.split(",")):
                continue
            if (r["unit"], r["symbol"]) in done or is_excluded(r["unit"], args.exclude):
                continue
            targets.append((r["unit"], r["symbol"]))
        targets = targets[: args.limit] if args.limit else targets
    WORK.mkdir(parents=True, exist_ok=True)
    for unit_name, symbol in targets:
        print(f"== {unit_name} {symbol}", flush=True)
        row = run_one(unit_name, symbol, explain.get((unit_name, symbol)), args)
        brief = {k: row.get(k) for k in ("status", "n_mutations", "n_effect", "compiles", "base_mismatch", "seconds", "note")}
        print("   ", json.dumps(brief), flush=True)
        if row.get("best"):
            print("    best:", row["best"]["mismatch"], row["best"]["edits"][:3], flush=True)
        if row.get("patch"):
            print("    PATCH", row["patch"], flush=True)
        if not args.no_record:
            with RESULTS_JSONL.open("a") as fh:
                fh.write(json.dumps(row) + "\n")
    return 0


# --------------------------------------------------------------------------- report

def cmd_report(args: argparse.Namespace) -> int:
    rows: dict[tuple[str, str], dict] = {}
    for line in RESULTS_JSONL.read_text().splitlines():
        r = json.loads(line)
        rows[(r["unit"], r["symbol"])] = r
    from collections import Counter
    st = Counter(r["status"] for r in rows.values())
    lines = [
        "# Regalloc permuter results",
        "",
        "Generated by `tools/coop/regalloc_permute.py report` from `permute_results.jsonl`",
        "(latest row per function). `kept` = exact match in the real tree (hexdiff, whole unit,",
        "no mark lost) with no faithful/ban counter rise; patch in `/tmp/xb/plans/`.",
        "",
        "| status | count |", "|---|---:|",
        *[f"| {k} | {v} |" for k, v in st.most_common()],
        "",
        "| fn | unit | pattern | result | edits | faithful delta |",
        "|---|---|---|---|---|---|",
    ]
    order = {"kept": 0, "match_rejected": 1, "no_match": 2}
    for r in sorted(rows.values(), key=lambda r: (order.get(r["status"], 3), r["unit"], r["symbol"])):
        if r["status"] == "kept":
            edits = "; ".join(r["winner"]["edits"])
            fd = json.dumps(r["winner"]["faithful_delta"]) if r["winner"]["faithful_delta"] else "0"
            result = f"kept `{Path(r['patch']).name}`"
        elif r.get("best"):
            edits = "; ".join(r["best"]["edits"][:3])
            fd = "-"
            result = f"{r['status']} (base {r.get('base_mismatch')} -> best {r['best']['mismatch']} mismatches, {r.get('compiles')} compiles)"
            if r.get("rejected"):
                result += " rejected: " + "; ".join(str(x.get("rejected")) for x in r["rejected"][:2])
        else:
            edits, fd = "-", "-"
            result = f"{r['status']} {r.get('note') or ''}".strip()
        edits = edits.replace("|", "\\|").replace("\n", " ")
        if len(edits) > 300:
            edits = edits[:300] + "..."
        lines.append(f"| `{r['symbol']}` | {r['unit'].removeprefix('main/')} | {r.get('pattern') or '-'} | "
                     f"{result.replace('|', '/')} | {edits} | {fd} |")
    RESULTS_MD.write_text("\n".join(lines) + "\n")
    print(f"report -> {RESULTS_MD}")
    return 0


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("census", help="refresh current status of explain.json functions (lock-free)")
    c.add_argument("--jobs", type=int, default=8)
    c.add_argument("--classes", default="", help="comma list of explain classes (default all)")
    c.add_argument("--exclude", action="append", default=list(DEFAULT_EXCLUDE))
    c.add_argument("--out", default=str(WORK / "census.json"))
    r = sub.add_parser("run", help="search one function or a census pool")
    r.add_argument("--unit")
    r.add_argument("--symbol")
    r.add_argument("--census", default=str(WORK / "census.json"))
    r.add_argument("--patterns", default="", help="comma list of explain patterns (default: all)")
    r.add_argument("--skip-patterns", default="")
    r.add_argument("--classes", default="order_reachable")
    r.add_argument("--limit", type=int, default=0)
    r.add_argument("--resume", action="store_true", help="skip functions already in permute_results.jsonl")
    r.add_argument("--jobs", type=int, default=10)
    r.add_argument("--budget", type=int, default=250, help="max probe compiles per function")
    r.add_argument("--depth", type=int, default=3, help="max edits combined")
    r.add_argument("--beam", type=int, default=8)
    r.add_argument("--no-verify", action="store_true", help="skip the in-tree hexdiff verification")
    r.add_argument("--no-record", action="store_true")
    r.add_argument("--exclude", action="append", default=list(DEFAULT_EXCLUDE))
    sub.add_parser("report", help="write docs/evidence/regalloc/permute_results.md")
    args = ap.parse_args(argv)
    if args.cmd == "census":
        return cmd_census(args)
    if args.cmd == "run":
        return cmd_run(args)
    return cmd_report(args)


if __name__ == "__main__":
    raise SystemExit(main())

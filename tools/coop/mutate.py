#!/usr/bin/env python3
"""Random search over the source of one function, in the spirit of decomp-permuter.

    .venv/bin/python3 tools/coop/mutate.py run UNIT SYMBOL [UNIT SYMBOL ...] [--time 1200] [-j 4]
    .venv/bin/python3 tools/coop/mutate.py reduce UNIT SYMBOL        smallest set of edits that keeps the best result
    .venv/bin/python3 tools/coop/mutate.py report                    all functions searched so far
    .venv/bin/python3 tools/coop/mutate.py show UNIT SYMBOL          best source so far, as a diff
    .venv/bin/python3 tools/coop/mutate.py control SPEC.json         damage matched functions and search the way back

sweep.py tries every single edit, then pairs and triples of those that change the code, and stops when nothing
improves. This tool goes on from there: it walks. Several edits per step are applied to a source from a small pool,
sources that compile to the same or slightly worse code stay in the pool (most edits change nothing alone but make
room for the next one), and after a while without progress the walk starts again from the unchanged source.
It uses sweep's edits, its clone files (many renamed copies of the function behind one read of the headers) and its
check that a clone gives the original's code, and adds edits of the small functions of the same file that are called.

Every improvement is confirmed in the function's own place in the whole unit before it is logged; one that only shows
in a clone is marked so. The log (one .jsonl per function in --out, outside the tree) also holds the pool: starting the
same search again continues it, as long as the function's source has not changed.

A result with 0 rows is a HINT, not source. Reduce it, say what the compiler does differently, and then write the plain
source that has this property. ``natural`` is the best result without the kinds that only ask a question (a value
through an identity inline, a block or an expression in a new function, ``__typeof__`` locals).

Controls (JSON): [{"unit": ..., "symbol": ..., "replace": [["text now", "damaged text"], ...]}]
"""
from __future__ import annotations

import argparse
import difflib
import hashlib
import json
import os
import pickle
import random
import re
import shutil
import sys
import tempfile
import time
from collections import Counter, OrderedDict
from concurrent.futures import FIRST_COMPLETED, ProcessPoolExecutor, wait
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(TOOLS))

from tools.coop import probe, sweep, variants  # noqa: E402
from tools.coop.lib import cmini  # noqa: E402
from tools.coop.lib.cmini import ParseError  # noqa: E402
from tools.coop.regalloc_permute import edits_compatible  # noqa: E402

REPO = variants.REPO
OUT = Path(os.environ.get("XB_MUTATE_OUT", "/tmp/xb/mutate"))
POOL = 40               # sources kept
SAME_CODE = 4           # of these at most so many with the same object code
MAX_WAY = 24            # edits before a source counts as lost
STALE = 40              # batches without progress before a restart
# how often a kind is drawn; what a kind achieves in this function changes it
PRIOR = {"order": 3, "swap": 2, "local-in": 2, "local-out": 1.5, "value": 1, "block": 0.7, "expr": 1, "copy": 2, "reuse": 1.5, "split": 1.5}


# --------------------------------------------------------------------------- edits sweep.py does not have

SHORT = re.compile(r"\b(\w+)\(([^(){};]*)\)\s*(const\s*)?\{\s*return\s+([^;{}]+);\s*\}")
_short: dict = {}


def short_inlines(deps: list[str]) -> dict[str, tuple[list[str], str]]:
    """{name: (parameter names, expression)} of the one-line functions of the headers whose name occurs once."""
    found: dict[str, list] = {}
    for d in deps:
        if d not in _short:
            p = Path(d) if d.startswith("/") else REPO / d
            tx = p.read_text(errors="surrogateescape") if p.suffix in (".hpp", ".h", ".inl") and p.is_file() else ""
            _short[d] = SHORT.findall(tx)
        for name, params, _, body in _short[d]:
            ps = sweep.split_top(params)
            if name != "operator" and "<" not in body and '"' not in body and all(re.search(r"\s\W*\w+$", x) for x in ps):
                found.setdefault(name, []).append(([re.search(r"\w+$", x)[0] for x in ps], body.strip()))
    return {n: x[0] for n, x in found.items() if len(x) == 1}


class Gen(sweep.Gen):
    short: dict = {}

    def g_expand(self):
        """A call of a one-line function of a header, written out."""
        for n, p in self.nodes():
            if n.kind != "call" or n.kids[0].kind not in ("id", "member"):
                continue
            f = n.kids[0]
            h = self.short.get(f.name.split("::")[-1])
            if h is None or len(h[0]) != len(n.kids) - 1:
                continue
            args = {q: self._wrap(k, 99, True) for q, k in zip(h[0], n.kids[1:])}
            obj = self.src[self.a.toks[f.lo].start:self.a.toks[f.hi - 1].start] if f.kind == "member" else ""
            ts = cmini.tokenize(h[1], 0, len(h[1]))
            new = ""
            for i, t in enumerate(ts):
                x = t.text
                after = ts[i - 1].text in (".", "->", "::") if i else False
                if t.kind == "id" and not after and x in args:
                    x = args[x]
                elif t.kind == "id" and x == "this":
                    x = ("&" + obj[:-1] if obj.endswith(".") else obj[:-2]) if obj else x
                elif t.kind == "id" and obj and not after and x not in self.typenames and not (i + 1 < len(ts) and ts[i + 1].text in ("::", "(")) and x not in ("true", "false", "NULL", "nullptr"):
                    x = obj + x
                new += (" " if t.kind in ("id", "num") and new and re.search(r"\w$", new) else "") + x
            self.add("expand", f"{self.node_text(n)} written out", [self.rep(n, f"({new})")])

    def g_swap(self):
        """Neighbouring stores to different members: nothing proves them independent, but a person may write them in any order."""
        def target(s):
            n = self.assignment(s)
            if n is None or any(q.kind in ("call", "assign", "post") for k in n.kids for q in k.walk()):
                return None
            lhs = self.node_text(n.kids[0])
            return lhs, self.node_text(n.kids[1])
        for items in self.blocks():
            for x, y in zip(items, items[1:]):
                a, b = target(x), target(y)
                if a and b and a[0] != b[0] and not _mentions(b[1], a[0]) and not _mentions(a[1], b[0]) and not _mentions(b[0], a[0]) and not _mentions(a[0], b[0]):
                    self.add("swap", f"{self.tok_text(y.lo, y.hi)} before {self.tok_text(x.lo, x.hi)}",
                             [(*self.span(x.lo, x.hi), self.tok_text(y.lo, y.hi)), (*self.span(y.lo, y.hi), self.tok_text(x.lo, x.hi))])

    def g_copy(self):
        """x, y, z copied one by one, or the struct at once."""
        def part(s):
            n = self.assignment(s)
            if n is None or any(k.kind != "member" for k in n.kids) or n.kids[0].name != n.kids[1].name:
                return None
            cut = lambda k: self.src[self.a.toks[k.lo].start:self.a.toks[k.hi - 2].start].rstrip()
            return n.kids[0].name, *((cut(k), k.op) for k in n.kids)
        for items in self.blocks():
            for i in range(len(items) - 2):
                p = [part(s) for s in items[i:i + 3]]
                if all(p) and [q[0] for q in p] == ["x", "y", "z"] and len({q[1:] for q in p}) == 1:
                    (l, lo), (r, ro) = p[0][1:]
                    whole = lambda e, op: f"*{e}" if op == "->" else e
                    self.add("copy", f"{l} = {r} at once", [(*self.span(items[i].lo, items[i + 2].hi), f"{whole(l, lo)} = {whole(r, ro)};")])
            for s in items:
                n = self.assignment(s)
                if n is None or n.kids[0].kind not in ("id", "member") or n.kids[1].kind not in ("id", "member"):
                    continue
                l, r = (self.node_text(k) for k in n.kids)
                ty = {self.types.get(k.name, "") for k in n.kids if k.kind == "id"}
                if any(re.search(r"Vec3?\b|VEC3\b|CVec3\b", t) and "*" not in t for t in ty):
                    self.add("copy", f"{l} = {r} by members", [(*self.span(s.lo, s.hi), " ".join(f"{l}.{m} = {r}.{m};" for m in "xyz"))])

    def g_more(self):
        t = self.a.toks
        for s, name, ty, k, init, arr in self.decls:
            if ty in sweep.SCALARS or ty in ("f32", "float", "f64", "double"):
                written = any(u + 1 < len(t) and t[u + 1].text in ("++", "--", *cmini.ASSIGN_OPS) or t[u - 1].text in ("++", "--", "&") for u in self.uses(name, k + 1))
                if init is not None and not arr and not written and s.kind != "for" and len(s.declarators) == 1:
                    a = t[s.decl_type[0]].start
                    self.add("const", f"{name}: const value", [(a, a, "const ")])
        for m in re.finditer(r"(?:^|,)\s*(const ([\w:]+)& )(\w+)\s*(?=,|$)", self.params()):
            a = self.src.find("(") + 1 + m.start(1)
            self.add("param", f"parameter {m[3]} by value", [(a, a + len(m[1]), m[2] + " ")])
        for m in re.finditer(r"(?:^|,)\s*((?:const )?([\w:]+) )(\w+)\s*(?=,|$)", self.params()):
            a = self.src.find("(") + 1 + m.start(1)
            written = any(u + 1 < len(t) and t[u + 1].text in ("++", "--", *cmini.ASSIGN_OPS) for u in self.uses(m[3]))
            if not written:
                self.add("param", f"parameter {m[3]} by reference", [(a, a + len(m[1]), f"const {m[2]}& ")])
        # a value written out again although a local holds it
        inits = [(name, k, self.a.text(*init)) for s, name, ty, k, init, arr in self.decls if init is not None and not arr and init[1] - init[0] > 1 and t[init[0] - 1].text == "="]
        for name, k, tx in inits:
            for n, p in self.nodes():
                if n.lo > k and n.kind in ("member", "index", "call", "bin", "cast", "pre") and self.node_text(n) == tx and self.is_read(n, p) and self.a.toks[n.lo - 2].text != name:
                    self.add("local-use", f"{name} for {tx}", [self.rep(n, name)])
        # the same value stored twice: a = v; b = v, or a = b = v
        for items in self.blocks():
            for x, y in zip(items, items[1:]):
                a, b = self.assignment(x), self.assignment(y)
                if a is not None and b is not None and self.node_text(a.kids[1]) == self.node_text(b.kids[1]):
                    l, r, v = self.node_text(a.kids[0]), self.node_text(b.kids[0]), self.node_text(a.kids[1])
                    sp = (t[x.lo].start, t[y.hi - 1].end)
                    self.add("chain", f"{r} = {l} = {v}", [(*sp, f"{r} = {l} = {v};")])
                    self.add("chain", f"{l} = {r} = {v}", [(*sp, f"{l} = {r} = {v};")])
                    self.add("chain", f"{r} = {l} after {l} = {v}", [(*self.span(b.kids[1].lo, b.kids[1].hi), l)])
            for x in items:
                a = self.assignment(x)
                if a is not None and a.kids[1].kind == "assign" and a.kids[1].op == "=":
                    b = a.kids[1]
                    l, r, v = self.node_text(a.kids[0]), self.node_text(b.kids[0]), self.node_text(b.kids[1])
                    self.add("chain", f"{l}, {r} = {v} apart", [(*self.span(x.lo, x.hi), f"{l} = {v}; {r} = {v};")])
                    self.add("chain", f"{r}, {l} = {v} apart", [(*self.span(x.lo, x.hi), f"{r} = {v}; {l} = {v};")])

    def g_expr(self):
        """A comparison or a sum as the result of an inline function: of its operands, of the objects they are read from, or of the variables."""
        def objects(n, p):
            if n.kind in ("num", "str", "sizeof"):
                return
            if p is not None and p.kind in ("member", "index") and p.kids[0] is n or n.kind == "id" and n.name in self.values:
                yield n
                return
            for k in n.kids[1:] if n.kind == "call" and n.kids[0].kind == "id" else n.kids:
                yield from objects(k, n)
        for n, p in self.nodes():
            if n.kind != "bin" or not self.is_read(n, p) or n.hi - n.lo > 60:
                continue
            truth = n.op in ("==", "!=", "<", ">", "<=", ">=", "&&", "||")
            names = [k for k in n.walk() if k.kind == "id" and k.name in self.values]
            for how, parts in (("operands", n.kids), ("objects", list(objects(n, None))), ("variables", names)):
                parts = [k for k in parts if k.kind not in ("num", "str") and self.node_text(k) not in ("NULL", "nullptr", "true", "false")]
                seen = list(dict.fromkeys(self.node_text(k) for k in parts))
                if not 1 <= len(seen) <= 4 or [self.node_text(k) for k in parts] == [self.node_text(n)]:
                    continue
                a = self.a.toks[n.lo].start
                body = sweep.apply_edits(self.node_text(n), [(self.a.toks[k.lo].start - a, self.a.toks[k.hi - 1].end - a, f"p{seen.index(self.node_text(k))}") for k in parts])
                for ref in ("", "&"):
                    name = "swExpr" + sweep.sha(body + ref + how + str(len(seen)))[:6]
                    types = ", ".join(f"typename T{i}" for i in range(len(seen)))
                    ret = "bool" if truth else "T0" if how == "operands" else None
                    if ret is None:
                        continue
                    self.add("expr", f"{self.node_text(n)} as inline function of its {how}{' by reference' if ref else ''}",
                             [self.rep(n, f"{name}_@({', '.join(seen)})")],
                             [(f"template <{types}> {ret}", name + "_@", ", ".join(f"{'const ' if ref else ''}T{i}{ref} p{i}" for i in range(len(seen))), f"return {body};", "")])

    def g_out(self):
        """A value that an inline function hands back through a reference."""
        t = self.a.toks
        for s, name, ty, k, init, arr in self.decls:
            if init is None or arr or s.kind == "for" or len(s.declarators) > 1 or "&" in ty or ty.startswith("const ") and "*" not in ty or t[init[0] - 1].text != "=" or t[init[0]].text == "{":
                continue
            h = [("template <typename T0, typename T1> void", "swOut_@", "T0& out, const T1& v", "out = v;", "")]
            self.add("value", f"{name} through a reference parameter", [(*self.span(s.lo, s.hi), f"{ty} {name}; swOut_@({name}, {self.a.text(*init)});")], h)

    def g_switch(self):
        """An if chain over one value as a switch, and back."""
        t = self.a.toks
        words = lambda q: {x.text for x in t[q.lo:q.hi]}
        chained = set()
        for s in self.all_stmts():
            if s.kind == "if" and s.lo not in chained:
                arms, q, what = [], s, None
                while q is not None and q.kind == "if":
                    c = self.ast(q.exprs[0])
                    if c is None or c.kind != "bin" or c.op != "==" or c.kids[1].kind not in ("num", "id") or c.kids[1].name in self.values or what not in (None, self.node_text(c.kids[0])):
                        break
                    what = self.node_text(c.kids[0])
                    arms.append((f"case {self.node_text(c.kids[1])}:", q.kids[0]))
                    chained.add(q.lo)
                    q = q.kids[1] if len(q.kids) > 1 else None
                else:
                    if q is not None:
                        arms.append(("default:", q))
                    if len(arms) > 1 and not any(words(b) & {"break", "case"} for _, b in arms):
                        self.add("switch", f"switch ({what})", [(*self.span(s.lo, s.hi), f"switch ({what}) {{ " + " ".join(f"{l} {{ {self.inner(b)} }} break;" for l, b in arms) + " }")])
            elif s.kind == "switch" and s.kids[0].kind == "block":
                arms, ok = [], True
                for q in s.kids[0].kids:
                    if q.kind == "label":
                        if arms and not arms[-1][1]:
                            arms[-1][0].append(q)
                        else:
                            arms.append(([q], []))
                    elif arms:
                        arms[-1][1].append(q)
                    else:
                        ok = False
                x = self.tok_text(*s.exprs[0][:2])
                out = []
                for labels, body in arms:
                    end = body and body[-1].kind == "jump"
                    default = any(t[q.lo].text == "default" for q in labels)
                    if not end or default and len(labels) > 1 or default and labels is not arms[-1][0]:
                        ok = False
                        break
                    keep = body[:-1] if self.tok_text(body[-1].lo, body[-1].hi) == "break;" else body
                    if any("break" in words(q) for q in keep):
                        ok = False
                        break
                    text = self.src[t[keep[0].lo].start:t[keep[-1].hi - 1].end] if keep else ""
                    cond = " || ".join(f"{x} == {self.tok_text(q.lo + 1, q.hi - 1)}" for q in labels)
                    out.append(f"{{ {text} }}" if default else f"if ({cond}) {{ {text} }}")
                if ok and out and out[0].startswith("if"):
                    self.add("switch", f"if chain for switch ({x})", [(*self.span(s.lo, s.hi), " else ".join(out))])

    def params(self):
        return self.src[self.src.find("(") + 1:self.src.rfind(")", 0, self.brace)]

    def generate(self):
        out = super().generate()
        self.out = []
        for g in (self.g_swap, self.g_copy, self.g_more, self.g_expr, self.g_expand, self.g_out, self.g_switch):
            try:
                g()
            except (ParseError, IndexError, StopIteration, RecursionError, KeyError, ValueError, TypeError) as exc:
                self.failed = getattr(self, "failed", []) + [f"{g.__name__}: {type(exc).__name__}"]
        seen = {tuple(sorted(m.edits)) for m in out}
        return out + [m for m in self.out if tuple(sorted(m.edits)) not in seen and edits_compatible(m.edits)]


def _mentions(text: str, name: str) -> bool:
    return re.search(rf"(?<![\w.>]){re.escape(name)}(?!\w)", text) is not None


# --------------------------------------------------------------------------- a step (worker processes)

def digest(st: sweep.State) -> str:
    return sweep.sha(re.sub(r"\s+", " ", st.text) + repr(st.helpers) + repr(st.callees))


_gens: OrderedDict = OrderedDict()
_seen: set = set()


def edits_of(c: dict, text: str, member: bool) -> dict[str, list]:
    """{kind: [edits]} of a source, kept for the sources drawn lately."""
    key = sweep.sha(text)
    if key in _gens:
        _gens.move_to_end(key)
        return _gens[key]
    by: dict[str, list] = {}
    try:
        Gen.short = c.get("short") or {}
        for m in Gen(text, *c["tables"], member).generate():
            by.setdefault(m.kind, []).append(m)
    except (ParseError, IndexError, RecursionError, ValueError, StopIteration, KeyError, TypeError):
        pass
    _gens[key] = by
    while len(_gens) > 150:
        _gens.popitem(last=False)
    return by


def draw(rng: random.Random, by: dict[str, list], weights: dict[str, float], focus, natural: bool):
    kinds = [k for k in by if not (natural and k in sweep.PROBE_ONLY)]
    if not kinds:
        return None
    # the number of edits of a kind counts a little, so that a kind with one place is not tried all the time
    k = rng.choices(kinds, [weights.get(k, PRIOR.get(k, 1.0)) * len(by[k]) ** 0.5 for k in kinds])[0]
    if focus:
        near = [m for m in by[k] if re.search(focus, m.desc)]
        if near and rng.random() < 0.6:
            return rng.choice(near)
    return rng.choice(by[k])


def child(rng: random.Random, c: dict, st: sweep.State, weights, focus, natural) -> tuple[sweep.State, list[str]] | None:
    """*st* with one to four further edits of the function or of a small function it calls."""
    n = rng.choices((1, 2, 3, 4), (4, 3, 2, 1))[0]
    text, helpers, callees, way, kinds = st.text, st.helpers, list(st.callees or ()), st.way, []
    where = [None] * 4 + list(range(len(callees)))
    picks: dict = {}
    for _ in range(n):
        w = rng.choice(where)
        src = text if w is None else callees[w][1]
        member = c["member"] if w is None else "::" in src[:src.find("(")]
        m = draw(rng, edits_of(c, src, member), weights, focus, natural)
        if m is not None and edits_compatible([e for x in [*picks.get(w, []), m] for e in x.edits]):
            picks.setdefault(w, []).append(m)
    for w, muts in picks.items():
        src = text if w is None else callees[w][1]
        new = sweep.apply_edits(src, [e for m in muts for e in m.edits])
        if w is None:
            text = new
        else:
            callees[w] = (callees[w][0], new)
        tag = "" if w is None else callees[w][0] + "(): "
        helpers += tuple(h for m in muts for h in m.helpers if h not in helpers)
        way += tuple(f"{m.kind}: {tag}{m.desc}" for m in muts)
        kinds += [m.kind for m in muts]
    if not kinds or len(way) > MAX_WAY:
        return None
    return sweep.State(text, helpers, way, tuple(callees)), kinds


def step(path: str, parents: list[sweep.State], seed: int, n: int, weights: dict, focus, natural: bool):
    """[(state, score or None, kinds)] of *n* new sources, and the processor seconds the compiler took."""
    c = sweep.load_ctx(path)
    rng = random.Random(seed)
    out = []
    for _ in range(n * 6):
        if len(out) == n:
            break
        got = child(rng, c, rng.choice(parents), weights, focus, natural)
        if got is None or (d := digest(got[0])) in _seen:
            continue
        _seen.add(d)
        out.append(got)
    t = os.times()
    res = dict(sweep.measure(path, [(i, s) for i, (s, _) in enumerate(out)]))
    u = os.times()
    return [(s, res.get(i), k) for i, (s, k) in enumerate(out)], u.children_user + u.children_system - t.children_user - t.children_system


# --------------------------------------------------------------------------- the probe

def called_here(src: str, start: int, end: int, cls: str | None, limit: int = 60) -> list[tuple[str, str]]:
    """[(name, definition)] of the short functions of the same file that this function calls and that are defined above it, once."""
    clean = sweep._strip_comments_keep_lines(src)
    defs = [(a, b, k, n) for a, b, k, n in sweep.definitions(src, clean) if b <= start]
    for m in re.finditer(r"(?m)^(?:static )?inline [^\n;{}()]*?(?:(\w+)::)?(\w+)\s*\(", clean):
        b = sweep.signature_open_brace(clean, m.end() - 1)
        if b is not None and m.start() < start and m.start() not in [d[0] for d in defs]:
            defs.append((m.start(), sweep.matching_brace(clean, b) + 1, m[1] or "", m[2]))
    n_of = Counter(d[3] for d in defs)
    todo, out = [clean[start:end]], []
    while todo:
        text = todo.pop()
        for a, b, k, n in defs:
            if n_of[n] > 1 or k not in ("", cls or "") or n in [x for x, _ in out] or n == cls or src.count("\n", a, b) > limit:
                continue
            if re.search(rf"(?<![\w.>:~]){re.escape(n)}\s*\(", text):
                out.append((n, src[a:b]))
                todo.append(clean[a:b])
    order = {d[3]: d[0] for d in defs}
    return sorted(out, key=lambda x: order[x[0]])


class Probe(sweep.Search):
    """sweep's set-up of the fast probe and its proofs, for one function."""

    def open(self, work: Path):
        """(base state, its score) or the reason why not."""
        if isinstance(self.c, str):
            return self.c
        self.path = work / "ctx"
        self.path.write_bytes(pickle.dumps(self.c))
        got = self.setup()
        if isinstance(got, dict):
            return got.get("note") or got["status"]
        base, b = got
        c = self.c
        c["tables"] = sweep.tables(c["deps"], c["src"])
        c["short"] = short_inlines(c["deps"])
        base = sweep.State(base.text, (), (), tuple(c["callees"]))
        if c["clone"] and (own := called_here(c["src"], c["start"], c["end"], sweep.class_of(self.symbol))):
            keep, c["callees"] = c["callees"], own
            if self.score_of(base_ := sweep.State(base.text, (), (), tuple(own)))[2] == b[2]:
                base = base_
            else:
                c["callees"] = keep
        self.save()
        return base, b

    def save(self):
        self.path = self.path.with_name(f"ctx-m{len(list(self.path.parent.iterdir()))}")
        self.path.write_bytes(pickle.dumps(self.c))

    def score_of(self, st) -> tuple:
        self.save()
        return dict(self.pool.submit(sweep.measure, str(self.path), [(0, st)]).result())[0] or (10**6, 10**6, "")


# --------------------------------------------------------------------------- the walk

def order(sc, st) -> tuple:
    return sc[0], sc[1], len(st.way)


class Walk:
    def __init__(self, base, score, seed: int = 0):
        self.base, self.b = base, score
        self.rng = random.Random(seed)
        self.pool: list[tuple] = [(score, base)]
        self.best, self.natural = (score, base), (score, base)
        self.stale = self.restarts = 0
        self.stats: dict[str, Counter] = {}
        self.archive: list[tuple] = []

    def parents(self, n: int) -> list:
        self.pool.sort(key=lambda x: order(*x))
        return [self.pool[min(len(self.pool) - 1, int(self.rng.expovariate(0.12)))][1] for _ in range(n)]

    def weights(self) -> dict[str, float]:
        """A kind that never compiles or never changes the code here becomes rare, not impossible."""
        out = {}
        for k, n in self.stats.items():
            t = n["tried"] + 20
            out[k] = PRIOR.get(k, 1.0) * max(0.08, (n["ok"] + 14) / t) * (0.3 + (n["changed"] + 8) / t + 4 * n["better"] / t)
        return out

    def add(self, rows) -> list[tuple]:
        """Take in the results of one batch; returns the improvements."""
        better = []
        top = min(x[0][0] for x in self.pool)
        for st, sc, kinds in rows:
            for k in kinds:
                n = self.stats.setdefault(k, Counter())
                n["tried"] += 1
                n["ok"] += sc is not None
                n["changed"] += sc is not None and sc[2] != self.b[2]
            if sc is None:
                continue
            if order(sc, st) < order(*self.best):
                if sc[:2] < self.best[0][:2]:
                    better.append((sc, st))
                    for k in kinds:
                        self.stats[k]["better"] += 1
                self.best = (sc, st)
            if is_natural(st) and order(sc, st) < order(*self.natural):
                if sc[:2] < self.natural[0][:2] and (sc, st) not in better:
                    better.append((sc, st))
                self.natural = (sc, st)
            if sc[0] <= top + max(3, top // 3):
                self.pool.append((sc, st))
        self.stale = 0 if better else self.stale + 1
        self.pool.sort(key=lambda x: order(*x))
        seen, keep = Counter(), []
        for sc, st in self.pool:
            seen[sc[2]] += 1
            if seen[sc[2]] <= SAME_CODE:
                keep.append((sc, st))
            elif self.rng.random() < 0.3:       # neutral drift: a newer source with the same code replaces an older one
                old = [i for i, x in enumerate(keep) if x[0][2] == sc[2]]
                keep[self.rng.choice(old)] = (sc, st)
        self.pool = keep[:POOL]
        return better

    def restart(self):
        self.archive = sorted([*self.archive, *self.pool[:2]], key=lambda x: order(*x))[:12]
        self.restarts += 1
        self.stale = 0
        self.pool = [(self.b, self.base)]
        if self.restarts % 2 == 0:
            self.pool += [self.best, self.natural, self.rng.choice(self.archive)]


def is_natural(st) -> bool:
    return not any(w.split(":")[0] in sweep.PROBE_ONLY for w in st.way)


def diff_of(a: sweep.State, b: sweep.State) -> str:
    out = list(difflib.unified_diff(a.text.splitlines(1), b.text.splitlines(1), "a", "b", n=1))
    for (n, x), (_, y) in zip(a.callees or (), b.callees or ()):
        if x != y:
            out += difflib.unified_diff(x.splitlines(1), y.splitlines(1), "a/" + n, "b/" + n, n=1)
    return "".join(sweep.helper_def(h, "") for h in b.helpers) + "".join(x if x.endswith("\n") else x + "\n" for x in out)


def pack(sc, st) -> list:
    return [list(sc), st.text, [list(h) for h in st.helpers], list(st.way), [list(x) for x in st.callees or ()]]


def unpack(x) -> tuple:
    return tuple(x[0]), sweep.State(x[1], tuple(tuple(h) for h in x[2]), tuple(x[3]), tuple(tuple(y) for y in x[4]))


def log_path(out: Path, unit: str, symbol: str) -> Path:
    return out / f"{unit.split('/')[-1]}-{re.sub(r'[^A-Za-z0-9_]', '_', symbol)[:60]}-{sweep.sha(unit + symbol)[:6]}.jsonl"


def rows_in(path: Path) -> list[dict]:
    return [json.loads(l) for l in path.read_text().splitlines() if l.strip()] if path.is_file() else []


class Log:
    def __init__(self, path: Path):
        self.path = path
        path.parent.mkdir(parents=True, exist_ok=True)

    def __call__(self, what: str, **kw):
        with self.path.open("a") as fh:
            fh.write(json.dumps(dict(what=what, time=time.strftime("%Y-%m-%dT%H:%M:%S"), **kw)) + "\n")


def search(pool, unit: dict, symbol: str, a, replace=(), quiet=False) -> dict:
    name = unit["name"].removeprefix("main/")
    log = Log(log_path(a.out, name + ("#control" if replace else ""), symbol))
    say = (lambda *x: None) if quiet else (lambda *x: print(*x, flush=True))
    a.out.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="work-", dir=a.out))
    sweep._work.add(work)
    try:
        p = Probe(pool, unit, symbol, 1e9, a.jobs, replace)
        got = p.open(work)
        if isinstance(got, str):
            say(f"{name} {symbol}: {got}")
            return dict(unit=name, symbol=symbol, note=got)
        base, b = got
        c = p.c
        key = sweep.sha(base.text + repr(base.callees))
        w = Walk(base, b, a.seed)
        tried, spent = 0, 0.0
        old = [r for r in rows_in(log.path) if r.get("key") == key]
        saved = next((r for r in reversed(old) if r["what"] == "pool"), None)
        if saved:
            w.pool = [unpack(x) for x in saved["pool"]]
            w.best, w.natural = unpack(saved["best"]), unpack(saved["natural"])
            w.stats = {k: Counter(v) for k, v in saved["stats"].items()}
            tried, spent = saved["tried"], saved["seconds"]
            a_seed = saved["steps"]
        else:
            a_seed = 0
            log("start", key=key, unit=name, symbol=symbol, base=b[0], clone=c["clone"], callees=[n for n, _ in base.callees], cpu=c.get("cpu"))
        size = max(3, min(a.batch, sweep.VOLUME // max(40, len(c["retail"].code) // 4))) if c["clone"] else 1
        say(f"{name} {symbol}: {b[0]} rows, {'clones, ' + str(size) + ' per compiler run' if c['clone'] else 'one per compiler run'}"
            + (f", continues after {tried} tries at {w.best[0][0]}" if saved else ""))
        t0, cpu, runs, new, bad, steps = time.time(), 0.0, 0, 0, 0, a_seed
        pending: set = set()
        confirmed: dict = {}

        def snapshot():
            log("pool", key=key, tried=tried, seconds=round(spent + time.time() - t0), steps=steps, cpu=round(cpu), pool=[pack(*x) for x in w.pool[:12]], best=pack(*w.best),
                natural=pack(*w.natural), stats={k: dict(v) for k, v in w.stats.items()}, restarts=w.restarts)

        last = time.time()
        while True:
            go = time.time() - t0 < a.time and w.natural[0][0] > 0 and not (w.best[0][0] == 0 and a.first) and new < a.tries
            while go and len(pending) < a.jobs + 1:
                steps += 1
                pending.add(pool.submit(step, str(p.path), w.parents(6), a.seed * 1000003 + steps, size, w.weights(), a.focus, a.natural or w.best[0][0] == 0))
            if not pending:
                break
            done, pending = wait(pending, return_when=FIRST_COMPLETED)
            for fu in done:
                rows, sec = fu.result()
                cpu, runs, tried, new = cpu + sec, runs + 1, tried + len(rows), new + len(rows)
                bad += sum(sc is None for _, sc, _ in rows)
                for sc, st in w.add(rows):
                    alone = pool.submit(sweep.confirm, str(p.whole), st).result()
                    ok = alone[0] is not None and alone[0][2] == sc[2]
                    log("better", key=key, rows=sc[0], fine=sc[1], natural=is_natural(st), whole_unit=alone[0][0] if alone[0] else None, relocations=alone[1], tried=tried,
                        way=list(st.way), diff=diff_of(base, st)[:8000])
                    say(f"  {round(time.time() - t0):>5} s {tried:>7} tries  {sc[0]:>3} rows{'' if is_natural(st) else ' (question)'}"
                        f"{'' if ok else '  whole unit: ' + str(alone[0][0] if alone[0] else 'does not compile')}  {'; '.join(st.way[-3:])[:230]}")
            if w.stale > STALE:
                w.restart()
            if time.time() - last > 120:
                last = time.time()
                snapshot()
        snapshot()
        wall = max(1e-6, time.time() - t0)
        r = dict(unit=name, symbol=symbol, base=b[0], best=w.best[0][0], natural=w.natural[0][0], tried=tried, now=new, errors=bad, runs=runs, per_second=round(new / wall, 1),
                 per_cpu_second=round(new / max(cpu, 1e-6), 1), seconds=round(spent + wall), clone=c["clone"], restarts=w.restarts)
        log("end", key=key, **r)
        say(f"  end: {b[0]} -> {w.best[0][0]} (natural {w.natural[0][0]}), {tried} tries, {r['per_second']}/s, {r['per_cpu_second']} per processor second, {bad} did not compile")
        if w.best[0][:2] < b[:2] and a.reduce:
            for what, (sc, st) in (("best", w.best), ("natural", w.natural)):
                if sc[:2] < b[:2] and not (what == "natural" and st is w.best[1]):
                    small = reduce(p, base, st, sc)
                    log("reduced", key=key, of=what, rows=sc[0], diff=diff_of(base, small), way=list(st.way))
                    say(f"  {what}, {sc[0]} rows, reduced:\n" + "".join("    " + l + "\n" for l in diff_of(base, small).splitlines()))
        return r
    finally:
        sweep._work.discard(work)
        shutil.rmtree(work, ignore_errors=True)


# --------------------------------------------------------------------------- reduction

def hunks(a: str, b: str) -> list[tuple[int, int, str]]:
    """The differences between two texts as edits of the first, word by word."""
    x, y = cmini.tokenize(a, 0, len(a)), cmini.tokenize(b, 0, len(b))
    out = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, [t.text for t in x], [t.text for t in y], autojunk=False).get_opcodes():
        if tag == "equal":
            continue
        s = x[i1].start if i1 < len(x) else len(a)
        e = x[i2 - 1].end if i2 > i1 else s
        new = b[y[j1].start:y[j2 - 1].end] if j2 > j1 else ""
        out.append((s, e, new + (" " if new and i1 == i2 else "")))
    return out


def ddmin(items: list, good) -> list:
    """The smallest part of *items* found for which good(part) holds; good(list of parts) is asked for many at once."""
    n = 2
    while len(items) >= 2:
        size = max(1, len(items) // n)
        parts = [items[i:i + size] for i in range(0, len(items), size)]
        rest = [[x for x in items if x not in p] for p in parts]
        res = good([*parts, *rest])
        hit = next((q for q, ok in zip([*parts, *rest], res) if ok), None)
        if hit is not None:
            n = 2 if hit in parts else max(n - 1, 2)
            items = hit
        elif size == 1:
            break
        else:
            n = min(len(items), n * 2)
    if len(items) == 1 and good([[]])[0]:
        return []
    return items


def reduce(p: Probe, base: sweep.State, st: sweep.State, want) -> sweep.State:
    texts = [base.text, *(x for _, x in base.callees or ())]
    news = [st.text, *(x for _, x in st.callees or ())]
    items = [(i, h) for i, (x, y) in enumerate(zip(texts, news)) for h in hunks(x, y)]

    def build(part) -> sweep.State:
        t = [sweep.apply_edits(x, [h for i, h in part if i == k]) for k, x in enumerate(texts)]
        used = " ".join(t)
        return sweep.State(t[0], tuple(h for h in st.helpers if h[1].replace("_@", "") in used), st.way, tuple((n, x) for (n, _), x in zip(base.callees or (), t[1:])))

    def good(parts):
        states = [build(q) for q in parts]
        size = 24 if p.c["clone"] else 1
        jobs = [p.pool.submit(sweep.measure, str(p.path), list(enumerate(states))[i:i + size]) for i in range(0, len(states), size)]
        res = {i: sc for j in jobs for i, sc in j.result()}
        return [res.get(i) is not None and res[i][:2] <= want[:2] for i in range(len(states))]

    if not good([items])[0]:
        return st
    return build(ddmin(items, good))


# --------------------------------------------------------------------------- commands

def with_probe(pool, a, unit, symbol, fn):
    a.out.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="work-", dir=a.out))
    sweep._work.add(work)
    try:
        p = Probe(pool, unit, symbol, 1e9, a.jobs)
        got = p.open(work)
        if isinstance(got, str):
            raise SystemExit(got)
        return fn(p, *got)
    finally:
        shutil.rmtree(work, ignore_errors=True)


def saved_best(a, name, symbol, key=None) -> dict | None:
    return next((r for r in reversed(rows_in(log_path(a.out, name, symbol))) if r["what"] == "pool" and (key is None or r["key"] == key)), None)


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", choices=("run", "reduce", "report", "show", "control"))
    ap.add_argument("what", nargs="*", help="UNIT SYMBOL pairs (control: the JSON file)")
    ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("--time", type=float, default=1200, help="seconds per function (default 1200)")
    ap.add_argument("--tries", type=int, default=10**9, help="stop after so many sources")
    ap.add_argument("--batch", type=int, default=64, help="clones per compiler run at most (default 64)")
    ap.add_argument("--focus", help="regular expression: edits that mention it are drawn more often (a variable named by regorder.py, say)")
    ap.add_argument("--natural", action="store_true", help="only edits that could stand in a patch")
    ap.add_argument("--first", action="store_true", help="stop at the first result with 0 rows, natural or not")
    ap.add_argument("--no-reduce", dest="reduce", action="store_false")
    ap.add_argument("--seed", type=int, default=0)
    ap.add_argument("--out", type=Path, default=OUT)
    a = ap.parse_args(argv)
    if a.out.resolve().is_relative_to(REPO):
        raise SystemExit("mutate: --out must be outside the tree")
    if a.command == "report":
        for f in sorted(a.out.glob("*.jsonl")):
            rows = rows_in(f)
            ends = [r for r in rows if r["what"] == "end"]
            if ends:
                r = ends[-1]
                print(f"{r['base']:>4} -> {r['best']:<4} natural {r['natural']:<4} {r['tried']:>8} tries {r['seconds']:>6} s {r['per_second']:>6}/s  {r['unit']} {r['symbol'][:70]}")
        return 0
    if a.command == "control":
        work = [(probe._resolve_unit(x["unit"]), x["symbol"], x["replace"]) for x in json.loads(Path(a.what[0]).read_text())]
    else:
        if not a.what or len(a.what) % 2:
            raise SystemExit("mutate: UNIT SYMBOL [UNIT SYMBOL ...]")
        work = [(probe._resolve_unit(u), s, ()) for u, s in zip(a.what[::2], a.what[1::2])]
    if a.command == "show":
        for u, s, _ in work:
            r = saved_best(a, u["name"].removeprefix("main/"), s)
            if r:
                for k in ("best", "natural"):
                    sc, st = unpack(r[k])
                    print(f"{k}: {sc[0]} rows\n  " + "\n  ".join(st.way) + f"\n{st.text}\n" + "".join(sweep.helper_def(h, "") for h in st.helpers))
        return 0
    sweep.own_group()
    print(f"process id {os.getpid()}", flush=True)
    good = 0
    with ProcessPoolExecutor(a.jobs, initializer=sweep.follow_parent, initargs=(os.getpid(),)) as pool:
        for unit, symbol, replace in work:
            if a.command == "reduce":
                r = saved_best(a, unit["name"].removeprefix("main/"), symbol)
                if r is None:
                    raise SystemExit("mutate: nothing saved for it")

                def show(p, base, b):
                    for k in ("best", "natural"):
                        sc, st = unpack(r[k])
                        if sc[:2] < b[:2]:
                            print(f"{k}, {sc[0]} rows:\n" + diff_of(base, reduce(p, base, st, sc)))
                with_probe(pool, a, unit, symbol, show)
                continue
            try:
                r = search(pool, unit, symbol, a, replace)
                good += r.get("best") == 0
            except sweep.MachineError as exc:
                print(f"stopped at {unit['name']} {symbol}: {exc}", flush=True)
                return 1
    if a.command == "control":
        print(f"found again: {good} of {len(work)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

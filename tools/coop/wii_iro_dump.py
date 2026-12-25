#!/usr/bin/env python3
"""IR-optimizer dump: see what MWCC's frontend optimizer (IRO) did to a function.

The Wii/1.1 and Wii/1.3 ``mwcceppc.exe`` ship their own debug listing (per-pass IR flowgraph
dumps, "Replacing common sub at N", copy/expression propagation, dead-assignment removal, loop
transforms), but it is hard-disabled. This tool makes a patched COPY of the unit's compiler with
three gates flipped, compiles the unit with its real command, and splits the log per function.
The patched copy generates the same objects as the stock compiler (check with ``--verify``).

Use it for residuals the regalloc/schedule captures cannot explain: a load retail re-reads that we
reuse (or the reverse), an expression that is or is not common-subexpressioned, a local that
disappears through propagation, a loop that is or is not transformed.

Usage:
  python3 tools/coop/wii_iro_dump.py <unit> --list                  # functions in the log
  python3 tools/coop/wii_iro_dump.py <unit> -f ringCompact --cse    # IR before IRO_CommonSubs + replacements
  python3 tools/coop/wii_iro_dump.py <unit> -f ringCompact --phases # pass names in order
  python3 tools/coop/wii_iro_dump.py <unit> -f ringCompact --phase IRO_UseDef [--nth 2] [--expr | --keep-nops]
  python3 tools/coop/wii_iro_dump.py <unit> -f ringCompact --diff variant.txt [--with NAME] [--phase IRO_DeadStore]
  python3 tools/coop/wii_iro_dump.py <unit> --verify                # patched object == stock object

--diff compiles the unit twice, as it is and as a variant, and compares the IR of one function pass
by pass: it names the first pass after which the two differ, lists every pass that changed the
difference, and says whether they are equal again at the end. The variant is a file in the format of
``variants.py`` (``%% replace`` / ``%% with NAME``, headers too; --with picks one of several) or a
whole replacement for the unit's source.
Statements are written as expressions, so node numbers do not matter; compiler temporaries (@123)
are matched by position. The listing prints no types, no const and not the order in which locals
were declared: two versions can have equal IR text and still compile differently.

Every run recompiles (5 to 60 s per TU) so the dump follows your edits; add --reuse to query the last
log again (e.g. several functions/phases of an unchanged TU). With --diff, --reuse skips only the
unchanged side.

<unit> is the unit as in hexdiff (``kyoshin/cf/object/CAIAction``) or its source path. -f takes the
mangled symbol, or the log's unmangled name; repeated names (``__dt``, overloads) are numbered
``name#2`` ... in --list.

Work files go to /tmp/xb/irodump/<checkout>/<slug>/ (tu.o, functions/*.log), and the log of a whole
TU is large (up to several hundred MB): delete the directory when done. The patched compilers are
cached in build/tools/; build/compilers/ is never modified. Never build with a patched compiler.

Patches (file offset = VA - 0x400C00):
  Wii/1.1      Wii/1.3
  VA 0x591FD2  VA 0x5929C2  mov byte [flag], 0 -> 1   listing enable (written to <source stem>.log)
  VA 0x609484  VA 0x60A204  jne -> jmp                IR flowgraph dump "after <pass>"
  VA 0x609524  VA 0x60A2A4  jne -> jmp                same, "before <pass>"
Reading the IR: docs/MWCC_PATTERNS.md "IR optimizer dump (Wii/1.1 and Wii/1.3)"; the optimizer's
source logic is in /Users/ahmed/projects/mwcc-tools/gc2/src/optimizer (Wii differences behind
``VERSION_WII_1_0RC1``).
"""

from __future__ import annotations

import argparse
import difflib
import hashlib
import json
import re
import shutil
import subprocess
import sys
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))

from tools.coop import probe, variants  # noqa: E402

ROOT = probe.REPO  # follows XB_REPO_ROOT
VA_TO_FILE = 0x400C00
WORK_BASE = Path("/tmp/xb/irodump")


@dataclass(frozen=True)
class Compiler:
    sha256: str
    patched: str
    patches: tuple[tuple[int, bytes, bytes], ...]  # (va, expected original bytes, replacement)


def _gates(listing: int, flag: int, after: int, before: int) -> tuple[tuple[int, bytes, bytes], ...]:
    mov = b"\xC6\x05" + flag.to_bytes(4, "little")
    return ((listing, mov + b"\0", mov + b"\1"), (after, b"\x75", b"\xEB"), (before, b"\x75", b"\xEB"))


COMPILERS = {
    "Wii/1.1": Compiler("14f99570099c6ddee35759d7f9f668ee014c460758f89e0cdf2a51f8f4d8fbe5",
                        "build/tools/mwcceppc_wii11_irodump.exe",
                        _gates(0x591FD2, 0x797279, 0x609484, 0x609524)),
    "Wii/1.3": Compiler("1c5b66edecd72688443bbaa81879387a019c8d8821e1f66193987c39e9469dd9",
                        "build/tools/mwcceppc_wii13_irodump.exe",
                        _gates(0x5929C2, 0x7992AB, 0x60A204, 0x60A2A4)),
}


# ---------------------------------------------------------------- compiler patch


def patch_compiler_bytes(data: bytes, patches: tuple[tuple[int, bytes, bytes], ...]) -> bytes:
    """Return the stock image with the listing/dump gates enabled."""
    buf = bytearray(data)
    for va, old, new in patches:
        off = va - VA_TO_FILE
        cur = bytes(buf[off : off + len(old)])
        if cur != old:
            raise SystemExit(f"unexpected bytes at VA {va:#x}: {cur.hex()} (want {old.hex()})")
        buf[off : off + len(new)] = new
    return bytes(buf)


def compiler_version(argv: list[str]) -> str:
    """'Wii/1.3' from the compiler path in ninja's command."""
    exe = next(a for a in argv if a.endswith("mwcceppc.exe"))
    version = "/".join(Path(exe).parts[-3:-1])
    if version not in COMPILERS:
        raise SystemExit(f"this unit is built with {version}; the IR dump knows {', '.join(COMPILERS)}")
    return version


def patched_compiler(version: str) -> Path:
    c = COMPILERS[version]
    stock = ROOT / "build/compilers" / version / "mwcceppc.exe"
    data = stock.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if digest != c.sha256:
        raise SystemExit(f"{stock}: sha256 {digest} is not {version} ({c.sha256})")
    want = patch_compiler_bytes(data, c.patches)
    out = ROOT / c.patched
    if not out.is_file() or out.read_bytes() != want:
        tmp = out.with_suffix(".tmp")
        tmp.write_bytes(want)
        tmp.replace(out)
    return out


# ---------------------------------------------------------------- run


@dataclass(frozen=True)
class Unit:
    name: str
    base_path: str
    argv: tuple[str, ...]

    @property
    def source(self) -> str:
        return self.argv[self.argv.index("-c") + 1]


def resolve_unit(arg: str) -> Unit:
    u = probe._resolve_unit(arg)
    if not u.get("base_path"):
        raise SystemExit(f"{u['name']} has no source to compile")
    return Unit(u["name"].removeprefix("main/"), u["base_path"], tuple(probe._compile_command(u["base_path"])))


def compile_unit(unit: Unit, work: Path, files: dict[str, str], patched: bool) -> Path:
    """Compile *unit* with *files* replaced, in an overlay tree under *work*; returns the object.

    The compiler writes its listing next to the source. The source is always one of the replaced
    files, so its directory in the overlay is a real one and the log cannot land in the repo.
    """
    argv = list(unit.argv)
    version = compiler_version(argv)
    if patched:
        argv[next(i for i, a in enumerate(argv) if a.endswith("mwcceppc.exe"))] = str(patched_compiler(version))
    if work.exists():
        shutil.rmtree(work)
    text = (ROOT / unit.source).read_bytes().decode("utf-8", "surrogateescape")
    obj, err = variants.compile_variant(argv, {unit.source: text, **files}, work, ROOT)
    if obj is None:
        raise SystemExit(f"compile failed: {err}")
    return obj


def run_dump(unit: Unit, reuse: bool = False, files: dict[str, str] | None = None, tag: str = "") -> Path:
    """Dump *unit*; returns the work directory with functions/*.log and functions/INDEX."""
    work = WORK_BASE / ROOT.name / (unit.name.replace("/", "_") + tag)
    if reuse and (work / "functions/INDEX").is_file():
        return work
    obj = compile_unit(unit, work, files or {}, patched=True)
    log = (work / "tree" / unit.source).with_suffix(".log")
    if not log.is_file():
        raise SystemExit("the patched compiler wrote no log")
    (work / "functions").mkdir()
    names, optimized = split_functions(log, work / "functions")
    shutil.move(obj, work / "tu.o")
    shutil.rmtree(work / "tree")
    shutil.rmtree(work / "out")
    from tools.ppc_equivalence.elf_symbols import list_code_functions
    code = sorted(list_code_functions(work / "tu.o"), key=lambda f: f.base)
    symbols = match_symbols(names, [f.name for f in code])
    (work / "functions/INDEX").write_text(json.dumps([[n, symbols.get(n, ""), n in optimized] for n in names], indent=0))
    return work


def split_functions(log: Path, out_dir: Path) -> tuple[list[str], set[str]]:
    """(names in order, those the optimizer ran on). A function it skips has only the first and last dump."""
    names: list[str] = []
    optimized: set[str] = set()
    seen: dict[str, int] = {}
    out = None
    with open(log, "r", encoding="latin1") as fh:
        for line in fh:
            if line.startswith("Starting function "):
                base = line[len("Starting function ") :].rstrip("\n")
                seen[base] = seen.get(base, 0) + 1
                names.append(base if seen[base] == 1 else f"{base}#{seen[base]}")
                if out:
                    out.close()
                out = open(out_dir / f"{len(names)}.log", "w", encoding="latin1")
            elif " after IRO_CommonSubs" in line and names:
                optimized.add(names[-1])
            if out:
                out.write(line)
    if out:
        out.close()
    return names, optimized


def base_name(symbol: str) -> str:
    """The name the log prints for a mangled symbol (``__dt__5CViewFv`` -> ``__dt``)."""
    m = re.match(r"(.+?)__(?=[0-9FQ]|CF)", symbol)
    return re.sub(r"(?<=\w)<.*>$", "", m.group(1) if m else symbol)  # SetBit<Uc>__FRUcUc -> SetBit


def match_symbols(names: list[str], symbols: list[str]) -> dict[str, str]:
    """{log name: symbol}. Both lists are in code order, so the k-th ``__dt`` of the log is the k-th
    of the object. A name whose counts differ (a function that was dropped, say) stays unmatched."""
    logs, objs = defaultdict(list), defaultdict(list)
    for n in names:
        logs[n.partition("#")[0]].append(n)
    for s in symbols:
        objs[base_name(s)].append(s)
    return {n: s for base, ns in logs.items() if len(ns) == len(objs[base]) for n, s in zip(ns, objs[base])}


def read_index(work: Path) -> list[list]:
    """[[log name, symbol or '', whether the optimizer ran]], in code order; function k is functions/k.log."""
    return json.loads((work / "functions/INDEX").read_text())


def function_log(work: Path, name: str) -> list[str]:
    for k, pair in enumerate(read_index(work), 1):
        if name in pair[:2]:
            return (work / "functions" / f"{k}.log").read_text(encoding="latin1").splitlines()
    raise SystemExit(f"no function {name!r}; see --list")


# ---------------------------------------------------------------- log format

_HEAD = re.compile(r"Dumping function .* (after|before) (.+)$")
_NODE = re.compile(r"\s*(\d+): ([A-Z][A-Za-z]*)(?: (.*?))?((?: <[^<>]+>)*)\s*$")
_FRAME = re.compile(r"\s*$|-{20}|Flowgraph|(?:Succ|Pred|MustReach|LoopDepth) = |Dom:")
_CASE = re.compile(r"\t\t *((?:-?\d+|default)(?: \.\.\. +-?\d+)?): (\S+)$")  # one per line below a Switch node


@dataclass
class Section:
    """One dump. ``notes`` is what the pass reported while it ran, printed before its dump."""

    phase: str
    start: int  # first line of the notes
    head: int   # the "Dumping function" line
    end: int    # end of the IR


def dump_sections(lines: list[str]) -> list[Section]:
    out: list[Section] = []
    i = prev = 0
    while i < len(lines):
        m = _HEAD.match(lines[i]) if lines[i].startswith("Dumping function ") else None
        if not m:
            i += 1
            continue
        phase = m.group(2) if m.group(1) == "after" else f"before {m.group(2)}"
        head = i
        i += 1
        while i < len(lines) and any(r.match(lines[i]) for r in (_FRAME, _NODE, _CASE)):
            i += 1
        out.append(Section(phase, prev, head, i))
        prev = i
        while i < len(lines) and not lines[i].startswith("Dumping function "):
            if lines[i].startswith("Flowgraph node"):  # never compare half a dump
                raise SystemExit(f"cannot read the dump after {phase}: unknown line {lines[prev]!r}")
            i += 1
    return out


def notes(lines: list[str], s: Section) -> list[str]:
    return [l for l in lines[s.start : s.head] if not _FRAME.match(l) and not l.startswith("Starting function ")]


_BINARY = {
    "EADD": "+", "ESUB": "-", "EMUL": "*", "EDIV": "/", "EMODULO": "%", "EAND": "&", "EOR": "|", "EXOR": "^",
    "ESHL": "<<", "ESHR": ">>", "ELAND": "&&", "ELOR": "||", "EEQU": "==", "ENOTEQU": "!=", "ELESS": "<",
    "EGREATER": ">", "ELESSEQU": "<=", "EGREATEREQU": ">=", "EASS": "=", "EADDASS": "+=", "ESUBASS": "-=",
    "EMULASS": "*=", "EDIVASS": "/=", "EMODASS": "%=", "EANDASS": "&=", "EORASS": "|=", "EXORASS": "^=",
    "ESHLASS": "<<=", "ESHRASS": ">>=",
}
_PREFIX = {"EMONMIN": "-", "ELOGNOT": "!", "EBINNOT": "~", "EPREINC": "++", "EPREDEC": "--"}
_POSTFIX = {"EPOSTINC": "++", "EPOSTDEC": "--"}


def expressions(lines: list[str]) -> tuple[list[str], dict[int, str]]:
    """(statements in order, {node: expression}) of one dump, Nops left out.

    An operand stands before its user. A number can occur twice right after a loop was unrolled
    (new nodes are renumbered by a later pass): the nearest one above is meant.

    ``Operand x`` is the address of x, so ``EINDIRECT`` of it prints as ``x``, a bare one as ``&x``.
    """
    nodes: list[tuple[str, str, str]] = []
    used: set[int] = set()  # positions in nodes
    at: dict[int, int] = {}  # node number -> position
    done: list[str] = []

    def ref(tok: str) -> str:
        i = at.get(int(tok))
        if i is None:
            return f"?{tok}"
        used.add(i)
        return done[i]

    def text(i: int) -> str:
        op, arg, flags = nodes[i]
        vol = "volatile " if "<volatile" in flags else ""
        if op == "Operand":
            return arg if re.match(r"[-+.\d]", arg) else f"&{arg}"
        ids = re.findall(r"\d+", arg)
        if op == "EINDIRECT":
            x = ref(ids[0])
            return vol + (x[1:] if x.startswith("&") else f"*{x}")
        if op in _BINARY and len(ids) == 2:
            return f"({ref(ids[0])} {_BINARY[op]} {ref(ids[1])})"
        if op in _PREFIX:
            return f"{_PREFIX[op]}{ref(ids[0])}"
        if op in _POSTFIX:
            return f"{ref(ids[0])}{_POSTFIX[op]}"
        if op == "ETYPCON":
            return f"conv({ref(ids[0])})"
        if op == "ECOND":
            return f"({ref(ids[0])} ? {ref(ids[1])} : {ref(ids[2])})"
        if op == "Funccall":
            callee = ref(ids[0])
            return f"{callee.removeprefix('&')}({', '.join(ref(x) for x in ids[1:])})"
        if op in ("If", "IfNot"):
            return f"{op} {ref(ids[0])} goto {arg.split(None, 1)[1]}"
        if op in ("Goto", "Label", "End", "Asm"):
            return f"{op} {arg}".strip()
        return f"{op} {', '.join(ref(x) for x in ids)}".strip()  # Return, Switch, catches, rare operators

    for l in lines:
        case = _CASE.match(l)
        if case and nodes and nodes[-1][0] == "Switch":
            done[-1] += f"  {re.sub(r' +', ' ', case.group(1))}: {case.group(2)}"
            continue
        m = _NODE.match(l)
        if m and m.group(2) != "Nop":
            nodes.append((m.group(2), (m.group(3) or "").strip(), m.group(4)))
            done.append(text(len(nodes) - 1))
            at[int(m.group(1))] = len(nodes) - 1
    for i, t in enumerate(done):
        if nodes[i][0] in _BINARY and t.startswith("(") and i not in used:
            done[i] = t[1:-1]
    return [t for i, t in enumerate(done) if i not in used], {n: done[i] for n, i in at.items()}


def statements(lines: list[str]) -> list[str]:
    """The IR of one dump as one expression per statement, without node numbers."""
    return expressions(lines)[0]


def explained_notes(lines: list[str], secs: list[Section], k: int) -> list[str]:
    """The reports of dump *k*, with the statement each node number stands for (from the dump before)."""
    text = expressions(lines[secs[k - 1].head : secs[k - 1].end])[1] if k else {}
    out = []
    for l in notes(lines, secs[k]):
        m = re.search(r"(?: at:?|assignment|assignment at:) (\d+)(?: from \d+)?\s*$", l)
        out.append(f"{l:<50} {text[int(m.group(1))]}" if m and int(m.group(1)) in text else l)
    return out


# ---------------------------------------------------------------- compare two versions

_TEMP = re.compile(r"@\d+(?:@\d+)*")


@dataclass
class IRDiff:
    ops: list[tuple[str, list[str], list[str]]] = field(default_factory=list)  # (tag, ours, variant)

    def _count(self, side: int) -> int:
        return sum(len(o[side]) for o in self.ops)

    ours = property(lambda self: self._count(1))
    variant = property(lambda self: self._count(2))

    def key(self) -> tuple:
        """Equal for two passes that leave the same difference. Only the words that differ count, so a
        value propagated into both versions of a differing statement is not a new difference."""
        out = []
        for tag, a, b in self.ops:
            x, y = (re.findall(r"\w+|\S", _TEMP.sub("@", "\n".join(side))) for side in (a, b))
            words = difflib.SequenceMatcher(None, x, y, autojunk=False).get_opcodes()
            out.append((tag, len(a), len(b), *((*x[i1:i2], "->", *y[j1:j2]) for t, i1, i2, j1, j2 in words if t != "equal")))
        return tuple(out)


def compare_ir(a: list[str], b: list[str]) -> IRDiff:
    """Align two statement lists. Temporaries differ in number between compiles, so statements are
    aligned without the numbers; a pair that then uses other temporaries than its neighbours do is
    reported as 'temps'."""
    ka, kb = ([_TEMP.sub("@", s) for s in x] for x in (a, b))
    out = IRDiff()
    fwd: dict[str, str] = {}
    back: dict[str, str] = {}
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ka, kb, autojunk=False).get_opcodes():
        if tag != "equal":
            out.ops.append(("text", a[i1:i2], b[j1:j2]))
            continue
        for x, y in zip(a[i1:i2], b[j1:j2]):
            pairs = list(zip(_TEMP.findall(x), _TEMP.findall(y)))
            if any(fwd.setdefault(p, q) != q or back.setdefault(q, p) != p for p, q in pairs):
                out.ops.append(("temps", [x], [y]))
    return out


@dataclass
class PassRow:
    phase: str
    a: Section | None
    b: Section | None
    diff: IRDiff | None  # None: the pass ran in one version only
    new_notes: tuple[int, int] = (0, 0)  # number of reports in ours / variant


def compare_passes(la: list[str], lb: list[str]) -> list[PassRow]:
    sa, sb = dump_sections(la), dump_sections(lb)
    rows: list[PassRow] = []
    cache: dict[tuple, IRDiff] = {}
    # Without the tick, a counter that can differ between two compiles of the same source.
    na, nb = ([re.sub(r" \(tick \d+\)$", "", s.phase) for s in x] for x in (sa, sb))
    match = difflib.SequenceMatcher(None, na, nb, autojunk=False)
    for tag, i1, i2, j1, j2 in match.get_opcodes():
        if tag != "equal":
            rows += [PassRow(s.phase, s, None, None) for s in sa[i1:i2]]
            rows += [PassRow(s.phase, None, s, None) for s in sb[j1:j2]]
            continue
        for x, y in zip(sa[i1:i2], sb[j1:j2]):
            ir = tuple(tuple(statements(l[s.head : s.end])) for l, s in ((la, x), (lb, y)))
            if ir not in cache:
                cache[ir] = compare_ir(list(ir[0]), list(ir[1]))
            rows.append(PassRow(x.phase, x, y, cache[ir], (len(notes(la, x)), len(notes(lb, y)))))
    return rows


def when(r: PassRow) -> str:
    return r.phase if r.phase.startswith("before ") else f"after {r.phase}"


def format_ir_diff(d: IRDiff) -> list[str]:
    out = []
    for tag, a, b in d.ops:
        out.append("  @@" if tag == "text" else "  @@ same statement, other temporaries")
        out += [f"  - {s}" for s in a] + [f"  + {s}" for s in b]
    return out


def diff_report(la: list[str], lb: list[str], phase: str | None = None, nth: int = 1) -> str:
    rows = compare_passes(la, lb)
    both = [r for r in rows if r.diff is not None]
    if not both:
        return "no pass was dumped in both versions (optimizer off?)"
    if phase:
        hits = [r for r in both if phase in r.phase]
        if len(hits) < nth:
            raise SystemExit(f"{len(hits)} pass(es) match {phase!r} in both versions")
        r = hits[nth - 1]
        out = [f"{when(r)}   (- ours, + variant)", *format_ir_diff(r.diff)]
        na, nb = (explained_notes(l, s, s.index(x)) for l, s, x in ((la, dump_sections(la), r.a), (lb, dump_sections(lb), r.b)))
        ka, kb = ([re.sub(r"\d+", "N", re.sub(r"\s+", " ", _TEMP.sub("@", n))) for n in x] for x in (na, nb))
        out += ["", f"reports of this pass that differ (ours has {len(na)}, the variant {len(nb)})"]
        for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ka, kb, autojunk=False).get_opcodes():
            if tag != "equal":
                out += [f"  - {n}" for n in na[i1:i2]] + [f"  + {n}" for n in nb[j1:j2]]
        return "\n".join(out)

    out: list[str] = []
    first = next((r for r in both if r.diff.ops), None)
    if first is None:
        out.append("The IR text is equal after every pass both versions ran.")
        if all(r.diff is not None for r in rows):
            return out[0]
    else:
        what = " (the first dump: the sources already differ there)" if first is both[0] else ""
        out.append(f"First difference: {when(first)}{what}")
        if first is both[0]:
            moved = next((r for r in both if r.diff.key() != first.diff.key()), None)
            out.append(f"First pass that changes the difference: {moved.phase if moved else 'none'}")
    out += ["", "     - ours  + variant  pass (only those that change the difference; notes = reports, ours/variant)"]
    key: tuple | None = ()
    for r in rows:
        if r.diff is None:
            out.append(f"{'':>10} {'':>10}  {r.phase}: only in {'ours' if r.a else 'the variant'}")
        elif r.diff.key() != key:
            key = r.diff.key()
            n = f"   notes {r.new_notes[0]}/{r.new_notes[1]}" if any(r.new_notes) else ""
            out.append(f"{r.diff.ours:>10} {r.diff.variant:>10}  {r.phase}{n}")
    last = both[-1]
    out += ["", f"At the end ({when(last)}): " + ("equal" if not last.diff.ops else "different")]
    shown = []
    for r in (first, last):
        if r is not None and r.diff.ops and r.diff.key() not in shown:
            shown.append(r.diff.key())
            out += ["", f"{when(r)}   (- ours, + variant)", *format_ir_diff(r.diff)]
    return "\n".join(out)


def variant_files(unit: Unit, spec: Path, name: str | None) -> dict[str, str]:
    """{file: new text} of one variant, from a variants.py spec or a replacement for the unit's source."""
    text = spec.read_bytes().decode("utf-8", "surrogateescape")
    if not re.search(r"^%% replace", text, re.M):
        return {unit.source: text}
    axes = variants.parse_spec(text, unit.source)
    texts = {a.file: (ROOT / a.file).read_bytes().decode("utf-8", "surrogateescape") for a in axes}
    variants.refuse_precompiled(texts, unit.base_path)
    todo = dict(variants.combine(axes, texts)[1:])
    if name is None and len(todo) == 1:
        return next(iter(todo.values()))
    if name not in todo:
        raise SystemExit(f"choose a variant with --with: {', '.join(todo)}")
    return todo[name]


# ---------------------------------------------------------------- command line


def show(lines: list[str], keep_nops: bool) -> None:
    for l in lines:
        if not keep_nops and re.match(r"\s*\d+: Nop\b", l):
            continue
        print(l)


def verify(unit: Unit) -> int:
    """Compile with the stock and the patched compiler in the same way and compare the whole objects."""
    work = WORK_BASE / ROOT.name / (unit.name.replace("/", "_") + ".verify")
    data = [compile_unit(unit, work / str(p), {}, patched=p).read_bytes() for p in (False, True)]
    shutil.rmtree(work)
    same = data[0] == data[1]
    print(f"{unit.name}: {compiler_version(list(unit.argv))} patched object {'== stock object' if same else 'DIFFERS from stock'}"
          f" ({len(data[0])} bytes)")
    return 0 if same else 1


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("unit")
    ap.add_argument("-f", "--function", help="mangled symbol, or name from --list (name#N for repeats)")
    ap.add_argument("--list", action="store_true", help="list functions in the log")
    ap.add_argument("--phases", action="store_true", help="list dumped passes of --function")
    ap.add_argument("--phase", help="print the reports of the first pass whose name contains this, and the IR after it")
    ap.add_argument("--nth", type=int, default=1, help="with --phase or --cse: Nth matching section")
    ap.add_argument("--cse", action="store_true", help="IR right before IRO_CommonSubs + its replacements")
    ap.add_argument("--diff", type=Path, metavar="FILE", help="compare with a variant (variants.py spec or whole source)")
    ap.add_argument("--with", dest="variant", metavar="NAME", help="with --diff: which variant of the spec")
    ap.add_argument("--expr", action="store_true", help="with --phase: statements as expressions, not nodes")
    ap.add_argument("--keep-nops", action="store_true", help="keep 'Nop' IR nodes (dropped by default)")
    ap.add_argument("--verify", action="store_true", help="check that the patched compiler gives the stock object")
    ap.add_argument("--reuse", action="store_true",
                    help="reuse the last log instead of recompiling (stale after any source/header edit)")
    a = ap.parse_args(argv)

    unit = resolve_unit(a.unit)
    if a.verify:
        return verify(unit)
    if a.diff and not a.function:
        ap.error("--diff needs -f")
    files = variant_files(unit, a.diff, a.variant) if a.diff else None  # a bad spec fails before the long part
    work = run_dump(unit, a.reuse)
    print(f"# work dir: {work}", file=sys.stderr)
    if a.list or not a.function:
        for name, symbol, optimized in read_index(work):
            print(f"{name:<40} {symbol}{'' if optimized else '   (optimizer off)'}".rstrip())
        return 0
    lines = function_log(work, a.function)
    if files is not None:
        other = run_dump(unit, files=files, tag=".variant")
        print(diff_report(lines, function_log(other, a.function), a.phase, a.nth))
        return 0
    secs = dump_sections(lines)
    if a.phases:
        for s in secs:
            n = len(notes(lines, s))
            print(f"{s.head:>8}  {s.phase}" + (f"   ({n} reports)" if n else ""))
        return 0
    if a.cse or a.phase:
        want = "IRO_CommonSubs" if a.cse else a.phase
        hits = [k for k, s in enumerate(secs) if want in s.phase]
        if len(hits) < a.nth:
            raise SystemExit(f"{len(hits)} section(s) match {want!r}; see --phases")
        k = hits[a.nth - 1]
        s = secs[k]
        if a.cse:
            show(lines[secs[k - 1].head : s.head] if k else lines[s.start : s.head], a.keep_nops)
        elif a.expr:
            print("\n".join([*explained_notes(lines, secs, k), "", lines[s.head], *statements(lines[s.head : s.end])]))
        else:
            show(lines[s.start : s.end], a.keep_nops)
        return 0
    show(lines, a.keep_nops)
    return 0


if __name__ == "__main__":
    sys.exit(main())

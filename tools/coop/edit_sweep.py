#!/usr/bin/env python3
"""Try small declaration and type edits on every open function of a unit.

variants.py answers "which of my spellings is nearest"; this tool writes the spellings itself. Each compile carries
one edit of every open function at once (they do not touch each other), so a unit costs as many compiles as its
longest edit list. The best edit of a function is kept and the next round starts from it.

Kinds (--kinds, comma separated):
  lift    declare one local at the head of the function and assign it later (C style)
  block   declare several locals of one block together at the head of that block or of the function
  long    int <-> s32 (MWCC orders `add` operands and reduces loop indices differently for int and long)
  type    another integer type for a local
  const   const <-> non-const local (value, pointer or reference), reference <-> value
  inline  drop a local and write its value at the uses

A hit is a hint, not a finding: check that the edit is something the original author would have written. A bool or a
value that must be declared at the head of the function is often the result of an inlined helper.

Usage:
  .venv/bin/python3 tools/coop/edit_sweep.py kyoshin/cf/CTaskREvent --kinds long,lift [--fn evtFill] [--out DIR]
"""
from __future__ import annotations

import argparse
import difflib
import re
import shutil
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
if str(REPO) not in sys.path:
    sys.path.insert(0, str(REPO))

from tools.coop import probe, variants  # noqa: E402
from tools.ppc_equivalence.elf_symbols import list_code_functions  # noqa: E402

KINDS = ("lift", "block", "long", "type", "const", "inline")
INTEGERS = ("int", "u32", "u16", "u8", "s16", "s8")
KEYWORDS = {"return", "else", "case", "goto", "delete", "new", "typedef", "using", "static"}
# "    Type* name = value;" on one line: indent, type, name, rest
DECLARATION = re.compile(
    r"^( +)((?:const )?[A-Za-z_][\w:]*(?:<[^>\n;=]*>)?(?: ?\* ?| ?& ?| ))([A-Za-z_]\w*)( = [^\n]*;)\n", re.M)
PLAIN_DECLARATION = re.compile(r" *(?:const )?[A-Za-z_][\w:<>, ]*[ *&]+\w+(?: = .*|\(.*\))?;$")

Edit = tuple[str, str]  # label, new text of the function


def class_and_name(symbol: str) -> tuple[str | None, str] | None:
    """Class and function name of a mangled (or plain) symbol."""
    match = re.match(r"(~?\w+?|__ct|__dt|__\w\w)__(.*)$", symbol)
    if not match:
        return (None, symbol) if re.fullmatch(r"\w+", symbol) else None
    name, rest = match.groups()
    qualified = re.match(r"Q(\d)(.*)", rest)
    count, rest = (int(qualified[1]), qualified[2]) if qualified else (1, rest)
    owner = None
    for _ in range(count):
        length = re.match(r"\d+", rest)
        if not length:
            break
        rest = rest[length.end():]
        owner, rest = re.sub("<.*", "", rest[:int(length[0])]), rest[int(length[0]):]
    if owner and name in ("__ct", "__dt"):
        name = owner if name == "__ct" else "~" + owner
    return owner, name


def find_function(source: str, symbol: str) -> tuple[int, int] | None:
    """Offsets of the only definition of *symbol*, None when it is missing or ambiguous."""
    parsed = class_and_name(symbol)
    if parsed is None:
        return None
    owner, name = parsed
    target = (re.escape(owner) + "::" if owner else r"\b") + re.escape(name)
    found = []
    for match in re.finditer(r"^(?![ \t]*(?:return|if|else|//|\*|#))[^\n;=()]*" + target + r"\(", source, re.M):
        brace, semicolon = source.find("{", match.end()), source.find(";", match.end())
        if brace < 0 or 0 <= semicolon < brace:
            continue
        indent = re.match(r"[ \t]*", source[match.start():])[0]
        end = source.find(f"\n{indent}}}", brace)
        if end >= 0:
            found.append((match.start(), end + 2 + len(indent)))
    return found[0] if len(found) == 1 else None


def _line(text: str, offset: int) -> int:
    return text.count("\n", 0, offset)


def _declarations(text: str, body: int) -> list[re.Match]:
    return [m for m in DECLARATION.finditer(text) if m.start() >= body - 1 and m[2].split()[0] not in KEYWORDS]


def _hoistable(match: re.Match) -> bool:
    return "&" not in match[2] and not (match[2].startswith("const ") and "*" not in match[2])


def _hoist(text: str, matches: list[re.Match], offset: int) -> str:
    """Declare the matched locals at *offset*; their old places become assignments."""
    indent = re.match(r" *", text[offset:])[0]
    names = list(dict.fromkeys((m[2].strip(), m[3]) for m in matches))
    for m in sorted(matches, key=lambda m: -m.start()):
        text = text[:m.start()] + m[1] + m[3] + m[4] + "\n" + text[m.end():]
    return text[:offset] + "".join(f"{indent}{kind} {name};\n" for kind, name in names) + text[offset:]


def _after_declarations(text: str, offset: int, end: int) -> int:
    """First offset after the declarations and comments a block starts with."""
    for line in text[offset:end].split("\n"):
        code = line.strip()
        plain = PLAIN_DECLARATION.match(line) and code.split()[0] not in KEYWORDS
        if code and not code.startswith("//") and not plain:
            break
        offset += len(line) + 1
    return min(offset, end)


def lift_edits(text: str, body: int) -> list[Edit]:
    out = []
    tail = _after_declarations(text, body, len(text))

    def places(start: int) -> list[tuple[str, int]]:
        return [("lift", body)] + ([("lift last", tail)] if body < tail <= start else [])

    for m in filter(_hoistable, _declarations(text, body)):
        same = [n for n in _declarations(text, body) if (n[2], n[3]) == (m[2], m[3])]
        out += [(f"{how} {m[2].strip()} {m[3]}@{_line(text, m.start())}", _hoist(text, same, p)) for how, p in places(m.start())]
    indent = re.match(r" *", text[body:])[0]
    for kind, name in dict.fromkeys(re.findall(r"for \((int|u32|s32|u16|s16|u8|s8) (\w+) = ", text)):
        loops = text.replace(f"for ({kind} {name} = ", f"for ({name} = ")
        out += [(f"{how} loop {kind} {name}", loops[:p] + f"{indent}{kind} {name};\n" + loops[p:])
                for how, p in places(text.index(f"for ({kind} {name} = "))]
    return out


def block_edits(text: str, body: int) -> list[Edit]:
    out, stack, blocks = [], [], []
    for offset, char in enumerate(text):
        if char == "{":
            stack.append(offset)
        elif char == "}" and stack:
            blocks.append((stack.pop(), offset))
    movable = list(filter(_hoistable, _declarations(text, body)))
    for begin, end in sorted(blocks):
        head = text.find("\n", begin) + 1
        if not body <= head < end:
            continue
        tail = _after_declarations(text, head, end)
        deep = [m for m in movable if begin < m.start() < end]
        own = [m for m in deep if not any(begin < b < m.start() < e < end for b, e in blocks)]
        for label, matches in (("own", own), ("all", deep)):
            late = [m for m in matches if m.start() >= tail]
            groups = {"": late, " pointers": [m for m in late if "*" in m[2]], " values": [m for m in late if "*" not in m[2]]}
            for group, chosen in groups.items():
                names = ",".join(m[3] for m in chosen)
                if chosen:
                    out += [(f"block {label}{group}{how}@{_line(text, begin)} {names}", _hoist(text, chosen, p))
                            for how, p in (("", head), (" last", tail))]
            if len(matches) > 1:
                out.append((f"block {label} full@{_line(text, begin)}", _hoist(text, matches, head)))
    return out


def long_edits(text: str, body: int) -> list[Edit]:
    out = []
    swap = {"int": "s32", "s32": "int"}
    pattern = re.compile(r"(?<![\w<])(int|s32)(?= [A-Za-z_]\w*(?: = |;|, ))")
    for m in pattern.finditer(text, body):
        name = re.match(r" *(\w+)", text[m.end():])[1]
        out.append((f"long {name}@{_line(text, m.start())}", text[:m.start()] + swap[m[1]] + text[m.end():]))
    for old, new in swap.items():
        out.append((f"long all {old}", text[:body] + pattern.sub(lambda m: new if m[1] == old else m[1], text[body:])))
    return out


def type_edits(text: str, body: int) -> list[Edit]:
    out = []
    kinds = "int|u32|s32|u16|u8|s16|s8|bool"
    for m in re.compile(rf"(?m)(?:^ +|for \()(?:const )?({kinds})(?= (\w+)(?: = |;))").finditer(text, body):
        for new in INTEGERS + (("bool",) if m[1] in ("u8", "int") else ()):
            if new != m[1]:
                out.append((f"type {m[1]}->{new} {m[2]}@{_line(text, m.start())}", text[:m.start(1)] + new + text[m.end(1):]))
    return out


def _reassigned(rest: str, name: str) -> bool:
    """Whether *name* is written, or its address taken, in *rest*."""
    return bool(re.search(rf"\b{name}\s*(?:=[^=]|\+\+|--|(?:[-+*/|&^%]|<<|>>)=)|(?:&|\+\+|--){name}\b", rest))


def const_edits(text: str, body: int) -> list[Edit]:
    out = []
    for m in _declarations(text, body):
        kind = m[2]
        if "*" not in kind and "&" not in kind and _reassigned(text[m.end():], m[3]):
            continue
        options = [kind[6:] if kind.startswith("const ") else "const " + kind]
        if "&" in kind:
            options.append(re.sub(r" ?& ?", " ", kind))
        out += [(f"const {new.strip()} {m[3]}", text[:m.start(2)] + new + text[m.end(2):]) for new in options]
    return out


def inline_edits(text: str, body: int) -> list[Edit]:
    out = []
    for m in _declarations(text, body):
        name, value, rest = m[3], m[4][3:-1], text[m.end():]
        uses = re.findall(rf"(?<![\w.>]){name}\b", rest)
        if not 1 <= len(uses) <= 3 or _reassigned(rest, name):
            continue
        simple = re.fullmatch(r"[\w.:]+(?:->[\w.]+)*(?:\([^() ]*\))?", value)
        value = value if simple else f"({value})"
        out.append((f"inline {name}@{_line(text, m.start())}", text[:m.start()] + re.sub(rf"(?<![\w.>]){name}\b", lambda _: value, rest)))
    return out


BUILDERS = {"lift": lift_edits, "block": block_edits, "long": long_edits, "type": type_edits, "const": const_edits,
            "inline": inline_edits}


def edits(text: str, kinds: list[str]) -> list[Edit]:
    """All edits of the function *text*, without repeats."""
    body = text.index("\n", text.index("{")) + 1
    unique: dict[str, str] = {}
    for kind in kinds:
        for label, new in BUILDERS[kind](text, body):
            if new != text:
                unique.setdefault(new, label)
    return [(label, new) for new, label in unique.items()]


class Sweep:
    def __init__(self, unit_name: str, work: Path):
        unit = probe._resolve_unit(unit_name)
        self.command = probe._compile_command(unit["base_path"])
        self.path = self.command[self.command.index("-c") + 1]
        self.source = (REPO / self.path).read_bytes().decode("utf-8", "surrogateescape")
        self.retail = {f.name: f for f in list_code_functions(REPO / unit["target_path"])}
        self.work = work

    def measure(self, slot: str, text: str) -> dict[str, int] | None:
        """Distance to retail of every function, None when *text* does not compile."""
        obj, _ = variants.compile_variant(self.command, {self.path: text}, self.work / slot)
        try:
            return None if obj is None else {
                f.name: variants.distance(self.retail[f.name], f) for f in list_code_functions(obj) if f.name in self.retail}
        finally:
            shutil.rmtree(self.work / slot, ignore_errors=True)

    def run(self, kinds: list[str], wanted: str, below: int, rounds: int, limit: int, jobs: int) -> dict[str, tuple[int, int, list[str], str, str]]:
        """{symbol: (old distance, new distance, edits, old text, new text)} for the functions that got nearer."""
        base = self.measure("base", self.source)
        if base is None:
            raise SystemExit(f"{self.path}: does not compile")
        spans = {}
        for symbol, distance in base.items():
            if 0 < distance <= below and wanted in symbol:
                span = find_function(self.source, symbol)
                if span is None:
                    print(f"  {symbol}: definition not found")
                else:
                    spans[symbol] = span
        text = {s: self.source[a:b] for s, (a, b) in spans.items()}
        best, trail, active = dict(base), {s: [] for s in spans}, set(spans)

        def build(changed: dict[str, str]) -> str:
            out = self.source
            for s in sorted(spans, key=lambda s: -spans[s][0]):
                out = out[:spans[s][0]] + {**text, **changed}[s] + out[spans[s][1]:]
            return out

        for number in range(rounds):
            todo = {s: edits(text[s], kinds)[:limit] for s in active}

            def job(index: int) -> list[tuple[int, str, str, str]]:
                chosen = {s: e[index] for s, e in todo.items() if index < len(e)}
                groups = [chosen]
                result = self.measure(f"{number}-{index}", build({s: e[1] for s, e in chosen.items()}))
                if result is None:  # one bad edit spoils the file: measure them one by one
                    groups = [{s: e} for s, e in chosen.items()]
                out = []
                for part, group in enumerate(groups):
                    if result is None or len(groups) > 1:
                        result = self.measure(f"{number}-{index}-{part}", build({s: e[1] for s, e in group.items()}))
                    if result is not None:
                        out += [(result[s], label, s, new) for s, (label, new) in group.items() if s in result]
                return out

            with ThreadPoolExecutor(jobs) as pool:
                found = [hit for hits in pool.map(job, range(max(map(len, todo.values()), default=0))) for hit in hits]
            for s in list(active):
                distance, label, _, new = min((hit for hit in found if hit[2] == s), default=(best[s], "", s, ""))
                if distance < best[s]:
                    best[s], text[s] = distance, new
                    trail[s].append(label)
                if distance == 0 or not label or trail[s][-1:] != [label]:
                    active.discard(s)
            if not active:
                break
        return {s: (base[s], best[s], trail[s], self.source[a:b], text[s]) for s, (a, b) in spans.items() if trail[s]}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("units", nargs="+")
    ap.add_argument("--kinds", default="long,lift", help=",".join(KINDS))
    ap.add_argument("--fn", default="", help="only symbols containing this text")
    ap.add_argument("--below", type=int, default=100, help="only functions at most this many instructions off")
    ap.add_argument("--rounds", type=int, default=3)
    ap.add_argument("--max", type=int, default=400, help="edits per function and round")
    ap.add_argument("-j", "--jobs", type=int, default=3)
    ap.add_argument("--out", type=Path, help="write one diff per improved function here")
    args = ap.parse_args()
    kinds = args.kinds.split(",")
    if unknown := set(kinds) - set(KINDS):
        ap.error(f"unknown kinds: {', '.join(sorted(unknown))}")
    for name in args.units:
        with tempfile.TemporaryDirectory(prefix="edit-sweep-") as work:
            hits = Sweep(name, Path(work)).run(kinds, args.fn, args.below, args.rounds, args.max, args.jobs)
        print(f"{name}: {len(hits)} nearer")
        for symbol, (old, new, trail, before, after) in sorted(hits.items(), key=lambda h: h[1][1]):
            print(f"  {'exact' if new == 0 else new} (was {old}) {symbol}: {' + '.join(trail)}", flush=True)
            if args.out:
                args.out.mkdir(parents=True, exist_ok=True)
                diff = difflib.unified_diff(before.split("\n"), after.split("\n"), name, symbol, lineterm="")
                (args.out / f"{new:03d}_{symbol[:60]}.diff").write_text("\n".join(diff) + "\n", errors="surrogateescape")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

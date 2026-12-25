#!/usr/bin/env python3
"""Readability counters of the smell report (repeated blocks, bare numbers, unnamed names).

``smell_scan`` counts constructs one line or one regex can prove. The counters here need a
little more context (which brace encloses a position, is this name being declared) and
cover the project's own C++ only (``STYLE_ROOTS``), never nw4r or the SDK:

  dup_block    lines of a file that sit in a block of 12+ equal lines found twice in that file
  dup_tree     the same over all files together, one number for the tree (``TREE`` row)
  bare_case    ``case 7:`` labels in switches with three or more of them
  raw_mask     hex literals of one or two bits used with ``&`` / ``|`` (a flag without its name)
  temp_name    locals and parameters called ``v0``, ``t1``, ``tmp``, ``arg``, ``param`` ...
  offset_name  members and variables called after an offset or address (``field_0x10``, ``unk4``)
  bool_as_int  ``is/has/can/should`` functions that do not return ``bool`` (reported, not gated)

Every counter returns its hits as ``(line, text)``. List them with
``python3 tools/coop/style_scan.py <counter> [path ...]``.

Comments, string literals and preprocessor lines are blanked first. The rules that tell a
real hit from a lookalike are described at each counter and in docs/land_gate.md.
"""
from __future__ import annotations

import argparse
import bisect
import os
import re
import sys
from collections import defaultdict
from pathlib import Path
from typing import NamedTuple

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.coop.land.bans import _COMMENT, _STRING  # noqa: E402

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()

STYLE_ROOTS = ("src/kyoshin", "include/kyoshin", "libs/monolib")
STYLE_SUFFIXES = (".cpp", ".hpp", ".h", ".inl", ".c")
TREE = "(whole tree)"  # pseudo path that carries dup_tree
BLOCK_LINES = 12

Hit = tuple[int, str]

_PREPROCESSOR = re.compile(r"^[ \t]*#(?:[^\n\\]|\\.|\\\n)*", re.M)
_HEX_INT = r"0[xX][0-9A-Fa-f]+"


def _blank(m: re.Match[str]) -> str:
    """Spaces of the same length; newlines stay, so offsets and line numbers hold."""
    s = m.group()
    return "\n".join(" " * len(part) for part in s.split("\n")) if "\n" in s else " " * len(s)


class Source(NamedTuple):
    """One file, ready to scan. ``code`` and ``no_comments`` keep every offset of the text."""

    no_comments: str  # strings kept: two calls that differ in a string are not equal
    code: str  # strings, characters and preprocessor lines blanked too
    brace_at: list[int]  # position of every brace ...
    scope_after: list[str]  # ... and the kind of scope that holds behind it
    line_starts: list[int]

    def scope(self, pos: int) -> str:
        i = bisect.bisect_right(self.brace_at, pos) - 1
        return self.scope_after[i] if i >= 0 else "namespace"

    def line(self, pos: int) -> int:
        return bisect.bisect_right(self.line_starts, pos)

    def hit(self, pos: int) -> Hit:
        n = self.line(pos)
        end = self.no_comments.find("\n", pos)
        return n, self.no_comments[self.line_starts[n - 1]:end if end >= 0 else None].strip()


_CLASS_HEAD = re.compile(r"\b(?:class|struct|union)\b[^()]*(?:\([^()]*\)\s*\w+\s*)?(?::[^()]*)?$")


def _scope_kind(head: str, parent: str) -> str:
    """Kind of the scope a ``{`` opens, from the text between it and the statement before."""
    if parent in ("init", "enum") or head.endswith(("=", ",", "(", "]", "return")):
        return "init"
    if parent == "asm" or re.search(r"\basm\b|\b__asm", head):
        return "asm"
    if parent in ("function", "block", "switch") and re.search(r"\bswitch\s*\(", head):
        return "switch"
    if re.search(r"\benum\b[^()]*$", head):
        return "enum"
    if re.search(r"\bnamespace\b[^()]*$|\bextern$", head):
        return "namespace"
    if _CLASS_HEAD.search(head) and not head.endswith(")"):
        return "class"
    return "block" if parent in ("function", "block", "switch") else "function"


def prepare(text: str) -> Source:
    no_comments = _COMMENT.sub(_blank, text)
    code = _PREPROCESSOR.sub(_blank, _STRING.sub(_blank, no_comments))
    brace_at: list[int] = []
    scope_after: list[str] = []
    stack = ["namespace"]
    last = 0
    for m in re.finditer(r"[{};]", code):
        c, pos = m.group(), m.start()
        if c == "{":
            stack.append(_scope_kind(code[last:pos].strip(), stack[-1]))
        elif c == "}" and len(stack) > 1:
            stack.pop()
        if c != ";":
            brace_at.append(pos)
            scope_after.append(stack[-1])
        last = pos + 1
    line_starts = [0] + [m.end() for m in re.finditer("\n", text)]
    return Source(no_comments, code, brace_at, scope_after, line_starts)


# --- bare_case ---------------------------------------------------------------------------

_CASE_OR_BRACE = re.compile(rf"[{{}}]|\bcase\s+-?\s*(?:{_HEX_INT}|\d+)[uUlL]*\s*:(?!:)")


def bare_case(src: Source) -> list[Hit]:
    """Labels count for the innermost switch only, and only from three in one switch on."""
    hits: list[Hit] = []
    stack: list[list[int] | None] = []  # one entry per open brace; a list for a switch
    kinds = iter(src.scope_after)
    for m in _CASE_OR_BRACE.finditer(src.code):
        if m.group() == "{":
            stack.append([] if next(kinds) == "switch" else None)
        elif m.group() == "}":
            next(kinds)
            labels = stack.pop() if stack else None
            if labels and len(labels) >= 3:
                hits.extend(src.hit(p) for p in labels)
        else:
            owner = next((s for s in reversed(stack) if s is not None), None)
            if owner is not None:
                owner.append(m.start())
    return sorted(hits)


# --- raw_mask ----------------------------------------------------------------------------

_MASK = re.compile(
    rf"[&|](?<![&|][&|])=?\s*(?:\(\s*)?(?:~\s*)?(?:\(\s*)?(?P<right>{_HEX_INT})(?![.\w]*[.pP])"
    rf"|(?P<left>{_HEX_INT})[uUlL]*\s*[&|](?![&|])"
)
_CONST_DEFINITION = re.compile(r"\s*(?:(?:static|extern|inline)\s+)*const\b[^()]*=")


def _is_flag_mask(value: int) -> bool:
    """One or two bits set, or all but one or two bits of a byte, halfword or word.

    Masks that begin at bit 0 (3, 0x7F, 0xFFFF) cut out a number; only bit 0 itself is a flag.
    Clearing bits 0 and 1 (0xFFFC) rounds down.
    """
    if value & (value + 1) == 0:
        return value == 1
    if value.bit_count() <= 2:
        return True
    return any(top >> 1 < value <= top and (top & ~value).bit_count() <= 2 and top & ~value != 3
               for top in (0xFF, 0xFFFF, 0xFFFFFFFF))


def _operand_before(code: str, pos: int) -> str:
    """The parenthesised or plain operand that ends at *pos*."""
    end = pos
    while end and code[end - 1].isspace():
        end -= 1
    start = end
    if end and code[end - 1] == ")":
        depth = 0
        while start:
            start -= 1
            depth += (code[start] == ")") - (code[start] == "(")
            if depth == 0:
                break
        return code[start:end]
    m = re.search(r"[^;{}(),=&|?:]*$", code[max(0, end - 80):end])
    return m.group() if m else ""


def _is_packing(code: str, start: int, end: int, op: str) -> bool:
    """The other operand is shifted (a colour, a byte of a word, one bit of a set) or rounded up."""
    before = _operand_before(code, start)
    if "<<" in before or ">>" in before or re.search(rf"\+\s*(?:{_HEX_INT}|\d+)[uU]?\s*\)*$", before):
        return True
    after = code[end:end + 80].split(";", 1)[0]
    if re.match(r"[uUlL]*\s*<<", after):
        return True  # `flags & (0x10 << i)`: a bit that is computed
    return op == "|" and re.match(r"[uUlL]*\s*\|?\s*\([^()&|]*<<", after) is not None


def raw_mask(src: Source) -> list[Hit]:
    hits: list[Hit] = []
    code = src.code
    for m in _MASK.finditer(code):
        group = "right" if m.group("right") else "left"
        if not _is_flag_mask(int(m.group(group), 16)):
            continue
        if src.scope(m.start()) in ("enum", "init"):
            continue  # the definition of a name, or a table
        if group == "right" and _is_packing(code, m.start(), m.end(), m.group()[0]):
            continue
        if group == "left" and re.match(r"[uUlL]*\s*\|\s*\([^()&|]*<<", code[m.end("left"):m.end() + 80]):
            continue
        stmt = max(code.rfind(c, 0, m.start()) for c in ";{}") + 1
        if _CONST_DEFINITION.match(code, stmt, m.start()):
            continue
        hits.append(src.hit(m.start(group)))
    return hits


# --- names: declarations of variables ----------------------------------------------------

_KEYWORDS = frozenset(
    "return else case goto new delete throw typename sizeof operator using namespace class struct "
    "union enum typedef public private protected template friend if while for switch do and or not".split())
_PRIMITIVES = frozenset("u8 s8 u16 s16 u32 s32 u64 s64 f32 f64".split())
_LOWER_TYPES = _PRIMITIVES | frozenset("char short int long unsigned signed float double bool void".split())
_DECL_TYPE = re.compile(
    r"\s*(?:(?:static|const|volatile|register|extern|mutable|struct|class|enum|typename|unsigned|signed|long)\s+)*"
    r"(?P<type>[A-Za-z_][\w:]*)\s*(?P<args><[^;{}]*>(?:::\w+)?)?"
    r"(?P<sep>\s*(?:const\b)?\s*[*&][\s*&]*(?:const\s+)?|\s+(?:const\s+)?(?:long\s+|int\s+)?)"
)


def _segment_start(code: str, pos: int) -> int:
    """Start of the declaration part around *pos*: behind the last ``;{}``, ``(``, ``,`` or label
    that is not inside template arguments."""
    depth = 0
    i = pos
    while i:
        c = code[i - 1]
        if c == ">" and code[i - 2:i - 1] != "-":
            depth += 1
        elif c == "<" and depth:
            depth -= 1
        elif c in ";{}" or (not depth and c in "(,=?!+/%|)<"):
            return i
        elif c == ":" and not depth:
            if code[i - 2:i - 1] != ":":
                return i
            i -= 1
        i -= 1
    return 0


def _type_in_front(code: str, start: int, pos: int) -> bool:
    m = _DECL_TYPE.fullmatch(code, start, pos)
    if m is None or m.group("type") in _KEYWORDS:
        return False
    if m.group("args"):
        return True
    if not m.group("sep").strip(" \t\nconst"):
        return True
    # `g(a * t1)` and `x = kScale * t1` are expressions: `*` and `&` need a type in front
    name = m.group("type").rsplit("::", 1)[-1]
    return name in _LOWER_TYPES or name.endswith("_t") or (name[0].isupper() and not name.isupper())


def _declared_as(code: str, pos: int) -> str | None:
    """``"param"``, ``"variable"`` or ``"index"`` when the name at *pos* is declared there."""
    start = _segment_start(code, pos)
    opener = code[start - 1] if start else ";"
    if _type_in_front(code, start, pos):
        if opener == "(":
            word = re.search(r"(\w+)\s*$", code[max(0, start - 40):start - 1])
            return "index" if word and word.group(1) == "for" else "param"
        if opener in ",":
            return "param"
        return "variable" if opener in ";{}):" else None
    if opener == "(" and code[start:pos].strip() == "*" and re.match(r"\w+\s*(?:\[[^\]]*\]\s*)?\)\s*\(", code[pos:pos + 120]):
        # `void (*name)(int)`, not `f(*name)`: a type stands before the parenthesis
        head = _segment_start(code, start - 1)
        return "variable" if _type_in_front(code + " ", head, start - 1) or re.fullmatch(
            r"\s*(?:const\s+)?[A-Za-z_][\w:]*[\s*&]+", code[head:start - 1]) else None
    if opener == "," and code[start:pos].strip() in ("", "*"):
        # `f32 t0, t1;`: the statement declares, and no parenthesis is open at the comma
        stmt = max(code.rfind(c, 0, pos) for c in ";{}") + 1
        front = code[stmt:start - 1]
        if front.count("(") != front.count(")") or front.count("[") != front.count("]"):
            return None
        m = re.match(r"[^=,(\[]*?(?=\w+\s*[=,(\[]|\w+\s*$)", front)
        if m and _type_in_front(code, stmt, stmt + m.end()):
            return "variable"
    return None


_TEMP_NAME = re.compile(r"\b(?:[a-z]{1,2}\d{1,2}|(?:tmp|temp|arg|param|var)(?:_?[a-z]?\d+)?)\b(?=\s*(?:[=;,)\[(]))")
# i0/j1 are indices, x0/y1 coordinates, m01 a matrix element; rN/fN have counters of their own
# (rn_params, reg_local). w1/h1 are a size when they are floats.
_NAMED_ENOUGH = re.compile(r"[ijxyzrf]\d+|d[xyz]\d+|m\d\d")
# `VMArg* arg`, `CfMoveSndParam* param`: named after the type
_NAMED_AS_TYPE = re.compile(r"\b\w*(Arg|Param|Temp|Var)\b[\s*&]+$")
_SIZE_NAME = re.compile(r"[wh]\d+")


def temp_name(src: Source) -> list[Hit]:
    hits: list[Hit] = []
    code = src.code
    for m in _TEMP_NAME.finditer(code):
        name = m.group()
        if name in _PRIMITIVES or _NAMED_ENOUGH.fullmatch(name):
            continue
        kind = _declared_as(code, m.start())
        if kind is None or kind == "index":
            continue
        if kind == "variable" and src.scope(m.start()) not in ("function", "block", "switch", "asm"):
            continue
        if _SIZE_NAME.fullmatch(name) and re.search(
                r"\b(?:f32|float)\s[^;{}()]*$", code[max(0, m.start() - 80):m.start()]):
            continue
        if kind == "variable" and re.search(
                rf"\bfor\s*\(\s*{name}\s*=", code[m.end():m.end() + 1500]):
            continue  # an index declared before its loop
        if name in ("d2", "l2", "r2") and not re.search(
                rf"\b{name[0]}[013]\b", code[max(0, m.start() - 600):m.end() + 600]):
            continue  # a squared distance, not the second of several
        if kind == "variable" and src.scope(m.start()) == "asm" and "register" not in src.hit(m.start())[1]:
            continue  # `lbz c1, 0(p)`: an instruction
        same = _NAMED_AS_TYPE.search(code[max(0, m.start() - 80):m.start()])
        if same and same.group(1).lower() == name:
            continue
        other = {"u": "v", "v": "u"}.get(name[0])
        if other and name[1:].isdigit() and re.search(
                rf"\b{other}{name[1:]}\b", code[max(0, m.start() - 200):m.end() + 200]):
            continue  # texture coordinates u0, v0
        hits.append(src.hit(m.start()))
    return hits


_OFFSET_NAME = re.compile(
    r"\b(?:(?:[msgp]_?)?_?(?:[Ff]ield|[Uu]nk(?:nown)?)_?(?:0x[0-9A-Fa-f]+|[A-F]+|(?=[A-Fa-f]*\d)[0-9A-Fa-f]+)(?:_\d+)?"
    r"|_(?=[A-F]*\d)[0-9A-F]{1,4}"
    r"|(?:lbl|byte|word|dword|flt|dbl|unk|stru|off)_(?:\w+_)?[0-9A-F]{8})\b(?=\s*(?:[=;,)\[]|:(?!:)))"
)


def offset_name(src: Source) -> list[Hit]:
    """Declarations only: renaming one member lowers one file, however many read it."""
    return [src.hit(m.start()) for m in _OFFSET_NAME.finditer(src.code)
            if _declared_as(src.code, m.start())]


_PREDICATE = re.compile(r"\b(?:[iI]s|[hH]as|[cC]an|[sS]hould)[A-Z]\w*(?=\s*\()")
_RETURN_TYPE = re.compile(r"\b(?P<type>[A-Za-z_][\w:]*)[\s*&]+(?P<owner>(?:\w+::)*)$")
_NOT_A_COUNT = _KEYWORDS | {"bool", "void", "inline", "virtual", "static", "const"}


def bool_as_int(src: Source) -> list[Hit]:
    seen: set[str] = set()
    hits: list[Hit] = []
    for m in _PREDICATE.finditer(src.code):
        t = _RETURN_TYPE.search(src.code[max(0, m.start() - 120):m.start()])
        if t is None or t.group("type") in _NOT_A_COUNT:
            continue
        if src.scope(m.start()) not in ("namespace", "class"):
            continue
        key = t.group("owner") + m.group()
        if key not in seen:
            seen.add(key)
            hits.append(src.hit(m.start()))
    return hits


# --- repeated blocks ---------------------------------------------------------------------

_FORWARD_DECL = re.compile(r"(?:class|struct|union)[\w:]+;")
_WORD = re.compile(r"\w")


def _block_lines(src: Source) -> list[tuple[int, str]]:
    """The lines that can repeat: no blank, preprocessor, brace-only or table line."""
    out = []
    code_lines = src.code.split("\n")
    for i, raw in enumerate(src.no_comments.split("\n")):
        if not _WORD.search(code_lines[i]):
            continue  # blank, #include, `{`, `});`, a line of nothing but strings
        key = "".join(raw.split())
        first = src.line_starts[i] + len(raw) - len(raw.lstrip())
        if _FORWARD_DECL.fullmatch(key) or src.scope(first) == "init":
            continue
        out.append((i + 1, key))
    return out


class Group(NamedTuple):
    """One repeated block: its length in counted lines and every place, (path, first, last)."""

    lines: int
    places: tuple[tuple[str, int, int], ...]


class Repeats(NamedTuple):
    own: dict[str, set[int]]  # lines repeated within the file itself
    shared: dict[str, set[int]]  # lines repeated in another file
    groups: list[Group]

    @property
    def tree(self) -> int:
        return sum(len(self.own.get(p, set()) | self.shared.get(p, set()))
                   for p in set(self.own) | set(self.shared))


def work_list(groups: list[Group], limit: int) -> list[Group]:
    """The largest groups, without those that mostly repeat lines of a group already listed."""
    listed: list[Group] = []
    covered: dict[str, set[int]] = defaultdict(set)
    for g in groups:
        spans = [(p, set(range(a, b + 1))) for p, a, b in g.places]
        if 2 * sum(len(s - covered[p]) for p, s in spans) < sum(len(s) for _, s in spans):
            continue
        listed.append(g)
        for p, s in spans:
            covered[p] |= s
        if len(listed) == limit:
            break
    return listed


def repeats(sources: dict[str, Source]) -> Repeats:
    ids: dict[str, int] = {}
    seqs = {p: _block_lines(s) for p, s in sorted(sources.items())}
    windows: dict[tuple[int, ...], list[tuple[str, int]]] = defaultdict(list)
    for path, seq in seqs.items():
        nums = [ids.setdefault(k, len(ids)) for _, k in seq]
        for i in range(len(nums) - BLOCK_LINES + 1):
            windows[tuple(nums[i:i + BLOCK_LINES])].append((path, i))
    own: dict[str, set[int]] = defaultdict(set)
    shared: dict[str, set[int]] = defaultdict(set)
    chains: dict[tuple[tuple[str, int], ...], int] = {}  # places -> blocks that start there
    for places in windows.values():
        if len(places) < 2:
            continue
        first: dict[str, int] = {}
        final: dict[str, int] = {}
        for p, i in places:
            first.setdefault(p, i)
            final[p] = i
        apart = []  # places that overlap no earlier one: `a; a; a;` is not its own copy
        for p, i in places:
            if not apart or apart[-1][0] != p or i - apart[-1][1] >= BLOCK_LINES:
                apart.append((p, i))
            lines = [n for n, _ in seqs[p][i:i + BLOCK_LINES]]
            if i - first[p] >= BLOCK_LINES or final[p] - i >= BLOCK_LINES:
                own[p].update(lines)
            if len(first) > 1:
                shared[p].update(lines)
        if len(apart) > 1:
            chains[tuple(apart)] = BLOCK_LINES
    # Windows that follow each other line by line at the same places are one longer block.
    groups = []
    for places in sorted(chains):
        if tuple((p, i - 1) for p, i in places) in chains:
            continue
        n = 0
        while tuple((p, i + n + 1) for p, i in places) in chains:
            n += 1
        size = n + BLOCK_LINES
        groups.append(Group(size, tuple(
            (p, seqs[p][i][0], seqs[p][i + size - 1][0]) for p, i in places)))
    groups.sort(key=lambda g: (-g.lines * (len(g.places) - 1), g.places))
    return Repeats(dict(own), dict(shared), groups)


# --- whole tree --------------------------------------------------------------------------

DETECTORS = {
    "bare_case": bare_case,
    "raw_mask": raw_mask,
    "temp_name": temp_name,
    "offset_name": offset_name,
    "bool_as_int": bool_as_int,
}


class Style(NamedTuple):
    counts: dict[str, dict[str, int]]  # path (or TREE) -> counter -> count, zeros left out
    repeats: Repeats


def style_files(root: Path = ROOT) -> list[Path]:
    return sorted(f for r in STYLE_ROOTS for f in (root / r).rglob("*")
                  if f.suffix in STYLE_SUFFIXES and ".ctx." not in f.name)


def scan_sources(texts: dict[str, str]) -> Style:
    sources = {p: prepare(t) for p, t in texts.items()}
    rep = repeats(sources)
    counts: dict[str, dict[str, int]] = {}
    for path, src in sources.items():
        row = {name: len(find(src)) for name, find in DETECTORS.items()}
        row["dup_block"] = len(rep.own.get(path, ()))
        counts[path] = {k: v for k, v in row.items() if v}
    counts[TREE] = {"dup_tree": rep.tree} if rep.tree else {}
    return Style(counts, rep)


def scan_tree(root: Path = ROOT) -> Style:
    return scan_sources({f.relative_to(root).as_posix(): f.read_text(errors="replace")
                         for f in style_files(root)})


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("counter", choices=[*DETECTORS, "dup_block"])
    ap.add_argument("paths", nargs="*", help="files or folders below the repo root (default: all)")
    args = ap.parse_args()
    texts = {f.relative_to(ROOT).as_posix(): f.read_text(errors="replace") for f in style_files(ROOT)}
    wanted = tuple(p.rstrip("/") for p in args.paths)

    def asked(path: str) -> bool:
        return not wanted or any(path == w or path.startswith(w + "/") for w in wanted)

    if args.counter == "dup_block":
        for g in repeats({p: prepare(t) for p, t in texts.items()}).groups:
            if any(asked(p) for p, _, _ in g.places):
                print(f"{g.lines} lines x {len(g.places)}: "
                      + ", ".join(f"{p}:{a}-{b}" for p, a, b in g.places))
        return 0
    for path, text in texts.items():
        if asked(path):
            for line, shown in DETECTORS[args.counter](prepare(text)):
                print(f"{path}:{line}: {shown}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

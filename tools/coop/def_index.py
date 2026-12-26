#!/usr/bin/env python3
"""Where a function's body stands in the source: a brace- and scope-aware index of definitions.

``ptr_sites.function_spans`` only sees definitions that begin in column 0. This index also
finds the ones inside ``namespace`` and class bodies, templates, operators, constructors and
definitions that a return type on a line of its own precedes. It is still no C++ parser: it
follows braces and reads the text in front of each ``{``.

A definition knows its full scope (open namespaces and classes plus the qualifier written in
front of the name). ``symbol_name`` gives scope and name of a compiled symbol in the same
spelling, so the two can be compared without the hand-written ``function`` label of
``targets.json``, which often is older than the symbol.
"""
from __future__ import annotations

import os
import re
import sys
from collections import defaultdict
from functools import cached_property
from pathlib import Path
from typing import NamedTuple

if __package__ in (None, ""):
    sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.coop.lib.mwcc_demangle import demangle  # noqa: E402
from tools.coop.style_scan import prepare  # noqa: E402

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()

# Folders whose headers can hold a body (inline members, templates).
HEADER_DIRS = ("src/kyoshin", "include", "libs/monolib", "libs/nw4r", "libs/RVL_SDK/include",
               "libs/PowerPC_EABI_Support/include")
SOURCE_DIRS = ("src/kyoshin", "libs/monolib/src", "libs/nw4r/src")
HEADER_SUFFIXES = (".hpp", ".h", ".inl", ".inc", "")  # no suffix: `<algorithm>`


class Definition(NamedTuple):
    path: str
    first: int  # line of the head
    last: int  # line of the closing brace
    scope: tuple[str, ...]  # namespaces and classes, without template arguments
    name: str  # `Move`, `~CTTask`, `operator=`
    nested: bool  # the head does not begin in column 0

    @property
    def qualified(self) -> str:
        return "::".join((*self.scope, self.name))


class FileIndex(NamedTuple):
    definitions: list[Definition]
    # scoped class name -> the text of its body (comments and strings blanked)
    classes: dict[tuple[str, ...], str]


class Macro(NamedTuple):
    """A ``#define`` of a header that writes functions into the class that uses it."""

    path: str
    first: int
    last: int
    definitions: frozenset[str]
    text: str


class SymbolName(NamedTuple):
    scope: tuple[str, ...]
    name: str
    kind: str  # of mwcc_demangle: method, ctor, dtor, operator, conv_op, free
    copies: bool = False  # the only parameter is a const reference to the class itself


class Found(NamedTuple):
    """Where the bodies of a symbol are. ``how`` is a key of ``PLACES``."""

    how: str
    bodies: tuple[Definition | Macro, ...] = ()


# How a symbol was found, in the order the places are tried.
PLACES = {
    "source": "in the file `targets.json` names",
    "header": "in a header (inline member, template)",
    "macro": "written by a macro of a header (type information of nw4r)",
    "elsewhere": "in another source file than `targets.json` names",
    "thunk": "no body: adjusts `this` for a second base (`@84@...`)",
    "static_init": "no body: constructs the globals of a file (`__sinit_`)",
    "implicit": "no body: constructor, destructor or assignment the class does not declare",
    "array_dtor": "no body: destroys a static array at exit (`__arraydtor`)",
    "missing": "not found",
}
NO_BODY = ("thunk", "static_init", "implicit", "array_dtor")


_OPERATOR = re.compile(r"\boperator\s*(?:(\(\s*\)|\[\s*\]|(?:new|delete)\b\s*(?:\[\s*\])?|[-+*/%^&|~!=<>,]+)|([^()]+?))\s*(?=\()")
_NOT_A_NAME = frozenset("__attribute__ __declspec if while for switch return sizeof catch throw".split())
_CLASS = re.compile(r"\b(?:class|struct|union)\b")
_CLASS_ATTRIBUTE = re.compile(r"\b(?:__declspec|__attribute__|\w*ALIGN\w*)\s*\((?:[^()]|\([^()]*\))*\)")
_FRIEND = re.compile(r"\s*(?:template\s*<[^{}]*>\s*)?(?:inline\s+)*friend\b")
_ACCESS = re.compile(r"^\s*(?:(?:public|private|protected)\s*:(?!:)\s*)+")


def strip_template_args(text: str) -> str:
    """``CTTask<9CTaskGame>::Move`` -> ``CTTask::Move``; ``operator<`` and ``->`` stay."""
    out, depth = [], 0
    for c in text:
        if c == "<":
            depth += 1
        elif c == ">" and depth:
            depth -= 1
        elif not depth:
            out.append(c)
    return "".join(out)


def _split(qualified: str) -> tuple[str, ...]:
    return tuple(p for p in (s.strip() for s in strip_template_args(qualified).split("::")) if p)


def _skip_group(text: str, pos: int) -> int:
    """Position behind the parenthesis group that opens at *pos*."""
    depth = 0
    for i in range(pos, len(text)):
        depth += (text[i] == "(") - (text[i] == ")")
        if depth == 0:
            return i + 1
    return len(text)


def _name_before(text: str, end: int) -> str:
    """The qualified name that ends at *end*, template arguments included."""
    i = end
    while i and text[i - 1].isspace():
        i -= 1
    stop = i
    while i:
        c = text[i - 1]
        if c == ">":
            depth = 0
            while i:
                i -= 1
                depth += (text[i] == ">") - (text[i] == "<")
                if depth == 0:
                    break
        elif c.isalnum() or c in "_~$":
            i -= 1
        elif text[max(0, i - 2):i] == "::":
            i -= 2
        else:
            break
    return text[i:stop]


def declarator_name(head: str) -> tuple[str, ...] | None:
    """The name parts of the function a head declares: ``void A::f(int) const`` -> ``(A, f)``."""
    op = _OPERATOR.search(head)
    if op:
        owner = _split(_name_before(head, op.start()).removesuffix("::")) if head[:op.start()].endswith("::") else ()
        sign = "".join((op.group(1) or "").split())
        if sign.startswith(("new", "delete")):
            sign = " " + sign
        return (*owner, "operator" + sign if op.group(1) else "operator " + " ".join(op.group(2).split()))
    pos, depth = 0, 0
    while pos < len(head):
        c = head[pos]
        if c == "<":
            depth += 1
        elif c == ">" and depth:
            depth -= 1
        elif c == "(":
            name = _split(_name_before(head, pos))
            if name and name[-1] not in _NOT_A_NAME:
                return name
            if re.match(r"\(\s*[*&]", head[pos:]):
                pos += 1  # `T (*f(int))[3]`: the name stands inside the parentheses
                continue
            pos = _skip_group(head, pos)
            continue
        pos += 1
    return None


def _class_name(head: str) -> tuple[str, ...]:
    """``struct __declspec(align(4)) A::B : C<int>`` -> ``(A, B)``."""
    # `class` inside `template <class T>` is not the one that declares
    keyword = next(m for m in _CLASS.finditer(head) if head.count("<", 0, m.start()) == head.count(">", 0, m.start()))
    before_bases = re.split(r"(?<!:):(?!:)", head[keyword.end():])[0]
    m = re.match(r"[\w:\s]+", strip_template_args(_CLASS_ATTRIBUTE.sub(" ", before_bases)))
    return _split(m.group().split()[-1]) if m and m.group().split() else ()


def join_scope(scope: tuple[str, ...], qualifier: tuple[str, ...]) -> tuple[str, ...]:
    """``void cf::A::f()`` inside ``namespace cf`` is ``cf::A::f``, not ``cf::cf::A::f``."""
    for n in range(min(len(scope), len(qualifier)), 0, -1):
        if scope[-n:] == qualifier[:n]:
            return (*scope, *qualifier[n:])
    return (*scope, *qualifier)


def index_text(path: str, text: str) -> FileIndex:
    src = prepare(text)
    code = src.code
    definitions: list[Definition] = []
    classes: dict[tuple[str, ...], str] = {}
    # (kind, scope parts it adds, position of the head, position of the brace)
    stack: list[tuple[str, tuple[str, ...], int, int]] = []
    last = 0

    def close(pos: int) -> None:
        kind, parts, at, brace = stack.pop()
        friend = kind == "function" and _FRIEND.match(code, at)
        scope = tuple(p for k, ps, _, _ in stack for p in ps if not (friend and k == "class"))
        if kind == "function":
            definitions.append(Definition(
                path, src.line(at), src.line(pos), join_scope(scope, parts[:-1]), parts[-1],
                at != src.line_starts[src.line(at) - 1]))
        elif kind == "class" and parts:
            classes.setdefault((*scope, *parts), code[brace:pos])

    for m in re.finditer(r"[{};]", code):
        c, pos = m.group(), m.start()
        if c == "{":
            outer = stack[-1][0] if stack else "namespace"
            raw = code[last:pos]
            head = _ACCESS.sub(lambda a: " " * len(a.group()), raw)
            at = last + len(head) - len(head.lstrip())
            stack.append((*_open(head.strip(), outer), at, pos))
        elif c == "}" and stack:
            close(pos)
        last = pos + 1
    while stack:  # both sides of an #if open a brace and only one closes it
        close(len(code))
    definitions.sort(key=lambda d: (d.first, d.last))
    return FileIndex(definitions, classes)


def _open(head: str, outer: str) -> tuple[str, tuple[str, ...]]:
    if outer not in ("namespace", "class"):
        return "other", ()
    if m := re.search(r"\bnamespace\b\s*([\w:]*)\s*$", head):
        return "namespace", _split(m.group(1))
    if re.search(r"\bextern$", head):
        return "namespace", ()
    if head.endswith(("=", ",", "(")) or re.search(r"\benum\b[^()]*$", head):
        return "other", ()
    no_args = strip_template_args(head)
    if _CLASS.search(no_args) and not re.search(r"\)\s*(?:const)?\s*$", no_args) and not re.search(
            r"\)\s*:\s*\w", no_args):
        return "class", _class_name(head)
    name = declarator_name(head)
    return ("function", name) if name else ("other", ())


_UNNAMED = re.compile(r"@unnamed@.*@")


def symbol_name(symbol: str) -> SymbolName:
    """Scope and name of a compiled symbol, spelled as in the source."""
    d = demangle(symbol)
    if d is None:
        return SymbolName((), symbol, "free")
    # A file-local namespace has no name in the source either.
    scope = tuple(strip_template_args(p) for p in d.scope if not _UNNAMED.match(p))
    name = d.name if d.kind in ("operator", "conv_op") else strip_template_args(d.name)
    if d.kind == "conv_op":
        name = name.replace("operator _", "operator ")  # `GXColor` is a typedef of `_GXColor`
    own = "::".join(d.scope)
    copies = len(d.params) == 1 and d.params[0].canonical.replace(" ", "") == f"const{own}&".replace(" ", "")
    return SymbolName(scope, name, d.kind, copies)


def _is_suffix(short: tuple[str, ...], full: tuple[str, ...]) -> bool:
    return len(short) <= len(full) and full[len(full) - len(short):] == short


_DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+)(?:\([^()\n]*\))?((?:[^\n\\]|\\\n|\\.)*)", re.M)


def index_macros(path: str, text: str) -> dict[str, Macro]:
    out = {}
    for m in _DEFINE.finditer(text):
        body = m.group(2).replace("\\\n", "\n")
        if "{" not in body and "(" not in body:
            continue
        names = frozenset(d.name for d in index_text(path, f"class T {{{body}\n}};").definitions)
        first = text.count("\n", 0, m.start()) + 1
        out[m.group(1)] = Macro(path, first, first + m.group(0).count("\n"), names, body)
    return out


def _declares(symbol: SymbolName, class_body: str) -> bool:
    """Whether a class names the constructor, destructor or assignment *symbol* anywhere."""
    if symbol.kind == "dtor":
        return re.search(rf"~\s*{re.escape(symbol.name[1:])}\b", class_body) is not None
    if symbol.kind == "operator":
        return re.search(r"\boperator\s*=(?!=)", class_body) is not None
    args = rf"\s*const\s+(?:\w+::)*{re.escape(symbol.name)}\b" if symbol.copies else ""
    return re.search(rf"(?<!~)\b{re.escape(symbol.name)}\s*\({args}", class_body) is not None


class Tree:
    """All definitions below a root. Files are read once, when they are first needed."""

    def __init__(self, root: Path = ROOT, header_dirs=HEADER_DIRS, source_dirs=SOURCE_DIRS) -> None:
        self.root = root
        self.header_dirs = header_dirs
        self.source_dirs = source_dirs
        self._files: dict[str, FileIndex] = {}

    def text(self, path: str) -> str:
        try:
            return (self.root / path).read_text(errors="replace")
        except OSError:
            return ""

    def file(self, path: str) -> FileIndex:
        if path not in self._files:
            self._files[path] = index_text(path, self.text(path))
        return self._files[path]

    def _paths(self, dirs, suffixes) -> list[str]:
        return sorted({f.relative_to(self.root).as_posix() for d in dirs
                       for f in (self.root / d).rglob("*")
                       if f.suffix in suffixes and ".ctx." not in f.name})

    @cached_property
    def headers(self) -> list[str]:
        return self._paths(self.header_dirs, HEADER_SUFFIXES)

    @cached_property
    def macros(self) -> dict[str, Macro]:
        return {k: v for h in self.headers for k, v in index_macros(h, self.text(h)).items()}

    def _by_name(self, paths: list[str]) -> dict[str, list[Definition]]:
        out: dict[str, list[Definition]] = defaultdict(list)
        for p in paths:
            for d in self.file(p).definitions:
                out[d.name].append(d)
        return out

    @cached_property
    def _in_headers(self) -> dict[str, list[Definition]]:
        return self._by_name(self.headers)

    @cached_property
    def _in_sources(self) -> dict[str, list[Definition]]:
        return self._by_name(self._paths(self.source_dirs, (".cpp", ".c")))

    @cached_property
    def _header_classes(self) -> dict[str, list[tuple[tuple[str, ...], str]]]:
        out = defaultdict(list)
        for h in self.headers:
            for scope, body in self.file(h).classes.items():
                out[scope[-1]].append((scope, body))
        return out

    def class_bodies(self, source: str, scope: tuple[str, ...]) -> list[str]:
        """The class a scope names: from its own source file, else from the headers."""
        if not scope:
            return []
        own = [b for s, b in self.file(source).classes.items() if _is_suffix(s, scope)]
        return own or [b for s, b in self._header_classes.get(scope[-1], ()) if s == scope]

    def _macro_for(self, name: str, class_body: str) -> Macro | None:
        """The macro used in a class that writes member *name*, also through another macro."""
        todo, seen = set(re.findall(r"\w+", class_body)) & self.macros.keys(), set()
        while todo:
            key = todo.pop()
            seen.add(key)
            macro = self.macros[key]
            if name in macro.definitions:
                return macro
            todo |= (set(re.findall(r"\w+", macro.text)) & self.macros.keys()) - seen
        return None

    def find(self, source: str, symbol: str) -> Found:
        """The definitions of a compiled symbol whose unit is built from *source*.

        All overloads are returned: the caller must hold every one of them to its rule.
        """
        if symbol.startswith("@"):
            return Found("thunk")
        if symbol.startswith("__sinit_"):
            return Found("static_init")
        if symbol.startswith("__arraydtor$"):
            return Found("array_dtor")
        want = symbol_name(symbol)
        classes = self.class_bodies(source, want.scope)
        special = want.kind in ("ctor", "dtor") or (want.name == "operator=" and want.copies)
        if want.name == "__defctor" or (
                special and classes and not any(_declares(want, body) for body in classes)):
            return Found("implicit")

        def matching(definitions) -> tuple[Definition, ...]:
            """A source file may leave out outer scopes (`using namespace cf;`), but a function
            without any scope is no member."""
            return tuple(d for d in definitions if d.name == want.name and _is_suffix(d.scope, want.scope)
                         and (d.scope or not want.scope))

        if bodies := matching(self.file(source).definitions):
            return Found("source", bodies)
        if bodies := tuple(d for d in self._in_headers.get(want.name, ()) if d.scope == want.scope):
            return Found("header", bodies)
        for body in classes:
            if macro := self._macro_for(want.name, body):
                return Found("macro", (macro,))
        if bodies := matching(self._in_sources.get(want.name, ())):
            return Found("elsewhere", bodies)
        return Found("missing")

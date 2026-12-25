"""Minimal C/C++ function-body parser for source-mutation tools.

Not a compiler front end: it tokenizes one function body, splits it into a
statement tree (blocks, control statements, simple statements) and parses
expressions with a Pratt parser that keeps exact token spans, so callers can
build text splices on the original source.  Anything it does not understand
raises :class:`ParseError`; callers treat that statement as opaque (no
mutations), never guess.

Used by ``tools/coop/regalloc_permute.py``.
"""
from __future__ import annotations

import re
from dataclasses import dataclass, field

__all__ = [
    "Tok", "tokenize", "ParseError", "Node", "Stmt", "parse_body", "parse_expr",
    "Analysis", "analyze_function",
]


class ParseError(Exception):
    pass


@dataclass
class Tok:
    kind: str   # id num str chr op pp
    text: str
    start: int  # absolute offsets into the source text
    end: int


_OPS3 = (">>=", "<<=", "->*", "...")
_OPS2 = ("==", "!=", "<=", ">=", "&&", "||", "<<", ">>", "+=", "-=", "*=", "/=", "%=",
         "&=", "|=", "^=", "++", "--", "->", "::")
_ID = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
_NUM = re.compile(r"(?:0[xX][0-9a-fA-F]+|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)[uUlLfF]*")


def tokenize(src: str, start: int, end: int) -> list[Tok]:
    toks: list[Tok] = []
    i = start
    line_start = True
    while i < end:
        c = src[i]
        if c == "\n":
            line_start = True
            i += 1
            continue
        if c in " \t\r\f\v":
            i += 1
            continue
        if src.startswith("//", i):
            j = src.find("\n", i)
            i = end if j < 0 or j > end else j
            continue
        if src.startswith("/*", i):
            j = src.find("*/", i + 2)
            if j < 0:
                raise ParseError("unterminated comment")
            i = j + 2
            continue
        if c == "#" and line_start:
            j = i
            while True:
                k = src.find("\n", j)
                if k < 0 or k > end:
                    k = end
                    break
                if src[k - 1] == "\\":
                    j = k + 1
                    continue
                break
            toks.append(Tok("pp", src[i:k], i, k))
            i = k
            continue
        line_start = False
        if c in "\"'":
            j = i + 1
            while j < end and src[j] != c:
                j += 2 if src[j] == "\\" else 1
            toks.append(Tok("str" if c == '"' else "chr", src[i:j + 1], i, j + 1))
            i = j + 1
            continue
        m = _ID.match(src, i)
        if m:
            toks.append(Tok("id", m.group(0), i, m.end()))
            i = m.end()
            continue
        m = _NUM.match(src, i)
        if m and m.end() > i:
            toks.append(Tok("num", m.group(0), i, m.end()))
            i = m.end()
            continue
        for op in _OPS3 + _OPS2:
            if src.startswith(op, i):
                toks.append(Tok("op", op, i, i + len(op)))
                i += len(op)
                break
        else:
            toks.append(Tok("op", c, i, i + 1))
            i += 1
    return toks


# --------------------------------------------------------------------------- expressions

TYPE_KW = frozenset("""void bool char short int long float double signed unsigned const volatile
struct class union enum u8 u16 u32 u64 s8 s16 s32 s64 f32 f64 BOOL size_t wchar_t
uintptr_t intptr_t ptrdiff_t uint int8_t int16_t int32_t uint8_t uint16_t uint32_t vu8 vu16
vu32 vs32 Vec Mtx typename""".split())

CXX_CASTS = frozenset({"static_cast", "reinterpret_cast", "const_cast", "dynamic_cast"})

BIN_PREC = {
    "*": 13, "/": 13, "%": 13, "+": 12, "-": 12, "<<": 11, ">>": 11,
    "<": 10, ">": 10, "<=": 10, ">=": 10, "==": 9, "!=": 9, "&": 8, "^": 7, "|": 6,
    "&&": 5, "||": 4,
}
ASSIGN_OPS = frozenset({"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="})
PREC_TERNARY = 3
PREC_ASSIGN = 2
PREC_COMMA = 1


@dataclass
class Node:
    kind: str              # id num str this paren cast call index member post pre bin tern assign comma sizeof new initlist
    lo: int                # token index range [lo, hi) into the token list
    hi: int
    op: str = ""
    kids: list["Node"] = field(default_factory=list)
    name: str = ""         # identifier text for id / member name

    def walk(self):
        yield self
        for k in self.kids:
            yield from k.walk()


class _P:
    templates = False   # accept `f<T>(x)`; off, such an expression does not parse

    def __init__(self, toks: list[Tok], lo: int, hi: int, typenames: set[str], values: set[str]):
        self.t = toks
        self.i = lo
        self.hi = hi
        self.typenames = typenames
        self.values = values

    def peek(self, k: int = 0) -> Tok | None:
        j = self.i + k
        return self.t[j] if j < self.hi else None

    def at(self, text: str, k: int = 0) -> bool:
        p = self.peek(k)
        return p is not None and p.text == text and p.kind in ("op", "id")

    def take(self, text: str | None = None) -> Tok:
        p = self.peek()
        if p is None or (text is not None and p.text != text):
            raise ParseError(f"expected {text!r} got {p.text if p else 'EOF'!r}")
        self.i += 1
        return p

    def match_close(self, j: int, open_: str, close: str) -> int:
        depth = 0
        while j < self.hi:
            x = self.t[j].text
            if x == open_:
                depth += 1
            elif x == close:
                depth -= 1
                if depth == 0:
                    return j
            j += 1
        raise ParseError("unbalanced " + open_)

    # A parenthesised token run that names a type, e.g. (u8*), (const Foo::Bar*), (T<int>&)
    def is_type_run(self, lo: int, hi: int) -> bool:
        if lo >= hi:
            return False
        ids = [t for t in self.t[lo:hi] if t.kind == "id"]
        if not ids:
            return False
        for t in self.t[lo:hi]:
            if t.kind == "id":
                continue
            if t.text not in ("*", "&", "::", "<", ">", ","):
                return False
        first = ids[0].text
        if first in self.values:
            return False
        if any(t.text in TYPE_KW for t in ids):
            return True
        if first in self.typenames:
            return True
        last = self.t[hi - 1].text
        if last in ("*", "&"):
            return True
        # Capitalised identifier / scoped name not a known value: treat as type
        # only when what follows the ')' starts an operand.
        return False

    def parse(self, min_prec: int = PREC_COMMA) -> Node:
        lhs = self.unary()
        while True:
            p = self.peek()
            if p is None or p.kind != "op":
                break
            op = p.text
            if op == "," and min_prec <= PREC_COMMA:
                self.i += 1
                rhs = self.parse(PREC_COMMA + 1)
                lhs = Node("comma", lhs.lo, rhs.hi, ",", [lhs, rhs])
                continue
            if op in ASSIGN_OPS and min_prec <= PREC_ASSIGN:
                self.i += 1
                rhs = self.parse(PREC_ASSIGN)
                lhs = Node("assign", lhs.lo, rhs.hi, op, [lhs, rhs])
                continue
            if op == "?" and min_prec <= PREC_TERNARY:
                self.i += 1
                a = self.parse(PREC_COMMA)
                self.take(":")
                b = self.parse(PREC_ASSIGN)
                lhs = Node("tern", lhs.lo, b.hi, "?", [lhs, a, b])
                continue
            prec = BIN_PREC.get(op)
            if prec is None or prec < min_prec:
                break
            self.i += 1
            rhs = self.parse(prec + 1)
            lhs = Node("bin", lhs.lo, rhs.hi, op, [lhs, rhs])
        return lhs

    def unary(self) -> Node:
        p = self.peek()
        if p is None:
            raise ParseError("EOF in expression")
        lo = self.i
        if p.kind == "op" and p.text in ("-", "+", "!", "~", "*", "&", "++", "--"):
            self.i += 1
            e = self.unary()
            return Node("pre", lo, e.hi, p.text, [e])
        if p.kind == "id" and p.text == "sizeof":
            self.i += 1
            if self.at("("):
                j = self.match_close(self.i, "(", ")")
                self.i = j + 1
                return Node("sizeof", lo, self.i)
            e = self.unary()
            return Node("sizeof", lo, e.hi, kids=[])
        if p.kind == "id" and p.text in ("new", "delete", "throw", "asm", "__asm"):
            raise ParseError("new/delete/throw")
        if p.text == "(":
            j = self.match_close(self.i, "(", ")")
            nxt = self.t[j + 1] if j + 1 < self.hi else None
            if self.is_type_run(self.i + 1, j) or (
                nxt is not None and self._typeish_paren(self.i + 1, j)
                and (nxt.kind in ("id", "num", "str", "chr") or nxt.text in ("(", "!", "~"))
            ):
                self.i = j + 1
                e = self.unary()
                return Node("cast", lo, e.hi, kids=[e])
        return self.postfix(self.primary())

    def _typeish_paren(self, lo: int, hi: int) -> bool:
        toks = self.t[lo:hi]
        if not toks or toks[0].kind != "id" or toks[0].text in self.values:
            return False
        return all(t.kind == "id" or t.text in ("::", "*", "&", "<", ">", ",") for t in toks)

    def primary(self) -> Node:
        p = self.peek()
        lo = self.i
        if p is None:
            raise ParseError("EOF")
        if p.text == "(":
            self.i += 1
            e = self.parse(PREC_COMMA)
            self.take(")")
            return Node("paren", lo, self.i, kids=[e])
        if p.text == "{":
            j = self.match_close(self.i, "{", "}")
            self.i = j + 1
            return Node("initlist", lo, self.i)
        if p.kind in ("num", "chr"):
            self.i += 1
            return Node("num", lo, self.i)
        if p.kind == "str":
            while self.peek() is not None and self.peek().kind == "str":
                self.i += 1
            return Node("str", lo, self.i)
        if p.kind == "id" or p.text == "::":
            if p.kind == "id" and p.text in CXX_CASTS:
                self.i += 1
                self.take("<")
                j = self.match_close(self.i - 1, "<", ">")
                self.i = j + 1
                self.take("(")
                e = self.parse(PREC_COMMA)
                self.take(")")
                return Node("cast", lo, self.i, kids=[e])
            name = []
            if p.text == "::":
                self.i += 1
                name.append("::")
            name.append(self.take().text)
            while self.at("::") and self.peek(1) is not None and self.peek(1).kind == "id":
                self.i += 2
                name.append("::" + self.t[self.i - 1].text)
            n = "".join(name)
            if p.text == "this":
                return Node("this", lo, self.i, name="this")
            # template call foo<T>(x), Foo<T>::bar(x)
            while self.templates and self.at("<") and n not in self.values and self._template_args_follow():
                n += self.template_args()
                while self.at("::") and self.peek(1) is not None and self.peek(1).kind == "id":
                    self.i += 2
                    n += "::" + self.t[self.i - 1].text
            # anything else with template arguments -- bail
            if self.at("<") and n not in self.values:
                if n in self.typenames or n[:1].isupper() or self._template_args_follow():
                    raise ParseError("template-id")
            return Node("id", lo, self.i, name=n)
        raise ParseError(f"unexpected {p.text!r}")

    def template_args(self) -> str:
        """Consume `<...>`; only after _template_args_follow() said yes."""
        depth, start = 0, self.i
        while True:
            x = self.take().text
            depth += (x == "<") - (x == ">") - 2 * (x == ">>")
            if depth <= 0:
                return "".join(t.text for t in self.t[start:self.i])

    def _template_args_follow(self) -> bool:
        """At '<': does a type-ish run close with '>' followed by '(' or '::'?"""
        j = self.i + 1
        depth = 1
        while j < self.hi:
            x = self.t[j]
            if x.text == "<":
                depth += 1
            elif x.text in (">", ">>"):
                depth -= 1 if x.text == ">" else 2
                if depth <= 0:
                    nxt = self.t[j + 1] if j + 1 < self.hi else None
                    return nxt is not None and nxt.text in ("(", "::")
            elif not (x.kind in ("id", "num") or x.text in ("::", "*", "&", ",")):
                return False
            j += 1
        return False

    def postfix(self, e: Node) -> Node:
        while True:
            p = self.peek()
            if p is None or p.kind != "op":
                return e
            if p.text == "(":
                self.i += 1
                args: list[Node] = []
                if not self.at(")"):
                    while True:
                        args.append(self.parse(PREC_ASSIGN))
                        if self.at(","):
                            self.i += 1
                            continue
                        break
                self.take(")")
                e = Node("call", e.lo, self.i, kids=[e, *args])
            elif p.text == "[":
                self.i += 1
                ix = self.parse(PREC_COMMA)
                self.take("]")
                e = Node("index", e.lo, self.i, kids=[e, ix])
            elif p.text in (".", "->"):
                self.i += 1
                if self.at("~"):
                    self.i += 1
                m = self.take()
                if m.kind != "id":
                    raise ParseError("member")
                if self.templates and self.at("<") and self._template_args_follow():
                    self.template_args()
                e = Node("member", e.lo, self.i, p.text, [e], name=m.text)
            elif p.text in ("++", "--"):
                self.i += 1
                e = Node("post", e.lo, self.i, p.text, [e])
            else:
                return e


def parse_expr(toks: list[Tok], lo: int, hi: int, typenames: set[str], values: set[str],
               min_prec: int = PREC_COMMA, templates: bool = False) -> Node:
    p = _P(toks, lo, hi, typenames, values)
    p.templates = templates
    e = p.parse(min_prec)
    if p.i != hi:
        raise ParseError(f"trailing tokens at {toks[p.i].text!r}")
    return e


# --------------------------------------------------------------------------- statements

@dataclass
class Stmt:
    kind: str            # simple decl block if for while do switch jump label pp empty
    lo: int              # token range [lo, hi)
    hi: int
    kids: list["Stmt"] = field(default_factory=list)   # sub-statements (block body / control bodies)
    exprs: list[tuple[int, int, int]] = field(default_factory=list)  # (lo, hi, min_prec) expression token ranges
    decl_names: list[str] = field(default_factory=list)
    decl_type: tuple[int, int] | None = None           # token range of the declared type
    declarators: list[tuple[int, int, str, tuple[int, int] | None]] = field(default_factory=list)
    # (lo, hi, name, init_range) per declarator
    static: bool = False


_CONTROL = frozenset({"if", "for", "while", "do", "switch", "try"})
_JUMPS = frozenset({"return", "break", "continue", "goto", "throw"})
_DECL_PREFIX = frozenset({"const", "static", "volatile", "register", "struct", "class", "union",
                          "enum", "unsigned", "signed", "typename"})


class _SP:
    def __init__(self, toks: list[Tok], typenames: set[str], values: set[str]):
        self.t = toks
        self.typenames = typenames
        self.values = values

    def close(self, j: int, o: str, c: str) -> int:
        d = 0
        while j < len(self.t):
            x = self.t[j].text
            if self.t[j].kind == "op":
                if x == o:
                    d += 1
                elif x == c:
                    d -= 1
                    if d == 0:
                        return j
            j += 1
        raise ParseError("unbalanced")

    def block_items(self, lo: int, hi: int) -> list[Stmt]:
        out = []
        i = lo
        while i < hi:
            s = self.stmt(i, hi)
            out.append(s)
            i = s.hi
        return out

    def end_of_simple(self, i: int, hi: int) -> int:
        j = i
        while j < hi:
            x = self.t[j]
            if x.kind == "op" and x.text in "([{":
                j = self.close(j, x.text, {"(": ")", "[": "]", "{": "}"}[x.text]) + 1
                continue
            if x.kind == "op" and x.text == ";":
                return j + 1
            j += 1
        raise ParseError("missing ;")

    def body(self, i: int, hi: int) -> Stmt:
        return self.stmt(i, hi)

    def stmt(self, i: int, hi: int) -> Stmt:
        t = self.t[i]
        if t.kind == "pp":
            return Stmt("pp", i, i + 1)
        if t.text == ";":
            return Stmt("empty", i, i + 1)
        if t.text == "{" and t.kind == "op":
            j = self.close(i, "{", "}")
            return Stmt("block", i, j + 1, kids=self.block_items(i + 1, j))
        if t.kind == "id" and t.text in ("case", "default"):
            j = i
            while self.t[j].text != ":" or (j + 1 < len(self.t) and self.t[j].text == "::"):
                j += 1
            return Stmt("label", i, j + 1)
        if t.kind == "id" and i + 1 < hi and self.t[i + 1].text == ":" and t.text not in _JUMPS:
            return Stmt("label", i, i + 2)
        if t.kind == "id" and t.text in ("if", "while", "switch"):
            j = self.close(i + 1, "(", ")")
            s = Stmt(t.text, i, 0, exprs=[(i + 2, j, PREC_COMMA)])
            b = self.body(j + 1, hi)
            s.kids.append(b)
            end = b.hi
            if t.text == "if" and end < hi and self.t[end].text == "else":
                e = self.body(end + 1, hi)
                s.kids.append(e)
                end = e.hi
            s.hi = end
            return s
        if t.kind == "id" and t.text == "for":
            j = self.close(i + 1, "(", ")")
            # split header on top-level ';'
            parts = []
            k = i + 2
            start = k
            while k < j:
                x = self.t[k]
                if x.text in "([{" and x.kind == "op":
                    k = self.close(k, x.text, {"(": ")", "[": "]", "{": "}"}[x.text]) + 1
                    continue
                if x.text == ";":
                    parts.append((start, k))
                    start = k + 1
                k += 1
            parts.append((start, j))
            if len(parts) != 3:
                raise ParseError("for header")
            s = Stmt("for", i, 0)
            init_lo, init_hi = parts[0]
            if init_hi > init_lo:
                # init may be a declaration
                d = self.try_decl(init_lo, init_hi + 1)
                if d is not None:
                    s.decl_names = d.decl_names
                    s.decl_type = d.decl_type
                    s.declarators = d.declarators
                    s.exprs.extend(d.exprs)
                else:
                    s.exprs.append((init_lo, init_hi, PREC_COMMA))
            for lo2, hi2 in parts[1:]:
                if hi2 > lo2:
                    s.exprs.append((lo2, hi2, PREC_COMMA))
            b = self.body(j + 1, hi)
            s.kids.append(b)
            s.hi = b.hi
            return s
        if t.kind == "id" and t.text == "do":
            b = self.body(i + 1, hi)
            if self.t[b.hi].text != "while":
                raise ParseError("do-while")
            j = self.close(b.hi + 1, "(", ")")
            s = Stmt("do", i, j + 2, kids=[b], exprs=[(b.hi + 2, j, PREC_COMMA)])
            return s
        if t.kind == "id" and t.text == "try":
            raise ParseError("try")
        if t.kind == "id" and t.text in _JUMPS:
            j = self.end_of_simple(i, hi)
            s = Stmt("jump", i, j)
            if t.text in ("return", "throw") and j - 1 > i + 1:
                s.exprs.append((i + 1, j - 1, PREC_COMMA))
            return s
        j = self.end_of_simple(i, hi)
        d = self.try_decl(i, j)
        if d is not None:
            return d
        return Stmt("simple", i, j, exprs=[(i, j - 1, PREC_COMMA)])

    def try_decl(self, lo: int, hi: int) -> Stmt | None:
        """Declaration `[static] T [*&] name [= init | (args) | [n]] , ... ;` (hi includes ';')."""
        t = self.t
        i = lo
        static = False
        while i < hi and t[i].kind == "id" and t[i].text in _DECL_PREFIX:
            static |= t[i].text == "static"
            i += 1
        if i >= hi or t[i].kind != "id":
            return None
        type_lo = lo
        # type name: id(::id)* [<...>]
        first = t[i].text
        i += 1
        while i + 1 < hi and t[i].text == "::" and t[i + 1].kind == "id":
            i += 2
        if i < hi and t[i].text == "<":
            if first in self.values:
                return None
            i = self.close_angle(i, hi) + 1
            while i + 1 < hi and t[i].text == "::" and t[i + 1].kind == "id":     # List<T>::iterator
                i += 2
        while i < hi and t[i].kind == "id" and (t[i].text in TYPE_KW or t[i].text == "const"):
            i += 1  # unsigned int, long long, const after type
        type_hi = i
        if first in self.values and first not in TYPE_KW:
            return None
        decls = []
        names = []
        exprs = []
        while True:
            dlo = i
            while i < hi and t[i].text in ("*", "&", "const", "volatile"):
                i += 1
            if i >= hi or t[i].kind != "id":
                return None
            name = t[i].text
            i += 1
            init = None
            while i < hi and t[i].text == "[":
                i = self.close(i, "[", "]") + 1
            if i < hi and t[i].text == "=":
                i += 1
                s = i
                while i < hi - 1:
                    x = t[i]
                    if x.kind == "op" and x.text in "([{":
                        i = self.close(i, x.text, {"(": ")", "[": "]", "{": "}"}[x.text]) + 1
                        continue
                    if x.text == ",":
                        break
                    i += 1
                init = (s, i)
                exprs.append((s, i, PREC_ASSIGN))
            elif i < hi and t[i].text == "(":
                j = self.close(i, "(", ")")
                init = (i + 1, j)
                exprs.append((i, j + 1, PREC_ASSIGN))  # ctor args as a paren/comma expression
                i = j + 1
            decls.append((dlo, i, name, init))
            names.append(name)
            if i < hi and t[i].text == ",":
                i += 1
                continue
            break
        if i != hi - 1 or t[i].text != ";":
            return None
        if type_hi == lo + 0 and not names:
            return None
        return Stmt("decl", lo, hi, exprs=exprs, decl_names=names, decl_type=(type_lo, type_hi),
                    declarators=decls, static=static)

    def close_angle(self, i: int, hi: int) -> int:
        d = 0
        while i < hi:
            x = self.t[i].text
            if x == "<":
                d += 1
            elif x == ">":
                d -= 1
                if d == 0:
                    return i
            elif x == ">>":
                d -= 2
                if d <= 0:
                    return i
            elif x in (";", "{", "}"):
                break
            i += 1
        raise ParseError("template angle")


def parse_body(toks: list[Tok], lo: int, hi: int, typenames: set[str], values: set[str]) -> list[Stmt]:
    return _SP(toks, typenames, values).block_items(lo, hi)


# --------------------------------------------------------------------------- function analysis

@dataclass
class Analysis:
    src: str
    fn_start: int            # absolute offset of the signature line start
    fn_end: int
    toks: list[Tok]          # body tokens (between the outer braces, exclusive)
    body: list[Stmt]
    params: list[str]
    locals: list[str]
    addr_taken: set[str]
    typenames: set[str]

    def text(self, lo: int, hi: int) -> str:
        if lo >= hi:
            return ""
        return self.src[self.toks[lo].start:self.toks[hi - 1].end]


_PARAM_SPLIT = re.compile(r",(?![^<]*>)")


def _param_names(sig: str) -> list[str]:
    m = sig.rfind(")")
    o = sig.find("(")
    if o < 0 or m < 0:
        return []
    inner = sig[o + 1:m]
    names = []
    for part in _PARAM_SPLIT.split(inner):
        part = part.split("=")[0].strip()
        ids = re.findall(r"[A-Za-z_]\w*", part)
        if len(ids) >= 2:
            names.append(ids[-1])
    return names


def gather_typenames(src: str) -> set[str]:
    names = set(TYPE_KW)
    for m in re.finditer(r"\b(?:struct|class|union|enum)\s+([A-Za-z_]\w*)", src):
        names.add(m.group(1))
    for m in re.finditer(r"\btypedef\b[^;{]*?\b([A-Za-z_]\w*)\s*;", src):
        names.add(m.group(1))
    return names


def analyze_function(src: str, fn_start: int, fn_end: int, typenames: set[str] | None = None) -> Analysis:
    """*fn_start..fn_end* = span of the whole definition (signature .. closing brace)."""
    # locate outer body braces, skipping comments in the signature
    stoks = tokenize(src, fn_start, fn_end)
    ob = next((k for k, t in enumerate(stoks) if t.text == "{" and t.kind == "op"), None)
    if ob is None:
        raise ParseError("no body")
    sig = src[fn_start:stoks[ob].start]
    params = _param_names(sig)
    body_lo = stoks[ob].end
    # closing brace: last '}' token
    cb = max(k for k, t in enumerate(stoks) if t.text == "}")
    body_hi = stoks[cb].start
    toks = tokenize(src, body_lo, body_hi)
    tn = set(typenames) if typenames is not None else gather_typenames(src)
    # first pass with params only as values; locals discovered from decls
    values = set(params)
    body = parse_body(toks, 0, len(toks), tn, values)
    locs: list[str] = []

    def collect(ss: list[Stmt]):
        for s in ss:
            locs.extend(s.decl_names)
            collect(s.kids)
    collect(body)
    values |= set(locs)
    body = parse_body(toks, 0, len(toks), tn - values, values)
    addr = set()
    for k in range(len(toks) - 1):
        if toks[k].text == "&" and toks[k + 1].kind == "id" and toks[k + 1].text in values:
            prev = toks[k - 1] if k else None
            if prev is None or prev.kind == "op" and prev.text not in (")", "]"):
                addr.add(toks[k + 1].text)
    return Analysis(src, fn_start, fn_end, toks, body, params, locs, addr, tn - values)

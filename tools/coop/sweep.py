#!/usr/bin/env python3
"""Search the open functions for small source edits that bring them closer to retail.

    .venv/bin/python3 tools/coop/sweep.py list [REGEX]               open functions with their distance
    .venv/bin/python3 tools/coop/sweep.py run [REGEX] [-j 4]         search them, smallest first
    .venv/bin/python3 tools/coop/sweep.py report [--min-gain 0.5]    what the runs found
    .venv/bin/python3 tools/coop/sweep.py control SPEC.json          undo known fixes and see whether they are found again

REGEX is matched against "unit symbol". Results go to --out (a .jsonl file outside the tree); a function whose
source, unit and tool are unchanged is not searched again, so an interrupted run is simply started again.
To stop a run send SIGTERM to its process id, printed at the start; it ends its own process group and nothing else.

How it works. Every edit is applied to a copy of the function under another name, and many copies are compiled in
one run of the compiler behind the unchanged original (the headers take most of the compile time). The unchanged
copy must give the original's code, otherwise, and for constructors, destructors and operators, each variant is
compiled on its own. First all single edits are measured, then pairs and triples of those that change the code,
then the search starts again from the best result, until nothing improves or the time is up.
The best variant is compiled once more alone, in the function's own place.

``rows`` is the instruction distance of variants.py (0 = same code). A result is a LEAD, not source:
 - the kinds in PROBE_ONLY (a value through an identity inline, a statement block moved into a new inline function,
   ``__typeof__`` locals) say what is different, not how it was written. They never go into a patch;
 - with rows left, nothing checks that a variant still does the same thing;
 - relocation targets are not part of ``rows``; ``reloc`` lists those that differ. hexdiff decides.

Controls (JSON): [{"unit": ..., "symbol": ..., "kind": ..., "replace": [["text now", "text before the fix"], ...]}]
"""
from __future__ import annotations

import argparse
import hashlib
import itertools
import json
import os
import pickle
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from concurrent.futures.process import BrokenProcessPool
from dataclasses import dataclass, field
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(TOOLS))

from tools.coop import probe, variants  # noqa: E402
from tools.coop.lib import cmini  # noqa: E402
from tools.coop.lib.cmini import ParseError  # noqa: E402
from tools.coop.regalloc_permute import FnModel, Mutation, apply_edits, edits_compatible  # noqa: E402
from tools.coop.regalloc_plan import (_strip_comments_keep_lines, find_function_span, matching_brace,  # noqa: E402
                                        signature_open_brace)  # noqa: E402
from tools.ppc_equivalence.elf_symbols import ElfSymbolError, list_code_functions  # noqa: E402

REPO = variants.REPO
OUT = Path(os.environ.get("XB_SWEEP_OUT", "/tmp/xb/sweep/results.jsonl"))
PRELUDE = ("template <typename T> inline T swValue(T v) { return v; }\n"
           "template <typename T> inline const T& swRef(const T& v) { return v; }\n"
           "template <typename T> inline T swRead(const T* p) { return *p; }\n")        # a load inside the inline, as in a getter: not the same as swValue
PROBE_ONLY = frozenset({"value", "block", "local-out", "expr"})
SCALARS = {"u8": ["int", "u32"], "s8": ["int"], "u16": ["int", "u32", "s16"], "s16": ["int", "u16"], "u32": ["int", "u16", "u8"],
           "s32": ["int", "u32"], "int": ["u32", "u16", "u8", "s16", "s32"], "bool": ["int", "u8"], "BOOL": ["bool", "int"],
           "long": ["int"], "unsigned int": ["int"]}
CPU_LIMIT = 15       # seconds of processor time per compiler run, more for units that need long unchanged
VOLUME = 9000        # instructions per compiler run


# --------------------------------------------------------------------------- edits

@dataclass
class Mut(Mutation):
    helpers: tuple = ()     # ((return type, name, parameters, body), ...): new inline functions


def sha(s: str) -> str:
    return hashlib.sha1(s.encode("utf-8", "surrogateescape")).hexdigest()[:12]


def split_top(s: str) -> list[str]:
    out, d, cur = [], 0, ""
    for c in s:
        d += (c in "([<{") - (c in ")]>}")
        if c == "," and d == 0:
            out.append(cur)
            cur = ""
        else:
            cur += c
    return [x.strip() for x in [*out, cur] if x.strip()]


class Gen(FnModel):
    """Single edits of one function; *src* is the text of the function alone."""

    def __init__(self, src: str, typenames: set[str], getters: dict, helpers: dict, member: bool):
        self.src = src
        self.a = cmini.analyze_function(src, 0, len(src), typenames | cmini.gather_typenames(src))
        self.values = set(self.a.params) | set(self.a.locals)
        self.typenames = self.a.typenames
        self.locus_names = set()
        self._ast = {}
        self.getters, self.inlines, self.member = getters, helpers, member
        self.brace = self.a.toks[0].start if self.a.toks else len(src)
        self.brace = src.rfind("{", 0, self.brace)
        self.types: dict[str, str] = {}
        clash = set()
        for p in split_top(src[src.find("(") + 1:src.rfind(")", 0, self.brace)]):
            m = re.match(r"(.*?)([A-Za-z_]\w*)$", p.split("=")[0].strip(), re.S)
            if m and m[1].strip():
                self.types[m[2]] = m[1].strip()
        self.decls = []         # (stmt, name, type with pointer, name token, init range or None, array)
        for s in self.all_stmts():
            if s.decl_type is None or s.static:
                continue
            for dlo, dhi, name, init in s.declarators:
                k = next(i for i in range(dlo, dhi) if self.a.toks[i].text == name)
                ty = (self.tok_text(*s.decl_type) + self.tok_text(dlo, k)).strip()
                arr = k + 1 < dhi and self.a.toks[k + 1].text == "["
                if name in self.types and self.types[name] != ty:
                    clash.add(name)
                self.types[name] = ty
                self.decls.append((s, name, ty, k, init, arr))
        self.clash = clash
        self.out: list[Mut] = []

    def ast(self, rng):
        if rng not in self._ast:
            try:
                self._ast[rng] = cmini.parse_expr(self.a.toks, rng[0], rng[1], self.typenames, self.values, rng[2], templates=True) if rng[1] > rng[0] else None
            except (ParseError, IndexError, RecursionError):
                self._ast[rng] = None
        return self._ast[rng]

    # -- small helpers
    def add(self, kind, desc, edits, helpers=()):
        self.out.append(Mut(kind, re.sub(r"\s+", " ", desc)[:170], edits, helpers=tuple(helpers)))

    def span(self, lo, hi):
        return self.a.toks[lo].start, self.a.toks[hi - 1].end

    def rep(self, n, new):
        return (*self.span(n.lo, n.hi), new)

    def nodes(self):
        """(node, parent) of every expression that parses."""
        def rec(n, p):
            yield n, p
            for k in n.kids:
                yield from rec(k, n)
        for s in self.all_stmts():
            for rng in s.exprs:
                n = self.ast(rng)
                if n is not None:
                    yield from rec(n, None)

    def uses(self, name, lo=0, hi=None):
        t = self.a.toks
        return [i for i in range(lo, len(t) if hi is None else hi) if t[i].kind == "id" and t[i].text == name
                and (i == 0 or t[i - 1].text not in (".", "->", "::"))]

    def is_read(self, n, p):
        if p is None:
            return True
        if p.kind in ("assign", "post") or p.kind == "pre" and p.op in ("++", "--", "&"):
            return n is not p.kids[0]
        if p.kind == "call":
            return n is not p.kids[0]
        return True

    def single(self, s):
        """The one simple statement of a control body, or None."""
        while s.kind == "block" and len(s.kids) == 1:
            s = s.kids[0]
        return s if s.kind in ("simple", "jump") else None

    def assignment(self, s):
        if s is None or s.kind != "simple":
            return None
        n = self.ast(s.exprs[0])
        return n if n is not None and n.kind == "assign" and n.op == "=" else None

    def negate(self, n):
        while n.kind == "paren":
            n = n.kids[0]
        t = self.node_text(n)
        if n.kind == "pre" and n.op == "!":
            return self.node_text(n.kids[0])
        inv = {"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">"}
        if n.kind == "bin" and n.op in inv:
            return f"{self.node_text(n.kids[0])} {inv[n.op]} {self.node_text(n.kids[1])}"
        return f"!{t}" if n.kind in ("id", "member", "call", "index") else f"!({t})"

    def inner(self, s):
        """Text inside a control body, without its braces."""
        if s.kind == "block":
            a, b = self.span(s.lo, s.hi)
            return self.src[a + 1:b - 1]
        return "\n" + self.tok_text(s.lo, s.hi) + "\n"

    def owner(self, k):
        """(items, index) of the innermost statement list that holds token *k*."""
        best = None
        for items in self.blocks():
            for i, s in enumerate(items):
                if s.lo <= k < s.hi and (best is None or s.hi - s.lo <= best[0][best[1]].hi - best[0][best[1]].lo):
                    best = (items, i)
        return best

    # -- generators
    def g_getter(self):
        whole = {d[4]: d for d in self.decls if d[4] and not d[5] and len(d[0].declarators) == 1}

        def use(n, g, ret, ed):
            self.add("getter", f"{self.node_text(n)} -> {g}()", ed)
            d = whole.get((n.lo, n.hi))
            if d and re.sub(r"\s+(?=[*&])", "", d[2]) != ret:       # the local gets the getter's type
                t = self.a.toks
                self.add("getter", f"{self.node_text(n)} -> {g}(), {d[1]}: {ret}", [(t[d[0].decl_type[0]].start, t[d[3]].start, ret + " "), *ed])

        for n, p in self.nodes():
            if n.kind == "member" or n.kind == "id" and n.name not in self.values:
                name = n.name.split("::")[-1]
                amp = p is not None and p.kind == "pre" and p.op == "&"
                if p is not None and p.kind == "call" and p.kids[0] is n:
                    # the other direction: a getter call written as the member read
                    for mem in self.getters.get("()" + name, ()):
                        if len(p.kids) == 1:
                            self.add("getter", f"{self.node_text(p)} -> {mem}", [(self.a.toks[n.hi - 1].start, self.a.toks[p.hi - 1].end, mem)])
                    continue
                if not self.is_read(n, p) and not amp:
                    continue
                m, chain = n, name          # getters of a.b: the object is what stands before a
                while m.kind == "member" and m.op == "." and m.kids[0].kind in ("member", "id") and not amp:
                    m = m.kids[0]
                    chain = m.name + "." + chain
                    for g, is_ptr, ret in self.getters.get(chain, ()):
                        if not is_ptr:
                            use(n, g, ret, [(self.a.toks[m.hi - 1].start, self.a.toks[n.hi - 1].end, g + "()")])
                for g, is_ptr, ret in self.getters.get(name, ()):
                    if amp and is_ptr:
                        self.add("getter", f"{self.node_text(p)} -> {g}()", [(self.a.toks[p.lo].start, self.a.toks[p.lo].end, ""),
                                                                              (*self.span(n.hi - 1, n.hi), g + "()")])
                    elif not amp and not is_ptr:
                        use(n, g, ret, [(*self.span(n.hi - 1, n.hi), g + "()")])

    def g_value(self):
        for s, name, ty, k, init, arr in self.decls:
            if init is None or arr or self.a.toks[init[0] - 1].text != "=" or self.a.toks[init[0]].text == "{":
                continue
            t = self.tok_text(*init)
            if re.fullmatch(r"-?[\w.]*", t) and (t[0].isdigit() or t[0] == "-" or t in ("NULL", "true", "false")):
                continue
            a, b = self.span(*init)
            bare = re.sub(r"^const (?=[^*]*$)", "", ty)
            f = f"swRef<{bare.rstrip('& ')}>" if ty.endswith("&") else f"swValue<{bare} >"
            self.add("value", f"{name} = inline({t})", [(a, a, f + "("), (b, b, ")")])
            e = self.ast((*init, cmini.PREC_ASSIGN))
            if e is not None and (e.kind in ("member", "index") or e.kind == "id" and e.name not in self.values):
                self.add("value", f"{name} = getter({t})", [(a, a, "swRead(&"), (b, b, ")")])
        for n, p in self.nodes():
            a, b = self.span(n.lo, n.hi)
            if n.kind == "assign" and n.op == "=" and n.kids[0].kind == "id" and n.kids[0].name in self.types:
                r = n.kids[1]
                a, b = self.span(r.lo, r.hi)
                if r.kind != "num":
                    self.add("value", f"{self.node_text(n.kids[0])} = inline({self.node_text(r)})",
                             [(a, a, f"swValue<{self.types[n.kids[0].name]} >("), (b, b, ")")])
            elif n.kind in ("member", "index", "bin", "call", "cast") and self.is_read(n, p) and p is not None and not (
                    p.kind == "member" and n.kind != "call"):
                self.add("value", f"inline({self.node_text(n)})", [(a, a, "swValue("), (b, b, ")")])
                if n.kind in ("member", "index"):
                    self.add("value", f"getter({self.node_text(n)})", [(a, a, "swRead(&"), (b, b, ")")])

    def g_reuse(self):
        t = self.a.toks
        ext = {}
        for d in self.decls:
            own = self.owner(d[3])
            ext[id(d)] = d[0].hi if d[0].kind == "for" else (own[0][-1].hi if own else d[0].hi)
        for x, y in itertools.permutations(self.decls, 2):
            (sx, nx, tx, kx, ix, ax), (sy, ny, ty, ky, iy, ay) = x, y
            if tx != ty or ax or ay or "&" in tx or nx == ny or kx > ky or len(sx.declarators) > 1 or len(sy.declarators) > 1:
                continue
            if tx.startswith("const ") and "*" not in tx or ix is not None and t[ix[0] - 1].text != "=" or iy is not None and t[iy[0] - 1].text != "=":
                continue
            end = ext[id(y)]
            ren = [(*self.span(u, u + 1), nx) for u in self.uses(ny, ky + 1, end)]
            head = (t[sy.decl_type[0]].start, t[ky].end, nx if iy is not None or sy.kind == "for" else "")
            if sy.kind == "for" and iy is None:
                continue
            if ky < ext[id(x)] and sx.kind != "for":
                if not self.uses(nx, ky, end):
                    self.add("reuse", f"{nx} also holds {ny}", [head, *ren])
            elif ky >= ext[id(x)] and nx not in [d[1] for d in self.decls if d is not x]:
                top = self.brace + 1
                hx = (t[sx.decl_type[0]].start, t[kx].end, nx if ix is not None or sx.kind == "for" else "")
                self.add("reuse", f"one {nx} at the top for {nx} and {ny}", [(top, top, f"\n    {tx} {nx};"), hx, head, *ren])
        for d in self.decls:
            s, name, ty, k, init, arr = d
            if arr or "&" in ty or ty.startswith("const ") and "*" not in ty or len(s.declarators) > 1:
                continue
            own = self.owner(k)
            if own is None or s.kind == "for":
                continue
            items, i = own
            for o in self.all_stmts():      # an assignment further in, whose value is not used outside its block
                n = self.assignment(o) if o.lo > s.hi else None
                if n is None or any(o is q for q in items) or n.kids[0].kind != "id" or n.kids[0].name != name:
                    continue
                q = self.owner(n.lo)
                end = q[0][-1].hi
                if o not in q[0] or self.uses(name, end):
                    continue
                ren = [(*self.span(u, u + 1), name + "_2") for u in self.uses(name, n.kids[1].hi, end)]
                self.add("split", f"new variable in the block of {self.tok_text(o.lo, o.hi)}", [(*self.span(n.lo, n.lo + 1), f"{ty} {name}_2"), *ren])
                for w in [w for w in items if w.lo <= o.lo][:10]:
                    top = self.a.toks[w.lo].start
                    self.add("split", f"new variable, declared before {self.tok_text(w.lo, min(w.hi, w.lo + 6))}, for {self.tok_text(o.lo, o.hi)}", [(top, top, f"{ty} {name}_2;\n    "), (*self.span(n.lo, n.lo + 1), name + "_2"), *ren])
            for o in items[i + 1:]:     # a later plain assignment starts a new variable
                n = self.assignment(o)
                if n is not None and n.kids[0].kind == "id" and n.kids[0].name == name and not self.uses(name, n.kids[1].lo, n.kids[1].hi):
                    end = items[-1].hi
                    self.add("split", f"new variable at {self.tok_text(o.lo, o.hi)}",
                             [(*self.span(n.lo, n.lo + 1), f"{ty} {name}_2"), *[(*self.span(u, u + 1), name + "_2") for u in self.uses(name, n.kids[1].hi, end)]])
            e = self.ast((*init, cmini.PREC_ASSIGN)) if init else None
            while e is not None and e.kind == "paren":
                e = e.kids[0]
            if e is not None and e.kind == "bin" and e.op not in ("&&", "||", "==", "!=", "<", ">", "<=", ">="):
                x, y = e.kids
                a, b = self.span(*init)
                self.add("twice", f"{name} assigned twice: {self.node_text(e)}", [(a, b, f"{self.node_text(x)}; {name} = {name} {e.op} {self._wrap(y, 99, True)}")])
                if e.op in "+*&|^":
                    self.add("twice", f"{name} assigned twice, other half first: {self.node_text(e)}",
                             [(a, b, f"{self.node_text(y)}; {name} = {self._wrap(x, 99, True)} {e.op} {name}")])

    def g_order(self):
        for m in [*self.gen_moves(6), *self.gen_declorder(), *self.gen_sink(), *self.gen_hoist(5)]:
            self.add("order", m.desc, m.edits)
        # to the top of the function, at every place of the declarations there
        t = self.a.toks
        lead = []
        for s in self.a.body:
            if s.kind != "decl":
                break
            lead.append(s)
        places = [t[s.lo].start for s in lead[:8]]
        first = self.a.body[len(lead)] if len(lead) < len(self.a.body) else None
        if first is not None:
            places.append(t[first.lo].start)
        names = Counter(d[1] for d in self.decls)
        for s, name, ty, k, init, arr in self.decls:
            if arr or names[name] > 1 or "&" in ty or "const" in ty and "*" not in ty or len(s.declarators) > 1 or init is not None and t[init[0] - 1].text != "=":
                continue
            if s.kind == "for" and init is None:
                continue
            for items in self.blocks():     # in the blocks around it, before the statement that holds it
                if not items or not items[0].lo <= s.lo < items[-1].hi or items[0].lo and t[items[0].lo - 1].text != "{":
                    continue
                for o in [o for o in items if o.lo < s.lo][-8:]:
                    p = t[o.lo].start
                    self.add("order", f"declare {name} before {self.tok_text(o.lo, min(o.hi, o.lo + 8))}",
                             [(p, p, f"{ty} {name};\n    "), (t[s.decl_type[0]].start, t[k].end, name if init is not None else "")])
            for i, p in enumerate(places):
                if p > t[s.lo].start or p == t[s.lo].start and init is None:
                    continue
                self.add("order", f"declare {name} at the top, place {i}", [(p, p, f"{ty} {name};\n    "), (t[s.decl_type[0]].start, t[k].end, name if init is not None else "")])

    def g_const(self):
        for s, name, ty, k, init, arr in self.decls:
            if ("*" in ty or "&" in ty) and len(s.declarators) == 1:
                a = self.a.toks[s.decl_type[0]].start
                if ty.startswith("const "):
                    self.add("const", f"{name}: no const", [(a, a + 6, "")])
                else:
                    self.add("const", f"{name}: const", [(a, a, "const ")])
        lo = self.src.find("(") + 1
        for m in re.finditer(r"(?:^|,)\s*([^,()]*?[*&]\s*(\w+))\s*(?=,|$)", self.src[lo:self.src.rfind(")", 0, self.brace)]):
            a = lo + m.start(1)
            if m[1].startswith("const "):
                self.add("const", f"parameter {m[2]}: no const", [(a, a + 6, "")])
            else:
                self.add("const", f"parameter {m[2]}: const", [(a, a, "const ")])

    def g_type(self):
        for s, name, ty, k, init, arr in self.decls:
            if ty in SCALARS and len(s.declarators) == 1:
                for new in SCALARS[ty]:
                    self.add("type", f"{name}: {ty} -> {new}", [(*self.span(*s.decl_type), new)])
        lo = self.src.find("(") + 1
        for m in re.finditer(r"(?:^|,)\s*((?:unsigned )?\w+)\s+(\w+)\s*(?=,|$)", self.src[lo:self.src.rfind(")", 0, self.brace)]):
            for new in SCALARS.get(m[1], ()):
                self.add("type", f"parameter {m[2]}: {m[1]} -> {new}", [(lo + m.start(1), lo + m.end(1), new)])
        for n, p in self.nodes():
            if n.kind == "cast":
                e = n.kids[0]
                self.add("type", f"no cast: {self.node_text(n)}", [self.rep(n, self._wrap(e, 99, True))])

    def g_cond(self):
        for items in self.blocks():
            for i, s in enumerate(items):
                nxt = items[i + 1] if i + 1 < len(items) else None
                prv = items[i - 1] if i else None
                if s.kind == "if":
                    c = self.ast(s.exprs[0])
                    if c is None:
                        continue
                    ct = self.node_text(c)
                    A = self.assignment(self.single(s.kids[0]))
                    B = self.assignment(self.single(s.kids[1])) if len(s.kids) > 1 else None
                    if A is not None and B is not None and self.node_text(A.kids[0]) == self.node_text(B.kids[0]):
                        l, x, y = self.node_text(A.kids[0]), self.node_text(A.kids[1]), self.node_text(B.kids[1])
                        sp = self.span(s.lo, s.hi)
                        self.add("cond", f"?: for if ({ct}) {l}", [(*sp, f"{l} = {ct} ? {x} : {y};")])
                        self.add("cond", f"?: with the condition turned for if ({ct}) {l}", [(*sp, f"{l} = {self.negate(c)} ? {y} : {x};")])
                        self.add("cond", f"default first: {l} = {y}", [(*sp, f"{l} = {y}; if ({ct}) {{ {l} = {x}; }}")])
                        self.add("cond", f"default first: {l} = {x}", [(*sp, f"{l} = {x}; if ({self.negate(c)}) {{ {l} = {y}; }}")])
                    if A is not None and len(s.kids) == 1 and prv is not None:
                        l, x = self.node_text(A.kids[0]), self.node_text(A.kids[1])
                        P = self.assignment(prv)
                        y, h = None, ""
                        if P is not None and self.node_text(P.kids[0]) == l:
                            y = self.node_text(P.kids[1])
                        elif prv.kind == "decl" and len(prv.declarators) == 1 and prv.decl_names == [l] and prv.declarators[0][3]:
                            y, h = self.tok_text(*prv.declarators[0][3]), self.types[l] + " " + l + ";\n"
                        if y is not None:
                            sp = (self.a.toks[prv.lo].start, self.a.toks[s.hi - 1].end)
                            self.add("cond", f"if/else for the default of {l}", [(*sp, f"{h}if ({ct}) {{ {l} = {x}; }} else {{ {l} = {y}; }}")])
                            self.add("cond", f"?: for the default of {l}", [(*sp, f"{h}{l} = {ct} ? {x} : {y};")])
                    if len(s.kids) == 2 and s.kids[0].kind == "block" and s.kids[1].kind == "block":
                        self.add("cond", f"branches swapped: if ({ct})", [self.rep(c, self.negate(c)), (*self.span(s.kids[0].lo, s.kids[0].hi), self.tok_text(s.kids[1].lo, s.kids[1].hi)),
                                                                        (*self.span(s.kids[1].lo, s.kids[1].hi), self.tok_text(s.kids[0].lo, s.kids[0].hi))])
                    R = self.single(s.kids[0])
                    if R is not None and R.kind == "jump" and R.exprs and len(s.kids) == 1 and nxt is not None and nxt.kind == "jump" and nxt.exprs:
                        x, y = self.tok_text(*R.exprs[0][:2]), self.tok_text(*nxt.exprs[0][:2])
                        self.add("cond", f"return {ct} ? {x} : {y}", [(self.a.toks[s.lo].start, self.a.toks[nxt.hi - 1].end, f"return {ct} ? {x} : {y};")])
                # ?: written out
                n = self.assignment(s) if s.kind == "simple" else None
                r, h = (n.kids[1], "") if n is not None else (None, "")
                l = self.node_text(n.kids[0]) if n is not None else ""
                if s.kind == "decl" and len(s.declarators) == 1 and s.declarators[0][3] and self.types.get(s.decl_names[0], "&")[-1] != "&":
                    r, l = self.ast((*s.declarators[0][3], cmini.PREC_ASSIGN)), s.decl_names[0]
                    h = self.types[l] + " " + l + ";\n"
                if s.kind == "jump" and s.exprs:
                    r = self.ast(s.exprs[0])
                while r is not None and r.kind == "paren":
                    r = r.kids[0]
                if r is not None and r.kind == "tern" and "const " not in h:
                    c, x, y = (self.node_text(q) for q in r.kids)
                    sp = self.span(s.lo, s.hi)
                    if s.kind == "jump":
                        self.add("cond", f"if for return {c} ?", [(*sp, f"if ({c}) return {x}; return {y};")])
                        self.add("cond", f"if/else for return {c} ?", [(*sp, f"if ({c}) {{ return {x}; }} else {{ return {y}; }}")])
                    else:
                        self.add("cond", f"if/else for {l} = {c} ?", [(*sp, f"{h}if ({c}) {{ {l} = {x}; }} else {{ {l} = {y}; }}")])
                        self.add("cond", f"default first for {l} = {c} ?", [(*sp, f"{h}{l} = {y}; if ({c}) {l} = {x};")])
                    self.add("cond", f"?: turned: {c}", [self.rep(r, f"{self.negate(r.kids[0])} ? {y} : {x}")])
        for n, p in self.nodes():       # truth values
            t = self.node_text(n)
            if n.kind == "bin" and n.op in ("==", "!=") and self.node_text(n.kids[1]) in ("0", "NULL", "nullptr", "false"):
                l = self._wrap(n.kids[0], 99, True)
                self.add("truth", f"{t} -> {'!' if n.op == '==' else ''}{l}", [self.rep(n, ("!" if n.op == "==" else "") + l)])
            elif n.kind == "pre" and n.op == "!":
                self.add("truth", f"{t} -> == 0", [self.rep(n, self._wrap(n.kids[0], 9, False) + " == 0")])
            elif n.kind in ("id", "member", "call", "index", "paren") and (p is None or p.kind == "bin" and p.op in ("&&", "||")):
                own = self.owner(n.lo)
                if own and own[0][own[1]].kind in ("if", "while") or p is not None:
                    self.add("truth", f"{t} -> != 0", [self.rep(n, t + " != 0")])

    def for_parts(self, s):
        t, k, d, parts = self.a.toks, s.lo + 2, 0, []
        start = k
        while k < s.kids[0].lo - 1:
            d += (t[k].text in ("(", "[", "{")) - (t[k].text in (")", "]", "}"))
            if t[k].text == ";" and d == 0:
                parts.append(self.tok_text(start, k))
                start = k + 1
            k += 1
        return [*parts, self.tok_text(start, k)]

    def g_loop(self):
        for items in self.blocks():
            for i, s in enumerate(items):
                prv = items[i - 1] if i else None
                has = lambda w, x=s: any(t.text == w for t in self.a.toks[x.lo:x.hi])
                if s.kind == "for":
                    init, c, st = self.for_parts(s)
                    body, sp = self.inner(s.kids[0]), self.span(s.lo, s.hi)
                    st_ = st.replace(",", ";") + ";" if st else ""
                    if not has("continue"):
                        self.add("loop", f"while for for ({init}; {c})", [(*sp, f"{{ {init}; while ({c or 'true'}) {{ {body} {st_} }} }}")])
                        if c:
                            self.add("loop", f"if + do for for ({init}; {c})", [(*sp, f"{{ {init}; if ({c}) {{ do {{ {body} {st_} }} while ({c}); }} }}")])
                            self.add("loop", f"do for for ({init}; {c})", [(*sp, f"{{ {init}; do {{ {body} {st_} }} while ({c}); }}")])
                    if init and s.decl_names and len(s.declarators) == 1:
                        a, b = self.a.toks[s.lo].start, self.a.toks[s.lo + 1].end
                        self.add("loop", f"{init} before the for", [(a, b, f"{{ {init};\nfor ("), (b, b + self.src[b:].find(";"), ""), (sp[1], sp[1], "}")])
                elif s.kind == "while":
                    c, body, sp = self.tok_text(*s.exprs[0][:2]), s.kids[0], self.span(s.lo, s.hi)
                    self.add("loop", f"if + do for while ({c})", [(*sp, f"if ({c}) {{ do {{ {self.inner(body)} }} while ({c}); }}")])
                    if body.kind == "block" and body.kids and body.kids[-1].kind == "simple" and not has("continue"):
                        last = body.kids[-1]
                        rest = self.src[self.a.toks[body.lo].end:self.a.toks[last.lo].start]
                        st = self.tok_text(last.lo, last.hi - 1)
                        self.add("loop", f"for for while ({c})", [(*sp, f"for (; {c}; {st}) {{ {rest} }}")])
                        if prv is not None and prv.kind in ("simple", "decl"):
                            q = (self.a.toks[prv.lo].start, sp[1])
                            if prv.kind == "simple":
                                self.add("loop", f"for with its start for while ({c})", [(*q, f"for ({self.tok_text(prv.lo, prv.hi - 1)}; {c}; {st}) {{ {rest} }}")])

    def g_nest(self):
        def lists():
            yield self.a.body, "return", not self.returns_value()
            for s in self.all_stmts():
                if s.kind in ("for", "while") and s.kids[0].kind == "block":
                    yield s.kids[0].kids, "continue", True
        for items, word, ok in lists():
            for i, s in enumerate(items):
                if s.kind != "if" or not ok:
                    continue
                c = self.ast(s.exprs[0])
                if c is None:
                    continue
                end = self.a.toks[items[-1].hi - 1].end
                sp = self.span(s.lo, s.hi)
                rest = self.src[sp[1]:end]
                body = s.kids[0].kids if s.kids[0].kind == "block" else [s.kids[0]]
                last = body[-1] if body else None
                if len(s.kids) == 1 and last is not None and last.kind == "jump" and self.tok_text(last.lo, last.hi) == word + ";" and i + 1 < len(items):
                    if len(body) == 1:
                        self.add("nest", f"rest inside if ({self.negate(c)})", [(sp[0], end, f"if ({self.negate(c)}) {{ {rest} }}")])
                    else:
                        cut = self.a.toks[last.lo].start - sp[0]
                        self.add("nest", f"rest in else of if ({self.node_text(c)})", [(sp[0], end, self.src[sp[0]:sp[0] + cut] + f"}} else {{ {rest} }}")])
                if i == len(items) - 1 and len(s.kids) == 1:
                    self.add("nest", f"early {word} for if ({self.node_text(c)})", [(*sp, f"if ({self.negate(c)}) {{ {word}; }}\n{self.inner(s.kids[0])}")])
                if i == len(items) - 1 and len(s.kids) == 2:
                    self.add("nest", f"{word} instead of else: if ({self.node_text(c)})", [(*sp, f"if ({self.node_text(c)}) {{ {self.inner(s.kids[0])} {word}; }}\n{self.inner(s.kids[1])}")])
        for s in self.all_stmts():
            if s.kind == "if" and len(s.kids) == 1:
                c = self.ast(s.exprs[0])
                k = s.kids[0]
                while k.kind == "block" and len(k.kids) == 1:
                    k = k.kids[0]
                if c is not None and k.kind == "if" and len(k.kids) == 1:
                    d = self.ast(k.exprs[0])
                    if d is not None:
                        self.add("nest", f"{self.node_text(c)} && {self.node_text(d)}",
                                 [(*self.span(s.lo, s.hi), f"if ({self._wrap(c, 5, False)} && {self._wrap(d, 5, True)}) {self.tok_text(k.kids[0].lo, k.kids[0].hi)}")])
                if c is not None and c.kind == "bin" and c.op == "&&":
                    x, y = c.kids
                    self.add("nest", f"two ifs for {self.node_text(c)}", [(*self.span(s.lo, s.kids[0].lo), f"if ({self.node_text(x)}) if ({self.node_text(y)}) ")])

    def returns_value(self):
        return not re.search(r"\bvoid\s+[\w:~]*\s*$", self.src[:self.src.find("(")])

    def g_operand(self):
        for m in [*self.gen_commutes(), *self.gen_compound()]:
            self.add("operand", m.desc, m.edits)
        for n, p in self.nodes():
            if n.kind == "bin" and n.op in ("&&", "||"):
                x, y = n.kids
                self.add("operand", f"other order: {self.node_text(n)}", [self.rep(x, self._wrap(y, cmini.BIN_PREC[n.op], False)), self.rep(y, self._wrap(x, cmini.BIN_PREC[n.op], True))])
            if n.kind == "bin" and n.op in ("+", "*", "|", "&") and n.kids[0].kind == "bin" and n.kids[0].op == n.op:
                (a, b), c = n.kids[0].kids, n.kids[1]
                w = lambda q: self._wrap(q, 99, True)
                self.add("operand", f"grouped right: {self.node_text(n)}", [self.rep(n, f"{w(a)} {n.op} ({w(b)} {n.op} {w(c)})")])
                self.add("operand", f"last two swapped: {self.node_text(n)}", [self.rep(n, f"{w(a)} {n.op} {w(c)} {n.op} {w(b)}")])
            if n.kind == "post" or n.kind == "pre" and n.op in ("++", "--"):
                x = self.node_text(n.kids[0])
                self.add("operand", f"{x}: {n.op} on the other side", [self.rep(n, n.op + x if n.kind == "post" else x + n.op)])
            if n.kind == "index":
                x, y = self._wrap(n.kids[0], 99, True), self._wrap(n.kids[1], 12, True)
                if p is not None and p.kind == "pre" and p.op == "&":
                    self.add("operand", f"{x} + {y}", [self.rep(p, f"({x} + {y})")])
                else:
                    self.add("operand", f"*({x} + {y})", [self.rep(n, f"(*({x} + {y}))")])
            if n.kind == "bin" and n.op in ("*", "/", "%") and n.kids[1].kind == "num":
                v = self.node_text(n.kids[1]).rstrip("uU")
                if v.isdigit() and int(v) and int(v) & (int(v) - 1) == 0 and n.op != "%":
                    self.add("operand", f"shift for {self.node_text(n)}", [self.rep(n, f"({self._wrap(n.kids[0], 11, False)} {'<<' if n.op == '*' else '>>'} {int(v).bit_length() - 1})")])

    def g_ref(self):
        t = self.a.toks
        for s, name, ty, k, init, arr in self.decls:
            if arr or init is None or len(s.declarators) > 1 or name in self.clash or s.kind == "for" or t[init[0] - 1].text != "=":
                continue
            us = self.uses(name, k + 1)
            if any(t[u + 1].text in ("++", "--", *cmini.ASSIGN_OPS) for u in us if u + 1 < len(t)):
                if not ty.endswith("&"):
                    continue
            if ty.endswith("*") and ty.count("*") == 1:
                e = self.ast((*init, cmini.PREC_ASSIGN))
                if e is None:
                    continue
                new = self.node_text(e.kids[0]) if e.kind == "pre" and e.op == "&" else f"*{self._wrap(e, 99, True)}"
                ed = [(*self.span(*init), new), (t[s.decl_type[0]].start, t[k].start, ty[:-1].strip() + "& ")]
                for u in us:
                    if u + 1 < len(t) and t[u + 1].text == "->":
                        ed.append((*self.span(u + 1, u + 2), "."))
                    elif t[u - 1].text == "*" and t[u - 2].text in ("=", "(", ",", ";", "{", "}"):
                        ed.append((*self.span(u - 1, u), ""))
                    else:
                        ed.append((*self.span(u, u + 1), f"(&{name})"))
                self.add("ref", f"{name} as reference", ed)
            elif ty.endswith("&"):
                ed = [(t[init[0]].start, t[init[0]].start, "&("), (t[init[1] - 1].end, t[init[1] - 1].end, ")"), (t[s.decl_type[0]].start, t[k].start, ty[:-1].strip() + "* ")]
                for u in us:
                    if u + 1 < len(t) and t[u + 1].text == ".":
                        ed.append((*self.span(u + 1, u + 2), "->"))
                    else:
                        ed.append((*self.span(u, u + 1), f"(*{name})"))
                self.add("ref", f"{name} as pointer", ed)

    def g_locals(self):
        t = self.a.toks
        for s, name, ty, k, init, arr in self.decls:    # in: the value written where it is used
            if arr or init is None or s.kind == "for" or len(s.declarators) > 1 or name in self.clash or t[init[0] - 1].text != "=" or t[init[0]].text == "{":
                continue
            us = self.uses(name, k + 1)
            e = self.ast((*init, cmini.PREC_ASSIGN))
            if e is None or not 1 <= len(us) <= 6 or any(t[u + 1].text in ("++", "--", *cmini.ASSIGN_OPS) or t[u - 1].text in ("++", "--") for u in us):
                continue
            tx = self._wrap(e, 99, True)
            line = self.line_span(s) or self.span(s.lo, s.hi)
            self.add("local-in", f"no local {name} ({len(us)} uses)", [(*line, ""), *[(*self.span(u, u + 1), tx) for u in us]])
            if len(us) > 1:
                self.add("local-in", f"first use of {name} without the local", [(*self.span(us[0], us[0] + 1), tx)])
                self.add("local-in", f"last use of {name} without the local", [(*self.span(us[-1], us[-1] + 1), tx)])
        seen = set()
        for n, p in self.nodes():       # out: a value of its own
            if n.kind not in ("member", "index", "call", "bin", "cast", "pre", "tern") or n.kind == "pre" and n.op in ("++", "--") or p is None or not self.is_read(n, p):
                continue
            if n.kind == "member" and p.kind == "call" and p.kids[0] is n:
                continue
            own = self.owner(n.lo)
            if own is None:
                continue
            items, i = own
            tx = self.node_text(n)
            at = t[items[i].lo].start
            # a bare statement as the body of a control statement has no place for a declaration
            if at in seen or items[i].kind in ("while", "do") or len(items) == 1 and i == 0 and t[items[0].lo - 1].text != "{" and items is not self.a.body:
                continue
            v = "sw" + sha(tx)[:6]
            ed = [(at, at, f"__typeof__({tx}) {v} = {tx};\n    "), self.rep(n, v)]
            self.add("local-out", f"local for {tx}", ed)
            if p.kind in ("bin", "assign") and n.kind == "bin" and n.op in ("==", "!=", "<", ">", "<=", ">=", "&&", "||"):
                self.add("local-out", f"int local for {tx}", [(at, at, f"int {v} = {tx};\n    "), self.rep(n, v)])
            same = [q for q, r in self.nodes() if q.lo > n.lo and q.hi <= items[-1].hi and q.kind == n.kind and self.node_text(q) == tx and self.is_read(q, r)]
            if same:
                ren = [self.rep(q, v) for q in [n, *same]]
                self.add("local-out", f"local for {tx}, {len(same) + 1} uses", [ed[0], *ren])
                load = f"swRead(&{tx}" if n.kind in ("member", "index") else f"swValue({tx}"
                near = [self.rep(q, v) for q in [n, *same] if q.hi <= items[i].hi]
                if 1 < len(near) < len(ren):
                    self.add("local-out", f"local for {tx}, {len(near)} uses in the statement", [ed[0], *near])
                    self.add("local-out", f"local from an inline value for {tx}, {len(near)} uses in the statement", [(at, at, f"__typeof__({tx}) {v} = {load});\n    "), *near])
                self.add("local-out", f"local from an inline value for {tx}, {len(same) + 1} uses", [(at, at, f"__typeof__({tx}) {v} = {load});\n    "), *ren])

    def g_block(self):
        cls = re.search(r"((?:\w+::)*)~?\w+\s*$", self.src[:self.src.find("(")])[1] if self.member else ""
        t = self.a.toks

        def run(items, i, j, what):
            lo, hi = items[i].lo, items[j].hi
            words = {x.text for x in t[lo:hi]}
            if words & {"goto", "static", "case"} or any(s.kind in ("label", "pp") for s in items[i:j + 1]):
                return
            tail = j == len(items) - 1 and items is self.a.body
            if "return" in words and not tail:
                return
            loops = any(s.kind in ("for", "while", "do", "switch") for s in items[i:j + 1])
            if words & {"break", "continue"} and not loops:
                return
            inside = {d[1] for d in self.decls if lo <= d[3] < hi}
            free = [n for n in dict.fromkeys(x.text for x in t[lo:hi]) if n in self.types and n not in inside and self.uses(n, lo, hi)]
            if any(n in self.clash for n in free) or len(free) > 8:
                return
            out = [n for n in inside if self.uses(n, hi)]
            wr = [n for n in free if self.uses(n, hi) and any(u + 1 < len(t) and t[u + 1].text in ("++", "--", *cmini.ASSIGN_OPS) or t[u - 1].text in ("++", "--")
                                                              for u in self.uses(n, lo, hi))]
            if len(out) + len(wr) > 1 or out and wr:
                return
            ps, args = [], []
            for n in free:
                ty = self.types[n]
                if "[" in ty or n in [d[1] for d in self.decls if d[5]]:
                    return
                cls_val = "*" not in ty and "&" not in ty and ty.replace("const ", "") not in SCALARS and ty.replace("const ", "") not in ("f32", "float", "double", "f64")
                ps.append(f"{ty}{'&' if cls_val or n in self.a.addr_taken else ''} {n}")
                args.append(n)
            body = self.src[t[lo].start:t[hi - 1].end]
            name = "swBlock" + sha(body)[:6]
            ret, pre, post = "void", "", ""
            if out:
                ret = self.types[out[0]]
                pre, post = f"{ret} {out[0]} = ", f"\n return {out[0]};"
            elif wr:
                ret = self.types[wr[0]]
                pre, post = f"{wr[0]} = ", f"\n return {wr[0]};"
            elif "return" in words:
                ret = re.sub(r"(?:\w+::)*~?\w+\s*$", "", self.src[:self.src.find("(")]).replace("static ", "").replace("inline ", "").strip()
                pre = "return " if ret != "void" else ""
            if "&" in ret:
                return
            self.add("block", f"{what} as inline function: {self.tok_text(lo, min(hi, lo + 14))}", [(t[lo].start, t[hi - 1].end, f"{pre}{name}_@({', '.join(args)});")],
                     [(ret, name + "_@", ", ".join(ps), body + post, cls)])

        for items in self.blocks():
            for i, s in enumerate(items):
                for n in (1, 2, 3):      # 1: the same statement one inline call deeper
                    if i >= n - 1 and all(q.kind in ("simple", "decl") for q in items[i - n + 1:i + 1]) and (n > 1 or s.exprs):
                        run(items, i - n + 1, i, f"{n} statement{'s' if n > 1 else ''}")
                if s.kind in ("if", "for", "while", "do", "switch"):
                    run(items, i, i, "statement")
                    for back in (1, 2, 3):
                        if i - back >= 0:
                            run(items, i - back, i, f"statement with {back} before it")
                    if s.kind in ("for", "while") and s.kids[0].kind == "block" and len(s.kids[0].kids) > 1:
                        run(s.kids[0].kids, 0, len(s.kids[0].kids) - 1, "loop body")
        n = len(self.a.body)
        for i in range(1, n - 1):
            run(self.a.body, i, n - 1, "rest of the function")
            run(self.a.body, 0, i, "start of the function")

    def g_unblock(self):
        """A call of a small inline function of the same file, written out."""
        for s in self.all_stmts():
            n = self.ast(s.exprs[0]) if s.kind in ("simple", "jump") and s.exprs else None
            if n is None or n.kind != "call" or n.kids[0].kind != "id":
                continue
            h = self.inlines.get(n.kids[0].name.split("::")[-1])
            if h is None:
                continue
            params, body = h
            if len(params) != len(n.kids) - 1 or s.kind == "simple" and re.search(r"\breturn\b", body):
                continue
            pre = "".join(f"{p} = {self.node_text(a)}; " for p, a in zip(params, n.kids[1:]) if re.split(r"\W+", p)[-1] != self.node_text(a))
            self.add("unblock", f"{n.kids[0].name}() written out", [(*self.span(s.lo, s.hi), f"{{ {pre}{body} }}")])

    def generate(self):
        for g in (self.g_getter, self.g_type, self.g_const, self.g_reuse, self.g_ref, self.g_cond, self.g_loop, self.g_nest, self.g_operand,
                  self.g_locals, self.g_order, self.g_value, self.g_unblock, self.g_block):
            try:
                g()
            except (ParseError, IndexError, StopIteration, RecursionError, KeyError, ValueError, TypeError) as exc:
                self.failed = getattr(self, "failed", []) + [f"{g.__name__}: {type(exc).__name__}"]
        seen, by_kind = set(), {}
        for m in self.out:
            key = tuple(sorted(m.edits))
            if key not in seen and edits_compatible(m.edits):
                seen.add(key)
                by_kind.setdefault(m.kind, []).append(m)
        # kinds take turns, so that a time limit cuts all of them alike
        return [m for row in itertools.zip_longest(*by_kind.values()) for m in row if m is not None]


# --------------------------------------------------------------------------- the unit

GETTER = re.compile(r"((?:const )?[\w:]+(?:<[^<>\n]*>)?\s*[*&]*)\s*\b(\w+)\(\)\s*(?:const\s*)?\{\s*return\s*(&?)\s*(?:this->)?([A-Za-z_]\w*(?:\.\w+)*);\s*\}")
_tables: dict = {}


def tables(deps: list[str], src: str) -> tuple[set, dict, dict]:
    """(type names, {member: {(getter, returns address, type)}, '()getter': {member}}, {inline function: (parameters, body)})"""
    types, getters, inlines = set(), {}, {}
    for d in deps:
        if d not in _tables:
            p = Path(d) if d.startswith("/") else REPO / d
            tx = p.read_text(errors="surrogateescape") if p.suffix in (".hpp", ".h", ".inl") and p.is_file() else ""
            _tables[d] = (cmini.gather_typenames(tx), GETTER.findall(tx))
        t, g = _tables[d]
        types |= t
        for ret, name, amp, mem in g:
            getters.setdefault(mem, set()).add((name, bool(amp), re.sub(r"\s+(?=[*&])", "", ret.strip())))
            if not amp:
                getters.setdefault("()" + name, set()).add(mem)
    for ret, name, amp, mem in GETTER.findall(src):
        getters.setdefault(mem, set()).add((name, bool(amp), re.sub(r"\s+(?=[*&])", "", ret.strip())))
    for m in re.finditer(r"^(?:static )?inline [^\n;{}]*?(\w+)\(([^;{}]*)\)\s*(?:const\s*)?\{", src, re.M):
        i, d = m.end(), 1
        while d and i < len(src):
            d += {"{": 1, "}": -1}.get(src[i], 0)
            i += 1
        inlines[m[1]] = (split_top(m[2]), src[m.end():i - 1])
    return types, getters, inlines


def class_of(symbol: str) -> str | None:
    m = re.match(r".+?__(Q(\d))?(?=\d)", symbol)
    if not m:
        return None
    r, names = symbol[m.end():], []
    for _ in range(int(m[2] or 1)):
        n = re.match(r"\d+", r)
        if not n:
            return None
        names.append(r[n.end():n.end() + int(n[0])])
        r = r[n.end() + int(n[0]):]
    return names[-1] if names and "<" not in names[-1] else None


def class_body(text: str, cls: str) -> tuple[int, str] | None:
    """(place of new declarations: the end of the class, where its nested types are known; text after them)"""
    m = re.search(rf"^[ \t]*(class|struct)\s+{re.escape(cls)}\b[^;{{(]*\{{", text, re.M)
    if not m:
        return None
    return matching_brace(_strip_comments_keep_lines(text), m.end() - 1), ""


@dataclass
class State:
    text: str
    helpers: tuple = ()
    way: tuple = ()
    callees: tuple | None = None        # its own form of the functions in ctx["callees"], in the same order


def with_muts(st: State, muts) -> State | None:
    ed = [e for m in muts for e in m.edits]
    if not edits_compatible(ed):
        return None
    return State(apply_edits(st.text, ed), tuple(dict.fromkeys(st.helpers + tuple(h for m in muts for h in m.helpers))), st.way + tuple(f"{m.kind}: {m.desc}" for m in muts),
                 st.callees)


# --------------------------------------------------------------------------- compiling (worker processes)

_ctx: dict = {}


_work: set = set()       # work directories of this run


def own_group() -> None:
    """Put this process, its workers and their compilers in a process group of their own, which ends with it.
    Nothing outside that group is ever signalled."""
    if os.getpgrp() != os.getpid():
        os.setpgid(0, 0)

    def end(*_):
        signal.signal(signal.SIGTERM, signal.SIG_IGN)
        if os.getpgrp() == os.getpid():
            os.killpg(os.getpid(), signal.SIGTERM)
        for d in _work:
            shutil.rmtree(d, ignore_errors=True)
        os._exit(1)
    signal.signal(signal.SIGTERM, end)
    if os.getpriority(os.PRIO_PROCESS, 0) < 15:
        os.setpriority(os.PRIO_PROCESS, 0, 15)


def follow_parent(pid: int) -> None:
    """A worker ends, with its files, when the search is killed."""
    signal.signal(signal.SIGTERM, signal.SIG_DFL)

    def watch():
        while os.getppid() == pid:
            time.sleep(2)
        shutil.rmtree(Path(_ctx["dir"]).parent if "dir" in _ctx else "", ignore_errors=True)
        os._exit(1)
    threading.Thread(target=watch, daemon=True).start()


def load_ctx(path: str) -> dict:
    if _ctx.get("path") != path:
        if "dir" in _ctx:
            shutil.rmtree(_ctx["dir"], ignore_errors=True)
        _ctx.clear()
        _ctx.update(pickle.loads(Path(path).read_bytes()), path=path)
        _ctx["dir"] = Path(tempfile.mkdtemp(prefix="w-", dir=Path(path).parent))
        files = {_ctx["file"]: _ctx["src"]}
        if _ctx["header"] and _ctx["header"] != _ctx["file"]:
            files[_ctx["header"]] = _ctx["header_text"]
        variants.build_overlay(_ctx["dir"] / "tree", REPO, files)
        (_ctx["dir"] / "out").mkdir()
    return _ctx


class MachineError(RuntimeError):
    """The machine, not the variant: no process slots, or something killed the compiler. Ends the run."""


def machine_failure(code: int, out: str) -> str:
    """Why this result says nothing about the variant, or ""."""
    if re.search(r"fork|temporarily unavailable|Too many open files|No space left|Cannot allocate", out) and "#   Error:" not in out:
        return out.strip()[-200:]
    if code in (-signal.SIGTERM, -signal.SIGKILL, -signal.SIGHUP, -signal.SIGINT, 128 + signal.SIGTERM, 128 + signal.SIGKILL):
        return f"the compiler was killed ({code})"
    # our time limit and a crash of the compiler belong to the variant; otherwise it always says something
    own = {-signal.SIGXCPU, -signal.SIGSEGV, -signal.SIGABRT, -signal.SIGBUS, -signal.SIGILL, -signal.SIGFPE}
    if code and code not in own | {128 - x for x in own} and "mwcceppc" not in out:
        return f"exit {code} without a message: {out.strip()[-160:]}"
    return ""


def compile_files(c: dict, files: dict[str, str]) -> tuple[Path | None, list[tuple[str, int]]]:
    """(object, [(file, line) of every error])"""
    for f, t in files.items():
        (c["dir"] / "tree" / f).write_bytes(t.encode("utf-8", "surrogateescape"))
    cmd, out = list(c["cmd"]), c["dir"] / "out"
    cmd[cmd.index("-o") + 1] = str(out)
    obj = out / (Path(c["file"]).stem + ".o")
    obj.unlink(missing_ok=True)
    # some variants keep the compiler busy for minutes: a limit in processor time
    for wait in (1, 5, 20, 60, None):
        try:
            p = subprocess.run(["sh", "-c", f'ulimit -t {c.get("cpu", 120)}; exec "$@"', "sh", *cmd], cwd=c["dir"] / "tree",
                               capture_output=True, text=True, errors="replace", check=False)
            why = machine_failure(p.returncode, p.stdout + p.stderr)
        except OSError as exc:
            why = str(exc)
        if not why:
            break
        if wait is None:
            raise MachineError(why)
        time.sleep(wait)
    if p.returncode == 0 and obj.is_file():
        return obj, []
    errs, cur, line = [], "", 0
    for l in (p.stdout + p.stderr).splitlines():
        if m := re.match(r"#\s+(?:File|In|From): (\S+)", l):
            cur = m[1].replace("\\", "/")
        elif m := re.match(r"#\s+(\d+): ", l):
            line = int(m[1])
        elif re.match(r"#\s+Error:", l):
            errs.append((cur, line))
    return None, errs


def fine(a, b) -> int:
    """Differing operands, to order variants with the same number of rows."""
    import difflib
    n = 0
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag == "equal":
            continue
        for x, y in itertools.zip_longest(a[i1:i2], b[j1:j2]):
            if x is None or y is None or x[0] >> 26 != y[0] >> 26:
                n += 4
            else:
                d = x[0] ^ y[0]
                n += sum(bool(d >> s & 31) for s in (21, 16, 11)) + bool(d & 0x7FF)
    return n


def score(c: dict, fn) -> tuple[int, int, str]:
    if fn is None:
        return 10**6, 10**6, ""
    toks, code = variants.tokens(fn)
    h = hashlib.sha1(code + repr([t[1] for t in toks]).encode()).hexdigest()[:16]
    memo = c.setdefault("memo", {})
    if h not in memo:
        r = variants.distance(c["retail"], fn)
        memo[h] = (r, fine(variants.tokens(c["retail"])[0], toks) if r else 0, h)
    return memo[h]


def prelude(c: dict) -> str:
    return PRELUDE if not c["file"].endswith(".c") else ""


def helper_def(h, idx: str) -> str:
    ret, name, params, body, cls = h
    if ret.startswith("template"):
        ret, _, tail = ret.rpartition("> ")
        return f"{ret}> inline {tail} {name.replace('@', idx)}({params}) {{ {body} }}\n"
    return f"inline {ret} {cls}{name.replace('@', idx)}({params}) {{ {body.replace('@', idx)} }}\n"


def helper_decl(h, idx: str, static: bool = False) -> str:
    if h[0].startswith("template"):     # stands outside the class
        return ""
    return re.sub(r"\s+", " ", f"{'static ' if static else ''}inline {h[0]} {h[1].replace('@', idx)}({h[2]});") + "\n"


def assemble(c: dict, items: list[tuple[int, State]]) -> tuple[dict, dict]:
    """The unit with a renamed copy of the function per variant, and who owns which lines."""
    callees = lambda st: c["callees"] if st.callees is None else st.callees
    src, end = c["src"], c["end"]
    head = src[:c["start"]] + prelude(c) + src[c["start"]:end] + "\n"
    line = head.count("\n") + 1
    parts, decls, own = [], [], {}
    inside = c["header"] == c["file"]
    if inside:      # the class stands in the unit: its new lines come first
        cut = c["class_at"][0]
        k = sum(1 + sum(not h[0].startswith("template") for h in st.helpers) + sum(bool(re.search(rf"::{re.escape(n)}\s*\(", x[:x.find("{")])) for n, x in callees(st)) for _, st in items) + 2
        line += k
    pat = re.compile(rf"((?:\w+::)*)({re.escape(c['name'])})(\s*\()")
    if c["header"]:
        at, back = c["class_at"]
        back = back or ""
        h0 = c["header_text"][:at]
        hline = h0.count("\n") + 3
    for i, st in items:
        idx = str(i)
        body = st.text[st.text.find("{"):] if not c["member"] else st.text
        m = pat.search(st.text)
        new = st.text[:m.start(2)] + f"{c['name']}_sw{i}" + st.text[m.end(2):]
        new = re.sub(r"^(\s*)(?:(?:static|inline) )+", r"\1", new)
        copies = []
        for n, d in callees(st):
            copies.append(d)
        for n, _ in callees(st):        # own copies of what only this function calls
            pn = re.compile(rf"(?<![\w.>~]){re.escape(n)}(?=\s*\()")
            new, copies = pn.sub(f"{n}_sw{i}", new), [pn.sub(f"{n}_sw{i}", x) for x in copies]
        text = "".join(helper_def(h, idx) for h in st.helpers) + "".join(x + "\n" for x in copies) + new.replace("_@(", f"_{i}(") + "\n"
        n = text.count("\n")
        for k in range(line, line + n):
            own[c["file"], k] = i
        line += n
        parts.append(text)
        if c["member"]:
            d = "".join(helper_decl(h, idx, c["static"]) for h in st.helpers)
            for x in [*copies, new]:
                sig = re.sub(r"\s+", " ", re.sub(r"//[^\n]*", "", x[:x.find("{")])).strip()
                if re.search(r"(?:\w+::)+~?\w+_sw\d+\s*\(", sig):
                    word = re.search(r"(\w+)_sw\d+\s*\(", sig)[1]
                    st_ = "static " if re.search(rf"\bstatic\b[^;{{}}]*\b{re.escape(word)}\s*\(", c["header_text"]) else ""
                    d += st_ + re.sub(r"(?:\w+::)+(?=\w+_sw\d+\s*\()", "", sig) + ";\n"
            for k in range(hline, hline + d.count("\n")):
                own[c["header"], k] = i
            hline += d.count("\n")
            decls.append(d)
    if inside:
        text = "\npublic:\n" + "".join(decls) + c["class_at"][1]
        if text.count("\n") != k:
            raise ValueError("line count")
        return {c["file"]: head[:cut] + text + head[cut:] + "".join(parts) + src[end:]}, own
    files = {c["file"]: head + "".join(parts) + src[end:]}
    if c["member"]:
        files[c["header"]] = h0 + "\npublic:\n" + "".join(decls) + back + c["header_text"][at:]
    return files, own


def measure(path: str, items: list[tuple[int, State]]) -> list[tuple[int, tuple | None]]:
    c = load_ctx(path)
    res: dict[int, tuple | None] = {}
    if not c["clone"]:
        for i, st in items:
            res[i] = alone(c, st)[0]
        return list(res.items())
    todo = [list(items)]
    while todo:
        part = todo.pop()
        if not part:
            continue
        files, own = assemble(c, part)
        obj, errs = compile_files(c, files)
        if obj is not None:
            fns = {}
            for f in list_code_functions(obj):
                if m := re.search(r"_sw(\d+)(?:__|$)", f.name):
                    if f.name.startswith(c["name"] + "_sw"):
                        fns[int(m[1])] = f
            for i, _ in part:
                res[i] = score(c, fns[i]) if i in fns else None
            continue
        bad = {own.get((f, n)) for f, n in errs} | {own.get((c["file"], n)) for f, n in errs if not f}
        for f, n in errs:       # paths are printed as the compiler saw them
            bad |= {i for (g, k), i in own.items() if k == n and (f.endswith(g) or g.endswith(f))}
        bad.discard(None)
        if bad:
            for i in bad:
                res[i] = None
            todo.append([x for x in part if x[0] not in bad])
        elif len(part) == 1:
            res[part[0][0]] = None
        else:
            todo += [part[:len(part) // 2], part[len(part) // 2:]]
    return list(res.items())


def alone(c: dict, st: State):
    """(score, function) of a variant in the function's own place."""
    helpers = "".join(helper_def(h, "0") for h in st.helpers)
    before, after = c["src"][:c["start"]], c["src"][c["end"]:]
    for (_, old), (_, new) in zip(c["callees"], st.callees or ()):
        if old != new:
            before, after = before.replace(old, new), after.replace(old, new)
    asks = "sw" in st.text or any("sw" in x for _, x in st.callees or ())
    # an edited callee may use the helpers too, and stands further up: they go before the first definition
    at = min([before.find(x) for _, x in st.callees or () if x in before] or [len(before)]) if asks else len(before)
    files = {c["file"]: before[:at] + (prelude(c) if asks else "") + helpers + before[at:] + st.text.replace("_@(", "_0(") + after}
    if c["header"]:
        at, back = c["class_at"]
        extra = "".join(helper_decl(h, "0", c["static"]) for h in st.helpers) if c["member"] else ""
        sig = ""
        if c["clone"] and c["member"]:
            a, b = (re.sub(r"\s+", " ", x[:x.find("{")]).strip() for x in (st.text, c["src"][c["start"]:c["end"]]))
            if a != b:      # changed parameters are an overload
                sig = re.sub(rf"(?:\w+::)+(?={re.escape(c['name'])}\s*\()", "", a) + ";\n"
        new = "\npublic:\n" + extra + sig + back if extra or sig else ""
        if c["header"] == c["file"]:
            files[c["file"]] = files[c["file"]][:at] + new + files[c["file"]][at:]
        else:
            files[c["header"]] = c["header_text"][:at] + new + c["header_text"][at:]
    obj, _ = compile_files(c, files)
    if obj is None:
        return None, None
    fns = {f.name: f for f in list_code_functions(obj)}
    fn = fns.get(c["symbol"]) or next((f for n, f in fns.items() if n not in c["names"] and n.startswith(c["name"] + "__")), None)
    return (score(c, fn), fn) if fn is not None else (None, None)


def slim(path: str, st: State, want: str) -> dict | None:
    """The unit without its other member functions, if that is much faster and leaves this function's code alone."""
    c = load_ctx(path)

    def timed(ctx):
        c.update(ctx)
        t = os.times()
        s, _ = alone(c, st)
        u = os.times()
        return s, u.children_user + u.children_system - t.children_user - t.children_system

    full = {k: c[k] for k in ("src", "start", "end", "header_text")}
    _, slow = timed(full)
    limit = {"cpu": int(CPU_LIMIT + 4 * slow)}
    if slow < 1.0 or not c["clone"]:
        return limit
    src = c["src"]
    clean = _strip_comments_keep_lines(src)
    keep = {n for n, _ in c["callees"]}
    cut = [(a, b) for a, b, k, n in definitions(src, clean) if k and n not in keep and (b <= c["start"] or a >= c["end"])]
    best = limit
    for some in (cut, [x for x in cut if x[0] >= c["end"]]):    # strings are pooled in order, so the functions after this one never matter for them
        text, gone = src, sum(b - a for a, b in some if b <= c["start"])
        for a, b in reversed(some):
            text = text[:a] + text[b:]
        new = dict(src=text, start=c["start"] - gone, end=c["end"] - gone)
        if c["header"] == c["file"]:
            new["header_text"] = text
        s, t = timed(new)
        if s is not None and s[2] == want and t < 0.7 * slow:
            best = {**new, "cpu": int(CPU_LIMIT + 4 * t)}
            break
        c.update(full)
    _ctx["path"] = None         # c was changed
    return best


def confirm(path: str, st: State):
    c = load_ctx(path)
    s, fn = alone(c, st)
    if s is None:
        return None, []
    rel = lambda f: {r.offset & ~3: r.symbol for r in f.relocations}
    a, b = rel(c["retail"]), rel(fn)
    gen = re.compile(r"^(@|lbl_|\.|jumptable_|func_|\d|\.\.\.)|^$")
    return s, sorted({f"{a[o]} / {b[o]}" for o in a.keys() & b.keys() if a[o] != b[o] and not gen.search(a[o]) and not gen.search(b[o])}) if s[0] == 0 else []


# --------------------------------------------------------------------------- search

def spans(src: str, symbol: str) -> list[tuple[int, int]]:
    """Definitions that may be *symbol*'s, of the right class; more than one with overloads."""
    cls = class_of(symbol)
    name = re.sub(r"<.*", "", re.match(r"(__[a-z]+|.+?)(?:__(?=[QF\d])|$)", symbol)[1])
    name = {"__ct": cls, "__dt": f"~{cls}"}.get(name, name)
    out = []
    if cls and name:
        clean = _strip_comments_keep_lines(src)
        for m in re.finditer(rf"(?m)^[^\n;{{}}#]*\b{re.escape(cls)}(?:<[^>\n]*>)?::{re.escape(name)}\s*\(", clean):
            b = signature_open_brace(clean, m.end() - 1)
            if b is not None:
                out.append((m.start(), matching_brace(clean, b) + 1))
    if not out:
        s = find_function_span(src, symbol)
        if s is not None:
            out.append(s[:2])
    return out


def definitions(src: str, clean: str) -> list[tuple[int, int, str, str]]:
    """(start, end, class, name) of the functions defined at the left margin that are not declared inline."""
    out, at = [], 0
    for m in re.finditer(r"(?m)^(?!inline|template|namespace|struct|class|enum|typedef|extern|using|#)[A-Za-z_][^;{}#\n=]*?(?:(\w+)::)?(~?\w+)\s*\(", clean):
        if m.start() >= at and (b := signature_open_brace(clean, m.end() - 1)) is not None:
            at = matching_brace(clean, b) + 1
            out.append((m.start(), at, m[1] or "", m[2]))
    return out


def single_callees(src: str, start: int, end: int, cls: str | None) -> list[tuple[str, str]]:
    """[(name, definition)] of what this function calls and nobody else in the unit does. MWCC (-ipa file) inlines a
    function that is called once whatever its size, and stops when a copy of the caller makes it two."""
    clean = _strip_comments_keep_lines(src)
    defs = [d for d in definitions(src, clean) if d[0] != start and d[2] in ("", cls or "") and not d[3].startswith("~")]

    def calls(n):
        w = rf"(?<![\w~]){re.escape(n)}\s*\("
        return len(re.findall(w, clean)) - sum(d[3] == n for d in definitions(src, clean)) - len(re.findall(rf"(?m)^(?!return)[A-Za-z_][^;{{}}#\n=]*?{w}[^;{{}}]*;", clean))

    todo, out = [clean[start:end]], []
    while todo:
        text = todo.pop()
        for a, b, _, n in defs:
            if n not in [x for x, _ in out] and re.search(rf"(?<![\w.>:~]){re.escape(n)}\s*\(", text) and calls(n) == 1:
                out.append((n, src[a:b]))
                todo.append(clean[a:b])
    return out


def make_ctx(unit: dict, symbol: str, replace=(), nth: int = 0) -> dict | str:
    cmd = probe._compile_command(unit["base_path"])
    f = cmd[cmd.index("-c") + 1]
    cmd[cmd.index("-maxerrors") + 1] = "1000"
    src = (REPO / f).read_bytes().decode("utf-8", "surrogateescape")
    for old, new in replace:
        if src.count(old) != 1:
            return f"text occurs {src.count(old)} times: {old[:60]!r}"
        src = src.replace(old, new)
    found = spans(src, symbol)
    if nth >= len(found):
        return "definition not found"
    span = found[nth]
    retail = {x.name: x for x in list_code_functions(REPO / unit["target_path"])}
    if symbol not in retail:
        return "not a retail symbol"
    text = src[span[0]:span[1]]
    m = re.search(r"((?:[\w<>]+::)*)(~?\w+)\s*\($", text[:text.find("(") + 1])
    cls = class_of(symbol)
    c = dict(cmd=cmd, file=f, src=src, start=span[0], end=span[1], symbol=symbol, retail=retail[symbol], name=m[2] if m else "", member=False, header=None,
             header_text="", class_at=None, clone=bool(m) and not m[2].startswith("~") and "operator" not in text[:text.find("(")] and m[2] != cls,
             names=set(), callees=[], static=False, others=len(found) - nth - 1, deps=variants.ninja_deps(unit["base_path"], REPO))
    c["names"] = {x.name for x in list_code_functions(REPO / unit["base_path"])}
    if cls and m and m[1]:
        c["member"] = True
        mch = {h for inside in variants.precompiled_headers(c["deps"], REPO).values() for h in inside}
        at = class_body(src[:span[0]], cls)
        if at:
            c.update(header=f, header_text=src, class_at=at)
        for d in [] if at else c["deps"]:
            rel = variants._rel(d, REPO)
            p = REPO / rel
            if rel == f or not p.suffix.startswith((".h", ".i")) or not p.is_file():
                continue
            tx = p.read_bytes().decode("utf-8", "surrogateescape")
            at = class_body(tx, cls)
            if at:
                if rel in mch:
                    break
                c.update(header=rel, header_text=tx, class_at=at)
                break
        used = re.findall(r"(?m)^using namespace (?:::)?([\w:]+);", src[:span[0]])
        if used and c["header"] and c["header"] != f:      # the copies are declared in the class with the names of the .cpp file
            tx, line = c["header_text"], "".join(f"using namespace ::{n}; " for n in dict.fromkeys(used))
            k = re.search(rf"^[ \t]*(class|struct)\s+{re.escape(cls)}\b[^;{{(]*\{{", tx, re.M).start()
            c.update(header_text=tx[:k] + line + tx[k:], class_at=(c["class_at"][0] + len(line), c["class_at"][1]))
        if c["header"] is None:
            c["clone"] = False
        else:
            c["static"] = re.search(rf"\bstatic\b[^;{{}}]*\b{re.escape(m[2])}\s*\(", _strip_comments_keep_lines(c["header_text"])) is not None
    return c


class Search:
    def __init__(self, pool, unit: dict, symbol: str, limit: float, jobs: int, replace=(), root: Path | None = None, kinds=None, alone=""):
        self.alone = alone
        self.pool, self.jobs, self.limit, self.symbol, self.kinds = pool, jobs, limit, symbol, kinds
        self.args = unit, symbol, replace
        self.c = make_ctx(*self.args)
        self.t0, self.count, self.errors = time.time(), 0, 0
        self.root = root
        self.seen: dict[str, tuple | None] = {}
        self.hits: list[tuple] = []

    def left(self) -> float:
        return self.limit - (time.time() - self.t0)

    def run_many(self, states: list[State]) -> list[tuple[State, tuple]]:
        todo, out = [], []
        for s in states:
            k = sha(s.text + repr(s.helpers))
            if k not in self.seen:
                self.seen[k] = None
                todo.append((k, s))
        size = 1 if not self.c["clone"] else max(3, min(48, VOLUME // max(40, len(self.c["retail"].code) // 4)))
        chunks = [todo[i:i + size] for i in range(0, len(todo), size)]
        pending, it = {}, iter(chunks)
        while True:
            while len(pending) < self.jobs + 1 and self.left() > 0:
                ch = next(it, None)
                if ch is None:
                    break
                pending[self.pool.submit(measure, str(self.path), [(i, s) for i, (_, s) in enumerate(ch)])] = ch
            if not pending:
                break
            for fu in [x for x in pending if x.done()] or [min(pending, key=lambda x: 0)]:
                ch = pending.pop(fu)
                for i, sc in fu.result():
                    self.count += 1
                    k, s = ch[i]
                    self.seen[k] = sc
                    if sc is None:
                        self.errors += 1
                        continue
                    out.append((s, sc))
                    if sc[0] == 0:
                        self.hits.append(s.way)
        return out

    def result(self) -> dict:
        r = dict(symbol=self.symbol)
        if isinstance(self.c, str):
            return dict(r, status="skipped", note=self.c)
        work = Path(tempfile.mkdtemp(prefix="sweep-", dir=self.root or probe.PROBE_ROOT))
        _work.add(work)
        self.path = work / "ctx"
        self.path.write_bytes(pickle.dumps(self.c))
        try:
            return dict(r, **self.search())
        finally:
            shutil.rmtree(work, ignore_errors=True)

    def setup(self) -> tuple[State, tuple] | dict:
        """Make the fast probe and prove it: (unchanged source, its score), or the result when there is nothing to search."""
        c, nth = self.c, 0
        base = State(c["src"][c["start"]:c["end"]])
        b, _ = self.pool.submit(confirm, str(self.path), base).result()
        if b is None:
            return dict(status="skipped", note="the unchanged source does not compile")
        if b[0] == 0:
            return dict(status="matches")
        self.whole = self.path
        if self.alone == "later" and not c["clone"]:
            return dict(status="deferred", base=b[0], note="needs one compile per variant")
        c.update(self.pool.submit(slim, str(self.path), base, b[2]).result())
        self.path = self.path.with_name("ctx-s")
        self.path.write_bytes(pickle.dumps(c))
        if c["clone"]:
            same = lambda: (dict(self.pool.submit(measure, str(self.path), [(0, base)]).result())[0] or (0, 0, ""))[2] == b[2]
            ok = same()
            while not ok and c["others"]:       # another overload
                nth += 1
                c = self.c = make_ctx(*self.args, nth)
                base = State(c["src"][c["start"]:c["end"]])
                c["cpu"] = 60
                self.path = self.whole = self.path.with_name(f"ctx-{nth}")
                self.path.write_bytes(pickle.dumps(c))
                ok = same()
            if not ok and (own := single_callees(c["src"], c["start"], c["end"], class_of(self.symbol))):
                c["callees"] = own
                self.path = self.path.with_name("ctx-c")
                self.path.write_bytes(pickle.dumps(c))
                ok = same()
            if not ok:
                if nth:
                    return dict(status="skipped", note="overloads: none gives the function's code")
                c["clone"] = False
                if self.alone == "later":
                    return dict(status="deferred", base=b[0], note="needs one compile per variant")
                self.path = self.path.with_name("ctx1")
                self.path.write_bytes(pickle.dumps(c))
        return base, b

    def search(self) -> dict:
        got = self.setup()
        if isinstance(got, dict):
            return got
        (base, b), c = got, self.c
        types, getters, inlines = tables(c["deps"], c["src"])
        cur, cs, singles, notes, rounds = base, b, [], [], 0
        while self.left() > 0 and cs[0]:
            try:
                g = Gen(cur.text, types, getters, inlines, c["member"])
            except (ParseError, IndexError, RecursionError, ValueError, StopIteration) as exc:
                if not rounds:
                    return dict(status="skipped", note=f"parse: {type(exc).__name__} {exc}"[:160], base=b[0])
                break
            muts = [m for m in g.generate() if not self.kinds or m.kind in self.kinds]
            if not rounds:
                notes = getattr(g, "failed", [])
                n_muts = len(muts)
            rounds += 1
            by_id = {}
            states = []
            for m in muts:
                s = with_muts(cur, [m])
                if s is not None:
                    by_id[sha(s.text + repr(s.helpers))] = m
                    states.append(s)
            res = self.run_many(states)
            if rounds == 1:
                singles = sorted(((sc[0], sc[1], s.way[-1]) for s, sc in res if sc[2] != b[2]), key=lambda x: x[:2])[:12]
            effect, neutral = {}, []
            for s, sc in sorted(res, key=lambda x: (x[1][:2], len(x[0].helpers))):
                m = by_id[sha(s.text + repr(s.helpers))]
                if sc[2] == cs[2]:
                    neutral.append(m)
                else:
                    effect.setdefault(sc[2], (m, sc, s))
            best, bs = min([(s, sc) for m, sc, s in effect.values()], key=lambda x: x[1][:2], default=(cur, cs))
            top = [m for m, sc, s in effect.values() if sc[0] <= cs[0] + max(6, cs[0] // 2)][:22]
            if bs[0]:
                pairs = [(with_muts(cur, p), p) for p in itertools.combinations(top, 2)]
                made = {sha(s.text + repr(s.helpers)): p for s, p in pairs if s is not None}
                res = self.run_many([s for s, _ in pairs if s is not None])
                res.sort(key=lambda x: x[1][:2])
                if res and res[0][1][:2] < bs[:2]:
                    best, bs = res[0]
                if bs[0] and bs[0] < cs[0]:
                    beam = [made[sha(s.text + repr(s.helpers))] for s, _ in res[:8]]
                    tri = [with_muts(cur, [*p, m]) for p in beam for m in top if m not in p]
                    res = self.run_many([s for s in tri if s is not None])
                    if res:
                        best, bs = min([*res, (best, bs)], key=lambda x: x[1][:2])
            if bs[:2] < cs[:2]:
                cur, cs = best, bs
                continue
            # nothing improves: edits that change nothing alone, with the few best that do
            order = [m for m in neutral if m.kind in ("order", "type", "const", "reuse", "local-in", "cond", "operand", "ref")]
            pick = [m for m, sc, s in effect.values()][:6]
            pairs = [(m, n) for m in pick for n in order]
            quiet = [m for m in neutral if m.kind == "getter"][:20]     # two getters may only show together
            pairs += [*itertools.combinations(quiet, 2), *((m, n) for m in quiet for n in pick)]
            res = self.run_many([s for s in (with_muts(cur, p) for p in pairs) if s is not None])
            z = min(res, key=lambda x: x[1][:2], default=None)
            if z is None or z[1][:2] >= cs[:2]:
                break
            cur, cs = z
        final, reloc = self.pool.submit(confirm, str(self.whole), cur).result()
        why = [w for w in cur.way if w.split(":")[0] in PROBE_ONLY]
        import difflib
        diff = "".join(difflib.unified_diff(base.text.splitlines(1), cur.text.splitlines(1), "a", "b", n=1))
        return dict(status="hit" if final and final[0] == 0 else "best", base=b[0], best=final[0] if final else cs[0], copies=cs[0], way=list(cur.way), probe_only=bool(why), reloc=reloc,
                    hits=[list(h) for h in sorted(self.hits, key=len)[:12]], n_hits=len(self.hits), singles=singles, edits=n_muts, variants=self.count, errors=self.errors,
                    clone=c["clone"], finished=self.left() > 0, notes=notes, helpers=[helper_def(h, "") for h in cur.helpers], diff=diff[:6000], seconds=round(time.time() - self.t0))


# --------------------------------------------------------------------------- commands

def open_functions(regex: str | None) -> list[tuple[int, dict, str]]:
    from tools.coop import regalloc_permute
    out = []
    for name, u in regalloc_permute.units().items():
        short = name.removeprefix("main/")
        if not short.startswith(("kyoshin/", "monolib/")) or not u.get("base_path") or not u.get("target_path"):
            continue
        t, o = REPO / u["target_path"], REPO / u["base_path"]
        if not t.is_file() or not o.is_file():
            continue
        try:
            ours, theirs = {f.name: f for f in list_code_functions(o)}, list_code_functions(t)
        except ElfSymbolError:      # a unit of variables only
            continue
        for f in theirs:
            if f.name in ours and (d := variants.distance(f, ours[f.name])) and (not regex or re.search(regex, f"{short} {f.name}")):
                out.append((d, u, f.name))
    return sorted(out, key=lambda x: (x[0], x[2]))


def key_of(unit: dict, symbol: str, extra: str = "") -> str:
    cmd = probe._compile_command(unit["base_path"])
    src = (REPO / cmd[cmd.index("-c") + 1]).read_bytes().decode("utf-8", "surrogateescape")
    span = spans(src, symbol)[:1]
    tool = Path(__file__).read_text()
    return sha(repr((unit["name"], symbol, src[span[0][0]:span[0][1]] if span else "", sha(tool), extra)))


def rows_in(path: Path) -> list[dict]:
    return [json.loads(l) for l in path.read_text().splitlines() if l.strip()] if path.is_file() else []


def show(r: dict) -> str:
    if r["status"] in ("skipped", "matches", "deferred"):
        return f"   -         {r['unit']} {r['symbol'][:70]}: {r.get('note', 'matches')}"
    more = "" if r["finished"] else "  (time)"
    return f"{r['base']:>4} -> {r['best']:<4} {r['unit']} {r['symbol'][:70]} [{r['variants']} variants, {r['seconds']} s]{more} :: {'; '.join(r['way'])[:300]}"


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", choices=("list", "run", "report", "control"))
    ap.add_argument("what", nargs="?", help="regular expression on 'unit symbol' (control: the JSON file)")
    ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("--time", type=float, default=240, help="seconds per function (default 240)")
    ap.add_argument("--min", type=int, default=1, help="smallest distance to search")
    ap.add_argument("--max", type=int, default=10**6, help="largest distance to search")
    ap.add_argument("--skip", help="regular expression on 'unit symbol' of functions to leave out")
    ap.add_argument("--alone", choices=("later", "only"), help="functions that need one compile per variant, which is slow: later = leave them "
                    "for another run, only = just those that a run with 'later' left")
    ap.add_argument("--again", type=float, metavar="SHARE", help="only functions whose last search ran out of time or got rid of this share of the rows")
    ap.add_argument("--kinds", help="only these edit kinds, comma separated")
    ap.add_argument("--min-gain", type=float, default=0.5, help="report: share of the rows gone (default 0.5)")
    ap.add_argument("--out", type=Path, default=OUT)
    a = ap.parse_args(argv)
    if a.out.resolve().is_relative_to(REPO):
        raise SystemExit("sweep: --out must be outside the tree")
    kinds = set(a.kinds.split(",")) if a.kinds else None

    if a.command == "list":
        for d, u, s in open_functions(a.what):
            print(f"{d:>5}  {u['name'].removeprefix('main/')} {s}")
        return 0
    if a.command == "report":
        last = {(r["unit"], r["symbol"]): r for r in rows_in(a.out)}
        n = Counter(r["status"] for r in last.values())
        print(f"{len(last)} functions: " + ", ".join(f"{k} {v}" for k, v in n.items()))
        for r in sorted((r for r in last.values() if r["status"] in ("hit", "best")), key=lambda r: (r["best"] / r["base"], r["base"])):
            if r["best"] <= r["base"] * (1 - a.min_gain) and r["best"] < r["base"]:
                print(show(r) + (f"\n        {r['n_hits']} ways, shortest: {r['hits'][0]}" if r["hits"] else "") + ("   relocations: " + ", ".join(r["reloc"]) if r["reloc"] else ""))
        return 0

    own_group()
    a.out.parent.mkdir(parents=True, exist_ok=True)
    probe.PROBE_ROOT.mkdir(parents=True, exist_ok=True)
    if a.command == "control":
        spec = json.loads(Path(a.what).read_text())
        work = [(probe._resolve_unit(x["unit"]), x["symbol"], x["replace"], x.get("kind", "")) for x in spec]
        done = set()
    else:
        work = [(u, s, (), "") for d, u, s in open_functions(a.what) if a.min <= d <= a.max
                and not (a.skip and re.search(a.skip, f"{u['name'].removeprefix('main/')} {s}"))]
        rows = rows_in(a.out)
        done = {r.get("key") for r in rows}
        last = {(r["unit"], r["symbol"]): r for r in rows}
        was = lambda u, s: last.get((u["name"].removeprefix("main/"), s), {})
        if a.alone == "only":
            work = [w for w in work if was(*w[:2]).get("status") == "deferred"]
        if a.again is not None:
            work = [w for w in work if (r := was(*w[:2])).get("status") == "best" and (not r["finished"] or r["best"] <= r["base"] * (1 - a.again))]
    print(f"process id {os.getpid()}", flush=True)
    extra = f"{a.time} {a.kinds}" + (" alone" if a.alone == "only" else "")
    found = 0
    with ProcessPoolExecutor(a.jobs, initializer=follow_parent, initargs=(os.getpid(),)) as pool:
        for unit, symbol, replace, kind in work:
            key = key_of(unit, symbol, extra + repr(replace))
            if key in done:
                continue
            try:
                r = Search(pool, unit, symbol, a.time, a.jobs, replace, kinds=kinds, alone=a.alone or "").result()
            except (MachineError, OSError, BrokenProcessPool) as exc:   # nothing is recorded: the next run does it again
                print(f"stopped at {unit['name']} {symbol}: {type(exc).__name__}: {exc}", flush=True)
                pool.shutdown(wait=False, cancel_futures=True)
                return 1
            except Exception as exc:  # noqa: BLE001 - an unattended run goes on with the next function
                r = dict(symbol=symbol, status="skipped", note=f"{type(exc).__name__}: {exc}"[:300])
            r.update(unit=unit["name"].removeprefix("main/"), key=key, kind=kind, time=time.strftime("%Y-%m-%dT%H:%M:%S"))
            with a.out.open("a") as fh:
                fh.write(json.dumps(r) + "\n")
            found += r["status"] == "hit"
            print((f"{kind:<10}" if kind else "") + show(r), flush=True)
    if a.command == "control":
        print(f"found again: {found} of {len(work)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Source-shaped rewrite variants for trace_triage rows, scored with hexdiff (prototype).

For each register-allocation row in /tmp/xb/triage/results.jsonl, takes the source lines of the
vregs trace.search wants renumbered (trace.realize's defs/uses) and the locals named there, and
generates rewrites that change the order MWCC numbers those values in:

  move-decl    a declaration moved before/after another declaration of the same block
  decl-at-use  `T x; ... x = e;` as `T x = e;` at the assignment (x used only after it, same block)
  hoist-decl   `T x = e;` as `T x;` at the start of the enclosing block and `x = e;` in place
  narrow       a declaration moved into the only inner block that uses it
  widen        a declaration moved out to the start of the function body
  assign-cond  `x = f(..); if (x ...)` as `if ((x = f(..)) ...)`, and the reverse

Each variant is applied alone, the symbol is hexdiffed, and the file is restored byte-for-byte.
Variants that reach 100% are written to /tmp/xb/triage/variants.jsonl with their diff. Nothing is
left in the tree. Diagnostic only: a hit still needs a faithfulness read and the land gate.

Usage: .venv/bin/python3 tools/coop/trace_variants.py [--symbol S ...] [--kinds regalloc-exact,regalloc-partial] [--max-variants 40]
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
KEYWORDS = {"return", "if", "else", "for", "while", "do", "switch", "case", "goto", "break", "continue",
            "delete", "new", "throw", "sizeof", "default", "typedef", "using", "namespace"}
DECL_RE = re.compile(r"^(\s*)((?:const\s+|volatile\s+|register\s+|static\s+|unsigned\s+|signed\s+|struct\s+)*"
                     r"[A-Za-z_][\w:]*(?:\s*<[^;=()]*>)?(?:\s*\*+\s*|\s*&\s*|\s+)(?:const\s*)?\**\s*)"
                     r"([A-Za-z_]\w*)\s*(?:=\s*(.*?))?;\s*(//.*)?$")
ASSIGN_RE = re.compile(r"^(\s*)([A-Za-z_]\w*)\s*=(?!=)\s*(.*);\s*(//.*)?$")


def strip_code(text: str) -> str:
    """Blank comments and string/char literals (keep newlines and offsets)."""
    out = list(text)
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            for k in range(i + 1, min(j, n)):
                if out[k] != "\n":
                    out[k] = " "
            i = j + 1
        else:
            i += 1
    return "".join(out)


class Src:
    def __init__(self, text: str):
        self.text = text
        self.lines = text.split("\n")
        code = strip_code(text)
        self.code_lines = code.split("\n")
        # block structure: for each '{' (line, depth) and its matching '}' line
        self.blocks = []  # (open_line, close_line, depth), 1-based lines
        stack = []
        for ln, l in enumerate(self.code_lines, 1):
            for ch in l:
                if ch == "{":
                    stack.append(ln)
                elif ch == "}" and stack:
                    o = stack.pop()
                    self.blocks.append((o, ln, len(stack)))

    def innermost(self, line: int):
        best = None
        for o, c, d in self.blocks:
            if o < line <= c and (best is None or d > best[2]):
                best = (o, c, d)
        return best

    def function_block(self, line: int):
        cands = [b for b in self.blocks if b[0] <= line <= b[1]]
        cands.sort(key=lambda b: b[2])
        for o, c, d in cands:
            head = " ".join(self.code_lines[max(0, o - 4):o])
            if re.search(r"\b(namespace|class|struct|union|enum)\b[^;{]*\{?\s*$", head.split(";")[-1]) and "(" not in head.split(";")[-1]:
                continue
            if "(" in head:
                return (o, c, d)
        return cands[-1] if cands else None

    def uses(self, name: str, lo: int, hi: int):
        pat = re.compile(r"(?<![\w.>])" + re.escape(name) + r"\b")
        return [ln for ln in range(lo, hi + 1) if pat.search(self.code_lines[ln - 1])]


def decls_in(src: Src, fo: int, fc: int):
    out = []
    for ln in range(fo + 1, fc):
        l = src.code_lines[ln - 1]
        m = DECL_RE.match(l)
        if not m:
            continue
        first = m.group(2).split()[0]
        if first in KEYWORDS or "," in l.split("=")[0] or "(" in l.split("=")[0]:
            continue
        out.append({"line": ln, "indent": m.group(1), "type": m.group(2).rstrip(), "name": m.group(3),
                    "init": m.group(4), "block": src.innermost(ln)})
    return out


def edit(lines, ops):
    """ops: list of (line_index0, kind, payload) applied bottom-up; kind del|ins_before|replace."""
    new = list(lines)
    for i, kind, p in sorted(ops, key=lambda o: (o[0], 0 if o[1] == "replace" else 1), reverse=True):
        if kind == "del":
            del new[i]
        elif kind == "ins_before":
            new[i:i] = p
        elif kind == "replace":
            new[i:i + 1] = p
    return new


def variants(src: Src, focus_lines: set[int], max_n: int):
    if not focus_lines:
        return []
    fb = src.function_block(min(focus_lines))
    if not fb:
        return []
    fo, fc, _ = fb
    decls = decls_in(src, fo, fc)
    names_on_focus = set()
    for ln in focus_lines:
        if fo <= ln <= fc:
            names_on_focus |= set(re.findall(r"[A-Za-z_]\w*", src.code_lines[ln - 1]))
    rel = [d for d in decls if d["name"] in names_on_focus or d["line"] in focus_lines]
    L = src.lines
    out = []

    def add(kind, desc, new_lines):
        if new_lines != L:
            out.append({"kind": kind, "desc": desc, "text": "\n".join(new_lines)})

    for d in rel:
        i = d["line"] - 1
        blk = d["block"]
        same = [e for e in decls if e["block"] == blk and e is not d]
        # move-decl (only declarations without initializer, or with a constant/no-dependency initializer)
        if d["init"] is None or not re.search(r"[A-Za-z_]", d["init"] or ""):
            for e in same:
                for where in ("before", "after"):
                    tgt = e["line"] - 1 + (1 if where == "after" else 0)
                    if tgt in (i, i + 1):
                        continue
                    first_use = min([u for u in src.uses(d["name"], d["line"] + 1, fc)] or [fc])
                    if tgt + 1 > first_use:
                        continue
                    add("move-decl", f"L{d['line']} `{d['name']}` {where} `{e['name']}` (L{e['line']})",
                        edit(L, [(i, "del", None), (tgt, "ins_before", [L[i]])]))
        # decl-at-use
        if d["init"] is None:
            us = src.uses(d["name"], d["line"] + 1, fc)
            if us:
                a = us[0]
                m = ASSIGN_RE.match(src.code_lines[a - 1])
                ab = src.innermost(a)
                if m and m.group(2) == d["name"] and all(ab[0] < u <= ab[1] for u in us):
                    ind = re.match(r"\s*", L[a - 1]).group(0)
                    newl = ind + d["type"] + (" " if not d["type"].endswith("*") else "") + L[a - 1].strip()
                    add("decl-at-use", f"`{d['name']}` declared at its assignment L{a}",
                        edit(L, [(i, "del", None), (a - 1, "replace", [newl])]))
        # hoist-decl: T x = e;  ->  T x; at block start ... x = e; in place
        if d["init"] is not None and blk and d["line"] > blk[0] + 1:
            start = blk[0]  # insert after the '{' line
            decl_line = d["indent"] + d["type"] + (" " if not d["type"].endswith("*") else "") + d["name"] + ";"
            assign = d["indent"] + d["name"] + " = " + d["init"] + ";"
            add("hoist-decl", f"`{d['name']}` declared at block start (L{start + 1}), assigned at L{d['line']}",
                edit(L, [(i, "replace", [assign]), (start, "ins_before", [decl_line])]))
        # narrow: no init, all uses inside one inner block
        if d["init"] is None:
            us = src.uses(d["name"], d["line"] + 1, fc)
            inner = [b for b in src.blocks if blk and blk[0] < b[0] and b[1] < blk[1] and all(b[0] < u <= b[1] for u in us)]
            if us and inner:
                b = max(inner, key=lambda b: b[2])
                ind = re.match(r"\s*", L[b[0]]).group(0) if b[0] < len(L) else d["indent"]
                add("narrow", f"`{d['name']}` moved into block L{b[0]}",
                    edit(L, [(i, "del", None), (b[0], "ins_before", [ind + L[i].strip()])]))
        # widen: move to function body start
        if blk and blk[0] != fo and d["init"] is None:
            ind = re.match(r"\s*", L[fo]).group(0)
            add("widen", f"`{d['name']}` moved to function start",
                edit(L, [(i, "del", None), (fo, "ins_before", [ind + L[i].strip()])]))
    # assign-cond both ways, around focus lines
    for ln in sorted(focus_lines):
        if not (fo < ln < fc) or ln >= len(L):
            continue
        m = ASSIGN_RE.match(src.code_lines[ln - 1])
        if m and "(" in m.group(3):
            nxt = src.code_lines[ln]
            mi = re.match(r"^(\s*)if\s*\(\s*(!?)\s*" + re.escape(m.group(2)) + r"\b(.*)$", nxt)
            if mi:
                expr = L[ln - 1].strip()[:-1]
                rest = L[ln][L[ln].find(m.group(2), L[ln].find("(")) + len(m.group(2)):]
                newif = f"{mi.group(1)}if ({mi.group(2)}({expr}){rest}"
                add("assign-cond", f"L{ln} assignment folded into the if", edit(L, [(ln, "replace", [newif]), (ln - 1, "del", None)]))
        mi = re.match(r"^(\s*)if\s*\(\s*(!?)\(\s*([A-Za-z_]\w*)\s*=(?!=)(.*?)\)(.*)$", src.code_lines[ln - 1])
        if mi:
            ind = mi.group(1)
            raw = L[ln - 1]
            inner = raw[raw.find("(", raw.find("if") + 2) + 1:]
            depth, k = 0, 0
            for k, ch in enumerate(inner):
                if ch == "(":
                    depth += 1
                elif ch == ")":
                    depth -= 1
                    if depth == 0:
                        break
            if inner.lstrip().startswith("!"):
                continue
            assign = inner[1:k].strip()
            cond_rest = inner[k + 1:]
            add("assign-cond", f"L{ln} assignment split out of the if",
                edit(L, [(ln - 1, "replace", [ind + assign + ";", ind + "if (" + mi.group(3) + cond_rest])]))
    # de-duplicate by text
    seen, uniq = set(), []
    for v in out:
        if v["text"] not in seen:
            seen.add(v["text"])
            uniq.append(v)
    return uniq[:max_n]


def hexdiff(unit: str, sym: str) -> dict:
    r = subprocess.run([sys.executable, str(ROOT / "tools/coop/hexdiff.py"), unit, "-s", sym, "--json"],
                       capture_output=True, text=True, cwd=ROOT)
    try:
        return json.loads(r.stdout)
    except json.JSONDecodeError:
        return {"match": None}


def focus_of(rec: dict) -> set[int]:
    lines = set()
    for c in (rec.get("classes") or {}).values():
        for v in c.get("vregs") or []:
            if isinstance(v, dict):
                lines |= set(v.get("defs") or []) | set(v.get("uses") or [])
    return lines


def unified(a: str, b: str, name: str) -> str:
    import difflib
    return "".join(difflib.unified_diff(a.splitlines(True), b.splitlines(True), name, name, n=1))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--results", type=Path, default=Path("/tmp/xb/triage/results.jsonl"))
    ap.add_argument("--out", type=Path, default=Path("/tmp/xb/triage/variants.jsonl"))
    ap.add_argument("--symbol", action="append")
    ap.add_argument("--kinds", default="regalloc-exact,regalloc-partial")
    ap.add_argument("--max-variants", type=int, default=40)
    ap.add_argument("--dry-run", action="store_true", help="Only list variants")
    a = ap.parse_args()
    kinds = set(a.kinds.split(","))
    recs = [json.loads(l) for l in a.results.open()]
    recs = [r for r in recs if r.get("kind") in kinds and (not a.symbol or r["symbol"] in a.symbol)]
    hits = 0
    with a.out.open("a") as fh:
        for n, r in enumerate(recs, 1):
            src_path = ROOT / r["source"]
            orig = src_path.read_bytes()
            text = orig.decode("utf-8", "surrogateescape")
            vs = variants(Src(text), focus_of(r), a.max_variants)
            if a.dry_run:
                print(f"[{n}/{len(recs)}] {r['symbol']}: {len(vs)} variants")
                for v in vs:
                    print("   ", v["kind"], v["desc"])
                continue
            best = None
            try:
                for v in vs:
                    src_path.write_bytes(v["text"].encode("utf-8", "surrogateescape"))
                    h = hexdiff(r["unit"], r["symbol"])
                    mm = h.get("mismatch_count")
                    if h.get("match"):
                        hits += 1
                        fh.write(json.dumps({"symbol": r["symbol"], "unit": r["unit"], "source": r["source"],
                                             "pct": r.get("pct"), "kind": v["kind"], "desc": v["desc"],
                                             "diff": unified(text, v["text"], r["source"])}) + "\n")
                        fh.flush()
                    if mm is not None and (best is None or mm < best[0]):
                        best = (mm, v["kind"], v["desc"], bool(h.get("match")))
            finally:
                src_path.write_bytes(orig)
            print(f"[{n}/{len(recs)}] {r['symbol']}: {len(vs)} variants, best={best}", flush=True)
    print(f"hits: {hits}", flush=True)


if __name__ == "__main__":
    main()

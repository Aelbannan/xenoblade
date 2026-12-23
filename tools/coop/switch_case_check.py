#!/usr/bin/env python3
"""List switches whose case values lead to different code than in retail.

``jump-table-gate`` compares exact block offsets, so it can only judge functions that already
match.  This report works on unmatched functions too: it finds every jump-table switch, turns the
table into ``case value -> block`` and compares retail with ours without using offsets:

* RANGE    the tables cover different case values
* DEFAULT  a value goes to the default block on one side only
* GROUPS   values that share a block in one object do not in the other
* BODY     the block of a value looks like the block of another value in retail
* COUNT    the function has a different number of table switches

A block is described by its instructions without registers.  BODY is a similarity score, so read
the code before changing a label.  Diagnostic only; build first.

    switch_case_check.py [unit suffix ...] [--summary]
"""
from __future__ import annotations

import argparse
import json
import re
import struct
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
MARGIN = 0.25  # how much better another value's block must fit before BODY is reported
RETURN = -4  # a target that only returns (`bgtlr`, or a branch to `blr`)
REG = re.compile(r"\b(?:cr|[rf])\d+\b")


class Obj:
    """The parts of a relocatable object needed here."""

    def __init__(self, path: Path):
        d = self.data = path.read_bytes()
        shoff = struct.unpack_from(">I", d, 0x20)[0]
        entsize, num, _ = struct.unpack_from(">HHH", d, 0x2E)
        self.sh = [struct.unpack_from(">IIIIIIIIII", d, shoff + i * entsize) for i in range(num)]
        self.syms, self.funcs = [], []
        for sh in self.sh:
            if sh[1] != 2:
                continue
            strs = self.sh[sh[6]][4]
            for so in range(sh[4], sh[4] + sh[5], 16):
                n, value, size, info, _o, shndx = struct.unpack_from(">IIIBBH", d, so)
                name = d[strs + n:d.index(b"\0", strs + n)].decode(errors="replace")
                self.syms.append((name, value, shndx))
                if info & 15 == 2 and size:
                    self.funcs.append((name, shndx, value, size))
        self.rel: dict[int, dict[int, tuple[int, int, int]]] = {}
        for sh in self.sh:
            if sh[1] == 4:
                r = self.rel.setdefault(sh[7], {})
                for ro in range(sh[4], sh[4] + sh[5], 12):
                    off, info, add = struct.unpack_from(">IIi", d, ro)
                    r[off] = (info & 255, info >> 8, add)

    def target(self, rel: tuple[int, int, int]) -> tuple[int, int]:
        _n, value, shndx = self.syms[rel[1]]
        return shndx, value + rel[2]


def decode(o: Obj, fn: tuple[str, int, int, int]) -> list[tuple[str, str, tuple | None]]:
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
    _name, sec, start, size = fn
    base = o.sh[sec][4] + start
    rels = o.rel.get(sec, {})
    out = []
    for off in range(0, size, 4):
        word = o.data[base + off:base + off + 4]
        ins = next(md.disasm(word, off), None)
        rel = rels.get(start + off) or rels.get(start + off + 2)
        out.append((ins.mnemonic, ins.op_str, rel) if ins else (word.hex(), "", rel))
    return out


def switches(o: Obj, fn: tuple[str, int, int, int], code: list) -> list[tuple[dict[int, int], int]]:
    """Every table switch as (case value -> block offset, default block offset)."""
    out = []
    for i, (mn, _ops, _r) in enumerate(code):
        if mn != "bctr":
            continue
        lo, default, bound, low, reg = max(0, i - 80), None, None, 0, None
        table = None
        for j in range(i - 1, lo - 1, -1):
            m, ops, rel = code[j]
            if table is None and rel and rel[0] in (4, 6):  # ADDR16_LO / HA
                sec, addr = o.target(rel)
                if (o.rel.get(sec, {}).get(addr) or (0,))[0] == 1:
                    table = (sec, addr)
            if default is None and m in ("bgt", "bgt+", "bgt-"):
                default = int(ops.split(",")[-1].strip(), 0)
            if default is None and m in ("bgtlr", "bgtlr+", "bgtlr-"):
                default = RETURN
            if bound is None and default is not None and m == "cmplwi":
                parts = [p.strip() for p in ops.split(",")]
                bound, reg = int(parts[-1], 0), parts[-2]
                continue
            if bound is not None and m in ("addi", "subi", "addic", "subic") and ops.split(",")[0].strip() == reg:
                v = int(ops.split(",")[-1].strip(), 0)
                low = -v if m.startswith("addi") else v
                break
            if bound is not None and ops.split(",")[0].strip() == reg and not m.startswith(("st", "cmp", "b")):
                break
        if table is None or bound is None or default is None:
            continue
        cases = {}
        for k in range(bound + 1):
            r = o.rel.get(table[0], {}).get(table[1] + 4 * k)
            if r is None or r[0] != 1:
                break
            cases[low + k] = o.target(r)[1] - fn[2]
        if len(cases) == bound + 1:
            exits = lambda t: RETURN if t >= 0 and code[t // 4][0] == "blr" else t
            out.append(({v: exits(t) for v, t in cases.items()}, exits(default)))
    return out


def blocks(o: Obj, code: list, targets: set[int]) -> dict[int, Counter]:
    """Block offset -> its instructions without registers (up to the next block, at most 40)."""
    order = sorted(targets - {RETURN})
    out = {RETURN: Counter({("blr", ""): 1})}
    for a, b in zip(order, order[1:] + [len(code) * 4]):
        c: Counter = Counter()
        for mn, ops, rel in code[a // 4:min(b // 4, a // 4 + 40)]:
            if rel:
                name = o.syms[rel[1]][0]
                c[(mn, "@" if re.match(r"@\d|lbl_|\.\.\.|\.", name) else name)] += 2
            elif mn.startswith("b"):
                c[(mn.rstrip("+-"), "")] += 1
            else:
                c[(mn, REG.sub("r", ops))] += 1
        out[a] = c
    return out


def similarity(a: Counter, b: Counter) -> float:
    return 2 * sum((a & b).values()) / max(1, sum(a.values()) + sum(b.values()))


def ranges(vals) -> str:
    vals, out = sorted(vals), []
    for v in vals:
        if out and v == out[-1][1] + 1:
            out[-1][1] = v
        else:
            out.append([v, v])
    return ",".join(f"{a:#x}" if a == b else f"{a:#x}-{b:#x}" for a, b in out)


def compare(retail: tuple, ours: tuple, rb: dict, ob: dict) -> list[str]:
    (rc, rd), (oc, od) = retail, ours
    notes = []
    if set(rc) != set(oc):
        notes.append(f"RANGE retail {ranges(rc)} ours {ranges(oc)}")
    vals = sorted(set(rc) | set(oc))
    R, O = {v: rc.get(v, rd) for v in vals}, {v: oc.get(v, od) for v in vals}
    diff = [v for v in vals if (R[v] == rd) != (O[v] == od)]
    if diff:
        notes.append("DEFAULT " + " ".join(f"{v:#x}:{'retail' if R[v] == rd else 'ours'}" for v in diff))
    group = lambda m: {frozenset(v for v in vals if m[v] == t) for t in set(m.values())}
    extra = group(R) - group(O)
    if extra and not diff:
        notes.append("GROUPS retail " + " ".join("{" + ranges(g) + "}" for g in sorted(extra, key=min)))
    body = []
    for v in vals:
        if R[v] == rd or O[v] == od:
            continue
        own = similarity(rb[R[v]], ob[O[v]])
        best, w = max((similarity(rb[R[v]], ob[O[x]]), -x) for x in vals if O[x] != od)
        if best - own > MARGIN:
            body.append(f"{v:#x}~{-w:#x} ({own:.2f}<{best:.2f})")
    if body:
        notes.append(f"BODY {len(body)}/{len(vals)}: " + " ".join(body[:12]))
    return notes


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("units", nargs="*", help="unit name suffixes (default: all)")
    ap.add_argument("--summary", action="store_true", help="one line per unit")
    a = ap.parse_args()
    seen = bad = 0
    for u in json.loads((ROOT / "objdiff.json").read_text())["units"]:
        if a.units and not any(u["name"].endswith(s) for s in a.units):
            continue
        t, b = u.get("target_path"), u.get("base_path")
        if not t or not b or not (ROOT / t).is_file() or not (ROOT / b).is_file():
            continue
        ro, oo = Obj(ROOT / t), Obj(ROOT / b)
        ours = {f[0]: f for f in oo.funcs}
        hits = []
        for fn in ro.funcs:
            if fn[0] not in ours:
                continue
            rcode = decode(ro, fn)
            rs = switches(ro, fn, rcode)
            if not rs:
                continue
            ocode = decode(oo, ours[fn[0]])
            os_ = switches(oo, ours[fn[0]], ocode)
            seen += 1
            notes = []
            if len(rs) != len(os_):
                notes.append(f"COUNT retail {len(rs)} ours {len(os_)}")
            else:
                for k, (x, y) in enumerate(zip(rs, os_)):
                    n = compare(x, y, blocks(ro, rcode, {*x[0].values(), x[1]}), blocks(oo, ocode, {*y[0].values(), y[1]}))
                    notes += [f"#{k} {s}" if len(rs) > 1 else s for s in n]
            if notes:
                hits.append((fn[0], notes))
        bad += len(hits)
        if hits and a.summary:
            print(f"{len(hits):3} {u['name']}")
        elif hits:
            print(u["name"])
            for f, notes in hits:
                print("  " + f)
                for n in notes:
                    print("      " + n)
    print(f"{seen} function(s) with table switches in retail, {bad} to look at")
    return 0


if __name__ == "__main__":
    sys.exit(main())

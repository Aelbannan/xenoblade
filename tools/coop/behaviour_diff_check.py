#!/usr/bin/env python3
"""List unmatched functions that do something different from retail, not just use other registers.

A function can sit at 99.9% with "0 structural" differences and still branch to the wrong place or
use a wrong constant, because register swaps and wrong values are counted alike.  This report lines
the two instruction streams up and names the differences no register choice explains:

* BRANCH  a branch leads to another place (usually a brace in the wrong place)
* COND    the condition is reversed or another one
* CALL    another function is called
* CONST   another float or double is loaded from the constant pool
* IMM     another immediate value (compare, mask, load immediate, field offset)

Functions whose streams line up instruction for instruction are exact.  The others are aligned
first and marked ``~``: scheduling can produce false reports there, so they are only listed with
``--aligned``.  Stack offsets and neighbours that only traded places are ignored.  Diagnostic only; build first.

    behaviour_diff_check.py [unit suffix ...] [--aligned] [--summary]
"""
from __future__ import annotations

import argparse
import difflib
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.coop.switch_case_check import Obj, decode  # noqa: E402

REG = re.compile(r"\b(?:cr|[rf])\d+\b")
CALL, POOL = 10, (4, 6, 109)  # R_PPC_REL24; ADDR16_LO, ADDR16_HA, EMB_SDA21
# A comparison and the branch on it may be swapped together ("a < b" / "b > a").
MIRROR = {"blt": "bgt", "bgt": "blt", "ble": "bge", "bge": "ble"}


def is_branch(m: str) -> bool:
    return m[0] == "b" and m not in ("bl", "blr", "bctr", "bctrl", "blrl")


def base_mnemonic(m: str) -> str:
    return m.rstrip("+-")


def key(ins) -> str:
    m = base_mnemonic(ins[0])
    return "bc" if is_branch(m) and m != "b" else m


def dest(ins, index: int) -> int | None:
    try:
        return int(ins[1].split(",")[-1].strip(), 16) // 4
    except ValueError:
        return None


def pool_value(o: Obj, rel, size: int) -> bytes | None:
    sec, value = o.target(rel)
    if not 0 < sec < len(o.sh) or o.sh[sec][1] != 1:
        return None
    return o.data[o.sh[sec][4] + value:o.sh[sec][4] + value + size]


def show(raw: bytes) -> str:
    return "%g" % struct.unpack(">f" if len(raw) == 4 else ">d", raw)[0]


def call_name(o: Obj, rel) -> str:
    return o.syms[rel[1]][0]


def compare(ro: Obj, r: list, oo: Obj, o: list, pairs: dict[int, int]) -> list[str]:
    out: list[str | None] = []
    moved: list[tuple[int, int, str, str]] = []  # (index, position in out, retail, ours)
    for i, j in pairs.items():
        a, b = r[i], o[j]
        ma, mb = base_mnemonic(a[0]), base_mnemonic(b[0])
        at = "+%#x" % (i * 4)
        if is_branch(ma) and is_branch(mb):
            if ma != mb and not (MIRROR.get(ma) == mb and swapped(r, i, o, j)):
                out.append(f"COND {at} {ma} / {mb}")
            ta, tb = dest(a, i), dest(b, j)
            if ta is not None and tb is not None and ta in pairs and pairs[ta] != tb:
                out.append(f"BRANCH {at} to {ta * 4:#x} (ours {pairs[ta] * 4:#x}) / {tb * 4:#x}")
        elif a[2] and b[2]:
            if a[2][0] == b[2][0] == CALL:
                na, nb = call_name(ro, a[2]), call_name(oo, b[2])
                if na != nb and not na.startswith(("_save", "_rest")):
                    out.append(f"CALL {at} {na} / {nb}")
            elif ma in ("lfs", "lfd") and a[2][0] in POOL and b[2][0] in POOL:
                n = 4 if ma == "lfs" else 8
                va, vb = pool_value(ro, a[2], n), pool_value(oo, b[2], n)
                if va and vb and va != vb:
                    moved.append((i, len(out), ma + va.hex(), mb + vb.hex()))
                    out.append(f"CONST {at} {show(va)} / {show(vb)}")
        elif not a[2] and not b[2] and "r1" not in re.findall(r"\br\d+\b", a[1] + " " + b[1]):
            sa, sb = REG.sub("R", a[1]), REG.sub("R", b[1])
            if sa != sb:
                moved.append((i, len(out), ma + sa, mb + sb))
                out.append(f"IMM {at} {ma} {a[1]} / {b[1]}")
    drop_reordered(moved, out)
    return [x for x in out if x]


def drop_reordered(moved: list, out: list) -> None:
    """Forget neighbours that only traded places (same instructions, other order)."""
    group: list = []
    for item in moved + [(1 << 30, 0, "", "")]:
        if group and item[0] - group[-1][0] > 6:
            if sorted(g[2] for g in group) == sorted(g[3] for g in group):
                for g in group:
                    out[g[1]] = None
            group = []
        group.append(item)


def swapped(r: list, i: int, o: list, j: int) -> bool:
    """The compare in front has its operands the other way round."""
    for k in range(1, 8):
        if i < k or j < k:
            return False
        a, b = r[i - k], o[j - k]
        if a[0].startswith(("cmp", "fcmp")) and b[0].startswith(("cmp", "fcmp")):
            return True
    return False


def line_up(r: list, o: list) -> tuple[dict[int, int], bool]:
    ka, kb = [key(x) for x in r], [key(x) for x in o]
    if ka == kb:
        return {i: i for i in range(len(r))}, True
    ka = [k + REG.sub("R", x[1] if not is_branch(base_mnemonic(x[0])) else "") for k, x in zip(ka, r)]
    kb = [k + REG.sub("R", x[1] if not is_branch(base_mnemonic(x[0])) else "") for k, x in zip(kb, o)]
    pairs = {}
    for a, b, n in difflib.SequenceMatcher(None, ka, kb, autojunk=False).get_matching_blocks():
        if n >= 4:
            pairs.update((a + k, b + k) for k in range(n))
    return pairs, False


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("units", nargs="*")
    ap.add_argument("--aligned", action="store_true", help="also functions that had to be aligned first")
    ap.add_argument("--summary", action="store_true", help="one line per function")
    args = ap.parse_args()
    listed = 0
    for unit in json.loads((ROOT / "objdiff.json").read_text())["units"]:
        name = unit["name"].split("/", 1)[-1] if unit["name"].startswith("main/") else unit["name"]
        if args.units and not any(name.endswith(u) for u in args.units):
            continue
        paths = [ROOT / (unit.get(k) or "") for k in ("target_path", "base_path")]
        if not all(p.is_file() for p in paths):
            continue
        ro, oo = Obj(paths[0]), Obj(paths[1])
        ours = {f[0]: f for f in oo.funcs}
        for rf in ro.funcs:
            of = ours.get(rf[0])
            if of is None:
                continue
            r, o = decode(ro, rf), decode(oo, of)
            pairs, exact = line_up(r, o)
            if not exact and not args.aligned:
                continue
            found = compare(ro, r, oo, o, pairs)
            if not found:
                continue
            listed += 1
            kinds = sorted({f.split()[0] for f in found})
            print(f"{name} {rf[0]}: {'' if exact else '~ '}{len(found)} {'/'.join(kinds)}")
            if not args.summary:
                for f in found[:20]:
                    print("    " + f)
    print(f"{listed} functions listed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

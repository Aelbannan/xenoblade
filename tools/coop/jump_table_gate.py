#!/usr/bin/env python3
"""Shrink-only switch jump-table gate (``run.py jump-table-gate``).

hexdiff compares instructions and ``data diff`` compares data bytes, and
neither looks at where a jump table's entries point.  A switch whose blocks
are in retail order but carry the wrong ``case`` labels therefore passes both,
while the game would take the wrong branch.

For every function the report counts as 100% (linked or not) this resolves the
``R_PPC_ADDR32`` entries in ``.data``/``.rodata`` that point inside a function
(jump-table entries) to offsets in that function, in table order, and compares
retail with ours.  The result is checked against
``docs/evidence/jump_table_baseline.json``:

* a wrong function that is not in the baseline -> FAIL

``--ratchet`` rewrites the baseline, but only by removing functions, and it
refuses when anything regressed.  The gate reads existing objects and
``build/us/report.json``, so build first under the lock.

Pure comparison logic lives in module functions, so the tests need no build.
"""
from __future__ import annotations

import json
import os
import struct
import sys
from bisect import bisect_right
from pathlib import Path

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()
BASELINE = ROOT / "docs" / "evidence" / "jump_table_baseline.json"

SHT_SYMTAB, SHT_RELA = 2, 4
STT_FUNC = 2
R_PPC_ADDR32 = 1
TABLE_SECTIONS = (".data", ".rodata")


def jump_tables(path: Path) -> dict[str, list[int]]:
    """Function -> its jump-table targets as offsets into it, in table order."""
    data = Path(path).read_bytes()
    shoff = struct.unpack_from(">I", data, 0x20)[0]
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", data, 0x2E)
    shdrs = [struct.unpack_from(">IIIIIIIIII", data, shoff + i * shentsize) for i in range(shnum)]

    def cstr(base: int, off: int) -> str:
        return data[base + off:data.index(b"\0", base + off)].decode(errors="replace")

    names = [cstr(shdrs[shstrndx][4], sh[0]) for sh in shdrs]
    syms: list[tuple[int, int]] = []  # index -> (value, section)
    funcs: dict[int, list[tuple[int, int, str]]] = {}  # section -> [(start, size, name)]
    for sh in shdrs:
        if sh[1] != SHT_SYMTAB:
            continue
        str_off = shdrs[sh[6]][4]
        for so in range(sh[4], sh[4] + sh[5], 16):
            st_name, value, size, info, _oth, shndx = struct.unpack_from(">IIIBBH", data, so)
            syms.append((value, shndx))
            if info & 0xF == STT_FUNC and st_name:
                funcs.setdefault(shndx, []).append((value, size, cstr(str_off, st_name)))
    for lst in funcs.values():
        lst.sort()

    found: list[tuple[int, int, str, int]] = []
    for sh in shdrs:
        if sh[1] != SHT_RELA or names[sh[7]] not in TABLE_SECTIONS:
            continue
        for ro in range(sh[4], sh[4] + sh[5], 12):
            r_offset, r_info, addend = struct.unpack_from(">IIi", data, ro)
            if r_info & 0xFF != R_PPC_ADDR32:
                continue
            value, shndx = syms[r_info >> 8]
            in_section = funcs.get(shndx)
            if not in_section:
                continue
            target = value + addend
            start, size, name = in_section[bisect_right(in_section, (target, 1 << 32, "")) - 1]
            if start < target < start + size:  # offset 0 is a function pointer, not a case
                found.append((sh[7], r_offset, name, target - start))
    out: dict[str, list[int]] = {}
    for _sec, _off, name, delta in sorted(found):
        out.setdefault(name, []).append(delta)
    return out


def wrong_functions(retail: dict, decomp: dict, matched: set[str]) -> list[str]:
    """Matched functions whose jump tables differ from retail."""
    return sorted(f for f in matched & (set(retail) | set(decomp)) if retail.get(f) != decomp.get(f))


def compare(baseline: dict, current: dict) -> tuple[list[str], list[str]]:
    """(regressions, improvements) of *current* against *baseline* (unit -> functions)."""
    b = {(u, f) for u, fs in baseline.items() for f in fs}
    c = {(u, f) for u, fs in current.items() for f in fs}
    return ([f"wrong switch targets: {u} {f}" for u, f in sorted(c - b)],
            [f"switch targets now match: {u} {f}" for u, f in sorted(b - c)])


def ratchet(baseline: dict, current: dict) -> dict:
    """Shrink-only update: keep only the functions that are still wrong."""
    kept = {u: [f for f in fs if f in current.get(u, [])] for u, fs in baseline.items()}
    return {u: fs for u, fs in kept.items() if fs}


def scan(root: Path = ROOT, verbose: bool = False) -> tuple[dict, int, list[str]]:
    """(unit -> wrong functions, functions with tables audited, units without an object)."""
    paths = {u["name"]: u for u in json.loads((root / "objdiff.json").read_text())["units"]}
    failing: dict[str, list[str]] = {}
    missing: list[str] = []
    audited = 0
    for unit in json.loads((root / "build/us/report.json").read_text())["units"]:
        matched = {f["name"] for f in unit.get("functions", []) if f.get("fuzzy_match_percent", 0) == 100}
        cfg = paths.get(unit["name"], {})
        if not matched or not cfg.get("target_path") or not cfg.get("base_path"):
            continue
        retail_path, decomp_path = root / cfg["target_path"], root / cfg["base_path"]
        if not retail_path.is_file() or not decomp_path.is_file():
            missing.append(unit["name"])
            continue
        retail = jump_tables(retail_path)
        decomp = jump_tables(decomp_path)
        audited += len(matched & set(retail))
        bad = wrong_functions(retail, decomp, matched)
        if bad:
            failing[unit["name"]] = bad
        if verbose:
            for f in bad:
                print(f"{unit['name']} {f}")
                print("    retail", " ".join(f"{v:#x}" for v in retail.get(f, [])))
                print("    ours  ", " ".join(f"{v:#x}" for v in decomp.get(f, [])))
    return failing, audited, missing


def load_baseline(path: Path = BASELINE) -> dict:
    return json.loads(path.read_text())["units"]


def write_baseline(units: dict, path: Path = BASELINE) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    doc = {
        "_comment": "Shrink-only. Functions counted as matched whose switch jump tables send cases to "
                    "the wrong blocks. See tools/coop/jump_table_gate.py.",
        "units": dict(sorted(units.items())),
    }
    path.write_text(json.dumps(doc, indent=1) + "\n")


def gate(do_ratchet: bool = False, init: bool = False, verbose: bool = False) -> int:
    current, audited, missing = scan(ROOT, verbose)
    total = sum(len(v) for v in current.values())
    print(f"jump-table-gate: {audited} matched function(s) with jump tables audited, {total} wrong")
    if init:
        write_baseline(current)
        print(f"jump-table-gate: wrote baseline {BASELINE.relative_to(ROOT)}")
        return 0
    baseline = load_baseline()
    regress, improve = compare(baseline, current)
    for line in improve:
        print(f"  improved: {line}")
    if regress or missing:
        for line in regress:
            print(f"FAIL: {line}", file=sys.stderr)
        if missing:
            print(f"FAIL: {len(missing)} unit(s) without a built object (build first): "
                  + ", ".join(missing[:5]), file=sys.stderr)
        print("  (diagnose: run.py jump-table-gate --verbose; fix the case labels)", file=sys.stderr)
        return 1
    if do_ratchet and improve:
        write_baseline(ratchet(baseline, current))
        print(f"jump-table-gate: ratcheted baseline ({len(improve)} change(s))")
    elif improve:
        print("jump-table-gate: OK; run with --ratchet to lock in the improvements")
    else:
        print("jump-table-gate: OK")
    return 0


if __name__ == "__main__":
    import argparse

    sys.path.insert(0, str(ROOT))
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--ratchet", action="store_true")
    ap.add_argument("--init", action="store_true")
    ap.add_argument("--verbose", action="store_true")
    a = ap.parse_args()
    sys.exit(gate(a.ratchet, a.init, a.verbose))

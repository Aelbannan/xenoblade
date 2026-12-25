#!/usr/bin/env python3
"""Prototype gate (``run.py prototype-gate``): do callers and definition agree?

A C++ symbol does not hold the return type, and an ``extern "C"`` symbol holds
no type at all.  A declaration in a header that says ``int`` for a function
defined as ``bool`` therefore compiles, links and passes hexdiff, and only
breaks on another compiler or ABI (docs/PC_PORT_RISKS.md, group 1).

This is the prototype comparison of ``port_audit.py`` alone: every unit is
compiled to LLVM IR for 32-bit PowerPC, and the type of each definition is
compared with the type every other unit used.  Pointers have one type in the
IR, so only differences the ABI can see count.

* a used type that no definition has -> FAIL; there is no baseline
* units clang cannot parse are not covered and are listed; they do not fail
* no clang that can compile for PowerPC (Apple's cannot) -> skipped, exit 0

The gate reads sources and ``compile_commands.json`` only (about 30 seconds);
the precompiled headers need no build.  IR goes to a temporary directory.
"""
from __future__ import annotations

import subprocess
import sys
import tempfile
from pathlib import Path

if __name__ == "__main__":
    sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.coop import port_audit

ROOT = port_audit.ROOT


def has_powerpc(clang: str) -> bool:
    """True when *clang* runs and was built with the 32-bit PowerPC target."""
    try:
        run = subprocess.run([clang, "--print-targets"], capture_output=True, text=True)
    except OSError:
        return False
    return run.returncode == 0 and any(line.split()[:1] == ["ppc32"] for line in run.stdout.splitlines())


def describe(row: dict) -> str:
    """One line for a mismatch of ``port_audit.compare_protos``."""
    where = ", ".join(row["in"][:3]) + (f" and {len(row['in']) - 3} more" if len(row["in"]) > 3 else "")
    return f"{row['symbol']}: defined {' or '.join(row['defined'])}, used as {row['used']} in {where}"


def gate(clang: str | None = None, verbose: bool = False) -> int:
    clang = clang or port_audit.find_clang()
    if not has_powerpc(clang):
        print(f"prototype-gate: SKIPPED, {clang} cannot compile for PowerPC (brew install llvm)")
        return 0
    if not (ROOT / "compile_commands.json").is_file():
        print("FAIL: no compile_commands.json (run configure.py first)", file=sys.stderr)
        return 1
    with tempfile.TemporaryDirectory(prefix="prototype-gate-") as tmp:
        results = port_audit.compile_all(clang, Path(tmp), wide=False)
    rows = port_audit.compare_protos(results)
    unparsed = [r[0] for r in results if not r[1]]
    print(f"prototype-gate: {len(results) - len(unparsed)} of {len(results)} unit(s) compared, "
          f"{len(rows)} prototype(s) differ")
    if unparsed:
        print(f"  not covered, clang cannot parse them: {len(unparsed)}"
              + (": " + ", ".join(unparsed) if verbose else " (--verbose lists them)"))
    if len(unparsed) == len(results):
        print("FAIL: no unit could be parsed", file=sys.stderr)
        return 1
    for row in rows:
        print(f"FAIL: {describe(row)}", file=sys.stderr)
    if rows:
        print("  (declare each function once, in the header of the unit that defines it)", file=sys.stderr)
        return 1
    print("prototype-gate: OK")
    return 0


if __name__ == "__main__":
    import argparse

    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--clang", help="clang to use (default: Homebrew's LLVM, then PATH)")
    ap.add_argument("--verbose", action="store_true", help="name the units that are not covered")
    args = ap.parse_args()
    sys.exit(gate(args.clang, args.verbose))

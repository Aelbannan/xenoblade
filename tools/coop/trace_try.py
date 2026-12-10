#!/usr/bin/env python3
"""Try trace_triage's realize suggestions for one function against hexdiff, then restore.

For a function in /tmp/xb/triage/results.jsonl, applies each stored trace.realize candidate
(one line-range rewrite at a time), runs hexdiff for the symbol, records mismatch counts, and
always restores the source byte-for-byte. Never leaves an edit behind; prints a table so the
agent can pick a faithful source change (realize's text is a hint, not a final shape).

Usage: .venv/bin/python3 tools/coop/trace_try.py SYMBOL [--results PATH]
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def hexdiff(unit: str, sym: str) -> dict:
    r = subprocess.run([sys.executable, str(ROOT / "tools/coop/hexdiff.py"), unit, "-s", sym, "--json"],
                       capture_output=True, text=True, cwd=ROOT)
    try:
        return json.loads(r.stdout)
    except json.JSONDecodeError:
        return {"match": None, "error": (r.stderr or r.stdout)[-300:]}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("symbol")
    ap.add_argument("--results", type=Path, default=Path("/tmp/xb/triage/results.jsonl"))
    a = ap.parse_args()
    rec = next((json.loads(l) for l in a.results.open() if json.loads(l)["symbol"] == a.symbol), None)
    if not rec:
        sys.exit(f"{a.symbol} not in {a.results}")
    src = ROOT / rec["source"]
    orig = src.read_bytes()
    base = hexdiff(rec["unit"], a.symbol)
    print(f"base: match={base.get('match')} mismatches={base.get('mismatch_count')} size={base.get('decomp_size')}/{base.get('retail_size')}")
    try:
        for cls, c in rec.get("classes", {}).items():
            for name, ch in (c.get("realize_changes") or {}).items():
                lines = orig.decode("utf-8", "surrogateescape").split("\n")
                i = ch["line"] - 1
                before, after = ch["before"], ch["after"]
                if lines[i:i + len(before)] != before:
                    print(f"  {cls} skip (lines moved): {name}")
                    continue
                lines[i:i + len(before)] = after
                src.write_bytes("\n".join(lines).encode("utf-8", "surrogateescape"))
                h = hexdiff(rec["unit"], a.symbol)
                print(f"  {cls} match={h.get('match')} mm={h.get('mismatch_count')} size={h.get('decomp_size')}  {name}")
                src.write_bytes(orig)
    finally:
        src.write_bytes(orig)


if __name__ == "__main__":
    main()

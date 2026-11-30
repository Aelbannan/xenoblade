#!/usr/bin/env python3
"""Checkpoint checks (orchestrator only; no git here).

    .venv/bin/python3 -m tools.coop.land.checkpoint            # build report, compare, run every gate
    .venv/bin/python3 -m tools.coop.land.checkpoint --accept   # after the commit: make this report the baseline

Baseline report: build/us/checkpoints/report_last.json (survives /tmp wipes; build/ is untracked).
Prints one PASS/FAIL line per step and exits non-zero on any FAIL.  A FAIL listed in
KNOWN_FAIL is reported as KNOWN and does not fail the run; keep that list tiny and documented.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import json
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
PY = str(ROOT / ".venv/bin/python3")
REPORT = ROOT / "build/us/report.json"
BASE = ROOT / "build/us/checkpoints/report_last.json"
LOGS = ROOT / "build/us/checkpoints/logs"

# step name -> reason; a FAIL here is expected debt, not a regression
KNOWN_FAIL: dict[str, str] = {
    "faithful": "cp21: approved CtrlPc revert (17->26) and code_804BC9EC.hpp label 1->2",
}

STEPS = [
    ("build", ["./ninja", "-k", "0", "build/us/report.json"]),
    ("link-gate", [PY, "tools/coop/run.py", "link-gate"]),
    ("extab-gate", [PY, "tools/coop/run.py", "extab-gate"]),
    ("text-order-gate", [PY, "tools/coop/run.py", "text-order-gate", "--ratchet"]),
    ("registry", [PY, "tools/coop/registry_check.py"]),
    ("faithful", [PY, "tools/coop/run.py", "faithful", "--ratchet"]),
    ("tests", [PY, "-m", "unittest", "discover", "-s", "tools/coop/tests", "-t", ".", "-q"]),
    ("hazards", [PY, "tools/coop/check_script_hazards.py"]),
]


@dataclass(frozen=True)
class _Fn:
    unit: str
    name: str
    pct: float
    addr: int | None


def _parse_addr(raw: object) -> int | None:
    if raw is None or isinstance(raw, bool):
        return None
    if isinstance(raw, int):
        return raw
    if isinstance(raw, str):
        s = raw.strip()
        if not s:
            return None
        try:
            return int(s, 0)
        except ValueError:
            return None
    return None


def _fn_key(fn: _Fn) -> tuple[str, int | str]:
    if fn.addr is not None:
        return ("addr", fn.addr)
    return ("name", f"{fn.unit}::{fn.name}")


def _fns(path: Path) -> tuple[dict, dict[tuple[str, int | str], _Fn]]:
    d = json.loads(path.read_text())
    fns: dict[tuple[str, int | str], _Fn] = {}
    for u in d.get("units", []):
        unit = u["name"]
        for f in u.get("functions", []):
            raw_pct = f.get("fuzzy_match_percent")
            pct = 0.0 if raw_pct is None else float(raw_pct)
            addr = _parse_addr((f.get("metadata") or {}).get("virtual_address"))
            entry = _Fn(unit=unit, name=f["name"], pct=pct, addr=addr)
            fns[_fn_key(entry)] = entry
    return d.get("measures") or {}, fns


def compare(base: Path, new: Path) -> tuple[bool, list[str]]:
    bm, bf = _fns(base)
    nm, nf = _fns(new)
    info_lines: list[str] = []
    lost_lines: list[str] = []
    ordered = sorted(bf.items(), key=lambda kv: (kv[1].unit, kv[1].name, kv[1].addr if kv[1].addr is not None else -1))
    for k, b in ordered:
        n = nf.get(k)
        if n is not None and b.addr is not None:
            if b.unit != n.unit and b.name != n.name:
                info_lines.append(
                    f"INFO move+rename 0x{b.addr:08x} {b.unit} -> {n.unit}, {b.name} -> {n.name}"
                )
            elif b.name != n.name:
                info_lines.append(f"INFO rename 0x{b.addr:08x} {b.unit}: {b.name} -> {n.name}")
            elif b.unit != n.unit:
                info_lines.append(f"INFO move 0x{b.addr:08x} {b.name}: {b.unit} -> {n.unit}")
        if b.pct == 100.0 and (n is None or n.pct < 100.0):
            addr_tag = f" [0x{b.addr:08x}]" if b.addr is not None else ""
            if n is None:
                lost_lines.append(f"LOST {b.unit}::{b.name}{addr_tag} -> missing")
            elif (n.unit, n.name) != (b.unit, b.name):
                lost_lines.append(f"LOST {b.unit}::{b.name}{addr_tag} -> {n.pct} (now {n.unit}::{n.name})")
            else:
                lost_lines.append(f"LOST {b.unit}::{b.name}{addr_tag} -> {n.pct}")
    lines = [
        f"matched_functions {bm.get('matched_functions')} -> {nm.get('matched_functions')}",
        f"fuzzy {bm.get('fuzzy_match_percent', 0):.2f} -> {nm.get('fuzzy_match_percent', 0):.2f}",
        f"matched_data_percent {bm.get('matched_data_percent', 0):.2f} -> {nm.get('matched_data_percent', 0):.2f}",
    ]
    lines += info_lines
    lines += lost_lines
    return not lost_lines, lines


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--accept", action="store_true", help="copy the current report to the baseline and exit")
    a = ap.parse_args(argv)
    if a.accept:
        BASE.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(REPORT, BASE)
        print(f"baseline <- {REPORT}")
        return 0
    LOGS.mkdir(parents=True, exist_ok=True)
    bad = 0
    for name, cmd in STEPS:
        log = LOGS / f"{name}.log"
        with log.open("w") as fh:
            rc = subprocess.run(cmd, cwd=ROOT, stdout=fh, stderr=subprocess.STDOUT).returncode
        tail = (log.read_text().strip().splitlines() or [""])[-1][:150]
        if rc == 0:
            print(f"PASS  {name:<16} {tail}")
        elif name in KNOWN_FAIL:
            print(f"KNOWN {name:<16} {tail}   [{KNOWN_FAIL[name]}]  log {log}")
        else:
            bad += 1
            print(f"FAIL  {name:<16} rc={rc} {tail}  log {log}")
        if name == "build" and rc != 0:
            break
    if BASE.is_file() and REPORT.is_file():
        ok, lines = compare(BASE, REPORT)
        bad += not ok
        print(("PASS" if ok else "FAIL") + "  report-compare   vs " + str(BASE.relative_to(ROOT)))
        for l in lines:
            print("      " + l)
    else:
        print("NOTE  report-compare   no baseline yet (run --accept after this checkpoint commits)")
    od = (ROOT / "objdiff.json").read_text()
    if "/tmp/xb" in od:
        bad += 1
        print("FAIL  objdiff.json      contains /tmp/xb paths")
    print("CHECKPOINT " + ("OK" if not bad else f"FAILED ({bad})"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

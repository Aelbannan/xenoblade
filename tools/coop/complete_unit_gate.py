#!/usr/bin/env python3
"""Shrink-only gate for the ``Matching`` flag (``run.py complete-unit-gate``).

``Matching`` in ``configure.py`` says a unit is finished and may be linked, and
the report counts it as a complete unit.  Nothing re-checked that claim, so a
unit that was flagged too early, or that later lost a match, stayed "complete".

For every completed unit (objdiff ``metadata.complete``) this records the
reasons the unit would not be promoted today:

* ``fn:NAME``      the report scores the function below 100%
* ``data:SECTION`` the section differs from retail (linked view, as ``data diff``)
* ``size``         ``.text`` does not fit the split (as ``run.py size``)

Exception tables and switch targets have their own gates.  The result is checked
against ``docs/evidence/complete_unit_baseline.json``:

* a reason that is not in the baseline -> FAIL

``--ratchet`` rewrites the baseline, but only by removing reasons, and it
refuses when anything regressed.  The gate reads existing objects and
``build/us/report.json``, so build first under the lock.

Pure comparison logic lives in module functions, so the tests need no build.
"""
from __future__ import annotations

import json
import os
import sys
from pathlib import Path

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()
BASELINE = ROOT / "docs" / "evidence" / "complete_unit_baseline.json"


def open_functions(report_unit: dict) -> list[str]:
    """Functions of a report unit that score below 100%."""
    return sorted(f["name"] for f in report_unit.get("functions", [])
                  if f.get("fuzzy_match_percent", 0) < 100)


def compare(baseline: dict, current: dict) -> tuple[list[str], list[str]]:
    """(regressions, improvements) of *current* against *baseline* (unit -> reasons)."""
    b = {(u, r) for u, rs in baseline.items() for r in rs}
    c = {(u, r) for u, rs in current.items() for r in rs}
    return ([f"marked Matching but not finished: {u} {r}" for u, r in sorted(c - b)],
            [f"resolved: {u} {r}" for u, r in sorted(b - c)])


def ratchet(baseline: dict, current: dict) -> dict:
    """Shrink-only update: keep only the reasons that still hold."""
    kept = {u: [r for r in rs if r in current.get(u, [])] for u, rs in baseline.items()}
    return {u: rs for u, rs in kept.items() if rs}


def scan(root: Path = ROOT, region: str = "us") -> tuple[dict, int, list[str]]:
    """(unit -> reasons, units audited, units without a built object)."""
    from tools.coop.extab_gate import completed_units
    from tools.coop.lib.data_match import check_data_sections, has_data_sections
    from tools.coop.lib.object_size import check_object_size
    from tools.coop.lib.weak_dedup import linked_view

    report = {u["name"]: u for u in json.loads((root / "build/us/report.json").read_text())["units"]}
    failing: dict[str, list[str]] = {}
    missing: list[str] = []
    audited = 0
    for unit in completed_units(root):
        name = unit["name"]
        retail, decomp = root / unit["target_path"], root / unit["base_path"]
        if not retail.is_file() or not decomp.is_file():
            missing.append(name)
            continue
        audited += 1
        reasons = [f"fn:{f}" for f in open_functions(report.get(name, {}))]
        if has_data_sections(decomp) or has_data_sections(retail):
            view = linked_view(decomp, root, region, name).path
            reasons += [f"data:{s.name}" for s in check_data_sections(retail, view).sections if not s.ok]
        size = check_object_size(project_root=root, region=region, unit_hint=name,
                                 retail_object=retail, decomp_object=decomp)
        if not size.ok:
            reasons.append("size")
        if reasons:
            failing[name] = reasons
    return failing, audited, missing


def load_baseline(path: Path = BASELINE) -> dict:
    return json.loads(path.read_text())["units"]


def write_baseline(units: dict, path: Path = BASELINE) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    doc = {
        "_comment": "Shrink-only. Units marked Matching that would not pass promotion today, with the "
                    "reasons. See tools/coop/complete_unit_gate.py.",
        "units": dict(sorted(units.items())),
    }
    path.write_text(json.dumps(doc, indent=1) + "\n")


def gate(region: str = "us", do_ratchet: bool = False, init: bool = False) -> int:
    current, audited, missing = scan(ROOT, region)
    print(f"complete-unit-gate: {audited} unit(s) marked Matching audited, {len(current)} not finished")
    if init:
        write_baseline(current)
        print(f"complete-unit-gate: wrote baseline {BASELINE.relative_to(ROOT)}")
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
        print("  (fix the unit, or mark it NonMatching in configure.py)", file=sys.stderr)
        return 1
    if do_ratchet and improve:
        write_baseline(ratchet(baseline, current))
        print(f"complete-unit-gate: ratcheted baseline ({len(improve)} change(s))")
    elif improve:
        print("complete-unit-gate: OK; run with --ratchet to lock in the improvements")
    else:
        print("complete-unit-gate: OK")
    return 0


if __name__ == "__main__":
    import argparse

    sys.path.insert(0, str(ROOT))
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--region", default="us")
    ap.add_argument("--ratchet", action="store_true")
    ap.add_argument("--init", action="store_true")
    a = ap.parse_args()
    sys.exit(gate(a.region, a.ratchet, a.init))

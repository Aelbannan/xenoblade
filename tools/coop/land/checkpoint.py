#!/usr/bin/env python3
"""Checkpoint checks (orchestrator only; no git here).

    .venv/bin/python3 -m tools.coop.land.checkpoint            # build report, compare, run every gate
    .venv/bin/python3 -m tools.coop.land.checkpoint --accept   # after the commit: make this report the baseline
    .venv/bin/python3 -m tools.coop.land.checkpoint --isolated [--accept]
        # measure .scratch/landtree synced to the ledgered state, so unledgered (foreign/dirty)
        # edits in the main tree are invisible; baselines stay in the main tree's build/us/checkpoints

Baseline report: build/us/checkpoints/report_last.json (survives /tmp wipes; build/ is untracked).
Prints one PASS/FAIL line per step and exits non-zero on any FAIL.  A FAIL listed in
KNOWN_FAIL is reported as KNOWN and does not fail the run; keep that list tiny and documented.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import json
import shutil
import os
import subprocess
import time
import sys
from pathlib import Path

# XB_CHECKPOINT_ROOT: run against another checkout (e.g. .scratch/landtree, whose tools/coop/land
# is a symlink back here) so lanes' in-flight edits in the main tree are not measured.
MAIN_ROOT = Path(__file__).resolve().parents[3]
ROOT = Path(os.environ.get("XB_CHECKPOINT_ROOT") or MAIN_ROOT).resolve()
PY = str(ROOT / ".venv/bin/python3")
REPORT = ROOT / "build/us/report.json"
BASE = ROOT / "build/us/checkpoints/report_last.json"
SDATA2_BASE = ROOT / "build/us/checkpoints/sdata2_prefix_last.json"
LOGS = ROOT / "build/us/checkpoints/logs"
#: Relative: every step runs in ROOT.
CREDIT = "build/us/report_padcredit.json"
# Steps that should see ROOT via XB_REPO_ROOT (tools/ in the landtree are symlinks back to the
# main tree, so the scripts' own __file__ would resolve there).  Unit tests build their own
# fixtures and run against the tools checkout.
NO_REPO_ROOT_STEPS = ("tests",)


def _set_root(root: Path, base_root: Path) -> None:
    """Point the module paths at *root* (measured tree); baselines live under *base_root*."""
    global ROOT, REPORT, BASE, SDATA2_BASE, LOGS, LEDGER
    ROOT = root.resolve()
    REPORT = ROOT / "build/us/report.json"
    BASE = base_root / "build/us/checkpoints/report_last.json"
    SDATA2_BASE = base_root / "build/us/checkpoints/sdata2_prefix_last.json"
    LOGS = ROOT / "build/us/checkpoints/logs"
    LEDGER = base_root / "tools/coop/land/state/ledger.jsonl"

# step name -> reason; a FAIL here is expected debt, not a regression
KNOWN_FAIL: dict[str, str] = {}

STEPS = [
    ("build", ["./ninja", "-k", "0", "build/us/report.json"]),
    ("link-gate", [PY, "tools/coop/run.py", "link-gate"]),
    ("linked-image-gate", [PY, "tools/coop/run.py", "linked-image-gate"]),
    ("extab-gate", [PY, "tools/coop/run.py", "extab-gate"]),
    ("text-order-gate", [PY, "tools/coop/run.py", "text-order-gate", "--ratchet"]),
    ("jump-table-gate", [PY, "tools/coop/run.py", "jump-table-gate", "--ratchet"]),
    ("vtable-slot-gate", [PY, "tools/coop/run.py", "vtable-slot-gate"]),
    ("prototype-gate", [PY, "tools/coop/run.py", "prototype-gate"]),
    ("complete-unit-gate", [PY, "tools/coop/run.py", "complete-unit-gate", "--ratchet"]),
    ("registry", [PY, "tools/coop/registry_check.py"]),
    ("faithful", [PY, "tools/coop/run.py", "faithful", "--ratchet"]),
    # objdiff counts a data section only when the whole split section is equal, linker padding included.
    # This writes a copy of the report that counts proven sections; see linked_data().
    ("data-credit", [PY, "tools/coop/run.py", "report-credit", "--no-anonymous-relocs", "--output", CREDIT]),
    # Smell report: regenerate the committed reports (commit them with the checkpoint) and
    # ratchet tools/coop/smell_baseline.json (fails on any per-TU rise; registers new TUs).
    ("smell-report", [PY, "tools/coop/smell_report.py", "--write"]),
    ("smell-report-rvl", [PY, "tools/coop/smell_report.py", "--rvl", "--write"]),
    ("smell-ratchet", [PY, "tools/coop/smell_report.py", "--ratchet"]),
    ("tests", [PY, "-m", "unittest", "discover", "-s", "tools/coop/tests", "-t", ".", "-q"]),
    ("hazards", [PY, "tools/coop/check_script_hazards.py"]),
]

SERIAL_STEPS = ("build", "link-gate")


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


LEDGER = ROOT / "tools/coop/land/state/ledger.jsonl"


def _allowed_losts(since: float) -> set[tuple[str, str]]:
    """(unit, symbol) pairs the land gate accepted as `UNIT lost:SYMBOL` allowances
    in ledger entries written after `since` (the accepted baseline's mtime)."""
    import re
    from datetime import datetime
    out: set[tuple[str, str]] = set()
    if not LEDGER.is_file():
        return out
    for line in LEDGER.read_text().splitlines():
        try:
            e = json.loads(line)
            t = datetime.fromisoformat(e.get("time", "")).timestamp()
        except (ValueError, TypeError):
            continue
        if t < since:
            continue
        for m in re.finditer(r"(?:^|; )(\S+) lost:(\S+) ", e.get("reason") or ""):
            out.add((m.group(1), m.group(2)))
    return out


def compare(base: Path, new: Path) -> tuple[bool, list[str]]:
    allowed = _allowed_losts(base.stat().st_mtime)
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
            if any(b.name == sym and b.unit.endswith("/" + unit) for unit, sym in allowed):
                info_lines.append(
                    f"INFO allowed-lost {b.unit}::{b.name}{addr_tag} -> {n.pct if n else 'missing'} (ledgered lost: allowance)"
                )
                continue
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


def linked_data(report: dict) -> tuple[int, int]:
    """(matched, total) data bytes as they are in the linked game, from the ``report-credit`` copy.

    objdiff compares objects before the link: a section does not count when retail's part ends in
    alignment padding, or when ours still holds something the linker drops.  An open unit
    counts the sections that ``report-credit`` proves.  A finished unit counts in full: only call
    this when ``linked-image-gate`` passed, which compares its sections in the image.
    """
    matched = total = 0
    for u in report.get("units", []):
        measures = u.get("measures") or {}
        size = int(measures.get("total_data") or 0)
        total += size
        finished = (u.get("metadata") or {}).get("complete")
        matched += size if finished else int(measures.get("matched_data") or 0)
    return matched, total


def compare_sdata2_prefix(
    base: dict[str, int],
    new: dict[str, int],
    *,
    retail_sizes: dict[str, int] | None = None,
) -> tuple[bool, list[str]]:
    """Compare per-TU ``sdata2_prefix_bytes`` maps (shrink-proof ratchet).

    A unit that is still fully matched against its current retail ``.sdata2``
    (e.g. after a split shortened its retail slice) is not counted as a drop.
    """
    base_tot = sum(base.values())
    new_tot = sum(new.values())
    delta = new_tot - base_tot
    improved: list[str] = []
    dropped: list[str] = []
    for unit in sorted(set(base) & set(new)):
        b = base[unit]
        n = new[unit]
        if n > b:
            improved.append(f"GAIN {unit} {b} -> {n} (+{n - b})")
        elif n < b:
            if retail_sizes is not None and retail_sizes.get(unit) == n:
                continue  # retail slice itself shrank (split), still 100% prefix match
            dropped.append(f"DROP {unit} {b} -> {n} ({n - b})")
    lines = [
        f"sdata2_prefix_bytes {base_tot} -> {new_tot} ({delta:+d}, "
        f"{len(improved)} improved, {len(dropped)} dropped)"
    ]
    lines += improved[:20]
    if len(improved) > 20:
        lines.append(f"... +{len(improved) - 20} more improved")
    lines += dropped
    return not dropped, lines


def _measure_sdata2_prefix(root: Path = ROOT) -> tuple[dict[str, int], dict[str, int]]:
    """(prefix bytes, retail bytes) per unit.

    A finished unit counts in full: its object may hold constants of stripped functions that
    the linker drops, so the raw prefix says nothing about it. ``linked-image-gate``, in the
    same checkpoint, compares its linked ``.sdata2`` with retail word by word.
    """
    from tools.coop.floatpool import census as fp_census

    prefix = fp_census.measure_sdata2_prefix_bytes(root)
    retail: dict[str, int] = {}
    od_path = root / "objdiff.json"
    if od_path.is_file():
        for u in json.loads(od_path.read_text(encoding="utf-8")).get("units", []):
            uname = str(u.get("name") or "")
            tp = u.get("target_path")
            if uname in prefix and tp and (root / tp).is_file():
                try:
                    retail[uname] = len(fp_census._read_section_bytes(root / tp, ".sdata2"))
                except Exception:
                    continue
                if (u.get("metadata") or {}).get("complete"):
                    prefix[uname] = retail[uname]
    return prefix, retail


def _rel(p: Path) -> str:
    for r in (ROOT, MAIN_ROOT):
        if p.is_relative_to(r):
            return str(p.relative_to(r))
    return str(p)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--accept", action="store_true", help="copy the current report to the baseline and exit")
    ap.add_argument("--isolated", action="store_true",
                    help="sync and measure .scratch/landtree (ledgered state only); baselines stay in the main tree")
    a = ap.parse_args(argv)
    if a.isolated:
        from tools.coop.land import isolated
        land_root = isolated.DEFAULT_LANDTREE
        if not a.accept:
            sync = isolated.sync_landtree(MAIN_ROOT, land_root)
            print(f"isolated: synced {land_root}: {len(sync.written)} written, {len(sync.removed)} removed, "
                  f"{len(sync.dirty_synced)} dirty main-tree files held at their ledgered state, "
                  f"{len(sync.dirty_skipped_new)} unledgered new files left out")
            if sync.needs_configure:
                rc = subprocess.run(isolated.configure_cmd(MAIN_ROOT, PY), cwd=land_root).returncode
                if rc:
                    print("FAIL  configure.py in landtree")
                    return 1
        _set_root(land_root, MAIN_ROOT)
    if a.accept:
        BASE.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(REPORT, BASE)
        print(f"baseline <- {REPORT}")
        prefix, _ = _measure_sdata2_prefix(ROOT)
        if prefix:
            SDATA2_BASE.write_text(json.dumps(prefix, indent=1, sort_keys=True) + "\n", encoding="utf-8")
            print(f"sdata2_prefix_bytes baseline <- {len(prefix)} units ({sum(prefix.values())} B)")
        return 0
    LOGS.mkdir(parents=True, exist_ok=True)
    bad = 0

    def run_step(step):
        name, cmd = step
        log = LOGS / f"{name}.log"
        t0 = time.monotonic()
        with log.open("w") as fh:
            env = dict(os.environ)
            if name in NO_REPO_ROOT_STEPS:
                env.pop("XB_REPO_ROOT", None)
            else:
                env["XB_REPO_ROOT"] = str(ROOT)
            rc = subprocess.run(cmd, cwd=ROOT, env=env, stdout=fh, stderr=subprocess.STDOUT).returncode
        tail = (log.read_text().strip().splitlines() or [""])[-1][:150]
        return name, rc, f"[{time.monotonic() - t0:.0f}s] {tail}", log

    def report(name, rc, tail, log) -> int:
        if rc == 0:
            print(f"PASS  {name:<16} {tail}")
        elif name in KNOWN_FAIL:
            print(f"KNOWN {name:<16} {tail}   [{KNOWN_FAIL[name]}]  log {log}")
        else:
            print(f"FAIL  {name:<16} rc={rc} {tail}  log {log}")
            return 1
        return 0

    # build and link-gate write build/ and run serially; every later gate only
    # reads the built tree, so they run concurrently.
    serial = [s for s in STEPS if s[0] in SERIAL_STEPS]
    rest = [s for s in STEPS if s[0] not in SERIAL_STEPS]
    built = True
    passed: set[str] = set()
    for step in serial:
        name, rc, tail, log = run_step(step)
        bad += report(name, rc, tail, log)
        if name == "build" and rc != 0:
            built = False
            break
    if built:
        from concurrent.futures import ThreadPoolExecutor
        with ThreadPoolExecutor(max_workers=len(rest)) as ex:
            for name, rc, tail, log in ex.map(run_step, rest):
                bad += report(name, rc, tail, log)
                if rc == 0:
                    passed.add(name)
    if BASE.is_file() and REPORT.is_file():
        ok, lines = compare(BASE, REPORT)
        bad += not ok
        print(("PASS" if ok else "FAIL") + "  report-compare   vs " + _rel(BASE))
        for l in lines:
            print("      " + l)
        if {"linked-image-gate", "data-credit"} <= passed:
            matched, total = linked_data(json.loads((ROOT / CREDIT).read_text()))
            print(f"      matched data in the linked game {matched} of {total} bytes ({100 * matched / total:.2f}%)")
    else:
        print("NOTE  report-compare   no baseline yet (run --accept after this checkpoint commits)")
    prefix_cur, retail_cur = _measure_sdata2_prefix(ROOT)
    if SDATA2_BASE.is_file() and prefix_cur:
        prefix_base = json.loads(SDATA2_BASE.read_text(encoding="utf-8"))
        ok_s2, lines_s2 = compare_sdata2_prefix(prefix_base, prefix_cur, retail_sizes=retail_cur)
        bad += not ok_s2
        print(("PASS" if ok_s2 else "FAIL") + "  sdata2-prefix    vs " + _rel(SDATA2_BASE))
        for l in lines_s2:
            print("      " + l)
    elif prefix_cur:
        print(
            f"NOTE  sdata2-prefix    no baseline yet ({len(prefix_cur)} units, "
            f"{sum(prefix_cur.values())} B; run --accept to seed)"
        )
    od = (ROOT / "objdiff.json").read_text()
    if "/tmp/xb" in od:
        bad += 1
        print("FAIL  objdiff.json      contains /tmp/xb paths")
    print("CHECKPOINT " + ("OK" if not bad else f"FAILED ({bad})"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

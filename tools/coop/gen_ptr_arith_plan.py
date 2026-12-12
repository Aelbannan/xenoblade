#!/usr/bin/env python3
"""Generate docs/evidence/cleanup/ptr_arith_plan.json for Stage S3 cleanup waves.

Targets curated raw pointer-arithmetic expressions inside already-accepted
functions (``tools/coop/ptr_sites.py`` + ``detect_pointer_arithmetic.py``),
ranked by accepted site count descending.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop import detect_pointer_arithmetic as dpa  # noqa: E402
from tools.coop import ptr_sites as ps  # noqa: E402
from tools.coop.land import pack, wave  # noqa: E402
from tools.coop.lib.atomic_write import atomic_write_text  # noqa: E402

OUT_PATH = ROOT / "docs" / "evidence" / "cleanup" / "ptr_arith_plan.json"
DEFAULT_ROOTS = ("src/kyoshin", "libs/monolib/src", "libs/nw4r/src")
HUB_TU_THRESHOLD = 3
MAX_HITS_PER_TASK = 25

PLAN_TITLE = "Plan diagnosis (Stage S3 pointer-arithmetic cleanup — zero byte change)"
PLAN_RULE = (
    "Cleanup ONLY — replace the listed raw pointer-arithmetic expressions inside already-accepted "
    "functions with typed struct/class member accesses without changing compiled bytes. "
    "When adding a missing member to an owned non-hub header listed under `## Files`, use a "
    "**line-neutral in-place padding replacement** (`u8 pad_XX[4];` -> `Type mField;`) so includer "
    "line numbers do not shift under `-ipa`. "
    "NEVER introduce TU-local `*View` structs (`view_struct`), new `reinterpret_cast` / `(T*)&` "
    "casts, new `extern` decls, or new `static inline` helpers. "
    "Edit ONLY files listed under `## Files` (never hub headers >3 TUs); if a site requires editing "
    "a hub/unowned header, skip that site and clean the remaining ones, or report BLOCKED if none "
    "are cleanable. Verify locally with `hexdiff.py <unit> --all` (zero regressions). "
    "Honest source only (PLAN.md §17)."
)
TARGET_COUNTERS = ["offset_cast", "smell:ptr_arith", "smell:deref_arith"]


def _load_target_index() -> dict[str, tuple[str, str, int]]:
    """Map source_path -> (unit, symbol, size) using first accepted target in targets.json."""
    data = json.loads((ROOT / "tools" / "coop" / "targets.json").read_text())
    out: dict[str, tuple[str, str, int]] = {}
    for t in data.get("targets", []):
        if t.get("status") not in ps.ACCEPTED_STATUSES:
            continue
        src = t.get("source") or ""
        unit = t.get("unit") or ""
        sym = t.get("symbol") or ""
        if not src or not unit or not sym:
            continue
        if src not in out:
            out[src] = (unit, sym, int(str(t.get("size") or 0), 0))
    return out


def _paired_header(src: str, includers: dict[str, int]) -> tuple[str | None, str | None, int]:
    stem = src.rsplit(".", 1)[0]
    cands = [stem, stem.replace("src/", "include/", 1)]
    if stem.startswith("libs/monolib/src/"):
        cands.append(stem.replace("libs/monolib/src/", "libs/monolib/include/monolib/", 1))
    for ext in (".hpp", ".h"):
        for base in cands:
            cand = base + ext
            p = ROOT / cand
            if p.is_file():
                n = includers.get(cand, 0)
                if n <= HUB_TU_THRESHOLD:
                    return cand, None, n
                return None, cand, n
    return None, None, 0


def generate(out_path: Path = OUT_PATH, max_hits: int = MAX_HITS_PER_TASK) -> dict:
    accepted = ps.accepted_index()
    target_idx = _load_target_index()
    in_flight = wave.in_flight_files()
    includers = pack.header_includers() if hasattr(pack, "header_includers") else {}
    enabled = {c: True for c in dpa.CATEGORIES}

    entries: list[dict] = []
    total_sites = 0
    for root_rel in DEFAULT_ROOTS:
        root_abs = ROOT / root_rel
        if not root_abs.is_dir():
            continue
        for abs_p in sorted(root_abs.rglob("*.cpp")):
            rel = abs_p.relative_to(ROOT).as_posix()
            if not rel.endswith(".cpp") or rel in in_flight:
                continue
            if rel not in target_idx:
                continue
            findings = dpa.scan_file(rel, abs_p, enabled)
            if not findings:
                continue
            lines = abs_p.read_text(encoding="utf-8", errors="replace").splitlines()
            spans = ps.function_spans(lines)
            acc_hits = []
            for f in findings:
                fn = ps.enclosing_name(spans, f["line"])
                if fn is None or not accepted.matches(rel, fn):
                    continue
                snippet = lines[f["line"] - 1].strip() if 1 <= f["line"] <= len(lines) else ""
                acc_hits.append((f["line"], fn, f["category"], snippet))
            if not acc_hits:
                continue

            total_sites += len(acc_hits)
            unit, sym, size = target_idx[rel]
            hdr, excl_hdr, excl_n = _paired_header(rel, includers)
            shown = acc_hits[:max_hits]
            evidence = [
                f"[ptr_arith:{cat}] `{rel}:{ln}` in `{fn}`: `{snip[:120]}`"
                for ln, fn, cat, snip in shown
            ]
            unit_short = unit[5:] if unit.startswith("main/") else unit
            collat = (
                f"Paired header `{excl_hdr}` is excluded (hub header: {excl_n} TUs > {HUB_TU_THRESHOLD}) — do NOT edit it."
                if excl_hdr
                else (f"Paired non-hub header `{hdr}` ({excl_n} TUs) may be edited with line-neutral padding replacements." if hdr else "")
            )
            entries.append({
                "unit": unit,
                "source_path": rel,
                "header_path": hdr,
                "excluded_header": excl_hdr,
                "excluded_header_includers": excl_n,
                "symbol": sym,
                "size": size,
                "pct": 100.0,
                "root_cause": "cleanup_ptr_arith",
                "group_key": f"cleanup::cleanup_ptr_arith::{unit}",
                "summary": f"Clean up {len(shown)}/{len(acc_hits)} accepted raw pointer-arithmetic site(s) in `{unit_short}` (zero byte change).",
                "confidence": "high",
                "est_gain": 0,
                "collateral_note": collat,
                "mechanical": False,
                "validated": False,
                "target_counters": list(TARGET_COUNTERS),
                "plan_acceptance": (
                    "no function/data/extab regression (gate enforces); "
                    "the targeted counters must strictly decrease; "
                    "no new view_struct, no new extern, no new reinterpret casts, no new static inline helpers; "
                    f"DONE/BLOCKED report. Verify locally with `.venv/bin/python3 tools/coop/hexdiff.py {unit_short} --all`."
                ),
                "hub_includer_threshold": HUB_TU_THRESHOLD,
                "actionable_hits": len(acc_hits),
                "capped_hits": len(shown),
                "capped": len(acc_hits) > len(shown),
                "evidence": evidence,
            })

    entries.sort(key=lambda e: (-e["actionable_hits"], e["source_path"]))
    doc = {
        "schema_version": 2,
        "plan_kind": "cleanup",
        "plan_title": PLAN_TITLE,
        "plan_rule": PLAN_RULE,
        "plan_acceptance": "Zero byte/extab regression; targeted pointer-arithmetic counters strictly decrease.",
        "skip_matched": False,
        "preserve_order": True,
        "default_skip_causes": [],
        "target_counters": list(TARGET_COUNTERS),
        "hub_includer_threshold": HUB_TU_THRESHOLD,
        "max_hits_per_task": max_hits,
        "total_functions": len(entries),
        "total_units": len(entries),
        "total_actionable_sites": total_sites,
        "functions": entries,
    }
    out_path.parent.mkdir(parents=True, exist_ok=True)
    atomic_write_text(out_path, json.dumps(doc, indent=1) + "\n")
    return doc


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=OUT_PATH)
    ap.add_argument("--max-hits", type=int, default=MAX_HITS_PER_TASK)
    a = ap.parse_args()
    doc = generate(a.out, a.max_hits)
    print(f"wrote {a.out}: tasks={doc['total_functions']} (accepted_ptr_sites={doc['total_actionable_sites']})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

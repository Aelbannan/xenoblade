#!/usr/bin/env python3
"""Generate docs/evidence/cleanup/memberize_plan.json for Stage S2 cleanup waves.

Targets already-accepted functions in game-code C++ TUs that still use free-function
`self` parameters, `extern "C"` definitions, or `void*` params/locals, ranked by
dirty accepted function count descending.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop import ptr_sites as ps  # noqa: E402
from tools.coop import smell_scan as ss  # noqa: E402
from tools.coop.land import pack, wave  # noqa: E402
from tools.coop.lib.atomic_write import atomic_write_text  # noqa: E402

OUT_PATH = ROOT / "docs" / "evidence" / "cleanup" / "memberize_plan.json"
DEFAULT_ROOTS = ("src/kyoshin", "libs/monolib/src", "libs/nw4r/src")
HUB_TU_THRESHOLD = 3
MAX_FNS_PER_TASK = 20

PLAN_TITLE = "Plan diagnosis (Stage S2 self / void* / extern-C cleanup — zero byte change)"
PLAN_RULE = (
    "Cleanup ONLY — eliminate `self` parameter names, `void*` params/locals, and unnecessary "
    "`extern \"C\"` definitions inside already-accepted functions without changing compiled bytes "
    "or exported symbol linkage/mangling. "
    "1) For internal `static` helpers or free functions taking `T* self` / `void* self`: rename `self` "
    "to a descriptive name (or memberize into the owning class if its header is listed under `## Files` "
    "and callers are in-TU) and replace `void*` with the concrete pointer type where known. "
    "2) NEVER change the linkage or mangled symbol name of a cross-TU exported retail symbol unless "
    "the real mangled name matches retail (verify with `hexdiff.py <unit> --all` — zero regressions "
    "and zero unpaired `?` symbols). "
    "3) NEVER add new `view_struct`, `extern`, `reinterpret_cast`/`(T*)&`, or `static inline` helpers. "
    "Edit ONLY files listed under `## Files` (never hub headers >3 TUs). Honest source only (PLAN.md §17)."
)
TARGET_COUNTERS = ["smell:self_params", "smell:extern_c_nonlbl_def", "smell:void_ptr"]


def _load_target_index() -> dict[str, tuple[str, str, int]]:
    data = json.loads((ROOT / "tools" / "coop" / "targets.json").read_text())
    out: dict[str, tuple[str, str, int]] = {}
    for t in data.get("targets", []):
        if t.get("status") not in ps.ACCEPTED_STATUSES:
            continue
        src = t.get("source") or ""
        unit = t.get("unit") or ""
        sym = t.get("symbol") or ""
        if src and unit and sym and src not in out:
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


def generate(out_path: Path = OUT_PATH, max_fns: int = MAX_FNS_PER_TASK) -> dict:
    accepted = ps.accepted_index()
    target_idx = _load_target_index()
    in_flight = wave.in_flight_files()
    includers = pack.header_includers() if hasattr(pack, "header_includers") else {}

    entries: list[dict] = []
    total_dirty_fns = 0
    for root_rel in DEFAULT_ROOTS:
        root_abs = ROOT / root_rel
        if not root_abs.is_dir():
            continue
        for abs_p in sorted(root_abs.rglob("*.cpp")):
            rel = abs_p.relative_to(ROOT).as_posix()
            if rel in in_flight or rel not in target_idx:
                continue
            lines = abs_p.read_text(encoding="utf-8", errors="replace").splitlines()
            spans = ps.function_spans(lines)
            dirty_fns = []
            for sp in spans:
                # function_spans returns tuples (start_line, end_line, qual_name) or similar
                start, end, fn = sp[0], sp[1], sp[2]
                if not accepted.matches(rel, fn):
                    continue
                body = "\n".join(lines[start - 1 : end])
                st = ss.scan_text(body)
                score = st.self_params + st.extern_c_nonlbl_def + st.void_ptr
                if score <= 0:
                    continue
                sig = lines[start - 1].strip() if 1 <= start <= len(lines) else fn
                tags = []
                if st.self_params:
                    tags.append(f"self={st.self_params}")
                if st.extern_c_nonlbl_def:
                    tags.append(f"extC_def={st.extern_c_nonlbl_def}")
                if st.void_ptr:
                    tags.append(f"void*={st.void_ptr}")
                dirty_fns.append((score, start, fn, ",".join(tags), sig))
            if not dirty_fns:
                continue
            dirty_fns.sort(key=lambda x: (-x[0], x[1]))
            total_dirty_fns += len(dirty_fns)
            unit, sym, size = target_idx[rel]
            hdr, excl_hdr, excl_n = _paired_header(rel, includers)
            shown = dirty_fns[:max_fns]
            evidence = [
                f"[memberize:{tags}] `{rel}:{ln}` `{fn}`: `{sig[:110]}`"
                for _, ln, fn, tags, sig in shown
            ]
            unit_short = unit[5:] if unit.startswith("main/") else unit
            collat = (
                f"Paired header `{excl_hdr}` is excluded (hub header: {excl_n} TUs > {HUB_TU_THRESHOLD}) — do NOT edit it."
                if excl_hdr
                else (f"Paired non-hub header `{hdr}` ({excl_n} TUs) may be edited." if hdr else "")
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
                "root_cause": "cleanup_memberize",
                "group_key": f"cleanup::cleanup_memberize::{unit}",
                "summary": f"Clean up `self`/`void*`/`extC-def` in {len(shown)}/{len(dirty_fns)} accepted function(s) of `{unit_short}` (zero byte change).",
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
                "actionable_hits": sum(x[0] for x in dirty_fns),
                "dirty_functions": len(dirty_fns),
                "capped_hits": len(shown),
                "capped": len(dirty_fns) > len(shown),
                "evidence": evidence,
            })

    entries.sort(key=lambda e: (-e["actionable_hits"], e["source_path"]))
    doc = {
        "schema_version": 2,
        "plan_kind": "cleanup",
        "plan_title": PLAN_TITLE,
        "plan_rule": PLAN_RULE,
        "plan_acceptance": "Zero byte/extab regression; targeted self/extC-def/void* counters strictly decrease.",
        "skip_matched": False,
        "preserve_order": True,
        "default_skip_causes": [],
        "target_counters": list(TARGET_COUNTERS),
        "hub_includer_threshold": HUB_TU_THRESHOLD,
        "max_hits_per_task": max_fns,
        "total_functions": len(entries),
        "total_units": len(entries),
        "total_dirty_functions": total_dirty_fns,
        "functions": entries,
    }
    out_path.parent.mkdir(parents=True, exist_ok=True)
    atomic_write_text(out_path, json.dumps(doc, indent=1) + "\n")
    return doc


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=OUT_PATH)
    ap.add_argument("--max-fns", type=int, default=MAX_FNS_PER_TASK)
    a = ap.parse_args()
    doc = generate(a.out, a.max_fns)
    print(f"wrote {a.out}: tasks={doc['total_functions']} (dirty_accepted_fns={doc['total_dirty_functions']})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

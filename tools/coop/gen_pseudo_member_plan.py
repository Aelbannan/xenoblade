#!/usr/bin/env python3
"""Generate docs/evidence/cleanup/pseudo_member_plan.json for pseudo-member waves.

Targets C++ TUs with ``ban:pseudo_member`` hits (free functions shaped like
``Owner_method(Owner* p, ...)`` or ``Owner_method(void* p, ...)``), covering
both accepted and unmatched functions. Computes real ``#include`` counts so
non-hub waves only allow editing paired headers with ``<= --max-includers``
includers (default 3), while ``--units`` can target hub TUs whose headers have
already been prepped with member declarations.
"""
from __future__ import annotations

import argparse
import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop.land import bans, wave  # noqa: E402
from tools.coop.lib.atomic_write import atomic_write_text  # noqa: E402

OUT_PATH = ROOT / "docs" / "evidence" / "cleanup" / "pseudo_member_plan.json"
DEFAULT_ROOTS = ("src/kyoshin", "libs/monolib/src", "libs/nw4r/src")
HUB_TU_THRESHOLD = 3
MAX_HITS_PER_TASK = 20

_INC_RE = re.compile(r'^\s*#\s*include\s+[<"]([^>"]+)[>"]', re.M)

PLAN_TITLE = "Plan diagnosis (pseudo_member -> real C++ member functions — zero byte change)"
PLAN_RULE = (
    "Cleanup ONLY — convert free `Owner_method(Owner* p, ...)` / `Owner_method(void* p, ...)` "
    "pseudo-member definitions into real C++ member functions `Owner::method(...)` without "
    "changing compiled bytes or causing any regression. "
    "1) If the owning class header is listed under `## Files`, declare the member function on "
    "the owning class (preserving exact class layout, vtable order, and struct size — never add "
    "or reorder virtuals or data members unless already declared). "
    "2) If the owning class header is a hub header NOT listed under `## Files`, do NOT edit it: "
    "only convert pseudo-members whose `Owner::method(...)` declaration ALREADY exists in the "
    "header (or skip/report BLOCKED if none are declared). "
    "3) Update all in-TU callers from `Owner_method(p, ...)` to `p->method(...)` (or `method(...)` "
    "inside another member of `Owner`). "
    "4) NEVER break cross-TU linkage or create unpaired `?` symbols. If a retail symbol in "
    "`config/us/symbols.txt` was named `Owner_method` (a placeholder, not a real C++ mangled "
    "name) and converting it to `Owner::method` changes its mangled name, write `old=new` one "
    "per line to `/tmp/xb/plans/<task>.renames` and verify locally with "
    "`hexdiff.py <unit> --all --pair-alias OLD=NEW ...` (the land gate applies renames). "
    "5) NEVER add new `view_struct`, `extern`, `reinterpret_cast`/`(T*)&`, or `static inline` "
    "helpers. Edit ONLY files listed under `## Files`. Honest source only (PLAN.md §17)."
)
TARGET_COUNTERS = ["ban:pseudo_member"]


def _compute_includers() -> dict[str, int]:
    by_name: dict[str, set[str]] = collections.defaultdict(set)
    for base in ("src", "include", "libs"):
        base_p = ROOT / base
        if not base_p.is_dir():
            continue
        for p in base_p.rglob("*"):
            if p.suffix not in (".cpp", ".c", ".cp", ".hpp", ".h"):
                continue
            try:
                txt = p.read_text(encoding="utf-8", errors="ignore")
            except OSError:
                continue
            rel = p.relative_to(ROOT).as_posix()
            for m in _INC_RE.finditer(txt):
                by_name[Path(m.group(1)).name].add(rel)
    return {k: len(v) for k, v in by_name.items()}


def _load_unit_index() -> dict[str, tuple[str, str, int]]:
    """Map repo-relative source_path -> (unit, representative_symbol, size)."""
    data = json.loads((ROOT / "tools" / "coop" / "targets.json").read_text())
    out: dict[str, tuple[str, str, int]] = {}
    for t in data.get("targets", []):
        src = t.get("source") or ""
        unit = t.get("unit") or ""
        sym = t.get("symbol") or ""
        if src and unit and sym and src not in out:
            out[src] = (unit, sym, int(str(t.get("size") or 0), 0))
    return out


def _paired_header(
    src: str, includers: dict[str, int], hub_threshold: int
) -> tuple[str | None, str | None, int]:
    stem = src.rsplit(".", 1)[0]
    cands = [stem, stem.replace("src/", "include/", 1)]
    if stem.startswith("libs/monolib/src/"):
        cands.append(stem.replace("libs/monolib/src/", "libs/monolib/include/monolib/", 1))
    for ext in (".hpp", ".h"):
        for base in cands:
            cand = base + ext
            p = ROOT / cand
            if p.is_file():
                n = includers.get(p.name, 0)
                if n <= hub_threshold:
                    return cand, None, n
                return None, cand, n
    return None, None, 0


def _find_pseudo_members(text: str) -> list[tuple[int, str, str, str]]:
    """Return list of (1-based line, fn_name, ptype, line_snippet) matching bans._pseudo_member."""
    code = bans.mask(text)
    raw_lines = text.splitlines()
    types: set[str] | None = None
    bodies: list[tuple[int, int]] | None = None
    hits: list[tuple[int, str, str, str]] = []
    for m in bans._PSEUDO_MEMBER_DEF.finditer(code):
        name, prefix, ptype = m.group("name"), m.group("prefix"), m.group("ptype")
        if "__" in name or bans._ADDR_SUFFIX.search(name):
            continue
        if bodies is None:
            bodies = bans._class_bodies(code)
        if any(lo < m.start() < hi for lo, hi in bodies):
            continue
        if ptype == "void":
            if types is None:
                types = {t.rsplit("::", 1)[-1] for t in bans._TYPE_USE.findall(code)}
                types |= set(bans._TYPE_DECL.findall(code))
            if not any(bans._owns(prefix, t) for t in types if t != name):
                continue
        elif not bans._owns(prefix, ptype):
            continue
        ln = code.count("\n", 0, m.start()) + 1
        snip = raw_lines[ln - 1].strip() if 1 <= ln <= len(raw_lines) else name
        hits.append((ln, name, ptype, snip))
    return hits


def generate(
    out_path: Path = OUT_PATH,
    max_hits: int = MAX_HITS_PER_TASK,
    hub_threshold: int = HUB_TU_THRESHOLD,
    only_non_hub: bool = False,
    units_filter: set[str] | None = None,
) -> dict:
    unit_idx = _load_unit_index()
    in_flight = wave.in_flight_files()
    includers = _compute_includers()

    entries: list[dict] = []
    total_hits = 0
    for root_rel in DEFAULT_ROOTS:
        root_abs = ROOT / root_rel
        if not root_abs.is_dir():
            continue
        for abs_p in sorted(root_abs.rglob("*.cpp")):
            rel = abs_p.relative_to(ROOT).as_posix()
            if rel in in_flight or rel not in unit_idx:
                continue
            if not bans.pseudo_member_applies(rel):
                continue
            unit, sym, size = unit_idx[rel]
            unit_short = unit[5:] if unit.startswith("main/") else unit
            if units_filter and unit not in units_filter and unit_short not in units_filter and rel not in units_filter:
                continue
            text = abs_p.read_text(encoding="utf-8", errors="replace")
            hits = _find_pseudo_members(text)
            if not hits:
                continue
            hdr, excl_hdr, inc_n = _paired_header(rel, includers, hub_threshold)
            if only_non_hub and excl_hdr is not None:
                continue
            total_hits += len(hits)
            shown = hits[:max_hits]
            evidence = [
                f"[pseudo_member] `{rel}:{ln}` `{name}` (param `{ptype}*`): `{snip[:110]}`"
                for ln, name, ptype, snip in shown
            ]
            if excl_hdr:
                collat = (
                    f"Paired header `{excl_hdr}` is excluded (hub header: {inc_n} includers > {hub_threshold}) "
                    f"— do NOT edit it; only convert pseudo-members already declared on the class."
                )
            elif hdr:
                collat = f"Paired non-hub header `{hdr}` ({inc_n} includers) may be edited."
            else:
                collat = "No paired header found; check included class headers (edit ONLY files under `## Files`)."

            entries.append({
                "unit": unit,
                "source_path": rel,
                "header_path": hdr,
                "excluded_header": excl_hdr,
                "excluded_header_includers": inc_n,
                "symbol": sym,
                "size": size,
                "pct": 100.0,
                "root_cause": "cleanup_pseudo_member",
                "group_key": f"cleanup::cleanup_pseudo_member::{unit}",
                "summary": f"Memberize {len(shown)}/{len(hits)} pseudo-member(s) in `{unit_short}` (zero byte change).",
                "confidence": "high",
                "est_gain": 0,
                "collateral_note": collat,
                "mechanical": False,
                "validated": False,
                "target_counters": list(TARGET_COUNTERS),
                "plan_acceptance": (
                    "no function/data/extab regression (gate enforces); "
                    "ban:pseudo_member must strictly decrease; "
                    "no new view_struct, no new extern, no new reinterpret casts, no new static inline helpers; "
                    f"DONE/BLOCKED report. Verify locally with `.venv/bin/python3 tools/coop/hexdiff.py {unit_short} --all`."
                ),
                "hub_includer_threshold": hub_threshold,
                "actionable_hits": len(hits),
                "dirty_functions": len(hits),
                "capped_hits": len(shown),
                "capped": len(hits) > len(shown),
                "evidence": evidence,
            })

    entries.sort(key=lambda e: (-e["actionable_hits"], e["source_path"]))
    doc = {
        "schema_version": 2,
        "plan_kind": "cleanup",
        "plan_title": PLAN_TITLE,
        "plan_rule": PLAN_RULE,
        "plan_acceptance": "Zero byte/extab regression; ban:pseudo_member strictly decreases.",
        "skip_matched": False,
        "preserve_order": True,
        "default_skip_causes": [],
        "target_counters": list(TARGET_COUNTERS),
        "hub_includer_threshold": hub_threshold,
        "max_hits_per_task": max_hits,
        "total_functions": len(entries),
        "total_units": len(entries),
        "total_pseudo_members": total_hits,
        "functions": entries,
    }
    out_path.parent.mkdir(parents=True, exist_ok=True)
    atomic_write_text(out_path, json.dumps(doc, indent=1) + "\n")
    return doc


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=Path, default=OUT_PATH)
    ap.add_argument("--max-hits", type=int, default=MAX_HITS_PER_TASK)
    ap.add_argument("--hub-threshold", type=int, default=HUB_TU_THRESHOLD)
    ap.add_argument("--only-non-hub", action="store_true", help="Exclude TUs whose paired header exceeds --hub-threshold")
    ap.add_argument("--units", type=str, default="", help="Comma-separated units or source paths to include")
    a = ap.parse_args()
    uf = {u.strip() for u in a.units.split(",") if u.strip()} if a.units else None
    doc = generate(a.out, a.max_hits, a.hub_threshold, a.only_non_hub, uf)
    print(f"wrote {a.out}: tasks={doc['total_functions']} (pseudo_members={doc['total_pseudo_members']})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Generate docs/evidence/cleanup/unknown_names_plan.json for unknown field/function naming waves.

Targets non-hub C++ TUs (paired header <= 3 includers) that contain:
  1. Unknown function definitions (`fn_80xxxxxx`, `func_80xxxxxx`, `sub_80xxxxxx`)
     in the `.cpp` file.
  2. Unknown struct/class fields (`unk*`, `mUnk*`, `field_0x*`, `mField*` —
     excluding pure padding `pad_*`) in the paired non-hub header.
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

from tools.coop.land import wave  # noqa: E402
from tools.coop.lib.atomic_write import atomic_write_text  # noqa: E402

OUT_PATH = ROOT / "docs" / "evidence" / "cleanup" / "unknown_names_plan.json"
DEFAULT_ROOTS = ("src/kyoshin", "libs/monolib/src")
HUB_TU_THRESHOLD = 3
MAX_HITS_PER_TASK = 20

_INC_RE = re.compile(r'^\s*#\s*include\s+[<"]([^>"]+)[>"]', re.M)
_UNK_FUNC_DEF = re.compile(
    r'^[ \t]*(?:static\s+|extern\s+"C"\s+|inline\s+)?'
    r'[A-Za-z_][\w:<>\s\*&]*?\b((?:fn|func|sub)_[0-9A-Fa-f]{6,8})\s*\(',
    re.M,
)
_UNK_FIELD_DECL = re.compile(
    r'^[ \t]*(?:const\s+|volatile\s+|mutable\s+)?'
    r'[A-Za-z_][\w:<>\s\*]+?\b((?:m?[Uu]nk_?(?:0x)?[0-9A-Fa-f]+|m?[Ff]ield_?(?:0x)?[0-9A-Fa-f]+))\s*(?:\[[^\]]*\])?\s*;',
    re.M,
)

PLAN_TITLE = "Plan diagnosis (unknown field & function naming — zero byte change)"
PLAN_RULE = (
    "Naming cleanup ONLY — replace placeholder `unk*`/`field_0x*` field names and "
    "`fn_80xxxxxx`/`func_80xxxxxx`/`sub_80xxxxxx` function names with clear, accurate, "
    "descriptive names evidenced by the code, with ZERO byte/data/extab change. "
    "1) Fields: rename `unk*`/`field_0x*`/`mField*` in the paired non-hub header (ONLY if "
    "listed under `## Files`) when the field's role is clearly evidenced by reads/writes, "
    "getters/setters, comments, or API calls in the TU. Update all references in the header "
    "and `.cpp`. Leave genuinely opaque/unused fields and padding (`pad_*`/`u8 unk[N]` gaps) "
    "untouched. NEVER change field types, offsets, or struct layout. "
    "2) Functions: rename `fn_80xxxxxx`/`func_80xxxxxx`/`sub_80xxxxxx` definitions whose "
    "behavior is clear from their body (add a concise `// name-guess` comment on inferred "
    "names). Check `git grep -w <old_name> src/ include/ libs/` first — ONLY rename a "
    "non-`static` function if it has NO callers outside the files under `## Files`. For any "
    "renamed non-`static` symbol present in `config/us/symbols.txt`, do NOT edit `config/` — "
    "write `old_mangled=new_mangled` one per line to `/tmp/xb/plans/<task>.renames` and "
    "verify locally with `hexdiff.py <unit> --all --pair-alias OLD=NEW ...`. "
    "3) NEVER add new `view_struct`, `extern`, `reinterpret_cast`/`(T*)&`, or `static inline` "
    "helpers. Edit ONLY files listed under `## Files`. Honest source only (PLAN.md §17)."
)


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


def generate(
    out_path: Path = OUT_PATH,
    max_hits: int = MAX_HITS_PER_TASK,
    hub_threshold: int = HUB_TU_THRESHOLD,
) -> dict:
    unit_idx = _load_unit_index()
    in_flight = wave.in_flight_files()
    includers = _compute_includers()

    entries: list[dict] = []
    total_fn_hits = 0
    total_field_hits = 0

    for root_rel in DEFAULT_ROOTS:
        root_abs = ROOT / root_rel
        if not root_abs.is_dir():
            continue
        for abs_p in sorted(root_abs.rglob("*.cpp")):
            rel = abs_p.relative_to(ROOT).as_posix()
            if rel in in_flight or rel not in unit_idx:
                continue
            unit, sym, size = unit_idx[rel]
            unit_short = unit[5:] if unit.startswith("main/") else unit
            hdr, excl_hdr, inc_n = _paired_header(rel, includers, hub_threshold)

            cpp_text = abs_p.read_text(encoding="utf-8", errors="replace")
            cpp_lines = cpp_text.splitlines()
            fn_hits: list[tuple[int, str, str]] = []
            seen_fns: set[str] = set()
            for m in _UNK_FUNC_DEF.finditer(cpp_text):
                name = m.group(1)
                if name in seen_fns:
                    continue
                ln = cpp_text.count("\n", 0, m.start()) + 1
                line = cpp_lines[ln - 1].strip() if 1 <= ln <= len(cpp_lines) else name
                if line.endswith(";") or line.startswith("//"):
                    continue
                seen_fns.add(name)
                fn_hits.append((ln, name, line))

            field_hits: list[tuple[int, str, str]] = []
            if hdr is not None:
                hdr_text = (ROOT / hdr).read_text(encoding="utf-8", errors="replace")
                hdr_lines = hdr_text.splitlines()
                seen_fields: set[str] = set()
                for m in _UNK_FIELD_DECL.finditer(hdr_text):
                    fname = m.group(1)
                    ln = hdr_text.count("\n", 0, m.start()) + 1
                    line = hdr_lines[ln - 1].strip() if 1 <= ln <= len(hdr_lines) else fname
                    # Skip raw padding arrays like `u8 unk0[0x10];`
                    if re.search(r'\b(?:u8|char)\s+' + re.escape(fname) + r'\s*\[', line):
                        continue
                    if fname in seen_fields:
                        continue
                    # Only include fields actually referenced in the .cpp!
                    if not re.search(r'\b' + re.escape(fname) + r'\b', cpp_text):
                        continue
                    seen_fields.add(fname)
                    field_hits.append((ln, fname, line))

            total = len(fn_hits) + len(field_hits)
            if total == 0:
                continue
            total_fn_hits += len(fn_hits)
            total_field_hits += len(field_hits)

            evidence: list[str] = []
            for ln, name, snip in fn_hits[:max_hits]:
                evidence.append(f"[unk_func] `{rel}:{ln}` `{name}`: `{snip[:110]}`")
            rem = max(0, max_hits - len(evidence))
            for ln, fname, snip in field_hits[:rem]:
                evidence.append(f"[unk_field] `{hdr}:{ln}` `{fname}`: `{snip[:110]}`")

            collat = (
                f"Paired header `{excl_hdr}` is excluded (hub: {inc_n} includers > {hub_threshold}) — do NOT edit it."
                if excl_hdr
                else (f"Paired non-hub header `{hdr}` ({inc_n} includers) may be edited." if hdr else "")
            )
            entries.append({
                "unit": unit,
                "source_path": rel,
                "header_path": hdr,
                "excluded_header": excl_hdr,
                "excluded_header_includers": inc_n,
                "symbol": sym,
                "size": size,
                "pct": 100.0,
                "root_cause": "cleanup_unknown_names",
                "group_key": f"cleanup::cleanup_unknown_names::{unit}",
                "summary": (
                    f"Name {len(fn_hits)} unknown function(s) and {len(field_hits)} active unknown field(s) "
                    f"in `{unit_short}` (zero byte change)."
                ),
                "confidence": "high",
                "est_gain": 0,
                "collateral_note": collat,
                "mechanical": False,
                "validated": False,
                "target_counters": [],
                "plan_acceptance": (
                    "no function/data/extab regression (gate enforces); "
                    "zero ban/hard counter increases; "
                    "at least one unknown field or function accurately renamed with evidence; "
                    f"DONE/BLOCKED report. Verify locally with `.venv/bin/python3 tools/coop/hexdiff.py {unit_short} --all`."
                ),
                "hub_includer_threshold": hub_threshold,
                "actionable_hits": total,
                "unk_funcs": len(fn_hits),
                "unk_fields": len(field_hits),
                "capped_hits": len(evidence),
                "capped": total > len(evidence),
                "evidence": evidence,
            })

    entries.sort(key=lambda e: (-e["actionable_hits"], e["source_path"]))
    doc = {
        "schema_version": 2,
        "plan_kind": "cleanup",
        "plan_title": PLAN_TITLE,
        "plan_rule": PLAN_RULE,
        "plan_acceptance": "Zero byte/extab regression; accurate descriptive names for unknown fields/functions.",
        "skip_matched": False,
        "preserve_order": True,
        "default_skip_causes": [],
        "target_counters": [],
        "hub_includer_threshold": hub_threshold,
        "max_hits_per_task": max_hits,
        "total_functions": len(entries),
        "total_units": len(entries),
        "total_unk_funcs": total_fn_hits,
        "total_unk_fields": total_field_hits,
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
    a = ap.parse_args()
    doc = generate(a.out, a.max_hits, a.hub_threshold)
    print(
        f"wrote {a.out}: tasks={doc['total_functions']} "
        f"(unk_funcs={doc['total_unk_funcs']}, unk_fields={doc['total_unk_fields']})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

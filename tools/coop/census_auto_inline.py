#!/usr/bin/env python3
"""Census of same-TU helpers called in retail but inlined by our build (FQ-074).

MWCC auto-inlines a non-``inline`` function whose body consists solely of
expression statements plus a final return (no ``if``/loop/label/``goto``).
When a retail object emits an ``R_PPC_REL24`` call (``bl``/``b``) from a caller
to a helper defined in the same translation unit, and our compiled object's
caller has no ``R_PPC_REL24`` call to that helper, MWCC likely auto-inlined the
helper into the caller — implying the original helper body contained a
non-expression statement (or the TU used ``-inline noauto`` / different
definition order without ``-ipa file``).

Usage:
    .venv/bin/python3 tools/coop/census_auto_inline.py
    .venv/bin/python3 tools/coop/census_auto_inline.py --unit '*CSkipTimer*'
    .venv/bin/python3 tools/coop/census_auto_inline.py --json docs/evidence/decomp/auto_inline_census.json

Reads existing retail (``build/<region>/obj/...``) and compiled
(``build/<region>/src/...``) objects via pure-Python ELF parsing (read-only;
never invokes ``ninja`` or ``objcopy``) and joins caller match percentages from
``build/<region>/report.json``.
"""

from __future__ import annotations

import argparse
import fnmatch
import json
import sys
from collections import Counter
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any, Mapping, Sequence

_REPO = Path(__file__).resolve().parents[2]
if str(_REPO) not in sys.path:
    sys.path.insert(0, str(_REPO))

from tools.coop.lib.config import load_config
from tools.coop.lib.project import ObjdiffUnit, Project
from tools.ppc_equivalence.elf_symbols import ElfSymbolError, list_code_functions

R_PPC_REL24 = 10
_PERFECT_EPS = 1e-9


@dataclass(frozen=True)
class AutoInlineRow:
    """One (unit, caller, helper) site where retail calls a same-TU helper our build omits."""

    unit: str
    caller: str
    helper: str
    helper_defined_in_our_object: bool
    caller_match_pct: float
    unmatched_bytes: float
    caller_size: int
    decomp_caller_size: int
    helper_size: int
    retail_call_count: int
    decomp_caller: str

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


def unit_matches_globs(unit_name: str, globs: Sequence[str] | None) -> bool:
    """Return True when *unit_name* matches any glob (with or without ``main/`` prefix)."""
    if not globs:
        return True
    short = unit_name[5:] if unit_name.startswith("main/") else unit_name
    for pattern in globs:
        if fnmatch.fnmatchcase(unit_name, pattern) or fnmatch.fnmatchcase(short, pattern):
            return True
    return False


def _pair_decomp_function(decomp_functions: Sequence[Any], name: str) -> Any | None:
    """Pair a retail function name to a decomp function without mis-pairing thunks or addresses.

    Order:
    1. Exact symbol name match.
    2. Unique short-to-mangled prefix match (``name + "__"``).
    3. Unique mangled-to-short match (``name.split("__", 1)[0]``).

    Never strips ``@NN@`` virtual adjustment thunk prefixes and never strips
    digits from ``func_80XXXXXX`` names.
    """
    for fn in decomp_functions:
        if fn.name == name:
            return fn
    if name.startswith("@"):
        return None
    prefix = name + "__"
    prefix_hits = [fn for fn in decomp_functions if fn.name.startswith(prefix)]
    if len(prefix_hits) == 1:
        return prefix_hits[0]
    short = name.split("__", 1)[0]
    if short != name:
        short_hits = [fn for fn in decomp_functions if fn.name == short]
        if len(short_hits) == 1:
            return short_hits[0]
    return None


def _decomp_calls_helper(
    decomp_calls: set[str],
    helper: str,
    paired_helper: Any | None,
) -> bool:
    """True when our caller still emits an ``R_PPC_REL24`` call to *helper* (even with mangling drift)."""
    if helper in decomp_calls:
        return True
    if paired_helper is not None and paired_helper.name in decomp_calls:
        return True
    prefix = helper + "__"
    if any(sym.startswith(prefix) for sym in decomp_calls):
        return True
    short = helper.split("__", 1)[0]
    if short != helper and short in decomp_calls:
        return True
    return False


def find_auto_inlines_in_unit(
    unit: str,
    retail_functions: Sequence[Any],
    decomp_functions: Sequence[Any],
    *,
    match_percents: Mapping[str, float] | None = None,
    include_stubs: bool = False,
    include_matched: bool = False,
) -> list[AutoInlineRow]:
    """Compare same-TU ``R_PPC_REL24`` call targets for every paired caller in one unit.

    Accepts any objects with ``.name``, ``.size``, and ``.relocations`` (each
    having ``.relocation_type`` and ``.symbol``), including ``FunctionBytes`` /
    ``FunctionRelocation`` from ``tools.ppc_equivalence.elf_symbols`` and
    lightweight synthetic records in unit tests.
    """
    retail_by_name = {fn.name: fn for fn in retail_functions}
    pcts = match_percents or {}
    rows: list[AutoInlineRow] = []

    for rf in retail_functions:
        helper_counts: Counter[str] = Counter()
        for reloc in rf.relocations:
            if reloc.relocation_type != R_PPC_REL24:
                continue
            sym = reloc.symbol
            if not sym or sym == rf.name or sym not in retail_by_name:
                continue
            helper_counts[sym] += 1
        if not helper_counts:
            continue

        df = _pair_decomp_function(decomp_functions, rf.name)
        if df is None:
            continue

        # Skip unimplemented empty/return-0 stub callers (e.g. `void f() {}` -> 4B blr).
        if not include_stubs and df.size <= 8 and rf.size > df.size:
            continue

        raw_pct = float(pcts.get(rf.name, 0.0))
        if not include_matched and raw_pct >= 100.0 - _PERFECT_EPS:
            continue

        decomp_calls = {
            reloc.symbol
            for reloc in df.relocations
            if reloc.relocation_type == R_PPC_REL24 and reloc.symbol
        }
        unmatched = round(rf.size * max(0.0, 1.0 - raw_pct / 100.0), 2)
        pct_rounded = round(raw_pct, 2)

        for helper, call_count in sorted(helper_counts.items()):
            paired_helper = _pair_decomp_function(decomp_functions, helper)
            if _decomp_calls_helper(decomp_calls, helper, paired_helper):
                continue
            rows.append(
                AutoInlineRow(
                    unit=unit,
                    caller=rf.name,
                    helper=helper,
                    helper_defined_in_our_object=paired_helper is not None,
                    caller_match_pct=pct_rounded,
                    unmatched_bytes=unmatched,
                    caller_size=int(rf.size),
                    decomp_caller_size=int(df.size),
                    helper_size=int(retail_by_name[helper].size),
                    retail_call_count=int(call_count),
                    decomp_caller=df.name,
                )
            )

    return sort_rows(rows)


def sort_rows(rows: Sequence[AutoInlineRow]) -> list[AutoInlineRow]:
    """Rank rows by caller unmatched bytes descending, then deterministically by identity."""
    return sorted(
        rows,
        key=lambda r: (-r.unmatched_bytes, r.unit, r.caller, r.helper),
    )


def load_report_match_percents(report_path: Path) -> dict[str, dict[str, float]]:
    """Load ``{unit_name: {function_name: fuzzy_match_percent}}`` from an objdiff report.json."""
    if not report_path.is_file():
        return {}
    data = json.loads(report_path.read_text(encoding="utf-8"))
    out: dict[str, dict[str, float]] = {}
    for unit in data.get("units", []):
        unit_name = str(unit.get("name", ""))
        fn_map: dict[str, float] = {}
        for fn in unit.get("functions", []):
            name = str(fn.get("name", ""))
            raw = fn.get("fuzzy_match_percent")
            if raw is None:
                fn_map[name] = 0.0
            else:
                try:
                    fn_map[name] = float(raw)
                except (TypeError, ValueError):
                    fn_map[name] = 0.0
        out[unit_name] = fn_map
    return out


def run_census(
    units: Sequence[ObjdiffUnit],
    report_match_percents: Mapping[str, Mapping[str, float]],
    *,
    unit_globs: Sequence[str] | None = None,
    include_stubs: bool = False,
    include_matched: bool = False,
) -> tuple[list[AutoInlineRow], int]:
    """Run the auto-inline census across *units*, returning ``(ranked_rows, units_scanned)``."""
    all_rows: list[AutoInlineRow] = []
    units_scanned = 0

    for unit in units:
        if not unit_matches_globs(unit.name, unit_globs):
            continue
        if not (
            unit.target_path
            and unit.target_path.is_file()
            and unit.base_path
            and unit.base_path.is_file()
        ):
            continue
        try:
            retail_fns = list_code_functions(unit.target_path)
            decomp_fns = list_code_functions(unit.base_path)
        except (ElfSymbolError, OSError):
            continue

        units_scanned += 1
        all_rows.extend(
            find_auto_inlines_in_unit(
                unit.name,
                retail_fns,
                decomp_fns,
                match_percents=report_match_percents.get(unit.name, {}),
                include_stubs=include_stubs,
                include_matched=include_matched,
            )
        )

    return sort_rows(all_rows), units_scanned


def format_table(rows: Sequence[AutoInlineRow], *, top: int = 0) -> str:
    """Format rows as an aligned plain-text report table."""
    shown = rows[:top] if top > 0 else rows
    lines = [
        f"{'UNM':>7} {'PCT':>6} {'DEF':>3} {'UNIT':<40} {'CALLER':<44} {'HELPER'}"
    ]
    for r in shown:
        def_str = "yes" if r.helper_defined_in_our_object else "no"
        lines.append(
            f"{r.unmatched_bytes:7.1f} {r.caller_match_pct:5.2f}% {def_str:>3} "
            f"{r.unit:<40} {r.caller:<44} {r.helper}"
        )
    return "\n".join(lines)


def build_payload(
    rows: Sequence[AutoInlineRow],
    *,
    region: str,
    report_path: Path,
    repo_root: Path,
    units_scanned: int,
    unit_globs: Sequence[str],
    include_stubs: bool,
    include_matched: bool,
) -> dict[str, Any]:
    try:
        report_label = str(report_path.relative_to(repo_root))
    except ValueError:
        report_label = str(report_path)
    return {
        "region": region,
        "report": report_label,
        "units_scanned": units_scanned,
        "units_with_hits": len({r.unit for r in rows}),
        "row_count": len(rows),
        "distinct_callers": len({(r.unit, r.caller) for r in rows}),
        "distinct_helpers": len({(r.unit, r.helper) for r in rows}),
        "helper_defined_yes": sum(1 for r in rows if r.helper_defined_in_our_object),
        "helper_defined_no": sum(1 for r in rows if not r.helper_defined_in_our_object),
        "filters": {
            "unit_globs": list(unit_globs),
            "include_stubs": include_stubs,
            "include_matched": include_matched,
        },
        "rows": [r.to_dict() for r in rows],
    }


def parse_args(argv: Sequence[str] | None = None) -> argparse.Namespace:
    ap = argparse.ArgumentParser(
        description="Census of same-TU helpers called in retail (R_PPC_REL24) that our build inlined.",
    )
    ap.add_argument(
        "--unit",
        action="append",
        dest="units",
        metavar="GLOB",
        help="glob filter for unit names (matches with or without main/ prefix; repeatable)",
    )
    ap.add_argument(
        "--json",
        dest="json_out",
        metavar="OUT",
        help="write JSON census output to OUT (use '-' for stdout)",
    )
    ap.add_argument(
        "--report",
        type=Path,
        default=None,
        help="path to objdiff report.json (default: build/<region>/report.json)",
    )
    ap.add_argument(
        "--region",
        default=None,
        help="build region (default from coop config, typically 'us')",
    )
    ap.add_argument(
        "--top",
        type=int,
        default=0,
        help="limit printed table rows to the top N (default: all)",
    )
    ap.add_argument(
        "--include-stubs",
        action="store_true",
        help="also include empty/return-0 stub callers (decomp size <= 8 < retail size)",
    )
    ap.add_argument(
        "--include-matched",
        action="store_true",
        help="also include callers already at 100%% match",
    )
    return ap.parse_args(argv)


def main(argv: Sequence[str] | None = None) -> int:
    args = parse_args(argv)
    config = load_config(None, _REPO)
    if args.region:
        config.region = args.region
    project = Project(config)
    report_path = args.report or (project.root / "build" / config.region / "report.json")
    units = project.load_objdiff_units()
    match_percents = load_report_match_percents(report_path)
    unit_globs = args.units or []

    rows, units_scanned = run_census(
        units,
        match_percents,
        unit_globs=unit_globs,
        include_stubs=args.include_stubs,
        include_matched=args.include_matched,
    )
    payload = build_payload(
        rows,
        region=config.region,
        report_path=report_path,
        repo_root=project.root,
        units_scanned=units_scanned,
        unit_globs=unit_globs,
        include_stubs=args.include_stubs,
        include_matched=args.include_matched,
    )

    if args.json_out == "-":
        print(json.dumps(payload, indent=2))
        return 0

    if args.json_out:
        out_path = Path(args.json_out)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")

    print(
        f"Auto-inline census ({config.region}): {payload['row_count']} rows "
        f"({payload['distinct_callers']} callers, {payload['distinct_helpers']} helpers) "
        f"across {payload['units_with_hits']}/{units_scanned} units "
        f"[helper_defined yes={payload['helper_defined_yes']} no={payload['helper_defined_no']}]"
    )
    if rows:
        print(format_table(rows, top=args.top))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

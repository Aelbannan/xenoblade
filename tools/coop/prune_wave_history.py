#!/usr/bin/env python3
"""Find (and optionally remove) bogus second-pass collect rows in wave_history.jsonl.

When ``wave collect <W>`` ran a second time on an already-collected wave (e.g.
WUNIT1, or WSTR1-04 after a mid-collect crash), it saw ``tree == orig`` and
appended duplicate ``verdict == "drop"`` collect rows for the exact same
``(wave, task, unit, symbol, src_sha)``.

Default mode is print-only (no writes). Pass ``--apply`` to rewrite the history
file with those bogus rows removed.

Usage:
    .venv/bin/python3 tools/coop/prune_wave_history.py [--wave WUNIT1] [--apply]
"""
from __future__ import annotations

import argparse
import json
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_HISTORY = ROOT / "tools" / "coop" / "land" / "state" / "wave_history.jsonl"


def find_bogus_collect_rows(
    lines: list[str],
    *,
    wave_filter: str | None = None,
) -> list[tuple[int, dict, str]]:
    """Return ``[(line_no_1based, row, first_verdict), ...]`` for bogus duplicate collect rows.

    A row is classified as a bogus second-pass collect row when:
    - it is a collect row (has ``wave``, ``task``, ``unit``, ``symbol``, ``verdict``);
    - its ``verdict`` is ``"drop"``; and
    - an earlier collect row already recorded the exact same
      ``(wave, task, unit, symbol, src_sha)``.
    """
    first_seen: dict[tuple[str, str, str, str, str], tuple[int, str]] = {}
    bogus: list[tuple[int, dict, str]] = []
    for idx, raw in enumerate(lines, 1):
        if not raw.strip():
            continue
        try:
            row = json.loads(raw)
        except json.JSONDecodeError:
            continue
        if not isinstance(row, dict):
            continue
        if not ("verdict" in row and "unit" in row and "symbol" in row):
            continue
        w = str(row.get("wave") or "")
        key = (
            w,
            str(row.get("task") or ""),
            str(row["unit"]),
            str(row["symbol"]),
            str(row.get("src_sha") or ""),
        )
        if key not in first_seen:
            first_seen[key] = (idx, str(row["verdict"]))
            continue
        if row.get("verdict") == "drop" and (wave_filter is None or w == wave_filter):
            bogus.append((idx, row, first_seen[key][1]))
    return bogus


def prune_history(
    history_path: Path,
    *,
    wave_filter: str | None = None,
    apply: bool = False,
) -> list[tuple[int, dict, str]]:
    """Inspect *history_path* and, when ``apply=True``, remove bogus duplicate collect rows."""
    lines = history_path.read_text(encoding="utf-8").splitlines()
    bogus = find_bogus_collect_rows(lines, wave_filter=wave_filter)
    if apply and bogus:
        drop_lines = {idx for idx, _, _ in bogus}
        kept = [raw for idx, raw in enumerate(lines, 1) if idx not in drop_lines]
        tmp = history_path.with_suffix(history_path.suffix + ".tmp")
        tmp.write_text("\n".join(kept) + ("\n" if kept else ""), encoding="utf-8")
        tmp.replace(history_path)
    return bogus


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Find/remove bogus second-pass collect rows in wave_history.jsonl.")
    ap.add_argument("--history", type=Path, default=DEFAULT_HISTORY, help="Path to wave_history.jsonl")
    ap.add_argument("--wave", default=None, help="Restrict to a single wave name (e.g. WUNIT1)")
    ap.add_argument("--apply", action="store_true", help="Rewrite the history file without the bogus rows")
    args = ap.parse_args(argv)

    if not args.history.is_file():
        print(f"ERROR: history file not found: {args.history}", file=sys.stderr)
        return 1

    bogus = prune_history(args.history, wave_filter=args.wave, apply=args.apply)
    by_wave = Counter(row.get("wave", "") for _, row, _ in bogus)
    for idx, row, first_verdict in bogus:
        print(
            f"L{idx}\t{row.get('wave')}\t{row.get('task')}\t{row.get('unit')}\t"
            f"{row.get('symbol')}\tfirst={first_verdict}\tbogus={row.get('verdict')}\t"
            f"sha={str(row.get('src_sha') or '')[:10]}"
        )
    summary = ", ".join(f"{w}={n}" for w, n in sorted(by_wave.items())) or "none"
    action = "REMOVED" if args.apply else "FOUND (dry-run; pass --apply to remove)"
    print(f"# {action}: {len(bogus)} bogus second-pass collect row(s) [{summary}] -> {args.history}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

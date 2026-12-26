#!/usr/bin/env python3
"""Regenerate ``assets/progress-map.svg`` from the target registry.

Renders a self-contained dark-card SVG dashboard summarizing decompilation
progress across the US ``main.dol`` code section (``0x80004000``–``0x804F9FA4``):

* Header with overall function completion badge and Monado accent bar
* Four summary KPI cards (matched functions, matched bytes, subsystems, state)
* Contiguous-run code-section address map colored by best match state per slice:
  - emerald ``#22c55e``  ``FULL_MATCH``
  - cyan    ``#38bdf8``  ``EQUIVALENT_MATCH``
  - amber   ``#f59e0b``  in progress
  - slate   ``#475569``  ``NOT_STARTED``
* Subsystem layout ribbon directly beneath the address map showing where
  ``kyoshin``, ``monolib``, ``RVL_SDK``, ``nw4r``, ``CriWare``, and runtime
  libraries live in memory
* Per-subsystem breakdown bars (function count, byte size, match percentage)
* Footer legend with exact tallies

Usage::

    .venv/bin/python3 tools/coop/progress_map.py            # rewrite the SVG
    .venv/bin/python3 tools/coop/progress_map.py --check    # exit 1 if stale
"""

from __future__ import annotations

import argparse
import json
import os
import sys
from collections import defaultdict
from xml.sax.saxutils import escape

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TARGETS_PATH = os.path.join(ROOT, "tools", "coop", "targets.json")
DEFAULT_OUT = os.path.join(ROOT, "assets", "progress-map.svg")

# Code-section address range covered by the map (US main.dol).
CODE_BASE = 0x80004000
CODE_END = 0x804F9FA4
COLUMNS = 560

# Match-state palette
COLOR_FULL = "#22c55e"
COLOR_EQUIV = "#38bdf8"
COLOR_IN_PROGRESS = "#f59e0b"
COLOR_NOT_STARTED = "#475569"

# Card & typography palette (self-contained dark card; reads cleanly on GitHub light & dark)
BG_TOP = "#0d1117"
BG_BOTTOM = "#111827"
CARD_BG = "#161b22"
CARD_BORDER = "#30363d"
TRACK_BG = "#21262d"
TEXT_PRIMARY = "#f0f6fc"
TEXT_SECONDARY = "#8b949e"
TEXT_MUTED = "#6e7681"
MONADO_RED = "#ef4444"
ETHER_CYAN = "#38bdf8"

FULL = "FULL_MATCH"
EQUIV = "EQUIVALENT_MATCH"
NOT_STARTED = "NOT_STARTED"

# Subsystem display metadata: (key, label, color)
SUBSYSTEM_META = [
    ("kyoshin", "kyoshin (Game)", "#ef4444"),
    ("monolib", "monolib (Engine)", "#38bdf8"),
    ("RVL_SDK", "RVL_SDK (Wii SDK)", "#a78bfa"),
    ("nw4r", "nw4r (NintendoWare)", "#f59e0b"),
    ("CriWare", "CriWare (Middleware)", "#14b8a6"),
    ("runtime", "EABI / NdevExi2A", "#64748b"),
]
SUBSYSTEM_COLORS = {k: c for k, _, c in SUBSYSTEM_META}


def _parse_addr(value) -> int | None:
    if value is None:
        return None
    try:
        return int(value, 16) if isinstance(value, str) else int(value)
    except ValueError:
        return None


def _parse_size(value) -> int:
    if value is None:
        return 0
    if isinstance(value, int):
        return max(0, value)
    s = str(value).strip()
    try:
        return max(0, int(s, 16) if s.lower().startswith("0x") else int(s, 10))
    except ValueError:
        return 0


def _subsystem_key(unit: str | None) -> str:
    top = (unit or "").split("/")[0]
    if top in ("kyoshin", "monolib", "RVL_SDK", "nw4r", "CriWare"):
        return top
    return "runtime"


def _fmt_bytes(num_bytes: int) -> str:
    if num_bytes >= 1024 * 1024:
        return f"{num_bytes / (1024 * 1024):.2f} MiB"
    return f"{num_bytes / 1024:.1f} KiB"


def tally(targets):
    """Return (full, equiv, in_progress, not_started, accepted, total)."""
    full = equiv = prog = ns = 0
    for t in targets:
        s = t.get("status")
        if s == FULL:
            full += 1
        elif s == EQUIV:
            equiv += 1
        elif s == NOT_STARTED:
            ns += 1
        else:
            prog += 1
    return full, equiv, prog, ns, full + equiv, len(targets)


def byte_totals(targets):
    """Return (accepted_bytes, total_bytes) across sized function targets."""
    accepted_b = total_b = 0
    for t in targets:
        if t.get("kind") != "function":
            continue
        sz = _parse_size(t.get("size"))
        if sz <= 0:
            continue
        total_b += sz
        if t.get("status") in (FULL, EQUIV):
            accepted_b += sz
    return accepted_b, total_b


def subsystem_stats(targets):
    """Aggregate per-subsystem counts and bytes."""
    stats = {k: {"total": 0, "accepted": 0, "full": 0, "bytes": 0} for k, _, _ in SUBSYSTEM_META}
    for t in targets:
        key = _subsystem_key(t.get("unit"))
        st = stats[key]
        st["total"] += 1
        st["bytes"] += _parse_size(t.get("size"))
        s = t.get("status")
        if s == FULL:
            st["full"] += 1
            st["accepted"] += 1
        elif s == EQUIV:
            st["accepted"] += 1
    return stats


def slice_colors(targets, n=COLUMNS, base=CODE_BASE, end=CODE_END):
    """Map each address-bearing target to a slice; pick best match color per slice."""
    step = (end - base) / n
    best = {}
    priority = {
        COLOR_NOT_STARTED: 0,
        COLOR_IN_PROGRESS: 1,
        COLOR_EQUIV: 2,
        COLOR_FULL: 3,
    }
    for t in targets:
        addr = _parse_addr(t.get("address"))
        if addr is None or not (base <= addr <= end):
            continue
        sz = max(4, _parse_size(t.get("size")))
        lo = min(n - 1, int((addr - base) / step))
        hi = min(n - 1, int((min(end, addr + sz - 1) - base) / step))
        s = t.get("status")
        color = (
            COLOR_FULL
            if s == FULL
            else COLOR_EQUIV
            if s == EQUIV
            else COLOR_NOT_STARTED
            if s == NOT_STARTED
            else COLOR_IN_PROGRESS
        )
        for idx in range(lo, hi + 1):
            prev = best.get(idx)
            if prev is None or priority[color] > priority[prev]:
                best[idx] = color
    return best


def slice_subsystems(targets, n=COLUMNS, base=CODE_BASE, end=CODE_END):
    """Pick dominant subsystem color per address slice."""
    step = (end - base) / n
    buckets: dict[int, dict[str, int]] = defaultdict(lambda: defaultdict(int))
    for t in targets:
        addr = _parse_addr(t.get("address"))
        if addr is None or not (base <= addr <= end):
            continue
        sz = max(4, _parse_size(t.get("size")))
        lo = min(n - 1, int((addr - base) / step))
        hi = min(n - 1, int((min(end, addr + sz - 1) - base) / step))
        key = _subsystem_key(t.get("unit"))
        for idx in range(lo, hi + 1):
            buckets[idx][key] += sz
    out = {}
    for idx, counts in buckets.items():
        dominant = max(counts.items(), key=lambda kv: kv[1])[0]
        out[idx] = SUBSYSTEM_COLORS[dominant]
    return out


def _merge_runs(slices: dict[int, str]):
    """Merge contiguous same-color slice indices into (start, length, color) runs."""
    if not slices:
        return []
    runs = []
    keys = sorted(slices)
    run_start = keys[0]
    run_len = 1
    run_color = slices[run_start]
    for k in keys[1:]:
        c = slices[k]
        if k == run_start + run_len and c == run_color:
            run_len += 1
        else:
            runs.append((run_start, run_len, run_color))
            run_start = k
            run_len = 1
            run_color = c
    runs.append((run_start, run_len, run_color))
    return runs


def _axis_x(addr: int, bar_x: float, bar_w: float, base=CODE_BASE, end=CODE_END) -> float:
    return round(bar_x + (addr - base) / (end - base) * bar_w, 1)


def render(counts, byte_counts, sub_stats, match_slices, sub_slices) -> str:
    """Assemble the dark-card SVG dashboard."""
    full, equiv, prog, ns, accepted, total = counts
    accepted_bytes, total_bytes = byte_counts
    pct_funcs = (accepted / total * 100.0) if total else 0.0
    pct_bytes = (accepted_bytes / total_bytes * 100.0) if total_bytes else 0.0

    W = 1200
    H = 560
    PAD = 36
    INNER_W = W - 2 * PAD  # 1128

    is_complete = accepted == total and total > 0
    badge_stroke = COLOR_FULL if is_complete else ETHER_CYAN
    badge_text_color = COLOR_FULL if is_complete else ETHER_CYAN
    status_label = "100% FULL_MATCH" if full == total and total > 0 else (
        "100% ACCEPTED" if is_complete else f"{prog} IN PROGRESS"
    )

    out = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" '
        f'viewBox="0 0 {W} {H}" role="img" '
        f'aria-label="Xenoblade Chronicles (Wii) Decompilation Progress: {accepted:,} of {total:,} functions matched">',
        "  <defs>",
        '    <linearGradient id="bg-grad" x1="0" y1="0" x2="0" y2="1">',
        f'      <stop offset="0%" stop-color="{BG_TOP}"/>',
        f'      <stop offset="100%" stop-color="{BG_BOTTOM}"/>',
        "    </linearGradient>",
        '    <linearGradient id="monado-accent" x1="0" y1="0" x2="1" y2="0">',
        f'      <stop offset="0%" stop-color="{MONADO_RED}"/>',
        '      <stop offset="55%" stop-color="#f97316"/>',
        f'      <stop offset="100%" stop-color="{ETHER_CYAN}"/>',
        "    </linearGradient>",
        '    <clipPath id="map-clip">',
        f'      <rect x="{PAD}" y="226" width="{INNER_W}" height="64" rx="6"/>',
        "    </clipPath>",
        '    <clipPath id="sub-clip">',
        f'      <rect x="{PAD}" y="296" width="{INNER_W}" height="10" rx="4"/>',
        "    </clipPath>",
        "  </defs>",
        "",
        "  <!-- Outer Card -->",
        f'  <rect x="0.5" y="0.5" width="{W - 1}" height="{H - 1}" rx="14" '
        f'fill="url(#bg-grad)" stroke="{CARD_BORDER}" stroke-width="1"/>',
        f'  <rect x="1" y="1" width="{W - 2}" height="4" rx="2" fill="url(#monado-accent)"/>',
        "",
        "  <!-- Subtle Monado Ring Motif (top-left icon) -->",
        '  <g transform="translate(36, 30)">',
        f'    <circle cx="20" cy="20" r="18" fill="none" stroke="{MONADO_RED}" stroke-width="2.5" opacity="0.9"/>',
        f'    <circle cx="20" cy="20" r="10.5" fill="none" stroke="{ETHER_CYAN}" stroke-width="2" opacity="0.95"/>',
        f'    <circle cx="20" cy="20" r="3.5" fill="{ETHER_CYAN}"/>',
        f'    <line x1="20" y1="2" x2="20" y2="8" stroke="{MONADO_RED}" stroke-width="2.2" stroke-linecap="round"/>',
        f'    <line x1="20" y1="32" x2="20" y2="38" stroke="{MONADO_RED}" stroke-width="2.2" stroke-linecap="round"/>',
        "  </g>",
        "",
        "  <!-- Header Title & Hero Pill -->",
        f'  <text x="90" y="48" font-family="ui-sans-serif, -apple-system, BlinkMacSystemFont, Segoe UI, sans-serif" '
        f'font-size="22" font-weight="700" fill="{TEXT_PRIMARY}" letter-spacing="0.4">'
        f"Xenoblade Chronicles (Wii)</text>",
        f'  <text x="90" y="70" font-family="ui-sans-serif, -apple-system, BlinkMacSystemFont, Segoe UI, sans-serif" '
        f'font-size="13" fill="{TEXT_SECONDARY}">'
        f"US main.dol · Byte-Matching Decompilation Progress (0x{CODE_BASE:08X} – 0x{CODE_END:08X})</text>",
        "",
        f'  <rect x="{W - PAD - 216}" y="26" width="216" height="48" rx="10" '
        f'fill="{CARD_BG}" stroke="{badge_stroke}" stroke-width="1.5"/>',
        f'  <text x="{W - PAD - 108}" y="49" text-anchor="middle" '
        f'font-family="ui-sans-serif, -apple-system, BlinkMacSystemFont, Segoe UI, sans-serif" '
        f'font-size="20" font-weight="800" fill="{badge_text_color}">{pct_funcs:.1f}% Matched</text>',
        f'  <text x="{W - PAD - 108}" y="66" text-anchor="middle" '
        f'font-family="ui-monospace, SFMono-Regular, Menlo, monospace" '
        f'font-size="11" fill="{TEXT_SECONDARY}">{accepted:,} / {total:,} functions</text>',
    ]

    # 4 KPI Cards
    kpi_y = 96
    kpi_h = 74
    kpi_gap = 16
    kpi_w = (INNER_W - 3 * kpi_gap) / 4
    kpis = [
        ("MATCHED FUNCTIONS", f"{accepted:,} / {total:,}", f"{full:,} FULL_MATCH · {equiv:,} EQUIV", COLOR_FULL),
        ("MATCHED CODE BYTES", _fmt_bytes(accepted_bytes), f"{accepted_bytes:,} / {total_bytes:,} B ({pct_bytes:.1f}%)", ETHER_CYAN),
        ("CODE LIBRARIES", "7 Subsystems", "kyoshin · monolib · RVL · nw4r · CriWare", "#a78bfa"),
        ("BUILD STATUS", status_label, "US main.dol · MWCC Wii/1.3 & Wii/1.1", COLOR_FULL if is_complete else COLOR_IN_PROGRESS),
    ]
    out.append("")
    out.append("  <!-- KPI Summary Strip -->")
    for i, (label, big, sub, accent) in enumerate(kpis):
        x = round(PAD + i * (kpi_w + kpi_gap), 1)
        out.extend([
            f'  <rect x="{x}" y="{kpi_y}" width="{kpi_w:.1f}" height="{kpi_h}" rx="9" '
            f'fill="{CARD_BG}" stroke="{CARD_BORDER}" stroke-width="1"/>',
            f'  <rect x="{x}" y="{kpi_y + 14}" width="3" height="{kpi_h - 28}" rx="1.5" fill="{accent}"/>',
            f'  <text x="{x + 16}" y="{kpi_y + 22}" font-family="ui-sans-serif, -apple-system, sans-serif" '
            f'font-size="10.5" font-weight="600" fill="{TEXT_MUTED}" letter-spacing="0.8">{escape(label)}</text>',
            f'  <text x="{x + 16}" y="{kpi_y + 46}" font-family="ui-sans-serif, -apple-system, sans-serif" '
            f'font-size="19" font-weight="700" fill="{TEXT_PRIMARY}">{escape(big)}</text>',
            f'  <text x="{x + 16}" y="{kpi_y + 63}" font-family="ui-sans-serif, -apple-system, sans-serif" '
            f'font-size="11" fill="{TEXT_SECONDARY}">{escape(sub)}</text>',
        ])

    # Code-section address map
    out.extend([
        "",
        "  <!-- Code Section Address Map -->",
        f'  <text x="{PAD}" y="200" font-family="ui-sans-serif, -apple-system, sans-serif" '
        f'font-size="12" font-weight="600" fill="{TEXT_PRIMARY}" letter-spacing="0.5">'
        f"CODE SECTION ADDRESS MAP</text>",
        f'  <text x="{W - PAD}" y="200" text-anchor="end" font-family="ui-sans-serif, -apple-system, sans-serif" '
        f'font-size="11.5" fill="{TEXT_SECONDARY}">Top: match state per slice · Bottom: subsystem memory layout</text>',
        f'  <rect x="{PAD}" y="226" width="{INNER_W}" height="64" rx="6" fill="{TRACK_BG}"/>',
        '  <g clip-path="url(#map-clip)">',
    ])
    col_w = INNER_W / COLUMNS
    for start, length, color in _merge_runs(match_slices):
        rx = round(PAD + start * col_w, 2)
        rw = round(length * col_w + 0.3, 2)
        out.append(f'    <rect x="{rx}" y="226" width="{rw}" height="64" fill="{color}"/>')
    out.append("  </g>")
    out.append(
        f'  <rect x="{PAD}" y="226" width="{INNER_W}" height="64" rx="6" '
        f'fill="none" stroke="{CARD_BORDER}" stroke-width="1"/>'
    )

    # Subsystem memory layout ribbon
    out.append(f'  <rect x="{PAD}" y="296" width="{INNER_W}" height="10" rx="4" fill="{TRACK_BG}"/>')
    out.append('  <g clip-path="url(#sub-clip)">')
    for start, length, color in _merge_runs(sub_slices):
        rx = round(PAD + start * col_w, 2)
        rw = round(length * col_w + 0.3, 2)
        out.append(f'    <rect x="{rx}" y="296" width="{rw}" height="10" fill="{color}" opacity="0.9"/>')
    out.append("  </g>")

    # Address axis labels
    axis_y = 326
    axis_ticks = [
        (CODE_BASE, PAD, "start"),
        (0x80100000, _axis_x(0x80100000, PAD, INNER_W), "middle"),
        (0x80200000, _axis_x(0x80200000, PAD, INNER_W), "middle"),
        (0x80300000, _axis_x(0x80300000, PAD, INNER_W), "middle"),
        (0x80400000, _axis_x(0x80400000, PAD, INNER_W), "middle"),
        (CODE_END, W - PAD, "end"),
    ]
    for addr, ax, anchor in axis_ticks:
        out.append(
            f'  <text x="{ax}" y="{axis_y}" text-anchor="{anchor}" '
            f'font-family="ui-monospace, SFMono-Regular, Menlo, monospace" '
            f'font-size="11" fill="{TEXT_MUTED}">0x{addr:08X}</text>'
        )

    # Subsystem breakdown (2-column x 3-row grid)
    out.extend([
        "",
        "  <!-- Subsystem Breakdown -->",
        f'  <text x="{PAD}" y="358" font-family="ui-sans-serif, -apple-system, sans-serif" '
        f'font-size="12" font-weight="600" fill="{TEXT_PRIMARY}" letter-spacing="0.5">'
        f"SUBSYSTEM BREAKDOWN</text>",
    ])
    col_gap = 28
    half_w = (INNER_W - col_gap) / 2
    grid_top = 374
    row_h = 44
    for idx, (key, label, color) in enumerate(SUBSYSTEM_META):
        col = idx % 2
        row = idx // 2
        x = round(PAD + col * (half_w + col_gap), 1)
        y = grid_top + row * row_h
        st = sub_stats[key]
        s_tot = st["total"]
        s_acc = st["accepted"]
        s_pct = (s_acc / s_tot * 100.0) if s_tot else 0.0
        fill_w = round(half_w * (s_pct / 100.0), 1)
        meta_str = f"{s_acc:,}/{s_tot:,} · {_fmt_bytes(st['bytes'])} · {s_pct:.1f}%"

        out.extend([
            f'  <circle cx="{x + 5}" cy="{y + 7}" r="4.5" fill="{color}"/>',
            f'  <text x="{x + 17}" y="{y + 11}" font-family="ui-sans-serif, -apple-system, sans-serif" '
            f'font-size="12.5" font-weight="600" fill="{TEXT_PRIMARY}">{escape(label)}</text>',
            f'  <text x="{x + half_w:.1f}" y="{y + 11}" text-anchor="end" '
            f'font-family="ui-monospace, SFMono-Regular, Menlo, monospace" '
            f'font-size="11.5" fill="{TEXT_SECONDARY}">{escape(meta_str)}</text>',
            f'  <rect x="{x}" y="{y + 19}" width="{half_w:.1f}" height="8" rx="4" fill="{TRACK_BG}"/>',
            f'  <rect x="{x}" y="{y + 19}" width="{fill_w}" height="8" rx="4" fill="{color}" opacity="0.92"/>',
        ])

    # Footer divider + Legend
    foot_y = 516
    out.extend([
        "",
        "  <!-- Footer Legend -->",
        f'  <line x1="{PAD}" y1="{foot_y}" x2="{W - PAD}" y2="{foot_y}" stroke="{CARD_BORDER}" stroke-width="1"/>',
    ])
    legend_items = [
        (COLOR_FULL, f"FULL_MATCH  {full:,}"),
        (COLOR_EQUIV, f"EQUIVALENT  {equiv:,}"),
        (COLOR_IN_PROGRESS, f"In progress  {prog:,}"),
        (COLOR_NOT_STARTED, f"Not started  {ns:,}"),
    ]
    lx = float(PAD)
    ly = foot_y + 24
    for color, label in legend_items:
        out.extend([
            f'  <rect x="{lx:.1f}" y="{ly - 9}" width="11" height="11" rx="3" fill="{color}"/>',
            f'  <text x="{lx + 17:.1f}" y="{ly}" font-family="ui-sans-serif, -apple-system, sans-serif" '
            f'font-size="12" fill="{TEXT_SECONDARY}">{escape(label)}</text>',
        ])
        lx += 17 + len(label) * 6.9 + 24

    out.append(
        f'  <text x="{W - PAD}" y="{ly}" text-anchor="end" '
        f'font-family="ui-monospace, SFMono-Regular, Menlo, monospace" '
        f'font-size="11" fill="{TEXT_MUTED}">Generated from tools/coop/targets.json</text>'
    )
    out.append("</svg>")
    return "\n".join(out) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    ap.add_argument(
        "--check",
        action="store_true",
        help="exit 1 if the SVG is stale instead of rewriting it",
    )
    ap.add_argument("--out", default=DEFAULT_OUT, help="output path (default: %(default)s)")
    args = ap.parse_args(argv)

    with open(TARGETS_PATH, encoding="utf-8") as fh:
        targets = json.load(fh)["targets"]

    counts = tally(targets)
    full, equiv, prog, ns, accepted, total = counts
    print(
        f"accepted {accepted}/{total} ({accepted / total * 100:.1f}%) — "
        f"FULL_MATCH {full} · EQUIVALENT_MATCH {equiv} · in progress {prog} · "
        f"not started {ns}"
    )

    svg = render(
        counts,
        byte_totals(targets),
        subsystem_stats(targets),
        slice_colors(targets),
        slice_subsystems(targets),
    )

    if args.check:
        try:
            with open(args.out, encoding="utf-8") as fh:
                current = fh.read()
        except OSError:
            print(f"{args.out}: missing", file=sys.stderr)
            return 1
        if current == svg:
            return 0
        print(
            f"{args.out} is stale — regenerate with {os.path.basename(__file__)}",
            file=sys.stderr,
        )
        return 1

    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, "w", encoding="utf-8") as fh:
        fh.write(svg)
    print(f"wrote {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

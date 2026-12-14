"""Low-touch wave pipeline for cheap matching agents.

The orchestrator's own context is the expensive part of a wave, so every step
here is designed to be one command with a compact summary:

    python -m tools.coop.land wave census [--dry]             # residual census of every unit (~5 min)
    python -m tools.coop.land wave select W --n 20            # 50-90% structural leverage pool (default)
    python -m tools.coop.land wave select W --mode unit       # 1-3 non-✓ unit finishers (<=0x800 unmatched)
    python -m tools.coop.land wave select W --pool survivors  # old 80-99.99% closest-first pool
    python -m tools.coop.land wave select W --pool plan --plan <json> [--causes a,b] [--n N]
    python -m tools.coop.land wave prep W                     # packs, prompts, owned files, originals
      (launch agents from the printed table with notifications off)
    python -m tools.coop.land wave wait W [--timeout S]       # blocks until every task wrote its .result
    python -m tools.coop.land wave collect W                  # harvest + auto-screen -> one table
    python -m tools.coop.land wave queue W T... --out Q       # write the land-gate queue for accepted tasks

Layout: /tmp/xb/waves/<W>/{targets.tsv, <T>.prompt, <T>.files, <T>.result,
<T>/orig/..., <T>/final/..., summary.tsv}; patches go to /tmp/xb/plans/<T>.patch,
auto-held ones to /tmp/xb/plans/held/.  Task outcomes are appended to
tools/coop/land/state/wave_history.jsonl (per symbol for unit tasks) so later
selections skip functions already tried at the same source state.

Selection policy:
- Default (`--mode func --pool inverted`): structural 50-90% band (structural >= 1,
  size <= 0x400), ranked by leverage — fewer structural diffs per byte, units
  close to completion, and functions sharing a class with other targets — rather
  than highest % so cheap workers avoid 90-99% survivor walls. `--pool survivors`
  restores the old 80-99.99% closest-first ranking.
- Unit mode (`--mode unit`): units with 1-3 non-✓ functions left and <= 0x800
  unmatched code, one task per unit with comma-joined symbols in targets.tsv.
- Ownership is the TU source plus its own non-hub header (never >10-TU hub
  headers).
"""
from __future__ import annotations

import concurrent.futures as cf
import hashlib
import json
import math
import re
import shutil
import subprocess
import sys
import time
from collections import Counter
from pathlib import Path
from typing import Sequence

from tools.coop import faithful
from tools.coop.land import bans, ledger, pack

ROOT = pack.ROOT
PY = sys.executable
WAVES = Path("/tmp/xb/waves")
PLANS = Path("/tmp/xb/plans")
PACKS = Path("/tmp/xb/packs")
CENSUS = ledger.STATE / "residual_census.json"
HISTORY = ledger.STATE / "wave_history.jsonl"
LAST_SNAPSHOT = ledger.STATE / "last_snapshot.json"
PLAN_META = "plan_meta.json"
COLLECTED_MARKER = "collected.done"
PLAN_SKIP_CAUSES = frozenset({
    "weak_string_dedup_and_header_name",
    "ps_asm_sda21_limitation",
    "split_ownership",
    "symbol_rename_stringbase",
    "symbol_metadata_or_reloc",
})

CLEANUP_DEFAULT_COUNTERS = (
    "label",
    "ban:premangled",
    "ban:premangled_c_decl",
    "mangled_c",
)

MODELS = {
    "hy4": "opencode-go/hy4-flash-free",
    "ds": "opencode-go/deepseek-v4.1-flash",
    "muse": "opencode-go/muse-ember-1.1-free",
}

PROMPT = """\
You are a decompilation matching agent on a Wii game decomp (MWCC compiler, PowerPC).
Repo: {root}

Your whole task brief is in {pack}. Read it first, completely: it has the rules,
the class declarations and includes, the current source of your function(s), and
the retail-vs-decomp instruction diff(s).

You may edit ONLY the files listed under "Files" in the brief (at most the TU
source and its own non-hub header — never hub headers or other TUs). If a fix
needs a hub-header or callee change outside those files, stop and report
`BLOCKED {task}: <class>: <what>` (e.g. `type-missing` or `callee-signature`).
Never run git, never run `python -m tools.coop.land`, never edit tools/,
config/, configure.py or *.ctx.c. If your task requires retail symbol renames,
do NOT edit `config/*/symbols.txt` — write one `old=new` pair per line to
`/tmp/xb/plans/{task}.renames` and verify locally with
`.venv/bin/python3 tools/coop/hexdiff.py <unit> --all --pair-alias OLD=NEW ...`
(the land gate applies those renames when landing). Scratch files go under
/tmp/xb/{task}/ only. Use .venv/bin/python3.

When you finish (DONE, BLOCKED, or PARTIAL), your LAST action must be writing a
one-line result file:

    {result}

containing exactly one line, e.g.
    DONE {task}: <one-line summary> (<before>% -> 100%)
    BLOCKED {task}: <class>: <what> (<pct>%)
    PARTIAL {task}: <one-line summary> (<before>% -> <after>%)
Then reply with the same line and stop.
"""


# --------------------------------------------------------------------------- census
def _units() -> list[str]:
    d = json.loads((ROOT / "objdiff.json").read_text())
    return [u["name"].removeprefix("main/") for u in d.get("units", [])
            if u.get("base_path") and u.get("target_path")]


def _unit_rows(unit: str) -> tuple[str, list[dict] | str]:
    try:
        r = subprocess.run([PY, "tools/coop/hexdiff.py", unit, "--all", "--json", "--no-build", "--no-baseline"],
                           cwd=ROOT, capture_output=True, text=True, timeout=600)
        d = json.loads(r.stdout)
    except Exception as e:  # noqa: BLE001
        return unit, f"error: {e!r}"[:200]
    keep = ("symbol", "mark", "objdiff_percent", "structural", "reg_swap", "pure_reg_swap",
            "retail_size", "decomp_size", "unpaired")
    return unit, [{k: f.get(k) for k in keep} for f in d.get("functions", [])]


def _resolve_snapshot_path(snapshot_path: Path | None = None) -> Path:
    """Resolve the land-gate snapshot path without leaking real repo state into tmpdir tests."""
    if snapshot_path is not None:
        return snapshot_path
    default_snap = ledger.STATE / "last_snapshot.json"
    if LAST_SNAPSHOT != default_snap:
        return LAST_SNAPSHOT
    if ROOT.resolve() != ledger.ROOT.resolve():
        return ROOT / "tools" / "coop" / "land" / "state" / "last_snapshot.json"
    return LAST_SNAPSHOT


def _load_snapshot_matched(
    *,
    report_path: Path | None = None,
    snapshot_path: Path | None = None,
) -> set[tuple[str, str]]:
    """Return ``{(unit_without_main, symbol)}`` marked ✓ in ``last_snapshot.json``.

    Only applied when ``last_snapshot.json`` exists and is newer than
    ``report.json`` (or ``report.json`` does not exist). This keeps
    ``wave census`` and ``wave select`` fresh after ``land apply --isolated``
    publishes a passing snapshot before the next main-tree checkpoint build.
    """
    snap_p = _resolve_snapshot_path(snapshot_path)
    if not snap_p.is_file():
        return set()
    rep_p = report_path if report_path is not None else (ROOT / "build" / "us" / "report.json")
    try:
        if rep_p.is_file() and snap_p.stat().st_mtime <= rep_p.stat().st_mtime:
            return set()
        snap = json.loads(snap_p.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return set()
    matched: set[tuple[str, str]] = set()
    for uname, rec in (snap.get("units") or {}).items():
        if not isinstance(rec, dict):
            continue
        clean = str(uname).removeprefix("main/")
        for sym, mark in (rec.get("fns") or {}).items():
            if mark == "✓":
                matched.add((clean, str(sym)))
    return matched


def _is_pool_blocked_history(prev: dict | None) -> bool:
    """True when a history entry tags the symbol as ``pool-blocked:<unit>``."""
    if not prev:
        return False
    for k in ("tag", "result", "note", "verdict"):
        val = prev.get(k)
        if isinstance(val, str) and "pool-blocked:" in val:
            return True
    return False


def _detect_pool_only(
    units_rows: dict[str, list[dict]],
    snap_matched: set[tuple[str, str]],
) -> tuple[set[tuple[str, str]], dict[str, str]]:
    """Identify pool-only ◇ ``(unit, symbol)`` pairs and per-unit first-user blockers.

    Uses ``tools.coop.floatpool.census`` over units containing ◇ rows when
    built objects exist; also respects explicit ``pool_only`` /
    ``first_user_blocker`` annotations on census rows and falls back to
    marking 100%-fuzzy ◇ rows when objects are absent (e.g. pure-JSON tests).
    """
    pool_only: set[tuple[str, str]] = set()
    blockers: dict[str, str] = {}
    diamond_units: set[str] = set()
    for unit, rows in units_rows.items():
        for r in rows:
            sym = r.get("symbol")
            if not sym or (unit, sym) in snap_matched:
                continue
            if r.get("pool_only") is True:
                pool_only.add((unit, sym))
                blk = r.get("first_user_blocker")
                if blk:
                    blockers.setdefault(unit, str(blk))
            elif r.get("mark") == "◇" and r.get("pool_only") is not False:
                diamond_units.add(unit)

    scanned_units: set[str] = set()
    if diamond_units and (ROOT / "objdiff.json").is_file():
        from tools.coop.floatpool import census as fp_census

        for res in fp_census.scan_floatpool(ROOT, unit_filter=diamond_units):
            u = res["unit"].removeprefix("main/")
            scanned_units.add(u)
            fns = res["pool_only"] + res["pool_value_diff"]
            for f in fns:
                pool_only.add((u, f["fn"]))
            if fns and res.get("first_user_blocker"):
                blockers.setdefault(u, str(res["first_user_blocker"]))

    # Fallback for units without built objects on disk (e.g. unit tests with synthetic census).
    for unit in diamond_units - scanned_units:
        for r in units_rows.get(unit, ()):
            sym = r.get("symbol")
            if (
                sym
                and (unit, sym) not in snap_matched
                and r.get("mark") == "◇"
                and r.get("pool_only") is not False
                and (r.get("objdiff_percent") or 0.0) >= 100.0
            ):
                pool_only.add((unit, sym))
                blk = r.get("first_user_blocker")
                if blk:
                    blockers.setdefault(unit, str(blk))
    return pool_only, blockers


def census(
    jobs: int = 8,
    *,
    dry: bool = False,
    out_path: Path | None = None,
    report_path: Path | None = None,
    snapshot_path: Path | None = None,
) -> dict:
    units = _units()
    out: dict = {"time": time.time(), "units": {}, "errors": {}}
    with cf.ThreadPoolExecutor(jobs) as ex:
        for unit, rows in ex.map(_unit_rows, units):
            (out["errors"] if isinstance(rows, str) else out["units"])[unit] = rows
    snap_matched = _load_snapshot_matched(report_path=report_path, snapshot_path=snapshot_path)
    if snap_matched:
        overlaid = 0
        for unit, rows in out["units"].items():
            for r in rows:
                if r.get("mark") != "✓" and (unit, r.get("symbol")) in snap_matched:
                    r["mark"] = "✓"
                    r["objdiff_percent"] = 100.0
                    r["structural"] = 0
                    r["reg_swap"] = 0
                    r["pure_reg_swap"] = 0
                    r["unpaired"] = False
                    overlaid += 1
        if overlaid:
            print(
                f"# census: overlaid {overlaid} ✓ mark(s) from fresher last_snapshot.json",
                file=sys.stderr,
            )
    if not dry:
        target = out_path or CENSUS
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(json.dumps(out))
    elif out_path is not None:
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(json.dumps(out))
    return out


# --------------------------------------------------------------------------- selection
def _file_sha(rel: str) -> str:
    p = ROOT / rel
    return hashlib.sha1(p.read_bytes()).hexdigest() if p.is_file() else ""


def in_flight_waves(waves_dir: Path | None = None, *, exclude: str | None = None) -> list[str]:
    """Return sorted wave names that have ``agents.json`` and have not been collected."""
    base = WAVES if waves_dir is None else waves_dir
    if not base.is_dir():
        return []
    active: list[str] = []
    for d in sorted(base.iterdir()):
        if not d.is_dir():
            continue
        if exclude is not None and d.name == exclude:
            continue
        if not (d / "agents.json").is_file():
            continue
        if (d / COLLECTED_MARKER).is_file() or (d / "summary.tsv").is_file():
            continue
        active.append(d.name)
    return active


def in_flight_files(waves_dir: Path | None = None, *, exclude: str | None = None) -> set[str]:
    """Return repo-relative paths from every ``<task>.files`` in any in-flight wave."""
    base = WAVES if waves_dir is None else waves_dir
    files: set[str] = set()
    for w in in_flight_waves(base, exclude=exclude):
        d = base / w
        for fp in sorted(d.glob("*.files")):
            if not fp.is_file():
                continue
            for line in fp.read_text(encoding="utf-8", errors="replace").splitlines():
                rel = line.strip().lstrip("./").replace("\\", "/")
                if rel:
                    files.add(rel)
    return files


def _dirty_main_tree_files(ledger_path: Path | None = None) -> set[str]:
    """Return gated files in ``ROOT`` whose bytes differ from the ledger."""
    if ledger_path is None and ROOT.resolve() != ledger.ROOT.resolve():
        try:
            ledger.LEDGER.resolve().relative_to(ROOT.resolve())
        except ValueError:
            return set()
    lp = ledger.LEDGER if ledger_path is None else ledger_path
    if not lp.is_file():
        return set()
    return set(ledger.unledgered(ledger.tree_hashes(ROOT), ledger=lp))


def _history() -> dict[tuple[str, str], dict]:
    h: dict[tuple[str, str], dict] = {}
    if HISTORY.is_file():
        for line in HISTORY.read_text().splitlines():
            if line.strip():
                r = json.loads(line)
                if "unit" in r and "symbol" in r:  # decision lines (wave decide/record) carry neither
                    h[(r["unit"], r["symbol"])] = r
    return h


def _symbol_class(symbol: str) -> str:
    """Qualified C++ class name from a CodeWarrior mangled symbol, or ``''``.

    Examples: ``foo__Q22cf3BarFv`` -> ``cf::Bar``; ``__ct__5CProcFv`` -> ``CProc``;
    plain C / free functions / unnamed namespaces -> ``''``.
    """
    idx = symbol.find("__", 2 if symbol.startswith("__") else 0)
    if idx == -1:
        return ""
    rest = symbol[idx + 2:]
    if not rest or rest.startswith("F"):
        return ""
    m = re.match(r"Q(\d)", rest)
    count, i = (int(m.group(1)), 2) if m else (1, 0)
    parts: list[str] = []
    for _ in range(count):
        d = re.match(r"\d+", rest[i:])
        if not d:
            return ""
        n = int(d.group(0))
        i += len(d.group(0))
        if i + n > len(rest):
            return ""
        part = rest[i:i + n]
        if not re.match(r"[A-Za-z_]\w*$", part):
            return ""
        parts.append(part)
        i += n
    return "::".join(parts)


def _func_leverage_key(
    item: tuple[str, dict, str, list[str], int, str],
    cls_counts: Counter[str],
) -> tuple[float, int, int, int, str]:
    """Rank structural 50-90% candidates by leverage:
    fewer structural diffs per byte, units close to completion, and shared-class peers.
    """
    _, r, _, _, unit_rem, cls = item
    sz = r.get("retail_size") or 0
    st = max(r.get("structural") or 1, 1)
    peers = (cls_counts[cls] - 1) if cls else 0
    bytes_per_struct = sz / st
    completion_boost = 1.0 + 2.0 / max(unit_rem, 1)
    class_boost = 1.0 + 0.5 * math.log2(1 + peers)
    score = bytes_per_struct * completion_boost * class_boost
    return (-score, unit_rem, -peers, -sz, r["symbol"])


def _func_survivors_key(item: tuple[str, dict, str, list[str], int, str]) -> tuple[int, float, int]:
    """Legacy 80-99.99% closest-first ranking: few structural diffs, high %, small size."""
    _, r, _, _, _, _ = item
    return ((r.get("structural") or 0), -(r.get("objdiff_percent") or 0.0), r.get("retail_size") or 0)


def _unit_rank_key(item: tuple[str, list[dict], str, list[str], int, int]) -> tuple[float, int, int, str]:
    """Rank unit finishers by leverage: fewer structural diffs per byte weighted by closeness to completion."""
    unit, rem, _, _, tot_sz, tot_st = item
    score = (tot_sz / max(tot_st, 1)) * (1.0 + 2.0 / len(rem))
    return (-score, len(rem), -tot_sz, unit)


def _load_report_pct(report_path: Path | None = None) -> dict[tuple[str, str], float]:
    """Load ``{(unit_without_main, symbol): fuzzy_match_percent}`` from objdiff ``report.json``."""
    if report_path is None:
        p = ROOT / "build" / "us" / "report.json"
        if not p.is_file():
            return {}
    else:
        p = report_path
    d = json.loads(p.read_text())
    out: dict[tuple[str, str], float] = {}
    for u in d.get("units", []):
        uname = str(u.get("name") or "").removeprefix("main/")
        for fn in u.get("functions", []):
            pct = fn.get("fuzzy_match_percent")
            if pct is not None and fn.get("name"):
                out[(uname, fn["name"])] = float(pct)
    return out


def _is_config_path(rel: str) -> bool:
    norm = rel.strip().lstrip("./").replace("\\", "/")
    return norm.startswith("config/") or norm == "configure.py"


def _is_header_path(rel: str) -> bool:
    norm = rel.strip().lstrip("./").replace("\\", "/")
    return norm.endswith((".h", ".hpp", ".inl")) or norm.endswith("/")


def _plan_entry_allowed(
    entry: dict,
    owned: list[str],
    inc_counts: dict[str, int],
    *,
    causes_filter: set[str] | None,
    skip_causes: frozenset[str] | set[str] = PLAN_SKIP_CAUSES,
    include_mechanical: bool = False,
    hub_limit: int = pack.HUB_INCLUDER_LIMIT,
) -> bool:
    if entry.get("mechanical") and not include_mechanical:
        return False
    rc = str(entry.get("root_cause") or "")
    if causes_filter is not None:
        if rc not in causes_filter:
            return False
    elif rc in skip_causes:
        return False
    edits = entry.get("proposed_edits") or []
    edit_files = [
        str(ed.get("file", "")).strip()
        for ed in edits
        if isinstance(ed, dict) and ed.get("file")
    ]
    if edit_files and all(_is_config_path(f) for f in edit_files):
        return False
    for ef in edit_files:
        if _is_config_path(ef):
            continue
        if pack.is_reserved_file(ef):
            return False
        if _is_header_path(ef):
            ef_norm = ef.lstrip("./").replace("\\", "/")
            is_hub, _ = pack.is_hub_header(ROOT / ef_norm, root=ROOT, limit=hub_limit, counts=inc_counts)
            if is_hub or ef_norm not in owned:
                return False
    return True


def _plan_meta_entry(
    entry: dict,
    unit: str,
    *,
    plan_title: str | None = None,
    plan_rule: str | None = None,
    plan_acceptance: str | None = None,
    hub_includer_threshold: int | None = None,
) -> dict:
    keep = ("symbol", "root_cause", "summary", "proposed_edits", "evidence",
            "collateral_note", "confidence", "group_key", "renames", "target_counters",
            "hub_includer_threshold")
    out = {"unit": unit, **{k: entry.get(k) for k in keep if k in entry}}
    title = entry.get("plan_title") or plan_title
    rule = entry.get("plan_rule") or plan_rule
    acc = entry.get("plan_acceptance") or plan_acceptance
    if title:
        out["plan_title"] = title
    if rule:
        out["plan_rule"] = rule
    if acc:
        out["plan_acceptance"] = acc
    if "hub_includer_threshold" not in out and hub_includer_threshold is not None:
        out["hub_includer_threshold"] = hub_includer_threshold
    return out


def select(
    wave: str,
    n: int = 20,
    lo: float | None = None,
    hi: float | None = None,
    max_size: int = 0x400,
    model: str = "hy4",
    *,
    mode: str = "func",
    pool: str = "inverted",
    max_unit_unmatched: int = 0x800,
    dry: bool = False,
    census_path: Path | None = None,
    plan_path: Path | None = None,
    causes: list[str] | set[str] | None = None,
    report_path: Path | None = None,
    include_mechanical: bool = False,
    ledger_path: Path | None = None,
    snapshot_path: Path | None = None,
) -> list[dict]:
    if mode not in ("func", "unit"):
        raise ValueError(f"unknown select mode {mode!r} (want 'func' or 'unit')")
    if pool not in ("inverted", "survivors", "plan"):
        raise ValueError(f"unknown select pool {pool!r} (want 'inverted', 'survivors', or 'plan')")
    hist = _history()
    inc_counts = pack.header_includer_counts(ROOT)
    active_waves = in_flight_waves()
    in_flight = in_flight_files()
    dirty = _dirty_main_tree_files(ledger_path)
    snap_matched = _load_snapshot_matched(report_path=report_path, snapshot_path=snapshot_path)
    skipped_count = 0
    skipped_in_flight = 0
    skipped_dirty = 0
    skipped_pool_only = 0
    skipped_snapshot = 0
    picked: list[dict] = []
    used: set[str] = set()
    plan_meta_entries: dict[str, dict[str, dict]] = {}
    plan_meta_extra: dict[str, object] = {}

    if pool == "plan":
        if plan_path is None:
            raise ValueError("--pool plan requires --plan <json>")
        plan_data = json.loads(Path(plan_path).read_text())
        report_pct = _load_report_pct(report_path)
        skip_matched = bool(plan_data.get("skip_matched", True))
        causes_filter = {c.strip() for c in causes if c.strip()} if causes else None
        skip_causes = PLAN_SKIP_CAUSES | {
            str(c).strip() for c in (plan_data.get("default_skip_causes") or ()) if str(c).strip()
        }
        plan_title = str(plan_data["plan_title"]) if plan_data.get("plan_title") else None
        plan_rule = str(plan_data["plan_rule"]) if plan_data.get("plan_rule") else None
        plan_acceptance = str(plan_data["plan_acceptance"]) if plan_data.get("plan_acceptance") else None
        raw_hub_thresh = plan_data.get("hub_includer_threshold")
        plan_hub_limit = int(raw_hub_thresh) if raw_hub_thresh is not None else pack.HUB_INCLUDER_LIMIT
        preserve_order = bool(plan_data.get("preserve_order", False))
        if plan_data.get("plan_kind"):
            plan_meta_extra["plan_kind"] = str(plan_data["plan_kind"])
        if plan_title:
            plan_meta_extra["plan_title"] = plan_title
        if plan_rule:
            plan_meta_extra["plan_rule"] = plan_rule
        if plan_acceptance:
            plan_meta_extra["plan_acceptance"] = plan_acceptance
        if raw_hub_thresh is not None:
            plan_meta_extra["hub_includer_threshold"] = plan_hub_limit
        if "target_counters" in plan_data and plan_data["target_counters"] is not None:
            plan_meta_extra["target_counters"] = [str(c) for c in plan_data["target_counters"]]

        grouped: dict[str, tuple[str, list[str], list[dict]]] = {}
        seen_syms: dict[str, set[str]] = {}
        for entry in plan_data.get("functions", []):
            unit = str(entry.get("unit") or "").removeprefix("main/")
            sym = str(entry.get("symbol") or "").strip()
            if not unit or not sym:
                continue
            if skip_matched:
                if report_pct.get((unit, sym), 0.0) >= 100.0:
                    continue  # already ✓ in build/us/report.json
                if (unit, sym) in snap_matched:
                    skipped_snapshot += 1
                    continue  # already ✓ in fresher last_snapshot.json
            src = pack._source_for(unit, root=ROOT)
            if src is None:
                continue
            owned, _, _ = pack.owned_files(unit, root=ROOT, hub_limit=plan_hub_limit, counts=inc_counts)
            if not owned:
                continue  # reserved source file
            if not _plan_entry_allowed(
                entry,
                owned,
                inc_counts,
                causes_filter=causes_filter,
                skip_causes=skip_causes,
                include_mechanical=include_mechanical,
                hub_limit=plan_hub_limit,
            ):
                continue
            if sym in seen_syms.setdefault(unit, set()):
                continue
            seen_syms[unit].add(sym)
            rel = str(src.resolve().relative_to(ROOT.resolve()))
            if unit not in grouped:
                grouped[unit] = (rel, owned, [])
            grouped[unit][2].append(entry)

        plan_cands: list[tuple[str, str, list[str], list[dict], int]] = []
        for unit, (rel, owned, entries) in grouped.items():
            in_f = any(f in in_flight for f in owned)
            is_d = any(f in dirty for f in owned)
            if in_f or is_d:
                skipped_count += 1
                if in_f:
                    skipped_in_flight += 1
                else:
                    skipped_dirty += 1
                continue
            sha = _file_sha(rel)
            if all((hist.get((unit, e["symbol"])) or {}).get("src_sha") == sha for e in entries):
                continue  # every function already tried at this exact source state
            tot_sz = sum(int(e.get("size") or 0) for e in entries)
            plan_cands.append((unit, rel, owned, entries, tot_sz))
        if not preserve_order:
            plan_cands.sort(key=lambda x: (-len(x[3]), -x[4], x[0]))

        for unit, rel, owned, entries, tot_sz in plan_cands:
            if any(f in used for f in owned):
                continue
            used.update(owned)
            if tot_sz > 0:
                weighted_pct = sum(
                    int(e.get("size") or 0)
                    * report_pct.get((unit, e["symbol"]), float(e.get("pct") or 0.0))
                    for e in entries
                ) / tot_sz
            else:
                weighted_pct = sum(
                    report_pct.get((unit, e["symbol"]), float(e.get("pct") or 0.0))
                    for e in entries
                ) / len(entries)
            picked.append({
                "task": f"{wave}-{len(picked):02d}",
                "model": model,
                "unit": unit,
                "symbol": ",".join(e["symbol"] for e in entries),
                "pct": round(weighted_pct, 2),
                "structural": 0,
                "size": tot_sz,
                "src": rel,
                "causes": sorted({str(e.get("root_cause") or "") for e in entries if e.get("root_cause")}),
                "cause_counts": dict(Counter(str(e.get("root_cause") or "unknown") for e in entries)),
            })
            plan_meta_entries[unit] = {
                e["symbol"]: _plan_meta_entry(
                    e,
                    unit,
                    plan_title=plan_title,
                    plan_rule=plan_rule,
                    plan_acceptance=plan_acceptance,
                    hub_includer_threshold=plan_hub_limit if raw_hub_thresh is not None else None,
                )
                for e in entries
            }
            if n > 0 and len(picked) >= n:
                break
    elif mode == "func":
        c = json.loads((census_path or CENSUS).read_text())
        pool_only_syms, first_blockers = _detect_pool_only(c["units"], snap_matched)
        survivors = pool == "survivors"
        eff_lo = (80.0 if survivors else 50.0) if lo is None else lo
        eff_hi = (99.99 if survivors else 90.0) if hi is None else hi
        cands: list[tuple[str, dict, str, list[str], int, str]] = []
        for unit, rows in c["units"].items():
            src = pack._source_for(unit, root=ROOT)
            if src is None:
                continue
            rel = str(src.resolve().relative_to(ROOT.resolve()))
            sha = _file_sha(rel)
            owned, _, _ = pack.owned_files(unit, root=ROOT, counts=inc_counts)
            if not owned:
                continue
            unit_rem = sum(
                1 for r in rows
                if r.get("mark") != "✓" and (unit, r.get("symbol")) not in snap_matched
            )
            blocker_sym = first_blockers.get(unit)
            unit_rows: list[tuple[str, dict, str, list[str], int, str]] = []
            for r in rows:
                sym = r["symbol"]
                if r.get("mark") == "✓" or r.get("unpaired"):
                    continue
                if (unit, sym) in snap_matched:
                    skipped_snapshot += 1
                    continue
                prev = hist.get((unit, sym))
                if (unit, sym) in pool_only_syms or _is_pool_blocked_history(prev):
                    skipped_pool_only += 1
                    continue  # pool-only ◇ targets cannot be fixed function-locally
                pct = r.get("objdiff_percent") or 0.0
                is_blocker = blocker_sym is not None and sym == blocker_sym and pct < 100.0
                if not is_blocker:
                    if not (eff_lo <= pct <= eff_hi) or (r.get("structural") or 0) < 1:
                        continue  # register-allocation-only residuals are excluded
                if (r.get("retail_size") or 0) > max_size:
                    continue
                if prev and prev.get("src_sha") == sha:
                    continue  # already tried at this exact source state
                unit_rows.append((unit, r, rel, owned, unit_rem, _symbol_class(sym)))
            if not unit_rows:
                continue
            in_f = any(f in in_flight for f in owned)
            is_d = any(f in dirty for f in owned)
            if in_f or is_d:
                skipped_count += 1
                if in_f:
                    skipped_in_flight += 1
                else:
                    skipped_dirty += 1
                continue
            cands.extend(unit_rows)
        if survivors:
            cands.sort(key=_func_survivors_key)
        else:
            cls_counts = Counter(x[5] for x in cands if x[5])
            cands.sort(key=lambda x: _func_leverage_key(x, cls_counts))
        for unit, r, rel, owned, _, _ in cands:
            if any(f in used for f in owned):
                continue
            used.update(owned)
            picked.append({
                "task": f"{wave}-{len(picked):02d}",
                "model": model,
                "unit": unit,
                "symbol": r["symbol"],
                "pct": r.get("objdiff_percent"),
                "structural": r.get("structural"),
                "size": r.get("retail_size"),
                "src": rel,
            })
            if n > 0 and len(picked) >= n:
                break
    else:
        c = json.loads((census_path or CENSUS).read_text())
        pool_only_syms, _ = _detect_pool_only(c["units"], snap_matched)
        # --mode unit: units with 1-3 non-✓ functions left and <= 0x800 unmatched code.
        unit_cands: list[tuple[str, list[dict], str, list[str], int, int]] = []
        for unit, rows in c["units"].items():
            src = pack._source_for(unit, root=ROOT)
            if src is None:
                continue
            raw_rem = [r for r in rows if r.get("mark") != "✓"]
            non_snap_rem = [r for r in raw_rem if (unit, r["symbol"]) not in snap_matched]
            skipped_snapshot += len(raw_rem) - len(non_snap_rem)
            rem = [
                r for r in non_snap_rem
                if (unit, r["symbol"]) not in pool_only_syms
                and not _is_pool_blocked_history(hist.get((unit, r["symbol"])))
            ]
            skipped_pool_only += len(non_snap_rem) - len(rem)
            if not (1 <= len(rem) <= 3):
                continue
            if any(r.get("unpaired") for r in rem):
                continue
            tot_st = sum(r.get("structural") or 0 for r in rem)
            if tot_st < 1:
                continue  # skip regalloc-only units
            tot_sz = sum(r.get("retail_size") or 0 for r in rem)
            if tot_sz > max_unit_unmatched:
                continue
            rel = str(src.resolve().relative_to(ROOT.resolve()))
            sha = _file_sha(rel)
            if all((hist.get((unit, r["symbol"])) or {}).get("src_sha") == sha for r in rem):
                continue  # every remaining function already tried at this exact source state
            owned, _, _ = pack.owned_files(unit, root=ROOT, counts=inc_counts)
            if not owned:
                continue
            in_f = any(f in in_flight for f in owned)
            is_d = any(f in dirty for f in owned)
            if in_f or is_d:
                skipped_count += 1
                if in_f:
                    skipped_in_flight += 1
                else:
                    skipped_dirty += 1
                continue
            unit_cands.append((unit, rem, rel, owned, tot_sz, tot_st))
        unit_cands.sort(key=_unit_rank_key)
        for unit, rem, rel, owned, tot_sz, tot_st in unit_cands:
            if any(f in used for f in owned):
                continue
            used.update(owned)
            if tot_sz > 0:
                weighted_pct = sum(
                    (r.get("retail_size") or 0) * (r.get("objdiff_percent") or 0.0) for r in rem
                ) / tot_sz
            else:
                weighted_pct = sum(r.get("objdiff_percent") or 0.0 for r in rem) / len(rem)
            picked.append({
                "task": f"{wave}-{len(picked):02d}",
                "model": model,
                "unit": unit,
                "symbol": ",".join(r["symbol"] for r in rem),
                "pct": round(weighted_pct, 2),
                "structural": tot_st,
                "size": tot_sz,
                "src": rel,
            })
            if n > 0 and len(picked) >= n:
                break

    if skipped_count or skipped_pool_only or skipped_snapshot or active_waves or dirty:
        waves_note = f" [{','.join(active_waves)}]" if active_waves else ""
        extras: list[str] = []
        if skipped_pool_only:
            extras.append(f"{skipped_pool_only} pool-only ◇")
        if skipped_snapshot:
            extras.append(f"{skipped_snapshot} ✓ in last_snapshot.json")
        extra_str = (", " + ", ".join(extras)) if extras else ""
        print(
            f"# select: skipped {skipped_count} candidate(s) "
            f"({skipped_in_flight} in-flight{waves_note}, {skipped_dirty} dirty/unledgered{extra_str})",
            file=sys.stderr,
        )

    if not dry:
        d = WAVES / wave
        d.mkdir(parents=True, exist_ok=True)
        cols = ("task", "model", "unit", "symbol", "pct", "structural", "size", "src")
        body = "".join("\t".join(str(p[k]) for k in cols) + "\n" for p in picked)
        (d / "targets.tsv").write_text(body)
        (d / "targets.sel.tsv").write_text(body)  # untouched selection: check-plan compares against it
        meta_path = d / PLAN_META
        if pool == "plan":
            meta_payload: dict[str, object] = {
                "plan_path": str(plan_path),
                **plan_meta_extra,
                "entries": plan_meta_entries,
            }
            meta_path.write_text(json.dumps(meta_payload, indent=1))
        else:
            meta_path.unlink(missing_ok=True)
    return picked


def _parse_targets(path: Path) -> list[dict]:
    cols = ("task", "model", "unit", "symbol", "pct", "structural", "size", "src")
    return [dict(zip(cols, l.rstrip("\n").split("\t")))
            for l in path.read_text().splitlines() if l.strip()]


def _targets_with_skipped(wave: str) -> tuple[list[dict], list[tuple[dict, str]]]:
    """Return ``(active_rows, skipped_rows_with_reasons)`` for *wave*.

    Preserves ``targets.sel.tsv`` trimming when ``targets.sel.tsv`` was trimmed
    after ``targets.tsv`` (``sel_ids < tsv_ids`` and ``sel`` mtime >= ``tsv``),
    while supporting rows hand-appended to ``targets.tsv`` (when ``targets.tsv``
    is newer than ``targets.sel.tsv``, or when ``targets.tsv`` both trimmed and
    added rows). Any row in ``targets.tsv`` excluded by ``targets.sel.tsv`` is
    returned in ``skipped_rows_with_reasons`` so callers like ``prep`` never
    drop rows silently.
    """
    d = WAVES / wave
    tsv = d / "targets.tsv"
    sel = d / "targets.sel.tsv"
    if sel.is_file() and tsv.is_file():
        sel_rows = _parse_targets(sel)
        tsv_rows = _parse_targets(tsv)
        sel_ids = {r.get("task") for r in sel_rows if r.get("task")}
        tsv_ids = {r.get("task") for r in tsv_rows if r.get("task")}
        if sel_ids < tsv_ids:
            if tsv.stat().st_mtime_ns > sel.stat().st_mtime_ns:
                return tsv_rows, []
            skipped = [
                (
                    r,
                    "present in targets.tsv but absent from trimmed targets.sel.tsv "
                    "(edit targets.sel.tsv too, touch targets.tsv after targets.sel.tsv, "
                    "or remove targets.sel.tsv)",
                )
                for r in tsv_rows
                if r.get("task") not in sel_ids
            ]
            return sel_rows, skipped
        return tsv_rows, []
    if sel.is_file():
        return _parse_targets(sel), []
    return _parse_targets(tsv), []


def _targets(wave: str) -> list[dict]:
    return _targets_with_skipped(wave)[0]


def _load_plan_meta_doc(wave_dir: Path) -> dict:
    p = wave_dir / PLAN_META
    if not p.is_file():
        return {}
    data = json.loads(p.read_text())
    return data if isinstance(data, dict) else {}


def _load_plan_meta(wave_dir: Path) -> dict[str, dict[str, dict]]:
    data = _load_plan_meta_doc(wave_dir)
    entries = data.get("entries")
    return entries if isinstance(entries, dict) else {}


def _task_diagnosis(plan_meta: dict[str, dict[str, dict]], unit: str, syms: list[str]) -> list[dict]:
    if not plan_meta:
        return []
    u_clean = unit.removeprefix("main/")
    u_map = plan_meta.get(u_clean) or plan_meta.get(unit) or plan_meta.get(f"main/{u_clean}") or {}
    return [u_map[s] for s in syms if s in u_map]


def _plan_prompt_note(unit: str, diagnosis: list[dict], *, task: str | None = None) -> str:
    sub = lambda s: s.replace("<task>", task) if task else s
    title = next(
        (str(e["plan_title"]) for e in diagnosis if e.get("plan_title")),
        "Plan diagnosis (byte-identical residual)",
    )
    rule = sub(next(
        (str(e["plan_rule"]) for e in diagnosis if e.get("plan_rule")),
        pack.PLAN_RULE,
    ))
    acceptance = next(
        (str(e["plan_acceptance"]) for e in diagnosis if e.get("plan_acceptance")),
        None,
    )
    acc_line = (
        f"- Acceptance criterion: {sub(acceptance)}"
        if acceptance
        else (
            f"- Acceptance criterion: every target function must reach ✓ via "
            f"`.venv/bin/python3 tools/coop/hexdiff.py {unit} --symbol <sym>` "
            f"(and `--all` must not regress any existing ✓)."
        )
    )
    lines = [
        "",
        f"{title}:",
        f"- Rule: {rule}",
        acc_line,
    ]
    for rc, summary, edits, evidence, collateral, syms in pack.group_diagnosis(diagnosis):
        sym_str = ", ".join(syms) if syms else "target"
        lines.append(f"- Root cause ({sym_str}): {rc}")
        if summary:
            lines.append(f"  Summary: {sub(summary)}")
        for ed in edits:
            lines.append(f"  Proposed edit: {ed['file']}: {sub(ed['action'])}")
        for ev in evidence:
            lines.append(f"  Evidence: {sub(ev)}")
        if collateral:
            lines.append(f"  Collateral note: {sub(collateral)}")
    return "\n".join(lines) + "\n"


# --------------------------------------------------------------------------- prep
def prep(wave: str) -> list[dict]:
    d = WAVES / wave
    unledgered = set(ledger.unledgered())
    inc_counts = pack.header_includer_counts(ROOT)
    plan_doc = _load_plan_meta_doc(d)
    plan_meta = plan_doc.get("entries") if isinstance(plan_doc.get("entries"), dict) else {}
    raw_hub_limit = plan_doc.get("hub_includer_threshold")
    hub_limit = int(raw_hub_limit) if raw_hub_limit is not None else None
    rows = []
    target_rows, skipped_rows = _targets_with_skipped(wave)
    for skipped_t, reason in skipped_rows:
        print(f"SKIP prep {skipped_t.get('task', '?')}: {reason}", file=sys.stderr)
    for t in target_rows:
        missing_cols = [c for c in ("task", "model", "unit", "symbol") if not t.get(c)]
        if missing_cols:
            print(
                f"SKIP prep {t.get('task', '?')}: malformed targets.tsv row "
                f"(missing {', '.join(missing_cols)}; expected 8 tab-separated columns)",
                file=sys.stderr,
            )
            continue
        task = t["task"]
        syms = [s.strip() for s in t["symbol"].split(",") if s.strip()] or [t["symbol"]]
        diag = _task_diagnosis(plan_meta, t["unit"], syms)
        req_dec = _task_require_decrease(plan_doc, t["unit"], syms)
        eff_hub_limit = pack._diagnosis_hub_limit(diag or None, hub_limit)
        body = pack.build(
            t["unit"],
            t["symbol"],
            task,
            counts=inc_counts,
            diagnosis=diag or None,
            hub_limit=hub_limit,
            target_counters=req_dec,
        )
        pk = PACKS / f"{task}.md"
        pk.parent.mkdir(parents=True, exist_ok=True)
        pk.write_text(body)
        files = re.findall(r"(?m)^- (\S+)$", body.split("## Files", 1)[1].split("\n\n(only", 1)[0])
        dirty = [f for f in files if f in unledgered]
        if dirty:
            raise SystemExit(f"ABORT prep {task}: owned file(s) not at a ledgered state: {dirty}")
        (d / f"{task}.files").write_text("\n".join(files) + "\n")
        for f in files:
            dst = d / task / "orig" / f
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / f, dst)
        res = d / f"{task}.result"
        res.unlink(missing_ok=True)
        (PLANS / f"{task}.renames").unlink(missing_ok=True)
        prompt = PROMPT.format(root=ROOT, pack=pk, task=task, result=res)
        if diag:
            prompt += _plan_prompt_note(t["unit"], diag, task=task)
        hint = d / "hints" / f"{task}.md"  # optional planner note (wave plan step)
        if hint.is_file():
            prompt += "\nPlanner note for this task (advice, not a licence to break the brief's rules):\n" \
                      + hint.read_text().strip() + "\n"
        (d / f"{task}.prompt").write_text(prompt)
        src_path = pack._source_for(t["unit"], root=ROOT)
        blocked_defs: list[tuple[str, str, int]] = []
        if src_path is not None:
            _, blocked_defs, _ = pack.resolve_symbol_def_headers(
                src_path, syms, root=ROOT, hub_limit=eff_hub_limit, counts=inc_counts,
            )
        task_flags: list[str] = []
        for sym, hdr_rel, n_inc in blocked_defs:
            if n_inc > eff_hub_limit:
                task_flags.append(f"HUB_DEF:{sym}->{hdr_rel}({n_inc}>{eff_hub_limit})")
                print(
                    f"FLAG prep {task}: target {sym} is defined in hub header {hdr_rel} "
                    f"({n_inc} TUs > {eff_hub_limit}); not added to owned files",
                    file=sys.stderr,
                )
            else:
                task_flags.append(f"RESERVED_DEF:{sym}->{hdr_rel}")
                print(
                    f"FLAG prep {task}: target {sym} is defined in reserved header {hdr_rel}; "
                    f"not added to owned files",
                    file=sys.stderr,
                )
        rows.append({
            **t,
            "prompt": str(d / f"{task}.prompt"),
            "model_id": MODELS.get(t["model"], t["model"]),
            "flag": "; ".join(task_flags),
        })
    return rows


# --------------------------------------------------------------------------- wait
def wait(wave: str, timeout: int = 5400, poll: int = 20) -> dict[str, str]:
    tasks = [t["task"] for t in _targets(wave)]
    end = time.time() + timeout
    while time.time() < end:
        missing = [t for t in tasks if not (WAVES / wave / f"{t}.result").is_file()]
        if not missing:
            break
        time.sleep(poll)
    return {t: ((WAVES / wave / f"{t}.result").read_text().strip().splitlines() or ["(empty)"])[-1]
            if (WAVES / wave / f"{t}.result").is_file() else "(no result)" for t in tasks}


# --------------------------------------------------------------------------- collect
_HARD = {k: v for k, v in faithful.HARD.items() if k != "packed_string"}


def _counts(text: str, path: str | None = None) -> dict[str, int]:
    out = {f"ban:{k}": v for k, v in bans.count(text, path).items()}
    code = faithful.strip_comments(text)
    out.update({k: len(p.findall(code)) for k, p in _HARD.items()})
    return out


def _code_only(text: str) -> str:
    return re.sub(r"\s+", " ", faithful.strip_comments(text)).strip()


def screen(
    orig: dict[str, str],
    final: dict[str, str],
    *,
    require_decrease: Sequence[str] | None = None,
) -> tuple[str, list[str]]:
    """('drop'|'hold'|'review', flags) for one task's owned-file contents."""
    flags: list[str] = []
    changed = [f for f in final if final[f] != orig.get(f)]
    if not changed:
        return "drop", ["no change"]
    if all(_code_only(final[f]) == _code_only(orig.get(f, "")) for f in changed):
        return "drop", ["comment/whitespace only"]
    rises = []
    for f in changed:
        b, a = _counts(orig.get(f, ""), f), _counts(final[f], f)
        rises += [f"{k} +{a[k] - b.get(k, 0)}" for k in a if a[k] > b.get(k, 0)]
    if rises:
        return "hold", rises
    if require_decrease:
        req = [str(k) for k in require_decrease if str(k)]
        if req:
            before_tot: Counter[str] = Counter()
            after_tot: Counter[str] = Counter()
            all_files = set(orig) | set(final)
            for f in all_files:
                bc = _counts(orig.get(f, ""), f)
                ac = _counts(final.get(f, orig.get(f, "")), f)
                bs = None
                as_ = None
                for k in req:
                    if k.startswith("smell:"):
                        if bs is None:
                            from tools.coop import smell_scan as _ss
                            bs = _ss.scan_text(orig.get(f, ""))
                            as_ = _ss.scan_text(final.get(f, orig.get(f, "")))
                        attr = k.split(":", 1)[1]
                        before_tot[k] += int(getattr(bs, attr, 0))
                        after_tot[k] += int(getattr(as_, attr, 0))
                    else:
                        before_tot[k] += bc.get(k, 0)
                        after_tot[k] += ac.get(k, 0)
            decreases = [
                f"{k} -{before_tot[k] - after_tot[k]}"
                for k in req
                if after_tot[k] < before_tot[k]
            ]
            if not decreases:
                return "drop", [f"no targeted counter decrease ({','.join(req)})"]
            flags.extend(decreases)
    # review hints (not auto-hold): shapes worth a look in the diff
    for f in changed:
        added = set(final[f].splitlines()) - set(orig.get(f, "").splitlines())
        add = "\n".join(added)
        if re.search(r"\bstatic\s+inline\b", add):
            flags.append("new static inline")
        if re.search(r"\(\s*[\w:]+\s*\*\s*\)\s*&", add):
            flags.append("new (T*)& cast")
        if re.search(r"\breinterpret_cast\b", add):
            flags.append("new reinterpret_cast")
        if re.search(r"\bextern\b", add):
            flags.append("new extern")
    return "review", flags


def _task_require_decrease(plan_doc: dict, unit: str, syms: list[str]) -> list[str] | None:
    """Return targeted counters that must decrease for a cleanup task, or None."""
    if not plan_doc:
        return None
    plan_meta = plan_doc.get("entries") if isinstance(plan_doc.get("entries"), dict) else {}
    diag = _task_diagnosis(plan_meta, unit, syms)
    seen: list[str] = []
    for entry in diag:
        tcs = entry.get("target_counters")
        if isinstance(tcs, Sequence) and not isinstance(tcs, str):
            for c in tcs:
                cs = str(c).strip()
                if cs and cs not in seen:
                    seen.append(cs)
    if seen:
        return seen
    if str(plan_doc.get("plan_kind") or "") == "cleanup":
        if "target_counters" in plan_doc:
            raw = plan_doc.get("target_counters")
            if isinstance(raw, Sequence) and not isinstance(raw, str):
                out = [str(c).strip() for c in raw if str(c).strip()]
                return out or None
        return list(CLEANUP_DEFAULT_COUNTERS)
    return None


def parse_renames(text: str) -> list[str]:
    """Parse a ``.renames`` file (``old=new``, one per line; comments/blanks ignored)."""
    out: list[str] = []
    seen: set[str] = set()
    for ln, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        for tok in line.split():
            old, sep, new = tok.partition("=")
            if not sep or not old or not new:
                raise ValueError(f"line {ln}: malformed rename {tok!r} (expected old=new)")
            if tok not in seen:
                seen.add(tok)
                out.append(tok)
    return out


def read_renames(path: Path) -> list[str]:
    """Read and parse *path* if it exists, returning ``[]`` when absent."""
    if not path.is_file():
        return []
    return parse_renames(path.read_text(encoding="utf-8", errors="replace"))


def _read_summary_rows(d: Path, targets: list[dict]) -> list[dict]:
    """Read previously collected summary rows from ``summary.tsv`` without side effects."""
    sym_by_task = {t["task"]: t["symbol"] for t in targets}
    rows: list[dict] = []
    for raw in (d / "summary.tsv").read_text(encoding="utf-8", errors="replace").splitlines():
        if not raw.strip():
            continue
        parts = raw.split("\t")
        while len(parts) < 6:
            parts.append("")
        task, model, verdict, lines_s, result, flags = parts[:6]
        lines_val: int | str = int(lines_s) if lines_s.isdigit() else lines_s
        rows.append({
            "task": task,
            "model": model,
            "symbol": sym_by_task.get(task, ""),
            "result": result,
            "verdict": verdict,
            "flags": flags,
            "lines": lines_val,
        })
    return rows


def _existing_patch_for(task: str) -> tuple[str, Path] | None:
    """Return ``('review'|'hold', patch_path)`` if a harvested patch already exists for *task*."""
    review_p = PLANS / f"{task}.patch"
    if review_p.is_file():
        return "review", review_p
    held_p = PLANS / "held" / f"{task}.patch"
    if held_p.is_file():
        return "hold", held_p
    return None


def _existing_collect_history(wave: str) -> set[tuple[str, str, str, str]]:
    """Return ``(task, unit, symbol, src_sha)`` tuples already recorded for *wave* in HISTORY."""
    seen: set[tuple[str, str, str, str]] = set()
    if not HISTORY.is_file():
        return seen
    for line in HISTORY.read_text(encoding="utf-8", errors="replace").splitlines():
        if not line.strip():
            continue
        try:
            r = json.loads(line)
        except json.JSONDecodeError:
            continue
        if r.get("wave") == wave and "verdict" in r and "unit" in r and "symbol" in r:
            seen.add((str(r.get("task") or ""), str(r["unit"]), str(r["symbol"]), str(r.get("src_sha") or "")))
    return seen


def _stray_rows(wave: str, owned_all: set[str]) -> tuple[list[str], list[dict]]:
    other_in_flight = in_flight_files(exclude=wave)
    stray = [f for f in ledger.unledgered() if f not in owned_all and f not in other_in_flight]
    if not stray:
        return [], []
    return stray, [{
        "task": "STRAY",
        "model": "",
        "verdict": "hold",
        "lines": len(stray),
        "result": "gated files changed outside owned sets",
        "flags": ", ".join(stray[:6]),
    }]


def _reconstruct_rows_readonly(d: Path, targets: list[dict]) -> list[dict]:
    """Reconstruct summary rows from existing patches without touching files or history."""
    rows: list[dict] = []
    for t in targets:
        task = t["task"]
        res_f = d / f"{task}.result"
        result = res_f.read_text().strip().splitlines()[-1] if res_f.is_file() and res_f.read_text().strip() else "(no result)"
        existing = _existing_patch_for(task)
        if existing is not None:
            verdict, patch_p = existing
            lines = patch_p.read_text(encoding="utf-8", errors="replace").count("\n")
            flags = ""
        else:
            verdict, lines, flags = "drop", 0, "no change"
        rows.append({
            "task": task,
            "model": t["model"],
            "symbol": t["symbol"],
            "result": result,
            "verdict": verdict,
            "flags": flags,
            "lines": lines,
        })
    return rows


def collect(wave: str, *, force: bool = False) -> list[dict]:
    d = WAVES / wave
    targets = _targets(wave)
    if not force and (d / COLLECTED_MARKER).is_file():
        print(
            f"# collect {wave}: already collected ({COLLECTED_MARKER} exists); "
            f"keeping existing patches and history (pass --force to re-collect)",
            file=sys.stderr,
        )
        owned_all: set[str] = set()
        for t in targets:
            fp = d / f"{t['task']}.files"
            if fp.is_file():
                owned_all.update(fp.read_text(encoding="utf-8", errors="replace").split())
        rows = _read_summary_rows(d, targets) if (d / "summary.tsv").is_file() else _reconstruct_rows_readonly(d, targets)
        _, stray_rows = _stray_rows(wave, owned_all)
        return rows + stray_rows

    PLANS.mkdir(parents=True, exist_ok=True)
    (PLANS / "held").mkdir(exist_ok=True)
    plan_doc = _load_plan_meta_doc(d)
    existing_hist = set() if force else _existing_collect_history(wave)
    owned_all = set()
    rows = []
    for t in targets:
        task = t["task"]
        syms = [s.strip() for s in t["symbol"].split(",") if s.strip()] or [t["symbol"]]
        files = (d / f"{task}.files").read_text().split()
        owned_all.update(files)
        # A file with no orig/ copy was created by the task (new header/TU): its original is "absent".
        # A file that already exists in the ledger is NEVER treated as new: if its orig/ copy is
        # missing (prep skipped it, or the agent deleted orig/), rebuild orig from the ledger blob.
        # NEON8-03 (2026-12-01): a missing orig/ made collect unlink a tracked TU.
        missing = [f for f in files if not (d / task / "orig" / f).is_file()]
        if missing:
            from tools.coop.land import ledger as _ledger
            known = _ledger.latest_hashes()
            for f in missing:
                sha = known.get(f)
                blob = _ledger.load_blob(sha) if sha else None
                if blob is None and sha:
                    raise SystemExit(f"collect {task}: {f} is ledgered but its orig/ copy and ledger "
                                     f"blob are both missing; refusing to treat it as a new file")
                if blob is not None:
                    o = d / task / "orig" / f
                    o.parent.mkdir(parents=True, exist_ok=True)
                    o.write_bytes(blob)
        new_files = {f for f in files if not (d / task / "orig" / f).is_file()}
        orig = {f: "" if f in new_files else (d / task / "orig" / f).read_text(encoding="utf-8", errors="replace")
                for f in files}
        final = {f: (ROOT / f).read_text(encoding="utf-8", errors="replace") if (ROOT / f).is_file() else ""
                 for f in files}
        req_dec = _task_require_decrease(plan_doc, t["unit"], syms)
        res_f = d / f"{task}.result"
        result = res_f.read_text().strip().splitlines()[-1] if res_f.is_file() and res_f.read_text().strip() else "(no result)"

        # Resume safety: if this task already has a harvested patch and the tree equals orig
        # (e.g. a previous collect crashed mid-wave after restoring this task's files), keep
        # the existing patch/classification and do not rewrite history unless --force.
        existing = None if force else _existing_patch_for(task)
        if existing is not None and all(final[f] == orig[f] for f in files):
            verdict, patch_p = existing
            patch_text = patch_p.read_text(encoding="utf-8", errors="replace")
            flags: list[str] = []
            if any((d / task / "final" / f).is_file() for f in files):
                saved_final = {
                    f: (d / task / "final" / f).read_text(encoding="utf-8", errors="replace")
                    if (d / task / "final" / f).is_file()
                    else orig[f]
                    for f in files
                }
                _, flags = screen(orig, saved_final, require_decrease=req_dec)
            ren_p = patch_p.with_suffix(".renames")
            if ren_p.is_file():
                try:
                    ren_items = parse_renames(ren_p.read_text(encoding="utf-8", errors="replace"))
                    if verdict == "review" and ren_items:
                        flags.append(f"renames:{len(ren_items)}")
                except ValueError as exc:
                    flags.append(f"invalid .renames ({exc})")
            rows.append({"task": task, "model": t["model"], "symbol": t["symbol"], "result": result,
                         "verdict": verdict, "flags": "; ".join(flags), "lines": patch_text.count("\n")})
            continue

        verdict, flags = screen(orig, final, require_decrease=req_dec)
        parts = []
        for f in files:
            if final[f] == orig[f]:
                continue
            o = d / task / "orig" / f
            if f in new_files:
                # new file: diff from /dev/null so `patch -p0` creates it; restore = remove it
                parts.append(subprocess.run(["diff", "-u", "--label", "/dev/null", "--label", f, "/dev/null",
                                             str(ROOT / f)], capture_output=True, text=True).stdout)
            else:
                parts.append(subprocess.run(["diff", "-u", "--label", f, "--label", f, str(o), str(ROOT / f)],
                                            capture_output=True, text=True).stdout)
            dst = d / task / "final" / f
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / f, dst)
            if f in new_files:
                (ROOT / f).unlink()  # restore: the tree goes back to its ledgered state
            else:
                shutil.copyfile(o, ROOT / f)  # restore: the tree goes back to its ledgered state
        patch = "".join(parts)
        ren_src = next((p for p in (PLANS / f"{task}.renames", d / f"{task}.renames") if p.is_file()), None)
        ren_raw = ren_src.read_text(encoding="utf-8", errors="replace") if ren_src is not None else ""
        ren_items = []
        ren_err: str | None = None
        if ren_raw.strip():
            arch_ren = d / task / f"{task}.renames"
            arch_ren.parent.mkdir(parents=True, exist_ok=True)
            arch_ren.write_text(ren_raw, encoding="utf-8")
            try:
                ren_items = parse_renames(ren_raw)
            except ValueError as exc:
                ren_err = str(exc)
                flags.append(f"invalid .renames ({ren_err})")
                if verdict == "review":
                    verdict = "hold"
        for p in (
            PLANS / f"{task}.patch",
            PLANS / "held" / f"{task}.patch",
            PLANS / f"{task}.renames",
            PLANS / "held" / f"{task}.renames",
        ):
            p.unlink(missing_ok=True)
        if verdict == "review":
            (PLANS / f"{task}.patch").write_text(patch)
            if ren_items:
                (PLANS / f"{task}.renames").write_text("\n".join(ren_items) + "\n")
                flags.append(f"renames:{len(ren_items)}")
        elif verdict == "hold":
            (PLANS / "held" / f"{task}.patch").write_text(patch)
            if ren_items:
                (PLANS / "held" / f"{task}.renames").write_text("\n".join(ren_items) + "\n")
            elif ren_err is not None:
                (PLANS / "held" / f"{task}.renames").write_text(ren_raw)
        rows.append({"task": task, "model": t["model"], "symbol": t["symbol"], "result": result,
                     "verdict": verdict, "flags": "; ".join(flags), "lines": patch.count("\n")})
        # Write per-symbol history so unit tasks (comma-joined symbols) mark each symbol individually.
        sha = _file_sha(t["src"])
        syms_to_log = syms if force else [sym for sym in syms if (task, t["unit"], sym, sha) not in existing_hist]
        if syms_to_log:
            with HISTORY.open("a") as h:
                for sym in syms_to_log:
                    h.write(json.dumps({"wave": wave, "task": task, "unit": t["unit"], "symbol": sym,
                                        "result": result, "verdict": verdict, "src_sha": sha}) + "\n")
                    existing_hist.add((task, t["unit"], sym, sha))
    shas = {r["task"]: hashlib.sha1(p.read_bytes()).hexdigest()
            for r in rows for p in (PLANS / f"{r['task']}.patch", PLANS / "held" / f"{r['task']}.patch") if p.is_file()}
    (d / "patch_shas.json").write_text(json.dumps(shas, indent=1))  # decide reports reviewer edits
    stray, stray_rows = _stray_rows(wave, owned_all)
    cols = ("task", "model", "verdict", "lines", "result", "flags")
    (d / "summary.tsv").write_text("".join("\t".join(str(r[k]) for k in cols) + "\n" for r in rows))
    (d / COLLECTED_MARKER).write_text(f"{time.strftime('%Y-%m-%dT%H:%M:%S')}\n")
    if stray:
        (d / "stray.txt").write_text("\n".join(stray) + "\n")
    return rows + stray_rows


def record(wave: str, task: str, decision: str, note: str = "") -> None:
    """Orchestrator's final decision for a reviewed task (land/hold/drop)."""
    with HISTORY.open("a") as h:
        h.write(json.dumps({"wave": wave, "task": task, "decision": decision, "note": note}) + "\n")


def queue(wave: str, tasks: list[str], out: str) -> str:
    lines = []
    for task in tasks:
        if not (PLANS / f"{task}.patch").is_file():
            raise SystemExit(f"no reviewed patch for {task} in {PLANS}")
        try:
            renames = read_renames(PLANS / f"{task}.renames")
        except ValueError as exc:
            raise SystemExit(f"malformed renames for {task} in {PLANS / f'{task}.renames'}: {exc}")
        lines.append(f"{task}\t{' '.join(renames)}\t\t\t\n")
    Path(out).write_text("".join(lines))
    return out


# --------------------------------------------------------------------------- CLI
def _table(rows: list[dict], cols: tuple[str, ...]) -> str:
    return "\n".join("\t".join(str(r.get(c, "")) for c in cols) for r in rows)


def main(argv: list[str]) -> int:
    import argparse
    ap = argparse.ArgumentParser(prog="python -m tools.coop.land wave")
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("census"); s.add_argument("--jobs", type=int, default=8)
    s.add_argument("--dry", action="store_true"); s.add_argument("--out", type=Path, default=None)
    s = sub.add_parser("select"); s.add_argument("wave"); s.add_argument("--n", type=int, default=20)
    s.add_argument("--mode", choices=("func", "unit"), default="func")
    s.add_argument("--pool", choices=("inverted", "survivors", "plan"), default="inverted",
                   help="pool: 50-90%% structural leverage (default), legacy survivors, or diagnosis plan")
    s.add_argument("--plan", type=Path, default=None, help="diagnosis plan JSON path (required for --pool plan)")
    s.add_argument("--causes", type=str, default=None,
                   help="comma-separated root_cause allow-list for --pool plan")
    s.add_argument("--include-mechanical", action="store_true",
                   help="also select mechanical entries in --pool plan")
    s.add_argument("--report", type=Path, default=None, help="override build/us/report.json path for --pool plan")
    s.add_argument("--lo", type=float, default=None); s.add_argument("--hi", type=float, default=None)
    s.add_argument("--max-size", type=lambda x: int(x, 0), default=0x400)
    s.add_argument("--max-unit-size", type=lambda x: int(x, 0), default=0x800)
    s.add_argument("--model", default="muse")
    s.add_argument("--dry", action="store_true", help="print selection without writing targets.tsv")
    s.add_argument("--census", type=Path, default=None, help="override census JSON path")
    s = sub.add_parser("prep"); s.add_argument("wave")
    s = sub.add_parser("wait"); s.add_argument("wave"); s.add_argument("--timeout", type=int, default=5400)
    s = sub.add_parser("collect"); s.add_argument("wave")
    s.add_argument("--force", action="store_true",
                   help="re-collect from the working tree even if collected.done or patches already exist")
    s = sub.add_parser("record"); s.add_argument("wave"); s.add_argument("task")
    s.add_argument("decision", choices=("land", "hold", "drop")); s.add_argument("note", nargs="?", default="")
    s = sub.add_parser("queue"); s.add_argument("wave"); s.add_argument("tasks", nargs="+"); s.add_argument("--out", required=True)
    s = sub.add_parser("in-flight"); s.add_argument("--exclude", default=None)
    from tools.coop.land import wave_ops
    wave_ops.add_parsers(sub)
    a = ap.parse_args(argv)
    if a.cmd in wave_ops.COMMANDS:
        return wave_ops.run(a)
    if a.cmd == "census":
        c = census(a.jobs, dry=a.dry, out_path=a.out)
        n = sum(len(v) for v in c["units"].values())
        dest = str(a.out) if a.out else ("(dry)" if a.dry else str(CENSUS))
        print(f"census: {len(c['units'])} units, {n} functions, {len(c['errors'])} errors -> {dest}")
    elif a.cmd == "select":
        causes = [c.strip() for c in a.causes.split(",") if c.strip()] if a.causes else None
        rows = select(
            a.wave, a.n, a.lo, a.hi, a.max_size, a.model,
            mode=a.mode, pool=a.pool, max_unit_unmatched=a.max_unit_size,
            dry=a.dry, census_path=a.census,
            plan_path=a.plan, causes=causes, report_path=a.report,
            include_mechanical=a.include_mechanical,
        )
        print(_table(rows, ("task", "model", "pct", "structural", "size", "symbol", "src")))
        if a.pool == "plan" and a.dry:
            fn_by_cause: Counter[str] = Counter()
            task_by_cause: Counter[str] = Counter()
            total_fns = 0
            for r in rows:
                cc = r.get("cause_counts") or {}
                for rc, cnt in cc.items():
                    fn_by_cause[rc] += cnt
                    task_by_cause[rc] += 1
                    total_fns += cnt
            print(f"# plan dry-run: {len(rows)} task(s), {total_fns} function(s)", file=sys.stderr)
            for rc, fcnt in fn_by_cause.most_common():
                print(f"#   {rc}: {task_by_cause[rc]} task(s), {fcnt} function(s)", file=sys.stderr)
    elif a.cmd == "prep":
        rows = prep(a.wave)
        cols = ("task", "model_id", "prompt", "flag") if any(r.get("flag") for r in rows) else ("task", "model_id", "prompt")
        print(_table(rows, cols))
    elif a.cmd == "wait":
        for t, r in wait(a.wave, a.timeout).items():
            print(t, r, sep="\t")
    elif a.cmd == "collect":
        print(_table(collect(a.wave, force=a.force), ("task", "model", "verdict", "lines", "result", "flags")))
    elif a.cmd == "record":
        record(a.wave, a.task, a.decision, a.note)
    elif a.cmd == "queue":
        print(queue(a.wave, a.tasks, a.out))
    elif a.cmd == "in-flight":
        active = in_flight_waves(exclude=a.exclude)
        print("\n".join(active) if active else "none")
    return 0

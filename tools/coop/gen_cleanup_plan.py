#!/usr/bin/env python3
"""Generate docs/evidence/cleanup/cleanup_plan.json for orchestrated cleanup waves.

Produces a per-TU plan JSON in the exact schema consumed by
``python -m tools.coop.land wave select --pool plan --plan <json>`` and
``wave prep`` (modeled on ``tools/coop/gen_rtti_plan.py``), with
``plan_kind: "cleanup"``, ``skip_matched: false``, ``preserve_order: true``,
per-task ``target_counters``, and per-hit concrete evidence so cheap workers
(hy4) can eliminate source-faithfulness smells mechanically without changing
compiled bytes.

Two actionable cleanup kinds are gathered per TU (covering the TU's source file
plus its own paired header ONLY if that paired header is included by
``<= hub_threshold`` TUs, default 3, and not reserved):

  1. ``label``: ``lbl_(eu|us|jp)_XXXXXXXX`` references where a real symbol name
     is available either in ``config/us/symbols.txt`` (already named at that
     address) or via ``tools/coop/rename_from_jp.py`` (US<->JP mapping).
  2. ``premangled`` / ``premangled_c_decl`` / ``mangled_c``: ``extern "C"``
     declarations or calls using a mangled C++ name whose demangled class (or
     namespace function) exists in an include-able header.

TUs with zero actionable hits and TUs owned by currently in-flight waves
(``wave.in_flight_files``) are skipped.  Remaining tasks are ranked by total
actionable hits descending, and each task is capped at ``--max-hits`` (~25)
hits so one worker turn stays bounded and mechanical.

Usage:
    .venv/bin/python3 tools/coop/gen_cleanup_plan.py [--out PATH] [--root DIR]
"""
from __future__ import annotations

import argparse
import json
import re
import shlex
import sys
from collections import Counter, defaultdict
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop import faithful  # noqa: E402
from tools.coop import gen_rtti_plan as grp  # noqa: E402
from tools.coop import rename_from_jp as rfj  # noqa: E402
from tools.coop import unpremangle as upm  # noqa: E402
from tools.coop.land import bans, pack, wave  # noqa: E402
from tools.coop.lib.atomic_write import atomic_write_text  # noqa: E402
from tools.coop.lib.mwcc_demangle import DemangledSymbol, demangle  # noqa: E402

OUT_PATH = ROOT / "docs" / "evidence" / "cleanup" / "cleanup_plan.json"

HUB_TU_THRESHOLD = 3
MAX_HITS_PER_TASK = 25

PLAN_TITLE = "Plan diagnosis (source-faithfulness cleanup — zero byte change)"
PLAN_ACCEPTANCE_CORE = (
    "no function/data/extab regression (gate enforces); "
    "the targeted counters must strictly decrease; "
    "no new extern, no new reinterpret casts, no new static inline helpers; "
    "DONE/BLOCKED report."
)
PLAN_RULE = (
    "Cleanup ONLY — reduce the listed source-faithfulness smells using the concrete "
    "evidence below without changing compiled bytes. "
    "For `premangled` / `premangled_c_decl` / `mangled_c` hits: `#include` the real "
    "header listed in the evidence, delete the `extern \"C\"` mangled declaration, "
    "and rewrite each call to normal C++ syntax (`obj->method(...)`, `Class::staticFn(...)`, "
    "or `obj->Class::virtualMethod(...)` for virtuals to preserve direct `bl`). "
    "For `label` hits: use the real symbol name from the evidence; if a `symbols.txt` "
    "rename is needed, do NOT edit `config/` — write `old=new` one per line to "
    "`/tmp/xb/plans/<task>.renames` and verify locally with "
    "`hexdiff.py <unit> --all --pair-alias OLD=NEW ...` (the land gate applies renames). "
    "Never replace a `lbl_` with a raw `__vt__`/`__RTTI__` identifier (`ban:hand_vtable`); "
    "for vtable/RTTI labels use the real class/virtual dtor or skip/report BLOCKED. "
    "Never add new `extern`, new `reinterpret_cast`/`(T*)&` casts, or new `static inline` helpers. "
    "Edit ONLY files listed under `## Files` (never hub headers >3 TUs). "
    "Honest source only (PLAN.md §17)."
)

_TU_EXTS = (".cpp", ".c", ".cp")
_INCLUDE_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"]+)[>"]', re.M)
_HAND_VTABLE_KINDS = frozenset({"vtable", "rtti", "rtti_hierarchy", "rtti_typestr"})


# --------------------------------------------------------------------------- helpers
def _strip_ext(path_str: str) -> str:
    return re.sub(r"\.(?:cpp|c|cp)$", "", path_str)


def _is_real_symbol_name(name: str) -> bool:
    """True when *name* is a real retail symbol name, not a placeholder or section label."""
    if not name or name[0] in (".", "@"):
        return False
    if rfj.is_us_placeholder(name):
        return False
    return rfj.is_real_jp_name(name)


def _is_header_includable_from(header_rel: str, file_rel: str) -> bool:
    """True if *header_rel* sits on a legal compiler include path for *file_rel*."""
    if upm.is_header_includable_from(header_rel, file_rel):
        return True
    h_norm = header_rel.replace("\\", "/")
    f_norm = file_rel.replace("\\", "/")
    if f_norm.startswith("src/") and h_norm.startswith(
        (
            "include/",
            "src/",
            "libs/monolib/include/",
            "libs/nw4r/include/",
            "libs/RVL_SDK/include/",
            "libs/CriWare/include/",
            "libs/PowerPC_EABI_Support/include/",
        )
    ):
        return True
    return False


def _premangled_c_decl_symbols(comment_masked: str) -> Counter[str]:
    """Return ``Counter({symbol: count})`` matching ``bans._premangled_c_decl``."""
    out: Counter[str] = Counter()

    def _check_stmt(stmt: str) -> None:
        for n in bans._FN_NAME.finditer(stmt):
            if n.group(1) not in bans._SKIP_NAMES:
                if bans._PREMANGLED_NAME.fullmatch(n.group(1)):
                    out[n.group(1)] += 1
                return

    for m in bans._EXTERN_C.finditer(comment_masked):
        i = m.end()
        if not comment_masked.startswith("{", i):
            e = bans._STMT_END.search(comment_masked, i)
            _check_stmt(comment_masked[i : e.start() if e else len(comment_masked)])
            continue
        depth, start = 0, i + 1
        for t in bans._BRACE_SEMI.finditer(comment_masked, i):
            c = t.group(0)
            if c == "{":
                if depth == 1:
                    _check_stmt(comment_masked[start : t.start()])
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    break
            elif depth == 1:
                _check_stmt(comment_masked[start : t.start()])
            if depth == 1:
                start = t.end()
    return out


def _mangled_c_symbols(comment_masked: str) -> Counter[str]:
    """Return ``Counter({symbol: count})`` matching ``faithful.HARD['mangled_c']``."""
    out: Counter[str] = Counter()
    for m in faithful.HARD["mangled_c"].finditer(comment_masked):
        # Extract the matched premangled identifier at the end of the match.
        pm = bans.BANS["premangled"].search(m.group(0))
        if pm:
            out[pm.group(0)] += 1
    return out


def _iter_units(root: Path) -> list[tuple[str, Path]]:
    """Return ``[(unit_key, source_path), ...]`` for all non-generated TUs under *root*."""
    objdiff_path = root / "objdiff.json"
    out: list[tuple[str, Path]] = []
    seen_src: set[Path] = set()
    if objdiff_path.is_file():
        data = json.loads(objdiff_path.read_text(encoding="utf-8"))
        for u in data.get("units", []):
            uname = str(u.get("name") or "")
            sp = (u.get("metadata") or {}).get("source_path")
            if not uname or not sp or sp.endswith(".ctx.c"):
                continue
            p = (root / sp).resolve()
            if p.is_file() and p not in seen_src:
                seen_src.add(p)
                out.append((uname, p))
        return out

    # Fallback when objdiff.json is absent (e.g. minimal test fixture).
    for sub in ("src", "libs"):
        base = root / sub
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if not p.is_file() or ".ctx." in p.name or p.suffix.lower() not in _TU_EXTS:
                continue
            rp = p.resolve()
            if rp in seen_src:
                continue
            seen_src.add(rp)
            rel = rp.relative_to(root).as_posix()
            if rel.startswith("src/"):
                uc = _strip_ext(rel[len("src/") :])
            elif rel.startswith("libs/"):
                uc = _strip_ext(rel[len("libs/") :])
            else:
                uc = _strip_ext(rel)
            out.append((f"main/{uc}", rp))
    return out


def _load_report_units(root: Path) -> dict[str, dict[str, Any]]:
    p = root / "build" / "us" / "report.json"
    if not p.is_file():
        return {}
    data = json.loads(p.read_text(encoding="utf-8"))
    return {u["name"]: u for u in data.get("units", []) if u.get("name")}


def _pick_representative_symbol(
    unit_key: str,
    src_text: str,
    target_tokens: set[str],
    report_units: dict[str, dict[str, Any]],
) -> tuple[str, int, float]:
    """Pick a representative function symbol for ``wave select``/``pack``.

    Prefers a matched function in ``report.json`` whose definition body in
    *src_text* references one of the targeted cleanup symbols, falling back to
    the first matched function or first function in ``report.json``.
    """
    uinfo = report_units.get(unit_key) or {}
    fns = [f for f in uinfo.get("functions", []) if f.get("name")]
    if not fns:
        # Fallback when report.json is absent (e.g. minimal fixture): find first function def
        # in src_text, else synthesize a non-empty placeholder name.
        m = re.search(r"(?m)^[ \t]*(?:[A-Za-z_][\w:*&<> ]+?\s+)?([A-Za-z_~]\w*)\s*\([^;{}]*\)\s*(?:const\s*)?\{", src_text)
        if m and m.group(1) not in ("if", "for", "while", "switch", "catch"):
            return m.group(1), 0, 100.0
        uc = unit_key.removeprefix("main/")
        return f"cleanup_{uc.rsplit('/', 1)[-1]}", 0, 100.0

    # Check only the first ~40 functions for target token hit to stay fast on huge TUs.
    checked_has_tok: dict[str, bool] = {}
    if target_tokens:
        for fn in fns[:40]:
            nm = str(fn["name"])
            body = pack.function_source(src_text, nm)
            if body and any(tok in body for tok in target_tokens):
                checked_has_tok[nm] = True
                break

    def _score(fn: dict[str, Any]) -> tuple[int, int, str]:
        nm = str(fn["name"])
        has_tok = 0 if checked_has_tok.get(nm) else 1
        pct = float(fn.get("fuzzy_match_percent") or 0.0)
        return (has_tok, 0 if pct >= 100.0 else 1, nm)

    best = min(fns, key=_score)
    return (
        str(best["name"]),
        int(best.get("size") or 0),
        round(float(best.get("fuzzy_match_percent") or 0.0), 2),
    )


def _direct_and_transitive_includes(
    file_rel: str,
    text: str,
    hidx: upm.HeaderIndex,
    all_headers: set[str],
) -> set[str]:
    """Return repo-relative header paths already included (directly or transitively) by *file_rel*."""
    out: set[str] = set()
    for inc in _INCLUDE_RE.findall(text):
        tgt = upm._resolve_include_target(inc, file_rel, hidx.hdr_by_tail, all_headers)
        if tgt is not None:
            out.add(tgt)
            out.update(hidx.transitive_includes(tgt))
    return out


def _resolve_premangled_target(
    sym: str,
    d: DemangledSymbol,
    src_rel: str,
    hidx: upm.HeaderIndex,
    hdr_masked_cache: dict[str, str],
    root: Path,
) -> dict[str, Any] | None:
    """Resolve a demangled symbol against *hidx*.

    Returns a dict with ``header_path``, ``include_spelling``, ``owner_kind``,
    ``class_name``, ``member_declared``, ``member_sig_match``, ``is_static``,
    ``is_virtual``, ``is_const``, ``access``, or ``None`` if no include-able
    header declares the class / namespace function.
    """
    if not d.scope:
        return None

    qual = d.qual_scope
    scope_key = d.scope
    ci = hidx.classes.get(qual)
    if ci is None and "<" in qual:
        scope_key = tuple(s.split("<", 1)[0] for s in d.scope)
        ci = hidx.classes.get("::".join(scope_key))
    if ci is None and len(d.scope) == 1:
        short = d.scope[0].split("<", 1)[0]
        cands = hidx.short_to_qual_types.get(short)
        if cands and len(cands) == 1:
            only = next(iter(cands))
            ci = hidx.classes.get(only)
            if ci is not None:
                scope_key = ci.scope

    if ci is not None:
        hdr_rel = ci.header_path
        if not _is_header_includable_from(hdr_rel, src_rel):
            return None
        inc_spell, _is_pub = hidx.header_include_spelling.get(
            hdr_rel, upm._compute_include_spelling(hdr_rel)
        )
        member_declared = False
        member_sig_match = False
        is_static = False
        is_virtual = False
        is_const = d.is_const
        access = "public"

        if d.kind in ("ctor", "dtor"):
            cls_base = scope_key[-1].split("<", 1)[0]
            if hdr_rel not in hdr_masked_cache:
                hp = root / hdr_rel
                hdr_masked_cache[hdr_rel] = (
                    bans.mask(hp.read_text(encoding="utf-8", errors="replace"))
                    if hp.is_file()
                    else ""
                )
            htxt = hdr_masked_cache[hdr_rel]
            if d.kind == "ctor":
                member_declared = bool(re.search(rf"(?<!~)\b{re.escape(cls_base)}\s*\(", htxt))
            else:
                member_declared = bool(re.search(rf"~\s*{re.escape(cls_base)}\s*\(", htxt))
            member_sig_match = member_declared
        else:
            mlist = hidx.members.get((d.scope, d.name)) or hidx.members.get((scope_key, d.name)) or []
            # Filter to members in an include-able header (preferring ci.header_path)
            includable_mems = [m for m in mlist if _is_header_includable_from(m.header_path, src_rel)]
            if includable_mems:
                member_declared = True
                exact = [
                    m
                    for m in includable_mems
                    if m.params_canon == d.param_canonical_sig and m.is_const == d.is_const
                ]
                chosen = exact[0] if exact else includable_mems[0]
                member_sig_match = bool(exact)
                hdr_rel = chosen.header_path
                inc_spell = chosen.include_spelling
                is_static = chosen.is_static
                is_virtual = chosen.is_virtual
                is_const = chosen.is_const
                access = chosen.access

        return {
            "header_path": hdr_rel,
            "include_spelling": inc_spell,
            "owner_kind": "class",
            "class_name": ci.qual_name,
            "member_declared": member_declared,
            "member_sig_match": member_sig_match,
            "is_static": is_static,
            "is_virtual": is_virtual,
            "is_const": is_const,
            "access": access,
        }

    # Namespace function already declared in an include-able header
    ns_mems = [
        m
        for m in (hidx.members.get((d.scope, d.name)) or [])
        if m.owner_kind == "namespace" and _is_header_includable_from(m.header_path, src_rel)
    ]
    if ns_mems:
        exact = [m for m in ns_mems if m.params_canon == d.param_canonical_sig]
        chosen = exact[0] if exact else ns_mems[0]
        return {
            "header_path": chosen.header_path,
            "include_spelling": chosen.include_spelling,
            "owner_kind": "namespace",
            "class_name": d.qual_scope,
            "member_declared": True,
            "member_sig_match": bool(exact),
            "is_static": True,
            "is_virtual": False,
            "is_const": False,
            "access": "public",
        }

    return None


def _fmt_locs(locs: list[tuple[str, int]], *, limit: int = 4) -> str:
    by_file: dict[str, list[int]] = defaultdict(list)
    for frel, ln in locs:
        by_file[frel].append(ln)
    parts: list[str] = []
    for frel, lns in by_file.items():
        short = Path(frel).name
        shown = ",".join(str(x) for x in lns[:limit])
        if len(lns) > limit:
            shown += f",+{len(lns) - limit}"
        parts.append(f"{short}:{shown}")
    return "; ".join(parts)


# --------------------------------------------------------------------------- plan builder
def build_plan(
    root: Path = ROOT,
    *,
    jp_plan: dict[str, Any] | None = None,
    hub_threshold: int = HUB_TU_THRESHOLD,
    max_hits: int = MAX_HITS_PER_TASK,
    waves_dir: Path | None = None,
    skip_in_flight: bool = True,
) -> dict[str, Any]:
    """Build the ``cleanup`` wave plan dictionary."""
    root = Path(root).resolve()
    if jp_plan is None:
        jp_plan = rfj.build_plan(root)

    # US symbol lookup for already-named addresses
    us_syms = rfj.parse_symbols(root / "config" / "us" / "symbols.txt")
    us_by_name: dict[str, rfj.SymbolEntry] = {s.name: s for s in us_syms}
    us_by_addr: dict[int, list[rfj.SymbolEntry]] = defaultdict(list)
    for s in us_syms:
        us_by_addr[s.addr].append(s)

    # JP mapping from rename_from_jp.build_plan
    jp_by_old: dict[str, dict[str, Any]] = {
        str(r["old_name"]): r for r in jp_plan.get("renames", []) if r.get("old_name")
    }
    jp_class_index = grp.build_jp_class_index(root)

    # Header includer counts (exact path-resolved + pack key) & class/member index
    hdr_tu_counts, _ = grp.scan_headers(root)
    pack_inc_counts = pack.header_includer_counts(root, refresh=True)
    hidx = upm.build_header_index(root)
    all_indexed_headers = set(hidx.header_include_spelling)
    hdr_masked_cache: dict[str, str] = {}
    report_units = _load_report_units(root)

    # In-flight waves
    eff_waves_dir = wave.WAVES if waves_dir is None else Path(waves_dir)
    active_waves = wave.in_flight_waves(eff_waves_dir) if skip_in_flight else []
    in_flight_set = wave.in_flight_files(eff_waves_dir) if skip_in_flight else set()

    task_entries: list[dict[str, Any]] = []
    skipped_in_flight_units: list[dict[str, Any]] = []
    skipped_zero_count = 0

    for unit_key, src_path in _iter_units(root):
        uc = unit_key.removeprefix("main/")
        src_rel = src_path.resolve().relative_to(root).as_posix()
        if pack.is_reserved_file(src_rel):
            continue

        hdr_path = pack._header_for(src_path, root=root)
        hdr_rel = (
            hdr_path.resolve().relative_to(root).as_posix()
            if (hdr_path is not None and hdr_path.is_file())
            else None
        )
        hdr_includers = 0
        if hdr_rel is not None and hdr_path is not None:
            hdr_includers = max(
                hdr_tu_counts.get(hdr_rel, 0),
                pack_inc_counts.get(pack._header_include_key(hdr_path, root), 0),
            )

        include_hdr = bool(
            hdr_rel is not None
            and hdr_includers <= hub_threshold
            and not pack.is_reserved_file(hdr_rel)
        )
        task_files = [src_rel, hdr_rel] if (include_hdr and hdr_rel is not None) else [src_rel]
        task_files_set = set(task_files)

        # Skip TUs owned by currently in-flight waves
        if skip_in_flight:
            in_flight_matches = [f for f in task_files if f in in_flight_set]
            if in_flight_matches:
                skipped_in_flight_units.append(
                    {
                        "unit": unit_key,
                        "source_path": src_rel,
                        "owned_files": task_files,
                        "in_flight_matches": in_flight_matches,
                    }
                )
                continue

        # Read task files once
        file_texts: dict[str, str] = {}
        file_masked: dict[str, str] = {}
        file_nocomments: dict[str, str] = {}
        for frel in task_files:
            txt = (root / frel).read_text(encoding="utf-8", errors="replace")
            file_texts[frel] = txt
            file_masked[frel] = bans.mask(txt)
            file_nocomments[frel] = bans._COMMENT.sub(bans._blank, txt)

        # Baseline counter snapshot across task_files
        baseline_counts: Counter[str] = Counter()
        for frel in task_files:
            baseline_counts.update(wave._counts(file_texts[frel]))

        # ---- Kind 1: label hits ----
        lbl_locs: dict[str, list[tuple[str, int]]] = defaultdict(list)
        for frel in task_files:
            masked = file_masked[frel]
            for m in faithful.HARD["label"].finditer(masked):
                ln = masked.count("\n", 0, m.start()) + 1
                lbl_locs[m.group(0)].append((frel, ln))

        label_items: list[dict[str, Any]] = []
        for lbl in sorted(lbl_locs):
            locs = lbl_locs[lbl]
            addr = int(lbl.rsplit("_", 1)[1], 16)
            us_entry = us_by_name.get(lbl)
            cand_addrs = [addr]
            if us_entry is not None and us_entry.addr != addr:
                cand_addrs.insert(0, us_entry.addr)

            us_real: rfj.SymbolEntry | None = None
            for a in cand_addrs:
                at_a = [s for s in us_by_addr.get(a, []) if _is_real_symbol_name(s.name)]
                if at_a:
                    if us_entry is not None:
                        same_sec = [s for s in at_a if s.section == us_entry.section]
                        us_real = same_sec[0] if same_sec else at_a[0]
                    else:
                        us_real = at_a[0]
                    break

            if us_real is not None:
                _cls, sym_kind = rfj.classify_jp_symbol(us_real)
                proposed_name = us_real.name
                source = "us_symbols"
                rename_needed = False
                us_addr_str = f"0x{us_real.addr:08X}"
                section = us_real.section
            elif lbl in jp_by_old:
                rec = jp_by_old[lbl]
                proposed_name = str(rec["new_name"])
                source = "jp_symbols"
                rename_needed = True
                sym_kind = str(rec.get("kind") or "c_ident")
                us_addr_str = str(rec.get("us_addr") or f"0x{addr:08X}")
                section = str(rec.get("section") or "")
            else:
                continue

            demangled_cls = (
                grp.demangle_jp_class(proposed_name, sym_kind, jp_class_index)
                if sym_kind in _HAND_VTABLE_KINDS
                else None
            )
            label_items.append(
                {
                    "kind": "label",
                    "symbol": lbl,
                    "label": lbl,
                    "proposed_name": proposed_name,
                    "source": source,
                    "rename_needed": rename_needed,
                    "rename": f"{lbl}={proposed_name}" if rename_needed else None,
                    "sym_kind": sym_kind,
                    "demangled_class": demangled_cls,
                    "section": section,
                    "us_addr": us_addr_str,
                    "hits": len(locs),
                    "locations": [{"file": f, "line": ln} for f, ln in locs],
                    "locs_str": _fmt_locs(locs),
                }
            )

        # ---- Kind 2: premangled / premangled_c_decl / mangled_c hits ----
        pm_locs: dict[str, list[tuple[str, int]]] = defaultdict(list)
        pm_paren_counts: Counter[str] = Counter()
        pm_noparen_counts: Counter[str] = Counter()
        pcd_counts: Counter[str] = Counter()
        mc_counts: Counter[str] = Counter()
        for frel in task_files:
            masked = file_masked[frel]
            n_m = len(masked)
            for m in bans.BANS["premangled"].finditer(masked):
                sym = m.group(0)
                ln = masked.count("\n", 0, m.start()) + 1
                pm_locs[sym].append((frel, ln))
                j = m.end()
                while j < n_m and masked[j] in " \t":
                    j += 1
                if j < n_m and masked[j] == "(":
                    pm_paren_counts[sym] += 1
                else:
                    pm_noparen_counts[sym] += 1
            pcd_counts.update(_premangled_c_decl_symbols(file_nocomments[frel]))
            mc_counts.update(_mangled_c_symbols(file_nocomments[frel]))

        already_included: set[str] = set()
        for frel in task_files:
            already_included.update(
                _direct_and_transitive_includes(frel, file_texts[frel], hidx, all_indexed_headers)
            )
            already_included.add(frel)

        premangled_items: list[dict[str, Any]] = []
        blocked_external_premangled: list[dict[str, Any]] = []
        blocked_vtable_slot_premangled: list[dict[str, Any]] = []

        for sym in sorted(pm_locs):
            d = demangle(sym)
            if d is None or not d.scope:
                continue
            resolved = _resolve_premangled_target(sym, d, src_rel, hidx, hdr_masked_cache, root)
            if resolved is None:
                continue
            locs = pm_locs[sym]
            hdr_target = resolved["header_path"]
            member_declared = bool(resolved["member_declared"])
            hdr_owned = hdr_target in task_files_set
            implicit_cdtor = d.kind in ("ctor", "dtor") and len(d.params) == 0
            pcd_h = int(pcd_counts.get(sym, 0))
            mc_h = int(mc_counts.get(sym, 0))
            paren_h = int(pm_paren_counts.get(sym, 0))
            noparen_h = int(pm_noparen_counts.get(sym, 0))
            call_h = max(0, paren_h - pcd_h)
            is_nonstatic_member = (resolved["owner_kind"] == "class" and not resolved["is_static"])
            vtable_slot_only = is_nonstatic_member and call_h == 0 and noparen_h > 0
            item = {
                "kind": "premangled",
                "symbol": sym,
                "demangled": d.display_signature(),
                "demangled_kind": d.kind,
                "class_name": resolved["class_name"],
                "owner_kind": resolved["owner_kind"],
                "header_path": hdr_target,
                "include_spelling": resolved["include_spelling"],
                "already_included": hdr_target in already_included,
                "header_owned": hdr_owned,
                "member_declared": member_declared,
                "member_sig_match": bool(resolved["member_sig_match"]),
                "is_static": bool(resolved["is_static"]),
                "is_virtual": bool(resolved["is_virtual"]),
                "is_const": bool(resolved["is_const"]),
                "access": resolved["access"],
                "hits": call_h if (is_nonstatic_member and noparen_h > 0 and call_h > 0) else len(locs),
                "total_occurrences": len(locs),
                "call_hits": call_h,
                "addr_ref_hits": noparen_h,
                "premangled_c_decl_hits": pcd_h,
                "mangled_c_hits": mc_h,
                "locations": [{"file": f, "line": ln} for f, ln in locs],
                "locs_str": _fmt_locs(locs),
            }
            if vtable_slot_only:
                blocked_vtable_slot_premangled.append(item)
            elif member_declared or hdr_owned or implicit_cdtor:
                premangled_items.append(item)
            else:
                blocked_external_premangled.append(item)

        all_actionable = label_items + premangled_items
        if not all_actionable:
            skipped_zero_count += 1
            continue

        # ---- Prioritize & cap at max_hits (~25) ----
        def _item_priority(it: dict[str, Any]) -> tuple[int, int, str]:
            if it["kind"] == "premangled":
                tier = 0 if it["member_declared"] else 2
            else:
                safe_lbl = (
                    it["sym_kind"] not in _HAND_VTABLE_KINDS
                    and (it["source"] == "us_symbols" or it["sym_kind"] == "c_ident")
                )
                tier = 1 if safe_lbl else 3
            return (tier, -int(it["hits"]), str(it["symbol"]))

        all_actionable.sort(key=_item_priority)
        selected: list[dict[str, Any]] = []
        capped_hits = 0
        for it in all_actionable:
            h = int(it["hits"])
            if selected and capped_hits + h > max_hits:
                continue
            selected.append(it)
            capped_hits += h
            if capped_hits >= max_hits:
                break

        total_actionable_hits = sum(int(it["hits"]) for it in all_actionable)
        sel_labels = [it for it in selected if it["kind"] == "label"]
        sel_premangled = [it for it in selected if it["kind"] == "premangled"]
        total_label_hits = sum(int(it["hits"]) for it in label_items)
        total_pm_hits = sum(int(it["hits"]) for it in premangled_items)
        sel_label_hits = sum(int(it["hits"]) for it in sel_labels)
        sel_pm_hits = sum(int(it["hits"]) for it in sel_premangled)
        sel_pcd_hits = sum(int(it["premangled_c_decl_hits"]) for it in sel_premangled)
        sel_mc_hits = sum(int(it["mangled_c_hits"]) for it in sel_premangled)

        if sel_labels and sel_premangled:
            root_cause = "cleanup_mixed"
        elif sel_labels:
            root_cause = "cleanup_label"
        else:
            root_cause = "cleanup_premangled"

        target_counters: list[str] = []
        if sel_labels:
            target_counters.append("label")
        if sel_premangled:
            target_counters.append("ban:premangled")
            if sel_pcd_hits > 0:
                target_counters.append("ban:premangled_c_decl")
            if sel_mc_hits > 0:
                target_counters.append("mangled_c")

        renames_list = [str(it["rename"]) for it in sel_labels if it["rename_needed"] and it["rename"]]
        pair_flags = " ".join(f"--pair-alias {shlex.quote(r)}" for r in renames_list)
        verify_cmd = f".venv/bin/python3 tools/coop/hexdiff.py {uc} --all" + (
            f" {pair_flags}" if pair_flags else ""
        )

        # Build concise concrete per-hit evidence strings
        evidence: list[str] = []
        base_summary = ", ".join(f"{k}={baseline_counts.get(k, 0)}" for k in target_counters)
        evidence.append(
            f"targeted counters (baseline in owned files): {base_summary}; "
            f"selected {len(selected)} symbol(s) / {capped_hits} hit(s)"
            + (f" (capped from {total_actionable_hits} actionable hits)" if capped_hits < total_actionable_hits else "")
        )
        if renames_list:
            evidence.append(
                f"renames ({len(renames_list)}, write one `old=new` per line to `/tmp/xb/plans/<task>.renames`; "
                f"do NOT edit `config/`): {' '.join(renames_list)}"
            )

        for it in sel_premangled:
            decl_state = (
                "member declared=YES"
                + (" (exact sig)" if it["member_sig_match"] else " (check overload/sig)")
                if it["member_declared"]
                else (
                    "member declared=NO (header is owned — declare it there)"
                    if it["header_owned"]
                    else "member declared=NO (implicit 0-arg ctor/dtor — check class header)"
                )
            )
            qual_bits: list[str] = []
            if it["is_static"]:
                qual_bits.append("static")
            if it["is_virtual"]:
                qual_bits.append("virtual — use qualified `obj->Class::fn(...)` to keep direct `bl`")
            if it["is_const"]:
                qual_bits.append("const")
            if it["access"] != "public":
                qual_bits.append(f"access={it['access']}")
            qual_note = f" [{', '.join(qual_bits)}]" if qual_bits else ""
            inc_note = (
                "already included"
                if it["already_included"]
                else f"add `#include {it['include_spelling']}`"
            )
            decl_cnt = (
                f", extern_c_decl={it['premangled_c_decl_hits']}"
                if it["premangled_c_decl_hits"]
                else ""
            )
            evidence.append(
                f"[premangled] `{it['symbol']}` -> `{it['demangled']}` | "
                f"header: `{it['header_path']}` ({inc_note}; {decl_state}){qual_note} | "
                f"hits={it['hits']}{decl_cnt} ({it['locs_str']})"
            )

        for it in sel_labels:
            if it["rename_needed"]:
                ren_note = (
                    f"symbols.txt rename NEEDED (`{it['rename']}` -> write to "
                    f"`/tmp/xb/plans/<task>.renames`, NEVER edit `config/`, verify with `--pair-alias`)"
                )
            else:
                ren_note = "already named in `config/us/symbols.txt` (NO symbols.txt rename needed)"
            if it["sym_kind"] in _HAND_VTABLE_KINDS:
                cls_hint = f" for `{it['demangled_class']}`" if it["demangled_class"] else ""
                kind_note = (
                    f" [{it['sym_kind']}{cls_hint} — use real class/virtual dtor, "
                    f"NEVER write raw `__vt__`/`__RTTI__` (`ban:hand_vtable`)]"
                )
            else:
                kind_note = f" [{it['sym_kind']}]"
            evidence.append(
                f"[label] `{it['label']}` -> `{it['proposed_name']}`{kind_note} | "
                f"{ren_note} | hits={it['hits']} ({it['locs_str']})"
            )

        evidence.append(f"verify: `{verify_cmd}` (no function/data/extab regression)")

        # Proposed edits strictly over task_files (never hub headers or config/)
        action_bits: list[str] = []
        if sel_premangled:
            hdrs_to_inc = sorted(
                {it["include_spelling"] for it in sel_premangled if not it["already_included"]}
            )
            inc_clause = (
                f"include {', '.join(f'`{h}`' for h in hdrs_to_inc[:5])}"
                + (f" (+{len(hdrs_to_inc) - 5} more)" if len(hdrs_to_inc) > 5 else "")
                + " and "
                if hdrs_to_inc
                else ""
            )
            action_bits.append(
                f"{inc_clause}replace {sel_pm_hits} premangled hit(s) ({len(sel_premangled)} symbol(s)) "
                f"with real C++ member/namespace calls and delete their `extern \"C\"` declarations"
            )
        if sel_labels:
            action_bits.append(
                f"replace {sel_label_hits} `lbl_` hit(s) ({len(sel_labels)} symbol(s)) with their real names"
                + (
                    " (write `old=new` renames to `/tmp/xb/plans/<task>.renames`, do NOT edit `config/`)"
                    if renames_list
                    else ""
                )
            )
        proposed_edits: list[dict[str, str]] = [
            {"file": src_rel, "action": "; ".join(action_bits) + "."}
        ]
        if include_hdr and hdr_rel is not None:
            hdr_used = any(
                any(loc["file"] == hdr_rel for loc in it["locations"])
                or (it["kind"] == "premangled" and it["header_path"] == hdr_rel and not it["member_declared"])
                for it in selected
            )
            if hdr_used:
                proposed_edits.append(
                    {
                        "file": hdr_rel,
                        "action": (
                            "Update paired non-hub header (<=3 TUs): declare any missing class members "
                            "listed in evidence and remove/replace matching `lbl_` or premangled `extern \"C\"` declarations."
                        ),
                    }
                )

        coll_parts: list[str] = []
        if hdr_rel is not None and not include_hdr:
            reason = (
                f"reserved header"
                if pack.is_reserved_file(hdr_rel)
                else f"hub header ({hdr_includers} TUs > {hub_threshold})"
            )
            coll_parts.append(
                f"Paired header `{hdr_rel}` is excluded ({reason}) — do NOT edit it; "
                f"only edit `{src_rel}`, and report BLOCKED if header edits are required."
            )
        if blocked_external_premangled:
            coll_parts.append(
                f"{len(blocked_external_premangled)} additional premangled symbol(s) reference members "
                f"not yet declared in external unowned headers and are excluded from this task."
            )
        collateral_note = " ".join(coll_parts) if coll_parts else None

        target_tokens = {str(it["symbol"]) for it in selected}
        primary_sym, sym_size, sym_pct = _pick_representative_symbol(
            unit_key, file_texts[src_rel], target_tokens, report_units
        )

        ren_acc = (
            f" Do NOT edit `config/` — write `old=new` renames to `/tmp/xb/plans/<task>.renames`."
            if renames_list
            else ""
        )
        plan_acceptance = (
            f"{PLAN_ACCEPTANCE_CORE} "
            f"Targeted counters: {', '.join(target_counters)}. "
            f"Verify locally with `{verify_cmd}`.{ren_acc}"
        )

        summary_parts: list[str] = []
        if sel_pm_hits:
            summary_parts.append(f"{sel_pm_hits} premangled ({len(sel_premangled)} sym)")
        if sel_label_hits:
            summary_parts.append(f"{sel_label_hits} label ({len(sel_labels)} sym)")
        summary = (
            f"Clean up {', '.join(summary_parts)} in `{uc}` "
            f"({capped_hits}/{total_actionable_hits} actionable hit(s), zero byte change)."
        )

        entry: dict[str, Any] = {
            "unit": unit_key,
            "source_path": src_rel,
            "header_path": hdr_rel if include_hdr else None,
            "excluded_header": hdr_rel if (hdr_rel is not None and not include_hdr) else None,
            "excluded_header_includers": hdr_includers if (hdr_rel is not None and not include_hdr) else 0,
            "owned_files": task_files,
            "symbol": primary_sym,
            "size": sym_size,
            "pct": sym_pct,
            "root_cause": root_cause,
            "group_key": f"cleanup::{root_cause}::{unit_key}",
            "summary": summary,
            "proposed_edits": proposed_edits,
            "evidence": evidence,
            "confidence": "high",
            "est_gain": 0,
            "collateral_note": collateral_note,
            "mechanical": False,
            "validated": False,
            "plan_acceptance": plan_acceptance,
            "hub_includer_threshold": hub_threshold,
            "target_counters": target_counters,
            "baseline_counters": {k: int(baseline_counts.get(k, 0)) for k in target_counters},
            "renames": renames_list,
            "renames_file_template": "/tmp/xb/plans/<task>.renames" if renames_list else None,
            "actionable_hits": total_actionable_hits,
            "capped_hits": capped_hits,
            "capped": capped_hits < total_actionable_hits,
            "actionable_hits_by_kind": {
                "label": total_label_hits,
                "premangled": total_pm_hits,
                "premangled_c_decl": sum(int(it["premangled_c_decl_hits"]) for it in premangled_items),
                "mangled_c": sum(int(it["mangled_c_hits"]) for it in premangled_items),
            },
            "selected_hits_by_kind": {
                "label": sel_label_hits,
                "premangled": sel_pm_hits,
                "premangled_c_decl": sel_pcd_hits,
                "mangled_c": sel_mc_hits,
            },
            "label_items": sel_labels,
            "premangled_items": sel_premangled,
            "total_label_symbols": len(label_items),
            "total_premangled_symbols": len(premangled_items),
            "blocked_external_premangled_count": len(blocked_external_premangled),
            "blocked_vtable_slot_premangled_count": len(blocked_vtable_slot_premangled),
        }
        task_entries.append(entry)

    # Rank tasks by total actionable hits (with concrete evidence) descending.
    task_entries.sort(key=lambda e: (-int(e["actionable_hits"]), -int(e["capped_hits"]), str(e["unit"])))

    # Aggregate summary stats
    by_rc: dict[str, list[dict[str, Any]]] = defaultdict(list)
    for e in task_entries:
        by_rc[str(e["root_cause"])].append(e)

    rc_titles = {
        "cleanup_premangled": "Replace premangled C++ extern \"C\" decls/calls with real headers & C++ calls",
        "cleanup_label": "Replace lbl_ references with real US/JP symbol names",
        "cleanup_mixed": "Combined label + premangled cleanup in one TU",
    }
    summary_by_rc = [
        {
            "root_cause": rc,
            "title": rc_titles.get(rc, rc),
            "count": len(entries),
            "expected_gain": 0,
            "actionable_hits": sum(int(e["actionable_hits"]) for e in entries),
            "capped_hits": sum(int(e["capped_hits"]) for e in entries),
            "mechanical": "No (agent TU cleanup with concrete per-hit evidence)",
            "mechanical_count": 0,
            "units": [e["unit"] for e in entries],
        }
        for rc, entries in sorted(by_rc.items(), key=lambda kv: (-len(kv[1]), kv[0]))
    ]

    total_lbl = sum(int(e["actionable_hits_by_kind"]["label"]) for e in task_entries)
    total_pm = sum(int(e["actionable_hits_by_kind"]["premangled"]) for e in task_entries)
    total_pcd = sum(int(e["actionable_hits_by_kind"]["premangled_c_decl"]) for e in task_entries)
    total_mc = sum(int(e["actionable_hits_by_kind"]["mangled_c"]) for e in task_entries)
    sel_lbl = sum(int(e["selected_hits_by_kind"]["label"]) for e in task_entries)
    sel_pm = sum(int(e["selected_hits_by_kind"]["premangled"]) for e in task_entries)
    sel_pcd = sum(int(e["selected_hits_by_kind"]["premangled_c_decl"]) for e in task_entries)
    sel_mc = sum(int(e["selected_hits_by_kind"]["mangled_c"]) for e in task_entries)

    return {
        "schema_version": 1,
        "plan_kind": "cleanup",
        "plan_title": PLAN_TITLE,
        "plan_rule": PLAN_RULE,
        "plan_acceptance": PLAN_ACCEPTANCE_CORE,
        "skip_matched": False,
        "preserve_order": True,
        "default_skip_causes": [],
        "target_counters": list(wave.CLEANUP_DEFAULT_COUNTERS),
        "generated_from": (
            "tools/coop/faithful.py (HARD: label, mangled_c) + "
            "tools/coop/land/bans.py (premangled, premangled_c_decl) + "
            "config/us/symbols.txt + tools/coop/rename_from_jp.py + "
            "tools/coop/unpremangle.py (header index) + build/us/report.json"
        ),
        "hub_includer_threshold": hub_threshold,
        "max_hits_per_task": max_hits,
        "in_flight_waves": active_waves,
        "in_flight_files_count": len(in_flight_set),
        "total_functions": len(task_entries),
        "total_units": len(task_entries),
        "total_skipped_in_flight_units": len(skipped_in_flight_units),
        "total_skipped_zero_actionable_units": skipped_zero_count,
        "total_expected_gain": 0,
        "actionable_hits_by_kind": {
            "label": total_lbl,
            "premangled": total_pm,
            "premangled_c_decl": total_pcd,
            "mangled_c": total_mc,
            "total": total_lbl + total_pm,
        },
        "selected_hits_by_kind": {
            "label": sel_lbl,
            "premangled": sel_pm,
            "premangled_c_decl": sel_pcd,
            "mangled_c": sel_mc,
            "total": sel_lbl + sel_pm,
        },
        "mechanical_tool": "tools/coop/gen_cleanup_plan.py",
        "mechanical_functions": 0,
        "non_mechanical_actionable_functions": len(task_entries),
        "summary_by_root_cause": summary_by_rc,
        "skipped_in_flight_units": skipped_in_flight_units,
        "functions": task_entries,
    }


def build_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(
        description="Generate docs/evidence/cleanup/cleanup_plan.json for orchestrated cleanup waves."
    )
    ap.add_argument("--out", type=Path, default=OUT_PATH, help="Output JSON path")
    ap.add_argument("--root", type=Path, default=ROOT, help="Repository root")
    ap.add_argument(
        "--hub-threshold",
        type=int,
        default=HUB_TU_THRESHOLD,
        help="Exclude paired headers included by more than this many TUs (default: 3)",
    )
    ap.add_argument(
        "--max-hits",
        type=int,
        default=MAX_HITS_PER_TASK,
        help="Cap actionable hits per TU task (default: 25)",
    )
    ap.add_argument(
        "--waves-dir",
        type=Path,
        default=None,
        help="Override waves directory for in-flight wave exclusion (default: /tmp/xb/waves)",
    )
    ap.add_argument(
        "--no-skip-in-flight",
        action="store_true",
        help="Do not skip TUs owned by in-flight waves",
    )
    ap.add_argument("--dry", action="store_true", help="Print summary without writing output JSON")
    return ap


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    plan = build_plan(
        root=args.root,
        hub_threshold=args.hub_threshold,
        max_hits=args.max_hits,
        waves_dir=args.waves_dir,
        skip_in_flight=not args.no_skip_in_flight,
    )
    if not args.dry:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        atomic_write_text(args.out, json.dumps(plan, indent=2, ensure_ascii=False) + "\n")
    ak = plan["actionable_hits_by_kind"]
    sk = plan["selected_hits_by_kind"]
    dest = "(dry)" if args.dry else str(args.out)
    print(
        f"wrote {dest}: tasks={plan['total_units']} "
        f"(actionable: total={ak['total']}, label={ak['label']}, premangled={ak['premangled']}, "
        f"premangled_c_decl={ak['premangled_c_decl']}, mangled_c={ak['mangled_c']}; "
        f"capped={sk['total']}; skipped_in_flight={plan['total_skipped_in_flight_units']}, "
        f"skipped_zero={plan['total_skipped_zero_actionable_units']})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

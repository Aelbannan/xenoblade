#!/usr/bin/env python3
"""Committed code-smell report + CI gate for the game-code translation units.

Scans the game-code C++ TUs (src/kyoshin, libs/monolib/src, libs/nw4r/src)
for the smell families tracked by the team and writes a deterministic report
to docs/CODE_SMELLS.md.

With ``--rvl`` the same detector is pointed at the RVL_SDK C TUs
(libs/RVL_SDK/src) and writes docs/CODE_SMELLS_RVL.md. That report is
informational (not CI-gated): asm-function bodies are stripped from the
C-level metrics and void* usage is classified by context because much of it
is API-mandated (allocators, OS/FS/IPC buffers, Bluetooth stack).

Usage:
    python3 tools/coop/smell_report.py --write          # regenerate docs/CODE_SMELLS.md
    python3 tools/coop/smell_report.py --check          # CI gate: stale OR per-TU regression -> exit 1
    python3 tools/coop/smell_report.py --check --no-strict  # freshness only (no regression gate)
    python3 tools/coop/smell_report.py --ratchet        # lower per-TU ceilings (shrink-only)
    python3 tools/coop/smell_report.py --completeness   # live TU status from targets.json (stdout only)

--check (CI):
  1. freshness: the committed docs/CODE_SMELLS.md must equal what --write
     produces for the current tree. Any src change that alters a smell count
     forces a regeneration (visible in the PR diff, like readme_status.py).
  2. regression (strict): per-TU smell metrics must not *increase* relative
     to the baseline committed on the base branch (origin/main by default,
     or --base <ref>, or HEAD~1 as a local fallback). TUs absent from the
     base baseline (new files) are exempt; cleanup that reduces counts is
     always allowed. This cannot be defeated by regenerating the report in
     the same PR, because the comparison source is the base branch's copy.

  3. ratchet: per-TU METRICS must not exceed the checked-in ceilings in
     tools/coop/smell_baseline.json (works without git history). New TUs
     with smells must be registered with --ratchet; --ratchet only lowers
     existing ceilings and refuses to run while any TU regresses.

The readability counters (STYLE_METRICS, tools/coop/style_scan.py) use the same two gates.
A gated metric that the baseline file does not know yet (its "metrics" list) is skipped with
a note by --check and seeded at today's counts by the next --ratchet; from then on it only
shrinks. The strict comparison skips it until the base branch's report has it.

The report also carries a derived "clean" tier (tools/coop/clean_tier.py):
accepted functions whose body has zero gated smells.

--completeness: prints the TU status table derived from the target registry
(tools/coop/targets.json) — the replacement for the retired ALL_TUS.md.
"""

from __future__ import annotations

import os

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop.smell_scan import (  # noqa: E402
    RE_ASM_ENTRY,
    RE_ASM_PAREN,
    RE_EXTERN_C,
    RE_EXTERN_C_BLOCK,
    RE_VOID_PTR,
    RE_VOID_PTR_CAST,
    Stats,
    scan_file,
)
from tools.coop.ptr_sites import scan_roots as scan_ptr_sites  # noqa: E402
from tools.coop.style_scan import TREE, Style, scan_tree, work_list  # noqa: E402
from tools.coop.view_audit import scan_roots as scan_views  # noqa: E402

REPORT = ROOT / "docs" / "CODE_SMELLS.md"
# Checked-in per-TU ratchet (shrink-only; see cmd_ratchet / _check_ratchet).
RATCHET = ROOT / "tools" / "coop" / "smell_baseline.json"
RVL_REPORT = ROOT / "docs" / "CODE_SMELLS_RVL.md"
BEGIN_BASELINE = "<!-- BEGIN BASELINE -->"
END_BASELINE = "<!-- END BASELINE -->"

# Game-code C++ roots scanned for smells (SDK C code is out of scope).
ROOTS = ("src/kyoshin", "libs/monolib/src", "libs/nw4r/src")
HEADER_ROOTS = ("src/kyoshin", "include", "libs/monolib/include")
RVL_ROOT = ROOT / "libs" / "RVL_SDK" / "src"

# RVL_SDK-specific void* context classification.
RVL_CB_CAST = re.compile(r"\(\s*void\s*\(\s*\*\s*\)\s*\([^()]*\)\s*\)")  # ((void(*)(...))...) interop casts
RVL_SELF_OFFSET = re.compile(
    r"\(\s*(?:char|u8|u16|u32|s8|s16|s32|s64|u64|int)\s*\*\s*\)\s*self\b"
)  # (char*)self + N -> should be a typed struct/field access

# metric key (Stats attr) -> display name
METRICS = (
    ("extern_c_nonlbl_decl", "extC-decl"),
    ("extern_c_nonlbl_def", "extC-def"),
    ("extern_cpp_decl", "extCpp-decl"),
    ("self_params", "self"),
    ("void_ptr", "void*"),
    ("ptr_arith", "ptr-arith"),
    ("deref_arith", "deref-arith"),
    ("asm_code", "asm"),
    ("rn_params", "rN"),
    ("reg_local", "reg-local"),
    ("goto_count", "goto"),
    # member functions written as free functions (`void CFoo_Update(CFoo* foo)`),
    # whatever the first parameter is named; same detector as the land-gate ban.
    ("pseudo_member", "pseudo-member"),
    # reinterpret_cast & C-style class-pointer casts in project C++ (src/, include/, libs/monolib/);
    # excludes libs/nw4r and libs/RVL_SDK where it is idiomatic SDK style.
    ("reinterpret_cast", "reint-cast"),
    ("c_style_ptr_cast", "c-ptr-cast"),
    ("c_style_prim_ptr_cast", "c-prim-ptr"),
    # strict-aliasing type-pun derefs, manual vtable calls, ptr->int casts, const_cast, pre-include #define
    ("ptr_pun_deref", "ptr-pun"),
    ("hand_vptr_call", "vptr-call"),
    ("ptr_to_int_cast", "ptr-to-int"),
    ("const_cast", "const-cast"),
    ("pre_include_define", "pre-inc-def"),
    ("char_literal_cast", "char-lit-cast"),
    ("cpp_undef", "cpp-undef"),
    ("hand_libc_extern", "libc-extern"),
    ("memset_this", "memset-this"),
    ("self_assign", "self-assign"),
    ("manual_dtor_call", "manual-dtor"),
    ("raw_hex_escape_str", "hex-esc-str"),
    ("delete_void_ptr", "delete-void*"),
    # Fakematch-candidate families (source reproduces retail codegen, not
    # retail source; each hit is a candidate for the natural-rewrite hexdiff
    # test). Audited 2026-10-10: the remaining schedule pragmas (the
    # CBattleMan_ResetTimer off/on bracket) and the SeqSound ctor
    # side-effect initializer were both natural-rewrite verified as
    # load-bearing; natural forms regress them (60% / 87.2%).
    ("asm_insn_shim", "asm-shim"),
    ("schedule_pragma", "schedule-pragma"),
    ("init_side_effect", "init-side-effect"),
)

# Curated per-expression site metrics (tools/coop/ptr_sites.py). Kept out of
# METRICS so the RVL report and the strict regression gate are unchanged: the
# accepted-function total is non-monotonic (a TU reaching acceptance moves
# pre-existing sites into the accepted set), so it is informational only.
SITE_METRICS = (
    ("ptr_sites", "ptr-sites"),
    ("ptr_sites_accepted", "ptr-acc"),
)

# Curated TU-local view-struct audit (informational; see view_audit.py).
VIEW_METRICS = (
    ("view_total", "views"),
    ("view_debt", "view-debt"),
    ("view_dup", "view-hack"),
)

# Readability counters of the project's own C++ (tools/coop/style_scan.py). Gated like METRICS,
# but apart from them: the clean tier, the severity list and the RVL report are defined over
# METRICS and keep their meaning. ``dup_tree`` has one ceiling for the whole tree (row TREE).
STYLE_METRICS = (
    ("dup_block", "dup-block"),
    ("dup_tree", "dup-tree"),
    ("bare_case", "bare-case"),
    ("raw_mask", "raw-mask"),
    ("temp_name", "temp-name"),
    ("offset_name", "offset-name"),
)
# Reported, never gated: retail decides the return type of many of them.
STYLE_INFO = (("bool_as_int", "bool-as-int"),)
GATED = METRICS + STYLE_METRICS
WORK_LIST_GROUPS = 40
SEVERITY_WEIGHTS = {  # cleanable-smell weight for the top-offenders list
    "extern_c_nonlbl_decl": 1,
    "extern_c_nonlbl_def": 2,
    "self_params": 2,
    "self_access": 1,
    "void_ptr": 1,
    "void_ptr_cast": 1,
    "ptr_arith": 1,
    "deref_arith": 1,
    "asm_code": 3,
    "rn_params": 2,
    "reg_local": 1,
    "extern_cpp_decl": 1,
    "pseudo_member": 2,
    "reinterpret_cast": 1,
    "c_style_ptr_cast": 1,
    "c_style_prim_ptr_cast": 1,
    "ptr_pun_deref": 2,
    "hand_vptr_call": 3,
    "ptr_to_int_cast": 2,
    "const_cast": 1,
    "pre_include_define": 3,
    "char_literal_cast": 1,
    "cpp_undef": 2,
    "hand_libc_extern": 1,
    "memset_this": 2,
    "self_assign": 2,
    "manual_dtor_call": 2,
    "raw_hex_escape_str": 1,
    "delete_void_ptr": 3,
    "asm_insn_shim": 3,
    "schedule_pragma": 3,
    "init_side_effect": 4,  # strongest fakematch signal: pure codegen choreography
}


def scan_all() -> dict[str, Stats]:
    rows: dict[str, Stats] = {}
    for root in ROOTS:
        for f in sorted((ROOT / root).rglob("*.cpp")):
            rel = Path(f).relative_to(ROOT)
            rows[str(rel)] = scan_file(f)
    for root in HEADER_ROOTS:
        base = ROOT / root
        if not base.is_dir():
            continue
        for ext in ("*.hpp", "*.h"):
            for f in sorted(base.rglob(ext)):
                rel = Path(f).relative_to(ROOT)
                rows[str(rel)] = scan_file(f)
    # Curated per-expression sites, split by enclosing-function acceptance.
    for rel, site in scan_ptr_sites(ROOTS).items():
        s = rows.get(rel)
        if s is None:
            continue
        s.ptr_sites = site.total
        s.ptr_sites_accepted = site.accepted
        s.ptr_sites_by_cat = dict(site.by_category)
        s.ptr_acc_by_cat = dict(site.by_category_accepted)
    # Curated TU-local view-struct debt audit.
    for v in scan_views(ROOTS):
        s = rows.get(v.file)
        if s is None:
            continue
        s.view_total += 1
        if v.klass in ("debt", "duplicate"):
            s.view_debt += 1
        if v.klass == "duplicate":
            s.view_dup += 1
    return rows


def scan_style() -> Style:
    return scan_tree(ROOT)


def severity(s: Stats) -> int:
    return sum(getattr(s, k) * w for k, w in SEVERITY_WEIGHTS.items())


def totals(rows: dict[str, Stats]) -> Stats:
    t = Stats()
    for s in rows.values():
        for k, _ in METRICS + SITE_METRICS + VIEW_METRICS:
            setattr(t, k, getattr(t, k) + getattr(s, k))
        t.extern_c_total += s.extern_c_total
        t.extern_c_lbl += s.extern_c_lbl
        t.self_access += s.self_access
        t.void_ptr_cast += s.void_ptr_cast
        t.pragma += s.pragma
    return t


# Zero-count seeding for freshly introduced metrics: the strict regression
# gate treats a metric absent from the base baseline as "new" (skipped this
# round, see cmd_check) so an initial baseline can be committed without
# exploding on existing hits; seeding these keys at 0 makes them established
# from the very first commit after introduction, so future increases are
# enforced normally.
NEW_METRIC_SEED = (
    "asm_insn_shim", "schedule_pragma", "init_side_effect", "pseudo_member",
    "reinterpret_cast", "c_style_ptr_cast", "c_style_prim_ptr_cast", "extern_cpp_decl", "reg_local",
    "ptr_pun_deref", "hand_vptr_call", "ptr_to_int_cast", "const_cast",
    "pre_include_define", "char_literal_cast", "cpp_undef", "hand_libc_extern",
    "memset_this", "self_assign", "manual_dtor_call", "raw_hex_escape_str",
    "delete_void_ptr",
)


def baseline_json(rows: dict[str, Stats], style: Style | None = None) -> str:
    bl = {}
    for path, s in sorted(rows.items()):
        metrics = {k: getattr(s, k) for k, _ in METRICS + SITE_METRICS + VIEW_METRICS if getattr(s, k) > 0}
        for k in NEW_METRIC_SEED:
            metrics.setdefault(k, 0)
        if metrics:
            bl[path] = metrics
    if style is not None:
        for path, counts in style.counts.items():
            gated = {k: counts[k] for k, _ in STYLE_METRICS if k in counts}
            if gated:
                bl.setdefault(path, {}).update(gated)
        # The TREE row names every counter, so one that falls to 0 everywhere stays established.
        for k, _ in STYLE_METRICS:
            bl.setdefault(TREE, {}).setdefault(k, 0)
    return json.dumps(bl, sort_keys=True, indent=1)


def _render_clean_section(lines: list[str], clean) -> None:
    """Derived clean tier: accepted AND zero smells in the function body."""
    from tools.coop.clean_tier import CLEAN_METRICS, PLACES  # noqa: F401  (CLEAN_METRICS pinned == METRICS keys)

    _, cs = clean
    disp = dict(METRICS)
    lines.append("## Clean tier (accepted + smell-free body)")
    lines.append("")
    lines.append(
        "Derived faithfulness tier on top of acceptance (`tools/coop/clean_tier.py`): a "
        "function is **clean** when its `targets.json` status is FULL_MATCH/EQUIVALENT_MATCH "
        "*and* its source body has zero hits in every gated metric above. A TU is clean when "
        "every registered target in it is clean. `tools/coop/def_index.py` finds the body from "
        "the compiled symbol: in the unit's source file, in a header (inline members, templates) "
        "or in a macro of a header. Functions the compiler wrote have no body in the source and "
        "are never counted clean; nor are `unlocated` ones, whose definition was not found. "
        "nw4r is NintendoWare's code and shown apart. "
        "**Target: dirty -> 0.** Informational (not a registry status, not gated)."
    )
    lines.append("")
    parts = [("all", cs), *cs.areas.items()]
    lines.append("| tier | " + " | ".join(f"{name}: functions | bytes" for name, _ in parts) + " |")
    lines.append("|---|" + "---|---|" * len(parts))
    for label, key in (("accepted", "accepted"), ("**clean**", "clean"), ("accepted but dirty", "dirty"),
                       ("accepted, written by the compiler", "no_body"),
                       ("accepted, body unlocated", "unlocated")):
        lines.append(f"| {label} | " + " | ".join(
            f"{getattr(c, key)} | {getattr(c, key + '_bytes')}" for _, c in parts) + " |")
    lines.append("")
    lines.append(
        f"- Clean TUs (every target clean): **{cs.clean_tus}** / {cs.tus}; "
        f"{cs.clean_tus_own} when the functions the compiler wrote are left aside")
    if cs.libraries:
        lines.append("- Accepted functions of other libraries, not judged: " + ", ".join(
            f"`{name}` {n} ({size} bytes)" for name, (n, size) in cs.libraries.items()))
    lines.append("")
    lines.append("| where the accepted functions were found | " + " | ".join(cs.places) + " |")
    lines.append("|---|" + "---|" * len(cs.places))
    for key, text in PLACES.items():
        lines.append(f"| {text} | " + " | ".join(str(c.get(key, 0)) for c in cs.places.values()) + " |")
    lines.append("")
    if cs.dirty_by_metric:
        lines.append("Dirty accepted functions by smell family (a function can hit several):")
        lines.append("")
        lines.append("| metric | dirty functions |")
        lines.append("|---|---|")
        for k, v in sorted(cs.dirty_by_metric.items(), key=lambda kv: (-kv[1], kv[0])):
            lines.append(f"| {disp.get(k, k)} | {v} |")
        lines.append("")
    top = sorted(
        ((p, d) for p, d in cs.per_tu.items() if d["dirty"]),
        key=lambda kv: (-kv[1]["dirty_bytes"], kv[0]),
    )[:15]
    if top:
        lines.append("Top TUs by accepted-but-dirty bytes:")
        lines.append("")
        lines.append("| TU | dirty fns | dirty bytes | clean fns | clean bytes |")
        lines.append("|---|---|---|---|---|")
        for p, d in top:
            lines.append(f"| {p} | {d['dirty']} | {d['dirty_bytes']} | {d['clean']} | {d['clean_bytes']} |")
        lines.append("")


def _render_site_section(lines: list[str], rows: dict[str, Stats], tot: Stats) -> None:
    """Curated per-expression pointer-arithmetic section (informational)."""
    tot_sites = tot.ptr_sites
    tot_acc = tot.ptr_sites_accepted
    lines.append("## Actionable pointer arithmetic (curated, per-expression)")
    lines.append("")
    lines.append(
        "The `ptr-arith`/`deref-arith` rows above are **line-based proxies**: a line "
        "carrying a cast plus an offset bumps `ptr-arith`, and the same line's deref "
        "independently bumps `deref-arith`, so one expression can move two counters. "
        "This section counts individual expressions with "
        "`tools/coop/detect_pointer_arithmetic.py` and splits every TU by whether the "
        "enclosing function is already accepted (`targets.json`). Sites inside accepted "
        "functions are the **actionable backlog** (typed field/pointer rewrites are "
        "byte-identical and `hexdiff`-verifiable now); sites in unmatched functions are a "
        "**churn budget** — those bodies get rewritten while matching, so cleaning them "
        "early is wasted work plus `-ipa file` line-shift risk. **Target: `ptr-acc` -> 0; "
        "`ptr-sites` follows as TUs reach acceptance.** These counts are informational and "
        "not part of the strict regression gate: acceptance migration moves existing sites "
        "into the accepted set, so the accepted total is not monotonic."
    )
    lines.append("")
    lines.append(
        f"- expression sites: {tot_sites}  |  inside accepted functions: **{tot_acc}**  |  "
        f"unmatched: {tot_sites - tot_acc}"
    )
    lines.append("")
    cat_tot: dict[str, int] = {}
    cat_acc: dict[str, int] = {}
    for s in rows.values():
        for k, v in getattr(s, "ptr_sites_by_cat", {}).items():
            cat_tot[k] = cat_tot.get(k, 0) + v
        for k, v in getattr(s, "ptr_acc_by_cat", {}).items():
            cat_acc[k] = cat_acc.get(k, 0) + v
    if cat_tot:
        lines.append("| expression shape | sites | accepted |")
        lines.append("|---|---|---|")
        for k in sorted(cat_tot, key=lambda c: -cat_tot[c]):
            lines.append(f"| `{k}` | {cat_tot[k]} | {cat_acc.get(k, 0)} |")
        lines.append("")
    acc_rows = sorted(
        ((p, s.ptr_sites_accepted) for p, s in rows.items() if s.ptr_sites_accepted),
        key=lambda kv: (-kv[1], kv[0]),
    )
    if acc_rows:
        lines.append("Top TUs by raw offsets inside accepted functions:")
        lines.append("")
        lines.append("| TU | accepted sites |")
        lines.append("|---|---|")
        for p, n in acc_rows[:15]:
            lines.append(f"| {p} | {n} |")
    else:
        lines.append("No raw pointer arithmetic remains inside accepted functions.")
    lines.append("")


def _render_view_section(lines: list[str], rows: dict[str, Stats], tot: Stats) -> None:
    """TU-local view-struct debt audit section (informational)."""
    lines.append("## TU-local view structs (debt audit)")
    lines.append("")
    lines.append(
        "A `struct XView` declared in a `.cpp` that types a raw offset into an object is an "
        "**interim** idiom, not an end state: it duplicates layout knowledge outside the owning "
        "class. `tools/coop/view_audit.py` resolves what each view wraps and classifies it - "
        "**opaque** (`u8*`/`void*`/temp buffer/call result), **vendored** (header under `nw4r/`, "
        "`revolution/`, `RVL_SDK/`, `CriWare/` - cannot be edited), **debt** (wraps a project "
        "class whose header declares no member at that offset), **duplicate** (the class "
        "ALREADY declares a member there - the view contradicts the header), **unconfirmed** "
        "(owner header has no offset comments), **reverted** (an attempt log records that the "
        "view was tested and kept - a view that cannot become a member without declaring a false "
        "one). Migrate a debt view with a **line-neutral "
        "in-place padding replacement** (`u8 pad_74[4];` -> `CFileHandle* mFileHandle;`): same "
        "line count, same offset, so no includer `-ipa` re-baseline is needed. Counts are "
        "informational (heuristic classification)."
    )
    lines.append("")
    lines.append(
        f"- views: {tot.view_total}  |  debt+duplicate: **{tot.view_debt}**  |  "
        f"duplicate (hack): {tot.view_dup}"
    )
    lines.append("")
    debt_rows = sorted(
        ((p, s.view_debt, s.view_dup) for p, s in rows.items() if s.view_debt),
        key=lambda kv: (-kv[1], kv[0]),
    )
    if debt_rows:
        lines.append("Top TUs by view debt:")
        lines.append("")
        lines.append("| TU | debt+dup | duplicate |")
        lines.append("|---|---|---|")
        for p, d, h in debt_rows[:15]:
            lines.append(f"| {p} | {d} | {h} |")
    else:
        lines.append("No view debt detected in the scanned roots.")
    lines.append("")


_PLACE_LINES = re.compile(r"(`[^`]+`) \d+-\d+")


def _without_place_lines(text: str) -> str:
    """The report without the line numbers of the repeated blocks.

    They are right at each --write. An edit that only moves a block must not make the
    committed report stale: no count has changed.
    """
    return _PLACE_LINES.sub(r"\1", text)


def _render_style_section(lines: list[str], style: Style) -> None:
    """Readability counters: totals, ten worst files each, repeated blocks, per-file table."""
    shown = STYLE_METRICS + STYLE_INFO
    labels = {
        "dup_block": "lines in blocks of 12+ equal lines that the same file repeats",
        "dup_tree": "the same over all files together (one ceiling for the tree)",
        "bare_case": "bare numbers as `case` labels, in switches with three or more",
        "raw_mask": "hex literals of one or two bits used with `&` or `\\|`",
        "temp_name": "locals and parameters named `v0`, `t1`, `tmp`, `arg`, `param`",
        "offset_name": "members and variables named by an offset or address",
        "bool_as_int": "`is/has/can/should` functions that do not return `bool` (not gated)",
    }
    lines.append("## Readability counters")
    lines.append("")
    lines.append(
        "Counted by `tools/coop/style_scan.py` in `src/kyoshin`, `include/kyoshin` and "
        "`libs/monolib` (sources and headers). List the hits of one file with "
        "`python3 tools/coop/style_scan.py <counter> <path>`. Rules and exceptions: "
        "`docs/land_gate.md`."
    )
    lines.append("")
    lines.append("| counter | meaning | total | files |")
    lines.append("|---|---|---|---|")
    for k, disp in shown:
        hit = [c[k] for c in style.counts.values() if k in c]
        files = "-" if k == "dup_tree" else str(len(hit))
        lines.append(f"| {disp} | {labels[k]} | {sum(hit)} | {files} |")
    lines.append("")
    for k, disp in shown:
        worst = sorted(((p, c[k]) for p, c in style.counts.items() if k in c and p != TREE),
                       key=lambda kv: (-kv[1], kv[0]))[:10]
        if worst:
            lines.append(f"- **{disp}**: " + ", ".join(f"`{p}` {n}" for p, n in worst))
    lines.append("")
    lines.append("### Largest repeated blocks")
    lines.append("")
    lines.append(
        "Sorted by the lines a single copy would save. The size counts code lines (no blanks, "
        "comments, lone braces, preprocessor lines or tables); line numbers are those of the last "
        "`--write`. The complete list: `python3 tools/coop/style_scan.py dup_block`."
    )
    lines.append("")
    lines.append("| lines | copies | places |")
    lines.append("|---|---|---|")
    for g in work_list(style.repeats.groups, WORK_LIST_GROUPS):
        places = ", ".join(f"`{p}` {a}-{b}" for p, a, b in g.places)
        lines.append(f"| {g.lines} | {len(g.places)} | {places} |")
    lines.append("")
    per_file = tuple(m for m in shown if m[0] != "dup_tree")
    lines.append("### Readability counters per file")
    lines.append("")
    lines.append("| file | " + " | ".join(disp for _, disp in per_file) + " |")
    lines.append("|" + "---|" * (len(per_file) + 1))
    for path, counts in sorted(style.counts.items()):
        if counts and path != TREE:
            lines.append(f"| {path} | " + " | ".join(str(counts.get(k, 0)) for k, _ in per_file) + " |")
    lines.append("")


def compute_clean():
    from tools.coop.clean_tier import compute

    return compute(ROOTS)


def render_report(rows: dict[str, Stats], clean=None, style: Style | None = None) -> str:
    if style is None:
        style = scan_style()
    if clean is None:
        clean = compute_clean()
    tot = totals(rows)
    lines: list[str] = []
    lines.append("# Code Smell Report")
    lines.append("")
    lines.append("<!-- GENERATED by tools/coop/smell_report.py --write. Do not edit by hand. -->")
    lines.append("")
    lines.append(
        "Tracks the legacy hand-written TU smell families (extern \"C\" outside `lbl_*`, "
        "`self` free-function params, `void*`, raw pointer arithmetic, register-named "
        "params, inline asm, goto chains). New harness-produced code is already gated by "
        "`tools/pi_harness/lint.py`; this report makes the legacy backlog visible and "
        "prevents it from growing. **Goal: every number in this table trends to 0.** "
        "The curated pointer-arithmetic section below splits raw-offset sites by whether "
        "the enclosing function is already accepted, so the *actionable* backlog (raw "
        "offsets inside matched code) is explicit rather than buried in unmatched bodies."
    )
    lines.append(
        "The three `*shim`/`side-effect` rows are **fakematch-candidate** families: "
        "source shapes that reproduce retail *codegen* instead of retail *source* "
        "(`DECOMP_ASM_INSN` single-instruction asm blocks, `#pragma schedule` "
        "scheduling knobs, assignments inside casts in initializers). Each count is "
        "a candidate for the natural-rewrite hexdiff test, not a proven fakematch."
    )
    lines.append("")
    lines.append("## Summary")
    lines.append("")
    n_cpp = sum(1 for p in rows if p.endswith(".cpp"))
    n_hdr = len(rows) - n_cpp
    lines.append(
        f"- Files scanned: {n_cpp} C++ TUs across {', '.join('`' + r + '`' for r in ROOTS)}"
        + (f" + {n_hdr} headers across {', '.join('`' + r + '`' for r in HEADER_ROOTS)}" if n_hdr else "")
    )
    lines.append("")
    lines.append("| metric | count |")
    lines.append("|---|---|")
    total_row = {
        "extern_c_total": "extern \"C\" (total lines)",
        "extern_c_nonlbl_decl": "extern \"C\" declarations (non-lbl_*, imports)",
        "extern_c_nonlbl_def": "extern \"C\" definitions (forced names)",
        "extern_cpp_decl": "ad-hoc C++ `extern` declarations in `.cpp`",
        "self_params": "`self`/register-style params",
        "void_ptr": "`void*` (params + locals)",
        "ptr_arith": "raw pointer offset arithmetic",
        "deref_arith": "deref-through-cast arithmetic",
        "asm_code": "inline asm / `register`",
        "rn_params": "rN-named params",
        "reg_local": "rN/fN-named locals",
        "goto_count": "goto",
        "pseudo_member": "member functions written as free `Owner_name(Owner*)` functions",
        "reinterpret_cast": "`reinterpret_cast` (project C++: `src/`, `include/`, `libs/monolib/`)",
        "c_style_ptr_cast": "C-style class-pointer casts `(CFoo*)x` (project C++)",
        "c_style_prim_ptr_cast": "C-style primitive-pointer casts `(u32*)x` (project C++)",
        "ptr_pun_deref": "inline pointer-cast type-punning (`*(u32*)&x`)",
        "hand_vptr_call": "manual vtable / indirect fn-ptr call casts",
        "ptr_to_int_cast": "pointer-to-integer casts (`(u32)&fn`, `(u32)ptr`)",
        "const_cast": "`const_cast`",
        "pre_include_define": "pre-`#include` `#define` toggles in `.cpp` (ODR hazard)",
        "char_literal_cast": "`(char*)\"...\"` casts stripping const from string literals",
        "cpp_undef": "`#undef` macro shims inside `.cpp`",
        "hand_libc_extern": "hand-declared `extern \"C\"` libc prototypes",
        "memset_this": "`memset(this, ...)` raw object zeroing",
        "self_assign": "self-assignment no-ops (`x = x;`)",
        "manual_dtor_call": "manual destructor calls (`->~T()`)",
        "raw_hex_escape_str": "raw non-ASCII `\\x80`–`\\xFF` hex-escaped string literals",
        "delete_void_ptr": "`delete (void*)p` (C++ UB)",
        "asm_insn_shim": "DECOMP_ASM_INSN asm shims (fakematch candidate)",
        "schedule_pragma": "#pragma schedule once/twice (fakematch candidate)",
        "init_side_effect": "assignment inside cast / init-list (fakematch candidate)",
        "pragma": "#pragma",
    }
    for k, label in total_row.items():
        lines.append(f"| {label} | {getattr(tot, k)} |")
    lines.append("")
    top = sorted(rows.items(), key=lambda kv: -severity(kv[1]))[:10]
    lines.append("## Top offenders (by cleanable severity)")
    lines.append("")
    lines.append("| TU | severity |")
    lines.append("|---|---|")
    for path, s in top:
        lines.append(f"| {path} | {severity(s)} |")
    lines.append("")
    _render_clean_section(lines, clean)
    _render_site_section(lines, rows, tot)
    _render_view_section(lines, rows, tot)
    lines.append("## Per-TU metrics")
    lines.append("")
    lines.append("| TU | " + " | ".join(disp for _, disp in METRICS + SITE_METRICS) + " |")
    lines.append("|" + "---|" * (len(METRICS + SITE_METRICS) + 1))
    for path in sorted(rows):
        s = rows[path]
        vals = [str(getattr(s, k)) for k, _ in METRICS + SITE_METRICS]
        if all(v == "0" for v in vals):
            continue
        lines.append(f"| {path} | " + " | ".join(vals) + " |")
    lines.append("")
    _render_style_section(lines, style)
    lines.append("## Fakematch candidates")
    lines.append("")
    lines.append(
        "TUs with any of the three fakematch-candidate families above. Each row is "
        "a candidate, not a verdict — verify with the natural-rewrite hexdiff test "
        "(rewrite the trick in the natural form; if the natural form still matches, "
        "the current source is a fakematch)."
    )
    lines.append("")
    lines.append("| TU | asm-shim | schedule-pragma | init-side-effect |")
    lines.append("|---|---|---|---|")
    fm = [
        (path, s) for path, s in sorted(rows.items())
        if s.asm_insn_shim or s.schedule_pragma or s.init_side_effect
    ]
    if fm:
        for path, s in fm:
            lines.append(
                f"| {path} | {s.asm_insn_shim} | {s.schedule_pragma} | "
                f"{s.init_side_effect} |"
            )
    else:
        lines.append("| _(none)_ | 0 | 0 | 0 |")
    lines.append("")
    lines.append("## Notes")
    lines.append("")
    lines.append(
        "- **extern \"C\" is name-table-mandated, not retail-mandated.** The US retail "
        "`main.dol` is stripped — `grep -a` finds no occurrence of `wkRender`, "
        "`__ct__cf_CfCamFollow`, `func_8004B0B0` or `lbl_eu_*` (the only `CDeviceGX` bytes "
        "are a `.rodata` class-name string), so retail carries no names to reproduce. "
        "Every name comes from `config/<region>/symbols.txt`, the dtk-built table that "
        "`dtk dol split` also uses to name the synthetic target objects; `extern \"C\"` "
        "only forces MWCC to emit that literal string. `extc.py`'s \"retail-exact\" "
        "therefore means only \"this string is in our own table\" (circular), and PLAN.md "
        "§17.6 classes these spellings as **legacy cleanup debt to retire**, not a floor. "
        "Three buckets, cheapest first:"
    )
    lines.append(
        "  1. **data/array decls — free.** MWCC does not mangle namespace-scope "
        "variables, so `extern \"C\" u32 lbl_eu_x[];` and `extern u32 lbl_eu_x[];` emit "
        "the same symbol. A/B on `libs/monolib/src/math/FloatUtils.cpp`: 93 definition "
        "decls de-`extern \"C\"`ed **in place** (line-neutral — no `-ipa file` shift), "
        "`hexdiff --all` still 1/1 FULL_MATCH with a byte-identical reloc list and "
        "`run.py data diff` still MATCH (`.sdata2` 488 bytes identical)."
    )
    lines.append(
        "  2. **hand-spelled mangled names** (`__ct__…`, `name__Class…`) are the rename "
        "shields — move the declaration to the owning header and `#include` it (SKILL "
        "\"Declaration drift\" path), keeping the edit line-neutral."
    )
    lines.append(
        "  3. **placeholder / short-form names** (`func_*`, `lbl_eu_*`, `__ct__CBgTex`) "
        "need symbol recovery: normal C++ mangles them differently, so keep `extern \"C\"` "
        "until the real class/member is known, then `symbols rename-plan` + `rename-all` "
        "(the one case that changes the emitted symbol)."
    )
    lines.append(
        "- **`self` is legit when it is the ABI** (plugin callbacks: `VMThread* self`). "
        "It is a smell when a class already exists in a header and the function could be "
        "a member instead of an `extern \"C\" void* self` free function."
    )
    lines.append(
        "- `void*`→typed-pointer and pointer-arithmetic→struct-field refactors are "
        "**byte-identical** (types are erased at codegen) and the first cleanup to do; "
        "verify with `hexdiff` per function."
    )
    lines.append(
        "- Converting an extern \"C\" *function* into a real C++ member changes the "
        "emitted (mangled) symbol name, so it needs the `symbols rename-plan` + "
        "`symbols rename-all` + re-verification ceremony per TU — unlike the data/array "
        "case above, which is symbol-identical."
    )
    lines.append("")
    lines.append(BEGIN_BASELINE)
    lines.append(baseline_json(rows, style))
    lines.append(END_BASELINE)
    lines.append("")
    return "\n".join(lines)


def extract_baseline(text: str) -> dict:
    if BEGIN_BASELINE not in text or END_BASELINE not in text:
        return {}
    blob = text.split(BEGIN_BASELINE, 1)[1].split(END_BASELINE, 1)[0].strip()
    try:
        return json.loads(blob)
    except json.JSONDecodeError:
        return {}


def base_report_ref(args) -> str | None:
    for cand in (args.base,) if args.base else ("origin/main", "origin/master", "HEAD~1"):
        if not cand:
            continue
        try:
            out = subprocess.run(
                ["git", "show", f"{cand}:docs/CODE_SMELLS.md"],
                capture_output=True, text=True, cwd=ROOT,
            )
            if out.returncode == 0:
                return out.stdout
        except OSError:
            return None
    return None


def ratchet_snapshot(rows: dict[str, Stats], style: Style | None = None) -> dict[str, dict[str, int]]:
    """Per-file GATED metrics (zeros omitted; TUs with no smells map to {})."""
    snap = {
        path: {k: getattr(s, k) for k, _ in METRICS if getattr(s, k) > 0}
        for path, s in sorted(rows.items())
    }
    if style is not None:
        for path, counts in style.counts.items():
            snap.setdefault(path, {}).update({k: counts[k] for k, _ in STYLE_METRICS if k in counts})
    return snap


def ratchet_metrics() -> set[str]:
    """Metrics the ratchet file has ceilings for (its "metrics" list)."""
    if not RATCHET.exists():
        return set()
    return set(json.loads(RATCHET.read_text()).get("metrics", [k for k, _ in METRICS]))


def _only(snap: dict[str, dict[str, int]], keys: set[str]) -> dict[str, dict[str, int]]:
    return {path: {k: v for k, v in m.items() if k in keys} for path, m in snap.items()}


def load_ratchet(path: Path | None = None) -> dict[str, dict[str, int]] | None:
    path = path or RATCHET
    if not path.exists():
        return None
    return json.loads(path.read_text()).get("tus", {})


def save_ratchet(tus: dict[str, dict[str, int]], path: Path | None = None) -> None:
    path = path or RATCHET
    # Deliberate, reviewed ceiling raises are recorded (with a reason) under
    # "_ceiling_raises"; carry that audit log across regenerations.
    raises = []
    if path.exists():
        raises = json.loads(path.read_text()).get("_ceiling_raises", [])
    doc = {
        "_comment": "Per-TU smell ceilings (shrink-only). Generated by "
        "`tools/coop/smell_report.py --ratchet`; never raise a value by hand.",
        "metrics": [k for k, _ in GATED],
        "tus": {p: dict(sorted(m.items())) for p, m in sorted(tus.items())},
    }
    if raises:
        doc["_ceiling_raises"] = raises
    path.write_text(json.dumps(doc, indent=1, sort_keys=False) + "\n")


def ratchet_compare(base: dict[str, dict[str, int]], cur: dict[str, dict[str, int]]):
    """Return (regressions, new_tus, loosened) between a baseline and current snapshot.

    regressions: "path: metric before -> after" for any increase.
    new_tus:     TUs absent from the baseline that carry smells (must be registered).
    loosened:    count of (TU, metric) ceilings above the current count.
    """
    regressions: list[str] = []
    new_tus: list[str] = []
    loosened = 0
    disp = dict(GATED)
    for path, metrics in sorted(cur.items()):
        if path not in base:
            if metrics:
                new_tus.append(path)
            continue
        ceil = base[path]
        for k, v in sorted(metrics.items()):
            before = int(ceil.get(k, 0))
            if v > before:
                regressions.append(f"{path}: {disp.get(k, k)} {before} → {v}")
    for path, ceil in base.items():
        m = cur.get(path, {})
        loosened += sum(1 for k, v in ceil.items() if int(v) > m.get(k, 0))
    return regressions, new_tus, loosened


def cmd_ratchet(rows: dict[str, Stats], init: bool = False, style: Style | None = None) -> int:
    """Lower per-TU ceilings to current counts; never raise an existing one.

    New TUs are registered at their current counts (visible in the diff).
    Removed TUs are dropped. ``init`` creates the file from scratch. A metric the file does
    not list yet is seeded: today's counts become its ceilings.
    """
    cur = ratchet_snapshot(rows, scan_style() if style is None else style)
    base = load_ratchet()
    if base is None or init:
        save_ratchet(cur)
        print(f"wrote {RATCHET.relative_to(ROOT)} ({len(cur)} TUs)")
        return 0
    known = ratchet_metrics()
    seeded = [k for k, _ in GATED if k not in known]
    regressions, new_tus, _ = ratchet_compare(base, _only(cur, known))
    if regressions:
        print("ERROR: refusing to raise ceilings (fix the regressions first):\n  "
              + "\n  ".join(regressions[:20]), file=sys.stderr)
        return 1
    out: dict[str, dict[str, int]] = {}
    lowered = 0
    for path, metrics in cur.items():
        if path in base:
            lowered += sum(1 for k, v in base[path].items() if int(v) > metrics.get(k, 0))
        out[path] = metrics
    save_ratchet(out)
    if seeded:
        print("ratchet: seeded " + ", ".join(
            f"{k} ({sum(m.get(k, 0) for m in cur.values())})" for k in seeded))
    print(f"ratchet: lowered {lowered} ceiling(s), registered {len(new_tus)} new TU(s)"
          + (": " + ", ".join(new_tus) if new_tus else ""))
    return 0


def _check_ratchet(rows: dict[str, Stats], style: Style | None = None) -> list[str]:
    base = load_ratchet()
    if base is None:
        return [f"{RATCHET.relative_to(ROOT)} is missing — run "
                "`python3 tools/coop/smell_report.py --ratchet` and commit it"]
    known = ratchet_metrics()
    unseeded = [k for k, _ in GATED if k not in known]
    if unseeded:
        print(f"note: no ceilings yet for {', '.join(unseeded)} — run "
              "`python3 tools/coop/smell_report.py --ratchet` to seed them.")
    regressions, new_tus, loosened = ratchet_compare(
        base, _only(ratchet_snapshot(rows, scan_style() if style is None else style), known))
    problems: list[str] = []
    if regressions:
        problems.append(
            "per-TU smell ratchet regression (tools/coop/smell_baseline.json is shrink-only):\n  "
            + "\n  ".join(regressions[:20])
            + (f"\n  … and {len(regressions) - 20} more" if len(regressions) > 20 else "")
        )
    if new_tus:
        problems.append(
            "new TU(s) with smells not in the ratchet baseline — run "
            "`python3 tools/coop/smell_report.py --ratchet` to register them:\n  "
            + "\n  ".join(new_tus[:20])
        )
    if loosened:
        print(f"note: {loosened} ratchet ceiling(s) above current counts — run "
              "`python3 tools/coop/smell_report.py --ratchet` to lock in the cleanup.")
    return problems


def cmd_write(rows: dict[str, Stats]) -> int:
    REPORT.write_text(render_report(rows))
    print(f"wrote {REPORT.relative_to(ROOT)}")
    return 0


def cmd_check(args, rows: dict[str, Stats]) -> int:
    problems: list[str] = []
    style = scan_style()

    # 0. no backup/scratch junk under src/ (H1 hygiene)
    RE_JUNK_NAME = re.compile(
        r'(?:\.(?:bak|mybak|pi_bak|current|orig|tmp|new))$|(?:_pi_.*)?bak$'
    )
    junk = sorted(
        str(p.relative_to(ROOT))
        for p in (ROOT / "src").rglob("*")
        if p.is_file() and RE_JUNK_NAME.search(p.name)
    )
    if junk:
        problems.append(
            "backup/scratch files under src/ (delete them; scratch work belongs in .scratch/):\n  "
            + "\n  ".join(junk[:20])
            + (f"\n  … and {len(junk) - 20} more" if len(junk) > 20 else "")
        )

    # 1. freshness
    if REPORT.exists():
        committed = REPORT.read_text()
        current = render_report(rows, style=style)
        if _without_place_lines(committed) != _without_place_lines(current):
            problems.append(
                f"docs/CODE_SMELLS.md is stale — run "
                f"`python3 tools/coop/smell_report.py --write` and commit the update"
            )
    else:
        problems.append(
            f"docs/CODE_SMELLS.md is missing — run "
            f"`python3 tools/coop/smell_report.py --write` and commit it"
        )

    # 2. checked-in per-TU ratchet (shrink-only; works without git history)
    if not args.no_strict:
        problems.extend(_check_ratchet(rows, style))

    # 3. strict regression vs base-branch baseline
    if not args.no_strict:
        base_text = base_report_ref(args)
        if base_text:
            base = extract_baseline(base_text)
            if base:
                now = ratchet_snapshot(rows, style)
                regressions: list[str] = []
                # Metrics absent from the base baseline entirely (introduced
                # after that snapshot) are skipped this round: the regenerated
                # baseline captures current counts as the new floor. Once it
                # lands on the base branch they are established and enforced
                # normally (NEW_METRIC_SEED also seeds them at 0 so even
                # zero-count metrics become established on the first commit).
                established = {k for m in base.values() for k in m}
                for path, metrics in sorted(base.items()):
                    cur = now.get(path)
                    if cur is None:
                        continue  # TU removed
                    for k, disp in GATED:
                        if k not in established:
                            continue
                        before = int(metrics.get(k, 0))
                        after = cur.get(k, 0)
                        if after > before:
                            regressions.append(f"{path}: {disp} {before} → {after}")
                if regressions:
                    problems.append(
                        "smell regression vs base branch baseline "
                        "(cleanup or consciously re-baseline; new TUs are exempt):\n  "
                        + "\n  ".join(regressions[:20])
                        + (f"\n  … and {len(regressions) - 20} more" if len(regressions) > 20 else "")
                    )

    for p in problems:
        print(f"ERROR: {p}", file=sys.stderr)
    if problems:
        print("\n--check failed.", file=sys.stderr)
        return 1
    print("ok: docs/CODE_SMELLS.md is fresh and no per-TU smell regression vs base.")
    return 0


def cmd_completeness() -> int:
    import collections

    tpath = ROOT / "tools" / "coop" / "targets.json"
    data = json.loads(tpath.read_text())
    targets = data["targets"]
    per_unit: dict[str, list[str]] = collections.defaultdict(list)
    for t in targets:
        per_unit[t["unit"]].append(t["status"])
    rows = []
    for unit, statuses in sorted(per_unit.items()):
        n = len(statuses)
        acc = sum(1 for s in statuses if s in ("FULL_MATCH", "EQUIVALENT_MATCH"))
        if acc == n:
            state = "COMPLETE"
        elif acc > 0:
            state = f"PARTIAL ({acc}/{n})"
        else:
            state = "NO SOURCE" if not (ROOT / "src" / (unit + ".cpp")).exists() else "NOT_STARTED"
        rows.append((unit, n, acc, state))
    print(f"# TU status (live, from tools/coop/targets.json) — {len(rows)} units\n")
    print("| TU | targets | accepted | status |")
    print("|---|---|---|---|")
    for unit, n, acc, state in rows:
        print(f"| {unit} | {n} | {acc} | {state} |")
    print("\nComplete TUs: " + str(sum(1 for r in rows if r[3] == "COMPLETE")))
    return 0


# ---------------------------------------------------------------------------
# RVL_SDK informational report (--rvl)
# ---------------------------------------------------------------------------


def rvl_files() -> list[Path]:
    files = sorted({*RVL_ROOT.rglob("*.c"), *RVL_ROOT.rglob("*.cpp")})
    return [f for f in files if not f.name.endswith(".ctx.c")]


def scan_all_rvl() -> dict[str, Stats]:
    """Hand-written RVL_SDK TUs; asm bodies stripped from C-level metrics."""
    rows: dict[str, Stats] = {}
    for f in rvl_files():
        rel = f.relative_to(ROOT)
        rows[str(rel)] = scan_file(f, skip_asm_bodies=True)
    return rows


def scan_rvl_context(path: Path) -> dict[str, int]:
    """Per-file void* context buckets + asm kernel stats.

    Buckets (per void*-bearing line, first match wins):
      self_arith  - ``void* self`` dereferenced via cast+offset: actionable
                    (should be a typed struct pointer / field access).
      api         - void* on an extern "C" / plain ``extern`` declaration line:
                    the C-linkage import surface, API-mandated.
      cb          - ``((void(*)(...))...)`` callback/function-pointer casts:
                    interop (BT stack, OS callbacks) — mostly legit.
      other       - void* params/locals in definitions: context-dependent
                    (allocator buffers and OS/FS/IPC/DVD buffer APIs are
                    legit; see Notes).
    """
    c = {"api": 0, "cb": 0, "self_arith": 0, "other": 0, "asm_fns": 0, "asm_lines": 0}
    lines = path.read_text(errors="replace").splitlines()
    in_extern_c = False
    in_asm = False
    amode = "brace"
    depth = 0
    adepth = 0
    for raw in lines:
        line = raw.split("//", 1)[0]
        stripped = line.strip()
        if not in_asm and RE_ASM_ENTRY.search(line):
            in_asm = True
            c["asm_fns"] += 1
            amode = "paren" if RE_ASM_PAREN.search(line) else "brace"
            adepth = (line.count("(") - line.count(")")) if amode == "paren" else (
                line.count("{") - line.count("}")
            )
            continue
        if in_asm:
            if amode == "brace":
                adepth += line.count("{") - line.count("}")
                c["asm_lines"] += 1
                if stripped == "}" or adepth < 0:
                    in_asm = False
            else:
                adepth += line.count("(") - line.count(")")
                c["asm_lines"] += 1
                if adepth <= 0:
                    in_asm = False
            continue
        if RE_EXTERN_C_BLOCK.search(line):
            in_extern_c = True
            depth = 0
            continue
        if in_extern_c:
            depth += line.count("{") - line.count("}")
            if stripped == "}" or depth < 0:
                in_extern_c = False
                continue
        if not (RE_VOID_PTR.search(line) or RE_VOID_PTR_CAST.search(line)):
            continue
        if RVL_SELF_OFFSET.search(line):
            c["self_arith"] += 1
        elif in_extern_c or RE_EXTERN_C.search(line) or line.lstrip().startswith("extern"):
            c["api"] += 1
        elif RVL_CB_CAST.search(line):
            c["cb"] += 1
        else:
            c["other"] += 1
    return c


def rvl_module(rel: Path) -> str:
    parts = rel.parts
    try:
        i = parts.index("revolution")
    except ValueError:
        return "(root)"
    return parts[i + 1] if i + 1 < len(parts) else "(root)"


RVL_SEVERITY_WEIGHTS = {
    k: w for k, w in SEVERITY_WEIGHTS.items()
    if k not in ("asm_code", "asm_insn_shim")  # RVL asm kernels/shims are §17.6-sanctioned
}


def rvl_severity(s: Stats) -> int:
    return sum(getattr(s, k) * w for k, w in RVL_SEVERITY_WEIGHTS.items())


def render_report_rvl(rows: dict[str, Stats], ctx: dict[str, dict[str, int]]) -> str:
    tot = totals(rows)
    tot_asm_fns = sum(c["asm_fns"] for c in ctx.values())
    tot_asm_lines = sum(c["asm_lines"] for c in ctx.values())
    by_mod: dict[str, dict[str, int]] = {}
    for rel, c in ctx.items():
        mod = rvl_module(Path(rel))
        m = by_mod.setdefault(mod, {"tus": 0, "void_lines": 0, "api": 0, "cb": 0, "self_arith": 0, "other": 0})
        m["tus"] += 1
        m["void_lines"] += c["api"] + c["cb"] + c["self_arith"] + c["other"]
        for k in ("api", "cb", "self_arith", "other"):
            m[k] += c[k]

    lines: list[str] = []
    lines.append("# RVL_SDK Code Smell Report")
    lines.append("")
    lines.append("<!-- GENERATED by tools/coop/smell_report.py --rvl --write. Do not edit by hand. -->")
    lines.append("")
    lines.append(
        "Tracks the same legacy TU smell families as `docs/CODE_SMELLS.md` for the hand-written "
        "RVL_SDK C TUs in `libs/RVL_SDK/src` (revolution modules). It is **informational, not "
        "CI-gated**: SDK code is retail/match-pinned, so most findings are context-dependent "
        "rather than cleanable."
    )
    lines.append("")
    lines.append(
        f"**Scope:** {len(rows)} hand-written .c/.cpp TUs. Excluded: "
        f"{sum(1 for _ in RVL_ROOT.rglob('*.ctx.c'))} preprocessed "
        "`.ctx.c` context dumps (all headers inlined — not source) and the retail public headers "
        "in `libs/RVL_SDK/include`. **Asm-function bodies are stripped** from the C-level metrics "
        "(their `lis r3, …` mnemonic lines would otherwise flood rN/self counts); they are folded "
        "into the `asm` metric and reported as kernels below."
    )
    lines.append("")
    lines.append("## Summary")
    lines.append("")
    lines.append(f"- Files scanned: {len(rows)}")
    lines.append(f"- Inline-asm kernels: {tot_asm_fns} functions / {tot_asm_lines} lines "
                f"(PLAN.md §17.6 sanctioned Gekko paired-single/hardware code)")
    lines.append("")
    lines.append("| metric | count |")
    lines.append("|---|---|")
    total_row = {
        "extern_c_total": "extern \"C\" (total lines)",
        "extern_c_nonlbl_decl": "extern \"C\" declarations (non-lbl_*)",
        "extern_c_nonlbl_def": "extern \"C\" definitions (forced names)",
        "self_params": "`self`/register-style params",
        "void_ptr": "`void*` (params + locals)",
        "void_ptr_cast": "`(void*)` casts",
        "ptr_arith": "raw pointer offset arithmetic",
        "deref_arith": "deref-through-cast arithmetic",
        "asm_code": "inline asm / `register` (incl. asm kernels)",
        "rn_params": "rN-named params",
        "goto_count": "goto",
        "asm_insn_shim": "DECOMP_ASM_INSN asm shims (fakematch candidate)",
        "schedule_pragma": "#pragma schedule once/twice",
        "init_side_effect": "assignment inside cast / init-list",
        "pragma": "#pragma",
    }
    for k, label in total_row.items():
        lines.append(f"| {label} | {getattr(tot, k)} |")
    lines.append("")

    lines.append("## void* context")
    lines.append("")
    lines.append(
        "Raw `void*` counts overstate the smell: the SDK surface legitimately uses `void*` for "
        "allocator buffers (mem, OSAlloc), OS/FS/DVD/IPC transfer buffers, hardware addresses, "
        "and Bluetooth/OS callback contexts. The actionable subset is the `void* self` pattern "
        "below. `api` = void* on extern/`extern \"C\"` declaration lines (import surface), `cb` = "
        "`((void(*)(…))…)` function-pointer casts (interop), `other` = params/locals in "
        "definitions (context-dependent)."
    )
    lines.append("")
    lines.append("| module | TUs | void* lines | api | cb | self-offset (actionable) | other |")
    lines.append("|---|---|---|---|---|---|---|")
    for mod in sorted(by_mod, key=lambda m: -by_mod[m]["void_lines"]):
        m = by_mod[mod]
        lines.append(
            f"| {mod} | {m['tus']} | {m['void_lines']} | {m['api']} | {m['cb']} | "
            f"{m['self_arith']} | {m['other']} |"
        )
    lines.append("")
    actionable = sorted(
        (rel for rel, c in ctx.items() if c["self_arith"] > 0),
        key=lambda r: -ctx[r]["self_arith"],
    )
    if actionable:
        lines.append("Files with the actionable `void* self` offset-deref pattern:")
        lines.append("")
        for rel in actionable:
            lines.append(f"- `{rel}` ({ctx[rel]['self_arith']})")
    else:
        lines.append("No files carry the `void* self` offset-deref pattern.")
    lines.append("")

    top = sorted(rows.items(), key=lambda kv: -rvl_severity(kv[1]))[:10]
    lines.append("## Top offenders (by cleanable severity, asm kernels excluded)")
    lines.append("")
    lines.append("| TU | severity |")
    lines.append("|---|---|")
    for path, s in top:
        lines.append(f"| {path} | {rvl_severity(s)} |")
    lines.append("")

    lines.append("## Per-TU metrics")
    lines.append("")
    lines.append("| TU | " + " | ".join(disp for _, disp in METRICS) + " |")
    lines.append("|" + "---|" * (len(METRICS) + 1))
    for path in sorted(rows):
        s = rows[path]
        vals = [str(getattr(s, k)) for k, _ in METRICS]
        if all(v == "0" for v in vals):
            continue
        lines.append(f"| {path} | " + " | ".join(vals) + " |")
    lines.append("")
    lines.append("## Notes")
    lines.append("")
    lines.append(
        "- **Much of the `void*` is valid and must stay.** Allocator APIs (mem, OSAlloc), "
        "OS/FS/DVD/IPC buffer transfers, hardware register/address params, and Bluetooth stack "
        "callback contexts are `void*` in the retail API; typing them would break the "
        "reloc/matching contract. The cleanable subset is `void* self` free functions that "
        "walk an existing struct (see the actionable list above) — the same byte-identical "
        "type-erasure cleanup as game code, verified with `hexdiff` per function."
    )
    lines.append(
        "- **Asm kernels are sanctioned** (PLAN.md §17.6 — Gekko paired-single / hardware-"
        "register code): OSMemory config, OSContext FPU/stack switching, OSCache, OSAlarm, "
        "OSTime, OSInterrupt, OSSync, OS, mtx/vec paired-single, PPCArch, ai callback stack, "
        "ipcclt `asm {}` opword blocks, db `__asm__` exception stub. Not fixable; `register` "
        "params on asm decls are register bindings, not C smells."
    )
    lines.append(
        "- **rN-named params** outside asm bodies: the 7 remaining are `register` bindings on "
        "sanctioned asm decls (mtx/vec paired-single, GXLight PS kernel). The former crypto/boot "
        "register-mirror names (`cx/CXSecureUncompression.c` `CXiLHVerifyTable`, `os/OSReboot.c` "
        "`__OSReboot`) were renamed to semantic identifiers in the 2026 sweep — identifier names do "
        "not affect MWCC allocation, so the renames are byte-identical; the retail register mapping "
        "is kept in a header comment for audit."
    )
    lines.append(
        "- **extern \"C\" forced names** are reloc/retail-mandated (the retail objects reference "
        "the exact exported names) and would require the symbols rename ceremony to change."
    )
    lines.append(
        "- Metrics count lines, not unique occurrences; `//` comments and `/* */` comment "
        "bodies are not counted."
    )
    lines.append("")
    lines.append(BEGIN_BASELINE)
    lines.append(baseline_json(rows))
    lines.append(END_BASELINE)
    lines.append("")
    return "\n".join(lines)


def cmd_write_rvl() -> int:
    rows = scan_all_rvl()
    ctx = {rel: scan_rvl_context(f) for rel, f in ((str(f.relative_to(ROOT)), f) for f in rvl_files())}
    RVL_REPORT.write_text(render_report_rvl(rows, ctx))
    print(f"wrote {RVL_REPORT.relative_to(ROOT)}")
    return 0


def cmd_check_rvl(args) -> int:
    """Freshness-only gate (no regression enforcement) for the RVL report."""
    rows = scan_all_rvl()
    ctx = {rel: scan_rvl_context(f) for rel, f in ((str(f.relative_to(ROOT)), f) for f in rvl_files())}
    current = render_report_rvl(rows, ctx)
    if RVL_REPORT.exists():
        if RVL_REPORT.read_text() != current:
            print(
                f"ERROR: {RVL_REPORT.relative_to(ROOT)} is stale — run "
                f"`python3 tools/coop/smell_report.py --rvl --write` and commit the update",
                file=sys.stderr,
            )
            return 1
    else:
        print(
            f"ERROR: {RVL_REPORT.relative_to(ROOT)} is missing — run "
            f"`python3 tools/coop/smell_report.py --rvl --write` and commit it",
            file=sys.stderr,
        )
        return 1
    print(f"ok: {RVL_REPORT.relative_to(ROOT)} is fresh.")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--write", action="store_true", help="regenerate docs/CODE_SMELLS.md")
    ap.add_argument("--check", action="store_true", help="CI gate (freshness + regression)")
    ap.add_argument("--no-strict", action="store_true", help="with --check: freshness only")
    ap.add_argument("--rvl", action="store_true", help="scan libs/RVL_SDK instead (informational)")
    ap.add_argument("--base", default=None, help="base ref for the regression comparison")
    ap.add_argument("--ratchet", action="store_true",
                    help="lower tools/coop/smell_baseline.json ceilings to current counts (never raises)")
    ap.add_argument("--init-ratchet", action="store_true", help="(re)create the ratchet baseline from scratch")
    ap.add_argument("--completeness", action="store_true", help="print TU status table (stdout)")
    args = ap.parse_args()

    if args.completeness:
        return cmd_completeness()
    if args.write and args.check:
        ap.error("--write and --check are mutually exclusive")
    if args.rvl:
        if args.write:
            return cmd_write_rvl()
        if args.check:
            return cmd_check_rvl(args)
        ap.error("--rvl needs one of --write, --check")

    rows = scan_all()
    if args.ratchet or args.init_ratchet:
        return cmd_ratchet(rows, init=args.init_ratchet)
    if args.write:
        return cmd_write(rows)
    if args.check:
        return cmd_check(args, rows)
    ap.error("need one of --write, --check, --completeness")


if __name__ == "__main__":
    sys.exit(main())

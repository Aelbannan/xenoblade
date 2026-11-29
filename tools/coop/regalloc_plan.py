#!/usr/bin/env python3
"""Convert regalloc_explain.py output (explain.json) into a wave plan JSON.

The emitted plan JSON follows the schema consumed by
``python -m tools.coop.land wave select --pool plan --plan <json>`` (mirroring
``docs/evidence/residuals/identical_plan.json``) while carrying register-allocation
specific pack rules, concrete proposed edits, replay evidence, required vreg
inversions / blocking edges, and mechanical flags.

Usage:
    .venv/bin/python3 tools/coop/regalloc_plan.py \
        --input docs/evidence/regalloc/explain.json \
        --output docs/evidence/regalloc/regalloc_plan.json
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path
from typing import Any, Mapping, Sequence

REPO_ROOT = Path(__file__).resolve().parents[2]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from tools.coop.land import pack  # noqa: E402
from tools.coop.lib.source_regions import matching_brace, signature_open_brace  # noqa: E402

DEFAULT_INPUT = REPO_ROOT / "docs" / "evidence" / "regalloc" / "explain.json"
DEFAULT_OUTPUT = REPO_ROOT / "docs" / "evidence" / "regalloc" / "regalloc_plan.json"

PLAN_KIND = "regalloc"
PLAN_TITLE = "Plan diagnosis (register-allocation residual)"
PLAN_RULE = (
    "Honest source only (PLAN.md §17): no `register` keyword, no `asm`, "
    "no fake temporaries whose only purpose is steering registers, no `#pragma`. "
    "Acceptance: ✓ via hexdiff (and no existing ✓ in the unit may regress)."
)

MECHANICAL_ROOT_CAUSES = frozenset({
    "r1_commutative_only",
    "volatile_named_locals_order",
    "fpr_volatile_eval_order",
    "volatile_eval_order_temp_vs_temp",
    "saved_named_locals_birth_order",
    "fpr_saved_birth_order",
})

DEFAULT_SKIP_CAUSES = (
    "capture_failed",
    "ambiguous_web_mapping",
    "search_limit_exceeded",
)

ROOT_CAUSE_TITLES: dict[str, str] = {
    # (a) Order-reachable patterns
    "saved_band_rotation_with_temp_obj": "Multi-web saved-GPR band rotation involving compiler @-temp object",
    "volatile_compiler_temp_obj_order": "Volatile GPR compiler @-temp object birth/evaluation order",
    "volatile_r0_base_vs_nonbase": "Volatile GPR r0 base-register exclusion + birth order",
    "high_degree_simplify_survivor": "High-degree web (deg >= K) survives simplify pass 1 ahead of birth order",
    "volatile_named_locals_order": "Two volatile GPR named locals inverted (first-def / init order)",
    "fpr_volatile_eval_order": "Volatile FPR subexpression/local evaluation order",
    "volatile_eval_order_temp_vs_temp": "Volatile GPR temporary subexpression evaluation order",
    "saved_inline_or_new_temp_obj_vs_local": "Saved-GPR inline/ctor/`new` @-temp object vs named local birth order",
    "volatile_local_vs_temp_order": "Volatile GPR named local/param inverted against expression temporary",
    "saved_loop_var_vs_hoisted_const_or_temp": "Saved-GPR loop induction variable vs hoisted constant/temp",
    "saved_band_rotation": "Multi-web saved-GPR band rotation across 3+ locals",
    "saved_call_result_vs_local_or_temp": "Saved-GPR call result vs local/temp initialization order",
    "saved_named_locals_birth_order": "Two callee-saved GPR named locals inverted (declaration/init order)",
    "saved_param_copy_vs_local_or_temp": "Saved-GPR parameter copy vs local/temp birth order",
    "fpr_saved_birth_order": "Callee-saved FPR local or hoisted float constant birth order",
    "saved_temp_vs_local_or_temp": "Saved-GPR IR temporary inverted against local or temporary",
    "other_order_reachable": "Order-reachable register coloring without single pairwise reversal",
    # (b) Unreachable-by-order blocking edge kinds
    "missing_volatile_blocker_edge": "Graph lacks interference edge blocking lower volatile register(s)",
    "direct_virtual_edge_conflict": "Two interfering virtual webs both require the same retail register",
    "direct_physical_edge_conflict": "Virtual web directly interferes with its retail physical register",
    "fixed_graph_order_exhausted": "Exhaustive order search proved 0 permutations reach retail on fixed graph",
    "precolored_or_coalesced_reg_diff": "Diff lies on precolored ABI or coalesced register absent from simplify_order",
    "pool_mismatch_call_liveness": "Virtual web targets a volatile register while crossing a call",
    "unreachable_by_order": "Unreachable by coloring order on the current interference graph",
    # (c) Other / non-coloring
    "r1_commutative_only": "Zero register-color diffs; only commutative instruction operand order (R1)",
    "ambiguous_web_mapping": "Register diffs could not be unambiguously mapped to captured webs",
    "search_limit_exceeded": "Inverse-coloring search hit node/time limit on large function",
    "capture_failed": "Docker Wii/1.1 compiler capture failed",
}

_BRACKET_SYM_RE = re.compile(r"\[([A-Za-z_][A-Za-z0-9_]*)\]")
_OFFSET_MEM_RE = re.compile(r"\b(\d+)\(r\d+\)")
_BLOCK_COMMENT_RE = re.compile(r"/\*.*?\*/", re.S)


def _strip_comments_keep_lines(src: str) -> str:
    """Replace comments with spaces while preserving line count and byte offsets."""
    def _blank(m: re.Match[str]) -> str:
        return "".join("\n" if ch == "\n" else " " for ch in m.group(0))

    no_block = _BLOCK_COMMENT_RE.sub(_blank, src)
    return re.sub(r"//[^\n]*", lambda m: " " * len(m.group(0)), no_block)


def _candidate_fn_names(symbol: str) -> list[str]:
    """Return plausible C/C++ function name patterns for a mangled or C symbol."""
    names: list[str] = []
    if symbol:
        names.append(symbol)
    dem = pack._demangled_base(symbol)
    if dem and dem not in names:
        names.append(dem)
    # Handle template symbols like CalcLineRectImpl<w>__... or CalcLineRectImpl__...
    if "__" in symbol and not symbol.startswith("__"):
        stem = symbol.split("__", 1)[0]
        if stem and stem not in names:
            names.append(stem)
        stem_no_tpl = re.sub(r"<[^>]*>", "", stem)
        if stem_no_tpl and stem_no_tpl not in names:
            names.append(stem_no_tpl)
    # If demangled has Class::Method, also try Method as fallback
    if dem and "::" in dem:
        tail = dem.rsplit("::", 1)[1]
        if tail and tail not in names:
            names.append(tail)
    return names


def find_function_span(src: str, symbol: str) -> tuple[int, int, int, int] | None:
    """Locate ``(start_off, end_off, start_line, end_line)`` (1-based lines) for *symbol*.

    Unlike ``pack._find_def``, this strips comments before matching so mentions of
    the symbol inside ``//`` or ``/* */`` comments above a ``struct`` or another
    function cannot cause false matches.
    """
    if not src or not symbol:
        return None
    cleaned = _strip_comments_keep_lines(src)
    for base in _candidate_fn_names(symbol):
        lead = r"(?<![\w~])" if not base.startswith("~") else ""
        pat = re.compile(rf"(?m)^[^\n;{{}}]*{lead}{re.escape(base)}\s*\(")
        for m in pat.finditer(cleaned):
            line_prefix = cleaned[cleaned.rfind("\n", 0, m.start()) + 1 : m.start()]
            # Skip obvious non-definitions (control-flow, struct/class, return, #define)
            if re.match(r"^\s*(?:#|if|for|while|switch|return|struct|class|enum|typedef)\b", line_prefix):
                continue
            paren = m.end() - 1
            brace = signature_open_brace(cleaned, paren)
            if brace is None:
                continue
            try:
                end = matching_brace(cleaned, brace)
            except Exception:  # noqa: BLE001
                continue
            start = src.rfind("\n", 0, m.start()) + 1
            start_line = src.count("\n", 0, start) + 1
            end_line = src.count("\n", 0, end) + 1
            return start, end + 1, start_line, end_line
    return None


def find_object_line(
    fn_text: str,
    fn_start_line: int,
    vreg_info: Mapping[str, Any] | None,
) -> int | None:
    """Best-effort 1-based source line number inside *fn_text* for a captured vreg."""
    if not fn_text or not vreg_info:
        return None
    cleaned = _strip_comments_keep_lines(fn_text)
    lines = cleaned.splitlines()
    obj_name = vreg_info.get("object_name")

    # 1. Named C/C++ local variable (not compiler-generated @NNNN)
    if isinstance(obj_name, str) and obj_name and not obj_name.startswith("@"):
        # Prefer first definition/initialization (decl or assignment)
        def_pat = re.compile(
            rf"(?<![\w.>])\b{re.escape(obj_name)}\b\s*(?:=[^=]|\+\+|--|\+=|-=|\*=|/=|&=|\|=|\^=|;|,|\))"
        )
        for idx, line in enumerate(lines):
            if idx == 0:
                continue  # skip signature line unless no body match
            if def_pat.search(line):
                return fn_start_line + idx
        any_pat = re.compile(rf"(?<![\w.>])\b{re.escape(obj_name)}\b")
        for idx, line in enumerate(lines):
            if any_pat.search(line):
                return fn_start_line + idx

    # 2. Bracketed global/symbol name in def_asms or use_asms (e.g. [deg2rad__2ml])
    disasm = vreg_info.get("disasm") or {}
    for asm_list_key in ("def_asms", "use_asms"):
        for asm in disasm.get(asm_list_key) or ():
            for sym_m in _BRACKET_SYM_RE.finditer(str(asm)):
                raw_sym = sym_m.group(1)
                if raw_sym.startswith("lbl_") or raw_sym == "stringBase0":
                    cand_tokens = [raw_sym]
                else:
                    stem = raw_sym.split("__", 1)[0]
                    cand_tokens = [raw_sym, stem] if stem and stem != raw_sym else [raw_sym]
                for tok in cand_tokens:
                    if len(tok) < 3:
                        continue
                    pat = re.compile(rf"\b{re.escape(tok)}\b")
                    for idx, line in enumerate(lines):
                        if pat.search(line):
                            return fn_start_line + idx

    # 3. Struct offset hint from def_asms (e.g. 24(r30) -> 0x18 / field_18 / field18 / field_0x18)
    for asm in disasm.get("def_asms") or ():
        off_m = _OFFSET_MEM_RE.search(str(asm))
        if off_m:
            off = int(off_m.group(1))
            if off >= 4:
                hex_lo = f"{off:x}"
                hex_hi = f"{off:X}"
                off_pat = re.compile(
                    rf"(?:0x0*{hex_lo}\b|field_?(?:0x)?0*{hex_lo}\b|unk_?(?:0x)?0*{hex_lo}\b|"
                    rf"\+\s*(?:0x0*{hex_lo}|{off})\b)",
                    re.I,
                )
                for idx, line in enumerate(lines):
                    if off_pat.search(line):
                        return fn_start_line + idx
                _ = hex_hi
    return None


def _fmt_reg(reg_class: str, reg: int | None) -> str:
    if reg is None:
        return "?"
    return f"{'f' if reg_class == 'fpr' else 'r'}{reg}"


def _vreg_display_name(info: Mapping[str, Any]) -> str:
    obj = info.get("object_name")
    if obj:
        return f"`{obj}`"
    dis = info.get("disasm") or {}
    def_asms = dis.get("def_asms") or []
    role = info.get("role") or "temp"
    if def_asms:
        return f"{role} (`{def_asms[0]}`)"
    return f"{role} (v{info.get('vreg')})"


def _vreg_short_tag(info: Mapping[str, Any], reg_class: str, line: int | None = None) -> str:
    name = _vreg_display_name(info)
    vreg = info.get("vreg")
    our = _fmt_reg(reg_class, info.get("our_color"))
    tgt = _fmt_reg(reg_class, info.get("target_color"))
    reg_s = f"{our}->{tgt}" if info.get("target_color") is not None and info.get("target_color") != info.get("our_color") else our
    loc = f", line {line}" if line is not None else ""
    return f"{name} [v{vreg}, {reg_s}{loc}]"


def _select_primary_class_data(rec: Mapping[str, Any]) -> tuple[str, Mapping[str, Any]]:
    per_class = rec.get("per_class") or {}
    primary = rec.get("primary_reg_class")
    top_class = rec.get("top_class")
    # For (b), prefer the reg_class that is actually unreachable.
    if top_class == "b":
        if primary and (per_class.get(primary) or {}).get("status") == "unreachable":
            return primary, per_class[primary]
        for cls, data in per_class.items():
            if (data or {}).get("status") == "unreachable":
                return cls, data
    if primary and primary in per_class:
        return primary, per_class[primary]
    for cls, data in per_class.items():
        return cls, data or {}
    return primary or "gpr", {}


def determine_root_cause(rec: Mapping[str, Any]) -> str:
    """Derive plan root_cause: pattern for (a), blocking edge kind for (b), sub_class for (c)."""
    top_class = rec.get("top_class")
    if top_class == "a":
        pat = rec.get("pattern")
        if pat:
            return str(pat)
        _, pc = _select_primary_class_data(rec)
        return str(pc.get("pattern") or "other_order_reachable")
    if top_class == "b":
        _, pc = _select_primary_class_data(rec)
        brs = pc.get("blocking_reasons") or []
        if brs and isinstance(brs[0], Mapping) and brs[0].get("kind"):
            return str(brs[0]["kind"])
        return "unreachable_by_order"
    return str(rec.get("sub_class") or rec.get("class") or "other")


def determine_confidence(rec: Mapping[str, Any], root_cause: str) -> str:
    top_class = rec.get("top_class")
    replay_exact = bool(rec.get("replay_exact"))
    if root_cause == "r1_commutative_only":
        return "high" if replay_exact else "medium"
    if top_class == "a":
        _, pc = _select_primary_class_data(rec)
        invs = pc.get("inversions")
        unmapped = int(pc.get("unmapped_diffs_count") or 0)
        ambig = int(pc.get("ambiguous_diffs_count") or 0)
        if replay_exact and (invs is not None and invs <= 2) and unmapped == 0 and ambig == 0:
            return "high"
        return "medium"
    if top_class == "b":
        if replay_exact and root_cause in (
            "direct_virtual_edge_conflict",
            "direct_physical_edge_conflict",
            "missing_volatile_blocker_edge",
            "fixed_graph_order_exhausted",
        ):
            return "high"
        return "medium"
    return "low"


def _build_class_a_action(
    rec: Mapping[str, Any],
    root_cause: str,
    reg_class: str,
    pc: Mapping[str, Any],
    fn_span: tuple[int, int, int, int] | None,
    obj_lines: Mapping[int, int],
) -> tuple[str, list[dict[str, Any]]]:
    revs = pc.get("required_reversals") or []
    essential = [r for r in revs if r.get("essential", True)] or list(revs)
    fn_loc = f" (lines {fn_span[2]}-{fn_span[3]})" if fn_span else ""

    structured_invs: list[dict[str, Any]] = []
    for rv in essential:
        a = rv["before"]
        b = rv["after"]
        structured_invs.append({
            "before_vreg": a.get("vreg"),
            "before_object": a.get("object_name"),
            "before_role": a.get("role"),
            "before_our_reg": _fmt_reg(reg_class, a.get("our_color")),
            "before_target_reg": _fmt_reg(reg_class, a.get("target_color")),
            "before_line": obj_lines.get(a.get("vreg")),
            "before_def_asms": ((a.get("disasm") or {}).get("def_asms") or [])[:2],
            "after_vreg": b.get("vreg"),
            "after_object": b.get("object_name"),
            "after_role": b.get("role"),
            "after_our_reg": _fmt_reg(reg_class, b.get("our_color")),
            "after_target_reg": _fmt_reg(reg_class, b.get("target_color")),
            "after_line": obj_lines.get(b.get("vreg")),
            "after_def_asms": ((b.get("disasm") or {}).get("def_asms") or [])[:2],
            "essential": bool(rv.get("essential", True)),
        })

    if not essential:
        fallback = rec.get("suggested_change") or "Reorder local/subexpression evaluation to adjust vreg birth order."
        return f"In `{rec['symbol']}`{fn_loc}: {fallback}", structured_invs

    p0 = essential[0]
    a, b = p0["before"], p0["after"]
    a_line = obj_lines.get(a.get("vreg"))
    b_line = obj_lines.get(b.get("vreg"))
    a_tag = _vreg_short_tag(a, reg_class, a_line)
    b_tag = _vreg_short_tag(b, reg_class, b_line)
    a_name = _vreg_display_name(a)
    b_name = _vreg_display_name(b)

    lead = f"The compiler must create the value for {a_tag} after {b_tag}"
    if root_cause in ("volatile_named_locals_order", "saved_named_locals_birth_order"):
        advice = (
            f"try reordering the declaration and first initialization of {b_name} ahead of {a_name}"
            f"{fn_loc} (without changing observable side effects)"
        )
    elif root_cause in ("volatile_eval_order_temp_vs_temp", "fpr_volatile_eval_order"):
        advice = (
            f"try computing {b_name} before {a_name} — e.g. swap operands of a side-effect-free "
            f"commutative operation (`+`, `*`, `&`, `|`, `^`) or reorder independent loads/inits{fn_loc}"
        )
    elif root_cause == "fpr_saved_birth_order":
        advice = (
            f"try materializing {b_name} before {a_name} by reordering the saved float local / "
            f"hoisted float constant first-use{fn_loc}"
        )
    elif root_cause == "volatile_r0_base_vs_nonbase":
        advice = (
            f"try computing/materializing {b_name} before {a_name} so the non-base value is born "
            f"earlier and eligible for `r0` (PowerPC `r0` cannot be a memory base register){fn_loc}"
        )
    elif root_cause == "volatile_local_vs_temp_order":
        advice = (
            f"try evaluating {b_name} before first defining/reading {a_name} — e.g. move the "
            f"initialization of {a_name} later or adjust the surrounding expression order{fn_loc}"
        )
    elif root_cause in (
        "volatile_compiler_temp_obj_order",
        "saved_inline_or_new_temp_obj_vs_local",
        "saved_band_rotation_with_temp_obj",
    ):
        advice = (
            f"recover the original inline/constructor/`new` temporary boundary so {b_name} is "
            f"created before {a_name} (avoid introducing fake temporaries; match the real callee/ctor shape){fn_loc}"
        )
    elif root_cause == "saved_band_rotation":
        advice = (
            f"reorder the declarations/initializations of the rotated callee-saved locals so "
            f"{b_name} is initialized before {a_name}{fn_loc}"
        )
    elif root_cause == "saved_loop_var_vs_hoisted_const_or_temp":
        advice = (
            f"check the loop induction form (pointer walk vs index counter) and hoisted constant "
            f"first-use so {b_name} is materialized before {a_name}{fn_loc}"
        )
    elif root_cause == "saved_call_result_vs_local_or_temp":
        advice = (
            f"reorder local initialization or expression boundary around the call so {b_name} is "
            f"materialized before {a_name} without changing call order or side effects{fn_loc}"
        )
    elif root_cause == "saved_param_copy_vs_local_or_temp":
        advice = (
            f"check parameter-to-local staging or inline wrapper boundary so {b_name} is "
            f"materialized before {a_name}{fn_loc}"
        )
    elif root_cause == "high_degree_simplify_survivor":
        hi = b if b.get("high_degree") else a
        lo = a if b.get("high_degree") else b
        advice = (
            f"{_vreg_display_name(hi)} has high interference degree (deg={hi.get('degree')} >= K) "
            f"and survives simplify pass 1; reduce overlapping live ranges around {_vreg_display_name(hi)} "
            f"or adjust {_vreg_display_name(lo)}'s lifetime rather than merely reordering declarations{fn_loc}"
        )
    else:
        advice = f"try computing {b_name} before {a_name}{fn_loc}"

    inv_parts = []
    for rv in essential[:4]:
        ra, rb = rv["before"], rv["after"]
        inv_parts.append(
            f"{_vreg_short_tag(ra, reg_class, obj_lines.get(ra.get('vreg')))} after "
            f"{_vreg_short_tag(rb, reg_class, obj_lines.get(rb.get('vreg')))}"
        )
    if len(essential) > 4:
        inv_parts.append(f"+{len(essential) - 4} more")

    action = f"{lead}: {advice}. Required inversion(s): {'; '.join(inv_parts)}."
    return action, structured_invs


def _build_class_b_action(
    rec: Mapping[str, Any],
    root_cause: str,
    reg_class: str,
    pc: Mapping[str, Any],
    fn_span: tuple[int, int, int, int] | None,
    obj_lines: Mapping[int, int],
) -> tuple[str, list[dict[str, Any]]]:
    brs = pc.get("blocking_reasons") or []
    fn_loc = f" (lines {fn_span[2]}-{fn_span[3]})" if fn_span else ""
    target_by_vreg = {td.get("vreg"): td for td in (pc.get("target_details") or []) if td.get("vreg") is not None}

    structured_edges: list[dict[str, Any]] = []
    for br in brs:
        item = {
            "kind": br.get("kind"),
            "detail": br.get("detail"),
        }
        for k in ("vreg", "vreg_a", "vreg_b", "target_color", "blocking_reg", "missing_blockers", "edge", "our_reg", "retail_reg"):
            if k in br:
                item[k] = br[k]
        vinfo = br.get("vreg_info") or target_by_vreg.get(br.get("vreg"))
        if vinfo:
            item["object"] = vinfo.get("object_name")
            item["role"] = vinfo.get("role")
            item["line"] = obj_lines.get(vinfo.get("vreg"))
        structured_edges.append(item)

    if not brs:
        return (
            f"Fixed-graph coloring cannot reach retail in `{rec['symbol']}`{fn_loc}; "
            f"change live-range structure/expression shape so interference-graph edges change.",
            structured_edges,
        )

    b0 = brs[0]
    kind = str(b0.get("kind") or root_cause)
    vinfo = b0.get("vreg_info") or target_by_vreg.get(b0.get("vreg"))

    if kind == "missing_volatile_blocker_edge":
        vtag = _vreg_short_tag(vinfo, reg_class, obj_lines.get(vinfo.get("vreg"))) if vinfo else f"v{b0.get('vreg')}"
        miss = ", ".join(_fmt_reg(reg_class, r) for r in (b0.get("missing_blockers") or ()))
        tgt_r = _fmt_reg(reg_class, b0.get("target_color"))
        action = (
            f"Interference graph must gain a blocking edge ({kind}): {vtag} wants `{tgt_r}` "
            f"but lacks interference with lower volatile register(s) {miss}. "
            f"Reorder loads or subexpression evaluation{fn_loc} so a value holding {miss} stays "
            f"live across {vtag}'s definition/use."
        )
    elif kind == "direct_virtual_edge_conflict":
        va, vb = b0.get("vreg_a"), b0.get("vreg_b")
        ia, ib = target_by_vreg.get(va), target_by_vreg.get(vb)
        ta = _vreg_short_tag(ia, reg_class, obj_lines.get(va)) if ia else f"v{va}"
        tb = _vreg_short_tag(ib, reg_class, obj_lines.get(vb)) if ib else f"v{vb}"
        tgt_r = _fmt_reg(reg_class, b0.get("target_color"))
        action = (
            f"Interference graph must drop a virtual conflict edge ({kind}): {ta} and {tb} "
            f"interfere in our build yet both hold `{tgt_r}` in retail. "
            f"Shrink or separate their overlapping live ranges{fn_loc} (finish using one before "
            f"computing/initializing the other)."
        )
    elif kind == "direct_physical_edge_conflict":
        vtag = _vreg_short_tag(vinfo, reg_class, obj_lines.get(vinfo.get("vreg"))) if vinfo else f"v{b0.get('vreg')}"
        blk_r = _fmt_reg(reg_class, b0.get("blocking_reg"))
        action = (
            f"Interference graph must drop a physical conflict edge ({kind}): {vtag} directly "
            f"interferes with physical `{blk_r}` and cannot receive `{blk_r}` under any coloring order. "
            f"Change liveness/expression structure{fn_loc} so {vtag} does not overlap `{blk_r}` "
            f"(e.g. avoid crossing a call or base-register/ABI conflict)."
        )
    elif kind == "fixed_graph_order_exhausted":
        action = (
            f"Coloring order alone cannot reach retail ({kind}: {b0.get('detail')}). "
            f"Restructure temporary lifetimes or expression/inline boundaries{fn_loc} so the "
            f"interference graph edges change."
        )
    elif kind == "precolored_or_coalesced_reg_diff":
        our_r = _fmt_reg(reg_class, b0.get("our_reg"))
        ret_r = _fmt_reg(reg_class, b0.get("retail_reg"))
        action = (
            f"Register diff `{our_r}->{ret_r}` lies on a precolored ABI or coalesced register "
            f"absent from `simplify_order` ({kind}). Adjust parameter/return staging or copy "
            f"coalescing structure{fn_loc}."
        )
    else:
        action = f"Graph must change ({kind}): {b0.get('detail')}{fn_loc}."

    if len(brs) > 1:
        extra = "; ".join(f"{b.get('kind')}: {b.get('detail')}" for b in brs[1:3])
        more = f" (+{len(brs) - 3} more)" if len(brs) > 3 else ""
        action += f" Additional blocking edge(s): {extra}{more}."
    return action, structured_edges


def _build_class_c_action(
    rec: Mapping[str, Any],
    root_cause: str,
    fn_span: tuple[int, int, int, int] | None,
) -> str:
    fn_loc = f" (lines {fn_span[2]}-{fn_span[3]})" if fn_span else ""
    if root_cause == "r1_commutative_only":
        n_swaps = rec.get("n_commutative_swaps", 1)
        return (
            f"Zero register-color diffs; only {n_swaps} commutative instruction(s) have swapped "
            f"source operands (R1 operand order). Swap the two operands of the corresponding "
            f"side-effect-free commutative expression (`+`, `*`, `&`, `|`, `^`, `==`, `!=`) in "
            f"`{rec['symbol']}`{fn_loc}."
        )
    detail = str(rec.get("detail") or "").strip()
    if root_cause == "ambiguous_web_mapping":
        return (
            f"Automated web mapping was ambiguous in `{rec['symbol']}`{fn_loc} "
            f"(mixed retail votes for a single physical register web); inspect the hexdiff "
            f"directly and adjust local/expression birth order."
        )
    if root_cause == "search_limit_exceeded":
        return (
            f"Inverse-coloring search hit its budget on large function `{rec['symbol']}`{fn_loc} "
            f"({rec.get('size', 0)} B); inspect the target diff(s) directly from replay evidence."
        )
    return f"Capture failed for `{rec['symbol']}`{fn_loc}: {detail or 'see explain.json'}."


def _build_evidence(
    rec: Mapping[str, Any],
    root_cause: str,
    reg_class: str,
    pc: Mapping[str, Any],
    fn_span: tuple[int, int, int, int] | None,
    obj_lines: Mapping[int, int],
) -> list[str]:
    ev: list[str] = []
    tsv_rule = rec.get("rule") or ""
    tsv_pct = rec.get("tsv_pct") or ""
    reg_pairs = rec.get("tsv_reg_pairs") or ""
    size = rec.get("size") or 0
    fn_loc = f" lines={fn_span[2]}-{fn_span[3]}" if fn_span else ""
    ev.append(
        f"tsv: rule={tsv_rule} pct={tsv_pct}% size={size}B{fn_loc}"
        + (f" pairs={reg_pairs}" if reg_pairs else "")
    )

    if root_cause == "capture_failed":
        ev.append(f"capture: failed ({str(rec.get('detail') or '').strip()[:200]})")
        return ev

    if root_cause == "r1_commutative_only":
        ev.append(
            f"replay: exact=True, reg_color_diffs=0, commutative_operand_swaps={rec.get('n_commutative_swaps', 0)}"
        )
        return ev

    if pc:
        sel_ok = "exact" if pc.get("select_replay_exact") else "mismatch"
        sim_ok = "exact" if pc.get("full_replay_exact") else ("order_diff" if pc.get("select_replay_exact") else "mismatch")
        ev.append(
            f"replay({reg_class}): select={sel_ok}, full_simplify+select={sim_ok}, "
            f"active_webs={pc.get('active_webs', '?')}, K={pc.get('available_colors', '?')}, "
            f"save_cursor={pc.get('save_cursor', '?')}, attempts={pc.get('attempts', '?')}"
        )
        method = pc.get("method")
        status = pc.get("status")
        invs = pc.get("inversions")
        pinned = pc.get("pinned_targets_count")
        solver_s = f"solver({reg_class}): status={status}"
        if method:
            solver_s += f" method={method}"
        if invs is not None:
            solver_s += f" min_inversions={invs}"
        if pinned is not None:
            solver_s += f" pinned_targets={pinned}"
        ev.append(solver_s)

        for td in (pc.get("target_details") or [])[:6]:
            vr = td.get("vreg")
            dis = td.get("disasm") or {}
            d_asms = ", ".join((dis.get("def_asms") or [])[:2])
            u_asms = ", ".join((dis.get("use_asms") or [])[:2])
            loc_s = f" line={obj_lines[vr]}" if vr in obj_lines else ""
            off_s = f" {dis.get('first_offset', '?')}..{dis.get('last_offset', '?')}" if dis else ""
            ev.append(
                f"target: {td.get('label')} role={td.get('role')} deg={td.get('degree')}"
                f"{loc_s}{off_s}"
                + (f" def=[{d_asms}]" if d_asms else "")
                + (f" use=[{u_asms}]" if u_asms else "")
            )

        for rv in (pc.get("required_reversals") or [])[:4]:
            ra, rb = rv["before"], rv["after"]
            ess = "essential" if rv.get("essential", True) else "secondary"
            ev.append(
                f"inversion({ess}): {ra.get('label')} must be created after {rb.get('label')}"
            )

        for br in (pc.get("blocking_reasons") or [])[:4]:
            ev.append(f"blocking_edge({br.get('kind')}): {br.get('detail')}")

        for amb in (pc.get("ambiguous_diffs") or [])[:3]:
            ev.append(
                f"ambiguous: v{amb.get('vreg')} our={_fmt_reg(reg_class, amb.get('our_reg'))} "
                f"reason={amb.get('reason')}"
            )
    return ev


def _parse_pct(val: Any) -> float:
    try:
        return float(val)
    except (TypeError, ValueError):
        return 0.0


def build_plan(
    explain_data: Mapping[str, Any],
    *,
    root: Path = REPO_ROOT,
    generated_from: str | Path | None = None,
) -> dict[str, Any]:
    """Convert parsed ``explain.json`` data into the wave plan JSON structure."""
    src_cache: dict[Path, str] = {}
    functions: list[dict[str, Any]] = []
    by_cause: dict[str, list[dict[str, Any]]] = {}
    class_counts: Counter[str] = Counter()
    units_seen: set[str] = set()

    for rec in explain_data.get("results", []):
        unit = str(rec.get("unit") or "")
        unit_clean = unit.removeprefix("main/")
        sym = str(rec.get("symbol") or "")
        top_class = str(rec.get("top_class") or "c")
        sub_class = str(rec.get("sub_class") or rec.get("class") or "other")
        root_cause = determine_root_cause(rec)
        mechanical = root_cause in MECHANICAL_ROOT_CAUSES
        confidence = determine_confidence(rec, root_cause)
        reg_class, pc = _select_primary_class_data(rec)

        src_path = pack._source_for(unit_clean, root=root)
        if src_path is not None:
            try:
                src_rel = str(src_path.resolve().relative_to(root.resolve())).replace("\\", "/")
            except ValueError:
                src_rel = str(src_path).replace("\\", "/")
            if src_path not in src_cache:
                src_cache[src_path] = src_path.read_text(encoding="utf-8", errors="replace")
            src_text = src_cache[src_path]
        else:
            src_rel = f"src/{unit_clean}.cpp"
            src_text = ""

        fn_span = find_function_span(src_text, sym) if src_text else None
        fn_text = src_text[fn_span[0] : fn_span[1]] if fn_span else ""
        fn_start_line = fn_span[2] if fn_span else 0

        # Resolve source line numbers for all referenced vregs in this function.
        obj_lines: dict[int, int] = {}
        obj_name_lines: dict[str, int] = {}
        if fn_text and pc:
            vreg_infos: list[Mapping[str, Any]] = []
            vreg_infos.extend(pc.get("target_details") or [])
            for rv in pc.get("required_reversals") or []:
                vreg_infos.append(rv["before"])
                vreg_infos.append(rv["after"])
            for br in pc.get("blocking_reasons") or []:
                if isinstance(br.get("vreg_info"), Mapping):
                    vreg_infos.append(br["vreg_info"])
            for vi in vreg_infos:
                vr = vi.get("vreg")
                if vr is None or vr in obj_lines:
                    continue
                ln = find_object_line(fn_text, fn_start_line, vi)
                if ln is not None:
                    obj_lines[vr] = ln
                    oname = vi.get("object_name")
                    if oname and not str(oname).startswith("@"):
                        obj_name_lines[str(oname)] = ln

        required_inversions: list[dict[str, Any]] = []
        blocking_edges: list[dict[str, Any]] = []
        if top_class == "a":
            action, required_inversions = _build_class_a_action(
                rec, root_cause, reg_class, pc, fn_span, obj_lines
            )
            n_inv = pc.get("inversions")
            summary = (
                f"Order-reachable {reg_class.upper()} regalloc diff (`{root_cause}`, "
                f"min_inversions={n_inv}, tsv_pairs={rec.get('tsv_reg_pairs') or 'n/a'})."
            )
        elif top_class == "b":
            action, blocking_edges = _build_class_b_action(
                rec, root_cause, reg_class, pc, fn_span, obj_lines
            )
            summary = (
                f"Graph-must-change {reg_class.upper()} regalloc diff (`{root_cause}`, "
                f"tsv_pairs={rec.get('tsv_reg_pairs') or 'n/a'}): coloring order alone cannot reach retail."
            )
        else:
            action = _build_class_c_action(rec, root_cause, fn_span)
            if root_cause == "r1_commutative_only":
                summary = (
                    f"Pure R1 commutative operand-order diff ({rec.get('n_commutative_swaps', 0)} "
                    f"swapped instruction(s), 0 register-color diffs)."
                )
            else:
                det = str(rec.get("detail") or pc.get("detail") or sub_class).strip().rstrip(".")
                summary = f"Regalloc class (c) `{root_cause}`: {det[:160]}."

        evidence = _build_evidence(rec, root_cause, reg_class, pc, fn_span, obj_lines)

        source_lines_meta: dict[str, Any] = {}
        if fn_span:
            source_lines_meta["function_start"] = fn_span[2]
            source_lines_meta["function_end"] = fn_span[3]
        if obj_name_lines:
            source_lines_meta["objects"] = obj_name_lines

        fn_entry: dict[str, Any] = {
            "unit": unit,
            "source_path": src_rel,
            "symbol": sym,
            "size": int(rec.get("size") or 0),
            "pct": _parse_pct(rec.get("tsv_pct")),
            "top_class": top_class,
            "sub_class": sub_class,
            "tsv_rule": str(rec.get("rule") or ""),
            "primary_reg_class": reg_class,
            "root_cause": root_cause,
            "group_key": f"regalloc::{root_cause}::{unit}::{sym}",
            "summary": summary,
            "proposed_edits": [{"file": src_rel, "action": action}],
            "evidence": evidence,
            "confidence": confidence,
            "est_gain": 1,
            "collateral_note": None,
            "mechanical": mechanical,
            "validated": False,
        }
        if required_inversions:
            fn_entry["required_inversions"] = required_inversions
        if blocking_edges:
            fn_entry["blocking_edges"] = blocking_edges
        if source_lines_meta:
            fn_entry["source_lines"] = source_lines_meta

        functions.append(fn_entry)
        by_cause.setdefault(root_cause, []).append(fn_entry)
        class_counts[top_class] += 1
        units_seen.add(unit)

    summary_by_root_cause: list[dict[str, Any]] = []
    for rc, items in sorted(by_cause.items(), key=lambda kv: (-len(kv[1]), kv[0])):
        tc = items[0]["top_class"]
        mech_cnt = sum(1 for it in items if it["mechanical"])
        summary_by_root_cause.append({
            "root_cause": rc,
            "top_class": tc,
            "title": ROOT_CAUSE_TITLES.get(rc, rc),
            "count": len(items),
            "expected_gain": len(items),
            "mechanical": "Yes (regalloc_swap.py)" if mech_cnt == len(items) else "No (agent source edit)",
            "mechanical_count": mech_cnt,
            "units": sorted({it["unit"] for it in items}),
        })

    mech_total = sum(1 for f in functions if f["mechanical"])
    return {
        "schema_version": 1,
        "plan_kind": PLAN_KIND,
        "plan_title": PLAN_TITLE,
        "plan_rule": PLAN_RULE,
        "default_skip_causes": list(DEFAULT_SKIP_CAUSES),
        "generated_from": str(generated_from or DEFAULT_INPUT),
        "total_functions": len(functions),
        "total_units": len(units_seen),
        "total_expected_gain": len(functions),
        "mechanical_tool": "tools/coop/regalloc_swap.py",
        "mechanical_functions": mech_total,
        "non_mechanical_actionable_functions": sum(
            1 for f in functions if not f["mechanical"] and f["root_cause"] not in DEFAULT_SKIP_CAUSES
        ),
        "class_counts": {k: class_counts.get(k, 0) for k in ("a", "b", "c")},
        "summary_by_root_cause": summary_by_root_cause,
        "functions": functions,
    }


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Convert explain.json to wave plan JSON")
    ap.add_argument("--input", type=Path, default=DEFAULT_INPUT, help="Input explain.json path")
    ap.add_argument("--output", type=Path, default=DEFAULT_OUTPUT, help="Output regalloc_plan.json path")
    args = ap.parse_args(argv)

    explain_data = json.loads(args.input.read_text(encoding="utf-8"))
    plan = build_plan(explain_data, root=REPO_ROOT, generated_from=args.input)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(plan, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    cc = plan["class_counts"]
    print(
        f"regalloc_plan: wrote {plan['total_functions']} functions across {plan['total_units']} units "
        f"(a={cc['a']}, b={cc['b']}, c={cc['c']}; mechanical={plan['mechanical_functions']}, "
        f"agent_actionable={plan['non_mechanical_actionable_functions']}) -> {args.output}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

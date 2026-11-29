#!/usr/bin/env python3
"""Batch MWCC Wii/1.1 register-allocator capture & actionable explanation driver.

For every function in docs/evidence/residuals/regalloc_rules.tsv (Wii/1.1 units):
1. Captures the unit's live interference graphs and compiled object inside the
   hardened Linux Docker container (cached per TU with --resume support).
2. Verifies exact replay through mwcc-wii-1.1/tools/coloring_model.py.
3. Aligns our container-compiled disassembly against retail to map each retail
   register back to our captured virtual webs (per-web target colors).
4. Runs inverse_coloring / exact decoupled & A* search to find minimal
   select-order inversions reaching retail colors, or prove none exists on the
   fixed interference graph (identifying the exact blocking/missing edges).
5. Classifies every function into:
   - (a) order_reachable (with vreg inversions, mapped source objects/asm, pattern)
   - (b) unreachable_by_order (with concrete interference edges that must change)
   - (c) replay_mismatch_or_capture_failure (plus clean sub-tags for
         already_matched, r1_commutative_only, structural_non_regalloc, skipped)
6. Writes explain.json and summary.md to /tmp/xb/regalloc/ (and optionally
   copies them to docs/evidence/regalloc/).

SAFETY: Never runs host debuggers, never edits src/libs/include/config, never
runs host ninja, and never invokes git.
"""

from __future__ import annotations

import argparse
import csv
import dataclasses
import heapq
import itertools
import json
import math
import shutil
import subprocess
import sys
import time
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path
from typing import Any, Mapping, Sequence

REPO_ROOT = Path(__file__).resolve().parents[2]
COOP_DIR = Path(__file__).resolve().parent
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))
if str(COOP_DIR) not in sys.path:
    sys.path.insert(0, str(COOP_DIR))

import regalloc_capture as rc_cap  # noqa: E402
from tools.coop import residual_classify as rcls  # noqa: E402
from tools.coop.lib.config import load_config  # noqa: E402
from tools.coop.lib.full_match import (  # noqa: E402
    load_layout,
    pair_function,
    recover_retail_names,
    unit_section_bases,
)
from tools.coop.lib.project import Project  # noqa: E402

DEFAULT_TSV = REPO_ROOT / "docs" / "evidence" / "residuals" / "regalloc_rules.tsv"
DEFAULT_OUT_DIR = Path("/tmp/xb/regalloc")
DEFAULT_EVIDENCE_DIR = REPO_ROOT / "docs" / "evidence" / "regalloc"

_GPR_VOLATILES = frozenset({0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12})
_FPR_VOLATILES = frozenset(range(14))
_GPR_ARGS = frozenset(range(3, 11))
_FPR_ARGS = frozenset(range(1, 9))
_GPR_RESERVED = frozenset({1, 2, 13})
_MEM_UPDATE_OPCODES = frozenset(
    {
        "lbzu", "lhzu", "lhau", "lwzu",
        "stbu", "sthu", "stwu",
        "lfsu", "lfdu", "stfsu", "stfdu",
        "psq_lu", "psq_stu",
        "lbzux", "lhzux", "lhaux", "lwzux",
        "stbux", "sthux", "stwux",
        "lfsux", "lfdux", "stfsux", "stfdux",
        "psq_lux", "psq_stux",
    }
)


def _import_sister_tools(sister_repo: Path) -> tuple[Any, Any]:
    tools_dir = str((sister_repo / "tools").resolve())
    if tools_dir not in sys.path:
        sys.path.insert(0, tools_dir)
    import coloring_model as cm
    import inverse_coloring as ic

    return cm, ic


# ── Disassembly web extraction (CFG reaching defs + retail alignment) ──────


@dataclasses.dataclass
class DisasmWeb:
    web_id: int
    reg_class: str
    our_reg: int
    retail_reg: int | None
    retail_votes: dict[int, int]
    total_votes: int
    consistency: float
    insn_indices: list[int]
    def_indices: list[int]
    use_indices: list[int]
    first_offset: int
    last_offset: int
    is_entry_param: bool
    is_call_result: bool
    is_constant_init: bool
    uses_as_base: bool
    crosses_call: bool
    is_loop_carried: bool
    live_other_regs: list[int]
    def_asms: list[str]
    use_asms: list[str]
    only_abi_entry_or_ret: bool

    def to_summary(self) -> dict[str, Any]:
        return {
            "our_reg": self.our_reg,
            "retail_reg": self.retail_reg,
            "consistency": round(self.consistency, 3),
            "votes": self.retail_votes,
            "first_offset": f"0x{self.first_offset:x}",
            "last_offset": f"0x{self.last_offset:x}",
            "is_entry_param": self.is_entry_param,
            "is_call_result": self.is_call_result,
            "is_constant_init": self.is_constant_init,
            "uses_as_base": self.uses_as_base,
            "crosses_call": self.crosses_call,
            "is_loop_carried": self.is_loop_carried,
            "def_asms": self.def_asms[:3],
            "use_asms": self.use_asms[:3],
        }


def _reg_prefix(reg_class: str) -> str:
    return "f" if reg_class == "fpr" else "r"


def _fmt_reg(reg_class: str, reg: int) -> str:
    return f"{_reg_prefix(reg_class)}{reg}"


def _build_cfg(insns: Sequence[rcls.Insn]) -> tuple[list[list[int]], list[list[int]], list[tuple[int, int]]]:
    n = len(insns)
    off_to_idx = {ins.offset: idx for idx, ins in enumerate(insns)}
    succ: list[list[int]] = [[] for _ in range(n)]
    pred: list[list[int]] = [[] for _ in range(n)]
    back_edges: list[tuple[int, int]] = []

    for i, ins in enumerate(insns):
        targets: list[int] = []
        if ins.is_direct_bl or ins.is_stack_helper_call:
            if i + 1 < n:
                targets.append(i + 1)
        elif ins.is_tail_call:
            pass
        elif ins.opcode == "b" and not ins.link:
            if ins.branch_target is not None and ins.branch_target in off_to_idx:
                t = off_to_idx[ins.branch_target]
                targets.append(t)
                if t <= i:
                    back_edges.append((t, i))
        elif ins.opcode == "bc":
            if i + 1 < n:
                targets.append(i + 1)
            if ins.branch_target is not None and ins.branch_target in off_to_idx:
                t = off_to_idx[ins.branch_target]
                if t not in targets:
                    targets.append(t)
                if t <= i:
                    back_edges.append((t, i))
        elif ins.opcode == "bclr":
            uncond = ins.bo is not None and (ins.bo & 0x14) == 0x14
            if not uncond and i + 1 < n:
                targets.append(i + 1)
        elif ins.opcode == "bcctr":
            if ins.link and i + 1 < n:
                targets.append(i + 1)
        else:
            if i + 1 < n:
                targets.append(i + 1)
        succ[i] = targets
        for t in targets:
            pred[t].append(i)
    return succ, pred, back_edges


def _is_prologue_epilogue_save_restore(
    insns: Sequence[rcls.Insn], reg_class: str
) -> set[int]:
    """Identify prologue callee-saved spills to sp and epilogue restores from sp."""
    ignored: set[int] = set()
    n = len(insns)
    saved_range = range(14, 32)
    store_ops = {"stw", "stwu"} if reg_class == "gpr" else {"stfd", "stfdu"}
    load_ops = {"lwz", "lwzu"} if reg_class == "gpr" else {"lfd", "lfdu"}

    for i, ins in enumerate(insns):
        if ins.opcode in ("lmw", "stmw") or ins.is_stack_helper_call:
            ignored.add(i)

    # Prologue: before first control flow / call, sp-based saves of callee-saved regs
    # before those regs are defined by non-prologue code.
    defined_saved: set[int] = set()
    for i, ins in enumerate(insns):
        if ins.is_control_flow:
            break
        if ins.opcode in store_ops and ins.base_reg == 1 and ins.use_regs:
            src_cls, src_reg = ins.use_regs[0]
            if src_cls == reg_class and src_reg in saved_range and src_reg not in defined_saved:
                ignored.add(i)
                continue
        if ins.def_reg and ins.def_reg[0] == reg_class and ins.def_reg[1] in saved_range:
            defined_saved.add(ins.def_reg[1])

    # Epilogue: sp-based loads of callee-saved regs right before a blr / tail call
    # with no subsequent non-epilogue use before the return.
    for i, ins in enumerate(insns):
        if ins.opcode in load_ops and ins.base_reg == 1 and ins.def_reg:
            dst_cls, dst_reg = ins.def_reg
            if dst_cls != reg_class or dst_reg not in saved_range:
                continue
            # Scan forward until control flow; if dst_reg is never read before exit, it's an epilogue restore.
            used_before_exit = False
            reaches_exit = False
            for j in range(i + 1, min(n, i + 40)):
                nxt = insns[j]
                if (reg_class, dst_reg) in nxt.use_regs:
                    used_before_exit = True
                    break
                if nxt.opcode == "bclr" or nxt.is_tail_call:
                    reaches_exit = True
                    break
                if nxt.is_internal_branch or nxt.is_direct_bl:
                    break
            if reaches_exit and not used_before_exit:
                ignored.add(i)
    return ignored


def _is_const_materialization(ins: rcls.Insn, reg_class: str) -> bool:
    if reg_class == "gpr":
        if ins.opcode in ("addi", "addis") and len(ins.operands) >= 2 and ins.operands[1] == 0:
            return ins.reloc is None
        return False
    if reg_class == "fpr":
        return ins.opcode in ("lfs", "lfd") and ins.reloc is not None and ins.reloc.is_pool
    return False


def _is_reg_move(ins: rcls.Insn, reg_class: str) -> tuple[int, int] | None:
    """If ins is a pure register-to-register move dst <- src, return (dst, src)."""
    if reg_class == "gpr":
        if ins.opcode == "or" and len(ins.operands) == 3 and ins.operands[1] == ins.operands[2] and not ins.record:
            return ins.operands[0], ins.operands[1]
        if ins.opcode == "addi" and len(ins.operands) == 3 and ins.operands[2] == 0 and ins.operands[1] != 0 and ins.reloc is None:
            return ins.operands[0], ins.operands[1]
        return None
    if reg_class == "fpr":
        if ins.opcode == "fmr" and ins.def_reg and len(ins.use_regs) == 1:
            return ins.def_reg[1], ins.use_regs[0][1]
    return None


def _insn_defs_uses_for_class(
    ins: rcls.Insn, reg_class: str
) -> tuple[list[int], list[int]]:
    defs: list[int] = []
    uses: list[int] = []
    if ins.def_reg and ins.def_reg[0] == reg_class:
        defs.append(ins.def_reg[1])
    if (
        reg_class == "gpr"
        and ins.opcode in _MEM_UPDATE_OPCODES
        and ins.base_reg is not None
        and ins.base_reg != 0
        and ins.base_reg not in defs
    ):
        defs.append(ins.base_reg)
    for c, r in ins.use_regs:
        if c == reg_class:
            uses.append(r)
    return defs, uses


def extract_disasm_webs(
    d_insns: Sequence[rcls.Insn],
    r_insns: Sequence[rcls.Insn],
    pairs: Sequence[tuple[int, int]],
    reg_class: str,
) -> list[DisasmWeb]:
    """Decompose physical registers in d_insns into def-use webs and vote retail colors."""
    n = len(d_insns)
    if n == 0:
        return []
    volatiles = _GPR_VOLATILES if reg_class == "gpr" else _FPR_VOLATILES
    arg_regs = _GPR_ARGS if reg_class == "gpr" else _FPR_ARGS
    reserved = _GPR_RESERVED if reg_class == "gpr" else frozenset()
    ret_reg = 3 if reg_class == "gpr" else 1

    ignored = _is_prologue_epilogue_save_restore(d_insns, reg_class)
    succ, pred, back_edges = _build_cfg(d_insns)

    # Map decomp instruction index -> aligned retail instruction (if aligned 1-to-1).
    d_to_r: dict[int, int] = {}
    for ri, di in pairs:
        if di not in d_to_r:
            d_to_r[di] = ri

    # Precompute per-instruction defs and uses (excluding ignored & reserved).
    insn_defs: list[list[int]] = [[] for _ in range(n)]
    insn_uses: list[list[int]] = [[] for _ in range(n)]
    is_real_call: list[bool] = [
        (ins.is_direct_bl or (ins.opcode == "bcctr" and ins.link)) and not ins.is_stack_helper_call
        for ins in d_insns
    ]
    for i, ins in enumerate(d_insns):
        if i in ignored:
            continue
        ds, us = _insn_defs_uses_for_class(ins, reg_class)
        insn_defs[i] = [r for r in ds if r not in reserved]
        insn_uses[i] = [r for r in us if r not in reserved]

    # Backward liveness over physical registers (32-bit bitmask).
    use_mask = [0] * n
    def_mask = [0] * n
    clobber_mask = 0
    for v in volatiles:
        clobber_mask |= 1 << v
    for i in range(n):
        for r in insn_uses[i]:
            use_mask[i] |= 1 << r
        for r in insn_defs[i]:
            def_mask[i] |= 1 << r
        if is_real_call[i]:
            def_mask[i] |= clobber_mask

    live_in = [0] * n
    live_out = [0] * n
    for _ in range(max(4, n + 2)):
        changed = False
        for i in range(n - 1, -1, -1):
            lo = 0
            for s in succ[i]:
                lo |= live_in[s]
            li = use_mask[i] | (lo & ~def_mask[i])
            if lo != live_out[i] or li != live_in[i]:
                live_out[i] = lo
                live_in[i] = li
                changed = True
        if not changed:
            break

    # Entry live-in registers (params).
    entry_live_in = {r for r in range(32) if (live_in[0] & (1 << r)) and r not in reserved}

    # For each physical register p, build reaching definitions and union-find def-use chains.
    webs: list[DisasmWeb] = []
    next_web_id = 0
    for p in range(32):
        if p in reserved:
            continue
        # Collect all def sites and use sites for p.
        # Site IDs: -1 = ENTRY, 0..n-1 = instruction idx, n + call_idx = CALL_RET (for ret_reg).
        def_sites: set[int] = set()
        use_sites: set[int] = set()
        if p in entry_live_in:
            def_sites.add(-1)
        for i in range(n):
            if p in insn_defs[i]:
                def_sites.add(i)
            if p in insn_uses[i]:
                use_sites.add(i)
            if is_real_call[i] and p == ret_reg:
                def_sites.add(n + i)
        if not def_sites and not use_sites:
            continue

        # Map each def site to a bit index for fast bitmask reaching-defs.
        def_list = sorted(def_sites)
        def_bit = {site: 1 << idx for idx, site in enumerate(def_list)}
        reach_in = [0] * n
        reach_out = [0] * n
        entry_bit = def_bit.get(-1, 0)

        for _ in range(max(4, n + 2)):
            changed = False
            for i in range(n):
                rin = entry_bit if i == 0 else 0
                for pr in pred[i]:
                    rin |= reach_out[pr]
                if i in def_bit:
                    rout = def_bit[i]
                elif is_real_call[i] and p in volatiles:
                    rout = def_bit.get(n + i, 0)
                else:
                    rout = rin
                if rin != reach_in[i] or rout != reach_out[i]:
                    reach_in[i] = rin
                    reach_out[i] = rout
                    changed = True
            if not changed:
                break

        # Union-Find over sites (defs and uses).
        uf_parent: dict[tuple[str, int], tuple[str, int]] = {}

        def find(x: tuple[str, int]) -> tuple[str, int]:
            while uf_parent.get(x, x) != x:
                uf_parent[x] = uf_parent.get(uf_parent[x], uf_parent[x])
                x = uf_parent[x]
            return x

        def union(a: tuple[str, int], b: tuple[str, int]) -> None:
            ra, rb = find(a), find(b)
            if ra != rb:
                uf_parent[rb] = ra

        all_nodes: list[tuple[str, int]] = []
        for d in def_list:
            node = ("d", d)
            uf_parent[node] = node
            all_nodes.append(node)
        for u in sorted(use_sites):
            node = ("u", u)
            uf_parent[node] = node
            all_nodes.append(node)
            rin = reach_in[u]
            for idx, d in enumerate(def_list):
                if rin & (1 << idx):
                    union(("d", d), node)

        # Group nodes by root.
        groups: dict[tuple[str, int], list[tuple[str, int]]] = defaultdict(list)
        for node in all_nodes:
            groups[find(node)].append(node)

        for members in groups.values():
            d_sites = sorted(idx for kind, idx in members if kind == "d")
            u_sites = sorted(idx for kind, idx in members if kind == "u")
            real_defs = [idx for idx in d_sites if 0 <= idx < n]
            has_entry = -1 in d_sites
            call_ret_defs = [idx - n for idx in d_sites if idx >= n]
            # Skip unused synthetic CALL_RET defs with no uses.
            if not real_defs and not u_sites:
                continue

            insn_indices = sorted(set(real_defs) | set(u_sites))
            if not insn_indices:
                continue

            # Vote retail register from aligned (r_insns[ri], d_insns[di]).
            votes: Counter[int] = Counter()
            for di in insn_indices:
                ri = d_to_r.get(di)
                if ri is None:
                    continue
                r_ins = r_insns[ri]
                d_ins = d_insns[di]
                if r_ins.opcode != d_ins.opcode or len(r_ins.reg_fields) != len(d_ins.reg_fields):
                    continue
                if rcls._is_commutative_operand_swap(r_ins, d_ins):
                    # Pure commutative swap: operands keep the same registers, just swapped.
                    continue
                # Match every reg_field position where d_ins uses/defs (reg_class, p)
                # ONLY for roles that belong to this web (def vs use)!
                # Wait: if an instruction both reads and writes p (e.g. addi r3, r3, 1),
                # check whether di is in real_defs / u_sites!
                for field_idx, ((rc_r, rv), (rc_d, dv)) in enumerate(
                    zip(r_ins.reg_fields, d_ins.reg_fields)
                ):
                    if rc_d != reg_class or rc_r != reg_class or dv != p:
                        continue
                    is_def_slot = (
                        d_ins.def_reg == (reg_class, p) and field_idx == 0
                    )
                    if is_def_slot and di not in real_defs:
                        continue
                    if not is_def_slot and di not in u_sites and not (
                        d_ins.opcode in _MEM_UPDATE_OPCODES and d_ins.base_reg == p and di in real_defs
                    ):
                        continue
                    votes[rv] += 1

            total_votes = sum(votes.values())
            if total_votes > 0:
                retail_reg, top_cnt = votes.most_common(1)[0]
                consistency = top_cnt / total_votes
            else:
                retail_reg = None
                consistency = 0.0

            # Compute semantic features for this web.
            first_idx = insn_indices[0]
            last_idx = insn_indices[-1]
            uses_as_base = (
                reg_class == "gpr"
                and any(d_insns[i].base_reg == p for i in u_sites)
            )
            # Check call crossing: any call where one of this web's defs reaches
            # a use past the call (or p is live across call in live_in & live_out).
            web_def_mask = 0
            for d in d_sites:
                web_def_mask |= def_bit[d]
            crosses_call = False
            for i in range(n):
                if is_real_call[i] and (reach_in[i] & web_def_mask) and (live_out[i] & (1 << p)):
                    if p not in volatiles:
                        crosses_call = True
                        break
            # Loop-carried: web is live across any back-edge (hdr, latch).
            is_loop_carried = False
            for hdr, latch in back_edges:
                if (reach_in[hdr] & web_def_mask) and (live_in[hdr] & (1 << p)):
                    is_loop_carried = True
                    break

            # Entry param copy detection: starts at ENTRY, OR sole/first def is `mr p, rArg`
            # where rArg is live-in from ENTRY and defined before first branch/call.
            is_entry_param = has_entry and p in arg_regs
            if not is_entry_param and real_defs:
                first_def = real_defs[0]
                mv = _is_reg_move(d_insns[first_def], reg_class)
                if mv is not None and mv[0] == p and mv[1] in arg_regs and mv[1] in entry_live_in:
                    # Ensure no call/branch before this move clobbered mv[1].
                    if not any(d_insns[k].is_control_flow for k in range(first_def)):
                        is_entry_param = True

            # Call result detection: defined by CALL_RET or `mr p, r3/f1` immediately after a call.
            is_call_result = bool(call_ret_defs)
            if not is_call_result and real_defs:
                for d_idx in real_defs:
                    mv = _is_reg_move(d_insns[d_idx], reg_class)
                    if mv is not None and mv[0] == p and mv[1] == ret_reg:
                        # Look back up to 3 instructions for a call without redefining ret_reg.
                        for back in range(d_idx - 1, max(-1, d_idx - 4), -1):
                            if is_real_call[back]:
                                is_call_result = True
                                break
                            if ret_reg in insn_defs[back]:
                                break

            is_constant_init = bool(real_defs) and all(
                _is_const_materialization(d_insns[d_idx], reg_class) for d_idx in real_defs
            )

            # Live other physical regs at defs/uses of this web (approximates neighbor colors).
            other_mask = 0
            for d_idx in real_defs:
                other_mask |= live_out[d_idx]
            for u_idx in u_sites:
                other_mask |= live_in[u_idx]
            other_mask &= ~(1 << p)
            live_other_regs = [r for r in range(32) if (other_mask & (1 << r)) and r not in reserved]

            # Pure ABI entry/call-return web with no real non-ABI def?
            only_abi = (not real_defs) and (has_entry or bool(call_ret_defs))

            webs.append(
                DisasmWeb(
                    web_id=next_web_id,
                    reg_class=reg_class,
                    our_reg=p,
                    retail_reg=retail_reg,
                    retail_votes=dict(votes),
                    total_votes=total_votes,
                    consistency=consistency,
                    insn_indices=insn_indices,
                    def_indices=real_defs,
                    use_indices=u_sites,
                    first_offset=d_insns[first_idx].offset,
                    last_offset=d_insns[last_idx].offset,
                    is_entry_param=is_entry_param,
                    is_call_result=is_call_result,
                    is_constant_init=is_constant_init,
                    uses_as_base=uses_as_base,
                    crosses_call=crosses_call,
                    is_loop_carried=is_loop_carried,
                    live_other_regs=live_other_regs,
                    def_asms=[d_insns[i].asm for i in real_defs[:3]],
                    use_asms=[d_insns[i].asm for i in u_sites[:3]],
                    only_abi_entry_or_ret=only_abi,
                )
            )
            next_web_id += 1

    webs.sort(key=lambda w: (w.our_reg, w.first_offset, w.web_id))
    return webs


# ── Mapping DisasmWebs to captured snapshot virtual webs ───────────────────


def _optimal_bipartite_match(
    left_count: int, right_count: int, score_matrix: list[list[float]]
) -> list[tuple[int, int]]:
    """Small exact max-weight bipartite matching (with optional unmatched items)."""
    if left_count == 0 or right_count == 0:
        return []
    # For small sizes (typical: 1..7), bitmask DP is exact and instant.
    if left_count <= 12 and right_count <= 12:
        if left_count <= right_count:
            # DP over right bitmask for each left index.
            dp: dict[int, tuple[float, list[tuple[int, int]]]] = {0: (0.0, [])}
            for li in range(left_count):
                nxt: dict[int, tuple[float, list[tuple[int, int]]]] = {}
                for mask, (sc, pairs) in dp.items():
                    # Option 1: leave li unmatched
                    prev = nxt.get(mask)
                    if prev is None or sc > prev[0]:
                        nxt[mask] = (sc, pairs)
                    # Option 2: match li with an unused ri
                    for ri in range(right_count):
                        if mask & (1 << ri):
                            continue
                        w = score_matrix[li][ri]
                        if w <= -1e8:
                            continue
                        nmask = mask | (1 << ri)
                        nsc = sc + w
                        prev2 = nxt.get(nmask)
                        if prev2 is None or nsc > prev2[0]:
                            nxt[nmask] = (nsc, pairs + [(li, ri)])
                dp = nxt
            return max(dp.values(), key=lambda x: x[0])[1]
        else:
            transposed = [
                [score_matrix[li][ri] for li in range(left_count)]
                for ri in range(right_count)
            ]
            res = _optimal_bipartite_match(right_count, left_count, transposed)
            return [(li, ri) for ri, li in res]

    # Greedy fallback for unusually large (>12) same-color web counts.
    candidates = [
        (score_matrix[li][ri], li, ri)
        for li in range(left_count)
        for ri in range(right_count)
        if score_matrix[li][ri] > -1e8
    ]
    candidates.sort(reverse=True)
    used_l: set[int] = set()
    used_r: set[int] = set()
    out: list[tuple[int, int]] = []
    for _, li, ri in candidates:
        if li in used_l or ri in used_r:
            continue
        used_l.add(li)
        used_r.add(ri)
        out.append((li, ri))
    return out


def map_disasm_webs_to_snapshot(
    snapshot_after: Mapping[str, Any],
    disasm_webs: Sequence[DisasmWeb],
    cm: Any,
) -> dict[str, Any]:
    """Map disassembly webs to snapshot virtual webs and extract target colors."""
    reg_class = cm.register_class_name(snapshot_after)
    vol_pool = cm.initial_color_pool(snapshot_after, reg_class)
    nodes = cm.node_map(snapshot_after)
    simplify_order = list(snapshot_after["simplify_order"])
    simplify_set = set(simplify_order)

    # Physical color of every node after selection.
    after_color: dict[int, int] = {}
    for vr, nd in nodes.items():
        if vr < cm.FIRST_VIRTUAL_REGISTER:
            after_color[vr] = nd.get("physical_register", vr) if nd.get("physical_register", -1) >= 0 else vr
        else:
            after_color[vr] = nd.get("physical_register", -1)

    # Group active non-dead snapshot webs by their chosen color (sorted ascending vreg = birth order).
    snap_by_color: dict[int, list[int]] = defaultdict(list)
    for vr in sorted(simplify_set):
        nd = nodes[vr]
        c = after_color.get(vr, -1)
        if c >= 0 and len(nd["neighbors"]) > 0:
            snap_by_color[c].append(vr)

    disasm_by_color: dict[int, list[DisasmWeb]] = defaultdict(list)
    for dw in disasm_webs:
        if dw.total_votes > 0:
            disasm_by_color[dw.our_reg].append(dw)

    # Precompute neighbor color sets & properties for snapshot webs.
    snap_nbr_colors: dict[int, set[int]] = {}
    snap_blocks_all_vols: dict[int, bool] = {}
    snap_blocks_r0: dict[int, bool] = {}
    for vr in simplify_set:
        nbr_cols: set[int] = set()
        phys_nbrs: set[int] = set()
        for nb in nodes[vr]["neighbors"]:
            root = cm.canonical_register(nodes, nb)
            col = after_color.get(root, -1)
            if col >= 0:
                nbr_cols.add(col)
                if root < cm.FIRST_VIRTUAL_REGISTER:
                    phys_nbrs.add(col)
        snap_nbr_colors[vr] = nbr_cols
        snap_blocks_all_vols[vr] = vol_pool.issubset(phys_nbrs)
        snap_blocks_r0[vr] = (0 in phys_nbrs)

    vreg_to_disasm: dict[int, DisasmWeb] = {}
    diff_targets: dict[int, int] = {}
    pin_targets: dict[int, int] = {}
    unmapped_diffs: list[dict[str, Any]] = []
    ambiguous_diffs: list[dict[str, Any]] = []

    all_colors = sorted(set(snap_by_color) | set(disasm_by_color))
    for p in all_colors:
        s_webs = snap_by_color.get(p, [])
        d_webs = disasm_by_color.get(p, [])
        if not d_webs:
            continue
        if not s_webs:
            for dw in d_webs:
                if dw.retail_reg is not None and dw.retail_reg != p:
                    unmapped_diffs.append(
                        {
                            "reason": "no_active_virtual_web_with_color",
                            "our_reg": p,
                            "retail_reg": dw.retail_reg,
                            "disasm_web": dw.to_summary(),
                        }
                    )
            continue

        # Fast exact 1-to-1 case when len(s_webs) == 1.
        if len(s_webs) == 1:
            vr = s_webs[0]
            # Prefer a non-only_abi web; among differing webs pick the one with most votes.
            differing = [dw for dw in d_webs if dw.retail_reg is not None and dw.retail_reg != p]
            if len(differing) == 1:
                dw = differing[0]
                vreg_to_disasm[vr] = dw
                if dw.consistency >= 0.75:
                    diff_targets[vr] = dw.retail_reg
                else:
                    ambiguous_diffs.append(
                        {
                            "reason": "low_vote_consistency",
                            "vreg": vr,
                            "our_reg": p,
                            "disasm_web": dw.to_summary(),
                        }
                    )
            elif len(differing) > 1:
                # Multiple disjoint live ranges of p differ; check if they agree on retail_reg.
                retail_set = {dw.retail_reg for dw in differing if dw.consistency >= 0.75}
                best_dw = max(differing, key=lambda w: w.total_votes)
                vreg_to_disasm[vr] = best_dw
                if len(retail_set) == 1:
                    diff_targets[vr] = next(iter(retail_set))
                else:
                    ambiguous_diffs.append(
                        {
                            "reason": "multiple_disjoint_differing_ranges_for_single_vreg",
                            "vreg": vr,
                            "our_reg": p,
                            "retail_regs": sorted(r for r in retail_set if r is not None),
                            "disasm_web": best_dw.to_summary(),
                        }
                    )
            else:
                # All d_webs match retail p! Pick best non-ABI web for metadata & pinning.
                non_abi = [dw for dw in d_webs if not dw.only_abi_entry_or_ret] or d_webs
                best_dw = max(non_abi, key=lambda w: w.total_votes)
                vreg_to_disasm[vr] = best_dw
                if best_dw.consistency >= 0.9:
                    pin_targets[vr] = p
            continue

        # Multi-web case: optimal bipartite match between s_webs and d_webs.
        scores: list[list[float]] = []
        for si, vr in enumerate(s_webs):
            row: list[float] = []
            s_rank = si / max(1, len(s_webs) - 1)
            for di, dw in enumerate(d_webs):
                d_rank = di / max(1, len(d_webs) - 1)
                sc = 1.0  # base positive bias so matching is preferred over leaving unmatched
                if dw.only_abi_entry_or_ret and p in vol_pool and len(d_webs) > len(s_webs):
                    # Pure ABI entry/return use is usually the precolored physical node p.
                    sc -= 12.0
                if dw.crosses_call == snap_blocks_all_vols[vr]:
                    sc += 10.0
                else:
                    sc -= 10.0
                if reg_class == "gpr":
                    if dw.uses_as_base == snap_blocks_r0[vr]:
                        sc += 8.0
                    else:
                        sc -= 6.0
                d_other = set(dw.live_other_regs)
                s_other = snap_nbr_colors[vr] - {1, 2, 13, p}
                union_sz = len(d_other | s_other)
                if union_sz > 0:
                    sc += 10.0 * (len(d_other & s_other) / union_sz)
                sc += 3.0 * (1.0 - abs(s_rank - d_rank))
                if dw.retail_reg is not None and dw.retail_reg != p:
                    sc += 2.0
                row.append(sc)
            scores.append(row)

        matched_pairs = _optimal_bipartite_match(len(s_webs), len(d_webs), scores)
        matched_d = {di for _, di in matched_pairs}
        for si, di in matched_pairs:
            vr = s_webs[si]
            dw = d_webs[di]
            vreg_to_disasm[vr] = dw

        for di, dw in enumerate(d_webs):
            if di not in matched_d and dw.retail_reg is not None and dw.retail_reg != p:
                unmapped_diffs.append(
                    {
                        "reason": "unmatched_disasm_web",
                        "our_reg": p,
                        "retail_reg": dw.retail_reg,
                        "disasm_web": dw.to_summary(),
                    }
                )

    # Joint 2-opt refinement across multi-web color buckets: align overlapping
    # DisasmWeb pairs with actual snapshot interference edges and eliminate
    # spurious cross-loop mismatches (e.g., two disjoint loops reusing r29/r30).
    def _dws_overlap(dw1: DisasmWeb, dw2: DisasmWeb) -> bool:
        if dw1.first_offset > dw2.last_offset or dw2.first_offset > dw1.last_offset:
            return False
        return (dw2.our_reg in dw1.live_other_regs) or (dw1.our_reg in dw2.live_other_regs)

    virt_adj: dict[int, set[int]] = {
        vr: {
            cm.canonical_register(nodes, nb)
            for nb in nodes[vr]["neighbors"]
            if cm.canonical_register(nodes, nb) in simplify_set and cm.canonical_register(nodes, nb) != vr
        }
        for vr in simplify_set
    }

    def _pair_penalty(va: int, dwa: DisasmWeb, vb: int, dwb: DisasmWeb) -> tuple[int, int]:
        if dwa.our_reg == dwb.our_reg:
            return (0, 0)
        snap_edge = vb in virt_adj.get(va, ())
        dis_edge = _dws_overlap(dwa, dwb)
        edge_err = 1 if (snap_edge != dis_edge) else 0
        # Target conflict: interfering snapshot webs assigned the same confident retail color.
        tgt_err = 0
        if (
            snap_edge
            and dwa.retail_reg is not None
            and dwb.retail_reg is not None
            and dwa.consistency >= 0.75
            and dwb.consistency >= 0.75
            and dwa.retail_reg == dwb.retail_reg
        ):
            tgt_err = 1
        return (tgt_err, edge_err)

    multi_buckets = []
    for p_col, vrs in snap_by_color.items():
        mapped_vrs = [vr for vr in vrs if vr in vreg_to_disasm]
        if 2 <= len(mapped_vrs) <= 16 and any(
            vreg_to_disasm[vr].retail_reg is not None and vreg_to_disasm[vr].retail_reg != p_col
            for vr in mapped_vrs
        ):
            multi_buckets.append(mapped_vrs)
    if multi_buckets:
        all_mapped = list(vreg_to_disasm.keys())
        mapped_set = set(all_mapped)
        for _ in range(4):
            improved = False
            for bucket in multi_buckets:
                for idx_a in range(len(bucket)):
                    va = bucket[idx_a]
                    for idx_b in range(idx_a + 1, len(bucket)):
                        vb = bucket[idx_b]
                        dwa, dwb = vreg_to_disasm[va], vreg_to_disasm[vb]
                        if snap_blocks_all_vols[va] != snap_blocks_all_vols[vb]:
                            continue
                        if len(all_mapped) <= 128:
                            cand_vcs = all_mapped
                        else:
                            cand_set = (virt_adj.get(va, set()) | virt_adj.get(vb, set())) & mapped_set
                            for vc, dwc in vreg_to_disasm.items():
                                if _dws_overlap(dwa, dwc) or _dws_overlap(dwb, dwc):
                                    cand_set.add(vc)
                            cand_vcs = list(cand_set)
                        cur_t = cur_e = new_t = new_e = 0
                        for vc in cand_vcs:
                            if vc == va or vc == vb:
                                continue
                            dwc = vreg_to_disasm[vc]
                            t1, e1 = _pair_penalty(va, dwa, vc, dwc)
                            t2, e2 = _pair_penalty(vb, dwb, vc, dwc)
                            cur_t += t1 + t2
                            cur_e += e1 + e2
                            nt1, ne1 = _pair_penalty(va, dwb, vc, dwc)
                            nt2, ne2 = _pair_penalty(vb, dwa, vc, dwc)
                            new_t += nt1 + nt2
                            new_e += ne1 + ne2
                        if (new_t, new_e) < (cur_t, cur_e):
                            vreg_to_disasm[va], vreg_to_disasm[vb] = dwb, dwa
                            improved = True
            if not improved:
                break

    # Populate diff_targets, pin_targets, and ambiguous_diffs from final vreg_to_disasm.
    # (Preserve any 1-to-1 entries already recorded above for single-web colors.)
    for p in all_colors:
        s_webs = snap_by_color.get(p, [])
        if len(s_webs) <= 1:
            # Also check if a single-web color had mixed votes where most_common tie-broke to p.
            if len(s_webs) == 1 and s_webs[0] in vreg_to_disasm and s_webs[0] not in diff_targets:
                vr = s_webs[0]
                dw = vreg_to_disasm[vr]
                if dw.consistency < 0.75 and len(dw.retail_votes) > 1:
                    pin_targets.pop(vr, None)
                    ambiguous_diffs.append(
                        {
                            "reason": "mixed_retail_votes",
                            "vreg": vr,
                            "our_reg": p,
                            "disasm_web": dw.to_summary(),
                        }
                    )
            continue
        for vr in s_webs:
            dw = vreg_to_disasm.get(vr)
            if dw is None:
                continue
            if dw.retail_reg is not None and dw.retail_reg != p:
                if dw.consistency >= 0.75:
                    diff_targets[vr] = dw.retail_reg
                else:
                    ambiguous_diffs.append(
                        {
                            "reason": "low_vote_consistency",
                            "vreg": vr,
                            "our_reg": p,
                            "disasm_web": dw.to_summary(),
                        }
                    )
            elif dw.consistency < 0.75 and len(dw.retail_votes) > 1:
                ambiguous_diffs.append(
                    {
                        "reason": "mixed_retail_votes",
                        "vreg": vr,
                        "our_reg": p,
                        "disasm_web": dw.to_summary(),
                    }
                )
            elif dw.retail_reg == p and dw.consistency >= 0.9:
                pin_targets[vr] = p

    # Keep only safe pin targets: saved webs (unique colors) and neighbors of diff_targets.
    diff_neighbors: set[int] = set()
    for vr in diff_targets:
        for nb in nodes[vr]["neighbors"]:
            root = cm.canonical_register(nodes, nb)
            if root >= cm.FIRST_VIRTUAL_REGISTER:
                diff_neighbors.add(root)
    kept_pins = {
        vr: col
        for vr, col in pin_targets.items()
        if vr not in diff_targets
        and (col >= 14 or vr in diff_neighbors or len(snap_by_color.get(col, ())) == 1)
    }
    combined_targets = {**kept_pins, **diff_targets}

    return {
        "targets": combined_targets,
        "diff_targets": diff_targets,
        "pin_targets": kept_pins,
        "vreg_to_disasm": vreg_to_disasm,
        "unmapped_diffs": unmapped_diffs,
        "ambiguous_diffs": ambiguous_diffs,
    }


# ── Reachability solver (Tier 0 static, Tier 1 exact, Tier 2 decoupled/A*) ─


def _static_impossibility_check(
    snapshot: Mapping[str, Any],
    targets: Mapping[int, int],
    cm: Any,
) -> list[dict[str, Any]]:
    """Prove static interference-graph obstructions before any permutation search."""
    reg_class = cm.register_class_name(snapshot)
    vol_pool = cm.initial_color_pool(snapshot, reg_class)
    claim_queue = cm.claim_color_queue(snapshot, reg_class)
    claim_set = set(claim_queue)
    nodes = cm.node_map(snapshot)
    simplify_set = set(snapshot["simplify_order"])
    reasons: list[dict[str, Any]] = []

    phys_color: dict[int, int] = {}
    for vr, nd in nodes.items():
        if vr < cm.FIRST_VIRTUAL_REGISTER:
            phys_color[vr] = nd.get("physical_register", vr) if nd.get("physical_register", -1) >= 0 else vr

    # Precompute canonical physical & active-virtual neighbors for each node.
    phys_nbrs: dict[int, set[int]] = {}
    virt_nbrs: dict[int, set[int]] = {}
    for vr in simplify_set:
        pn: set[int] = set()
        vn: set[int] = set()
        for nb in nodes[vr]["neighbors"]:
            root = cm.canonical_register(nodes, nb)
            if root < cm.FIRST_VIRTUAL_REGISTER:
                pn.add(phys_color.get(root, root) % 32)
            elif root in simplify_set and root != vr:
                vn.add(root)
        phys_nbrs[vr] = pn
        virt_nbrs[vr] = vn

    # Check 1: Direct physical conflict.
    for vr, target_c in sorted(targets.items()):
        if vr not in simplify_set:
            reasons.append(
                {
                    "kind": "target_absent_from_simplify",
                    "vreg": vr,
                    "target_color": target_c,
                    "detail": f"v{vr} is not in simplify_order (likely coalesced)",
                }
            )
            continue
        if target_c in phys_nbrs[vr]:
            reasons.append(
                {
                    "kind": "direct_physical_edge_conflict",
                    "vreg": vr,
                    "blocking_reg": target_c,
                    "edge": [vr, target_c],
                    "detail": (
                        f"v{vr} directly interferes with physical {_fmt_reg(reg_class, target_c)} "
                        f"in our graph; cannot receive {_fmt_reg(reg_class, target_c)} under any order"
                    ),
                }
            )

    # Check 2: Direct target-target interference with same color.
    t_list = sorted(targets.items())
    for idx_a in range(len(t_list)):
        va, ca = t_list[idx_a]
        if va not in virt_nbrs:
            continue
        for idx_b in range(idx_a + 1, len(t_list)):
            vb, cb = t_list[idx_b]
            if ca == cb and vb in virt_nbrs[va]:
                reasons.append(
                    {
                        "kind": "direct_virtual_edge_conflict",
                        "vreg_a": va,
                        "vreg_b": vb,
                        "target_color": ca,
                        "edge": [va, vb],
                        "detail": (
                            f"v{va} and v{vb} interfere with each other yet both target "
                            f"{_fmt_reg(reg_class, ca)}"
                        ),
                    }
                )

    # Check 3: Color unavailable in pool.
    for vr, target_c in sorted(targets.items()):
        if target_c not in vol_pool and target_c not in claim_set:
            reasons.append(
                {
                    "kind": "color_unavailable_in_pool",
                    "vreg": vr,
                    "target_color": target_c,
                    "detail": f"{_fmt_reg(reg_class, target_c)} is not in volatile or claim pool",
                }
            )

    # Check 4: Volatile lower-color unblockable.
    for vr, target_c in sorted(targets.items()):
        if vr not in simplify_set or target_c not in vol_pool:
            continue
        lower_vols = sorted(c for c in vol_pool if c < target_c)
        needed_from_virt = [c for c in lower_vols if c not in phys_nbrs[vr]]
        if not needed_from_virt:
            continue
        # Which virtual neighbors could possibly take each needed lower volatile?
        possible_blockers: set[int] = set()
        unblockable: list[int] = []
        for lo in needed_from_virt:
            cands = []
            for nb in virt_nbrs[vr]:
                if lo in phys_nbrs[nb]:
                    continue
                if nb in targets and targets[nb] != lo:
                    continue
                cands.append(nb)
            if not cands:
                unblockable.append(lo)
            else:
                possible_blockers.update(cands)
        if unblockable or len(possible_blockers) < len(needed_from_virt):
            missing_regs = unblockable or needed_from_virt
            missing_str = ", ".join(_fmt_reg(reg_class, c) for c in missing_regs)
            reasons.append(
                {
                    "kind": "missing_volatile_blocker_edge",
                    "vreg": vr,
                    "target_color": target_c,
                    "missing_blockers": missing_regs,
                    "detail": (
                        f"v{vr} wants {_fmt_reg(reg_class, target_c)} but cannot block lower volatile(s) "
                        f"{missing_str} (needs interference edge with {missing_str} or another web colored {missing_str})"
                    ),
                }
            )

    # Check 5: Saved color requires blocking ALL volatile colors.
    for vr, target_c in sorted(targets.items()):
        if vr not in simplify_set or target_c not in claim_set:
            continue
        missing_vols = sorted(c for c in vol_pool if c not in phys_nbrs[vr])
        if not missing_vols:
            continue
        possible_v_blockers: set[int] = set()
        unblockable_vols: list[int] = []
        for v_c in missing_vols:
            cands = [
                nb
                for nb in virt_nbrs[vr]
                if v_c not in phys_nbrs[nb] and (nb not in targets or targets[nb] == v_c)
            ]
            if not cands:
                unblockable_vols.append(v_c)
            else:
                possible_v_blockers.update(cands)
        if unblockable_vols or len(possible_v_blockers) < len(missing_vols):
            reasons.append(
                {
                    "kind": "pool_mismatch_call_liveness",
                    "vreg": vr,
                    "target_color": target_c,
                    "missing_volatiles": unblockable_vols or missing_vols,
                    "detail": (
                        f"v{vr} targets saved {_fmt_reg(reg_class, target_c)} but lacks volatile "
                        f"interference for {len(unblockable_vols or missing_vols)} volatile reg(s) "
                        f"(does not cross a call in our graph)"
                    ),
                }
            )

    # Check 6: Volatile target on a web that already has ALL volatiles physically blocked!
    for vr, target_c in sorted(targets.items()):
        if vr not in simplify_set or target_c not in vol_pool:
            continue
        if vol_pool.issubset(phys_nbrs[vr]):
            reasons.append(
                {
                    "kind": "pool_mismatch_call_liveness",
                    "vreg": vr,
                    "target_color": target_c,
                    "detail": (
                        f"v{vr} targets volatile {_fmt_reg(reg_class, target_c)} but crosses a call "
                        f"(interferes with all volatile regs in our graph)"
                    ),
                }
            )

    return reasons


def _astar_min_inversion_search(
    snapshot: Mapping[str, Any],
    order_webs: Sequence[int],
    sub_targets: Mapping[int, int],
    cm: Any,
    *,
    max_states: int = 50_000,
    timeout_seconds: float = 2.0,
) -> dict[str, Any]:
    """Pruned A*/Dijkstra search for minimum-inversion order on order_webs."""
    t0 = time.monotonic()
    nodes = cm.node_map(snapshot)
    reg_class = cm.register_class_name(snapshot)
    init_vol_mask = 0
    for c in cm.initial_color_pool(snapshot, reg_class):
        init_vol_mask |= 1 << c
    claim_queue = tuple(cm.claim_color_queue(snapshot, reg_class))
    claim_pos = {c: idx for idx, c in enumerate(claim_queue)}

    k = len(order_webs)
    web_to_idx = {w: i for i, w in enumerate(order_webs)}

    # Precompute static physical blocked bitmask & internal neighbor index mask per web.
    phys_color: dict[int, int] = {}
    for vr, nd in nodes.items():
        if vr < cm.FIRST_VIRTUAL_REGISTER:
            phys_color[vr] = nd.get("physical_register", vr) if nd.get("physical_register", -1) >= 0 else vr

    phys_block = [0] * k
    nbr_bits = [0] * k
    for i, w in enumerate(order_webs):
        pb = 0
        nb_mask = 0
        for nb in nodes[w]["neighbors"]:
            root = cm.canonical_register(nodes, nb)
            if root < cm.FIRST_VIRTUAL_REGISTER:
                pb |= 1 << (phys_color.get(root, root) % 32)
            elif root in web_to_idx and root != w:
                nb_mask |= 1 << web_to_idx[root]
        phys_block[i] = pb
        nbr_bits[i] = nb_mask

    target_by_idx: dict[int, int] = {
        web_to_idx[w]: c for w, c in sub_targets.items() if w in web_to_idx
    }

    # Precompute lowest set bit lookup for 32-bit masks using (m & -m).bit_length() - 1.
    full_mask = (1 << k) - 1
    # State in heap: (inversions, -placed_count, tie_breaker, placed_mask, color_mask, claim_idx, colors_tuple, placed_seq)
    # Use a counter for tie-breaking.
    counter = 0
    init_colors = (-1,) * k
    heap: list[tuple[int, int, int, int, int, int, tuple[int, ...], tuple[int, ...]]] = [
        (0, 0, 0, 0, init_vol_mask, 0, init_colors, ())
    ]
    # Visited deduplication: (placed_mask, color_mask, claim_idx, colors_tuple) -> best inversions
    visited: dict[tuple[int, int, int, tuple[int, ...]], int] = {
        (0, init_vol_mask, 0, init_colors): 0
    }
    states_expanded = 0

    while heap:
        if states_expanded >= max_states or (time.monotonic() - t0) > timeout_seconds:
            return {
                "found": False,
                "exhausted": False,
                "states_expanded": states_expanded,
                "best_order": None,
                "inversions": None,
            }
        inv, neg_depth, _, placed_mask, color_mask, claim_idx, colors, seq = heapq.heappop(heap)
        if placed_mask == full_mask:
            best_webs = [order_webs[i] for i in seq]
            return {
                "found": True,
                "exhausted": False,
                "states_expanded": states_expanded,
                "best_order": best_webs,
                "inversions": inv,
            }
        state_key = (placed_mask, color_mask, claim_idx, colors)
        if visited.get(state_key, 10**9) < inv:
            continue
        states_expanded += 1

        remaining_mask = full_mask ^ placed_mask
        # Try placing each remaining web i next.
        for i in range(k):
            bit_i = 1 << i
            if not (remaining_mask & bit_i):
                continue
            # Count inversions added: remaining webs j < i.
            earlier_rem = remaining_mask & (bit_i - 1)
            add_inv = earlier_rem.bit_count()

            # Compute color selected for web i.
            blocked = phys_block[i]
            nbs = nbr_bits[i] & placed_mask
            while nbs:
                lsb = nbs & -nbs
                j = lsb.bit_length() - 1
                cj = colors[j]
                if cj >= 0:
                    blocked |= 1 << (cj % 32)
                nbs ^= lsb

            cmask = color_mask
            cidx = claim_idx
            avail = cmask & ~blocked
            if not avail:
                while cidx < len(claim_queue):
                    cand = claim_queue[cidx]
                    cidx += 1
                    cbit = 1 << cand
                    if cmask & cbit:
                        continue
                    cmask |= cbit
                    avail = cmask & ~blocked
                    if avail:
                        break
            chosen = (avail & -avail).bit_length() - 1 if avail else -1

            # Pruning 1: if i is a target, chosen MUST equal target_by_idx[i].
            ti = target_by_idx.get(i)
            if ti is not None and chosen != ti:
                continue

            # Pruning 2: did choosing `chosen` permanently block an unplaced target neighbor?
            pruned = False
            if chosen >= 0:
                chosen_bit = 1 << (chosen % 32)
                unplaced_nbrs = nbr_bits[i] & (remaining_mask ^ bit_i)
                while unplaced_nbrs:
                    lsb = unplaced_nbrs & -unplaced_nbrs
                    u = lsb.bit_length() - 1
                    tu = target_by_idx.get(u)
                    if tu is not None and tu == chosen:
                        pruned = True
                        break
                    unplaced_nbrs ^= lsb
            if pruned:
                continue

            # Pruning 3: if an unplaced target wants a saved color c already in claim_queue[:cidx]
            # AND c is already in cmask, that's fine (it can still take c if unblocked),
            # EXCEPT if chosen == target_c for a neighbor (already checked above).
            # What if an unplaced target wants a saved color c, and an EARLIER saved color c_early
            # is already in cmask and NOT blocked by any physical or remaining neighbor of u?
            # Skip complex lookahead to stay 100% sound; Pruning 1 & 2 are exact.

            new_placed = placed_mask | bit_i
            new_colors = colors[:i] + (chosen,) + colors[i + 1 :]
            new_inv = inv + add_inv
            new_key = (new_placed, cmask, cidx, new_colors)
            if visited.get(new_key, 10**9) <= new_inv:
                continue
            visited[new_key] = new_inv
            counter += 1
            heapq.heappush(
                heap,
                (new_inv, neg_depth - 1, counter, new_placed, cmask, cidx, new_colors, seq + (i,)),
            )

    return {
        "found": False,
        "exhausted": True,
        "states_expanded": states_expanded,
        "best_order": None,
        "inversions": None,
    }


def _reconstruct_full_order(
    baseline_order: Sequence[int],
    subset_baseline: Sequence[int],
    subset_solved: Sequence[int],
) -> list[int]:
    """Place subset_solved back into the exact indices of subset_baseline in baseline_order."""
    slot_indices = [baseline_order.index(w) for w in subset_baseline]
    full = list(baseline_order)
    for idx, w in zip(slot_indices, subset_solved):
        full[idx] = w
    return full


def _extract_essential_inversions(
    snapshot: Mapping[str, Any],
    baseline_order: Sequence[int],
    solved_full_order: Sequence[int],
    targets: Mapping[int, int],
    cm: Any,
    nodes: Mapping[int, Mapping[str, Any]],
) -> list[dict[str, int]]:
    """Extract all inversions in solved_full_order vs baseline_order (marking essential ones)."""
    base_pos = {w: i for i, w in enumerate(baseline_order)}
    inversions: list[tuple[int, int]] = []
    for i in range(len(solved_full_order)):
        wi = solved_full_order[i]
        for j in range(i + 1, len(solved_full_order)):
            wj = solved_full_order[j]
            if base_pos[wi] > base_pos[wj]:
                inversions.append((wi, wj))
    out: list[dict[str, int]] = []
    for before_w, after_w in inversions:
        # Test whether swapping (before_w, after_w) back breaks targets.
        test_order = list(solved_full_order)
        ia = test_order.index(before_w)
        ib = test_order.index(after_w)
        test_order[ia], test_order[ib] = test_order[ib], test_order[ia]
        colors, _ = cm.replay_selection(snapshot, test_order, nodes=nodes)
        essential = not all(colors.get(r) == c for r, c in targets.items())
        out.append({"before": before_w, "after": after_w, "essential": essential})
    return out


def solve_reachability(
    before_snapshot: Mapping[str, Any],
    targets: Mapping[int, int],
    diff_targets: Mapping[int, int],
    cm: Any,
    ic: Any,
    *,
    max_exact_prefix: int = 8,
    max_bt_states: int = 50_000,
    timeout_seconds: float = 2.0,
) -> dict[str, Any]:
    """Run Tier-0 static proofs, Tier-1 exact inverse_coloring, and Tier-2 decoupled/A*."""
    nodes = cm.node_map(before_snapshot)
    reg_class = cm.register_class_name(before_snapshot)
    vol_pool = cm.initial_color_pool(before_snapshot, reg_class)
    claim_queue = cm.claim_color_queue(before_snapshot, reg_class)
    claim_set = set(claim_queue)
    baseline_order = list(before_snapshot["simplify_order"])

    # Tier 0: Static impossibility check.
    static_reasons = _static_impossibility_check(before_snapshot, targets, cm)
    if static_reasons:
        return {
            "status": "unreachable",
            "method": "static_proof",
            "blocking_reasons": static_reasons,
            "required_reversals": [],
            "best_order": None,
            "inversions": None,
        }

    # Prune dead zero-degree head webs using sister repo's inverse_coloring helper.
    pruned_head = ic.dead_head_webs(before_snapshot, dict(targets), nodes=nodes)
    active_after_head = baseline_order[len(pruned_head) :]
    head_positions = {w: i for i, w in enumerate(active_after_head)}
    min_prefix_after_head = max(head_positions[r] for r in targets) + 1

    # Tier 1: Direct call to sister repo inverse_coloring.inverse_order_search when small.
    if min_prefix_after_head <= max_exact_prefix:
        rep = ic.inverse_order_search(
            dict(before_snapshot),
            dict(targets),
            prefix_size=min_prefix_after_head,
            max_permutations=math.factorial(max_exact_prefix),
            prune_dead_head=True,
        )
        if rep["solution_count"] > 0 and rep["best_order"] is not None:
            full_order = (
                pruned_head
                + list(rep["best_order"])
                + active_after_head[min_prefix_after_head:]
            )
            verify_colors, _ = cm.replay_selection(
                before_snapshot, full_order, nodes=nodes
            )
            assert all(verify_colors.get(r) == c for r, c in targets.items())
            revs = [
                {"before": item["before"], "after": item["after"], "essential": True}
                for item in rep["required_reversals"]
            ]
            if not revs:
                revs = _extract_essential_inversions(
                    before_snapshot, baseline_order, full_order, targets, cm, nodes
                )
            return {
                "status": "order_reachable",
                "method": "exact_inverse_coloring",
                "pruned_head_webs": pruned_head,
                "prefix_size": min_prefix_after_head,
                "permutations_tested": rep["permutations_tested"],
                "solution_count": rep["solution_count"],
                "inversions": rep["best_score"]["inversions"],
                "best_order": rep["best_order"],
                "required_reversals": revs,
            }
        return {
            "status": "unreachable",
            "method": "exact_inverse_coloring_exhausted",
            "pruned_head_webs": pruned_head,
            "prefix_size": min_prefix_after_head,
            "permutations_tested": rep["permutations_tested"],
            "blocking_reasons": [
                {
                    "kind": "fixed_graph_order_exhausted",
                    "detail": (
                        f"0 solutions in all {rep['permutations_tested']} permutations "
                        f"of {min_prefix_after_head} active prefix webs on the fixed graph"
                    ),
                }
            ],
            "required_reversals": [],
            "best_order": None,
            "inversions": None,
        }

    # Tier 2: Sound reductions (interior dead zero-degree webs + saved/volatile decoupling).
    referenced_roots: set[int] = set()
    for nd in nodes.values():
        for nb in nd["neighbors"]:
            referenced_roots.add(cm.canonical_register(nodes, nb))

    live_order = [
        w
        for w in baseline_order
        if (w in targets) or bool(nodes[w]["neighbors"]) or (w in referenced_roots)
    ]

    # Classify webs as volatile-safe vs call-crossing.
    phys_color = {
        vr: (nd.get("physical_register", vr) if nd.get("physical_register", -1) >= 0 else vr)
        for vr, nd in nodes.items()
        if vr < cm.FIRST_VIRTUAL_REGISTER
    }
    phys_nbrs: dict[int, set[int]] = {}
    virt_nbrs: dict[int, set[int]] = {}
    live_set = set(live_order)
    for w in live_order:
        pn: set[int] = set()
        vn: set[int] = set()
        for nb in nodes[w]["neighbors"]:
            root = cm.canonical_register(nodes, nb)
            if root < cm.FIRST_VIRTUAL_REGISTER:
                pn.add(phys_color.get(root, root) % 32)
            elif root in live_set and root != w:
                vn.add(root)
        phys_nbrs[w] = pn
        virt_nbrs[w] = vn

    def is_volatile_safe(w: int) -> bool:
        return len(vol_pool - phys_nbrs[w]) > len(virt_nbrs[w])

    def is_call_crossing(w: int) -> bool:
        return vol_pool.issubset(phys_nbrs[w])

    # Reduction A: Pure saved-pool diff (all diff targets are saved & call-crossing).
    reduced_webs: list[int] | None = None
    reduction_kind = "live_prefix"
    if all(
        (c in claim_set and is_call_crossing(v)) for v, c in diff_targets.items()
    ):
        saved_cohort = [w for w in live_order if not is_volatile_safe(w)]
        if set(diff_targets).issubset(saved_cohort):
            reduced_webs = saved_cohort
            reduction_kind = "saved_cohort_decoupled"
    # Reduction B: Pure volatile-pool diff (all diff targets are volatile & non-call-crossing).
    elif all(
        (c in vol_pool and not is_call_crossing(v)) for v, c in diff_targets.items()
    ):
        # Connected components in the non-call-crossing virtual graph containing diff_targets.
        non_cc = {w for w in live_order if not is_call_crossing(w)}
        comp: set[int] = set()
        stack = list(diff_targets.keys())
        while stack:
            cur = stack.pop()
            if cur in comp:
                continue
            comp.add(cur)
            for nb in virt_nbrs[cur]:
                if nb in non_cc and nb not in comp:
                    stack.append(nb)
        # Sound only if every web in comp is volatile-safe (so none can interact via save_cursor)
        # OR comp contains all non-volatile-safe webs.
        if all(is_volatile_safe(w) for w in comp):
            reduced_webs = [w for w in live_order if w in comp]
            reduction_kind = "volatile_component_decoupled"

    if reduced_webs is None:
        last_t = max(live_order.index(r) for r in targets)
        reduced_webs = live_order[: last_t + 1]
        reduction_kind = "live_prefix"

    sub_targets = {v: c for v, c in targets.items() if v in set(reduced_webs)}
    # Trim trailing non-target webs from reduced_webs (webs colored after all sub_targets).
    if sub_targets:
        last_sub = max(reduced_webs.index(r) for r in sub_targets)
        reduced_webs = reduced_webs[: last_sub + 1]

    # Exact permutation search if reduced_webs <= max_exact_prefix!
    if len(reduced_webs) <= max_exact_prefix:
        solution_count = 0
        best_perm = None
        best_score = None
        always_before: set[tuple[int, int]] | None = None
        for perm in itertools.permutations(reduced_webs):
            colors, _ = cm.replay_selection(before_snapshot, perm, nodes=nodes)
            if not all(colors.get(r) == c for r, c in sub_targets.items()):
                continue
            solution_count += 1
            sc = ic.order_score(perm, reduced_webs)
            if best_score is None or sc < best_score:
                best_score = sc
                best_perm = perm
            prec = {
                (left, right)
                for li, left in enumerate(perm)
                for right in perm[li + 1 :]
            }
            if always_before is None:
                always_before = prec
            else:
                always_before &= prec

        if solution_count > 0 and best_perm is not None:
            full_order = _reconstruct_full_order(
                baseline_order, reduced_webs, best_perm
            )
            verify_colors, _ = cm.replay_selection(
                before_snapshot, full_order, nodes=nodes
            )
            if all(verify_colors.get(r) == c for r, c in targets.items()):
                base_pos = {w: i for i, w in enumerate(reduced_webs)}
                revs = [
                    {"before": left, "after": right, "essential": True}
                    for left, right in sorted(always_before or set())
                    if base_pos[left] > base_pos[right]
                ]
                if not revs:
                    revs = _extract_essential_inversions(
                        before_snapshot, reduced_webs, list(best_perm), sub_targets, cm, nodes
                    )
                return {
                    "status": "order_reachable",
                    "method": f"exact_{reduction_kind}",
                    "pruned_head_webs": pruned_head,
                    "reduced_size": len(reduced_webs),
                    "permutations_tested": math.factorial(len(reduced_webs)),
                    "solution_count": solution_count,
                    "inversions": best_score[0],
                    "best_order": list(best_perm),
                    "required_reversals": revs,
                }
        else:
            return {
                "status": "unreachable",
                "method": f"exact_{reduction_kind}_exhausted",
                "pruned_head_webs": pruned_head,
                "reduced_size": len(reduced_webs),
                "permutations_tested": math.factorial(len(reduced_webs)),
                "blocking_reasons": [
                    {
                        "kind": "fixed_graph_order_exhausted",
                        "detail": (
                            f"0 solutions in all {math.factorial(len(reduced_webs))} permutations "
                            f"of {len(reduced_webs)} {reduction_kind} webs on the fixed graph"
                        ),
                    }
                ],
                "required_reversals": [],
                "best_order": None,
                "inversions": None,
            }

    # Otherwise, run pruned A* min-inversion search on reduced_webs!
    astar = _astar_min_inversion_search(
        before_snapshot,
        reduced_webs,
        sub_targets,
        cm,
        max_states=max_bt_states,
        timeout_seconds=timeout_seconds,
    )
    if astar["found"] and astar["best_order"] is not None:
        full_order = _reconstruct_full_order(
            baseline_order, reduced_webs, astar["best_order"]
        )
        verify_colors, _ = cm.replay_selection(
            before_snapshot, full_order, nodes=nodes
        )
        if all(verify_colors.get(r) == c for r, c in targets.items()):
            revs = _extract_essential_inversions(
                before_snapshot, reduced_webs, astar["best_order"], sub_targets, cm, nodes
            )
            return {
                "status": "order_reachable",
                "method": f"astar_{reduction_kind}",
                "pruned_head_webs": pruned_head,
                "reduced_size": len(reduced_webs),
                "states_expanded": astar["states_expanded"],
                "inversions": astar["inversions"],
                "best_order": astar["best_order"],
                "required_reversals": revs,
            }
        # Reconstructed order broke an outside pinned target; retry A* on full live_prefix.
        if reduction_kind != "live_prefix":
            last_t = max(live_order.index(r) for r in targets)
            full_live = live_order[: last_t + 1]
            astar2 = _astar_min_inversion_search(
                before_snapshot,
                full_live,
                targets,
                cm,
                max_states=max_bt_states,
                timeout_seconds=timeout_seconds,
            )
            if astar2["found"] and astar2["best_order"] is not None:
                full_order2 = _reconstruct_full_order(
                    baseline_order, full_live, astar2["best_order"]
                )
                vc2, _ = cm.replay_selection(before_snapshot, full_order2, nodes=nodes)
                if all(vc2.get(r) == c for r, c in targets.items()):
                    revs2 = _extract_essential_inversions(
                        before_snapshot, full_live, astar2["best_order"], targets, cm, nodes
                    )
                    return {
                        "status": "order_reachable",
                        "method": "astar_live_prefix",
                        "pruned_head_webs": pruned_head,
                        "reduced_size": len(full_live),
                        "states_expanded": astar2["states_expanded"],
                        "inversions": astar2["inversions"],
                        "best_order": astar2["best_order"],
                        "required_reversals": revs2,
                    }

    if astar["exhausted"]:
        return {
            "status": "unreachable",
            "method": f"astar_{reduction_kind}_exhausted",
            "pruned_head_webs": pruned_head,
            "reduced_size": len(reduced_webs),
            "states_expanded": astar["states_expanded"],
            "blocking_reasons": [
                {
                    "kind": "fixed_graph_order_exhausted",
                    "detail": (
                        f"Pruned search exhausted all {astar['states_expanded']} reachable states "
                        f"over {len(reduced_webs)} {reduction_kind} webs with 0 solutions"
                    ),
                }
            ],
            "required_reversals": [],
            "best_order": None,
            "inversions": None,
        }

    return {
        "status": "search_limit_exceeded",
        "method": f"astar_{reduction_kind}_timeout",
        "pruned_head_webs": pruned_head,
        "reduced_size": len(reduced_webs),
        "states_expanded": astar["states_expanded"],
        "blocking_reasons": [],
        "required_reversals": [],
        "best_order": None,
        "inversions": None,
    }


# ── Role tagging, pattern aggregation & actionable source hints ────────────


def describe_vreg(
    vr: int,
    node: Mapping[str, Any],
    dw: DisasmWeb | None,
    reg_class: str,
    target_color: int | None,
    available_colors: int,
) -> dict[str, Any]:
    obj_hex = node.get("object", "0x00000000")
    obj_int = int(obj_hex, 16) if isinstance(obj_hex, str) else 0
    obj_name = node.get("object_name")
    our_color = node.get("physical_register", -1)
    degree = node.get("degree", len(node.get("neighbors", ())))

    if obj_name and obj_name.startswith("@"):
        role = "compiler_temp_obj"
    elif dw is not None and dw.is_entry_param:
        role = "param_copy"
    elif dw is not None and dw.is_call_result and obj_int != 0:
        role = "call_result_local"
    elif dw is not None and dw.is_call_result:
        role = "call_result_temp"
    elif dw is not None and dw.is_constant_init:
        role = "const_temp"
    elif dw is not None and dw.is_loop_carried and dw.uses_as_base:
        role = "loop_base_ptr"
    elif dw is not None and dw.is_loop_carried:
        role = "loop_counter"
    elif obj_int != 0:
        role = "named_local"
    else:
        role = "ir_temp"

    label_parts = [f"v{vr}"]
    if obj_name:
        label_parts.append(obj_name)
    elif obj_int != 0:
        label_parts.append(f"obj:{obj_hex}")
    else:
        label_parts.append(role)
    if dw is not None and dw.def_asms and not obj_name:
        label_parts.append(f"[{dw.def_asms[0]}]")
    color_str = _fmt_reg(reg_class, our_color) if our_color >= 0 else "?"
    if target_color is not None and target_color != our_color:
        color_str = f"{color_str}->{_fmt_reg(reg_class, target_color)}"

    return {
        "vreg": vr,
        "label": f"{label_parts[0]} ({', '.join(label_parts[1:])}, {color_str})",
        "role": role,
        "object": obj_hex,
        "object_int": obj_int,
        "object_name": obj_name,
        "our_color": our_color,
        "target_color": target_color,
        "degree": degree,
        "high_degree": degree >= available_colors,
        "flags": node.get("flags", 0),
        "disasm": dw.to_summary() if dw is not None else None,
    }


def classify_inversion_pattern(
    reg_class: str,
    reversals_annotated: Sequence[dict[str, Any]],
    targets: Mapping[int, int],
    diff_targets: Mapping[int, int],
) -> tuple[str, str, str]:
    """Return (pattern_slug, pattern_description, suggested_source_change)."""
    if not reversals_annotated:
        return (
            "other_order_reachable",
            "Order-reachable without explicit pairwise reversal",
            "Reorder expression/local definitions to shift vreg birth order.",
        )

    essential = [r for r in reversals_annotated if r.get("essential", True)] or list(reversals_annotated)
    primary = essential[0]
    a = primary["before"]  # must be colored BEFORE b (so a must be born LATER than b)
    b = primary["after"]   # currently colored before a (born later than a in our build)

    is_saved = any(
        (c >= 14) or (a["our_color"] >= 14) or (b["our_color"] >= 14)
        for c in diff_targets.values()
    )
    involves_r0 = (
        reg_class == "gpr"
        and any(
            c == 0 or info["our_color"] == 0
            for info in (a, b)
            for c in (info["target_color"],)
        )
    )

    # Check high-degree simplify survivor first.
    if a["high_degree"] or b["high_degree"]:
        hi = b if b["high_degree"] else a
        lo = a if b["high_degree"] else b
        return (
            "high_degree_simplify_survivor",
            "High-degree web (deg >= K) survives simplify pass 1 ahead of birth order",
            (
                f"{hi['label']} has deg={hi['degree']} >= K and survives simplify pass 1; "
                f"reduce live-range overlap around {hi['label']} or widen {lo['label']}'s overlap "
                f"rather than reordering declarations."
            ),
        )

    # FPR patterns.
    if reg_class == "fpr":
        if is_saved:
            return (
                "fpr_saved_birth_order",
                "Callee-saved FPR local / hoisted float constant birth order",
                (
                    f"Mint {a['label']} later than {b['label']} (move first definition/constant "
                    f"materialization of {a['label']} after {b['label']})."
                ),
            )
        return (
            "fpr_volatile_eval_order",
            "Volatile FPR subexpression evaluation order",
            (
                f"Swap FP subexpression evaluation order so {a['label']} is evaluated/minted "
                f"after {b['label']}."
            ),
        )

    # Saved-band rotation (>= 2 essential inversions among 3+ saved webs).
    if is_saved and len(essential) >= 2:
        involved_vregs = {r["before"]["vreg"] for r in essential} | {r["after"]["vreg"] for r in essential}
        if len(involved_vregs) >= 3:
            roles = {r["before"]["role"] for r in essential} | {r["after"]["role"] for r in essential}
            if "compiler_temp_obj" in roles:
                return (
                    "saved_band_rotation_with_temp_obj",
                    "Multi-web saved-GPR band rotation involving compiler temp object (@NNNN / inline/new)",
                    (
                        f"Reconstruct original inline/ctor/temp-object boundary so {a['label']} is minted "
                        f"after {b['label']} (rotation across {len(involved_vregs)} saved webs)."
                    ),
                )
            return (
                "saved_band_rotation",
                "Multi-web saved-GPR band rotation (3+ saved webs)",
                (
                    f"Reorder local definitions/initializations across {len(involved_vregs)} saved webs "
                    f"so {a['label']} is minted after {b['label']}."
                ),
            )

    # Saved GPR pair patterns.
    if is_saved:
        roles = {a["role"], b["role"]}
        if "compiler_temp_obj" in roles:
            temp_w = a if a["role"] == "compiler_temp_obj" else b
            other_w = b if temp_w is a else a
            return (
                "saved_inline_or_new_temp_obj_vs_local",
                "Inline / `new` / compiler-synthesized temp object (@NNNN) inverted against local/param",
                (
                    f"{temp_w['label']} is a compiler-synthesized @-object (`new`/inline/return temp) "
                    f"inverted against {other_w['label']}; recover the original inline/ctor/temporary "
                    f"shape so {a['label']} is minted after {b['label']}."
                ),
            )
        if "param_copy" in roles:
            pc = a if a["role"] == "param_copy" else b
            other = b if pc is a else a
            return (
                "saved_param_copy_vs_local_or_temp",
                "Saved entry parameter copy inverted against local variable or temp",
                (
                    f"Param copy {pc['label']} is inverted against {other['label']}; "
                    f"ensure {a['label']} is first defined/materialized after {b['label']} "
                    f"(check inline wrapper or parameter-to-local staging)."
                ),
            )
        if "const_temp" in roles or "loop_counter" in roles or "loop_base_ptr" in roles:
            return (
                "saved_loop_var_vs_hoisted_const_or_temp",
                "Loop counter / base pointer inverted against hoisted constant or address temp",
                (
                    f"Restructure loop init/indexing so {a['label']} is minted after {b['label']} "
                    f"(e.g. pointer vs index form, or hoisted constant first-use order)."
                ),
            )
        if "call_result_local" in roles or "call_result_temp" in roles:
            return (
                "saved_call_result_vs_local_or_temp",
                "Call return value saved to rSaved inverted against another local/temp",
                (
                    f"Reorder initialization or inline boundary around the call so {a['label']} "
                    f"is defined after {b['label']}."
                ),
            )
        if a["role"] == "named_local" and b["role"] == "named_local":
            if a["object_int"] and b["object_int"] and a["object_int"] > b["object_int"]:
                return (
                    "saved_named_locals_def_vs_decl_order",
                    "Two named locals inverted where def order differs from declaration order",
                    (
                        f"{a['label']} has higher Object* than {b['label']} yet lower vreg "
                        f"(vreg follows first-def, not decl); delay first assignment/init of "
                        f"{a['label']} until after {b['label']}."
                    ),
                )
            return (
                "saved_named_locals_birth_order",
                "Two named locals in saved pool inverted (birth/definition order)",
                (
                    f"Reorder declaration and first initialization so {a['label']} is defined "
                    f"after {b['label']}."
                ),
            )
        return (
            "saved_temp_vs_local_or_temp",
            "Saved-pool IR temporary inverted against local or another temporary",
            (
                f"Change expression/hoisting order so {a['label']} is materialized after {b['label']}."
            ),
        )

    # Volatile GPR patterns.
    if involves_r0:
        return (
            "volatile_r0_base_vs_nonbase",
            "Volatile GPR swap involving r0 (base-register exclusion + birth order)",
            (
                f"Reorder expression evaluation / constant CSE first-use so {a['label']} "
                f"is minted after {b['label']} (r0 cannot hold a base pointer)."
            ),
        )

    roles = {a["role"], b["role"]}
    a_named = a["object_int"] != 0 and a["role"] != "compiler_temp_obj"
    b_named = b["object_int"] != 0 and b["role"] != "compiler_temp_obj"
    if "compiler_temp_obj" in roles:
        return (
            "volatile_compiler_temp_obj_order",
            "Volatile compiler-synthesized temp object (@NNNN / inline/struct temp) birth order",
            (
                f"Adjust inline/temporary evaluation order so {a['label']} is minted "
                f"after {b['label']}."
            ),
        )
    if a_named and b_named:
        return (
            "volatile_named_locals_order",
            "Two volatile named locals inverted (first-def / loop-init order)",
            (
                f"Reorder first definition/initialization so {a['label']} is minted "
                f"after {b['label']}."
            ),
        )
    if a_named or b_named or "named_local" in roles or "param_copy" in roles:
        return (
            "volatile_local_vs_temp_order",
            "Volatile named local/param inverted against volatile temporary",
            (
                f"Reorder subexpression / local-use evaluation so {a['label']} is minted "
                f"after {b['label']}."
            ),
        )

    return (
        "volatile_eval_order_temp_vs_temp",
        "Volatile GPR subexpression evaluation order (r3-r12 temps)",
        (
            f"Swap subexpression / call-argument evaluation order so {a['label']} is evaluated "
            f"after {b['label']}."
        ),
    )


# ── TU capture & per-function pipeline ─────────────────────────────────────


def unit_slug(unit: str) -> str:
    return unit.replace("/", "__").replace("\\", "__")


def capture_unit_in_docker(
    *,
    compile_unit: rc_cap.CompileUnit,
    tu_cache_dir: Path,
    repo_root: Path,
    sister_repo: Path,
    compiler_path: Path,
    image: str,
    platform: str,
    timeout: int,
    resume: bool,
    retry_failed: bool = False,
) -> dict[str, Any]:
    """Capture all GPR/FPR snapshots + compiled out.o for one Wii/1.1 TU."""
    tu_dir = tu_cache_dir / unit_slug(compile_unit.unit)
    marker_path = tu_dir / "tu_capture_done.json"
    manifest_path = tu_dir / "snapshots" / "manifest.json"
    out_o_path = tu_dir / "out.o"

    if resume and marker_path.is_file():
        meta = json.loads(marker_path.read_text(encoding="utf-8"))
        if meta.get("returncode") == 0 and manifest_path.is_file() and out_o_path.is_file():
            meta["cached"] = True
            return meta
        if not retry_failed and meta.get("returncode", 0) != 0:
            meta["cached"] = True
            return meta

    if tu_dir.exists():
        shutil.rmtree(tu_dir)
    tu_dir.mkdir(parents=True, exist_ok=True)

    cmd = rc_cap.build_docker_command(
        compile_unit=compile_unit,
        symbol=None,  # capture every function in the TU in one compile
        repo_root=repo_root,
        sister_repo=sister_repo,
        compiler_path=compiler_path,
        work_output_dir=tu_dir,
        image=image,
        platform=platform,
        classes="gpr,fpr",
    )
    t0 = time.monotonic()
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
        rc = proc.returncode
        stderr_tail = (proc.stderr or "")[-1500:]
        stdout_tail = (proc.stdout or "")[-500:]
    except subprocess.TimeoutExpired:
        rc = 124
        stderr_tail = f"timeout after {timeout}s"
        stdout_tail = ""
    elapsed = round(time.monotonic() - t0, 3)

    meta = {
        "unit": compile_unit.unit,
        "source": compile_unit.source,
        "returncode": rc,
        "elapsed_seconds": elapsed,
        "out_o_exists": out_o_path.is_file(),
        "manifest_exists": manifest_path.is_file(),
        "stderr_tail": stderr_tail,
        "stdout_tail": stdout_tail,
        "cached": False,
    }
    marker_path.write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")
    return meta


def find_manifest_function(
    manifest: Mapping[str, Any], symbol: str
) -> dict[str, Any] | None:
    """Find a function entry in manifest.json matching symbol."""
    exact: list[dict[str, Any]] = []
    fallback: list[dict[str, Any]] = []
    for fn in manifest.get("functions", []):
        if not fn.get("captured"):
            continue
        ident = fn.get("function_identity") or {}
        if symbol in (ident.get("mangled_name"), ident.get("name")):
            exact.append(fn)
        elif symbol == ident.get("base_name") or (
            ident.get("base_name") and symbol.startswith(ident["base_name"] + "__")
        ):
            fallback.append(fn)
    if len(exact) == 1:
        return exact[0]
    if len(exact) > 1:
        return exact[-1]
    if len(fallback) == 1:
        return fallback[0]
    return None


def analyze_captured_function(
    *,
    row: Mapping[str, str],
    r_insns: Sequence[rcls.Insn],
    d_insns: Sequence[rcls.Insn],
    manifest_fn: Mapping[str, Any],
    snap_dir: Path,
    cm: Any,
    ic: Any,
) -> dict[str, Any]:
    """Full end-to-end analysis for one captured function (offline-testable)."""
    base_rec: dict[str, Any] = {
        "unit": row["unit"],
        "symbol": row["symbol"],
        "rule": row["rule"],
        "confidence": row.get("confidence", ""),
        "size": int(row["size"]) if row.get("size", "").isdigit() else 0,
        "tsv_pct": row.get("pct", ""),
        "tsv_reg_pairs": row.get("reg_pairs", ""),
    }

    # Check if already identical now!
    if len(r_insns) == len(d_insns) and all(
        r.word == d.word or (
            r.non_reg_sig == d.non_reg_sig
            and r.reg_fields == d.reg_fields
            and rcls._reloc_benign_same(r.reloc, d.reloc)
        )
        for r, d in zip(r_insns, d_insns)
    ):
        return {
            **base_rec,
            "class": "already_matched",
            "top_class": "c",
            "sub_class": "already_matched",
            "replay_exact": True,
            "detail": "Container build already matches retail 100% (no remaining register diff).",
        }

    # Align instructions retail vs our container build.
    opcodes = rcls._align_instructions(r_insns, d_insns)
    _, pairs = rcls._build_index_maps(opcodes, len(r_insns), len(d_insns))
    n_ins_del = sum(
        (i2 - i1) + (j2 - j1)
        for tag, i1, i2, j1, j2 in opcodes
        if tag in ("insert", "delete")
    )

    diff_classes: Counter[str] = Counter()
    n_comm_only = 0
    n_non_reg_diff = 0
    n_reg_diff_insns = 0
    for ri, di in pairs:
        r, d = r_insns[ri], d_insns[di]
        if r.word == d.word:
            continue
        if r.non_reg_sig == d.non_reg_sig and r.reg_fields == d.reg_fields and rcls._reloc_benign_same(r.reloc, d.reloc):
            continue
        if rcls._is_commutative_operand_swap(r, d):
            n_comm_only += 1
            continue
        if r.opcode != d.opcode or r.non_reg_sig != d.non_reg_sig or len(r.reg_fields) != len(d.reg_fields):
            n_non_reg_diff += 1
            continue
        saw_reg = False
        for (c1, v1), (c2, v2) in zip(r.reg_fields, d.reg_fields):
            if c1 == c2 and v1 != v2 and c1 in ("gpr", "fpr"):
                diff_classes[c1] += 1
                saw_reg = True
        if saw_reg:
            n_reg_diff_insns += 1
        else:
            n_non_reg_diff += 1

    # Check R1 pure commutative operand swap!
    if n_ins_del == 0 and n_non_reg_diff == 0 and n_reg_diff_insns == 0 and n_comm_only > 0:
        return {
            **base_rec,
            "class": "r1_commutative_only",
            "top_class": "c",
            "sub_class": "r1_commutative_only",
            "replay_exact": True,
            "n_commutative_swaps": n_comm_only,
            "detail": (
                f"Zero register-color diffs; only {n_comm_only} commutative instruction(s) "
                f"have swapped source operands (R1 operand order)."
            ),
        }

    # Check if structural diff prevents register-only analysis (e.g. X_not_pure_regalloc).
    if not diff_classes and (n_ins_del > 0 or n_non_reg_diff > 0):
        return {
            **base_rec,
            "class": "structural_non_regalloc",
            "top_class": "c",
            "sub_class": "structural_non_regalloc",
            "replay_exact": True,
            "n_insert_delete": n_ins_del,
            "n_non_reg_diff": n_non_reg_diff,
            "detail": (
                f"No clean register-only diffs (ins/del={n_ins_del}, non_reg={n_non_reg_diff}); "
                f"not a pure regalloc residual."
            ),
        }

    # Choose register class(es) to analyze (most differing class first).
    classes_to_check = [cls for cls, _ in diff_classes.most_common()]
    per_class_results: dict[str, Any] = {}
    all_replay_exact = True
    any_replay_mismatch = False

    for reg_class in classes_to_check:
        snaps = [
            s
            for s in manifest_fn.get("snapshots", [])
            if s.get("register_class") == reg_class and s.get("before") and s.get("after")
        ]
        if not snaps:
            per_class_results[reg_class] = {
                "status": "missing_snapshot",
                "detail": f"No captured {reg_class} snapshot in manifest.",
            }
            continue
        final_snap = snaps[-1]
        before = json.loads((snap_dir / final_snap["before"]).read_text(encoding="utf-8"))
        after = json.loads((snap_dir / final_snap["after"]).read_text(encoding="utf-8"))

        # Exact replay check!
        sel_colors, _ = cm.replay_selection(before, before["simplify_order"])
        sel_val = cm.validate_colors(before, after, sel_colors)
        sim = cm.replay_simplify(before)
        sim_order_exact = sim["simplify_order"] == before["simplify_order"]
        sim_val = cm.validate_colors(before, after, sim["colors"])
        select_exact = len(sel_val["mismatches"]) == 0
        full_exact = select_exact and sim_order_exact and len(sim_val["mismatches"]) == 0
        if not select_exact:
            all_replay_exact = False
            any_replay_mismatch = True
            paired_nodes = [
                n["virtual_register"]
                for n in before["nodes"]
                if n.get("flags", 0) & 0x200
            ]
            per_class_results[reg_class] = {
                "status": "replay_mismatch",
                "attempts": len(snaps),
                "select_succeeded": after.get("select_succeeded"),
                "select_replay": sel_val,
                "simplify_order_exact": sim_order_exact,
                "paired_flag_0x200_vregs": paired_nodes,
                "save_cursor": before.get("save_cursor"),
                "available_colors": before.get("available_colors"),
            }
            continue

        # Map retail registers to our captured webs.
        d_webs = extract_disasm_webs(d_insns, r_insns, pairs, reg_class)
        mapping = map_disasm_webs_to_snapshot(after, d_webs, cm)
        targets = mapping["targets"]
        diff_targets = mapping["diff_targets"]

        if not diff_targets:
            # All diffs were on unmapped/precolored physical registers or ambiguous webs!
            if mapping["unmapped_diffs"]:
                per_class_results[reg_class] = {
                    "status": "unreachable",
                    "method": "precolored_or_coalesced_physical_diff",
                    "attempts": len(snaps),
                    "select_replay_exact": select_exact,
                    "simplify_order_exact": sim_order_exact,
                    "full_replay_exact": full_exact,
                    "blocking_reasons": [
                        {
                            "kind": "precolored_or_coalesced_reg_diff",
                            "our_reg": u["our_reg"],
                            "retail_reg": u["retail_reg"],
                            "detail": (
                                f"Diff on {_fmt_reg(reg_class, u['our_reg'])}->{_fmt_reg(reg_class, u['retail_reg'])} "
                                f"has no active virtual web in simplify_order (precolored ABI/coalesced reg); "
                                f"interference/coalescing graph must change"
                            ),
                        }
                        for u in mapping["unmapped_diffs"][:5]
                    ],
                    "unmapped_diffs": mapping["unmapped_diffs"][:5],
                    "ambiguous_diffs": mapping["ambiguous_diffs"][:5],
                }
            else:
                per_class_results[reg_class] = {
                    "status": "ambiguous_web_mapping",
                    "attempts": len(snaps),
                    "select_replay_exact": select_exact,
                    "simplify_order_exact": sim_order_exact,
                    "full_replay_exact": full_exact,
                    "ambiguous_diffs": mapping["ambiguous_diffs"][:5],
                    "detail": "Register diffs could not be unambiguously mapped to snapshot webs.",
                }
            continue

        # Run reachability solver!
        sol = solve_reachability(before, targets, diff_targets, cm, ic)

        # Annotate vregs in targets & reversals with node.object + object_name + disasm!
        nodes_by_vr = {n["virtual_register"]: n for n in after["nodes"]}
        v2d = mapping["vreg_to_disasm"]
        avail_k = before.get("available_colors", 29)
        target_details = [
            describe_vreg(vr, nodes_by_vr[vr], v2d.get(vr), reg_class, tc, avail_k)
            for vr, tc in sorted(diff_targets.items())
            if vr in nodes_by_vr
        ]

        revs_annotated = []
        for rev in sol.get("required_reversals", []):
            va, vb = rev["before"], rev["after"]
            if va in nodes_by_vr and vb in nodes_by_vr:
                revs_annotated.append(
                    {
                        "before": describe_vreg(
                            va, nodes_by_vr[va], v2d.get(va), reg_class, targets.get(va), avail_k
                        ),
                        "after": describe_vreg(
                            vb, nodes_by_vr[vb], v2d.get(vb), reg_class, targets.get(vb), avail_k
                        ),
                        "essential": rev.get("essential", True),
                    }
                )

        pattern_slug = None
        pattern_desc = None
        suggested_change = None
        if sol["status"] == "order_reachable":
            pattern_slug, pattern_desc, suggested_change = classify_inversion_pattern(
                reg_class, revs_annotated, targets, diff_targets
            )
            # Note if there were ALSO unmapped physical diffs (e.g. a coalesced reg changed too).
            if mapping["unmapped_diffs"]:
                # Partial: virtual webs are order-reachable, but a precolored/coalesced reg also differs.
                pass

        # Annotate blocking reasons with vreg labels for class (b).
        blocking_annotated = []
        for br in sol.get("blocking_reasons", []):
            item = dict(br)
            if "vreg" in br and br["vreg"] in nodes_by_vr:
                item["vreg_info"] = describe_vreg(
                    br["vreg"],
                    nodes_by_vr[br["vreg"]],
                    v2d.get(br["vreg"]),
                    reg_class,
                    targets.get(br["vreg"]),
                    avail_k,
                )
            blocking_annotated.append(item)

        per_class_results[reg_class] = {
            "status": sol["status"],
            "method": sol.get("method"),
            "attempts": len(snaps),
            "select_replay_exact": select_exact,
            "simplify_order_exact": sim_order_exact,
            "full_replay_exact": full_exact,
            "available_colors": avail_k,
            "save_cursor": before.get("save_cursor"),
            "active_webs": len(before["simplify_order"]),
            "diff_targets": {str(k): v for k, v in sorted(diff_targets.items())},
            "pinned_targets_count": len(mapping["pin_targets"]),
            "target_details": target_details,
            "inversions": sol.get("inversions"),
            "required_reversals": revs_annotated,
            "blocking_reasons": blocking_annotated,
            "pattern": pattern_slug,
            "pattern_description": pattern_desc,
            "suggested_change": suggested_change,
            "unmapped_diffs_count": len(mapping["unmapped_diffs"]),
            "ambiguous_diffs_count": len(mapping["ambiguous_diffs"]),
        }

    # Aggregate across analyzed register classes into overall class (a / b / c).
    statuses = [r["status"] for r in per_class_results.values()]
    primary_cls = classes_to_check[0]
    primary_res = per_class_results[primary_cls]

    if any_replay_mismatch:
        top_class, sub_class = "c", "replay_mismatch"
    elif "missing_snapshot" in statuses:
        top_class, sub_class = "c", "missing_snapshot"
    elif "unreachable" in statuses:
        top_class, sub_class = "b", "unreachable_by_order"
    elif all(s == "order_reachable" for s in statuses):
        top_class, sub_class = "a", "order_reachable"
    elif "search_limit_exceeded" in statuses:
        top_class, sub_class = "c", "search_limit_exceeded"
    elif "ambiguous_web_mapping" in statuses:
        top_class, sub_class = "c", "ambiguous_web_mapping"
    else:
        top_class, sub_class = "c", "other"

    return {
        **base_rec,
        "class": sub_class,
        "top_class": top_class,
        "sub_class": sub_class,
        "replay_exact": all_replay_exact,
        "primary_reg_class": primary_cls,
        "n_insert_delete": n_ins_del,
        "n_non_reg_diff": n_non_reg_diff,
        "n_comm_only": n_comm_only,
        "pattern": primary_res.get("pattern") if top_class == "a" else None,
        "suggested_change": primary_res.get("suggested_change") if top_class == "a" else None,
        "per_class": per_class_results,
    }


# ── Summary markdown generator ─────────────────────────────────────────────


_MECHANICAL_ASSESSMENT: dict[str, tuple[str, str]] = {
    "saved_named_locals_birth_order": (
        "semi-mechanical",
        "Declaration/first-init swap of two named locals; converter can propose swap and verify with hexdiff",
    ),
    "volatile_eval_order_temp_vs_temp": (
        "semi-mechanical",
        "Commutative/independent LHS<->RHS or arg eval swap; often mechanical when side-effect-free",
    ),
    "fpr_volatile_eval_order": (
        "semi-mechanical",
        "Commutative FP operand/subexpression order swap; mechanical when algebraically safe",
    ),
    "volatile_r0_base_vs_nonbase": (
        "per-function agent",
        "Depends on base-register exclusion and CSE constant first-use; needs semantic check",
    ),
    "saved_inline_or_new_temp_obj_vs_local": (
        "per-function agent",
        "Requires recovering the original inline/ctor/`new` temporary boundary",
    ),
    "saved_param_copy_vs_local_or_temp": (
        "per-function agent",
        "Usually stems from inline callee boundary or parameter-staging structure",
    ),
    "saved_loop_var_vs_hoisted_const_or_temp": (
        "per-function agent",
        "Depends on loop induction form (pointer vs index) and constant hoisting",
    ),
    "saved_call_result_vs_local_or_temp": (
        "per-function agent",
        "Requires reordering around call/inline boundary without changing side effects",
    ),
    "saved_named_locals_def_vs_decl_order": (
        "per-function agent",
        "Declaration reorder has no effect; must move first definition/init site",
    ),
    "saved_band_rotation": (
        "per-function agent",
        "Multi-web saved rotation (3+ locals/inlines); needs holistic function restructuring",
    ),
    "saved_band_rotation_with_temp_obj": (
        "per-function agent",
        "Multi-web saved rotation with @-temp objects; needs inline/ctor recovery",
    ),
    "high_degree_simplify_survivor": (
        "per-function agent",
        "Driven by degree >= K pressure rather than birth order; needs liveness/pressure edit",
    ),
    "saved_temp_vs_local_or_temp": (
        "per-function agent",
        "Compiler IR temporary birth order; requires construct-level rewrite",
    ),
    "volatile_local_vs_temp_order": (
        "per-function agent",
        "Local vs expression temp birth order; needs side-effect check",
    ),
    "volatile_named_locals_order": (
        "semi-mechanical",
        "Two volatile named locals inverted; reorder first definition/init and verify with hexdiff",
    ),
    "volatile_compiler_temp_obj_order": (
        "per-function agent",
        "Volatile @-temp objects from inlines/struct temps; needs inline/expression boundary adjustment",
    ),
    "fpr_saved_birth_order": (
        "semi-mechanical",
        "Saved FPR local or hoisted float constant init-order swap",
    ),
}


def build_summary_markdown(payload: Mapping[str, Any]) -> str:
    stats = payload["stats"]
    results = payload["results"]
    skipped = payload["skipped"]

    lines: list[str] = [
        "# Xenoblade Wii/1.1 Register-Allocator Explanation Summary",
        "",
        f"Generated from `{payload['tsv_path']}` ({stats['total_tsv']} functions across {stats['total_units']} units).",
        f"Total runtime: **{stats['elapsed_seconds']:.1f}s** (capture: {stats['capture_seconds']:.1f}s, analysis: {stats['analysis_seconds']:.1f}s).",
        "",
        "## 1. Coverage & Top-Level Classification",
        "",
        "| Metric | Count |",
        "|---|---:|",
        f"| Total TSV functions | {stats['total_tsv']} |",
        f"| Wii/1.1 functions targeted | {stats['wii11_functions']} ({stats['wii11_units']} units) |",
        f"| Skipped (non-Wii/1.1 units) | {stats['skipped_functions']} ({stats['skipped_units']} units) |",
        f"| Captured successfully | {stats['captured_functions']} |",
        f"| Exact `coloring_model` select replay | {stats['exact_select_replay']} / {stats['replayed_functions']} |",
        f"| Exact `coloring_model` simplify+select replay | {stats['exact_full_replay']} / {stats['replayed_functions']} |",
        "",
        "### Class Counts (among Wii/1.1 functions)",
        "",
        "| Class | Sub-class | Count |",
        "|---|---|---:|",
        f"| **(a) Order-reachable** | `order_reachable` | **{stats['class_counts'].get('a', 0)}** |",
        f"| **(b) Unreachable by order** | `unreachable_by_order` | **{stats['class_counts'].get('b', 0)}** |",
        f"| **(c) Other / failure / non-coloring** | total `(c)` | **{stats['class_counts'].get('c', 0)}** |",
    ]
    for sub, cnt in sorted(stats["sub_class_counts"].items(), key=lambda x: (-x[1], x[0])):
        if sub in ("order_reachable", "unreachable_by_order", "skipped"):
            continue
        lines.append(f"| | `{sub}` | {cnt} |")

    # Cross-tab by TSV rule (R1..R6, X).
    rule_matrix: dict[str, Counter[str]] = defaultdict(Counter)
    for r in results:
        rule_matrix[r["rule"]][r["top_class"]] += 1
    lines.extend(
        [
            "",
            "### Breakdown by TSV Rule (Wii/1.1 functions)",
            "",
            "| TSV Rule | (a) Order-reachable | (b) Unreachable | (c) Other/Fail | Total |",
            "|---|---:|---:|---:|---:|",
        ]
    )
    for rule in sorted(rule_matrix):
        c = rule_matrix[rule]
        tot = c["a"] + c["b"] + c["c"]
        lines.append(f"| `{rule}` | {c['a']} | {c['b']} | {c['c']} | {tot} |")

    # Pattern counts for (a).
    pattern_counts = Counter(
        r["pattern"] for r in results if r["top_class"] == "a" and r.get("pattern")
    )
    lines.extend(
        [
            "",
            "## 2. Source-Level Patterns for (a) Order-Reachable Functions",
            "",
            "| Pattern | Count | Automation Fit | Notes |",
            "|---|---:|---|---|",
        ]
    )
    for pat, cnt in pattern_counts.most_common():
        fit, note = _MECHANICAL_ASSESSMENT.get(pat, ("per-function agent", ""))
        lines.append(f"| `{pat}` | {cnt} | {fit} | {note} |")

    # Blocking-edge counts for (b).
    edge_counts: Counter[str] = Counter()
    for r in results:
        if r["top_class"] != "b":
            continue
        brs: list[dict[str, Any]] = []
        for pres in (r.get("per_class") or {}).values():
            if pres.get("status") == "unreachable":
                brs.extend(pres.get("blocking_reasons") or [])
        kinds = sorted({b.get("kind", "unknown") for b in brs}) or ["unknown"]
        edge_counts[kinds[0]] += 1
    lines.extend(
        [
            "",
            "## 3. Interference-Graph Obstructions for (b) Unreachable Functions",
            "",
            "| Obstruction Kind | Count | Meaning |",
            "|---|---:|---|",
        ]
    )
    obstruction_desc = {
        "direct_physical_edge_conflict": "Target web directly interferes with its retail physical reg (e.g. r0 base conflict or live param/return overlap)",
        "missing_volatile_blocker_edge": "Target web lacks interference with lower volatile reg(s); load/eval order must change so lower volatile is live across it",
        "pool_mismatch_call_liveness": "Web crosses a call in one build and not the other (volatile <-> saved pool flip; R6)",
        "direct_virtual_edge_conflict": "Two target webs interfere with each other yet retail assigns them the same color (live-range split/shrink)",
        "fixed_graph_order_exhausted": "Static checks pass, but exhaustive/pruned search proves 0 permutations reach retail on fixed graph (temp lifetime/edge change)",
        "precolored_or_coalesced_reg_diff": "Diff lies on a precolored ABI or coalesced register absent from simplify_order",
    }
    for kind, cnt in edge_counts.most_common():
        lines.append(f"| `{kind}` | {cnt} | {obstruction_desc.get(kind, '')} |")

    # Top 10 actionable examples from (a) (diverse patterns, small/clean inversions first).
    a_items = [r for r in results if r["top_class"] == "a"]

    def _example_rank(item: dict[str, Any]) -> tuple[int, int, int]:
        pres = (item.get("per_class") or {}).get(item.get("primary_reg_class", ""), {})
        inv = pres.get("inversions")
        inv_val = inv if isinstance(inv, int) else 99
        has_named = any(
            rev["before"].get("object_name") or rev["after"].get("object_name")
            for rev in pres.get("required_reversals", [])
        )
        return (0 if has_named else 1, inv_val, item.get("size", 9999))

    a_items.sort(key=_example_rank)
    selected_examples: list[dict[str, Any]] = []
    seen_patterns: Counter[str] = Counter()
    # First pass: at most 2 per pattern for diversity, then fill to 10.
    for item in a_items:
        pat = item.get("pattern") or ""
        if seen_patterns[pat] < 2:
            selected_examples.append(item)
            seen_patterns[pat] += 1
        if len(selected_examples) >= 10:
            break
    if len(selected_examples) < 10:
        selected_syms = {(x["unit"], x["symbol"]) for x in selected_examples}
        for item in a_items:
            if (item["unit"], item["symbol"]) not in selected_syms:
                selected_examples.append(item)
            if len(selected_examples) >= 10:
                break

    lines.extend(["", "## 4. Top 10 Actionable Examples (Order-Reachable)", ""])
    for idx, item in enumerate(selected_examples, start=1):
        pcls = item["primary_reg_class"]
        pres = item["per_class"][pcls]
        revs = pres.get("required_reversals", [])
        ess_revs = [rv for rv in revs if rv.get("essential", True)] or revs
        rev_strs = [
            f"`{rv['before']['label']}` before `{rv['after']['label']}`"
            for rv in ess_revs[:3]
        ]
        lines.extend(
            [
                f"### {idx}. `{item['symbol']}` (`{item['unit']}`, {item['size']} B, `{item['rule']}`)",
                f"- **Pattern:** `{item['pattern']}` (min inversions: `{pres.get('inversions')}`, method: `{pres.get('method')}`)",
                f"- **Required inversion(s):** {'; '.join(rev_strs) if rev_strs else 'none'}",
                f"- **Suggested source change:** {item.get('suggested_change')}",
                "",
            ]
        )

    # Skipped units summary.
    skip_by_reason = Counter(s["skip_reason"] for s in skipped)
    skip_units_by_reason: dict[str, list[str]] = defaultdict(list)
    for s in skipped:
        if s["unit"] not in skip_units_by_reason[s["skip_reason"]]:
            skip_units_by_reason[s["skip_reason"]].append(s["unit"])
    lines.extend(
        [
            "## 5. Skipped Units (Non-Wii/1.1)",
            "",
            "| Skip Reason | Units | Functions | Example Units |",
            "|---|---:|---:|---|",
        ]
    )
    for reason, cnt in skip_by_reason.most_common():
        us = sorted(skip_units_by_reason[reason])
        sample = ", ".join(f"`{u}`" for u in us[:4]) + (f" (+{len(us) - 4} more)" if len(us) > 4 else "")
        lines.append(f"| `{reason}` | {len(us)} | {cnt} | {sample} |")

    lines.append("")
    return "\n".join(lines)


# ── Main batch CLI ─────────────────────────────────────────────────────────


def load_tsv_rows(tsv_path: Path) -> list[dict[str, str]]:
    with tsv_path.open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tsv", type=Path, default=DEFAULT_TSV)
    parser.add_argument("--out-dir", type=Path, default=DEFAULT_OUT_DIR)
    parser.add_argument("--evidence-dir", type=Path, default=DEFAULT_EVIDENCE_DIR)
    parser.add_argument("--copy-evidence", action="store_true")
    parser.add_argument("--ninja", type=Path, default=REPO_ROOT / "build.ninja")
    parser.add_argument(
        "--compiler",
        type=Path,
        default=REPO_ROOT / "build" / "compilers" / "Wii" / "1.1" / "mwcceppc.exe",
    )
    parser.add_argument("--sister-repo", type=Path, default=rc_cap.DEFAULT_SISTER_REPO)
    parser.add_argument("--image", default=rc_cap.DEFAULT_IMAGE)
    parser.add_argument("--platform", default=rc_cap.DEFAULT_PLATFORM)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--timeout", type=int, default=180)
    parser.add_argument("--resume", action="store_true")
    parser.add_argument("--retry-failed", action="store_true")
    parser.add_argument("--limit-units", type=int, default=0, help="Debug: process at most N Wii/1.1 units")
    parser.add_argument("--unit-filter", default="", help="Debug: only process units containing substring")
    args = parser.parse_args(argv)

    t_start = time.monotonic()
    cm, ic = _import_sister_tools(args.sister_repo)
    rows = load_tsv_rows(args.tsv)
    if args.unit_filter:
        rows = [r for r in rows if args.unit_filter in r["unit"]]

    ninja_text = args.ninja.read_text(encoding="utf-8")
    by_unit: dict[str, list[dict[str, str]]] = defaultdict(list)
    for row in rows:
        by_unit[row["unit"]].append(row)

    wii11_units: list[rc_cap.CompileUnit] = []
    skipped_records: list[dict[str, Any]] = []

    for unit_name in sorted(by_unit):
        try:
            cu = rc_cap.parse_ninja_compile_unit(ninja_text, unit_name)
            wii11_units.append(cu)
        except Exception as exc:
            reason = str(exc)
            if "uses compiler " in reason:
                reason = "compiler=" + reason.split("uses compiler ", 1)[1].split(";", 1)[0].strip("'")
            for row in by_unit[unit_name]:
                skipped_records.append(
                    {
                        "unit": row["unit"],
                        "symbol": row["symbol"],
                        "rule": row["rule"],
                        "size": int(row["size"]) if row.get("size", "").isdigit() else 0,
                        "class": "skipped",
                        "top_class": "skipped",
                        "sub_class": "skipped",
                        "skip_reason": reason,
                    }
                )

    if args.limit_units > 0:
        wii11_units = wii11_units[: args.limit_units]

    rc_cap.verify_compiler_sha256(args.compiler)
    tu_cache_dir = args.out_dir / "tu_cache"
    tu_cache_dir.mkdir(parents=True, exist_ok=True)

    # Phase 1: Batch TU captures inside Docker (with resume + bounded parallelism).
    print(
        f"[regalloc_explain] Capturing {len(wii11_units)} Wii/1.1 units "
        f"(jobs={args.jobs}, resume={args.resume}, skipped_units={len({s['unit'] for s in skipped_records})})...",
        flush=True,
    )
    t_cap0 = time.monotonic()
    tu_meta: dict[str, dict[str, Any]] = {}
    done_count = 0
    with ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        futs = {
            pool.submit(
                capture_unit_in_docker,
                compile_unit=cu,
                tu_cache_dir=tu_cache_dir,
                repo_root=REPO_ROOT,
                sister_repo=args.sister_repo,
                compiler_path=args.compiler,
                image=args.image,
                platform=args.platform,
                timeout=args.timeout,
                resume=args.resume,
                retry_failed=args.retry_failed,
            ): cu
            for cu in wii11_units
        }
        for fut in as_completed(futs):
            cu = futs[fut]
            meta = fut.result()
            tu_meta[cu.unit] = meta
            done_count += 1
            if done_count % 20 == 0 or done_count == len(wii11_units) or meta["returncode"] != 0:
                status_tag = "CACHED" if meta.get("cached") else f"rc={meta['returncode']} {meta['elapsed_seconds']}s"
                print(
                    f"  [{done_count}/{len(wii11_units)}] {cu.unit}: {status_tag}",
                    flush=True,
                )
    capture_seconds = round(time.monotonic() - t_cap0, 3)

    # Phase 2: Offline replay, disassembly alignment, and inverse-coloring analysis.
    print("[regalloc_explain] Analyzing captured functions...", flush=True)
    t_an0 = time.monotonic()
    cfg = load_config(None, REPO_ROOT)
    project = Project(cfg)
    objdiff_units = {u.name: u for u in project.load_objdiff_units()}
    targets_reg = json.loads(
        (REPO_ROOT / "tools" / "coop" / "targets.json").read_text(encoding="utf-8")
    ).get("targets", [])
    layout = load_layout(REPO_ROOT, cfg.region)

    results: list[dict[str, Any]] = []
    for cu in wii11_units:
        unit_name = cu.unit
        meta = tu_meta[unit_name]
        tu_dir = tu_cache_dir / unit_slug(unit_name)
        unit_rows = by_unit[unit_name]

        if meta["returncode"] != 0 or not meta.get("manifest_exists") or not meta.get("out_o_exists"):
            for row in unit_rows:
                results.append(
                    {
                        "unit": row["unit"],
                        "symbol": row["symbol"],
                        "rule": row["rule"],
                        "size": int(row["size"]) if row.get("size", "").isdigit() else 0,
                        "class": "capture_failed",
                        "top_class": "c",
                        "sub_class": "capture_failed",
                        "replay_exact": False,
                        "detail": f"Container compile failed (rc={meta['returncode']}): {meta.get('stderr_tail', '')[:300]}",
                    }
                )
            continue

        manifest = json.loads((tu_dir / "snapshots" / "manifest.json").read_text(encoding="utf-8"))
        u = objdiff_units.get(unit_name)
        if u is None or not Path(u.target_path).is_file():
            for row in unit_rows:
                results.append(
                    {
                        "unit": row["unit"],
                        "symbol": row["symbol"],
                        "rule": row["rule"],
                        "size": int(row["size"]) if row.get("size", "").isdigit() else 0,
                        "class": "capture_failed",
                        "top_class": "c",
                        "sub_class": "missing_retail_object",
                        "replay_exact": False,
                        "detail": f"Retail object missing for unit {unit_name}",
                    }
                )
            continue

        r_ctx = rcls._ObjectContext(Path(u.target_path))
        d_ctx = rcls._ObjectContext(tu_dir / "out.o")
        r_fns = recover_retail_names(r_ctx.functions, REPO_ROOT, cfg.region, unit_name, targets_reg)
        bases = unit_section_bases(REPO_ROOT, cfg.region, unit_name)

        for row in unit_rows:
            sym = row["symbol"]
            rf = pair_function(r_fns, sym)
            df = pair_function(d_ctx.functions, sym)
            if rf is None or df is None:
                results.append(
                    {
                        "unit": row["unit"],
                        "symbol": sym,
                        "rule": row["rule"],
                        "size": int(row["size"]) if row.get("size", "").isdigit() else 0,
                        "class": "capture_failed",
                        "top_class": "c",
                        "sub_class": "symbol_missing_in_object",
                        "replay_exact": False,
                        "detail": f"Symbol {sym!r} missing in {'retail' if rf is None else 'container out.o'}",
                    }
                )
                continue

            mfn = find_manifest_function(manifest, sym)
            if mfn is None and df.name != sym:
                mfn = find_manifest_function(manifest, df.name)
            if mfn is None:
                results.append(
                    {
                        "unit": row["unit"],
                        "symbol": sym,
                        "rule": row["rule"],
                        "size": int(row["size"]) if row.get("size", "").isdigit() else 0,
                        "class": "capture_failed",
                        "top_class": "c",
                        "sub_class": "symbol_missing_in_manifest",
                        "replay_exact": False,
                        "detail": f"Symbol {sym!r} not found in capture manifest.json",
                    }
                )
                continue

            r_insns = rcls.decode_code(
                rf.code, r_ctx.build_reloc_map(rf, layout=layout, section_bases=bases)
            )
            d_insns = rcls.decode_code(
                df.code, d_ctx.build_reloc_map(df, layout=layout, section_bases=bases)
            )
            rec = analyze_captured_function(
                row=row,
                r_insns=r_insns,
                d_insns=d_insns,
                manifest_fn=mfn,
                snap_dir=tu_dir / "snapshots",
                cm=cm,
                ic=ic,
            )
            results.append(rec)

    analysis_seconds = round(time.monotonic() - t_an0, 3)
    elapsed_seconds = round(time.monotonic() - t_start, 3)

    # Aggregate statistics.
    class_counts = Counter(r["top_class"] for r in results)
    sub_class_counts = Counter(r["sub_class"] for r in results)
    captured_functions = sum(
        1 for r in results if r["sub_class"] not in ("capture_failed", "missing_retail_object", "symbol_missing_in_object", "symbol_missing_in_manifest")
    )
    replayed_functions = 0
    exact_select_replay = 0
    exact_full_replay = 0
    for r in results:
        pc = r.get("per_class") or {}
        if not pc:
            continue
        replayed_functions += 1
        if all(v.get("select_replay_exact", False) for v in pc.values() if v.get("status") != "missing_snapshot"):
            if any("select_replay_exact" in v for v in pc.values()):
                exact_select_replay += 1
        if all(v.get("full_replay_exact", False) for v in pc.values() if v.get("status") != "missing_snapshot"):
            if any("full_replay_exact" in v for v in pc.values()):
                exact_full_replay += 1

    pattern_counts = dict(
        Counter(
            r["pattern"] for r in results if r["top_class"] == "a" and r.get("pattern")
        ).most_common()
    )

    payload = {
        "format": "xb-regalloc-explain-v1",
        "tsv_path": str(args.tsv),
        "stats": {
            "total_tsv": len(results) + len(skipped_records),
            "total_units": len(wii11_units) + len({s["unit"] for s in skipped_records}),
            "wii11_units": len(wii11_units),
            "wii11_functions": len(results),
            "skipped_units": len({s["unit"] for s in skipped_records}),
            "skipped_functions": len(skipped_records),
            "captured_functions": captured_functions,
            "replayed_functions": replayed_functions,
            "exact_select_replay": exact_select_replay,
            "exact_full_replay": exact_full_replay,
            "class_counts": dict(class_counts),
            "sub_class_counts": dict(sub_class_counts),
            "pattern_counts": pattern_counts,
            "capture_seconds": capture_seconds,
            "analysis_seconds": analysis_seconds,
            "elapsed_seconds": elapsed_seconds,
        },
        "results": results,
        "skipped": skipped_records,
    }

    args.out_dir.mkdir(parents=True, exist_ok=True)
    explain_json_path = args.out_dir / "explain.json"
    summary_md_path = args.out_dir / "summary.md"
    explain_json_path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    summary_md = build_summary_markdown(payload)
    summary_md_path.write_text(summary_md, encoding="utf-8")

    if args.copy_evidence:
        args.evidence_dir.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(explain_json_path, args.evidence_dir / "explain.json")
        shutil.copyfile(summary_md_path, args.evidence_dir / "summary.md")

    print(
        f"[regalloc_explain] Done in {elapsed_seconds}s: "
        f"a={class_counts['a']} b={class_counts['b']} c={class_counts['c']} "
        f"skipped={len(skipped_records)} -> {explain_json_path}",
        flush=True,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

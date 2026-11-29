#!/usr/bin/env python3
"""Residual classifier for near-miss functions in the Xenoblade Wii decomp.

Diffs retail vs decomp PowerPC instructions for unmatched functions above a
fuzzy-match threshold (default >= 90%) in ``build/<region>/report.json`` and
tags each function with one or more root-cause classes so groups can be ranked
and fixed systematically.

Usage:
  .venv/bin/python3 tools/coop/residual_classify.py \\
      --min-pct 90 \\
      --json /tmp/xb/residuals/residuals.json \\
      --summary /tmp/xb/residuals/summary.md
"""

from __future__ import annotations

import argparse
import difflib
import json
import re
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Mapping, Sequence

_REPO = Path(__file__).resolve().parents[2]
if str(_REPO) not in sys.path:
    sys.path.insert(0, str(_REPO))

from tools.ppc_equivalence.decoder import _decode_word  # noqa: E402
from tools.ppc_equivalence.ir import (  # noqa: E402
    Instruction,
    Opcode,
    R_PPC_ADDR16_HA,
    R_PPC_ADDR16_HI,
    R_PPC_ADDR16_LO,
    R_PPC_EMB_SDA21,
    R_PPC_REL14,
    R_PPC_REL24,
)

# ── Canonical class names (ordered for display & priority) ─────────────────

CLASS_ORDER: tuple[str, ...] = (
    "regalloc_only",
    "regalloc_permutation_partial",
    "schedule_order",
    "stack_frame",
    "branch_shape",
    "constant_pool",
    "reloc_symbol_only",
    "inline_diff",
    "length_diff_small",
    "call_signature",
    "unknown",
)

SIZE_BUCKETS: tuple[tuple[str, int, int | None], ...] = (
    ("<=0x100", 0, 0x100),
    ("0x100-0x400", 0x100, 0x400),
    ("0x400-0x1000", 0x400, 0x1000),
    (">0x1000", 0x1000, None),
)

_POOL_SECTIONS = frozenset({".sdata2", ".rodata", ".rodata.str1.1", ".rodata.str1.4"})
_DATA_RELOC_TYPES = frozenset({R_PPC_EMB_SDA21, R_PPC_ADDR16_LO, R_PPC_ADDR16_HI, R_PPC_ADDR16_HA})
_CALL_RELOC_TYPES = frozenset({R_PPC_REL24, R_PPC_REL14})
_STACK_HELPER_RE = re.compile(
    r"^(_savegpr_|_restgpr_|_savefpr_|_restfpr_|__save_gpr|__rest_gpr|__save_fpr|__rest_fpr)"
)
_LOCAL_POOL_NAME_RE = re.compile(r"^(@\d+|@stringBase\d+|@STRING@|lbl_|lit_|__float_)")
_MANGLED_FN_RE = re.compile(r"^(.+?)__(?:Q\d+[^F]+|\d+[^F]+)?F(.*)$")
_NONMEMBER_VOID_RE = re.compile(r"^[^_].*__Fv$")
_MEMBER_VOID_RE = re.compile(r"^.+__(?:Q\d+|\d+).+Fv$")

_ARG_GPRS = frozenset(range(3, 11))   # r3..r10
_ARG_FPRS = frozenset(range(1, 9))    # f1..f8
_CALLEE_SAVED_GPRS = frozenset(range(14, 32))
_CALLEE_SAVED_FPRS = frozenset(range(14, 32))

# ── Operand metadata tables for decoded PowerPC instructions ───────────────

_D_MEM_LOAD_GPR = frozenset({
    Opcode.LBZ, Opcode.LBZU, Opcode.LHZ, Opcode.LHZU,
    Opcode.LHA, Opcode.LHAU, Opcode.LWZ, Opcode.LWZU,
})
_D_MEM_STORE_GPR = frozenset({
    Opcode.STB, Opcode.STBU, Opcode.STH, Opcode.STHU,
    Opcode.STW, Opcode.STWU,
})
_D_MEM_LOAD_FPR = frozenset({Opcode.LFS, Opcode.LFSU, Opcode.LFD, Opcode.LFDU})
_D_MEM_STORE_FPR = frozenset({Opcode.STFS, Opcode.STFSU, Opcode.STFD, Opcode.STFDU})
_D_MEM_UPDATE = frozenset({
    Opcode.LBZU, Opcode.LHZU, Opcode.LHAU, Opcode.LWZU,
    Opcode.STBU, Opcode.STHU, Opcode.STWU,
    Opcode.LFSU, Opcode.LFDU, Opcode.STFSU, Opcode.STFDU,
    Opcode.PSQ_LU, Opcode.PSQ_STU,
})
_X_MEM_LOAD_GPR = frozenset({
    Opcode.LBZX, Opcode.LBZUX, Opcode.LHZX, Opcode.LHZUX,
    Opcode.LHAX, Opcode.LHAUX, Opcode.LWZX, Opcode.LWZUX,
    Opcode.LHBRX, Opcode.LWBRX,
})
_X_MEM_STORE_GPR = frozenset({
    Opcode.STBX, Opcode.STBUX, Opcode.STHX, Opcode.STHUX,
    Opcode.STWX, Opcode.STWUX, Opcode.STHBRX, Opcode.STWBRX,
})
_X_MEM_LOAD_FPR = frozenset({Opcode.LFSX, Opcode.LFSUX, Opcode.LFDX, Opcode.LFDUX})
_X_MEM_STORE_FPR = frozenset({Opcode.STFSX, Opcode.STFSUX, Opcode.STFDX, Opcode.STFDUX, Opcode.STFIWX})
_PSQ_D_LOAD = frozenset({Opcode.PSQ_L, Opcode.PSQ_LU})
_PSQ_D_STORE = frozenset({Opcode.PSQ_ST, Opcode.PSQ_STU})
_PSQ_X_LOAD = frozenset({Opcode.PSQ_LX, Opcode.PSQ_LUX})
_PSQ_X_STORE = frozenset({Opcode.PSQ_STX, Opcode.PSQ_STUX})

_ALL_MEM_D = _D_MEM_LOAD_GPR | _D_MEM_STORE_GPR | _D_MEM_LOAD_FPR | _D_MEM_STORE_FPR | _PSQ_D_LOAD | _PSQ_D_STORE | frozenset({Opcode.LMW, Opcode.STMW})
_ALL_MEM_X = _X_MEM_LOAD_GPR | _X_MEM_STORE_GPR | _X_MEM_LOAD_FPR | _X_MEM_STORE_FPR | _PSQ_X_LOAD | _PSQ_X_STORE

_IMMED_ARITH_RT_RA = frozenset({
    Opcode.ADDI, Opcode.ADDIS, Opcode.ADDIC, Opcode.ADDIC_DOT,
    Opcode.SUBFIC, Opcode.MULLI,
})
_LOGICAL_IMM_RA_RT = frozenset({
    Opcode.ORI, Opcode.ORIS, Opcode.XORI, Opcode.XORIS,
    Opcode.ANDI_DOT, Opcode.ANDIS_DOT,
})
_LOGICAL_SHIFT_RA_RT_RB = frozenset({
    Opcode.AND, Opcode.ANDC, Opcode.EQV, Opcode.NAND, Opcode.NOR,
    Opcode.OR, Opcode.ORC, Opcode.XOR, Opcode.SLW, Opcode.SRW, Opcode.SRAW,
})
_ARITH_RT_RA_RB = frozenset({
    Opcode.ADD, Opcode.ADDC, Opcode.ADDE,
    Opcode.SUBF, Opcode.SUBFC, Opcode.SUBFE,
    Opcode.MULHW, Opcode.MULHWU, Opcode.MULLW, Opcode.DIVW, Opcode.DIVWU,
})
_UNARY_RA_RT = frozenset({Opcode.CNTLZW, Opcode.EXTSB, Opcode.EXTSH})
_UNARY_RT_RA = frozenset({Opcode.NEG, Opcode.ADDME, Opcode.ADDZE, Opcode.SUBFME, Opcode.SUBFZE})

_FP_3OP_AB = frozenset({
    Opcode.FADDS, Opcode.FSUBS, Opcode.FDIVS,
    Opcode.FADD, Opcode.FSUB, Opcode.FDIV,
})
_FP_3OP_AC = frozenset({Opcode.FMULS, Opcode.FMUL})
_FP_4OP = frozenset({
    Opcode.FMADDS, Opcode.FMSUBS, Opcode.FNMADDS, Opcode.FNMSUBS,
    Opcode.FMADD, Opcode.FMSUB, Opcode.FNMADD, Opcode.FNMSUB, Opcode.FSEL,
})
_FP_2OP_B = frozenset({
    Opcode.FRES, Opcode.FRSQRTE, Opcode.FRSP, Opcode.FCTIW, Opcode.FCTIWZ,
    Opcode.FNEG, Opcode.FMR, Opcode.FNABS, Opcode.FABS,
})
_FP_CMP = frozenset({Opcode.FCMPU, Opcode.FCMPO, Opcode.PS_CMPU0, Opcode.PS_CMPO0, Opcode.PS_CMPU1, Opcode.PS_CMPO1})
_PS_3OP_AB = frozenset({
    Opcode.PS_DIV, Opcode.PS_ADD, Opcode.PS_SUB,
    Opcode.PS_MERGE00, Opcode.PS_MERGE01, Opcode.PS_MERGE10, Opcode.PS_MERGE11,
})
_PS_3OP_AC = frozenset({Opcode.PS_MUL, Opcode.PS_MULS0, Opcode.PS_MULS1})
_PS_2OP_B = frozenset({Opcode.PS_RES, Opcode.PS_RSQRTE, Opcode.PS_NEG, Opcode.PS_MR, Opcode.PS_NABS, Opcode.PS_ABS})
_PS_4OP = frozenset({
    Opcode.PS_SEL, Opcode.PS_MSUB, Opcode.PS_MADD, Opcode.PS_NMSUB, Opcode.PS_NMADD,
    Opcode.PS_SUM0, Opcode.PS_SUM1, Opcode.PS_MADDS0, Opcode.PS_MADDS1,
})

_CMP_OPCODES = frozenset({Opcode.CMPW, Opcode.CMPWI, Opcode.CMPLW, Opcode.CMPLWI}) | _FP_CMP
_BRANCH_OPCODES = frozenset({Opcode.B, Opcode.BC, Opcode.BCLR, Opcode.BCCTR})
_CAST_OR_EXT_OPCODES = frozenset({Opcode.RLWINM, Opcode.EXTSB, Opcode.EXTSH, Opcode.FRSP, Opcode.ANDI_DOT})
_IMM_MATERIALIZE_OPCODES = frozenset({Opcode.ADDIS, Opcode.ADDI, Opcode.ORI, Opcode.ORIS})
_POOL_LOAD_OPCODES = frozenset({Opcode.LFS, Opcode.LFD, Opcode.LWZ, Opcode.LHZ, Opcode.LBZ, Opcode.LHA})
_COMMUTATIVE_GPR = frozenset({
    Opcode.ADD, Opcode.ADDC, Opcode.ADDE,
    Opcode.AND, Opcode.EQV, Opcode.NAND, Opcode.NOR, Opcode.OR, Opcode.XOR,
    Opcode.MULLW, Opcode.MULHW, Opcode.MULHWU,
})
_COMMUTATIVE_FPR = frozenset({
    Opcode.FADD, Opcode.FADDS, Opcode.FMUL, Opcode.FMULS, Opcode.PS_ADD, Opcode.PS_MUL,
})

# ── Data structures ────────────────────────────────────────────────────────


@dataclass(frozen=True)
class RelocInfo:
    """Normalized relocation metadata attached to one instruction slot."""

    reloc_type: int
    symbol: str
    addend: int = 0
    section: str | None = None
    sym_size: int | None = None
    resolved_addr: int | None = None
    data_bytes: bytes | None = None

    @property
    def is_pool(self) -> bool:
        if self.reloc_type in _CALL_RELOC_TYPES:
            return False
        if self.section is not None:
            return self.section in _POOL_SECTIONS
        if self.reloc_type == R_PPC_EMB_SDA21 and _LOCAL_POOL_NAME_RE.match(self.symbol):
            return True
        if self.reloc_type in _DATA_RELOC_TYPES and self.symbol.startswith(("@", "lit_", "__float_")):
            return True
        return False

    @property
    def is_known_non_pool_section(self) -> bool:
        return self.section is not None and self.section not in _POOL_SECTIONS


@dataclass(frozen=True)
class Insn:
    """Normalized PowerPC instruction used by the residual classifier.

    Can be constructed either by decoding real ELF function bytes or directly
    in unit tests via ``make_insn(...)``.
    """

    offset: int
    opcode: str
    word: int = 0
    record: bool = False
    overflow: bool = False
    link: bool = False
    operands: tuple[int, ...] = ()
    reg_fields: tuple[tuple[str, int], ...] = ()
    non_reg_sig: tuple[Any, ...] = ()
    def_reg: tuple[str, int] | None = None
    use_regs: tuple[tuple[str, int], ...] = ()
    base_reg: int | None = None
    mem_disp: int | None = None
    branch_target: int | None = None
    bo: int | None = None
    bi: int | None = None
    reloc: RelocInfo | None = None
    asm: str = ""

    @property
    def is_call(self) -> bool:
        if self.opcode == "b" and self.link:
            return True
        if self.opcode == "b" and not self.link and self.reloc is not None and self.reloc.reloc_type in _CALL_RELOC_TYPES:
            return True
        return False

    @property
    def is_direct_bl(self) -> bool:
        return self.opcode == "b" and self.link

    @property
    def is_tail_call(self) -> bool:
        return self.opcode == "b" and not self.link and self.reloc is not None and self.reloc.reloc_type in _CALL_RELOC_TYPES

    @property
    def is_internal_branch(self) -> bool:
        if self.opcode == "bc":
            return True
        if self.opcode == "b" and not self.link and not self.is_tail_call:
            return True
        return False

    @property
    def is_stack_helper_call(self) -> bool:
        return self.is_call and self.reloc is not None and bool(_STACK_HELPER_RE.match(self.reloc.symbol))

    @property
    def is_control_flow(self) -> bool:
        return self.opcode in ("b", "bc", "bclr", "bcctr")

    @property
    def is_sp_mem_or_addr(self) -> bool:
        if self.base_reg == 1:
            return True
        if self.opcode == "addi" and len(self.operands) >= 2 and self.operands[1] == 1:
            return True
        return False

    @property
    def is_nop(self) -> bool:
        return self.opcode == "ori" and self.operands == (0, 0, 0) and not self.record and self.reloc is None


@dataclass(frozen=True)
class Classification:
    classes: tuple[str, ...]
    evidence: str
    diff_excerpt: str = ""


# ── PowerPC decoding and human-readable formatting ─────────────────────────


def _gpr_name(r: int) -> str:
    return "sp" if r == 1 else f"r{r}"


def _format_branch_cond(bo: int, bi: int, suffix: str = "") -> str:
    cr = bi // 4
    bit = bi % 4
    # Unconditional or CTR branches
    if (bo & 0x14) == 0x14:
        return f"b{suffix}"
    if bo == 16 and bi == 0:
        return f"bdnz{suffix}"
    if bo == 18 and bi == 0:
        return f"bdz{suffix}"
    cr_prefix = "" if cr == 0 else f"cr{cr}, "
    if (bo & 0x1C) == 0x0C:  # branch if bit true
        names = ("blt", "bgt", "beq", "bso")
        return f"{names[bit]}{suffix} {cr_prefix}".strip()
    if (bo & 0x1C) == 0x04:  # branch if bit false
        names = ("bge", "ble", "bne", "bns")
        return f"{names[bit]}{suffix} {cr_prefix}".strip()
    return f"bc{suffix} {bo}, {bi}"


def _format_insn(ins: Instruction, reloc: RelocInfo | None = None) -> str:
    op = ins.opcode
    ops = ins.operands
    rc = "." if ins.record else ""
    lk = "l" if ins.link else ""

    if op == Opcode.ORI and ops == (0, 0, 0) and not ins.record and reloc is None:
        base = "nop"
    elif op == Opcode.ADDI:
        rt, ra, imm = ops
        if ra == 0:
            base = f"li {_gpr_name(rt)}, {imm}"
        elif imm < 0 and reloc is None:
            base = f"subi {_gpr_name(rt)}, {_gpr_name(ra)}, {-imm}"
        else:
            base = f"addi {_gpr_name(rt)}, {_gpr_name(ra)}, {imm}"
    elif op == Opcode.ADDIS:
        rt, ra, imm = ops
        if ra == 0:
            base = f"lis {_gpr_name(rt)}, {imm}"
        else:
            base = f"addis {_gpr_name(rt)}, {_gpr_name(ra)}, {imm}"
    elif op == Opcode.OR and ops[1] == ops[2] and not ins.record:
        base = f"mr {_gpr_name(ops[0])}, {_gpr_name(ops[1])}"
    elif op == Opcode.B:
        target = ops[0]
        if reloc is not None:
            base = f"b{lk} {reloc.symbol}" + (f"+0x{reloc.addend:x}" if reloc.addend else "")
            return base
        base = f"b{lk} +0x{target:x}"
    elif op == Opcode.BC:
        bo, bi, target, _ = ops
        cond = _format_branch_cond(bo, bi, lk)
        sep = ", " if ("cr" in cond and cond.endswith(",")) or cond.startswith("bc") else " "
        if cond.endswith(","):
            base = f"{cond} +0x{target:x}"
        else:
            base = f"{cond}{sep}+0x{target:x}"
    elif op == Opcode.BCLR:
        bo, bi, _ = ops
        if (bo & 0x14) == 0x14:
            base = f"blr{lk}"
        else:
            base = _format_branch_cond(bo, bi, f"lr{lk}")
    elif op == Opcode.BCCTR:
        bo, bi, _ = ops
        if (bo & 0x14) == 0x14:
            base = f"bctr{lk}"
        else:
            base = _format_branch_cond(bo, bi, f"ctr{lk}")
    elif op in _D_MEM_LOAD_GPR or op in _D_MEM_STORE_GPR or op in (Opcode.LMW, Opcode.STMW):
        rt, ra, disp = ops
        base = f"{op.value} {_gpr_name(rt)}, {disp}({_gpr_name(ra)})"
    elif op in _D_MEM_LOAD_FPR or op in _D_MEM_STORE_FPR:
        ft, ra, disp = ops
        base = f"{op.value} f{ft}, {disp}({_gpr_name(ra)})"
    elif op in _PSQ_D_LOAD or op in _PSQ_D_STORE:
        ft, ra, disp, w, qi = ops
        base = f"{op.value} f{ft}, {disp}({_gpr_name(ra)}), {w}, qr{qi}"
    elif op in _X_MEM_LOAD_GPR or op in _X_MEM_STORE_GPR:
        rt, ra, rb = ops
        base = f"{op.value} {_gpr_name(rt)}, {_gpr_name(ra)}, {_gpr_name(rb)}"
    elif op in _X_MEM_LOAD_FPR or op in _X_MEM_STORE_FPR:
        ft, ra, rb = ops
        base = f"{op.value} f{ft}, {_gpr_name(ra)}, {_gpr_name(rb)}"
    elif op in _PSQ_X_LOAD or op in _PSQ_X_STORE:
        ft, ra, rb, w, qi = ops
        base = f"{op.value} f{ft}, {_gpr_name(ra)}, {_gpr_name(rb)}, {w}, qr{qi}"
    elif op in (Opcode.CMPWI, Opcode.CMPLWI):
        bf, ra, imm = ops
        cr = f"cr{bf}, " if bf else ""
        base = f"{op.value} {cr}{_gpr_name(ra)}, {imm}"
    elif op in (Opcode.CMPW, Opcode.CMPLW):
        bf, ra, rb = ops
        cr = f"cr{bf}, " if bf else ""
        base = f"{op.value} {cr}{_gpr_name(ra)}, {_gpr_name(rb)}"
    elif op in _FP_CMP:
        bf, fa, fb = ops
        base = f"{op.value} cr{bf}, f{fa}, f{fb}"
    elif op in _FP_3OP_AB:
        fd, fa, fb, _ = ops
        base = f"{op.value}{rc} f{fd}, f{fa}, f{fb}"
    elif op in _FP_3OP_AC:
        fd, fa, _, fc = ops
        base = f"{op.value}{rc} f{fd}, f{fa}, f{fc}"
    elif op in _FP_4OP:
        fd, fa, fb, fc = ops
        base = f"{op.value}{rc} f{fd}, f{fa}, f{fc}, f{fb}"
    elif op in _FP_2OP_B:
        fd, _, fb, _ = ops
        base = f"{op.value}{rc} f{fd}, f{fb}"
    elif op in _PS_3OP_AB or op in _PS_3OP_AC:
        base = f"{op.value}{rc} f{ops[0]}, f{ops[1]}, f{ops[2]}"
    elif op in _PS_2OP_B:
        base = f"{op.value}{rc} f{ops[0]}, f{ops[1]}"
    elif op in _PS_4OP:
        base = f"{op.value}{rc} f{ops[0]}, f{ops[1]}, f{ops[2]}, f{ops[3]}"
    elif op in _LOGICAL_SHIFT_RA_RT_RB or op in _ARITH_RT_RA_RB:
        base = f"{op.value}{rc} {_gpr_name(ops[0])}, {_gpr_name(ops[1])}, {_gpr_name(ops[2])}"
    elif op in _IMMED_ARITH_RT_RA or op in _LOGICAL_IMM_RA_RT:
        base = f"{op.value} {_gpr_name(ops[0])}, {_gpr_name(ops[1])}, {ops[2]}"
    elif op in _UNARY_RA_RT or op in _UNARY_RT_RA:
        base = f"{op.value}{rc} {_gpr_name(ops[0])}, {_gpr_name(ops[1])}"
    elif op in (Opcode.RLWINM, Opcode.RLWIMI):
        ra, rt, sh, mb, me = ops
        base = f"{op.value}{rc} {_gpr_name(ra)}, {_gpr_name(rt)}, {sh}, {mb}, {me}"
    elif op == Opcode.RLWNM:
        ra, rt, rb, mb, me = ops
        base = f"{op.value}{rc} {_gpr_name(ra)}, {_gpr_name(rt)}, {_gpr_name(rb)}, {mb}, {me}"
    elif op == Opcode.SRAWI:
        ra, rt, sh = ops
        base = f"srawi{rc} {_gpr_name(ra)}, {_gpr_name(rt)}, {sh}"
    elif op == Opcode.MFSPR:
        rt, spr = ops
        spr_names = {8: "mflr", 9: "mfctr", 1: "mfxer"}
        base = f"{spr_names[spr]} {_gpr_name(rt)}" if spr in spr_names else f"mfspr {_gpr_name(rt)}, {spr}"
    elif op == Opcode.MTSPR:
        rt, spr = ops
        spr_names = {8: "mtlr", 9: "mtctr", 1: "mtxer"}
        base = f"{spr_names[spr]} {_gpr_name(rt)}" if spr in spr_names else f"mtspr {spr}, {_gpr_name(rt)}"
    else:
        base = f"{op.value}{rc}{lk} " + ", ".join(str(x) for x in ops) if ops else f"{op.value}{rc}{lk}"

    if reloc is not None:
        add = f"+0x{reloc.addend:x}" if reloc.addend else ""
        base += f" [{reloc.symbol}{add}]"
    return base


def _extract_operand_roles(
    ins: Instruction,
    reloc: RelocInfo | None,
) -> tuple[
    tuple[tuple[str, int], ...],   # reg_fields
    tuple[Any, ...],               # non_reg_sig
    tuple[str, int] | None,        # def_reg
    tuple[tuple[str, int], ...],   # use_regs
    int | None,                    # base_reg
    int | None,                    # mem_disp
    int | None,                    # branch_target
    int | None,                    # bo
    int | None,                    # bi
]:
    op = ins.opcode
    ops = ins.operands
    reg_fields: list[tuple[str, int]] = []
    def_reg: tuple[str, int] | None = None
    use_regs: list[tuple[str, int]] = []
    base_reg: int | None = None
    mem_disp: int | None = None
    branch_target: int | None = None
    bo: int | None = None
    bi: int | None = None
    extra_non_reg: list[Any] = []

    if op == Opcode.ORI and ops == (0, 0, 0) and not ins.record and reloc is None:
        # Canonical nop: no renameable registers.
        extra_non_reg.append("nop")
    elif op in _IMMED_ARITH_RT_RA:
        rt, ra, imm = ops
        def_reg = ("gpr", rt)
        reg_fields.append(("gpr", rt))
        if op in (Opcode.ADDI, Opcode.ADDIS) and ra == 0:
            extra_non_reg.append(("ra0", True))
        else:
            if op in (Opcode.ADDI, Opcode.ADDIS):
                extra_non_reg.append(("ra0", False))
            reg_fields.append(("gpr", ra))
            use_regs.append(("gpr", ra))
        # Mask immediate if relocated (LO/HI/HA/SDA21).
        extra_non_reg.append(None if reloc is not None else imm)
    elif op in _LOGICAL_IMM_RA_RT:
        ra, rt, imm = ops
        def_reg = ("gpr", ra)
        reg_fields.extend((("gpr", ra), ("gpr", rt)))
        use_regs.append(("gpr", rt))
        extra_non_reg.append(None if reloc is not None else imm)
    elif op in (Opcode.RLWINM, Opcode.RLWIMI):
        ra, rt, sh, mb, me = ops
        def_reg = ("gpr", ra)
        reg_fields.extend((("gpr", ra), ("gpr", rt)))
        use_regs.append(("gpr", rt))
        if op == Opcode.RLWIMI:
            use_regs.append(("gpr", ra))
        extra_non_reg.extend((sh, mb, me))
    elif op == Opcode.RLWNM:
        ra, rt, rb, mb, me = ops
        def_reg = ("gpr", ra)
        reg_fields.extend((("gpr", ra), ("gpr", rt), ("gpr", rb)))
        use_regs.extend((("gpr", rt), ("gpr", rb)))
        extra_non_reg.extend((mb, me))
    elif op in _LOGICAL_SHIFT_RA_RT_RB:
        ra, rt, rb = ops
        def_reg = ("gpr", ra)
        reg_fields.extend((("gpr", ra), ("gpr", rt), ("gpr", rb)))
        use_regs.extend((("gpr", rt), ("gpr", rb)))
    elif op == Opcode.SRAWI:
        ra, rt, sh = ops
        def_reg = ("gpr", ra)
        reg_fields.extend((("gpr", ra), ("gpr", rt)))
        use_regs.append(("gpr", rt))
        extra_non_reg.append(sh)
    elif op in _UNARY_RA_RT:
        ra, rt = ops
        def_reg = ("gpr", ra)
        reg_fields.extend((("gpr", ra), ("gpr", rt)))
        use_regs.append(("gpr", rt))
    elif op in _ARITH_RT_RA_RB:
        rt, ra, rb = ops
        def_reg = ("gpr", rt)
        reg_fields.extend((("gpr", rt), ("gpr", ra), ("gpr", rb)))
        use_regs.extend((("gpr", ra), ("gpr", rb)))
    elif op in _UNARY_RT_RA:
        rt, ra = ops
        def_reg = ("gpr", rt)
        reg_fields.extend((("gpr", rt), ("gpr", ra)))
        use_regs.append(("gpr", ra))
    elif op in (Opcode.CMPWI, Opcode.CMPLWI):
        bf, ra, imm = ops
        reg_fields.append(("gpr", ra))
        use_regs.append(("gpr", ra))
        extra_non_reg.extend((bf, imm))
    elif op in (Opcode.CMPW, Opcode.CMPLW):
        bf, ra, rb = ops
        reg_fields.extend((("gpr", ra), ("gpr", rb)))
        use_regs.extend((("gpr", ra), ("gpr", rb)))
        extra_non_reg.append(bf)
    elif op in (Opcode.LMW, Opcode.STMW):
        # Register range start is NOT freely renameable (changes register save count).
        rt, ra, disp = ops
        base_reg = ra
        mem_disp = disp
        if ra != 0:
            reg_fields.append(("gpr", ra))
            use_regs.append(("gpr", ra))
        extra_non_reg.extend((rt, ra == 0, disp))
    elif op in _D_MEM_LOAD_GPR or op in _D_MEM_STORE_GPR:
        rt, ra, disp = ops
        base_reg = ra
        mem_disp = disp
        if op in _D_MEM_LOAD_GPR:
            def_reg = ("gpr", rt)
        else:
            use_regs.append(("gpr", rt))
        reg_fields.append(("gpr", rt))
        if ra == 0:
            extra_non_reg.append(("ra0", True))
        else:
            extra_non_reg.append(("ra0", False))
            reg_fields.append(("gpr", ra))
            use_regs.append(("gpr", ra))
        extra_non_reg.append(None if reloc is not None else disp)
    elif op in _D_MEM_LOAD_FPR or op in _D_MEM_STORE_FPR:
        ft, ra, disp = ops
        base_reg = ra
        mem_disp = disp
        if op in _D_MEM_LOAD_FPR:
            def_reg = ("fpr", ft)
        else:
            use_regs.append(("fpr", ft))
        reg_fields.append(("fpr", ft))
        if ra == 0:
            extra_non_reg.append(("ra0", True))
        else:
            extra_non_reg.append(("ra0", False))
            reg_fields.append(("gpr", ra))
            use_regs.append(("gpr", ra))
        extra_non_reg.append(None if reloc is not None else disp)
    elif op in _PSQ_D_LOAD or op in _PSQ_D_STORE:
        ft, ra, disp, w, qi = ops
        base_reg = ra
        mem_disp = disp
        if op in _PSQ_D_LOAD:
            def_reg = ("fpr", ft)
        else:
            use_regs.append(("fpr", ft))
        reg_fields.append(("fpr", ft))
        if ra == 0:
            extra_non_reg.append(("ra0", True))
        else:
            extra_non_reg.append(("ra0", False))
            reg_fields.append(("gpr", ra))
            use_regs.append(("gpr", ra))
        extra_non_reg.extend((disp, w, qi))
    elif op in _X_MEM_LOAD_GPR or op in _X_MEM_STORE_GPR:
        rt, ra, rb = ops
        base_reg = ra
        if op in _X_MEM_LOAD_GPR:
            def_reg = ("gpr", rt)
        else:
            use_regs.append(("gpr", rt))
        reg_fields.append(("gpr", rt))
        if ra == 0:
            extra_non_reg.append(("ra0", True))
        else:
            extra_non_reg.append(("ra0", False))
            reg_fields.append(("gpr", ra))
            use_regs.append(("gpr", ra))
        reg_fields.append(("gpr", rb))
        use_regs.append(("gpr", rb))
    elif op in _X_MEM_LOAD_FPR or op in _X_MEM_STORE_FPR:
        ft, ra, rb = ops
        base_reg = ra
        if op in _X_MEM_LOAD_FPR:
            def_reg = ("fpr", ft)
        else:
            use_regs.append(("fpr", ft))
        reg_fields.append(("fpr", ft))
        if ra == 0:
            extra_non_reg.append(("ra0", True))
        else:
            extra_non_reg.append(("ra0", False))
            reg_fields.append(("gpr", ra))
            use_regs.append(("gpr", ra))
        reg_fields.append(("gpr", rb))
        use_regs.append(("gpr", rb))
    elif op in _PSQ_X_LOAD or op in _PSQ_X_STORE:
        ft, ra, rb, w, qi = ops
        base_reg = ra
        if op in _PSQ_X_LOAD:
            def_reg = ("fpr", ft)
        else:
            use_regs.append(("fpr", ft))
        reg_fields.append(("fpr", ft))
        if ra == 0:
            extra_non_reg.append(("ra0", True))
        else:
            extra_non_reg.append(("ra0", False))
            reg_fields.append(("gpr", ra))
            use_regs.append(("gpr", ra))
        reg_fields.append(("gpr", rb))
        use_regs.append(("gpr", rb))
        extra_non_reg.extend((w, qi))
    elif op in _FP_3OP_AB:
        fd, fa, fb, _ = ops
        def_reg = ("fpr", fd)
        reg_fields.extend((("fpr", fd), ("fpr", fa), ("fpr", fb)))
        use_regs.extend((("fpr", fa), ("fpr", fb)))
    elif op in _FP_3OP_AC:
        fd, fa, _, fc = ops
        def_reg = ("fpr", fd)
        reg_fields.extend((("fpr", fd), ("fpr", fa), ("fpr", fc)))
        use_regs.extend((("fpr", fa), ("fpr", fc)))
    elif op in _FP_4OP:
        fd, fa, fb, fc = ops
        def_reg = ("fpr", fd)
        reg_fields.extend((("fpr", fd), ("fpr", fa), ("fpr", fb), ("fpr", fc)))
        use_regs.extend((("fpr", fa), ("fpr", fb), ("fpr", fc)))
    elif op in _FP_2OP_B:
        fd, _, fb, _ = ops
        def_reg = ("fpr", fd)
        reg_fields.extend((("fpr", fd), ("fpr", fb)))
        use_regs.append(("fpr", fb))
    elif op in _FP_CMP:
        bf, fa, fb = ops
        reg_fields.extend((("fpr", fa), ("fpr", fb)))
        use_regs.extend((("fpr", fa), ("fpr", fb)))
        extra_non_reg.append(bf)
    elif op in _PS_3OP_AB or op in _PS_3OP_AC:
        def_reg = ("fpr", ops[0])
        reg_fields.extend((("fpr", ops[0]), ("fpr", ops[1]), ("fpr", ops[2])))
        use_regs.extend((("fpr", ops[1]), ("fpr", ops[2])))
    elif op in _PS_2OP_B:
        def_reg = ("fpr", ops[0])
        reg_fields.extend((("fpr", ops[0]), ("fpr", ops[1])))
        use_regs.append(("fpr", ops[1]))
    elif op in _PS_4OP:
        def_reg = ("fpr", ops[0])
        reg_fields.extend((("fpr", ops[0]), ("fpr", ops[1]), ("fpr", ops[2]), ("fpr", ops[3])))
        use_regs.extend((("fpr", ops[1]), ("fpr", ops[2]), ("fpr", ops[3])))
    elif op == Opcode.B:
        target, absolute = ops
        if not ins.link and reloc is None:
            branch_target = target
        extra_non_reg.append(absolute)
    elif op == Opcode.BC:
        bo, bi, target, absolute = ops
        branch_target = target
        extra_non_reg.extend((bo, bi, absolute))
    elif op in (Opcode.BCLR, Opcode.BCCTR):
        bo, bi, bh = ops
        extra_non_reg.extend((bo, bi, bh))
    elif op in (Opcode.MFSPR, Opcode.MFTB, Opcode.MFSR):
        def_reg = ("gpr", ops[0])
        reg_fields.append(("gpr", ops[0]))
        extra_non_reg.append(ops[1])
    elif op in (Opcode.MFCR, Opcode.MFMSR):
        def_reg = ("gpr", ops[0])
        reg_fields.append(("gpr", ops[0]))
    elif op in (Opcode.MTSPR, Opcode.MTCRF, Opcode.MTSR):
        reg_fields.append(("gpr", ops[0]))
        use_regs.append(("gpr", ops[0]))
        extra_non_reg.append(ops[1])
    elif op == Opcode.MTMSR:
        reg_fields.append(("gpr", ops[0]))
        use_regs.append(("gpr", ops[0]))
    elif op == Opcode.MFFS:
        def_reg = ("fpr", ops[0])
        reg_fields.append(("fpr", ops[0]))
    elif op == Opcode.MTFSF:
        reg_fields.append(("fpr", ops[1]))
        use_regs.append(("fpr", ops[1]))
        extra_non_reg.append(ops[0])
    elif op == Opcode.TWI:
        to, ra, imm = ops
        reg_fields.append(("gpr", ra))
        use_regs.append(("gpr", ra))
        extra_non_reg.extend((to, imm))
    elif op in (Opcode.DCBF, Opcode.DCBI, Opcode.DCBST, Opcode.DCBT, Opcode.DCBZ, Opcode.DCBZ_L, Opcode.ICBI):
        ra, rb = ops
        if ra != 0:
            reg_fields.append(("gpr", ra))
            use_regs.append(("gpr", ra))
        extra_non_reg.append(("ra0", ra == 0))
        reg_fields.append(("gpr", rb))
        use_regs.append(("gpr", rb))
    else:
        # CR logicals, sync, isync, sc, rfi, mcrfs, mtfsb*, mtfsfi
        extra_non_reg.extend(ops)

    non_reg_sig = (op.value, ins.record, ins.overflow, ins.link, tuple(extra_non_reg))
    return tuple(reg_fields), non_reg_sig, def_reg, tuple(use_regs), base_reg, mem_disp, branch_target, bo, bi


def decode_word_to_insn(word: int, offset: int, reloc: RelocInfo | None = None) -> Insn:
    """Decode a single 32-bit big-endian PPC instruction word into an ``Insn``."""
    ins = _decode_word(word, offset, allow_broadway_lmw_overlap=True)
    reg_fields, non_reg_sig, def_reg, use_regs, base_reg, mem_disp, btarget, bo, bi = _extract_operand_roles(ins, reloc)
    return Insn(
        offset=offset,
        opcode=ins.opcode.value,
        word=word,
        record=ins.record,
        overflow=ins.overflow,
        link=ins.link,
        operands=ins.operands,
        reg_fields=reg_fields,
        non_reg_sig=non_reg_sig,
        def_reg=def_reg,
        use_regs=use_regs,
        base_reg=base_reg,
        mem_disp=mem_disp,
        branch_target=btarget,
        bo=bo,
        bi=bi,
        reloc=reloc,
        asm=_format_insn(ins, reloc),
    )


def decode_code(code: bytes, relocs_by_insn_offset: Mapping[int, RelocInfo] | None = None) -> list[Insn]:
    """Decode raw big-endian PPC function bytes into a list of ``Insn``."""
    relocs = relocs_by_insn_offset or {}
    out: list[Insn] = []
    for off in range(0, len(code) - (len(code) % 4), 4):
        word = int.from_bytes(code[off:off + 4], "big")
        out.append(decode_word_to_insn(word, off, relocs.get(off)))
    return out


# ── Helper predicates on RelocInfo & Insn ──────────────────────────────────


def _reloc_exact_equal(r: RelocInfo | None, d: RelocInfo | None) -> bool:
    if r is None and d is None:
        return True
    if r is None or d is None:
        return False
    if r.reloc_type != d.reloc_type or r.symbol != d.symbol or r.addend != d.addend:
        return False
    if r.symbol.startswith("@stringBase"):
        # TU-wide .rodata string base size varies with unrelated functions in the TU.
        return True
    if r.section is not None and d.section is not None and r.section != d.section:
        return False
    if (r.section is None) != (d.section is None):
        return False
    if r.sym_size is not None and d.sym_size is not None and r.sym_size != d.sym_size:
        return False
    if r.data_bytes is not None and d.data_bytes is not None and r.data_bytes != d.data_bytes:
        return False
    return True


def _reloc_benign_same(r: RelocInfo | None, d: RelocInfo | None) -> bool:
    """True when two relocations are effectively equivalent for code diffs.

    When instructions also differ, identical ``(reloc_type, symbol, addend)``
    is treated as equal even if one object defines the symbol locally and the
    other references it as UNDEF (or ``@stringBase0`` has a different TU-wide
    rodata size).  Different pool label names (e.g., ``lbl_eu_8066A678`` vs
    ``@9222``) are benign only when both resolve to the same linked address or
    have identical constant-pool data bytes.
    """
    if r is None and d is None:
        return True
    if r is None or d is None:
        return False
    if r.reloc_type != d.reloc_type:
        return False
    if r.symbol == d.symbol and r.addend == d.addend:
        if r.symbol.startswith("@stringBase"):
            return True
        if r.is_pool and r.data_bytes is not None and d.data_bytes is not None:
            n = min(len(r.data_bytes), len(d.data_bytes))
            if n > 0 and r.data_bytes[:n] != d.data_bytes[:n]:
                return False
        return True
    if r.is_pool and d.is_pool:
        if r.symbol.startswith("@stringBase") or d.symbol.startswith("@stringBase"):
            return False
        if r.resolved_addr is not None and d.resolved_addr is not None and r.resolved_addr == d.resolved_addr:
            if r.data_bytes is not None and d.data_bytes is not None:
                n = min(len(r.data_bytes), len(d.data_bytes))
                if n > 0 and r.data_bytes[:n] != d.data_bytes[:n]:
                    return False
            return True
        if r.data_bytes is not None and d.data_bytes is not None:
            n = min(len(r.data_bytes), len(d.data_bytes))
            if n >= 4 and r.data_bytes[:n] == d.data_bytes[:n]:
                return True
    return False


def _mangled_stem_and_args(sym: str) -> tuple[str, str | None]:
    m = _MANGLED_FN_RE.match(sym)
    if m:
        return m.group(1), m.group(2)
    return sym, None


def _same_callee_identity(r_sym: str, d_sym: str) -> bool:
    if r_sym == d_sym:
        return True
    # C/C++ mangling drift on the same symbol (e.g., foo vs foo__Fv or foo__Fv vs foo__Fv__Fv).
    if r_sym.rstrip("_") == d_sym.rstrip("_"):
        return True
    rs, ra = _mangled_stem_and_args(r_sym)
    ds, da = _mangled_stem_and_args(d_sym)
    if rs == ds:
        return True
    if r_sym == ds or d_sym == rs:
        return True
    return False


def _is_callee_signature_mangle_diff(r_sym: str, d_sym: str) -> bool:
    if r_sym == d_sym:
        return False
    rs, ra = _mangled_stem_and_args(r_sym)
    ds, da = _mangled_stem_and_args(d_sym)
    # Two distinct C++ parameter encodings on the same stem (e.g. foo__Fi vs foo__Fl).
    if rs == ds and ra is not None and da is not None and ra != da:
        # Exclude double-mangled accidental "__Fv__Fv" vs "__Fv"
        if ra.startswith(da + "__") or da.startswith(ra + "__"):
            return False
        return True
    return False


def _struct_align_key(ins: Insn) -> tuple[Any, ...]:
    """Fine-grained alignment key that preserves opcode, non-sp immediates, and call target."""
    if ins.is_direct_bl or ins.is_tail_call:
        sym = ins.reloc.symbol if ins.reloc else ""
        stem, _ = _mangled_stem_and_args(sym)
        return (ins.opcode, ins.link, "call", stem)
    if ins.is_internal_branch:
        return (ins.opcode, ins.record, ins.link, ins.bo, ins.bi)
    if ins.is_sp_mem_or_addr:
        # Ignore exact sp displacement during primary alignment so stack-offset
        # shifts pair 1-to-1 instead of looking like delete+insert.
        return (ins.opcode, ins.record, "sp_mem")
    if ins.reloc is not None:
        return (ins.opcode, ins.record, "reloc", ins.reloc.reloc_type, ins.reloc.is_pool)
    return ins.non_reg_sig


def _coarse_align_key(ins: Insn) -> tuple[Any, ...]:
    if ins.is_direct_bl or ins.is_tail_call:
        return (ins.opcode, ins.link, "call")
    return (ins.opcode, ins.record, ins.link)


def _align_instructions(retail: Sequence[Insn], decomp: Sequence[Insn]) -> list[tuple[str, int, int, int, int]]:
    """Align retail and decomp instructions, refining multi-insn replace hunks."""
    r_keys = [_struct_align_key(x) for x in retail]
    d_keys = [_struct_align_key(x) for x in decomp]
    sm = difflib.SequenceMatcher(None, r_keys, d_keys, autojunk=False)
    refined: list[tuple[str, int, int, int, int]] = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "replace" and (i2 - i1 > 1 or j2 - j1 > 1):
            sub = difflib.SequenceMatcher(
                None,
                [_coarse_align_key(x) for x in retail[i1:i2]],
                [_coarse_align_key(x) for x in decomp[j1:j2]],
                autojunk=False,
            )
            for stag, si1, si2, sj1, sj2 in sub.get_opcodes():
                refined.append((stag, i1 + si1, i1 + si2, j1 + sj1, j1 + sj2))
        else:
            refined.append((tag, i1, i2, j1, j2))
    return refined


def _build_index_maps(
    opcodes: Sequence[tuple[str, int, int, int, int]],
    r_len: int,
    d_len: int,
) -> tuple[dict[int, tuple[int, int]], list[tuple[int, int]]]:
    """Build retail->decomp target-span mapping and list of 1-to-1 paired indices.

    Maps each retail index to ``(lo, hi)`` (inclusive decomp index span) so a
    branch targeting any instruction inside a ``replace`` hunk matches a branch
    targeting the aligned counterpart inside the same hunk.
    """
    r_to_d: dict[int, tuple[int, int]] = {r_len: (d_len, d_len)}
    pairs: list[tuple[int, int]] = []
    for tag, i1, i2, j1, j2 in opcodes:
        if tag == "equal":
            for k in range(i2 - i1):
                r_to_d[i1 + k] = (j1 + k, j1 + k)
                pairs.append((i1 + k, j1 + k))
        elif tag == "replace":
            n = min(i2 - i1, j2 - j1)
            for k in range(n):
                pairs.append((i1 + k, j1 + k))
            span = (j1, max(j1, j2 - 1))
            for ri in range(i1, i2):
                r_to_d[ri] = span
        elif tag == "delete":
            for ri in range(i1, i2):
                r_to_d[ri] = (j1, j1)
    return r_to_d, pairs


def _insn_words_match_modulo_reloc(r: Insn, d: Insn) -> bool:
    """True if instructions are structurally identical (registers + non-reg fields equal)."""
    if r.non_reg_sig != d.non_reg_sig:
        return False
    if r.reg_fields != d.reg_fields:
        return False
    if r.is_internal_branch and r.branch_target != d.branch_target:
        return False
    return True


def _is_pure_reg_diff(r: Insn, d: Insn, r_to_d: Mapping[int, tuple[int, int]]) -> bool:
    """True when r and d differ ONLY in GPR/FPR register numbers."""
    if r.non_reg_sig != d.non_reg_sig:
        return False
    if len(r.reg_fields) != len(d.reg_fields) or not r.reg_fields:
        return False
    if r.is_internal_branch and not _branch_targets_equivalent(r, d, r_to_d):
        return False
    if not _reloc_benign_same(r.reloc, d.reloc):
        # Allow pure reg diff even if pool reloc differs; constant_pool is tagged independently.
        if not (r.reloc and d.reloc and r.reloc.reloc_type == d.reloc.reloc_type and r.reloc.is_pool and d.reloc.is_pool):
            return False
    return r.reg_fields != d.reg_fields


def _is_commutative_operand_swap(r: Insn, d: Insn) -> bool:
    """True when r and d are the same commutative op with its two source operands swapped."""
    if r.non_reg_sig != d.non_reg_sig or len(r.reg_fields) != 3 or len(d.reg_fields) != 3:
        return False
    if r.opcode not in {op.value for op in (_COMMUTATIVE_GPR | _COMMUTATIVE_FPR)}:
        return False
    return (
        r.reg_fields[0] == d.reg_fields[0]
        and r.reg_fields[1] == d.reg_fields[2]
        and r.reg_fields[2] == d.reg_fields[1]
        and r.reg_fields[1] != r.reg_fields[2]
    )


def _branch_targets_equivalent(r: Insn, d: Insn, r_to_d: Mapping[int, tuple[int, int]]) -> bool:
    if r.branch_target is None and d.branch_target is None:
        return True
    if r.branch_target is None or d.branch_target is None:
        return False
    r_idx = r.branch_target // 4
    d_idx = d.branch_target // 4
    span = r_to_d.get(r_idx)
    if span is None:
        return False
    lo, hi = span
    return lo <= d_idx <= hi


def _check_global_reg_bijection(
    retail: Sequence[Insn],
    decomp: Sequence[Insn],
) -> tuple[bool, dict[tuple[str, int], int]]:
    """Check if retail and decomp are related by a global GPR/FPR bijection.

    Requires same length, identical non-register signatures and branch targets
    at every slot, and a 1-to-1 bijection over all register occurrences.
    """
    if len(retail) != len(decomp):
        return False, {}
    fwd: dict[tuple[str, int], int] = {}
    rev: dict[tuple[str, int], int] = {}
    any_reg_diff = False
    for r, d in zip(retail, decomp):
        if r.non_reg_sig != d.non_reg_sig:
            return False, {}
        if r.is_internal_branch and r.branch_target != d.branch_target:
            return False, {}
        if not _reloc_benign_same(r.reloc, d.reloc):
            return False, {}
        if len(r.reg_fields) != len(d.reg_fields):
            return False, {}
        for (rc, rv), (dc, dv) in zip(r.reg_fields, d.reg_fields):
            if rc != dc:
                return False, {}
            if rv != dv:
                any_reg_diff = True
            key_r = (rc, rv)
            key_d = (dc, dv)
            if key_r in fwd and fwd[key_r] != dv:
                return False, {}
            if key_d in rev and rev[key_d] != rv:
                return False, {}
            fwd[key_r] = dv
            rev[key_d] = rv
    return any_reg_diff, {k: v for k, v in fwd.items() if k[1] != v}


def _is_prologue_or_epilogue_save_restore(ins: Insn, idx: int, total: int) -> bool:
    """True when an instruction is a stack frame setup/teardown or callee-save slot."""
    if ins.is_stack_helper_call:
        return True
    if ins.opcode in ("lmw", "stmw"):
        return True
    if ins.opcode == "stwu" and ins.base_reg == 1:
        return True
    if ins.opcode == "addi" and len(ins.operands) >= 2 and ins.operands[0] == 1 and ins.operands[1] == 1:
        return True
    if ins.base_reg == 1:
        # Callee-saved GPR/FPR save/restore or LR save/restore near function ends
        in_pro_epi = idx < 24 or idx >= max(0, total - 24)
        if in_pro_epi:
            if ins.opcode in ("stw", "lwz") and ins.operands:
                rt = ins.operands[0]
                if rt in _CALLEE_SAVED_GPRS or rt == 0:
                    return True
            if ins.opcode in ("stfd", "lfd", "psq_st", "psq_l") and ins.operands:
                ft = ins.operands[0]
                if ft in _CALLEE_SAVED_FPRS:
                    return True
    return False


def _detect_stack_frame(
    retail: Sequence[Insn],
    decomp: Sequence[Insn],
    opcodes: Sequence[tuple[str, int, int, int, int]],
    pairs: Sequence[tuple[int, int]],
) -> str | None:
    # 1. Check frame allocation (stwu sp, -N(sp)) and deallocation (addi sp, sp, N)
    r_stwu = [x for x in retail[:12] if x.opcode == "stwu" and x.base_reg == 1]
    d_stwu = [x for x in decomp[:12] if x.opcode == "stwu" and x.base_reg == 1]
    if bool(r_stwu) != bool(d_stwu):
        r_s = r_stwu[0].asm if r_stwu else "<frameless>"
        d_s = d_stwu[0].asm if d_stwu else "<frameless>"
        return f"stack_frame: {r_s} vs {d_s}"
    if r_stwu and d_stwu and r_stwu[0].mem_disp != d_stwu[0].mem_disp:
        return f"stack_frame: +{r_stwu[0].offset:03x} {r_stwu[0].asm} vs {d_stwu[0].asm}"

    # 2. Check lmw / stmw or _savegpr/_restgpr helpers
    def _helper_sig(x: Insn) -> tuple[Any, ...]:
        if x.is_stack_helper_call:
            return (x.opcode, x.link, x.reloc.symbol if x.reloc else None)
        return (x.opcode, x.operands[0] if x.operands else None, x.mem_disp)

    r_helpers = [x for x in retail if x.is_stack_helper_call or x.opcode in ("lmw", "stmw")]
    d_helpers = [x for x in decomp if x.is_stack_helper_call or x.opcode in ("lmw", "stmw")]
    r_hsig = [_helper_sig(x) for x in r_helpers]
    d_hsig = [_helper_sig(x) for x in d_helpers]
    if r_hsig != d_hsig:
        r_s = r_helpers[0].asm if r_helpers else "<none>"
        d_s = d_helpers[0].asm if d_helpers else "<none>"
        for rx, dx in zip(r_helpers, d_helpers):
            if _helper_sig(rx) != _helper_sig(dx):
                r_s, d_s = rx.asm, dx.asm
                break
        return f"stack_frame: save/restore {r_s} vs {d_s}"

    # 3. Check sp-relative displacement differences on paired instructions
    for ri, di in pairs:
        r, d = retail[ri], decomp[di]
        if r.is_sp_mem_or_addr and d.is_sp_mem_or_addr and r.opcode == d.opcode:
            r_disp = r.mem_disp if r.mem_disp is not None else (r.operands[2] if len(r.operands) >= 3 else None)
            d_disp = d.mem_disp if d.mem_disp is not None else (d.operands[2] if len(d.operands) >= 3 else None)
            if r_disp != d_disp:
                return f"stack_frame: +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"

    # 4. Check unmatched (inserted/deleted) sp-based save/restore or spill instructions
    # Aggregate across all unmatched hunks so a merely rescheduled sp load/store does not false-positive.
    all_r_sp: list[Insn] = []
    all_d_sp: list[Insn] = []
    for tag, i1, i2, j1, j2 in opcodes:
        if tag == "equal":
            continue
        all_r_sp.extend(
            retail[i] for i in range(i1, i2)
            if retail[i].is_sp_mem_or_addr or _is_prologue_or_epilogue_save_restore(retail[i], i, len(retail))
        )
        all_d_sp.extend(
            decomp[j] for j in range(j1, j2)
            if decomp[j].is_sp_mem_or_addr or _is_prologue_or_epilogue_save_restore(decomp[j], j, len(decomp))
        )
    if all_r_sp or all_d_sp:
        r_sigs = Counter((x.opcode, x.mem_disp, x.operands[2] if x.opcode == "addi" and len(x.operands) >= 3 else None) for x in all_r_sp)
        d_sigs = Counter((x.opcode, x.mem_disp, x.operands[2] if x.opcode == "addi" and len(x.operands) >= 3 else None) for x in all_d_sp)
        if r_sigs != d_sigs:
            r_s = all_r_sp[0].asm if all_r_sp else "<none>"
            d_s = all_d_sp[0].asm if all_d_sp else "<none>"
            return f"stack_frame: {r_s} vs {d_s}"
    return None


def _detect_schedule_order(
    retail: Sequence[Insn],
    decomp: Sequence[Insn],
    opcodes: Sequence[tuple[str, int, int, int, int]],
) -> tuple[bool, str | None]:
    """Detect pure or local instruction scheduling / reordering differences.

    Returns ``(is_pure_schedule, evidence_or_None)``.
    """
    # Case A: whole-function identical multiset (exact or register-erased) in different order.
    if len(retail) == len(decomp):
        r_exact = [(x.non_reg_sig, x.reg_fields, x.branch_target, x.reloc.symbol if x.reloc and not x.reloc.is_pool else None) for x in retail]
        d_exact = [(x.non_reg_sig, x.reg_fields, x.branch_target, x.reloc.symbol if x.reloc and not x.reloc.is_pool else None) for x in decomp]
        if r_exact != d_exact and Counter(r_exact) == Counter(d_exact):
            for r, d in zip(retail, decomp):
                if r.asm != d.asm:
                    return True, f"schedule_order (pure): +{r.offset:03x} {r.asm} vs {d.asm}"

    # Case B: local reordering across non-equal alignment hunks within a short window.
    # Collect unmatched deletes and inserts (and non-equal replace elements) and look for
    # matching structural signatures across a nearby distance (<= 10 insns, no branch barrier).
    def _sched_sig(x: Insn) -> tuple[Any, ...] | None:
        if x.is_control_flow or x.is_nop:
            return None
        if x.reloc is not None:
            return (x.opcode, x.record, x.reloc.reloc_type, x.reloc.is_pool, x.reloc.symbol if not x.reloc.is_pool else None)
        return x.non_reg_sig

    unmatched_r: list[tuple[int, Insn]] = []
    unmatched_d: list[tuple[int, Insn]] = []
    for tag, i1, i2, j1, j2 in opcodes:
        if tag == "delete":
            for ri in range(i1, i2):
                unmatched_r.append((ri, retail[ri]))
        elif tag == "insert":
            for di in range(j1, j2):
                unmatched_d.append((di, decomp[di]))
        elif tag == "replace":
            # Check if the replace hunk itself is a permutation of its instructions
            if i2 - i1 >= 2 and (i2 - i1) == (j2 - j1):
                rs = [_sched_sig(retail[i]) for i in range(i1, i2)]
                ds = [_sched_sig(decomp[j]) for j in range(j1, j2)]
                if all(s is not None for s in rs) and rs != ds and Counter(rs) == Counter(ds):
                    return False, f"schedule_order: +{retail[i1].offset:03x} {retail[i1].asm} vs +{decomp[j1].offset:03x} {decomp[j1].asm}"
            for ri in range(i1, i2):
                unmatched_r.append((ri, retail[ri]))
            for di in range(j1, j2):
                unmatched_d.append((di, decomp[di]))

    # Check if an unmatched retail instruction matches a nearby unmatched decomp instruction
    # at a different relative order (transposition across an equal intervening instruction).
    used_d: set[int] = set()
    for ri, r_ins in unmatched_r:
        rsig = _sched_sig(r_ins)
        if rsig is None:
            continue
        for di, d_ins in unmatched_d:
            if di in used_d:
                continue
            if abs(ri - di) > 10:
                continue
            if _sched_sig(d_ins) != rsig:
                continue
            # Ensure they are not separated by a branch/call in retail or decomp
            lo_r, hi_r = min(ri, min(di, len(retail) - 1)), max(ri, min(di, len(retail) - 1))
            if any(retail[k].is_control_flow for k in range(lo_r, hi_r + 1)):
                continue
            used_d.add(di)
            return False, f"schedule_order: R+{r_ins.offset:03x} ({r_ins.asm}) moved to D+{d_ins.offset:03x} ({d_ins.asm})"

    return False, None


def _detect_branch_shape(
    retail: Sequence[Insn],
    decomp: Sequence[Insn],
    opcodes: Sequence[tuple[str, int, int, int, int]],
    r_to_d: Mapping[int, int],
    pairs: Sequence[tuple[int, int]],
) -> str | None:
    # 1. Paired branches with different polarity (BO/BI), opcode, or non-equivalent target
    for ri, di in pairs:
        r, d = retail[ri], decomp[di]
        if r.is_internal_branch and d.is_internal_branch:
            if r.opcode != d.opcode or r.bo != d.bo or r.bi != d.bi:
                return f"branch_shape: +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"
            if not _branch_targets_equivalent(r, d, r_to_d):
                return f"branch_shape: target +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"
        elif r.opcode in ("bclr", "bcctr") and d.opcode in ("bclr", "bcctr"):
            if r.non_reg_sig != d.non_reg_sig:
                return f"branch_shape: +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"
        elif r.opcode in {op.value for op in _CMP_OPCODES} and d.opcode in {op.value for op in _CMP_OPCODES}:
            # Signed vs unsigned compare (cmpwi vs cmplwi) or CR field / immediate change
            if r.non_reg_sig != d.non_reg_sig:
                return f"branch_shape: compare +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"
        elif (
            (r.opcode in {op.value for op in _CMP_OPCODES} and d.record)
            or (d.opcode in {op.value for op in _CMP_OPCODES} and r.record)
        ):
            # Explicit cmp vs Rc-bit (rlwinm./andi.) CR0 test driving a branch
            if (ri + 1 < len(retail) and retail[ri + 1].opcode == "bc") or (di + 1 < len(decomp) and decomp[di + 1].opcode == "bc"):
                return f"branch_shape: compare +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"
        elif r.opcode.startswith("cr") and d.opcode.startswith("cr") and r.non_reg_sig != d.non_reg_sig:
            return f"branch_shape: cr-op +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"

    # 2. Extra or missing internal branches / returns / mtctr-bdnz loops
    for tag, i1, i2, j1, j2 in opcodes:
        if tag == "equal":
            continue
        r_br = [retail[i] for i in range(i1, i2) if retail[i].is_internal_branch or retail[i].opcode in ("bclr", "bcctr")]
        d_br = [decomp[j] for j in range(j1, j2) if decomp[j].is_internal_branch or decomp[j].opcode in ("bclr", "bcctr")]
        if len(r_br) != len(d_br):
            r_s = r_br[0].asm if r_br else "<none>"
            d_s = d_br[0].asm if d_br else "<none>"
            return f"branch_shape: {r_s} vs {d_s}"
        for rb, db in zip(r_br, d_br):
            if rb.opcode != db.opcode or rb.bo != db.bo or rb.bi != db.bi or not _branch_targets_equivalent(rb, db, r_to_d):
                return f"branch_shape: +{rb.offset:03x} {rb.asm} vs +{db.offset:03x} {db.asm}"

    return None


def _detect_inline_diff(
    retail: Sequence[Insn],
    decomp: Sequence[Insn],
    opcodes: Sequence[tuple[str, int, int, int, int]],
    pairs: Sequence[tuple[int, int]],
) -> str | None:
    # Exclude compiler prologue/epilogue save/restore helpers (_savegpr_*, _restgpr_*, etc.).
    r_calls = [x for x in retail if x.is_call and not x.is_stack_helper_call]
    d_calls = [x for x in decomp if x.is_call and not x.is_stack_helper_call]

    # 1. Extra or missing call count
    if len(r_calls) != len(d_calls):
        for tag, i1, i2, j1, j2 in opcodes:
            if tag == "equal":
                continue
            rc = [retail[i] for i in range(i1, i2) if retail[i].is_call and not retail[i].is_stack_helper_call]
            dc = [decomp[j] for j in range(j1, j2) if decomp[j].is_call and not decomp[j].is_stack_helper_call]
            if len(rc) != len(dc):
                r_s = rc[0].asm if rc else "<inlined/none>"
                d_s = dc[0].asm if dc else "<inlined/none>"
                return f"inline_diff: {r_s} vs {d_s} (calls R={len(r_calls)} D={len(d_calls)})"
        return f"inline_diff: call count R={len(r_calls)} vs D={len(d_calls)}"

    # 2. Same call count, but a call is unmatched (one call replaced by another / inlined elsewhere)
    for tag, i1, i2, j1, j2 in opcodes:
        if tag in ("delete", "insert"):
            rc = [retail[i] for i in range(i1, i2) if retail[i].is_call and not retail[i].is_stack_helper_call]
            dc = [decomp[j] for j in range(j1, j2) if decomp[j].is_call and not decomp[j].is_stack_helper_call]
            if rc or dc:
                # Could be reordered calls; check if callee multisets differ
                r_stems = Counter(_mangled_stem_and_args(x.reloc.symbol)[0] if x.reloc else "" for x in r_calls)
                d_stems = Counter(_mangled_stem_and_args(x.reloc.symbol)[0] if x.reloc else "" for x in d_calls)
                if r_stems != d_stems:
                    r_s = rc[0].asm if rc else "<none>"
                    d_s = dc[0].asm if dc else "<none>"
                    return f"inline_diff: {r_s} vs {d_s}"

    # 3. Paired call slot calls a genuinely different callee AND function lengths differ
    if len(retail) != len(decomp):
        for ri, di in pairs:
            r, d = retail[ri], decomp[di]
            if r.is_call and d.is_call and not r.is_stack_helper_call and not d.is_stack_helper_call:
                if r.reloc and d.reloc and not _same_callee_identity(r.reloc.symbol, d.reloc.symbol):
                    return f"inline_diff: +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"
    return None


def _detect_constant_pool_and_relocs(
    retail: Sequence[Insn],
    decomp: Sequence[Insn],
    opcodes: Sequence[tuple[str, int, int, int, int]],
    pairs: Sequence[tuple[int, int]],
    instructions_identical: bool,
) -> tuple[str | None, str | None]:
    """Return ``(constant_pool_evidence, reloc_symbol_only_evidence)``."""
    const_ev: str | None = None
    reloc_only_ev: str | None = None

    # 1. Check paired instructions for relocation diffs
    for ri, di in pairs:
        r, d = retail[ri], decomp[di]
        if r.reloc is None and d.reloc is None:
            # Check string-base offset drift: addi rD, rBase, off1 vs off2 when preceded by @stringBase0
            if (
                r.opcode == "addi" and d.opcode == "addi"
                and r.operands[1] != 0 and d.operands[1] != 0
                and r.operands[2] != d.operands[2]
                and const_ev is None
            ):
                # Look back a few instructions for a .rodata / @stringBase0 reloc
                for k in range(max(0, ri - 12), ri):
                    rk = retail[k].reloc
                    dk = decomp[min(k, len(decomp) - 1)].reloc
                    if (rk and rk.is_pool) or (dk and dk.is_pool):
                        if any(
                            (x.reloc and ("stringBase" in x.reloc.symbol or x.reloc.section == ".rodata"))
                            for x in retail[max(0, ri - 12):ri] + decomp[max(0, di - 12):di]
                        ):
                            const_ev = f"constant_pool: string offset +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"
                            break
            continue

        if r.reloc is not None and d.reloc is not None:
            pair_is_pool = (r.reloc.is_pool or d.reloc.is_pool) and not (
                r.reloc.is_known_non_pool_section or d.reloc.is_known_non_pool_section
            )
            if instructions_identical:
                if not _reloc_exact_equal(r.reloc, d.reloc):
                    if pair_is_pool:
                        if const_ev is None:
                            const_ev = f"constant_pool: +{r.offset:03x} {r.asm} vs {d.asm}"
                    else:
                        if reloc_only_ev is None:
                            detail = ""
                            if r.reloc.symbol == d.reloc.symbol and r.reloc.addend == d.reloc.addend:
                                detail = f" (sec/size {r.reloc.section}/{r.reloc.sym_size} vs {d.reloc.section}/{d.reloc.sym_size})"
                            reloc_only_ev = f"reloc_symbol_only: +{r.offset:03x} {r.asm} vs {d.asm}{detail}"
            else:
                if not _reloc_benign_same(r.reloc, d.reloc):
                    if pair_is_pool:
                        if const_ev is None:
                            const_ev = f"constant_pool: +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"
        else:
            # One side has a relocation and the other does not (e.g. lfs from .sdata2 vs lis/addi/li)
            rel = r.reloc or d.reloc
            if rel is not None and rel.is_pool and const_ev is None:
                const_ev = f"constant_pool: +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"

    # 2. Check unmatched hunks for lis/addi immediate materialization vs lfs/lfd pool load
    if const_ev is None:
        for tag, i1, i2, j1, j2 in opcodes:
            if tag == "equal":
                continue
            r_hunk = retail[i1:i2]
            d_hunk = decomp[j1:j2]
            r_has_pool = any(x.reloc and x.reloc.is_pool and x.opcode in {op.value for op in _POOL_LOAD_OPCODES} for x in r_hunk)
            d_has_pool = any(x.reloc and x.reloc.is_pool and x.opcode in {op.value for op in _POOL_LOAD_OPCODES} for x in d_hunk)
            r_has_imm = any(x.opcode in {op.value for op in _IMM_MATERIALIZE_OPCODES} for x in r_hunk)
            d_has_imm = any(x.opcode in {op.value for op in _IMM_MATERIALIZE_OPCODES} for x in d_hunk)
            if (r_has_pool and d_has_imm and not d_has_pool) or (d_has_pool and r_has_imm and not r_has_pool):
                r_s = r_hunk[0].asm if r_hunk else "<none>"
                d_s = d_hunk[0].asm if d_hunk else "<none>"
                const_ev = f"constant_pool: pool-vs-imm {r_s} vs {d_s}"
                break

    return const_ev, reloc_only_ev


def _callee_arg_limits(symbol: str) -> tuple[set[int] | None, set[int] | None]:
    """Return ``(allowed_gprs, allowed_fprs)`` inferred from MWCC mangling, or (None, None)."""
    if not symbol:
        return None, None
    if _MEMBER_VOID_RE.match(symbol):
        return {3}, set()
    if _NONMEMBER_VOID_RE.match(symbol):
        return set(), set()
    return None, None


def _detect_call_signature(
    retail: Sequence[Insn],
    decomp: Sequence[Insn],
    pairs: Sequence[tuple[int, int]],
    r_to_d: Mapping[int, int],
    is_global_regalloc_only: bool,
) -> str | None:
    if is_global_regalloc_only:
        return None

    def _live_arg_window(
        insns: Sequence[Insn],
        call_idx: int,
        allowed_gprs: set[int] | None,
        allowed_fprs: set[int] | None,
    ) -> list[tuple[int, Insn]]:
        """Collect instructions that stage a value into an arg reg live-to-call.

        Walks backward within the basic block and skips registers that are
        overwritten before the call or consumed as inputs by another
        instruction (local scratch temps rather than call arguments).
        """
        win: list[tuple[int, Insn]] = []
        already_set: set[tuple[str, int]] = set()
        consumed_before_call: set[tuple[str, int]] = set()
        for k in range(call_idx - 1, max(-1, call_idx - 10), -1):
            ins = insns[k]
            if ins.is_control_flow:
                break
            dreg = ins.def_reg
            if dreg is not None:
                rc, rn = dreg
                is_arg = (
                    (rc == "gpr" and rn in _ARG_GPRS and (allowed_gprs is None or rn in allowed_gprs))
                    or (rc == "fpr" and rn in _ARG_FPRS and (allowed_fprs is None or rn in allowed_fprs))
                )
                if is_arg and dreg not in already_set and dreg not in consumed_before_call:
                    win.append((k, ins))
                    already_set.add(dreg)
            for u in ins.use_regs:
                if u != dreg:
                    consumed_before_call.add(u)
        win.reverse()
        return win

    for ri, di in pairs:
        r, d = retail[ri], decomp[di]
        if not (r.is_call and d.is_call) or r.is_stack_helper_call or d.is_stack_helper_call:
            continue
        callee_sym = r.reloc.symbol if r.reloc else ""
        if r.reloc and d.reloc:
            if _is_callee_signature_mangle_diff(r.reloc.symbol, d.reloc.symbol):
                return f"call_signature: callee +{r.offset:03x} {r.reloc.symbol} vs {d.reloc.symbol}"
            if not _same_callee_identity(r.reloc.symbol, d.reloc.symbol):
                continue

        allowed_gprs, allowed_fprs = _callee_arg_limits(callee_sym)
        if allowed_gprs is not None and not allowed_gprs and allowed_fprs is not None and not allowed_fprs:
            continue

        r_win = _live_arg_window(retail, ri, allowed_gprs, allowed_fprs)
        d_win = _live_arg_window(decomp, di, allowed_gprs, allowed_fprs)
        r_arg_regs = {ins.def_reg for _, ins in r_win}
        d_arg_regs = {ins.def_reg for _, ins in d_win}

        # Check whether either side had a control-flow barrier inside the 10-insn lookback;
        # if so, an arg reg set before the branch on one side is not a missing argument.
        r_barrier = any(retail[k].is_control_flow for k in range(max(0, ri - 10), ri))
        d_barrier = any(decomp[k].is_control_flow for k in range(max(0, di - 10), di))

        # 1. Different set of live-to-call argument registers staged before the call
        if r_arg_regs != d_arg_regs and not (r_barrier or d_barrier):
            extra_r = sorted(r_arg_regs - d_arg_regs)
            extra_d = sorted(d_arg_regs - r_arg_regs)
            staged_both = r_arg_regs & d_arg_regs
            max_shared_gpr = max((n for c, n in staged_both if c == "gpr"), default=2)
            max_shared_fpr = max((n for c, n in staged_both if c == "fpr"), default=0)
            plausible = [
                (c, n) for (c, n) in (extra_r + extra_d)
                if (c == "gpr" and n <= max(4, max_shared_gpr + 1))
                or (c == "fpr" and n <= max(2, max_shared_fpr + 1))
            ]
            if plausible:
                r_lbl = ",".join(f"{'f' if c == 'fpr' else 'r'}{n}" for c, n in extra_r) or "none"
                d_lbl = ",".join(f"{'f' if c == 'fpr' else 'r'}{n}" for c, n in extra_d) or "none"
                callee = callee_sym or f"+0x{r.offset:x}"
                return f"call_signature: before {callee} arg regs R-only={r_lbl} D-only={d_lbl}"

        # 2. Same arg registers: compare the staging instruction for each arg register
        r_last = {ins.def_reg: (idx, ins) for idx, ins in r_win}
        d_last = {ins.def_reg: (idx, ins) for idx, ins in d_win}
        has_rodata_base_nearby = any(
            x.reloc and ("stringBase" in x.reloc.symbol or x.reloc.section == ".rodata")
            for x in retail[max(0, ri - 24):ri] + decomp[max(0, di - 24):di]
        )
        for reg in sorted(r_arg_regs & d_arg_regs):
            _, rins = r_last[reg]
            _, dins = d_last[reg]
            if rins.non_reg_sig != dins.non_reg_sig:
                if rins.opcode == dins.opcode and rins.is_sp_mem_or_addr and dins.is_sp_mem_or_addr:
                    continue
                if rins.opcode == dins.opcode and rins.reloc and dins.reloc and _reloc_benign_same(rins.reloc, dins.reloc):
                    continue
                # Skip pure reloc pool diffs or @stringBase0 offset diffs (handled by constant_pool)
                if rins.opcode == dins.opcode and rins.reloc and dins.reloc and rins.reloc.is_pool and dins.reloc.is_pool:
                    continue
                if (
                    has_rodata_base_nearby
                    and rins.opcode == "addi" and dins.opcode == "addi"
                    and rins.operands[1] != 0 and dins.operands[1] != 0
                ):
                    continue
                callee = callee_sym or f"+0x{r.offset:x}"
                return f"call_signature: before {callee} {rins.asm} vs {dins.asm}"

        # 3. Swapped argument registers (aligned staging insn writes a different arg dest reg)
        for r_idx, rins in r_win:
            span = r_to_d.get(r_idx)
            if span is not None and span[0] == span[1] and 0 <= span[0] < len(decomp):
                dins = decomp[span[0]]
                if (
                    rins.non_reg_sig == dins.non_reg_sig
                    and rins.def_reg != dins.def_reg
                    and rins.def_reg is not None
                    and dins.def_reg is not None
                    and rins.def_reg[0] == dins.def_reg[0]
                    and (
                        (rins.def_reg[0] == "gpr" and rins.def_reg[1] in _ARG_GPRS and dins.def_reg[1] in _ARG_GPRS)
                        or (rins.def_reg[0] == "fpr" and rins.def_reg[1] in _ARG_FPRS and dins.def_reg[1] in _ARG_FPRS)
                    )
                    and rins.def_reg in d_arg_regs
                    and dins.def_reg in r_arg_regs
                ):
                    callee = callee_sym or f"+0x{r.offset:x}"
                    return f"call_signature: swapped arg reg before {callee} {rins.asm} vs {dins.asm}"

    return None


def _build_diff_excerpt(
    retail: Sequence[Insn],
    decomp: Sequence[Insn],
    opcodes: Sequence[tuple[str, int, int, int, int]],
    r_to_d: Mapping[int, int],
    max_lines: int = 6,
) -> str:
    """Render a compact, readable diff excerpt of the first few genuine differences."""
    lines: list[str] = []
    for tag, i1, i2, j1, j2 in opcodes:
        if len(lines) >= max_lines:
            break
        if tag == "equal":
            for k in range(i2 - i1):
                if len(lines) >= max_lines:
                    break
                ri, di = i1 + k, j1 + k
                r, d = retail[ri], decomp[di]
                if r.is_internal_branch and r.non_reg_sig == d.non_reg_sig and _branch_targets_equivalent(r, d, r_to_d):
                    continue
                if _insn_words_match_modulo_reloc(r, d) and _reloc_exact_equal(r.reloc, d.reloc):
                    continue
                if _insn_words_match_modulo_reloc(r, d) and _reloc_benign_same(r.reloc, d.reloc):
                    continue
                lines.append(f"  ~ +{r.offset:03x}/+{d.offset:03x}: R: {r.asm}  |  D: {d.asm}")
        else:
            for ri in range(i1, min(i2, i1 + 3)):
                if len(lines) >= max_lines:
                    break
                lines.append(f"  - R+{retail[ri].offset:03x}: {retail[ri].asm}")
            for di in range(j1, min(j2, j1 + 3)):
                if len(lines) >= max_lines:
                    break
                lines.append(f"  + D+{decomp[di].offset:03x}: {decomp[di].asm}")
    if not lines:
        # Fallback: show first exact reloc/meta diff if all instructions were identical
        for r, d in zip(retail, decomp):
            if not _reloc_exact_equal(r.reloc, d.reloc):
                detail = ""
                if r.reloc and d.reloc and r.reloc.symbol == d.reloc.symbol and r.reloc.addend == d.reloc.addend:
                    detail = f" [sec/size {r.reloc.section}/{r.reloc.sym_size} vs {d.reloc.section}/{d.reloc.sym_size}]"
                lines.append(f"  ~ +{r.offset:03x}: R: {r.asm}  |  D: {d.asm}{detail}")
                if len(lines) >= max_lines:
                    break
    return "\n".join(lines)


def classify_instructions(
    retail: Sequence[Insn],
    decomp: Sequence[Insn],
) -> Classification:
    """Classify the residual between two decoded PowerPC instruction lists.

    Pure function operating strictly on ``Insn`` sequences so it can be unit-
    tested directly on small synthetic fixtures.
    """
    opcodes = _align_instructions(retail, decomp)
    r_to_d, pairs = _build_index_maps(opcodes, len(retail), len(decomp))

    instructions_identical = (
        len(retail) == len(decomp)
        and all(_insn_words_match_modulo_reloc(r, d) for r, d in zip(retail, decomp))
    )

    excerpt = _build_diff_excerpt(retail, decomp, opcodes, r_to_d)

    # 1. Identical instructions -> reloc_symbol_only / constant_pool / stack_frame (savegpr)
    if instructions_identical:
        classes: list[str] = []
        evidences: list[str] = []
        # Check if a differing reloc is a compiler save/restore helper (_savegpr_*, _restgpr_*, etc.)
        for r, d in zip(retail, decomp):
            if (r.is_stack_helper_call or d.is_stack_helper_call) and not _reloc_exact_equal(r.reloc, d.reloc):
                classes.append("stack_frame")
                evidences.append(f"stack_frame: save/restore +{r.offset:03x} {r.asm} vs {d.asm}")
                break
        const_ev, reloc_only_ev = _detect_constant_pool_and_relocs(
            retail, decomp, opcodes, pairs, instructions_identical=True
        )
        # Also check if a paired bl has a mangled signature diff
        for r, d in zip(retail, decomp):
            if r.is_call and d.is_call and not r.is_stack_helper_call and r.reloc and d.reloc and _is_callee_signature_mangle_diff(r.reloc.symbol, d.reloc.symbol):
                classes.append("call_signature")
                evidences.append(f"call_signature: +{r.offset:03x} {r.reloc.symbol} vs {d.reloc.symbol}")
                break
        if const_ev:
            classes.append("constant_pool")
            evidences.append(const_ev)
        if reloc_only_ev and "stack_frame" not in classes:
            classes.append("reloc_symbol_only")
            evidences.append(reloc_only_ev)
        if not classes:
            return Classification(("unknown",), "instructions and relocations appear identical (check report freshness / data section)", excerpt)
        ordered = tuple(c for c in CLASS_ORDER if c in classes)
        return Classification(ordered, evidences[0], excerpt)

    # 2. Pure global register-renaming bijection -> regalloc_only
    is_global_bijection, reg_map = _check_global_reg_bijection(retail, decomp)
    if is_global_bijection:
        first_pair = next((f"+{r.offset:03x} {r.asm} vs {d.asm}" for r, d in zip(retail, decomp) if r.reg_fields != d.reg_fields), "")
        mapping_str = ", ".join(
            f"{'f' if c == 'fpr' else 'r'}{k}->{'f' if c == 'fpr' else 'r'}{v}"
            for (c, k), v in sorted(reg_map.items())[:6]
        )
        return Classification(
            ("regalloc_only",),
            f"regalloc_only ({mapping_str}): {first_pair}",
            excerpt,
        )

    # 3. Multi-label residual detection for all non-trivial diffs
    classes_found: list[str] = []
    evidences: list[str] = []

    is_pure_sched, sched_ev = _detect_schedule_order(retail, decomp, opcodes)
    if is_pure_sched and sched_ev:
        return Classification(("schedule_order",), sched_ev, excerpt)

    stack_ev = _detect_stack_frame(retail, decomp, opcodes, pairs)
    if stack_ev:
        classes_found.append("stack_frame")
        evidences.append(stack_ev)

    branch_ev = _detect_branch_shape(retail, decomp, opcodes, r_to_d, pairs)
    if branch_ev:
        classes_found.append("branch_shape")
        evidences.append(branch_ev)

    inline_ev = _detect_inline_diff(retail, decomp, opcodes, pairs)
    if inline_ev:
        classes_found.append("inline_diff")
        evidences.append(inline_ev)

    const_ev, _ = _detect_constant_pool_and_relocs(
        retail, decomp, opcodes, pairs, instructions_identical=False
    )
    if const_ev:
        classes_found.append("constant_pool")
        evidences.append(const_ev)

    if sched_ev:
        classes_found.append("schedule_order")
        evidences.append(sched_ev)

    call_sig_ev = _detect_call_signature(retail, decomp, pairs, r_to_d, is_global_regalloc_only=False)
    if call_sig_ev:
        classes_found.append("call_signature")
        evidences.append(call_sig_ev)

    # Check partial / non-bijective register diffs (and commutative operand swaps)
    reg_diffs: list[tuple[Insn, Insn]] = []
    comm_diffs: list[tuple[Insn, Insn]] = []
    for ri, di in pairs:
        r, d = retail[ri], decomp[di]
        if _is_pure_reg_diff(r, d, r_to_d):
            if _is_commutative_operand_swap(r, d):
                comm_diffs.append((r, d))
            else:
                # Skip prologue/epilogue save-restore if stack_frame already explains it
                if stack_ev and _is_prologue_or_epilogue_save_restore(r, ri, len(retail)):
                    continue
                reg_diffs.append((r, d))

    # Avoid double-tagging a lone call-arg register swap as regalloc_permutation_partial
    if reg_diffs and not (len(reg_diffs) == 1 and call_sig_ev and not comm_diffs):
        r0, d0 = reg_diffs[0]
        # Check if ALL instruction diffs are reg-only (plus e.g. constant_pool) with a valid bijection
        # when ignoring constant_pool relocs — if so and no other structural class fired except constant_pool,
        # check whether it's a partial permutation or a bijection + constant_pool.
        classes_found.append("regalloc_permutation_partial")
        evidences.append(f"regalloc_permutation_partial ({len(reg_diffs)} insns): +{r0.offset:03x} {r0.asm} vs +{d0.offset:03x} {d0.asm}")
    elif comm_diffs:
        r0, d0 = comm_diffs[0]
        classes_found.append("regalloc_permutation_partial")
        evidences.append(f"regalloc_permutation_partial (commutative swap): +{r0.offset:03x} {r0.asm} vs +{d0.offset:03x} {d0.asm}")

    # Small length diff (±1..3 instructions)
    len_delta = len(decomp) - len(retail)
    if 1 <= abs(len_delta) <= 3:
        # Check if there is at least one unmatched non-frame, non-call instruction, OR no other class explained the delta
        unmatched_extra: list[str] = []
        for tag, i1, i2, j1, j2 in opcodes:
            if tag == "delete":
                for i in range(i1, i2):
                    ins = retail[i]
                    if not ins.is_stack_helper_call and not ins.is_call and not _is_prologue_or_epilogue_save_restore(ins, i, len(retail)):
                        unmatched_extra.append(f"-{ins.asm}")
            elif tag == "insert":
                for j in range(j1, j2):
                    ins = decomp[j]
                    if not ins.is_stack_helper_call and not ins.is_call and not _is_prologue_or_epilogue_save_restore(ins, j, len(decomp)):
                        unmatched_extra.append(f"+{ins.asm}")
            elif tag == "replace" and (i2 - i1) != (j2 - j1):
                if (i2 - i1) > (j2 - j1):
                    for i in range(i1 + (j2 - j1), i2):
                        ins = retail[i]
                        if not ins.is_call and not _is_prologue_or_epilogue_save_restore(ins, i, len(retail)):
                            unmatched_extra.append(f"-{ins.asm}")
                else:
                    for j in range(j1 + (i2 - i1), j2):
                        ins = decomp[j]
                        if not ins.is_call and not _is_prologue_or_epilogue_save_restore(ins, j, len(decomp)):
                            unmatched_extra.append(f"+{ins.asm}")
        if unmatched_extra or not (stack_ev or inline_ev or branch_ev):
            classes_found.append("length_diff_small")
            sample_extra = ", ".join(unmatched_extra[:3]) if unmatched_extra else f"delta={len_delta:+d} insns"
            evidences.append(f"length_diff_small ({len_delta:+d} insns): {sample_extra}")

    if not classes_found:
        # Build evidence from the first structural diff
        ev = "unknown"
        for tag, i1, i2, j1, j2 in opcodes:
            if tag == "equal":
                for k in range(i2 - i1):
                    r, d = retail[i1 + k], decomp[j1 + k]
                    if r.is_internal_branch and r.non_reg_sig == d.non_reg_sig and _branch_targets_equivalent(r, d, r_to_d):
                        continue
                    if not _insn_words_match_modulo_reloc(r, d):
                        ev = f"unknown: +{r.offset:03x} {r.asm} vs +{d.offset:03x} {d.asm}"
                        break
                if ev != "unknown":
                    break
            else:
                r_s = retail[i1].asm if i1 < i2 else "<none>"
                d_s = decomp[j1].asm if j1 < j2 else "<none>"
                ev = f"unknown ({tag}): {r_s} vs {d_s}"
                break
        return Classification(("unknown",), ev, excerpt)

    ordered = tuple(c for c in CLASS_ORDER if c in classes_found)
    return Classification(ordered, evidences[0], excerpt)


# ── ELF / Project reader ───────────────────────────────────────────────────


class _ObjectContext:
    """Cached ELF symbol, section, and relocation-target metadata for one .o."""

    def __init__(self, path: Path) -> None:
        from tools.coop.lib.weak_dedup import _Elf
        from tools.ppc_equivalence.elf_symbols import list_allocatable_sections, list_code_functions

        self.path = path
        self.functions = list_code_functions(path)
        self.sections = {s.name: s for s in list_allocatable_sections(path)}
        elf = _Elf(path.read_bytes())
        self.reloc_meta: dict[tuple[str, int], tuple[str, int, int, int, str | None, int]] = {}
        for sh_idx, target_sec in elf.rela_target.items():
            sec_name = elf.names[target_sec]
            for roff, info, addend in elf.relas(sh_idx):
                sym_idx = info >> 8
                sym = elf.syms[sym_idx]
                sym_sec = elf.names[sym[5]] if 0 < sym[5] < len(elf.names) else None
                # (sym_name, st_value, st_size, binding, sym_section, addend)
                self.reloc_meta[(sec_name, roff)] = (
                    elf.symnames[sym_idx],
                    sym[1],
                    sym[2],
                    sym[3] >> 4,
                    sym_sec,
                    addend,
                )

    def build_reloc_map(
        self,
        fn: Any,
        *,
        layout: Any = None,
        section_bases: Mapping[str, int] | None = None,
    ) -> dict[int, RelocInfo]:
        from tools.coop.lib.full_match import _target

        bases = section_bases or {}
        out: dict[int, RelocInfo] = {}
        for rel in fn.relocations:
            if rel.relocation_type == 0:
                continue
            insn_off = rel.offset & ~3
            meta = self.reloc_meta.get((fn.section_name, fn.value + rel.offset))
            sym_sec: str | None = None
            sym_size: int | None = None
            data_bytes: bytes | None = None
            if meta is not None:
                _, st_val, st_size, _, sym_sec, _ = meta
                sym_size = st_size
                if sym_sec in _POOL_SECTIONS and sym_sec in self.sections:
                    sec = self.sections[sym_sec]
                    start = st_val + (rel.addend or 0)
                    span = st_size if 0 < st_size <= 16 else 8
                    if 0 <= start < len(sec.data):
                        data_bytes = sec.data[start:min(start + span, len(sec.data))]
            resolved_addr: int | None = None
            if layout is not None:
                try:
                    t = _target(fn, rel, layout, dict(bases), None)
                    if t is not None and t[0] == "address":
                        resolved_addr = int(t[1])
                except Exception:
                    pass
            out[insn_off] = RelocInfo(
                reloc_type=rel.relocation_type,
                symbol=rel.symbol,
                addend=rel.addend or 0,
                section=sym_sec,
                sym_size=sym_size,
                resolved_addr=resolved_addr,
                data_bytes=data_bytes,
            )
        return out


def size_bucket(size: int) -> str:
    for label, lo, hi in SIZE_BUCKETS:
        if hi is None:
            if size > lo:
                return label
        elif lo == 0:
            if size <= hi:
                return label
        else:
            if lo < size <= hi:
                return label
    return ">0x1000"


def classify_report(
    root: Path,
    *,
    report_path: Path,
    region: str | None = None,
    min_pct: float = 90.0,
    max_pct: float = 100.0,
    unit_filter: str | None = None,
) -> list[dict[str, Any]]:
    """Classify all unmatched functions in ``report_path`` with ``min_pct <= pct < max_pct``."""
    from tools.coop.lib.config import load_config
    from tools.coop.lib.full_match import load_layout, pair_function, recover_retail_names, unit_section_bases
    from tools.coop.lib.project import Project

    cfg = load_config(None, root)
    if region:
        cfg.region = region
    project = Project(cfg)
    report = json.loads(report_path.read_text(encoding="utf-8"))
    units_map = {u.name: u for u in project.load_objdiff_units()}

    targets_path = root / "tools" / "coop" / "targets.json"
    target_rows = json.loads(targets_path.read_text(encoding="utf-8")).get("targets", []) if targets_path.is_file() else []

    try:
        layout = load_layout(root, cfg.region)
    except Exception:
        layout = None

    obj_cache: dict[Path, _ObjectContext] = {}
    retail_fn_cache: dict[str, list[Any]] = {}
    bases_cache: dict[str, dict[str, int]] = {}
    results: list[dict[str, Any]] = []

    for raw_unit in report.get("units", []):
        uname = str(raw_unit.get("name", ""))
        if unit_filter and unit_filter not in uname:
            continue
        near = [
            f for f in raw_unit.get("functions", [])
            if f.get("fuzzy_match_percent") is not None
            and min_pct <= float(f["fuzzy_match_percent"]) < max_pct
        ]
        if not near:
            continue

        unit = units_map.get(uname)
        if unit is None or not unit.target_path or not unit.base_path:
            continue
        if not unit.target_path.is_file() or not unit.base_path.is_file():
            continue

        tu_path = ""
        if unit.source_path is not None:
            try:
                tu_path = str(unit.source_path.relative_to(root))
            except ValueError:
                tu_path = str(unit.source_path)

        if unit.target_path not in obj_cache:
            obj_cache[unit.target_path] = _ObjectContext(unit.target_path)
        if unit.base_path not in obj_cache:
            obj_cache[unit.base_path] = _ObjectContext(unit.base_path)
        r_ctx = obj_cache[unit.target_path]
        d_ctx = obj_cache[unit.base_path]

        if uname not in retail_fn_cache:
            retail_fn_cache[uname] = recover_retail_names(
                r_ctx.functions, root, cfg.region, uname, target_rows
            )
            try:
                bases_cache[uname] = unit_section_bases(root, cfg.region, uname)
            except Exception:
                bases_cache[uname] = {}

        r_fns = retail_fn_cache[uname]
        d_fns = d_ctx.functions
        bases = bases_cache[uname]

        for fn in near:
            sym = str(fn.get("name", ""))
            pct = float(fn["fuzzy_match_percent"])
            rf = pair_function(r_fns, sym)
            df = pair_function(d_fns, sym)
            if rf is None or df is None:
                results.append({
                    "unit": uname,
                    "symbol": sym,
                    "size": int(fn.get("size", 0)),
                    "decomp_size": 0,
                    "pct": round(pct, 4),
                    "classes": ["unknown"],
                    "evidence": "symbol missing or ambiguous in retail/decomp object",
                    "tu_path": tu_path,
                    "diff_excerpt": "",
                })
                continue

            r_rel = r_ctx.build_reloc_map(rf, layout=layout, section_bases=bases)
            d_rel = d_ctx.build_reloc_map(df, layout=layout, section_bases=bases)
            r_insns = decode_code(rf.code, r_rel)
            d_insns = decode_code(df.code, d_rel)
            cls = classify_instructions(r_insns, d_insns)

            results.append({
                "unit": uname,
                "symbol": sym,
                "size": rf.size,
                "decomp_size": df.size,
                "pct": round(pct, 4),
                "classes": list(cls.classes),
                "evidence": cls.evidence,
                "tu_path": tu_path,
                "diff_excerpt": cls.diff_excerpt,
            })

    return results


# ── Markdown summary generation ────────────────────────────────────────────


def render_summary(
    records: Sequence[Mapping[str, Any]],
    *,
    min_pct: float = 90.0,
    report_path: str = "",
) -> str:
    total = len(records)
    total_bytes = sum(int(r["size"]) for r in records)

    class_recs: dict[str, list[Mapping[str, Any]]] = defaultdict(list)
    exclusive_counts: Counter[str] = Counter()
    for r in records:
        cs = list(r.get("classes") or ["unknown"])
        for c in cs:
            class_recs[c].append(r)
        if len(cs) == 1:
            exclusive_counts[cs[0]] += 1

    present_classes = [c for c in CLASS_ORDER if class_recs.get(c)] + [
        c for c in sorted(class_recs) if c not in CLASS_ORDER
    ]

    lines: list[str] = []
    lines.append(f"# Near-Miss Residual Classification Summary (>= {min_pct:.1f}%)")
    lines.append("")
    if report_path:
        lines.append(f"- Source report: `{report_path}`")
    lines.append(f"- Total near-miss functions: **{total:,}** ({total_bytes:,} bytes, 0x{total_bytes:x})")
    lines.append("- Note: functions may carry multiple tags; `Exclusive` counts functions with only that single tag.")
    lines.append("")

    # 1. Counts per class
    lines.append("## 1. Counts per class")
    lines.append("")
    lines.append("| Class | Count | % Near-Misses | Exclusive | Bytes | % Bytes |")
    lines.append("|---|---:|---:|---:|---:|---:|")
    for c in present_classes:
        rs = class_recs[c]
        cnt = len(rs)
        b = sum(int(r["size"]) for r in rs)
        pct_n = (100.0 * cnt / total) if total else 0.0
        pct_b = (100.0 * b / total_bytes) if total_bytes else 0.0
        lines.append(f"| `{c}` | {cnt:,} | {pct_n:.1f}% | {exclusive_counts[c]:,} | {b:,} | {pct_b:.1f}% |")
    lines.append("")

    # 2. Class x size bucket
    lines.append("## 2. Class × Size Bucket")
    lines.append("")
    bucket_names = [b[0] for b in SIZE_BUCKETS]
    lines.append("| Class | " + " | ".join(f"`{b}`" for b in bucket_names) + " | Total |")
    lines.append("|---|" + "---:|" * (len(bucket_names) + 1))
    for c in present_classes:
        rs = class_recs[c]
        bc = Counter(size_bucket(int(r["size"])) for r in rs)
        row = " | ".join(f"{bc[b]:,}" for b in bucket_names)
        lines.append(f"| `{c}` | {row} | {len(rs):,} |")
    lines.append("")

    # 3. Top units per class
    lines.append("## 3. Top Units per Class")
    lines.append("")
    for c in present_classes:
        rs = class_recs[c]
        by_unit: dict[str, list[Mapping[str, Any]]] = defaultdict(list)
        for r in rs:
            by_unit[str(r["unit"])].append(r)
        top = sorted(
            by_unit.items(),
            key=lambda kv: (-len(kv[1]), -sum(int(x["size"]) for x in kv[1]), kv[0]),
        )[:5]
        lines.append(f"### `{c}` ({len(rs):,} functions)")
        lines.append("")
        lines.append("| Unit | TU Path | Functions | Bytes |")
        lines.append("|---|---|---:|---:|")
        for uname, ulist in top:
            ub = sum(int(x["size"]) for x in ulist)
            tu = ulist[0].get("tu_path", "")
            lines.append(f"| `{uname}` | `{tu}` | {len(ulist)} | {ub:,} |")
        lines.append("")

    # 4. 5 representative examples per class
    lines.append("## 4. Representative Examples per Class")
    lines.append("")
    for c in present_classes:
        rs = class_recs[c]
        # Prefer exclusive examples first, then highest match %, spread across distinct units
        ranked = sorted(
            rs,
            key=lambda r: (
                0 if len(r["classes"]) == 1 else 1,
                -float(r["pct"]),
                int(r["size"]),
                str(r["symbol"]),
            ),
        )
        chosen: list[Mapping[str, Any]] = []
        seen_units: set[str] = set()
        for r in ranked:
            if str(r["unit"]) not in seen_units:
                chosen.append(r)
                seen_units.add(str(r["unit"]))
                if len(chosen) >= 5:
                    break
        if len(chosen) < 5:
            for r in ranked:
                if r not in chosen:
                    chosen.append(r)
                    if len(chosen) >= 5:
                        break
        lines.append(f"### `{c}`")
        lines.append("")
        for ex in chosen:
            cls_str = ", ".join(ex["classes"])
            lines.append(
                f"- **`{ex['symbol']}`** (`{ex['unit']}`, `{ex.get('tu_path', '')}`, "
                f"0x{int(ex['size']):x}B, {float(ex['pct']):.2f}%, tags: `{cls_str}`)"
            )
            lines.append(f"  - Evidence: `{ex['evidence']}`")
            excerpt = str(ex.get("diff_excerpt") or "").strip()
            if excerpt:
                lines.append("  ```text")
                for el in excerpt.splitlines()[:6]:
                    lines.append("  " + el)
                lines.append("  ```")
        lines.append("")

    return "\n".join(lines)


# ── CLI ────────────────────────────────────────────────────────────────────


def _parse_args(argv: Sequence[str] | None = None) -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Classify near-miss function residuals.")
    p.add_argument("--min-pct", type=float, default=90.0, help="minimum fuzzy_match_percent (default: 90.0)")
    p.add_argument("--max-pct", type=float, default=100.0, help="exclusive upper bound on fuzzy_match_percent (default: 100.0)")
    p.add_argument("--report", help="path to objdiff report.json (default: build/<region>/report.json)")
    p.add_argument("--region", help="override configured region")
    p.add_argument("--unit", help="optional unit substring filter")
    p.add_argument("--json", dest="json_out", help="write per-function classification JSON to PATH")
    p.add_argument("--summary", dest="summary_out", help="write Markdown summary report to PATH")
    return p.parse_args(argv)


def main(argv: Sequence[str] | None = None) -> int:
    args = _parse_args(argv)
    from tools.coop.lib.config import load_config

    cfg = load_config(None, _REPO)
    region = args.region or cfg.region
    report_path = Path(args.report) if args.report else _REPO / "build" / region / "report.json"
    if not report_path.is_file():
        print(f"ERROR: report not found: {report_path}", file=sys.stderr)
        return 2

    records = classify_report(
        _REPO,
        report_path=report_path,
        region=region,
        min_pct=args.min_pct,
        max_pct=args.max_pct,
        unit_filter=args.unit,
    )

    if args.json_out:
        out_p = Path(args.json_out)
        out_p.parent.mkdir(parents=True, exist_ok=True)
        out_p.write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8")

    summary_md = render_summary(records, min_pct=args.min_pct, report_path=str(report_path))
    if args.summary_out:
        sum_p = Path(args.summary_out)
        sum_p.parent.mkdir(parents=True, exist_ok=True)
        sum_p.write_text(summary_md + "\n", encoding="utf-8")
    elif not args.json_out:
        print(summary_md)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())

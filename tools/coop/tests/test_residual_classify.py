"""Unit tests for tools/coop/residual_classify.py using synthetic PPC fixtures."""

from __future__ import annotations

import unittest

from tools.coop.residual_classify import (
    CLASS_ORDER,
    RelocInfo,
    classify_instructions,
    decode_word_to_insn,
    render_summary,
    size_bucket,
)
from tools.ppc_equivalence.ir import (
    R_PPC_ADDR16_HA,
    R_PPC_ADDR16_LO,
    R_PPC_EMB_SDA21,
    R_PPC_REL24,
)


# ── Mini PowerPC32 instruction encoders for synthetic test fixtures ────────

def _addi(rt: int, ra: int, simm: int) -> int:
    return (14 << 26) | (rt << 21) | (ra << 16) | (simm & 0xFFFF)

def _li(rt: int, simm: int) -> int:
    return _addi(rt, 0, simm)

def _lis(rt: int, simm: int) -> int:
    return (15 << 26) | (rt << 21) | (simm & 0xFFFF)

def _ori(ra: int, rs: int, uimm: int) -> int:
    return (24 << 26) | (rs << 21) | (ra << 16) | (uimm & 0xFFFF)

def _nop() -> int:
    return 0x60000000

def _mr(ra: int, rs: int) -> int:
    return (31 << 26) | (rs << 21) | (ra << 16) | (rs << 11) | (444 << 1)

def _add(rt: int, ra: int, rb: int) -> int:
    return (31 << 26) | (rt << 21) | (ra << 16) | (rb << 11) | (266 << 1)

def _lwz(rt: int, ra: int, disp: int) -> int:
    return (32 << 26) | (rt << 21) | (ra << 16) | (disp & 0xFFFF)

def _stw(rs: int, ra: int, disp: int) -> int:
    return (36 << 26) | (rs << 21) | (ra << 16) | (disp & 0xFFFF)

def _stwu(rs: int, ra: int, disp: int) -> int:
    return (37 << 26) | (rs << 21) | (ra << 16) | (disp & 0xFFFF)

def _lmw(rt: int, ra: int, disp: int) -> int:
    return (46 << 26) | (rt << 21) | (ra << 16) | (disp & 0xFFFF)

def _stmw(rs: int, ra: int, disp: int) -> int:
    return (47 << 26) | (rs << 21) | (ra << 16) | (disp & 0xFFFF)

def _lfs(ft: int, ra: int, disp: int) -> int:
    return (48 << 26) | (ft << 21) | (ra << 16) | (disp & 0xFFFF)

def _fadds(fd: int, fa: int, fb: int) -> int:
    return (59 << 26) | (fd << 21) | (fa << 16) | (fb << 11) | (21 << 1)

def _rlwinm(ra: int, rs: int, sh: int, mb: int, me: int, rc: int = 0) -> int:
    return (21 << 26) | (rs << 21) | (ra << 16) | (sh << 11) | (mb << 6) | (me << 1) | rc

def _extsh(ra: int, rs: int) -> int:
    return (31 << 26) | (rs << 21) | (ra << 16) | (954 << 1)

def _cmpwi(ra: int, simm: int, bf: int = 0) -> int:
    return (11 << 26) | (bf << 23) | (ra << 16) | (simm & 0xFFFF)

def _cmplwi(ra: int, uimm: int, bf: int = 0) -> int:
    return (10 << 26) | (bf << 23) | (ra << 16) | (uimm & 0xFFFF)

def _bc(bo: int, bi: int, disp: int) -> int:
    return (16 << 26) | (bo << 21) | (bi << 16) | (disp & 0xFFFC)

def _beq(disp: int) -> int:
    return _bc(12, 2, disp)

def _bne(disp: int) -> int:
    return _bc(4, 2, disp)

def _b(disp: int, lk: int = 0) -> int:
    return (18 << 26) | (disp & 0x03FFFFFC) | lk

def _bl() -> int:
    return _b(0, lk=1)

def _blr() -> int:
    return 0x4E800020


def _seq(items: list[int | tuple[int, RelocInfo]]):
    out = []
    for idx, item in enumerate(items):
        if isinstance(item, tuple):
            word, rel = item
        else:
            word, rel = item, None
        out.append(decode_word_to_insn(word, idx * 4, rel))
    return out


class TestResidualClassify(unittest.TestCase):
    def test_regalloc_only_global_bijection(self) -> None:
        # r30 <-> r31 swapped consistently everywhere; identical structure.
        retail = _seq([
            _mr(30, 3),
            _mr(31, 4),
            _lwz(5, 30, 8),
            _add(3, 5, 31),
            _blr(),
        ])
        decomp = _seq([
            _mr(31, 3),
            _mr(30, 4),
            _lwz(5, 31, 8),
            _add(3, 5, 30),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("regalloc_only",))
        self.assertIn("r30->r31", res.evidence)

    def test_regalloc_permutation_partial_non_bijective(self) -> None:
        # r3 is fixed as arg 0 at entry, then in the second half r5 vs r3 (non-bijective).
        retail = _seq([
            _lwz(4, 3, 0),
            _stw(4, 3, 4),
            _lwz(5, 3, 8),
            _addi(5, 5, 1),
            _stw(5, 3, 8),
            _blr(),
        ])
        decomp = _seq([
            _lwz(4, 3, 0),
            _stw(4, 3, 4),
            _lwz(6, 3, 8),
            _addi(6, 6, 1),
            _stw(6, 3, 8),
            _blr(),
        ])
        # Make it non-bijective: use r5 fixed earlier and swap r5->r6 only in second block.
        retail2 = _seq([
            _lwz(5, 3, 0),
            _stw(5, 3, 4),
            _lwz(5, 3, 8),
            _addi(5, 5, 1),
            _stw(5, 3, 8),
            _blr(),
        ])
        decomp2 = _seq([
            _lwz(5, 3, 0),
            _stw(5, 3, 4),
            _lwz(6, 3, 8),
            _addi(6, 6, 1),
            _stw(6, 3, 8),
            _blr(),
        ])
        # retail/decomp above IS bijective (r5->r6 everywhere)
        self.assertEqual(classify_instructions(retail, decomp).classes, ("regalloc_only",))
        # retail2/decomp2 is partial (r5->r5 first, r5->r6 second)
        res = classify_instructions(retail2, decomp2)
        self.assertEqual(res.classes, ("regalloc_permutation_partial",))

    def test_regalloc_permutation_partial_commutative_swap(self) -> None:
        retail = _seq([
            _lwz(4, 3, 0),
            _lwz(5, 3, 4),
            _add(3, 4, 5),
            _blr(),
        ])
        decomp = _seq([
            _lwz(4, 3, 0),
            _lwz(5, 3, 4),
            _add(3, 5, 4),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("regalloc_permutation_partial",))
        self.assertIn("commutative", res.evidence)

    def test_schedule_order_pure(self) -> None:
        retail = _seq([
            _lwz(4, 3, 0),
            _lwz(5, 3, 4),
            _addi(6, 3, 8),
            _stw(4, 6, 0),
            _stw(5, 6, 4),
            _blr(),
        ])
        decomp = _seq([
            _lwz(5, 3, 4),
            _lwz(4, 3, 0),
            _addi(6, 3, 8),
            _stw(5, 6, 4),
            _stw(4, 6, 0),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("schedule_order",))

    def test_stack_frame_size_and_offsets(self) -> None:
        retail = _seq([
            _stwu(1, 1, -32),
            _stw(31, 1, 28),
            _mr(31, 3),
            _lwz(31, 1, 28),
            _addi(1, 1, 32),
            _blr(),
        ])
        decomp = _seq([
            _stwu(1, 1, -48),
            _stw(31, 1, 44),
            _mr(31, 3),
            _lwz(31, 1, 44),
            _addi(1, 1, 48),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertIn("stack_frame", res.classes)
        self.assertNotIn("inline_diff", res.classes)

    def test_stack_frame_savegpr_not_inline_diff(self) -> None:
        r_save = RelocInfo(R_PPC_REL24, "_savegpr_28")
        d_save = RelocInfo(R_PPC_REL24, "_savegpr_27")
        r_rest = RelocInfo(R_PPC_REL24, "_restgpr_28")
        d_rest = RelocInfo(R_PPC_REL24, "_restgpr_27")
        retail = _seq([
            _stwu(1, 1, -32),
            (_bl(), r_save),
            _li(3, 1),
            (_bl(), r_rest),
            _addi(1, 1, 32),
            _blr(),
        ])
        decomp = _seq([
            _stwu(1, 1, -32),
            (_bl(), d_save),
            _li(3, 1),
            (_bl(), d_rest),
            _addi(1, 1, 32),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertIn("stack_frame", res.classes)
        self.assertNotIn("inline_diff", res.classes)

    def test_branch_shape_polarity_inversion(self) -> None:
        retail = _seq([
            _cmpwi(3, 0),
            _beq(12),
            _li(3, 1),
            _blr(),
            _li(3, 0),
            _blr(),
        ])
        decomp = _seq([
            _cmpwi(3, 0),
            _bne(12),
            _li(3, 0),
            _blr(),
            _li(3, 1),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertIn("branch_shape", res.classes)

    def test_branch_offset_shift_from_length_diff_is_not_branch_shape(self) -> None:
        # 1 extra extsh inside the taken-skip body shifts beq +12 -> beq +16;
        # branch polarity & logical target are identical, so NOT branch_shape.
        retail = _seq([
            _cmpwi(3, 0),
            _beq(12),      # jumps to +0x10 (li r3, 0)
            _addi(3, 3, 1),
            _blr(),
            _li(3, 0),
            _blr(),
        ])
        decomp = _seq([
            _cmpwi(3, 0),
            _beq(16),      # jumps to +0x14 (li r3, 0) — aligned!
            _addi(3, 3, 1),
            _extsh(3, 3),  # +1 insn
            _blr(),
            _li(3, 0),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertIn("length_diff_small", res.classes)
        self.assertNotIn("branch_shape", res.classes)

    def test_constant_pool_sdata2_reloc_diff(self) -> None:
        r_rel = RelocInfo(R_PPC_EMB_SDA21, "lbl_eu_806677F0", section=None, resolved_addr=0x806677F0)
        d_rel = RelocInfo(R_PPC_EMB_SDA21, "@16594", section=".sdata2", resolved_addr=0x806677B0)
        retail = _seq([
            (_lfs(1, 0, 0), r_rel),
            _fadds(1, 1, 2),
            _blr(),
        ])
        decomp = _seq([
            (_lfs(1, 0, 0), d_rel),
            _fadds(1, 1, 2),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("constant_pool",))

    def test_constant_pool_pool_load_vs_lis_addi(self) -> None:
        r_rel = RelocInfo(R_PPC_EMB_SDA21, "@100", section=".sdata2")
        retail = _seq([
            (_lwz(3, 0, 0), r_rel),
            _blr(),
        ])
        decomp = _seq([
            _lis(3, 0x3F80),
            _ori(3, 3, 0),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertIn("constant_pool", res.classes)

    def test_reloc_symbol_only_name_drift(self) -> None:
        r_rel = RelocInfo(R_PPC_REL24, "EffSys_StepSchedules__Fv")
        d_rel = RelocInfo(R_PPC_REL24, "EffSys_StepSchedules")
        retail = _seq([
            (_bl(), r_rel),
            _blr(),
        ])
        decomp = _seq([
            (_bl(), d_rel),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("reloc_symbol_only",))

    def test_reloc_symbol_only_undef_vs_local_section_size(self) -> None:
        r_rel = RelocInfo(R_PPC_EMB_SDA21, "spInstance__Q22cf11CTaskGameCf", section=None, sym_size=0)
        d_rel = RelocInfo(R_PPC_EMB_SDA21, "spInstance__Q22cf11CTaskGameCf", section=".sbss", sym_size=4)
        retail = _seq([
            (_lwz(3, 0, 0), r_rel),
            _blr(),
        ])
        decomp = _seq([
            (_lwz(3, 0, 0), d_rel),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("reloc_symbol_only",))

    def test_inline_diff_missing_call(self) -> None:
        call_a = RelocInfo(R_PPC_REL24, "get__16CfEnumListHolderFv")
        call_b = RelocInfo(R_PPC_REL24, "findFirstCleanObjectId")
        retail = _seq([
            (_bl(), call_a),
            (_bl(), call_b),
            _blr(),
        ])
        decomp = _seq([
            _lwz(3, 3, 4),
            (_bl(), call_b),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertIn("inline_diff", res.classes)

    def test_length_diff_small_extra_rlwinm(self) -> None:
        retail = _seq([
            _lwz(3, 3, 4),
            _addi(3, 3, 1),
            _blr(),
        ])
        decomp = _seq([
            _lwz(3, 3, 4),
            _rlwinm(3, 3, 0, 24, 31),
            _addi(3, 3, 1),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("length_diff_small",))

    def test_call_signature_arg_setup_diff(self) -> None:
        call_rel = RelocInfo(R_PPC_REL24, "SysWinLog_QueueEvent")
        retail = _seq([
            _li(3, 78),
            _li(4, 1),
            (_bl(), call_rel),
            _blr(),
        ])
        decomp = _seq([
            _addi(3, 5, 74),
            _li(4, 1),
            (_bl(), call_rel),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertIn("call_signature", res.classes)

    def test_call_signature_not_triggered_by_global_regalloc(self) -> None:
        call_rel = RelocInfo(R_PPC_REL24, "doWork__FPv")
        retail = _seq([
            _mr(30, 3),
            _mr(3, 30),
            (_bl(), call_rel),
            _blr(),
        ])
        decomp = _seq([
            _mr(31, 3),
            _mr(3, 31),
            (_bl(), call_rel),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("regalloc_only",))
        self.assertNotIn("call_signature", res.classes)

    def test_unknown_fallback_struct_offset(self) -> None:
        # Non-sp struct field offset mismatch on identical opcodes/regs
        retail = _seq([
            _lwz(4, 3, 548),
            _stw(4, 3, 552),
            _blr(),
        ])
        decomp = _seq([
            _lwz(4, 3, 616),
            _stw(4, 3, 620),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("unknown",))
        self.assertIn("548", res.evidence)

    def test_size_bucket_boundaries(self) -> None:
        self.assertEqual(size_bucket(0x4), "<=0x100")
        self.assertEqual(size_bucket(0x100), "<=0x100")
        self.assertEqual(size_bucket(0x104), "0x100-0x400")
        self.assertEqual(size_bucket(0x400), "0x100-0x400")
        self.assertEqual(size_bucket(0x404), "0x400-0x1000")
        self.assertEqual(size_bucket(0x1000), "0x400-0x1000")
        self.assertEqual(size_bucket(0x1004), ">0x1000")

    def test_render_summary_sections(self) -> None:
        records = [
            {
                "unit": "main/kyoshin/Foo",
                "symbol": "foo__Fv",
                "size": 0x80,
                "decomp_size": 0x80,
                "pct": 99.0,
                "classes": ["regalloc_only"],
                "evidence": "regalloc_only (r30->r31): +000 mr r30, r3 vs mr r31, r3",
                "tu_path": "src/kyoshin/Foo.cpp",
                "diff_excerpt": "  ~ +000/+000: R: mr r30, r3  |  D: mr r31, r3",
            },
            {
                "unit": "main/kyoshin/Bar",
                "symbol": "bar__Fv",
                "size": 0x200,
                "decomp_size": 0x204,
                "pct": 96.5,
                "classes": ["stack_frame", "length_diff_small"],
                "evidence": "stack_frame: +000 stwu sp, -32(sp) vs stwu sp, -48(sp)",
                "tu_path": "src/kyoshin/Bar.cpp",
                "diff_excerpt": "  ~ +000/+000: R: stwu sp, -32(sp)  |  D: stwu sp, -48(sp)",
            },
        ]
        md = render_summary(records, min_pct=90.0, report_path="build/us/report.json")
        self.assertIn("## 1. Counts per class", md)
        self.assertIn("## 2. Class × Size Bucket", md)
        self.assertIn("## 3. Top Units per Class", md)
        self.assertIn("## 4. Representative Examples per Class", md)
        self.assertIn("`regalloc_only`", md)
        self.assertIn("`stack_frame`", md)
        self.assertIn("foo__Fv", md)
        self.assertIn("src/kyoshin/Foo.cpp", md)

    def test_data_vtable_lbl_not_constant_pool(self) -> None:
        # lbl_eu_* in .data vs __vt__* in .data is a vtable reloc, not constant_pool.
        r_vt = RelocInfo(R_PPC_ADDR16_HA, "lbl_eu_8056B6D8", section=".data", sym_size=12)
        d_vt = RelocInfo(R_PPC_ADDR16_HA, "__vt__11reslist<Ul>", section=".data", sym_size=12)
        retail = _seq([
            (_lis(8, 0), r_vt),
            _mr(3, 8),
            _blr(),
        ])
        decomp = _seq([
            (_lis(9, 0), d_vt),
            _mr(3, 9),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertNotIn("constant_pool", res.classes)

    def test_stringbase_tu_size_does_not_add_spurious_constant_pool(self) -> None:
        r_str = RelocInfo(R_PPC_ADDR16_HA, "@stringBase0", section=".rodata", sym_size=172)
        d_str = RelocInfo(R_PPC_ADDR16_HA, "@stringBase0", section=".rodata", sym_size=169)
        r_call = RelocInfo(R_PPC_REL24, "__ct__14CDeviceFileDvdFPCcP11CWorkThread")
        d_call = RelocInfo(R_PPC_REL24, "__ct__CDeviceFileDvd")
        retail = _seq([
            (_lis(3, 0), r_str),
            (_bl(), r_call),
            _blr(),
        ])
        decomp = _seq([
            (_lis(3, 0), d_str),
            (_bl(), d_call),
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertEqual(res.classes, ("reloc_symbol_only",))

    def test_loop_backedge_into_replace_hunk_not_branch_shape(self) -> None:
        # Retail hoists li r5,0 before a 2-insn loop header (replace R[1:3] vs D[1:2]);
        # back-edge blt to the loop header in both sides is NOT branch_shape.
        retail = _seq([
            _li(4, 0),
            _li(5, 0),
            _addi(6, 3, 4),
            _addi(4, 4, 1),
            _cmpwi(4, 10),
            _bc(12, 0, -12),  # blt +0x08 (index 2: addi r6, r3, 4)
            _blr(),
        ])
        decomp = _seq([
            _li(4, 0),
            _lwz(6, 3, 4),
            _addi(4, 4, 1),
            _cmpwi(4, 10),
            _bc(12, 0, -12),  # blt +0x04 (index 1: lwz r6, 4(r3))
            _blr(),
        ])
        res = classify_instructions(retail, decomp)
        self.assertNotIn("branch_shape", res.classes)

    def test_class_order_covers_all_canonical_classes(self) -> None:
        expected = {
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
        }
        self.assertEqual(set(CLASS_ORDER), expected)


if __name__ == "__main__":
    unittest.main()

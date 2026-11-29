"""Unit tests for tools/coop/fix_unpaired.py (classification, fix direction, guards, rollback)."""

from __future__ import annotations

import pathlib
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest import mock

ROOT = pathlib.Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))

from tools.coop import fix_unpaired as FU  # noqa: E402


def _sym(name: str, addr: int, attrs: str = "type:function scope:global") -> FU.SymbolInfo:
    return FU.SymbolInfo(name=name, section=".text", address=addr, attrs=attrs)


class TestClassification(unittest.TestCase):
    def test_c_linkage_free_and_member(self):
        self.assertEqual(
            FU.classify_row("moveTo", "moveTo__FP10_sVMThreadi"),
            ("c_linkage", "free_fn"),
        )
        self.assertEqual(
            FU.classify_row("CfScript_PutSlot1", "CfScript_PutSlot1__Q22cf15CfScriptManagerFPCc"),
            ("c_linkage", "member_or_ns"),
        )
        self.assertEqual(
            FU.classify_row("tickNpcMove", "tickNpcMove__2cfFPQ22cf12CCtrlMoveNpc"),
            ("c_linkage", "member_or_ns"),
        )

    def test_name_drift_variants(self):
        self.assertEqual(
            FU.classify_row("start", "start_8003A784"),
            ("name_drift", "addr_suffix"),
        )
        self.assertEqual(
            FU.classify_row("sfply_InitPlyInf", "sfply_InitPlyInf_x"),
            ("name_drift", "suffix_alias"),
        )
        self.assertEqual(
            FU.classify_row("__arraydtor$4226", "__arraydtor$5954"),
            ("name_drift", "compiler_arraydtor"),
        )

    def test_double_mangled_variants(self):
        self.assertEqual(
            FU.classify_row(
                "CfObject_setMoveTargetVec__Q22cf8CfObjectFv",
                "CfObject_setMoveTargetVec__Q22cf8CfObjectFv__FPvPCv",
            ),
            ("double_mangled", "premangled_stub"),
        )
        self.assertEqual(
            FU.classify_row("__ct__CTaskGameEff", "__ct__CTaskGameEff__FP12CTaskGameEffP4CScn"),
            ("double_mangled", "ct_dt_stub"),
        )
        self.assertEqual(
            FU.classify_row(
                "copySpawnPos__Q23LOD17UnkClass_80468434Fv",
                "copySpawnPos__Q23LOD17UnkClass_80468434Fv__3LODFPvPvPCvl",
            ),
            ("double_mangled", "premangled_stub"),
        )
        self.assertEqual(
            FU.classify_row(
                "cfCam_frameUpdate",
                "cfCam_frameUpdate__FPvPviiiii__FPQ22cf11CfCamFollowPviiiii",
            ),
            ("double_mangled", "premangled_stub"),
        )

    def test_sig_or_class_mismatch_variants(self):
        self.assertEqual(
            FU.classify_row(
                "dispatchState__Q22cf17CActParamAnimGame",
                "dispatchState__Q22cf17CActParamAnimGameFv",
            ),
            ("sig_or_class_mismatch", "retail_missing_params"),
        )
        self.assertEqual(
            FU.classify_row("__ct__80075298", "__ct__17CfCamEventManagerFv"),
            ("sig_or_class_mismatch", "ctor_dtor_mismatch"),
        )
        self.assertEqual(
            FU.classify_row(
                "@208@OnShutdownSoundThread__Q44nw4r3snd6detail10StrmPlayerFv",
                "@212@OnShutdownSoundThread__Q44nw4r3snd6detail10StrmPlayerFv",
            ),
            ("sig_or_class_mismatch", "mi_thunk_offset"),
        )
        self.assertEqual(
            FU.classify_row(
                "clearStateFlags8__Q22cf12CObjectStateFi",
                "CObjectState_clearStateFlags8__Q22cf12CObjectStateFi",
            ),
            ("sig_or_class_mismatch", "signature_or_class"),
        )

    def test_no_unique_decomp_and_false_pair(self):
        self.assertEqual(
            FU.classify_row("memcpy", None),
            ("no_unique_decomp", "none_candidate"),
        )
        us_syms = {
            "adxt_trap_entry": [_sym("adxt_trap_entry", 0x803879A4)],
            "adxt_trap_entry_lps": [_sym("adxt_trap_entry_lps", 0x80387904)],
        }
        self.assertEqual(
            FU.classify_row(
                "adxt_trap_entry",
                "adxt_trap_entry_lps",
                address=0x803879A4,
                retail_symbols_by_name=us_syms,
            ),
            ("no_unique_decomp", "false_pair_other_retail_symbol"),
        )

    def test_already_paired(self):
        self.assertEqual(
            FU.classify_row("steerAnimHead", "steerAnimHead"),
            ("already_paired", "exact_symbol_present"),
        )


class TestGuardsAndLineMatchers(unittest.TestCase):
    def test_same_file_decls_ignores_call_sites(self):
        lines = [
            "void caller(CLoad* self) {",
            "    CLoadAdvanceFadeHold(self);",
            "    self->CfScript_PutSlot1(\"a\");",
            "}",
            "void CLoadAdvanceFadeHold(CLoad* self) {",
            "    return;",
            "}",
        ]
        self.assertEqual(FU.find_same_file_decls(lines, "CLoadAdvanceFadeHold"), [])
        self.assertEqual(FU.find_def_line(lines, "CLoadAdvanceFadeHold"), (4, False))

    def test_same_file_decl_single_and_multiline_detected(self):
        lines = [
            "void helper(int a,",
            "            int b);",
            "void helper(int a, int b) {",
            "}",
        ]
        self.assertEqual(FU.find_same_file_decls(lines, "helper"), [0])
        new_lines, patches, guard = FU.patch_add_extern_c(lines, "helper")
        self.assertEqual(guard, "same_file_decl")
        self.assertEqual(patches, [])
        self.assertEqual(new_lines, lines)

    def test_already_extern_c_inline_prev_and_block(self):
        inline_lines = ['extern "C" void foo(int x) {', "    return;", "}"]
        self.assertEqual(FU.find_def_line(inline_lines, "foo"), (0, True))
        _, _, g1 = FU.patch_add_extern_c(inline_lines, "foo")
        self.assertEqual(g1, "already_extern_c")

        prev_lines = ['extern "C"', "void foo(int x) {", "}"]
        self.assertEqual(FU.find_def_line(prev_lines, "foo"), (1, True))

        block_lines = ['extern "C" {', "void foo(int x) {", "}", "}"]
        self.assertEqual(FU.find_def_line(block_lines, "foo"), (1, True))

    def test_patch_add_extern_c_preserves_indent(self):
        lines = ["// comment", "  int moveTo(VMThread* t, int h) {", "      return 0;", "  }"]
        new_lines, patches, guard = FU.patch_add_extern_c(lines, "moveTo")
        self.assertIsNone(guard)
        self.assertEqual(len(patches), 1)
        self.assertEqual(new_lines[1], '  extern "C" int moveTo(VMThread* t, int h) {')

    def test_patch_rename_source_local_plugin(self):
        src = [
            "int start_8003A784(VMThread* t, u32 id) {",
            "    vmThreadStart(t, id);",
            "    return 0;",
            "}",
            "static OCSelector sTab[] = {",
            '    { "start", (OCSelectorFunc)start_8003A784, 0 },',
            "};",
        ]
        hdr = [
            'extern "C" {',
            "int thread(VMThread* t, int u, u32 s);",
            "int start_8003A784(VMThread* t, u32 id);",
            "}",
        ]
        new_src, new_hdr, guard = FU.patch_rename_source_local_plugin(
            src, hdr, "start_8003A784", "start"
        )
        self.assertIsNone(guard)
        joined = "\n".join(new_src)
        self.assertIn('extern "C" {\nstatic int start(VMThread* t, u32 id) {', joined)
        self.assertIn('(OCSelectorFunc)start, 0', joined)
        self.assertNotIn("start_8003A784", joined)
        assert new_hdr is not None
        self.assertNotIn("start_8003A784", "\n".join(new_hdr))
        self.assertIn("int thread(", "\n".join(new_hdr))

    def test_groups_adjacent_static_local_plugins_into_single_block(self):
        src = [
            "int thread(VMThread* t) { return 1; }",
            "",
            "// start(id)",
            "int start_8003A784(VMThread* t, u32 id) {",
            "    return 0;",
            "}",
            "",
            "// end(id)",
            "int end_8003A7A8(VMThread* t, u32 id) {",
            "    return 0;",
            "}",
            "",
            "int join_8003A820(VMThread* t, u32 id) {",
            "    return 0;",
            "}",
            "",
            "static OCSelector sTab[] = {",
            '    { "start", (OCSelectorFunc)start_8003A784, 0 },',
            '    { "end", (OCSelectorFunc)end_8003A7A8, 0 },',
            '    { "join", (OCSelectorFunc)join_8003A820, 0 },',
            "};",
        ]
        hdr = [
            'extern "C" {',
            "int start_8003A784(VMThread* t, u32 id);",
            "int end_8003A7A8(VMThread* t, u32 id);",
            "int join_8003A820(VMThread* t, u32 id);",
            "}",
        ]
        new_src, new_hdr, applied, skipped = FU.patch_rename_source_local_plugins(
            src,
            hdr,
            [("start_8003A784", "start"), ("end_8003A7A8", "end"), ("join_8003A820", "join")],
        )
        self.assertEqual(skipped, [])
        self.assertEqual(len(applied), 3)
        joined = "\n".join(new_src)
        # Must emit exactly ONE extern "C" { ... } block, never one per function.
        self.assertEqual(joined.count('extern "C" {'), 1)
        self.assertEqual(joined.count('} // extern "C"'), 1)
        self.assertIn("static int start(VMThread* t, u32 id) {", joined)
        self.assertIn("static int end(VMThread* t, u32 id) {", joined)
        self.assertIn("static int join(VMThread* t, u32 id) {", joined)
        self.assertNotIn("start_8003A784", joined)
        assert new_hdr is not None
        self.assertNotIn("8003A", "\n".join(new_hdr))

    def test_add_extern_c_batch_groups_adjacent_statics_and_splits_nonadjacent(self):
        src = [
            "// first",
            "static int fnA(int x) {",
            "    return x;",
            "}",
            "",
            "// second (adjacent to first)",
            "static int fnB(int x) {",
            "    return x + 1;",
            "}",
            "",
            "int separator(int x) {",
            "    return x + 2;",
            "}",
            "",
            "static int fnC(int x) {",
            "    return x + 3;",
            "}",
        ]
        new_src, applied, skipped = FU.patch_add_extern_c_batch(
            src, ["fnA", "fnB", "separator", "fnC"]
        )
        self.assertEqual(skipped, [])
        self.assertEqual(len(applied), 4)
        joined = "\n".join(new_src)
        # fnA+fnB grouped into 1 block, fnC in its own block -> 2 blocks total (not 3).
        self.assertEqual(joined.count('extern "C" {'), 2)
        self.assertEqual(joined.count('} // extern "C"'), 2)
        self.assertIn('extern "C" int separator(int x) {', joined)
        self.assertNotIn('extern "C" static', joined)


class TestFixDirectionEvidence(unittest.TestCase):
    def setUp(self):
        self.root = pathlib.Path("/fake")

    def _plan(self, unit, retail, decomp, *, src_lines, us_syms, idx=None, unit_rules=None, addr=0x80010000):
        return FU.plan_row(
            unit,
            {"symbol": retail, "decomp_symbol": decomp, "address": addr, "phantom": False, "complete": False},
            source_path=self.root / "src/test.cpp",
            header_path=self.root / "src/test.hpp",
            source_lines=src_lines,
            root=self.root,
            us_symbols=us_syms,
            source_index=idx or FU.SourceIndex(),
            unit_rule_symbols=unit_rules or set(),
        )

    def test_plugin_free_fn_uses_extern_c(self):
        src = ["int moveTo(VMThread* t, int h) {", "  return 0;", "}"]
        us = {"moveTo": [_sym("moveTo", 0x8003D914)]}
        row = self._plan("main/kyoshin/plugin/ocUnit", "moveTo", "moveTo__FP10_sVMThreadi", src_lines=src, us_syms=us)
        self.assertEqual(row.row_class, "c_linkage")
        self.assertEqual(row.fix_type, "add_extern_c")

    def test_external_extc_caller_uses_extern_c_unless_header_guarded(self):
        src = ["void setErrMesLanguage(s32 lang) {", "}"]
        us = {"setErrMesLanguage": [_sym("setErrMesLanguage", 0x802B14F8)]}
        idx = FU.SourceIndex()
        idx.extc_header_decls["setErrMesLanguage"].add("src/kyoshin/code_80296898.hpp")
        row = self._plan("main/kyoshin/CErrMes", "setErrMesLanguage", "setErrMesLanguage__Fl", src_lines=src, us_syms=us, idx=idx)
        self.assertEqual(row.fix_type, "add_extern_c")

        # Now add a conflicting C++ header declaration -> must be guarded.
        idx.cpp_header_decls["setErrMesLanguage"].add("src/kyoshin/CErrMes.hpp")
        row2 = self._plan("main/kyoshin/CErrMes", "setErrMesLanguage", "setErrMesLanguage__Fl", src_lines=src, us_syms=us, idx=idx)
        self.assertEqual(row2.fix_type, "report_guarded")
        self.assertEqual(row2.guard_blocked, "header_decl")

    def test_placeholder_game_free_fn_renames_symbols_txt(self):
        src = ["void EquipChange_CopyCursorRec(Rec* a, Rec* b) {", "}"]
        us = {"EquipChange_CopyCursorRec": [_sym("EquipChange_CopyCursorRec", 0x80207074)]}
        row = self._plan(
            "main/kyoshin/CEquipChange",
            "EquipChange_CopyCursorRec",
            "EquipChange_CopyCursorRec__FP3RecP3Rec",
            src_lines=src,
            us_syms=us,
        )
        self.assertEqual(row.fix_type, "rename_symbols_txt")
        self.assertEqual(row.fix_direction, "symbols_txt")

    def test_cpp_member_renames_symbols_txt_or_reports_migrate_callers(self):
        us = {"CfScript_PutSlot1": [_sym("CfScript_PutSlot1", 0x80069568)]}
        row = self._plan(
            "main/kyoshin/cf/CfScript",
            "CfScript_PutSlot1",
            "CfScript_PutSlot1__Q22cf15CfScriptManagerFPCc",
            src_lines=["void CfScriptManager::CfScript_PutSlot1(const char* n) {}"],
            us_syms=us,
        )
        self.assertEqual(row.fix_type, "rename_symbols_txt")

        idx = FU.SourceIndex()
        idx.extc_source_decls["CfScript_PutSlot1"].add("src/kyoshin/other.cpp")
        row_blocked = self._plan(
            "main/kyoshin/cf/CfScript",
            "CfScript_PutSlot1",
            "CfScript_PutSlot1__Q22cf15CfScriptManagerFPCc",
            src_lines=["void CfScriptManager::CfScript_PutSlot1(const char* n) {}"],
            us_syms=us,
            idx=idx,
        )
        self.assertEqual(row_blocked.fix_type, "report_migrate_callers")

    def test_scope_local_collision_blocks_global_extern_c(self):
        src = ["int end(VMThread* t) {", "  return 0;", "}"]
        us = {
            "end": [
                _sym("end", 0x8003A7A8, "type:function scope:local"),
                _sym("end", 0x80186E24, "type:function scope:local"),
            ]
        }
        row = self._plan("main/kyoshin/plugin/pluginBtl", "end", "end__FP10_sVMThread", src_lines=src, us_syms=us)
        self.assertEqual(row.fix_type, "report_guarded")
        self.assertEqual(row.guard_blocked, "scope_local_collision")

    def test_double_mangled_and_sinit_never_auto_patched(self):
        us = {"sinit_800696C8": [_sym("sinit_800696C8", 0x800696C8)]}
        r_sinit = self._plan(
            "main/kyoshin/cf/CfScript", "sinit_800696C8", "sinit_800696C8__2cfFv",
            src_lines=["void sinit_800696C8() {}"], us_syms=us,
        )
        self.assertEqual(r_sinit.fix_type, "report_only")

        r_dm = self._plan(
            "main/kyoshin/plugin/ocUnit",
            "CfObject_setMoveTargetVec__Q22cf8CfObjectFv",
            "CfObject_setMoveTargetVec__Q22cf8CfObjectFv__FPvPCv",
            src_lines=["void CfObject_setMoveTargetVec__Q22cf8CfObjectFv(void*, const void*) {}"],
            us_syms={},
        )
        self.assertEqual(r_dm.row_class, "double_mangled")
        self.assertEqual(r_dm.fix_type, "route_memberize")


class TestApplyRollbackGuards(unittest.TestCase):
    def _make_fixture(self, td: pathlib.Path):
        src = td / "src" / "kyoshin" / "CErrMes.cpp"
        src.parent.mkdir(parents=True)
        src.write_text("void setErrMesLanguage(s32 lang) {\n}\n", encoding="utf-8")
        obj = td / "build" / "us" / "src" / "kyoshin" / "CErrMes.o"
        obj.parent.mkdir(parents=True)
        obj.write_bytes(b"\x7fELFdummy")
        unit_obj = SimpleNamespace(name="main/kyoshin/CErrMes", source_path=src, base_path=obj)
        project = SimpleNamespace(root=td, resolve_unit=lambda _: unit_obj)
        row = FU.PlanRow(
            unit="main/kyoshin/CErrMes",
            symbol="setErrMesLanguage",
            decomp_symbol="setErrMesLanguage__Fl",
            address=0x802B14F8,
            phantom=False,
            complete=False,
            row_class="c_linkage",
            subkind="free_fn",
            fix_type="add_extern_c",
            fix_direction="source",
            reason="test",
            source_path="src/kyoshin/CErrMes.cpp",
        )
        us_syms = {"setErrMesLanguage": [_sym("setErrMesLanguage", 0x802B14F8)], "keepFn": [_sym("keepFn", 0x802B1400)]}
        return src, obj, project, [row], us_syms

    def test_reverts_when_text_bytes_change(self):
        with tempfile.TemporaryDirectory() as raw:
            td = pathlib.Path(raw)
            src, _, project, rows, us_syms = self._make_fixture(td)
            orig = src.read_text()
            text_seq = [b"\x4e\x80\x00\x20", b"\x60\x00\x00\x00"]  # changed!

            def fake_hd(unit, *, root, build=True, timeout=300):
                return 0, {"functions": [{"symbol": "keepFn", "mark": "✓", "unpaired": False}]}, ""

            with (
                mock.patch.object(FU.objread, "require_elf", return_value=None),
                mock.patch.object(FU.objread, "text_bytes", side_effect=text_seq),
                mock.patch.object(FU.fix_linkage, "defined_syms", return_value={"keepFn", "setErrMesLanguage"}),
            ):
                res = FU.apply_unit_plan("main/kyoshin/CErrMes", rows, project=project, us_symbols=us_syms, run_hexdiff=fake_hd)
            self.assertEqual(res["status"], "reverted")
            self.assertIn(".text bytes changed", res["reason"])
            self.assertEqual(src.read_text(), orig)

    def test_reverts_when_check_mark_lost(self):
        with tempfile.TemporaryDirectory() as raw:
            td = pathlib.Path(raw)
            src, _, project, rows, us_syms = self._make_fixture(td)
            orig = src.read_text()
            hd_calls = [
                (0, {"functions": [{"symbol": "keepFn", "mark": "✓", "unpaired": False}]}, ""),
                (0, {"functions": [{"symbol": "keepFn", "mark": "✗", "unpaired": False}]}, ""),
                (0, {"functions": [{"symbol": "keepFn", "mark": "✓", "unpaired": False}]}, ""),
            ]

            with (
                mock.patch.object(FU.objread, "require_elf", return_value=None),
                mock.patch.object(FU.objread, "text_bytes", return_value=b"\x4e\x80\x00\x20"),
                mock.patch.object(FU.fix_linkage, "defined_syms", return_value={"keepFn", "setErrMesLanguage"}),
            ):
                res = FU.apply_unit_plan("main/kyoshin/CErrMes", rows, project=project, us_symbols=us_syms, run_hexdiff=lambda *a, **k: hd_calls.pop(0))
            self.assertEqual(res["status"], "reverted")
            self.assertIn("lost ✓", res["reason"])
            self.assertEqual(src.read_text(), orig)

    def test_succeeds_when_text_identical_and_no_regression(self):
        with tempfile.TemporaryDirectory() as raw:
            td = pathlib.Path(raw)
            src, _, project, rows, us_syms = self._make_fixture(td)
            hd_calls = [
                (0, {"functions": [
                    {"symbol": "keepFn", "mark": "✓", "unpaired": False},
                    {"symbol": "setErrMesLanguage", "mark": "?", "unpaired": True},
                ]}, ""),
                (0, {"functions": [
                    {"symbol": "keepFn", "mark": "✓", "unpaired": False},
                    {"symbol": "setErrMesLanguage", "mark": "✓", "unpaired": False},
                ]}, ""),
            ]

            with (
                mock.patch.object(FU.objread, "require_elf", return_value=None),
                mock.patch.object(FU.objread, "text_bytes", return_value=b"\x4e\x80\x00\x20"),
                mock.patch.object(FU.fix_linkage, "defined_syms", return_value={"keepFn", "setErrMesLanguage"}),
            ):
                res = FU.apply_unit_plan("main/kyoshin/CErrMes", rows, project=project, us_symbols=us_syms, run_hexdiff=lambda *a, **k: hd_calls.pop(0))
            self.assertEqual(res["status"], "applied")
            self.assertTrue(res["text_identical"])
            self.assertEqual(res["before"]["paired"], 1)
            self.assertEqual(res["after"]["paired"], 2)
            self.assertIn('extern "C" void setErrMesLanguage', src.read_text())

    def test_reverts_on_compile_error(self):
        with tempfile.TemporaryDirectory() as raw:
            td = pathlib.Path(raw)
            src, _, project, rows, us_syms = self._make_fixture(td)
            orig = src.read_text()
            hd_calls = [
                (0, {"functions": [{"symbol": "keepFn", "mark": "✓", "unpaired": False}]}, ""),
                (2, None, "Error: syntax error on line 1"),
                (0, {"functions": [{"symbol": "keepFn", "mark": "✓", "unpaired": False}]}, ""),
            ]
            with (
                mock.patch.object(FU.objread, "require_elf", return_value=None),
                mock.patch.object(FU.objread, "text_bytes", return_value=b"\x4e\x80\x00\x20"),
                mock.patch.object(FU.fix_linkage, "defined_syms", return_value={"keepFn", "setErrMesLanguage"}),
            ):
                res = FU.apply_unit_plan("main/kyoshin/CErrMes", rows, project=project, us_symbols=us_syms, run_hexdiff=lambda *a, **k: hd_calls.pop(0))
            self.assertEqual(res["status"], "reverted")
            self.assertIn("compile/build error", res["reason"])
            self.assertEqual(src.read_text(), orig)

    def test_reverts_on_removed_retail_symbol(self):
        with tempfile.TemporaryDirectory() as raw:
            td = pathlib.Path(raw)
            src, _, project, rows, us_syms = self._make_fixture(td)
            orig = src.read_text()
            # Before defines keepFn; after drops keepFn -> must revert.
            def_seq = [{"keepFn", "setErrMesLanguage__Fl"}, {"setErrMesLanguage"}, {"setErrMesLanguage"}]
            hd_ok = (0, {"functions": [{"symbol": "keepFn", "mark": "✓", "unpaired": False}]}, "")
            with (
                mock.patch.object(FU.objread, "require_elf", return_value=None),
                mock.patch.object(FU.objread, "text_bytes", return_value=b"\x4e\x80\x00\x20"),
                mock.patch.object(FU.fix_linkage, "defined_syms", side_effect=def_seq),
            ):
                res = FU.apply_unit_plan("main/kyoshin/CErrMes", rows, project=project, us_symbols=us_syms, run_hexdiff=lambda *a, **k: hd_ok)
            self.assertEqual(res["status"], "reverted")
            self.assertIn("removed defined retail symbol", res["reason"])
            self.assertEqual(src.read_text(), orig)

    def test_build_source_index_multiline_and_multidecl(self):
        with tempfile.TemporaryDirectory() as raw:
            td = pathlib.Path(raw)
            hdr = td / "src" / "a.hpp"
            hdr.parent.mkdir(parents=True)
            hdr.write_text(
                'extern "C" void extMulti(int a,\n'
                '                         int b);\n'
                'extern "C" {\n'
                'void firstOne(); void secondOne();\n'
                '}\n'
                'void cppOnly(int x);\n',
                encoding="utf-8",
            )
            idx = FU.build_source_index(td, {"extMulti", "secondOne", "cppOnly"})
            self.assertEqual(idx.extc_header_decls["extMulti"], {"src/a.hpp"})
            self.assertEqual(idx.extc_header_decls["secondOne"], {"src/a.hpp"})
            self.assertEqual(idx.cpp_header_decls["cppOnly"], {"src/a.hpp"})


if __name__ == "__main__":
    unittest.main()

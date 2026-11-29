"""Unit tests for tools/coop/fix_decl_sigs.py covering all 6 disagreement kinds,
canonical precedence, call-site compatibility, patching, and --apply rollback."""

from __future__ import annotations

import hashlib
import json
import pathlib
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest import mock

ROOT = pathlib.Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))

from tools.coop import fix_decl_sigs as FDS  # noqa: E402


def _write(path: pathlib.Path, content: str) -> pathlib.Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")
    return path


def _make_base_repo(tmp: pathlib.Path, symbols_txt: str = "", report_json: dict | None = None) -> pathlib.Path:
    _write(tmp / "config" / "us" / "symbols.txt", symbols_txt)
    _write(tmp / "include" / "types.h", "typedef unsigned long u32;\ntypedef signed long s32;\ntypedef unsigned short u16;\ntypedef unsigned char u8;\ntypedef float f32;\n")
    if report_json is not None:
        _write(tmp / "build" / "us" / "report.json", json.dumps(report_json))
    return tmp


class TestDisagreementKinds(unittest.TestCase):
    def test_param_count_local_drift_and_caller_safety(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt="helperFn = .text:0x80010000; // type:function size:0x40 scope:global\n",
                report_json={
                    "units": [{"name": "main/kyoshin/Def", "functions": [{"name": "helperFn", "fuzzy_match_percent": 100.0}]}]
                },
            )
            _write(
                root / "src" / "kyoshin" / "Def.cpp",
                'extern "C" void helperFn(int a, int b) {\n    (void)a; (void)b;\n}\n',
            )
            # Caller 1: unused wrong-arity local decl (no call sites -> safe to adjust!)
            _write(
                root / "src" / "kyoshin" / "UnusedCaller.cpp",
                'extern "C" void helperFn(int a);\nvoid other() {}\n',
            )
            # Caller 2: call site actually passes 1 arg -> MUST flag needs_review, never insert dummy args/casts!
            _write(
                root / "src" / "kyoshin" / "BadCaller.cpp",
                'extern "C" void helperFn(int a);\nvoid run() {\n    helperFn(1);\n}\n',
            )

            plan = FDS.build_plan(root, use_asm=False)
            entries = {e["key"]: e for e in plan["entries"]}
            self.assertIn("helperFn", entries)
            ent = entries["helperFn"]
            self.assertIn("param_count", ent["disagreement_kinds"])
            self.assertEqual(ent["canonical"]["param_source"], "definition_matching")
            self.assertEqual(ent["canonical"]["params_canon"], ["int", "int"])

            edits_by_f = {ed["file_path"]: ed for ed in ent["edits"]}
            self.assertEqual(edits_by_f["src/kyoshin/UnusedCaller.cpp"]["safety"], "safe")
            self.assertIn("int a, int b", edits_by_f["src/kyoshin/UnusedCaller.cpp"]["after"])
            self.assertEqual(edits_by_f["src/kyoshin/BadCaller.cpp"]["safety"], "needs_review")
            self.assertIn("caller_arg_count_mismatch", edits_by_f["src/kyoshin/BadCaller.cpp"]["review_reasons"])

    def test_param_types_safe_widening_vs_incompatible_narrowing(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt=(
                    "splitVal = .text:0x80010100; // type:function size:0x30 scope:global\n"
                    "takesS32 = .text:0x80010200; // type:function size:0x20 scope:global\n"
                ),
            )
            _write(
                root / "src" / "kyoshin" / "Defs.cpp",
                'extern "C" void splitVal(short* dst, u32 val) {}\n'
                'extern "C" void takesS32(s32 x) {}\n',
            )
            # Caller passes void* to splitVal declared with void* -> narrowing void* -> short* MUST flag review (no casts!)
            _write(
                root / "src" / "kyoshin" / "CallerBad.cpp",
                'extern "C" void splitVal(void* dst, u32 val);\n'
                'void f(void* p) { splitVal(p, 1); }\n',
            )
            # Caller already passes short* to splitVal declared with void* -> SAFE!
            _write(
                root / "src" / "kyoshin" / "CallerGood.cpp",
                'extern "C" void splitVal(void* dst, u32 val);\n'
                'void g(short* buf) { splitVal(buf, 2); }\n',
            )
            # int vs s32 (long) 32-bit PPC identical ABI -> SAFE!
            _write(
                root / "src" / "kyoshin" / "CallerInt.cpp",
                'extern "C" void takesS32(int x);\n'
                'void h(int v) { takesS32(v); }\n',
            )

            plan = FDS.build_plan(root, use_asm=False)
            entries = {e["key"]: e for e in plan["entries"]}
            self.assertIn("param_types", entries["splitVal"]["disagreement_kinds"])
            ed_split = {ed["file_path"]: ed for ed in entries["splitVal"]["edits"]}
            self.assertEqual(ed_split["src/kyoshin/CallerBad.cpp"]["safety"], "needs_review")
            self.assertIn("caller_arg_type_mismatch", ed_split["src/kyoshin/CallerBad.cpp"]["review_reasons"])
            self.assertEqual(ed_split["src/kyoshin/CallerGood.cpp"]["safety"], "safe")

            self.assertIn("param_types", entries["takesS32"]["disagreement_kinds"])
            ed_s32 = {ed["file_path"]: ed for ed in entries["takesS32"]["edits"]}
            self.assertEqual(ed_s32["src/kyoshin/CallerInt.cpp"]["safety"], "safe")

    def test_const_ref_ptr_disagreements(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt=(
                    "logMsg = .text:0x80010300; // type:function size:0x20 scope:global\n"
                    "getCount__4CFooCFv = .text:0x80010400; // type:function size:0x20 scope:global\n"
                ),
            )
            _write(
                root / "src" / "kyoshin" / "Log.cpp",
                'extern "C" void logMsg(const char* s) {}\n',
            )
            # Local decl omits `const` (char* -> const char* is safe widening!)
            _write(
                root / "src" / "kyoshin" / "UseLog.cpp",
                'extern "C" void logMsg(char* s);\n'
                'void use(char* buf) { logMsg(buf); }\n',
            )
            # Header method missing trailing `const` vs mangled `CFv`
            _write(
                root / "include" / "kyoshin" / "CFoo.hpp",
                "class CFoo {\npublic:\n    int getCount();\n};\n",
            )
            _write(
                root / "src" / "kyoshin" / "UseFoo.cpp",
                'extern "C" int getCount__4CFooCFv(const CFoo* self);\n',
            )

            plan = FDS.build_plan(root, use_asm=False)
            entries = {e["key"]: e for e in plan["entries"]}

            self.assertIn("const_ref_ptr", entries["logMsg"]["disagreement_kinds"])
            self.assertEqual(entries["logMsg"]["edits"][0]["safety"], "safe")
            self.assertIn("const char*", entries["logMsg"]["edits"][0]["after"])

            self.assertIn("getCount__4CFooCFv", entries)
            self.assertIn("const_ref_ptr", entries["getCount__4CFooCFv"]["disagreement_kinds"])
            hdr_ed = [e for e in entries["getCount__4CFooCFv"]["edits"] if e["action"] == "fix_header_decl"][0]
            self.assertIn("const;", hdr_ed["after"])

    def test_return_type_mismatch_and_asm_inference(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt=(
                    "getPad__4CMgrFv = .text:0x80010500; // type:function size:0x10 scope:global\n"
                    "asmOnlyFn = .text:0x80010600; // type:function size:0x20 scope:global\n"
                ),
            )
            _write(
                root / "include" / "kyoshin" / "CMgr.hpp",
                "struct CPad { int x; };\n"
                "class CMgr {\npublic:\n    static CPad* getPad();\n};\n",
            )
            _write(
                root / "src" / "kyoshin" / "CMgr.cpp",
                '#include "kyoshin/CMgr.hpp"\nCPad* CMgr::getPad() { return 0; }\n',
            )
            # Premangled decl returns void*, caller stores into void* -> SAFE to fix to CPad*!
            _write(
                root / "src" / "kyoshin" / "UseMgr.cpp",
                '#include "kyoshin/CMgr.hpp"\n'
                'extern "C" void* getPad__4CMgrFv();\n'
                'void run() { void* p = getPad__4CMgrFv(); (void)p; }\n',
            )
            # ASM-only function with no definition: one decl says void, another says float, retail asm reads f1!
            _write(
                root / "src" / "kyoshin" / "AsmA.cpp",
                'extern "C" void asmOnlyFn();\nvoid a() { asmOnlyFn(); }\n',
            )
            _write(
                root / "src" / "kyoshin" / "AsmB.cpp",
                'extern "C" float asmOnlyFn();\nfloat b() { return asmOnlyFn(); }\n',
            )
            _write(
                root / "build" / "us" / "asm" / "kyoshin" / "AsmA.s",
                ".fn callerA, global\n"
                "/* 80010700 00000000 48 00 00 01 */\tbl asmOnlyFn\n"
                "/* 80010704 00000004 D0 3F 00 00 */\tstfs f1, 0x0(r31)\n"
                "/* 80010708 00000008 4E 80 00 20 */\tblr\n"
                ".endfn callerA\n",
            )

            plan = FDS.build_plan(root, use_asm=True)
            entries = {e["key"]: e for e in plan["entries"]}

            self.assertIn("return_type", entries["getPad__4CMgrFv"]["disagreement_kinds"])
            ed_mgr = [e for e in entries["getPad__4CMgrFv"]["edits"] if e["file_path"] == "src/kyoshin/UseMgr.cpp"][0]
            self.assertEqual(ed_mgr["safety"], "safe")
            self.assertIn("CPad* getPad__4CMgrFv()", ed_mgr["after"])

            # ASM evidence picks `float` over `void`!
            self.assertIn("asmOnlyFn", entries)
            self.assertEqual(entries["asmOnlyFn"]["canonical"]["return_canon"], "float")
            self.assertEqual(entries["asmOnlyFn"]["canonical"]["return_source"], "asm_r3_f1+decl")
            self.assertEqual(
                entries["asmOnlyFn"]["canonical"]["evidence"]["asm_return_evidence"]["inferred_kind"],
                "float",
            )
            # AsmA.cpp discards return value so changing void -> float is SAFE!
            ed_a = [e for e in entries["asmOnlyFn"]["edits"] if e["file_path"] == "src/kyoshin/AsmA.cpp"][0]
            self.assertEqual(ed_a["safety"], "safe")

    def test_missing_header_decl_and_placeholder_mangling_guard(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt=(
                    "realMethod__4CBoxFi = .text:0x80010800; // type:function size:0x20 scope:global\n"
                    "fakeMangle__4CBoxFv = .text:0x80010900; // type:function size:0x20 scope:global\n"
                ),
            )
            _write(
                root / "include" / "kyoshin" / "CBox.hpp",
                "class CBox {\npublic:\n    CBox();\n};\n",
            )
            _write(
                root / "src" / "kyoshin" / "CBox.cpp",
                '#include "kyoshin/CBox.hpp"\n'
                'extern "C" void realMethod__4CBoxFi(int x) { (void)x; }\n'
                'extern "C" void fakeMangle__4CBoxFv(int a, int b) { (void)a; (void)b; }\n',
            )
            _write(
                root / "src" / "kyoshin" / "Caller.cpp",
                'extern "C" void realMethod__4CBoxFi(int x);\n'
                'extern "C" void fakeMangle__4CBoxFv(int a, int b);\n'
                'void run() { realMethod__4CBoxFi(1); fakeMangle__4CBoxFv(1, 2); }\n',
            )

            plan = FDS.build_plan(root, use_asm=False)
            entries = {e["key"]: e for e in plan["entries"]}

            # realMethod matches mangling -> SAFE add_header_decl!
            self.assertIn("missing_header_decl", entries["realMethod__4CBoxFi"]["disagreement_kinds"])
            add_real = [e for e in entries["realMethod__4CBoxFi"]["edits"] if e["action"] == "add_header_decl"][0]
            self.assertEqual(add_real["safety"], "safe")
            self.assertIn("static void realMethod(int x);", add_real["after"])

            # fakeMangle has placeholder Fv vs 2-arg definition -> MUST flag needs_review!
            self.assertIn("missing_header_decl", entries["fakeMangle__4CBoxFv"]["disagreement_kinds"])
            self.assertTrue(entries["fakeMangle__4CBoxFv"]["canonical"]["evidence"].get("mangled_is_placeholder"))
            add_fake = [e for e in entries["fakeMangle__4CBoxFv"]["edits"] if e["action"] == "add_header_decl"][0]
            self.assertEqual(add_fake["safety"], "needs_review")
            self.assertIn("placeholder_mangling_vs_def", add_fake["review_reasons"])

    def test_static_vs_member_disagreement(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt="resetAll__4CSysFv = .text:0x80010A00; // type:function size:0x10 scope:global\n",
            )
            # Header mistakenly declares non-static `void resetAll();`, while 0-arg extern "C" def proves `static`!
            _write(
                root / "include" / "kyoshin" / "CSys.hpp",
                "class CSys {\npublic:\n    void resetAll();\n};\n",
            )
            _write(
                root / "src" / "kyoshin" / "CSys.cpp",
                'extern "C" void resetAll__4CSysFv() {}\n',
            )
            _write(
                root / "src" / "kyoshin" / "UseSys.cpp",
                'extern "C" void resetAll__4CSysFv();\nvoid run() { resetAll__4CSysFv(); }\n',
            )

            plan = FDS.build_plan(root, use_asm=False)
            entries = {e["key"]: e for e in plan["entries"]}
            self.assertIn("resetAll__4CSysFv", entries)
            self.assertIn("static_vs_member", entries["resetAll__4CSysFv"]["disagreement_kinds"])
            hdr_ed = [e for e in entries["resetAll__4CSysFv"]["edits"] if e["action"] == "fix_header_decl"][0]
            self.assertIn("static void resetAll();", hdr_ed["after"])
            # ABI-changing static_vs_member header edit is flagged for review
            self.assertEqual(hdr_ed["safety"], "needs_review")
            self.assertIn("static_vs_member_abi_change", hdr_ed["review_reasons"])

    def test_delete_redundant_local_decl_adds_include_and_dead_premangled(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt=(
                    "calcScore = .text:0x80010B00; // type:function size:0x20 scope:global\n"
                    "ping__4CNetFv = .text:0x80010C00; // type:function size:0x10 scope:global\n"
                ),
            )
            _write(
                root / "include" / "kyoshin" / "Score.hpp",
                '#pragma once\nextern "C" s32 calcScore(s32 x);\n',
            )
            _write(
                root / "src" / "kyoshin" / "Score.cpp",
                '#include "kyoshin/Score.hpp"\nextern "C" s32 calcScore(s32 x) { return x; }\n',
            )
            # Caller has redundant wrong-type local re-decl (int vs s32) and doesn't include Score.hpp yet
            _write(
                root / "src" / "kyoshin" / "Caller.cpp",
                'extern "C" {\nint calcScore(int x);\n}\n'
                'int run(int v) { return calcScore(v); }\n',
            )
            # Dead premangled decl in header with ZERO users anywhere
            _write(
                root / "include" / "kyoshin" / "CNet.hpp",
                "class CNet {\npublic:\n    static void ping();\n};\n",
            )
            _write(
                root / "include" / "kyoshin" / "DeadDecls.hpp",
                '#pragma once\nextern "C" {\nvoid ping__4CNetFv();\n}\n',
            )

            plan = FDS.build_plan(root, use_asm=False)
            entries = {e["key"]: e for e in plan["entries"]}

            # 1. Redundant local decl -> delete_redundant_decl + #include "kyoshin/Score.hpp"
            ed_cal = [e for e in entries["calcScore"]["edits"] if e["file_path"] == "src/kyoshin/Caller.cpp"][0]
            self.assertEqual(ed_cal["action"], "delete_redundant_decl")
            self.assertEqual(ed_cal["safety"], "safe")
            self.assertIn('"kyoshin/Score.hpp"', ed_cal["includes_to_add"])

            patched_caller, stats = FDS.apply_edits_to_text(
                (root / "src" / "kyoshin" / "Caller.cpp").read_text(), [ed_cal]
            )
            self.assertIn('#include "kyoshin/Score.hpp"', patched_caller)
            self.assertNotIn("int calcScore", patched_caller)
            self.assertNotIn('extern "C"', patched_caller)  # empty block unwrapped!
            self.assertEqual(stats["deleted"], 1)
            self.assertEqual(stats["includes_added"], 1)

            # 2. Dead premangled decl -> delete_redundant_decl
            ed_dead = [e for e in entries["ping__4CNetFv"]["edits"] if e["file_path"] == "include/kyoshin/DeadDecls.hpp"][0]
            self.assertEqual(ed_dead["action"], "delete_redundant_decl")
            self.assertEqual(ed_dead["safety"], "safe")
            patched_dead, _ = FDS.apply_edits_to_text(
                (root / "include" / "kyoshin" / "DeadDecls.hpp").read_text(), [ed_dead]
            )
            self.assertNotIn("ping__4CNetFv", patched_dead)
            self.assertNotIn('extern "C"', patched_dead)


class TestApplyEngineAndRollback(unittest.TestCase):
    def _make_fake_project(self, root: pathlib.Path, units: list[SimpleNamespace]):
        proj = SimpleNamespace(
            root=root,
            load_objdiff_units=lambda: units,
            resolve_unit=lambda name: next(u for u in units if u.name == name),
        )
        return proj

    def test_apply_proves_text_identity_and_rolls_back_on_includer_drift(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt="fnA = .text:0x80011000; // type:function size:0x10 scope:global\n",
            )
            hdr = _write(root / "src" / "kyoshin" / "Mod.hpp", '#pragma once\nextern "C" void fnA(int x);\n')
            src_def = _write(root / "src" / "kyoshin" / "Mod.cpp", '#include "Mod.hpp"\nextern "C" void fnA(s32 x) {}\n')
            src_inc = _write(root / "src" / "kyoshin" / "Includer.cpp", '#include "Mod.hpp"\nvoid use(int v) { fnA(v); }\n')
            obj_def = _write(root / "build" / "us" / "obj" / "Mod.o", "FAKEELF")
            obj_inc = _write(root / "build" / "us" / "obj" / "Includer.o", "FAKEELF")

            u_def = SimpleNamespace(name="main/kyoshin/Mod", source_path=src_def, base_path=obj_def)
            u_inc = SimpleNamespace(name="main/kyoshin/Includer", source_path=src_inc, base_path=obj_inc)
            proj = self._make_fake_project(root, [u_def, u_inc])

            plan = FDS.build_plan(root, project=proj, use_asm=False)
            orig_hdr_text = hdr.read_text()

            # Case 1: Identical .text -> applied cleanly!
            def fake_hexdiff_ok(unit_name, *, root, build):
                return 0, {"functions": [{"symbol": "fnA", "mark": "✓", "objdiff_percent": 100.0}]}, ""

            with (
                mock.patch.object(FDS.objread, "require_elf", side_effect=lambda p: p),
                mock.patch.object(FDS.objread, "text_bytes", return_value=b"\x4e\x80\x00\x20"),
            ):
                res = FDS.apply_plan_units(
                    ["main/kyoshin/Mod"],
                    project=proj,
                    plan=plan,
                    run_hexdiff=fake_hexdiff_ok,
                    run_full_build=lambda r, reg: (0, "ok"),
                    run_link_gate=lambda r, reg: (0, "ok"),
                )
            self.assertEqual(res["status"], "applied")
            self.assertIn("main/kyoshin/Includer", res["results"][0]["verified_units"])
            self.assertIn("s32 x", hdr.read_text())

            # Restore header and test Case 2: transitive includer .text drifts -> MUST roll back!
            hdr.write_text(orig_hdr_text)
            calls = {"inc": 0}

            def fake_text_drift(path):
                if pathlib.Path(path).name == "Includer.o":
                    calls["inc"] += 1
                    return b"\x4e\x80\x00\x20" if calls["inc"] == 1 else b"\x60\x00\x00\x00"
                return b"\x4e\x80\x00\x20"

            with (
                mock.patch.object(FDS.objread, "require_elf", side_effect=lambda p: p),
                mock.patch.object(FDS.objread, "text_bytes", side_effect=fake_text_drift),
            ):
                res2 = FDS.apply_plan_units(
                    ["main/kyoshin/Mod"],
                    project=proj,
                    plan=plan,
                    run_hexdiff=fake_hexdiff_ok,
                    run_full_build=lambda r, reg: (0, "ok"),
                    run_link_gate=lambda r, reg: (0, "ok"),
                )
            self.assertEqual(res2["status"], "reverted")
            self.assertIn(".text changed on main/kyoshin/Includer", res2["results"][0]["reason"])
            self.assertEqual(hdr.read_text(), orig_hdr_text)

    def test_full_build_failure_rolls_back_and_limit_caps_units(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt=(
                    "fn1 = .text:0x80012000; // type:function size:0x10 scope:global\n"
                    "fn2 = .text:0x80012020; // type:function size:0x10 scope:global\n"
                ),
            )
            _write(root / "src" / "kyoshin" / "Defs.cpp", 'extern "C" void fn1(s32 x) {}\nextern "C" void fn2(s32 y) {}\n')
            u1_src = _write(root / "src" / "kyoshin" / "U1.cpp", 'extern "C" void fn1(int x);\nvoid a(int v) { fn1(v); }\n')
            u2_src = _write(root / "src" / "kyoshin" / "U2.cpp", 'extern "C" void fn2(int y);\nvoid b(int v) { fn2(v); }\n')
            obj1 = _write(root / "build" / "us" / "obj" / "U1.o", "FAKEELF")
            obj2 = _write(root / "build" / "us" / "obj" / "U2.o", "FAKEELF")

            u1 = SimpleNamespace(name="main/kyoshin/U1", source_path=u1_src, base_path=obj1)
            u2 = SimpleNamespace(name="main/kyoshin/U2", source_path=u2_src, base_path=obj2)
            proj = self._make_fake_project(root, [u1, u2])

            plan = FDS.build_plan(root, project=proj, use_asm=False)
            orig1 = u1_src.read_text()
            orig2 = u2_src.read_text()

            def fake_hexdiff_ok(unit_name, *, root, build):
                return 0, {"functions": []}, ""

            # 1. Full build failure MUST roll back all edits!
            with (
                mock.patch.object(FDS.objread, "require_elf", side_effect=lambda p: p),
                mock.patch.object(FDS.objread, "text_bytes", return_value=b"\x4e\x80\x00\x20"),
            ):
                res_fb = FDS.apply_plan_units(
                    ["main/kyoshin/U1", "main/kyoshin/U2"],
                    project=proj,
                    plan=plan,
                    run_hexdiff=fake_hexdiff_ok,
                    run_full_build=lambda r, reg: (1, "FAILED: link error"),
                    run_link_gate=lambda r, reg: (0, "ok"),
                )
            self.assertEqual(res_fb["status"], "reverted_full_build")
            self.assertEqual(u1_src.read_text(), orig1)
            self.assertEqual(u2_src.read_text(), orig2)

            # 2. --limit=1 applies only U1 and leaves U2 untouched
            with (
                mock.patch.object(FDS.objread, "require_elf", side_effect=lambda p: p),
                mock.patch.object(FDS.objread, "text_bytes", return_value=b"\x4e\x80\x00\x20"),
            ):
                res_lim = FDS.apply_plan_units(
                    ["main/kyoshin/U1", "main/kyoshin/U2"],
                    project=proj,
                    plan=plan,
                    limit=1,
                    run_hexdiff=fake_hexdiff_ok,
                    run_full_build=lambda r, reg: (0, "ok"),
                    run_link_gate=lambda r, reg: (0, "ok"),
                )
            self.assertEqual(res_lim["status"], "applied")
            self.assertEqual(res_lim["applied_units"], ["main/kyoshin/U1"])
            self.assertIn("s32 x", u1_src.read_text())
            self.assertEqual(u2_src.read_text(), orig2)

    def test_caller_safety_guards_ptr_vs_ref_float_double_and_void_return(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt=(
                    "fnRef = .text:0x80013000; // type:function size:0x10 scope:global\n"
                    "fnDbl = .text:0x80013020; // type:function size:0x10 scope:global\n"
                    "fnVoid = .text:0x80013040; // type:function size:0x10 scope:global\n"
                ),
            )
            _write(
                root / "src" / "kyoshin" / "Defs.cpp",
                "struct Vec { float x; };\n"
                'extern "C" void fnRef(const Vec& v) {}\n'
                'extern "C" void fnDbl(double d) {}\n'
                'extern "C" void fnVoid() {}\n',
            )
            _write(
                root / "src" / "kyoshin" / "Callers.cpp",
                "struct Vec { float x; };\n"
                'extern "C" void fnRef(const Vec* v);\n'
                'extern "C" void fnDbl(float d);\n'
                'extern "C" int fnVoid();\n'
                "int use(const Vec* p, float f) {\n"
                "    fnRef(p);\n"
                "    fnDbl(f);\n"
                "    return fnVoid();\n"
                "}\n",
            )
            plan = FDS.build_plan(root, use_asm=False)
            entries = {e["key"]: e for e in plan["entries"]}

            self.assertEqual(entries["fnRef"]["edits"][0]["safety"], "needs_review")
            self.assertIn("ptr_vs_ref_caller_syntax", entries["fnRef"]["edits"][0]["review_reasons"])

            self.assertEqual(entries["fnDbl"]["edits"][0]["safety"], "needs_review")
            self.assertIn("float_double_abi_risk", entries["fnDbl"]["edits"][0]["review_reasons"])

            self.assertEqual(entries["fnVoid"]["edits"][0]["safety"], "needs_review")
            self.assertIn("caller_uses_return_of_void", entries["fnVoid"]["edits"][0]["review_reasons"])

    def test_inherited_virtual_override_and_extern_c_body_calls_guarded(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt=(
                    "OnEvt__4CDerFP4CEvt = .text:0x80014000; // type:function size:0x10 scope:global\n"
                    "getObj__4CFooFv = .text:0x80014020; // type:function size:0x10 scope:global\n"
                    "setMode__4CFooFv = .text:0x80014040; // type:function size:0x10 scope:global\n"
                ),
            )
            _write(
                root / "include" / "kyoshin" / "IBase.hpp",
                "class CEvt;\nclass IBase {\npublic:\n    virtual bool OnEvt(CEvt* e);\n};\n",
            )
            _write(
                root / "include" / "kyoshin" / "CDer.hpp",
                '#include "kyoshin/IBase.hpp"\nclass CDer : public IBase {\npublic:\n    void OnEvt();\n};\n',
            )
            _write(
                root / "src" / "kyoshin" / "CDer.cpp",
                '#include "kyoshin/CDer.hpp"\nextern "C" void OnEvt__4CDerFP4CEvt(CDer* s, CEvt* e) {}\n',
            )
            # Call inside an `extern "C"` function body returning incompatible pointer type -> MUST be caught!
            _write(
                root / "include" / "kyoshin" / "CFoo.hpp",
                "struct RealObj {};\nstruct OtherObj {};\n"
                "class CFoo {\npublic:\n    static RealObj* getObj();\n    static void setMode(int m);\n};\n",
            )
            _write(
                root / "src" / "kyoshin" / "UseFoo.cpp",
                '#include "kyoshin/CFoo.hpp"\n'
                'extern "C" OtherObj* getObj__4CFooFv();\n'
                'extern "C" void setMode__4CFooFv();\n'
                'extern "C" void wrapper() {\n'
                "    OtherObj* p = getObj__4CFooFv();\n"
                "    (void)p;\n"
                "}\n",
            )

            plan = FDS.build_plan(root, use_asm=False)
            entries = {e["key"]: e for e in plan["entries"]}

            # Inherited virtual override -> MUST flag virtual_override_risk!
            hdr_der = [e for e in entries["OnEvt__4CDerFP4CEvt"]["edits"] if e["action"] == "fix_header_decl"][0]
            self.assertEqual(hdr_der["safety"], "needs_review")
            self.assertIn("virtual_override_risk", hdr_der["review_reasons"])

            # Call inside extern "C" wrapper using OtherObj* -> MUST flag incompatible_pointer_return!
            ed_obj = [e for e in entries["getObj__4CFooFv"]["edits"] if e["file_path"] == "src/kyoshin/UseFoo.cpp"][0]
            self.assertEqual(ed_obj["safety"], "needs_review")
            self.assertIn("incompatible_pointer_return", ed_obj["review_reasons"])

            # Placeholder Fv with no definition vs typed header `setMode(int m)` -> MUST NOT shrink to `()`!
            hdr_mode = [e for e in entries["setMode__4CFooFv"]["edits"] if e["action"] == "fix_header_decl"][0]
            self.assertEqual(hdr_mode["safety"], "needs_review")
            self.assertIn("placeholder_fv_vs_typed_header", hdr_mode["review_reasons"])

    def test_co_included_extern_c_header_and_mixed_linkage_guards(self):
        with tempfile.TemporaryDirectory() as td:
            root = _make_base_repo(
                pathlib.Path(td),
                symbols_txt=(
                    "getIt__4CMgrFv = .text:0x80015000; // type:function size:0x10 scope:global\n"
                    "mixedFn = .text:0x80015020; // type:function size:0x10 scope:global\n"
                ),
            )
            _write(
                root / "include" / "kyoshin" / "CMgr.hpp",
                "struct CReal {};\nstruct CWrong {};\n"
                "class CMgr {\npublic:\n    static CReal* getIt();\n};\n",
            )
            # Header A has an unfixable caller (assigns to CWrong*)
            _write(
                root / "src" / "kyoshin" / "HdrA.hpp",
                '#include "kyoshin/CMgr.hpp"\n'
                'extern "C" CWrong* getIt__4CMgrFv();\n',
            )
            _write(
                root / "src" / "kyoshin" / "UseA.cpp",
                '#include "HdrA.hpp"\nvoid a() { CWrong* w = getIt__4CMgrFv(); (void)w; }\n',
            )
            # Header B has a void* decl (otherwise safe), but co-exists with unfixed HdrA -> must be guarded!
            _write(
                root / "src" / "kyoshin" / "HdrB.hpp",
                '#include "kyoshin/CMgr.hpp"\n'
                'extern "C" void* getIt__4CMgrFv();\n',
            )
            # Mixed extern "C" vs plain C++ linkage on same free function name
            _write(
                root / "src" / "kyoshin" / "MixDef.cpp",
                'extern "C" void mixedFn(s32 x) {}\n',
            )
            _write(
                root / "src" / "kyoshin" / "MixHdr.hpp",
                'extern "C" void mixedFn(int x);\n',
            )
            _write(
                root / "src" / "kyoshin" / "MixUse.cpp",
                "void mixedFn(int x);\n",
            )

            plan = FDS.build_plan(root, use_asm=False)
            entries = {e["key"]: e for e in plan["entries"]}

            ed_b = [e for e in entries["getIt__4CMgrFv"]["edits"] if e["file_path"] == "src/kyoshin/HdrB.hpp"][0]
            self.assertEqual(ed_b["safety"], "needs_review")
            self.assertIn("co_included_extern_c_header_unfixed", ed_b["review_reasons"])

            for ed in entries["mixedFn"]["edits"]:
                if ed["action"] in ("fix_header_decl", "adjust_local_decl"):
                    self.assertEqual(ed["safety"], "needs_review")
                    self.assertIn("mixed_extern_c_and_cpp_linkage", ed["review_reasons"])


if __name__ == "__main__":
    unittest.main()

"""Unit tests for tools/coop/unextern_c.py (discovery, guards, patching, ELF resolution, apply/rollback)."""

from __future__ import annotations

import pathlib
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest import mock

ROOT = pathlib.Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))

from tools.coop import unextern_c as UEC  # noqa: E402


def _elf_fn(name: str, value: int, size: int, section_name: str = ".text"):
    return SimpleNamespace(name=name, value=value, size=size, section_name=section_name)


class TestParamNormalization(unittest.TestCase):
    def test_wii_typedef_equivalence_and_int_long_distinction(self):
        self.assertEqual(UEC.normalize_param_list("s32 x, u32 y"), ("long", "unsigned long"))
        self.assertEqual(UEC.normalize_param_list("long, unsigned long val"), ("long", "unsigned long"))
        # Under MWCC Wii, s32 (long -> l) != int (i)
        self.assertNotEqual(UEC.normalize_param_list("s32 x"), UEC.normalize_param_list("int x"))
        self.assertEqual(UEC.normalize_param_list("BOOL flag"), ("int",))
        self.assertEqual(UEC.normalize_param_list("void"), ())
        self.assertEqual(UEC.normalize_param_list(""), ())

    def test_pointer_const_and_array_decay(self):
        self.assertEqual(
            UEC.normalize_param_list("const char* s, char const * const t"),
            ("const char*", "const char*"),
        )
        self.assertEqual(
            UEC.normalize_param_list("u8 buf[16], CFoo* self"),
            ("unsigned char*", "CFoo*"),
        )
        self.assertNotEqual(
            UEC.normalize_param_list("CFoo* self"),
            UEC.normalize_param_list("void* self"),
        )


class TestDiscoveryAndParsing(unittest.TestCase):
    def test_finds_inline_standalone_block_and_declspec_defs(self):
        src = "\n".join([
            'extern "C" void inlineFn(s32 a) {',
            "    return;",
            "}",
            'extern "C"',
            "int standaloneFn(void) {",
            "    return 1;",
            "}",
            'extern "C" __declspec(noinline) void noinlineFn(CFoo* self) {',
            "    return;",
            "}",
            'extern "C" {',
            "static int blockFn(VMThread* t, u32 id) {",
            "    return 0;",
            "}",
            "}",
        ])
        defs = UEC.find_extern_c_defs_in_file(src, unit="main/kyoshin/Test", rel_path="src/kyoshin/Test.cpp")
        by_name = {d.name: d for d in defs}
        self.assertEqual(set(by_name.keys()), {"inlineFn", "standaloneFn", "noinlineFn", "blockFn"})
        self.assertEqual(by_name["inlineFn"].style, "inline")
        self.assertEqual(by_name["standaloneFn"].style, "standalone")
        self.assertEqual(by_name["noinlineFn"].style, "inline")
        self.assertEqual(by_name["blockFn"].style, "block")
        self.assertTrue(by_name["blockFn"].is_static)

    def test_detects_asm_and_namespace_and_multi_stmt_decl(self):
        src = "\n".join([
            'extern "C" asm void psVecAdd(register float* d) {',
            "    blr",
            "}",
            "namespace cf {",
            'extern "C" void nsFn(int x) {',
            "    return;",
            "}",
            "}",
        ])
        defs = UEC.find_extern_c_defs_in_file(src, unit="main/kyoshin/Test", rel_path="src/kyoshin/Test.cpp")
        by_name = {d.name: d for d in defs}
        self.assertTrue(by_name["psVecAdd"].is_asm)
        self.assertTrue(by_name["nsFn"].in_namespace)

        decl_src = 'extern "C" { void alpha(int x); void beta(int y); }\n'
        decls = UEC.find_decls_in_file(decl_src, rel_path="src/kyoshin/Caller.cpp", target_names={"alpha", "beta"})
        self.assertTrue(decls["alpha"][0].multi_stmt_line)
        self.assertTrue(decls["beta"][0].multi_stmt_line)


class TestPatchRemoveExternC(unittest.TestCase):
    def test_inline_and_standalone_are_line_neutral(self):
        lines = [
            'extern "C" void foo(int x);',
            'extern "C"',
            "void bar(int x);",
            'extern "C" void foo(int x) {',
            "    bar(x);",
            "}",
            'extern "C"',
            "void bar(int x) {}",
        ]
        decls = UEC.find_decls_in_file("\n".join(lines), rel_path="a.cpp", target_names={"foo", "bar"})
        all_ds = decls["foo"] + decls["bar"]
        new_lines, edits, warns = UEC.patch_remove_extern_c_from_file(
            lines, {"foo", "bar"}, def_lines={"foo": 4, "bar": 8}, decl_sites=all_ds,
        )
        self.assertEqual(warns, [])
        self.assertEqual(edits, 4)
        self.assertEqual(len(new_lines), len(lines))
        self.assertEqual(new_lines[0], "void foo(int x);")
        self.assertEqual(new_lines[1], "")
        self.assertEqual(new_lines[3], "void foo(int x) {")
        self.assertEqual(new_lines[6], "")

    def test_full_block_unwrap_and_mixed_block_extract(self):
        # Full block unwrap (with #ifdef __cplusplus guard)
        hdr = [
            "#pragma once",
            "#ifdef __cplusplus",
            'extern "C" {',
            "#endif",
            "void onlyFn(int x);",
            "#ifdef __cplusplus",
            "}",
            "#endif",
        ]
        decls = UEC.find_decls_in_file("\n".join(hdr), rel_path="a.hpp", target_names={"onlyFn"})
        new_hdr, edits, warns = UEC.patch_remove_extern_c_from_file(
            hdr, {"onlyFn"}, decl_sites=decls["onlyFn"],
        )
        self.assertEqual(warns, [])
        self.assertEqual(edits, 1)
        self.assertNotIn('extern "C"', "\n".join(new_hdr))
        self.assertIn("void onlyFn(int x);", new_hdr)

        # Mixed block: keeps data decl inside extern "C", moves converted decl right after `}`
        mixed = [
            'extern "C" {',
            "    extern u32 gFlag;",
            "    void movedFn(int x);",
            "}",
            "void caller() { movedFn(1); }",
        ]
        mdecls = UEC.find_decls_in_file("\n".join(mixed), rel_path="b.cpp", target_names={"movedFn"})
        new_mixed, edits2, warns2 = UEC.patch_remove_extern_c_from_file(
            mixed, {"movedFn"}, decl_sites=mdecls["movedFn"],
        )
        self.assertEqual(warns2, [])
        self.assertEqual(edits2, 1)
        joined = "\n".join(new_mixed)
        self.assertEqual(joined.count('extern "C" {'), 1)
        self.assertIn("extern u32 gFlag;", joined)
        # movedFn now sits AFTER the closing `}`
        self.assertLess(new_mixed.index("}"), new_mixed.index("void movedFn(int x);"))

    def test_inline_decl_inside_extern_c_block_is_hoisted(self):
        lines = [
            'extern "C" {',
            "    void keptFn(void);",
            '    extern "C" bool Scn_IsDefaultScale(class CScn* scene);',
            "}",
        ]
        decls = UEC.find_decls_in_file(
            "\n".join(lines), rel_path="Walker.hpp", target_names={"Scn_IsDefaultScale"}
        )
        self.assertEqual(len(decls["Scn_IsDefaultScale"]), 1)
        self.assertEqual(decls["Scn_IsDefaultScale"][0].style, "block")
        new_lines, edits, warns = UEC.patch_remove_extern_c_from_file(
            lines, {"Scn_IsDefaultScale"}, decl_sites=decls["Scn_IsDefaultScale"],
        )
        self.assertEqual(warns, [])
        self.assertEqual(edits, 1)
        close_idx = new_lines.index("}")
        decl_idx = new_lines.index("bool Scn_IsDefaultScale(class CScn* scene);")
        self.assertLess(close_idx, decl_idx)
        self.assertNotIn('extern "C" bool Scn_IsDefaultScale', "\n".join(new_lines))


class TestElfMangleResolution(unittest.TestCase):
    def test_resolves_by_exact_offset_and_size(self):
        before = [_elf_fn("foo", 0x0, 0x40), _elf_fn("bar", 0x40, 0x20)]
        after = [_elf_fn("foo__FP4CFool", 0x0, 0x40), _elf_fn("bar__Fv", 0x40, 0x20)]
        renames, errs = UEC.resolve_mangled_names_from_elf(before, after, {"foo", "bar"})
        self.assertEqual(errs, [])
        self.assertEqual(renames, {"foo": "foo__FP4CFool", "bar": "bar__Fv"})

    def test_rejects_unmangled_or_missing(self):
        before = [_elf_fn("foo", 0x0, 0x40)]
        after_same = [_elf_fn("foo", 0x0, 0x40)]
        renames, errs = UEC.resolve_mangled_names_from_elf(before, after_same, {"foo"})
        self.assertEqual(renames, {})
        self.assertTrue(any("stayed unmangled" in e for e in errs))


class TestPlanGuardsAndApply(unittest.TestCase):
    def _make_fixture(self, td: pathlib.Path) -> pathlib.Path:
        for d in [
            "src/kyoshin",
            "src/kyoshin/plugin",
            "libs/nw4r/src/ut",
            "libs/monolib/src/vm",
            "libs/monolib/include/monolib/vm",
            "config/us",
            "config/eu",
            "config/jp",
            "tools/coop",
        ]:
            (td / d).mkdir(parents=True, exist_ok=True)

        # Shared C header included by yvm2.c
        (td / "libs/monolib/include/monolib/vm/yvm2.h").write_text(
            '#ifdef __cplusplus\nextern "C" {\n#endif\nvoid cSharedApi(int x);\n#ifdef __cplusplus\n}\n#endif\n'
        )
        (td / "libs/monolib/src/vm/yvm2.c").write_text(
            '#include "monolib/vm/yvm2.h"\n'
            "// comment mentioning cleanFn does not block!\n"
            "void vmCall(S* s) { s->cleanFn = 1; cSharedApi(1); directCRef(); }\n"
        )

        # Game TU with convertible + guarded functions
        (td / "src/kyoshin/Demo.cpp").write_text("\n".join([
            '#include "monolib/vm/yvm2.h"',
            'extern "C" void cleanFn(s32 x) { return; }',
            'extern "C" void mismatchFn(CFoo* self) { return; }',
            'extern "C" void __ct__4CFooFv(CFoo* self) { return; }',
            'extern "C" void sinit_80123456(void) { return; }',
            'extern "C" void sinit_eu_80452248(void) { return; }',
            'extern "C" void _sinit_jp_80123458(void) { return; }',
            'extern "C" void directCRef(void) { return; }',
            'extern "C" void cSharedApi(int x) { return; }',
            'extern "C" void dataSym(void) { return; }',
            'extern "C" void dupSym(void) { return; }',
            'extern "C" void ruleSym(void) { return; }',
        ]) + "\n")

        # Caller TU with matching decl for cleanFn and mismatched decl for mismatchFn
        (td / "src/kyoshin/Caller.cpp").write_text("\n".join([
            'extern "C" void cleanFn(long a);',
            'extern "C" void mismatchFn(void* self);',
            "void run() { cleanFn(1); mismatchFn(0); }",
        ]) + "\n")

        # nw4r TU (must be guarded)
        (td / "libs/nw4r/src/ut/ut_Demo.cpp").write_text(
            'extern "C" void nw4rFn(void) { return; }\n'
        )

        # Plugin TU
        (td / "src/kyoshin/plugin/pluginDemo.cpp").write_text(
            'extern "C" int demo_cmd(VMThread* t) { return 0; }\n'
            'static PluginFuncData sTab[] = { { "cmd", demo_cmd }, { 0, 0 } };\n'
        )

        # symbols.txt across all 3 regions
        syms = "\n".join([
            "cleanFn = .text:0x80010000; // type:function size:0x10 scope:global",
            "mismatchFn = .text:0x80010010; // type:function size:0x10 scope:global",
            "__ct__4CFooFv = .text:0x80010020; // type:function size:0x10 scope:global",
            "sinit_80123456 = .text:0x80010030; // type:function size:0x10 scope:global",
            "sinit_eu_80452248 = .text:0x80010034; // type:function size:0x10 scope:global",
            "_sinit_jp_80123458 = .text:0x80010038; // type:function size:0x10 scope:global",
            "directCRef = .text:0x80010040; // type:function size:0x10 scope:global",
            "cSharedApi = .text:0x80010050; // type:function size:0x10 scope:global",
            "dataSym = .data:0x80500000; // type:object size:0x4 scope:global",
            "dupSym = .text:0x80010060; // type:function size:0x10 scope:local",
            "dupSym = .text:0x80010070; // type:function size:0x10 scope:local",
            "ruleSym = .text:0x80010080; // type:function size:0x10 scope:global",
            "nw4rFn = .text:0x80010090; // type:function size:0x10 scope:global",
            "demo_cmd = .text:0x800100A0; // type:function size:0x10 scope:global",
        ]) + "\n"
        for reg in ("us", "eu", "jp"):
            (td / f"config/{reg}/symbols.txt").write_text(syms)

        (td / "tools/postprocess_reloc_names.py").write_text('UNIT_RULES = {"ruleSym": {}}\n')
        (td / "tools/coop/targets.json").write_text('{"targets": [{"symbol": "cleanFn", "status": "FULL_MATCH"}]}\n')
        return td

    def test_build_plan_enforces_all_guards(self):
        with tempfile.TemporaryDirectory() as tmp:
            td = self._make_fixture(pathlib.Path(tmp))
            plan = UEC.build_plan(td, project=None, region="us", exclude_plugins=False)
            rows = {c["name"]: c for rs in plan["units"].values() for c in rs}

            # cleanFn: comment + struct field in yvm2.c do NOT block; s32 == long matches!
            self.assertEqual(rows["cleanFn"]["status"], "convertible")
            self.assertEqual(len(rows["cleanFn"]["decl_sites"]), 1)

            # demo_cmd: convertible by default, tagged as plugin + selector table
            self.assertEqual(rows["demo_cmd"]["status"], "convertible")
            self.assertTrue(rows["demo_cmd"]["in_plugin_unit"])
            self.assertTrue(rows["demo_cmd"]["in_selector_table"])

            # Guarded cases
            self.assertIn("decl_sig_mismatch", rows["mismatchFn"]["guards"])
            self.assertIn("premangled_name", rows["__ct__4CFooFv"]["guards"])
            self.assertIn("sinit_placeholder", rows["sinit_80123456"]["guards"])
            self.assertIn("sinit_placeholder", rows["sinit_eu_80452248"]["guards"])
            self.assertIn("sinit_placeholder", rows["_sinit_jp_80123458"]["guards"])
            self.assertIn("c_or_asm_ref", rows["directCRef"]["guards"])
            self.assertIn("c_included_header", rows["cSharedApi"]["guards"])
            self.assertIn("data_symbol", rows["dataSym"]["guards"])
            self.assertIn("ambiguous_symbols_txt", rows["dupSym"]["guards"])
            self.assertIn("config_or_unit_rules_ref", rows["ruleSym"]["guards"])
            self.assertIn("cpp_middleware_nw4r", rows["nw4rFn"]["guards"])

            # With --exclude-plugins, demo_cmd is guarded
            plan_no_plug = UEC.build_plan(td, project=None, region="us", exclude_plugins=True)
            rows2 = {c["name"]: c for rs in plan_no_plug["units"].values() for c in rs}
            self.assertIn("plugin_unit_excluded", rows2["demo_cmd"]["guards"])

    def test_apply_unit_happy_path_and_rollback_on_text_change(self):
        with tempfile.TemporaryDirectory() as tmp:
            td = self._make_fixture(pathlib.Path(tmp))
            demo_obj = td / "Demo.o"
            caller_obj = td / "Caller.o"
            demo_obj.write_bytes(b"ELF")
            caller_obj.write_bytes(b"ELF")

            demo_unit = SimpleNamespace(
                name="main/kyoshin/Demo",
                source_path=td / "src/kyoshin/Demo.cpp",
                base_path=demo_obj,
            )
            caller_unit = SimpleNamespace(
                name="main/kyoshin/Caller",
                source_path=td / "src/kyoshin/Caller.cpp",
                base_path=caller_obj,
            )
            fake_project = SimpleNamespace(
                root=td,
                resolve_unit=lambda u: demo_unit if u == "main/kyoshin/Demo" else caller_unit,
                load_objdiff_units=lambda: [demo_unit, caller_unit],
            )
            plan = UEC.build_plan(td, project=fake_project, region="us")
            demo_rows = plan["units"]["main/kyoshin/Demo"]

            # Track calls for happy path
            build_stage = {"demo_builds": 0, "renamed": []}

            def fake_hexdiff(unit, *, root, build=True, timeout=300):
                if unit == "main/kyoshin/Demo":
                    if build:
                        build_stage["demo_builds"] += 1
                    sym = "cleanFn__Fl" if build_stage["renamed"] else "cleanFn"
                    return 0, {"functions": [{"symbol": sym, "mark": "✓"}]}, ""
                return 0, {"functions": [{"symbol": "run__Fv", "mark": "✓"}]}, ""

            def fake_elf_funcs(path):
                if build_stage["demo_builds"] == 0:
                    return [_elf_fn("cleanFn", 0x0, 0x10)]
                return [_elf_fn("cleanFn__Fl", 0x0, 0x10)]

            def fake_apply_renames(root, pairs):
                build_stage["renamed"].extend(pairs)
                return {}

            with mock.patch.object(UEC.objread, "require_elf", lambda p: p), \
                 mock.patch.object(UEC.objread, "text_bytes", lambda p: b"\x4e\x80\x00\x20"):
                res = UEC.apply_unit(
                    "main/kyoshin/Demo",
                    demo_rows,
                    project=fake_project,
                    run_hexdiff=fake_hexdiff,
                    list_elf_funcs=fake_elf_funcs,
                    apply_renames=fake_apply_renames,
                )

            self.assertEqual(res["status"], "applied")
            self.assertEqual(res["renames"], {"cleanFn": "cleanFn__Fl"})
            self.assertEqual(build_stage["renamed"], [("cleanFn", "cleanFn__Fl")])
            self.assertIn("void cleanFn(s32 x) {", (td / "src/kyoshin/Demo.cpp").read_text())
            self.assertNotIn('extern "C" void cleanFn', (td / "src/kyoshin/Caller.cpp").read_text())
            self.assertIn("main/kyoshin/Caller", res["callers_verified"])

            # Now test rollback when .text bytes change on rebuild!
            td2 = self._make_fixture(pathlib.Path(tmp) / "rb")
            demo_obj2 = td2 / "Demo.o"
            caller_obj2 = td2 / "Caller.o"
            demo_obj2.write_bytes(b"ELF")
            caller_obj2.write_bytes(b"ELF")
            orig_demo = (td2 / "src/kyoshin/Demo.cpp").read_text()
            orig_caller = (td2 / "src/kyoshin/Caller.cpp").read_text()
            demo_u2 = SimpleNamespace(name="main/kyoshin/Demo", source_path=td2 / "src/kyoshin/Demo.cpp", base_path=demo_obj2)
            caller_u2 = SimpleNamespace(name="main/kyoshin/Caller", source_path=td2 / "src/kyoshin/Caller.cpp", base_path=caller_obj2)
            fp2 = SimpleNamespace(
                root=td2,
                resolve_unit=lambda u: demo_u2 if u == "main/kyoshin/Demo" else caller_u2,
                load_objdiff_units=lambda: [demo_u2, caller_u2],
            )
            plan2 = UEC.build_plan(td2, project=fp2, region="us")
            calls = {"n": 0}

            def changing_text(p):
                if p == demo_obj2:
                    calls["n"] += 1
                    return b"\x4e\x80\x00\x20" if calls["n"] == 1 else b"\x60\x00\x00\x00"
                return b"\x4e\x80\x00\x20"

            with mock.patch.object(UEC.objread, "require_elf", lambda p: p), \
                 mock.patch.object(UEC.objread, "text_bytes", changing_text):
                res2 = UEC.apply_unit(
                    "main/kyoshin/Demo",
                    plan2["units"]["main/kyoshin/Demo"],
                    project=fp2,
                    run_hexdiff=lambda u, *, root, build=True, timeout=300: (0, {"functions": []}, ""),
                    list_elf_funcs=lambda p: [_elf_fn("cleanFn", 0x0, 0x10)],
                    apply_renames=lambda r, pairs: {},
                )

            self.assertEqual(res2["status"], "reverted")
            self.assertIn(".text changed", res2["reason"])
            self.assertEqual((td2 / "src/kyoshin/Demo.cpp").read_text(), orig_demo)
            self.assertEqual((td2 / "src/kyoshin/Caller.cpp").read_text(), orig_caller)

    def test_header_includer_verification_and_rollback(self):
        with tempfile.TemporaryDirectory() as tmp:
            td = self._make_fixture(pathlib.Path(tmp))
            # Shared header + transitive wrapper header + unedited includer TU
            (td / "src/kyoshin/Demo.hpp").write_text('extern "C" void cleanFn(s32 x);\n')
            (td / "src/kyoshin/Mid.hpp").write_text('#include "kyoshin/Demo.hpp"\n')
            (td / "src/kyoshin/Includer.cpp").write_text(
                '#include "kyoshin/Mid.hpp"\nvoid incCaller() { cleanFn(1); }\n'
            )
            demo_obj = td / "Demo.o"
            caller_obj = td / "Caller.o"
            inc_obj = td / "Includer.o"
            for o in (demo_obj, caller_obj, inc_obj):
                o.write_bytes(b"ELF")

            demo_u = SimpleNamespace(name="main/kyoshin/Demo", source_path=td / "src/kyoshin/Demo.cpp", base_path=demo_obj)
            caller_u = SimpleNamespace(name="main/kyoshin/Caller", source_path=td / "src/kyoshin/Caller.cpp", base_path=caller_obj)
            inc_u = SimpleNamespace(name="main/kyoshin/Includer", source_path=td / "src/kyoshin/Includer.cpp", base_path=inc_obj)
            all_u = [demo_u, caller_u, inc_u]
            fp = SimpleNamespace(
                root=td,
                resolve_unit=lambda u: {"main/kyoshin/Demo": demo_u, "main/kyoshin/Caller": caller_u, "main/kyoshin/Includer": inc_u}[u],
                load_objdiff_units=lambda: all_u,
            )

            # Transitive includer discovery finds Includer.cpp through Mid.hpp -> Demo.hpp
            includers = UEC.find_header_includer_units(
                td, {td / "src/kyoshin/Demo.hpp"}, all_u, exclude_source=demo_u.source_path
            )
            self.assertEqual([u.name for u in includers], ["main/kyoshin/Includer"])

            # apply_unit must rebuild Includer and roll back if Includer fails to compile
            plan = UEC.build_plan(td, project=fp, region="us")
            orig_hdr = (td / "src/kyoshin/Demo.hpp").read_text()
            stage = {"demo_builds": 0, "renamed": False}

            def fake_hexdiff(unit, *, root, build=True, timeout=300):
                if unit == "main/kyoshin/Demo":
                    if build:
                        stage["demo_builds"] += 1
                    sym = "cleanFn__Fl" if stage["renamed"] else "cleanFn"
                    return 0, {"functions": [{"symbol": sym, "mark": "✓", "objdiff_percent": 100.0}]}, ""
                if unit == "main/kyoshin/Includer" and build and stage["renamed"]:
                    return 2, None, "illegal overloading"
                return 0, {"functions": [{"symbol": "incCaller__Fv", "mark": "✓", "objdiff_percent": 100.0}]}, ""

            def fake_elf(path):
                return [_elf_fn("cleanFn__Fl" if stage["demo_builds"] > 0 else "cleanFn", 0x0, 0x10)]

            def fake_rename(r, pairs):
                stage["renamed"] = True
                return {}

            with mock.patch.object(UEC.objread, "require_elf", lambda p: p), \
                 mock.patch.object(UEC.objread, "text_bytes", lambda p: b"\x4e\x80\x00\x20"):
                res = UEC.apply_unit(
                    "main/kyoshin/Demo",
                    plan["units"]["main/kyoshin/Demo"],
                    project=fp,
                    run_hexdiff=fake_hexdiff,
                    list_elf_funcs=fake_elf,
                    apply_renames=fake_rename,
                )

            self.assertEqual(res["status"], "reverted")
            self.assertIn("main/kyoshin/Includer", res["reason"])
            self.assertEqual((td / "src/kyoshin/Demo.hpp").read_text(), orig_hdr)

    def test_check_report_parity_accounts_for_renames(self):
        baseline = {"main/kyoshin/Demo": {"cleanFn", "otherFn"}}
        hd_ok = {
            "functions": [
                {"symbol": "cleanFn__Fl", "mark": "✓", "objdiff_percent": 100.0},
                {"symbol": "otherFn", "mark": "◇", "objdiff_percent": 100.0},
            ]
        }
        self.assertEqual(
            UEC.check_report_parity("main/kyoshin/Demo", hd_ok, baseline, {"cleanFn": "cleanFn__Fl"}),
            [],
        )
        hd_regressed = {
            "functions": [
                {"symbol": "cleanFn__Fl", "mark": "✓", "objdiff_percent": 100.0},
                {"symbol": "otherFn", "mark": "≈", "objdiff_percent": 99.83},
            ]
        }
        lost = UEC.check_report_parity("main/kyoshin/Demo", hd_regressed, baseline, {"cleanFn": "cleanFn__Fl"})
        self.assertEqual(lost, ["otherFn(≈ 99.83%)"])


if __name__ == "__main__":
    unittest.main()

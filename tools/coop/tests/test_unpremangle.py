"""Unit tests for tools/coop/lib/mwcc_demangle.py and tools/coop/unpremangle.py."""

from __future__ import annotations

import json
import pathlib
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest import mock

ROOT = pathlib.Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))

from tools.coop import unpremangle as UP  # noqa: E402
from tools.coop.lib.mwcc_demangle import (  # noqa: E402
    demangle,
    is_special_non_function,
)


def _write(path: pathlib.Path, content: str) -> pathlib.Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")
    return path


class TestMwccDemangler(unittest.TestCase):
    def test_class_namespace_const_pointers_refs(self):
        d = demangle("getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout")
        self.assertIsNotNone(d)
        self.assertEqual(d.kind, "method")
        self.assertEqual(d.scope, ("CDeviceFont",))
        self.assertEqual(d.name, "getFontInfo")
        self.assertFalse(d.is_const)
        self.assertEqual(d.param_canonical_sig, ("unsigned long", "nw4r::lyt::Layout*"))

        d2 = demangle("GetSoundCount__Q34nw4r3snd12SoundArchiveCFv")
        self.assertIsNotNone(d2)
        self.assertEqual(d2.scope, ("nw4r", "snd", "SoundArchive"))
        self.assertEqual(d2.name, "GetSoundCount")
        self.assertTrue(d2.is_const)
        self.assertEqual(d2.param_canonical_sig, ())

        d3 = demangle("getFrame2ViewOffset__10CViewFrameFR7CRect16PC10CViewFrame")
        self.assertIsNotNone(d3)
        self.assertEqual(d3.param_canonical_sig, ("CRect16&", "const CViewFrame*"))

    def test_variadic_and_namespace_free_funcs(self):
        d = demangle("Warning__Q24nw4r2dbFPCciPCce")
        self.assertIsNotNone(d)
        self.assertEqual(d.scope, ("nw4r", "db"))
        self.assertEqual(d.name, "Warning")
        self.assertTrue(d.is_variadic)
        self.assertEqual(d.param_canonical_sig, ("const char*", "int", "const char*", "..."))

    def test_templates_arrays_funcptrs_and_operators(self):
        d_tpl = demangle("format__Q22ml10FixStr<32>FPCce")
        self.assertIsNotNone(d_tpl)
        self.assertEqual(d_tpl.scope, ("ml", "FixStr<32>"))
        self.assertEqual(d_tpl.name, "format")
        self.assertEqual(d_tpl.param_canonical_sig, ("const char*", "..."))

        d_tpl2 = demangle("Move__18CTTask<9CTaskGame>Fv")
        self.assertIsNotNone(d_tpl2)
        self.assertEqual(d_tpl2.scope, ("CTTask<CTaskGame>",))
        self.assertEqual(d_tpl2.param_canonical_sig, ())

        d_arr = demangle("draw__Q310homebutton3gui9InterfaceFRA3_A4_f")
        self.assertIsNotNone(d_arr)
        self.assertEqual(d_arr.param_canonical_sig, ("float (&)[3][4]",))

        d_arr_c = demangle("uploadLodMatrix__FllPA3_A4_Cf")
        self.assertIsNotNone(d_arr_c)
        self.assertEqual(d_arr_c.kind, "free")
        self.assertEqual(d_arr_c.param_canonical_sig, ("long", "long", "const float (*)[3][4]"))

        d_fp = demangle("qsortEntries__FPPvPPvPFPCvPCv_i")
        self.assertIsNotNone(d_fp)
        self.assertEqual(
            d_fp.param_canonical_sig,
            ("void**", "void**", "int (*)(const void*, const void*)"),
        )

        d_op = demangle("__vc__Q34nw4r3g3d6ResDicCFPCc")
        self.assertIsNotNone(d_op)
        self.assertEqual(d_op.kind, "operator")
        self.assertEqual(d_op.name, "operator[]")
        self.assertTrue(d_op.is_const)
        self.assertEqual(d_op.param_canonical_sig, ("const char*",))

        d_as = demangle("__as__11_GXColorS10FRC11_GXColorS10")
        self.assertIsNotNone(d_as)
        self.assertEqual(d_as.kind, "operator")
        self.assertEqual(d_as.name, "operator=")
        self.assertEqual(d_as.param_canonical_sig, ("const _GXColorS10&",))

        d_conv = demangle("__opPCc__4CStrCFv")
        self.assertIsNotNone(d_conv)
        self.assertEqual(d_conv.kind, "conv_op")
        self.assertEqual(d_conv.name, "operator const char*")
        self.assertTrue(d_conv.is_const)

    def test_ctors_dtors_backrefs_memptrs_and_rejects(self):
        d_ct = demangle("__ct__8CProcessFv")
        self.assertIsNotNone(d_ct)
        self.assertEqual(d_ct.kind, "ctor")
        self.assertEqual(d_ct.scope, ("CProcess",))

        d_dt = demangle("__dt__Q212CUICfManager5CTestFv")
        self.assertIsNotNone(d_dt)
        self.assertEqual(d_dt.kind, "dtor")
        self.assertEqual(d_dt.scope, ("CUICfManager", "CTest"))

        d_rep = demangle("foo__4CFooFiT1N21")
        self.assertIsNotNone(d_rep)
        self.assertEqual(d_rep.param_canonical_sig, ("int", "int", "int", "int"))

        d_mp = demangle("bind__4CFooFM4CBarFi_v")
        self.assertIsNotNone(d_mp)
        self.assertEqual(d_mp.param_canonical_sig, ("void (CBar::*)(int)",))

        # Must reject non-functions and hex-suffixed placeholders
        for bad in (
            "__vt__Q26mpfsys18MPFDrawDisplayList",
            "__RTTI__8CMcaFile",
            "@4@foo__4CFooFv",
            "__ct__800FBF08",
            "__dt__800A75FC",
            "Print__Q34nw4r2ut17TextWriterBaseFPCwi",
            "plainFunc",
        ):
            self.assertIsNone(demangle(bad), msg=f"expected None for {bad}")
        self.assertTrue(is_special_non_function("__vt__Q26mpfsys18MPFDrawDisplayList"))
        self.assertTrue(is_special_non_function("__RTTI__8CMcaFile"))


class TestHeaderIndexAndRewrites(unittest.TestCase):
    def test_static_member_dot_virtual_nested_and_decl_cleanup(self):
        with tempfile.TemporaryDirectory() as td:
            root = pathlib.Path(td)
            _write(
                root / "libs/monolib/include/monolib/base.hpp",
                """#pragma once
namespace mtl { typedef unsigned long ALLOC_HANDLE; }
class CBase {
public:
    virtual void vcall(int x);
    void nonVirt(mtl::ALLOC_HANDLE h);
    static int getCount();
    static CBase* getInstance();
};
class CDerived : public CBase {
public:
    void vcall(int x); // inherited virtual!
};
namespace nw4r { namespace math {
    float SinFIdx(float x);
} }
""",
            )
            _write(
                root / "src/kyoshin/Test.cpp",
                """#include "monolib/base.hpp"

extern "C" {
void vcall__8CDerivedFi(CDerived* self, int x);
void nonVirt__5CBaseFUl(CBase* self, unsigned long h);
int getCount__5CBaseFv();
float SinFIdx__Q24nw4r4mathFf(float x);
}

void run(CDerived* d, CBase obj) {
    vcall__8CDerivedFi(d, 7);
    nonVirt__5CBaseFUl(&obj, getCount__5CBaseFv());
    float y = SinFIdx__Q24nw4r4mathFf(1.0f);
    int (*fn)() = &getCount__5CBaseFv;
    (void)y;
    (void)fn;
}
""",
            )
            _write(root / "config/us/symbols.txt", "")

            plan = UP.build_plan(root)
            rows = {r["symbol"]: r for u in plan["units"].values() for r in u}
            for sym in (
                "vcall__8CDerivedFi",
                "nonVirt__5CBaseFUl",
                "getCount__5CBaseFv",
                "SinFIdx__Q24nw4r4mathFf",
            ):
                self.assertEqual(rows[sym]["status"], "convertible", msg=f"{sym}: {rows[sym]}")

            # Virtual inherited method MUST use qualified direct call to preserve `bl` codegen!
            self.assertTrue(rows["vcall__8CDerivedFi"]["member_is_virtual"])
            self.assertEqual(rows["vcall__8CDerivedFi"]["rewrites"][0]["kind"], "qualified_virtual")
            self.assertEqual(rows["vcall__8CDerivedFi"]["rewrites"][0]["after"], "d->CDerived::vcall(7)")

            # Patch the file text and verify nested call + dot syntax + empty extern "C" block unwrap!
            index = UP.build_header_index(root)
            all_headers = set(index.header_include_spelling.keys())
            raw = (root / "src/kyoshin/Test.cpp").read_text()
            closure = UP._compute_file_include_closure("src/kyoshin/Test.cpp", raw, index, all_headers)
            occs_map, decls_map = UP.scan_file_occurrences(raw, "src/kyoshin/Test.cpp", index)

            span_edits = []
            decls_rm = []
            for sym in rows:
                dem = demangle(sym)
                mem, _, _ = UP._match_header_member(dem, index, closure, "src/kyoshin/Test.cpp")
                for occ in occs_map[sym]:
                    if occ.kind == "call":
                        se, _ = UP.build_call_span_edits(occ, mem, raw)
                        span_edits.extend(se)
                    elif occ.kind == "addr_of":
                        se, _ = UP.build_addr_of_span_edits(occ, mem)
                        span_edits.extend(se)
                decls_rm.extend(decls_map.get(sym, []))

            patched, stats = UP.patch_file_text(raw, span_edits, decls_rm, [])
            self.assertEqual(stats["decls_removed"], 4)
            self.assertIn("d->CDerived::vcall(7);", patched)
            self.assertIn("obj.nonVirt(CBase::getCount());", patched)
            self.assertIn("nw4r::math::SinFIdx(1.0f);", patched)
            self.assertIn("&CBase::getCount;", patched)
            self.assertNotIn('extern "C"', patched)


class TestGuards(unittest.TestCase):
    def test_all_major_guards(self):
        with tempfile.TemporaryDirectory() as td:
            root = pathlib.Path(td)
            _write(
                root / "include/Api.hpp",
                """#pragma once
class CSecret {
private:
    void privFn();
protected:
    void protFn();
public:
    void pubFn(int x);
    void constFn() const;
    static int statFn(int x);
    inline void inlFn() {}
};
class CChild : public CSecret {
public:
    void callProt();
};
""",
            )
            # Cycle headers: CycleA includes CycleB; CycleB calls CycleA method (not yet included)
            _write(
                root / "include/CycleA.hpp",
                """#pragma once
#include "CycleB.hpp"
class CCycleA { public: static void ping(); };
""",
            )
            _write(
                root / "include/CycleB.hpp",
                """#pragma once
extern "C" void ping__7CCycleAFv();
inline void bounce() { ping__7CCycleAFv(); }
""",
            )
            # Hub conflict header defining LocalClash
            _write(
                root / "include/HubHdr.hpp",
                """#pragma once
struct LocalClash { int a; };
class CHub { public: static void go(); };
""",
            )
            # Kyoshin-only header (not includable from monolib)
            _write(
                root / "src/kyoshin/KyoOnly.hpp",
                """#pragma once
class CKyoOnly { public: static void kyo(); };
""",
            )
            _write(
                root / "libs/monolib/src/MonoCaller.cpp",
                """extern "C" void kyo__8CKyoOnlyFv();
void f() { kyo__8CKyoOnlyFv(); }
""",
            )
            _write(
                root / "src/kyoshin/GuardsTest.cpp",
                """#include "Api.hpp"

struct LocalClash { int b; };

extern "C" void privFn__7CSecretFv(CSecret* p);
extern "C" void protFn__7CSecretFv(CSecret* p);
extern "C" void pubFn__7CSecretFi(void* p, int x);
extern "C" float statFn__7CSecretFi(int x);
extern "C" void go__4CHubFv();
extern "C" void inlFn__7CSecretFv(CSecret* p);
extern "C" void dataSym__7CSecretFv();

void badCalls(CSecret* s, const CSecret* cs, void* vp) {
    privFn__7CSecretFv(s);
    protFn__7CSecretFv(s);
    pubFn__7CSecretFi(vp, 1);
    statFn__7CSecretFi(2);
    go__4CHubFv();
    inlFn__7CSecretFv(s);
    void* tbl[] = { (void*)&pubFn__7CSecretFi };
    dataSym__7CSecretFv();
    (void)cs;
    (void)tbl;
}

void CChild::callProt() {
    protFn__7CSecretFv(this);
}
""",
            )
            _write(
                root / "config/us/symbols.txt",
                "dataSym__7CSecretFv = .data:0x80500000; // type:object size:0x4\n",
            )

            plan = UP.build_plan(root)
            by_file_sym = {
                (r["file_path"], r["symbol"]): r
                for u in plan["units"].values()
                for r in u
            }

            # Private member inaccessible from free function
            self.assertIn("inaccessible_private", by_file_sym[("src/kyoshin/GuardsTest.cpp", "privFn__7CSecretFv")]["guards"])
            # Protected member inaccessible from badCalls (even though CChild::callProt can access it)
            self.assertIn("inaccessible_protected", by_file_sym[("src/kyoshin/GuardsTest.cpp", "protFn__7CSecretFv")]["guards"])
            # Receiver type mismatch (`void*` vs `CSecret*`) AND non-static address-of report
            pub_row = by_file_sym[("src/kyoshin/GuardsTest.cpp", "pubFn__7CSecretFi")]
            self.assertIn("receiver_type_mismatch", pub_row["guards"])
            self.assertIn("address_of_nonstatic_member", pub_row["guards"])
            self.assertEqual(len(pub_row["addr_of_reports"]), 1)
            # Return type mismatch (`float` vs `int`)
            self.assertIn("return_type_mismatch", by_file_sym[("src/kyoshin/GuardsTest.cpp", "statFn__7CSecretFi")]["guards"])
            # Hub type conflict (`LocalClash`)
            self.assertIn("hub_type_conflict", by_file_sym[("src/kyoshin/GuardsTest.cpp", "go__4CHubFv")]["guards"])
            # Inline body in header
            self.assertIn("inline_definition_in_header", by_file_sym[("src/kyoshin/GuardsTest.cpp", "inlFn__7CSecretFv")]["guards"])
            # Data symbol in symbols.txt
            self.assertIn("data_symbol", by_file_sym[("src/kyoshin/GuardsTest.cpp", "dataSym__7CSecretFv")]["guards"])
            # Include cycle
            self.assertIn("include_cycle", by_file_sym[("include/CycleB.hpp", "ping__7CCycleAFv")]["guards"])
            # Header not includable (monolib -> src/kyoshin)
            self.assertIn("header_not_includable", by_file_sym[("libs/monolib/src/MonoCaller.cpp", "kyo__8CKyoOnlyFv")]["guards"])


class TestApplyVerificationAndRollback(unittest.TestCase):
    def _make_repo(self, td: str):
        root = pathlib.Path(td)
        _write(
            root / "include/FooApi.hpp",
            """#pragma once
class CFoo {
public:
    static int getVal();
};
""",
        )
        # Companion header declaring the premangled symbol (included by UnitA and UnitB)
        _write(
            root / "src/kyoshin/UnitA.hpp",
            """#pragma once
extern "C" int getVal__4CFooFv();
""",
        )
        src_a = _write(
            root / "src/kyoshin/UnitA.cpp",
            """#include "kyoshin/UnitA.hpp"
int useA() {
    return getVal__4CFooFv();
}
""",
        )
        src_b = _write(
            root / "src/kyoshin/UnitB.cpp",
            """#include "kyoshin/UnitA.hpp"
int useB() { return 1; }
""",
        )
        _write(root / "config/us/symbols.txt", "")
        obj_a = root / "build/us/obj/UnitA.o"
        obj_b = root / "build/us/obj/UnitB.o"
        obj_a.parent.mkdir(parents=True, exist_ok=True)
        obj_a.write_bytes(b"\x7fELF_A")
        obj_b.write_bytes(b"\x7fELF_B")

        unit_a = SimpleNamespace(name="main/kyoshin/UnitA", source_path=src_a, base_path=obj_a)
        unit_b = SimpleNamespace(name="main/kyoshin/UnitB", source_path=src_b, base_path=obj_b)
        project = SimpleNamespace(
            root=root,
            load_objdiff_units=lambda: [unit_a, unit_b],
            resolve_unit=lambda nm: unit_a if nm == "main/kyoshin/UnitA" else unit_b,
        )
        # Write current report.json matching baseline
        rep_path = root / "build/us/report.json"
        _write(
            rep_path,
            json.dumps({
                "units": [
                    {"name": "main/kyoshin/UnitA", "functions": [{"name": "useA__Fv", "fuzzy_match_percent": 100.0}]},
                    {"name": "main/kyoshin/UnitB", "functions": [{"name": "useB__Fv", "fuzzy_match_percent": 100.0}]},
                ]
            }),
        )
        baseline = {"main/kyoshin/UnitA": {"useA__Fv"}, "main/kyoshin/UnitB": {"useB__Fv"}}
        return root, project, src_a, root / "src/kyoshin/UnitA.hpp", obj_a, obj_b, baseline

    def test_apply_success_edits_unit_and_verifies_includer_build_link_parity(self):
        with tempfile.TemporaryDirectory() as td:
            root, project, src_a, hdr_a, obj_a, obj_b, baseline = self._make_repo(td)
            hexdiff_calls: list[tuple[str, bool]] = []

            def fake_hexdiff(unit, *, root, build=True):
                hexdiff_calls.append((unit, build))
                sym = "useA__Fv" if unit == "main/kyoshin/UnitA" else "useB__Fv"
                return 0, {"functions": [{"symbol": sym, "mark": "✓", "objdiff_percent": 100.0}]}, ""

            with mock.patch.object(UP.objread, "require_elf", side_effect=lambda p: p), \
                 mock.patch.object(UP.objread, "text_bytes", side_effect=lambda p: b"TEXT_A" if p == obj_a else b"TEXT_B"):
                res = UP.apply_units(
                    ["main/kyoshin/UnitA"],
                    project=project,
                    region="us",
                    run_hexdiff=fake_hexdiff,
                    run_full_build=lambda r, reg: (0, "ok"),
                    run_link_gate=lambda r, reg: (0, "ok"),
                    baseline_report=baseline,
                )

            self.assertEqual(res["status"], "applied")
            self.assertEqual(res["verified_units"], ["main/kyoshin/UnitA", "main/kyoshin/UnitB"])
            self.assertTrue(res["full_build_ok"])
            self.assertTrue(res["link_gate_ok"])
            self.assertTrue(res["whole_tree_parity_ok"])

            # Verify UnitA.cpp rewritten & #include added; UnitA.hpp unused decl removed
            new_a = src_a.read_text()
            self.assertIn('#include "FooApi.hpp"', new_a)
            self.assertIn("CFoo::getVal()", new_a)
            self.assertNotIn("getVal__4CFooFv", new_a)
            self.assertNotIn("getVal__4CFooFv", hdr_a.read_text())

    def test_rollback_on_includer_text_change_and_on_link_gate_and_parity(self):
        for fail_mode in ("text_includer", "full_build", "link_gate", "whole_tree_parity"):
            with self.subTest(fail_mode=fail_mode), tempfile.TemporaryDirectory() as td:
                root, project, src_a, hdr_a, obj_a, obj_b, baseline = self._make_repo(td)
                orig_a = src_a.read_bytes()
                orig_h = hdr_a.read_bytes()
                b_reads = {"count": 0}

                def fake_text_bytes(p):
                    if p == obj_b:
                        b_reads["count"] += 1
                        if fail_mode == "text_includer" and b_reads["count"] >= 2:
                            return b"TEXT_B_CHANGED"
                        return b"TEXT_B"
                    return b"TEXT_A"

                def fake_hexdiff(unit, *, root, build=True):
                    sym = "useA__Fv" if unit == "main/kyoshin/UnitA" else "useB__Fv"
                    return 0, {"functions": [{"symbol": sym, "mark": "✓", "objdiff_percent": 100.0}]}, ""

                if fail_mode == "whole_tree_parity":
                    _write(
                        root / "build/us/report.json",
                        json.dumps({
                            "units": [
                                {"name": "main/kyoshin/UnitA", "functions": [{"name": "useA__Fv", "fuzzy_match_percent": 100.0}]},
                                {"name": "main/kyoshin/UnitB", "functions": [{"name": "useB__Fv", "fuzzy_match_percent": 99.0}]},
                            ]
                        }),
                    )

                with mock.patch.object(UP.objread, "require_elf", side_effect=lambda p: p), \
                     mock.patch.object(UP.objread, "text_bytes", side_effect=fake_text_bytes):
                    res = UP.apply_units(
                        ["main/kyoshin/UnitA"],
                        project=project,
                        region="us",
                        run_hexdiff=fake_hexdiff,
                        run_full_build=lambda r, reg: (1, "FAILED: UnitX") if fail_mode == "full_build" else (0, "ok"),
                        run_link_gate=lambda r, reg: (1, "new missing sym") if fail_mode == "link_gate" else (0, "ok"),
                        baseline_report=baseline,
                    )

                self.assertEqual(res["status"], "reverted")
                self.assertEqual(src_a.read_bytes(), orig_a)
                self.assertEqual(hdr_a.read_bytes(), orig_h)


if __name__ == "__main__":
    unittest.main()

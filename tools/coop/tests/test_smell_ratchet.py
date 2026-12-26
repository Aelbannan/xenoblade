"""Tests for the per-TU smell ratchet (smell_report --ratchet/--check) and the
derived clean tier (clean_tier.py)."""

from __future__ import annotations

import io
import json
import pathlib
import sys
import tempfile
import unittest
from unittest import mock

ROOT = pathlib.Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))

from tools.coop import clean_tier, smell_report, style_scan  # noqa: E402
from tools.coop.smell_scan import Stats  # noqa: E402


def _stats(**kw) -> Stats:
    s = Stats()
    for k, v in kw.items():
        setattr(s, k, v)
    return s


class TestRatchetCompare(unittest.TestCase):
    def test_increase_is_regression(self):
        reg, new, loose = smell_report.ratchet_compare({"a.cpp": {"goto_count": 1}}, {"a.cpp": {"goto_count": 2}})
        self.assertEqual(len(reg), 1)
        self.assertIn("goto 1 → 2", reg[0])
        self.assertEqual((new, loose), ([], 0))

    def test_new_metric_on_known_tu_is_regression(self):
        reg, _, _ = smell_report.ratchet_compare({"a.cpp": {}}, {"a.cpp": {"void_ptr": 1}})
        self.assertEqual(len(reg), 1)

    def test_decrease_is_loosened_not_regression(self):
        reg, new, loose = smell_report.ratchet_compare({"a.cpp": {"void_ptr": 3}}, {"a.cpp": {"void_ptr": 1}})
        self.assertEqual((reg, new, loose), ([], [], 1))

    def test_new_tus(self):
        _, new, _ = smell_report.ratchet_compare({}, {"dirty.cpp": {"goto_count": 1}, "clean.cpp": {}})
        self.assertEqual(new, ["dirty.cpp"])


class TestRatchetCommand(unittest.TestCase):
    def setUp(self):
        self.td = tempfile.TemporaryDirectory()
        self.path = pathlib.Path(self.td.name) / "smell_baseline.json"
        self.patch = mock.patch.object(smell_report, "RATCHET", self.path)
        self.patch.start()
        self.patch_root = mock.patch.object(smell_report, "ROOT", pathlib.Path(self.td.name))
        self.patch_root.start()

    def tearDown(self):
        self.patch_root.stop()
        self.patch.stop()
        self.td.cleanup()

    def test_lowers_never_raises(self):
        smell_report.cmd_ratchet({"a.cpp": _stats(void_ptr=3, goto_count=1)}, init=True)
        # cleanup lowers the ceiling and adds a new TU
        rc = smell_report.cmd_ratchet({"a.cpp": _stats(void_ptr=1, goto_count=1), "b.cpp": _stats(goto_count=2)})
        self.assertEqual(rc, 0)
        tus = smell_report.load_ratchet(self.path)
        self.assertEqual(tus["a.cpp"], {"goto_count": 1, "void_ptr": 1})
        self.assertEqual(tus["b.cpp"], {"goto_count": 2})
        # a regression is refused and leaves the file untouched
        before = self.path.read_text()
        with mock.patch("sys.stderr"):
            rc = smell_report.cmd_ratchet({"a.cpp": _stats(void_ptr=2, goto_count=1), "b.cpp": _stats(goto_count=2)})
        self.assertEqual(rc, 1)
        self.assertEqual(self.path.read_text(), before)

    def test_check_flags_regression_and_unregistered(self):
        smell_report.cmd_ratchet({"a.cpp": _stats(void_ptr=1)}, init=True)
        self.assertEqual(smell_report._check_ratchet({"a.cpp": _stats(void_ptr=1)}), [])
        probs = smell_report._check_ratchet({"a.cpp": _stats(void_ptr=2), "n.cpp": _stats(goto_count=1)})
        self.assertEqual(len(probs), 2)

    def test_missing_baseline_fails(self):
        self.assertEqual(len(smell_report._check_ratchet({})), 1)


class TestCleanTier(unittest.TestCase):
    SRC = (
        "void A::Clean(int x) {\n"
        "    mX = x;\n"
        "}\n"
        "\n"
        "extern \"C\" void dirty_fn(void* self) {\n"
        "    goto out;\n"
        "out:;\n"
        "}\n"
        "\n"
        "void A::Unmatched() {\n"
        "}\n"
    )

    def test_metrics_mirror_report(self):
        self.assertEqual(clean_tier.CLEAN_METRICS, tuple(k for k, _ in smell_report.METRICS))

    def test_classify(self):
        targets = [
            {"id": "c", "source": "src/x.cpp", "function": "A::Clean(int)", "symbol": "Clean__1AFi",
             "status": "FULL_MATCH", "size": "0x10"},
            {"id": "d", "source": "src/x.cpp", "function": "dirty_fn", "symbol": "dirty_fn",
             "status": "EQUIVALENT_MATCH", "size": 32},
            {"id": "u", "source": "src/x.cpp", "function": "A::Unmatched()", "symbol": "Unmatched__1AFv",
             "status": "HIGH_MATCH", "size": 8},
            {"id": "m", "source": "src/x.cpp", "function": "A::Missing()", "symbol": "Missing__1AFv",
             "status": "FULL_MATCH", "size": 4},
            {"id": "o", "source": "other/y.cpp", "function": "f", "symbol": "f",
             "status": "FULL_MATCH", "size": 4},
        ]
        with tempfile.TemporaryDirectory() as td:
            root = pathlib.Path(td)
            (root / "src").mkdir()
            (root / "src" / "x.cpp").write_text(self.SRC)
            res = {r.id: r for r in clean_tier.classify(targets, ("src",), root)}
        self.assertNotIn("o", res)  # outside roots
        self.assertTrue(res["c"].clean)
        self.assertFalse(res["d"].clean)
        self.assertIn("goto_count", res["d"].smells)
        self.assertIn("extern_c_nonlbl_def", res["d"].smells)
        self.assertFalse(res["u"].clean)  # not accepted
        self.assertFalse(res["m"].located)
        s = clean_tier.summarize(list(res.values()))
        self.assertEqual((s.accepted, s.clean, s.dirty, s.unlocated), (3, 1, 1, 1))
        self.assertEqual((s.clean_bytes, s.dirty_bytes, s.unlocated_bytes), (16, 32, 4))
        self.assertEqual((s.tus, s.clean_tus), (1, 0))

    def _judge(self, source: str, symbols: list[str], **extra) -> dict[str, clean_tier.FuncResult]:
        targets = [{"id": s, "source": "src/x.cpp", "function": "old_label", "symbol": s,
                    "status": "FULL_MATCH", "size": 4, **extra} for s in symbols]
        with tempfile.TemporaryDirectory() as td:
            root = pathlib.Path(td)
            (root / "src").mkdir()
            (root / "src" / "x.cpp").write_text(source)
            return {r.id: r for r in clean_tier.classify(targets, ("src",), root)}

    def test_label_is_not_used(self):
        res = self._judge("void A::Move() {}\nvoid B::Move() {\n    goto x;\nx:;\n}\n",
                          ["Move__1AFv", "Move__1BFv"])
        self.assertTrue(res["Move__1AFv"].clean)
        self.assertEqual(res["Move__1BFv"].smells, {"goto_count": 1})
        self.assertEqual(res["Move__1AFv"].function, "A::Move")

    def test_every_overload_must_be_clean(self):
        res = self._judge("void A::f(int) {}\nvoid A::f() {\n    goto x;\nx:;\n}\n", ["f__1AFi"])
        self.assertTrue(res["f__1AFi"].located)
        self.assertFalse(res["f__1AFi"].clean)

    def test_lines_up_to_the_next_definition_still_count(self):
        res = self._judge("void f() {}\nextern \"C\" void g(void);\nvoid h() {}\n", ["f__Fv", "h__Fv"])
        self.assertIn("extern_c_nonlbl_decl", res["f__Fv"].smells)
        self.assertTrue(res["h__Fv"].clean)

    def test_functions_of_the_compiler_are_never_clean(self):
        res = self._judge("void A::f() {}\n", ["f__1AFv", "@8@f__1AFv", "__sinit_\\x_cpp"])
        thunk = res["@8@f__1AFv"]
        self.assertTrue(thunk.no_body)
        self.assertFalse(thunk.clean or thunk.located)
        s = clean_tier.summarize(list(res.values()))
        self.assertEqual((s.clean, s.no_body, s.unlocated), (1, 2, 0))
        self.assertEqual((s.clean_tus, s.clean_tus_own, s.tus), (0, 1, 1))

    def test_other_libraries_are_counted_apart(self):
        targets = [{"source": "libs/RVL_SDK/a.c", "symbol": "a", "status": "FULL_MATCH", "size": "0x8"},
                   {"source": "libs/RVL_SDK/a.c", "symbol": "b", "status": "HIGH_MATCH", "size": "0x8"},
                   {"source": "src/x.cpp", "symbol": "c", "status": "FULL_MATCH", "size": "0x8"}]
        self.assertEqual(clean_tier.libraries(targets, ("src",)), {"libs/RVL_SDK": (1, 8)})

    def test_areas(self):
        F = clean_tier.FuncResult
        s = clean_tier.summarize([
            F("a", "src/kyoshin/a.cpp", "a", 4, True, "source"),
            F("b", "libs/nw4r/src/b.cpp", "b", 8, True, "source", {"goto_count": 1})])
        self.assertEqual((s.areas["project"].clean, s.areas["project"].dirty), (1, 0))
        self.assertEqual((s.areas["nw4r"].clean, s.areas["nw4r"].dirty), (0, 1))


class TestBlockCommentMask(unittest.TestCase):
    def test_block_comment_body_not_counted(self):
        from tools.coop.smell_scan import scan_text
        self.assertEqual(scan_text("/* then register the menu\n * goto x; */\nint a;\n").asm_code, 0)
        self.assertEqual(scan_text("/* goto x; */ int a;\n").goto_count, 0)
        self.assertEqual(scan_text("register int r;\n").asm_code, 1)

    def test_strings_and_line_numbers_preserved(self):
        from tools.coop.smell_scan import mask_block_comments
        src = 'a /* x\n y */ b "/* s */" c // d /* e\nextern "C" void f();\n'
        out = mask_block_comments(src)
        self.assertEqual(out.count("\n"), src.count("\n"))
        self.assertIn('"/* s */"', out)
        self.assertIn('extern "C" void f();', out)
        self.assertNotIn("x", out.split("\n")[0])


class TestReinterpretCastSmell(unittest.TestCase):
    def test_counts_occurrences_and_ignores_comments_and_strings(self):
        from tools.coop.smell_scan import scan_text
        src = (
            "// reinterpret_cast<int*>(p)\n"
            "/* reinterpret_cast<int*>(p) */\n"
            'const char* s = "reinterpret_cast<int*>(p)";\n'
            "int* a = reinterpret_cast<int*>(reinterpret_cast<char*>(p) + 4);\n"
        )
        self.assertEqual(scan_text(src).reinterpret_cast, 2)

    def test_path_scoping(self):
        from tools.coop.smell_scan import reinterpret_cast_applies
        self.assertTrue(reinterpret_cast_applies(None))
        self.assertTrue(reinterpret_cast_applies("src/kyoshin/cf/CfCam.cpp"))
        self.assertTrue(reinterpret_cast_applies("include/kyoshin/Foo.hpp"))
        self.assertTrue(reinterpret_cast_applies("libs/monolib/src/core/CView.cpp"))
        self.assertFalse(reinterpret_cast_applies("libs/nw4r/src/ut/ut_PackedFont.cpp"))
        self.assertFalse(reinterpret_cast_applies("libs/RVL_SDK/src/revolution/hbm/HBMBase.cpp"))
        self.assertFalse(reinterpret_cast_applies("src/kyoshin/foo.c"))

    def test_clean_tier_respects_path_scoping(self):
        body = "void f(void* p) { int* x = reinterpret_cast<int*>(p); }"
        self.assertEqual(clean_tier.body_smells(body, "src/kyoshin/foo.cpp").get("reinterpret_cast"), 1)
        self.assertNotIn("reinterpret_cast", clean_tier.body_smells(body, "libs/nw4r/src/ut/foo.cpp"))

    def test_new_smell_detectors(self):
        from tools.coop.smell_scan import scan_text
        src = (
            '#define IWORK_EVENT_INLINE_DTOR\n'
            '#include "foo.hpp"\n'
            'extern s32 gFoo;\n'
            'void f(void* p) {\n'
            '    f32 f8 = 0.0f;\n'
            '    CFoo* c = (CFoo*)p;\n'
            '    u32 bits = *(u32*)&f8;\n'
            '    u32 addr = (u32)&gFoo;\n'
            '    char* s = const_cast<char*>("x");\n'
            '    ((void (*)(void*))(((void**)c)[4]))(c);\n'
            '}\n'
        )
        st = scan_text(src)
        self.assertEqual(st.pre_include_define, 1)
        self.assertEqual(st.extern_cpp_decl, 1)
        self.assertEqual(st.reg_local, 1)
        self.assertEqual(st.c_style_ptr_cast, 1)
        self.assertEqual(st.ptr_pun_deref, 1)
        self.assertEqual(st.ptr_to_int_cast, 1)
        self.assertEqual(st.const_cast, 1)
        self.assertEqual(st.hand_vptr_call, 1)

    def test_kyoshin_smell_detectors(self):
        from tools.coop.smell_scan import scan_text
        src = (
            'extern "C" int strcmp(const char*, const char*);\n'
            '#undef FC0\n'
            'void f() {\n'
            '    memset(this, 0, 0x10);\n'
            '    step = step;\n'
            '    pane->~Pane();\n'
            '    char* s = (char*)"abc";\n'
            '    const char* jp = "\\x96\\xA2";\n'
            '    const u32* u = (const u32*)s;\n'
            '    delete (void*)s;\n'
            '}\n'
        )
        st = scan_text(src)
        self.assertEqual(st.hand_libc_extern, 1)
        self.assertEqual(st.cpp_undef, 1)
        self.assertEqual(st.memset_this, 1)
        self.assertEqual(st.self_assign, 1)
        self.assertEqual(st.manual_dtor_call, 1)
        self.assertEqual(st.char_literal_cast, 1)
        self.assertEqual(st.raw_hex_escape_str, 1)
        self.assertEqual(st.c_style_prim_ptr_cast, 1)
        self.assertEqual(st.delete_void_ptr, 1)


def _found(counter: str, src: str) -> list[int]:
    """Lines on which *counter* finds something in *src*."""
    return [line for line, _ in style_scan.DETECTORS[counter](style_scan.prepare(src))]


def _style(**files: dict) -> style_scan.Style:
    counts = {p.replace("__", "."): c for p, c in files.items()}
    counts.setdefault(style_scan.TREE, {})
    return style_scan.Style(counts, style_scan.Repeats({}, {}, []))


BLOCK = [f"step{i}(a, b);" for i in range(12)]


def _function(name: str, body: list[str]) -> str:
    return f"void {name}() {{\n" + "\n".join(body) + "\n}\n"


class TestRepeatedBlocks(unittest.TestCase):
    def scan(self, **files: str) -> style_scan.Style:
        return style_scan.scan_sources({p.replace("__", "."): t for p, t in files.items()})

    def test_block_repeated_in_one_file(self):
        s = self.scan(a__cpp=_function("f", BLOCK) + _function("g", ["int x;", *BLOCK]))
        self.assertEqual(s.counts["a.cpp"], {"dup_block": 24})
        self.assertEqual(s.counts[style_scan.TREE], {"dup_tree": 24})
        self.assertEqual(s.repeats.groups, [style_scan.Group(12, (("a.cpp", 2, 13), ("a.cpp", 17, 28)))])

    def test_eleven_lines_are_no_block(self):
        s = self.scan(a__cpp=_function("f", BLOCK[:11]) + "int z;\n" + _function("g", BLOCK[:11]))
        self.assertEqual(s.counts["a.cpp"], {})

    def test_blanks_comments_spaces_and_braces_are_ignored(self):
        loose = [x for line in BLOCK for x in ("", "// note", "{", "  " + line.replace(",", " , ") + " /* c */", "}")]
        s = self.scan(a__cpp=_function("f", BLOCK) + "int z;\n" + _function("g", loose))
        self.assertEqual(s.counts["a.cpp"]["dup_block"], 24)
        self.assertEqual(s.repeats.groups[0].lines, 12)

    def test_strings_make_lines_differ(self):
        a = [f'show("a{i}");' for i in range(12)]
        b = [f'show("b{i}");' for i in range(12)]
        s = self.scan(a__cpp=_function("f", a) + "int z;\n" + _function("g", b))
        self.assertEqual(s.counts["a.cpp"], {})

    def test_includes_tables_and_forward_declarations_are_no_repetition(self):
        for lines in ([f'#include "a{i}.hpp"' for i in range(14)],
                      [f"class C{i};" for i in range(14)],
                      ["const Row kRows[] = {", *[f"{{ {i}, kName{i} }}," for i in range(14)], "};"]):
            text = "\n".join(lines) + "\n"
            s = self.scan(a__cpp=text + "int y;\n" + text, b__cpp=text)
            self.assertEqual(s.counts["a.cpp"], {}, lines[0])

    def test_run_of_equal_lines_is_not_its_own_copy(self):
        s = self.scan(a__cpp=_function("f", ["next();"] * 20))
        self.assertEqual((s.counts["a.cpp"], s.repeats.groups), ({}, []))

    def test_longer_block_is_one_group(self):
        body = [f"line{i}();" for i in range(30)]
        s = self.scan(a__cpp=_function("f", body) + "int z;\n" + _function("g", body))
        self.assertEqual([(g.lines, len(g.places)) for g in s.repeats.groups], [(30, 2)])

    def test_copy_in_another_file_counts_for_the_tree_only(self):
        s = self.scan(a__cpp=_function("f", BLOCK), b__cpp=_function("g", BLOCK))
        self.assertEqual((s.counts["a.cpp"], s.counts["b.cpp"]), ({}, {}))
        self.assertEqual(s.counts[style_scan.TREE], {"dup_tree": 24})

    def test_an_edit_never_changes_the_count_of_another_file(self):
        twice = _function("f", BLOCK) + "int z;\n" + _function("g", BLOCK)
        near = _function("h", [line.replace("a", "tmp") for line in BLOCK])
        before = self.scan(a__cpp=near, b__cpp=twice).counts["b.cpp"]
        # a better name makes the block of a.cpp equal to that of b.cpp; a rename or removal of a.cpp
        for files in ({"a__cpp": _function("h", BLOCK)}, {"zz__cpp": near}, {}):
            self.assertEqual(self.scan(b__cpp=twice, **files).counts["b.cpp"], before)

    def test_split_of_a_file_leaves_the_tree_count(self):
        f, g = _function("f", BLOCK), "int z;\n" + _function("g", BLOCK)
        whole = self.scan(a__cpp=f + g).counts[style_scan.TREE]
        self.assertEqual(self.scan(a__cpp=f, b__cpp=g).counts[style_scan.TREE], whole)

    def test_work_list_leaves_out_blocks_already_listed(self):
        big = style_scan.Group(40, (("a", 1, 40), ("a", 101, 140)))
        inner = style_scan.Group(12, (("a", 5, 16), ("a", 105, 116)))
        other = style_scan.Group(12, (("b", 5, 16), ("b", 105, 116)))
        self.assertEqual(style_scan.work_list([big, inner, other], 10), [big, other])
        self.assertEqual(style_scan.work_list([big, inner, other], 1), [big])


class TestStyleDetectors(unittest.TestCase):
    def test_nothing_counts_in_comments_strings_or_macros(self):
        text = ("// case 1: f & 0x4; int tmp; int unk4; int isA();\n"
                "/* int tmp; int unk4; int isA(); */\n"
                'const char* s = "x & 0x4; int tmp; int unk4;";\n'
                "#define M(x) \\\n  int tmp = x & 0x4; int unk4;\n")
        for counter in style_scan.DETECTORS:
            self.assertEqual(_found(counter, text), [], counter)

    def test_bare_case(self):
        src = ("void f(int a) {\n"
               "    switch (a) {\n"
               "    case 1:\n"
               "    case 0x2: break;\n"
               "    case -3: {\n"
               "        switch (b) { case 7: break; case 8: break; case kNine: break; }\n"
               "        break;\n"
               "    }\n"
               "    case kFour: break;\n"
               "    }\n"
               "}\n")
        self.assertEqual(_found("bare_case", src), [3, 4, 5])

    def test_raw_mask(self):
        for code, n in (
            ("if (f & 0x4) {}", 1), ("f |= 0x80u;", 1), ("f &= ~0x10;", 1), ("f = f & ~(0x20);", 1),
            ("if (0x4 & f) {}", 1), ("f &= 0xFFFFFFFB;", 1), ("f &= 0xFE;", 1), ("n &= 0xFFFC;", 0), ("f |= 0x10 | 0x40;", 2), ("g(f & 0x1);", 1),
            ("if (a && 0x4) {}", 0), ("if (a || 0x4) {}", 0), ("g(&x, 0x4);", 0),
            ("x = f & 0xFF;", 0), ("x = f & 0x3;", 0), ("x = f & 0x70;", 0),
            ("x = (rgba >> 24) & 0x1;", 0), ("x = (r << 24) | 0x80;", 0), ("x = 0x80 | (r << 8);", 0),
            ("x = (n + 0x1) & ~0x1;", 0), ("x = f & (0x10 << i);", 0),
            ("static const u32 kBoth = 0x10 | 0x20;", 0),
        ):
            self.assertEqual(len(_found("raw_mask", f"void h() {{ {code} }}\n")), n, code)
        self.assertEqual(_found("raw_mask", "enum Flags { FLAG_BOTH = 0x10 | 0x20 };\n"), [])

    def test_temp_name(self):
        for code, n in (
            ("int v0 = 1;", 1), ("f32 t0, t1;", 2), ("Foo* tmp;", 1), ("ml::CVec3 p2(a);", 1),
            ("reslist<Foo*>::iterator t1 = x;", 1), ("for (;;) { u8 b1[4]; }", 1),
            ("v0 = 1;", 0), ("return t1;", 0), ("g(a * t1);", 0), ("x = kScale * t1;", 0), ("g(t1, tmp);", 0),
            ("for (int t1 = 0; t1 < 4; t1++) {}", 0), ("int n1; for (n1 = 0; n1 < 4; n1++) {}", 0),
            ("int i2 = 0;", 0), ("f32 x0, y0;", 0), ("f32 w1 = a;", 0), ("u16 w1 = a;", 1),
            ("f32 u0 = a; f32 v0 = b;", 0), ("f32 d2 = d * d;", 0), ("f32 d1 = a; f32 d2 = b;", 2),
            ("int count = 0;", 0), ("VMArg* arg = next();", 0), ("VMArg* param = next();", 1),
        ):
            self.assertEqual(len(_found("temp_name", f"void h() {{ {code} }}\n")), n, code)
        self.assertEqual(len(_found("temp_name", "void f(u16 p1, u32* arg, s16, int count);\n")), 2)
        self.assertEqual(len(_found("temp_name", "struct A { int t1; void f(int param); };\n")), 1)

    def test_offset_name(self):
        src = ("struct A {\n"
               "    u32 field_0x10;\n"
               "    u8 unk4, unk5;\n"
               "    f32 mField1C;\n"
               "    u8 _08[0x4];\n"
               "    u32 unkC : 4;\n"
               "    void (*field_20)(int);\n"
               "    int mCount;\n"
               "    u32 fieldCount;\n"
               "};\n"
               "extern u32 lbl_eu_8066B550;\n"
               "int f(A* a) { return a->field_0x10 + a->unk4; }\n")
        self.assertEqual(_found("offset_name", src), [2, 3, 3, 4, 5, 6, 7, 11])

    def test_bool_as_int(self):
        src = ("struct A {\n"
               "    bool isOpen();\n"
               "    int isReady() const { return isOpen(); }\n"
               "    virtual u32 HasItem(int id);\n"
               "    void canUse();\n"
               "    int island();\n"
               "};\n"
               "BOOL A::shouldStop() { return hasNone(); }\n")
        self.assertEqual(_found("bool_as_int", src), [3, 4, 8])

    def test_scope_after_a_macro_with_a_brace(self):
        src = "#define OPEN struct X {\nstruct A { int tmp; };\nvoid f() { int tmp; }\n"
        self.assertEqual(_found("temp_name", src), [3])


class TestStyleSeeding(unittest.TestCase):
    """A counter new to the baseline file or to the base branch must not fail, then must hold."""

    def setUp(self):
        self.td = tempfile.TemporaryDirectory()
        root = pathlib.Path(self.td.name)
        (root / "docs").mkdir()
        self.ratchet = root / "smell_baseline.json"
        for name, value in (("ROOT", root), ("RATCHET", self.ratchet), ("REPORT", root / "docs" / "CODE_SMELLS.md")):
            p = mock.patch.object(smell_report, name, value)
            p.start()
            self.addCleanup(p.stop)
        self.addCleanup(self.td.cleanup)
        self.rows = {"a.cpp": _stats(void_ptr=1)}

    def seed_old(self):
        """The baseline file as it was before the readability counters."""
        self.ratchet.write_text(json.dumps(
            {"metrics": [k for k, _ in smell_report.METRICS], "tus": {"a.cpp": {"void_ptr": 1}}}))

    def test_unknown_counter_passes_is_seeded_then_enforced(self):
        self.seed_old()
        today = _style(a__cpp={"raw_mask": 5}, only__hpp={"offset_name": 2})
        self.assertEqual(smell_report._check_ratchet(self.rows, today), [])
        self.assertEqual(smell_report.cmd_ratchet(self.rows, style=today), 0)
        self.assertEqual(smell_report.load_ratchet()["a.cpp"], {"raw_mask": 5, "void_ptr": 1})
        self.assertEqual(smell_report._check_ratchet(self.rows, today), [])
        worse = _style(a__cpp={"raw_mask": 6}, only__hpp={"offset_name": 2})
        self.assertIn("raw-mask 5 → 6", smell_report._check_ratchet(self.rows, worse)[0])
        with mock.patch("sys.stderr"):
            self.assertEqual(smell_report.cmd_ratchet(self.rows, style=worse), 1)

    def test_seeding_does_not_excuse_an_old_counter(self):
        self.seed_old()
        before = self.ratchet.read_text()
        with mock.patch("sys.stderr"):
            rc = smell_report.cmd_ratchet({"a.cpp": _stats(void_ptr=2)}, style=_style(a__cpp={"raw_mask": 5}))
        self.assertEqual((rc, self.ratchet.read_text()), (1, before))

    def test_counter_that_fell_to_zero_stays_enforced(self):
        smell_report.cmd_ratchet(self.rows, init=True, style=_style(a__cpp={}))
        self.assertEqual(len(smell_report._check_ratchet(self.rows, _style(a__cpp={"temp_name": 1}))), 1)

    def test_tree_total_and_ungated_counter(self):
        smell_report.cmd_ratchet(self.rows, init=True, style=_style(**{style_scan.TREE: {"dup_tree": 24}}))
        more = _style(a__cpp={"bool_as_int": 9}, **{style_scan.TREE: {"dup_tree": 24}})
        self.assertEqual(smell_report._check_ratchet(self.rows, more), [])
        more = _style(**{style_scan.TREE: {"dup_tree": 36}})
        self.assertIn("dup-tree 24 → 36", smell_report._check_ratchet(self.rows, more)[0])

    def check_against_base(self, base_style, style) -> tuple[int, str]:
        """cmd_check with a base report made from *base_style* (None: a report without the keys)."""
        base = "\n".join([smell_report.BEGIN_BASELINE, smell_report.baseline_json(self.rows, base_style),
                          smell_report.END_BASELINE])
        smell_report.cmd_ratchet(self.rows, init=True, style=style)
        args = mock.Mock(no_strict=False, base=None)
        err = io.StringIO()
        with mock.patch.object(smell_report, "scan_style", return_value=style), \
                mock.patch.object(smell_report, "render_report", return_value="same"), \
                mock.patch.object(smell_report, "base_report_ref", return_value=base), \
                mock.patch("sys.stderr", err):
            smell_report.REPORT.write_text("same")
            return smell_report.cmd_check(args, self.rows), err.getvalue()

    def test_base_branch_without_the_counters_passes(self):
        self.assertEqual(self.check_against_base(None, _style(a__cpp={"raw_mask": 5}))[0], 0)

    def test_base_branch_with_the_counters_is_enforced(self):
        base = _style(a__cpp={"raw_mask": 5})
        self.assertEqual(self.check_against_base(base, base)[0], 0)
        rc, err = self.check_against_base(base, _style(a__cpp={"raw_mask": 5, "bare_case": 3}))
        self.assertEqual(rc, 1)
        self.assertIn("bare-case 0 → 3", err)
        # new files are exempt, as for the other counters
        self.assertEqual(self.check_against_base(base, _style(a__cpp={"raw_mask": 5}, n__cpp={"raw_mask": 1}))[0], 0)

    def test_moved_block_does_not_make_the_report_stale(self):
        row = "| 12 | 2 | `a.cpp` 1-12, `a.cpp` 20-31 |"
        moved = "| 12 | 2 | `a.cpp` 3-14, `a.cpp` 22-33 |"
        strip = smell_report._without_place_lines
        self.assertEqual(strip(row), strip(moved))
        self.assertNotEqual(strip(row), strip(moved.replace("| 12 |", "| 13 |")))

    def test_rvl_baseline_has_no_style_keys(self):
        self.assertNotIn(style_scan.TREE, json.loads(smell_report.baseline_json(self.rows)))


if __name__ == "__main__":
    unittest.main()

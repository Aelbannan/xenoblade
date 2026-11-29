"""Curated ban counters (xb-rule-curator): positive cases from held examples,
negative cases from the nearest legitimate spelling."""
from __future__ import annotations

import unittest

from tools.coop.land import bans


def n(key: str, text: str) -> int:
    return bans.count(text)[key]


class PremangledCDecl(unittest.TestCase):
    K = "premangled_c_decl"

    def test_held_one_line_ctor(self):  # W9-31
        self.assertEqual(n(self.K, 'extern "C" void __ct__13CPcKizunagramFv(UnkKizunaMenuPcSub* self);\n'), 1)

    def test_held_qualified_ctor(self):  # W9-24
        self.assertEqual(n(self.K, 'extern "C" void __ct__Q22cf9CfGimmickFv(void* self);\n'), 1)

    def test_held_dtor_with_comment(self):  # W9-19
        self.assertEqual(n(self.K, 'extern "C" void __dt__16CUIBattleManagerFv(CUIBattleManager*); // flat retail dtor\n'), 1)

    def test_held_member_fn(self):  # W10-35, W9-32
        self.assertEqual(n(self.K, 'extern "C" void cbRenderBefore__15CMakeCrystalWinFP4CScn(void*);\n'), 1)
        self.assertEqual(n(self.K, 'extern "C" void* getActiveCameraObject__Q22cf13CfGameManagerFv();\n'), 1)

    def test_declspec_definition(self):  # W10-32 orig shape
        self.assertEqual(n(self.K, 'extern "C" __declspec(noinline) void cbRenderBefore__12CTaskGameEffFv(void* s) {\n}\n'), 1)

    def test_block_form_counts_top_level_only(self):
        src = ('extern "C" {\nvoid __dt__5CFadeFv(void*);\nvoid OSReport(const char*, ...);\n'
               'void f(void) { __ct__5CFadeFv(0); }\n}\n')
        self.assertEqual(n(self.K, src), 1)

    def test_neg_cxx_decl_of_same_name(self):  # W10-16 orig: no extern "C"
        self.assertEqual(n(self.K, 'CGXCacheViewportRect* getViewRectGX__8CGXCacheFv(CGXCache* cache);\n'), 0)

    def test_neg_plain_c_linkage(self):  # ordinary C-linkage SDK / game imports
        self.assertEqual(n(self.K, 'extern "C" void OSReport(const char* fmt, ...);\n'
                                   'extern "C" void __ct__cf_CfGimmick(void* self);\n'
                                   'extern "C" { void DCFlushRange(void*, u32); }\n'), 0)

    def test_neg_commented_out(self):
        self.assertEqual(n(self.K, '// extern "C" void __ct__13CPcKizunagramFv(void*);\n'), 0)


class CallcastView(unittest.TestCase):
    K = "callcast_view"

    def test_held_drop_args(self):  # W9-04
        self.assertEqual(n(self.K, '((void (*)(cf::CBattleManager*))refreshBattleActors)(this);\n'), 1)

    def test_held_double_cast(self):  # W10-32
        self.assertEqual(n(self.K, '((void (*)(void*))(void (*)())EffSys_StepSchedules)(lbl_eu_8065FC18);\n'), 1)

    def test_held_dtor_thunk(self):  # W10-02
        self.assertEqual(n(self.K, '((void(*)(void*))__dt__15CMenuArtsSelectFv)((char*)self - 0x58);\n'), 1)

    def test_reinterpret_cast_form(self):
        self.assertEqual(n(self.K, 'reinterpret_cast<void (*)(void*)>(refreshBattleActors)(this);\n'), 1)

    def test_neg_direct_call(self):  # W9-06 as landed / W10-32 member call
        self.assertEqual(n(self.K, '__dt__15CMenuArtsSelectFv((char*)self - 0x58);\n'
                                   'reinterpret_cast<CTaskGameEff*>((char*)self - 0x54)->cbRenderBefore();\n'), 0)

    def test_neg_table_and_member_pointers(self):  # dispatch tables / callback members
        self.assertEqual(n(self.K, '((void (*)(void*))tbl[i])(self);\n'
                                   '((void (*)(int))self->mCallback)(1);\n'
                                   '((Callback)fn)(self);\n'), 0)

    def test_neg_fnptr_decl_and_store(self):
        self.assertEqual(n(self.K, 'void (*fp)(void*) = (void (*)(void*))fn;\nfp(self);\n'), 0)


if __name__ == "__main__":
    unittest.main()

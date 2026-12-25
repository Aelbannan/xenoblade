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


class OpenCodedInline(unittest.TestCase):
    K = "open_coded_inline"

    def test_held_reslist_push_back_rethrow(self):  # WREG8-04
        src = ("const LAYER_QUE** ptr = &temp->mItem;\nif (ptr != NULL) {\n    try {\n"
               "        *ptr = cmd;\n    } catch (...) {\n        throw;\n    }\n}\n")
        self.assertEqual(n(self.K, src), 1)

    def test_held_null_guarded_cast_adjust(self):  # WREG6-11
        src = ("s32* slots1 = gmSubManager60;\nSoundSlot* p1;\n"
               "if (slots1 != nullptr) p1 = ((SoundSlot*)slots1) + 1;\nelse p1 = nullptr;\n"
               "s0b = p0;\nif (slots0 != nullptr) p0 = (SoundSlot*)slots0;\nelse p0 = nullptr;\n")
        self.assertEqual(n(self.K, src), 2)

    def test_held_sign_xor(self):  # WREG8-01
        src = "if((startDist >= 0.0f) ^ (endDist >= 0.0f)){\n}\n"
        self.assertEqual(n(self.K, src), 1)

    def test_neg_helper_calls(self):  # WREG8-01 / WREG8-04 / WREG6-11 orig spellings
        src = ("self->mQueList.push_back(cmd);\ns1 = sptr(1);\n"
               "if(frustum->mPlane0.isDifferentSide(rayStartPos, rayEndPos)){\n}\n")
        self.assertEqual(n(self.K, src), 0)

    def test_neg_uncast_null_guard_sdk(self):  # OSAlarm.c
        src = "if (head != NULL) temp = head->next;\nelse temp = NULL;\n"
        self.assertEqual(n(self.K, src), 0)

    def test_neg_catch_with_handler_and_bitwise_xor(self):
        src = ("try { f(); } catch (...) { cleanup(); throw; }\n"
               "u32 m = (a & 1) ^ (b & 1);\nbool d = x ^ y;\n")
        self.assertEqual(n(self.K, src), 0)

    def test_comment_masked(self):
        self.assertEqual(n(self.K, "// catch (...) { throw; }\n"), 0)


class LibTemplateRespecialize(unittest.TestCase):
    K = "lib_template_respecialize"

    def test_held_novtable_class_specialization(self):  # WREG10-09 CTimeLightGrp.hpp
        src = ("template<>\nclass __declspec(novtable) _reslist_base<CVirtualLightObjPtr> {\npublic:\n"
               "    virtual ~_reslist_base() {}\n};\n"
               "template<>\nclass __declspec(novtable) reslist<CVirtualLightObjPtr> : "
               "public _reslist_base<CVirtualLightObjPtr> {\npublic:\n    ~reslist();\n};\n")
        self.assertEqual(n(self.K, src), 2)

    def test_held_member_specialization(self):  # WRTTI3-19 CfMapMineManager.cpp
        src = ("template <>\n_reslist_base<MinePoint>::~_reslist_base() {\n    clearList();\n}\n\n"
               "template <>\nreslist<MinePoint>::~reslist() {\n}\n")
        self.assertEqual(n(self.K, src), 2)

    def test_held_member_of_class_specialization(self):  # WRTTI3-00 CfObjectManager.cpp
        src = ("inline _reslist_base<cf::TboxInfo>::~_reslist_base() {\n}\n"
               "reslist<cf::TboxInfo>::~reslist() {\n}\n")
        self.assertEqual(n(self.K, src), 2)

    def test_neg_library_generic_definitions(self):  # monolib/util/reslist.hpp spelling
        src = ("template <typename T>\nclass reslist : public _reslist_base<T> {\n};\n"
               "template <typename T>\n_reslist_base<T>::~_reslist_base() {\n    clearList();\n}\n"
               "template <typename T>\ntypename reslist<T>::iterator reslist<T>::begin() {\n}\n")
        self.assertEqual(n(self.K, src), 0)

    def test_neg_uses_and_instantiation(self):  # WRTTI3-19 final: real header used
        src = ("typedef _reslist_node<MinePoint> MineNode;\n"
               "struct CfMapMineManager {\n    reslist<MinePoint> mPoints;\n};\n"
               "template class reslist<MinePoint>;\n"
               "void f(reslist<int>* l) {\n    reslist<int>::iterator it = l->begin();\n}\n")
        self.assertEqual(n(self.K, src), 0)

    def test_neg_other_template_specialization(self):
        src = ("template <>\nCFoo* PtrSingleton<CFoo>::sInstance = nullptr;\n"
               "template <>\nclass CAnmFmtTrait<u8> {\n};\n")
        self.assertEqual(n(self.K, src), 0)

    def test_comment_masked(self):
        self.assertEqual(n(self.K, "// template<> class _reslist_base<T> {};\n"), 0)


class HandVptrStore(unittest.TestCase):
    K = "hand_vptr_store"

    def test_held_vt_extern_store(self):  # WRTTI3-03, WRTTI3-12
        self.assertEqual(n(self.K, "extern void* __vt__Q22cf13CfGimmickWarp[];\n"
                                   "void f(void* self) { *(void**)self = __vt__Q22cf13CfGimmickWarp; }\n"), 3)

    def test_held_invented_vtable_name(self):  # WRTTI3-13
        self.assertEqual(n(self.K, "void f(void* item) { *(void**)item = (void*)CScnItemIdVtable; }\n"), 3)

    def test_held_indexed_subobject_vptrs(self):  # WRTTI3-14
        src = ("void f(T* pMem) {\n"
               "    reinterpret_cast<u32*>(pMem)[4] = reinterpret_cast<u32>(__vt__Q22cf11CTaskREvent);\n"
               "    reinterpret_cast<u32*>(pMem)[0x15] = (u32)__vt__Q22cf11CTaskREvent + 0x24;\n"
               "    ((u32*)pMem)[0x16] = (u32)__vt__Q22cf11CTaskREvent + 0x3c;\n}\n")
        self.assertEqual(n(self.K, src), 9)

    def test_held_member_store_respelled_as_cast(self):  # WRTTI4-11
        before = "void f(CKizunaLine* self) { self->mVtable = lbl_eu_805375F0; }\n"
        after = "void f(CKizunaLine* self) { *(void**)self = lbl_eu_805375F0; }\n"
        self.assertEqual(n(self.K, before), 0)
        self.assertEqual(n(self.K, after), 1)

    def test_label_to_compiler_vtable_rename_rises(self):  # WRTTI3-03 orig -> final
        orig = ("void a(void* s) { *(void**)s = (void*)lbl_eu_805359B0; }\n"
                "void b(void* s) { *(void**)s = (void*)lbl_eu_805359B0; }\n")
        final = "void a(void* s) { *(void**)s = __vt__Q22cf13CfGimmickWarp; }\n"
        self.assertGreater(n(self.K, final), n(self.K, orig))

    def test_neg_comparison_and_reads(self):  # vtable identity checks / loads
        src = ("bool f(void* p) { return *(void**)p == __vt__8CScnItem; }\n"
               "void* g(T* self) { void* vt = *(void**)self; return vt; }\n"
               "void h(T* self) { self->mVtbl54 = 0; u32 x = ((u32*)self)[0]; }\n")
        self.assertEqual(n(self.K, src), 0)

    def test_neg_data_label_into_field(self):  # landed shapes: label pointer into a named field
        src = ("void f(T* self) { self->mTable = lbl_eu_80530710; const char* const* pSuf = lbl_eu_80530710;\n"
               "    *(f32*)&self->x = lbl_eu_80667628; }\n")
        self.assertEqual(n(self.K, src), 0)

    def test_neg_float_pool_store(self):  # sdata2 float label through a cast pointer
        self.assertEqual(n(self.K, "void f(void* p) { *(f32*)p = lbl_eu_80667628; ((float*)p)[2] = lbl_eu_80668828; }\n"), 0)

    def test_comment_masked(self):
        self.assertEqual(n(self.K, "// *(void**)item = __vt__12CScnItemAnim;\n"), 0)


class ScalarThisCast(unittest.TestCase):
    K = "scalar_this_cast"

    def test_held_integer_literals(self):  # WCLEAN1-07, WCLEAN1-15
        src = (
            "void f() {\n"
            "    ((mpfsys::UnkClass_80471EC8*)0)->setFogIndex();\n"
            "    ((cf::CfGameManager*)1)->loadPartyResources();\n"
            "    ((cf::CfGameManager*)4)->processMapChange();\n"
            "    reinterpret_cast<cf::CfGameManager*>(0)->stubEmptyC();\n"
            "    ((cf::CfGameManager*)nullptr)->resetGameFlags();\n"
            "}\n"
        )
        self.assertEqual(n(self.K, src), 5)

    def test_held_scalar_field_u8_and_handle(self):  # WCLEAN1-07, WCLEAN1-27
        src = (
            "struct MPFDrawBillData { u8 texMap; };\n"
            "struct SoundSlot { s32 handle; s32 backupHandle; };\n"
            "void f(MPFDrawBillData* billboard, SoundSlot* slot) {\n"
            "    ((mpfsys::UnkClass_80471EC8*)billboard->texMap)->setFogIndex();\n"
            "    ((CLibCri*)slot->handle)->stopStream();\n"
            "    ((CLibCri*)slot->backupHandle)->getStreamVolume();\n"
            "}\n"
        )
        self.assertEqual(n(self.K, src), 3)

    def test_held_scalar_local_and_param(self):  # WCLEAN1-15, stripped WCLEAN1-16
        src = (
            "void f(u32 id) {\n"
            "    u32 f64 = id;\n"
            "    ((cf::CfGameManager*)f64)->getEffectFlagState();\n"
            "    ((cf::CfGameManager*)id)->getEventValue40();\n"
            "    ((cf::CfGameManager*)(u32)id)->resetGameFlags();\n"
            "}\n"
        )
        self.assertEqual(n(self.K, src), 3)

    def test_neg_pointer_casts(self):  # WCLEAN1-04, WCLEAN1-07, WCLEAN1-09, WCLEAN1-21
        src = (
            "extern void* sMpfsysDrawState;\n"
            "void f(void* mem, nw4r::lyt::Pane* parent) {\n"
            "    ((nw4r::lyt::Pane*)parent)->PrependChild(0);\n"
            "    ((CProcess*)mem)->Regist(0, false);\n"
            "    ((mpfsys::UnkClass_80471EC8*)sMpfsysDrawState)->getLayerRecord(1);\n"
            "}\n"
        )
        self.assertEqual(n(self.K, src), 0)

    def test_neg_pointer_arithmetic_casts(self):  # WCLEAN3-06, WCLEAN4-10
        src = (
            "void f(void* self) {\n"
            "    ((CTaskGameEff*)((char*)self - 0x54))->cbRenderBefore();\n"
            "    reinterpret_cast<cf::CBattleState*>((u8*)this + 8)->clear();\n"
            "}\n"
        )
        self.assertEqual(n(self.K, src), 0)

    def test_neg_same_name_pointer_in_other_function(self):
        src = (
            "void a(u32 id) { (void)id; }\n"
            "void b(void* id) { ((CProcess*)id)->Regist(0, false); }\n"
        )
        self.assertEqual(n(self.K, src), 0)

    def test_comment_and_string_masked(self):
        src = (
            "// ((cf::CfGameManager*)1)->resetGameFlags();\n"
            'const char* s = "((cf::CfGameManager*)0)->stubEmptyC();";\n'
        )
        self.assertEqual(n(self.K, src), 0)


class TestNewAuditBans(unittest.TestCase):
    def test_pre_include_define(self):
        cpp = '#define IWORK_EVENT_INLINE_DTOR\n#include "IWorkEvent.hpp"\n'
        self.assertEqual(bans.count(cpp, "src/foo.cpp")["pre_include_define"], 1)
        self.assertEqual(bans.count(cpp, "include/foo.hpp")["pre_include_define"], 0)
        guard = '#ifndef FOO_H\n#define FOO_H\n#include "bar.h"\n#endif\n'
        self.assertEqual(bans.count(guard)["pre_include_define"], 0)

    def test_ptr_pun_deref(self):
        src = (
            "u32 a = *(u32*)&f;\n"
            "*(const u32*)&lhs->unk2 = *reinterpret_cast<u32*>(&rhs->unk2);\n"
            "u32 ok = *ptr;\n"
        )
        self.assertEqual(n("ptr_pun_deref", src), 3)

    def test_hand_vptr_call(self):
        src = (
            "void* p = ((void* (*)(void*))(((void**)*(void**)obj)[0x3c / 4]))(obj);\n"
            "((void (*)())*(u32*)&ScnResCrossCallback)();\n"
            "((void (*)(int))namedFn)(1);\n"
        )
        self.assertEqual(n("hand_vptr_call", src), 2)

    def test_ptr_to_int_cast(self):
        src = (
            "void f(CFoo* table, int x) {\n"
            "    u32 a = (u32)&ColiBuild;\n"
            "    u32 b = (u32)table;\n"
            "    u32 c = reinterpret_cast<u32>(table);\n"
            "    u32 ok = (u32)x;\n"
            "}\n"
            "void (*sSel)(u32* timer, f32* rate);\n"
            "void g() {\n"
            "    f32 rate = 1.0f;\n"
            "    s32 okf = (s32)rate;\n"
            "}\n"
        )
        self.assertEqual(n("ptr_to_int_cast", src), 3)

    def test_const_cast(self):
        src = "char* p = const_cast<char*>(s);\n"
        self.assertEqual(n("const_cast", src), 1)

    def test_kyoshin_audit_bans(self):
        src = (
            'extern "C" int sprintf(char*, const char*, ...);\n'
            '#undef FC0\n'
            'void CFoo::bar() {\n'
            '    memset(this, 0, 0x20);\n'
            '    step = step;\n'
            '    p->parent = parent;\n'
            '    pane->~Pane();\n'
            '    char* s = (char*)"hello";\n'
            '    const char* jp = "\\x83\\x47";\n'
            '    delete (void*)p;\n'
            '}\n'
        )
        c = bans.count(src, "src/kyoshin/foo.cpp")
        self.assertEqual(c["hand_libc_extern"], 1)
        self.assertEqual(c["cpp_undef"], 1)
        self.assertEqual(c["memset_this"], 1)
        self.assertEqual(c["self_assign"], 1)
        self.assertEqual(c["manual_dtor_call"], 1)
        self.assertEqual(c["char_literal_cast"], 1)
        self.assertEqual(c["raw_hex_escape_str"], 1)
        self.assertEqual(c["delete_void_ptr"], 1)
        # cpp_undef is zeroed on headers
        self.assertEqual(bans.count("#undef FOO\n", "include/foo.hpp")["cpp_undef"], 0)

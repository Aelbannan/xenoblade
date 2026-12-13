"""``pseudo_member`` ban counter: free ``Owner_method(Owner* p, …)`` definitions
that are member functions written as C-style free functions."""
from __future__ import annotations

import unittest

from tools.coop.land import bans

K = "pseudo_member"


def n(text: str, path: str | None = None) -> int:
    return bans.count(text, path)[K]


class PseudoMember(unittest.TestCase):
    def test_typed_owner(self):
        self.assertEqual(n("void CPartyStateWin_StateOpen(CPartyStateWin* win) {\n}\n"), 1)
        self.assertEqual(n("void PartyStateWin_StateOpen(CPartyStateWin* win) {\n}\n"), 1)
        self.assertEqual(n("u32 KyoshinHeap_CreateRegions(KyoshinHeap* g) { return 0; }\n"), 1)

    def test_param_name_does_not_matter(self):
        self.assertEqual(n("int CArtsInfo_CalcDmg52(CArtsInfo* artsInfo) { return 0; }\n"), 1)
        self.assertEqual(n("int CArtsInfo_CalcDmg52(CArtsInfo* self) { return 0; }\n"), 1)

    def test_qualifiers_namespaces_and_multiline(self):
        self.assertEqual(n("static inline const u8* CfCam_getVec(const cf::CfCam* cam,\n"
                           "                                    int i)\n{\n    return 0;\n}\n"), 1)
        self.assertEqual(n("__declspec(noinline) void CTitleLogo_activate(CTitleLogo* logo) {}\n"), 1)
        self.assertEqual(n('extern "C" void CTitle_update(CTitle* title) {}\n'), 1)

    def test_case_insensitive_prefix(self):
        self.assertEqual(n("void cfCam_nopC1C8(cf::CfCamFollow* self) {}\n"), 1)

    def test_void_self_counts_when_owner_type_is_named_in_file(self):
        src = "class KyoshinHeap;\nvoid KyoshinHeap_Free38(void* p) {}\n"
        self.assertEqual(n(src), 1)
        self.assertEqual(n("CTaskGame* g;\nint CTaskGame_stub(void* t) { return 0; }\n"), 1)

    def test_owner_prefix_spells_whole_camel_words(self):
        self.assertEqual(n("void MakeCrystal_x(CModelDispMakeCrystal* m) {}\n"), 1)
        self.assertEqual(n("void CBattleMan_x(CBattleManager* m) {}\n"), 1)  # leading abbreviation
        self.assertEqual(n("void Battle_x(CBattleManager* m) {}\n"), 1)
        self.assertEqual(n("void Manag_x(CBattleManager* m) {}\n"), 0)
        self.assertEqual(n("void Coli_x(CColiHead* h) {}\n"), 1)
        self.assertEqual(n("void Head_x(CColiHead* h) {}\n"), 1)
        self.assertEqual(n("void Hea_x(CColiHead* h) {}\n"), 0)  # not a whole word, not leading

    def test_lowercase_generic_prefix_needs_exact_owner(self):
        self.assertEqual(n("void obj_calc(G3dObj* o) {}\n"), 0)
        self.assertEqual(n("struct B0894List;\nvoid list_push(void* l) {}\n"), 0)
        self.assertEqual(n("void list_push(list* l) {}\n"), 1)

    def test_void_without_owner_type_not_counted(self):
        self.assertEqual(n("void Env_CopyLightPreset(void* dst, const void* src) {}\n"), 0)

    def test_unrelated_first_param_not_counted(self):
        self.assertEqual(n("int CfRes_getResFileSize(u8* res) { return 0; }\n"), 0)
        self.assertEqual(n("void CTitle_init(int mode) {}\n"), 0)
        self.assertEqual(n("void CTitle_init(CMenu* menu) {}\n"), 0)

    def test_declarations_calls_and_members_not_counted(self):
        self.assertEqual(n("void CTitle_update(CTitle* title);\n"), 0)
        self.assertEqual(n("void f(CTitle* t) {\n    CTitle_update(t);\n    if (CTitle_busy(t)) {\n    }\n}\n"), 0)
        self.assertEqual(n("void CTitle::Menu_open(CTitle* other) {}\n"), 0)
        self.assertEqual(n("    return CTitle_update(title) {\n"), 0)

    def test_in_class_definitions_are_members_already(self):
        src = ("namespace cf {\nclass CfObject : public CObjectParam {\npublic:\n"
               "    void CfObject_UnkVirtualFunc27(void* src) { }\n"
               "    void CfObject_set(CfObject* other) { }\n};\n}\n")
        self.assertEqual(n(src), 0)
        src = ("class __declspec(novtable) CTitle {\n    void CTitle_a(CTitle* t) {}\n};\n"
               "void CTitle_b(CTitle* t) {}\n")
        self.assertEqual(n(src), 1)

    def test_namespace_scope_counts(self):
        self.assertEqual(n("namespace cf {\nvoid CfCam_reset(CfCam* cam) {}\n}\n"), 1)

    def test_address_and_mangled_names_left_to_other_counters(self):
        self.assertEqual(n("void CTitle_8045F858(CTitle* t) {}\n"), 0)
        self.assertEqual(n("void update__6CTitleFv(CTitle* t) {}\n"), 0)

    def test_comments_and_strings_masked(self):
        self.assertEqual(n("// void CTitle_update(CTitle* title) {}\n"), 0)
        self.assertEqual(n("/* void CTitle_update(CTitle* t) {\n} */\n"), 0)

    def test_project_cxx_paths_only(self):
        src = "void CTitle_update(CTitle* title) {}\n"
        self.assertEqual(n(src, "src/kyoshin/CTitle.cpp"), 1)
        self.assertEqual(n(src, "libs/monolib/include/monolib/CTitle.hpp"), 1)
        self.assertEqual(n(src, "src/kyoshin/CTitle.c"), 0)
        self.assertEqual(n(src, "src/kyoshin/CTitle.ctx.c"), 0)
        self.assertEqual(n(src, "libs/nw4r/src/ut/CTitle.cpp"), 0)
        self.assertEqual(n(src, "libs/CriWare/src/adx/CTitle.h"), 0)
        self.assertEqual(n(src, "libs/RVL_SDK/src/os/CTitle.cpp"), 0)

    def test_counts_each_definition(self):
        src = ("void CTitle_a(CTitle* t) {}\n"
               "void CTitle_b(CTitle* t, int x) {}\n"
               "void CTitle_c(CTitle* t);\n")
        self.assertEqual(n(src), 2)


if __name__ == "__main__":
    unittest.main()

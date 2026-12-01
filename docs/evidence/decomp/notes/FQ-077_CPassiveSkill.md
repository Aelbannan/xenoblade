# NEON9-05 CMenuPassiveSkill — why dtor/Init need the UI::CPassiveSkill real-class conversion

dtor (__dt__17CMenuPassiveSkillFv, retail 0x78): NO vptr re-stores, then
__dt__Q22UI13CPassiveSkillFv(this+0xB8,-1), ~CTitleAHelp(+0x80), ~CBgTex(+0x60), IUICf base dtor.
= MWCC output of an EMPTY dtor body with a real `UI::CPassiveSkill mPassiveSkill;` member
(cf. CMenuCollepedia::~CMenuCollepedia() {} with real CCollepedia member). Any body statement
(current explicit ~CPassiveSkill call on raw u8[0x1F4]) emits the two vptr stores (+0x14 bytes).

Init (retail 0x46C): `mBgTex = CBgTex(0); ... mTitleAHelp = CTitleAHelp(name,0x5a); ...
mPassiveSkill = UI::CPassiveSkill();` — the copy is MWCC's IMPLICIT operator= over the real
layout (vptrs skipped => classes are polymorphic; arrays block-copied; scalars memberwise):
  +0x00 vptr (skip) | +0x04 word | +0x08 UnkClass_8045F564 (out-of-line __as__) | 0x18..0x20 words | 0x24..0x27 u8
  +0x28 CPassiveSkillLine: vptr(skip), +4 word, +8..+0x1C words, cells[5][5] block (0xCC incl. +0x1C peel),
        E8,E9 u8, EA u8[8] ARRAY (two misaligned lwz/stw = block copy), F2..FE 13 separate u8,
        +0x100 f32, +0x104 u8[0x19] ARRAY (3x8 lwzu/stwu ctr loop + tail byte), 11D..11F u8
  +0x148 CPassiveSkillInfo (line+0x120): vptr skip, +4..+0x14 words, 4 u8, f32 +0x1C, +0x20..+0x34 words,
        4 u8 (+0x38..0x3B), +0x3C polymorphic 0x18 sub-object (vptr skip, 4 words, 3 u8), +0x54 ptr
  +0x1A0 CCur18 (CBaseCur head: vptr skip, 4 words, 2 u8)
  +0x1B8 CSysWin (vptr skip, mMemRegion via __as__17UnkClass_8045F564, ...)
Needs: UI::CPassiveSkill / CPassiveSkillLine / CPassiveSkillInfo (+0x3C region) as real polymorphic
classes (vtables 0x80537968 / 0x805379FC / 0x80537A08, cur 0x80537A14; currently hand-stored mVtbl
members + extern lbl_eu_ arrays, vtable data not defined in source), real ctor
UI::CPassiveSkill::CPassiveSkill() (retail-stripped name __ct__UI_CPassiveSkill ->
__ct__Q22UI13CPassiveSkillFv), CPassiveSkillLine(ArcResourceAccessor*) likewise.
Then CMenuPassiveSkill.hpp: `UI::CPassiveSkill mPassiveSkill;`, dtor `{}`, Init as in CMenuCollepedia,
and the CMenuPassivePSView/CPSkill* view structs disappear.

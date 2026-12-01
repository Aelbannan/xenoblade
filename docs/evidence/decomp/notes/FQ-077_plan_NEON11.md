# NEON11-01 (FQ-077) — evidence gathered, conversion not attempted

Retail US .data 0x80537968.. (CPassiveSkill.cpp split; JP names them __vt__*):
- 0x80537968 __vt__Q22UI13CPassiveSkill (0x88): RTTI, 0, __dt__Q22UI13CPassiveSkillFv,
  WorkEvent1, OnFileEvent__13CPassiveSkillFP10CEventFile, WorkEvent3..31  => `UI::CPassiveSkill : public IWorkEvent`
  overriding only the dtor + OnFileEvent (the US symbol `OnFileEvent__13CPassiveSkillFP10CEventFile`
  is a reconstructed name; the real one is `OnFileEvent__Q22UI13CPassiveSkillFP10CEventFile` -> rename; the
  global `class CPassiveSkill { void OnFileEvent(); }` stub in CPassiveSkill.hpp should go).
- 0x805379F0 (0xC): RTTI base list {__RTTI__10IWorkEvent, 0, 0} of UI::CPassiveSkill.
- 0x805379FC / 0x80537A08 / 0x80537A14: {RTTI, 0, __dt__} => CPassiveSkillLine / CPassiveSkillInfo /
  CPassiveSkillCur are base-less polymorphic classes with only a virtual dtor.
- RTTI in .sdata 0x80662990..0x806629B0 (4 x 8, weak).
- Today the decomp emits NONE of these (hand `mVtbl` members + unresolved `extern lbl_eu_*` arrays), so the
  unit's .data is mostly missing.
- Retail dtors (all ✓ now) store no vptr: matches MWCC's virtual-dtor output for these classes.

Ctor renames needed (all names stripped in US+JP): __ct__UI_CPassiveSkill -> __ct__Q22UI13CPassiveSkillFv,
__ct__UI_CPassiveSkillLine -> __ct__Q22UI17CPassiveSkillLineFPQ34nw4r3lyt19ArcResourceAccessor,
__ct__UI_CPassiveSkillInfo -> __ct__Q22UI17CPassiveSkillInfoF<arg> (word arg at +4, always 0 at call sites),
__ct__UI_CPassiveSkillCur -> __ct__Q22UI16CPassiveSkillCurFPQ34nw4r3lyt19ArcResourceAccessor.

Layout facts: CPassiveSkillCur is 0x18 bytes (vptr, accessor, layout, anim0, anim1, 3 u8) — it is the
CPassiveSkillInfo+0x3C member (Line ctor constructs it at mInfo+0x3C); the current header's 0x28-byte
CPassiveSkillCur (+0x18/+0x24 fields) mixes in other objects' views. CPassiveSkillInfo = 0x58
(vptr, arg, layout +8, ..., u8 18..1B, f32 1C, UI_PassiveSkillInit-like sub at +0x20 [0x1C], CPassiveSkillCur
+0x3C, CSysWin* +0x54); UI_CPassiveSkillInfo is a duplicate view of the same class.

Out-of-line INLINE operator= helpers (FQ-075 pattern) that the implicit copies in CMenuPassiveSkill::Init and
CPassiveSkill_loadSkillData/OnFileEvent call: CPassiveSkillInfo_copy (= UI::CPassiveSkillInfo::operator=),
CPassiveSkillCur_copyFrom / CPassiveSkillCur_copyLite (cursor operator=s), CPassiveSkillInit_copy
(sub-struct operator=). They must become real inline operator= (renamed __as__...) for the implicit
`mPassiveSkill = UI::CPassiveSkill();` / `mLine = CPassiveSkillLine(acc);` copies to reproduce retail.

Recommended split: (1) Opus task on kyoshin/CPassiveSkill.cpp+hpp only: real classes, vtables/RTTI emitted,
renames above, collapse UI_CPassiveSkill/UI_CPassiveSkillInfo views, helpers take UI::CPassiveSkill*;
gate = 110 ✓ held + .data gain. (2) then CMenuPassiveSkill: real `UI::CPassiveSkill mPassiveSkill;`,
dtor `{}`, Init `mPassiveSkill = UI::CPassiveSkill();`, drop CMenuPassivePSView/CPSkill* views.

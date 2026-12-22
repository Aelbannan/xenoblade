# b11-kyoshin1

## Gates (final tree: all numbered patches + config-latest.patch)
Full build rc=0. text-order OK (891 audited, 8 out of order = baseline 8). extab OK (0 mismatches). jump-table OK (164, 0 wrong).
complete-unit OK (9 not finished, none from this batch). link OK (missing=3 = baseline). Output: gate-*.txt. Nothing ratcheted.

## Rule deviation, corrected
I edited three shared headers that units outside the batch include: CMenuPlayAward.hpp, CMenuBattleEnd.hpp, code_8025FB10.hpp.
All three are back at HEAD and in no numbered patch. Two of the changes are needed, so they are HEADER-REQUESTs below.

## Ready to promote (flipped in config-latest.patch): hexdiff all ok, extab MATCH, data MATCH, size PASS
| patch | unit | before -> after | what fixed it |
|---|---|---|---|
| 002 | menu/CMenuZeal | 12/13 -> 13/13 | existing accessor getAnimSpeed(). Patch also has cf/CfMapItemManager.cpp (see below) |
| 003 | menu/CMenuVision | 18/19 -> 19/19 | two-element local array buffIds[2] |
| 004 | menu/CMenuKizunaTalk | 18/19 -> 19/19 | members used directly, u8 locals, one text variable; sKizunaBdatTable now defined |
| 005 | code_8025FB10 + new code_802618D8 | 19/20 -> 14/14 and 6/6 | unit split; section-forced fake struct removed |
| 006 | menu/CMenuUpdate | 35/36 -> 36/36 | faces[2]/names[2] arrays, locals at first use |
| 008 | CSkipTimer | 43/44 -> 44/44 | hour/minute locals in CSkipTimerStampSlotText |
| 010 | cf/object/CfObjectMap | 19/20 -> 20/20 | pool size 0xAF000 (was 0xB0000), FixStr<64>, normalizeSub(), BdatValue, two forwarders moved for text order |

## Partial
- 009 CREvtEffect, updateEffects 82.5 -> 90.6%. Two frame-delta tests were inverted (`<`, retail `>=`). Uses the real CSchedule instead
  of the CEffectInst overlay. WARNING: the unit's .text is now 8 bytes over its split and its extabindex no longer matches
  (both matched before only because the wrong code had the right size). The unit is NonMatching and all gates pass.
- 011 CfCamEvent, frameDriver 81.1 -> 93.3%. Ray mask was 0x04000000, retail is 0x00040000.

## HEADER-REQUESTs (header-requests/, NOT in the tree, NOT covered by the gates above)
1. CMenuBattleEnd.patch: inline ctor for UnkBattleEntry. CMenuBattleEnd 11/12 -> 12/12, extab/data/size pass (single-unit check only).
   CUIWindowManager also includes the header and was NOT checked.
2. code_80272AD8.patch: CPlayAwardEntry inline ctors/dtor in CMenuPlayAward.hpp. code_80272AD8 33/34 -> 34/34, extab MISMATCH -> MATCH,
   data/size pass. CMenuPlayAward stayed clean; CUICfManager hexdiff, data and size results unchanged.
   Needs rename PlayAward_CopyEntry=__as__15CPlayAwardEntryFRC15CPlayAwardEntry (scope:weak; us, eu, jp).
   Apply patch and rename together. Neither unit is flipped; run the full gates after applying.
3. CREvtEffect.hpp: mAnm2* are ml::CVec3 (retail copies them as words); mAnm3Scale + mFloat12C are one ml::CCol4, copied as 16 bytes into
   CSchedule::mColor. This removes the casts in 009. CEffectInst duplicates CSchedule (CfObjectImplEne.hpp has another copy).
4. IScnRender.hpp: comment naming CMenuUpdate is stale; only CTaskGame.cpp still uses ISCN_RENDER_OUT_OF_LINE_DTOR.
5. CTaskREvtSequence.hpp: duplicate declarations of code_802618D8 functions; include code_802618D8.hpp instead.

## Renames (us, eu), scope:local
lbl_eu_80531CA8=CMenuZeal_hierarchy lbl_eu_805335F8=CMenuVision_hierarchy lbl_eu_80538188=CMenuLvUp_hierarchy lbl_eu_80537B70=CMenuBattleEnd_hierarchy
Evidence: JP symbol names.

## Splits
- us .sbss 0x80664298-0x806642A0 moved CMenuZeal -> CfMapItemManager (as in JP); gFixedMapItemFlag is defined there now. CfMapItemManager is
  outside the batch: its 7 mismatching functions and its extab were already mismatching, percentages unchanged; its data matches.
- code_8025FB10 split at us .text 0x80263B68. Evidence: .sdata2 restarts 8-aligned at 0x806688C0. Unit name = JP address of TextState_Init.

## Judgement calls (weak evidence)
- CSkipTimer hour/minute locals: only evidence is that the JP body is larger (0xC4 vs 0x5C). They stop auto-inlining. A null guard also
  matched the caller but made the unit 8 bytes too big.
- CfObjectMap: C-style declarations at the top with pDir1/pDir2 were chosen by register order.
- code_802618D8 setMessage: single-use inline, our name; retail tests the pointer for null twice in a row.

## Not finished / ruled out
- CREvtEffect updateEffects: rest is the IR optimizer being off in retail (an aligned local gives 99.78%). No evidence for a trigger, so
  not used. "EFF"/"Monochrome"/"MonoRGB" literals are right but turn initModel into a linked-address mismatch because the linked view
  keeps the dead CScheduleChild RTTI; left as the extern. That RTTI also explains the .rodata/.sdata size failures.
- CfCamEvent frameDriver: contains the known double-cntlzw idiom on gmGameFlags.
- CMenuLvUp create, registerAction (14/16): also look like IR optimizer off (unfolded bools, reloads); two array-init forms and an
  aligned local were worse. The rename fixed its .data. No source patch.
- CQstLogList (34/35): only triaged. OnFileEvent 79%, .data/.bss/.sbss and extab all mismatch.

## Tool gap
`data diff` passed CMenuKizunaTalk with sKizunaBdatTable undeclared in .sbss (size 4 vs an 8-byte split). Only link-gate caught it.

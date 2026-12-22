# b9-falseflags notes

Base 76badec42. Final checks in the worktree: full build OK; link-gate OK (missing 12 -> 11, `__mftb` retired);
text-order OK (13 -> 12, CtrlMoveNpc improved); extab OK; jump-table OK (163 audited, 0 wrong). Logs: `final-*.log`.
Whole-tree report vs main's: every decrease is in a unit main has changed since my base; none is in a file I touched.
001, 002 and REQUEST-New are the lander's already. The worktree has a copy of main's weak_dedup.py for local checks;
it is in no patch.

`config-latest.patch` = all config + one configure.py line. Its `config/` part applies to main; the configure.py hunk
conflicts with main's flag flips: add `"-func_align 4"` after `"-O4,s"` for CWorkSystemCache by hand.
Config renames change names the sources use: land the config with the patches, not on its own.

## Ready to flip back to Matching (all functions, data, extab, size pass)
| unit | before | patch |
|---|---|---|
| kyoshin/CFade | .data | 003 |
| kyoshin/menu/CMenuQuestLog | .data/.rodata | 004 |
| kyoshin/menu/CMenuOption | .data | config only |
| RVL ax/AXCL | .bss align | 005 |
| RVL bte/main/bte_main | .bss align | 006 |
| hbm lyt_window | size +4 | 007 |
| nw4r math_triangular | 3/4, .sdata2 | 008 |
| monolib CDeviceGX | .rodata | 009 |
| monolib CLibHbm | .data/.sdata2 | 010 |
| monolib CWorkSystemCache | size +0x4C | 011 + configure.py |
| nw4r snd_SoundPlayer | 18/20, size | 013 |
| nw4r snd_SoundSystem | .bss align | config only |
| CriWare uty_tmr | 4/5 | 014 (policy exception, see below) |
| monolib CScnFogMan | 7/8, .data | 015 (shared header, see below) |

## Evidence and judgement calls
- CFade / CMenuQuestLog: the marker tables at the end of their .data/.rodata belong to the next TU (CFloorMap,
  CMenuSymbolMark). JP splits end CFade there. Byte blobs replaced by string literals. CFloorMap stays 56/75 and
  CMenuSymbolMark 20/32.
- `X_hierarchy` renames (scope:local) use JP names or the same convention; they let the linked view drop the strings of
  dead base classes, as mwld does.
- AXCL, bte_main: ALIGN(32) as in sibling AXAux.c; the hole before the bte stack (ends 0x805BAD90, stack 0x805BADA0) proves it.
- lyt_window: removed a second hand-written GetRuntimeTypeInfo body; the header inline is the retail one.
- math_triangular: `AtanFIdx_` moved out of the anonymous namespace to just before Atan2FIdx. JUDGEMENT: only this
  placement gives retail's pool order; it leaves a dead out-of-line copy.
- CLibHbm: removed the hand-built `jumptable_eu_8056D260`, which is CLibHbmControl's switch table. The .sdata2 split now
  includes the "CLibHbm" type name at 0x8066A568, which no unit owned.
- CWorkSystemCache: retail is packed, so -func_align 4. The invented .sbss pad word is gone.
- SoundPlayer: both `absorb_pad_*` objects removed. .bss 0x610 = guard cookie + listsByPrio[128]; the last 0x10 is
  alignment before SoundSystem. Symbol names carry OUR counter (`$6207`, `$6206`): if main's headers changed the numbering,
  rename `__arraydtor$6207` and `listsByPrio$6206` to what the object shows.
- uty_tmr: PLAN 17.6 "original-asm middleware". Retail inlines a mftbu/mftb retry loop. `__mftb()` was an invented external;
  GC/3.0a3, 3.0a5.2 and Wii/1.0-1.7 (those tried) all emit a call to it. The cr1 compares are what MWCC does around
  inline asm. A C fallback exists (OSGetTime). WORKER.md bans register/asm tricks, so decline 014 if you read that as
  covering this. If you take it, log in attempts.jsonl `"policy_exception": true`,
  "UTY_GetTmr: time-base read, no C form emits mftb; same class as MPV_DCBI".
- CScnFogMan: the "NW4R:Failed assertion IsValid()" / "g3d_fog.h" pairs are asserts inside nw4r::g3d::Fog setters.
  HEADER-REQUEST (included in 015): `g3d_fog.h` gets NW4R_ASSERT(IsValid()) in SetFogType/SetZ/SetNearFar/SetFogColor on
  retail lines 65/75/87/99. CScnEnvLgtCtrl and ResList now call the setters: same match counts, .data MATCH, three
  hand-written string externs and one local helper gone.

## Improved, NOT ready
- code_800A75FC (012): 50/50 and extab now MATCHES. The fake stack doubles are now real u32->float conversions (extab bit
  0x2 = function uses the FPU). That leaves an unreferenced conversion constant, so .sdata2 has +8. TOOL-REQUEST: mwld drops
  an unreferenced local `@N`, but weak_dedup keeps "data nothing names". Until then data FAILs where it used to pass.
- CMdlAnmEye (016): RegisterMats now exact in code, 97.8 -> 100%. The "mtEye" string at 0x8066B358 is now in its split.
- CMdlAnmEye and CMdlMouth: both blocked only by .sdata order. Retail puts `__FUNCTION__` ("ref") AFTER pointers and RTTI;
  ours puts it first. The same shift shows in most monolib/scn units. Tried without effect: inline, out-of-class, template
  and `__func__` forms, ipa/inline/opt/str flags, Wii 1.0-1.7. LEAD: compiling the headers as a precompiled header (.mch) gives
  exactly retail's order. Against it: JP `$N` ids differ per TU, which one shared PCH would not give.
- CtrlMoveNpc (017): 6/7, extab MATCHES, text order fixed, refreshNpcRowFlags 96.4 -> 99.9%. String blob -> literals. Left: pool
  order. Retail has "questID".."eflg2" before "model"; a stripped function calling isNpcRowUsable with those names would
  explain it (tested: exact), but no name for it is attested, so it was not added.

## Not solved, no patch
- CScnLightMan ctor: `setEnable` takes int or bool, not u8 (fixes the srwi). Retail passes `this` as a third argument to
  constructItemLightNw4r. An extra `mr r0,r4` remains in every form and on Wii/1.0, 1.0a, 1.3, GC/3.0a5.2.
- CLibLayout: callback reads a ring buffer; an inline `empty()` gives the double load without the volatile cast; registers
  still differ (10-13). The dtor loop is a register swap (10).
- btm_inq: `btm_clr_inq_result_flt`-style inline and 24 local/direct combinations, plus 55 declaration orders; base stays best (6/2/2).
- CfGimmickItem ctor: one load-order pair (4); 8 forms, all worse.
- lsc_StatWait (one missing `li`), synctrl (base register pair), sfx_set (30/44), AXFXChorusExp and Dpl2 `__CalcLFO`,
  l2c_link_sec_comp (5; retail keeps an addi in the loop): several source forms each, compilers varied on lsc, sfx, l2c.
- CProc, CProcess: diffs read only, no attempt.
- CVS_THREAD_BATTLE_BEGIN: reinitSlots is a ~10-instruction stub of a ~0x470-byte function. No attempt.
- NOT EXAMINED: CfGimmick, CChainActorList, CVision, CLibCriMoviePlay, CLibCriStreamingPlay, UnkClass_80460308, CMenuPTState.
- Name-drift units (adx_suwii, l2c_utils, hbm textBox, OS, OSThread): only looked at; no fix.

## targets.json rows that look wrong (not edited)
- reinitSlots__Q22cf23CVS_THREAD_BATTLE_BEGINFv: FULL_MATCH, but it is a stub.
- bindModel__9CMdlMouth...: FULL_MATCH, but the linked address differs.
- CMenuPTState: its three failing functions are filed under kyoshin/cf/code_8018F8D8 (HIGH_MATCH / COMPILES).
- After landing: UTY_GetTmr says STRUCTURAL and is now exact.

## HEADER-REQUEST
- CFade.hpp: drop `extern const char lbl_eu_8050B5A0[]`; move `markerNameTable[28]` (now defined in CFloorMap.cpp).
- hbm math_triangular still uses `(void)(1.0f)` pool no-ops: a hack, not touched.

## Renames (us + eu symbols.txt, already in the config patch)
- __arraydtor$6103=__arraydtor$6207  (.text:0x80422D84)
- lbl_eu_804FE518=@stringBase0  (.rodata:0x804FE518)
- lbl_eu_804FE6D8=sArrowViewPos  (.rodata:0x804FE6D8)
- sNpcRowColumnNames=@stringBase0  (.rodata:0x80503D30)
- lbl_eu_8050B5A0=@stringBase0  (.rodata:0x8050B5A0)
- lbl_eu_8052CC70=CMenuQuestLog_hierarchy  (.data:0x8052CC70)
- sQuestLogMarkerNames=sSymbolMarkMarkerNames  (.data:0x8052CCA8)
- sMenuLightColorTable=sArrowLightColors  (.data:0x8052CD38)
- lbl_eu_80536F30=CFade_hierarchy  (.data:0x80536F30)
- lbl_eu_80539300=CMenuOption_hierarchy  (.data:0x80539300)
- lbl_eu_8056CA20=CDeviceGX_hierarchy  (.data:0x8056CA20)
- lbl_eu_8056D248=CLibHbm_hierarchy  (.data:0x8056D248)
- sScnFogManFileName=@STRING@SetFogType__Q34nw4r3g3d3FogF10_GXFogType@0  (.data:0x8056EBE0)
- sCScnEnvLgtCtrlFogPanicFile=@STRING@SetFogType__Q34nw4r3g3d3FogF10_GXFogType  (.data:0x8056EC00)
- sScnEnvLgtFogNameA=@STRING@SetZ__Q34nw4r3g3d3FogFff@0  (.data:0x8056EC10)
- sScnFogManFileName2=@STRING@SetZ__Q34nw4r3g3d3FogFff  (.data:0x8056EC30)
- sScnEnvLgtFogNameB=@STRING@SetFogColor__Q34nw4r3g3d3FogF8_GXColor@0  (.data:0x8056EC40)
- sScnFogColorFileName=@STRING@SetFogColor__Q34nw4r3g3d3FogF8_GXColor  (.data:0x8056EC60)
- lbl_eu_8056F988=@STRING@SetNearFar__Q34nw4r3g3d3FogFff@0  (.data:0x8056F988)
- lbl_eu_8056F9A8=@STRING@SetNearFar__Q34nw4r3g3d3FogFff  (.data:0x8056F9A8)
- lbl_eu_8056FD10=CWorkSystemCache_hierarchy  (.data:0x8056FD10)
- lbl_eu_806382F0=listsByPrio$6206  (.bss:0x806382F0)
- lbl_eu_80665500=@GUARD@listsByPrio$6206  (.sbss:0x80665500)

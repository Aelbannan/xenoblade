# Batch 12 (b12-unflagged2)

Base: worktree HEAD da8fb4516, plus the kyoshin/monolib Wii/1.3 switch (not in the patches). All final numbers below are measured with 1.3.
Every patch passes `patch --dry-run` on main at 44daec33d. They were NOT built together on main.

## Result

| Unit | Functions | Final state |
|---|---|---|
| monolib/work/CProcess | 20 -> 21/21 | ready |
| monolib/lib/CLibCriMoviePlay | 19 -> 22/22 | ready |
| monolib/core/CProc | 10 -> 11/11 | ready |
| monolib/lib/UnkClass_80460308 | 1 -> 2/2 | ready |
| kyoshin/menu/CMenuPTState | 8 -> 11/11 | ready |
| kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_BEGIN | 8 -> 9/9 | ready (needs an allowance, below) |
| kyoshin/cf/chain/CChainChance (new, split) | 8/8 | ready |
| kyoshin/cf/chain/CChainList (new, split) | 13/13 | ready |
| kyoshin/cf/chain/CChainActorList | 18/19 | not finished: RebuildLinks |
| monolib/lib/CLibCriStreamingPlay | 16 -> 21/22 | not finished: wkUpdate |
| kyoshin/cf/CfGimmick | 45 -> 50/51 | not finished: CfGimmick_PostGimmickName |
| kyoshin/cf/CVision | 33 -> 36/38 | not finished: matchVisionModelCallback, setupVisionEngagement |
| kyoshin/CPartyStateWin (dependent, not in the batch) | 39 -> 42/45 | not finished: BuildRectQuad, PushRingRecord, StateEquipDisplay |

"Ready" = all functions, data, extab, size and .text order match, and the unit is `Matching` in config-latest.patch.

## Gates (worktree, after the flips)

- text-order-gate: OK, 902 audited, 8 out of order (same 8 as before)
- extab-gate: OK
- jump-table-gate: OK, 163 audited, 0 wrong
- link-gate: OK, missing=3 (baseline was also 3)
- complete-unit-gate: FAIL, only kyoshin/menu/CMenuTitle. Not from this batch: the worktree has the 1.3 switch but not main's matching CMenuTitle fix from 44daec33d.
- No --ratchet or --init was used.
- `land compare` against main's last snapshot says REJECT, mostly because the worktree is older than main. Every loss outside my units is in a unit whose source main has changed since da8fb4516. That is an inference from the file lists; only `land check` on main proves it.

## Patches and landing order

- 001-010: unit sources. HEADER-REQUEST-*: shared headers and their dependents. config-latest: configure.py, symbols, splits (no 1.3 edit).
- 001, 002, 003, 006, 007 and 008 each need their HEADER-REQUEST of the same name. 007 and config also rely on HEADER-REQUEST-CObjectState.
- 009 contains all of src/kyoshin/cf/chain, including CChainActorList.hpp, CChainActorListImports.hpp, CChainActorPc.hpp and CChainActorEne.hpp, and two new files. 010 includes its own .hpp (also used by CCharVoiceMan).
- tools/coop/targets.json is not in a patch. Run the renames below, and move the CChainChance and CChainList functions to their new units.

### Allowances the lander will need

- `split:` for functions moved from CChainActorList to CChainChance and CChainList.
- `lost:` for the CPartyStateWin copy helpers if the renames are not passed.
- `data:` CChainActorList .rodata 168 -> 104 and .sdata 48 -> 32: moved to CChainChance (.rodata 32, .sdata 8) and CChainTimer (.rodata 32, .sdata 8).
- `data:.data` CfGameManager 240 -> 0. The old credit was a coincidence. Retail's last 0x10 bytes are a base list for a class derived from IActParamEvent, which our source lacks; a weak CScheduleChild vtable filled the same space. Now a weak IObjectInfo vtable is emitted too, so the size differs.
- `ban:single_use_inline` CVS_THREAD_BATTLE_BEGIN +2 (`getVoiceRelation`, `getVoiceRelationRow`): see the unit section.

### Renames (old=new, all regions + targets)

CopyPTSubBlob__FPUcPCUc=__as__Q22cf17CActParamAnimGameFRCQ22cf17CActParamAnimGame
CopyPTStateBlob=__as__13CEquipItemBoxFRC13CEquipItemBox
PartyStateWin_CopyWinBlob=__as__10CModelDispFRC10CModelDisp
PartyStateWin_CopyBlockFF0__FPUcPUc=__as__13CModelDispSubFRC13CModelDispSub
PartyStateWin_CopyStateBlob58=__as__11CPartyStateFRC11CPartyState
PartyStateWin_CopyBlob10C0=__as__15CModelDispEquipFRC15CModelDispEquip
PartyStateWin_CopyEquipChange__FP12CEquipChangeP12CEquipChange=__as__12CEquipChangeFRC12CEquipChange

config-latest.patch already has these in symbols.txt. If it is applied first, only targets.json is left to change. rename_syms re-indents targets.json; re-compact it.

Data symbols edited directly in symbols.txt (us/eu):
lbl_eu_80532A70=CMenuPTState_hierarchy
lbl_eu_80533778=cf_CPcEffect07_hierarchy (JP already has this name)
lbl_eu_80662A68=__RTTI__28reslist<PQ22cf11CChainActor>
lbl_eu_80662A70=__RTTI__34_reslist_base<PQ22cf11CChainActor>
sFlusherTypeNameRef=__RTTI__Q22cf29Flusher<Q22cf13CfObjectActor>
lbl_eu_80538320=reslist_cf_CChainActor_hierarchy
lbl_eu_8050EDD0=sStatusChanceTable
lbl_eu_8050EDE0=sChainSoundRates
cf_CChainEffect_hierarchy: now scope:local, as in JP
jp: lbl_8050A450=sStatusChanceTable, lbl_8050A460=sChainSoundRates, lbl_80665378=sChainActorEventCount

## Wii/1.3 check

- 1.1 and 1.3 give the same functions, extab, data and size for every unit in patches 001-006, and for CVision, CMenuPTState, CChainActorList and CPartyStateWin. CVS_THREAD_BATTLE_BEGIN was compared only before reinitSlots was written; its 9/9 is a 1.3 result.
- Seen under 1.3 in the worktree: CfObjectMove::testMoveProximity is lost (95.5%, 5 registers; main has changed that file since). CBattleManager goes from size PASS to FAIL (+0x68; larger functions func_800DCB54, updateBattleAction, processBattleMove). CSuddenCommu fails size (+0x18) on both versions.

## Units

### CProcess
Repeated identical destroy-base extab actions come from nested block scopes with locals. Lead: CScnCameraMan has 5 such actions where retail has 3; removing the `IWorkEvent* event` local, or declaring `s16 i` outside the for, gives 3.

### CLibCriMoviePlay
`-inline noauto` was wrong and is removed.

### CProc
`pssGetView` and `pssAttachView` are my names, not attested.

### UnkClass_80460308
zlib 1.2.3 inffast.c: `code here` is by value.

### CMenuPTState and CPartyStateWin (HEADER-REQUEST-CMenuPTState)
- The hand-written blob copies are compiler-generated operator=. Explicit u8 pad members get copied, so padding must be real padding.
- `-inline noauto` was wrong on CMenuPTState and is removed.
- CPartyStateWin::OpenWindow is exact only with `#pragma dont_inline` around it (marked `noinline-ok`). Judgement call.
- Two of the three CPartyStateWin leftovers save registers with stw, as in speed mode, in an -O4,s unit. -O4,p for the whole unit is wrong (25/45).
- Dependents unchanged: CModelDispEquip 52/54, CModelDisp 20/20, CEquipChange 44/49, CPartyState 31/34, CEquipItemBox 113/121, CMakeCrystalWin 22/23, code_8018F8D8 47/50, CTaskGame 111/113.

### CObjectState / IObjectInfo (HEADER-REQUEST-CObjectState)
- All CObjectState virtual bodies are inline in the header; the out-of-line copies in ocUnit, CtrlObjectParam, CfGameManager and CtrlNpc are deleted. Evidence: retail emits each body in the first unit that uses it (5 units).
- IObjectInfo is no longer `novtable`. Evidence: CVision's .data has the zeroed 0x10 hole of a discarded copy.
- No function was lost in 13 dependents (CfGameManager stays 325/352). Text-order diff lines: ocUnit 19 -> 10, CfGameManager 28 -> 29, CtrlObjectParam 10 -> 20.
- CPcEffect07 and CChainEffect (both Matching) now emit the unused weak vtable. The checker drops it only when the hierarchy symbol is scope:local, so both symbols are fixed in config-latest. Land this patch together with config-latest.
- CtrlObjectParam got worse because setStateBitMask3/2 and clearStateWord8/4 now come at the end, retail has them in the middle. Likely a unit boundary; the vtable is in code_800A3B24.

### CVS_THREAD_BATTLE_BEGIN
- reinitSlots was a stub and is now fully decompiled.
- `selectFirstVoiceId` is an inline member with one call. With the body written in place, the speaker pointer gets r29 instead of retail's r30 in all ~20 forms tried; as an inlined function it matches. The scanner does not count it because it is not `static inline`.
- `getVoiceRelation` and `getVoiceRelationRow` have one call each, inside `checkRelation` (called twice). Folding either or both into it breaks the match in all 9 forms tried.
- All helper names are mine. The u32 parameters with int compares are needed: plain int makes MWCC merge the range checks.

### CChainActorList (split into three)
- Boundaries: Chain_Emit* + CChainChance 0x8027E3DC-0x8027E8E0; CChainList, CChainCounter::drain, CChainTemp 0x8027E8E0-0x8027F258. Evidence: the .sdata order (RTTI, then counter) restarts, and helpers are called out of line across the boundaries. File names are mine, from the class names.
- The Flusher vtable, RTTI and string belong to CChainTimer.cpp; its data now matches (it failed before).
- `-RTTI off` and the hand-built vtable/RTTI data are gone.
- CChainActorPc/Ene ctors and dtors are inline in their headers. This fixed .text order and extab; CChainActorPc 23/23 and CChainActorEne 13/13 still match.
- RebuildLinks: 99.0%, 3 register lines. The fourth linkActors loop pointer gets r30, retail r23; the oracle says order only. Ruled out (~35 forms): declaration order, placement of arrays/counts/cursor, for/while/do, helper parameter order/ref/const/bool, negated or nested condition, hand-expanded loops, a wrapper, a hasStock helper, node pointers. The old source also linked actors wrongly; that is fixed.

### CLibCriStreamingPlay
- `aligned(8)` on any object turns the IR optimizer off, which is what this unit needs. 24 .cpp files in src and libs contain `aligned(`: worth checking.
- wkUpdate: 98.2%. `lfs f30` (0.0f) is scheduled early in the loop preheader. Ruled out (~40 forms): condition order, implicit bool, goto, nested ifs, index or pointer loop, index declared outside, local action, mute/fading helpers, lerp temporaries, local time, stat type, FixStr placement, mEntries, compiler version.

### CfGimmick
CfGimmick_PostGimmickName: 12 register-only lines; the oracle says order only. 30+ forms ruled out.

### CVision
- matchVisionModelCallback: 98.96%, `lfs f0` (0.0) and `fcmpo` scheduled late. Ruled out: copy through pointer/ref/chain, clamp helpers, getter variants, accumulation order, double, `0 >`/`>=` forms, IR optimizer off, compiler version.
- setupVisionEngagement: 6 register-only lines, id and pointer swapped in the first inlined findSub. About 15 forms ruled out.
- .data is raw-identical (0x2B8, 0 bytes differ), but hexdiff reports FAIL 0x2B8 vs 0x1EC. weak_dedup runs `_cascade` before it considers the zeroed holes. Main's newer weak_dedup gives the same result. This needs a tool fix before CVision can be promoted.

## Not checked

- Patches built on current main; jp and eu builds. jp and eu config was edited but only us was built.
- HEADER-REQUEST patches landed without the rest.

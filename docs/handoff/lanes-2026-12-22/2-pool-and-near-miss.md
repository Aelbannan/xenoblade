# Lane 2: constant pools, relocations and ≥99% functions

**Goal:** fix the root causes behind 323 functions in 116 units: those the registry marks `CODE_MATCH` (instructions right, but a
pool offset or relocation wrong) and those at 99% or above. Every unit here has three or more unmatched functions, so most won't be promoted by
this lane. Snapshot: `51d11985f`, 2026-12-22.

## Setup

You work in your own git worktree and deliver patches. You do not land, commit, push or edit the main tree
(`/Users/ahmed/projects/xenoblade`). This lane runs beside two others, whose unit lists do not overlap with yours.

```bash
set -e
MAIN=/Users/ahmed/projects/xenoblade; LANE=lane2-pool
WT=$MAIN/.claude/worktrees/$LANE; OUT=/tmp/xb/lanes/$LANE; mkdir -p "$OUT"
git -C "$MAIN" worktree add --detach "$WT" HEAD
cd "$WT"
ln -s "$MAIN/.venv" .venv
[ -e ninja ] || ln -s .venv/bin/ninja ninja
mkdir -p build
for d in binutils compilers tools; do ln -s "$MAIN/build/$d" "build/$d"; done
for r in us eu jp; do mkdir -p "orig/$r"; for p in "$MAIN/orig/$r"/*; do
  [ -e "orig/$r/$(basename "$p")" ] || ln -s "$p" "orig/$r/"; done; done
.venv/bin/python3 tools/coop/run.py configure
.venv/bin/ninja build/us/config.json                # split; writes objdiff.json
.venv/bin/ninja -k 0 all_source progress            # about 2 minutes
```

If your harness already gave you a worktree, skip `worktree add` and run the rest there. **Do the full build before trusting
any mark:** in an unbuilt worktree `hexdiff` shows every function as `≈` instead of `✓`.

Read first: `AGENTS.md`, `.agents/skills/xenoblade-decomp/SKILL.md`, `PLAN.md` §§2, 3, 17, `docs/coding_style_guidelines.md`.
Search `docs/MWCC_CASES.md` and `docs/MWCC_PATTERNS.md` for your residual before experimenting; don't read them whole.

## Rules

- Recover the original source shape. No byte blobs, `UNIT_RULES`, forced sections, padding constants, `register`/asm tricks,
  offset casts, per-TU copies of shared types, or new `extern "C" lbl_*` externs to make a number go green.
- Dead-stripped functions may be reconstructed only when their name is attested (string, JP/EU symbol, SDK header), tagged
  `// dead-stripped: <evidence>`. With no evidence, leave the residual and log it.
- Clean up smells in a unit while you finish it. No cosmetic sweeps or renames elsewhere.
- **[HELD]** units had uncommitted edits from another session in the main tree when this was written. Skip them unless
  `git -C "$MAIN" status --short` no longer lists their files; then rebase your work on the new version.
- **Shared headers:** edit a header only if every unit including it is on your list. Otherwise put the proposed change in
  your notes under `HEADER-REQUEST` and let the lander make it.
- After any header edit, rebuild fully and re-check every unit that includes it.
- Never use `git add -A` (it would pick up the `.venv` symlink), and never checkout, stash, reset or clean.
- Use `.venv/bin/python3`. Never pass `--ratchet` or `--init` to a gate.
- Before starting a unit, check that it is still open: other sessions land continuously.

## Checks

```bash
.venv/bin/python3 tools/coop/hexdiff.py <unit> --all        # every function ✓, extab MATCH
.venv/bin/python3 tools/coop/run.py data diff <unit>        # both verdicts MATCH
.venv/bin/python3 tools/coop/run.py size <unit>             # PASS
```

To promote a unit, change its `configure.py` entry from `NonMatching` to `Matching`, then run `run.py configure`, a full build and:

```bash
.venv/bin/python3 tools/coop/run.py text-order-gate         # only audits promoted units, so flip first
.venv/bin/python3 tools/coop/run.py extab-gate
.venv/bin/python3 tools/coop/run.py link-gate
```

**HEAD does not pass clean.** Record text-order and link results before your first change and compare against them. At `51d11985f` a
fresh build has 15 out-of-order units and 34 missing link symbols (mostly CriWare `sTrace*`). You must add none.

`report.json` percentages for data sections are not proof either way; `run.py data diff` decides.

## Delivering

One patch per finished unit (or per group that must land together), numbered in landing order:

```bash
git add -N <new files>                                       # only if you created files
git diff HEAD -- <files> > "$OUT/NNN-<unit>.patch"
git diff HEAD -- configure.py config > "$OUT/config-latest.patch"   # cumulative; the lander merges this one by hand
```

Keep `configure.py`, `symbols.txt` and `splits.txt` out of the numbered patches, since all lanes touch them. Two numbered
patches must not contain the same file: if units share one, put them in one patch.

Append to `$OUT/NOTES.md` for each unit: result (before → after), gate output, config edits, renames as `old=new`, evidence for
any new name or type, `HEADER-REQUEST`s, and for blocked units what you ruled out. Move on after two approaches with no new
information. Finish with a summary: units ready to promote, functions gained, and blockers grouped by cause.

## Work order

1. **Take a census first.** Run `hexdiff --all --json` on each unit and sort targets by cause: `◇` (pool or address), `≈` (relocation name),
   and real instruction differences. Registry rows can be stale, so drop anything that is already `✓`. Save it to `$OUT/census.md`.
2. **Fix per unit, not per function.** One pool-order fix can recover many functions at once. Start with the units that have the most `◇`.
3. **Then the ≥99% functions,** using the compiler oracle and `wii_iro_dump.py` (see `AGENTS.md`) instead of trial and error.

## Pool order

- MWCC builds `.sdata2` in function *definition* order. Under `-ipa file`, text follows *declaration* order, so a unit can match per function and
  still have a shuffled pool. Put definitions in retail text order first. `tools/coop/floatpool/pooldump.py` shows the pool.
- A constant missing from the pool often belongs to a function whose body is still wrong or stubbed. Fix that body. If it needs a full rewrite,
  log the unit as blocked on it and move on.
- **Do not copy the recent "class2" commits.** They restore order with named pool constants, padding and invented dead producers;
  `docs/orchestrator_followups.md` ("Data-order debt") records the named constants as not source shape. Use literals. If you find the real order in one
  of those units, replace the workaround.
- Relocation-name differences: check whether our symbol name is wrong before touching code.

Don't start on functions below 99% unless they block a pool. Pool-only fixes must not cost any `✓` elsewhere.

## Units (116)

To split this lane, give each worker one group and change `LANE` in the setup block.

### kyoshin (59 units)

- `kyoshin/plugin/pluginCfs` — 10 unmatched in unit; ≥99%: `setEventArea__FP10_sVMThread` 99.02%
- `kyoshin/action/CActParamAnim` — 10 unmatched in unit; pool/reloc: `alignAnimQuat__13CActParamAnimFPCQ22ml5CVec3`; ≥99%: `blendAnimHeading__13CActParamAnimFv` 99.18%
- `kyoshin/action/CActParamData` — 13 unmatched in unit; pool/reloc: `lookupParamByKey__13CActParamDataFP12CScnItemAnim`
- `kyoshin/cf/IResInfo` — 5 unmatched in unit; pool/reloc: `updateGrids__12ResInfoTableFb`
- `kyoshin/cf/CfCam` **[HELD]** — 15 unmatched in unit; pool/reloc: `selectDistance__Q22cf11CfCamFollowFPfPf`; ≥99%: `cfCam_scaleClamp__FPfdff` 99.9%
- `kyoshin/cf/CfCamEvent_1` — 17 unmatched in unit; ≥99%: `pickWeightedRow__17CfCamEventManagerFiPQ22cf13CfObjectActorPQ22cf13CfObjectActorPUlPUl` 99.39%, `CamEvtBlendSlotVecs__FPQ22ml5CVec3PQ22cf8CfObjectPQ22cf8CfObjectUsUsPCQ22ml5CVec3` 99.51%
- `kyoshin/cf/CfGameManager` **[HELD]** — 27 unmatched in unit; pool/reloc: `updatePlayerContainers__Q22cf13CfGameManagerFUl`; ≥99%: `func_80081A40__Q22cf13CfGameManagerFPCcUlUsUl` 99.75%, `beginGameOver__Q22cf13CfGameManagerFUl` 99.51%, `func_800853C8__Q22cf13CfGameManagerFv` 99.36%, `setEventRunning__Q22cf13CfGameManagerFi` 99.26%, `func_80085FB8__Q22cf13CfGameManagerFi` 99.9%
- `kyoshin/cf/CtrlMoveEne` **[HELD]** — 14 unmatched in unit; ≥99%: `InitMoveList__Q22cf11CtrlMoveEneFv` 99.78%
- `kyoshin/cf/CtrlPc` — 4 unmatched in unit; pool/reloc: `dispatchPadAction__Q22cf6CtrlPcFSc`, `vfunc80__Q22cf6CtrlPcFv`; ≥99%: `installArtsAction__Q22cf6CtrlPcFcc` 99.93%
- `kyoshin/cf/CtrlObjectParam` **[HELD]** — 19 unmatched in unit; pool/reloc: `recollectArtsRows__Q22cf20CtrlObjectParamEntryFv`; ≥99%: `scanRows__Q22cf23CtrlObjectParamArtsListFv` 99.78%
- `kyoshin/code_800A3B24` — 14 unmatched in unit; pool/reloc: `VecMath_LerpVec`, `renderSphere__Q22cf18CfDebugDrawManagerFPCQ22ml5CVec3f`; ≥99%: `VecMath_SegSphereProbe__FPQ22cf8CfObjectRCQ22ml5CVec3RCQ22ml5CVec3PQ22ml5CVec3f` 99.82%, `VecMath_PushOutCircleXZ__FPQ22cf8CfObjectPQ34nw4r4math4VEC3fPQ22ml5CVec3` 99.19%, `VecMath_PushApartCircles__FRCQ22ml5CVec3RCQ22ml5CVec3PQ22ml5CVec3ff` 99.44%, `VecMath_PushOutSphere__FPQ22cf8CfObjectPQ22ml5CVec3fPQ22ml5CVec3` 99.19%
- `kyoshin/code_800B06A4` **[HELD]** — 16 unmatched in unit; ≥99%: `removeRingEntry__FP17UnkClass_800B0AD8PPQ22cf8CfObject` 99.41%, `processSortedBuffer__17UnkClass_805764CCFP15SpeedSortBuffer` 99.79%, `reloadMatchingItems__17UnkClass_805764CCFP24reslist<PQ22cf8CfObject>` 99.96%, `applyProximitySpeed__17UnkClass_805764CCFPQ22cf8CfObjectP24reslist<PQ22cf8CfObject>if` 99.81%
- `kyoshin/cf/object/CfObjectMove` — 6 unmatched in unit; ≥99%: `ensureAnimTargets__Q22cf12CfObjectMoveFv` 99.08%
- `kyoshin/cf/object/CfObjectPc` **[HELD]** — 3 unmatched in unit; ≥99%: `CActorParam_UnkVirtualFunc178__Q22cf10CfObjectPcFv` 99.82%
- `kyoshin/cfsys/CfObjectImplWalker` — 9 unmatched in unit; pool/reloc: `finishLeave__Q22cf18CfObjectImplWalkerFv`; ≥99%: `tryStartBattle__Q22cf18CfObjectImplWalkerFv` 99.96%, `bindBattleObj__Q22cf18CfObjectImplWalkerFv` 99.94%
- `kyoshin/cfsys/CfObjectImplMove` — 7 unmatched in unit; ≥99%: `dispatchEvent__Q22cf16CfObjectImplMoveFPQ22cf17CBattleStateEntry` 99.37%, `driveMoveSounds__Q22cf16CfObjectImplMoveFP13CActParamAnimP14CfMoveSndParam` 99.91%, `presentEffect__Q22cf16CfObjectImplMoveFv` 99.71%
- `kyoshin/cf/CtrlAct` — 16 unmatched in unit; pool/reloc: `testHeightGap__Q22cf7CtrlActFi`
- `kyoshin/cf/CBattleManager` — 5 unmatched in unit; ≥99%: `initBattleActorState__Q22cf14CBattleManagerFPQ22cf13CfObjectActorUl` 99.8%, `func_800DCB54__Q22cf14CBattleManagerFPQ22cf13CfObjectActorPQ22cf13CfObjectActorPQ22cf22CActorParam_UnkStruct1` 99.5%, `updateBattleAction__Q22cf14CBattleManagerFPQ22cf13CfObjectActorPQ22cf13CfObjectActorPQ22cf22CActorParam_UnkStruct1` 99.03%, `func_800EC918__Q22cf14CBattleManagerFPQ22cf13CfObjectActorPQ22cf13CfObjectActorPQ22cf17CBattleStateEntryPQ22cf22CActorParam_UnkStruct1` 100.0%
- `kyoshin/cf/CfObjectEnumList` — 12 unmatched in unit; ≥99%: `runEnumObjects__Q22cf13CfObjEnumListFiUl` 99.9%
- `kyoshin/CMainMenu` — 3 unmatched in unit; pool/reloc: `advanceIdle__9CMainMenuFv`, `handleSubInput__9CMainMenuFv`, `initLayout__8CMainCurFv`, `moveMain__9CMainMenuFv`, `refreshFlags__9CMainMenuFv`, `setRootPaneTranslate__8CMainCurFPCQ34nw4r4math4VEC3`; ≥99%: `dispatchState__9CMainMenuFv` 99.95%
- `kyoshin/menu/CMenuBattlePlayerState` — 7 unmatched in unit; ≥99%: `__ct__22CMenuBattlePlayerStateFP4CScn` 99.97%, `Move__22CMenuBattlePlayerStateFv` 99.43%
- `kyoshin/menu/CMenuEnemyState` — 10 unmatched in unit; pool/reloc: `EneSt_RefreshNameColor__15CMenuEnemyStateFP14MenuEnemyPanel`, `EneSt_UpdatePanelHighlight__15CMenuEnemyStateFP14MenuEnemyPanel`, `Init__15CMenuEnemyStateFv`
- `kyoshin/menu/CMenuKeyAssign` — 4 unmatched in unit; ≥99%: `openKeyAssignPlayer__14CMenuKeyAssignFv` 99.37%
- `kyoshin/CMiniMap` — 16 unmatched in unit; pool/reloc: `InitGimmickTables__19CMiniMapGimmickDataFPvPQ34nw4r3lyt6Layoutf`, `Move__13CMenuMiniMap2Fv`, `OnFileEvent__8CMiniMapFP10CEventFile`, `TeardownMarkerPanes__8CMiniMapFv`; ≥99%: `__ct__12MiniMapTableFv` 99.81%
- `kyoshin/CQuestWindow` — 3 unmatched in unit; pool/reloc: `closeQuestWindow__12CQuestWindowFv`
- `kyoshin/CTagProcessor` — 7 unmatched in unit; pool/reloc: `CalcRect__Q227@unnamed@CTagProcessor_cpp@12CTagCodeRubyFPQ34nw4r2ut4RectUsPQ34nw4r2ut15PrintContext<w>`, `Process__Q227@unnamed@CTagProcessor_cpp@12CTagCodeRubyFUsPQ34nw4r2ut15PrintContext<w>`
- `kyoshin/CUICfManager` — 11 unmatched in unit; pool/reloc: `CUICfManager_dispatchFreeSlot`, `func_80133324__12CUICfManagerFiii`; ≥99%: `CUICfManager_sortSlotsByFlag` 99.57%, `CUICfManager_sortSlotList` 99.57%, `__ct__12CUICfManagerFP8CScnNw4rUl` 99.93%, `Init__12CUICfManagerFv` 99.54%, `OnFileEvent__12CUICfManagerFP10CEventFile` 99.91%, `FlagEvent1__12CUICfManagerFiii` 99.85%
- `kyoshin/code_80135FDC` **[HELD]** — 17 unmatched in unit; pool/reloc: `BuildSlotItemLists__Fi`, `SetLayoutSelfText__FPQ34nw4r3lyt4PanePCcP17CTagProcessorBase`, `Utf8ToWcsCopyFix__FPCcPUsUl`; ≥99%: `LayoutSetTextBoxText__FPQ34nw4r3lyt6LayoutPCcPCcP17CTagProcessorBase` 99.37%, `AccumPaneWorldPosB__FPQ34nw4r3lyt4Pane` 99.47%, `InitCol6LodTables__Fv` 99.78%
- `kyoshin/CUIWindowManager` **[HELD]** — 9 unmatched in unit; ≥99%: `__ct__16CUIWindowManagerFP4CScnUl` 99.91%
- `kyoshin/cf/CfBdat` **[HELD]** — 3 unmatched in unit; pool/reloc: `bdatLookupRes__FUlUl`, `bdatSetResRow__FUlUl`; ≥99%: `bdatPcPartsRes__FUlsUlUl` 99.88%
- `kyoshin/menu/CMenuGetItem` — 3 unmatched in unit; pool/reloc: `AppendEntry__12CMenuGetItemFii`
- `kyoshin/cf/object/CAIAction` — 6 unmatched in unit; ≥99%: `fetchAction__Q22cf9CAIActionFPQ22cf13CAIActionSlot` 99.04%, `tagDispatch__Q22cf9CAIActionFPQ22cf13CAIActionSlot` 99.24%, `installArts__Q22cf9CAIActionFUlUl` 99.72%
- `kyoshin/cf/CItem` **[HELD]** — 17 unmatched in unit; pool/reloc: `CItem_freeRec__FUlPsUl`, `CItem_slotCnt__FUl`, `rollThreeCol__9CItemFourFUlUlP12BdatFileDataUl`, `rollTwoColAlt__9CItemFourFUlUlP12BdatFileDataUl`, `rollTwoCol__9CItemFourFUlUlP12BdatFileDataUl`; ≥99%: `CItem_rebuildBoxTables__Fv` 99.75%
- `kyoshin/CCol6System` — 5 unmatched in unit; ≥99%: `Move__11CCol6SystemFv` 99.43%, `fillSlots__11CCol6SystemFl` 99.97%, `col6PadHandle` 99.98%, `col6SwitchBox` 99.98%, `col6WinScroll` 99.97%
- `kyoshin/cf/CTaskREvent` — 7 unmatched in unit; pool/reloc: `evtFillCharEntry`, `evtLookupCmdWord`, `evtLookupEntryWord`, `evtStartSeqFromPath`, `updateBusyDimming__Q22cf11CTaskREventFi`
- `kyoshin/cf/CTaskREvtSequence` — 10 unmatched in unit; pool/reloc: `SetupObjLists__Q22cf17CTaskREvtSequenceFv`, `checkRunGate__Q22cf12CREvtModelPcFv`
- `kyoshin/realtimeevt/CREvtModel` — 3 unmatched in unit; ≥99%: `applyHideParts__Q22cf10CREvtModelFPvP13CScnItemModeli` 99.06%
- `kyoshin/cf/object/CActorParam` — 10 unmatched in unit; pool/reloc: `CActorParam_UnkVirtualFunc6__Q22cf11CActorParamFi`, `CActorParam_applyStatusHeal__Q22cf11CActorParamFPQ22cf16CActorParam11Arg`, `CActorParam_updateHateEntries__Q22cf11CActorParamFf`; ≥99%: `CActorParam_copyAll__FPQ22cf11CActorParamPQ22cf11CActorParam` 99.72%
- `kyoshin/cf/CPartsChange` **[HELD]** — 15 unmatched in unit; pool/reloc: `CPartsChange_AverageGimmickOffsets__FPQ22ml5CVec3PCQ22ml5CVec3f`, `CPartsChange_ClearElemTimerForObj__FPQ22cf11CfObjectEne`, `ComputeSpawnPoseA__Q22cf11CfSpawnPoseFPQ22ml5CVec3`, `ComputeSpawnPoseB__Q22cf11CfSpawnPoseFPQ22ml5CVec3`, `ComputeSpawnPoseC__Q22cf11CfSpawnPoseFPQ22ml5CVec3`, `ComputeSpawnPoseD__Q22cf11CfSpawnPoseFPQ22ml5CVec3`, `ComputeSpawnPoseStaggered__Q22cf11CfSpawnPoseFPQ22ml5CVec3`, `ResolveSlotReplayIds__Q22cf11CfPartyInfoFv`; ≥99%: `ProbePartyCollisions__Q22cf11CfSpawnPoseFPQ22ml5CVec3` 99.62%, `ComputeSpawnPoseModulo__Q22cf11CfSpawnPoseFPQ22ml5CVec3` 99.69%
- `kyoshin/COccCulling` — 3 unmatched in unit; pool/reloc: `createHeap__11COccCullingFUli`, `func_801A1188__11COccCullingFP12CCullFrustum`, `isRayOccluded__11COccCullingFRCQ22ml5CVec3RCQ22ml5CVec3i`
- `kyoshin/menu/CMenuGetItemMulti` **[HELD]** — 7 unmatched in unit; pool/reloc: `ShowItemRank__17CMenuGetItemMultiFiP9CItemData`; ≥99%: `Init__17CMenuGetItemMultiFv` 99.24%, `RefreshList__17CMenuGetItemMultiFv` 99.37%, `FillRankSlots__17CMenuGetItemMultiFiP9CItemData` 99.77%, `HandlePad__17CMenuGetItemMultiFv` 99.94%
- `kyoshin/cf/CSuddenCommu` — 4 unmatched in unit; pool/reloc: `tallyParty__Q22cf12CSuddenCommuFv`, `tryStart__Q22cf12CSuddenCommuFiiPQ22cf13CfObjectActori`; ≥99%: `tickActive__Q22cf12CSuddenCommuFv` 99.14%
- `kyoshin/cf/CfSoundMan` — 7 unmatched in unit; pool/reloc: `playSoundSimple__Q22cf13CfSoundRecordFlUlff`, `setSoundPan__Q22cf13CfSoundRecordFUlf`, `setSoundVolume__Q22cf13CfSoundRecordFUlUlf`
- `kyoshin/CItemBoxGrid` **[HELD]** — 10 unmatched in unit; ≥99%: `InitItemDisplay__12CItemBoxGridFv` 99.61%
- `kyoshin/CItemBoxLine` **[HELD]** — 6 unmatched in unit; pool/reloc: `RefreshLineState__12CItemBoxLineFv`; ≥99%: `buildTabEntries__7CIBLTabFUcUsUc` 99.97%, `BuildPageData__12CItemBoxLineFUl` 99.36%
- `kyoshin/cf/CfGimmickObject` **[HELD]** — 3 unmatched in unit; ≥99%: `GimObjUpdateStepCountdowns__Q22cf15CfGimmickObjectFv` 99.68%, `GimObjApplyLodFrame__Q22cf15CfGimmickObjectFUcPC17CfGimmickLodFrame` 99.56%
- `kyoshin/makecrystal/CMCCrystalBox` — 10 unmatched in unit; pool/reloc: `showCrystalBoxStatus__13CMCCrystalBoxFv`; ≥99%: `stepCrystalBoxCursorNext__13CMCCrystalBoxFv` 99.1%
- `kyoshin/makecrystal/CModelDispMakeCrystal` — 16 unmatched in unit; pool/reloc: `ReleaseAnimObj__21CModelDispMakeCrystalFPUc`
- `kyoshin/menu/code_80231950` **[HELD]** — 7 unmatched in unit; pool/reloc: `getSelectedId__10SArts3042CFv`, `rebuildUI__21SArtsSub8022FA58ShortFv`
- `kyoshin/cf/CfNandManager` — 12 unmatched in unit; pool/reloc: `cbRenderBefore__Q22cf13CfNandManagerFP4CScn`
- `kyoshin/CFloorMap` — 19 unmatched in unit; ≥99%: `RebuildMarkers__15CFloorMapCursorFv` 99.96%, `ResolveMapPos__21CFloorMapMarkerLayoutFv` 99.46%, `PlaceMarkersB__21CFloorMapMarkerLayoutFv` 99.38%, `PlaceMarkersC__21CFloorMapMarkerLayoutFv` 99.38%, `PlaceMarkersD__21CFloorMapMarkerLayoutFv` 99.38%, `PlaceMarkers__21CFloorMapMarkerLayoutFv` 99.38%, `PlacePlayerMarker__21CFloorMapMarkerLayoutFv` 99.38%, `UpdateCursorMove__9CFloorMapFv` 99.13%, `UpdateWorldMap__9CFloorMapFv` 99.14%, `HandleMapDown__9CFloorMapFv` 99.27%, `NormalizeMapPos__9CFloorMapFv` 99.04%, `MoveToCursorRow__9CFloorMapFv` 99.06%, `OnFileEvent__9CFloorMapFP10CEventFile` 99.9%
- `kyoshin/CCollepedia` — 5 unmatched in unit; pool/reloc: `doFrameUpd__11CCollepediaFv`, `onConfirm__11CCollepediaFv`
- `kyoshin/CKizunagram` **[HELD]** — 10 unmatched in unit; pool/reloc: `placeKizMarker__11CKizunaLineFQ34nw4r4math4VEC3`, `refreshKizLineDisplay__11CKizunaInfoFUs`, `tickKizMarker__11CKizunaLineFv`; ≥99%: `lineCountUp__11CKizunaLineFv` 99.83%, `lineTickSelIn__11CKizunaLineFv` 99.69%, `lineTickSelOut__11CKizunaLineFv` 99.69%
- `kyoshin/CPassiveSkill` **[HELD]** — 9 unmatched in unit; pool/reloc: `refreshLearnGrid__Q22UI17CPassiveSkillLineFv`; ≥99%: `confirmAcquire__Q22UI17CPassiveSkillLineFv` 99.81%
- `kyoshin/cf/chain/CChain` — 9 unmatched in unit; pool/reloc: `NotifyStateChange__Q22cf6CChainFUl`, `TickChain__Q22cf6CChainFv`
- `kyoshin/cf/chain/CChainTimer` — 4 unmatched in unit; pool/reloc: `Tmr_ScanUsable__Q22cf11CChainStateFPQ22cf13CfObjectActori`, `Tmr_SetActive__Q22cf11CChainStateFi`
- `kyoshin/CEquipItemBox` **[HELD]** — 8 unmatched in unit; ≥99%: `handleEIBNamePane__13CEquipItemBoxFv` 99.52%
- `kyoshin/makecrystal/CMCGetItemBox` — 3 unmatched in unit; ≥99%: `OnFileEvent__13CMCGetItemBoxFP10CEventFile` 99.97%
- `kyoshin/cf/CfHikariItemManager` — 8 unmatched in unit; pool/reloc: `hikariInitRandomEntry__FP18CfHikariItemRecordPCQ22ml5CVec3Usf`

### monolib (39 units)

- `monolib/src/util/MemManager` — 6 unmatched in unit; pool/reloc: `__nw__FUlUli`, `__nwa__FUlUli`, `allocateImpl__Q33mtl10MemManager9MemRegionFPQ23mtl8MemBlockPvUli`, `allocate__Q33mtl10MemManager9MemRegionFPvUli`, `create_tail__Q23mtl10MemManagerFUlUlPCc`, `initialize__Q23mtl10MemManagerFv`
- `monolib/src/work/CWorkThread` — 6 unmatched in unit; pool/reloc: `enqueue__12CMsgParam<8>FUl`, `wkCheckTimeout__11CWorkThreadFUlbPCc`
- `monolib/src/core/CViewFrame` — 8 unmatched in unit; pool/reloc: `getFrame2ViewOffset__10CViewFrameCFv`, `render__10CViewFrameFP5CView`
- `monolib/src/core/CViewRoot` — 6 unmatched in unit; pool/reloc: `setCurrent__9CViewRootFP5CView`
- `monolib/src/device/CDeviceVI` — 3 unmatched in unit; ≥99%: `beginFrame__9CDeviceVIFv` 99.96%, `endFrame__9CDeviceVIFv` 99.02%
- `monolib/src/device/CGXCache` — 14 unmatched in unit; pool/reloc: `__ct__8CGXCacheFv`, `execGXCmd__8CGXCacheFUlPv`
- `monolib/src/device/CDeviceFileCri` — 5 unmatched in unit; pool/reloc: `beginRead__14CDeviceFileCriFv`, `getFileSize__14CDeviceFileCriFPCci`, `readChunk__14CDeviceFileCriFv`
- `monolib/src/device/CDeviceFontLayer` — 3 unmatched in unit; pool/reloc: `measureTextWidth__16CDeviceFontLayerFPCcUlf`
- `monolib/src/core/CException` — 5 unmatched in unit; ≥99%: `drawExceptionText__10CExceptionFPCc` 99.7%
- `monolib/src/lib/CLibHbmControl` — 3 unmatched in unit; pool/reloc: `wkRender__14CLibHbmControlFv`
- `monolib/src/lod/CLODCacheManagerS` — 4 unmatched in unit; pool/reloc: `lerpDistEntry__Q23LOD17CLODCacheManagerSFPQ23LOD17CLODCacheManagerS`
- `monolib/src/lod/UnkClass_8046368C` — 5 unmatched in unit; pool/reloc: `uploadLodMatrix__FllPA3_A4_Cf`
- `monolib/src/lod/code_804645CC` — 4 unmatched in unit; pool/reloc: `setupLodTev__Q23LOD17UnkClass_804645CCFPv`
- `monolib/src/lod/LODMemMan` **[HELD]** — 10 unmatched in unit; pool/reloc: `bindLodChildren__Q23LOD17UnkClass_8046D144FPCf`, `refreshPaletteBinding__Q23LOD17UnkClass_8046D144Fv`, `registerChildSlot__Q23LOD9LODG3dMgrFP6CLightPA4_Cfi`, `updateElementLod__Q23LOD17UnkClass_8046D144FP9LODElem20`
- `monolib/src/mpfsys/MPFDrawDisplayList` — 9 unmatched in unit; pool/reloc: `drawPlainList__Q26mpfsys18MPFDrawDisplayListFv`; ≥99%: `walkDrawCells__Q26mpfsys18MPFDrawDisplayListFv` 99.35%
- `monolib/src/mpfsys/MPFDrawBillLayTex` — 6 unmatched in unit; pool/reloc: `calcBillCorners__FP15MPFDrawBillDataP3Vec`
- `monolib/src/scn/UnkClass_8047E110` — 17 unmatched in unit; pool/reloc: `rebuildWalkBox__17UnkClass_8047E110FPCQ22ml5CVec3PCQ22ml5CVec3f`, `searchWalkGraph__17UnkClass_8047E110Fl`, `testPortalCrossing__17UnkClass_8047E110FPCQ22ml5CVec3llf`; ≥99%: `scanNeighbors__17UnkClass_8047E110FPC11ScnWalkNodell` 99.7%, `computeWalkDirection__17UnkClass_8047E110FPQ22ml5CVec3PCQ22ml5CVec3ll` 99.6%
- `monolib/src/scn/CScnItemModel` — 5 unmatched in unit; pool/reloc: `attachModel__13CScnItemModelFPQ34nw4r3g3d11ResFileData`, `coupleModel__13CScnItemModelFPQ34nw4r3g3d11ResFileData`, `markTree100000__13CScnItemModelFUl`, `markTree80000__13CScnItemModelFUl`
- `monolib/src/scn/CScnItemModelNw4r` — 11 unmatched in unit; pool/reloc: `ExecCallbackA__17CScnItemModelNw4rFPQ34nw4r3g3d12ChrAnmResultQ34nw4r3g3d6ResMdlPQ34nw4r3g3d16FuncObjCalcWorld`, `vfunc38__17CScnItemModelNw4rCFPCc`; ≥99%: `scnImN4CreateModel__FP4CScnPQ34nw4r3g3d11ResFileDataUl` 99.41%
- `monolib/src/scn/CScnMaruShadowNw4r` — 5 unmatched in unit; ≥99%: `MaruShadowBuildScaleTable` 99.98%
- `monolib/src/scn/CVirtualLightObj` — 6 unmatched in unit; pool/reloc: `init__9CLightEnvFv`
- `monolib/src/scn/CScn_80496B0C` — 8 unmatched in unit; pool/reloc: `IsComplete__12CScn80496B0CFv`, `StepBlendWeight__17CScnChild80496B0CFf`
- `monolib/src/scn/CScnCameraMan` — 5 unmatched in unit; pool/reloc: `getViewThread__13CScnCameraManFl`; ≥99%: `CamMan_ProjectToScreen__FPQ22ml5CVec3P14CScnItemCameraPQ34nw4r4math4VEC3` 99.57%, `CamMan_ComputeViewFalloff` 99.06%
- `monolib/src/scn/CScnItemCamera` — 5 unmatched in unit; pool/reloc: `setDist__14CScnItemCameraFf`; ≥99%: `ScnCamPointAt` 99.26%, `ScnCamFactory__FP4CScni` 99.14%
- `monolib/src/vm/yvm2` — 13 unmatched in unit; pool/reloc: `vmFuncFarSearch`, `vmc_getter`, `vmc_setter`, `vmc_switch`
- `monolib/src/coli/code_804A7878` — 36 unmatched in unit; pool/reloc: `ClipContactPoint__Q32ml4coli11CColiObjectFPCQ34nw4r4math4VEC3f`, `SweepBoxContact__Q32ml4coli11CColiObjectFPCQ34nw4r4math4VEC3PA4_CfPA4_Cf`, `TestCappedCone__Q32ml4coli11CColiObjectFv`, `TestCappedSphere__Q32ml4coli11CColiObjectFv`, `TestPartnerCone__Q32ml4coli11CColiObjectFv`, `TestPartnerRows__Q32ml4coli11CColiObjectFv`, `TestSphereCone__Q32ml4coli11CColiObjectFv`, `TestSphereOverlap__Q32ml4coli11CColiObjectFv`; ≥99%: `SweepSphereSegment__Q32ml4coli11CColiObjectFv` 99.46%, `SweepSphereCylinder__Q32ml4coli11CColiObjectFv` 99.3%, `SweepSphereBound__Q32ml4coli11CColiObjectFPCQ34nw4r4math4VEC3ff` 99.25%, `SweepSphereColumn__Q32ml4coli11CColiObjectFPCQ34nw4r4math5_VEC3ff` 99.2%
- `monolib/src/coli/CColiProc` — 3 unmatched in unit; pool/reloc: `Update__12CColiResCallFUl`
- `monolib/src/coli/code_804B2FF0` — 9 unmatched in unit; pool/reloc: `ColiFindNodePair__FP16CColiCapsuleNodePCcP17CScnItemModelNw4rPC8CNameRef`, `ColiSetEllipsoid__FP16CColiEllipsoidObP17CScnItemModelNw4rPC3Vec`, `ColiUpdateCapsule__FP16CColiCapsuleNodeP17CScnItemModelNw4rPC10CColiRigid`, `ColiUpdateMtxNode__FP12CColiMtxNodeP17CScnItemModelNw4rPC13CColiSphereOb`, `ColiXformEllipsoid__FP16CColiEllipsoidObP17CScnItemModelNw4rPC11CColiPosVec`
- `monolib/src/coli/CTaskColiManager` — 3 unmatched in unit; ≥99%: `walkReport__16CTaskColiManagerFPQ22ml5CVec3PQ22ml5CVec3PCQ22ml5CVec3PCQ22ml5CVec3` 99.17%
- `monolib/src/coli/code_804B59C8` — 19 unmatched in unit; pool/reloc: `regSeenListC2__15CColiMoverStateFPUsi`, `sampleCastRay__15CColiMoverStateFP10CColiMover`, `sampleGateRay__15CColiMoverStateFP10CColiMover`
- `monolib/src/coli/code_804BAE10` — 8 unmatched in unit; ≥99%: `ColiTestQueryRadius__FPC4Vec3PC4Vec3` 99.36%
- `monolib/src/scn/CScnEnvLgtCtrl` — 14 unmatched in unit; pool/reloc: `scnLgtFillTargetBack__26CScnEnvLgtCtrlLgtTypeEntryFP9CScnBlendi`, `scnLgtSampleGradHermite__22CScnEnvLgtCtrlWorkBlobFPC18CScnEnvLgtCtrlGrad`
- `monolib/src/effect/code_804C8718` — 8 unmatched in unit; pool/reloc: `EffRoot_AddSchedReq__10EffectRootFPvP4CScnUlUlUl`, `EffSys_PrepareFrame__10EffectRootFP4CScn`; ≥99%: `EffSys_Startup__10EffectRootFUlUl` 99.76%
- `monolib/src/effect/code_804CC2B8` — 5 unmatched in unit; ≥99%: `EffFxInitSceneFromSrc__FP11EffectScenePC7EffSrc3` 99.09%, `EffFxAccumSubObjDir__11EffectSceneFP3Vec` 99.35%, `EffFxSetupMatrixPair__11EffectSceneFPA3_A4_fPA3_A4_flP3VecPA3_A4_fP3Vec` 99.39%
- `monolib/src/effect/CETrail` — 5 unmatched in unit; ≥99%: `__ct__7CETrailFllP9CSchedulePUcPUcbP11EffectScene` 99.26%
- `monolib/src/core/code_804DEDA8` — 6 unmatched in unit; pool/reloc: `SchedItem_ClaimFree__FPvPvPv`; ≥99%: `SchedFx_ClaimConstruct__FP13ScheduleEntryP10CItemEntryP9CSchedulelUc` 99.43%, `SchedNode_ClaimActivate__FPC7EffSrc3` 99.42%
- `monolib/src/core/CSchedAnimItem` — 7 unmatched in unit; ≥99%: `RerollSlots__16CSchedAnimFrame2FPUc` 99.84%, `AdvanceColor8__16CSchedAnimFrame2FPUcfP9CSchedule` 99.71%, `UpdateSpline14__16CSchedAnimSplineFPUcfP9CSchedule` 99.86%, `AdvanceQuad__16CSchedAnimPosDirFPUcfP9CSchedule` 99.5%
- `monolib/src/scn/CMdlDynamics` — 11 unmatched in unit; ≥99%: `MdlDyn_NormalizeMtx__FPQ34nw4r4math5MTX34` 99.87%
- `monolib/src/core/code_804F0258` — 14 unmatched in unit; pool/reloc: `attach__14CAnimPlayerRefFP10IEffectAct`

### libraries (CriWare, RVL_SDK, nw4r) (18 units)

- `RVL_SDK/src/revolution/bte/hci/uusb_ppc` — 3 unmatched in unit; pool/reloc: `UUSB_Register`, `uusb_ReadBulkDataCB`, `uusb_ReadIntrDataCB`
- `RVL_SDK/src/revolution/kpad/KPAD` — 3 unmatched in unit; pool/reloc: `read_kpad_acc`
- `RVL_SDK/src/revolution/wpad/WPADHIDParser` — 7 unmatched in unit; pool/reloc: `__a1_21_user_data`, `__a1_22_ack`, `__a1_31_data_type`, `__a1_36_data_type`, `__a1_3e_data_type`, `__a1_3f_data_type`; ≥99%: `__a1_20_status_report` 99.9%, `__a1_35_data_type` 99.87%
- `RVL_SDK/src/revolution/wud/WUD` — 6 unmatched in unit; pool/reloc: `WUDiMoveTopOfDisconnectedSmpDevice`, `__wudInitDevInfo`, `__wudSecurityEventStackCallback`, `__wudStackCheckDeviceInfo`, `__wudSyncPrepareSearch`, `__wudSyncStoredDevInfoToNand`, `__wudSyncTryConnect`, `__wudVendorSpecificEventStackCallback`; ≥99%: `__wudSyncVirginStandard` 99.59%, `WUDiMoveTopOfDisconnectedStdDevice` 99.05%
- `CriWare/src/adx/adxt/adx_sjd` — 3 unmatched in unit; pool/reloc: `adxsjd_decode_prep`, `adxsjd_insert_proc`
- `CriWare/src/adx/adxt/adx_tlk` — 6 unmatched in unit; pool/reloc: `adxt_Destroy`, `adxt_GetTimeSfreq2`, `adxt_InsertSilence`
- `CriWare/src/adx/adxt/adx_bsc` — 3 unmatched in unit; pool/reloc: `ADXB_EvokeDecode`
- `CriWare/src/adx/cvfs/cri_cvfs` — 4 unmatched in unit; ≥99%: `cvFsSetDefDev` 99.5%
- `CriWare/src/adx/svm/svm` — 9 unmatched in unit; pool/reloc: `SVM_Unlock`; ≥99%: `SVM_Init` 99.74%
- `CriWare/src/adx/wiirna/ax_rna` — 4 unmatched in unit; pool/reloc: `AXRNA_SetOutPan`, `AXRNA_SetTransSw`
- `CriWare/src/adx/adxt/srcwii/adx_mwii` — 6 unmatched in unit; pool/reloc: `ADXM_ShutdownThrd`, `adxm_goto_mwidle_border`
- `CriWare/src/sofdec/mwply/mwsfdfrm` — 4 unmatched in unit; pool/reloc: `mwl_convFrmInfFromSFD`
- `CriWare/src/sofdec/sfdcore/mpv/mpv_umc` — 9 unmatched in unit; pool/reloc: `MPVUMC_PpicSkipped`
- `CriWare/src/sofdec/sfdcore/sfd/sfd_mps` — 5 unmatched in unit; pool/reloc: `criware_803C1490`, `sfmps_CopyUsrSj`, `sfmps_SetMpsHd`
- `CriWare/src/sofdec/sfdcore/sfd/sfd_mpv` — 15 unmatched in unit; pool/reloc: `sfmpv_GoDdelim`
- `CriWare/src/sofdec/sfdcore/sfd/sfd_tim` — 8 unmatched in unit; pool/reloc: `SFTIM_GetTimeSub`, `SFTIM_IsStagnant`
- `CriWare/src/sofdec/sfx/sfx_zmv` — 4 unmatched in unit; pool/reloc: `SFXZ_Create`
- `nw4r/src/ut/ut_PackedFont` — 4 unmatched in unit; pool/reloc: `AssignMemory__Q34nw4r2ut10PackedFontFPUcUlUlUlUl`, `CalcCopySize__Q34nw4r2ut10PackedFontFRCQ54nw4r2ut6detail15ArchiveFontBase18FontGlyphGroupsAcsPCcPi`, `GetGlyph__Q34nw4r2ut10PackedFontCFPQ34nw4r2ut5GlyphUs`; ≥99%: `ConstructOpAnalyzeGLGRPacked__Q34nw4r2ut10PackedFontFPQ54nw4r2ut6detail15ArchiveFontBase16ConstructContextPQ54nw4r2ut6detail15ArchiveFontBase18CachedStreamReader` 99.55%

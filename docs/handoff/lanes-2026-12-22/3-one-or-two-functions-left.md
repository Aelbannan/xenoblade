# Lane 3: finish the units with one or two functions left

**Goal:** match the last 165 functions in 117 units and promote each unit (669,260 bytes of code). A unit
counts only when it can be promoted. Snapshot: `51d11985f`, 2026-12-22.

## Setup

You work in your own git worktree and deliver patches. You do not land, commit, push or edit the main tree
(`/Users/ahmed/projects/xenoblade`). This lane runs beside two others, whose unit lists do not overlap with yours.

```bash
set -e
MAIN=/Users/ahmed/projects/xenoblade; LANE=lane3-last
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

1. **Start with the 45 units that have no other blocker listed.** Matching the function should be enough to promote them, though order and link are only
   checked after the flip. Each group below is sorted with these first, then by fewest and closest functions.
2. **Then units that also need data, extab or size work.** Do both parts together; the last function often owns the missing pool constants.
3. **Leave the low percentages for last** (below about 80%). Rewrite those from retail assembly on real types instead of tweaking them.

For each function:

- Read the retail assembly and check types, signatures, control flow and inlining **before** register allocation. A "register swap" at 97%
  is often a wrong type or a helper that should be a real member or template.
- Diagnose with the compiler oracle, `regalloc_explain.py` and `wii_iro_dump.py` (see `AGENTS.md`), then confirm with `hexdiff`.
- Check the unit's `✓` count after each change. Don't trade one match for another.

## Units (117)

To split this lane, give each worker one group and change `LANE` in the setup block.

### kyoshin (49 units)

- `kyoshin/CItemBoxInfo` **[HELD]** — `SetupDetail__12CItemBoxInfoFUlP9CItemDataUl` 99.96%; no other blocker found
- `kyoshin/cf/CfGimmickLock` **[HELD]** — `Refresh__Q22cf13CfGimmickLockFv` 99.88%; no other blocker found
- `kyoshin/cf/code_8016F2E0` **[HELD]** — `reloadInRange__FPCQ22ml5CVec3Uli` 99.84%; no other blocker found
- `kyoshin/cf/object/CfObjectModel` — `CfObject_snapMoveTarget__Q22cf8CfObjectFPCQ22ml5CVec3f` 99.71%; no other blocker found
- `kyoshin/cf/object/CfObjectColl` — `CollObjLerpVecPair__FPQ22ml5CVec3PQ22cf12CfObjectColl` 99.06%; no other blocker found
- `kyoshin/cf/CfResReloadImpl` — `runReloadDrive__Q22cf15CfResReloadImplFv` 98.11%; no other blocker found
- `kyoshin/cf/CfGimmickJump` **[HELD]** — `moveRiders__Q22cf13CfGimmickJumpFv` 99.36%, `runLift__Q22cf13CfGimmickJumpFv` 99.63%; no other blocker found
- `kyoshin/cf/CfGimmickElv` **[HELD]** — `closeShutters__Q22cf12CfGimmickElvFv` 99.62%, `moveLift__Q22cf12CfGimmickElvFv` 99.03%; no other blocker found
- `kyoshin/CPcKizunagram` **[HELD]** — `refreshRows__13CPcKizunagramFv` 99.39%, `OnFileEvent__13CPcKizunagramFP10CEventFile` 98.0%; no other blocker found
- `kyoshin/menu/CMenuUpdate` **[HELD]** — `RebindLayout__11CMenuUpdateFv` 99.9%; also data: extab
- `kyoshin/cf/voice/CCharVoiceMan` — `CCharVoiceMan_Tick__Fv` 99.89%; also data: .sdata2
- `kyoshin/menu/CMenuVision` — `driveVisionUpdate__Fi` 99.68%; also data: .data
- `kyoshin/cfsys/CfObjectImplTbox` — `tickState0__Q22cf16CfObjectImplTboxFv` 99.15%; also data: .rodata .sdata2
- `kyoshin/code_800AA008` — `Tok_ParseFile` 98.93%; also data: .data .rodata .sdata2
- `kyoshin/menu/CMenuBattleEnd` — `queueBattleEndEntry__FP14CMenuBattleEndUcUl` 98.87%; also data: extab; size over budget
- `kyoshin/menu/CMenuZeal` — `getZealResult__9CMenuZealFv` 98.62%; also data: .data .sbss
- `kyoshin/makecrystal/CMenuMakeCrystal` — `__as__16CMCrystalDispSubFRC16CMCrystalDispSub` 98.46%; also data: .data .sbss
- `kyoshin/menu/code_80272AD8` — `buildEntries__20CPlayAwardEntryArrayFv` 98.44%; also data: extab
- `kyoshin/cf/CTaskCulling` — `reloadOccFrustums__Q22cf12CTaskCullingFv` 98.43%; also data: .data .rodata .sdata extab
- `kyoshin/menu/CMenuKizunaTalk` — `OnFileEvent__15CMenuKizunaTalkFP10CEventFile` 92.77%; also data: extab
- `kyoshin/cf/object/CfObjectMap` — `updateEvents__Q22cf11CfObjectMapFv` 91.51%; also data: extab
- `kyoshin/realtimeevt/CREvtEffect` — `updateEffects__Q22cf11CREvtEffectFv` 82.55%; also data: .rodata .sdata
- `kyoshin/code_8025FB10` — `IdTable_SeekIndex__Fi` 82.44%; also data: extab
- `kyoshin/CSkipTimer` — `UpdateSlotFrame__10CSkipTimerFv` 82.19%; also data: extab; size over budget
- `kyoshin/cf/CfCamEvent` — `frameDriver__Q22cf10CfCamEventFv` 81.12%; also data: extab; size over budget
- `kyoshin/CQstLogList` — `OnFileEvent__11CQstLogListFP10CEventFile` 79.29%; also data: .data .bss .sbss extab
- `kyoshin/cf/CtrlEnemy` — `pickNearestEnemy__Q22cf9CtrlEnemyFv` 76.71%; also data: extab
- `kyoshin/CMapSel` — `__ct__7CMapSelFv` 73.97%; also data: .data .rodata extab; size over budget
- `kyoshin/cf/CArtsParam` — `checkArtsFull__FPQ22cf12CAttackParamPQ22cf13CfObjectActori` 73.04%; also data: .sdata2 extab
- `kyoshin/plugin/ocBdat` **[HELD]** — `decodeEntries__5CBdatFPv` 34.32%; also data: .data extab
- `kyoshin/makecrystal/CMakeCrystalWin` — `mkCrystalBuildWin__15CMakeCrystalWinFv` 0.44%; also data: .rodata .sdata2 extab
- `kyoshin/CUIErrMesWin` — `playVoice__10CErrMesSubFPQ22cf13CfObjectActorPQ22cf13CfObjectActorPv` 0.25%; also data: .data .rodata .sdata2 .sbss extab
- `kyoshin/cf/CfTFile` — `firstEntry3__Q22cf7CfTFileFv` 98.0%, `findEntryByKey__Q22cf7CfTFileFi` 95.0%; also data: .data .rodata .sdata
- `kyoshin/CSaveLoad` — `tickWindow__9CSaveLoadFv` 98.47%, `renderSlots__9CSaveLoadFv` 94.19%; also data: extab
- `kyoshin/realtimeevt/CREvtModelObj` — `stepLoad__Q22cf13CREvtModelObjFv` 93.3%, `stepSetup__Q22cf13CREvtModelObjFv` 98.05%; also data: .data .rodata .sdata extab; size over budget
- `kyoshin/CQstLogInfo` — `UpdateBandObjectives__11CQstLogInfoFPCcUlUc` 99.27%, `UpdateTypeObjectives__11CQstLogInfoFPCcUlUc` 92.64%; also data: .rodata extab; size over budget
- `kyoshin/cf/CtrlRemote` — `decideAction__Q22cf10CtrlRemoteFv` 89.86%, `menuBattleSweep__Q22cf10CtrlRemoteFv` 99.9%; also data: .data .sdata .sdata2 .bss .sbss extab
- `kyoshin/menu/CMenuLvUp` — `create__9CMenuLvUpFP8CProcessP4CScn` 94.61%, `registerAction__9CMenuLvUpFP9CMenuLvUpi` 88.33%; also data: .data .rodata extab
- `kyoshin/cf/CfObjectSelectorObj` — `runRequest__Q22cf19CfObjectSelectorObjFv` 98.14%, `frameUpdate__Q22cf20CfObjectSelectorDataFv` 87.86%; also data: .sdata .sbss extab
- `kyoshin/menu/parts/CModelDispEquip` — `__ct__15CModelDispEquipFUll` 86.86%, `BuildEquipModel__15CModelDispEquipFv` 98.35%; also data: .data .rodata .sdata .bss extab; size over budget
- `kyoshin/menu/code_80228DE4` — `Refresh__7QstDataFv` 86.72%, `Sort__7QstDataFUlUl` 91.97%; also size over budget
- `kyoshin/CTaskGame` — `moveStartMission__9CTaskGameFv` 85.94%, `cbRenderBefore__9CTaskGameFP4CScn` 97.35%; also data: .data .rodata .sdata2 .sbss extab; size over budget
- `kyoshin/cf/object/CBattleState` — `getTelopString__Fi` 85.17%, `CBattleState_isStatusActive__Q22cf12CBattleStateFUl` 99.93%; also data: extab
- `kyoshin/cf/CtrlMoveBase` — `updateMove__Q22cf12CtrlMoveBaseFPQ22ml5CVec3PCQ22ml5CVec3ii` 82.92%, `swayMove__Q22cf12CtrlMoveBaseFPQ22ml5CVec3` 97.11%; also data: .rodata extab; size over budget
- `kyoshin/makecrystal/CMCCrystalInfo` — `ShowItem__14CMCCrystalInfoFUsP9CItemData` 82.77%, `OnFileEvent__14CMCCrystalInfoFP10CEventFile` 99.97%; also data: extab
- `kyoshin/realtimeevt/CREvtCamera` — `REvtCam_ActivateTasks__Fi` 98.66%, `setupEvent__Q22cf11CREvtCameraFPQ34nw4r3g3d11ResFileDataP13EvtSeqCamBind` 80.83%; also data: .rodata extab; size over budget
- `kyoshin/cfsys/CfObjectImplEne` — `onBattleChange__Q22cf15CfObjectImplEneFv` 81.34%, `syncTargetArrow__Q22cf15CfObjectImplEneFi` 69.14%; also data: extab
- `kyoshin/code_801F3BE0` — `spawnAll__14CGimmickGlobalFv` 82.58%, `updateGlobal__14CGimmickGlobalFv` 0.4%; also data: .sdata2 extab
- `kyoshin/cf/object/CfObjectActor` — `Vision_CopyEngageActor__FPvPv` 0.13%, `Vision_CopyFxActor__FPvPv` 0.14%; also data: extab

### monolib (35 units)

- `monolib/src/device/CDeviceFontInfoExt` — `getCharGlyph__18CDeviceFontInfoExtFPCcPPvPUlPUlPUl` 99.92%; no other blocker found
- `monolib/src/math/CAttrTransform` — `update__Q22ml14CAttrTransformFv` 99.8%; no other blocker found
- `monolib/src/core/CScriptCode` — `splitSegments__11CScriptCodeFPUcPUc` 99.47%; no other blocker found
- `monolib/src/coli/code_804B06FC` — `SetMinMax__9CColiAabbFPCQ34nw4r4math4VEC3PCQ34nw4r4math4VEC3` 99.14%; no other blocker found
- `monolib/src/mpfsys/code_8047CA88` — `mpfQueryRadiusNodes__17UnkClass_8047CA88FPC17UnkParam_8047CA88` 94.02%; no other blocker found
- `monolib/src/effect/CETrailLight` — `Drive__12CETrailLightFPvlP17CETrailLightParamff` 89.95%; no other blocker found
- `monolib/src/scn/code_8049431C` — `copyRect__14ExtendedTexObjFPQ22ml5CRectUsUsUcUc` 89.74%; no other blocker found
- `monolib/src/math/CPlane` — `getCross__Q22ml6CPlaneFRQ22ml5CVec3RCQ22ml6CPlaneRCQ22ml5CVec3RCQ22ml5CVec3` 84.08%; no other blocker found
- `monolib/src/scn/CScnNw4r` — `getScnGroupChild__FP4CScnUl` 99.79%; also data: .data
- `monolib/src/device/CDevice` — `isColdStartReady__7CDeviceFv` 99.44%; also data: extab
- `monolib/src/work/CWorkSystemPack` — `registerArcFile` 99.05%; also data: extab
- `monolib/src/util/CPathUtil` — `getNoPathExtName__Q22ml9CPathUtilFRQ22ml10FixStr<64>PCc` 98.49%; also data: extab
- `monolib/src/scn/CScnItemPool` — `CScnItemPool_initNodeArray__FP19reslist<P8CScnItem>Uli` 97.33%; also data: extab
- `monolib/src/core/CPadManager` — `updatePadInputs__11CPadManagerFv` 89.77%; also data: extab
- `monolib/src/scn/CScnBloomBase` — `extractBright__13CScnBloomBaseFP14CScnTexWorkManPP14ExtendedTexObjiPQ22ml5CRectUl` 88.55%; also data: extab
- `monolib/src/scn/CScnBloomView` — `renderCached__13CScnBloomViewFv` 87.08%; also data: extab
- `monolib/src/scn/CScnItemId` — `create__10CScnItemIdFP4CScnPvPCc` 84.4%; also data: extab
- `monolib/src/scn/CScnBloom` — `drawFilter__9CScnBloomFP4CScn` 82.98%; also data: extab
- `monolib/src/scn/code_804BC9EC` — `render__14CScnColiHandleFPQ22ml6CMat34PQ22ml6CMat44` 82.56%; also data: extab
- `monolib/src/scn/CMdlMaterial` — `applyAmbientArray__12CMdlMaterialFv` 80.64%; also data: .data .sdata extab
- `monolib/src/core/CDesktop` — `wkStandbyLogin__8CDesktopFv` 79.02%; also data: .sdata2 extab; size over budget
- `monolib/src/coli/code_804B0924` — `ResolveMove__9CColiNodeFPQ34nw4r4math4VEC3PCQ34nw4r4math4VEC3PCQ34nw4r4math4VEC3` 48.0%; also data: .data extab
- `monolib/src/effect/code_804D854C` — `resolveEffectFog__Fv` 40.1%; also data: extab
- `monolib/src/core/CToken` — `matchKeyWords__6CTokenFPCcPCc` 0.23%; also data: .sdata2 extab
- `monolib/src/scn/CScnVirtualLight` — `initLights__16CScnVirtualLightFv` 98.58%, `initLights2__16CScnVirtualLightFv` 98.65%; also data: extab
- `monolib/src/device/CDeviceFont` — `wkUpdate__11CDeviceFontFv` 99.34%, `wkRender__11CDeviceFontFv` 97.85%; also data: .sdata2 extab; size over budget
- `monolib/src/scn/CScnRootNw4r` — `AttachQueued__12CScnRootNw4rFv` 97.85%, `ExecCallback_CALC_WORLD__12CScnRootNw4rFQ44nw4r3g3d6ScnObj6TimingPQ34nw4r3g3d6ScnObjUlPv` 99.78%; also data: extab
- `monolib/src/core/CPackItem` — `update__9CPackItemFv` 94.66%, `calculatePackFileHash__9CPackItemFPCc` 97.24%; also data: extab
- `monolib/src/scn/code_804BF59C` — `__ct__14CScnEnvLgtDataFv` 99.24%, `updateShape__14CScnEnvLgtDataFPCQ22ml5CVec3iif` 91.75%; also data: .sdata2 extab
- `monolib/src/lib/UnkClass_80460C34` — `ZlibInflateInit2__FP10z_stream_siPCci` 87.5%, `inflate_table__F10z_codetypePUsUiPP6z_codePUiPUs` 99.81%; also data: extab
- `monolib/src/effect/code_804D3F60` — `EffFxPushPalettePass__10EffectNodeFv` 86.37%, `EffFxPushPolyPass__10EffectNodeFv` 99.83%; also data: extab
- `monolib/src/core/CSchedule` — `LoadSlots__13CScheduleItemFP13ScheduleEntryP9CSchedule` 99.56%, `StepSlots__13CScheduleItemFf` 85.99%; also data: extab
- `monolib/src/core/CSplitFrame` — `getScissorRect1__11CSplitFrameFRQ22ml7CRect16PC11CSplitFrame` 88.79%, `getScissorRect2__11CSplitFrameFRQ22ml7CRect16PC11CSplitFrame` 71.78%; also size over budget
- `monolib/src/scn/CScnEnvLgtCtrlResList` — `scnLgtPushSlotBlend__21CScnEnvLgtCtrlResListFi` 40.37%, `scnLgtUpdateSceneLights__21CScnEnvLgtCtrlResListFv` 76.41%; also data: extab; size over budget
- `monolib/src/core/ScheduleList` — `SchedList_CreateList__Fi` 22.11%, `SchedList_ResetBoth__Fv` 21.18%; also data: extab

### libraries (CriWare, RVL_SDK, nw4r) (33 units)

- `RVL_SDK/src/revolution/cx/CXStreamingUncompression` **[HELD]** — `CXReadUncompLH` 99.9%; no other blocker found
- `CriWare/src/sofdec/mwply/mwsfdply` — `MWSFPLY_SetFlowLimit` 99.13%; no other blocker found
- `CriWare/src/sofdec/sfdcore/sfd/sfd_hds` — `SFHDS_SetHdr` 98.37%; no other blocker found
- `nw4r/src/math/math_arithmetic` — `FExp__Q34nw4r4math6detailFf` 98.29%; no other blocker found
- `nw4r/src/lyt/lyt_window` — `DrawFrame__Q34nw4r3lyt6WindowFRCQ34nw4r4math4VEC2RCQ44nw4r3lyt6Window5FrameRCQ34nw4r3lyt15WindowFrameSizeUc` 98.18%; no other blocker found
- `CriWare/src/adx/adxt/adx_inis` — `ADXT_Init` 95.59%; no other blocker found
- `RVL_SDK/src/revolution/gx/GXFrameBuf` — `GXAdjustForOverscan` 94.21%; no other blocker found
- `CriWare/src/sofdec/sfdcore/sfd/sfd_see` — `sfsee_ExecFinAnaly` 92.68%; no other blocker found
- `CriWare/src/adx/gcci/gcci` — `gcCiSetSctLen` 90.47%; no other blocker found
- `CriWare/src/adx/adxt/adx_baif` — `AIFF_GetInfo` 88.54%; no other blocker found
- `CriWare/src/sofdec/sfdcore/sfd/sfd_lib` **[HELD]** — `fn_803C3400` 88.0%; no other blocker found
- `CriWare/src/sofdec/sfdcore/dct/dct_ac` — `dct_ac_idct_sub` 84.85%; no other blocker found
- `CriWare/src/sofdec/sfdcore/sfd/sfd_tst` — `SFTST_Create` 99.92%, `sftst_CalcSub` 99.81%; no other blocker found
- `CriWare/src/sofdec/sfdcore/mpv/mpv_dec` — `MPVDEC_DecPpicMb` 99.78%, `MPVDEC_DecBpicMb` 99.8%; no other blocker found
- `CriWare/src/sofdec/sfdcore/sfd/sfd_ply` — `sfply_ExecOne` 98.75%, `SFD_Stop` 98.82%; no other blocker found
- `CriWare/src/sofdec/sfdcore/sfd/sfd_mpvf` — `SFMPVF_GetRead` 97.49%, `SFMPVF_AddRead` 98.54%; no other blocker found
- `RVL_SDK/src/revolution/gx/GXFifo` — `GXSetCPUFifo` 95.84%, `GXSetGPFifo` 97.11%; no other blocker found
- `CriWare/src/sofdec/sfdcore/sfh/sfh_ver2` — `VER2_IsSfdHeader` 99.17%, `VER2_AnlyHdrToolVer` 93.37%; no other blocker found
- `CriWare/src/sofdec/mwply/mwsfdcre` — `mwPlyCalcWorkCprmSfd` 97.44%, `mwsfcre_CreateSfd` 86.81%; no other blocker found
- `CriWare/src/sofdec/sfdcore/mpv/mpv_cmc` — `mpvcmc_InitMcOiTa` 88.05%, `MPVCMC_InitMcOiRt` 86.19%; no other blocker found
- `CriWare/src/adx/adxf/adx_fs` — `adxf_GetPtStat` 85.75%, `adxf_ReadNw32` 98.04%; no other blocker found
- `CriWare/src/adx/mfci/mfci` — `mfCiOpen` 98.33%, `mfCiSetSctLen` 72.27%; no other blocker found
- `RVL_SDK/src/revolution/gx/GXTexture` — `GXGetTexObjLODAll` 70.78%, `GXLoadTexObjPreLoaded` 80.63%; no other blocker found
- `RVL_SDK/src/revolution/axfx/AXFXReverbStdExp` — `AXFXReverbStdExpGetMemSize` 69.04%, `AXFXReverbStdExpCallback` 99.93%; no other blocker found
- `RVL_SDK/src/revolution/axfx/AXFXReverbStdExpDpl2` — `AXFXReverbStdExpGetMemSizeDpl2` 69.04%, `AXFXReverbStdExpCallbackDpl2` 99.93%; no other blocker found
- `CriWare/src/sofdec/sfdcore/mps/mps_lib` — `MPS_Init` 63.32%, `mpslib_InitHn` 87.59%; no other blocker found
- `CriWare/src/adx/adxt/adx_bau` — `AU_GetInfo` 94.84%, `ADXB_ExecOneAuUlaw` 50.31%; no other blocker found
- `CriWare/src/adx/adxt/adx_bwav` — `ADX_DecodeInfoWav` 98.26%, `ADXB_ExecOneWav16` 35.44%; no other blocker found
- `CriWare/src/sofdec/mwply/mwsfdlib` — `mwPlyInitSfdFx` 99.87%; also data: .data
- `RVL_SDK/src/revolution/wpad/WPAD` — `__wpadManageHandler` 99.71%; also data: .sdata
- `CriWare/src/adx/ahx/ahx_mflt_c` — `ahxsbf_mult_flt_ex` 84.54%; also size over budget
- `CriWare/src/sofdec/sfdcore/mpv/mpv_bdec` — `MPVBDEC_Init` 51.89%; also data: .bss
- `CriWare/src/sofdec/cft/srcgc/cftyp422_ppc` — `CFT_Ycc420plnToArgb8888Init` 52.51%, `CFT_Ycc420plnToY84C44` 72.9%; also data: .rodata

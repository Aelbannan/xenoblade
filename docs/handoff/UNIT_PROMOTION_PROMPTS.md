# Unit-promotion work prompts

Snapshot: 2026-12-18.  Scope: the 202 `NonMatching` units whose matched code is already
100% (`build/us/checkpoints/report_last.json` / current objects).  Categories overlap: one
unit can appear in several lists; fixing the root cause usually clears the co-blockers too.

Shared context for every prompt below (paste with the category prompt):

> You are working in the Xenoblade Chronicles decomp fork. Read `AGENTS.md`,
> `.agents/skills/xenoblade-decomp/SKILL.md`, `PLAN.md` §§2, 3, 17 and
> `docs/handoff/PLAN_TO_DONE.md` first. Work only in the files needed for the listed
> units. Use `.venv/bin/python3` (never system Python). No source-shape hacks, no
> `register`/asm outside §17.6, no new `UNIT_RULES` entries (frozen), no `objcopy`
> without an explicit output, no `--smt`/`--linked`/plain `run.py diff`. Verify with
> `hexdiff.py` (and the MWCC oracle for codegen questions), then land gated edits with
> `.venv/bin/python3 -m tools.coop.land check --task <ID>`. Do not regress other
> units. A unit is promoted by flipping its `configure.py` `Object(NonMatching, ...)`
> to `Object(Matching, ...)` only after its acceptance checks pass.

---

## 1. Genuine raw data-section mismatch (48 units)

**Goal:** make `run.py data diff <unit>` report `VERDICT: MATCH` on the RAW objects
(`build/us/obj/<unit>.o` vs `build/us/src/<unit>.o`) for every data section
(`.data`, `.rodata`, `.sdata`, `.sdata2`, `.bss`, `.sbss`, `.sbss2`).

**Diagnose:** `.venv/bin/python3 tools/coop/run.py data diff <unit>`; inspect the failing
section sizes/bytes/relocs. Recover the real data shape from retail (typed globals,
tables, vtables/RTTI, string literals, `extern` declarations for symbols owned by
another TU). Do not dump byte blobs, do not add `extern "C" lbl_eu_*` spellings, do not
add UNIT_RULES entries. Check `hexdiff.py <unit> --all` stays all `✓` and `run.py size
<unit>` passes. Re-check every unit that includes an edited header.

**Units (48):**
```
kyoshin/CArtsInfo.cpp
kyoshin/COption.cpp
kyoshin/CTimeLightGrp.cpp
kyoshin/CTitleAHelp.cpp
kyoshin/cf/CfPadTask.cpp
kyoshin/cf/CfResTboxImpl.cpp
kyoshin/cf/code_801C2C14.cpp
kyoshin/cf/object/CfObjectEff.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD.cpp
kyoshin/code_802B8A3C.cpp
kyoshin/makecrystal/CMCCrystalSupport.cpp
kyoshin/menu/CMenuBattleCommu.cpp
kyoshin/menu/CMenuBattleMode.cpp
kyoshin/menu/CMenuCollepedia.cpp
kyoshin/menu/CMenuFade.cpp
kyoshin/menu/CMenuGCItem.cpp
kyoshin/menu/CMenuGameClear.cpp
kyoshin/menu/CMenuItem.cpp
kyoshin/menu/CMenuItemExchange.cpp
kyoshin/menu/CMenuKizunaTalkList.cpp
kyoshin/menu/CMenuMapSelect.cpp
kyoshin/menu/CMenuMapSelectSC.cpp
kyoshin/menu/CMenuPTGauge.cpp
kyoshin/menu/CMenuPassiveSkill.cpp
kyoshin/menu/CMenuPlayAward.cpp
kyoshin/menu/CMenuSave.cpp
kyoshin/menu/CMenuShopBuy.cpp
kyoshin/menu/CMenuShopSell.cpp
kyoshin/menu/CMenuSkipTimer.cpp
kyoshin/menu/CMenuTutorial.cpp
kyoshin/menu/CMenuTutorialList.cpp
kyoshin/plugin/pluginBtl.cpp
kyoshin/plugin/pluginCam.cpp
kyoshin/realtimeevt/CREvtModelPc.cpp
monolib/src/core/CArcItem.cpp
monolib/src/device/CDeviceClock.cpp
monolib/src/effect/code_804DB938.cpp
monolib/src/math/CMat34.cpp
monolib/src/scn/CMdlAnmUV.cpp
monolib/src/scn/CScnEffectActNw4r.cpp
monolib/src/scn/CScnItemLight.cpp
monolib/src/scn/CScnUtilNw4r.cpp
nw4r/src/db/db_assert.cpp
nw4r/src/g3d/g3d_calcworld.cpp
nw4r/src/g3d/g3d_state.cpp
nw4r/src/g3d/res/g3d_resmat.cpp
nw4r/src/math/math_geometry.cpp
nw4r/src/snd/snd_Lfo.cpp
```

---

## 2. Raw data fails only under linked view (weak-dedup / data ownership, 63 units)

**Goal:** explain and eliminate the raw-vs-linked difference so `run.py data diff` matches
raw, or move ownership to the correct TU / `MatchingCodeOnly` under PLAN §17.7.
These units fail raw data comparison only because the source object emits extra weak
copies/sections that mwld discards (`tools/coop/lib/weak_dedup.py` `linked_view`
matches retail).  Do not add UNIT_RULES rules; if the data genuinely belongs to another
unit, follow §17.7 (code-only label) rather than silently labelling `Matching`.

**Diagnose:** compare `check_data_sections(retail, raw)` vs `(retail, linked_view)`;
list extra weak symbols/sections and their retail owner in `symbols.txt`/`splits.txt`;
fix duplicate weak definitions or move data ownership. Verify `run.py data diff`,
`run.py link-gate`, `hexdiff --all` and `run.py size`.

**Units (63):**
```
RVL_SDK/src/revolution/hbm/HBMBase.cpp
RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_pane.cpp
kyoshin/CExchangeWin.cpp
kyoshin/CItemBoxGridSubMenu.cpp
kyoshin/CNumSelect.cpp
kyoshin/CScrollBar.cpp
kyoshin/CSelShopWin.cpp
kyoshin/CSimpleEveTalkWin.cpp
kyoshin/CSortMenu.cpp
kyoshin/CSysWin.cpp
kyoshin/CSysWinBuff.cpp
kyoshin/CSysWinSave.cpp
kyoshin/CSysWinScenarioLog.cpp
kyoshin/CTitle.cpp
kyoshin/cf/CCharEffectEne.cpp
kyoshin/cf/CCharEffectNpc.cpp
kyoshin/cf/CCharEffectObj.cpp
kyoshin/cf/CCharEffectPc.cpp
kyoshin/cf/CTaskGameCf.cpp
kyoshin/cf/CfGimmickEne.cpp
kyoshin/cf/chain/CChainActorEne.cpp
kyoshin/cf/chain/CChainActorPc.cpp
kyoshin/cf/chain/CChainEffect.cpp
kyoshin/cf/object/CfObjectTbox.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD_EHP.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD_HAGE.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD_HP.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD_TENSION_UP.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD_VISION_TELL.cpp
kyoshin/help/CHelp_LandMark.cpp
kyoshin/help/CHelp_LearnArts.cpp
kyoshin/help/CHelp_Talk.cpp
kyoshin/help/CHelp_ToAttack.cpp
kyoshin/makecrystal/CMCCrystalList.cpp
kyoshin/menu/CMenuLandTelop.cpp
kyoshin/menu/CMenuSelectShop.cpp
kyoshin/plugin/pluginUi.cpp
kyoshin/realtimeevt/CREvtModelMap.cpp
monolib/src/device/CDeviceFileJob.cpp
monolib/src/device/CDeviceFileJobReadDvd.cpp
monolib/src/device/CDeviceRemotePad.cpp
monolib/src/scn/CScnItemAnim.cpp
monolib/src/scn/CVirtualLightDir.cpp
monolib/src/util/CChildListNode.cpp
monolib/src/work/CWorkRoot.cpp
monolib/src/work/CWorkSystem.cpp
nw4r/src/g3d/g3d_anmchr.cpp
nw4r/src/g3d/g3d_anmscn.cpp
nw4r/src/g3d/g3d_anmtexpat.cpp
nw4r/src/g3d/g3d_anmtexsrt.cpp
nw4r/src/g3d/g3d_scnroot.cpp
nw4r/src/lyt/lyt_animation.cpp
nw4r/src/lyt/lyt_pane.cpp
nw4r/src/snd/snd_FxDelayDpl2.cpp
nw4r/src/snd/snd_FxReverbStdDpl2.cpp
nw4r/src/snd/snd_MemorySoundArchive.cpp
nw4r/src/snd/snd_MidiSeqPlayer.cpp
nw4r/src/snd/snd_SeqPlayer.cpp
nw4r/src/snd/snd_SoundArchivePlayer.cpp
nw4r/src/snd/snd_StrmPlayer.cpp
nw4r/src/snd/snd_Voice.cpp
nw4r/src/snd/snd_WsdPlayer.cpp
```

---

## 3. `extab` / `extabindex` mismatch (24 units)

**Goal:** make `run.py data diff <unit>` exception-table verdict `MATCH` (reloc-aware
`check_extab_sections`) and `run.py extab-gate --verbose` clean.

**Diagnose:** `run.py data diff <unit>` prints per-function extab diffs; inspect cleanup
actions, destructor/`operator delete` signatures, base classes gaining/losing non-trivial
dtors, and exception-helper linkage.  Check `hexdiff <unit> --all` stays all `✓`.
Do not paper over with pragmas/noinline; fix the source shape/class hierarchy.

**Units (24):**
```
kyoshin/CArtsInfo.cpp
kyoshin/CGame.cpp
kyoshin/CSimpleEveTalkWin.cpp
kyoshin/CSysWinSave.cpp
kyoshin/CTimeLightGrp.cpp
kyoshin/CTitle.cpp
kyoshin/cf/CfPadTask.cpp
kyoshin/cf/chain/CChainEffect.cpp
kyoshin/cf/object/CfObjectEff.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.cpp
kyoshin/code_8028130C.cpp
kyoshin/makecrystal/CMCCrystalList.cpp
kyoshin/menu/CMenuCollepedia.cpp
kyoshin/menu/CMenuFade.cpp
kyoshin/menu/CMenuGCItem.cpp
kyoshin/menu/CMenuLandTelop.cpp
kyoshin/menu/CMenuMapSelectSC.cpp
kyoshin/menu/CMenuPTGauge.cpp
kyoshin/menu/CMenuSelectShop.cpp
kyoshin/plugin/pluginUi.cpp
kyoshin/realtimeevt/CREvtModelMap.cpp
monolib/src/effect/code_804DB938.cpp
monolib/src/scn/CScnFadeMan.cpp
monolib/src/work/CWorkRoot.cpp
```

---

## 4. `.text` function-order mismatch (58 units)

**Goal:** make `.text` function order match retail (`order_diffs == 0`), so
`run.py text-order-gate` stays green when the unit becomes completed.

**Diagnose:** `.venv/bin/python3 tools/coop/run.py text-order-gate --verbose` (or compare
retail/decomp `STT_FUNC` order); fix definition order, deferred weak/inline function
order, or TU boundaries/flags so the emitted order matches retail.  Re-run
`hexdiff <unit> --all` after every reorder (words/sizes can shift).

**Units (58):**
```
CriWare/src/sofdec/sfdcore/sfd/sfd_pl2.c
RVL_SDK/src/revolution/hbm/HBMBase.cpp
RVL_SDK/src/revolution/os/OSExec.c
kyoshin/CArtsInfo.cpp
kyoshin/CGame.cpp
kyoshin/CSimpleEveTalkWin.cpp
kyoshin/CSysWin.cpp
kyoshin/CSysWinBuff.cpp
kyoshin/CSysWinSave.cpp
kyoshin/CTitle.cpp
kyoshin/cf/CPcEffect07.cpp
kyoshin/cf/CfPadTask.cpp
kyoshin/cf/chain/CChainEffect.cpp
kyoshin/cf/object/CfObjectEff.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_MAIN.cpp
kyoshin/code_8028130C.cpp
kyoshin/help/CHelp_LearnArts.cpp
kyoshin/makecrystal/CMCCrystalList.cpp
kyoshin/menu/CMenuCollepedia.cpp
kyoshin/menu/CMenuFade.cpp
kyoshin/menu/CMenuGCItem.cpp
kyoshin/menu/CMenuGameClear.cpp
kyoshin/menu/CMenuLandTelop.cpp
kyoshin/menu/CMenuPTGauge.cpp
kyoshin/menu/CMenuPassiveSkill.cpp
kyoshin/menu/CMenuSelectShop.cpp
kyoshin/menu/CMenuSkipTimer.cpp
kyoshin/plugin/pluginUi.cpp
monolib/src/effect/code_804DB938.cpp
monolib/src/scn/CMdlAnmUV.cpp
monolib/src/scn/CScnItemAnim.cpp
monolib/src/work/CWorkRoot.cpp
nw4r/src/g3d/g3d_anmchr.cpp
nw4r/src/g3d/g3d_anmclr.cpp
nw4r/src/g3d/g3d_anmscn.cpp
nw4r/src/g3d/g3d_anmtexpat.cpp
nw4r/src/g3d/g3d_anmtexsrt.cpp
nw4r/src/g3d/g3d_scnmdl.cpp
nw4r/src/g3d/g3d_scnmdlexpand.cpp
nw4r/src/g3d/g3d_scnproc.cpp
nw4r/src/g3d/g3d_scnroot.cpp
nw4r/src/g3d/res/g3d_restev.cpp
nw4r/src/lyt/lyt_material.cpp
nw4r/src/lyt/lyt_textBox.cpp
nw4r/src/math/math_geometry.cpp
nw4r/src/snd/snd_AxVoice.cpp
nw4r/src/snd/snd_BasicPlayer.cpp
nw4r/src/snd/snd_BasicSound.cpp
nw4r/src/snd/snd_MemorySoundArchive.cpp
nw4r/src/snd/snd_MidiSeqPlayer.cpp
nw4r/src/snd/snd_MmlSeqTrack.cpp
nw4r/src/snd/snd_SeqPlayer.cpp
nw4r/src/snd/snd_SeqSound.cpp
nw4r/src/snd/snd_SoundArchivePlayer.cpp
nw4r/src/snd/snd_SoundPlayer.cpp
nw4r/src/snd/snd_StrmSound.cpp
nw4r/src/snd/snd_Voice.cpp
nw4r/src/snd/snd_WaveSound.cpp
```

---

## 5. Link-symbol frontier (30 units)

**Goal:** flipping the unit to `Matching` must not add missing or multiply-defined
symbols in the link (`run.py link-gate` baseline must not regress).

**Diagnose:** compare the retail split object (`build/us/obj/<unit>.o`) with the source
object (`build/us/src/<unit>.o`): global definitions dropped/localized, renamed symbols
still referenced by other objects, missing labels referenced from shared asm.  Fix
linkage/names/ownership at source level; never add object postprocess rules.  Verify
with a temp `.rsp` swap (`mwldeppc` output diff) or `run.py link-gate` after flipping.

**Units (30):**
```
RVL_SDK/src/revolution/hbm/HBMBase.cpp
kyoshin/CArtsInfo.cpp
kyoshin/CTimeLightGrp.cpp
kyoshin/CTitleAHelp.cpp
kyoshin/cf/CfPadTask.cpp
kyoshin/cf/code_801C2C14.cpp
kyoshin/cf/object/CfObjectEff.cpp
kyoshin/help/CHelp_LandMark.cpp
kyoshin/makecrystal/CMCCrystalSupport.cpp
kyoshin/menu/CMenuBattleMode.cpp
kyoshin/menu/CMenuGameClear.cpp
kyoshin/menu/CMenuItemExchange.cpp
kyoshin/menu/CMenuPTGauge.cpp
kyoshin/menu/CMenuPlayAward.cpp
kyoshin/menu/CMenuTutorialList.cpp
kyoshin/plugin/pluginBtl.cpp
kyoshin/plugin/pluginCam.cpp
monolib/src/device/CDeviceClock.cpp
monolib/src/device/CDeviceFileJobReadDvd.cpp
monolib/src/effect/code_804DB938.cpp
monolib/src/scn/CScnItemLight.cpp
nw4r/src/g3d/g3d_anmchr.cpp
nw4r/src/g3d/g3d_anmclr.cpp
nw4r/src/g3d/g3d_anmtexpat.cpp
nw4r/src/g3d/g3d_anmtexsrt.cpp
nw4r/src/lyt/lyt_material.cpp
nw4r/src/snd/snd_AxManager.cpp
nw4r/src/snd/snd_MemorySoundArchive.cpp
nw4r/src/snd/snd_SeqPlayer.cpp
nw4r/src/snd/snd_SoundArchivePlayer.cpp
```

---

## 6. Registry targets not accepted (25 units)

**Goal:** every function target owned by these units reaches `FULL_MATCH` or
`EQUIVALENT_MATCH` in `tools/coop/targets.json` through the normal acceptance path
(`hexdiff` clean then `run.py cycle <id> --hypothesis ...`; witness runs by default,
no `--smt`).

**Diagnose:** `.venv/bin/python3 tools/coop/run.py targets show/status` and
`hexdiff <unit> --all`; find unaccepted targets and close their residual (or correct
the registry row/unit mapping if stale). Do not bulk-edit targets.json; acceptance must
be proof-backed.

**Units (25):**
```
CriWare/src/sofdec/sfdcore/sfd/sfd_pl2.c
kyoshin/CArtsInfo.cpp
kyoshin/CSysWinScenarioLog.cpp
kyoshin/CTimeLightGrp.cpp
kyoshin/CTitleAHelp.cpp
kyoshin/cf/CCharEffectNpc.cpp
kyoshin/cf/CCharEffectObj.cpp
kyoshin/cf/CCharEffectPc.cpp
kyoshin/cf/CfGimmickEne.cpp
kyoshin/cf/chain/CChainActorPc.cpp
kyoshin/cf/code_801C2C14.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD.cpp
kyoshin/code_802B8A3C.cpp
kyoshin/makecrystal/CMCCrystalSupport.cpp
kyoshin/menu/CMenuBattleCommu.cpp
kyoshin/menu/CMenuLandTelop.cpp
kyoshin/menu/CMenuPTGauge.cpp
kyoshin/plugin/pluginBtl.cpp
kyoshin/realtimeevt/CREvtModelMap.cpp
kyoshin/realtimeevt/CREvtModelPc.cpp
monolib/src/coli/code_804A6C60.cpp
monolib/src/scn/CMdlAnmUV.cpp
monolib/src/scn/CScnUtilNw4r.cpp
nw4r/src/snd/snd_SoundArchivePlayer.cpp
nw4r/src/snd/snd_StrmPlayer.cpp
```

---

## 7. Objdiff 100% but hexdiff not byte-full (`◇` / `?`, 16 units)

**Goal:** make every function in the unit hexdiff `✓` (byte+reloc proof), not merely
objdiff 100%.  These units have at least one `◇` (linked-address/reloc mismatch) or `?`
(unpaired name/linkage) mark in `hexdiff --all`.

**Diagnose:** `.venv/bin/python3 tools/coop/hexdiff.py <unit> --all --no-build`; pick
the `◇`/`?` symbols and fix relocation target names/section labels/linkage at source
level (do not chase reloc-name drift with forbidden spellings or object rewrites).
Verify `hexdiff --all` all `✓`, then `cycle` for acceptance as needed.

**Units (16):**
```
kyoshin/CSysWinScenarioLog.cpp
kyoshin/CTimeLightGrp.cpp
kyoshin/cf/CfPadTask.cpp
kyoshin/cf/voice/cvsys/CVS_THREAD.cpp
kyoshin/plugin/pluginBtl.cpp
kyoshin/plugin/pluginCam.cpp
kyoshin/realtimeevt/CREvtModelPc.cpp
monolib/src/effect/code_804DB938.cpp
monolib/src/math/CMat34.cpp
monolib/src/scn/CMdlAnmUV.cpp
monolib/src/scn/CScnEffectActNw4r.cpp
monolib/src/scn/CScnUtilNw4r.cpp
nw4r/src/db/db_assert.cpp
nw4r/src/g3d/res/g3d_resmat.cpp
nw4r/src/math/math_geometry.cpp
nw4r/src/snd/snd_SoundPlayer.cpp
```

---

## 8. Split `.text` over budget (5 units)

**Goal:** `.venv/bin/python3 tools/coop/run.py size <unit>` PASS (decomp `.text` ≤
retail `splits.txt` budget), without losing any `✓` function.

**Diagnose:** `run.py size` shows over-by bytes and linked-view exclusions; inspect
inlining/deferred weak stubs/function alignment/TU flags, trim real source shape
(unreferenced non-retail helpers, wrong out-of-line/inline decisions, extra thunks).
Check `hexdiff --all` after each change.

**Units (5):**
```
kyoshin/CSysWinScenarioLog.cpp
kyoshin/CTitleAHelp.cpp
monolib/src/work/CWorkRoot.cpp
monolib/src/work/CWorkSystem.cpp
nw4r/src/snd/snd_SoundPlayer.cpp
```

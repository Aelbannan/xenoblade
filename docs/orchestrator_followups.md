# Orchestrator follow-ups (tracked; /tmp/xb is wiped on reboot)

Reviewers append here; the orchestrator never edits source for these.

## Mechanical / data
- 113 arity-drift candidates from `tools/coop/census_fixes.py sigs`: triage as `callee-signature` tasks.
- Forced-section padding (data-reconstruction debt): CPartsChange .sdata/.sdata2 tails, code_800C17DC gap_11, LODMemMan gap_09.
- gpCullingFrustum .sbss: US gives it to g3d_scnroot, JP to g3d_scnobj. Ambiguous; needs evidence before moving.
- Split UNIT_RULES keys by path (nw4r/nw4hbm share basename keys).
- Pre-existing debt under the new ban counters: scalar_ptr_alias 84, cast_addr_alias 77, addr_extern 25, single_use_inline 109.
- (WC2 planner) The cleanup census (`docs/evidence/cleanup/cleanup_plan.json`) reports placeholder-`Fv` members as "member declared=YES (exact sig)" because it compares only mangled names. 62 of the 80 WC2 rows were false positives of this kind. The selector should skip a symbol when its extern decl has more params than the mangled name, or when a non-static member is called with no object. Still open as of WMG1 (2026-12-15): 47 of 50 rows were false positives again, mostly this pattern, plus vtable/RTTI labels and ctor/dtor-on-raw-storage hits.
- (WC2 planner) `MenuTutorialIsCreated` decl conflict: CSysWinBuff.hpp:41 says `s32`, CUICfManager.hpp:56 says `u32`. Reconcile both to the definition's type (CMenuTutorial.cpp). That unblocks the `CSysWinBuff::getInstance()` cleanups (WC1-06, WC2-24).
- (WP2 planner) The S3 ptr_arith plan generator has two problems. (1) It reports every paired header as "0 TUs"; the real includer counts are much higher (CDeviceVI.hpp 97, CPadManager.hpp 41, CMainMenu.hpp 21). (2) It counts original idioms as debt: bump-allocator arithmetic (`(u8*)cur + end`, `hdr + off`, `buf + used`) and file-offset resolution (`base + hdr->off`, bdat column offsets). Excluding these would have removed 7 of the WP1+WP2 rows (WP1-08/29, WP2-16/25/26/27/33). Fix: compute includer counts the same way `hub_includer_threshold` does, and add those two patterns to the census suppressions.
- (WV1 planner) The S4 void* plan generator (`voidptr_plan.json`) has two problems. (1) It attributes forward declarations and data definitions that follow a function to that function's line span: the CActParamData ~dtor gets "156 hits" from other-TU decls, and CfBdat gets its spXxxFileData statics. (2) It counts original void* as debt: SDK APIs (nw4r g3d_cpu/ut_LockedCache), file-event callbacks (main.cpp On*FileLoaded), raw bdat/resource blobs (CfBdat, CRsrcData), and params of C++-mangled cross-TU functions whose symbols.txt mangle has `Pv`. Fix: count only hits inside function bodies and signatures, and suppress SDK units, callback signatures and mangled `Pv` params.
- (WV3 planner) The S4 void* census is used up for cheap waves. Only 2 of WV3's 60 rows were honestly cleanable (WV2 had 17/71). Two kinds of residue are left, and both need a single owner. (a) extern "C" helpers whose decls live in hub or other-TU headers: the CActParamAnim vec helpers are declared in 6 headers, and ArtsSelect_* in code_801862C0.hpp/ocUnit.hpp. (b) `Pv`-mangled fake-named free functions, which need rename_syms.py. Fix the generator (WV1 note) and do (a)/(b) in unit lanes before planning a WV4.
- (WM6 planner) `memberize_plan.json` repeats the span false positives (6 dtor-line hits in WM6) and also scores `asm` function bodies: register operands or `register` params count as `self` (g3d_calcview GetModelLocalAxisY2/3, CKizunagram kizAddVec3/kizScaleVec3). Skip `asm` definitions in the census.
- (WF1 planner) `wave select` emits stale rows: 8 of the 40 WF1 rows were already ✓ or renamed (sinit_800A9F40 → `__sinit_\code_800A75FC_cpp`, ChainTmr_Start_DE44 and CfObjectMove_attachEffectSlot remangled, runVisionIdleWindows made a member, CPassiveSkillInfo_copy folded). Fix: before emitting a row, refresh `build/us/report_baseline.json` and resolve each symbol through the targets.json `function` pairing (as hexdiff's `[paired: …]` does).

- (W2 planner) String-pool order debt: CFloorMap (FloorMap_FindFloorRow +0x84: retail +346 vs decomp +28), CEquipItemBox (refreshEIBItemList 703 vs 233), CKizunagram (tickKizMarker 164 vs 72) — literal order/missing literals in those TUs.
- (W2 planner) MPV_Finish: retail `dcbi` but decomp uses `__dcbz` intrinsic — semantically wrong instruction; needs the original cache-op idiom decided (not a worker task).
- (W2 planner) CLOSED uusb_ppc (BTE): not GC/3.0a5.2 and not `-func_align 4`; see "Compiler version and flag checks that came back negative" below.
- (W2 reviewer) Ctor mangling vs call-site width: `create__17CMenuTutorialList` passes `choice` with no clrlwi but the ctor symbol mangles `Us` (W2-11, 98.1%); `QstCnt_GetOrCreate` passes u16 without extsh but the ctor symbol `__ct__11CMenuQstCntFP4CScnssUcUcUc` mangles `ss` (W2-22; a u16 ctor gives 100% with unchanged ctor bytes). Decide whether these mangled names come from retail or were guessed; if guessed, fix the symbols.txt mangle (prestep) and retype the ctors.
- (W2 reviewer) Float-pool literals: CVirtualLightObj initLightEnv (W2-14) and CMenuArtsSelect checkArtUsable (W2-20) only reach retail's float relocs through `lbl_eu_8066AAA8`/`8066AA98`/`80666F44` externs. Literal pooling/.sdata2 ownership problem; check the splits instead of swapping literals for labels.
- (W2 reviewer) checkArtUsable 100% needs an inlined u8 1..24 battle-phase range predicate that CfObjectPc::CActorParam_UnkVirtualFunc88 shares. Header design: add a real shared inline (cf/kyoshin header, with name-guess) used by both TUs, then retry W2-20.
- (W2 reviewer) EvtSeqGetCounter100: the definition (CTaskREvtSequence.cpp) and CREvtModelMap.cpp/CPcEffect07 say u32; CREvtMovie.hpp, CTaskREvent, CGame and CREvtEffect.hpp (after W2-19) say int. Canonicalise to int in EvtSeqApi.hpp and remove the local re-declarations; the linkage is also mixed (C++ in EvtSeqApi.hpp, extern "C" in the realtimeevt headers).

- (W3 reviewer) ut_PackedFont StreamingConstruct (W3-08): its switch jumptable is `jumptable_eu_8056B050`, which the split gives to ut_ResFontBase.cpp; move it to ut_PackedFont's .rodata/.data range (split fix), then re-check the retry patch.
- (W3 reviewer) WPADHIDParser .bss 0x805DDB80..0x805DDC00 is owned by this TU (splits.txt) but the source only externs `_wpadCalibrationX[5][4]`; retail has five 0x10 objects (_wpadCalibrationX/Y, _wpadCenterX/Y, _wpadRolag) plus _wpadExtRawData. Sent to W3-14 retry-ds; if the retry fails, do it as a data-reconstruction task.
- (W3 reviewer) bdatResolveItem itemId width (W3-05 held): retail func_8009E120 narrows arg 2 (clrlwi) before the tail call. Try `u16 itemId` on the CfBdat.cpp definition (check its body still matches, plus the CItem/CMenuGameClear callers), then make CtrlObjectParam.hpp agree and drop the DECOMP_PPC_RLWINM escape. callee-signature task.
- (W3 reviewer) CViewFrame `getFrame2ViewRect__10CViewFrameFR7CRect16PC10CViewFrame` is defined as an extern "C" free function with 3 args under a pre-mangled name (the mangle uses a global ::CRect16, not ml::CRect16). Decide the real declaration: a member with this=r3? CRect16 in the global namespace? Then fix symbols.txt or the class.
- (W3r reviewer) scnLgtFillLightVec4 (W3-27, held twice): retail computes z, y, x and then stores x, y, z. That is the right-to-left argument order of an inlined constructor. Header design: give CScnEnvLgtCtrlLgtVec3f a real (x, y, z) constructor or operator*, or retype it to ml::CVec3 with evidence, then retry. Keep the `const CScnEnvLgtCtrlLgtParamEntry* ctl` part of the held patch: it is plausible and removes 2 structural diffs.

- (W4 reviewer) MPSDEC_DecHdMpeg1 (W4-17, dropped): retail's high-word-first pair loads need pair-typed/reordered MPS_SYSHDR members in mps_types.h, which was outside the worker's file set. Header task: retype those members with evidence, then retry.
- (W4 reviewer) ScheduleList::add (W4-20, landed): the tail is reslist::push_back copied inline. Check whether a plain `mRes.push_back(p)` also gives 100% (const T& might force `p` onto the stack). If it does, use the call.
- (W4 reviewer) UnkClass_80466348.cpp: `u8ToF_a638`/`s32ToF_a628` (lines 120-121) are invented trivial cast inlines. W4-18 replaced them in setAmbColorWithAlpha2 with direct casts and reached 100%. Sweep the other call sites (lines ~641-677) the same way and drop the helpers if every function stays ✓.
- (W4 reviewer) code_804A6C60 ColiInitFlatSegment (W4-24, held addr-extern): retail reaches SDA2 1.0f/0.0f at lbl_eu_8066AE3C/8066AE44 through sda21 relocs. Check .sdata2 ownership for this TU (split) so plain literals pool to those addresses.
- (W4 reviewer) code_800B06A4.hpp:1894 `__ct__cf_CfHikariItemManager` alias is unused after W4-07 lands; delete it, together with the matching ctx.c line on regen.

- (W5 reviewer) isMCGetItemBoxActive (CMCGetItemBox.hpp:131 / .cpp:494) returns `int` in retail, not `u8`: the 5-65 ds probe with `int` on the declaration, definition and parent reached 100% for CheckReady, the callee and the caller. Callee-signature prestep, then re-run 5-65 (CModelDispMakeCrystal).
- (W5 reviewer) CfObject slot +0x88 / CfObject_pushRefreshValue (5-72, BLOCKED): declaring it `void` byte-matches, but MWCC rejects the override while CfObject.hpp:45 / CfObjectMove.hpp:435 say `void*`, and the CfObjectMove body needs `return this`. Header design: check whether these are really the same vtable slot / the same virtual before retyping the chain.
- (W5 reviewer) CVS_THREAD_HP (5-17): retail's triple-copy PTMF idiom reaches 95.1% only through the data at lbl_eu_80539C04. Find that object's owner and real symbol (split/data), then retry.
- (W5 reviewer) Unit compiler/flags question: mpv_err (5-22: Wii/1.1 fixes the stw/cmpi order) and CfResReloadImpl (5-33: Wii/1.1 or -O3 give retail store order, GC/3.0a5.2 -O4,p always swaps). Check these units' compiler version/flags against their neighbours, together with the W4 MPVDEC_CheckVersion note.
- (W5 reviewer) MPV_SkipFrmSj (5-23, held steer-temp): the patch reached 100% with a `MpvHn* h = (MpvHn*)hn` copy. Retry with the parameter itself typed `MpvHn* hn` (as MPV_RequestStop does) plus the `p = sj` alias removal. Cheap hy4 task.
- (W5 reviewer) SchedRes_AllocEntries (code_804DEDA8, 5-34 held): the `u32 size` parameter is the buffer address (it is aligned to 32 and stored as the table base). Retype it to `void* buf` with evidence and try `buf = aligned; ... return (u8*)buf + count * 0x18`. Do not reuse it for the end pointer.
- (W5 reviewer) CPartyStateWin (5-18 landed): CopyPTSubBlob (0x801933A4, size 0x5E0) is probably the out-of-line compiler-generated operator= of the real 0x53C class. Once that class is identified, replace the forwarding inline operator= in CPartyStateWin.hpp with the real class.
- (W6 planner) sfd_buf sfbuf_InitVfrmBuf / ax_rna AXRNA_SetPlaySw: bodies are offset casts; reconstruct the SFBUF entry and AXRNA_OBJ channel layouts in their CRI headers (type task), and resolve `lbl_eu_80519150 + 0x163` (ax_rna error string) as a split/string-pool fix.
- (W6 planner) lyt::TextBox(const res::TextBox*, const ResBlockSet&) is the ogws shape but 0x28 bytes short of retail (0x2ec vs 0x2c4): find which nw4r-version inline differs (ResFont ctor / Pane ctor) — header task.
- (W6 planner) CDeviceVI updateMainRenderModeStruct memcpy source `lbl_eu_8056BE38` (60-byte GXRenderModeObj): identify its real symbol/owner.
- (W6 reviewer) CProc ctor (W6-07): the worker reports that removing `__declspec(novtable)` from CProc in hub header monolib/core/CProc.hpp and using a plain init list makes `__ct__5CProcFPCcP11CWorkThreads` byte-identical. This is a hub-header change, so it needs a single owner and a full `--all` regression sweep across CProc subclasses.
- (W6 reviewer) BdatGetItemType (W6-27) is declared `u16` in hub header code_80135FDC_State.hpp; the retail GetItemMulti_ShowDetail caller needs a u8/u32 result (single rlwinm). Verify against the definition and other callers, then fix the hub declaration (callee-signature).
- (W6 reviewer) SortGridByKindNameAlt (W6-08, held addr-extern): a 100% shape exists. It is `BdatGetU8Direct(spItmWpnListFileData, "grd_rate", BdatGetItemId(w >> 20))` with no `*(u32*)(table + w)` deref (the old source had the semantics wrong). It is blocked only by the "grd_rate" literal landing at lbl_eu_8050566C+0x22f; fix the CItemBoxGrid string pool (see the W3 note) and the literal form should match.
- (W6 reviewer) rebuildCrystalSortMenu (W6-11, held): `sCrystalBoxSortIds` (.rodata 0x80508870, 0xC, {0x44,0x58,0}) is probably the compiler-generated init data for a local `int arr[3] = {0x44, 0x58, 0};`. Rename it to an anonymous `@`-local in symbols.txt (or the equivalent), then write the initializer; that should give the lwzu/stwu chain without the pointer cursor.
- (W6 reviewer) CItem_initSlot (W6-26, dropped): the body packs field_00 with `__rlwimi` intrinsics (banned construct, pre-existing). Give CItem's first word a real bitfield struct (family/kind/row fields at the rlwimi masks) and rewrite it as bitfield stores.

- (W10 planner) Split/TU-merge candidates from identical_plan.json: UnkClass_80466348 -> code_804645CC (.sdata2 0x8066A628), CfCollSphereImpl -> CfCollCircleImpl (.sdata2 0x80666920), BtlDmg_CursorSetFlag 0x8010b324 -> CMenuBattlePlayerState, CfMapItemManager tail 0x80175ab0..0x80176660 -> CActorParam. Verify against JP splits before moving.
- (W10 planner) Hand-vtable class tasks: CfObjectEff (lbl_eu_80528870 + ~CfObject owned by the wrong TU; retail has __vt__Q22cf8CfObject UNDEF, owned by CfObjectModel) and CfHikariItemManager (lbl_eu_8053AE90 forced-.data blob used as a vptr).
- (W10 planner) nw4r g3d_state: sViewMtxPtrs/sViewNrmMtx are char blobs + reinterpret_cast; reconstruct the typed G3DState statics (.bss) per the ogws shape.
- (WUNIT1 planner) CMenuMapSelectSC MapSelectSCHandleInput (98.7%, 9 structural): every diff is a CFloorMap getter called on self+0xC0 whose result retail tests with `cmpi r3,0` (int return). Decomp has u8 (`rlwinm.`). Retype the getter (GetField208*/CheckRowVisited family in CFloorMap.hpp/.cpp) to int with evidence. callee-signature prestep; it should finish the unit.

- (WP1 planner) `tools/coop/gen_ptr_arith_plan.py` reports "0 TUs" for every paired header (it calls `pack.header_includers()`, which does not exist, so `includers` is `{}`). As a result, hub headers (CScn ~84 direct TUs, CBattleState, CActorParam, CUICfManager …) are labelled "non-hub, may be edited". Fix it to use pack's `owned_files` counts, then regenerate `ptr_arith_plan.json` (`gen_memberize_plan.py:77` has the same bug) before the next S2/S3 wave.
- (WM5 planner) `tools/coop/smell_scan.py` `self_params` over-counts: `RE_PARAM_BY_NAME` matches `r3..r31` in `//` comments and inline-asm operand lines (e.g. `nw4r/g3d_calcview` asm `r12`, `code_801862C0` register comments), so units with no real `self` params still get selected for self-param cleanup waves. Skip comment/asm lines in the scanner (a measurement change: land it on its own with a snapshot refresh).
- (WP3 planner) Hand-written MI thunks `((char*)p - 0x54/0x58/0x5c)` forwarding to `__dt__`/`cbRenderBefore__` appear in CUIWindowManager, CTaskREvtSequence, CMenuBattlePlayerState and CMenuVision (and CMenuMakeCrystal reads its IRender base at this+0x58). Retail thunks are compiler-generated. Fix per class: declare the real multiple-inheritance bases (CTTask + IRender/IWorkEvent at their retail offsets) and delete the hand thunks. The S3 ptr_arith plan still also counts file-offset resolution and bump allocators as debt (8 of 45 WP3 rows); see the WP2 note.

## Tasks parked from earlier waves
- NW4HBM-LINKLIST-INIT, CAMMAN-VIEWFALLOFF, OPEN-CFTFILE-FMTSTR.
- CtrlPc: regain after the approved revert (faithful 17 -> 26).
- code_804BC9EC.hpp label 1 -> 2.

## Questions for the human (milestone)
- DECIDED 2026-11-24 (user): bdat column first-byte read idiom (retail `stw r3` then `lbz`/`lhz +0`, ~10 TUs) -> declare ONE canonical `BdatValue` union (u32/u16/u8 members) in the bdat header and read `.b`/`.h`; no pointer puns at call sites. Task: hub-header change (single owner) + includer sweep.
- DECIDED 2026-11-24 (user): nw4r g3d assert inlines -> retail Panic filename (`g3d_rescommon_ac.h`, `g3d_resnode_ac.h`) + line numbers are sufficient evidence; place the real assert inline at that line in the real nw4r header (bytes must still match; per-library assert flag) and replace the hand Panic calls. Task: NW4R-G3D-ASSERT-INLINES (single owner).
- RESOLVED (W2 follow-up batch): EvtSeqGetCounter100 is declared once in EvtSeqApi.hpp as `extern "C" int`, and W2-19 re-landed with it. Original note: W2-19 (CREvtEffect refreshChrAnim, 100% in-unit) was gate-rejected: "full build failed" because its `extern "C" int EvtSeqGetCounter100()` in CREvtEffect.hpp conflicts with the u32 declarations above. Canonicalise the declaration first (one header, one type, verified against retail callers), then re-land the patch (/tmp/xb/plans/W2-19.patch).
- (W3 planner) String-pool order debt: CItemBoxGrid (RefreshCategoryTabs__12CItemBoxGridFv: literals at retail +1312/+1327 vs decomp +496/+511).
- (W3 planner) refreshNpcRowFlags (CtrlMoveNpc): decomp-only relocs at +0x40/+0x44 where retail resolves inline — check symbol/split before re-queuing.
- (W3 planner) func_8009E120 (CtrlObjectParam) uses the DECOMP_PPC_RLWINM escape; suspected bdatResolveItem 2nd param is u16 (callee-signature; sent to W3 as ds).
- (W4 planner) code_800B06A4.hpp declares `extern "C" void* __ct__cf_CfHikariItemManager(void*)`, a hand alias of the real ctor `__ct__Q22cf19CfHikariItemManagerFv` (retail reloc at buildSingleton+0x140). Sent to W4-07; if not landed, replace it with `new (handle) cf::CfHikariItemManager` mechanically.
- (W4 planner) kyoshin/cf/CItem .text is 0x10 over its split budget (0x69D0 vs 0x69C0); find the long function.
- (W4 planner) MPVDEC_CheckVersion: in-source note documents a wall (switch gives signed cmpi, ifs merge the two `li -1` blocks) under GC/3.0a5.2; check the mpv_dec unit's compiler version/flags against the other CRI sofdec units.
- (W5 planner) CfObjectActor::CfObject_pushRefreshValue(float): retail has no `mr r3, r31` before the epilogue, so it returns void, not `void* this`. If the CfObjectMove base / vtable slot +0x5C4 declare `void*`, fix the signature across the header (sent to 5-72 as ds).

## P0 (2026-11-29, checkpoint 27+)
- FLIP-CLEAN: adx_dcd3 cannot flip to Matching yet: its retail object defines .bss `lbl_eu_805F2AF0` (0x8, used by adx_dcd5/svm/sfd_seeki) that the source does not; data reconstruction task.
- FLIP-CLEAN: nw4r snd_MmlSeqTrackAllocator flip gives a multiply-defined `MmlSeqTrackAllocator::__vt` (weak vtable also emitted by a retail-linked neighbour); resolve vtable ownership/split before flipping.
- fix_unpaired deferred rows (/tmp/xb/linkage/plan.json, regenerate with tools/coop/fix_unpaired.py --dry): 129 route_memberize, 24 signature/class mismatches, 27 report_migrate_callers, 34 guarded. CfRes (lost ✓ on CfRes_delegateOp0/1) and CChainEffect (linkage compile error) reverted.
- tickNpcMove (CtrlMoveNpc) was a phantom-100 while unpaired; real 93.4%, and it is the out-of-place function in the text-order baseline.
- Text-order debt from FLIP-CLEAN13: __ppc_eabi_init (1), g3d_resvtx (1), g3d_restex (3, ResPltt/ResTex declaration order) — cheap hy4 tasks (reorder definitions to retail order, gate: text-order + ✓ kept).
- (POSTPROC-AB) data_match.py now accepts NOBITS align retail 4 / decomp 8 (dtk downgrades align when mwld packed the slice at 4 mod 8). Verify on the final link that every .bss/.sbss symbol in the 8 retired B_align units lands at its symbols.txt address; if mwld would pad to 8, the original objects were align 4 and the gate change must be reverted.
- (W7 planner) CScnLightMan ctor (W7-22, dropped): `__ct__CScnLightMan` is an extern "C" flat-named function with a hand vtable store of `lbl_eu_8056E568`. Retail stores the vtable before `mParam`, which is a real-ctor shape. Class task: real ctor plus a virtual dtor, and decide the symbol name (flat vs mangled) with evidence.
- (W7 planner) AXFXReverbStdExpGetMemSize / ...Dpl2: the bodies use interleaved locals whose comment says they steer the -O4,p scheduler. If W7-09/W7-10 don't restore the SDK expression form, record them as steering debt.
- (W7 reviewer) CFloorMap::GetField208Plain / GetField208Gated / GetActiveFlag58 are declared `u8` in src/kyoshin/CFloorMap.hpp (and defined that way in CFloorMap.cpp). Retail is 32-bit: callers use `cmpwi r3,0` and the definitions end in `lbz` with no clrlwi. Retype them (callee-signature task). That closes the last 9 words of MapSelectSCHandleInput (W7-04, 97.8%).
- (W7 reviewer) CSchedule.hpp:12-13 (hub): `lbl_eu_8066B2E0/B2E4` should be `extern const float`. The W7-08 scratch test gives a 100% bytes+relocs match for CSchedule::Init. Single-owner hub edit, then census.
- (W7 reviewer) mpv_slice (MPVSL_DecSliceOne): the W7-05 agent reports a byte-exact match under mw_version Wii/1.1 (the unit is GC/3.0a5.2). Check the CRI sofdec units' compiler versions together (see also the W4 MPVDEC_CheckVersion note). The held W7-05 patch has the `*q++` pointer walk, which is fine; its continue/goto loop tail is not.
- (W7 reviewer) MPV_IsEmptyPpic (mpv_emp): the held W7-18 patch fixes the x-bit expression to `((d[5] & 3) << 1) | ((d[6] & 0x80) >> 7)` (the old one was semantically wrong). Land that fix on its own, without the goto-gate stubs.
- (W7 reviewer) snd_AxVoice SetAddr: SS nw4r has `u16 AxVoice::GetAxFormatFromSampleFormat(SampleFormat)` (inlined, case order DSP_ADPCM/PCM_S8/PCM_S16/default). If Xenoblade's nw4r revision has it, replace the W7-20 local `format` switch with that static member (bytes must hold).

## 2026-11-29 23:13 — wibo wedged (regalloc investigator)
- Since about 23:13 every `build/tools/wibo` launch hangs in uninterruptible state 'U' and
  can't be killed with kill -9. This blocks all MWCC builds, including the running wave.
- Likely cause: an `lldb -- build/tools/wibo mwcceppc.exe` attempt to test live allocator
  capture. Recovery appears to need a reboot.
- Never attach lldb to wibo. Use a binary-patched scratch compiler hook instead; see
  docs/design/residual_regalloc.md §4.

## 2026-11-29 — Rosetta/wibo wedge (W8 interrupted)

- HAZARD: running `lldb -- build/tools/wibo …mwcceppc.exe` (regalloc live-capture attempt) wedged Rosetta's 32-bit path;
  every later wibo launch hung in state `U` (kill -9 no effect). Cause: a macOS popup on the user's screen was blocking (likely the debugger/Developer Tools authorization prompt raised by lldb); dismissing it cleared every hang, no reboot needed. `sudo killall oahd` did not help. Never debug wibo under lldb on this Mac;
  do allocator capture in a native x86 Linux VM/container instead.
- W8 stopped after step 3 (18 workers had finished; collect not run). State backed up to `.scratch/xb_tmp_backup/`
  (orch/W8.state, waves/W8, plans, packs, residuals, W8-* scratch). Resumed 2026-11-30 by a fresh orchestrator from /tmp/xb/orch/W8.state (backup unused). collect restores the owned files to their ledgered originals.
- Residual classifier output: `docs/evidence/residuals/` (1,503 near-misses ≥90%; 197 byte-identical, 371 regalloc-only).

## 2026-11-30 — W8 reviewer
- (W8 reviewer) CfGameManager.hpp:236 (hub): `func_8007CF64() const` must drop `const` (retail mangles `...CfGameManagerFv`); the now-unused `UnkTextAreaView` block at :119 can go after W8-01 lands. Then make func_8007CF64 a real member instead of the extern "C" mangled-name definition. MenuSnd_RestartBGM_88D34's `flag` is u8 (lbz arg, ctx decl); CTaskREvtSequence.hpp:818 still says `int` — unify it in one canonical header (callee-signature task).
- (W8 reviewer) W8-01 stripped hunk: retail's `li r4,2 / orc` for `2 | ~t` — the agent says the single-expression form can't reach it. Re-check after the header fix; if still unreachable, record it as a residual rather than splitting into `side = 2; side |= ~t`.
- (W8 reviewer) CMsgParam.hpp (hub): CMsgParamEntry (0x24) needs a 0x20 payload sub-struct (7xu32+u16+u8) copied as a unit; the W8-06 TU-local stand-in reached 91.6% objdiff. Header-design task.
- (W8 reviewer) CMenuLandTelop getTelopString (W8-38, held): the "name"/"" literals live in the lbl_eu_805018A8 string blob ([9] and [0xE]); the agent indexed the blob by address. The real fix is string-pool ownership/ordering for that TU (split task), then the literals match.
- (W8 reviewer) UnkClass_8047E110 fetchWalkTarget (W8-00, held): the 2.0f/-1.0f/1.0f literals reloc to lbl_eu_8066A8B0/A8B4/A890; .sdata2 pool ownership for this TU is a split problem. Also the real signature is (ScnVecWords*, s32, s32) and needs a symbols.txt/targets.json rename.
- (W8 reviewer) CColiMgr (libs/monolib/include/monolib/coli/code_804B59C8.hpp) types its vectors as nw4r::math::_VEC3, so every dot/add call casts. W8-34 shows monolib code calls ml::CVec3::dot; consider retyping these fields to ml::CVec3 (header task, bytes must hold).
- (W8 reviewer) StampSlotText/UpdateSlotFrame (W8-35): retail keeps a 0x5c callee out-of-line that -O4,p -ipa file always inlines. Treat it as a compiler-flag/version question for that unit, not worker steering.
- (W8r reviewer) CPartsChange.cpp: after W8-42, SpawnPose starts with `ml::CVec3 pos`, but the sibling spawn-pose helpers (0x1450.., 0x1469.., 0x1485..) still copy the head word by word through `u32* s/d` (`d[0]=w0; d[2]=s[2]`). Convert them to `dst->pos = src->pos` where the bytes hold (cleanup wave).

## 2026-11-30 — identical-residual fixer (checkpoint 34)

- Landed: `fix_identical_residuals.py` categories stringbase (39 of 40), sym_size, config_yml → +65 ✓ (16001 → 16066).
- NOT landed: category `splits` (8 edits) plus the paired stringbase entry `lbl_eu_80522F88` (CException → CLib pool, which
  needs the split). Gate REJECT when applied: link new missing lbl_eu_804FC0F8/804FC110/804FC120 (+80522F88 alone),
  6 new multiply-defined (lbl_eu_8056AE30/8056AE60/805757F0/80575820/80575858/80575870), CException .rodata −104 bytes,
  CfObjectTbox foreign_data +1. Do NOT run `--apply` with `--category all` or `splits` until these are resolved
  (the owning TUs must define or drop those labels in the same change).
- ~120 source-edit fixes from docs/evidence/residuals/identical_plan.md are still pending (hy4 unit tasks).

- (W9 planner) Split/TU-merge debt from identical_plan.json: UnkClass_80466348 -> code_804645CC (shared .sdata2 0x8066A628), CfCollSphereImpl -> CfCollCircleImpl (shared .sdata2 0x80666920), BtlDmg_CursorSetFlag (0x8010b324) -> CMenuBattlePlayerState, CfMapItemManager tail 0x80175ab0..0x80176660 -> CActorParam. Verify each against JP splits before moving.
- (W9 planner) CfObjectEff vtable ownership is inverted: retail CfObjectEff.o defines __vt__Q22cf11CfObjectEff and has __vt__Q22cf8CfObject UNDEF (owned by CfObjectModel). Needs the CfObject dtor moved out of CfObjectEff.cpp. Header/hub task.
- (W9 planner) gmGameFlags/gmPauseFlags are defined in CUICfManager.cpp:647-648, but retail owns them in CfGameManager. Ownership-move prestep (after W9-00).
- (W9 planner) Padded char[N] string arrays in sdp_db, WUDHidHost, l2c_utils, code_803A3AE4, code_804C8718 and CScnMem (sizes in W9 plan.md): mechanical prestep.
- Decl-signature fixer ready (tools/coop/fix_decl_sigs.py; plan docs/evidence/declsig/): 1,427 safe edits / 138 units,
  scratch-validated .text-identical on 7 units. Apply on a quiet tree AFTER W9 lands, then rerun unpremangle.py
  (projected +40 convertible, -846 return_type guards) and unextern_c.py (projected 577 -> 680 convertible fns, 801 decls).
  3,479 review edits remain (caller_arg_type_mismatch 1,240, caller_arg_count_mismatch 605, type_not_visible 498, ...).

## 2026-11-30 — W9 reviewer
- Rule applied for the W9 "data/decl-only" constraint: allowed = data defs/sizes/initializers, linkage/decl fixes, and reloc-target corrections in a body that leave the statement shape and instructions unchanged (the literal value in W9-12/W9-22, the global in W9-42, the callee in W9-06). Held = statement restructuring, function-pointer callcasts, label externs, and pool padding.
- Hunks the reviewer stripped: W9-05 (BmVoice_FindGated anonymous-namespace C view), W9-06 (dtor thunk callcasts), W9-13 (getFileSize callcast), W9-16 (moveBaseRoute callcast + 3-arg decl). Originals are in /tmp/xb/waves/W9/orig_patches/.
- Callee with fewer args than its mangled signature (moveBaseRoute 3-arg called with r3 only; BmVoice_FindGated; refreshBattleActors; spawnPcEffect). The likely original is a caller that takes the same trailing params and forwards them untouched (r4/r5 pass through), not a narrow view. Retry as `callee-signature` tasks with that hint. This needs evidence that the delegate symbol names allow the extra params.
- Good pieces inside held patches, to land separately (prestep or W10): W9-00 `gmActivePadChannel = -1`, `gmTransitionIndex = -1` (+ gmTransitionCounter/gmInitArg defs if retail-owned); W9-01 the unpadded CScnTexWorkMan assert strings and the TU-owned 'ref' .sdata strings lbl_eu_806639B8/BC; W9-19 dropping the `__ptmf_null` definition from CUIBattleManager.cpp (owned by Runtime/ptmf.c); W9-23 the quad values -1/1 -> -100/+100 (retail pool 0x80668974/78), but without the unused lbl_eu_80668968/6C pool-pad constants; W9-27 `mBgTex = bgTex` / `mTitleAHelp = titleHelp` replacing the ItemEx_Copy* externs.
- CBgTex::BgTex_Acquire_3C14 is a member in CBgTex.cpp, but retail's symbol is the unmangled placeholder, so callers use extern "C" views (CBgTexApi.hpp and others): a symbols.txt rename/demangle task for the CBgTex method family.
- CDeviceFileCri ctor arity (W9-33): retail 0x80452010 passes this/name/parent only, so the ctor has 2 params. The hub header CDeviceFileCri.hpp:23, CDeviceFileCri.cpp:76 and symbols.txt:33362 all say 3 params (`int capacity = 0x100`). This is a hub header fix (Opus/single owner). Then wkStandbyLogin should be `new (CWorkThreadSystem::getWorkMem()) CDeviceFileDvd/Cri(name, this)` through MemManager.hpp's heap operator new.
- NANDCore (RVL SDK): retail has `__NANDVersion` as the .sdata pointer (0x806631B8) to an anonymous 0x47 string (lbl_80551080). The SDK idiom is `const char* __NANDVersion = "...";` (cf. ai.c __AIVersion), but the source has a char array plus s_nandVersion. W9-02 only fixed sizes. Restore the real idiom later.
- premangled-c-decl holds (W9-19/24/31/32): these need the real member/ctor/dtor calls (base-class init or real `cf::CfGameManager::` members), not new premangled names. Candidates for the unpremangle pass.

## 2026-11-30 — W10 reviewer
- Same data/decl-only rule as W9: 11 land, 8 hold, 5 drop (W10-14/24/25/28/31 blocked, no diff).
- W10-00 (held again, like W9-00): land `gmActivePadChannel = 0xFFFFFFFF`, `gmTransitionIndex = -1` and the gmTransitionCounter/gmInitArg defs (if retail-owned) as a prestep. Do NOT take the 0.65f/0.7f -> lbl_eu_8066650C/80666510 extern swap or the `\0`-joined .rodata string blob. The CfGameManager .sdata2/.rodata ownership needs a real literal-pool/split answer.
- W10-30: CfObjectMove.hpp:33 declares `extern "C" void CtrlNpcStoreTargetActivate(cf::CtrlNpc*)` (stale; retail is C++ 2-arg `__FPQ22cf7CtrlNpcPCQ22cf12CtrlNpcVec3W`). Fix the header decl (or include CtrlNpc.hpp) and check whether CtrlNpcVec3W should be ml::CVec3; then the caller just passes `vec`.
- W10-34: CChainImports.hpp:158 says `void Chain_FindOrCreateActor(CChainActorList*, u32)`, but retail chkActorList tail-calls it with r3 only and returns its result as bool. Callee-signature task against the defining TU.
- W10-32: EffSys_StepSchedules header decl is `C(void*)`, defining TU is `__Fv`, retail passes the singleton in r3. Resolve the real signature (likely a member of the effect singleton) as a callee-signature task.
- W10-02/W10-35/W10-16: thunks and members still reached through premangled names plus function-pointer casts (`__dt__15CMenuArtsSelectFv`, `cbRenderBefore__15CMakeCrystalWinFP4CScn`, `getViewRectGX__8CGXCacheFv`). Candidates for the unpremangle pass / CGXCache.hpp return-type fix.
- W10-18: CScnMem NW4R assert strings should come from the nw4r assert macro (allowed on retail filename+line evidence), not hex blobs.
- W10-24 (CfObjectImplWalker.hpp:914 ObjPc_InitLink_5998 linkage), W10-25/W10-31 (callee arity: BmVoice 1-arg view of a 3-arg C callee; CtrlRemote_SetSharedBit void(u32,u32) tail-called with r3 only), W10-28 (0.0f needs an external .sdata2 owner): header/callee/split work outside worker scope.
- MSL `__construct_array` is re-declared locally in several TUs/headers (CQstLogList, CMenuQstCnt.hpp, CModelDispMakeCrystal.hpp, UnityHelpers). Fold them onto PowerPC_EABI_Support/Runtime/MWCPlusLib.h (cleanup).
- Regalloc pipeline ready (2026-11-30): docs/evidence/regalloc/{explain.json,regalloc_plan.json,swap_candidates.json}.
  On a quiet tree: (1) validate + land the 34 mechanical swap candidates (tools/coop/regalloc_swap.py, hexdiff each);
  (2) wave `--pool plan --plan docs/evidence/regalloc/regalloc_plan.json --n 20` (130 TU tasks / 227 fns with hints).
  hy4 is weak on regalloc ([[hy4-no-high-pct-match]]): route these to deepseek-v4.1-flash (max 3 concurrent) or try hy4 first on (a) only.

## Q8.2 regain (cp39): CScnVirtualLight 3 ✓ dropped under real ml::CCol4 ctor
- Lost (allowed via `lost:`): `scnVlInitLights__FP16CScnVirtualLight`, `scnVlInitLights2`, `sinit_80494300`.
- Retail calls `__ct__Q22ml5CCol4Fffff`, `__ct__Q22ml5CCol4Fv` (scnVlInitVec4), `__ct__Q22ml5CVec3F[fff|v]` (writeVec3f/noopAnimVec3, owned by CActParamAnim.o, used by 9 TUs), `__nw__FUlPv` (scnVlPlaceNew) out-of-line; `-O4,p -inline noauto` inlines in-class ctors.
- `-inline off` probe failed: scnVlCreateAmb/Dir retail = `bl allocate__Q23mtl10MemManagerFUlUl` with no `__nw__` call; neither `new (h) T` (calls `__nw__FUlUl`) nor `new (allocate(...)) T` (+`__nw__FUlPv`) matches. Caps at ≤85/89.
- Next: compiler-RE question for the mwcc sister repo — what makes in-class ctors out-of-line while operator new(size_t, handle) inlines (deferred inlining? ctor defined after use? `-inline auto` + size heuristic?).
- 2026-11-30: validated all 34 regalloc_swap.py candidates (primary + alternates, hexdiff --all, keep only if target ✓ with no TU loss): **0/34 kept**. Single commutative swaps / decl reorders are not enough for R1-class functions; the plan pool's hints are the remaining route. Script: /tmp/xb/regalloc/validate_swaps.py (wiped on reboot; trivial to rewrite).
- tooling: `wave launch` reads targets.tsv, not the trimmed targets.sel.tsv (WREG2-00 launched after being removed from .sel). Trim both, or fix launch to prefer .sel.
- WREG1-03 (LODMemMan: resetAndReload, unlinkElement, linkTaskElements, resetFrameFields) and WREG1-07 (CBattleManager registerBattleActor, previewBattleDamage) reach byte-✓ only by referencing `lbl_eu_8066A6D8/6C0/710` / `lbl_eu_80666DDC` .sdata2 pool labels instead of float literals: the units' .sdata2 pool layout (literal @-pool vs named labels) is a split/data-reconstruction problem. Fix the pool and the ~6 ✓ follow (patches in /tmp/xb/plans/held/WREG1-03.patch, WREG1-07.patch).
- 2026-11-30 throughput: waves and landing serialize because `apply` aborts on a dirty tree. Neon agent 3d9fbef2 is building an isolated-worktree land mode (.scratch/landtree). Opus 0c86b835 is investigating the .sdata2 float-pool layout (held WREG1-03/07, WREG3-07, WREG4-01/07/11) → docs/design/float_pool.md.
- Regalloc waves so far (hy4, plan pool): WREG1 2, WREG1r 1, WREG2 12, WREG3 12+, WREG4 9 ✓ (cp41 16129, cp42 16154).
- Float pool (docs/design/float_pool.md, tools/coop/floatpool/, docs/evidence/floatpool/): MWCC builds one deduped pool per TU, so ◇ pool-only near-misses (125 fns in 53 units) need TU-wide fixes. Queue, in order:
  (1) pool-flip wave over the 19 flip-ready units (§5.2; hy4), via a plan JSON in regalloc_plan schema. Needs a Neon task after the isolated-land work (wave.py overlap).
  (2) split edits S1–S6 (§5.1) as prestep scripts, then flip the resulting TUs.
  (3) wave select: skip pool-only ◇ targets and select the first-user blocker (§5.3).
  (4) optional: census_fixes floatpool, sdata2_prefix_bytes ratchet, __declspec(section ".sdata2") counter (§5.4).
  Reviewers: hold `lbl_` pool-label references; land the literal form when the gate shows no ✓ loss.
- WREG5 review (2026-11-30): stripped hunks from 01/02/03/08 (originals in /tmp/xb/waves/WREG5/*.patch.orig).
  - CtrlAct.cpp: `CtrlActSrc` (hand `SrcTable` vtable, method5B4) and `cf::CArtsParamActor` (v363 @0x5B4) look like two placeholders for one actor class. WREG5-01 reached ✓ only by casting src to CArtsParamActor at 2 of 7 sites. Header task: give the real actor class the 0x5B4 virtual and type `src` with it, then re-run tickTargetAct/testAimWobble.
  - CUIWindowManager::Init (held WREG5-14): retail passes the new task body `inst` (not `this`) to `Regist__8CProcessFP8CProcessb`. That is a real correctness fix. The ✓ shape needs the real CTTask subclass (`new (workMem) T` with inline ctor and null PTMF members) instead of `CUIWindowManagerInitShim` plus a cast; a header task should name that class.
  - CollObjSetupVecsState3 (WREG5-15): params are now (self, a, b). Check that callers' local declarations and argument order agree.
- WREG5 (orchestrated): 9 landed / 2 held / 9 dropped, +6 ✓ ledgered (16154→~16160). cp43 failed only because WPOOL1 workers were mid-edit (the LOST rows are in WPOOL1 units); checkpoint once no wave is in flight.
- WPOOL1 review (2026-11-30): 10 land / 2 hold / 4 drop / 2 retry-ds. Reviewer cleaned 01/02/10/14/16 (unused own-pool extern, junk/narrating comments, `8e+01f` spellings; originals in /tmp/xb/rev/orig/). Each cleaned patch was re-verified with `floatpool/trycompile.py` (same exact count, `.sdata2` = retail).
  - Prestep: delete the stale `extern "C" f32 lbl_eu_80668AE0/AE4;` lines (CSysWinScenarioLog.hpp:847-849). Nothing uses them once WPOOL1-05 lands, and the header was outside the task's owned set.
  - Pool-order blockers (§5.3), still pending: snd_StrmPlayer InitParam (WPOOL1-07), code_8027513C tboxState0Tick (WPOOL1-08), CArtsParam getArtsScaledSpeed (WPOOL1-13: the code-exact expression orders the pool 32/0.5/9.8, retail is 9.8/32/0.5), code_801A929C BattleWork_ComputeAim (WPOOL1-17).
  - CMenuArtsSet.hpp declares `lbl_eu_80668650..7C`, which are code_80231950's own slots. WPOOL1-06 was held for defining them as named globals. Re-flip it as literals, and check whether CMenuArtsSet.cpp really uses 80668650 (CMenuArtsSet.ctx.c shows a use). If it does, that is a split question.
  - New hold shapes: `pool-label-def` (06) and `fn-move-pool-order` (11).
- WREG6 review (2026-11-30): 13 land / 1 hold / 6 drop (all 6 drops were regalloc BLOCKED with no change). 11 of the 13 lands are ✓ claims; 02 and 06 are partial gains.
  - New hold shape `open-coded-inline` (WREG6-11, MenuSnd_SetBGM_89034): the file-local `sptr()` was hand-expanded twice to reach ✓. Its other hunks are fine (hasDot/slotName declaration order, dropping the `quiet` temp). A retry should keep `sptr()` calls and find a different lever, or the function stays held.
  - WREG6-06 (CfObjectImplPc u8->f32): the remaining residual is MWCC's anonymous 2^52 bias slot (@N at .sdata2+0x50 vs retail lbl_eu_80666BD8). This is float-pool order work (docs/design/float_pool.md), not a source shape problem.
  - WREG6-03 edits CollObjSetupVecsState3/4, which WREG5-15 also touched. If WREG5 has not landed, expect an overlap at apply.
- WPOOL1r review: 09 and 12 both land (re-verified with trycompile). WPOOL1-12 trips `ban:byte_blob` on a real 4-byte local `u8 style[4] = {...}` table, which retail pools in `.sdata2`. Queue it with the ALLOW column `kyoshin/CPartyStateWin hard:ban:byte_blob +1 -- real local u8 table, retail .sdata2 10121113`; `wave queue` writes an empty ALLOW. Rule-curator: narrow `byte_blob` (bans.py:29) so local arrays of ≤8 bytes are not counted, or count only string-like blobs.
- WPOOL1 (orchestrated): 11 landed, +6 ✓, labels −98/+2, .sdata2 +304 B (uncommitted at the time; next quiet checkpoint).
- Quiet-window queue (needs no wave in flight, since config/split edits rebuild everything): float_pool.md §5.1 split edits S1–S6 as prestep scripts, then a flip wave over the resulting TUs; rule-curator ask to narrow ban:byte_blob for ≤8 B local arrays (WPOOL1-12).
- rename_from_jp.py (dry-run): 748 candidates. (a) 16 mechanical C names = 40 label hits (quiet-window prestep: `--apply --rename-out`); (b) 657 vtable/RTTI/static names in 252 units = 785 hits, which is real-class vtable/RTTI work (hub Q8-style): generate a per-unit plan JSON and run an orchestrated "rtti-real" wave (ds workers; Opus review); (c) 75 strings. The other ~10.5k label hits have no JP name and need data reconstruction (float-pool flips, splits).
- WREG7 review (2026-11-30): 9 land / 2 hold / 9 drop.
  - Header prestep (callee-signature): `CfObjectImplWalker.hpp:952` declares `ObjPc_BattleEventDispatch_819C()` with no parameters, but `CfObjectImplPc.cpp:1326` defines it with 6. The WREG7-14 worker reached 100% in a scratch probe after correcting the header. Fix the header, then re-run WREG7-14 forwarding all 6 args.
  - Header task: `CSysWinScenarioLog.hpp` slot virtual at vtable +0xC takes an owner argument (WREG7-00 AllocFreeSlot 68.3%, BLOCKED callee-signature).
  - hbm/synsample.c: WREG7-06 switched `__HBMSYNSetupAdpcm` to real C++ linkage. `__HBMSYNSetupPcm16__FP11HBMSYNVOICE` / `Pcm8` are still pre-mangled extern C names; convert them the same way (the "C linkage: retail symbols are unmangled" comment there is now inaccurate).
  - CtrlNpc.cpp (WREG7-10, 96.1%): `len2 <= lbl_eu_80666698 ? lbl_eu_80666698 : len2 * FrSqrt(len2)` is open-coded `nw4r::math::FSqrt` (math_arithmetic.h:80). Try the real inline.
  - New hold shape `void-literal-anchor` (WREG7-03): `(void)1.0f;` statements used to anchor pool order. WREG7-03's u8->f32 hunk at ~L1867 is fine on its own; the pool part is float_pool.md work.
  - WREG7-18 (OSFont Decode) was landed despite the "raw pointer arithmetic" rule because the known SDK original is offset-based (`*(u32*)(s + 4)`, mask pos p = 16).
- WREG8 review (2026-11-30): 8 land / 4 hold / 8 drop (all drops were regalloc BLOCKED with no change). Lands with ✓ claims: 05, 06, 11, 14, 17, 19. Partial gains: 09 and 13.
  - WREG8-01 (COccCulling): held. The patch open-codes `CPlane::isDifferentSide` and changes `&unk248[i]` to `unk248 + i + 1`. That index change reads `unk248[6]` of a 6-element array when i=5. Check whether the real field is a 7-plane array, or whether the loop base is off by one (retail evidence needed). If it is real, fix the type and try the loop again without open-coding isDifferentSide.
  - WREG8-02 (CItem_freeRec): held under the new shape `raw-word-reread`. `*(u32*)rec` forces a reload of field_00, which the typed read gets CSE'd away. The real record view may differ, for example a union or a separate "empty" accessor on a base type; investigate that instead of a raw cast.
  - WREG8-04 (CDeviceFontLayer queueLineMode): held as `open-coded-inline` (reslist::push_back expanded). The worker says the matching setFontId already uses the same hand-inlined shape, so that existing ✓ is a candidate for faithful-ratchet review.
  - WREG8-15 (cri_cvfs cvfs_upper): held as `steer-temp`. cvfs_upper is an invented static inline with 3 callers. Recover the real CRI shape (probably an inline loop in each caller) before steering.
- WRTTI1 stopped at collect: rename plans not wired (queue leaves RENAMES empty; workers edited config/symbols.txt → STRAY). Supervisor restored config/{us,eu}/symbols.txt from the ledger via the git blob reader. Neon 100de0e5 is wiring .renames through collect/queue/runner and switching workers to hexdiff --pair-alias. Then re-run as WRTTI2; patches 03/07/09 are in plans/, 00/02/08 in held/.
- WREG9 review (2026-11-30): 7 land / 1 hold / 12 drop (all drops were regalloc BLOCKED with no change). Lands with ✓ claims: 00, 03, 08, 10, 14. Partial gains: 01 (5 reg_swaps -> 0, relocs left) and 18 (81.1% -> 88.7%).
  - WREG9-00 (hbm/synsample): restores `__HBMSYNGetNibbleAddress`. The Dolphin SDK original (dusklight-coop libs/dolphin/src/syn/synsample.c:14) is `u32 samples = count; ... return (frames * 0x10) + 2 + samplesLeft;` and its callers compute the loop address before the end address. The patch uses `u32 const samples`, returns `2 + frames * 16 + samplesLeft`, and calls end-first. Try the exact SDK form in a cleanup task; keep the current form only if the SDK form misses.
  - WREG9-01 (CtrlNpcApproachTarget): bytes match, but 8 .sdata2 float relocs still point at anonymous TU pools instead of retail lbl_eu_*. This is float_pool.md split work. The open-coded FSqrt followup from WREG7-10 still applies.
  - WREG9-11 (ErrWin_Create): held as `steer-temp`. The patch reuses ptmfWord temps through an invented `CErrMesPtmfWords` reinterpret view of `__ptmf_null`, and it also cut the doc comment down to a broken fragment. The real fix is probably a typed PTMF member (the CTTask callback slot type) assigned from the null ptmf constant.
- Float-pool splits S1,S2,S4,S5 done by Opus f6b732d2 (new TUs CTaskColiManager, CETrailLight, code_80471450; LODMemMan dtor inline; UNIT_RULES 156→155; +2 ✓, +408 data). Unledgered in the main tree; gate in place (`land check --task FLOATPOOL-SPLITS`) as soon as WRTTI2 is collected. Open: S3 group-B cut of code_804CC2B8 (13 fns, ranges in float_pool.md §7); S6 seven pairs not started; CSchedule pair held (docs/evidence/floatpool/S6-CSchedule.held.patch; needs FeedTargetDist match).
- cp47: float-pool splits landed via new gate allowance `SRC split:DST` (compare.py; groups hard counters across split units; test SplitAllowanceTest). code_804B2FF0+CTaskColiManager allowed +1 mangled_c/premangled for the duplicated `extern "C" __ct__8CProcessFv`; follow-up: use the real CProcess header. WRTTI2: 9/12 blocked on hub headers (CVS_THREAD.hpp, CCharVoiceMan.hpp), so rtti non-hub units mostly need hub class design first (Opus). WRTTI2-04 (CMCCrystalList) patch unreviewed in /tmp/xb/plans.

## 2026-11-30 — hub_batch2 Q2: real polymorphic cf::CCharVoice deferred to the CfObjectActor batch

Q2 landed as **Q2-lite**: `cf::CCharVoice` is in namespace `cf` (so Q1's `PQ22cf10CCharVoice`
manglings are final), but it is still non-polymorphic. The C-linkage ctor `__ct__CCharVoice`
and its hand vptr store (`mVtable` = `lbl_eu_805398B0`) remain. The vtable row
`lbl_eu_805398B0` and `__RTTI__Q22cf10CCharVoice` stay as hand rows in CCharVoiceMan.cpp, and the
US split keeps them in Man's range (Man .data from 0x805398B0, .sdata 0x80662CA0–CB0). JP gives
CCharVoice.cpp .data 0x8053D040–50 and the RTTI, so these move once the class is real.

**Why deferred:** the real ctor would be `__ct__Q22cf10CCharVoiceFv`. Its 8 callers are hand
owner ctors that call the C-linkage ctor directly. A placement new adds a null check plus EH,
and a premangled declaration is banned, so they can't reach the mangled name.
- `CfGameManagerUnityHelpers.hpp`:
  - `__ct__80081B80`
  - `__ct__80080254`
  - `__ct__80080338`
  - `initUnk815A4Base` (inlined into `__ct__800815A4`)
  - `__ct__800815A4`
  - `initializeUnk814Base` (inlined into `__ct__800814BC`)
  - `__ct__800814BC`
- `code_800B06A4.cpp`: `__ct__800B970C`

**Finding (base/member/derived ctor):** every one of these sites constructs in the same order:
1. a common base: vptrs `lbl_eu_8052AC98` (+0, +0xB4 and +0xC4 secondaries), zeroing 0x4–0x1C;
2. the by-value member `cf::CCharVoice voice_0x28` (a plain member-ctor call: no null check,
   no EH);
3. the derived vtable store (`lbl_eu_8052ADC0` / `8052A8E8` / `8052AA28` / `80537FB0`), plus
   derived members (CCharEffect at +0x68/+0x6C, CPartsChange, …).

That is the compiler-generated shape of `Derived::Derived() : Base() {}`, where `Base` (the
CfObjectActor-family base whose vtable is `lbl_eu_8052AC98`) has a `cf::CCharVoice` member at
+0x28. Once those owner classes are real, the CCharVoice ctor call is emitted by MWCC, and the
real class can land.

**Held patch:** `/tmp/xb/hub2/held_q2_full/` (README + CCharVoice.cpp). It was proven in
scratch at 8/8 100% with extab MATCH and retail-exact .rodata, and it lists the split moves and
renames (`__ct__CCharVoice=__ct__Q22cf10CCharVoiceFv`,
`lbl_eu_805398B0=__vt__Q22cf10CCharVoice`). Remove the hand rows from CCharVoiceMan.cpp at the
same time. If /tmp has been wiped, the recipe is: declare the data members (0x00–0x38) first, then
`CCharVoice(); virtual ~CCharVoice() {}`, which puts the vptr at 0x3C. The ctor uses a literal `""`
(MWCC pools it after the typestr at 0x805106D4) and its `int zero` / `char* name` locals as today.

## WREG10 review follow-ups (2026-11-30)

- **CMenuPTGauge.cpp text order:** the decomp TU emits functions in a very different order from
  retail. Retail order is ctor, dtor, Init, Term, Move, cbRenderBefore, PTGaugeCreate,
  getPTGaugeWord, TickSP, Dispat, TickDn, SpecUp, ClsAct, EntAct, ClsAnm, IdlAct, then the
  dtorAdj thunks. Reorder the whole TU into retail order as a structural task. That should fix
  the .sdata2 literal order honestly. WREG10-03 was held because it moved only PTGaugeTickDn,
  against retail order. Its in-place edits are fine to keep: width before height, and an int 30
  in place of the `step` constant (which emitted a weak `@LOCAL@...@step`).
- **CPackItem ctor (WREG10-05):** retail stores an ignored third ctor argument from r6 into
  field_0x68, which suggests a 3-parameter `CPackItem(const char*, int, X)` ctor. This is a
  header task in CPackItem.hpp.
- **reslist<CVirtualLightObjPtr> dtor (WREG10-09, held):** the real `~reslist()` is byte- and
  reloc-exact but emits `__dt__11reslist<Ul>Fv`. Rename the flat retail symbol
  `__dt__reslist_CVirtualLightObj` in config, fix the caller in CScnVirtualLight.cpp, and use
  the shared reslist.hpp instead of a per-TU `_reslist_base` specialization.
- **Typed records:** type `UnkClass_8047CA88::field_08..0x10` as a vec3 (removes the
  `*(ml::CVec3*)&` casts), and type `LodObjectRecords` (LODElemDraw.cpp) as a 12-byte
  record array.
- **Target mapping:** `EffFxAllocCubicTable` (in CETrail.cpp) and `__dt__804D80F0` (in
  CETrailLight.cpp) were assigned to the wrong TU's task (WREG10-02 and -19).
  `create__16CTaskColiManagerFv` was assigned to code_804B2FF0 but lives in
  CTaskColiManager.cpp (WREG10-00).
- **CfMapMineManager:** MineListBase is a hand-modelled `reslist<MinePoint>`. Its new
  clearList() mirrors the real library inline; the long-term fix is to switch to the real
  reslist.hpp class.

## 2026-11-30 — hub batch 2 landing / WREG10
- TOOLING BUG (isolated land): WREG10 `apply --isolated` reverted all 9 reviewer-approved plans as "lost" CScn/CLibLayout/CMenu* creates while hub2's unledgered `<new>` + factory edits sat in the main tree. The isolated baseline must be measured in the landtree (ledgered state), not taken from the main-tree report. Plans preserved in /tmp/xb/plans/WREG10-*.patch; re-land after hub2.
- TOOLING GAP (faithful regex): `mangled_c` only matches single-line `extern "C" <decl>`; a multi-line `extern "C" { ... }` block hides mangled names. Extend the counter to block form (expect a counter bump; ratchet baseline accordingly).
- `libs/PowerPC_EABI_Support/include/stl/new` (no extension) is not a gated/ledgered file — headers without extensions bypass the ledger and the isolated landtree sync.
- hub2 allowance: CCharVoiceMan hard:mangled_c +1 (CCharVoice dtor ref for Q2-lite hand rows) — remove with the CfObjectActor batch.

## 2026-11-30 — wave WRTTI3 review (5 land, 9 hold, 1 retry-ds, 5 drop)
- **CScnItem base class (WRTTI3-12/-13, held):** CScnItemId, CScnItemAnim and CScnItemCameraNw4r
  share one polymorphic base (`__RTTI__8CScnItem` at .sdata 0x806624D8, `{name, 0}`). Its slots
  after the dtor are shared no-ops (`scnItemIdNoopB__Fv`, `ScnCamNw4r_EmptyHook48__Fv`,
  `scnItemIdNoopA` live in the CScnItemId/CScnItemCameraNw4r TUs and appear unoverridden in the
  CScnItemAnim vtable), so they are `CScnItem::` virtuals, not per-class overrides.
  CScnItemPool.cpp has its own 51-slot `class CScnItem` view. This needs one canonical
  `monolib/scn/CScnItem.hpp` (Opus header task) before any per-TU retry; 12 and 13 each
  invented a conflicting CScnItem.
- **CModelDispEquip third base (WRTTI3-18, held):** the retail vtable at +0xB4 has 7 slots that
  point at ModelDispEquip_* functions (RefreshEquipRef, ReplaySlotAnims, HandleSlotCmd,
  Noop1440, Noop1318, ClearAnimPtr) and the +0x88 IActParamEvent sub-table has thunks for
  slots 0/1/3/4/7. Those functions are CModelDispEquip overriders of the IActParamEvent slots
  and of a real (unknown) third interface. Identify that interface (its RTTI is not in the
  hierarchy, so it is a private base) before retrying.
- **C-ABI ctor shims (WRTTI3-05/-07, held):** `__ct__CSimpleEveTalkWin` / `__ct__CMenuBattleDamage`
  are unmangled retail ctor names. The accepted pattern (WRTTI3-04/-09) is a real member ctor plus
  a rename `__ct__X=__ct__<mangled>` in the .renames file; retry with that.
- **reslist dtors (WRTTI3-00/-19, held):** both respecialize `_reslist_base<T>` per TU and
  delete `(u8*)mList - 0x10` by hand. Retail's pool delete with a 0x10 cookie means the shared
  reslist.hpp dtor should use `delete[] mList` over an element type with a dtor. Needs one
  reslist.hpp design pass (same as the WREG10-09 note) before these units can go real-class.
- **WRTTI3-15 (dropped):** real `cf::CfRes` / `CTTask<cf::CfResTask>` make MWCC re-store the vptr
  in the dtors (100% -> ~83%), while retail has no re-store. Worth an Opus look at whether the
  retail base dtors are inline-empty (IWORK_EVENT_INLINE_DTOR-style) for these classes.
- **WRTTI3-01/-02/-16 (dropped):** blocked on cross-TU scope: CCharVoice (Q2-lite), the
  CMenuPassiveSkill + CfGimmickEne callers, and the CtrlMoveNpc base ctor/hook symbols. Plan
  them as multi-file tasks.

## 2026-11-30 — wave WREG11 review (3 land, 2 hold, 8 drop)
- **WREG11-08 salvage (held, volatile-steer):** `BattleWork_CopyPairToWork` retail stores the pair
  straight into `*gpBattleCtrlStateWork` (+0x0..+0x14, then `stb 1` at +0x18); the in-tree
  `*(u32**)p` deref is wrong. The fix `dst = (u32*)gpBattleCtrlStateWork` is right, but the
  second sda21 load was only reached by making the global `volatile` TU-wide. Retry the semantic
  fix without volatile (try a typed `CtrlStateWork` member write or an accessor inline as the
  re-read); land at any % ≥ current if natural.
- **WREG11-03 (held, open-coded-inline):** the iterator → raw `mStartNodePtr` walk is the steer.
  The inline `field_0x20 ? &field_0x20->voice : (CCharVoice*)field_0x20` ternary on its own may
  be enough; worth one retry with the iterator kept.
- **CVoiceHandle → CCharVoice upcast (header design, Opus):** every CVS_THREAD_* file hand-expands
  `h ? &h->voice : (CCharVoice*)h` (the codegen of an implicit derived-to-base conversion with the
  base at +0x3E9C). If CVoiceHandle (or the actor class) really derives from cf::CCharVoice, the
  whole family collapses to `TryRequestVoice(self, self->field_0x20, id)`. Check the RTTI
  hierarchy for a CCharVoice base before more voice-thread waves.
- **Bounds-expansion family `v` temp (code_804B2FF0, landed WREG11-01):** ColiExpandSphere /
  ColiExpandPoint / ColiExpandCapsule / CColiBoundsPoint use `f32 v; f32 r = p->radius; v = p->pos[i];`
  on the max check only (steer-temp shape, applied to half the parallel expressions). Accepted as
  in-file precedent; audit the whole family once a natural radius-first form is found.

## 2026-11-30 — wave WRTTI4 review (2 land, 2 hold, 10 drop)
- **WRTTI4-05 salvage (held, dropped-vptr-store):** the `CActInput <- CtrlBase <- CtrlAct <- CtrlEnemy`
  header chain and the dtor vptr-store removal are right, but flat `__ct__cf_CtrlEnemy` (FULL_MATCH)
  lost its retail vtable store (0x80087FA0). Needs a multi-file task: real `cf::CtrlEnemy(void* parent)`
  ctor over a real base ctor (`__ct__800D10DC`) plus its callers, then the header chain lands with it.
- **WRTTI4-11 (held, hand-vptr-store):** CKizunaCur/Line/Info made virtual while the flat
  `__ct__CKiz*` keep `*(void**)self = lbl_vt` stores, and `rebuildKizLine` uses a `u8 lineBuf[]`
  cast alias. Needs real ctors + the CMenuKizunagram.cpp caller update (multi-file task); the
  `CKizunagram : IWorkEvent` + virtual OnFileEvent part is fine on its own.
- **WRTTI4-12 (landed) cleanup:** CfScript.cpp/.hpp have orphaned comment fragments from the
  patch (".bss" block header, "Sized [8]" note, "Unmangled retail symbols…" lead line). The
  getInstance `__construct_array` + premangled `__ct__/__dt__Q22cf8CfScriptFv` decls look like a
  function-local `static CfScriptManager` with a `CfScript mScripts[3]` member; try that idiom.
  2-byte .sdata residual: compiler RTTI at .sdata+0x10 vs retail +0x8 (regain later).
- **Blocked, plan as multi-file / prestep:** WRTTI4-03 (CLibCri.cpp caller of flat
  `__ct__CLibCriMoviePlay`), -06 (cf::CtrlNpc vtable 0x80527B38 / RTTI 0x80661C40 owned by adjacent
  splits), -13 (CfCam real-class RTTI appended after TU sdata/rodata, split prestep), -07/-08
  (CfObjectImplNpc / CfObjectImplWalker hierarchy headers; Walker has 63 fictional vf* slots),
  -10 (reslist.hpp hub, same as WRTTI3-00/-19 note).
- 2026-11-30 TOOLING GAP (pack owned files): WSTR1-07 targets func_8008372C, defined in src/kyoshin/cf/CfGameManagerUnityHelpers.hpp (unity header included by CfGameManager.cpp), but `<task>.files` listed only the .cpp → its edit showed as STRAY in WUNIT1 collect and stopped that wave. pack/wave prep should add the header that actually defines the target symbol (scan includes for the definition). Supervisor appended the header by hand.

## 2026-11-30 — wave WUNIT1 review (7 land, 6 hold, 3 retry-ds, 6 drop)
- **TOOLING BUG (wave collect re-run):** `wave collect WUNIT1` ran twice. The first pass restored the tree and saved
  `<T>/final/`. The second saw tree == orig, classified every row `drop / no change`, and *unlinked*
  every patch it had written (summary.tsv has each row twice). The reviewer rebuilt the patches from
  `<T>/orig` + `<T>/final` with `wave.screen()` (/tmp/xb/scratch/recollect.py). Fix: `collect` should refuse
  when `collected.done` exists (or read `final/` instead of the tree) unless `--force`.
  `wave_history.jsonl` also has 82 WUNIT1 lines, including the bogus `drop` rows, so selection may
  skip these symbols at the current sha.
- **nw4r g3d RTTI macro (header design, Opus):** `NW4R_G3D_RTTI_DECL_DERIVED` only declares
  `IsDerivedFrom`. Real nw4r defines it inline as `other == GetTypeObjStatic() ? true : BASE::IsDerivedFrom(other)`.
  As a stand-in, `static *BaseIsDerivedFrom(TypeObj)` helpers have spread across g3d_scnobj/scnroot/anm*
  (WUNIT1-15 tried to add one more to g3d_scnmdlexpand). Fix the macro once, then delete the helpers.
- **LSC_CallStatFunc signature (callee-signature task):** lsc_svr.c `lsc_StatEnd` reaches 100%
  only when the call passes no argument (WUNIT1-28; the reviewer stripped that part). lsc.c defines
  `void *LSC_CallStatFunc(void *h)` with a `return h` steer comment. The real definition is probably `void LSC_CallStatFunc(void)`.
  Fix the definition and both callers together.
- **Real-class candidates (rtti-real wave):** CSimpleEveTalkWin (WUNIT1-06 reached 100% with a member
  ctor + `new (workMem)`, but the vptrs are still hand-stored) and CScnLightMan (WUNIT1-10).
- **mw_sfd_start_ex (CRI):** matches only through a `cur != 0 || pause != 0` steer (held). The real
  shape is still unknown.

## 2026-11-30 — wave WCLEAN1 review (20 land, 4 hold, 6 drop)
- **Callee-signature prestep (header owner, one batch):** most WCLEAN1 blocks/holds share one cause:
  placeholder-`Fv` members that really take a hidden argument in r3 (no `this`). Make them
  `static` with the real parameter (placeholder names get renames, like WCLEAN1-03/-12/-26), then
  re-run cleanup on the callers:
  - `mpfsys::UnkClass_80471EC8::setFogIndex(u8)`, plus resetTevSwap/setupGfxMode*/applyAmbient
    (WCLEAN1-07 held, -08, -24);
  - `cf::CfGameManager`: getEventValue40(u32), loadPartyResources/resetGameFlags/processMapChange/
    stubEmptyC(int), getEffectFlagState, setEventManagerValue 2-arg, isSceneReadyForInput
    (WCLEAN1-15 held, -16 partly, -17, -14);
  - `CLibCri` stream API: stopStream/getStreamVolume/isStreamActive(s32 handle) as statics
    (WCLEAN1-27 held, -13);
  - `cf::CActorParam` 25 virtual slots with r4/f1 params (WCLEAN1-29); CMCEffCrystal::isFinished
    returns int, not u8 (WCLEAN1-00).
- **New hold shape `scalar-this-cast`** (3 holds in one wave: 07/15/27): when a premangled callee
  takes its argument in r3, the worker casts the argument to `Class*` and uses it as `this`. This is a candidate
  ban counter (pattern: `((Class*)<non-pointer expr or literal>)->method(`) via xb-rule-curator.
- **CfGameManager hidden-this getters:** `cf::CfGameManager::getInstance();` with the result discarded,
  followed by a free `isGlobalCamFlagSet(x)` (CfObjectImplWalker, CVision), is really
  `getInstance()->isGlobalCamFlagSet(x)`. Make isGlobalCamFlagSet a member.
- **CCol6System follow-up:** mSysWin1/2 are now real `CSysWin` members (WCLEAN1-01). About 20
  `reinterpret_cast<CSysWin*>(&mSysWinN)` casts and the raw `CSysWinData*` views in CCol6System.cpp
  are now redundant, so they can go in a cleanup pass. The flat `__dt__11CCol6SystemFv` still calls
  `__dt__7CSysWinFv` by hand.
- **WCLEAN1-00 retry:** the rand31 cleanup is correct, but it needs `(s32)` on every `rand31()` used in `%`/`/`
  (the u32 return changed the 2359/2388 hunks). It is a cheap re-run once the isFinished return type is fixed.

## 2026-11-30 — wave WSTR1 review (8 land, 3 hold, 2 drop)
- **WSTR1-28 retry candidate (mineUpdatePoint):** the mFlagCount bitfield store and the bit-16 LOD
  test (was `>> 15`, a real semantic fix) are good. Redo the BDAT byte truncation without
  `*(u8*)&raw` (held as cast-addr-alias). Try `u8` returns or the real getBdatStringColumnValue type.
- **WSTR1-26 retry candidate (nw4r ArchiveFontBase::ConstructOpAnalyzeTGLP):** keep
  `(sheetFormat & 0x8000) != 0` and `sheetFormat &= 0x7FFF` (nw4r shape). Drop the
  `(int)i < (int)n` casts. Longer term this function should use real ConstructContext/CachedStreamReader
  members instead of `field_0x..` offsets (header task).
- **WSTR1-29:** lbl_eu_806677E4..F8 are still cross-TU pool externs; same split debt as the
  "CfMapItemManager tail -> CActorParam" item above.
- **WSTR1-18:** the residual cmpi/li order in ~UnkClass_800B0AD8 is said to need a different MWCC
  version (Wii/1.1). Check the unit's compiler flags before retrying.
- New shape slugs: `hand-unrolled-loop` (WSTR1-23, CRI), `compare-cast-steer` (WSTR1-26).
- **WUNIT1r follow-ups:** (a) CTaskColiManager (16 landed): the header now declares `static create()` with no arguments,
  but the body is still the pre-mangled `extern "C" create__16CTaskColiManagerFv(parent, scene, view)`
  (CTaskGameImports.hpp declares the same symbol). Unify on one real 3-parameter member + a rename (the
  WUNIT1 first attempt did this) together with the CTaskGame.cpp caller. `CColiWalkStateObj()` still writes the
  CColiProc head through a `CColiProcLocal*` view; use the real CColiProc member once it is named.
  (b) requestOrderConfigVoice (12 held twice): byte-identical stream only with a single-use inline for the
  second resolver; a decision for the human/Opus on whether two original resolver helpers are plausible.

## 2026-11-30 — wave WCLEAN2 review (17 land, 5 hold, 8 drop)
- **CfGameManager.hpp hub arity (blocks WCLEAN2-00/06/07/10/11/13/14 and parts of 01/09/17/19/21/22/27):**
  most remaining premangled `…__Q22cf13CfGameManagerFv` hits are zero-arg non-static members in the
  read-only hub header while retail passes r3/r4/f1 args, so they need real static/param signatures. This
  needs a single-owner hub-header task (Opus design) before another cleanup wave on cf/ is useful. Also:
  `getQueuedFileEventCount()` is declared `UNKWORD`, but callers compare unsigned (WCLEAN2-19 needed a `(u32)`), so it should return u32.
  `createPicture` (CLibLayout.hpp) is declared as a no-arg member, but the retail call passes the 'timg'
  TPL in r3, so it is probably a static with a param (WCLEAN2-05 hold).
- **Resubmit candidates (good halves of held patches):** WCLEAN2-05 Pane::AppendChild x12 (drop the
  createPicture hunks); WCLEAN2-01 `~UnkClass_800B0AD8` real dtor + AD8Wrapper removal (drop the
  `(CfGameManager*)&iter` getObjectNodePtr calls; getObjectNodePtr really belongs to the iterator type).
- **CCol6System tempW/tempW2:** `u8 tempW[0x3C]` + `__ct__7CSysWinFUc`/`__dt__7CSysWinFv` should be a real local
  `CSysWin tempW(2);`. The reviewer stripped the `reinterpret_cast<CSysWin*>(tempW)` dtor hunks from WCLEAN2-02.
- **MPFDrawDisplayList::checkProbeRange** is called on an `MPFDrawSlot*` cast to MPFDrawDisplayList, so it is probably a
  slot-class member (pre-existing cast, now in member-call form after WCLEAN2-03).
- **CfObjectEff Fv overriders (WCLEAN2-25 held):** they are virtual overrides with real args. The proper fix is
  to declare them in the CfObjectEff/CfObject class with real params and rename the symbols to the real member mangling.
- New shape slugs: `foreign-this-cast` (05), `borrowed-header-decl` (16, 23), `padded-free-fn-rename` (25).

## 2026-11-30 — wave WCLEAN4 review (26 land, 6 hold, 8 drop)
- **Reviewer-trimmed patches; the gate must confirm bytes:** 07 (dropped `getInstance()->isSceneReadyForInput()`, which adds
  a bl retail does not make at 0x80088558; isSceneReadyForInput is a non-static member that needs a static/real signature),
  20 (dropped the include swap to code_800B06A4.hpp for nw4r::db::Warning; include the real nw4r db header instead),
  22 (dropped `((UnkClass_8045F564*)mMemRegion)->~`; CMenuBattleCommu::mMemRegion should be typed UnkClass_8045F564),
  25 (CArtsInfo body copy reverted; see 27), 26 (dropped `((CLibLayout*)picture)->createPicture()`; same createPicture
  static-signature issue as WCLEAN2-05), 13 (comment restored), 29 (auto-held for mangled_c +1; block form restored).
- **KyoshinHeap_GetField44 decl conflict (blocks real CArtsInfo.hpp in CMenuArtsSet.hpp, WCLEAN4-27 held):** declared
  `u32` in CArtsInfo/CSysWinBuff/CCollepedia/… and `int` in CItemBoxGrid/CMenuKizunaTalk/CMenuPlayAward. Unify on one
  canonical decl (sigs census). Then include kyoshin/CArtsInfo.hpp and redo the CArtsList ctor CArtsInfo copy (WCLEAN4-25 had it).
- **Temp-assign idiom left open-coded:** CMenuMakeCrystal::Init (WCLEAN4-11: `CBgTex bg(0);` + member copies into
  mBgTex/MCTailState should be `mBgTex = CBgTex(0);`), CMenuGetItemMulti (WCLEAN4-28: `mSystemWindow = CSysWin(2);`).
  The CSysWin(n)-temp form matched in CMenuKizunaTalk/CArtsList.
- **CRsrc.cpp (WCLEAN4-04 held):** turning the convertToRsrcData/isSameName/build premangled calls into member calls
  needed optimize_for_size extended over entry/isExistFile (likely to stop auto-inlining). Needs a non-pragma explanation;
  check how retail kept CRsrc::convertToRsrcData out-of-line.
- **UnkClass_8047CD0C::allocFreeNode (WCLEAN4-03 held):** CtrlMoveBase reaches it through CCtrlMoveMgr2F2C (a view of
  the same object at CfGameManager+0x2F2C). Merge the view into the real class (CtrlMovePC.hpp conflict) before memberizing.
- **LOD dispatchLodPick (WCLEAN4-15 held):** called on LODTypeDesc18*, so it is probably a member of the type-desc class, not UnkClass_8046368C.
- **CMenuKizunagram (WCLEAN4-23 held):** mPcKizunagram/mSub98 are typed as view structs; type them as the real
  CPcKizunagram/CKizunagram, then the dtor calls need no casts. KizunagramIsHidden has a decl conflict (int vs the CPcKizunagram.hpp decl).
- New shape slugs: `local-class-copy` (03/27), `pragma-region-steer` (04), `extern-label-rename` (09).

## 2026-12-01 — wave WCLEAN3 review (23 land, 1 hold, 6 drop)
- **Reviewer-trimmed patches; the gate must confirm bytes:** 02 (junk `//` lines), 06 (comment justifying premangled
  dtor imports), 07 (truncated comment reverted), 10 (OnFileEvent memberization dropped, see below), 14 (func_80086B5C
  call + rename dropped), 29 (CfScriptManager instance rename dropped). Renames removed from 14/20/22/29; the originals
  are in /tmp/xb/waves/WCLEAN3/orig_patches/.
- **Renames that leave cross-TU references are a recurring worker mistake** (new shape `stale-xref-rename`). `.renames`
  only rewrites symbols.txt, so every TU that still uses the old name breaks. Worker guidance: grep src/libs/include for
  the old name before queuing a rename. A gate check (rename old name still referenced in gated sources → reject) would
  catch it mechanically.
- **func_80086B5C → Fiii (JP evidence: `func_80086B5C__Q22cf13CfGameManagerFiii`):** needs one coordinated
  callee-signature task: the definition in CfGameManager.cpp plus callers in CSkipTimer, CTaskREvtSequence(.hpp), CTaskGameCf,
  CTaskREvent(.hpp, which passes only 2 args), CREvtCamera, then the rename.
- **UnkClass_8047E110 memberization (WCLEAN3-05 held):** the patch is good except that the callers in CWalker.cpp
  (lines 83–91 decls; they call through `lbl_eu_80658560`, which should be typed as the UnkClass_8047E110 instance) and
  CWalkerSet.cpp:111/124 must be converted in the same plan. The renamed signatures are synthetic (JP is also Fv), so
  callers' param types decide; code_8047D2AC's decls disagree (u16 vs s32, f32 position in rebuildWalkBox).
- **CfScriptManager instance:** JP names 0x80574110 `instance__Q22cf15CfScriptManager`, so make it a real static data
  member `cf::CfScriptManager::instance` (not a global spelled with the mangled name), then rename lbl_eu_80570918.
- **CPassiveSkill::OnFileEvent:** retail is a member of the global `CPassiveSkill`, but the body uses UI::CPassiveSkill's
  layout. Find out how the two classes relate (same object? base?) before memberizing; a `(UI::CPassiveSkill*)this` view is not acceptable.
- **Vtable label renames (20, 22):** lbl_eu_80526458 (CActParamAnimGame), lbl_eu_805359B0/D4 (CfGimmickWarp vtable +
  hierarchy) need the real-class route (compiler-emitted vtable), not symbols.txt renames under hand-vtable sources.
- **CfGameManager.hpp hub signatures** remain the main blocker (01/03/08/18 dropped; most PARTIALs cite them):
  getEventHalfwordPair, queueEventId, getEventValue40, setEventManagerValue, getGimmickListHead, getBdatEntryColumn,
  syncFieldData, isAnyFieldFlagSet, getCameraDataBlock, getControllerValues are non-static void() but take r3/r4 args.
  getQueuedFileEventCount returns UNKWORD but retail compares unsigned (WCLEAN3-25 cast); make it u32. One Opus hub-header pass would unblock many cleanup targets.
- **CDeviceFile::getFileSize** is called with 2 args at retail (18, 29); the canonical header has 1. Check the real signature.
- 2026-12-01 HUB3 (CfGameManager.hpp signatures + CDeviceFile::getFileSize(const char*, int)): Opus design /tmp/xb/hub3/design.md; staged as /tmp/xb/orch/hub3.multi (patch /tmp/xb/plans/HUB3.patch, 9 renames). Land in the quiet window after WCLEAN5/6/7 (no new waves until then); if files drifted, re-run /tmp/xb/hub3/transform.py + transform_devfile.py. Expected −227 premangled / −66 premangled_c_decl / −42 mangled_c; unblocks 38 of 42 trapped cleanup tasks. getFileSize FPCc→FPCci renames accepted (r4 forwarded; Cri sibling FPCci).
- 2026-12-01 cp51: extab baseline CVision 17 -> 18 raised by supervisor. WCLEAN3-21 converted `extern "C" __ct__Q22cf7CVisionFv(self)` to the real `cf::CVision::CVision()` (faithful; ctor already ✗ 0x2D4 vs 0x2C8); the real ctor adds one decomp-only extab record (0x801A4AC0). Regain when the CVision ctor (novtable hand vptr store, __construct_array slots) is matched.

## 2026-12-01 — wave WCLEANP review (DeepSeek cleanup pilot: 0 land, 1 hold, 1 retry-ds, 3 drop)
- **WCLEANP-01 retry:** the rand31__Q22ml6MTRandFv removal is good, but three sites hand-expand `MTRand::rand(int max)` (MTRand.hpp:96) through an invented `rng` local. Retry with `getInstance()->rand(n)`. CMCEffStart.hpp `u8 isFinished()` makes callers zero-extend; retail callers don't, so the real return type is likely `bool`/int-width. Needs a callee-signature task on that header.
- **New shape `hand-adjustor-thunk` (WCLEANP-03):** evtFlagEventDtorThunk / evtRenderBeforeThunk / evtRenderDtorThunk5C (0x80167898..A8, invented names in US and JP) are compiler MI adjustor thunks. Sibling classes have retail `@92@cbRenderBefore__9CMainMenuFP4CScn` and `@92@__dt__...`. The real fix is to give cf::CTaskREvent its IScnRender (+0x5C) and flag-event (+0x58) secondary bases so MWCC emits `@88@`/`@92@` thunks, then rename them in symbols.txt. This needs a header-design task (rtti-real style).
- **WCLEANP-00:** CfGameManager::getInstance singleton: the worker says the true shape is a guarded function-local static in CfGameManagerUnityHelpers.hpp (20 extern "C" sites). This is a hub-header task.
- **WCLEANP-02:** getObjectNodePtr/linkItemNode look like C-linkage free functions (retail bodies use r3/r4 only, and callers set no `this`). Verify and fix the decl. The CfObjectPc.hpp:78 CActorParam_updateTick overload conflict (MWCC 10197) blocks the CfObjectPc ctor.
- **WCLEANP-04:** forwardMpfCallB/C in monolib mpfsys/MpfMapPart.hpp should take `int` (r4 forwarded to UnkClass_80471EC8::clearFlag/setFlag(int)), and CLibLayout::createLayout should be `static` in CLibLayout.hpp. These are cheap callee-signature tasks.
- Several WCLEANP-03 blockers can be fixed in headers: CLibCri isMovieGlobalPaused/isMoviePlaying return values (void in CLibCri.hpp), CfGameManager getGimmickListHead/getGimmickList, and the field_0xF0 type for flushMpfBuffer. Check whether HUB3 already covers the CfGameManager ones.
- WCLEANPr-01 landed partially: 3 `rand31__Q22ml6MTRandFv` sites are left, two `count != 0 ? rand31() % count : 0` and one more. They should become `getInstance()->rand(count)`, but the worker kept them premangled to stay byte-identical. Also, the `(s32)getInstance()->rand31() % N` constant sites across CModelDispMakeCrystal.cpp are probably `rand(N)` originally. That is a cheap follow-up cleanup.

## 2026-12-01 — wave WORA1 review (regalloc-oracle wave: 2 land, 1 hold, 1 retry-ds, 4 drop)
- **Oracle yield:** none of the landable patches used the compiler oracle as a lever. 02 and 06 are real source-shape fixes (wrong member, inverted gate, misplaced block). The oracle only served to confirm 4 regalloc BLOCKEDs (01/03/04/07) and the residuals of 00/05. It was useful for triage but produced no matches.
- **WORA1-05 (CfCam):** two follow-ups. (1) The six advanceFollowCam float literals reloc to pool slots lbl_eu_80666318/8066636C/806662D8/806662F0/8066629C/80666300. Either the CfCam .sdata2 pool split/ownership is wrong, or the literals belong to another TU's pool. Fix that through the split, not with externs. (2) cfCam_copyBlock16 (11.1%) copies an ml::CQuat (callers: CfCam.cpp:3150, CfGameManager.cpp:2783/2796 declare it `void*, void*`). The real signature is probably `(ml::CQuat*, const ml::CQuat*)` or a struct copy; retyping to u32* plus reinterpret_casts at the call sites was held. This needs a callee-signature task that covers all three callers.
- **WORA1-00 retry:** use the real cf::CfObject::setPointEnabled slot 0x158 instead of a filler-padded fake interface.

## 2026-12-01 compiler-version census (tools/coop/census_compiler_version.py)
- Landed: mwsfdsst.c (NEON3) and mwsfdset.c -> mw_version "Wii/1.1" (byte-exact; consistent with sibling mwply objects).
- HELD: CriWare mps_dec.c -> "Wii/1.0a" gains MPSDEC_DecHdMpeg1 (7->8/11) but Wii/1.1 does not; no other CriWare object uses 1.0a. Decide once the other 3 mps_dec functions are worked (patch /tmp/xb/plans/CV-CriWare-src-sofdec-sfdcore-mps-mps_dec.patch — regenerate with the census script, /tmp is volatile).
- Fuzzy-only gains under Wii/1.x (no new ✓ yet): mpv_err.c 97.25->99.88, mpv_slice.c 98.33->99.92 and other sfdcore/mpv units — strong hint libmwsfdwii's default compiler (GC/3.0a5.2) is wrong for much of the lib; consider a lib-level switch once a sweep with source fixes confirms no ✓ regressions.
- kyoshin/code_800B06A4.cpp: Wii/1.0a or 1.1 gives +4 net ✓ (201->205/253) but regresses at least one function — investigate (mixed-compiler split? wrong split boundary?).

## 2026-12-01 — NEON4 batch (Neon matching: 2 DONE, 2 callee-signature)
- FIXED (landed CFLOORMAP-RET): CFloorMap::GetActiveFlag58/GetField208Gated/GetField208Plain return int, not u8 (callers cmpwi, not clrlwi.) -> MapSelectSCHandleInput ✓.
- OPEN lsc: libs/CriWare/src/adx/lsc/lsc.c LSC_CallStatFunc is a steered definition (`void *LSC_CallStatFunc(void *h)` + `return h` + `#pragma peephole off`). Real shape is very likely `void LSC_CallStatFunc(void)`; with it lsc_StatEnd in lsc_svr.c reaches 100% (Neon verified). Needs a two-file task (lsc.c + lsc_svr.c) that re-matches LSC_CallStatFunc without the fake param/pragma (try the oracle + compiler-version census: the peephole lwzu fold may be a GC-vs-Wii compiler difference). lsc_StatWait also has a 1-insn residual (redundant retail `li r0,1` between stb/stw).
- **WORA1r-00 held (open-coded-inline).** Keep the good part: the walk calls the real `cf::CfObjectPc::setPointEnabled` through `static_cast<cf::CfObjectPc*>(player)`. Retail's null-checked -0x3E9C adjust is byte-verified, and this replaces the fake PlayerVirtualInterface/PlayerObjectContainer chain. Re-land it alone as a cleanup, with both sites still calling the helper. The faithful fix for the r30/r31 difference is hub-level. `CfGameManager::updatePlayerContainers(u32)` should be a real inline static member: guarded-static getInstance plus the walk, as in the WCLEANP-00 singleton note. loadFieldPartyState would then call it, and MWCC would emit both the inlined copy and the out-of-line copy. Do not hand-duplicate the loop.

## 2026-12-01 — wave WCLEAN8 review (cleanup after HUB4/HUB5: 4 land (01 trimmed), 8 drop)
- **WCLEAN8-01 trimmed:** the placement-new hunk for `cf::CfObjectPc` in spawnMaskedObject was stripped as [shape:manual-placement-new]. spawnMaskedObject is currently the same size as retail (0xC74), and `new (mem)` grew it by 0x1C, plus 0x24 of extab. The faithful form is probably the monolib heap operator `new (heap) cf::CfObjectPc` (MemManager.hpp). Its sibling sites (`__ct__Q22cf13CfObjectModelFv` and others) have the same shape, so try them together and verify the extab.
- **8 of 12 tasks were blocked on hub headers, so the cleanup wave is starved until a HUB6 batch lands these.** Each item needs retail arity and static-ness taken from the relocs:
  - `include/kyoshin/cf/CfGameManager.hpp` (single owner): make these static with their real arguments: queueBdatTextB(r3,r4,f1), func_80080888(r3,r4), setResourceFlag(r3,r4), func_8007C374(r3,r4,r5,f1), func_8008566C(r3,r4,r5), func_80085FB8(r3), func_8007F1FC(r3,r4), isFieldTransitionReady/isVisionPackLoaded (r3 passthrough), initParticleSystem (takes `li r3,8`, returns bool). Fix the return types of getGimmickListHead/getGimmickList (pointer) and getObjectNodePtr/linkItemNode (they take args). Type `field_0xF0` as the real UnkClass_8047BB54 rather than the 1-byte placeholder UnkClass_80083298SubF0. The singleton getInstance should be an inline guarded static (WCLEAN8-00).
  - `monolib/mpfsys/MpfMapPart.hpp`: forwardMpfCallB/C take an LOD index in r4. This needs a rename fanout to CCol6System, pluginCfs, CfObjectMap and the monolib definition (WCLEAN8-03/08/09).
  - `monolib/mpfsys/MpfDrawState.hpp`: applyAmbient/resetAmbient/enableAlphaBlend/loadLayerMatrix/setFogIndex and the 8 Fv helpers used by MPFDrawDisplayList should be static (WCLEAN8-04/06).
  - `CLibCriStreamingPlay.hpp` / `CLibCriMoviePlay.hpp`: the 4-byte Fv thunks should be static members, and `CLibCri::isMovieGlobalPaused` should return a value (WCLEAN8-05/07, WCLEAN1-13).
  - `CHelpManager.hpp`: the CHelp_*TIPS classes need real vtables, not novtable (WCLEAN8-10). CfRes/CfResTask need real vtables and ctors (WCLEAN8-11). cf::CTaskREvent needs a real ctor (WCLEAN8-05).
- MPFDrawDisplayList: setPlainDrawNode/setColorDrawNode/paintDrawNode still use placeholder Fv names with hidden args. They are called from other TUs, so memberizing them is a multi-TU rename task. scanBillboard keeps a foreign-this cast.

## 2026-12-01 — wave WCLEAN9 review (cleanup: 10 land (07 trimmed), 2 drop)
- **WCLEAN9-07 trimmed:** stripped the hunk that changed `extern "C" void* createNpcActor__Q22cf13CfGameManagerFv(u32)` to C++ linkage. With no prior extern "C" declaration in scope, it only dodges `premangled_c_decl` and would remangle the reloc (`...Fv__FUi`). The real fix is hub-level: `CfGameManager::createNpcActor` is declared `void createNpcActor()` in CfGameManager.hpp:339, but retail passes an index (0xb5) and uses the r3 return.
- **The hub-header starvation from WCLEAN8 continues.** Of the 12 tasks, 9 stopped on read-only hubs. The HUB6 batch should add these items to the WCLEAN8 list:
  - `include/kyoshin/cf/CfGameManager.hpp`:
    - make getGimmickListHead/getGimmickList/spawnGimmickEntity/finalizeGameState/handleBattleEnd/clearBdatTextEntries/stubEmptyD static with their real return types (WCLEAN9-03);
    - getCamManagerData(r3), notifyBattleSystem(r3..), isEffectReady(r3..r6,f1), lookupEffectForResource(r3,r4,r5), cleanupMapEffects/notifyCameraManager (r3 passthrough) (WCLEAN9-10);
    - clearGimmickFlags should return the chain manager (WCLEAN9-09);
    - fix createNpcActor(u32) as above.
  - `src/kyoshin/cf/object/CActorParam.hpp` (33 TUs): about 24 UnkVirtualFunc virtuals are declared void()/void, but retail takes u32/float/u8/const CActorParam* args and returns pointers or u8. WCLEAN9-04 has the per-slot list. Fanout: rename each `Fv` symbol.
  - `src/kyoshin/cf/object/CfObjectEff.hpp`: setSubObject_/setEffEnable_/setEffPosVec_/setEffRotVec_/setEffYPos___/scaleVirt29__/callVirt19/25/32/C4/snapEffTarget/moveEffOfs___ need their r4 or f1/f2 parameters. thunkTear90__/thunkDtor90__ are still free C++-linkage definitions whose built names carry a `__F…` suffix. They are really compiler adjustor thunks for the 0x90 secondary base, so model the base properly (WCLEAN9-09).
  - `src/kyoshin/menu/CMenuArtsSelect.hpp`: needs `class CMenuArtsSelect : public CProcess` with a real ctor/dtor (WCLEAN9-07). `CTaskREvtSequence.hpp` needs the same CProcess base layout, and the CREvtMovie forward-declaration clash needs fixing (WCLEAN9-03).
  - CETrail (monolib effect): model it as a real class with a virtual dtor and reslist<CETrail::POINT>, so the 8 hand vtable/RTTI labels become compiler-emitted (WCLEAN9-08).

## 2026-12-05 — cloud, first session after Checkpoint 59
- **Two source idioms fix lone commuted float ops**, now in MWCC_PATTERNS: float truthiness for compares against 0.0, and `/ 2^n` in place of `* (1/2^n)`. Both are what the original authors most likely wrote, so they are taken as faithful, not tricks.
- **KPAD (RVL_SDK) ◇ cause found, not landed.** Retail text order differs from the source (reset_kpad, KPADEnableAimingMode, calc_button_repeat ... KPADiSamplingCallback), and retail .sdata2 starts with 0.0f, 0.5f that were most likely created by functions the linker stripped before reset_kpad. Reordering the functions plus dropping the dpd_scale consts leaves only those 8 bytes different, but it costs KPADiConnectCallback its ✓, so it was reverted.
- **monolib/src/lod/UnkClass_80466348 and code_804645CC look like one retail TU.** The setAmbColor* functions read code_804645CC's .sdata2 (0x8066A620..0x8066A630) through extern labels, and MWCC never shares pool literals across TUs. Merging the two splits is the faithful fix; it is a larger job than a single landing.

- **CriWare placeholder blobs → real JP-named globals.** `mpv_vlc.c` and `sfd_mpvf.c` now define their `.bss`/`.rodata` objects under the CRI names from the JP map, and the us `.bss` splits for sfd_mpv/sfd_mpvf/sfd_ply follow JP. Policy: when the JP map names objects inside a us/eu `lbl_eu_*` blob, split the blob and use those names; it is the retail-faithful source shape and it fixes the `addi base,0` vs `mr` residuals. Still open: us `sfd_mpv.c` `.bss` starts at 0x80606e20 and swallows 0xCD8 bytes of other TUs' objects (SFLIB_libwork, sfmps_libwork, copy_sj_error, …); JP starts it at `sfmpv_work`. Moving those into their own TUs is the next step there.

## 2026-12-06 — vtable conversions
- **Arts classes** (CAttackParam/CArtsParam/_sArtsSet/CArtsSet/_sAttackSet/CAttackSet) are real virtual classes in one TU (CArtsParam.cpp). CVision still hand-builds CAttackSet/CArtsSet objects, so their vtable labels stay unrenamed until CVisionSlot is a real class.
- **CMdlLook/CMdlDynamics** are real virtual classes. The anchor-tag table and its "DCbal"/"DCpla"/"DCcyl" strings move to CMdlDynamics, as in JP. The g3d ResCommon null check is an inline helper, so its literals land after the vtable as in retail. The cost is .rodata/.sdata order: MWCC emits the typestr/RTTI at TU end, and retail's later strings are pooled literals and inline-assert "ref" params of functions not decompiled yet (buildMdlLookMatrices; the CMdlDynamics dict/ResCommon asserts). Data allowance taken; the bytes come back once that code is real.
- **Deferred families** (each needs every class at once): cf::CtrlBase (CActInput → CtrlBase → CtrlAct/CtrlEnemy/CtrlNpc/CtrlPc; the CtrlBase vtable belongs in CtrlNpc's .data, US split end 0x80527c08 as in JP), and CScnItem (Camera, CameraNw4r, Id, Light, LightNw4r, Model, ModelNw4r, Anim). CScnItem's default virtuals are inline in retail: `__dt__80482054` is `CScnItem::~CScnItem`, ScnCamNw4r_EmptyHook48 (slot 0x10), scnItemIdNoopA (0x14), scnItemIdNoopB (0x0C) and ScnCamNw4r_NullHook40 (0x1C) are its weak copies.
- **CfGimmick family**: CfGimmickJump is a real virtual class (GIM-JUMP, 7/9 ✓; moveRiders/runLift differ only in register colouring). Its .data is 0x2A long because it now uses the real `nw4r::math::FSqrt`, whose weak `@STRING@FSqrt__Q24nw4r4mathFf[@0]` strings the data gate cannot exclude: in us/eu symbols.txt they are still named `lbl_eu_80526300`/`lbl_eu_80526324` (JP has the real names). About 50 units hand-inline FSqrt as `Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300)` + `x * FrSqrt(x)`. The fix is one pass: rename both labels to the JP names and switch every hand-inlined site to `FSqrt`. Retail's kept copy says `"arithmetic.h"` for `__FILE__`, not `"math_arithmetic.h"`.
- **CTaskColiManager real classes (VT-COLIMAN, 2026-12-06).** CTaskColiManager and the walk object CColiManCall (was the hand `sColiTargetTable` vtable + `CColiWalkState` view + `gateMoverMove`) are real classes; MWCC now emits the task, walk-object and RTTI tables in retail order, create matches, extab matches, and `CColiManCall::Update` (implicit ctor, inline Update, so it lands after the sinit like retail) moved into this TU (`.text` end 0x804B9BC4, extab/extabindex extended by one entry). Open: `Coli_WalkReport` lost ✓ (85.4%, r7/r8 swap only): the old match came from a derived-to-base conversion out of the fake view, and only a no-op cast restores it; regain it from the real source shape. `Update` is 87.5% (VEC3LenSq work-register coalescing). `src` is still a u32 triple (`CColiSrcVec`) because retail copies it as words; the real type is probably a struct whose copy MWCC moves through GPRs. CCharVoice stays blocked until the CfObjectActor family is converted.

## VT-ANMEYE / VT-ANMUV / VT-MOUTH / MDL-LITERALS (2026-12-06)

- CMdlAnmEye, CMdlAnmUV and CMdlMouth are real virtual classes (compiler vtable/RTTI). Each costs
  .sdata bytes (24/24/28, allowed): retail emits `__RTTI__` between the TU's initialized pointer
  globals and the g3d `ResCommon::ref()` "ref" `__FUNCTION__` strings, which are still hand-defined
  here. Regain: make the g3d ResCommon/ResMat accessor assertions the real inline helpers so the
  "ref" strings become compiler-emitted (same item as CMdlDynamics).
- The "JUjaw"/"mtIris03" (CMdlMouth) and "JUview" (CMdlAnmUV) literals were moved back to their
  owning TUs as pointer initializers, with us splits corrected to match jp; the
  `CMdlMaterial_mtIris03Name` strlen dead-strip hack is gone.
- CMdlMaterial still has a hand vtable: its .data holds the vtable before 8 g3d_resmat_ac.h assert
  strings that are hand bytes; converting it needs those asserts to be real inline accessors too.

## VT-CLIB / VT-VIEWROOT / VT-LIBG3D (2026-12-06)

- CLib, CViewRoot and CLibG3d are real CWorkThread subclasses (novtable, hand vptr store and hand
  vtable/RTTI removed; `-RTTI off` and the CLib reloc-name/retire rules dropped). CLib gains 3 ✓,
  CViewRoot's dtor is ✓, CLibG3d is fully ✓. The `CException("CException\0\0CLibHbm…")` literal
  hack is gone; CLib owns its own name pool (us splits follow jp).
- CLibHbm owns its "hbm/jp|nd/hbm.arc" pointer globals and `sCurWpadChannel` again (they had been
  parked in CLibCriStreamingPlay / a #define).
- CViewRoot::create is still ✗ (0x1f0 vs 0x21c, the ctor inline differs).
- CWorkControl deferred: its literal pool holds flow names (CWorkFlowTvMode etc.) with no class
  anywhere in the tree, so the real RTTI/name order cannot be reproduced until those classes exist.
- VT-RSRCDATA: CRsrcData is a real CWorkThread subclass with a real ctor; `build` uses the shared
  `DECL_WORKTHREAD_CREATE`/`CREATE_WORKTHREAD` helper (the inlined create explains retail's early
  "CRsrcData" literal in a callee-saved register). 10/10 ✓.
- VT-FONTLAYER: CFontLayer has a real ctor/dtor and compiler vtable; its RTTI stays in CView (weak,
  as retail), and the CView `__ct__CFontLayer` retarget rule is gone. CDeviceFont allocates it with
  `new (MEM1) CFontLayer`.
- Remaining hand-vtable units after this pass are not single-inheritance quick wins:
  multiple inheritance with a second base at +0x1C4 whose RTTI base list omits that base
  (CDeviceFileCri, CLibCriStreamingPlay, CLibCriMoviePlay; CScnBloom/CScnFilter at +0x48), byte-blob
  catalog TUs (CGXCache owns a 4.5 KB shared .sdata2 pool and "DeviceSystem1/2" RTTI names),
  CWorkControl (unused flow names) and the family blocks (CScnItem, cf::Ctrl*, CfObjectActor/CCharVoice,
  CfRes/CfScript/ocUnit). The MI cases need one oracle experiment first: what source shape makes
  MWCC drop the secondary base from the RTTI base list.

## VT-FILECRI / VT-STREAMPLAY / VT-MOVIEPLAY (2026-12-06)

- Oracle findings (MWCC Wii 1.1, `-RTTI on`):
  - A *private* base is left out of the RTTI base list; public and protected bases are listed.
    Retail's lists for CDeviceFileCri and CLibCriStreamingPlay name only IWorkEvent and CWorkThread,
    so their `IException` base is private (`class X : public CWorkThread, IException`). CLibCri
    already used the same shape for `IErrorWii`.
  - Virtuals a class introduces or overrides from a secondary base are appended after the secondary
    group, which is why retail's secondary vtables read `[thunk dtor, thunk fn, ..., dtor, fn]`.
  - Thunks are named `@<offset>@<mangled>` and are always emitted at the very end of the TU, after
    weak inlines. A retail unit whose thunks sit in the middle of .text is really several TUs.
  - When the first base is not polymorphic, the class gets its own vptr at the point of its first
    virtual declaration (after the members declared before it), plus an empty primary vtable group.
- `IException` is `__declspec(novtable)` with an inline empty virtual dtor (retail's
  `__dt__10IExceptionFv` is that inline, weak in CDeviceFileCri).
- CDeviceFileCri, CLibCriStreamingPlay and CLibCriMoviePlay have real ctors, dtors, compiler vtables
  and thunks; the hand vtable/RTTI/base-list blobs and `UnkStruct_8044F65C` are gone. Both CLibCri
  children are built with `CREATE_WORKTHREAD`. The CLibCriStreamingPlay ADX status strings are
  literals again (they are the TU's string pool, after the RTTI name). CLibCriMoviePlay now has one
  header (the stale include-dir copy was replaced by the retail-verified layout; size is 0x668).
- Data dip (54.04% to 54.00% objdiff matched data): objdiff counts the weak RTTI/typeinfo copies a
  real class emits in every TU that sees it, which mwld discards at link time. The weak-dedup view
  (`run.py data diff <unit>`) shows MATCH for every converted unit and the link gate passes, so the
  dip is a reporting artifact, not lost bytes.
- CScnBloom is three TUs in retail, not one: its thunks sit mid-.text (CScnBloom ends at
  0x8049D7CC), and the sdata2 pool repeats 1.0f/0.0f three times (pools dedupe within a TU). TU1 is
  CScnBloom (filter: ctor, dtor, drawFilter, thunks), TU2 is CScnBloomBase (ctor, params, dtor,
  bright-pass), TU3 is the 0x94-byte CScnRootNw4r bloom object (InitWithView ... RenderHalfRes).
- **VT-SCNBLOOM (landed).** The three retail TUs are now real: `CScnBloom.cpp` (filter: `class CScnBloom : public CScnBloomBase, public CScnFilter`, ctor/dtor/drawFilter plus the `@72@` thunks), `CScnBloomBase.cpp` (parameters, `initParams`, bright-pass `extractBright`) and `CScnBloomView.cpp` (the 0x94-byte scene-root bloom, `CScnBloomView(CView*)` ... `renderHalfRes`; class name is a guess). us/eu/jp splits follow the thunk and pool boundaries; extab/extabindex split by entry count (3/4/6). CScnEnvLgtCtrl builds the filter with `new (...) CScnBloom` and `delete`, and CScnRootNw4r owns a `CScnBloomView*`. The blur-step conversions are plain `int` divisions now, so each TU's `.sdata2` pool matches retail exactly (the old `(f64)(u32)` forms and the extern `lbl_eu_8066AB20` were what forced the CGXCache-pool reloc rule). `tools/postprocess_reloc_names.py`'s `CScnBloom.o` pool rule is now inert; drop it with the next measurement-tool landing. Open: drawFilter (82.6%), extractBright (88.6%), renderCached (87%) and renderHalfRes (97%, 4 struct diffs).

## SCNITEM-VT — CScnItem family, stage 1 (2026-12-06)

- `monolib/scn/CScnItem.hpp` is the canonical base: `__declspec(novtable)`, every default virtual
  inline (weak copies kept by link order: CScnItemCameraNw4r for calcView/getResData, CScnItemId for
  update/apply), `getName` pure. CScnItemCamera/CameraNw4r, CScnItemId, CScnItemLight/LightNw4r and
  CScnItemAnim are real subclasses with compiler vtables, RTTI and ctors/dtors.
- CScnItemLight.cpp uses `-ipa off -inline noauto`: `-ipa off` puts the two vtables in retail order,
  `-inline noauto` keeps ~CScnItemLight out of the LightNw4r dtor (retail calls it).
- Accepted with allowances (reasons in the land log):
  - CScnItemCameraNw4r loses the weak `__dt__8CScnItemFv` copy retail keeps there; nothing in that
    TU references ~CScnItem in the rebuilt source. Regain idea: find which retail reference forced
    the copy (a deleting-dtor path or an array new/delete of a CScnItem view).
  - CScnItemLight `.rodata`: the item RTTI names pool as LightNw4r, Light (retail: Light,
    LightNw4r). Moving the class into the .cpp did not change it. The nw4r IScnObjCallback /
    ICalcWorldCallback RTTI names (0x80523ED8..F18) now sit in CScnItemModelNw4r's split, their
    owner once that class is real.
  - CScnItemModel/CScnItemModelNw4r hand vtables name the weak CScnItem::calcView/apply by their
    mangled names (premangled +). Temporary: stage 2 turns both into real CScnItem subclasses
    (CScnItemModelNw4r : CScnItemModel, ICalcWorldCallback, IScnObjCallback) and drops the tables.
- CScnItemAnim: the ResFile alignment asserts come from game code seeing `g3d_resfile_ac.h`
  (`NW4R_ASSERT(!((u32)p & 0x1f))`, line 60); modelled as `ResFileAC`. The "ref" vararg of the
  `g3d_resanmchr_ac.h` ResAnmChr::ref() assert is a pooled literal (`ResAnmChrName`). Unit is 6/6
  with data and extab matching.
- CLightEnv owns four separate CLight[8] banks (retail constructs and destroys each with its own
  __construct_array/__destroy_arr call); ctor and dtor match again.
- Stage 2 notes: CScnItemModel's slots 0x78 (nop), 0xC4/0xC8 (return 0) point at copies retail
  keeps in kyoshin TUs (`stepNone__Q22cf13CREvtModelObjFv`, `simVtableFalse3/4__FPv` in
  CModelDisp), and CScnItemModelNw4r slot 0x54 at `CfObjectMove_getStatusBit1678`: weak inline
  virtuals whose first kept copy is in an earlier-linked kyoshin TU. The trailing tiny functions
  0x8048A0B8..D4 (simVtableFalse/True/NopVoid/False2/GetValue7E4) are CScnItemModel's own weak
  inlines, emitted in reverse slot order.

## SCNITEM-VT — stage 2a: CScnItemModel is a real CScnItem subclass (2026-12-06)

- `CScnItemModel : CScnItem` with a compiler vtable (`__vt__13CScnItemModel`, key function the
  dtor). Its 33 slot functions are members now (renames in the land log). Slots 0x78/0xC4/0xC8 are
  out-of-line members defined at their retail spots in kyoshin TUs (CREvtModelObj.cpp,
  CModelDisp.cpp); 0x1C/0x54/0x7C/0xBC/0xC0 are inline, so MWCC emits the weak copies at the TU end.
- The members are real objects, which is what makes ctor, dtor and the ctor/dtor extab records
  match: `CScn80496B0C mChrAnim` (0x0C), `ml::CAttrTransform mTransform` (0x1F8), sixteen floats,
  `CScnEnvLgtData mEnvLight` (0x31C) and `CScnItemModel824 member824` (0x824, inline ctor; its
  non-inline dtor sits right after the model ctor and is auto-inlined into `~CScnItemModel() {}`).
- `ml::CAttrTransform()` only sets `mFlags = 0`: both retail owners (CScnItemCamera, CScnItemModel)
  store just the flags at the member and call `clear()` later in their ctor bodies. With that and
  `ml::FixStr<64> mName`, `CScnItemCamera`'s ctor became a mem-init list and matches.
- `CScn80496B0C` / `CScnChild80496B0C` / `CScnEnvLgtData` got member ctors/dtors (were address-named
  fragments). `~CScnChild80496B0C` is `inline` and defined in the .cpp: retail inlines it into
  `~CScn80496B0C() {}` and keeps an out-of-line copy for the ctor's EH cleanup. Open: the parent
  dtor still differs in addressing (retail walks `this+0x144` / indexes the second child), and
  retail's parent ctor has an EH action for `field_0x10` that ours lacks (MWCC treats the child
  ctor as nothrow here; retail did not). `CScnEnvLgtData()` is a regalloc swap away (i/offset
  counters r31/r30/r29 vs ours r29/r30/r31).
- CScnItemModelNw4r still duplicates the base layout with a hand table and three temporary
  mangled `extern "C"` names (ctor, vfunc4C, vfuncBC, getResData): stage 2b derives it from
  CScnItemModel (plus ICalcWorldCallback at 0x1464, IScnObjCallback at 0x1468).
- Landed as SCNITEM-VT2A. The 12-float material colour table (`sMatColorTable`, used only by
  scnImN4SyncMatCol) is defined in CScnItemModelNw4r.cpp now: MWCC emits a TU's vtables after its
  defined data, so retail's `[__vt__13CScnItemModel][table]` order means the table starts the next
  TU's .data. The us split now ends CScnItemModel .data at 0x8056DE50, as jp already did.
  CScnItemModel.o still carries a 0xC RTTI base list after the vtable; retail's linker stripped it
  because the kept `__RTTI__13CScnItemModel` copy is CfResPcImpl's.

## NW4R-AC-RESMAT — real g3d ResNode/ResMat accessor checks (2026-12-06)

- ResNode and ResMat (with ResGenMode and ResMatMisc) live in their retail "_ac" headers
  (`g3d_resnode_ac.h`, `g3d_resmat_ac.h`) and use `NW4R_G3D_RESOURCE_FUNC_DEF_AC`: an aligned ctor
  assert, `ref()`/`ref() const` that panic with "%s::%s: Object not valid." plus `__FUNCTION__`,
  and one `ResClassName()` per class (retail links one class-name copy per class). Lines are the
  retail `__LINE__` immediates (ResGenMode 175, GXGetCullMode check 223, ResMatMisc 243, ResMat 621).
  The const ref overload is declared first: MWCC parses deferred inline bodies last-declared first,
  which gives retail's non-const-then-const `__FUNCTION__` order.
- The hand Panic copies and hand "ref" strings are gone from CMdlMouth, CMdlAnmEye, CMdlAnmUV,
  CMdlDynamics, CMdlMaterial, CScnItemModelNw4r, CScnTexWorkMan, CScnEffectActNw4r, CScn_80496B0C,
  code_804B2FF0, CScnMaruShadowNw4r and CfObjectModel. Retail labels were renamed to the compiler
  names (`@STRING@<accessor>[@0]`, `__FUNCTION__$N`); the `$N` numbers are this tree's and move
  whenever an earlier header gains or loses a `__FUNCTION__` user, so re-derive them (scratch
  tool: pair each TU's `__FUNCTION__$N` with its `@STRING@` partner by accessor) after header edits.
- Open, unreproducible so far: retail puts each TU's `__FUNCTION__` "ref" strings after the TU's
  weak `__RTTI__`; MWCC (Wii 1.0/1.0a/1.1, GC 3.0a5.2; `-inline` auto/deferred/off, `-ipa`
  file/off/function, out-of-class inline, templates, `__func__`, `__PRETTY_FUNCTION__`) always
  emits non-weak objects (locals included) before weak ones. Hexdiff resolves a local by its real
  object offset, so 12 functions whose code is byte-identical (objdiff 100%) show ◇ instead of ✓
  (allowed as `lost:`, with this reason). The old hand strings were globals and resolved by name,
  which hid the same misplacement. Regain: find the source/option that makes these locals sort
  after weak objects. SOLVED 2026-12-23: precompiled header.
- CScnItemLight's `-ipa off` (a stand-in for its vtable order) makes MWCC emit every parsed
  inline `__FUNCTION__`, used or not (6 dead "ref" strings, .sdata allowance). Under `-ipa file`
  unused ones are dropped, as in retail.
- CScnItemModelNw4r keeps the rest of its g3d assertion strings as hand data
  (`lbl_eu_8056DE80` vtable + anmobj, `lbl_eu_8056E078` resmat/restev/resmdl, `lbl_eu_8056E1E0`
  resnode/resuser/resfile/resdict/arithmetic). The ResMat/ResNode ones in between are compiler
  weak strings now and land at the .data end, so the unit's .data is reordered (allowance). It
  matches again once ResMdl, ResTev, ResUserData, ResFile, ResDic, AnmObj and math FSqrt checks
  are real inline code too; that is a tree-wide header change (every TU that hand-codes those
  checks must drop them in the same landing), the same shape as this one.
- CMdlMaterial keeps its hand vtable/RTTI: CScnItemModelNw4r embeds it at 0x16C8 through a view
  struct and calls `__ct__CMdlMaterial`/`__dt__12CMdlMaterialFv` by name, so the real class goes in
  with CScnItemModelNw4r stage 2b (`__ct__CMdlMaterial` becomes `__ct__12CMdlMaterialFv`,
  `CMdlMaterialVtable` becomes `__vt__12CMdlMaterial`, `lbl_sd_02` the compiler RTTI).
- Follow-up fixes in the same pass: CMdlDynamics keeps `MdlDyn_GetShapeKind`/`MdlDyn_ResolveSubData`
  after `MdlDyn_BuildLists` (defining them earlier let `-inline auto` inline them into
  `MdlDyn_Update`/`MdlDyn_BuildElem`, which retail calls out of line). `MdlDyn_PushPole` now pushes
  through `elem+0x34` then the parent node's matrix, as retail does (the old code used the matrix
  array and the raw node pointer); its objdiff score dips (81→70) because the anchor `mulli` still
  lands after `sqrt` (retail computes it before), but the unit's net fuzzy rises. CMdlMaterial's
  context view had `scnMdl` at 0x1470; retail reads 0x147C.

## SUBOBJ-REAL — CMdlMaterial and CScnMaruShadowNw4r are real classes (2026-12-06)

- `CMdlMaterial` has a real ctor and a virtual dtor; its vtable and RTTI are compiler-emitted
  (`__vt__12CMdlMaterial`). ctor and dtor match. The RTTI now sorts after the TU's `__FUNCTION__`
  locals in .sdata (the same unreproducible weak-after-locals limitation as NW4R-AC-RESMAT).
- `IScnPolyShadow` is a novtable interface (six pure slots) in `IScnPolyShadow.hpp`, and
  `CScnMaruShadowNw4r` derives from it. Its slot functions are members now (`pickScale`,
  `isEnabled`, `update`, `setOffsetFrom`, `setFlag100`, `setFlag80`) and its vtable sits at the
  retail .data offset 0x20. CREvtModel uses the same header through its `dynamic_cast`.
- CScnItemModelNw4r builds both with placement new and still destroys the shadow by name; both
  become plain members in stage 2b.

## SCNITEM-SIG — CScnItemModel base slot signatures harmonized (2026-12-06)

The base `CScnItemModel` slot declarations now carry the signatures the retail
`CScnItemModelNw4r` overriders use (const char* node names, `CScnItemModel*` peers,
`ml::CMat34*` transforms, `CScnItemModelBlock76C*` copy source), so the Nw4r class can become a
real subclass overriding them. `pool[0xC00]` (0x864..0x1464) completes the 0x1464-byte base,
and the bogus slot 0xDC was removed (the retail base vtable ends at 0xD8). Callers in kyoshin
were updated to cast to the real parameter types; renames are in symbols.txt/targets.json.

## SCNITEM-VT2B — CScnItemModelNw4r is a real MI subclass (2026-12-06)

- `CScnItemModelNw4r` derives from `CScnItemModel` plus the private interface bases
  `nw4r::g3d::IScnObjCallback` and `nw4r::g3d::ICalcWorldCallback`. Retail's RTTI base list
  names only CScnItemModel and CScnItem, which is what MWCC emits for private bases. Its vtable
  (`__vt__17CScnItemModelNw4r`, 0x12C) and the `@5220@`/`@5224@` this-adjust thunks are now
  compiler-emitted; the scnImN4* slot helpers became the `vfuncXX`/`update`/`apply`/`getName`/
  `ExecCallback*` members (65 renames in symbols.txt/targets.json).
- `ICalcWorldCallback`'s dtor is inline in g3d_calcworld.h; `ExecCallbackA/B/C` are plain
  (non-pure) virtuals defined out of line in g3d_calcworld.cpp. Retail places them right after
  `CalcWorld`, mid-TU, which is where strong source-order definitions land (weak inline copies
  would trail the TU), and `CScnItemModelNw4r` overrides all three, so nothing needed them
  pure. CALCWORLD-CB restored them (+3) after VT2B had briefly inlined them. The interface
  vtables are weak symbols `__vt__Q34nw4r3g3d15IScnObjCallback` and
  `__vt__Q34nw4r3g3d18ICalcWorldCallback`.
- The g3d SetMtx calls pass `*(const MTX34*)&mTransform.mLocalMat`: retail binds the reference
  overload, while `ml::CMat34` converts to the pointer one.
- `scnImN4BuildByIdx`/`scnImN4CreateModel` call `resFile.Bind()` (the inline `Bind(*this)`): the
  copy temporary then belongs to the inlined body and lands below the ctor-argument temporaries,
  which is the retail stack layout.
- Interim items: `CfObjectMove.cpp` still defines `vfunc54__17CScnItemModelNw4rFv` by its mangled
  name (it cannot include the Nw4r header until CfObjectModel.hpp's monolib mirrors go, part of the
  CfObjectActor family pass). `CMdlLook`'s ctor is still called by name because the class lives in
  CMdlLook.cpp. A few virtual calls still go through the hand-written `CScnItemModelNw4rVtbl` view
  (v04/v14/v16/v17/v27/v40/v44); they are legal and can become real member calls later.
- The ctor is still the big residual (75.7%, retail 0x1110 vs ours 0x10C8; retail's extab names
  `__dt__25CScnItemModelNw4rFrameTblFv` twice).

## CFOBJ-NW4R-HDR — one declaration for the CScnItemModel placeholder helpers (2026-12-06)

- `simSetFlag1Tree`, `simSetFlag2OnTree`, `simPushWordToBuf`, `simRemoveWordFromBuf`,
  `simSetLeafDist7B0`, `simGetLeafDist7B0` and `Scn_IsAnimActiveOrNull` are declared once, in
  CScnItemModel.hpp, with the parameter types of their definitions (`CScnItemModel* self`, plus
  the u32/f32 value). The scattered per-header copies with other arities and view types are gone;
  callers include the owner header in the .cpp and cast their model views at the call.
  CScnItemPool.cpp keeps its local declaration because it still has its own `CScnItem` mirror.
- CScnEffectActNw4r's forwarders now take the value they pass through (`SetLeafDist(f32)`,
  `SetTreeFlag2(u32)`, `PushWordBuf(u32)`, `RemoveWordBuf(u32)`); retail keeps r4/f1 live into the
  tail call, which is what those signatures produce. Renamed in symbols.txt/targets.json.
- CfObjectModel.hpp includes the real `CScnEffectActNw4r.hpp` instead of its mirror, and
  CfObjectMove.cpp includes `CScnItemModelNw4r.hpp` and defines `CScnItemModelNw4r::vfunc54` as a
  member. This removes SCNITEM-VT2B's interim mangled name (and its hard-counter allowance).
- Kept the owner include out of widely-included kyoshin headers: including CScnItemModel.hpp from
  CfObjectImplMove.hpp made code_8025FB10.cpp fail with "illegal jump past declaration" (not
  investigated further; the include now lives in the .cpp files that call the helpers).

## VT-CTRLBASE — CActInput / cf::CtrlBase / CtrlAct / CtrlEnemy / CtrlNpc as real classes (2026-12-06)

- New headers: `kyoshin/action/CActInput.hpp` (abstract interface, all-inline return-0 slots
  0x18..0x54) and `kyoshin/cf/CtrlBase.hpp`. CtrlBase owns the out-of-line `vfunc10` (key
  function, CtrlNpc.cpp, so its vtable lands at 0x80527BB0 as retail) and `vfunc14`
  (CActParamAnim.cpp; defining it on CActInput instead made CActParamAnim emit CActInput's vtable
  and RTTI ahead of its own and shift matched .sdata).
- CtrlEnemy/CtrlNpc ctors are real ctors; CfObjectMove builds them with `new (handle) T(this)`.
  The hand copy of CtrlAct's vtable in CBattleManager.cpp (outside its own split) is gone.
- CfObjectImplWalker now uses `dynamic_cast<cf::CtrlBase*>(CActInput*)` instead of a hand
  `__dynamic_cast` on address-named RTTI labels. MWCC also emits weak copies of the called inline
  slots and the RTTI there; the linked view drops them (retail keeps CtrlEnemy's copies).
- Allowance: CtrlNpc `.data` 240. The inline CtrlBase ctor makes MWCC emit an unreferenced weak
  `__vt__9CActInput` past retail's slice end; mwld dead-strips it. With it removed the whole
  0x1C0 slice is identical (448 bytes, checked by building without it). weak_dedup can't drop it
  yet because CtrlNpc.cpp still spells the virtual `cf::CObjectState::applyStateFlags` as
  `CObjectState_applyStateFlags`, which turns off its dead-strip rule for the unit. Fixing that
  name should restore the credit.
- Splits: CtrlEnemy owns the four RTTI typestrings (.rodata 0x804fb958..0x804fb990); CtrlNpc's
  .data now ends at 0x80527c08 (its vtable, hierarchy and the CtrlBase vtable).

## VT-CTRLPC — cf::CtrlPc / CtrlRemote / CtrlPad as real classes (2026-12-06)

- `CtrlPc.hpp` declares the three classes (CtrlPc : CtrlAct, CtrlRemote : CtrlPc, CtrlPad :
  CtrlRemote). The vtable slots became members (vfN at 8+4N); slots with no surviving retail name
  keep the inherited `vfuncXX` placeholder because an override must reuse the base name.
  CfObjectMove builds them with `new (heap) cf::CtrlPc/CtrlRemote/CtrlPad(this, arg)`; the
  `CtrlRemoteLayout`/`CtrlPcVf37State`/`CtrlPcVf38*`/`CtrlPcSub37*` views and the address-named
  ctors are gone.
- `CtrlPc.cpp` builds with `-inline noauto`. Under the default `-inline auto`, MWCC inlines the
  later-defined `~CtrlPc` into `~CtrlRemote`/`~CtrlPad` and `setPadConfigEntry` into the CtrlPad
  ctor; retail calls both out of line. This is a unit-level flag, not a per-function hack: retail
  behaves as if auto-inlining was off for the file.
- The pad mask tables (`sPadMasks`, `sPadMasksClassic`) are globals declared in CtrlPc.hpp because
  CtrlRemote.cpp indexes them directly; `sPadMaskDefaults` stays file-static in CtrlPc.cpp.
- CtrlMovePC.hpp's C-linkage import block moved into CtrlMovePC.cpp: its
  `CfObjectMove_setMoveSpeedGated` declaration conflicted with CfObjectMove.cpp's C++ definition
  once CfObjectMove.cpp included CtrlPc.hpp.
- US splits: CtrlPc.cpp owns `.rodata 0x804fbbc8..0x804fbc20` (its float constants), CtrlRemote.cpp
  keeps `0x804fbc20..0x804fbc28` (JP already split this way).

## CfObjectImpl family map (2026-12-06, from retail vtables/RTTI; plan for the conversion)

- Classes and retail tables (US):
  - `cf::CfObjectImpl : IActParamEvent` (primary, vptr +0). RTTI strong in CfGameManager.cpp
    (typestr "cf::CfObjectImpl", hierarchy `lbl_eu_80527728` = [IActParamEvent,0]); no vtable
    survives (dead-stripped), so it has a key function there.
  - `cf::CfObjectImplMove : CfObjectImpl, <private X @+0xC>, IObjectInfo @+0x10`. Vtable
    `lbl_eu_8052AC98` (0xF0, CfObjectImplMove.cpp). X is not in any hierarchy, so it is a private
    (or protected) base, like CScnItemModelNw4r's nw4r callbacks. X = {dtor, one virtual};
    IObjectInfo = {dtor, one virtual}.
  - Derived: CfObjectImplObj `lbl_eu_8052A8E8`, CfObjectImplNpc `lbl_eu_8052AA28` (both in the Npc
    split), CfObjectImplEne `lbl_eu_8052ADC0` (sits in CtrlAct's split; Ene adds a 4th base at
    +0x68, CScheduleChild per the ctor), CfObjectImplTbox `lbl_eu_80537FB0` (code_8027513C),
    CfObjectImplPc `lbl_eu_8052A7E8` (RTTI `lbl_eu_80661C60`, emitted weak in CtrlPc.cpp via
    FindSyncSource's dynamic_cast), CfObjectImplWalker `lbl_eu_8052A558` : CfObjectImplPc (its
    table is hand-written in CfObjectImplPc.cpp today, but retail puts it in Walker's split).
- Vtable layout (MWCC): slots 0-1 RTTI/offset, 2 dtor, 3-10 IActParamEvent (3 = actParamNop0
  unoverridden; 4-10 overridden by MoveImplOnBattleEntry/DriveRequest/DispatchRequest/
  DriveMoveSounds/TriggerCamShake/MatchIdSetRegion/DriveTransition, i.e. IActParamEvent's slot
  signatures in IActParamEvent.hpp are guesses and need the overriders' parameters), 11-44
  CfObjectImpl's own virtuals (12-27 and 39 are the `dispatchObjectFunc*/toggleObjectMask8/...
  __Q22cf13CfGameManagerFv` bodies at 0x80087D08..E20, emitted in reverse slot order, so they are
  CfObjectImpl members misnamed as CfGameManager's), 45-48 X secondary, 49-52 IObjectInfo
  secondary, 53-59 CfObjectImplMove's entries (57 is pure; 58 overrides X's virtual, 59
  IObjectInfo's), 60+ per derived class (Pc: 60-63; Walker 64-65; Ene's +0x68 base at 60-63, new
  entries 64-65).
- Derived ctors are the hand `__ct__80080254` (Walker), `__ct__80080338` (Pc), `__ct__800814BC`
  (Npc), `__ct__800815A4` (Obj), `__ct__80081B80` (Ene) in CfGameManager.cpp, `__ct__800B970C`
  (Tbox) in code_800B06A4.cpp. They inline the CfObjectImplMove ctor (CCharVoice member at
  +0x28) and build CCharEffect subclasses at +0x68 (vtables 8052FE68/FE38/FE08) and CPartsChange
  (Obj +0x368) by hand, so CCharEffect/CPartsChange need real classes in the same pass.
- About 142 distinct slot functions: ImplMove 31, Walker 23, Pc 19, CfGameManager 18, Ene 17,
  Npc 11, Obj 9, Tbox 9, plus weak copies in CtrlPc/CtrlRemote/pluginUi/CActParamData.

## CfObjectImpl creation sites parked (stage 1, 2026-12-06)

- Landed: real `cf::CCharVoice`, `cf::CCharEffect` (+Ene/Npc/Obj/Pc) and `cf::CPartsChange`
  classes with their constructors, vtables and RTTI under mangled names; the class family is
  written up in `src/kyoshin/cfsys/CfObjectImpl.hpp` (not included anywhere yet).
- Parked: the six creation sites (CfGameManager's func_8007FF6C/createMapObjectInstance/
  createPlayerEffectInstance/createItemObjectWrapper/func_80081A40 and code_800B06A4's
  spawnVoiceActor) keep the hand constructor shims, now calling the renamed constructors and
  vtables through `extern "C"` mangled names (CTaskLOD precedent).
- Why: retail's creating functions call getInstance, `ml::CVec3()` and the impl constructors out
  of line, yet inline `operator new`: `bl allocate; cmpwi r3,0; beq; bl __ct__`, with no
  cleanup pad, so the source form is `new (CfRes_getHeapHandle()) T` (MemManager's handle
  operator new has no matching delete). With real classes and `new (mem) T` or `new (handle) T` under
  the no-inline pragma, MWCC calls `__nw__FUlPv` and adds a `__dl__FPvPv`/`__throw` cleanup
  (func_8007FF6C 0x304 vs 0x2C8). Ruled out on Wii/1.1 (and Wii/1.0, GC/3.0a5.2 for the basic
  case): `dont_inline` per function or toggled mid-function, `-inline off`, `auto_inline off`
  (ignored under `-ipa file`; with `-inline auto` getInstance gets inlined into the block),
  `always_inline`, `inline_depth`/`inline_max_size`/`inline_max_total_size` (no effect under
  `-ipa file`), class-scope operator new, non-inline getInstance. Without `-ipa file`,
  `inline_depth(1)` inlines operator new but also the first constructor level. Also ruled out:
  `-ipa function`/`-ipa off` with `-inline auto` and an `auto_inline off` block (getInstance still
  inlined), `inline_depth(0)` (same as dont_inline), `optimization_level 0..3`,
  `optimize_for_size`, `inline_bottom_up`, `defer_codegen off`, `always_inline` or
  `__declspec(weak)` on the operator new definition, a static operator new. The block is not a
  separate TU: it shares pooled `.sdata2` floats with the rest of CfGameManager. `ml::CVec3()` is
  not evidence either way (retail has one global copy, `noopAnimVec3`, called from every TU). The
  mechanism is still unknown; the same pattern appears in code_800B06A4's spawnVoiceActor
  (helpers emitted out of line after it, then the Tbox ctor).
- Likely retail form (tested on func_8007FF6C): `new (CfRes_getHeapHandle()) cf::CfObjectImplWalker`
  with MemManager's inline handle operator new and an out-of-line constructor. Without the
  no-inline block that reproduces retail's site exactly (`bl allocate; cmpwi; mr r4,r3; beq;
  bl __ct__`, no cleanup pad), but getInstance gets inlined (0x2F0). With the block and a
  `throw()` handle new the site differs only in calling `__nw__FUlUl` (0x2C0; the rest is
  register choice and the getField18Value call order). MSL-style `throw()` placement new and
  hiding the constructors change nothing; out-of-line copies of inline functions still inline
  their callees. So the open question is only why the block's functions call getInstance and the
  small helpers out of line while still expanding the handle operator new. A separate non-inline
  accessor doesn't fit: the block's calls go to `getInstance__Q22cf13CfGameManagerFv` itself, and
  the expansions elsewhere use that function's own local static (`@LOCAL@getInstance…@instance`),
  so both sides are the same function.
- CfCam's cfCam_newFollowCam has the same `allocate; cmpwi; beq; bl __ct__` site with no
  getInstance in play, so it should convert to `new (heap) cf::CfCamFollow(...)` once
  CfCamFollow has a real constructor (not tried yet).
- Next: an inliner trace for Wii/1.1 (the detour hooks only register allocation/scheduling) or a
  retail TU elsewhere that shows the pattern with a known source.
- 2026-12-21 retry (w4 cfevt b27, after the CItem/CTaskREvent/CActParamAnim typing): the blocker is the
  compiler mechanism, not missing types, so the extra typing does not unblock it. Two new theories
  refuted with standalone probes on the unit's exact flags (`-O4,p -ipa file -inline noauto`, Wii/1.1):
  (1) "the region's callers precede the inline definitions in source": an inline member defined
  after its caller is still expanded under `-ipa file`, so source order cannot explain the
  out-of-line getInstance/queueCameraRequest calls; (2) "a compiler-builtin placement new":
  there is none (`new (p) T` with no `operator new(size_t, void*)` declared is error 10248).
  Still parked; the next useful step is still an inliner trace.

## reslist hand specializations (FQ-084/FQ-020), 2026-12-06

- Decision: `reslist.hpp` keeps its member definitions in the class body. Moving the ctor out of
  class reorders the weak dtor emission (reslist dtor before base dtor) and breaks CProc's retail
  text order, so it is not the original shape.
- The per-TU differences in retail (inlined vs out-of-line clearList, dtor sizes) are explained by
  each TU's optimization flags and by whether clearList is used more than once (destroyList), so
  the hand specializations were matching hacks and are removed where the flags/usage reproduce
  retail (ScheduleList, CBattleManager, CWorkSystemPack, CWorkSystemCache).
- CWorkSystemCache: the TU is size-optimized (-O4,s); SysCacheStoreIdentityMat alone is built for
  speed (unrolled matrix copy), expressed with `#pragma optimize_for_size off`/`reset` around it.
- Remaining TUs need class restructures, not header changes: CfObjEnumList family, code_800B06A4,
  CScnItemPool (see the FQ-084 row).

## CfGameManager::getInstance (FQ-002/FQ-091 part 1), 2026-12-06

- `getInstance` is an inline member with a function-local static (`static CfGameManager instance`),
  defined in CfGameManager.cpp. The ~46 hand-expanded guards (`gmInstanceInline()` + `&gmInstance`,
  explicit `if (!gmInitFlag)` blocks) are now plain `getInstance()` calls. Symbols renamed:
  `gmInstance` -> `@LOCAL@getInstance__Q22cf13CfGameManagerFv@instance`, `gmInitFlag` ->
  `@GUARD@...@instance`, `gmStaticRegistration` -> anonymous `@21558` (scope:local).
- Decision: `#pragma dont_inline on`/`reset` around 0x80080BD4-0x80084AF8 (landed with a
  documented `ban:pragma`/`noinline +2` allowance). Retail calls getInstance out of line 36 times,
  plus queueCameraRequest, the CCol4 ctor and copyVec3Words, only inside that block; the code on
  both sides expands the same inlines. That is a no-inline region in the original, not steering.
- `queueCameraRequest` and `checkAvailableValue` are inline wrappers (their out-of-line copies are
  emitted for the no-inline block); `processBattleQueue` stays an ordinary function.
- TU `.bss` is now defined in retail order (gmResetWorkArea, gmEventQueue, gmPadTable, gmPadData,
  gmBdatNameText as a 0x24 `BdatText`, gmAimPoint, gmBdatTextEntries, gmBdatNameEntry, then the
  local static's registration/storage), so the registration lands at retail +0xA68.
- Tooling: `full_match._target` resolves weak/global `@LOCAL@`/`@GUARD@` relocations by name, like
  `@STRING@` (mwld links them by name; their spelling carries the owning function). Landed alone
  first (TOOL-LOCALSTATIC, snapshot refreshed).
- Still open (FQ-091): `sizeof(CfGameManager)` is 0x4F0 vs retail 0xB8 (`isField4ECFlag16/07` read
  +0x4EC of the +0xC4 state object, not the manager; they and their siblings need the real owner
  class); the ~35 `.sbss` objects (guard at retail +0x78), `.sdata`/`.sdata2` pools and the hand
  `sinit_80087470` (really `__sinit_CfGameManager_cpp`: gmEventQueue dtor registration, pad
  array construction).

## CfGameManager data and static init (FQ-091 part 2), 2026-12-06

- `sizeof(CfGameManager)` is now 0xB8. The +0x4EC readers were `cf::CActParamAnimGame` members
  (the +0xC4 state object returned by `cfCam_loadUnkC4`): renamed to `hasFlag10000`, `hasFlag80`,
  `hasFlag100000`, `getField532`, defined inline on that class. `copyVec3Words` unified as
  `extern "C" void* copyVec3Words(void*, const void*)` (returns dst; still matches).
- `gmBdatTablePtr`/`gmBdatTableReady` were the local static of `func_8007DCB8`
  (`static void* table = CfBdat::spBtlPcListFileData;`), renamed to its `@LOCAL@`/`@GUARD@` pair.
- `.bss`, `.sbss` and `.data` are defined in retail order (data diff: ok, ok, order ok). Sizes
  left: `.data` 0xE0 vs 0xF0 and `.sdata` 0x20 vs 0x38 (RTTI entries for IObjectInfo /
  IActParamEvent that come with the CfObjectImpl stage), `.sdata2` 0xB0 vs 0xD8 (constants of the
  stubbed big functions).
- `gObjectMoveRateScale` is a zero word in retail `.sdata`. MWCC only puts an explicit zero in
  `.sdata` under `#pragma explicit_zero_data on`; a pragma for one variable is not plausible, so it
  stays undefined here (the owner TU is unclear). Revisit if a neighbouring TU turns out to use
  that pragma.
- Static initializer: the hand `sinit_80087470` is the TU's `__sinit`. Retail shows inline ctors
  (CfEventQueue: capacity, self pointer, `clear()`; BdatText; `gmAimPoint(0,0,0)`; BdatTextEntry
  via `__construct_array` + its out-of-line ctor `clearTextBufferExtra`), plus dynamic stores of
  -1 to `gmEnabledPadFlags` and 0 to `gmGameFlags`/`gmPauseFlags`/`gmPresentationFlag2C`. Plain
  `u32` globals with constant initializers are static, so those four are almost certainly a
  4-byte flag-word class with an inline ctor (the code uses `|= 0xFFFFFFFF`-style helpers). Also,
  retail does not construct `gmPadTable`, so its `CPad` (and `ml::CVec3`) has no user default
  ctor there, while ours does. Converting needs the flag-word type shared by ~100 TUs that
  declare these as `u32`, and the CVec3/CPad ctor question; deferred as its own item (FQ-091
  sinit) rather than forced with casts.

## CfObjectImpl / CCharVoice family: hierarchy and staged plan (2026-12-06)

Retail RTTI base lists and vtables (dumped from the split objects) give the hierarchy:

- `IActParamEvent` (novtable, inline): slots dtor, `actParamNop0`.
- `cf::CfObjectImpl : IActParamEvent`: +4 `CfObject*`, +8 flags. Its own slots are 0x10-0xB0.
  The ones Move does not override are inline (the `dispatchObjectFunc*`, `toggleObjectMask8`, ...
  functions now misnamed `...__Q22cf13CfGameManagerFv`, forwarding to the +4 object), the rest
  pure. Its weak vtable and RTTI (`lbl_eu_80661BE8`, base list `lbl_eu_80527728`) come out of
  CfGameManager.cpp because the owner ctors there use its inline ctor; mwld strips the unreferenced
  vtable (MWCC drops the overwritten base vptr store: oracle-verified). Its inline virtuals are
  emitted at the TU tail, each followed by the inline CfObject virtual it calls (also verified).
- `cf::CfObjectImplMove : CfObjectImpl, private P (+0xC), public IObjectInfo (+0x10)`. P is
  novtable with an inline virtual dtor and one slot (private, so not in any RTTI list). Move's new
  virtuals are appended after the two sub-tables (0xD4-0xEC): MWCC appends a derived class's new
  virtuals at the end of the whole vtable (oracle-verified). Fields +0x14..+0x1C, CCharVoice at
  +0x28. Vtable `lbl_eu_8052AC98` (CfObjectImplMove.cpp), RTTI weak in CtrlPc.
- Leaves: CfObjectImplPc (`lbl_eu_8052A7E8`, RTTI `lbl_eu_80661C60`, +4 new slots, CCharEffectPc
  at +0x68), CfObjectImplWalker : Pc (`lbl_eu_8052A558`), CfObjectImplNpc (`8052AA28`,
  CCharEffectNpc), CfObjectImplObj (`8052A8E8`, CCharEffect(Obj) + CPartsChange at +0x368),
  CfObjectImplTbox (`80537FB0`, code_8027513C), and whatever `__ct__80081B80` builds.
- `cf::IObjectInfo` is not novtable in retail: CfGameManager emits its RTTI, and its vtable is
  stripped at link like CfObjectImpl's.
- The out-of-line ctors in CfGameManager's no-inline band (`__ct__80080254` = Walker,
  `__ct__80080338` = Pc, `__ct__800814BC`, `__ct__800815A4`, `__ct__80081B80`) are the weak copies
  of the leaves' inline ctors; the dtors after them (`__dt__80080400/440/480`, IObjectInfo,
  CCharVoice, Move, CCharEffect, CCharEffectPc, Pc) are their EH-cleanup dtors (oracle reproduces
  the order: IActParamEvent, CfObjectImpl, P, IObjectInfo).

Stages:
1. Real ctors for the members (CCharVoice per the held recipe, CCharEffect and its Pc/Npc/Obj/Ene
   subclasses, CPartsChange) together with the hierarchy header and real `new`/inline ctors at
   the owner sites (CfGameManager, code_800B06A4), since the hand owner ctors cannot call a
   mangled ctor. Leaf vtables stay hand tables in their TUs, renamed to `__vt__...` (temporary
   premangled allowance, as SCNITEM stage 2a). CfObjectImpl's inline virtuals get real member
   names.
2. Per cfsys TU: turn the `MoveImpl*`/`ObjPc_*`/`Walker_*` free functions into members so MWCC
   emits each vtable itself (CfObjectImplMove first, then Pc/Walker, Npc/Obj, Ene, Tbox).
3. CtrlAct / code_8027513C leftovers and the IObjectInfo users (CfGimmick*, CVision, ...).

Stage 2c (CFI-2C, 2026-12-06): CfObjectImplMove.cpp is now real `cf::CfObjectImplMove` members in
retail order, and MWCC emits `__vt__Q22cf16CfObjectImplMove` itself (formerly `lbl_eu_8052AC98`).
- Retail keeps the first weak copy in link order, so two thunks Move emits live elsewhere:
  `@16@releaseEffect` in Walker (was `Walker_Adjust10_FFA0`) and `@12@runEffectVirtuals` in Obj
  (was `ObjImplEffectThunkC`). Obj is a Matching unit linked from the decomp, so the final link
  needed Obj to define its thunk: CfObjectImplObj was converted in the same landing (real
  overrides of dispatchRequest/initFields/pushEventId/onBattleChange/getCharEffect, real
  members, compiler-emitted vtable, RTTI and thunks; 10/10 and extab match). Its vtable,
  hierarchy list, RTTI name and RTTI object had been split into Npc's ranges; us/jp splits now
  give them to Obj (eu has no data splits for these TUs). Walker's `@16@releaseEffect` keeps
  its hand thunk (Pc's hand table uses it) and loses ✓ until Walker is converted (allowed).
- `noopA8` is an inline `CfObjectImpl` slot whose surviving weak copy is in Walker; until Walker
  is converted it is defined there under its mangled name. `hasAnyFlags` is the out-of-line
  `CfObjectImpl::hasAnyFlags(u32)` defined mid-pluginUi, so pluginUi now includes the real
  CfObjectImpl header instead of the CfWalkerCore view.
- `syncEffectState` takes `bool`: retail forwards its argument to `toggleObjectMask8(u32, bool)`
  with no 0/1 normalisation.
- The weak dtors in CfGameManager's band got their real names (`__dt__14IActParamEventFv`,
  `__dt__Q22cf12CfObjectImplFv`, `__dt__Q22cf22CfObjectImplEffectIntfFv`), and
  `lbl_eu_80661BE8` is `__RTTI__Q22cf12CfObjectImpl`.
- Unconverted users (Pc, Walker, Obj, Npc, Ene, code_8027513C) keep their `extern "C"` decls
  spelled with the new mangled names, so their codegen is unchanged; the premangled counter rise
  is transitional and goes away as each TU becomes members.

Stage 2d (CFI-2D, 2026-12-06): CfObjectImplNpc is a real class (overrides startDispatch,
initFields, updateState, noopA8, resetFull, pushEventId, noopDC, getCharEffect; s16 talk index at
+0x368), 11/11 with extab and all its data, so configure.py marks it Matching.
- The driver views gained the slots Npc calls: CfObjectImplMoveSubObj +0x70 token and 0x204
  command, CfMoveEventObj 0x28 `notify` and 0x5C `setTalkLevel` (name-guesses).
- Linking Npc from the decomp exposed another split error: the "JUneck" string at us
  0x80666C58 and the pointer to it at 0x80661D40 belong to Move (jp already had them there), not
  Npc/Ene. us splits fixed; Move.cpp now defines it as `sMoveNeckJoint` (was the misnamed
  `gMoveImplEventGate`, jp `lbl_80664638`). presentEffect keeps retail's dead reload of it via a
  bare volatile read (pre-existing shape, retyped).

Stage 2e (CFI-2E, 2026-12-06): CfObjectImplEne is a real class (overrides driveTransition,
sweepReposition, syncBattleRoster, initFields, updateState, resetFull, onBattleChange,
getCharEffect, runEffectVirtuals; new slots `scanTimelineCount` (+0x100, name-guess) and the
CScheduleChild override `OnScheduleDelete(CSchedule*)` (+0x104, thunk `@104@` at +0xFC); helper
`syncTargetArrow(int)` (name-guess); `CSchedule* mArrowEffect` at +0x36C). The retail vtable
showed the earlier header comment had the two new slots the wrong way round: the +0x68 thunk
forwards to the old `MatchTokenRelease` body, which is the `OnScheduleDelete` override.
- us splits gave Ene's vtable, hierarchy list and RTTI name to CtrlAct, and the two nw4r AsinRad
  warning strings (jp `@STRING@AsinRad__Q24nw4r4mathFf[@0]`) to CtrlAct instead of Move. us now
  matches jp: Move .data ends at 0x8052ADC0, Ene owns .data 0x8052ADC0-0x8052AEF0 and .rodata
  0x804FC7F8-0x804FC810. `lbl_eu_8052ADC0` is `__vt__Q22cf15CfObjectImplEne`.
- `updateState` keeps its "sync" flag as a `bool`: retail passes it to `syncEffectState(bool)`
  without normalisation.
- Still 16/18: onBattleChange and syncTargetArrow were already non-matching; Ene stays
  NonMatching until they are fixed.

Stage 2f (CFI-2F, 2026-12-06): CfObjectImplPc and CfObjectImplWalker are real classes; the
`ObjPc_*` / `Walker_*` free functions, the hand Walker vtable in Pc.cpp, the hand thunks and
WalkerApi.hpp are gone. Pc 10/22, Walker 18/28 (gains: gateEventCmd, getField380,
@16@releaseEffect; .data +912, .rodata +64, .sdata +8).
- The per-TU actor/driver views (CfObjectImplPc14/Pc18, CfWalkBattleObj) are not unified with
  CfObjectImplMove's members yet. Each TU reads them through a static inline cast accessor
  (`pcActor(this)`, `pcDriver(this)`, `walkActor(this)`) that reloads per use, the Ene
  "cast at use" precedent. One exception: in Walker `updateState` an inline call in the object
  expression is evaluated before the argument, while retail reloads mActor after the nested
  `m138()` call, so that statement spells the cast out.
- Retail emits some Pc members out of line in other TUs, so they are defined there (the
  hasAnyFlags precedent): `getCharEffect` in Walker.cpp, `nopF4`/`nopF0` in CtrlRemote.cpp (were
  `CtrlRemote_NopStubAlpha/Beta`), `setField380` in CtrlPc.cpp (was `Walker_SetField380`).
  `getField380` is inline; its weak copy survives in Walker.
- `runEffectVirtuals` takes one argument (`u32`, type guessed) throughout the hierarchy: Pc's
  override keeps r4 alive across its call and hands it to the Move body. Mangled names moved from
  `Fv` to `FUl` for Move, Pc, Ene and their `@12@` thunks. The old code called the `Fv` symbol
  with an extra argument through a premangled declaration.
- us .rodata split: Walker owns 0x804FC658-0x804FC718 and Pc 0x804FC718-0x804FC798 (matches jp's
  0xC0/0x80). Pc's two local-array initializers (`ids[6]`, `tbl[9]`) and the battle-command
  strings are now plain literals; the hand `lbl_eu_804FC758` table is `@stringBase0`.
- `lbl_eu_80661C60` is `__RTTI__Q22cf14CfObjectImplPc` (jp name); CMenuBattleCommu's manual
  `__dynamic_cast` names it (hand_vtable +3 allowed until stage 3 makes it `dynamic_cast<>`).
  CfGameManager's parked Pc/Walker creation shims name the real vtables (hand_vtable +11 allowed,
  same as Ene).

Tbox (CFI-TBOX, 2026-12-06): CfObjectImplTbox (code_8027513C) is a real class; the
`UnkCode8027513C` view, the free `tbox*`/`CfObjectImplTbox_*` functions, the hand thunks and the
second fake `cf::CfObjectImplTbox` in code_8027513C.hpp are gone. Overrides from the retail
vtable: initFields, resetFull, updateState, releaseEffect, getCharEffect (inline, returns null;
weak copy at the TU tail). Name-guessed helpers: `syncChildState(s16)` and the two ptmf state
ticks `tickState0/1`, dispatched through the class static `sStateFuncs[2]` (jp lists that table
as a global; precedent `sStateFuncs__10CMenuTitle`). Fields: `mState` +0x6C, `mChild` +0x74,
`mChildState` +0x78. 20/21 as before (tickState0 keeps its old register swaps); extab now
matches.
- The effect's owner pointer is written as `static_cast<IObjectInfo*>(this)`: that is retail's
  mr/beq/addi null-checked base adjustment, which the old code spelled out by hand.
- Open (camera, not Tbox): jp shows this TU also owns the ICamControl* type strings (.rodata),
  their RTTI (.sdata), the singleton guards/objects (.sbss) and the pad-type table, so
  initCamControlInstances is built from function-local static camera objects. us splits give
  those pieces to ICamControlRemote.cpp. Left for a camera pass.

Stage 3 (CFI-3, 2026-12-06): CMenuBattleCommu's two manual `__dynamic_cast` calls are
`dynamic_cast<cf::CfObjectImplPc*>` on the player's +0x38 sub-object, now typed `cf::CfObjectImpl*`
in the TU's player view (MWCC emits the same direct `__dynamic_cast(p, 0, Pc, CfObjectImpl, 0)`
call). The extern RTTI declarations are gone (hand_vtable -3). Function results unchanged
(Init/Move/showBattleCommu were already non-matching for other reasons).
What stage 3 leaves, and why:
- IObjectInfo users (CfGimmick, CVision, CChainEffect, CSuddenCommu, cfsys) all share
  `object/IObjectInfo.hpp`; nothing left to unify there. CfResTboxImpl's hand tables
  (`lbl_eu_80534F70..`) are the CfGimmickObject / CfObjectTbox vtables and RTTI base lists, part
  of the CfObject/CfGimmick family, not CfObjectImpl. CMenuArtsSelect hand-builds all four of its
  base vtables (CTTask<IUIBattle>, IWorkEvent, IScnRender, IObjectInfo at +0x60); converting it is
  a whole-unit job for general matching.
- CfGameManager's `DEFINE_POD_DTOR` band (IObjectInfo, CfObjectImpl, Move, Pc, CCharEffect*...)
  are the EH-cleanup dtor copies of the parked creation sites; they go when those are unparked.
- Move's open-coded AsinRad warning (`lbl_eu_8052AD88/ADB0`): `ml::math::asin` emits the right
  weak `@STRING@AsinRad__Q24nw4r4mathFf[@0]` pair, but `__FILE__` comes out "math_triangular.h"
  where retail says "triangular.h" (same as the FSqrt/"arithmetic.h" note above). Kept open-coded
  until the nw4r header-name question is settled for all ~50 FSqrt sites at once.
- CtrlAct holds no CfObjectImpl pieces any more (Ene's vtable/RTTI and the AsinRad strings
  moved out in 2e).

## CMenuBattleCommu::Move (BCOMMU-MOVE, 2026-12-06)

- Move was an empty stub; it is now written out (0x9A8, 99.7%). Its help-text block is the same
  switch as showBattleCommu's, written out again rather than through a shared inline helper.
  Reason: retail keeps showBattleCommu out of line, and lays out the per-case `char buf[0x40]`
  slots the same way (case 1 highest) in both functions. A shared inline helper puts case 1 at
  the lowest slot, and a thin showBattleCommu that calls it gets auto-inlined into Move, so the
  original evidently had the block twice.
- Open residual, shared with showBattleCommu (99.1%): retail keeps `player` in r28 (actor2 r29,
  string base r30); the decomp colors player r30. Declaration-order and variable-reuse variants
  did not move it (actor2-first only swaps player/actor2). Needs the regalloc oracle (Docker was
  not running in this session).

## CMenuFade (FADE-MOVE / FADE-POOL, 2026-12-06)

- The ctor takes the fade parameters (scene, state, colour, fade-in, hold, fade-out); the
  retail symbol was a `Fv` guess, renamed to `__ct__9CMenuFadeFP4CScnllfff`.
- The 0x30-byte `.rodata` object at 0x804FDEA8 is the TU's pooled string literals
  ("CMenuFade", "fadeout.brlyt", "fadeout.brlan", "win_black"), so the source now uses the
  literals and the us/eu symbol is `@stringBase0` (scope:local, string_table), the same form
  as the neighbouring units. JP's layout differs and was left alone.
- `CUICfManager_queueFadeMenu` declares `createFadeMenu` with two floats; retail passes the
  caller's f3 through untouched as the fade-out length. Left for the CUICfManager pass.

## UI menu stubs (GC-MOVE / GCI-INIT / COLLE-RENDER, 2026-12-06)

- `setPresentationFlag` is a real `static void cf::CfGameManager::setPresentationFlag(bool)`.
  The old symbol was a `Fv` guess on a function that takes the flag in r3; renamed to
  `setPresentationFlag__Q22cf13CfGameManagerFb` (eu carried it as `func_8008294C…Fv`). Every
  caller now uses the member, which removed the premangled hits in ~40 menu/window TUs and
  unblocked CMenuGameClear Init.
- `fireArtsLearnedHint` is a `cf::CHelpManager` member (CMenuGameClear Move calls it on
  `sInstance`).
- CItemBoxGrid +0x534 is a `nw4r::math::VEC3 mPageHoleBasePos` ('pic_pghole10' initial
  translate, copied as one struct by RebuildGridUI and by the implicit operator=). That made
  `CItemBoxGrid::operator=` and CMenuGCItem Init match. The raw `p + 0x534` reads in
  CItemBoxGrid.cpp (RebuildGridUI, the layout setup) can now use the member.
- CMenuGCItem / CMenuGameClear `.rodata` pools are `@stringBase0` in us/eu symbols (the
  "CMenuGCItem" RTTI name at 0x805134F0 stays a separate object).
- The menu units built `-O4,s` (Collepedia, Kizunagram, PassiveSkill, PlayAward, …) do not
  auto-inline their ctor, so their `create` calls it out of line. Test those units with their
  configure flags; plain `-O4,p` scratch builds inline the ctor and look wrong.
- Collepedia's factory stays the flat `CollepediaCreateSingleton` for now. The faithful form is
  `CMenuCollepedia::create(CProcess*, CScn*)`, but CUICfManager.cpp cannot include
  CMenuCollepedia.hpp yet: BgTex_Acquire_3C14 is declared void (PassiveSkill/PlayAward headers)
  vs bool (Collepedia/ShopBuy/ItemExchange/QuestLog), and CCollepedia.hpp's
  UIWin_CreateItemMulti / CItemData_initFromFamily decls disagree with CUICfManager.hpp /
  CCol6System.hpp. Unify those decls, then convert the factory.
- CMenuKizunagram Init needs real CFade / CLoad / CKizunagram / CPcKizunagram members (retail
  assigns each from a temporary). The members are raw byte storage today and the CLoad /
  CKizunagram ctors carry flat guessed names (`__ct__CLoad`, `__ct__CKizunagram`); converting
  them is a class-landing task across CLoad, CKizunagram, CTaskGame and CMakeCrystalWin.

## 2026-12-06 CMenuPTChangeNotice rebuilt as a real class

- Scaffold structs replaced by `IUIWindow + IWorkEvent + IScnRender` (CMenuQstCnt pattern); all 16 functions match.
- Free helpers memberized: Advance/HandleInput/Rewind -> moveOpen/moveWait/moveClose, BuildLayout -> OnFileEvent, thunks renamed to `@108@`/`@112@`.
- `recoverFieldState` takes a `bool` (retail passes 1 from Term); the old `Fv` extern was a guess.
- `isPartyMenuLocked()` is a file-static inline bool helper over `CtrlRemote_TouchBitByArg(0x334b) == 0`, used by moveWait and OnFileEvent (plausible-helper policy, FQ-060).

## 2026-12-06 Menu Init / input wave (ShopSell, ShopBuy, Item, Save, Zeal, BattleEnd)

- `MenuShopSellCopyData` was the implicit `CQuestItem::operator=`: inlined in -O4,p TUs, emitted
  as the weak `__as__10CQuestItemFRC10CQuestItem` in the -O4,s CMenuShopSell TU. Renamed and the
  hand-written operator= removed. The CArtsInfo.cpp comments that cite the same "ABI-boundary
  artifact" should be revisited with this in mind.
- Pad-input handlers: retail assigns bool locals in both controller branches and then runs one
  shared if/else-if dispatch; turbo tests are `(turbo & MASK) != 0` with combined masks
  (0x10008, not 0x10000 || 8). Declaration order drives register coloring.
- Branchy `li; cmpwi; bne; li` ternaries come from enum constants, not plain ints; file-local
  enums added in CMenuItem / CMenuSave.
- `FixStr::operator=(const FixStr&)` caches `str.c_str()` in a local (retail r30 source pointer).
- Explicit pad members in CItemBoxLine removed so the implicit copy skips natural padding.
- String-pool rodata labels renamed to `@stringBase0 ... data:string_table` (us/eu) to stop
  reloc-name drift.
- CMenuZeal Init: glow texture goes to mLayout3 (was a mLayout2 bug); a nested region-guard scope
  makes the guard dtor run before addRenderCB.
- Open residuals: CMenuBattleEnd queueBattleEndEntry shares one `li r6,0` between the first compare
  and the zero stores (+4 bytes); CMenuZeal GetZealResult FP regalloc.

## 2026-12-07 Menu input handlers (MapSelect, Collepedia, ArtsSet, ItemExchange)

- Two retail input shapes: (a) bool locals computed in both controller branches then one shared
  dispatch (world map, ItemExchange Phase6Input); (b) a direct `pad->...` if/else-if chain per
  branch with no flag locals (floor map, Collepedia, ArtsSet, ItemExchange Phase2Idle). The
  CfPadDataView / MenuCollepediaPadData flat views were replaced by the real cf::CfPadData.
- Several handlers had wrong masks that only matched by accident or not at all (ArtsSet classic
  cursor tests read pressed instead of turbo; Phase6Input used 0x10010000; floor map 0x80000000
  instead of 0x1). Masks now follow retail rlwinm/andi. operands.
- CMenuMapSelect Init: the guessed ItemEx_CopyBgTex/ItemEx_CopyTitle externs were the weak
  `__as__6CBgTex` / `__as__11CTitleAHelp`; plain member assignments now. The dont_inline band
  there stays until CFloorMap is a real class (FloorMapCopy is its implicit operator=).
- CMenuItemExchange: the ctor/Phase4Fade read `lbl_eu_80667E78/7C` as externs; literals restore
  retail's sdata2 order (0.0f, 1.0f, 10.0f). Phase2Idle decompiled; the noinline stub is gone.
- Tried and reverted: making CItemBoxPage::mPos a VEC3 array gives retail's word copies in
  GetItemMulti_HandlePad but breaks the CItemBoxInfo ctors (array ctor loop). HandlePad also
  wants mMaxVisibleItems as s8; one li-register residual remains.

## 2026-12-07 SysWinSave / MakeCrystal / QuestWindow input

- CSysWinSave::HandleInput, MakeCrystal_ReadResultInput, MakeCrystal_DispatchTuneInput and
  handleQuestInput use the shape (a) pad decode with real cf::CfPadData; the cursor position
  buffers are `nw4r::math::VEC3` locals, not byte arrays.
- MakeCrystal_DispatchTuneInput had wrong trigger bits (>>10/>>9/>>22 and a 0x10000000|0x8000
  mask); retail reads back >>21/>>4, select >>22/>>5, detail >>9 and turbo 0x10008.
- CModelDispMakeCrystal gains typed members `mRow` (0x2DC1), `mPage` (0x2DC2) and `mResultSel`
  (0x2DD1), all s8. Only the two input handlers use them so far; the other ~50 raw
  `base[0x2dc1]`-style accesses in that unit are a cleanup follow-up.
- handleQuestInput: retail tests `field_0xC4 == 0` (two-choice window) before the single-choice
  branch, and the wraps are `< 0 -> 1` / `> 1 -> 0` (two-choice) and `< 0 -> 0` / `> 0 -> 0`.
- CMenuMapSelect: FloorMapCopy was the implicit `CFloorMap::operator=` all along; with the real
  CFloorMap members `mFloorMap = CFloorMap();` emits a byte-identical weak
  `__as__9CFloorMapFRC9CFloorMap`, so the hand-written copy view and the dont_inline band in Init
  are gone (the 0x494-byte copy alone pushes Init over the inlining budget). Whole unit matches.
- CMenuGetItem Init: the title panes show only for the active variant (`v == n`, retail cntlzw),
  and the font is set through `IDeviceFontInfo::getFont()` instead of a hand-indexed vtable call.
  A callee-saved rotation (self r31 vs r30) remains.
- CFloorMap: FloorMap_CursorUp uses the field-decrement shape (`field_0A--; if (field_0A < 0)`)
  on the s8 cursor members, same as MakeCrystal's tune cursor. Teardown frees the map buffer
  with DELETE_OBJ under the outer null check (retail double beq); a register swap in the layout
  slot loop (index r30 vs address r29) remains. FloorMap_FindFloorRow returns u8.
- CfBdat (2026-12-07): the retail `__sinit_` builds the `cf::CfBdat::sInstance` singleton (inline
  ctor `spInstance = this`, empty virtual dtor, so no `__register_global_object`); the CfBdat .sbss
  split now runs to 0x80664198 and the old gap unit `auto_10_8066417C_sbss` lands as a merge into
  CfBdat. `requestEventBdat` (reads bdat_eve.bin, reports to sInstance) and `bdatNameColumn`
  (the "name" column read behind bdatGetItemName) are link-dead in retail: they are real
  out-of-line functions that keep their string-pool slots and are dead-stripped (PLAN §17.8,
  same precedent as isDeviceFileJobName). The type-0 item slot between ItmItemList and
  ItmWpnList is never loaded, named `spItmNullListFileData`. Open: bdatLookupRes (stb/lwz
  schedule), bdatSetResRow (stfs/lwz order), bdatPcPartsRes (gBdatPcColumn size 8 vs 4).
- Kizunagram (2026-12-07): CKizunaRadar/Cur/Line/Info and CKizunagram (IWorkEvent) are real
  polymorphic classes. Pattern: out-of-line `X::X(...)` immediately followed by `X::~X() {}`
  early in the TU; MWCC auto-inlines the empty dtor later, so `mInfo = CKizunaInfo(acc);` and the
  owner's dtor emit no dtor calls (retail). An inline-in-class dtor emits weak copies in the wrong
  place instead. Implicit operator= block copies need array/struct members (`f32 mField14[2]`,
  `UnkKizunaVec3 field18`). The TU defines IWORK_EVENT_INLINE_DTOR. CPcKizunagram followed the
  same shape (real CPcKizunaCur member); CMenuKizunagram now holds both as real members and its
  ctor matches. Open: CPcKizunagram::OnFileEvent this/zero callee-saved rotation (this r28 vs
  retail r31; named local, block scope, ptr/ref, accessor local tried). CMenuKizunagram dtor
  needs CLoad/CFade as real members with an empty body; that needs a real `CLoad::CLoad(u8)`
  (CTaskGame `new (handle) CLoad(0)`) and a real CMakeCrystalWin ctor, which still calls
  `__ct__CLoad` by hand.
- CMakeCrystalWin (2026-12-07): the retail TU is -O4,s (configure.py extra_cflags), which keeps the
  state handlers out of line under mkCrystalTick's switch; the per-function optimize_for_size
  pragmas are gone. mkCrystalToState3Box/6Box take the window (renamed `__FP15CMakeCrystalWin`).
  Open, blocked on a real class: mkCrystalBuildWin is `mTitleAHelp = CTitleAHelp(...)`,
  `mCrystalBox = CMCCrystalBox(0)`, `mModelDisp = CModelDispMakeCrystal(mScene)`, `mLoad = CLoad(1)`
  (implicit operator=; the CMenuMakeCrystal copies MakeCrystalCopyDispArea/CopyBox/CopyStateRecord
  are those operators, weak, kept from CMenuMakeCrystal by link order) and CMenuMakeCrystal::Init is
  `mCrystalWin = CMakeCrystalWin(this, mScene)`. CMakeCrystalWin is IWorkEvent + IScnRender. The
  blocker is CModelDispMakeCrystal's +8 base: its vtable holds `@8@` thunk -> ClearAnimSlot AND
  ClearAnimSlot directly, and ClearAnimSlot reads base+0x08/+0x10/+0x14, so mScene..mField1C
  likely belong to that base. Until it is modelled the class is abstract and cannot be a member.
- COption (2026-12-07): rebuilt to 48/48 with extab matching. Retail `updateConfig` takes
  `(u8*, bool)` (the bool is unused; mangled `updateConfig__FPUcb`), and CfNandManager now calls it
  through the header instead of a premangled extern. Class_80296898 has an out-of-line ctor
  (`__ct__14Class_80296898Fv` calls init()), which is why COption's __sinit tail-calls it. The four
  CfGameManager reslist wrappers are `firstObjB48/B68` and `nextObjB48/B68` taking `cf::CfObject*`.
  `readConfigCell`/`readCurrentConfigCell` return u16 and `getCellMax` returns int (the caller masks
  follow from those). `applyConfig` was really `configDecrement`. Rows 10-13 step the other way in
  both configIncrement and configDecrement, which is what retail does. The option tables are five
  file-static arrays pooled off one base (`sOptionCatMsg` .. `sOptionBclnVisible`).
- CEquipItemBox sorts (2026-12-09): the two ITM_wpnlist sorts are `sortEIBByAttLev`/`sortEIBByGrdRate`
  (column names from the strings). They match once the table pointer goes through a `void* wpn`
  local that is reloaded before each BdatGetU8Direct call (retail loads spItmWpnListFileData twice).
  Also renamed: SkillCategory/SkillAttach (BTL_skilllist), ArmPhy/ArmEth/ArmType/EvaRate
  (ITM_equiplist). CItemBoxGrid's SortGridByKindName/Alt are the same att_lev/grd_rate sorts and
  still use fake u32 casts; rename and apply the same shape there next.
- CfObjectColl (2026-12-09): 0xA0..0xD0 are `ml::CVec3 mSegStart, mSegEnd; f32; ml::CVec3 mLerpStart,
  mLerpEnd` (the `CollVec` view is gone). The CollObjSetup* family takes `const ml::CVec3*`
  (const lets the scheduler hoist the b-loads as retail does) and copies with the implicit
  memberwise assignment (lwz/stw; CVec3's copy ctor would use lfs/stfs). Callers in pluginCfs,
  CfGameManager and ocUnit now use the header declarations instead of local `void*` decls;
  ocUnit's moveByOffset matched as `CVec3 target; target = *pos; target.y += d;`. Open: `__dt`
  stores CfObjectColl's own vtable (lbl_eu_80528600, this TU's .data) but the class is
  `__declspec(novtable)`, so the real vtable has to be emitted here first.
- Checkpoint baseline (2026-12-09): report_last.json had not been accepted since 2026-12-06, so the
  first checkpoint after it reported the already-allowed LOSTs `Coli_WalkReport` (VT-COLIMAN, above)
  and the weak `~CScnItem` copy in CScnItemCameraNw4r (CScnItem stage 1). Accepted with this
  checkpoint; both stay on the regain list. land's last_snapshot was also stale; this landing used a
  HEAD-tree snapshot via `--baseline`.
- CItemBoxGrid (2026-12-09): the ITM_wpnlist sorts are `SortGridByAttLev`/`SortGridByGrdRate` (same
  reloaded `void* wpn` shape as CEquipItemBox). Most of the `u8* p = (u8*)this` raw offsets are now
  members (byte-identical per function, checked with a per-symbol .o compare); `field_58` is s32.
  TickItemBoxGrid matched once it used `mInfo.mPage`'s inline GetKind/SelectFirstSlot, and its
  `BdatGetPtrDirect(*(u32*)tbl, ...)` double dereference was a real bug (retail passes the pointer).
  Open: the GridMoveCursor* functions and the CItemBoxGridSubMenu/CItemBoxPage helpers share one
  `u8* sub` for the grid and the page as a colouring hack. `ArrayGet12`/`CopyTabSlotVec` (global,
  used by CItemBoxLine/CEquipItemBox too) have CItemBoxPage::GetItemId/GetPos bodies; check whether
  they are out-of-line inline members before renaming. The unit's .text is still 0x104 short, so
  matching functions read ◇.

## KyoshinHeap singleton and region objects (code_800A75FC), 2026-12-09

- The 39 hand-expanded `if (!sKyoshinHeapInitialized)` blocks were the inline `KyoshinHeap::getInstance()`
  (function-local `static KyoshinHeap instance`), same pattern as CfGameManager. Ctor = handles -1 + `clear()`;
  dtor and `KyoshinHeap_Shutdown` = `release()`. Symbols: `sKyoshinHeapState`/`sKyoshinHeapInitialized` ->
  `@LOCAL@/@GUARD@getInstance__11KyoshinHeapFv@instance`, `__dt__800A75FC` -> `__dt__11KyoshinHeapFv`.
- `sHeapRegionBlocks` + `sHeapList38/58/78` were six static `cf::CtrlObjectParamArtsSlot` objects, each with its
  own dtor registration (retail sinit is the compiler-generated `__sinit_\code_800A75FC_cpp`, pooled off one
  base). `CtrlObjectParam_InitListElement`/`__dt__800A34E0` are that class's ctor/dtor (the old
  `CtrlObjectParamClear16::clear16Bytes` view is gone).
- The `.data` offset tables are local statics of `KyoshinHeap_GetPtrTblA/B`; the zero table at retail
  `.bss+0x180` is `GetPtrTblB`'s `sOffsetsZero` (retail `Ptrs1[0]` points at it; we had 0). Deferred local-static
  emission is what puts it after the singleton.
- Retail constants were wrong in our source: 0x5E8800/0x70E800 (not 0x5F8800/0x718800) and GetField54's tag
  0x11111111 (not 0x22222222). The `sHeapList78`/`sHeapList58` doubled null guards are `KyoshinHeap_Free78` /
  an inline Free58.
- Open: `CtrlObjectParamArtsList` {head, bound} is a second view of `CtrlObjectParamArtsSlot`; merge them and
  type the `void*` list parameters in code_800A75FC. CreateRegions' second/third blocks equal
  Reset78Stage/Reset58Stage bodies (defined later in the TU, so they cannot be inline calls as written).

## CfResReloadImpl split (2026-12-09)

- Retail `kyoshin/cf/CfResReloadImpl.cpp` covered two TUs. The second starts at `getReloadParam0` (US
  text 0x8016F2E0) and now lives in `kyoshin/cf/CfWeather.cpp` (real name unknown). Evidence: the
  class functions never touch the `sReload*` .sbss globals and every later function does. The .sdata2
  pool repeats 0.0f/1.0f/2.0f across an 8-aligned boundary at 0x806676B0 (MWCC dedups within a TU). JP
  has a TU-local `@stringBase0` at .rodata 0x804FE970, the second half's string block. The trailing
  sinit and the .ctors entry belong to the second TU.
- Both pools now come from literals in source order (no `lbl_eu_8066769x/6Bx/6Cx` externs). The weather
  column table `lbl_eu_80531068` = {"", "wind_M", "wind_D", "wind_E", "wind_N", NULL} is defined just
  before `updateReloadP1`, so its short literals follow the floats in .sdata2. The old
  `const double ... = 0x4330000000000000ll` definitions had wrong values (an integer converted to a
  double); they are gone.
- `code_8016F2E0` uses the default Wii/1.1 compiler. Under it, getReloadDelay and seedReloadTmr (one
  shared `reloadDelay()` inline) and updateReloadTypeState match fully, and calcReloadPrm,
  getReloadCand and runReloadMain improve. Under GC/3.0a5.2 none of these match. All Wii versions
  (1.0, 1.0a, 1.3, 0x4201_127) compile the same, so the retail TU is Wii. The cost:
  loadReloadInfo (✓ under GC) is 86%. Wii schedules the last-loaded store (`sth r3`,
  sReloadSubId) ahead of `stfs f0`, and no source shape we tried avoids it. Tried: locals in all
  declaration and store orders, a direct field copy, a struct copy, int/u32 locals and an inline
  setter. Landed as `lost:loadReloadInfo` (net +1: seedReloadTmr and updateReloadTypeState gained). Open residual.
- The class TU (CfResReloadImpl.cpp) still needs GC/3.0a5.2: under Wii, getReloadAttrId stops matching.

## CActParamAnim steerAnimHead helper calls (2026-12-09)

- Retail `steerAnimHead` (0x86c) calls every same-TU helper out of line (wrapAnglePi ×12,
  getTurnTarget ×14, testFlagMask, clearFlagMask, safeFSqrt ×4). startAnimSlot, stepAnimFrame and the
  startAnimDual gates in the same TU inline those helpers. With `-inline auto` ours inlines all of them
  (0x101c).
- Tried: unit-wide `-inline noauto` (startAnimDual gates and other functions lose ✓) and a per-function
  `#pragma dont_inline` (0x918, 78%, no other change). The land gate bans the pragma (`ban:pragma`,
  noinline smell), so nothing landed. A likely cause is MWCC's auto-inline size budget being used up by
  the time steerAnimHead is compiled (retail definition order or bigger bodies before it). Open residual.

## KPAD pool order: source order + dead-stripped KPADSetBtnRepeat (2026-12-09)

- KPAD.c functions were in a non-retail order and used address-named `static const f32` pool labels.
  Reordered to retail text order, replaced the labels with literals, and turned the read_kpad_dpd
  `const f32` locals (emitted as separate `dpd_scale$…` objects) into literals.
- The retail pool starts 0.0f, 0.5f before reset_kpad's constants. KPADSetBtnRepeat is declared in
  revolution/kpad/KPAD.h and absent from retail, so it is reconstructed as a dead-stripped function
  (policy 2026-11-22) with only the evidenced body: a zero-pulse test and +0.5f rounding. The
  sampling-rate multiplier of the real SDK body is not evidenced (no such pool constant) and is left
  out. KPAD 11/29 -> 22/29.

## CPcKizunagram split: CActorParamSkillSlots.cpp tail TU (2026-12-09)

Retail `kyoshin/CPcKizunagram.cpp` covered two TUs. The tail (KizunagramPackChart ..
unlinkSkill, 0x80260D58-0x80261C5C) has its own `.rodata` string pool
(`lbl_eu_8050DB18`: "name", "skill", "val1", "val2", "time", "flag"), its own `.sdata2`
("val?", int->float magic), contiguous trailing extab/extabindex records, and speed-style
codegen. The old single TU needed five `#pragma optimize_for_size off` / `use_lmw_stmw off`
blocks to fake that. It is now `kyoshin/cf/object/CActorParamSkillSlots.cpp` on the default (-O4,p) flags, with
no pragmas and every previous match kept. It is not part of code_8025FB10.cpp, which keeps
its strings in `.data`. The name is ours (no retail evidence). Residual: retail's pool begins
with "name", which no surviving function uses, so it most likely came from a dead-stripped
caller whose name is not attested. Not reconstructed (dead-strip policy).

## Weak __RTTI__10IWorkEvent in IWORK_EVENT_INLINE_DTOR TUs (2026-12-09)

Every TU that defines IWORK_EVENT_INLINE_DTOR (CPcKizunagram, CKizunagram, CFade, CLoad,
CTutorial, ...) emits a weak `__RTTI__10IWorkEvent` plus its local "IWorkEvent" name string
in `.rodata`. Retail split objects never carry them: the weak RTTI is deduped at link time,
and its orphaned name string is dead-stripped. Unlinked, the extra 0xC string shifts the
TU's string pool, so string relocs show as objdiff reloc drift (≈) while hexdiff passes.
This is a link-only artifact. MWCC emits the weak base RTTI even when the base dtor is
out of line (probe: class IW { virtual ~IW(); ... }), so no source shape avoids it. The
.reloc.o post-process only feeds the link, not objdiff. In CPcKizunagram (RTTI names precede
@stringBase0), the faithful string literals reproduce the retail pool byte-for-byte (+720
identical .rodata bytes, 41 fake label uses gone) but leave 7 functions ≈ instead of ✓.
Landed with `lost:` allowances (KIZSPLIT), the way checkpoint 39 did it. Regain: teach the
objdiff/report pipeline to compare against objects with weak-only RTTI data dropped. That
is a measurement change and lands on its own.

## CPcKizunaChart rework + code_8025FB10 follow-up (2026-12-09)

- CActorParamSkillSlots.cpp now uses one chart struct (CPcKizunagramBig: `slots[11]` as a union with
  `treeSlots[5]` + `linkedSlots[6]`, so the per-character functions address slots 5..10 through a
  displacement like retail), plus inline `ClearEntry`/`HasSkillId`/`FindFreeEntry` helpers and a
  recursive ternary `KizunaEntryFindListHead`; see the MWCC_PATTERNS entry on recursive
  auto-inline depth. CPcKizunaChart::* became CPcKizunagramBig::* (renamed).
- The remaining Store*/Rebuild residuals are the pool's leading "name"/"" pair (6 bytes): no
  function left in this TU uses them, so every string address sits 6 low. Not reconstructed
  (no attested user). Regain path: find the weak inline that used "name"/"" (most likely a
  skill-name getter in a header) and instantiate it here.
- code_8025FB10.cpp (the next TU, starting at 0x80261C5C) operates on the same object
  (11 x 0xC4 groups, bitmap at 0x870) with its own copies of the entry struct
  (CUnkItem8025FB10 = CActorSkillEntry) and hand-unrolled 16-level goto ladders over
  IdTable_WalkToLast. A ternary IdTable_WalkToLast matches by itself, but the callers then
  inline only ~10 levels (0x1F0 vs 0x250), even with a cast-free walker, so the casts are not
  the cause. The 16-level depth needs another caller shape (open). Folding
  CUnkObj8025FB10/CUnkItem8025FB10 into CPcKizunagramBig/CActorSkillEntry is still worth
  doing for code quality.

## CBattleManager inline policy: dispatchBattleAI calls HandleMoveType45 (2026-12-10)

Retail `dispatchBattleAI` makes a real `bl CBattleMan_HandleMoveType45` (0xA0, same TU, defined later);
the `-ipa file -inline auto` build inlined it (0x458 vs 0x400). Plain `-inline noauto` fixed it but
lost 14 ✓ (dtors stopped inlining `~CChainTime` / `~UnkClass_800D8DBC`; updateBattleAction /
emitBattleMoveEvents stopped inlining the file-local helpers); `-ipa off` lost regalloc on the reslist
dtors / resetBattleState. Landed the MWCC_PATTERNS noauto recipe instead: unit flag `-inline noauto`,
`inline` on exactly the bodies retail expands (the two out-of-line dtors and the eight file-local
helpers emitEvent/installSlot/distLE/actorDelta/talentBit/talentEmitSpecial/IsValidPtr/BattleStateCheck),
and calcBattleDamage reads `CBattleManager::spInstance` directly (retail keeps a global, non-inline
`getInstance`, so it cannot be both emitted and inlined). Table: 63 → 64 ✓, no other row changed.

## Open MWCC idiom: double cntlzw bool normalisation (2026-12-10)

Retail `CtrlPad::updateAim` (and `CtrlRemote::decideAction`, `func_800DCB54`, `updateBattleAction`,
`CfObjectMove_resetMoveTarget`, `checkArtsFull`, ...) test pad/flag queries as
`and r0,r0,rM; cntlzw; srwi 5; cntlzw; srwi. 5` — a value normalised to bool twice before the branch.
Tried under Wii/1.1 with the CtrlPc unit flags (`-inline noauto -ipa file`): `(x&m)!=0`, `!!(x&m)`,
implicit u32->bool return, `!((x&m)==0)`, `!off(m)` with nested bool inlines, `bool r=...; if (r)` —
all fold to `neg/or/srwi.` or a single `cntlzw/srwi.`. Pad queries currently sit in
`CtrlPc::isHeld/isPressed/isShortPressed/isLongHeld` (CtrlPc.hpp). Crack this once and the same
shape should fall in all the listed functions.

Related: `CtrlPc::updateInput` / `CtrlRemote::decideAction` reload `mField3F60->mField4EC` for
`|= 0x10` right after testing `& 0x10` (retail does not CSE the load); our source CSEs it
(-4 bytes). Bitfield store and a local copy did not change it.

## Open MWCC idiom: member-dtor flags 0 vs -1 (2026-12-10)

`UnkClass_805764CC::~UnkClass_805764CC` (code_800B06A4) is now an empty body with
implicit member destruction, matching retail's call sequence. The one residual is
the flags argument of the `+0x20` `UnkClass_800B0AD8` member dtor call: retail
passes `li r4,-1`, while our build passes `0`. The reslist members and base get
`-1` in both. Moving the definition order does not change this. An explicit dtor
call would double-destroy the member, so the implicit form is kept until the
trigger (probably class shape: non-virtual dtor and no vtable) is known.

## code_800B06A4: move to the generic reslist (2026-12-10)

Evidence: if the three per-TU `reslist<...>` specializations get real `reslist()`
member constructors, `UnkClass_805764CC::UnkClass_805764CC()` matches exactly
with implicit base/member construction. That takes a mem-initializer list for
the 0xCA0..0xCAC zero words, a real `ml::FixStr<64>` member at 0xCB0, and the
body stores followed by `zeroFirstWord`. The retail symbol names would then be
`__ct__24reslist<PQ22cf8CfObject>Fv` and its two siblings.

That route raises `lib_template_respecialize` by 3, so it was not landed. The
retail-faithful fix is to drop the hand specializations (`reslist<cf::CfObject*>`,
`<cf::TboxInfo>`, `<cf::IFactoryEvent*>`, `_reslist_base<...>`) and use the
generic monolib template. Its layout already fits: TboxInfo's 0x24 node puts
mList at 0x2c. Then port the flat bodies' field names (field_0x14/0x18/0x2c …)
to mList/mCapacity.

## Open MWCC idiom: BOOST_FOREACH-style slot loops in CfSoundMan (2026-12-11)

CfSoundMan_ApplySlotGain / StopSound / SetSoundVolume / SetSoundPan / StopRecordSounds /
PauseRecordSounds walk `gCfSoundSlots[64]` with a flag loop whose retail labels decode to
`for (bool c = true; c && p != end; c ? ++p : 0) if ((c = false)) {} else for (...; !c; c = true) { body }`
(double `beq` on one CR = the un-folded increment ternary). Writing exactly that gets
ApplySlotGain 88.0 -> 91.8%: the increment test now matches, but our build still jump-threads the
inner loop entry (`c = 0; goto check` becomes a direct jump into the body) where retail keeps
`li r0,0; b check`. A `set_false(bool&)` helper (real boost shape) does not help (88.0). Not landed:
the macro shape should be fixed once in a shared header and applied to all six loops together, after
finding what stops the threading (try the oracle on ApplySlotGain).

## CVS_THREAD unit decompiled (2026-12-11): range-check spelling + `-inline noauto`

- **Range checks:** Wii/1.1 folds `x >= lo && x <= hi` (and `x < lo || x > hi`) into
  `subi; cmplwi`. Spelling with the constant on the left, `lo <= x && x <= hi` /
  `!(lo <= x && x <= hi)`, keeps retail's two signed compares (`cmpwi lo; blt; cmpwi hi; ble`).
  In CVS_THREAD, retail folds only SelectBattleVoice case 5, so that one keeps `x >= 7 && x <= 8`.
- **Inline policy:** retail inlines the shared helpers (playing check, stop, scene-voice request)
  only into the functions that come before their out-of-line C-ABI copies, never into the
  later callers. `-ipa file` ignores definition order and `-ipa off` still auto-inlines
  RequestVoicePlayback. `-inline noauto` plus `static inline` helpers reproduces the whole TU
  exactly (.text 0xDF0 == retail).
- **voiceNoop** is a `cf::CVS_THREAD` member: retail stores `{0,-1,voiceNoop}` as a
  `void (CVS_THREAD::*)()` constant, CVS_THREAD has no base class, and MWCC rejects a
  cross-class ptmf cast. Renamed `voiceNoop__Q22cf10CCharVoiceFv -> voiceNoop__Q22cf10CVS_THREADFv`.
  The definition stays in CCharVoice.cpp at its retail address.
- **Open:** the CVoiceHandle actor view is really `cf::CfObjectActor`. Its CfObjectMove base
  sits at +0x3E9C (null-checked conversion), and CBattleState sits at +8. A real-class retype of
  CVoiceHandle across the cvsys TUs would remove the `actorVoice` cast helper and the CVoiceVTV
  phantom vtable.

## CScriptCode + CLight real signatures (2026-12-11)

- CScriptCode's parser routines were fake `…__11CScriptCodeFv` free functions. Retail's dispatcher
  calls vtable slot 1 with `(&m_token, key)`, which is `IWorkEvent::WorkEvent1(void*, const char*)`;
  CScnCameraMan (an IWorkEvent) passes `this` to parseLines and is the handler. The fake
  `CCmdDispatcher` interface is gone. The functions are now static members (parseLines,
  dispatchCommand, registerCmd, unregisterCmd(key)) plus member splitSegments, with real mangled
  names (renamed in all regions). Only splitSegments is still open (84%): a natural
  `char (*)[256]` 2-D form scores lower than the existing explicit-base loop, so the old body stays.
- `CScriptCode::create` uses `const char* name = "CScriptCode"` before the `new` so the literal
  is hoisted into r31 ahead of the allocation (same shape as CDeviceFont::createLayer).
- CLight layout is now mPos(CVec3) / mColor(CCol4) / mDir(CVec3) / mpLightObj / unk30 / unk34 /
  mIntensity / unk3C. All extern "C" LightCtl* prototypes live in monolib/scn/CLight.hpp; the
  per-TU fake prototypes in CVirtualLightObj.hpp and CScnEnvLgtCtrl.hpp were removed.
  LODMemMan.cpp still carries its own `LightCtlInitGXLight(u8*,u8*,u8*)` (open).
- Open: LightCtlSetColor (95.8%) and LightCtlScaleColor (79%). Retail builds the GXColor at
  sp+0x8 and copies it to the by-value argument slot at sp+0xc. ScaleColor also `frsp`s the
  intensity while storing the raw f1 to +0x38, which suggests an f64 parameter or a helper.
  `nw4r::ut::Color` reproduces the stack shape but adds EH records (its dtor), and retail has none.

## 2026-12-11 — nw4r math inlines replace hand-expanded asserts (ASINRAD / ACOSRAD / FSQRT)

- Decision: every hand-expanded `AsinRad`/`AcosRad`/`FSqrt` assert block (and the fake per-TU
  `lbl_eu_*` string externs, once-flags and wrapper functions) is replaced by the real
  `nw4r::math::*` inline. Retail has exactly one definition of each assert string, so they carry
  their real names in symbols.txt (`@STRING@FSqrt__Q24nw4r4mathFf[@0]`, AsinRad, AcosRad), and the
  headers use `#line N "triangular.h"` / `#line 627 "arithmetic.h"` so `__FILE__`/`__LINE__` match retail.
- Residual: the FSqrt inline's `0.0f` literal now pools in-TU. CScnEnvLgtCtrl (fake shared
  `kLgtZeroShared`, .sdata2 -184 B, 2 ◇) and CtrlNpc `CtrlNpcSetupMoveAction` (retail borrows
  lbl_eu_80666698) lost ✓ under `lost:` allowances. CMat34 getRot* are 100% but ◇ on .sdata2 order
  (retail pool starts with 0.0). Regain by fixing constant order / removing the fake named zeros; never
  by re-expanding the inline.
- Gate rule (compare.py): a merge DST inherits SRC's extab False (CSchedule merge).
- Open (CInfoCf): retail `__ct__cf_CInfoCf` is really `cf::CInfoCf::CInfoCf()` (virtual dtor only;
  vtable = RTTI/0/dtor). Converting it is blocked on CTaskREvent: retail constructs CInfoCf as a real
  member inside a real CTaskREvent ctor, while ours is the free function `__ct__cf_CTaskREvent`.
  Placement new brings EH and a frame pointer, and a pre-mangled extern is banned. Do it together
  with the CTaskREvent real-class conversion.
- `lbl_eu_8065FC18` → `gEffectSystem` (name-guess; 0x88 B .bss owned by effect/code_804C8684,
  driven by CTaskGameEff EffSys_*). JP label lbl_8065A780 (same size) is not mapped yet.
- Menu Move/cbRenderBefore gate shape (2026-12-11): retail's `beq body; b end` comes from a single
  `if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;` (same as CSysWinSave::Move).
  The goto-chain and `goto end; goto body;` peephole hacks were replaced (PTGauge, Kizunagram,
  EnemyState, BattlePlayerState, ArtsSelect, Vision, KeyAssign, SymbolMark CArrow3D, UIBattleManager).
- CFloorMap / CMenuPTGauge: function-local `const f32` constants (emitted as @LOCAL@ pool objects)
  were replaced by literals. The remaining ◇ there is literal creation order (retail 1.0/0.0 first in
  CFloorMap; 300 before 128 in PTGauge) and a non-folded `12.0f + 12.0f` in FloorMap_PickMarkerRow.

- 2026-12-11 COLLMERGE: kyoshin/cf/CfColl{AABB,Capsule,Circle,Cylinder,Sphere}Impl merged into
  kyoshin/cf/object/CfObjectColl (one retail TU: shared .sdata2 pool 0x80666910-58, contiguous .rodata
  RTTI names, .sbss impl singletons). Impl headers inlined into CfObjectColl.cpp. Follow-up: make
  CfCollImpl + the five leaf impls real virtual classes (function-local static instances in
  CfObjectColl_initCollImplInstances, vtables 0x805287A0-0x80528830) so the compiler emits the RTTI
  names (incl. CircleImpl/CfCollImpl/CfObjectPoint) and the Sphere .rodata byte blob goes away
  (regains .rodata 0xC0; landed with a data:.rodata 112 size-mismatch allowance).
  Scope found: our CfObjectColl.o emits no .data/.sdata at all (retail 0x258/0x40: CfObjectColl vtable
  0x80528600, hierarchies, leaf impl vtables, CfObjectPoint hierarchy) because CfObjectColl is
  `__declspec(novtable)` and its overrides (copyCollPosition, syncCollVectors, ...) are extern "C"
  premangled stand-ins. Also misplaced: the impl singletons/guards (.sbss 0x80663EA0-EC8) are defined
  in code_800A75FC.cpp, and the impl pointer table lbl_eu_805285E8 sits in code_800AA008's .data split;
  both belong to CfObjectColl (data 0x805285E8-, sbss 0x80663EA0-). Do as one real-class project.
  2026-12-11 scoping note: CfObjectColl needs the CfObject-family slot names unified first. Point/Coll
  spell their overrides differently from the base slots (0x48 loadPointData vs CObjectParam_UnkVirtualFunc4,
  0x58 resetCollTimer vs CfObject_UnkVirtualFunc2, 0x6C notifyChildUpdate/refreshCollLink vs
  CfObject_UnkVirtualFunc7() -- Point's takes a CVec3*, 0x70 setChildPoint(CfObjectPoint*) vs
  CfObject_notifyEventDone(), 0xA8 syncCollVectors, 0xB8 copyCollPosition, 0x160 isCollEnabled vs
  UnkVirtualFunc68). CfObjectPoint.cpp keeps a private duplicate tree; CfObjectMove has a hand vtable
  array; CtrlAct.hpp/CfGimmick.hpp carry more copies. Do as one family-wide rename + signature pass.

## 2026-12-11 PANESIZE: weak nw4r inline copies get their real names
- `writePanePos` (0x80124D64) is the weak out-of-line `nw4r::lyt::Pane::SetSize(const Size&)` and `TagCopyVec2f` (0x8012869C) is the weak `Size(const Size&)` copy ctor. Retail keeps the first copy in link order: CQuestWindow, then CTagProcessor. MWCC emits the weak copy right after its first out-of-line user, so callers that write `pane->SetSize(sz)` / `Size s = pane->GetSize()` reproduce retail placement. The stand-in definitions and extern "C" declarations are gone from 13 units.
- Evidence about `-O4,s`: under `-O4,s`, an in-class inline with a single call site in the TU gets inlined, but one with several call sites stays out of line. CSelShopWin and CNumSelect call SetSize out of line twice, so they are really `-O4,s -func_align 4` (both still 15/15 and 22/22). CPassiveSkill's refreshLearnGrid dropped a real `pane->SetSize(pos)`, which has been restored (the second call site keeps init out of line).
- Not done: `code80135FDC_setVec3` is the weak `VEC3(f32,f32,f32)` ctor, but retail AccumPaneWorldPos inlines one construction and calls the copy for another while code_80135FDC is `-inline noauto` (`-inline off` drops 93→61). The name is kept as a stand-in until that TU's flags are understood. CMenuUpdate (`-inline noauto`, hand-flattened: getField10/setVec2/setFieldFloat10 are weak GetRootPane/Size(f,f)/SetFrame copies) now writes real `Size`+`SetSize` in RebindLayout (already ✗, 99.87→98.35 fuzzy). It needs its own inline-policy pass; `-O4,s` was 22/36 on the current source.
- CPartyStateWin (2026-12-11): retail `__ct__CModelDisp` (us 0x...; stand-in name) is the real `CModelDisp::CModelDisp(u8*)` (`__ct__10CModelDispFPUc`). Our ctor byte-matches once `lbl_eu_806681EC` is declared `const` (done). The rename is blocked because CPartyStateWin hand-constructs its members through premangled extern "C" ctors (CTitleAHelp/CModelDisp/CPartyState/CModelDispEquip/CEquipChange/CSysWin, a hand vtable at lbl_eu_805352DC), so naming the real ctor raises ban:premangled. It needs a whole-unit real-class conversion (members at 0x18/0x50/0x3038/0x3090/0x4150/0x6BA8; the 1391 temp+`__as__`+dtor is `mModelDisp = CModelDisp(scn)`).
- CMenuVision ctor (2026-12-11): now real source (an inline `CMenuVisionEntry()` ctor; MWCC peels element 0 of the array init; the body is `mEntries[i] = CMenuVisionEntry()` over a u8 index; `mScn` goes in the init list; IUIBattle zeroes unk54/55). It is byte-identical apart from reloc names: retail `lbl_eu_8052C1C0` is the weak `__vt__18CTTask<9IUIBattle>` (kept in CMenuArtsSelect .data), and `lbl_eu_80667DC0` is a 0.0f pool entry. The vtable rename needs CMenuPTGauge/CMenuArtsSelect/CMenuBattleDamage/CMenuBattleCommu to stop poking `lbl_eu_8052C1C0` as a hand interim vtable (real CTTask<IUIBattle> bases).

## CActParamData eval-callback family (evalParamFloat/Byte/Cb0C/Cb14/Cb18/Cb28/Timed/Base, applyParamMask) — 2026-12-11
- Hypothesis (unproven): the fire test is a shared inline, e.g.
  `static inline int paramShouldFire(float t, ActParamVals5* vals, ActParamHost5* host) { if (lo <= 0 && hi >= 8) return 0;
   return (t <= hi && paramRising(t, lo, host)) || (t == hi && paramAtRising(t, lo, host) && f58 < 1); }`
  with `paramRising/AtRising` = `return t >(==) lo && ((ActParamData388*)host->mObj04)->mFloat388 > 0.0f;`
  (helpers take `host` so the obj load stays lazy). evalParamFloat: 89.1%, 0 structural, 12 GPR swaps
  (fire r4 correct; middle `&&` temp / inner helper-return temp come out r5/r6 vs r0, retail r0 vs r5/r6).
  Explicit int temps without inlines get copy-propagated away (40%). Not landed: the goto version
  (95.5%) still scores higher. Capture of the 82.7% variant: /tmp/xb/regalloc/evalParamFloat*.json.

## 2026-12-11 CMenuLandTelop residuals
- `getTelopString` (0x801464AC) sits after the compiler-emitted MI thunks and reads its own
  string pool `lbl_eu_805018A8` ("name_dbg\0name\0\0elem\0"), so it most likely
  belongs to a separate TU (with dead-stripped neighbours using "name_dbg"/"elem"). It is
  not re-split yet: the TU name is unknown, and the stripped bodies have no evidence.
- `Move` is at 99.47% with pure register swaps in the landmark loop (retail colours
  rec/msgId/i/data as r26/r25/r24/r23, and the per-case alloc handle as r30). The oracle trace is at
  /tmp/xb/traces/lt_move.trace. The local `heap` per case keeps retail's
  getAllocHandle-before-volume order. An explicit `blocked` if/else-if chain gives
  retail's materialised r0 flag (a single-use inline helper is banned).

## 2026-12-11 CfGimmickObject step handlers / driveMoveSounds residuals

- CfGimmickObject: field_74 now has inline `isFlag/setFlag/clrFlag` accessors (CREvtModel recipe):
  they reproduce retail's per-test field reload and replaced both `volatile` hacks. GimObjAdvanceStep,
  GimObjDriveStepActivation, GimObjTickSpawnSteps and GimObjTickCountdownSteps are byte-correct when
  GimObjUpdateStep is a real (non-inlined) function. Today it is an empty stub that MWCC auto-inlines,
  so they unlock once GimObjUpdateStep is written. GimObjTickStepCountdown and GimObjTickCountdownSteps
  also need the unit's .sdata2 literal-pool order (0.0f/30.0f relocs).
  field_14A[3] was split into a separate `u16 field_150` (spawn countdown seed, separate bdat column).
- CKizunagram tickKizLine: 100% bytes, but literals 0.0f/1.0f resolve to TU-local pool entries
  instead of lbl_eu_80668828/34. The unit's .sdata2 pool still needs reconstructing (label ban blocks new extern uses).
- CfObjectImplMove::driveMoveSounds(void* src, CfMoveSndParam*): real signature + body (was empty
  stub, slot +0x1C of IActParamEvent; renamed in all regions). 96.2% objdiff: retail lays out the
  mode-1 body before mode-0 while comparing 2,0,1 (switch shape not yet found), plus f-register order
  in the 0.01*vol*(1-fade) product.

## 2026-12-11 CfGimmickObject pool order / ctor / QueryTrigger

- CfGimmickObject .sdata2: retail pool is 0.0, 1.0, magicS, 20.0, 120, 30, 240, magicU, 5.0. The 20.0
  slot comes before 120.0 although its first retail reference is GimObjDispatchStateRefresh (after
  UpdateStep). Neither an inline nor an auto-inlined static helper defined before
  GimObjUpdateStepCountdowns creates it, so it is a dead-stripped-function slot. No name evidence,
  so it stays as debt (dead-strip policy). Consequence: the ctor's missing retail calls
  (`removeLODEntry(lod, 0.0f)`, `refreshLOD(lod, 1.0f)`, `field_180 = 0.0f`) were tried and reverted.
  Adding them moves 1.0 to A4 and shifts 120/30/240/magicU off their retail offsets, which costs
  GimObjTickStepCountdown's ✓. Restore them together with the full ctor rewrite. That rewrite needs a
  real `CfGimmickObject(...)` ctor; the vtable lbl_eu_80534F70 is currently hand-built in
  CfResTboxImpl's .data, but retail places it at CfGimmickObject's .data end (split edit).
- CfGimmick_QueryTrigger: the mask bits were byte-swapped (0x00C00000/0x00800000/0x01000000 → retail
  0xC0/0x80/0x10) and the sub-object lock bit was 0x800 (retail 0x100000). Both fixed with a
  `cfIsPlayerActive` inline. The remaining residual is a doubled `beq` after the 0x100000 test at
  all 4 inlined sites (0x10 bytes). It is unique in the whole retail asm, and none of ~25 spellings
  reproduce it.
- requestOrderConfigVoice (code_802B8A3C): retail's `cmpwi; beq; b` merge points come from
  early-return search helpers (target lookup, battle-gimmick lookup, a combining wrapper, each
  used once). With those helpers the function is 98.5% (register colours only). They trip
  `ban:single_use_inline` +3, so the landed form inlines them by hand (92%) and keeps only the
  two-use `findOrderConfig`. Regaining the rest needs an owner-approved single-use allowance.

## 2026-12-11 CMiniMap unit: retail function order
- Retail .text order starts with the MiniMapTable/Gimmick helpers (MiniMapInitTable3x5, BuildMarkerPanes,
  MiniMapPlaceMarkers, MiniMapResetGimmickTables, InitGimmickTables, FillMarkerEntry, UpdateGimmickRows,
  RebuildGimmickPanes), then ~CMMClock, CMMClock::OnFileEvent, ~CMMTex, MiniMapRequestMapImage,
  CMMTex::OnFileEvent, CMiniMap ctor/dtor, UpdateSubobject, TeardownMarkerPanes, CMiniMap::OnFileEvent,
  UpdateMapIcons, UpdateMapView, ~CMenuMiniMap2, Init, Term, Move, cbRenderBefore, create, the 3 globals, sinit.
  CMMClock() and CMenuMiniMap2(CScn*) have no retail symbols (inline).
- Reordering the source fixes the @stringBase0 order (MiniMapInitTable3x5 → 100% bytes, CMiniMap ctor +3.6%),
  but sinit_8011C418 drops ✓→◇ (linked address moves while UpdateMapIcons/RebuildGimmickPanes are still
  oversized), so it was not landed. Do it together with the sdata2 order (retail starts with an 8-byte
  lbl_eu_80667088, probably the "CMMTex" RTTI name) and the create() EH frame (ours saves sp for cleanup).
  Script used: reorder top-level definition blocks by anchor line + brace matching, then add forward decls.

## 2026-12-11 CPassiveSkill: lbl_eu_80668904 is the TU's 0.0f pool literal

`CPassiveSkillLine_refreshGridAlpha` matches 100% with the natural clamp
`f32 f = v; f /= 255.0f; if (f > 1.0f) f = 1.0f; else if (f < 0.0f) f = 0.0f;`.
`lbl_eu_80668904` is retail `.float 0` in this TU's .sdata2. Writing `0.0f` in
that one function creates a second pool entry (-72 identical .sdata2 bytes).
Replacing all 13 uses in the TU loses 8 ✓ (ctor, stepState*), because the pool
order differs. Spelling the clamp with the extern label raises the label counter.
The function stays on its old shape until the TU's .sdata2 pool order is
reproduced from real literals. After that, convert every `lbl_eu_80668904` use
to `0.0f` in one change.

## CfGameManager hand-written CfObjectImpl* ctors (2026-12-11)

`__ct__80080254/80080338/800814BC/800815A4/80081B80` are the real `CfObjectImplWalker/Pc/Npc/Obj/Ene`
ctors (final vptrs prove it). Replacing the Npc one with `new (CfRes_getHeapHandle()) cf::CfObjectImplNpc()`
plus the header's inline ctor makes MWCC emit a byte-exact `__ct__Q22cf15CfObjectImplNpcFv` at the retail
spot, but the callers sit inside the file's `#pragma dont_inline on` region (3266-4881), so
`operator new(size, handle)` becomes an out-of-line `__nw__FUlUl` call where retail calls `allocate`
directly. Turning inlining back on for the callers inlines the ctor too. The region itself is an
approximation; settle how retail kept getInstance/ctors out of line but `operator new` inline before
converting these (then rename the five symbols to their mangled names).

## CMenuEnemyState: Pane overlays (ObjBBFlag/PanePosLayout) not yet replaceable by nw4r API (2026-12-11)

Tried retyping the cursor/menu/panel pane fields (`field28..3C`, `field7C..A0`, panel `obj1..3`,
`unk38..48`) to `nw4r::lyt::Pane*` and replacing the `+0xBB` flag-byte overlays with
`SetVisible`/`IsVisible`. Net regression (CursorUpdate 87.7->82.2, SearchHighlightTexture 89.8->80.6,
HighlightPane lost its match under alternate SetBit forms). Cause: in large functions (EneSt_CursorUpdate
once `arrow->SetVisible(false)` follows `arrow->SetVisible(true)`), our `detail::SetBit` form
(`&= mask; |= (v?1:0)<<pos`) leaves `ori r0,r0,0` (a nop) after every constant-false SetVisible;
retail has none. The `if (v) |= else &=` SetBit form removes the nops but regresses everything else.
The same SetVisible conversion was a clean win in CFloorMap (smaller functions). Open question: the
retail nw4r SetBit shape for this compiler, or Monolith's own visibility helper in CMenuEnemyState.

## 2026-12-11 — snd_StrmPlayer InitParam .sdata2 label externs (kept)

Retail snd_StrmPlayer .sdata2 pool is [0.0f, 2^52 s, 2^52 u, 1.0f, 127.0f, 63.0f]: a dead-stripped
function ahead of InitParam materialized 0.0f and both int->float magics first. With literals in
InitParam the compiler builds [1.0, 0.0, 127, 63, u, s] (◇). Retail-faithful choice: keep InitParam
referencing the two pool slots by name (`lbl_eu_8066A060`/`lbl_eu_8066A078`, MWCC_PATTERNS §1k
lever) until the stripped function is reconstructed with evidence; all other float helper shims removed.

## 2026-12-11 — g3d_calcview paired-single asm (user-approved)
- SS/OGWS `g3d_calcview.cpp` writes `GetModelLocalAxisY2/3` and the three `SetMdlViewMtxSR` row writers as paired-single inline asm inside an `__MWERKS__ && !NONMATCHING` guard with scalar fallbacks. Plain C++ does not reproduce retail (billboards 0x288 vs 0x258), so this is treated as retail source shape (PLAN §17.6 PS region).
- Landed as G3DCALCVIEW with `hard:ban:asm +3`, approved by the user. 11/11 matched.
- Follow-ups: the `nw4r/src/g3d/g3d_calcview.o` entry in `tools/postprocess_reloc_names.py` is now dead (the object emits `bbFunc` and by-value `ResMdl` mangling directly). Drop it in a standalone tools landing with a refreshed snapshot. Port the SS inline-virtual `g3d_rtti.h` (removes static-helper `IsDerivedFrom` in ~12 g3d units). Move MSL `std::sort` into `<algorithm>` and drop the local copies in g3d_draw/g3d_scnroot.
- 2026-12-11 (cont.): g3d_calcworld (`CalcSkinning`, +3) and g3d_calcvtx (+9) landed as G3DCALCSKIN with user-approved `ban:asm` allowances. Both are SS paired-single asm inside the `__MWERKS__ && !NONMATCHING` guard with scalar fallbacks. The calcvtx blocks already existed behind the `ASM()` macro in `include/compat.h`, which the ban counter misses. Follow-up: teach `tools.coop.land.bans` to count `ASM(` macro uses (a measurement change, so land it on its own).

## 2026-12-12 — fake-vtable sweep: parked conversions (patches in `.scratch/fvt_parked/`)
The "Fake vtables left?" sweep (Gemini omp chat, quota-stopped) left real-class conversions that the land
gate rejected. Landed the rest as FVT-INHERIT (4 gains); parked these, restoring HEAD:
- **CScnItemPool** (real `IWorkEvent`+`CDeviceVICb` bases, `reslist<CScnItem*>` members): retail ctor
  calls an out-of-line base ctor `__ct__IWorkEvent` (0x80143140, size 0x10, only 2 callers in retail);
  implicit inline base ctor costs ctor ✓→✗ and +8 split. Needs the real owner of 0x80143140 first.
  `data_vtables.hpp` stays until CScnItemPool + CWorkControl both convert.
- **CWorkControl** (compiler vtable/RTTI): .rodata 0x8D vs 0x90 — MWCC emits the RTTI name after the
  0x80 flow-name pool; retail has it first. The pool holds names of flows this TU no longer references
  (likely stripped callers), so it can't become literals yet.
- **CMcaFile** (real ctor `CMcaFile(void*)`): 3 callers (CModelDisp, CfResPcImpl, CModelDispEquip) use
  stack view structs; retail calls no `~CMcaFile` there, so a stack `CMcaFile` would add dtor calls.
  Needs the original caller shape (member object / placement) before renaming `__ct__CMcaFile`.
  v2 (`.scratch/fvt_parked/CMcaFile_v2_inline_dtor.patch`): inline-empty `virtual ~CMcaFile() {}` + real
  stack `CMcaFile mca(data)` in callers holds CModelDisp (18 ✓) and CfResPcImpl (39 ✓); only
  `ModelDispEquip_BuildPartyModel` loses ✓ (7 reg swaps): MWCC assigns frame slots in reverse source
  order, and retail has `mca` above tmpB/tmpA (as if declared before them). Needs the original
  tmpA/tmpB shape (likely CVec3 temporaries) before landing; ctor rename `__ct__CMcaFile`→`__ct__8CMcaFileFPv`.
- **CChainActorList / CfObjectPoint / HBMBase** `-RTTI off` removal: data losses (CChainActorList
  .rodata −168/.sdata −48, CfObjectPoint ✓→◇ + .rodata/.sdata2 −16, HBMBase .data −0xD18). Point's weak
  RTTI belongs in CfObjectColl's ranges — revisit with the §8.11 splits moves. Kept CfObjectColl's removal (dtor → ✓).
- **CScnTexWorkMan** (compiler vtable): 4 ✓ lost (renames `onViAfterDrawDone`→`viAfterDrawDone` not applied,
  ◇ from .rodata RTTI-name reorder) + .data −152.
  Retry 2026-12-12: the ◇ are a measurement artifact — MWCC emits a weak `__RTTI__11CDeviceVICb` + local
  name string (@NNN, 0xC) in this TU's .rodata ahead of `@stringBase0`; retail's linker dead-stripped both,
  and `run.py data diff` already excludes them, but hexdiff's function reloc compare doesn't (stringBase
  addend +0xC). Teaching hexdiff the same linked-view exclusion is a measurement change (own landing).
  Still blocking after that: .data 0x98 vs 0x8D and extab/extabindex diffs.
CfCamEvent_1's pad removal landed after typing the raw reads: `CfObjectMove` now names 0x63C..0x644 inside
the collision region (`mField63C/640/644`), and `CamEvtCalcAimPoint` takes `cf::CfObjectMove*`.
- 2026-12-12 FVT-ACTPARAM / FVT-CAMMINIMAP landed (CActParamData: 16 pads → IActParamEvent/CActParamAnim real slots; CfCamEvent_1 slot pads → `cf::CfCam`, now in `CfCamBase.hpp`; CMiniMap player/camera pads → real classes, offset_cast 17→1).
  Open: `cf::CfObject::CfObject_UnkVirtualFunc68(const ml::CVec3* = nullptr)` (slot 0x160) — retail callers
  (CMiniMap `MiniMapObj::v160`, CMenuSymbolMark) pass no r4; the default argument emits an extra `li r4,0`.
  Likely the real signature has no such parameter; needs a hub fix checked across all callers. `MiniMapObj`
  (v160/v228) stays until then. `CActParamData::mField24` should become `IActParamEvent*` (setters in
  CfObjectMove.cpp/CModelDispEquip.cpp). `fireOpenGate2/3` got a guessed `u16 index` 2nd param (retail truncates r5).
- 2026-12-12 FVT-VOICE landed: all macro-generated voice pads (CVTV_N/CVT_PAD*/CHAIN_VTV_N/BM_VTV_N…) → `cf::CActorParam`/`CObjectState`/`CfObjectModel` real slots; `CCharVoice::mOwner` is `cf::CfObjectModel*`.
  Open: `CVoiceOwnerIntf` (CCharVoice.hpp) has no callers left; only consumers are 4 members in `CUIErrMesWin.hpp`
  (3 are scaffolding for the unwritten 4-byte stub `ErrWin_PlayVoice_5254`). `CfObjectMove.hpp` can't be included
  from CCharVoice.cpp: `Scn_FindCamItem` C vs C++ linkage clash (CUIErrMesWin.hpp:206 vs CfObjectMove.hpp:126) and
  `extern "C" bool playGated(void* self)` (CfObjectMove.hpp:182) has the wrong arity (definition takes 4 args).
- 2026-12-12 FVT-ARTSSET landed: 11/12 CMenuArtsSet pads → nw4r::lyt::Layout/Pane/ArcResourceAccessor, cf::CActorParam, CSysWin, IDeviceFontInfo.
  Left: `SArtsPlayerRefresh` (+0x32C = `cf::CfObjectPc::CActorParam_UnkVirtualFunc166`, field = CfObjectModel::unk8C_3 at +0x3E9C):
  including `CfObjectPc.hpp` in code_80231950 hits MWCC 10197 — C-linkage `__ct__8009F8B8(u8*)` and
  `CtrlObjectParam_SyncParamFromActorEx(u8*, int)` signatures clash between headers; reconcile imports first.
- 2026-12-12 FVT-MONOLIB landed: LODMemMan fake `LODG3dMgrVt`/`LODMgrObj` → `nw4r::g3d::ScnGroup` (`getScnGroupChild` returns `ScnGroup*`);
  CMdlAnmUV fake model vtables → `CScnItemModelNw4r*` (`vfunc68` returns int per retail `cmpwi r3,1`).
  Parked: **CScnEnvLgtCtrl** real `IScnEnvCtl` base + 37 member virtuals (`.scratch/fvt_parked/monolib_CScnEnvLgtCtrl_parked.patch`,
  39 renames in `lgt_renames.txt`): functions 93/127 hold, but .data 0x288→0x280 (compiler base list 0xC; retail's first
  ptmf constant 8-aligned at 0xE0), .rodata 0x78→0x73 (RTTI names after the mode/mask tables; retail has them first),
  .sdata 2 diffs (gErrMesInitFlag order). Same RTTI-ordering family as CWorkControl. code_804BC9EC's `reslist<IScnEnvCtl*>`
  hand vtables depend on it. **CDeviceFileDvd** `CDeviceFileJobVtbl`: blocked on three different CFileHandle definitions
  (TU-local in CDeviceFileDvd.cpp and CDeviceFile.cpp vs incomplete `CFileHandle.hpp`, 52 includers) — unify CFileHandle first.
  Not attempted: CGXCache, CETrail, CScnFilterMan (hand RTTI/vtables; expect the same ordering losses).
- 2026-12-12 FVT-CHAINOBJ landed: fake `cf::CChainBattleObj` (≈370 virtual pads) and CChainSub4/Sub8/VoiceSub/GaugeAction/
  CChainGaugeSub removed; chain code uses `cf::CfObjectActor` through its real bases (13 renames). Gain: CChainActorPc::update ✓.
  Inline bodies needing the full CfObjectActor moved to `CChainActorInline.hpp` (a global include from chain headers broke ~17
  CBattleManager.hpp includers with 10197 conflicts). The pre-existing `u32 key`/`u32 param` → actor casts now go through one typed
  local each (scalar_this_cast ban). `CActorParam_getArtsSet` stays a header inline: retail's linked copy sits inside CtrlPc's .text
  (0x80098D88), i.e. an emitted weak inline; other TUs' weak copies are linked-view excluded. Remaining views:
  CChainField3F60, CChainArtsId, CChainVoiceRes, CChainBattleObjTail, Ene-side views; raw ±0x3E9C sites in CChain/CChainCombo/
  code_8028130C/CBattleManager.
- 2026-12-12 CWorkControl RTTI-ordering probe: real string literals instead of the hand `lbl_eu_80522688` pool DO put the RTTI name
  ahead of `@stringBase0` (retail order), but retail's pool also holds five orphan class-name strings (CWorkFlowTvMode,
  ShutdownAll, WiiMenu, WiiReset, WiiPowerOff) from dead-stripped callers whose names are unattested, and the pool offset
  shift costs setFlowSetup ✓ + extabindex. Stays parked (dead-strip policy: no unattested reconstruction).
- 2026-12-12 FVT-CTRLPLAYER landed: fake `CtrlPlayerObj` (≈368 pad virtuals, CtrlPlayerObj.hpp deleted) plus CtrlAct/CtrlRemote
  pad vtables (CtrlActVoiceHeightIntf, CtrlActVoiceOwnerIntf, CtrlActPlayerReal, CtrlActSrcReal, CtrlPlayerVf23C, …) → real
  cf::CfObjectActor / CfObjectMove / CObjectState / CfObjectImpl calls. Gain: CtrlPc weak getArtsSet ✓. CtrlAct aimNearestFoe
  (76.9→76.8%) and rotateActPose (80.8→79.9%) moved slightly (both ✗): the Move-base conversion on a cached actor pointer now
  takes a saved GPR. Left: PlayerTable/ArtsTable fn-pointer tables, CtrlSub3ED4Remote (CfObjectImplPc 0xF0/0xF4), data views,
  raw −0x3E9C rebases in CtrlAct updateActMain/aimNearestFoe/aimVoiceOwner.
- 2026-12-12 FVT-CTRLMOVE landed: novtable `CCtrlMoveBase/Npc/PC` + hand `setVtable` → real `cf::CtrlMoveBase/CtrlMoveNpc/CtrlMovePC/
  CtrlMoveEne` (names from retail RTTI strings and JP `__vt__` symbols; 26 renames incl. `lbl_eu_*` → `__vt__Q22cf1xCtrlMove*`).
  The one virtual is `initMove()` (slot 2, empty in the base, CtrlMoveEne's old CtrlMoveEne_InitBattleMove overrides it).
  Layout fact: MWCC puts the vptr where the first virtual is *declared*, so declaring `initMove` after the 0x48 bytes of data
  gives vptr +0x48 with no base class (the old `CCtrlMoveBaseFields` base emitted a bogus base RTTI entry). CtrlNpc now owns
  `CtrlMoveNpc mMove` at +0x30 (ctor init list) instead of an extern "C" mangled ctor call. Polymorphic ptmf form fixed
  beginNpcMove; tickNpcMove re-tuned (`(len - 0.2f) / 2.0f`, v2 declared first). Open: our PC/Npc `__vt__` are weak, retail global
  (bytes identical; linked-view keeps them); Npc column-name pool is a hand
  array placed after the compiler RTTI name (retail has the name first; literal order would put "model" before "questID").
- 2026-12-12 FVT-ENEAICALL landed: `cf::CtrlEneAiCall : CColiProc` (retail RTTI) with empty `Update()` override replaces the hand
  sinit (`__ct__9CColiProcFv` + vptr poke) and `emptyMoveBaseHookTail`; `sEneColiProbeBuffer` is now a real static instance
  (compiler `__sinit_\CtrlMoveBase_cpp`). MWCC emits vtables/RTTI in reverse class-declaration order, so CtrlEneAiCall is declared
  before CtrlMoveBase in CtrlMoveBase.hpp to get retail's CtrlMoveBase-first order. +40 .data, +24 .sdata.
- 2026-12-12 FVT-APANIMGAME landed: novtable `cf::CActParamAnimGame` + hand `*(void**)this = lbl_eu_80526458` → compiler vtable
  (`__vt__Q22cf17CActParamAnimGame`, 0xF4 as retail); the unmangled `__ct__8005A3FC` free function is the real overloaded ctor
  `CActParamAnimGame(CActParamAnimGameLink*)` (retail extab has the base-dtor cleanup action a real ctor emits), built in
  CfObjectMove_ensureAnimTargets by `new (CfRes_getHeapHandle())` (MWCC's placement null-guard is retail's `if (obj)`).
  +1 ✓, +264 .data. Open: `CActParamAnimGameLink` is a view of cf::CfObjectMove (+0x64/+0x60C/+0x6BE) — type the ctor
  parameter and field4E8/field4F4 as CfObjectMove* when the header include order allows.
- FVT-SELECTOR (2026-12-12): CfObjectSelectorObj pad-virtual views (SelPos/SelFacing/SelMgr/SelSub4/SelAux/SelOwnerView) replaced by real calls: the owner fields (+0xC17C, inner +0x3064) are `cf::CfObjectActor*`, inner +0x3054 is `cf::CfObjectMove*` (the retail `if (h) h += 0x3E9C` is the derived-to-base conversion). Slots: CfObject_getPosVector, CfObject_getMoveHeadAngle (actor 0x5B4), mSubObj38->toggleObjectMask8/clearObjectMask8/hasAnyFlags, CObjectState::getStateData, CfObject_getCurrentTarget. Issue/Reissue/UpdateFilter share an inline `CfSelectorUnit::setRequest(src, opt1, opt2, seed)`; UpdateFilter = setRequestParams + the request sequence (C180 before C178). Remaining hand vptrs here: lbl_eu_8052BDD8 (CfSelectorUnit) and lbl_eu_8052585C (reslist base), shared with CfObjectEnumList/CTaskGame.
- FVT-CFRESIMPL (2026-12-12, helper patch): CfResObjImpl/CfResTboxImpl/CfResPcImpl parent views (CfResObjParent, CfResObjModel98Data, CfResPcParent/PlayerBase/ResObj, TboxFwd38View) -> real `cf::CfObjectMove*` / `CfObject::mSubObj38` (CfObjectImpl, slot 0xB0 = pushEventId); Pc `-0x3E9C` arithmetic -> static_cast<CfObjectActor*>. Still open: hand vtables lbl_eu_80530F44/80535204/80532774 (vptr +0x10 behind a prefix) + hand RTTI lbl_eu_806623D8 need a real `cf::CfResImpl` base across Obj/Tbox/Pc/Reload together; the CfObjectMove `CfResObj_*` default bodies (+ unwritten unk48/4C/3C/5C) are weak inline virtuals of that base. lbl_eu_80535204 lies past the Tbox split end (split question).
- CfGimmickObject (parked 2026-12-12): should become `class CfGimmickObject : public CfGimmick` (retail vtable lbl_eu_80534F70 = {dtor, CfGimmick::releaseEffect, Update=GimObjDriveStepMachine 0x801F77BC, B=GimObjSetBusyBit, C=GimObjClearStepBits, D=GimObjFinishStep, UpdateColliderMatrix=GimObjRebuildColliders}; the vf_801F5xxx names are JP addresses, EU = JP+0x1CBC; JP has __vt__Q22cf15CfGimmickObject). Blocker: base `CfGimmick::field_78` is typed CfGameManager* but holds a createBattleActor object (compared with CfObjectEff* in releaseEffect, +0xB0 = CfObjectModel::mSubObjB0, released via the fake member CfGameManager::clearPlayerEffect). Resolve that real type first (it touches every CfGimmick sibling), then fold the replicated 0x04..0x84 fields into the base.
- FVT-CTITLE (2026-12-12): CTitle/CTitleMenu/CTitleLogo hand vptr stores + extern state tables -> real ctors (CTitle mem-initializer list in declaration order), `CTitle::~CTitle() {}` with inline-empty ~CTitleLogo/~CTitleMenu and IWORK_EVENT_INLINE_DTOR (retail dtor destroys only mCur/mMemRegion), 18 state handlers memberized and the three PMF tables defined as `sStateFuncs` static members ahead of the vtables. 65/65 kept; +392 .data.

### FVT-TAGPROC (2026-12-12, landed)
- CTagProcessor/CTagProcessorSE: hand C-ABI ctors (`__ct__CTagProcessor`, `__ct__CTagProcessorSE`) with explicit
  `lbl_eu_8052DA38/DA08` vptr stores -> real `CTagProcessor()` / `CTagProcessorSE()` ctors; vtables renamed to
  `__vt__13CTagProcessor` / `__vt__15CTagProcessorSE` / `__vt__17CTagProcessorBase` (JP already had these names).
- Free `TagProcDispatchProcess` / `TagProcDispatchCalcRect` / `TagProcPreprocessMessage` (the three shared vtable
  slots) -> `CTagProcessorBase::Process` / `CalcRect` / `Proc(const void*, u32, f32, f32)` overrides.
  `Proc` is a placeholder name (retail name unknown; JP symbols are hand labels too).
- Classes moved to lean `kyoshin/CTagProcessorBase.hpp` so callers can construct them without the tag-writer
  internals; all 15 callers now use `new (CLibLayout::getAllocHandle()) CTagProcessor()` (retail shows the
  standard cmpwi/beq/bl ctor/stw r3 new-expression everywhere). Removed caller-local views CTalkWinTagProc,
  CSimpleTagProc and code_80135FDC's duplicate CTagProcessorBase (+0x814 fields are `field_814` TagParam).
- Still fake: many caller field types (AnimTransform*/u32/WideTagProcessor*) holding the tag processor.

### FVT-PARTSMAN (2026-12-12, landed with data allowance)
- The unnamed 0xB27C party-change manager (game manager +0xCA0) is now a real class `cf::CPartsChangeMan`
  (placeholder name; retail symbols were `__ct__80193270` / `__dt__80193538`) with a real
  `reslist<cf::CfPartyInfo*> mPartyList` at +0xA808. The hand `lbl_eu_80532ACC/AE4` vptr stores and hand
  `__dt__reslist_cf_CfPartyInfo` / `__dt___reslist_base_cf_CfPartyInfo` are now compiler template instances
  (all 4 functions ✓; the manager dtor matches only with destroyList's body spelled out at member level).
- code_800B06A4 uses `new (CfRes_getAllocHandle()) cf::CPartsChangeMan` / `delete`.
- Residual: CPartsChange .data (-184) / .rodata (-296) identical bytes. The unit's data is still hand tail
  blobs; retail emits the template vtables/RTTI strings *before* the bdat column-name literals
  (`sPartsChangeColumnNames`, really pooled string literals) and the PTMF pose table `lbl_eu_80532AF0`
  (function-level data). Regain = turn those into real literals/local statics so they are emitted after the ctor.

### FVT-IRESINFO (2026-12-12, landed; helper patch)
- Real `cf::IResInfo` base + 12 subclasses (Map, PreloadMap, ID, LOD, Effect, Se, TBox, Obj, MapBdat, Pc,
  EneNpc, EneNpcEvent) replace the hand vtables/RTTI in CfRes/CfScript and the `CResLookup` views; 81 renames,
  IResInfo .data/.rodata/.sdata identical (+616 .data), split moved 23 fns CfRes -> IResInfo.
- Base-list objects are named by compiler sequence numbers (`@17378`..`@17400`, us/eu, scope:local); they
  shift whenever IResInfo.cpp's includes change -- re-derive from `nm` if IResInfo .data drops.
- Open: `__ct__Q22cf5CfResFv` (✗, 84.8% -> 3.0%: placement `new (&base54[1]) ResInfoTable` adds a null check;
  fix = real CfRes class with ResInfoTable member and the +0x54 storage subobject, vtable lbl_eu_80526830);
  `ResInfoEntryTable` is an invented base for ctor store order; hand reslist<unsigned short> tables
  lbl_eu_80526920/2C/38 remain.

## FVT-MDEQUIP (2026-12-12) — CModelDispEquip real MI class
- `class CModelDispEquip : public IWorkEvent, IActParamEvent, CScheduleChild` (retail base list names only
  IWorkEvent, so the other two are private). Six overrides memberized in vtable-append order; MWCC emits the
  vtable (`__vt__15CModelDispEquip`, was lbl_eu_805354C8) and the @4@/@8@ thunks in retail order.
- `CActParamHolder` is real: typed `cf::CActParamAnimGame` members, out-of-line `~CActParamHolder() {}`
  (retail `__dt__801FF6F0`, global, extab destroys the members). `IWORK_EVENT_INLINE_DTOR` in the unit.
- `IActParamEvent::dispatchRequest` now takes `const CfMoveReqParam*` (hierarchy-wide; the const restores the
  retail hoisted lbz in CModelDispEquip). CfMoveReqParam moved into IActParamEvent.hpp.
- LOST (allowed) `__ct__15CModelDispEquipFUll`: with the unit's `-ipa off -O4,s`, MWCC will not inline the
  implicit CActParamHolder ctor (warning 10342); retail inlines it. Without `-ipa off`, the ctor is one r29/r30 swap away,
  but SetActParamParent gets inlined into BuildPartyModel (retail calls it). Regain: find the flag/pragma combo
  that does both (oracle inline.window), or retail-shape SetActParamParent as a CActParamAnim member.
- Hard allowance in CPartyStateWin (+1 premangled_c_decl etc.): the ctor decl now carries the real mangled
  name. Remove by converting CPartyStateWin to a real class with real sub-object members (next unit).
- IResInfo base lists shifted @17378.. -> @17404.. (header-driven @N renumbering).

## FVT-CFCHAIN (2026-12-12) — CfObject / CfObjectModel real vtables (helper patch)
- CfObject/CObjectParam/CObjectState real inline ctors; CfObject 0x70-0x8F real fields; CfObjectModel real
  ctor/dtor, compiler `__vt__Q22cf13CfObjectModel` (was lbl_eu_80529318); setRotVec typed `const ml::CVec3*`.
- CfObjectMap hand table moved into Map's own retail .data split (split allowance Model->Map).
- Open: CfObjectMove (~70 overrides, still novtable + lbl_eu_80529690); CfObjectEff
  (`: CfObject, CScheduleChild` at 0x90 verified; attempt saved in helper scratch Eff_MI_attempt.*);
  CfObject vtable now emitted strong in CfObjectColl.o (retail: Model .data) — needs Coll's earlier
  out-of-line virtuals made inline; 0x48-0x50 likely a real ml::CVec3 member (removes 3 reinterpret_casts).

## FVT-PSWIN (2026-12-12) — CPartyStateWin real class
- `class CPartyStateWin : public IWorkEvent, public IScnRender` (retail base list {IScnRender@4, IWorkEvent@0});
  compiler `__vt__14CPartyStateWin` + `@4@__dt__`/`@4@cbRenderBefore` thunks (were lbl_eu_805352DC and the
  PartyStateWin_Thunk* hand thunks). Six real members (CTitleAHelp, CModelDisp, CPartyState, CModelDispEquip,
  CEquipChange, CSysWin) with init-list ctor and empty dtor; ctor/dtor stay ✓.
- `__ct__CModelDisp` -> `__ct__10CModelDispFPUc` (the real ctor was already written; now pairs, +1 ✓).
- New lean `kyoshin/menu/parts/CModelDispEquip.hpp` (class + CActParamHolder + FileSlot, no imports);
  CModelDispEquip.hpp includes it and keeps the import tail. Embedders include only the lean header —
  the import tail's view-typed decls clash with the canonical ones in CfObjectMove.hpp etc.
- Decl canonicalisation needed by the wider include graph (all to the definition's signature):
  `startEnumObjects(void*,u32,u32)`, `CItem_slotCnt` s32(u32) in CItemBoxGrid.hpp (drops the #define shield
  in CItemBoxGrid.cpp), `void* CItemBlock_getPtr20E8()` in CPartyState.hpp/CQuestWindow.hpp,
  `CItemBlock_setFlag120EC(u8,u32)` in CEquipItemBox.hpp, `CopyTabSlotVec(VEC3*, const u16*, u32)` in
  CMCGetItemBox (callers use a real VEC3 temp).
- Open (next step): OpenWindow still builds its temporaries through the premangled extern "C" ctor/dtor
  decls. Retail shape is `mX = CX(...)`: PartyStateWin_CopyWinBlob / CopyBlockFF0 / CopyStateBlob58 /
  CopyBlob10C0 / CopyEquipChange are the compiler-generated `operator=` bodies (emitted at first use right
  after OpenWindow; weak `__as__7CEIBCur` follows CopyEquipChange). Needs CModelDispSub's real member
  layout (0xFC8 pair + 4 word pairs, CActParamAnimGame members assigned via the weak __as__) and the
  CModelDisp `_pad2FD9` removed, then rename the Copy* symbols to their `__as__` names.
- CModelDispEquip ctor regain, flag matrix (2026-12-12; holder ctor inlined? / SetActParamParent bl count, retail = yes / 2):
  `-ipa off -O4,s` no/1; `-ipa file -O4,s` (any -inline mode, incl. noauto) yes/0 (ctor 94.7%, BuildPartyModel 98.6%);
  `-O4,p` variants break 18 functions. Retail SetActParamParent is also called from CModelDispMakeCrystal (+8 sub
  object), so it is a cross-TU global; no flag combo gives both. Next idea: a source-side reason it is not
  inlinable under -ipa file (e.g. a member/virtual of the act-param class, or larger retail body).
- CPartyStateWin OpenWindow as `self->mX = CX(...)` (tried 2026-12-12, reverted): compiles; with the unit's
  `-ipa file -O4,s` MWCC inlines every top-level implicit operator= into OpenWindow (0xA54 vs retail 0x268);
  with `-ipa off` OpenWindow is 0x25C and all __as__ stay out of line (CModelDisp 0x94 vs retail 0x84,
  CPartyState 0xE8 vs 0xD0, CModelDispEquip 0x128 vs 0x190, CEquipChange 0x10C vs 0x464 — retail inlines the
  nested CEquipItemBox/CItemBoxPage ops but not __as__7CEIBCur). So retail's inliner budget keeps the top-level
  ops out of line while inlining nested ones; needs oracle work (inline.window) + exact member layouts.

## FVT-MINE (2026-12-12)
- CfMapMineManager -> real `cf::CfMapMineManager` (RTTI evidence: `reslist<Q32cf16CfMapMineManager9MinePoint>`) with nested `MinePoint` (default ctor = node-array element ctor), member `reslist<MinePoint>`, `MineMsgRing` (ctor/dtor), `MineMsg` (default ctor + strlen/strcpy copy ctor, proven by mineUpdateMsgRing), `MineSoundTimer` ctor. Hand reslist vtables/dtors replaced by template instantiations (all ✓); code_800B06A4 uses new/delete.
- Remaining: ctor 7.5% (array-ctor loop shape/order vs retail), ScanPoints inlines mineReleasePoints with a non-unrolled timer copy loop while out-of-line mineReleasePoints is unrolled (likely a member inline `releasePoints()`); mineLoadFromSave/mineResetAll reset() shape.

## FVT-EFF (2026-12-12)
- cf::CfObjectEff real class (CfObject + CScheduleChild), compiler vtable + @144@ thunks, ptmf sUpdateFuncs in source; CfObject slots 0x58/0x70 take CfObjectImpl* (CfObject_initialize / CfObject_setImpl) across all overriders; CfObject 0x48 = ml::CVec3 mRot.
- Deferred: CfObject vtable placement into CfObjectModel needs every CfObject virtual except setPosXZ/snapMoveTarget/readKindFlagWord made header-inline (weak copies in ~6 units: Coll tail 0x800ACD7C-0x800ACEF8, ocUnit, CfCam, pluginCfs, CfGameManager). CfObjectMove real class (~70 overrides) not started.

## FVT-CLOAD (2026-12-12) — CLoad real ctor, CMakeCrystalWin real class

- `CLoad::CLoad(u8)` init-list ctor replaces the hand `__ct__CLoad` + `CLoadFull` view; CTaskGame and
  CMenuKizunagram now construct `CLoad`/`CFade` as real members/`new` (CLoad 15/15, extab MATCH).
- `CModelDispMakeCrystal` gets its real third base `CScheduleChild` (private, with IActParamEvent);
  `MakeCrystal_ClearAnimSlot`/`releaseCrystalDispThunk` are the real `OnScheduleDelete` + its `@8@` thunk.
- `CMakeCrystalWin` is a real `IWorkEvent + IScnRender` class in the lean header
  `makecrystal/CMakeCrystalWin.hpp` (compiler vtable, `@4@` thunks, init-list ctor, empty dtor);
  `CMenuMakeCrystal` embeds it by value and builds the temp in Init as a real scoped local.
- Retail-faithful choice: TU-local import decls that leaked through headers (`CItem_kindPtr` in
  CMCCrystalBox.hpp, `CopyTabSlotVec` in CMCGetItemBox.hpp, `CItem_copyRecMasked` in
  CModelDispMakeCrystal.hpp) moved into the one .cpp that uses them, rather than unifying signatures
  across TUs whose call shapes (e.g. CMenuArtsSet's one-arg `CItem_kindPtr(8)`) are load-bearing.
- JP keeps its `CMakeCrystalWin_hierarchy` base-list name (same precedent as CPartyStateWin).
- Still open: `mkCrystalBuildWin` (stub, pre-existing ✗); extab size 0x15C vs 0x184 (BuildWin record).

## FVT-MOVE (2026-12-12) — cf::CfObjectMove real class

- Hand 138-entry vtable + ~120 premangled decls + both hand vptr stores removed; all 55 overrides and
  the 0x1C8–0x220 new virtuals are real `virtual` members in retail slot order; MWCC now emits
  `__vt__Q22cf12CfObjectMove` byte-identical (.data +552). premangled 275→4, mangled_c 139→5.
- Slot 0x1E8 `CfObject_queryNpcAdvance` is a `const` member (retail scheduling only matches const).
- Open: real members at +0xD0 (CActParamAnimGame) and +0x60C (unnamed coli node shared with
  CfGimmickLock) — retail extab has member-destroy actions there; needs +0xC4 split out of
  `mTarget[3]` (213 uses). `CfObject_isMoveActiveNow` (0x74) stays premangled until CfResObjImpl
  slot 0x14 (returns int) is a real class.

## FVT-SCNITEMPOOL (2026-12-12) — parked: implicit base ctors out-of-line in `-inline noauto` TUs
- Real class `CScnItemPool : IWorkEvent, CDeviceVICb` (virtual ~, `viAfterDrawDone` = retail
  cleanupACPool, members `reslist<CScnItem*> mList0C..mListAC`) reproduces the dtor 100% and the
  compiler vtable/thunks; retail extab confirms real `reslist<CScnItem*>` members
  (`__dt__19reslist<P8CScnItem>Fv` destroy actions). Attempt saved at scratchpad sip/attempt_realclass.cpp.
- Blocker: retail ctor does `bl __ct__IWorkEvent` (weak 0x10 copy; only CMenuUpdate.o and
  CScnItemPool.o reference it — CMenuUpdate also has unwritten out-of-line `__ct__IScnRender`,
  `__ct__IUIWindow`, `__ct__CTTask_IUIWindow`). MWCC inlines the implicit IWorkEvent ctor under
  `-inline noauto` (also with an explicit `IWorkEvent() {}`, and with -ipa off/function).
  `-inline off` or `#pragma dont_inline on` gets the call, but under `-ipa file` the pragma
  applies TU-wide (reslist dtor 0xB8 → 0x58); with `-ipa function` + pragma after the reslist block
  the sizes all hold but `__dt__19reslist<P8CScnItem>Fv` gains a 7-reg swap in the inlined
  clearList loop and extab grows (0x1E0 → 0x318). Shared blocker with CMenuUpdate and
  CScnEnvLgtCtrl (`__ct__reslist_IScnEnvCtl`): find the retail inline mode of the monolib
  "noauto" TUs (oracle: wii_detour capture on this ctor) before converting any of them.

## FVT-TEXWORK (2026-12-12) — parked: retail base list is 0x10, the compiler emits 0xC
- `CScnTexWorkMan : CDeviceVICb` as a real class (compiler vtable, `viAfterDrawDone` override, ctor
  renamed `__ct__14CScnTexWorkManFUlUlUl`) gains the ctor ✓ (attempt: scratchpad twm/attempt.cpp).
  But three nw4r assert-string users (ClampBoxes, NodeFromNode, NodeFromMdl) go ✓→◇, so the gate rejects it.
- Cause: retail `@6790` (the base list `{__RTTI__11CDeviceVICb, 0, 0, 0}`, JP `CScnTexWorkMan_hierarchy`,
  align 8) is 0x10 bytes. MWCC emits a single-base list as 0xC (`{rtti, 0, 0}`; CMakeCrystalWin's
  two-base list is 0x14 and matched). That pulls the following weak `@STRING@` objects in .data 4 bytes
  earlier than retail.
- Not a measurement gap: weak_dedup already drops the orphan base-RTTI name string (`@6791`) from the
  linked view, the same way mwld deadstrips it.
- To find out: what the extra retail word is. Either a second 0 terminator from a different base
  declaration, or alignment from a 4-byte object that preceded the strings in the original TU.
  Compare other single-base hierarchies of 0x10 against 0xC in JP (150 vs 111).

## FVT-TIMELIGHT / noauto out-of-line template ctors (2026-12-12) — parked, findings
- CTimeLightGrp can be a real class: `CTimeLightGrp : CTimeLightObj` with a virtual dtor, `void* mParent`,
  a `reslist<CVirtualLightObj*>` member (JP typestrs `reslist<CVirtualLightObj*>` /
  `_reslist_base<CVirtualLightObj*>`; the header's `<Ul>` typedef is a workaround) and five f32s. Retail
  keeps that instantiation's vtables and dtors in this TU (lbl_eu_80526430/48, `__dt__reslist_CVirtualLightObj`).
- Blocker: CScnVirtualLight (`-inline noauto`) has hand ctors `__ct__80492074`/`__ct__804920B0` that store those vtables
  by their `lbl_` names. Once CTimeLightGrp emits `__vt__26reslist<P16CVirtualLightObj>`, CScnVirtualLight must
  build real reslists too, and retail calls those ctors out of line (R ctor → bl B ctor).
- Compiler experiments (scratchpad tlg/v*.cpp, Wii 1.1):
  - In-class ctors: noauto and auto both inline them; there is no out-of-line copy.
  - `-inline off`: R ctor and B ctor out of line, in R then B order, and dtors B then R. This is exactly the retail
    shape, but `-inline off` kills the other inlines in those TUs (cf. the CScnItemPool note).
  - Out-of-class, non-`inline` template ctor definitions: noauto emits them out of line. But in auto TUs the
    weak-dtor emission order flips (R dtor before B), so a global reslist.hpp change regressed
    CDeviceClock/CDeviceFile/CProc/CWorkSystemCache data and extab, plus 2 ctors in CBattleManager/CPartsChange.
    Rejected.
  - B ctor out of class only: B goes out of line but R still inlines. Explicit instantiation emits a strong copy
    and leaves call sites inlined.
- Open question: the per-TU mechanism retail used (a per-function `#pragma inline off` region? a different
  header for scn?). Same family as CScnItemPool's `__ct__IWorkEvent` and CScnFilterMan's flattened ctors.
- 2026-12-15 retry (reverted): with the real class, `CCol4 mColor`, `f32 mScale` and `CVirtualLightObj`+0x1C as
  `ml::CCol4 mScale`, the ctor and `~reslist` reach ✓. But pushBack sits at 69.7% (pure regalloc: the startNode vreg
  is numbered after the loop temps because of the inline nesting depth; `push_back(const&)`, an own scan loop and
  `insert(end())` don't help), applyScaledColor at 35.3% and ~CTimeLightGrp at 89.4%. CScnVirtualLight's
  `__ct__80492074`/`__ct__804920B0`/`__dt__16CScnVirtualLightFv` go ✗ because they store `lbl_eu_80526430/48` by
  name. Retail RTTI strings are `reslist<CVirtualLightObj *>` / `_reslist_base<CVirtualLightObj *>`. Retail .data
  order: CTimeLightGrp vt, base list, reslist vt, base list, _reslist_base vt. CScnFilterMan (noauto, flattened
  reslist ctors) is in the same blocked family. All three stay parked until the noauto out-of-line ctor mechanism
  is found.

## FVT-MCA (2026-12-12) — parked: caller construction shape
- CMcaFile as a real class (`CMcaFile(void*)` ctor → `__ct__8CMcaFileFPv`, virtual dtor, compiler
  `__vt__8CMcaFile`/RTTI/typestr) matches in its own TU when the dtor is out of line there.
- Retail callers (CModelDisp `ModelDispUpdateSlots`, CModelDispEquip Build{Party,Equip}Model, CfResPcImpl_open)
  call the ctor on a stack buffer, with no dtor call and no EH action, and their extab matches the current
  plain-call shape exactly.
  - Placement new from MSL `<new>` adds placement-delete cleanups: extab grows and frames grow (frame
    pointer in BuildPartyModel).
  - A stack `CMcaFile mca(x)` with an inline empty virtual dtor drops the dtor call, but extab still differs
    (CModelDispEquip +0x1C, CfResPcImpl −0x2C) and adds reg swaps. It also moves the weak dtor to the TU tail,
    while retail order is ctor, dtor, initMcaFile.
  - Test (scratchpad mca/p1.cpp): placement new whose `operator new(size_t, void*)` has no matching placement
    delete gives no cleanup action. That is the likely retail shape, but this tree's `<new>` declares the deletes.
- Revisit if a Monolith-side placement operator (no delete) turns up, or if `initMcaFile` turns out to be a
  separate TU.

## FVT-CFOBJVT (cp122) — cf::CfObject vtable emitted in CfObjectModel

- `__vt__Q22cf8CfObject` is now compiler-emitted (key function after slot 0xA0) in CfObjectModel.o only; base stubs moved in-class in CfObject.hpp.
- Seven virtuals stay out of line because retail calls them with direct `bl` or emits them after an undecompiled caller: readKindFlagWord, snapMoveTarget, setPosXZ, getMoveHeadAngle, syncMoveHead, applyMoveYaw, createMoveTarget. createMoveTarget placement (after loadBdatTableCache) still unexplained.
- Text-order drift not seen by the gate (units incomplete): CfCam small `cfCam_*` helpers (setClear1D4/getSubPosWord/loadUnkC4, getBit19_0C/getE24Bit6/getCurrentTarget, getPosSample/extractTrans/findNodeMatrix) — retail order = first-use order, so these were likely inline functions emitted out of line; plain `inline` gets them inlined, so the declaration shape is still open. CfObjectColl weak block lands after isCollEnabled/CollObjHasFlag64Bit5, and the armAnimSlot0/1 groups come out reversed (probably overload sets; real signatures unknown).
- CfObjectPoint's local stand-in CfObject still types mSubObj38 as CfObjectPoint*; the slot-0xA4 call uses reinterpret_cast<CfObjectImpl*> until that stand-in is replaced by the real header.
- CtrlNpc extab 96.12 → 94.49 (nine base-inline weak copies; link unaffected).

## Fake-vtable census after cp122 (2026-12-12) — remaining items are structural

- **CfRes family (CfResObjImpl/Tbox/Pc/Reload):** CfResObjImpl's hand vtable at 0x80530F44 points 13 slots at
  `CfResObj_*` stubs (noop10, false38, unk3C/48/4C, noop40, relaySubB0Slot14, ...). Those stubs sit in the middle of
  CfObjectMove's retail .text, between CfObjectMove functions (e.g. refreshSubB0 → noop10, false38 →
  releaseSlotById). CfResTboxImpl's vtable also references them. They are not CfResObjImpl's own
  in-TU code. So the real shape depends on which class owns them and where retail defined them
  (inline virtuals emitted out of line after a first use? members defined in CfObjectMove.cpp?).
  This is the same open question as the CfCam helper-order item. Do not convert until that is settled.
  CfResImpl is a non-polymorphic data base (no base vptr store in the ctor); the retail base list is 0x10
  (0xC + end-of-section pad).
- **CLight / reslist<IScnEnvCtl*> (code_804BC9EC .data 0x8056F950..0x8056F988):** these are the CLight vtable (pure slot 3)
  and the reslist/_reslist_base<IScnEnvCtl*> vtables and base list. CLight's RTTI is defined in code_804BD8E8, its
  ctor in CLight.cpp, its weak dtor in CScnVirtualLight, and the reslist dtors in CScnEnvLgtCtrl. monolibdata2
  is one blob with no per-unit .data splits, so ownership is by source definition. Converting needs the
  split question answered first: which retail TU emits these. CLight's `mFlags@0` is really the vptr.
- **ICamControl Remote/Gc/Classic + code_8027513C:** the three vtables (Classic, Gc, Remote in reverse
  order) and camControlTable share one .data run, and initCamControlInstances' guard+cell pairs are function-local
  `static ICamControlX s;` objects (ctor inlined to a vptr store). That makes these four units most likely a single
  retail TU. Converting means merging them (split change); not done.
- Legit `novtable` (retail has no vtable): CTagProcessor ITagCode, IActParamEvent, CPcEffectBank/IPcEffect,
  IObjectInfo, IScheduleContainer.

### MWCC weak-inline placement rule (verified 2026-12-12, Wii/1.1 -O4,p -ipa file -inline auto)

An in-class (inline) **virtual** function referenced by a call in a TU that does *not* emit the
class's vtable is emitted as a weak copy **right after the first function that calls it**. This holds
for a virtual call through a pointer (`res->noop10()` → `bctrl`), for a direct call on a member
object (`m.noopA()`) and for a qualified call (`r->R::noop()`). None of these are inlined. A call on
a known global object (`gR.noopC()`) is inlined. Inline virtuals reachable only through a vtable
emitted in the TU go to the TU tail, in reverse declaration order. Scratch tests:
scratchpad/inl/t1-t3.cpp.

Consequence: retail "first-use order" stubs (the CfRes `CfResObj_*` slots inside CfObjectMove, the CfCam
`cfCam_*` helpers, CfObjectColl's weak block) are inline virtuals of the callee's class, reached by
virtual calls. They are not hand-placed free functions.

## FVT-GXCACHE (cp123)

- CGXCache, IStateCache (pure `execGXCmd(u32, void*)`) and CMsgParam<32> are real classes. CStateCacheMsg
  `{CMsgParam<32> mMsg; IStateCache* mOwner;}` is an inferred name for the +4 member. MWCC now emits the vtables,
  RTTI and base list. `#pragma explicit_zero_data` wraps three retail zero words that stay in .sdata (allowed ban:pragma +2).
- US split fix: DeviceSystem1/2 strings and the .sdata name/handle tail move to CDevice (JP already had this).
  EU splits were not touched.
- Still extern "C": `__ct__80449534` (rect), `__ct__80449548` (Mtx44) and `clearStackTmp`. The real
  ml::CRect16/CMat44 ctors inline, so retail must have had out-of-line definitions (check the
  inline-virtual/first-use rule and `noauto`).
- **Gate cache gap:** cp122's CfObject.hpp change renumbered IResInfo's `@N` labels and broke its .data
  dead-strip (-1288), but `land check` used a cached data measurement and passed. It surfaced only when the
  splits.txt change invalidated every data cache. Fixed here by renaming @17389..@17415 to the next +10
  numbers. The data cache key should include headers (or the .o hash).

## FVT-ICAM (cp124) — ICamControl unit merge (user-approved 2026-12-12)

- One retail TU: `kyoshin/cf/ICamControl.cpp` = base + Remote/Gc/Classic leaves + `initCamControlInstances`
  dispatcher (function-local `static` Remote/Classic/Gc objects + `sTable[4]`) + camPad* forwarders.
  Evidence: .data order dispatch table → Classic/Gc/Remote vtables (reverse decl order) with base lists;
  .sbss guard+object pairs are `@GUARD@`/`@LOCAL@` statics; CfObjectImplTbox's `sStateFuncs` (user data)
  follows the vtables, so Tbox is a separate TU (`kyoshin/cfsys/CfObjectImplTbox.cpp`, ex code_8027513C).
  ICamControlGc derives from ICamControlRemote (retail base list names both). 33/33 ✓, extab MATCH.
- Dispatcher compares the pad type signed (retail `cmpwi`) while CPadManager's `updateMotor` switch is
  unsigned (`cmplwi`) and CfPadTask needs `u32 mPadType`: kept the field `u32` and read it into an
  `int padType` local in the dispatcher (a `PadType` field cost CPadManager::update and CfPadTask::update).
- Gate: `land/compare.py` now accepts a full split of a deleted SRC unit (all `split:` DSTs present → SRC's
  functions checked across their union); test `test_full_split_of_deleted_src`.
- JP `@120xx` names in FVT-ICAM were copied from the US object (same source, no region ifdefs in the TU);
  JP is not built here, so they are unverified until a JP build exists.

## FVT-CLIGHT (cp125) — CLight real polymorphic class; US .data/.sdata re-split by evidence

- `CLight` has one virtual, the empty dtor (retail `__dt__6CLightFv` has no vptr store, matching an
  inline `virtual ~CLight(){}`); the vtable is 0xC + TU-end pad (the 4th word is padding, not a pure
  slot: CLight is built by value in arrays, so it cannot be abstract). No key function, so CLight.cpp
  (the ctor) emits `__vt__6CLight`/`__RTTI__6CLight`/the type name; the hand vptr store is gone.
- US splits now follow jp (which already had them): code_804BF59C owns the falloff curve
  (.data 0x8056F940), CLight owns .data 0x8056F950 (vtable), .sdata 0x80663AE0 (RTTI) and .sdata2 up to
  0x8066AFD0 (type name, was the auto gap unit), CScnEnvLgtCtrl's .data starts at 0x8056F960.
- reslist<IScnEnvCtl*>/_reslist_base<IScnEnvCtl*> vtables+base list belong to CScnEnvLgtCtrl (its
  .rodata has all four type names, its .sdata the RTTI). They stay hand tables, moved into
  CScnEnvLgtCtrl.cpp. Open: MWCC probes (scratchpad/clt) put every vtable before weak `@STRING@`
  inline-function strings within one TU, but retail has reslist vts → assert strings → CScnEnvLgtCtrl vt.
  Settle that order (template instantiation point vs class declaration, -inline noauto) together with the
  40-slot CScnEnvLgtCtrl vtable conversion. CScnVirtualLight still has its own stub CLight (strong
  out-of-line dtor; retail's copy is weak there).

## FVT-CFRES (cp126) — CfResImpl/CfResObjImpl/CfResTboxImpl real classes

- New `cf::CfResImpl` (src/kyoshin/cf/CfResImpl.hpp): data first, vptr at +0x10, 25 virtual slots with
  in-class default stubs. The retail `CfResObj_*` stubs inside CfObjectMove's .text are its inline virtuals,
  emitted weak after the first caller (MWCC weak-inline placement rule). CfResObjImpl/CfResTboxImpl derive
  from it; compiler vtables/RTTI replace the hand data (.data +792, .sdata +8); CfObjectMove +4 ✓.
- Three helpers retail dead-stripped were rebuilt from placement evidence (relay 0x38 after refreshSubB0,
  0x3C after clearAnimEntry, 0x5C after 0x58), so the weak false38/unk3C/unk5C land where retail has them.
- Open: **CfResPcImpl** is still a hand vtable, repointed at the real mangled virtual names (allowed
  counter rise: hand_vtable +2, premangled +8, premangled_c_decl +4, mangled_c +4). A real conversion
  can't reproduce the retail .data order (PTMF table, then base lists/vtables, then area table: MWCC always
  puts user data first; probes in the helper's exp/e10-e13), so it needs a `data:` reorder allowance plus
  ~21 slot renames to the base virtual names.
- Open: Tbox's `cf::CfResTboxImpl` RTTI name string (0x12) sits at retail 0x80507C60 inside the
  CPartyStateWin .rodata split (with CfGimmickObject's RTTI). Those split boundaries look wrong.
- Override names lost their Tbox-specific names: ResTbox_GetFixedSize256 → ResObj_DefaultParam_C880,
  ResTbox_NegInUseState → ResObj_PollActive_C950, ResTbox_CacheNullPtmfOnce → ResObj_DispatchState_CCE0.

## FVT-LGTCTRL — CScnEnvLgtCtrl real 40-slot polymorphic class + reslist<IScnEnvCtl*> + retail 3-TU split

- Converted `IScnEnvCtl` (abstract interface, inline `virtual ~IScnEnvCtl() {}` + 37 pure virtuals) and
  `CScnEnvLgtCtrl : public IScnEnvCtl` (real ctor `CScnEnvLgtCtrl(const u32*, void*)`, key fn `~CScnEnvLgtCtrl()`,
  all 37 virtual overrides). Hand 40-slot vtable (`lbl_eu_8056F9B8`), base list (`lbl_eu_8056FA58` → `@14407`),
  hand RTTI (`lbl_sd_08`/`lbl_sd_10`), hand `IScnEnvCtl` dtor (`__dt__804C1054`), and `CScnEnvLgtCtrlVt` removed.
- Embedded real `reslist<IScnEnvCtl*>` in `CScnEnvLgtCtrlResList` (`CScnEnvLgtCtrlResList.hpp`), with real
  ctor/dtor (`CScn::Term` now calls `delete mLgtCtrl`). Hand `reslist`/`_reslist_base` vtables, base list, RTTI,
  type strings, and dtors removed.
- Settled the `FVT-CLIGHT` `.data` ordering puzzle: retail `CScnEnvLgtCtrl.cpp` is actually three TUs with
  clean boundaries across `.text`, `.data`, `.rodata`, `.sdata`, `.sdata2`, `.bss`, `.ctors`:
  1. `monolib/src/scn/CScnEnvLgtCtrlResList.cpp` (`0x804C4D40..0x804C6AFC`): `reslist<IScnEnvCtl*>` vtables/RTTI/strings,
     `SetNearFar` weak `@STRING@` assert strings after the vtables, own `.sdata2` pool (`0x8066AFD0..0x8066B010`).
  2. `monolib/src/scn/CScnEnvLgtCtrl.cpp` (`0x804C6AFC..0x804CAD04`): `__vt__14CScnEnvLgtCtrl` + base list + RTTI/strings,
     own `.sdata2` pool (`0x8066B010..0x8066B058`, `0.0f` pooled with `FSqrt`).
  3. `monolib/src/scn/CScnEnvLgtAnim.cpp` (`0x804CAD04..0x804CC7E0`): `CScnEnvLgtCtrlWorkBlob` + `sLgtTargetModeTable`/
     `sLgtTargetMaskTable` + 35 PTMF constants + 3 `.bss` tables + `__sinit_\CScnEnvLgtAnim_cpp`, own `.sdata2` pool.
- All three TUs report `VERDICT: MATCH` across every data section (`.data`, `.rodata`, `.sdata`, `.sdata2`, `.bss`,
  `.sdata2` +184 identical bytes), and `+3` newly matched functions (`__dt__22reslist<P10IScnEnvCtl>Fv`,
  `scnLgtDispatchEnv`, `__sinit_\CScnEnvLgtAnim_cpp`).
- Followup: `CScnEnvLgtCtrlListItem` in `CScnEnvLgtCtrl.hpp` is still kept for `CfObjectMap.cpp`/`CREvtLight.cpp`
  (because `CfObjectMap.cpp` calls 3-arg `v33` where `scnLgtWriteSlotScale` takes a 4th `float`).

- WC2 review (2026-12-12): `faithful.py` `view_struct` regex (`\w*View\s*\*`) false-positives on the real
  monolib class `CView*` (WC2-54 typed `CView::getCurrentView()`'s result as `CView*`, +1). Exempt real
  class names (at least `CView`, `CViewFrame`) from the pattern; until then land such hits with an `--allow`.

- WP1 review (2026-12-12): the S3 ptr_arith auto-screen dropped 6 DONE rows (WP1-01 CfCam 24 sites, -15, -25,
  -38, -51, -56) because offset_cast/smell:ptr_arith/smell:deref_arith did not move, although their diffs
  remove real byte-offset casts (e.g. WP1-25 `((u32*)memStat)[1] = …` on a local double array → scalar
  doubles). Check the smell counters for blind spots: cast-subscript on local arrays, `(T*)((u8*)b+off)`
  inside small helpers. Then re-run those rows.
- WP1 review: nw4r `PackedFont` is declared only inside `libs/nw4r/src/ut/ut_PackedFont.cpp`. Add a real
  `nw4r/ut/ut_PackedFont.h` (the retail lineage has one) so consumers (CDeviceFontInfoExt `_1C`) can embed
  `PackedFont mFont` without a mirror. This blocks WP1-59.
- WM1 review (2026-12-12): the S2 auto-screen tags `new (T*)& cast` / `new reinterpret_cast` / `new extern`
  on lines that were only renamed (self->x); net counts across all 66 patches were 0 new. Compare normalized
  (identifier-erased) -/+ lines before raising these hints. Separately, the screen should flag a def that loses
  `extern "C"` with no earlier C declaration (WM1-68 `sinit_8011C418` would have mangled; I stripped that hunk).
- WM1 review: decl-drift across TUs. `CItem_findRecByFamily` is defined `extern "C" CItemExt*(u32)` in CItem.cpp
  but declared as `u32(u16)`, `void*(u16)` and `unsigned int(unsigned short)` in CCollepedia/CfGimmickObject/
  CfGimmickItem headers. `CfObjectMove_getSelfIfActive` is still `void*(void*)` in CMenuKeyAssign/ocUnit/
  CfObjectImplWalker. Point them all at one owner header in a cleanup pass.
- WM3 review (2026-12-12): the S2 auto-screen's `view_struct` hint uses the raw regex without the
  real-class exemptions in `faithful.py`, so retyping to the real monolib `CView` auto-held WM3-02
  (screen said +4, while the gate counter measured 1->1). Route the screen's view_struct delta through
  `faithful.count_smells(..., root=…)`. WM3-19 follow-up: `getNonZeroSlot1` really returns `CVisionSub*`
  (`&vision->sub` when `field_00 != 0`). Fix the CVision.cpp def and the CBattleManager.cpp decl together.
- (WG1 planner, 2026-12-12) isInitialized inlined-find family: CDeviceClock/GX/SC, CLibG3d/Layout/StaticData/VM
  each hand-inline the CMsgParam<8>::find scan through a per-unit *Fields view struct with a `goto merged`
  exit. The faithful shape calls the real inline `CMsgParam<8>::find` (FULL_MATCH in CWorkRoot.cpp) through
  CWorkThread's queue member; do all seven together (header + view-struct removal), not as goto cleanup.
- WV1 review (2026-12-13): the void* wave added the same casts at dozens of call sites because the void*
  is at the source. Typing these once makes the casts removable: `cf::CfBdat::sp*FileData` globals →
  `BdatFileData*`; `ArtsSelect_GetContainer()` → `CArtsSelectContainer*`; `ArtsSelect_Lookup` → `cf::CfObject*`;
  `getFP` / `CFileHandle::getData`. Do this as one header pass, then strip the redundant casts.
  `getReslistB48/B68/BC8/C08` and `firstReslist*` are declared with ~10 different return types across TUs
  (CfGimmick.hpp, CFloorMap.hpp, CUIErrMesWin.hpp, CChain.cpp, CVS_THREAD_EHP.cpp, CfObjEnumList.cpp …).
  After WV1-01 the owner header `code_800B06A4.hpp` says `reslist<cf::CfObject*>*` / `cf::CfObject*`, so point
  every consumer at it. `EffSched_LookupA/B` + `SchedRes_FindOrClaim/ReleaseEntries` key: the defs take u32,
  but every caller passes a data pointer, so settle the real key type (WV1-29 held).
  WV1-07: the reviewer stripped the `CView* view` hunk only to avoid the view_struct screen false positive
  (see WC2/WM3 notes). Re-apply it once the screen uses the faithful.py exemptions.

- 2026-12-13 (WM5 review): `faithful.py` HARD `view_struct` regex flags the real monolib class `CView*`
  (`CView* view = CView::getCurrentView();` in code_80135FDC). Add `CView` to the real-class exemption
  list so typing `void*` locals to `CView*` does not auto-hold (WM5-06 was overridden to land).

- 2026-12-13 (PSEUDO-MEMBER, user-approved): new land-gate ban `pseudo_member` (tools/coop/land/bans.py) +
  smell metric `pseudo-member` (smell_report ceilings registered at current counts: 1303 hits / 91 TUs).
  Counts free definitions `Owner_name(Owner* p, …)` (owner = `Owner`/`COwner`, a leading abbreviation, or whole
  CamelCase words of the class; `void*` first param only when the file names such a type), whatever the param
  is named, so renaming `self` no longer hides a pseudo-member. Scope decision (retail-faithful): project C++
  only (`src/`, `include/`, `libs/monolib/`); C units, `*.ctx.c`, and vendored CriWare/RVL SDK/nw4r/MSL are
  exempt because `Prefix_name(T*)` is the real spelling there. In-class definitions, address-suffixed and
  hand-mangled names are left to other counters. A free function that retail shows is not a member (r3 not an
  instance per `member_check.py`) may land with `--allow "UNIT hard:ban:pseudo_member +N -- reason"`.
  Clean tier drops 6085 -> 5558 (reclassification, not regression). Burn-down: `extc plan` /
  `memberize_bulk.py` + `rename_syms.py`; biggest TUs CfCam (104), CArtsInfo (89), CPassiveSkill (81).
  Pre-existing, not fixed here: `smell_report --check` already fails on main (144 per-TU regressions, 20
  unregistered TUs) because neither `land check` nor the checkpoint runs it, so the smell ratchet is not
  enforced; the land-gate ban is the enforcement. The tools code itself was swept into cp143 (WF3 checkpoint ran
  while it was being installed); tests, ceilings, reports and this note land as PSEUDO-MEMBER.

## 2026-12-13 (CP145 gates re-armed, user-approved "fix the three + wire smells + push")

- **Extab gate (CfResObjImpl), tools fix.** `weak_dedup._all_retail_symbols_defined` now ignores
  retail `@N` labels in data sections, as it already ignored `jumptable_*`. Both name
  compiler-anonymous locals that can never be a global object spelled differently. CfResObjImpl's
  retail `.data` `@17187` had blocked the orphan-vtable rule, so the dead weak
  `__vt__Q22cf9CfResImpl` and its `__dt__Q22cf9CfResImplFv` (plus extab/extabindex) stayed in the
  linked view. mwld strips them (retail has no copy). This is a measurement shift, not matching
  work: +2232 identical `.data` bytes and 10 extab-gate improvements (CREvtLight, CWorkSystemCache,
  CLibCri*, …) repo-wide, with no losses. Tests: `test_weak_dedup` (anonymous label does not block;
  `@LOCAL@…` still does).
- **SeqSound ctor.** Both `mLoadingFlag`/`mPreparedFlag` are `volatile` (zeldaret/ss header
  evidence). objdiff 91.49 → 94.87%. Still not ✓: the 0x2A5 store schedules after `mManager`. The
  checkpoint report-compare LOST line is the user-approved cp127 fakematch removal (`step1-smells`),
  so it is accepted, not fixed.
- **Faithful ratchet re-armed** (`KNOWN_FAIL["faithful"]` removed; the step had been masked since
  cp21 and the baseline since cp53). The 14 per-unit rises were all bookkeeping:
  - Splits/merges/new TUs net flat or lower per group: CfObjectMap+CfObjectModel 231→142,
    CfGameManager+UnityHelpers.hpp 524→246, CSchedule+code_804E36DC 29→19,
    code_804645CC+UnkClass_80466348 161→113, CScnEnvLgtCtrl(+ResList) 77→44, CScnBloom(+Base/View)
    60→8, CfResReloadImpl+code_8016F2E0 65→15, coli 94→14, trail 252→224, lod 129→101.
  - CfObjectMap's +91 `mangled_c` is the hand vtable `extern "C"` block moved in from CfObjectModel
    (cp115, `split:` allowance). It goes when CfObjectMap becomes a compiler-polymorphic class; its
    base CfObjectModel has been compiler-emitted since cp122. **Next unit.**
  - `code_804BC9EC.hpp` label 1→2 is the cp21 user approval (two unnamed `lbl_eu_` globals).
  - Total 19648 → 8840. The baseline was re-ratcheted (659 lowered) and headers seeded.
- **Smell ratchet re-baselined and wired into the checkpoint** (`smell-report`, `smell-report-rvl`,
  `smell-ratchet` steps; the checkpoint regenerates `docs/CODE_SMELLS*.md` rather than failing on
  freshness). Ceilings dated from 2026-11-17. Totals fell in every metric except `asm_code` 107→132
  (retail-shaped nw4r g3d paired-single asm, plus 2 "register" hits inside `/* */` comments, a known
  scanner limit). 142 per-TU rises (splits/merges, extern-C → member trades) are logged in
  `_ceiling_raises` with one summary entry. 20 new TUs registered.
- **Smell audit detail (cp146).** Each of the 142 raised ceiling rows now names its raising commit(s)
  in `_ceiling_raises`. Examples:
  - matching rebuilds: CtrlPc goto +8 at 2aaa84a22;
  - SS-shaped nw4r g3d: goto/asm at a25a311d2 and 82ad303fb;
  - TU merges: CfGameManager goto at 62bfdaa03;
  - trades: CPartsChange pseudo_member +2, from `u8* self` → `cf::CPartsChange*` on the
    hub-header-smells branch merged after cp144;
  - pre-gate hy4 waves (11-18..22): CArtsInfo ptr-arith, CREvtCamera.

  These are cleanup debt, not approved shapes. Queued: mask `/* */` comment bodies in
  `smell_scan.scan_text` (two `asm_code` "register" false positives, in CMenuOption and
  CMenuPTChangeNotice, are now baked into ceilings). Land it on its own as a measurement change.
- **CfObjectMap real class (cp147).** The hand vtable and base list are gone. The compiler emits
  `__vt__Q22cf11CfObjectMap`, keyed on the out-of-line dtor. Map's own functions are real overrides
  of the base slots (0x58/5C/60/68/6C/74/158/18C/190), renamed with `rename_syms` (all names were
  decomp-invented). The ctor is a real inline ctor (`new (mem) cf::CfObjectMap()` in
  `spawnMaskedObject`), and `UnkClass_8047BB54` gains its inline ctor/dtor. All 14 previously ✓
  functions are still ✓, with +40 data bytes. Faithful score 134 → 14.
  - **spawnMaskedObject** (not ✓): objdiff 70.91 → 70.03 from regalloc. Retail's inline ctor also
    has an empty array-bounds compare (this+0x1C8 vs this+0x2E14). That is an inline element ctor
    of an array inside `mpfsys::UnkClass_80471EC8`, which neither the old hand code nor the new ctor
    models.
  - **Next:** model that member array, then memberize `__dt__8047BDA8` (really a clear/release
    member) and the remaining `extern "C"` mpfsys/LOD imports (10 `mangled_c`).

## cp148 (2026-12-13): cp147 follow-ups — layer arrays, UnkClass_8047BB54::clear, CfObjectMap member calls

- **MpfsysLayerRec arrays.** `simulateLayer` walks +0x00/+0x0C/+0x18 and +0x24/+0x30/+0x3C as `P[i]`/`Q[i]`,
  so the record is now `MpfsysVec3 chain[3]; MpfsysVec3 target[3]; MpfsysVec3 dir; Mtx mtxA, mtxB;` and
  MpfsysVec3 has an empty inline ctor. Retail's inlined CfObjectMap ctor (in spawnMaskedObject) has the
  element-construct loop over `mLayers` (bounds this+0x1C8 / this+0x2E14, i.e. element 1 .. end), which only
  appears when an array member of an element type with a ctor exists (MWCC scratch matrix). Residual: retail
  emits the *short* trip-check form (`li r0,0 / bgt / li r0,1 / cmpwi`); our build emits the unrolled
  trip-count form (`mulhw`). In the scratch matrix the unrolled form appears exactly when the enclosing member
  (UnkClass_8047BB54) has a dtor; `~UnkClass_80471EC8() {}` restores the short form but breaks the retail
  CfObjectMap dtor (extra saved reg), so it was rejected. Compiler versions (Wii 1.0–1.7, GC 3.0a*) all
  behave the same. Open: what else in retail makes the short form.
- **`__dt__8047BDA8` → `UnkClass_8047BB54::clear()`** (rename; called by the inline ctor/dtor, resetMpfInstance,
  initMpfSystem, draw-buffer failure). `__dt__800B2D30__FPvi` is the compiler-emitted weak copy of the inline
  `~UnkClass_8047BB54` (right after its first use in spawnMaskedObject): hand body deleted, symbol renamed to
  `__dt__17UnkClass_8047BB54Fv` scope:weak (100%). `clear` stays ✗ (was ✗): retail keeps the 0 constant in r31.
- **CfObjectMap imports → real calls.** LOD chain given real signatures: `CTaskLOD::syncLODTask(int)` (static),
  `UnkClass_8046D144::updateSubObject(int)`, `UnkClass_8046A530::setVariation(int)` (was the misnamed
  `updateLodPositions`; now ✓). `UnkClass_8047BB54::initMpfSystem(UnkDesc8047BB54*, CScn*, CView*)`,
  `checkMpfFlags(ml::CMat34*)` (matrix passed through, unused), `resetMpfInstance()`;
  `CfGameManager::getMapEffectManager` made static (body uses getInstance()). Remaining mangled_c in CfObjectMap:
  the 4 UnkClass_8047CD0C pool calls.
- **Next unit: split UnkClass_8047CD0C.** The TU conflates two classes: a 0xC owner (mData/mField04/mField08;
  initFromConfig, initNodePool, allocFreeNode, releaseNode, clearPoolData, resetPoolState — embedded at
  CfObjectMap+0x2F2C, which only has 0xC bytes) and the 0x20 global walk-node pool `sWalkTableLocator`
  (clearPoolFlags, allocateNodeStorage, configurePoolLayout, getNodeBlock, freePoolAllocation, create/freeGlobalHeap).
  Users: CtrlMovePC/Base, CTaskGame, code_8047D2AC, UnkClass_8047E110.

## cp149 (2026-12-13): UnkClass_8047CD0C split into owner + global pool

- `monolib/scn/CWalkerSet.hpp` now defines both classes (previously a .cpp-local struct plus
  per-TU views): **UnkClass_8047CD0C** (0xC owner embedded at CfObjectMap+0x2F2C: initFromConfig(u8*),
  initNodePool(handle,size,count), allocFreeNode, releaseNode(UnkClass_8047E064*), clearPoolData,
  resetPoolState, static refresh/releasePoolMemory) and **UnkClass_8047D02C** (0x20 global pool
  `sWalkTableLocator`, named by its first function's JP address: clearPoolFlags, allocateNodeStorage,
  configurePoolLayout, getNodeBlock(u32), freePoolAllocation, static create/freeGlobalHeap). The retail
  function order (owner methods, then pool methods) matches this split. 10 renames (Fv fake arity → real
  params, owner→pool class).
- Callers converted to member calls: CfObjectMap (last 4 mangled_c), CtrlMoveBase/CtrlMovePC
  (`cf::CCtrlMoveMgr2F2C` view and the local partial `UnkClass_8047CD0C` decl removed; `mpSomePtr`/`mTask`
  typed `UnkClass_8047E064*`; the no-arg `allocFreeNode__…Fv()` calls that relied on r3 holding `p` are
  now `p->allocFreeNode()`), CTaskGame (static refresh/release), code_8047D2AC (`attachScnNode` now
  passes its index explicitly to `sWalkTableLocator.getNodeBlock(val)` instead of the r4 pass-through).
- Open: `gm + 0x2F2C` casts in CtrlMove* (UnkClass_80083298 = game sub-manager is probably the
  CfObjectMap itself); `sinit_8047D290` hand-writes what is likely an inline ctor of UnkClass_8047D02C;
  CWalkGraph.cpp still views `sWalkTableLocator` as `Fe48Table`.

## cp150 (2026-12-13): hand sinit stubs → compiler __sinit (sweep 1)

Hand `sinit_XXXXXXXX` functions replaced with real global objects / dynamic initializers, so MWCC emits
`__sinit_\<TU>_cpp` (scope:local) and the `.ctors` entry itself. Only possible where the retail sinit is
the last function in the TU's `.text`.
- Converted (all ✓): UnkClass_8047CD0C (inline ctor of UnkClass_8047D02C), UnkClass_80471EC8 and
  code_80468434 (`ml::CMat34` globals, empty ctor → empty 4-byte sinit), CSkipTimer and CActParamAnim
  (dynamic float init), code_800AA008 (`ml::FixStr<64>` global), CDeviceFile (`ml::FixStr<256>`), code_800C17DC
  (`Unk805739F8` ctor zeroes field20/24), code_8047BB54 (`mpfsys::MPFDraw* sMpfDrawObjects[6]` initialized from
  the six getInstance() calls; users index it directly), CtrlAct (facing-angle arrays; needs an inline
  `ml::math::degToRad` — a bare `x * deg2rad` allocates deg2rad to f5 instead of retail's f3),
  CfScript (`ml::FixStr<64> CfScriptManager::sPathBuffer(spDirPointer)`; hand `.ctors` entry removed),
  ocThread (`OcThreadListHdr` ctor → `clear()`, the same sequence as ocMsg's "init" selector).
- Skipped:
  - CMiniMap: sinit is mid-TU (0x18 follows), so this is probably two retail TUs.
  - CScnVirtualLight: retail tail-calls the weak out-of-line `ml::CCol4(f,f,f,f)` ctor. Our -inline noauto
    build inlines it. `-O4,s` breaks the rest of the TU. `#pragma dont_inline` at EOF matches the sinit, but
    deferred codegen then de-inlines the whole TU. Still unexplained.
  - CfTFile / code_8016F2E0: 8-byte sbss objects whose ctor zeroes only the first word/half; real type unknown.
  - CfObjectSelectorObj: the globals live in the split1.s asm blob.
  - UnkClass_8047E110, CScnMaruShadowNw4r, code_804BAE10, code_804C8718: empty sinits in TUs with no bss,
    probably a header-defined static with an empty ctor; not found.
- Remaining END candidates are float tables (CTaskEnvironment, code_804645CC, code_804EE558, code_804C8684,
  CScnItemCamera, CfCam, CfCamEvent_1), which likely need CCol4/CVec3 element ctors, plus code_800B06A4,
  CSuddenCommu (PTMF array), code_804B59C8/code_804BC9EC (register_global_object dtors) and code_804BD8E8
  (__construct_array).
- Data metric: matched_data_percent 54.45 → 54.41. Every converted TU gains its 4-byte `.ctors`, but CfScript
  and CDeviceFile lose their whole `.bss` section match. `sizeof(ml::FixStr<64>) == 0x44` (retail CTaskCulling:
  `unkDC` at 0xDC, next field at 0x120), and the 8-aligned next object leaves 4 bytes of padding that dtk
  splits as `gap_08_…_bss`. The decomp can't own that gap symbol. symbols.txt sizes were corrected to the
  true 0x44/0x104 (code_800AA008's `lbl_eu_80572C80` already had the same gap at 94%). Regain options: have
  the report ignore `gap_*` bss symbols (tool change, land separately).

## cp151 (2026-12-13): sinit sweep 2

- CTaskEnvironment: three dtk labels (0x30/0x60/0x10) merged into the real `ml::CVec4 lbl_eu_80570830[10]`
  (retail sinit uses one base with ten row pointers; Env_BuildLights reads rows 3 and 9). The hand stub
  (0% fuzzy) became the compiler __sinit at 66%. Residual: retail keeps a per-row `this` (x via base+16i,
  y/z/w via the row) while every ctor shape tried (body/init-list/set()/anon-struct/out-of-class inline,
  auto/noauto) CSEs them onto one base. This is the same wall as code_804C8684/CScnItemCamera
  ("2 bases max").
- code_804EE558: `ml::CVec3 sMarkerFanVertexColors[10]` (fan texcoords) → ✓.
- Skipped: code_804645CC (its sinit fills `sLodFogRamp`, which sits in code_80468434's bss block; the
  boundary/ownership of the two LOD units must be settled first).
- Identity lead: `noopAnimVec3`/`noopAnimQuat` (0x8004B788/8C, 4 bytes each, right after
  `__ct__13CActParamAnimFv`) and `ScnEnvLgt_noopF59C` (right after code_804BD8E8's sinit, which passes it
  to `__construct_array`) look like compiler-emitted weak copies of empty element ctors (CVec3/CQuat/a
  0x24 record), emitted after first use. CMdlDynamics/CfCam call the CVec3 one by address. Reconstructing
  them means real ctor names (scope:weak) across those TUs.
- Lead (CItemBoxInfo/CItemBoxInfo2 `BuildNameRec`, 1 structural each): retail receives both `cat` producers
  (`inst->vf54(item)` → u32, `BdatGetItemId(data)`) with `mr`, but the decomp declares `BdatGetItemId` as
  u16 (to imitate "unextended at receipt, masked at use"). `u16 cat` re-extends the vf54 result and
  `u32 cat` re-extends BdatGetItemId's. `u16 vf54` fixes BuildNameRec but breaks 9 ✓ (CItemBoxGrid etc. keep
  `u32 skill = vf54()` and mask at use). The consistent model is that BdatGetItemId/BdatGetItemType
  return u32 and callers hold u32 locals, which means a 164-caller sweep.
- CfObjectMove pseudo-members (2026-12-13): 13 of 35 became real members. The other 22 are still free
  functions because their callers declare them in "caller shape" (`void*` receivers, a `CfObjectModel*`
  receiver for `relaySubB0Slot60`, mismatched arg/return types such as `short getSubB0FieldA`, f32-vs-int
  `relaySubB0Slot54`), or call them from TUs that cannot include CfObjectMove.hpp yet (CModelDisp,
  CModelDispEquip, CVS_THREAD, CfObjectImplPc: conflicting `tickAnimFrame`/`setAnimModeArgs` decls).
  The skipped functions: setSubB0FieldC/A/E, getSubB0FieldA/E, relaySubB0Slot28/40/54/58/60/68,
  setMoveSpeed(Gated), releaseVoiceHandle, syncRegionToPos, setMoveModeField, setFlag6C9Bit0,
  attachMoveRegion, getSelfIfActive, getBdatNameCol7/11, checkSubCounter. To finish: type each caller
  (receiver = cf::CfObjectMove*, the def's arg types) one TU at a time and settle the header conflicts.
- cf::CfGimmickObject should derive from cf::CfGimmick (2026-12-13). Evidence: the hand vtable
  `lbl_eu_80534F70` (defined in CfResTboxImpl.cpp for .data order) has the RTTI base list IObjectInfo,
  CfGimmick, slot 0x0C is the inherited `CfGimmick::releaseEffect`, and slots 0x10..0x20 are this
  class's overrides (GimObjDriveStepMachine/SetBusyBit/ClearStepBits/FinishStep/RebuildColliders ->
  CfGimmick_Update/GimNoopB/C/D/CfGimmick_UpdateColliderMatrix). The ctor calls the CfGimmick ctor
  and the fields 0x04..0x83 replicate CfGimmick's. Until that derivation lands, six CfGimmick helpers
  stay free functions because CfGimmickObject.cpp calls them on its own receiver:
  CfGimmick_LoadBdatAreaPos/Extents/ClAreaExtents/Rotation, CfGimmick_ClearManagerBinding,
  CfGimmick_CheckPartyIdLoaded (callers pass the registered `::CfGimmickObject*`; check whether
  gGimmickPartyId should be that pointer type instead of u32). Also still free:
  CfGimmick_LoadBdatArea{Pos,Extents,Rotation}Indexed (their `void** bdatTable` is unused; callers pass
  Bdat_GetTable_AA34()'s `void*`, so the param needs the real table-set type first). The five checkers stay free (reached
  through the jumptable_eu_80535830 function-pointer table).
- DONE 2026-12-13 (cp161): cf::CfGimmickObject now derives from cf::CfGimmick. Real ctor
  (`__ct__Q22cf15CfGimmickObjectFlPPQ22cf15CfGimmickObjectiPUl`; retail extab carries the base-dtor
  cleanup action, which confirms a real derived ctor), compiler vtable `__vt__Q22cf15CfGimmickObject`,
  overrides CfGimmick_Update / setBusyBit / clearStepBits / finishStep / CfGimmick_UpdateColliderMatrix
  (base no-op slots renamed from GimNoopB/C/D). Splits: CfGimmickObject .data now ends at 0x80534FB8
  (vtable + RTTI base rows moved out of CfResTboxImpl), and its .rodata ends at 0x80507C60: the RTTI
  names and the ctor's pooled column literals ("rectype".."s2lockPC") were wrongly split into
  CPartyStateWin. `CfGimmick::field_78` is now `CfObjectEff*`; `CfGameManager::clearPlayerEffect()` is
  `static releaseObject(CfObject*)`. Members now: clearManagerBinding and the seven LoadBdatArea*
  loaders. Their second argument is the unused Bdat_GetTable_AA34() singleton (kept as an opaque
  `void*`; the real return type is still a guess, `&sBdatReturnTable`, declared 36 times as `void*`).
  CfGimmick_PlaySoundAtPos(Scaled) return the sound handle (u32 tail call), and CheckStateFlag2CC8/1D44
  take a u16 flag id; each has one declaration in CfGimmick.hpp.
  Remaining: the CfGimmickObject ctor body is 0x908 of 0xB24 bytes (the LOD block is missing
  removeLODEntry/refreshLOD; the loop shapes differ). CfGimmick_CheckPartyIdLoaded stays free because
  gGimmickPartyId is u32 and set by CfGimmick_UpdatePartyAnchorState(u32, ...) (mangled __FUlll, no
  source callers). Retype both to `::CfGimmickObject*` once that caller is known. CfObjectEff::mFieldB0
  is an owner with a slot-0x0C release(eff) virtual (CfGimmick::releaseEffect or CPcEffectBank), so
  type it as that interface instead of u8*. CfObjectTbox's vtable (0x80534FB8) is still hand-built in
  CfResTboxImpl. CGimmickEntry/CGimmickDispatch in code_801F3BE0 are views of cf::CfGimmick.

## DONE cp162 — CfObjectMove pseudo-members -> real members (21)

setMoveSpeed/Gated, attach/syncRegion, setMoveModeField, checkSubCounter, releaseVoiceHandle,
get/setSubB0FieldA/C/E, getBdatNameCol7/11, relaySubB0Slot28/40/54/60/68, setFlag6C9Bit0,
getSelfIfActive are now `cf::CfObjectMove` members. Callers cast their view receivers to
`cf::CfObjectMove*` (the CfObjectActor base at +0x3E9C). CfObjectMove.hpp's TU-private C-linkage
imports moved to `CfObjectMoveImports.hpp` so the class header can be included next to
CModelDispEquip.hpp/CCharVoice.cpp. Signature decisions, from retail call sites:
- setSubB0FieldA/E take `short`: retail callers `extsh r4` before the call.
- relaySubB0Slot68 returns `u32`, as the old caller declaration did.
- CfObjectImplPc's Slot54 calls are `(0x66, 0, 0, 1.0f, 30.0f)`: the same registers as its old
  `(u32, f32, u32, f32, u32)` local form.
- releaseVoiceHandle tail-calls `extern "C" stopVoiceB(CCharVoice*)`, now declared in CCharVoice.hpp.

Remaining:
- **relaySubB0Slot58 stays free** (`CfObjectMove_relaySubB0Slot58`). Retail CfObjectImplWalker
  passes a third argument in r6 (0x800C5850 `lwz r6,0x388`), while CfObjectImplPc passes two. No
  single member signature reproduces both call sites.
- CVS_THREAD::mTarget, TryRequestVoice/DetachThreadVoice `CCharVoice*` params, and
  CVS_THREAD_VISION_BREAK's `voice` field are really the CfObjectMove base (they are cast to it
  for checkSubCounter/releaseVoiceHandle). Retype them.
- The anim-helper family (tickAnimFrame, pushAnimNode, attachAnimObj, releaseAnimObj,
  getAnimModelId) is defined in CActParamAnim.cpp with `CActParamAnim*`, but it is declared with
  `void*` and other shapes in about 10 headers. These are CActParamAnim pseudo-members; unify them
  when that unit is converted.

## DONE cp163 — CChain (5) and CfResPcImpl::loadPcState -> members

- `CChain::chkActorList(CfObjectActor*)` is now the retail 8-byte this-adjust tail call. Our build
  had emitted an extra non-retail `chkActorList__Q22cf6CChainFUl` beside the C wrapper; that is
  gone, and the definition now sits before NotifyStateChange, its retail position.
- RegisterCombo, NotifyStateChange (u32 key, like RemoveActor/RemoveKey), ValidateTarget and
  HasMemberEntry are members. ValidateTarget and HasMemberEntry keep the `CChainBattleObjTail*`
  view parameter, like ProbeActorReady: ValidateTarget's ✓ body reassigns it.
- `CfResPcImpl::loadPcState(int)`: retail `cmpwi r30,0` makes it a full word.
  CfObjectPc_setupFrame forwards its own r4 `arg`. That is why "every caller loads r4".
- cp164: ValidateTarget/HasMemberEntry retyped to `cf::CfObjectActor*` (objdiff unchanged; the view
  param was not needed for the body).

## DONE cp165 — CScn/CScnFadeMan fade group -> members

- CScnFadeMan gets a public header (`monolib/scn/CScnFadeMan.hpp`). `startFade(u32, const CCol4&)`,
  `isFadeIdle`, `getFadeColor` and `isFadeSettled` are members, defined in retail order after
  cbRenderBefore. Our build had emitted getFadeColorPtr/isFadeIdle at the top of the TU.
- CScn forwards: startFade, isFadeIdle, getFadeColor, isFadeInDone (alpha == 0),
  isFadeOutDone (alpha >= 1), isFadeSettled. The duplicate stub `class CScnFadeMan` in the private
  CScn.hpp, `CScn_8049603C.hpp`, ScnFadeColor and 6 per-TU float views are gone. Callers read
  `getFadeColor()->a`.
- The "stale r3" calls (CfCam, code_801A929C, CMenuUpdate) were not tricks. `CfRes_getD80Flag()`
  returns the scene pointer (`gCfResScene`), so retail is `if (CScn* s = ...) s->getFadeColor()`.
  `MenuUpdate_QueryUnk80Float()` is `getSceneFadeRemain(CScn*)`; its caller passes `CfRes_getE14()`.
- `CfGameManager::resetCameraManager` was misnamed. It is `isFadeIdle()` (u32).

Remaining:
- `CfRes_getD80Flag` / `CfRes_getE14` (and `gCfResScene`) should return `CScn*`. They are declared
  as `int` in about 10 headers, so callers cast for now.
- CScn camera group (Scn_FindCamItem and family), CallUnk8C_*, Set*Flag, SetTimeScale and
  GetFrameDelta are next.

## DONE cp166 — CScn camera/flag wrappers -> members

- swapViewParam, copyProjMtx(Mtx44, s32), getCameraMtx/getCameraMtxInv (CMat34*), findViewCamera/
  getViewCamera(CView*) -> CScnItemCamera*, getView(s32) (the relay narrows with extsh; retail
  callers pass a full word), setTimeScale, setPauseFlag/StopFlag/PalFixFlag(u8). jp has no
  PalFix function (PAL-only path).
- copyProjMtx stays non-const: `const` reorders the prologue (95.6%). The debug callers
  DbgCopyCamProj/DbgSetPerspectiveProj now take `CScn*`.
- Receivers typed for real: TexSrc (code_804D854C) was CScn (tex-work manager at +0x6C), and
  setupEffectDrawCtx takes CScn*. TexMan_ApplyCamPersp_034C's first parameter is the scene.
  ShadowCtx+0x04 is the owning CScn*, and MaruShadowSetupTexturePipe takes CScn*.
  CPartyStateWin::mWork14 is the CView from pssCreateView. TextState_Init takes the CView.
  CfGimmickLock reads camera->mTransform.mPrevPos (+0x10C).

Remaining:
- CScnCameraMan types the view as `CScnCameraParam*` and the camera as `CScnCameraItem*`. Those
  are views of CView and CScnItemCamera; CScn.cpp casts at the boundary. Retype CScnCameraMan.
- LODViewFrame / MpfsysViewFrame / UnkViewFrame are CScnItemCamera (+0x9C mTransform.mLocalMat,
  +0x1E0 mFovY). They are kept because the consumers (UnkClass_8046D144::updateLodLayersForView,
  pushLayerDraw, mpfDrawLayer*) take `u8*`/`void*` matrices. Retype those to `const ml::CMat34*`.
- The CfObjEnumList `__ct__800F*` family (e.g. `__ct__800FA9B4`) is unpaired: our build emits
  C++-mangled names, while symbols.txt has bare names. These are CfObjEnumList pseudo-members;
  convert them as a unit.

## DONE cp167 — CfRes scene getters typed; CScn::findCamera / getFrameDelta members

- `gCfResScene` is `CScn*`. `CfRes_getD80Flag`/`CfRes_setD80Flag`/`CfRes_getE14` became
  `CScn* CfRes_getScene()`, `CfRes_setScene(CScn*)` and `CScn* CfRes_getGameScene()` (returns
  gmScene). The CfRes factory's second argument is the scene, not an archive id.
  Side effect: `__ct__Q22cf5CfResFv` now pairs with its retail symbol (0 -> 56.6%). Before, the
  int-param overload was emitted under a C++-mangled name.
- `Scn_FindCamItem` -> `CScnItemCamera* CScn::findCamera(s32)`, and
  `Scn_GetFrameDelta(void*)` -> `f32 CScn::getFrameDelta()`. About 200 callers converted.
- Scene fields typed for real (all CScn*): CUICfManager::unk11C, CMenuEnemyState::unk60,
  CPcSelectCursor::field04, CfObjEnumList::field_303C, CModelDisp::mInitParam,
  CModelDispEquip::somePtr, CSchedule::field_0x10 (with `ScheduleList::sweepMatched(CScn*)`),
  CBindPane::mScene (code_804EE558), CDrawCtxLocal::field_0x00 (code_804F0258),
  BoundScene/CF700Obj/MatFlags/MtxHolder +0x10 (effect TUs; ColorSrcHolder was a CScn view, and
  its +0x5C is CScn::unk5C), and CMdlLook::field_0x04. `cfCam_loadPlus4` returns `CScn*`.
  The extern "C" initMcaFile/Scn_SetupAnim/Scn_InitGlobalA/EffRoot_AddSchedReq declarations
  take `CScn*`.

Remaining:
- `CTaskEnvScene` (CTaskEnvironment) and `CScnItemModelNw4rOwner` (scn model TUs) are
  hand-written views of CScn (+0x5C virtual light, +0x7C env-light list, +0x84 frame,
  +0x8C root). Fold them into CScn by typing CScn::unk5C/unk7C/unk8C. getFrameDelta callers
  currently `reinterpret_cast<CScn*>` them.
- LODMemMan's `mView_1C` is the scene (still `u8*`). Its class's member
  `getScnGroupChild` shadows the free function, so retype it together with UnkClass_8046D144.
- C++-mangled scene helpers still take `u32 scene`: Scn_SetupAnimDefault__FUlPv and the
  CUICfManager menu factories (createOptionMenu, CMenuGetItem_Create*, ShopBuy_CreateMenu,
  KizunagramCreateSingleton, CollepediaCreateSingleton, MapSelectSCCreate, createFadeMenu,
  createQuestLogMenu). Callers cast `(u32)` at the boundary. Retype and rename them per
  owning TU.
- Scn_SetupAnim / Scn_InitGlobalA / initMcaFile / Scn_CallUnk8C_V* are the remaining CScn relays.
- jp `getFrameDelta` is 0xC bytes (no PAL scaling); we build the PAL body for all regions.

## DONE cp168 — CScn root relays -> members; CScnRoot pair table typed

- `CScn::mUnk8C` is `CScnRoot* mRoot` (UnkScn8C/VTarget removed). The five Scn_CallUnk8C_V*
  relays map onto CScnRoot virtuals: V6 AddPair (+0x20) -> `addRenderPair(IScnRender*, u32)`,
  V7 RemovePair (+0x24) -> `removeRenderPair`, V8 (+0x28) -> `getGroupHandle`,
  V10 (+0x30) -> `getAllocHandle`, V11 (+0x34) -> `getBloom`. The old `CScn::getAllocHandle`
  forwards +0x2C, so it is `getBaseHandle`; all ~30 callers were renamed.
- CScnPairCb was IScnRender: slot +0xC is called with `mpScn`. `CScnRoot::AddPair/RemovePair`
  take `IScnRender*`, and the CScnRootNw4r pair table `mArrA` is `IScnRender*[4]` (renamed
  symbols). Term/Move/Draw call DrawFrame/AttachQueued/UpdateFrame by name.

Remaining (the next unit):
- Fold the hand-written CScn "host" views into CScn: CScnItemIdHost, CScnItemAnimHost,
  CScnLightItemHost, CScnItemModelNw4rOwner, CTaskEnvScene,
  CScnEnvLgtOwnerLgt/CScnEnvLgtCtrlOwnerLight(Man). Their +0x5C/+0x60/+0x64/+0x68/+0x70/+0x7C/
  +0x84/+0x8C fields are CScn subsystems; type CScn's fields with the real classes.
  The getFrameDelta/getGroupHandle/getBloom callers on these views currently use
  `reinterpret_cast<CScn*>`.
- After that: Scn_InitGlobalA (-> __ct__8049E710 CScnItemAnim factory), Scn_InitGlobalB
  (-> __ct__804820F8 CScnItemId factory), Scn_SetupAnim/Scn_SetupAnimDefault/Scn_ResetAnim
  (model factories) become CScn members once the factories take `CScn*`.
- CScnEnvLgtCtrlResList::field_0x30 is the scene CScnBloomView (CScnEnvLgtCtrlLgtParamCtl*
  views).

## DONE cp169 — CScn host views folded into CScn (+0x5C/+0x60/+0x64/+0x68/+0x78)

- CScn fields typed with their real classes: +0x5C `CScnVirtualLight* mVirtualLight`,
  +0x64 `CScnLightMan* mLightMan`, +0x68 `CScnCameraMan* mCamWork` (UnkScn68 removed),
  +0x78 `CScnFogMan* mFogMan`. Evidence: Term releases each; CScnRootNw4r/ItemModelNw4r pass
  them to LightManInvokeLightV3/FogManIsFogEnabled/scnVlUpdate/FogManCopyFogParams;
  CREvtModelMap writes the fog byte +0x28 (CScnFogMan::field_0x28); code_804CC2B8's
  "ColorSrc" +0xAC is CScnVirtualLight::field_0xAC (blend current).
- Removed views: CScnItemIdHost, CScnItemAnimHost, CScnLightItemHost, CScnItemModelOwner,
  CScnItemModelNw4rOwner, CScnEnvLgtOwnerLgt, CScnEnvLgtCtrlOwnerLight(Man), CScnLightParam,
  the CScnLightMan.hpp CScnItemLight stub, LOD's LodSceneResPtr/LodRes11xx, ColorSrc.
  Factories `__ct__804820F8`/`__ct__8049E710`/`__ct__CScnItemLightNw4r`/Scn_HasWorkItem take
  `CScn*` (extern "C"; no symbol change). Renamed: `__ct__12CScnLightManFP4CScn`,
  `constructItemLightNw4r__FP4CScni`, `__ct__21CScnEnvLgtCtrlResListFP4CScn`,
  `FogManSetValue08__FP10CScnFogManUl`.
- CScnItemLight::mIndex is `s16` (retail `lha` in the CScnLightMan ctor). LightManInvokeLightV3
  is `mLight->apply()` (vtable +0x14).
- LOD setupLodTexFog reads the active light's `mEnv.mSlotColors[1]/[3]` as words (retail
  lwz/stw; a float-struct copy emits lfs/stfs and drops 12 points), via
  `item->mLightMan->mLight`.

Remaining:
- `CScnEnvLgtMgrView` (CScnEnvLgtCtrl.hpp) still mirrors CScnVirtualLight +0xD0/+0x10C,
  because CScnVirtualLight.hpp is not includable outside its TU: it carries a size-only stub
  `CLight`/`CVirtualLightObj` and `LightCtl*` imports that clash with CLight.hpp. Split the
  real `CScnVirtualLight` class into a clean header (forward-declared members), keep the
  stubs TU-private, then drop the view (and add `field_0x10C` to the class).
- `CTaskEnvScene` (CTaskEnvironment.hpp) is CScn: +0x5C `CTaskEnvScnMgr` is CScnVirtualLight
  (its slots +0x0C/+0x2C/+0x4C/+0x6C are res_0C/2C/4C/6C; scnVlResetMgr takes it), +0x78
  `CTaskEnvWorld` is CScnFogMan (+0x54/+0x58 fog near/far floats = 1.0/100.0 in the ctor,
  +0x64..+0x70 the fog color word block that FogMan copies as SWordVec; the "day/hour/minute"
  names are wrong). The CTaskEnvironment ctor copies that block with paired lwz/stw (a
  16-byte aggregate copy), so CScnFogMan+0x64 and CTaskEnvironment+0x90 need a shared
  4-word aggregate type. Blocked on the same CScnVirtualLight header split.
- CMdlMouth `CMdlOwnerCtx` / CMdlAnmEye `CMdlAnmEyeModel` are CScnItemModelNw4r views
  (+0x146C res data, +0x147C ScnMdl); their +0x04 is now `CScn*`.
- Unlogged boundary casts kept: CModelDispEquip ctor (u32 scene), CModelDisp ctor (u8*),
  CSchedule::Init (u8*), raw-offset receivers `*(CScn**)(object3A0 + 4)` (CActParamAnim),
  `*reinterpret_cast<CScn**>(base + 0xc)` (MakeCrystal),
  `*(CScn**)((u8*)scene->field_0x08 + 0x10)` (code_804CC2B8), CMdlMaterial `arg + 4`.

## DONE cp170 — CScnVirtualLight public header; CTaskEnvScene/CScnVirtualLight sub → CScn

- New public `monolib/scn/CScnVirtualLight.hpp` (class + reslist node types, `field_0x10C[3]`);
  the private src header keeps the stub CLight/LightCtl imports and includes it.
  `CScnEnvLgtMgrView` removed (CScnEnvLgtCtrlResList reads `mOwner->mVirtualLight->enabled`).
- CTaskEnvironment: `CTaskEnvScene`/`CTaskEnvScnMgr`/`CTaskEnvWorld` removed; `mScene` is
  `CScn*`, +0x5C is CScnVirtualLight, +0x78 is CScnFogMan (fog near/far +0x54/+0x58, color word
  block +0x64; the old day/hour names were wrong). Colour copies stay as `const u32*` word copies
  (retail paired lwz/stw). Renamed `Env_GetSub64__FP10CScnFogMan`, `getSubField78__FP4CScn`,
  `FogManCopyFogWords__FP10CScnFogManPCv`, `FogManSetNearFar__FP10CScnFogManff`.
- `CScnVirtualLight::mScene` is `CScn*` (was `CScnVirtualLightSrc` view);
  `CScnItemPool::mScene` (+0x08) is `CScn*`, kind-1 release calls `resolveScene(...)->RemoveId`.
  Renamed `__ct__16CScnVirtualLightFP4CScn`.
- CScn relays are members: `CScn::releaseItem(u32)` (was Scn_HasWorkItem),
  `CScn::createItemId(u32, const char*)` (was Scn_InitGlobalB);
  `Scn_SetCurrentScene(CScn*)`. `Scn_IsAnimActiveOrNull` is `bool Scn_ReleaseItem(CScnItem*)`
  (C++ linkage, the name matches what it does: null → true, else unlink+release from the item's
  scene pool). `CScnItemPool_unlinkAndReleaseItem` returns `bool` (0/1; an `int` return makes the
  tail call materialize a bool conversion).

Remaining:
- CfObjectMoveImports.hpp re-declares CActParamAnim helpers as `void*` (tickAnimFrame,
  pushAnimNode, attachAnimObj, getAnimModelId, releaseAnimObj, startAnimMode*) that
  CModelDispEquip.hpp declares typed. The faithful home is CActParamAnim.hpp; move the typed
  declarations there and drop both copies (call sites pass `mTarget[i]` which needs typing).
- `scnLgtDispatchEnv` is `CScnEnvLgtCtrlResList::dispatchEnv(CLightEnv*)` (the old `CScnVirtualLightSub`
  view hid that it operates on the res list). `CScnItemPool_unlinkAndReleaseItem` is declared in
  the public CScnItemPool.hpp with C++ linkage like its siblings.

## DONE cp171 — CScnCameraMan/ScnCamFactory take CScn; Scn_* model relays are CScn members

- `CScnCameraMan(CScn*)`, `mScene` (was `CScnCameraParam` view). Its "+0x54 opaque field" was the
  CScn → IWorkEvent upcast (null-checked `&p->field_0x54`); written as `IWorkEvent* event = mScene;`.
  `findViewItem`/`getViewItem` take `CView*` (compare `view->mWorkID`, +0x4C).
  `ScnCamFactory(CScn*, int)` (CScnCameraItemHost removed).
- `CScnItemPool_registerOtherList(u8* owner, CScnItem* item, u32 key)`: retail callers all pass a
  third word in r5 (never read); the five function-pointer casts are gone. Kept `u8* owner` (TU
  convention) until the CScnItemPool class unification (typed `CScnItemPool*` first param trips
  ban:pseudo_member; the fix is the real member).
- `Scn_SetupAnim`/`Scn_SetupAnimDefault` → `CScn::loadModel(void*, s32, u32)` / `loadModel(void*)`;
  `Scn_ResetAnim` → `CScn::createModel(void*, int)` (unnamed int: SchedRes_ResetAnimViaTable passes a
  dead -1, the relay overwrites r5 with 8); `Scn_InitGlobalA` → `CScn::createItemAnim(void*, const
  char* name)` (callers pass the mca name; the factory forwards it as the ignored registration word).
  ~12 stale per-TU declarations removed. CREvtModel passed `&gmScene` (retail loads `gmScene`).
- Typed: `simFwdAnimSetup102`/`simFwdAnimReset` (CScnItemModel TU) and `scnImN4BuildByIdx`/
  `scnImN4CreateModel` take `(CScn*, void* resFileData, ...)`, declared once in CScnItemModel.hpp.
  PC actor +0x3F2C and CfObjectMove +0x700 are `void*` model data; MakeCrystal +0x0C is `CScn*`.
  simQueryLeafAnim/simGetLeafFlagBit9/simSetFlag2000000/simSetFlag1MTree declarations unified on
  `CScnItemModel*`.

Remaining:
- CScnItemPool unification: two class definitions (CScnItemPool.cpp flat layout with manual
  vtable stores vs src CScn.hpp `: IWorkEvent`). Real class = `IWorkEvent, CDeviceVICb` bases with
  `__vt__12CScnItemPool` at lbl_eu_8056E488; then the ~30 `CScnItemPool_*(u8* owner)` helpers become
  members.
- ~~CfObjectMoveImports.hpp void* CActParamAnim helper re-declarations (see cp170).~~ DONE cp173.
- Model data is `nw4r::g3d::ResFileData*` through the whole chain (CScn::loadModel/createModel/
  createItemAnim, the forwarders, scnImN4*, CScnItemAnim, simAttachModel). Casts remain only where a
  resource lookup hands back `void*`/`u8*` (getResourceBase, CfObjectModel +0x90 which Tbox also reads
  as a string table, CREvt handles). simCoupleModel (C++ linkage, two per-TU `void*` declarations in
  CREvtModelPc/Obj) still takes `void*`; unify with simAttachModel's declarations next.

## DONE cp172 — CScnItemPool real class; CScn::Term uses delete; simAttach/simCouple declared once

- `simAttachModel` (extern "C") and `simCoupleModel` (C++) are declared once in src CScnItemModel.hpp
  with `nw4r::g3d::ResFileData*`; per-TU declarations removed (MakeCrystal, CfResPcImpl, CREvtModelPc x2,
  CREvtModelObj, CModelDispEquip). MakeCrystal sub +0x00 is `CScnItemModel*`.
- FVT-SCNITEMPOOL un-parked. `class CScnItemPool : public IWorkEvent, public CDeviceVICb` with
  `virtual ~CScnItemPool()`, `virtual void viAfterDrawDone()` (retail "cleanupACPool": MWCC puts the
  non-thunk override of a secondary-base virtual at the vtable tail, as CLibCri's does), `CScn* mScene`
  and six `reslist<CScnItem*>` members. The compiler now emits the vtable, the RTTI base list and the
  `@4@viAfterDrawDone`/`@4@__dt` thunks; the hand vtable, ctor vtable stores, dtor body and the flat
  `__ct__16reslist_CScnItemFv` novtable subclass are gone (reslist ctor is now the template member,
  renamed `__ct__19reslist<P8CScnItem>Fv` to match the dtor's existing name). Unit: hand_vtable 6→0,
  premangled 58→0, premangled_c_decl 11→0; every function 100%, split budget exact.
- Policy (decided retail-faithful): retail's pool ctor calls the implicit IWorkEvent ctor out of line
  (`bl` to the weak 0x10 `__ct__10IWorkEventFv`, renamed from `__ct__IWorkEvent`, scope weak; its
  copy lives in CMenuUpdate.o). No MWCC (Wii 1.0/1.0a/1.1/1.3, GC 3.0a5.2) does that under
  `-inline noauto` for an implicit or explicit-inline ctor; only `-inline off`/`dont_inline` does,
  and TU-wide that breaks the reslist bodies. So the ctor alone sits in a `#pragma dont_inline on …
  reset` block with a `noinline-ok:` reason (CWorkThread/CfGameManager precedent), landed with
  `hard:ban:pragma +2` allowed. CMenuUpdate's ctor has the same out-of-line interface ctor calls
  (`__ct__IUIWindow`, `__ct__IScnRender`, `__ct__CTTask_IUIWindow`); the same treatment applies there.
- `CScn::Term`: the twin-guarded `((ScnTermRelease*)p)->release(1)` blocks were `delete p;` (the inner
  guard is delete's own null check). Converted for fade/filter/light/fog/camera/virtual-light/pool/
  frame/root; CScn.cpp now includes the real CScnVirtualLight/LightMan/FogMan/FilterMan headers (the
  src CScn.hpp CScnFilterMan view is gone). `unk6C`/`unk74` keep the view (their types are unknown).

Remaining:
- The ~30 `CScnItemPool_*(u8* owner)` helpers are un-inlined reslist iterator/list members
  (getStartNode=end(), getHeadNode=begin(), nodesNotEqual=operator!=, advanceIter=operator++ …);
  they should become the reslist template's members, not CScnItemPool members.
- CScnFrame/CScnFogMan `virtual void release(int) = 0` "fourth vtable word" views; check what retail
  slot 0xC is.
- ~~CfObjectMoveImports.hpp void* CActParamAnim helper re-declarations (see cp170).~~ DONE cp173.

## DONE cp173 — CActParamAnim helpers are members; CfObjectMove::mTarget typed; simBindChrAnim declared once

- `CfObjectMove::mTarget[3]` is `CActParamAnim*` (was `void*`); the CfObjectActorInner,
  CfObjectMoveC4Target and CTalkWinTalkC4 views are gone (CTalkWindow::mTalkC4 is `CActParamAnim*`).
- The ten extern "C" helpers in CActParamAnim.cpp (attachAnimObj, releaseAnimObj, tickAnimFrame,
  setAnimOwner, startAnimModeA/A2/B/C, getAnimModelId, pushAnimNode) are `CActParamAnim` members
  (retail passes the anim in r3; byte-identical). The per-TU `void*` re-declarations in 12 headers/TUs
  are removed; callers include CActParamAnim.hpp. attachAnimObj is
  `(CScnItemModel*, ActParamStackNode*, u32)`: arg 1 is the model, arg 2 the mca anim item
  (initMcaFile/createItemAnim result), arg 3 a plain word.
- `simBindChrAnim`/`simBindChrAnimChain` are declared once in src CScnItemModel.hpp with the definition's
  signature; the three divergent declarations (CActParamAnim.hpp, CREvtEffect.hpp, CREvtCamera.cpp) are
  gone. The stray `copyVec3Words(void*, const B47Vec3*)` in code_800B06A4.cpp is gone.

Remaining:
- The node argument of attach/release/pushAnimNode is really the anim item (CScnItemAnim; CfObjectMove
  +0x9C/+0x6D4/+0x6D8, CModelDisp holder +0x04/+0x08/+0x55C). `ActParamStackNode` is a view over it,
  and callers reinterpret_cast into it. Reconcile ActParamStackNode with CScnItemAnim, then retype the
  holders. `CActParamAnim::object3A0` (83 uses) is a `CScnItemModel*`. `CScnItemAnimResFile` is a
  CScnItemAnim view.
- CtrlNpc still uses `CfMoveC4Obj` (a CActParamAnimGame +0x4EC view) at two sites.

## DONE cp174 — CMenuUpdate compiled `-inline off`; CMenuUpdateEntry; weak inline copies named

- Retail CMenuUpdate.o calls every trivial inline out of line and emits the weak copies right after
  their first caller: IWorkEvent/IUIWindow/CTTask<IUIWindow>/IScnRender ctors, the entry ctors and
  `operator=`, `nw4r::lyt::Layout::GetRootPane`, `AnimTransform::SetFrame`, `lyt::Size(f32,f32)`,
  `ml::FixStr<32>::c_str`, `CMenuUpdate::setField64/setField67/getField64`. The unit is now
  `-inline off` (was `noauto`) with no pragmas, and the hand-written helper copies are gone; the
  code calls the real inlines. All 13 copies are renamed to their mangled names and scope:weak in
  us/eu/jp. `lbl_eu_80525A10` is `__vt__10IWorkEvent` (link-missing retired).
- `CMenuUpdate_8014274C` is `CMenuUpdateEntry {mType, mArg1, mArg2, mArg3}` with a default and a
  4-arg ctor; `mEntries[8]` at +0x94, `mCurrent` at +0x114. The ctor is 43.5→100 (memset of both,
  no explicit loop); GuardFirstEntry's copy-back is a pointer walk (retail register shape).
- Policy (decided retail-faithful): `MenuUpdate_SpawnProcessForMode` lands `lost:` (100→99.93, bytes
  identical, only the bl target differs). Retail expands `operator new(size_t, ALLOC_HANDLE)` inline
  there and nowhere else, and no out-of-line `__nw__FUlUl` exists anywhere in retail. Under
  `-ipa file` the EOF `dont_inline` state governs every call, so no pragma window reproduces "new
  inline, everything else out of line"; `-ipa function` breaks the emission order. Unexplained.
- `CActParamAnim::getField10` (no retail counterpart, no callers) is deleted.
- CScnFilterMan derives from IScnRender (`ISCN_RENDER_OUT_OF_LINE_DTOR`: the compiler-generated dtor tail
  calls `__dt__10IScnRenderFv`, the hand extern "C" call is gone). Its ctor symbol is
  `__ct__13CScnFilterManFP4CScn` (was `__ct__CScnFilterMan`), still the hand body: it calls the real
  weak `__ct__10IScnRenderFv` (was the fake `__ct__IScnRender`) and stores the vptr. Bans premangled
  +2 / premangled_c_decl +1 are allowed; the faithful score holds at 30 (the unused
  `__dt__13CScnFilterManFv` declaration is gone).
- Finding: a real `CScnFilterMan(CScn*) : mScene(scene)` ctor reproduces retail's ctor exactly once
  field_08/field_28 have compiler-generated ctors (retail: base bl, mScene/vptr stores, bl member
  ctor x2). Retail's unit order (man ctor, reslist ctor, _reslist_base ctor, _reslist_base dtor,
  clear, destroyItem, freeNode, reslist dtor, then the same for the iterator list, reserve,
  allocate…) is the `-inline off` weak-after-first-caller pattern. So the unit is real
  `reslist<CScnFilter*>` / `reslist<reslist<CScnFilter*>::iterator>` members compiled `-inline off`,
  and the ScnFilterList_* / ScnFilterIterList_* helpers are template members called out of line.
- checkpoint report-compare now honours `UNIT lost:SYMBOL` allowances ledgered since the accepted
  baseline (INFO allowed-lost instead of FAIL).
Remaining:
- UpsertEntry 92.87 (loop shape), RebindLayout 99.90 (regalloc; three local orders tried).
- `clearTempTextBuffer` is really the `ml::FixStr<32>` ctor.
- CScnFilterMan real class: fold the hand reslist code into the reslist template (out-of-line members
  under `-inline off`), then the real ctor; removes the premangled IScnRender ctor declaration.

## DONE cp175 — CActParamAnim::mModel is CScnItemModel*; CfObjectModelSub98/CCtrlNpcSearch/CActParam7ECTarget views folded

- `CActParamAnim::object3A0` is `CScnItemModel* mModel` (83 uses). The casts fold to real members:
  `mModel->mParent` (was `*(CScn**)(obj + 4)`), `&mModel->mChrAnim` (obj + 0xC), `mModel->mScale.x`
  (CActParamAnimSubObjView::field304), `mModel->vfunc64/68` (CActParamAnimObjVt6468 dispatch).
  scanActorList read the model's +0 word where retail reads +4 (`mParent`); fixed.
- CScnItemModel: `ml::CVec3 mScale` (0x304), `mPos` (0x310), `mDeltaTrans` (0x7CC), `mDeltaRot` (0x7D8,
  the scn80496RefreshTRS outputs), `IScnPolyShadow* mPolyShadow` (0x7EC). The ctor stays byte-identical
  with CVec3 member initialisers.
- The sim* model helpers are declared once (src CScnItemModel.hpp, extern "C" block) with the
  definitions' `CScnItemModel*` signatures: simGetLeafAnimDist/2/4, simRefreshFlag8,
  simRefreshFadeDist/2. The per-TU `void*`/`u8*` re-declarations in CActParamAnim, CtrlNpc, CREvtCamera
  and CREvtModelPc/Map/Obj are gone. simRefreshFadeDist2 is one-argument (the definition never reads r4).
  `scn80496HasChild2Node(CScn80496B0C*)` and `scn80496IsComplete(CScn80496B0C*)` are declared in
  CScnChrAnm.hpp.
- `IScnPolyShadow::pickScale(int, float)`: every caller loads f1 before the slot-0x08 bctrl, and the maru
  shadow ignores it (renamed `pickScale__18CScnMaruShadowNw4rFif`). CActParam7ECTarget (a duplicate
  IScnPolyShadow view) and CActParamAnimGameObj3A0 are deleted; the +0x2A byte writes are
  `static_cast<CScnMaruShadowNw4r*>(p)->mMono`.
- `scnImN4DynStop(CScnItemModelNw4r*, const VEC3*)` forwards the caller's vector to
  `MdlDyn_AddVecAll(CMdlDynSet*, const VEC3*)` (was a function-pointer cast dropping r4).
  `scnImN4DynStart(CScnItemModelNw4r*)`; CfCamEvent's no-argument call passes `payload->mField98` (retail
  keeps it live in r3 from the null test).
- `cf::CfObjectModelSub98` (a CScnItemModelNw4r view, 58 uses) is gone: `CfObjectModel::mSubObj98`,
  CtrlMoveEne `field_98`, CfModel_InstallSub (renamed `…P17CScnItemModelNw4r`) are `CScnItemModelNw4r*`.
  `CCtrlNpcSearch` (a CScnItemModel view; its "findNameIndex" was declared at vtable slot 0x08 but
  retail calls +0x44) is `CScnItemModel*` with `vfunc44`/`flags7A4`.

Remaining:
- `CfObjectEff::mField98` is `u8*` but holds the model (CfCamEvent casts it for scnImN4DynStart).
- `CScnItemModelNw4r::field_0x147C` is the ScnMdl (constructed by ScnMdl::Construct) but typed ScnObj*;
  ~30 casts in CScnItemModelNw4r.cpp.
- `CfObject_getSubPosWord` returns u32 but hands back the 0x14AC scale-source object pointer.
- simSetValue7E8 / scnImN4SetShadFlg still have divergent per-TU declarations.
- The CScnFilterMan reslist fold (cp174) is still open.

## DONE cp176 — ScnMdl typed, owner views folded, getSubPosWord returns the world matrix

- `CScnItemModelNw4r::field_0x147C` is `nw4r::g3d::ScnMdl*` (both ctor branches assign `ScnMdl::Construct`);
  ~30 casts gone. The four offset views (ScnScale/ScnObj122/ScnObjD4/ScnMdl11C) and the unused ScnMdlView are
  replaced by the real nw4r inline accessors: `ScnObj::SetScnObjCallback(this)`,
  `ScnMdlSimple::SetScnMdlCallback(this)` (the `this ? this+0x1468 : 0` is the private-base conversion),
  `SetScnMdlCallbackNodeID(u32)`, and `ScnLeaf::SetScale(const VEC3&)` (the per-component f32 overload
  loads all three before storing; the VEC3& form gives retail's interleaved lfs/stfs). SetScnObjCallback /
  GetScnObjCallback and ScnLeaf::SetScale/GetScale were added to g3d_scnobj.h (retail nw4r inlines).
  ctor 75.88→77.67, update 87.37→87.69.
- CMdlAnmEyeModel and CMdlOwnerCtx (CScnItemModelNw4r views) are gone: CMdlAnmEye::field_04 and
  CMdlMouth::field_0x04 are `CScnItemModelNw4r*` (`mParent`, `flags7A8`). MdlMouthBindModel renamed
  `…P17CScnItemModelNw4r`. EyeAnm_RegisterMats/TickBlink are declared typed in CMdlAnmEye.hpp (the `void*`
  copies in CScnItemModelNw4r.hpp removed).
- CfCamEvent's gimmick-list payload is a `cf::CfObjectModel` (getReslistB68 is `reslist<CfObject*>`; +0x98 is
  `mSubObj98`), not a CfObjectEff — CfObjectEff::mField98 is a resource entry and stays as is.
  `simSetValue7E8(CScnItemModel*, u32)` is declared once in CScnItemModel.hpp; `scnImN4SetShadFlg(CScnItemModelNw4r*)`
  in CScnItemModelNw4r.hpp; the per-TU `void*` copies (CfCamEvent.hpp, CREvtModel, CMdlDynamics) are gone.
- `CScnItemModelNw4r::field_0x14AC` is the bound node's world matrix (`nw4r::math::MTX34*`, assigned from
  `GetWldMtxArray() + mtxID`); CScnItemModelNw4r14AC is gone. `CfObject_getSubPosWord` returns it
  (`MTX34*`), and the EnumList/CfCamEvent_1/CfCam/CCharVoice consumers read `_03/_13/_23` instead of
  reinterpret-casting to CfEnumPosBlock/CinemAimBody/CVoiceModelPos.

Remaining:
- CfObject_findNodeMatrix / getIndexedNodeMatrix / getPosSample return `void*` but are also world matrices
  (CScnEffectAct is really an MTX34 slot: `mpWorldMtxArray + id*0x30`); CfEnumPosBlock / CinemAimBody /
  CVoiceModelPos fold once those are typed.
- CScnEffectActMgr (CScnItemModelNw4r view with 44 pure virtuals), DynModelRoot (CMdlDynamics owner),
  ShadowCtx (CScnMaruShadowNw4r), CScnModel80496B0C: more CScnItemModelNw4r views. The void* hook block in
  CScnItemModelNw4r.hpp (MdlDyn_BuildLists, setupFromModel, scanNodeUserData, buildMdlLookMatrices,
  MaruShadowBuildScaleTable, EffectActNw4rInitModel, scn80496SetupChildren) folds with them.
- CScnFilterMan reslist fold (cp174).

## DONE cp177 — CScnEffectActNw4r folded onto CScnItemModelNw4r; node-matrix getters return MTX34*

- CScnEffectActMgr (a 44-pure-virtual CScnItemModelNw4r view), CScnEffectAct (a 44-slot view used both for
  the linked model and for the act matrices) and CScnEffectActMgrActTable are gone. `mpMgr` is
  `CScnItemModelNw4r*`, `mActs` are `nw4r::math::MTX34*` (`field_0x147C->GetWldMtxArray() + mtxID`), the
  +0x7C4 link is `CScnItemModel*` and its +0xA8 slot returns the linked model's `IEffectAct*`
  (`static_cast<CScnEffectActNw4r*>`).
- Slot types from the model's vtable: 0x3C is `vfunc3C(const char*)`, so FindActGated/GetActPos take a node
  name (TexMan_FindNode_0AF4 returns a ResNode, tested with IsValid). GetActPos returns `ml::CVec3` by value
  (the hidden r3 return slot was declared as a `this` "out" pointer). The tail-call thunks are
  `getName()` (0x18), `vfuncB4(u32)` and `vfunc48(f32)`; the +0x48/+0x78/+0xB8/+0xC4 act-data getters are
  `&CAttrTransform::mLocalMat/mLocalMatInv/mPrevPos/mPrevRot`; StoreMgrScale is `mScale = *scale`. Ten
  symbols renamed (our names; retail names unrecovered). Definitions follow retail text order.
- `CScnItemModel::vfuncA8` / `getEffectActOwner` return `IEffectAct*` (field_0x14C0 too). The u32 sinks
  (CSchedule::field_0x14, CCharEffect id compare, MakeCrystal) cast at the store.
- `CfObject_findNodeMatrix` / `getIndexedNodeMatrix` / `getPosSample` return `nw4r::math::MTX34*`. RLayout,
  CtrlActPosBlock, CinemAimBody, CtrlEnemyPos and CTalkWinPosObj (translation-column views) are gone; the
  EnumList/CfCam/CArtsParam/CBattleManager consumers read `_03/_13/_23`.

Remaining:
- CSchedule::field_0x14 (two CSchedule headers) holds the IEffectAct*; CfObjectModel::mFieldC0,
  CfObjectEff child field_18 / partner, CfModel_GetEffOwner's `void*` copy in CfObjectEff.hpp.
- CMenuSymbolMark's EntryInputPos / SymMark_Store sink; CCharVoice.hpp's CVoiceModelPos CfObject view.
- CfObjectEnumList reads `getPosVector()` + 0x1C through CfEnumPosBlock (check what retail reads).
- DynModelRoot, ShadowCtx, CScnModel80496B0C and the remaining void* init hooks in CScnItemModelNw4r.hpp.
- CScnFilterMan reslist fold (cp174).

## DONE cp178 — ShadowCtx, root draw-hook and CMdlDynamics model views folded onto CScnItemModelNw4r

- ShadowCtx is gone: `IScnPolyShadow::update` / `CScnMaruShadowNw4r::update` and `MaruShadowDrawQuad` take
  `CScnItemModelNw4r*` (mParent, flags7A4, value2DC..2E8, mScale, `field_0x146C` ResMdl,
  `field_0x147C->GetWldMtxArray()`, `field_0x14AC` MTX34 translation column). The duplicate panic/label
  externs now agree on `const char[]`.
- CScnRootNw4r's opaque pass dispatches `item->mPolyShadow->update(item)` (retail passes the item in r4);
  CScnModelDrawHook / CScnItemModelHooks are gone and the kind-1 draw node holds `CScnItemModel*`.
  RootNw4r_DrawDispatch is now ✓. `RootNw4r_DetachCamChild` is `s32` everywhere (callers never zero-extend).
- `CMdlDynamics::field_0x4` is the owning `CScnItemModelNw4r*`. DynModelRoot, MdlResRoot, CMdlDynSet and
  CMdlDynModelRef (all views of the model or of CMdlDynamics itself) are gone; MdlDyn_BuildLists /
  MdlDyn_Update are declared typed. Three of our symbol names were renamed.

Remaining:
- MdlDynObj (a CMdlDynamics view: elems18 = buf18) and the u8*-model MdlDyn_Is*/GetFrameCount helpers.
- CScnModel80496B0C; setupFromModel / scanNodeUserData / buildMdlLookMatrices / scn80496SetupChildren void* hooks.
- The cp177 Remaining list (CSchedule, CfObjectModel/CfObjectEff, CMenuSymbolMark, CCharVoice, EnumList, CScnFilterMan).

## DONE cp179 — CMdlDynamics/CScn80496B0C/CMdlMaterial/CMdlLook model views folded

- MdlDynObj was CMdlDynamics itself (`elems18` = `buf18`); MdlDyn_Update's anchor walk reads `&dynamics->buf18`
  as retail does (87.20 → 87.65). The `u8*`-model helpers take `CScnItemModel*` / `CScnItemModelNw4r*`.
- CScnModel80496B0C is CScnItemModelNw4r. `CScn80496B0C::field_0x1D4` is the model's `nw4r::g3d::ScnMdl*`;
  the +0x34/+0x38 slots are `SetAnmObj(blend, ANMOBJTYPE_NOT_SPECIFIED)` / `RemoveAnmObj(blend)`. VTarget
  +0x1C is SetFrame(f32): scn80496CallChild1V5 forwards its frame, and CrossfadeStep's "unused" frame query
  feeds child 2's SetFrame (75.11 → 76.46). The u8*-root scn80496 helpers take `CScn80496B0C*`.
- CMdlMaterial: `field_0x04` is the owning `CScnItemModelNw4r*`, `buffer` is `GXColor*`. MdlMatContext,
  MdlMatApplier, MdlMaterialOwner and MdlMatOwnerVt (getName at +0x18) are gone. applyCullByGroup's
  parameters were swapped in source: retail tests r4 as the show flag and compares r5 to the sub-index.
  applyAmbient* return `int` (callers `cmpwi`). Chain virtuals are `vfunc8C(const f32* rgb)` /
  `vfunc90(const f32* rgb, s32 lightSet)`.
- `field_0x17C8` is `CMdlLook*` (`delete` replaces the ReleaseChecked view); `vfunc6C(const ml::CVec3*)` /
  `vfunc70(f32, f32)` forward to setMdlLookTarget / setMdlLookAngles (the args were r4/f1/f2 passthroughs).
- `lbl_eu_80663928` is the 4-byte .sdata "ref" string: declared `const char[4]` so both TUs address it
  `@sda21` like retail.

Remaining:
- VTarget (CScn_80496B0C) is an nw4r AnmObj view (slot +0x1C SetFrame, +0x20 GetFrame, +0x34/+0x38 ...).
- The cp177 Remaining list (CSchedule, CfObjectModel/CfObjectEff, CMenuSymbolMark, CCharVoice, EnumList,
  CScnFilterMan), then the older skipped items.

## DONE cp180 — VTarget is AnmObjChrRes; IEffectAct is the effect-act interface; CSchedule position tags typed

- VTarget (CScn_80496B0C) was `nw4r::g3d::AnmObjChrRes`. The listener slots at `field_0x1DC` are
  `CScnChrAnmListener`. Res data comes from `GetResAnm().ptr()` (`info.numFrame`, `info.policy == ANM_POLICY_LOOP`).
  The blend is built through the real `AnmObjChrBlend::Construct` (which needed its missing `public:`).
  BindChrAnim 81.55 → 81.76.
- IEffectAct is a `__declspec(novtable)` interface. It declares the 23 EffectActNw4r* virtuals in
  CScnEffectActNw4r's slot order, so `vfuncA8()` callers dispatch without casting to the concrete class.
- `CSchedule::field_0x14` / `field_0x18` are `IEffectAct*`. FeedTargetDist reads `field_0x14->EffectActNw4rGetPrevPos()`.
  CREvtModelObj and CModelDispEquip store `vfuncA8()` there directly. ScheduleList's dropByField14 /
  clearMatchTags take `IEffectAct*` (two symbols renamed). CSchedulePosLink and the orphan
  `libs/monolib/src/core/CSchedule.hpp` are gone.

New follow-up (smell): about 15 raw mangled nw4r extern "C" call sites should call the real nw4r members:
ScnMdlExpand PushBack, LightObj ct/dt, PackedFont, RomFont, GetSoundCount, GetResAnmChrNumEntries.

Remaining: CfObjectModel/CfObjectEff, CMenuSymbolMark, CCharVoice, EnumList, CScnFilterMan, then the older
skipped items, and the SLDispatch view of ScheduleList's vtable.

## DONE cp181 — CfObjectEffChild is CSchedule; CSchedule pos/rot/scale/color typed; SLDispatch, EntryInputPos, CVoiceModelPos, CfEnumPosBlock gone

- CfObjectEff::mChildEff is the `CSchedule*` that EffRoot_AddSchedReq returns. The CfObjectEffChild layout
  matched it field for field: flags 0x00 (b14, b10), effect-act tags 0x14/0x18, translation 0x1C, rotation 0x28,
  scale 0x34, tint 0x40, rate 0x50, 0x59, 0x5C. CSchedule's float runs are now `ml::CVec3 mPos/mRot/mScale` and
  `ml::CCol4 mColor`.
- The partner/target slots are typed. `mField9C`/`mFieldA0` are `cf::CfObjectModel*`; `mFieldAC`/`mFieldB8` and
  `CfObjectModel::mFieldC0` are `IEffectAct*`. bindPartnerO_ / setTargetObj_ / detachPrtnrA_ / notifyDetach_ take
  the typed pointers (four symbols renamed). detachTrgPrt_ / reattachTrg__ / CfModel_GetEffOwner have one typed
  declaration (CfObjectModel.hpp); the `void*` copy in CfObjectEff.hpp is gone.
- ScheduleList's SLDispatch vtable view is gone; the globals call the real virtuals. `delete list` supplies
  retail's inner null check. SchedList_FindBoth takes `CScn*`; SchedList_DropBoth takes `CSchedule*`.
- EntryInputPos (CMenuSymbolMark) and CVoiceModelPos (CCharVoice) were MTX34 translation-column views. They are
  `nw4r::math::MTX34*` (`_03/_13/_23`); SymbolMarkEntry::posSample is typed. Two symbols renamed.
- CfEnumPosBlock was a misread: retail reads `CfObject_getPosVector()->y` (`lfs 4(r3)`), not +0x1C.

Open residual: setChildV40__ copies the CSchedule tint as four interleaved words (lwz r0/stw r0). No float or
CCol4 copy produces that shape (checked in a scratch compile: struct copies batch the loads), so it stays word-wise.

New follow-ups:
- CfObjectEnumList has 18 scaffold-named `__ct__800Fxxxx` list operations (FBF08 x93, FB044 x40, FCF1C x21, …).
  Several have conflicting free declarations (e.g. __ct__800FA9B4 takes `void*` in CfObjectSelectorObj.cpp and
  CfObjectImplWalker.hpp), which leaves the function unpaired in the report. Make them CfObjEnumList members
  declared once.
- CUIErrMesWin's CErrMes* records and CVoiceOwnerIntf are views of the actor whose CfObjectMove sits at +0x3E9C.
- The partner-object callers still cast actor views (CfObjectImplPc18 `+0x3E9C`, PcEffectScheduleSub,
  CfObjectImplMoveSubObj) to `cf::CfObjectModel*`.

Remaining: CScnFilterMan reslist fold, the older skipped items, the raw mangled nw4r calls.

## DONE cp182

- CScnFogMan colour words → `ml::CCol4 mColor`/`mBaseColor`; SWordVec and the #define rename hack gone; FogManCopyFogParams takes `const ml::CCol4*`.
- CScnFogMan/CScnFrame vtable slot 0x0C documented as a retail pure virtual (null vtable word).
- ActParamStack/CScnItemAnimResFile views folded onto the real `CScnItemAnim*`: CActParamDataSub::mAnim34, mKeys1D0[8], CActParamAnim::mAnim, attach/release/pushAnimNode/switchSubAnim/pushParamNode/simBindChrAnim(Chain) typed (renamed in all regions).
- Follow-up: the holder fields that carry the anim item (CfObjectMove +0x9C/+0x6D4/+0x6D8, CModelDisp holder +0x04/+0x08/+0x55C) still need `reinterpret_cast<CScnItemAnim*>` at call sites; type them when those structs are next touched.

## DONE cp183

- `initMcaFile` has one declaration (CMcaFile.hpp) and returns `CScnItemAnim*`. The fields holding its result are typed: CActParamHolder +0x04/+0x08/+0x54C, CMCrystalDispSub::field_04, CfObjectModel::field_0x9C, CfObjectMove::mField6D4/6D8 and CfResReloadImpl's view. CChainEffect's item is the real CfObjectEff (its +0x9C is the bound CfObjectModel).
- `CfObjectMove::mTarget[3]` is `cf::CActParamAnimGame*` (constructed as that type; +0xD0 is an embedded one). The views of it are folded onto the real class: CfMoveC4Obj, CfMoveEvt60 (C4 uses), CfObjectImplEneC4, CfObjectImplPcC4, CfObjectImplPc3F60, CtrlPlayerSub3F60, CfPlayerSub3F60, Sub3F60View (volatile dropped), ArtsSubObj, CArtsParamField3F60. Retail evidence made `CActParamAnim::field4AC` s32 and `CActParamAnimGame::field532` s16 (cmpwi/lha).
- Declarations unified: `setAnimCount(CActParamAnim*, u32)` (owner CActParamAnim.hpp), `copyVec3f(ml::CVec3*, const ml::CVec3*)`, `ScnRes_CopyEntryMid` returns void, and `ScnRes_VertRayForward_E398` takes u32 masks.
- Follow-up: CfGimmickWarp::doWarp still declares `ScnRes_VertRayForward_E398` locally as taking `ml::CVec3` by value (C++ linkage). Retail copy-constructs the probe vector (lfs/stfs) before passing its address. Every other caller passes a pointer with no copy, and no pointer-form source reproduces the copy (best is 99.24, slot order).
- Follow-up: CfMoveEvt60 is still used for the +0x98 model and mDriver->field_0x98, which is a model view rather than the anim target.

## DONE cp184 — nw4r mangled externs → real declarations
- `nw4r::ut::RomFont::GetRequireBufferSize` is declared static in `ut_RomFont.h`. CDeviceFontInfoRom calls it directly, and the premangled extern is gone.
- `g3d_scnmdl.h` now carries the full `ScnMdlExpand` class (Construct, ctor, virtuals, PushBack, mpScnMdl/mpNodeIDArray). `CScnItemModelNw4r::field_0x1480` is typed `ScnMdlExpand*`, and its Construct/PushBack/Remove/Destroy calls are member calls.
- Removed the unused `GetSoundCount` extern from CfSoundMan.hpp.
- Follow-up: the PackedFont ctor/dtor/Destroy calls (CDeviceFontInfoExt.cpp, CUICfManager.cpp) still use premangled externs. PackedFont is private to ut_PackedFont.cpp, and ut_ArchiveFontBase.cpp and ut_PackedFont.cpp each hold their own inconsistent ArchiveFontBase/ResFontBase definitions. This needs a shared nw4r ut header reconciliation first.

## DONE cp185 — ScnRes canonical API; getAnimChain/pushYawToLink members
- `CActParamAnim::getAnimChain()` and `cf::CActParamAnimGame::pushYawToLink()` are members (renamed in all regions). The free declarations in CModelDispEquip/CfObjectImplPc/CMenuArtsSelect are gone.
- `monolib/scn/ScnColi.hpp` is the one ScnRes API, typed with `ml::CVec3` and s32 query returns (retail callers use cmpwi). About 30 local copies were purged. ScnColi.cpp uses the real `ml::CVec3`: the fake local struct, the ML_ZERO alias and ScnResHead are gone. The entry head/mid are CVec3, so CopyEntryHead/Mid match through `*dst = entry.head`, and the thunks are real forwarding calls.
- Call sites now pass the args retail passes: CfResPcImpl Notify5Ptr (-8, 0), CfCamEvent_1 SegQuery mask 0x44a03, CScnMaruShadowNw4r and CScnEnvLgtCtrlResList VertRay floats, LODMemMan Notify2Word pointers.
- CActParamAnimGame +0x514/+0x520 are `ml::CVec3` (vec514/vec520). The CfPartyInfoOut, mlCVec3 and CActParamAnimGameBeObj views are gone.
- CfResPcImpl `.sdata2` is literal floats in source order, with no aggregate. Retail's trailing 0.0 word is alignment padding from the next TU's `.balign 8`, so the split end is now 0x80667a6c and lbl_eu_80667A68 has size 4 (data allowance 4).
- Follow-up: the CActParamAnimGame BD94CFn6/BE398Fn4 casts and the CfObjectImplMove BE398PtrF32 cast stay, because retail leaves f1/f2 unset at those calls (the callee reads stale FPRs). They need a source shape that leaves the FP args unset.
- Follow-up: the coli passes (segVolumePass/updownRayPass/scanVertQuery/launchRayScan) need CColiMoverState memberization and a shared header. The code_804BD8E8 table views (EntL/ScnEntryF/ScnWork/ScnEntryPtrs) should fold onto ScnResourceEntry.
- Follow-up: CfMoveVec3f, the CSuddenCommuActor PC-actor view (subField3F60), the CActParamAnimData3 word-copy views, and the CfResPcImpl RTTI sdata labels (lbl_eu_806624C0..D8).
- CfGimmickWarp probe copy stays at 99.24 (see cp183).

## DONE cp186 — CfObjEnumList filters are members
- The 18 scaffold `__ct__800Fxxxx` list operations are `cf::CfObjEnumList` members declared once in CfObjEnumList.hpp: filterOnScreen, filterLineOfSight, filterInRange, filterInSweep, filterBattleStatus(1/2 tags), filterActorStatus(1/2 kinds), filterValueBelow/AtLeast, filterValue2Below/AtLeast, filterNotTargeting, filterNotEngaged, filterHasRival, filterArtsGroup, filterArtsKind, removeMarked. They are named by behaviour because retail names are unknown, and renamed in all regions. The ~30 per-TU declarations with conflicting signatures are gone. Those conflicts had left filterOnScreen, filterInRange and filterInSweep unpaired (0%); they now pair at 72/83/78%.
- Call sites pass what retail passes: filterInSweep takes the position vec in r4 (CArtsParam and CBattleManager had dropped it). The position locals are `ml::CVec3` (CArtsParam vec70/sum, CtrlEnemy anchor/pos, CBattleManager idObj, CMiniMap, CActorParam, CUICfManager partyPos). `CfWalkerCore::mAC()` returns `ml::CVec3*`. CUICfManager's slot-0xAC callcast is now `party->CfObject_getPosVector()`.
- Follow-up: CfObjectSelectorObj still has its own `cf::CfObjEnumList` view (reslist<CfObjEnumItem*>) and `CfSelUnitList` (reslist<cf::CfObject*>, embedded at CfSelectorUnit+4). The real class should derive from reslist (same 0x20 prefix layout), with its hand-built ctor/vtable (`__ct__cf_CfObjEnumList`, lbl_eu_8052BD80) made a real ctor. Then CfSelectorUnit::mList becomes a real CfObjEnumList and the three `reinterpret_cast<cf::CfObjEnumList*>(&self->mList)` calls go away. CfSelectorUnit::w3050 is the CScn* passed to filterOnScreen.
- Follow-up: CfObjectEnumListApi.hpp's extern "C" entry points (startEnumObjects, getObjectIdAt, rebuildByDistanceCone, rebuildByDualCone, …) take `void*` lists and should become members the same way.

## DONE cp187 — CfObjEnumList API members; list/slot views folded
- startEnumObjects, appendEnumEntries, sortEntriesByDistance, rebuildByDistanceCone, rebuildByDualCone, getObjectIdAt (returns u32), getEntryAt (returns sObjInfo*) and getObjectAt are `cf::CfObjEnumList` members, renamed in all regions. CfObjectEnumListApi.hpp is deleted. About 90 per-TU `void*` declarations are gone. Call sites were remapped by register class, so the float args keep their FPR order.
- Folded onto the real class: the list views (ArtsEnumList, MiniMapEnumList, CAIEnumList, CAIEnumIter, CModelDispEnumList, CfEnumList90940 counts, CfEnumList/CfWalkEnumList count reads) and the slot views (ArtsEnumSlot, CAIEnumSlot, CModelDispSlot, CPSkillEnumListSlot), which become `sObjInfo`.
- `CMenuEnemyState::create` takes `u32 objectId` (the body already used it as an id); renamed.
- `CtrlPc_FindSyncSource` returns the u32 id.
- Follow-up: CfObjectSelectorObj's local `cf::CfObjEnumList` view now repeats the API member declarations (see cp186: fold the real class onto reslist). SelEnumSlotView in that TU is another sObjInfo view.
- Follow-up: the remaining count views (`(CfMoveEnumList*)`, `(cf::CVisionEnumList*)`, `(CfEnumList*)` `->count`) in CtrlEnemy, CVision, CfObjectImplMove and others can become `holder.get()->mPtrCount`. CEquipEnumListSlot, CItemBoxGrid and pluginUi slot views should become sObjInfo.

## DONE cp188 — enum-list count/slot views folded onto CfObjEnumList
- Count reads through view casts (`->count`/`field_620`) are `holder.get()->mPtrCount` in CfObjectImplWalker, CBattleManager, CVision, CfObjectImplMove, CSuddenCommu, pluginUi, CtrlEnemy, pluginBtl, CfObjectImplEne, CActorParam, code_80194310, CEquipChange and CPartyStateWin. The views are deleted: CfWalkEnumList, CVisionEnumList, CEnumList, CEquipEnumList, CPartyStateWinList, and the CfEnumList views in pluginUi and CfObjectImplEne.
- The slot views CEquipEnumListSlot, CPartyStateWinListSlot, CItemBoxGridEnumSlot and pluginUi CfEnumListItem are now `cf::CfObjEnumList::sObjInfo` (`slot->object`). The raw `+4` reads in CUICfManager and CModelDispMakeCrystal now read `slot->object`. There were no score changes.
- Open: `sObjInfo` +0x08..+0x10. CamMan_ProjectToScreen writes a view-space vec3 there, and filterOnScreen/rebuild read it as floats. appendEnumEntries copies it with lwz in the order +0x0C, +0x08, store, store, then +0x10, which is an aggregate copy. Every float-typed aggregate tried (nw4r VEC3, `_VEC3`, `Vec`, anonymous `{f32 x,y,z}`) copies with lfs/stfs (appendEnumEntries 97.6 → 68.5, filterOnScreen 72.0 → 75.1), so the u32 fields and the deferred-store locals stay for now. A non-float aggregate type (or the retail struct being copied whole elsewhere) is the next thing to try.
- Still views: CfWalkEnumItem (Walker:714 reads +0x08 as float; this waits on the +0x08 type), CfMoveEnumList (SelectorObj:481 findFirstCleanObjectId, CtrlRemote.hpp forward declaration), and CtrlPlayerObj's CfEnumList (base of CfListBig).

## DONE cp189 — CfObjEnumList::OBJ_LIST real (fixvector + QSort)

- New `kyoshin/util/fixvector.hpp` / `QSort.hpp`; `cf::CfObjEnumList::OBJ_LIST : fixvector<sObjInfo*,384>, QSort<sObjInfo*,float>`
  per retail RTTI (QSort subobject +0x604, own vptr +0x608, mReverse +0x60C). Snapshot blocks are the implicit
  copy ctor (`OBJ_LIST ctx = mObjList;`). Sort helpers are QSort members; `value()` moved to the CfObjectEnumList
  TU start (split moved one function in all regions). Real `CfObjEnumList()` ctor (86%; base stores still hand).
- sortEntriesByScreenX now has retail's nearest-to-centre rotation (83.09 → 84.10).
- Interim: CfObjectSelectorObj::create constructs its four lists with placement new on the local view
  (71.92 → 15.17: placement new adds null-guard + EH blocks). Comes back with the fold below.
- FOLLOW-UP (selector fold, needs the real reslist base first): retail RTTI string at the selector .data vtable
  (lbl_eu_8052BDD8 = {RTTI "cf::CfObjectSelectorObj", 0, __dt__}) is stored at block+0x60A0 / +0x910C, so the
  0x306C "CfSelectorUnit" IS `cf::CfObjectSelectorObj` (vptr + CfObjEnumList at +4 + request state). The 0xC188
  singleton block is a separate vptr-less class (two CfObjEnumList + two CfObjectSelectorObj); retail create is
  `new (MEM2) Block` with inline ctors (create has a 0x44 extab = member-ctor cleanup). setFloatPair/testFlagBit10/
  setTargetFlag*/setRequestParams/Selector_* take the block as `this`, so they belong to the block class.
  ~CfObjectSelectorObj at 0x800FE190 sits flush before the SelectorObj split: likely that TU's first function
  (check for a vptr store in its asm before moving the split). destroy inlines four full list teardowns, so
  ~CfObjEnumList must be implicit/inline, which needs `CfObjEnumList : reslist<cf::CfObject*>`.

## DONE cp190 — reslist<cf::CfObject*> real; selector fold (2026-12-13)
- `CfObjEnumList : reslist<cf::CfObject*>` (implicit dtors; weak copies land after CTaskGame Term per retail). Vtables/RTTI/ctor/dtor labels renamed to compiler names.
- `cf::CfObjectSelectorObj` (vptr + CfObjEnumList + request state, dtor first in its TU) and `cf::CfObjectSelectorData` (0xC188 singleton) are real classes; all `Selector_*` free functions are members (ReissueRequest takes no arg: retail never sets r4). create 15→100.
- CTaskGame slots typed `cf::CfObjEnumList* mEnumLists[4]`; allocEnumList/freeEnumList statics.
- code_800B06A4: all reslist members construct implicitly; FixStr<64> at 0xCB0 is a real member; 0xCA0-0xCAC are mem-initializers. UnkClass ctor 76→100.
- Decision (user-approved): retail UnkClass_805764CC ctor/dtor inline nothing, even reslist's in-class ctor/dtor (every other TU inlines them; -O4,s and out-of-line template members tested and rejected by neighbours; only -inline off reproduces). One `#pragma dont_inline` block covers the pair. Revisit if a real cause turns up.
- Open: `resetState` 99.16 — top-level mList1/mList2 destroyList inlined with r3/r4 swapped vs retail (inner lists match). Variants tried: clear()+tail, local pointer, global access, inline reset() helper, clearList decl order.
- Open: fold reslist<cf::TboxInfo> / reslist<cf::IFactoryEvent*> hand specializations into the real template (layouts fit: TboxInfo node item 0x1C).
- DONE (cp193): ColiQuerySegment is declared in CfObjEnumList.hpp (void*) and CfGeometry.cpp (ColiProbeObj*); the real def is CTaskColiManager.cpp (CTaskColiManager*, const Vec*) — sEneColiProbe is likely the CTaskColiManager; unify on that.
- DONE (cp191): remaining 0x90E4 views over Selector_GetInstance() (CfObj90E4, CfWalkGlobal, Fe68CView, CfCamEvent_1, CfMapMineManager, ocUnit, CfObjectImplPc, CfCam cfCam_getInt90E4) → `Selector_GetInstance()->mPrimary.mResult`.

## DONE cp191 — selector 0x90E4 views folded onto CfObjectSelectorData::mPrimary.mResult
- CfMapMineManager, ocUnit, CMenuEnemyState, CfObjectImplPc, CfObjectImplWalker, CfCamEvent_1, CtrlPc, CfObjectEnumList and CfCam read `Selector_GetInstance()->mPrimary.mResult`; view structs CfObj90E4, CfWalkGlobal, CfObjectImplPcFe68C, Fe68CView, CfObjAe80 removed. No score change.

## DONE cp192 — CfObjEnumList C-ABI helpers are members
- appendObjectById / findFirstCleanObjectId / findNextCleanObjectId / findPrevCleanObjectId / resortByActorValue / sortEntriesByScreenX → `cf::CfObjEnumList` members (renamed in all regions); the five scattered `void*` extern decls and CfGameManager's `#define appendObjectById` shim removed; callers use `holder.get()->…`.
- CfObjectImplPc::sweepMoveEffects passed `&holder` where retail calls `get()` first (99.21→99.58).
- DONE (cp194): `rebindHandler(void*)` (CfObjectImpl vtable +0x70) actually takes an object id (u32): every caller casts an id to `void*`. Retype across CfObjectImpl/Move/Walker/Pc and drop the casts.
- DONE (cp194): `aiDispatchAct` returns `void*` but its result is an object id (u32).

## reslist<cf::TboxInfo>/<cf::IFactoryEvent*> fold — investigated 2026-12-14, blocked
- Evidence: retail code_800B06A4 calls reslist members out-of-line from functions OUTSIDE the UnkClass ctor/dtor `dont_inline` block: iterator begin/end/++/* from buildSingleton, removeManagedObject, teardownGameMgr; `destroy` from rebuildTboxPool, teardownGameMgr. So the "retail un-inlines only the ctor/dtor pair" premise behind the pragma decision is too narrow.
- The hand iterator API (`iterator::begin(const reslist&)`, dst r3 / list r4) is just an out-of-line `reslist<T>::begin() const` returning by value; retail sizes (ctor 0x3C, base dtor 0xBC/0xB4, derived 0xC0/0xB8) fit the real template with in-class `_reslist_base` ctor/dtor.
- Tried: whole-unit `-inline off` (unit 221→214: FixStr/qsort/swap inlines that retail keeps break); reslist ctor/dtor/begin/end/iterator ++,* moved out-of-class in reslist.hpp (23 regressions in CBattleManager, CPartsChange, IResInfo, CViewRoot, CDeviceFileCri, CScnEnvLgtCtrlResList…, where retail inlines them). Both reverted.
- Open: find what suppresses reslist inlining in this TU only (candidates: the TU uses a different reslist header revision with out-of-class members; a file-scope `#pragma dont_inline` over a wider span than ctor/dtor). Folding without that cause would need more pragma blocks (counter rise), which needs user approval.

## DONE cp193 — CTaskColiManager public; sObjInfo screen position is ml::CVec3
- CTaskColiManager's class definition moved to `monolib/coli/CTaskColiManager.hpp` (CTTask members stay declared-only, so other TUs emit nothing). `sEneColiProbe` is `CTaskColiManager*`; the `ColiProbeObj` and `Unk65958Object` views are gone (reads are `mAabbMin[]` / `mHeap`). `ColiQuerySegment` is declared once with the real `(CTaskColiManager*, const Vec*, const Vec*, u32, int)` signature. CfCam's `cfCam_getActiveCam/getPlus60/getPlus6C` (which cast the manager to CfCamFollow) are now `cfCam_getColiManager/getColiAabbMin/getColiAabbMax` over the typed manager.
- `CfObjEnumList::sObjInfo` +0x08..0x13 is `ml::CVec3 mScreenPos` (CamMan_ProjectToScreen output; retail lfs). appendEnumEntries is a plain `mObjInfo[mObjInfoCount++] = *src` copy → 100. filterOnScreen 70→75, sortEntriesByScreenX 84→85. CfWalkEnumItem, CfMoveEnumList, CfEnumList, CfListBig views removed.
- Open: ColiWalkSegment / Coli_SweepSegNodes / ColiListAppend / Coli_ListRemoveNode / Coli_WalkQuery / Coli_WalkReport still have `void*` copies in CtrlMoveEne.hpp, CtrlAct.hpp, CtrlMovePC.cpp, CfGimmickLock.hpp, CfObjectMove.hpp, CActParamAnimGame.cpp. Unifying needs CColiQueryNode in a header and CfObjectMove's `_60C_region` typed as that node (the current CColiQueryNode layout reaches 0xB4 but the region is 0xA8, so the layout must be settled first).

## DONE cp194 — bound-actor ids are u32
- `rebindHandler` / `syncBattleRoster` (CfObjectImpl vtable +0x70/+0x84; Move, Walker, Pc, Ene) take `u32 id`; the Move sub-object's slot 0x4C/0x50 (`vfn13`/`vfn14`) return/take `u32`; `CCharVoiceMan_EnqueueRebindVoice(void*, u32, u32)`. Callers drop 11 `(void*)id` casts. Symbols renamed (FPv → FUl).
- The cmplw operand order that the Walker's `WalkEq` inline wrapper existed for comes from reading the bound id into a named local (`u32 bound = …m4C(); if (bound != id)`); the wrapper is removed and Move uses the same shape.
- `aiTargetQuery` / `aiQueryHandle` / `aiDispatchAct` return `u32` ids (no `(void*)`/`(uintptr_t)` round trips).
- 2026-12-14 addendum: retail calls `noopAnimVec3` (0x8004B788, a 4-byte `blr`, i.e. an out-of-line empty `ml::CVec3::CVec3()`) 61 times from exactly 8 TUs: code_800B06A4, CfCam, CPartsChange, CfGameManager, CActParamAnim, CMdlDynamics, CScnVirtualLight, code_804CC2B8. Likewise `ScnEnvLgt_noopF59C` is the element ctor code_804BD8E8's sinit passes to `__construct_array` for the 0x24-byte entry table. So some TUs see the CVec3 default ctor as non-inline. code_800B06A4 under `-inline off` without the pragma: 214 (vs 221); losses are clearFixStrBuf, copyObjVec724, insertSortTriple, probeReadyLists, selectSortEntries, the qsorts and the flattened `reslist<CfObject*>` ctor (retail inlines `_reslist_base()` into it). So the TU is not plain `-inline off`. Several of those retail "helpers" are probably out-of-line inline/template instances (`FixStr<64>::clear`, a swap, `reslist::empty`), so the inline set is selective. A Wii detour trace of one reslist call site is the next diagnostic.
- Also tried code_800B06A4 at `-O4,s -inline noauto` without the pragma: 157 (much worse). CScnItemPool shows the same family: out-of-line reslist iterator-sized helpers (`advanceIter` 0x10, `nodesNotEqual` 0x1C, `getHeadNode` 0x10, `getStartNode` 0xC, `copyNodePtr` 0xC) and a hand `reslist<CScnItem*>` specialization whose ctor/dtor are called, not inlined, with the base ctor inlined into them. The same root cause probably applies to both.

## DONE cp195
- code_804BD8E8 scn entry views folded onto ScnResourceEntry/ScnTriInfo; SDK PSMTXMultVec decl; code_800B06A4 inlining experiments (-inline off, -O4,s, out-of-line reslist) all rejected, logged above.

## DONE cp196 — MapFx_ResolveOwner typed; game-object list accessors are `reslist<cf::CfObject*>*`
- `MapFx_ResolveOwner` has one declaration (CfMapEffectManager.hpp) returning `cf::CfObjectActor*`; 33 duplicate `void*` decls removed. CfCam / CHelp_Talk voice-record views (CVoiceRec, CVoiceSub30) gone. SysWinLog_PollBattleEnd calls `CActorParam_getHitRate()` (the old cast hit the wrong slot).
- `include/kyoshin/ObjListAccess.hpp` declares getListB28 / getReslistB48/B68/B88/BC8/BE8/C08 once, as `reslist<cf::CfObject*>*` (factory-manager lists; items are the actors' CfObjectMove bases, hence `static_cast<cf::CfObjectActor*>(item)` = retail's `obj ? obj-0x3E9C : 0`). Per-file list/node views removed: CfGimmickList(+Node), CfGimmickObjectList, CfGimmickListNodeRoot, OrderGimmickList, CErrMesList, CErrMesRecord, CErrMesEnemyObj, CChainGimmickList, Func800B6BECList, CfDropList, CVoiceListNode/CVoiceManager (HP, BATTLE_END_SP), CSysWinActorList, CHelp_EnemyList, pluginVoice views.
- Decision (retail-faithful, evidence-driven): `reslist::iterator` loops match retail in small functions (CHelp_EnemyCount/EnemyEnable, pluginVoice, CUIErrMesWin::Win_ClearAllLists, SysWinLog_CheckOpenGate) but in larger functions the by-value iterator temporaries shift vreg numbering (GimObjDriveSpawnEffects 100→99.50, CChain::ScanGimmickArts 100→99.26, CfGimmickLock_MarkSlots, func_80086B5C, CVS_THREAD_HP). Hoisting `end` or declaring the iterator outside doesn't help; a walk over the real `_reslist_node<cf::CfObject*>` (`mStartNodePtr` / `mNext` / `mItem`) reproduces retail exactly, so those sites use the node walk. Open: retail's reslist iterator may be implemented differently (fewer temporaries); revisit with a Wii detour trace of a matching iterator site vs a node-walk site.
- CVS_THREAD_HP / BATTLE_END_SP keep the in-place `handle = (CVoiceHandle*)item; if (handle) handle -= 0x3E9C` bias: `static_cast<CfObjectActor*>` changes the auto-inline cost and HpVoice_PickIdleVoice gets inlined into playChange (19%). Fold when CVoiceHandle becomes CfObjectActor.
- Open (views of CfObjectActor still to fold): CScenarioLogOwner, CVoiceHandle, CfPlayerBase/CfPlayerSpot, CfGimmickLockPlayer, CUIBattleActor, GimmickHandleData, CErrMes{Owner,ObjView,VoiceHandle}. CfGimmickSaveOff's IUnkVt110/SaveOffPoke84 is really `CfObject_getCurrentTarget()` (+0x110) returning an object whose +0x84 is a CtrlMoveEne; fold with the target type. Pass-1 view casts remain in CFloorMap/CMiniMap/CMenuSymbolMark (BC8/B68), CChainEffect (`(CChainManager*)getReslistBE8()`), and code_800B06A4 internals (F8C0ListSource, listReady45A0).

## DONE cp197

- CUIErrMesWin: CErrMesOwner/ObjView/VoiceHandle/Actor15E4/D80/VoiceRecord/GimmickSub/GimmickRecord/EnemyRec views folded into `cf::CfObjectActor` (5 renames); CVoiceOwnerIntf removed; CActorParam `unk15E4` is s32.
- CfObjectMove `_6D0` is `u16 mGroupId`; CfPlayerSpot/Head/Base and CfGimmickLockPlayer views removed (getPlayer(0) → CfObjectMove); code_802B8A3C views removed (CBattleManager `unk20C8`, `mActorList3` node count).
- CAIAction trailer is a real `CAIActionSlot` (CChainTimer `trailer.unk10`, readActionScale `trailer.unk18`; CfActorField3E74 view removed).
- Scenario log: CScenarioLogOwner/Sub/Inner, CSysWinDevice, CScenarioFlagObj and csysWinCall* helpers removed; owners are `cf::CfObjectActor*`, devices `cf::CActorParam*` (6 renames). CScenarioLogArg2 (BattleMoveData view) and CSysWinDevEntry (battle-params view) remain open.

## DONE cp198

- CfObject vtable slot 0x160 is `virtual int CfObject_checkSubReady()` with no arguments. Evidence: no retail caller sets r4 before the call (CMiniMap, CMenuSymbolMark::SymMark_Refresh, CtrlNpc::updateAction, CfObjectEff's own double call). The old `(const ml::CVec3* vec = nullptr)` signature was invented and cost a `li r4,0` at every site. Both bodies ignore the argument. Renames: `CfObject_UnkVirtualFunc68__Q22cf1{1CfObjectEff,3CfObjectModel}FPCQ22ml5CVec3` → `CfObject_checkSubReady__…Fv`. CfGimmick's CfObjectCheck0View is removed. One new ✓ (CfObjectEff UnkVirtualFunc4); gains in CtrlNpc, CMenuSymbolMark, CfObjectMove, CFloorMap and CREvtModelMap.
- `CfObjectNpc::getIconType` returns `int`: retail callers compare the full word (no clrlwi).
- CMiniMap MiniMapObj/MiniMapList, CFloorMap CFloorMapObj/List/Node, and CMenuSymbolMark CfObjList/CfActorFields are folded into `reslist<cf::CfObject*>` node walks plus real members: unk64, field_0x74, unk8C_3, `CfObjectColl::mFlag91` (marker kind), `CfObjectNpc::getIconType` (slot 0x228). `prepareReslistArg(int id)` / `prepareReslistC28()` are declared once, in ObjListAccess.hpp. `fillReslistC28(UnkClass_805764CC*, int id)` (renamed from the placeholder `…Pv`; the old mangling was repo-chosen, not retail evidence; score unchanged at 80.89). The +0x91 kind byte is cast through `CfObjectColl::mFlag91`, but CfObjectPoint.cpp's matched local class puts mFlag90/91 on CfObjectPoint; retarget those casts when the duplicate CfObjectPoint is unified.
- MiniMapRebuildGimmickPanes: the old view added 0x3E9C to `getPlayer(0)` (already a CfObjectMove*), so it read the wrong address. Retail calls slot 0xAC directly on the returned pointer.
- CfGimmickSaveOff and CfGimmickLock: IUnkVt110/SaveOffPoke84 are replaced by `CfObject_getCurrentTarget()` + `cf::CtrlEnemy::mSub84` (the CtrlMoveEne sub-object). Still open: CtrlEnemy::mSub84 should be a real `CtrlMoveEne` member (blocked: the free-function owner ctor), and `CfObject_getCurrentTarget` should get a real return type.
- Still open: CfObjectPoint is defined twice (CfObjectColl.hpp has `isCollEnabled` non-virtual; CfObjectPoint.cpp has a local virtual copy). CScenarioLogArg2 / CSysWinDevEntry stay views until the CBattleManager move structs (BattleMoveData, E2A9C_BattleMoveData) are unified.

## DONE cp199

- CVoiceHandle (CVS_THREAD.hpp), CVoiceHandleState and CVoiceHandleFlags (HP/EHP) are folded into `cf::CfObjectActor`, along with the UnkTarget/UnkTargetInner chain (`mTarget[0]->owner08->field18`). Field mapping: 0x3F00 → `unk64`, 0x3374 → `unk3374`, 0x3F28 → `unk8C_3`, 0x3F08 → `field_0x6C`.
- The voice-thread API "voice" pointer is a `cf::CfObjectMove*`, not a CCharVoice. Every use goes through CfObject/CfObjectMove members (`requestVoice`, `checkSubCounter`, `releaseVoiceHandle`); the real 0x40-byte CCharVoice is the sub-object at +0x28 (`__ct__Q22cf10CCharVoiceFv(s + 0x28)`, `stopVoiceB`). Retyped: `CVS_THREAD::mTarget`, `DetachThreadVoice`, `PlayVoice`, `TryRequestVoice`, `RequestVoicePlayback`, `CCharVoiceMan_ForwardNodeCall`, `func_802A3D54`. 52 renames (`12CVoiceHandle` → `Q22cf13CfObjectActor`, `PQ22cf10CCharVoice` → `PQ22cf12CfObjectMove`, `17CVoiceHandleState` → actor).
- The hand-expanded null-guarded bias (`v = (CCharVoice*)h; if (h) v = &h->voice;`, 82 sites) is now the implicit upcast `cf::CfObjectMove* v = h;`. It produces identical code and gained CVS_THREAD_BATTLE_BEGIN::create (✓) and BATTLE_END_SP::create. The unconditional `&h->voice` arguments are `&static_cast<cf::CfObjectMove&>(*h)`. Redundant `((cf::CActorParam*)h)->` casts on actors were dropped (67).
- Cast-semantics hazard, verified: once the handle is a real class, a C-style cast between CfObject/CfObjectMove/CfObjectActor adjusts by ±0x3E9C. Sites that combined such a cast with a manual `- 0x3E9C` were collapsed into one `static_cast` (BATTLE_MAIN/END_SP/SUDDEN/CHAIN). CVS_THREAD_HP keeps the in-place bias, now spelled `reinterpret_cast` + `- 0x3E9C`, because the static_cast form still makes HpVoice_PickIdleVoice auto-inline into playChange (100 → 19).
- CCharVoiceMan.cpp still treats the actor as incomplete. Including CfObjectActor.hpp there triggers MWCC 10197 on the conflicting `IdTable_GetSum` declarations (CAIAction.hpp `int(void*,int,void*)` vs CfObjectImplPc.hpp `bool(void*,s32,s32*)`; the definition in code_8025FB10 is `bool(CUnkObj8025FB10*, int, s32*)`). Its `player` locals stay Move-typed with the manual bias until that declaration is unified.
- Open: CChainFlag (CChainActorList.hpp) is another 0x3F00 view of the actor; CVoiceActorState / CfObjectImplPc18 / CVoiceSrcNode views in CCharVoiceMan.

## DONE cp200

- `fillReslistC28(UnkClass_805764CC*, int id)` (see cp198).
- Status table: `CUnkObj8025FB10` is `cf::CActorParamSkillTable` (the +0x15E0 / char-entry +0x3534 table that `CActorParam_getStatusTable()` returns). The class is defined in code_8025FB10.cpp, and the `UnkClass_CActorParam15E0` alias is removed. 3 renames (`IdTable_{SumValues,MaxValueC,MaxValue10}__FP15CUnkObj8025FB10i` → `…FPQ22cf22CActorParamStatusTablei`).
- `IdTable_GetSum` / `GetSumMax` / `QuerySumFloat` / `QuerySumMaxFloat` are declared once, in code_8025FB10.hpp, as `extern "C" bool (cf::CActorParamSkillTable*, int, s32*…)`; 14 conflicting `int(void*, …)` / `u32*` copies are removed. Callers drop their `(void*)` / `(s32*)&` casts. The out-locals are `s32`, and the int/u32→s32 retype was codegen-neutral everywhere except one place: SuddenCommuTallyParty converts the sum to float unsigned (retail loads only the unsigned 0x4330 magic in that function), so it is spelled `(f32)(u32)stat`. The view accessors `CfObjectImplPc18::vf290` and `CfWalkPlayerRec::CActorParam_getStatusTable` return the real type.
- `calcBattleDamage` in CfObjectImplPc.hpp now matches the definition (`float(void*, void*, void*)`); the old `void(int, void*, int)` copy blocked including CfObjectActor.hpp.
- CCharVoiceMan: CVoiceActorState / CVoiceActorBase / CVoiceF3F60* are folded into `cf::CfObjectActor`. Slot mapping: v130 → `CActorParam_UnkVirtualFunc39`, v108 → `getActorLevel`, v2BC → `isBattleLocked`, move sf4C → `CObjectParam_getSelfObjectId`. The `&actor->moveBase` guarded compare is the implicit upcast, and player lookups are `static_cast<cf::CfObjectActor*>(getPlayer(0))`. `CharVoiceMan_TryPlayCharVoice` is a CfObjectActor member (1 rename). CHelpManager's `updateBattleHelpState` takes the actor.
- Open: `getCfObjectPc` is still declared as returning `CfObjectImplPc18*` in CfObjectImplPc.hpp, which conflicts with the real `cf::CfObjectPc*` (CfObjectObj.hpp). Folding CfObjectImplPc18 (45 uses in CfObjectImplPc.cpp) unblocks the last view in CCharVoiceMan (the `br->field_3ED4` = `mSubObj38->hasAnyFlags(0x800)` gate). CCharVoiceMan's `void*`-param helpers (`…__FPvPv`: PushChainVoiceNode, EnqueueCtrlActVoiceA/B/C, EnqueueGaugeResultVoice, EnqueueFreqAndLevelVoice, EnqueuePcActionVoice) take actors, but their mangled names are repo-chosen. Char-entry `+0x3534` casts (CArtsInfo, CItemBox*, CQuestWindow, CModelDispMakeCrystal, CfMapMineManager, CMenuLandTelop, CtrlObjectParam) should become a status-table member of the char record.

## DONE cp201

- One status-table class. `CPcKizunagramBig`, `CUnk8025FB10`, `CUnkItem8025FB10` and `CUnkGroup8025FB10` were all the same 0x8A0-byte chart. They are now `cf::CActorParamSkillTable` in the new `cf/object/CActorParamSkillTable.hpp`: 11 `CActorSkillSlot` (5 link + 6 char) + `field_0x86C` + `idBits[5]` + `field_0x884` + `data888[5]` + `field_0x89C`. 9 renames (`16CPcKizunagramBig` / `12CUnk8025FB10` → `Q22cf22CActorParamStatusTable`).
- `CtrlObjectParamEntry` embeds it as `mSkillTable` at 0x3534. This replaces `artsGroups[11]` / `field_3DA0` / `artsCostCaps` / `field_3DD0`, and CtrlObjectParamArtsGroup(Slot) is removed.
- CPassiveSkill views removed: CPSkillCharState / CPSkillRecord / CPSkillSlot / CPSkillLearnRecord → the status table / `CActorSkillSlot` / `CActorSkillEntry`. Gains: updateLearnGrid +0.4, loadSkillData +1.4.
- `CtrlObjectParam_GetCharEntry` returns `cf::CtrlObjectParamEntry*` (C linkage, so the symbol is unchanged). 43 redundant entry casts were dropped. pluginCfs reads `field_00[6]`; CfCmd_PartyRebuild uses `data->mParam`.
- `Counter_TestBit` (C linkage) takes `cf::CActorParamSkillTable*`. Changes:
  - 7 duplicate `void*` declarations were removed, along with the unused C++-linkage copy in `code_8025FB10_TestBit.hpp` (file deleted).
  - Every char-entry `+0x3534` byte cast is now `&CtrlObjectParam_GetCharEntry(i)->mSkillTable`: CArtsInfo, CItemBox{Line,Grid,Info}, CEquipItemBox, CQuestWindow, CModelDispMakeCrystal, CfMapMineManager, CMenuLandTelop, CfObjectImplWalker, CtrlObjectParam.
  - `CItemBoxCharEntry::counterArea` is now a typed `mSkillTable`.
  - The CVision view `vf290` returns the table.
- Still open:
  - Fold the CItemBoxCharEntry view (~150 uses) into `cf::CtrlObjectParamEntry`. It needs `mBdatTable`/`mBdatRow`/`mArtRows` mapped onto `field_00[]` and `equipArts`.
  - Fold CfGameManager's `UnkClass_8009EC9C` (char-entry view; `itemCounts_0x3534` is the status table).
  - Fold `CtrlObjectParamArtsSlotOwner`.
  - code_8028130C's CSysWinCharSlot loop (`treeSlots` free-entry scan).
  - The CfGameManager `cleanupPlayerEffectList` one-arg Counter_TestBit call (DEBT).

## DONE cp202

- `cf::CtrlObjectParamEntry` is now the only char-entry type.
  - Header layout is `u16 field_00` (character/row type id) + `u16 field_02[6]` (per-equip-slot bdat row ids) + `u16 field_0E[6]` (equip ids), replacing `u16 field_00[7]` + `s16 field_0E[6]`. Evidence: `func_8009E120` and `getBdatEntryIndex` index a u16 table at +2 with the raw slot. `resolveWpnTok(+0x18)` needs a `u16` load: the s16 form regressed lookupPackedToken / syncBdatDataCache / getBdatEntryColumn.
  - `func_8009E120` takes `(entry, u16 slot)`, declared once in CtrlObjectParamSymbols.hpp. Its u32 slot form cost getBdatEntryColumn a clrlwi.
- Views folded into the entry:
  - CItemBoxCharEntry `slotIds`/`mParam`/`counterArea` (~150 uses → `shortArr`/`mParam`/`mSkillTable`).
  - `CtrlObjectParamData` (setArgType2/3/5, getShortAt1C are entry members).
  - CtrlObjectParamActorOwner / ArtsSlotOwner / U16RowTable / EquipRow / RowView.
  - CfResPcCharData.
  - CfGameManager `UnkClass_8009EC9C` and `UnkF044Data`: `getItemSlotCount` reads `mSkillTable.data888`, and the x==8 branch is `obj->mSkillTable.SetActiveSlot(obj3->mSkillTable.field_0x89C)`.
  - 8 renames (`setArgType2/3`, `getShortAt1C`, `ActivateActorOwner`, `WriteU16RowEntry`, `RemoveEquipSlotEntry`).
- The equip-slot value is an `s32` item index (stored as s16; -1 clears), not a pointer.
  - `CtrlObjectParam_WriteEquipSlotValue(entry, u32, s32)` is declared once, and so are `SetEquipSlot0/1/4/5(entry, s32)`. `setArgType2/3` mangle as `Fl` (2 renames). The 4 header-local `(void*, int)` copies are removed.
  - WriteEquipSlotValue 82.70 → 85.28.
  - `CtrlObjectParam_RecollectArtsRows(entry)` is declared once.
- Still open:
  - The 0x49-stride arts-row area at +0xE8 (`equipArts`). Menus read `{u8 level, u8 flags}` pairs at `0xE8 + row*0x49 + 2*idx` (CItemBoxCharEntry `mArtRows`, 5 sites). CtrlObjectParam's row copy moves u16 at `+0xE8+2k` and u8 at `+0x119+k`, which does not fit a plain `pair[36] + tail` row. The layout stays unresolved, so `mArtRows` and the `reinterpret_cast<u8*>(&equipArts)` row bases (CHelp_LearnArts, ClaimArtsSlotRow) remain.
  - pluginCfs still uses an `int*` char-entry view (`&charData[7]` = shortArr); its local `CtrlObjectParam_ResolveEquipItem(int*, int)` conflicts with the `u8*(s16*, u32)` definition.
  - `CtrlObjectParam_GetCurrentRowKey(void*)` callers hold views (CfObjectPcArtsData, SArtsManagerRoot).

## DONE cp203

- The arts-row area at entry +0xE8 is `cf::CtrlObjectParamArtsRow artsRows[2]`. Each 0x49-byte row holds:
  - `CtrlObjectParamArtsState arts[24]`: `{u8 mLevel, u8 mFlags}` per pc_arts idx.
  - `u8 dirty` at +0x30.
  - `u8 palette[3][8]` at +0x31.
- Evidence for the layout:
  - ClaimArtsSlotRow writes `palette[flag][elem]`, `dirty` and `palette[0][7]` at 100%.
  - ResTbox_SetCellBit80/40 address `rows + row*73 + page*16 + art*2` (100% with `&rows[row].arts[page * 8] + art`).
  - WriteEquipSlotValue's weapon-type copy moves `arts[k]` (halfword) and `palette[0][k]`, which resolves the cp202 "u16 at +0xE8 / u8 at +0x119" puzzle.
- `arts` stays flat `[24]` because most readers index it by pc_arts idx (menus, IsCellBitSet). A 2D `[3][8]` form also matches the setters.
- Retail moves an arts state as one `lhz`/`sth`. A byte-aligned struct copy emits two `lbz`/`stb`, so the WriteEquipSlotValue copy and two menu readers keep a `u16` load of the state pair.
- Views folded into the typed row:
  - CItemBoxCharEntry / CItemBoxArtRow / CItemBoxArtSlot (CItemBoxInfo.hpp) are removed; the 5 menu sites and FormatKindDName (→ ✓) use `lookup->artsRows[row].arts[idx]`.
  - SArtsManagerRoot / SArtsSubDElem (CMenuArtsSet.hpp) are removed; the code_80231950 arts menu uses the entry, `artsRows`, `palette[sel][i]` and `dirty`.
  - pluginBtl `BtlCharCellView` is removed.
  - CHelp_LearnArts and LearnArtsSlots use the typed row.
- `ResTbox_IsCellBitSet/SetCellBit80/SetCellBit40` take `cf::CtrlObjectParamArtsRow*` and are declared once in CtrlObjectParam.hpp; the 4 local copies are removed. This needed 2 renames (IsCellBitSet, ArtsElem_setDataByte).
- Still open:
  - pluginCfs `int*` entry view / ResolveEquipItem declaration.
  - CfObjectPcArtsData view (GetCurrentRowKey still takes `void*`).
  - code_8028130C treeSlots scan.
  - CfGameManager one-arg Counter_TestBit DEBT.
  - SysWinLog_ScanGrid takes `u8*` of the arts rows.

## DONE cp204

- Equip block at entry +0x1C is `cf::CtrlObjectParamEquipStats equip`:
  - Layout: `s16 items[6]` followed by `CtrlObjectParamArtsBlock stats[6]`. It replaces the separate `shortArr[6]` and `stats[6]` fields.
  - The three functions that address it are now members (4 renames):
    - `getItem(idx)` (was CtrlObjectParam_ResolveEquipItem). It returns `CItemData*`, and the pluginCfs `int*` decl is gone.
    - `getStats(index)` (was GetArtsStatsRow).
    - `refresh(index, entry)` (was RefreshEquipSlotBlock(s16*, u32, void*), 67.23 → 71.77). Its third argument is the owning entry, not a u16 view.
  - Retail decides it: `refresh` reads `entry->field_00` and `field_02[index]` through the third argument and `items`/`stats` through the first. `getItem` is called on `&entry->equip`.
- CfGameManager "loadBdatGroupData" (us-8007F88C):
  - It was never a CfGameManager member. resetItemGroupState calls it with (entry, i), and the body is a tail call `addi r3,r3,0x1c; b getItem`.
  - It is now the free `CItemData* loadBdatGroupData(cf::CtrlObjectParamEntry*, u32)`. The hand-mangled extern "C" decl and the 1-arg ResolveEquipItem decl are removed (1 rename).
- Removed views: `CActorParam174Arg`, `CfObjectPcArtsData`, `UnkStruct_8009D7E4_Ret`. CItem refreshSlots/rebuildBoxTables, CfObjectPc and CActorParam use `cf::CtrlObjectParamEntry*`.
- `CActorParam_updateTick` is declared once as `(cf::CActorParam*, int, f32)`. The CfObjectPc/CfObjectEne/code_800B06A4 callers pass the actor first.
- Eight free `CtrlObjectParam_X(entry, …)` functions are now `cf::CtrlObjectParamEntry` members, which removes the 13 local `u8*`/`void*` copies of their declarations (8 renames):
  - `refreshCharEntry`, `initArtsSlotSet`, `raiseArtsLevelBy`, `syncParamFromActorEx`, `learnArtsSlots`, `claimArtsSlotRow`, `bumpArtsCounter`, `reapplyArtsSet`.
  - `learnArtsSlots` returns `int`: CfObjectPc::resetArtsState returns it without `clrlwi`, and a `u8` return regressed that function to 90%.
  - CItemBoxGrid DispatchSubmenuConfirm's `rec` is `&save->artsRows[cnt].arts[tbl]` (73.89 → 74.07).
- Still open:
  - CfNandManager `CfNandWorkEntrySrc`/`Dst` are byte views of the 0x3DD4 entry (save pack/unpack). The refreshCharEntry call casts `src` to the entry until the views are folded.
  - Remaining pseudo-members on the entry: SyncParamFromActor(void*), GetArtsDataWord(void*), RampEntryArtsLevel, ApplyArtsRankUp, WriteArtsCounter, ActivateCharRow, GetCurrentRowKey(void*) (33 callers).
  - code_8028130C treeSlots scan; CfGameManager Counter_TestBit DEBT; SysWinLog_ScanGrid `u8*`.

## DONE cp205

- Six more entry pseudo-members are now `cf::CtrlObjectParamEntry` members (6 renames): `activateCharRow`, `getArtsDataWord`, `rampArtsLevel`, `syncParamFromActor`, `applyArtsRankUp`, `writeArtsCounter`.
  - Their definitions took `void*` and cast to the entry on the first line.
  - 15 local `void*`/`u32` declarations across menus, CfGameManager, CfNandManager, CUICfManager, CQuestWindow and CMenuLandTelop are removed. The callers hold typed entries (CUICfManager `r` and CfNandManager `charEntry` were `void*`/`u32`).
  - applyArtsRankUp's `view = this` alias and its "explicit copies" of the arguments were neutral (91.02 with or without them), so both are removed.
- Regain items (−0.05 applyArtsRankUp, −0.06 rampArtsLevel):
  - An old-vs-new object diff shows only callee-saved renumbering, in functions whose frames were already wrong (−128 vs −144/−176).
  - The member form gives retail's relative register order:
    - applyArtsRankUp: b > self > value > a.
    - rampArtsLevel: self < val.
  - The old free form put self at the top. Regain these with the frame residual.
- CItemBoxGrid::UnequipPartyItem (98.57 → 99.09) had the wrong control flow:
  - Retail's category-3 arm jumps straight to the epilogue once an item is cleared (`b +0x31C`) and continues otherwise.
  - The param sync and camera pass belong only to the equipment arm.
  - The old source ran them after both arms. It passed a stale `int found` as the entry, relying on MWCC giving `obj` and `found` the same register.
  - `found` is now scoped to the category-3 arm, and the sync uses `obj`.
- `CtrlObjectParam_GetCurrentRowKey(void*)` is `CtrlObjectParamEntry::getCurrentRowKey()` (1 rename, 33 callers):
  - CArtsBookItem::Rebuild uses `&charData->artsRows[key].arts[slot]` instead of `u8* + 0xE8 + key*0x49`.
  - CMenuGameClear uses `artsRow->arts[i].mFlags`.
  - CAIAction uses `ch->field_02[4]` instead of `*(u16*)(ch + 0xA)`.
- `cf::CtrlObjectParamInit` (6 s16 + 192-byte blob) was a second view of the 0xCC equip block. `CtrlObjectParam_InitEquipSlots` is `CtrlObjectParamEquipStats::init()` (1 rename, 100%).
  - Retail tail-calls memset (`b`). That makes it a plain member init function, not a constructor, because an MWCC ctor would have to return `this`.
  - CMenuGameClear `mParams[14]` is `cf::CtrlObjectParamEquipStats`. Its ctor loop calls `p->init()`.
  - The clear-save snapshot/restore copies `entry->field_02` and `&entry->equip` instead of `u8* + 2` / `+ 0x1C`.
  - The `CtrlObjectParamInit.hpp` compat header is removed.
- Still open:
  - CfNandManager `CfNandWorkEntrySrc`/`Dst` entry views (save pack/unpack).
  - CActorParamArtsRow vs CtrlObjectParamArtsBlock (sign differences).
  - B83ACCharObj (code_800B06A4).
  - code_8028130C treeSlots scan; CfGameManager Counter_TestBit DEBT; SysWinLog_ScanGrid `u8*`.

## DONE cp206

- `cf::CActorParamArtsRow` was a view of `CtrlObjectParamArtsBlock`, and is now removed. CActorParam_applyArtsStats takes `equip.getStats(i)` directly.
  - The two types disagreed on signedness at +0x12/+0x16/+0x18. Retail settles it: `lha` in the stat adds, `lhz` only where the value is scaled as u16. The block fields are now s16, and the scaling sites keep their explicit `(u16)`.
  - An all-u16 variant scored 83.64 instead of 83.21, but it used the wrong loads, so it was rejected.
- 11 more entry free functions are `CtrlObjectParamEntry` members (13 renames):
  - `removeEquipSlot`, `writeEquipSlot`, `refreshArtsStatus`, `setEquipSlot0..5`, `setSlotRowId`, `runPartyArtsFlow`, `recollectArtsRows`, `getRowColumnByte`.
  - `setArgType2/3` are renamed to `setEquipSlot2/3`.
  - `setArgType5` was an unlinked duplicate of SetEquipSlot5 and is removed.
  - The `UnkStruct_8009EC9C_Ret` view in CBattleManagerImports is removed.
  - runPartyArtsFlow callers keep a typed entry local. Retail fetches the entry before evaluating the arguments, so an inline `GetCharEntry(i)->run(...)` lost 2% in spreadChainArtsHits.
- Party slot table: `CtrlObjectParamSlots` is the real 0x64 block at work+0x1F98.
  - Layout: `u8 field_00`, then a 0x30 `CtrlObjectParamPartyIds ids` {arr1[3] battle, arr2[6] reserve, arr3[3]}, then `field_34[12]`.
  - Evidence for the 0x30 sub-struct: three by-value 12-word copies from +4 (CMenuBattlePlayerState, CItemBoxInfo ×2). pluginCfs also stores arr3 at +0x28/+0x2C/+0x30.
  - `CtrlObjectParamSwap` and `CtrlObjectParamClear` were views of the same block and are removed. `clearStruct` had no symbol (an unlinked duplicate of InitItemSlotArea) and is removed too.
  - The 11 free slot helpers are members (12 renames): `swapValues(u8,u8)`, `swapEntries`, `hasValue`, `bool findTypeIndex`, `validate`, `moveToHead`, `insertEntry`, `insertValue`, `clearValue`, `clear`, `compact`.
    - insertEntry 71→100, hasValue 94→100.
    - The parameter types come from the callers: CPartyState's u8 argument conversion happens at the call (the old fn-pointer cast spelled `(int*, u8, u8)`), and CfGameManager tests `findTypeIndex` as a bool without normalizing.
  - `CtrlObjectParam_GetSlotTableBase` returns `cf::CtrlObjectParamSlots*`.
  - `UnkClass_8009ECB0` (CfGameManager/pluginCfs) and the `int*` indexing sites are folded. That covers CUIBattleManager, CBattleManager, CChainActorPc, CChainTimer, CMenuArtsSelect, CMenuBattlePlayerState, CMenuKizunaTalk, CVision, CfGimmickObject and CTaskGameCf.
  - The CfGameManager `#define CtrlObjectParam_FindSlotTypeIndex` hack and its local decls are removed.
  - `getField04Ptr` was a CfGameManager "member" only ever called with the slot block as `this` (via a hand-mangled extern). It is now the free `getPartyIdList(CtrlObjectParamSlots*)`.
  - Regain items, both address-recompute residuals:
    - `__ct__8009D604` −0.15: retail passes the slots_58 end pointer to clear(); `work->party.clear()` recomputes `&party`.
    - AvgPartyArtsLevel −0.16.
- Still open:
  - The remaining GetSlotTableBase views: CItemBoxInfo `PartyData`/D8E copy loop, code_80135FDC `ListData`, CfMapMineManager, CfObjectImplWalker, CMenuEnemyState, CItemBoxGrid, code_800B06A4, code_8018F8D8 `PartySlotList`, CtrlMovePC `CfPartyList`.
  - CfNandManager entry views; B83ACCharObj; code_8028130C treeSlots; Counter_TestBit DEBT; SysWinLog_ScanGrid.

## DONE cp207 (2026-12-14)
- partyslots2: remaining CtrlObjectParamSlots views folded onto `ids.arr1/arr2` (CItemBoxGrid, CItemBoxInfo, code_80135FDC, CfMapMineManager, CfObjectImplWalker, CtrlMovePC, code_8018F8D8, CMenuEnemyState, code_800B06A4).
- artsfns: AvgPartyArtsLevel takes `int charId` (83.81 -> 97.27); RampArtsStatStep is a CtrlObjectParamEntry member; WriteArtsSlotIn scans the 8 dest slots then the first empty one, with `sum > cap ? cap : sum` clamp (64.66 -> 90.98).
- battlestate: CBattleState real layout (`unk4/unk6`, `CBattleStateEntryList mStatus` (0x68 entries, memset ctor), `CBattleStateArtsTable unk152C`); retail copy-constructs and reassigns the base in CopyCharRow (32.50 -> ✓). The split pad members (unk8, mFlags1E, ...) are gone.
- CfActorAccessors had no real owner, so it was dissolved (the user refused a view_struct allowance) and each accessor went to its retail owner by register evidence:
  - SetFlag400/TestFlag400/TestFlag8 and CheckNameEntry's 4th arg are on CfPartsElem4C (same r16 as ReseedElemTimer; field_1E).
  - GetField94/GetField9E/SetField8C are on cf::CPartsChangeWorkSlot (FindActorById/InitActorTable results).
  - GetField60C is on cf::CfObjectMove (addi r3,r17,0x3e9c).
  - GetField30 is on the collision node.
- `CColiNode804B09C8` (0xB4, ctor ColiNodeInit, dtor __dt__804B095C) moved to `monolib/coli/CColiNode804B09C8.hpp`. It is embedded as `CfObjectMove::mColi` (+0x60C; this replaces the `_60C_region`/mField63C..6BE pads) and as CfGimmickLock subA/subB (CfGimmickLockSub folded), and it is used in CfResReloadParent. PcExt60CView was removed.
- Regain item: SetupDetail 85.21 -> 85.15 (party-ids fold in CItemBoxInfo).
- Still open: the CfEnumActorView `field_60C` overlay in CfObjectEnumList (should be the CfObjectMove node).

## DONE cp208 (2026-12-14)
- FindCharByItemInst walks `work->party.ids.arr1` (9 ids, arr1+arr2) instead of a `u8*` +0x1F9C walk (94.38 -> 94.58). The residual is offset-vs-pointer induction (retail keeps base+`i*4` in lwzx).
- SysWinLog_ScanGrid takes `cf::CtrlObjectParamArtsRow*` (arts[].mLevel walk, still ✓). SysWinLog_ScanSegmentSlots takes `cf::CActorParamSkillTable*` (linkedSlots / entries[1].field04, ✓).
- SysWinLog_SweepSlotPressure uses `mSkillTable.treeSlots` + the inline `CActorSkillSlot::FindFreeEntry()` (93.15 -> ✓). CSysWinCharSlot was removed.
- LookupItemBdatCol: it is the ItemImpl vtable slot 0x28 (an inline virtual emitted in CtrlObjectParam by first use). Fixing it is part of the CItem ItemImpl virtual recovery (the vtables still name free functions), so it is queued there.
- Next: the CfObjectEnumList fake-actor classes (CfEnumActor/CfEnumActorView/ValueView/SubObj views → cf::CfObjectActor / CfObjectMove / CActorParam virtuals). The mapping table is ready (value128 = CActorParam_getHp 0x128, f31 = CfObject_queryTargetState 0x84, vfn13 = CObjectParam_getSelfObjectId 0x4C, 3F00/3F10 = CfObject unk64/field_0x74, vf298 = CActorParam_getBattleStats, 60C/63C = CfObjectMove::mColi).

## Queued: CfGameManager unity-TU pseudo-members (2026-12-14)
- About 112 `extern "C" X__Q22cf13CfGameManagerFv(...)` definitions in CfGameManager.cpp carry the Fv spelling but take parameters. Most are out-of-line accessors of other classes emitted in the CfGameManager unity TU: Unk812Data resource words, CtrlObjectParamEntry bdat ids (getBdatTextId0..5 = `func_8009E120(entry, n)`), status-table counters, and so on.
- Fix them per function: find the owner from the first parameter's real type, make it a member (or a static of CfGameManager when it takes a player index), and rename with rename_syms.
- Done so far: playerHasSkillId / sumPlayerSkillValues (static), CActorParamSkillTable::testIdBit, isPlayerReadyForEvent (static, `(int, bool)`).
- isObjectFlagMaskSet is still open. Its code_800B06A4 callers carry DEBT(callcast).

## DONE cp209 (2026-12-14)

- skillbit: CfGameManager pseudo-members recovered: `playerHasSkillId(int, u32)` / `sumPlayerSkillValues(int, int)` are static
  CfGameManager members; `CActorParamSkillTable::testIdBit(u32)` replaces the DEBT callcast `cleanupPlayerEffectList`.
  CfPlayerExtraData/CfPlayerComposite views gone (`static_cast<cf::CfObjectActor*>`). All 100%.
- readyevt: `isPlayerReadyForEvent(int, bool)` static member; stale extern decls removed (CPartyStateWin, CfGameManager.cpp).
- enumreal: CfObjectEnumList fakes removed. CfEnumObject.hpp deleted; enum entries are `cf::CfObject`, type91 is
  `CfObjectPoint::mFlag91`, actorAux is `CfObjectMove::mTarget[0]` (slot 0x80 = calcAnimBlendWeight);
  `func_800BBC0C` returns `cf::CfObjectMove*`; `CObjectState::getStateData` returns `u32*`, `CActorState::unk4` is
  `CObjectState*`. rebuildByDualCone 79.52 -> 80.98, probePartnerSegment renamed to take `CfObjectMove*`.

## DONE cp210 (2026-12-14)

- spawnrec: the 0x28 spawn record (old B20B4Payload / Unk812Data / CfResStackObject / CfResPcLoadBuffer views) is
  `CfSpawnRecord` (include/kyoshin/cf/CfSpawnRecord.hpp) with member setters + `clear()`; the 25
  `setResourceFieldXX/getBdatTextIdN/getResourceWordXX__CfGameManagerFv` pseudo-members are CfSpawnRecord /
  CtrlObjectParamEntry members (`getSlotRes0..5`, `getBaseRow0..4`, `getSlotRow5`); func_8009E120 is
  `CtrlObjectParamEntry::getSlotRes(u16)`; func_80080F48 is static `CfGameManager::fillPcSpawnRecord(u16, CfSpawnRecord*, u32, u32)`
  (87.72 -> 93.78); createMapObjectInstance / createItemFromBdatId take u16 (ocUnit already declared u16).
  Residual: the four `setH1C/H1E(lookupBdatCol7/11(...))` calls; retail copies the result to r0 before loading `rec`.
  Only an inline u16-returning layer reproduces it (probe 100%); not landed as an invented helper.
- itemimpl: cf::ItemImpl vtable recovery (helper). 98 CItem free bodies are Item*Impl members, overlays gone,
  `LookupItemBdatCol` is `ItemImpl::getBdatValue` (out of line in CtrlObjectParam at its retail slot).
  The six shared stubs are ItemImpl default bodies: getSlotNum/setSlotNum (pluginCfs, after getWeaponSlot/setWeaponSlot),
  setSlotGemId/clearSlotGems/getSlotGem/getSlotGemId (CfGameManager). Retail placement fits inline-virtual emission
  after the first caller; defined out of line at those positions for now. CItem .data 46.61 -> 81.59.
  Open: base `__vt__Q22cf8ItemImpl` emitted at CItem .data 0x6A8 (retail dead-strips it); Equip bodies still cast
  CItemData* -> CItemExt*; clearSlotGems 0xA4 vs 0xA8; removeEquipSlot 67.29.

## DONE cp211 (2026-12-14)

- gemslot: getItemCountForGroup/getItemSlotData/resetItemSlotA are static `CfGameManager::getGemSlotNum/getGemSlot/getGemSlotId(CItemData*, ...)`;
  isItemEnabled is `CItemRec::isEnabled() const`; getItemSlotCount is `CActorParamSkillTable::getRowSp(u32) const`;
  getBdatEntryIndex is `CtrlObjectParamEntry::getSlotRow(u16) const` (u32 return; u16 changed the caller). UnkF0ACData/UnkEEE0Data views gone.
- objflags: clearObjectMask/isObjectFlagMaskSet are `cf::CfObject::clearFlags(u32)` / `testFlags(u32) const`; both
  DEBT(callcast) sites in code_800B06A4 gone; processSortedBuffer now passes retail's 0x100000 mask (98.88 -> 99.74).
  The two gatherSpeedEntries sites still cast the fake `B5994Obj` view to cf::CfObject.
- gmstatics: 17 parametered `extern "C" X__CfGameManagerFv` definitions are now static CfGameManager members with
  real C++ mangling (disableGameFlag, setPauseMode, setEventCounterA, assignCameraTarget, setGlobalByte64298,
  setInputMaskByAmount, notifyFieldChange, handleAreaChange, updatePlayerContainers, loadPlayerResources,
  updateBattleEffectState, getTableIndexForPair, getTableValueByPair, func_80083118, syncBattleState,
  drainEventQueue, compareFlagValues); external extern decls removed. A stray non-retail duplicate
  setGlobalByte64298 member definition was deleted. CfNandManager's local CfGameManager redeclaration
  now passes `ev` to drainEventQueue(u16*) like retail (NandPackEntry 79.84 -> 81.53).
- Remaining backlog: loadFieldPartyState, func_80085978, setPad (duplicate header decls), plus the object-taking
  ones (Unk8187CData setters, setObjectItemId, getDataArray219C, linkEffectObjects, func_8007C6C0, clearTempTextBuffer,
  lookupResourceByKeys, ...). CfNandManager's local `cf::CfGameManager` redeclaration should become the real header
  once the CtrlRemote_GetFileEventIds decl conflict is resolved.

## DONE cp212
- gmstatics2: loadFieldPartyState(u32,u32), func_80085978(int), setPad(u32 channel, CPad*, u32) get real static mangling; local extern decls in pluginCfs/pluginEve/CfPadTask removed (calls go through cf::CfGameManager::).
- gmmembers: func_8007C6C0(CScn*) and linkEffectObjects(u32,u32) are non-static members (the old Fv names hid the r4/r5 args); stray empty func_8007C6C0() stub removed. No score change.
- Remaining: Unk8187CData setters, setObjectItemId, getDataArray219C, clearTempTextBuffer; CfNandManager local CfGameManager redeclaration -> real header.

## DONE cp213
- gmstatics3: 23 CfGameManager pseudo-statics (scalar/string params) get real static mangling; stale extern "C" decls dropped across 20 caller files; obsolete #define shields (createEffectForPlayer / addTableValueWithClamp) removed.
  - toggleFlag10 takes 3 args in retail (r5 = f9c & 0x3ff); scanAcquireTarget now passes it and unpacks the fields as (>>20)&0x7f / (>>10)&0x3ff / &0x3ff (inverse of CfRes_packThreeFields). Score -0.2 because the function is already 0x14 too long; shape now matches retail at the call.
  - func_8008064C takes cf::CfObject* (fake CfCamPosSource removed); func_80082C48 is static (CfObjectMove* player) - CfCmd_Call82C48 passes unk94[0] directly; CfCmd_LookupResKeys third param is u32 like its sibling commands.
  - triggerPlayerEffects flag stays u32 (bool forced a normalise at the code_8018F8D8 caller retail lacks).
- gmloadbdat: loadBdatTableCache(u32,u32) is a non-static member; CfResPcHost408 byte view folded into CfResPcHostGM (mScriptName.c_str() replaces +0x28).
- Policy: func_8009EB2C's definition needs s16 params (regalloc), but retail callers pass masked values with no extsh, so the caller-side decl keeps int params (pre-existing mismatch, not new).
- Next: the F8C0 trio copyItemSourceNode / checkFlagEquality / linkItemNode(dest, src, int unused) look like reslist<T> begin() / end() / iterator::operator++(int) - restructure as the real template.
- Next: CtrlRemote_GetFileEventIds returns spCtrlObjectParamWork, so CfFileEventIdsView / LocalEventIds / UnkR31_8019E88 / CfNandManager u8* views should become CtrlObjectParamWork (copy.ids).
- Remaining data-first CfGameManager pseudo-statics: writeBdatTextEntry, getPlayerSlotPtr, clearTempTextBuffer, setupBattleCamera, attachObjectText, setObjectFlags64/FieldA8 (UnkClass_800817BC members), setPackedSlotId, setObjectItemId, getDataArray219C, copyBdatTextEntryFull, setPartyMaskFlag, func_8008372C, createEffectForResource.

## DONE cp214
- workptr: spCtrlObjectParamWork is typed cf::CtrlObjectParamWork* (was u32 plus 8 local extern redeclarations); every byte-offset access in CtrlObjectParam.cpp now goes through fields (party, bitmap_1FFC/3866, slots_58, field_3A388, field_50 now u16 - retail reads it with lhz).
  - The bit setters need the element pointer formed before the branch (`u8* p = &work->bitmap[idx >> 3]`), matching retail's add-then-lbz 0x1FFC.
  - Two raw offsets remain in ActivateCharRow (entries[8]/[3] + 0x3534 with stores reaching into later entries); needs the CtrlObjectParamEntry tail layout.
- workids: CtrlRemote_GetFileEventIds returns cf::CtrlObjectParamWork*. CfFileEventIdsView, the CfResPcImpl LocalEventIds and UnkR31_8019E88 are removed, and callers read work->copy.ids / copy.str. CtrlObjectParamIdPair fields are u16 (all retail readers use lhz). CfNandManager indexes live->entries[] instead of +0x41F0/+0x7FC4.
- funchost: CFuncHost408 is folded into CFuncHost (host->manager->mScriptName.c_str()).
- Tested and refuted: moving FixStr::clear / operator=(const char*) out of class makes 16 functions drop and none gain, because retail inlines them in those TUs. writeBdatTextEntry / clearTempTextBuffer are therefore not plain FixStr<32> template instances; leave them.
- Finding: the CfGameManager F8C0 trio plus getObjectNodePtr and compareFlagValues are reslist<cf::CfObject*> begin() / end() (hidden-pointer return) / operator* / operator++(int) / operator!=, kept out of line in retail. The IFactoryEvent instance uses explicit specializations in code_800B06A4.hpp; the generic fix would change the monolib template (needs a dedicated pass).
- Next: unify the +0x408 host views (CfResPcMgrHost/FileHost/HostGM/CFuncHost/UnkClass_80085334); CfGameManager +0x0/+0x4 look like CfTFile streams; CTaskREvent CEventCharBlob is the work eventTable (+0x3890).

## DONE cp215
- gmfiles: CfGameManager +0x0/+0x4/+0x8 are `CfTFile* mFiles[3]` (retail allocates three CfTFiles in func_8007C6C0 and deletes them in teardown); the u32 unk0 / CfObject* field_0x4 / mObjectFlags placeholders and the CfGameManagerSlotArray view are gone. getManagerObjectA8 returns mFiles[2]; isManagerFlag82C was CfTFile::isFlag82C (bit 2 of +0x82C). spawnGimmickEntity returns reslist<CfObject*>* (CREvtModelMap reads mStartNodePtr).
- Next: CfResPcImpl +0x408 host views (CfResPcMgrHost/FileHost/MgrFileHost/HostGM) are all UnkClass_8018EF3C with field_408 = CfGameManager* (mFiles[0..2]).

## DONE cp216
- resbuf: the 0x40C command ring at CfGameManager::unkAC is one class, CfResBuffer (new header kyoshin/cf/CfResBuffer.hpp). UnkClass_8018EF3C, UnkClass_80085334, CFuncHost, MenuCmdHost, UnkClass_8018EF3CObj and the CfResPcImpl host views (CfResPcMgrHost/FileHost/MgrFileHost/HostGM, CfResPcMgrView/FilePair/MgrFileView, CfResPcMgrInner/2, CfResPcSlotTable/2) are all removed; +0x408 is `cf::CfGameManager* mManager`, and the slot tables are the manager's mFiles[i]->mData.
  - Evidence: lbl_eu_80532838 is a {0,-1,fn} PMF table, so every entry (CfResPcImpl_* and CfCmd_* handlers, plus requestResourceLoad, which was misfiled on CfResPcImpl) is a non-virtual member of the ring class. They are now CfResBuffer members; CfCmd_PumpRingBuf is CfResBuffer::pumpCommands. The ctor, dtor and CfResPcFileHost_clear are CfResBuffer()/~CfResBuffer()/clear().
  - CfTFileData has a sixth group: mEntries4[2], mEntries5[1] at +0x610 with mCount5 at +0x622 (cleanupMgrSlots walks it).
  - Allocation: retail uses the monolib heap `new (CfRes_getAllocHandle()) T()`. The placement `new (memory) T()` form emits an EH __throw cleanup that retail lacks. Switching CfTFile x3, CfMapEffectManager, CfSoundMan and CfResBuffer to the heap form took func_8007C6C0 from 64.2 to 88.9. The remaining raw ctor shims (__ct__80075298 = CfCamEventManager, __ct__80186578 for +0xA4, MenuSnd_ClearSlot_88584 = SoundSlot, BattleWork_InitStateWork = UnkClass_8007E864) need real classes to get the same treatment.
- ringprims: CfRes_pushRec, pushBackwards, CfRes_markKey and CfRes_findKey are CfResBuffer::pushRec/pushBackwards/markKey/findKey. pushBackwards has 5 args; retail never reads r9, so the old headerBits parameter was fake. Forwarding handlers take the PMF shape (u16 cmd, u32 data, u32* args, u32 count). The ring push cmd parameter is u32, because syncGameTime passes a u32 with no mask. markKey and findKey are now scored (31 / 96); pushRec and pushBackwards stay unpaired (retail 0x210/0x1DC vs decomp 0xBC/0xC4, needs a dedicated pass).
- Next: real classes for the func_8007C6C0 ctor shims; partyRebuild's FuncHostMgrView (CfGameManager +0xC/+0x24 layout); non-forwarding handlers (lookupResKeys, refreshUI, setPAnimMode, fadeColor, callC0094) to the PMF signature.

## DONE cp217
- mapobjlist: CfGameManager +0xA4 (was field_0xA4) is `cf::CfMapObjList* mMapObjList`, a 0x180 class in the new header kyoshin/cf/CfMapObjList.hpp: `MapProxy* mObjects[64]` plus `u16 mStates[64]` at +0x100, with spInstance (was lbl_eu_806642D0).
  - The ArtsSelect_FreeSlots/SpawnRow/CheckAvail/SyncRows functions and the ctor/dtor shims (__ct__80186578/__dt__801865C4) are now members. GetEntry and NotifyAll are statics that read spInstance.
  - It is heap-allocated with `new (CfRes_getAllocHandle())` and deleted with `delete`.
  - Evidence: retail strength-reduces `mObjects[row]` / `mStates[row]` into this+row*4 / this+row*2 with the +0x100 displacement, so the code is indexed member access and not byte-offset views.
  - The dtor is `freeSlots(); spInstance = NULL;`; freeSlots is auto-inlined even though it is defined after the dtor (100%, and retail text order is kept).
- syncRows: 83.1 -> 93.9.
  - The second test is `else if (entry != NULL && avail == 0)` using the cached entry.
  - The flag is `(gmGameFlags & 0x02000400) != 0`, the same mask CUICfManager uses.
  - Both column reads go through BdatValue::toU8.
  - stateId is u32 (retail uses cmplw against the u16 state).
  - The state gate is `flag == 0 || (gmPauseFlags & 0x01000000)`.
  - Residual: register coloring and the order of the two toU8 stack slots. lbl_eu_805038C8 is the unit's column-name string pool, so turning it into literals is the likely fix (separate pass).
- Removed the fake ArtsSelect_SyncRows_UNUSED stub (not in retail).
- Deferred: CfCamEventManager heap-new in func_8007C6C0. Including CfCamEvent_1.hpp in CfGameManager.cpp clashes with the CamEvtCreateSlotObj types: UnkClass_800821F8 is defined five times, plus CfCamEventObj. The unkB0 camera-object type needs to be unified first. __ct__80075298/__dt__8007540C are CfCamEventManager's ctor/dtor, and CamEvtClearSlotBytes should become a member.
- Next: SoundSlot (MenuSnd_ClearSlot_88584, 0x39C, dtor __dt__801886EC; gmSubManager60 is typed u32) and CtrlWork (BattleWork_InitStateWork, 0x1C20, dtor __dt__801A9F78; unkA8 is typed UnkClass_8007E864) real classes for the remaining func_8007C6C0 shims.

## DONE cp218
- ctrlwork: CfGameManager +0xA8 (was UnkClass_8007E864*) is `CtrlWork*`, the 0x1C20 map ambient-SE controller. Its class and CtrlState now live in kyoshin/code_801A929C.hpp.
  - Merged views: CtrlState absorbs SndCtrlObj, and CtrlWork absorbs UpdWork/UpdEntry and DirTargetInfo. Fields: mPos/mTarget listener override at +0x00/+0x0C, mPairValid/mGate/mDisabled/mRestrict, s16 mCursor (lha), entries at +0x20.
  - Retail reads `mEntries[idx].m2E` at this+idx*0x38+0x4E. The old UpdEntry +0x2E view read the wrong field.
  - Bdat_ReadCell_B434 takes 4 params. Its fake 5th "entryBase" argument was just the &mEntries[idx] temp left in r7.
  - CtrlState::tick (was BattleWork_TickSndCtrl) loses the same fake 4th argument.
  - Ctor: retail stores pos (0,1,0) and target 0, not six 1.0f. It inits the flags/cursor in the mem-initializer list, and the CtrlState inline ctor (1,0,1,0xFFFF,0,0,0) gives the peeled, 8x-unrolled array loop. reset() is out of line and inlined into the ctor.
  - Heap `new (CfRes_getAllocHandle()) CtrlWork()` and `delete`.
  - Members: reset/fill/tick/testModePhase. Statics reading spInstance: checkEffectTableReady/applyVolume/applyVolumeStore/setDisabled/setRestrict/setPair/clearPair. Callers in CfGameManager, pluginSnd, CTaskREvtSequence, code_8016F2E0 and code_8018F8D8 are updated (pluginSnd's SndVec3 view is gone).
  - Results: ctor 77.2 -> 93.8, dtor 0 -> 100, tick 81.7 -> 84.6, func_8007C6C0 88.9 -> 90.4.
- mapse: gpBattleCtrlBdatTable is cf::CfBdat::spCurMapSeListFileData. It sits in the spCur*FileData .sbss run, is loaded from "mapselist%02d%02d", and was already declared in CfBdat.hpp but never defined.
- Residuals:
  - setPair copies CVec3 as a block, giving paired lwz/lwz/stw/stw; retail alternates lwz/stw (91 -> 75.5 fuzzy). The old 91 came from a u32 word-copy cast.
  - The TU literal pool order: retail is 1.0, 0.0, 0.5, ...; ours starts with 0.5. setDisabled keeps the pre-existing extern lbl_eu_80667D64 until that is solved.
  - reset() uses a named mem_fun_ref local, which makes the standalone reset 100. The inlined copy in the ctor then has the two PTMF stack temps swapped.

## DONE cp219
- menusnd: gmSubManager60 (was u32 / extern "C" s32*) is `MenuSndManager*`. It is the 0x39C menu/BGM sound manager, `SoundSlot mSlots[5]` plus a trailing u32, and SoundSlot now lives in kyoshin/menu/MenuSnd.hpp.
  - SoundSlot's two names are ml::FixStr<64> (+0x04/+0x60). Retail's ctor opens with the peeled array-construct loop that clears name/backupName in each slot.
  - The ctor/dtor shims are now MenuSndManager()/~MenuSndManager(): MenuSnd_ClearSlot_88584 17 -> 97, __dt__801886EC 0 -> 100. The dtor is `stopAllSlots()` inlined.
  - The ctor's per-slot reset is a 5-iteration loop (fully unrolled by MWCC), not the old longhand.
  - MenuSnd_StopAllSlots_8774 / MenuSnd_RampMasterVol_889D0 (whole-object callers) are the members stopAllSlots/rampMasterVol.
  - CfGameManager uses heap new/delete. func_8007C6C0 is 90.4 -> 92.7, and all of its raw ctor shims are gone.
- Residual: MenuSnd_FindFreeSlot_87C8 keeps the pre-existing `(SoundSlot*)gmSubManager60` copy. The member-decay form `gmSubManager60->mSlots` colors base/p/q differently (98.7).
- Next: split SoundSlot into two 0x5C entries, cur and backup (SoundSlotTmp is exactly that entry, and DispatchPlay swaps them). Replace the raw strlen/strcpy name copies with FixStr operator=, and the sptr()/byte-offset loops with mSlots[i].

## DONE cp220
- SoundSlot (0xB8) is two `SoundEntry` (0x5C: handle, FixStr<64> name, f32 x3, u16 x3) halves, `live` + `backup`, each with an inline `reset()`; `SoundSlot::reset()` resets both. The old `SoundSlotTmp` was a copy-constructed `SoundEntry` (FixStr copy ctor does not clear first, matching retail). BGM slot moves are whole-slot assignments `*s0 = *s1b; s1b->reset();`. MenuSndManager ctor 97.1 -> 100, DispatchPlay 91.8 -> 95.4, RestartBGM 92.8 -> 95.8, StopSlot 84.9 -> 87.4.
## DONE cp221
- cameventmgr: CfCamEventManager moved into its own header (kyoshin/cf/CfCamEventManager.hpp) together with its shake-table types, so CfGameManager can construct it without CfCamEvent_1.hpp's conflicting views. func_8007C6C0 now uses `new (CfRes_getAllocHandle()) CfCamEventManager()` and teardown uses `delete`. The retail symbols __ct__80075298 / __dt__8007540C are the class ctor/dtor (renamed; they now pair at 97.5 / 95.6, and the residual is scheduling).
- cammembers: 18 free `CamEvt*(CfCamEventManager* self, ...)` functions are now members. These are releaseAllSlots, releaseMappedSlot, classId, copyFrom, advanceEvent, setupFollowCam, buildFollowState, pickWeightedRow, releaseThenFire, start, dispatchState, pushCamEntry, stepShake, isShakeActive, updateFrame, advanceBusy and checkAimAngles, plus stopShake (was CamEvtClearSlotBytes(u8*)). Each took the manager in r3; classId and pickWeightedRow ignore it. Scores are unchanged, and the `(int)self` scalar this cast into pickWeightedRow is gone.
- camglobal: the CfCamEventGlobal view is removed. cfCamEventManagerPtr is now `CfCamEventManager*` (it was `int` in CfCam.cpp and `CfCamEventGlobal*` in the header), so every `(CfCamEventManager*)cfCamEventManagerPtr` cast is gone. CamEvtCreateSlotObj 77.61 -> 77.33 is a regalloc swap caused by dropping the casts, accepted as the faithful type.
- Next: CamEvtFetchSlotPtr(void*, idx) is `slots[idx]`, but its code_800B06A4 caller passes a different base. cfCam_getEventMgr / cfCam_getActiveObj in CfCam.cpp may be CfCamEventManager statics/members.
## DONE cp222
- activecam: CamEvtFetchSlotPtr / cfCam_getActiveObj / cfCam_getEventMgr are CfCamEventManager::getSlot(u32) / getActiveCam() (slot 0) / static getInstance(). The active camera is the cf::CfCam slot, not a CfObject: CfGameManager::getActiveCameraObject returns cf::CfCam*, and the CfObjectSyncShim view is gone. Retail calls vtable 0x5C with r4=0 (`->setTarget(0)`); func_8007F1FC 75.8 -> 77.9.
- camblock: CfGameManager::unkB0 / getCameraDataBlock() is `cf::CfCam*` (the current CfCamEventManager slot; CamEvtCreateSlotObj returns slots[idx]).
  - Removed: UnkClass_800821F8 (four definitions/forward decls), UnkClass800821F8FlagView, CfObjectSyncShim, UnkClass_800821F8View, IDispB3A88Mgr, UnkCamIntf, CREvtCamManager, CfEvtCamManager.
  - Removed CfGameManagerApi.hpp, whose raw `extern "C" getCameraDataBlock__Q22cf13CfGameManagerFv` decl had no callers.
  - CfObjectMove.cpp's duplicate cf::CfCam class definition is replaced by CfCamBase.hpp.
- camnames: the CfCam vtable slots take the retail plugin names from pluginCam's registration table: 0x14 setPos, 0x3C setFov, 0x4C setDir, 0x50 setRotX, 0x54 setRotY, 0x58 getFov, 0x5C setTarget, 0x60 getTarget, 0x64 setLookat, 0x68 setPosOfs, 0x6C setLookatOfs.
  - The base no-ops (setDir/setRotX/setRotY/setLookat/setPosOfs/setLookatOfs) are inline `{}`. Retail emits each one right after its pluginCam caller (inline-virtual first-use), which explains the six former `UnkCamIntf` symbols (renamed; still 100%).
  - CfCamEvent_1 also gets weak copies, which the linker drops.
- camobj: CfCam +0x0C is `CScnItemCamera* mCamera` (ScnCamDepthUp target; mNearZ/mFarZ at 0x1EC/0x1F0; mTransform.mPrevPos/mPrevRot at 0x10C/0x118). Views CfEvtCamPlayerObj, UnkEvtPlayer, CREvtPlayerObj, CfSndCamObj, UnkClass_800821F8Snd and CamStateObj are removed, along with the stale `bool ScnCamDepthUp` local decls (the real one is void).
- Next:
  - The remaining getCameraDataBlock casts: GmRoot (code_801A929C), CFloorMapMgr (CFloorMap), CObjectState (CfGimmickWarp) and CfObjectImplWalker's void*.
  - CfCam.hpp still declares `bool ScnCamDepthUp`, because CfCam.cpp returns it.
  - CfCam's hand vtables (CfCamEvent_1 tables of extern "C" cfCam_* bodies) should become real overrides.
  - pluginCam setTarget passes the OC handle word as the follow target.

## DONE cp223 (2026-12-14)

- camviews2: the last four getCameraDataBlock() casts use `cf::CfCam*` directly. GmRoot/GmPosNode
  (code_801A929C) -> `cam->mCamera->mTransform.mPrevPos`; CFloorMapMgr/CFloorMapMgrSrc (CFloorMap)
  -> `cfCam_nestedPlus118()->y`; CObjectState cast (CfGimmickWarp) -> `resetCamEntry(0)` (slot 0x0C);
  CfWalkDynMgr (CfObjectImplWalker) -> `cfCam_copyToPlus10` (slot 0x2C). Views deleted.
- scncam160: CfCamFollow +0x160 is `CScnItemCamera* mScnCamera` (same scene camera the base ctor
  stores at +0x0C). Helpers typed and renamed: cfCam_set1E0Check -> cfCam_setScnFovY (mFovY +
  ScnCamDepthUp tail call), cfCam_loadPlus4 -> cfCam_getScnParent (CScnItem::mParent),
  cfCam_getFloat1E0F -> cfCam_getScnFovY, cfCam_getPlus9C -> cfCam_getScnLocalMat
  (&mTransform.mLocalMat). CfCam.hpp's bogus `bool ScnCamDepthUp` decl removed (real header
  included); ScnCamPointAt declared with its real signature.
- Next: CfCam/CfCamFollow hand vtables (lbl_eu_80527260/805272E8vt are emitted from CfCamEventManager.cpp
  but retail .data ownership is CfCam.cpp's split); CfCamEvent.hpp's duplicate CfCamEvent/CfCamSrc160
  layout views (CfCamEvent derives from CfCamFollow; CfCamBlock48/CfCamWordBlock48 are ml::CMat34).

## cp224 notes (2026-12-14)

- gmwarp: CfGameManager +0x0C is `ml::CVec3 mWarpPos`, +0x24 is `f32 mWarpYaw` (func_800838F4 stores
  both; CfResBuffer::partyRebuild hands them to func_8007FF6C). The FuncHostMgrView, Mgr24View and
  CfGameManagerData1C views are gone.
- CfCam real classes are blocked on the inlining question, not on effort. Retail CfCamFollow's ctor is
  a member-init list whose member ctors are out-of-line `bl`s. Some are TU-external weak copies
  (`noopAnimVec3` = `ml::CVec3::CVec3()`, `writeVec3f` = `CVec3(f,f,f)`, both first-emitted after
  CActParamAnim's callers). Others are emitted after the CfCam ctor (`cfCam_nopBef8` +0x70,
  `cfCam_nopCtorSlot` +0x130, `cfCam_storeZeroU32` +0x1D4, `cfCam_storeZeroU16` +0x1D8). Tried
  CfCam.cpp at `-inline off`: 47 functions regress (-1298 pts), so retail did inline some helpers.
  This is the same selective-inlining question as code_800B06A4 (see the 2026-12-14 addendum above).
  Data evidence for the real classes: retail CfCam.cpp .data is CfCamFollow vtable (0x78), then
  CfCamFollow's local base list `{&__RTTI__cf::CfCam, 0, 0}` + pad at 0x805272D8, then the CfCam
  vtable (0x70), then the AcosRad/triangular.h assert strings. `lbl_eu_80661B30` is
  `__RTTI__Q22cf5CfCam`. Today the two vtables are hand arrays emitted from CfCamEventManager.cpp (wrong
  TU; CfCam .data 21.7%).
- CfGameManager `Unk80EE4Data` is cf::CfObject (slot 0x70 setImpl = attachEffect, 0x10C
  createMoveTarget = setEffectMode, 0x48 CObjectParam_UnkVirtualFunc4 = initEffect,
  text_0x78/0x88/0x8C = mObjectName/mObjectNameLen/unk8C_3). The two getCfObjectPc loops
  (func near 0x80086C58 / 0x80086F7C) are wrong today: retail calls the result's virtual 0xA8(1) then
  0xB8(), but ours calls the extern helpers setGimmick/refreshGimmickObject in one copy and inline
  no-ops in the other. Fixing them needs getCfObjectPc's real return type (+0x04 sub-object, see
  CTitle.hpp CHelpBattleObj).
- func_8007FF6C__Q22cf13CfGameManagerFv (0x8008090C, 0x2C8) is undecompiled. Its real shape is
  `(u16 charId, const ml::CVec3* pos, u32 forceFlag, f32 yaw)` and it returns the leader
  CfObjectMove*. It needs the createMapObjectInstance/getField18Value (called with a
  CtrlObjectParamEntry*, so misattributed to CfGameManager) signatures fixed first.
- cfcammem: 22 non-virtual `cfCam_*(cf::CfCamFollow* self, …)` helpers are CfCamFollow members
  (updateFrame, updateFollowCam, blendCamHistory, selectCamTarget, …; scores unchanged, renamed in
  all regions). Still free: the 22 vtable-slot bodies (hand vtables), pushStateToActive (its arg is
  a nullable state source; CVision passes 0), recomputeEyeTarget (CfCamEvent_1 passes a slot view),
  and syncCamFlags/nop07C0/correctCamGround/applyRelPos (CfCamEvent.cpp calls them with its
  duplicate CfCamEvent view; fold that view onto `CfCamEvent : CfCamFollow` first).

## DONE cp224 (2026-12-14)

## cp225 (2026-12-14)

- CtrlMovePC memberization (11 state fns -> CtrlMovePC members) backed out 2026-12-14: as members, `(char*)self->mPlayer + 0x3e9c` becomes `(char*)mPlayer + 0x3e9c`, which the offset_cast regex counts (+57). The casts already existed; they were hidden. Blocked on typing mPlayer/mObject as the real player actor class (CfObject base at +0x3e9c, second base at +0x44a8; CfObjectPc vtable group lbl_eu_80529DA0) so calls this-adjust implicitly. Also: offset_cast misses `self->x + 0x` forms (measurement gap).
- CAIAction: ringConsume/judgeAction/tagDispatch/targetQuery/queryHandle are members (cp225). aiDispatchAct stays free: as a member its two `(u8*)unkB14 + 0x3E9C` move-base casts become visible to offset_cast (+2). Same blocker as CtrlMovePC: unkB14 is the party actor (CfObject/CObjectParam base at +0x3E9C).
- CBattleManager: sendActorEvent/refreshChainEnum/onActorsEmpty/listHasValue/clearEventNotify/getUnk94Count are members (listHasValue walks mActorList1, getUnk94Count reads unk94.unk0 instead of the local Node/Manager views and the +0x94 byte walk). Memberizing exposed block-scope `extern` redecls inside member bodies: they bind to namespace cf (`lbl_eu_80573EEC__2cf`, `CfRes_getE24Bit22__2cfFv`); keep such imports at file scope.

## cp226 (2026-12-14) — CBattleManager TU

- CBattleManager memberization: refreshBattleActors, the battle-move/AI cluster (dispatchBattleAI, setupBattleMove, handleBattleMoveEvent, handleMoveType45, prepareBattleMove, func_800DCB54, emitBattleEvents, dispatchBattleMove, updateBattleAction, followUpBattleMove, evalBattleTarget), emitBattleMoveEvents, updateBattleManager, register/unregisterBattleActor, initBattleActorState, broadcastBattleDamage, fireActorEvent918, clearActorStatus, func_800F3970, getFirstActor/getNextActor/markList3ActorsFlag40 (Func800EA384_Self/Func800F4004_Self views gone), runBattleEvent, preCalcTotalDamage, previewBattleDamage, spreadChainArtsHits, processBattleMove, func_800EC918, applyHitStop9/10 are members. Callers retyped (no casts) in CVision, CSuddenCommu, CChainTime, CfObjectImpl*, CtrlAct, CtrlMoveEne, CActorParam, plugin*, ocUnit.
- `X* mgr = (X*)this;` / `void* btlMgr = this;` copies inside members change MWCC codegen; using `this` directly restored emitBattleEvents and improved initBattleActorState. Prefer `this` when memberizing.
- getFirstActor: `return *mActorList1.begin()` CSEs the head load (77%); retail reads the node directly after the inline empty() check (`mActorList1.mStartNodePtr->mNext->mItem`, 100%). Suggests retail reslist::front() is a direct node read; revisit if reslist gains front().
- The .data reserve-array anchors (cbm_data_reserve_run*) are retail function addresses in the same TU; switched to CBattleMan_ApplyStatusRate so members could be renamed (sections unchanged). The table is still a hand reconstruction (unit .data 4.9%).
- Removed file-local helpers that duplicated members: chapterInRange -> isChainActive(), inActorList1 -> mActorList1.find(), dead func_staleMove. emitEvent/talentEmitSpecial/installSlot stay file-local static inlines (plausible retail helpers).
- CfObjectActor (CfObjectActor.hpp) is CActorParam+0 / CAIAction+0x3380 / CfObjectMove+0x3E9C. So the CtrlMovePC `(char*)mPlayer + 0x3e9c` and CAIAction aiDispatchAct `(u8*)unkB14 + 0x3E9C` casts are CfObjectMove upcasts: typing mPlayer/unkB14 as CfObjectActor* should unblock both memberizations.

## cp227 (2026-12-14) — CtrlMovePC TU

- CtrlMovePC::mPlayer/mObject are `CfObjectActor*` (were void*). The 58 `(char*)mX + 0x3e9c` casts were CfObjectMove-base upcasts and are now plain member calls; `+0x44a8` is `&mColi`, CfObjWrap::mField04/mSub/mField3F28/mField455A are CActorState::unk4 / mTarget[0] / unk8C_3 / mColi.field_0xb2, and CfMoveSub is the real CActParamAnimGame. The CfObjWrap/CfMoveSub/CfObjState/CfWrapMoveAnchor views are gone. `getPlayer(i) - 0x3e9c` is `static_cast<CfObjectActor*>` (retail null-check shape). Gotcha: `CfObject* emb = mObject;` adds an upcast null check; retail calls through the actor pointer directly.
- All 19 CtrlMovePC state/helper functions are members (cp225's offset_cast blocker is resolved). condFullReset/resetAndSetPos callers were mistyped: `CTaskGame::unk8C` (pluginCfs, CfGimmickObject) and `WarpMoveTarget::record` (CfGimmickWarp) are `CtrlPc::mMovePc`. getCurrentTarget() on a party actor returns its CtrlPc, so the pluginCfs `unkPartyPlayerDispatch` hand-vtable view was deleted and replaced with real CfObjectMove virtuals (setPos/getPosPtr/setScale/getScale = setMoveTargetVec/getPosVector/setMoveHeadAngle/getMoveHeadAngle).
- Open: CfBase30Obj (mpSomePtr +0x22). mpSomePtr is UnkClass_8047E064, which is defined identically in two monolib TUs (CWalkerSet.cpp, CWalker.cpp), and CWalker.cpp also has a better-named view of the same node, UnkClass_8047D2AC (+0x22 = mLimit). Consolidate those into monolib/scn/CWalkerSet.hpp, then drop CfBase30Obj.
- Open: CtrlMoveBase free helpers (setMoveFacing, maskMoveChildFlags, maskMoveBaseFlags, moveBaseUnlink/Chase/Lerp/Update) take `void*`/view types, so CtrlMovePC/CtrlMoveEne call them with `(cf::CtrlMoveBase*)this` casts. That is the CtrlMoveBase TU's memberization.

## cp228 (2026-12-14) — CAIAction TU

- CAIAction::unkB14 is `CfObjectActor*` (the owning actor; CfObjectActor's ctor calls CAIAction_setOwner(this)). The CAIPartyObj/CAIPartyMoveObj/CAIPartyInfo/CfObjBase views and the `#define party` macro are gone. Field map: +0x04 CActorState::unk4, +0x3388 ring.unk4 (the actor's own CAIAction), +0x3E98 unkB18, +0x3F00 CfObject::unk64, +0x3F10 field_0x74, +0x3F28 unk8C_3, +0x1530 CBattleState::unk1528, +0x3374 CActorParam::unk3374. aiDispatchAct is the member dispatchAct.
- CREvtLight_DistToTarget/CREvtLight_AngleState are `cf::CfObject::getDistTo/getAngleState(CfObject* target)` (the CREvtLightPose view is gone). Retail asm proves it: the self side is an un-null-checked `addi 0x3e9c` (this-adjust on a member call), the argument side is null-checked (implicit upcast), and the swapped-argument cases have the checks swapped too. judgeAction +1.2.
- Null-check rule for actor->CfObjectMove upcasts: retail shows `cmpwi; beq; addi 0x3e9c` for implicit/static_cast conversions (getEffOwner's argument, call arguments) and a bare `addi` for member calls and reference binding. One aiDispatchAct site caches the base in a register without a check: `cf::CfObjectMove& move = *unkB14;` reproduces it (the direct `unkB14->unk64` form lost 0.46).
- Open (CAIAction API): aiRingPrepend/aiRingCompact/aiAppendToRing/aiRebootAction are CAIAction members in retail shape (callers already write `&static_cast<cf::CAIAction&>(*actor)`), but callers pass views: CVision `CVisionFusion::field_3380` / `CVisionFxParam`, CChain `CChainScratch20` (= CAIActionSlot), CfObjectImplMove `mst.buf`, and CBattleManager installSlot `(u8*)obj + 0x3380`. Fold those views first. aiInstallArts callers pass 3 args (CfObjectPc/CfObjectEne decls `(u8*, u32, u32)`) but the definition takes (self, sel); check the retail r5 use before memberizing.
- CAIActionSlot +0x04..+0x11 is NOT a plain struct copy. UnkVirtualFunc1/2 copy +0x04/+0x08/+0x0C as words (two loads, two stores, then the third word), then `lhz/sth` +0x10, `lha/sth` +0x12. A u8-only 0xE or 0xC `cmd` sub-struct (align 1) copies bytewise and drops UnkVirtualFunc1/2 from ~95 to 35-41 and ringConsume/aiRingCompact by half, so it was reverted. A 12-byte align-4 block would need a real u32/pointer member in +0x04..+0x0F; no builder TU shows one yet. Do not force alignment with a union.

## cp229 (2026-12-14) — CfObjectMove::setAnimModeArgs

- `CfObjectMove_setAnimModeArgs` (0x800BEA98) is the member `cf::CfObjectMove::setAnimModeArgs(int anim, int noBlend, int tag, int seed)`. The old name was a decomp placeholder, not a retail mangled name. The retail neighbour at 0x800BEB10 is the member resetAnimModeArgs, and the body is a pure this-object routine. The four divergent extern "C" declarations (CfObjectMove.hpp, CtrlRemote.hpp, CtrlPlayerObj.hpp, CChain.cpp) and the thin CfObjectMoveApi.hpp are gone. ocUnit's function-pointer-cast call is a plain member call.
- Call-site shapes were preserved, with zero score delta. `(u8*)static_cast<CfObjectMove*>(X)` stays a pointer static_cast, because retail null-checks those. `&static_cast<CfObjectMove&>(*X)` and `(u8*)X + 0x3e9c` become `X->setAnimModeArgs` (bare addi). CtrlMoveBase::mPosObj receivers are `static_cast<CfObjectMove*>` downcasts.
- Open: receivers that are still views carry a `reinterpret_cast<cf::CfObjectMove*>`. Retype each view to CfObjectActor/CfObjectMove in its own TU's landing:
  - the `mSub` at +0x3E9C views: CfObjectImplPc pcActor/res/pl, CfObjectImplWalker walkActor, CfObjectImplMove mActor->sub/other->sub, CfObjectImplEne battleObj
  - CtrlMoveEne obj->mSub2 / sub / sub2 / moveSub
  - CfResReloadImpl field_00
  - CfGimmickObject CfMapObjList entries
  - code_801862C0 mObjects[]
  - CfObjectImplWalker CfWalkActorObj

## cp230 (2026-12-14) — CfObjectImplMove TU

- CfObjectImpl::mActor is `cf::CfObjectActor*`. The CfActorObj / CfEmbeddedSubObj_3E9C / CfActorMstBlock / CfActorObj4 / CfMoveHandler8 / CfMoveHandlerWide views and their result views (CfMoveB30Result, CfMoveF139Result, CfVf2A048Result, CfMoveVf298Result) are deleted.
- Slot map. The view's fN index sits at vtable (N+2)*4.
  - +0x3E9C sub: vfn00/f03/vfn13/vfn14 = CObjectState setStateBitMask/clearStateWord4, CObjectParam getSelfObjectId/signalActionEnd; vfn90/94/110/getPos = CfObject pushRefreshExtra/readRefreshValue/getCurrentTarget/getPosVector; vfn204/20C = CfObjectMove attachEffectSlot/transferSlotBits.
  - +0x3E9C sub fields: field_98 mSubObj98, field_C4 mTarget[0], field_71C CfObjectActor::mActionSrcHandle.
  - Actor slots: f43/f52/f68/f69/f72/f73 = CActorParam resetArtsMatrix/UnkVirtualFunc17/setHp/addHp/getHp/getDamageScale; f138/f139 = refreshBattleAction/UnkVirtualFunc104 (0x230/0x234); f173 isBattleLocked; vf298..vf2C4 = getBattleStats..addHate; vf218 UnkVirtualFunc97; vf5c8/5cc/5d0 = setTargetC4Arg/getActionSrcId/clearActionSrcId.
  - Actor+0x08: CBattleState (h20/h30 = clearStatusId/clearEntriesByMask). Actor+0x04: CActorState::unk4 (b20/b30 = clearStateFlags8/getStateData).
  - Actor+0x3380 mst = CAIAction: +0x210/+0x214 ring.queue.head/count, +4/+8 ring.unk0/unk4, +0xAFC unkAFC, +0x3E98 unkB18.
- The shape rule held again. Retail computes the base pointer once with a bare addi (`addi r3,mActor,0x3e9c` then mTarget; `addi r3,r3,8` then unk1528 and the clearStatusId dispatch). `cf::CfObjectMove& move = *mActor;` and `cf::CBattleState& battle = *mActor;` reproduce it, and dispatchStart stays at 100. The direct `mActor->x` form recomputes the address per access.
- Open: the stats-entry virtuals (CActorParam_UnkVirtualFunc130/131/getMoveRecord) return void*. Callers view the same 0xBC CActorParam_UnkStruct1 record as CfMoveVf29CItem, E2A9C_BattleMoveData, CtrlActSub2A4, CVisionPrmHolder, CtrlPlayerSub2A4 and CChainCombo_ArtsCategoryHolder. Retype the returns to CActorParam_UnkStruct1* and fold the views in their own landing. CfObjectImplMove::mDriver (CfObjectImplMoveSubObj) is also a CfObjectMove view.

## cp231 (2026-12-14) — CfObjectImplWalker TU

- walkActor() and the CfWalkBattleObj / CfWalkPlayerRec / CfWalkBfObj / CfWalkBattleFlags / CfWalkBattleObjSync / CfWalkMoveSubDeep / CfWalkSubC4_3B4 / CfWalkBattleState3F60 / CfWalkBattleObj4 / CfWalkBattleObjVtbl / CfWalkB30Result / CfWalkVf298Result views are gone. mActor and the MapFx_ResolveOwner results are CfObjectActor, and actor +0x3F60 is mTarget[0] (CActParamAnimGame: field4EC/field530/field0C/vec3B4, slot 0x80 calcAnimBlendWeight). Actor 0x11C/0x314 are addHp/initStatusCounter. Move-sub mNN slots were mapped by offset (tool: a vtable-offset map built from the //0xNN comments in the CfObjectMove chain headers).
- CfObject_getMoveRateScale returns `f32*` (it is &mField6E4 / gObjectMoveRateScale, and every caller read it as a float). The `*(f32*)` casts in CtrlMoveEne are gone.
- BtlDmg_FilterNotifyDamage: the Walker-local C++ declaration was removed. The retail symbol is unmangled, and CfObjectActor.hpp's extern "C" form is canonical.
- Residual: tryStartBattle (99.96→98.95) and dispatchObjectFunc52 (−0.56). Retail reads `mTarget[0]` through the already-adjusted CfObjectMove base (`addi r3,0x3e9c; lwz r12,0(r3); lwz r4,0xc4(r3)`) before setMoveTargetVec. Every real-typed form (direct, reference, pointer-from-reference) folds it to `lwz 0x3f60(mActor)`; the old cross-type view cast defeated the fold. The likely retail shape is an inline CfObjectMove member that calls setMoveTargetVec(&mTarget[0]->ground), but there is no evidence of its name, and a single-use inline would be banned. Revisit if another TU shows the same pattern. TU net gain (stepBattleArts +1.7, nopF0 +0.9).
- CfWalkMoveSub stays (pluginBtl builds an on-stack instance of it as an attack view; that is the pluginBtl TU's job).

## cp232 (2026-12-14) — CfObjectImplPc TU + CfObjectImplMove::mDriver

- CfObjectImplPc: pcActor()/pcDriver() and the CfObjectImplPc18 view (plus 3F60V80/Sub3E9C/Sub3E9CData/27C/SubV10/ED4/149154/Pc8/2A4Sub/2A4Res/3380/298Res/Tgt/2F4/Pc14/Pc98) are gone. mActor is used directly as CfObjectActor; MapFx_ResolveOwner already returns it; getCfObjectPc returns the real cf::CfObjectPc*. The view's slot indices were wrong past 0x308 (v314 compiled to 0x310; retail is 0x314 = initStatusCounter; v368/v5A8/v5AC are 0x5C0/0x5A8/0x5AC per retail), and so was v100 (retail 0x108 = getActorLevel) and the mSub sf220 slot (compiled to 0x214; retail is 0x220 loadResourceById). Real names fix them: driveRequest +2.7, dispatchRequest +2.0, actParamNop0 +2.2, driveTransition +1.7 (also restores the missing 0x200000 arg on setStateBitFlag).
- The CfObjectImplPc18 mArts (+0x08) is the CBattleState base; field_04 is CActorState::unk4 (CObjectState*, qualified because CfObjectMove's unk4 is ambiguous); field_3380 is the CAIAction base (+0x210/0x214 = ring.queue.head/count, +0xADC = trailer.unk00).
- getTensionStatus() returns &CActorParam::unk3358, a 0x1C-byte CfMapItem (advanceItemTimer/initItemNotch already treat it that way; field_02 indexes data[], field_10_f scale). Callers now cast to CfMapItem*. FOLLOW-UP: declare `CfMapItem unk3358` in CActorParam and return CfMapItem* (affects the CActorParam ctor shape; CtrlObjectParamF2F4View and CMenuBattlePlayerState's s16 pair cast fold into it).
- CActorParam_UnkStruct1: unk8 is u32[16] (participant ids; no other users), and UnkStruct2 gains field_76. UnkVirtualFunc130 callers cast its void* to CActorParam_UnkStruct1* (return-type fold still pending).
- CCharEffectEne: the +0x4594/0x4598 reads are CfObjectMove::mField6F8[] through a real static_cast down to CfObjectActor (no hand -0x3E9C). The partner model is CScnItemModel, and vfuncA8 returns IEffectAct*. CCharVoiceMan: the player's mSubObj38 is a CfObjectImpl (hasAnyFlags 0x800).
- CfObjectImplMove::mDriver is cf::CfObjectMove* (func_800BBC0C's real return). The CfObjectImplMoveSubObj/CfMoveDriverSubObj/CfDriverSlot120/CfMoveFieldE4/CfObjectImplMoveData views are deleted; field names map to CfObject/CfObjectMove members (mSomeId → mTarget[0], mPresentFlags → field_0x6C, field_0x70 → mTarget70). Zero score delta across the 7 CfObjectImpl* TUs.
- Remaining views in the family: CfMoveEventObj/CfMoveEvt98/CfMoveEvt60/CfMoveEffObj over mSubObj98 (CScnItemModelNw4r), CfObjectImplPcBattle4 (CObjectState; also used by CCharEffect/CCharVoiceMan), CfObjectImplPcSub (mField378), CfObjectImplPcEffObj (createNpcActor/createBattleActor results).
- CfObjectImplEne TU (cp233): mActor accesses go through cf::CfObjectActor (CfImplEneBattleObj/Battle4/Field3F60/Sub/Field3F34 views deleted). Slots map to real virtuals by retail offset (0x8 setStateBitMask, 0xC checkStateFlags, ...; table in commit). Retail re-reads `mActor` (lwz 0x18(r30)) at every use in onBattleChange/syncTargetArrow, so those functions use `mActor->` directly with no cached local (+9.9/+2.5). updateState keeps its locals because the direct form drops it from 100 to 97.9. Decide this per function. CfMoveEventObj (setTalkLevel slot 0x5C) stays a view: retail mangles vfunc5C as Fv but callers pass f1, so the real signature needs a CScnItemModelNw4r header change first.
- cp234: cached `cf::CfObjectActor* x = mActor;` locals were tested one function at a time against direct `mActor->` re-reads. Kept: Pc dispatchRequest/onBattleChange (one local each) and Move driveTransition (actor/ac1/aT2). Every other candidate lost score, so retail caches there; the locals stay.
- CCharEffect::mBattleObj and the CCharVoiceMan voice source are cf::CfObjectActor*. HpVoice_FindBySubState's real return is CfObjectActor* (CVS_THREAD_HP.cpp). Their +4 "Battle4" view was CActorState::unk4 (CObjectState::getStateData, slot 0x30).
- Effect objects returned by createNpcActor/createBattleActor/loadResourceById are cf::CfObjectEff. Slot 0x194 is setEffLockFg_ and slot 0x9C is CfObject_setMoveTargetVec (CfObjectImplPcEffObj/CfMoveEffObj deleted). The factories still return void* in include/kyoshin/cf/CfGameManager.hpp (FOLLOW-UP: their real return types).
- fireActorEvent918 is (CfObjectActor*, CBattleStateEntry*, u32). The 0x34-byte stack records (CfObjectImplPcEffArg, CfWalkSpawnRec, CSuddenCommuCmd, Func800EA9A8_Arg5) are CBattleStateEntry. BattleCmdEvent in CBattleManager.cpp is the same record (FOLLOW-UP), and so is BattleObjAccessor → CfObjectActor (field_3f00/3f10/3f28 = mFlags68/field_0x74/unk8C_3).
- Pc dispatchStart: retail's cmpwi-after-lhz chains are switch statements on the u16 id, not an id() accessor plus a goto chain. Rewritten as three switches: 100, no view.
- The battle-manager actor-list counts walk the raw _reslist_node chain from mStartNodePtr with getInstance() re-called per list. reslist::size() loses because its iterator != emits subf/or/rlwinm. CfBattleChainNode deleted.
- CfObjectImplPcSub (mField378) stays a view: retail allocates CPcEffect07 and keeps its +4 IPcEffect base, but forwardVf0C passes 4 args through slot 0x0C while IPcEffect::getSchedHolder is mangled Flll. The real interface type is unresolved.
- getNonZeroSlot1 is CVision::getActiveSub() (this in r3, returns &sub when sub.field_00 != 0). CBattleMan_FetchVisionObj returns cf::CVisionSub*. Folded views: E484_VisionPair, CfObjectImplPcEA444, CfWalkEA444, CfImplEneTarget, CfMoveBMId, CfMoveBM824, MenuVisionBattleData, BattleTargetView. ScMain (code_800F42AC) duplicates CVisionSub field for field; the merge is next.

### 2026-12-14 cp235 — code_800F42AC TU is cf::CVisionSub members
- ScMain was a view of `cf::CVisionSub` (CVision+4, size 0x834). The eight free functions in
  code_800F42AC.cpp are now members: `getRoundedMetric`, `getRatio`, `reset`, `getSummedInt`,
  `isDistinctFrom(CfObjectActor*)`, `decodeFlagPriority`, `getSubObject()` (returns
  `CVisionSubRef*`), `getOptSubObject`. Symbols renamed in all regions and targets. All 8, plus
  `previewBattleDamage(CVisionSub*, …)`, stay at 100.
- Views folded: CVisionBtlSlot, CVisionRefObj, BattleMgrResult (CMenuEnemyState), the pluginUnit
  CfUnknownSub/CfCode800F42AC decls, ScMain casts in CMenuVision/CfObjectImplMove. The CfObjectImplMove
  no-arg `CfCode_GetSubObject()` stale-r3 view is now `bmId->getSubObject()` (retail passes bmId in r3).
  `CVisionSubRef::field_77` (move-request id), `field_42` and `CVisionSub::field_828[2]` were declared.
- isDistinctFrom: MWCC commutes an integer `!=` between a call result and a local (cmplw r30,r3),
  while retail has cmplw r3,r30. A pointer compare keeps source order, so the operands are compared as
  `void*`, the same form CBattleManager.cpp:7099 and CArtsParam.cpp:645 use for getSelfObjectId. Follow-up: slot 0x4C
  (`CObjectParam_getSelfObjectId`) may really return a pointer-like handle; retype it when evidence turns up.
- Still open: pluginUnit compares `getSubObject()` against `CActorParam_UnkStruct2*` (likely the same
  type as CVisionSubRef, to be folded); CMenuVision reads `getSubObject()+0x5E` raw.

### 2026-12-14 cp236 — CBattleManager view sweep (part 1) + FetchVisionObj callers
- FetchVisionObj callers (CAIAction, CtrlAct, CtrlRemote, pluginBtl, CTaskREvent, CCharVoiceMan) use
  `cf::CVisionSub*` and its fields directly; the CVoiceBtlSlot view was deleted. Zero delta.
- The 0x34 event record is `cf::CBattleStateEntry` everywhere in CBattleManager.cpp; the BattleCmdEvent,
  BattleEvent, BattleEventData, BtlEvent and BtlStatusEntry views were deleted.
  - In emitBattleMoveEvents the recursive event is a struct copy `CBattleStateEntry buf = *evt;` (retail copies all
    13 words with lwz/stw), so the field-by-field copy went (+0.96).
  - BtlEvent's `mVal14` was s32, but retail stores a halfword (sth) at +0x14, which is `unk14`. That changes processBattleMove
    by -0.15 (alignment noise in a 75% function; the gate passed).
  - Not done: func_800EC918's `BattleEventWorkspace` plus `copyBattleEvent*` word-copy helpers. A struct assignment grows
    the frame by 16 bytes (89.99 → 87.58), so the workspace or frame layout needs its own investigation first.
- Actor views: BattleObjAccessor → `cf::CfObjectActor` (+0x3F00 = `unk64`, +0x3F10 = `field_0x74`, +0x3F28 =
  `unk8C_3`). sendActorEvent, applyHitStop9/10 and handleMoveType45 now take `CfObjectActor*` (renamed, all 100).
  DB4FC_EnemyObj, D81A8_StatusListView → `CfObjectActor` (CBattleState methods called directly).
- Move-block views → `cf::CActorParam_UnkStruct1`: BattleMoveObjAccessor, DB4FC_MoveBlock, BattleTargetData, DB0FC_MoveTable,
  D7D24_Obj (findFreeBattleSlot renamed), BtlMove, E85F0_Move, D81A8_SourceView, BattleMoveData (func_800DCB54 renamed).
  `unkB8` is `u32*` (findFreeBattleSlot's entry block). Arts views → `CActorParam_UnkStruct2`: BattleSubObjAccessor,
  BattleSrcObjAccessor, E1B5C_TargetObj, DB4FC_ArtsObj, BtlSubParam (UnkStruct2 gained `field_58` and `field_5A`).
- `CActorParam_getBattleParams` (0x224) and `getArtsDataBlock` (0x20C) return `CActorParam_UnkStruct3*`; the base
  implementations return `&unk17E4` and `&unk1650`. BattleParamData and BtlStatusPc were deleted (+0x70..0x73 = `unk70[n].unk0`).
- findActorByKind pass 2 is `mActorList3.size() == 0` (100; the BMSentinelView self-alias is gone). Calc-damage's
  +0x20AC read is `mChain.mChainCombo.mGauge.mVal1`.
- Still open: E2A9C_BattleMoveData mirrors UnkStruct1 field-for-field, but its struct copies (previewBattleDamage,
  preCalcTotalDamage, followUpBattleMove) only match through the view's nested-struct grouping. With UnkStruct1's union
  layout they drop to ~55. This suggests the real UnkStruct1 has those groupings rather than the w/q alias union;
  reconcile it with CActorParam_UnkVirtualFunc137's copy before folding.

### 2026-12-14 cp237 — CBattleManager view sweep (part 2), CAttackParam and CAIActionSlot folds
- `CActorParam_UnkStruct1` has plain members; the w/q alias union is gone. The union was what turned the 0xBC
  struct copies into a block-copy loop; plain members give retail's lwz/stw pairs. Results:
  CActorParam_UnkVirtualFunc137 → 100, initBattleActorState +17, dispatchBattleMove +30.
  - E2A9C_BattleMoveData folded onto UnkStruct1 (the open item from cp236 is resolved).
- Battle-move cascade: these now take `cf::CfObjectActor*` / `cf::CActorParam_UnkStruct1*` (renamed):
  emit*/dispatch*/followUp*/process*/prepare*/evalBattleTarget, register/unregister/initBattleActorState,
  clearActorStatus, broadcastBattleDamage, preCalcTotalDamage, func_800F3970, func_800EC918, applyHitStop9/10,
  runBattleEvent and clearEventNotify.
  - dispatchBattleMove has retail's argument order `(actor, action, src)`.
  - broadcastBattleDamage compares the object id as `void*` because MWCC commutes integer call-vs-local compares.
  - Redundant `mgr = this` aliases were removed (they stole coloring; unregisterBattleActor back to 100).
  - ocUnit BattleEventWork and CtrlAct CtrlActFxReq → CBattleStateEntry; pluginBtl's BtlUnitIdView was deleted.
- func_800DCB54: the u8* atkB/tgtB bases are now typed accesses: `trailer.entry.flags` (+0x3E6C), `unk1528` (+0x1530),
  `CActorState::unk4` and `CfObject_getPosVector()`. BattleVec, Vec3f → `ml::CVec3`. Zero delta.
  - dist3D is `*pb - *pa` (CVec3 operator-; processBattleMove +1.6).
- `CActorParam_UnkStruct2`, BattleMoveSubData and CVisionSubRef were all views of **`cf::CAttackParam`** (the arts
  record whose vtable is at +0x84). They are deleted: `UnkStruct1::unk50`, `CVisionSub::field_0C`/`getSubObject()` and the
  slot word +0x18 are `CAttackParam*`.
  - Retail loads +0x4C/+0x68/+0x6A with lha, so those members are s16.
  - +0x42 stays u8 (filterArtsGroup needs lbz). forwardVisionShowRequests compares `(s32)unk42 == 1` (retail cmpwi, +0.3).
  - `getAtkParam` returns `CAttackParam*`. pluginUnit/CMenuVision raw +0x77/+0x5E reads are named.
- E484 views: the enum-cast object is CfObjectEff (`unk8C_3`, `mField9C`). `getEffectTask()` returns `CTaskGameEff*`
  (`field_0x6C`). CBattleManager uses the real `bindIndexedEffect(int, void*)` declaration (its int casts are gone).
- **CAIActionSlot** is `{u32 unk00; CAIActionEntry entry; s16 unk12; f32 unk14; CAttackParam* unk18; u32 unk1C}`.
  - The nested 0xE-byte entry reproduces retail's copy order (0x00, the 0x08/0x04 pair, 0x0C, flags...). Probe-verified, and
    it gave UnkVirtualFunc1/2 → 100.
  - Queue buffer/slots are typed and ring code indexes `buffer[i]`; retail's `idx = pos % cap; next = (idx+1) % cap`
    shape gives aiRingCompact 73 → 93 and ringConsume 55 → 68.
  - BattleAIActionSlot, CVisionFxParam(+Mid), CtrlRemoteCmd20, CfMoveAcReq(+Body), CtrlActActionEntry and
    CtrlActEntryObj were deleted. CtrlAct dispatchEntry/runArtsAttack were renamed. CfFloat7C → `CAttackParam::unk7C`.
- Still open:
  - The memset pairs (`+4, 0xE` then `0x20`) and the CAIAction ctor loops are inlined constructors: CAIActionEntry
    `memset(this,0,0xE)`, CAIActionSlot `memset(this,0,0x20)`, a queue ctor, and the ring's `unk4(0)`. With real ctors the
    CAIAction ctor matches except one coloring: the loop-1 pointer gets r30, retail r31. Six body orders and ring-vs-queue
    ctor placements didn't fix it, so the ctors were reverted to keep ✓. Next idea: oracle `regalloc_explain`
    on vreg34/47.
  - CtrlAct's +0x2A4 block (CtrlAct.hpp, mField08..mFieldB8) is another `CActorParam_UnkStruct1` view
    (mField50 = CAttackParam*).
  - BattleEventWorkspace and E1B5C_Snapshot/Workspace are frame-layout views; they need a stack-layout investigation.
  - Call-site casts that remain because the callee's object is still a view: CtrlActPlayerView, CFunc8008B580Obj,
    CVisionObjV/CVisionBattleObj and CVisionFusion::field_3380. CVision `(u8*)obj + 0x3e74` → trailer.unk18 slot read.

## cp238 (2026-12-14) — move record + CtrlAct TU

- `CActorParam_getMoveRecord()` (slot 0x2A4, `&unk3298`) returns **`CActorParam_UnkStruct1*`**. Every caller view of
  that block is folded: CfWalkVf2A4Result, CVisionPrmHolder/CVisionPrm, CtrlPlayerSub2A4,
  CChainCombo_ArtsCategoryHolder/ArtsCategory, CChainArtsId, CChainArtsCat77, CChainGaugeCnt44, CVoiceVf167Res,
  UnkVoiceWork, UnkWorkObj/UnkEquipData and CtrlActSub2A4/CtrlActAtkParam. Their +0x50 objects are `CAttackParam`
  (+0x28/+0x3E/+0x44/+0x48/+0x76/+0x77/+0x78).
  - PickVoiceTarget needs its availability test as an inline (open-coded forms are 89–99%). It is now
    `UnkStruct1::isArtsActive()`. The `isBattleStatusKind0` / `isArtsUsable` declarations moved to CBattleState.hpp
    (their defining TU), and CBattleManager's int-returning duplicate is gone.
- **`UnkStruct1::init()` order fixed**: scalars, then the unk8 and unk84 wipes, then flags. The previous comment said "unk8
  wipe second", but retail's updateBattleAction prologue, the CActorParam ctor and CtrlAct's three resets all set up the
  0x40 memset after the scalar stores. CActorParam ctor 80.4 → 84.4. CtrlAct's three hand-written resets are `init()`
  (dispatchEntry stays 100).
- runArtsAttack's snapshot/restore is a struct copy (`UnkStruct1 snapshot(*sub)` / `*sub = snapshot`), 73 → 95.
  - Retail fetches the vision sub once.
  - The flag test is 0x08000000 (we had 0x10000000) and the OR masks are 0x40000800/0x40000400 (we had 0x40008000/0x40004000).
    These were real constant bugs.
  - b9 range is `5 <= b9 && b9 <= 0xc` (two cmpli), `(s32)unk42 == 1`, and the range-byte test is a materialized bool.
  - Callback arg is `&CBattleManager::getInstance()->mVision` (+0x219C; the CtrlActBattleSubView view was wrong).
  - Result: 98.8. Left: r5 vs r3 for the clearStatusId `this` around the 0xEA compare.
- **CtrlAct::mPlayer is `CfObjectActor*`** (CtrlActPlayerView, PlayerTable, ArtsTable, CtrlActBattleEntry(+Obj) and
  CtrlActSrc deleted). Offsets were mapped with a clang `-fdump-record-layouts` dump of CfObjectActor:
  - +0x1530 `unk1528`, +0x3388 `ring.unk4`, +0x358C.. `ring.queue.*`, +0x3E6C `trailer.entry.flags`,
    +0x3ED4 `mSubObj38`, +0x3F00 `unk64`, +0x3F10 `field_0x74`, +0x3F60 `mTarget[0]`,
    +0x44D8 `mColi.field_0x24[3]`, +0x455A `mColi.field_0xb2`.
  - The 32-byte battle-list entry is `CAIActionSlot`.
  - The slot-0x20 "arts table" call is `CBattleState_clearStatusId`.
  - Retail calls slot 0x70 on **`mSubObj38`** (`rebindHandler(entry.unk00)`); the view dispatched through the player's
    vtable.
  - CActorParam slot 0x1C0 is a no-arg `f32* CActorParam_UnkVirtualFunc75()` (renamed Fi → Fv). ocUnit's
    setActorStatusSelect was calling a different vtable: its object is the `dynamic_cast<CfObjectMove*>` result, so the
    call is `CfObjectModel_setModelVisible(b != 0)`. `CActorParam_setStatusSelect` was deleted.
  - aimVoiceOwner: src is a `CfObjectMove*` and the hand de-bias is `static_cast<CfObjectActor*>(src)`, 95.6 → 97.9.
    The other three `(u8*)p - 0x3E9C` de-biases are `static_cast<cf::CfObjectActor*>` (zero delta).
  - testFacingGap/tickTargetAct renamed (CtrlActSrc → CfObjectActor).
- Still open in CtrlAct:
  - CtrlActChainObj: the getEffOwner result's +0x45C0 (past CfObjectActor, so a CfObjectPc-or-larger object) and the
    CPartsChange actor table's +0xA0. Both need the CPartsChange/getEffOwner APIs typed.
  - CtrlActBm2: CBattleManager slot 0x2C, `CBattleMan_TickVision(CVisionObjV*, CVisionObjV*)`, still declared on
    views.
  - `aiActionUpdateEntriesDelta` / `aiActionClearBlockADC` / `aiFetchAction` are void* free functions over CAIAction.

## cp239 (2026-12-14) — CVision view sweep + CVisionSub as UnkStruct1

- CVisionSub's 0x10 block and `items[10]` are `CActorParam_UnkStruct1` (implicit copies match retail);
  CVision holds `CVisionSub sub[4]` constructed implicitly. `reset()` re-inits only `items[0..4]`,
  per retail — not a bug.
- `CActorParam_Bitflags` has a ctor (`flags = 0`): it reproduces retail's array-ctor shape
  (`[0]=0; loop [1..]`). evalBattleTarget's snapshot is a copy-constructed local for the same reason.
- `CActorParam` slots 0x29C/0x2A0 are `getStatsEntry(int)`/`getStagingStats()` returning UnkStruct1*.
- setupVisionEngagement: the set mirrors teardown's clear, `gmGameFlags |= 0x04000000` (was 0x400,
  a real constant bug); per-actor blocks are `&unk20D4[i + 2]`; the duplicate/free-slot scans are an
  inline `CVision::findSub(u32)` (95.6 -> 99.3).
- Follow-up (in progress): `UnkClass_801A3728` (CVision ring), `CAIActionSlotQueue` and monolib's
  `CMsgParamRing<N>` share one `{T data[N]; T* ptr; front; count; capacity}` layout, and CVision's
  driveVisionRingFx and CAIAction::ringConsume use the same remove-at-index (shift the shorter half).
  That points to one fixed-ring template; stage it CVision + CAIAction first, monolib last.
- `getActiveSub()` callers before its out-of-line definition keep the hand-inlined form (MWCC cannot
  inline a later definition).
- CMenuVision still has the CVisionObjV `field_3F28` views and raw-vtable helpers (next TU).

## cp240 (2026-12-14) — CVision TU (fixed_ring, members, semantic fixes)

- `mtl::fixed_ring<T, N>` (`libs/monolib/include/monolib/util/fixed_ring.hpp`) is the shared ring:
  CVision's `unk261C4` (`fixed_ring<CVisionU32F32U32, 8>`, emitted dtor 100) and CAIAction's slot queue
  (`CAIActionSlot.hpp`) use it. Evidence: identical `{T data[N]; T* ptr; front; count; capacity}` layout
  and the same erase-at-index body (shift the shorter half) in driveVisionRingFx and ringConsume.
  CMsgParamRing (monolib) still needs converting.
- CVisionSlot ctor/dtor are inline class members: retail emits them right after `CVision::CVision`
  (first use), ahead of the fixed_ring dtor (text-order gate).
- Regain item: `__ct__Q22cf9CAIActionFv` lost ✓ on the fixed_ring conversion (user-approved loss).
  CVisionSlot ctor sits at 99.88.
- Members now: `installVisionStateCallback`, `routeVisionSlotFx`, `driveVisionRingFx` (CVision);
  `checkFlags_48000`, `getE24Bit22`, `getE24Bit18` are `CfGameManager` statics. Evidence: every
  caller evaluates `getInstance()` first and discards it. Still to fold: `CfRes_checkFlags_2000400`
  and the extern "C" `isFlag20Set__Q22cf13CfGameManagerFv` hack in CfGameManager.cpp.
- Correction to cp239: MWCC *does* auto-inline `getActiveSub()` at call sites before its out-of-line
  definition, so every hand-inlined `sub[0].field_00 == 0 ? 0 : &sub[0]` select is now a
  `getActiveSub()` call.
- `isState()` matters: it takes the StateFunc by value, so retail copies the ptmf to the stack and
  materializes the bool (cntlzw). The raw `mState == &X` compare in driveVisionRingFx was the cause of
  the 16-byte frame gap (97.93 -> 99.77).
- Semantic bugs fixed in this TU (they were not just matching noise):
  - driveSubVisionFx: setup runs when `field_2619C == 0` (was inverted); a null active sub returns
    without teardown; only event 1 is guarded by `isVisionSlotAnimating(1)`; the time step is `t += 0.5f`.
  - tryEngageVisionCutscene: the arts gate returns 0 when `unk3C == 0` (was inverted); added the
    missing player-0 battle-lock check; shared bit 0x335e must be *set* (was inverted; retail
    `cntlzw; rlwinm.; beq`).
  - manageVisionSlotFx: progress-bit pairs clear only their own bits (the old `&= 0x1CE` masks also
    wiped the high flags); the 0xf/0x9/0xb/0xc status checks belong inside the 0x2 block.
  - `CAttackParam::unk78` "first flag" tests are `& 0x80000000` (MSB), not `& 1`. Check CArtsParam.cpp
    for other `unk78 & 1` tests.
  - ringConsume clears with `&= ~1`; the ring trigger/head shift was fixed with the fixed_ring move.
- Open in CVision:
  - routeVisionSlotFx 97.36 (case-3 stage constant-prop, the `rates.f[mode-1]` index fold).
  - matchVisionModelCallback 97.88 (struct copy schedule).
  - tryEngage 98.67: MWCC folds `mode > 0x16a && mode < 0x178` into `subi; cmplwi 12`, but retail
    keeps two signed compares. Tried `!(a||b)`, nested ifs, `else if`, and a bool local; none worked.
  - setupVisionEngagement 99.34 (findSub reg swap; `getVisionFaderRate` compare order).
    `getVisionFaderRate` is still a free function and is probably a CAttackParam inline.
  - driveVisionRingFx 99.77: retail has `beq +8; b end` after getE24Bit22. Tried switch label and
    if-form variants.
- Still open, outside the TU: the `aiRebootAction/aiRingPrepend/aiFetchAction/aiActionClearBits0006/
  aiAppendToRing` void* extern "C" decls in CVision.cpp (CAIAction pseudo-members); the ChainTmr_*
  free functions on `unk20C8`; CMenuVision (next TU).

## cp241 (2026-12-14) — CAIAction pseudo-members, CfGameManager flag statics, unk78 MSB

- CAIAction's free-function family are now members: `ringPrepend`, `ringCompact`, `ringAppend`,
  `storeEntry` (typed entry fields, still 100), `resetEntries`, `fetchAction` (stub, unmatched),
  `clearRingBits0006`, `rebootAction`, `installArts(u32 sel, u32 unused)`. Every retail caller of
  installArts passes a second word (0 or 0xD) that the body never reads. All the void*/extern "C"
  declarations in ~10 headers are gone. The "different syntax families stop MWCC from CSE-ing
  +0x3380" tricks in CfObjectPc/CfObjectEne/pluginBtl were not needed: implicit base conversion
  per member call reproduces retail's recomputed `addi r3, rX, 0x3380`.
- CfObjectImplPcRec90 was a CAIActionSlot view (its two memsets are the entry/slot ctors).
  CSuddenCommu's voice loops de-bias with `static_cast<CfObjectActor*>(static_cast<CfObjectMove*>(…))`
  (retail inlines the de-bias, so MapFx_ResolveOwner would add a call). The rest of the
  CSuddenCommuActor view (58 uses) is still open.
- CfGameManager: isFlag20Set/isFlag10Set/enableFlag10/enableFlag20/enableFlag40/isFlag010000Set/
  isControllerReady/isAllEventsDone are static (no retail caller passes an instance). The extern "C"
  `…__Q22cf13CfGameManagerFv` shims are gone. `func_8008372C(const char*, const char*, u32)` and
  `func_80084CA4(u32, u32, u32, bool)` got their real manglings; code_800B06A4's `buf120` is two
  0x14 script names. `CfRes_checkFlags_2000400` stays a free function (no getInstance evidence).
- `CAttackParam::unk78` bit-0 tests in CArtsParam/CBattleManager were MSB tests (retail `clrrwi.`).
- Still open in CfGameManager.cpp: about 30 more extern "C" mangled-name shims. The
  setObjectFlags64/setObjectFieldA8 family are CfObject/CfObjectEff setters. They are emitted after
  their first caller (the TU builds with `-inline noauto`), and are reached through the
  `Unk80EE4Data` fake-vtable shim and the `spawnFromRecord`/`mapKindToSpawn` return-type mismatch.
  That needs the spawn path typed (spawnMaskedObject's return type) first.

## cp242 (2026-12-14) — CChainTimer TU: CChainState merge

- `cf::UnkClass_800D8DBC` (CBattleManager::unk20C8) and the hand mirror `cf::CChainState` were the
  same class. The placeholder header is gone; CBattleManager holds `CChainState unk20C8`. The
  ChainTmr_* free functions are CChainState members (Tmr_Reset/Update/CheckArts/Start/GateArts/
  StartUsable). The ctor/dtor symbols got their real names, and the stale eu/jp names for
  Advance/SetActive/IsUsable/ScanUsable were renamed to match us.
- `Flusher<T>` is `{T* mObject; s16 mCounter; vptr}`. Retail's ctor zeroes only mObject (CChainState
  ctor 97.9 -> 100).
- Callers in CtrlRemote, CMenuArtsSelect and code_8018F8D8 (CfCmd_PickChain) use
  `CBattleManager::getInstance()->unk20C8.Tmr_*`. Retail reloads the instance at the
  Tmr_StartUsable call in CfCmd_PickChain (+0.14). BmView90940 lost its 0x20C8 field. The rest of
  that view (0x194/0x1AA/0x261A4/0x28354) is still open.
- Residuals: Tmr_GateArts 77.3 and Tmr_ScanUsable 96.3 are the wall-class-13 range fold (retail
  keeps two signed compares; this compiler folds them to cmpli 7). Tmr_Update 91.9 is float
  scheduling in the wave interpolation (the CVec3 operator form is worse: paired singles).
  Tmr_SetActive 99.6 is a target/voice and delta/d register swap; declaration-order swaps don't
  move it.

## cp243 (2026-12-14) — CSuddenCommu TU

- Views folded: CSuddenCommuSub4, Body36C, CSuddenCommuActor, MoveData, VoiceCue, BmList, ListNode,
  BmView and ActorHead are gone. Accesses go through CObjectState::getStateData,
  CfObjectImplPc::mField36C, CActorParam_UnkStruct1 flags, CfObjectEff (the cue) and
  CBattleManager::mChain / unk20C8. CBattleManagerTail (CChain.hpp) and CBattleManagerChainGate
  (CVisionTell.cpp) were deleted.
- All 28 SuddenCommu* functions are `cf::CSuddenCommu` members. The state table is
  `static void (CSuddenCommu::*sStateFuncs[14])()`, and external callers use
  `mSuddenCommu.isStateActive()` etc.
- Ctor = `field_24 = 0; field_10 = -1; field_20 = 0; resetPairingState();`: retail inlines the reset
  and constant-folds `PlayNodeById(-1)`. initResetState = `refreshBattleActors(1.0f, 0x13);
  resetPairingState();`. The three expanded copies in tallyParty/resolvePhaseState/tickActive call
  initResetState().
- tickActive semantic fixes (87.3 -> 99.1):
  - Retail tests 0x10 (cue countdown -> zeal window, sets 0x8) before 0x8 (pad poll).
  - The 0x8 branch also ticks the cue and field_1C.
  - Commu button bits are `>>22` (classic) / `>>5`, not `>>9`/`>>26`.
  - The 0x8 branch clears 0x8, not 0x4. A missing lead player sets ended=1.
  - The busy reset is per branch (field_C == 4 vs party loop), and the camera gate is a direct `||`.
  - Returns funnel to one `return 0`.
- Data now matches retail for .sdata, .sdata2 and .rodata:
  - .sdata: the arrays were shifted one slot. sSuddenCommuGaugeBase=50 and
    sSuddenCommuSpecialPcId=4 are now defined, and the thresholds and voice ids have retail values.
  - .sdata2: every `extern float lbl_eu_80667E*` is a literal. tallyParty's int->float steps are
    signed (retail xoris; magic 0x4330000080000000).
  - .rodata: playCue's tables are file-scope `static const` sPcSlot/sPartyVoice/sPartyVoiceAlt
    (section-anchored, playCue 93.3 -> 100).
  - The us split gave CSuddenCommu's RTTI type strings (0x805050E4) to CMenuKizunaTalk; it now ends
    at 0x80505108, as jp does.
- byte_blob detector (user decision): `static const` byte tables read by name (`name[i]`) on another
  line are exempt. `&blob[0xC]` offsets still count. Landed on its own (198 -> 195 tree-wide).
- Open:
  - `field_24` stays `volatile`. Retail reloads the flag word after every test (dispatchFlags,
    clearCommuVoices). A plain u32 CSEs the load (dispatchFlags 92.5), and bitfields don't fit
    (`|= 0x24` is one ori). The final store in resetPairingState casts volatile away to keep
    retail's LR-restore order.
  - sStateFuncs: retail has a .bss array plus a 42-word copy in sinit from PMF constants after the
    vtable/RTTI list in .data. An initializer list makes MWCC fold the array into .data with no
    sinit, so sinit still copies from `lbl_eu_805339C0 + 0x30` (DEBT ptmf-order, scheduling wall).
  - tryStart 98.5 is the arg5/thresh r26/r30 swap (declaration moves don't help). dispatchAttacker
    99 is the duplicated-exit wall. tallyParty 98.9 is regalloc. tickActive 99.1: the party loop's
    found flag lives in r0 in retail (an inlined any-busy helper shape). A shared isActorBusy inline
    was worse (rearmTimer, tryStart).
  - CChainImports' CCharVoiceMan_ForwardNodeCall decl still uses the CChainBattleObjTail view.
    CfObjectEff::mFieldB0 is probably IObjectInfo*.

## cp244 — CChain views, CfObjectEff::mFieldB0, CPcEffect07 TU (2026-12-14)

- CChainBattleObjTail is gone. CChain_ReloadVoiceDispatch takes (mode, CfObjectActor* self,
  CfObjectActor* other), ProbeActorReady takes CfObjectActor*, and CCharVoiceMan_ForwardNodeCall
  takes CfObjectMove*. The CChainField3F60 word view is also gone: actor+0x3F60 is
  CfObjectMove::mTarget[0] (cf::CActParamAnimGame*), and the 0x10000 test is
  CActParamAnimGame::hasFlag10000(). No score change.
- CfObjectEff::mFieldB0 is `IObjectInfo*`. Evidence: CfObjectEff dispatches slot +0x0C through it
  for every owner (CVision, CChainEffect, CfGimmick*, CSuddenCommu, CfObjectImplMove/Tbox, and
  CPcEffect07). CPcEffect07's primary vtable group is exactly {dtor, releaseEffect}. So the
  CPcEffectBank view is `private IObjectInfo`, and retail RTTI still lists only cf::IPcEffect
  (verified: MWCC omits the private base). The weak __dt__IObjectInfo copy in CPcEffect07.o
  follows the same pattern as the existing IPcEffect one.
- CPcEffect07 TU, view-free:
  - CPcEffect07Obj is CfObjectEff. PcEffectData is CPcEffect07 itself (gpPcEffectData is a
    CPcEffect07*).
  - PcEffectActorView/ScheduleSub/SchedFetchSub are CfObjectActor/CfObjectMove: slot 0x220 is
    CfObjectMove_loadResourceById and 0x12C is CfObject_getPosSample. retail calls the latter on
    the actor without a null check; the bindPartnerO_ conversion does have one.
  - PcEffectSchedHolder is CfObjectEff (+0x94 = mChildEff).
  - PcEffectFactoryView::Create is the bank's own primary-vtable slot 0x28, the non-thunk
    createEffect. It takes 4 args, as forwardVf0C also shows, so createEffect has an unused 4th
    parameter.
  - CfObjectImplPcSub is IPcEffect: `new (heap) CPcEffect07(actor)`, `delete`, tick/update.
  - The PcEffectScanRec/SpawnRec/MatSlot record views became plain `mEntries[i]` indexing, which
    MWCC strength-reduces into the retail base+disp forms. update() needs a per-iteration
    `PcEffectEntry* e = &mEntries[i]`. countPcEffectSlots is a `for (i = 0; i < 3; i--)` loop:
    retail's typo, kept as compiled.
  - The us .data split was 0xC short, unlike jp. sSlotSampleIds {0xC8,0xC9,0xCA} and
    sEffectResIds (u16 x6) are now defined here. +80 .data, +48 .rodata; ctor and spawnPcEffect
    are ✓.
  - Removed getEffectMax/isSlotActive: unused duplicates of getEffectBankByte and
    isPcEffectSlotActive with no retail trace.
- Open:
  - dropPendingFx 97.8. Retail fully unrolls to fixed offsets with one hoisted zero and a bnelr on
    the last guard. The plain loop gives a 2x+remainder unroll like freePcEffects; three explicit
    blocks lose the zero hoist. It keeps the loop-2-plus-peel form.
  - (Done in cp245: the CfObjectEff `xxx__` shims are now members.)
  - (Resolved, no action: the "extra base-RTTI relocs" in CfObjectImplMove.o/Pc.o are a split
    artifact. `__RTTI__Q22cf16CfObjectImplMove` is a weak .sdata object (symbols.txt) that the
    split assigns to CtrlPc.o, so the retail Move.o only references it as UND. The weak copies
    the decomp emits per TU are deduplicated at link.)

## cp245: CfObjectEff shims become members (2026-12-14)

- The 13-char `xxx__` helpers in CfObjectEff.cpp touch CfObjectEff internals (mChildEff, mFieldAC,
  mFieldB8, mFlagsA4), so they are CfObjectEff members. The names keep the existing truncated
  convention (`setChildFlag_` and `testFlagA4___` were already members).
  - Instance members: setChildB59__, setChildScl__, setChildF50G_, setChildV40__, setChild5CFl_,
    setChild34Sc_ (`const ml::CVec3*`), bindPartnerO_ and setTargetObj_.
  - Static members (they walk the global effect chain, not `this`): notifyDetach_,
    detachTrgPrt_ and reattachTrg__.
  - CfObjectEffSymbols.hpp was deleted. All codegen is unchanged, and the CfObjectEff TU is all
    100.
- Views removed along the way:
  - CVisionEffect → CfObjectEff.
  - CChainEffect's CChainObj view → CfObjectEff.
  - CfGimmickLock::actor() → `field_78`, which is already `CfObjectEff*`; its +0xB0 back-pointer
    is mFieldB0.
  - CCharEffectData::field_304 is an `ml::CVec3` scale.
  - CfObjectImplMove's CfMoveVec3f scale locals → `ml::CVec3`.
- CfRes_findEntryById/CfRes_findKypEntryA have one canonical declaration in IResInfo.hpp
  (`ResInfoEntry*`). The three local copies are gone, and CfObjectEff::mFieldA8 is a
  `ResInfoEntry*`.

## cp246: getEffOwner__ is the CfObject → CfObjectEne downcast (2026-12-14)

- `cf::CfObjectEne* getEffOwner__(cf::CfObject*)` is declared once, in CfObject.hpp. Its body
  is `static_cast<CfObjectEne*>(obj)` gated on unk64&4, and it matches retail byte for byte.
- It is defined at the top of CfObjectEne.cpp, not in CfObjectEff.cpp. Retail places it after
  CfObjectEff's @144@ thunks, which MWCC emits at the end of a TU. The CfObjectEff/CfObjectEne
  .text split moves to 0x800AE12C (us/eu) and 0x800AD860 (jp).
- Removed the three spellings it had: `getEffOwner____FPv` extern "C", `void* getEffOwner__(void*)`
  and `getEffOwner(void*)`. The last one mangled to getEffOwner__FPv, a symbol that does not
  exist.
- Views folded into CfObjectEne fields:
  - EneChainObj: type is unk8C_3, id is field_0x45c0.
  - CfResEneObj: unk3374, field_0x45ca.
  - CfObjectImplEneFlag, CfObjectMoveAD86View, CAIChDataView, AD860Result, EnemySlotListEntry
    (field_0x74), CHelp_EnemyEnableObj/Sub (slot 0x74 is CfObject_isMoveActiveNow), and
    CtrlActChainObj.mField45C0.
- Semantic fixes found along the way:
  - CfGameManager's enemy sweep calls CActorParam_refreshBattleStatus (primary slot 0xB8). It
    was calling CfObjectColl::copyCollPosition.
  - CTaskREvent's fade calls CfObject_syncModelRate (CfObjectMove slot 0x168).
- gpBdatFetchCache is declared once, in CfBdat.hpp (`void*`).
- Open:
  - code_800B06A4 still casts the result to B8D5CObj. Its vf1C/vf1D/vf58/vf5B/unk2B slots need
    mapping to CfObjectMove virtuals, and CfObjectEne.hpp can't be included in that TU yet.
  - findObjectById returns `void*` in about 10 headers. The real return is `CfObject*`.
  - CTaskREvent's REvtActor/REvtMoveSub views still cover the getCfObjectPc path.

## cp247: CCharEffect TU members; CCharEffectEne split into four retail TUs (2026-12-14)

- `cf::CCharEffect` is a real class with members and virtuals. The old views and free shims are
  gone: `::CCharEffect`, CCharEffectSlot/SlotSub/Data/Mgr, CfSubObj38Slots, CCharEffectHelpers.hpp
  and include/kyoshin/cf/CCharEffectEne.hpp. `updateSlot` and `update` now match (both were ~0%).
- Retail CCharEffectEne.o is four TUs: CCharEffectEne/Npc/Obj/Pc.cpp. Evidence: each class's
  .rodata table is directly followed by its typestr, and the classes are 8-byte padded from each
  other. Their vtable/hierarchy pairs and RTTI are also laid out per class. Each TU now owns its
  `s<Kind>EffectIds` table, which is `static` (scope:local in all regions).
- Owner-approved allowances (2026-12-14):
  - `ban:scalar_ptr_alias +5` in updateSlot. It selects bit-word pointers per bank: one `addi` per
    word and a single `idx >= 32` branch. The sibling slot functions use the same shape.
  - `lost` on detachBySubId (98.84). The old match came from a reinterpret_cast walk over `this`.
    The member loop differs only in register allocation: retail puts the induction temp in r29 and
    `act` in r30, and ours swaps them. Nine variants failed to fix it. Regain it if a
    declaration-order/temp shape turns up.
- Open:
  - Bit-word declaration at 0x2A4–0x2C8: ten scalars, `u32[2][5]`, or a five-word struct ×2 all
    give identical bytes. Keep the scalars until another TU shows the shape.
  - `.sbss lbl_eu_80664228` (the default CfObjectModel target in registerSlot) is still an
    undefined extern.
  - applyEffect passes `(u8*)mManager->mTarget[0] + 0x10` as a CActParamByteList*. The real member
    still needs to be found.
  - `eff->mFieldB0 = reinterpret_cast<IObjectInfo*>(this)`: retail RTTI gives CCharEffect no base,
    so the mFieldB0 type is probably wrong (it holds either an IObjectInfo or a CCharEffect owner).

## cp250: CfObjectTbox real vtable; CChainCombo/CChainGauge members (2026-12-14)

- CfObjectTbox's vtable (0x80534FB8, 0x228) belongs to CfObjectTbox.o; JP's splits already said
  so. The US split now gives CfObjectTbox.cpp that .data range, and the compiler emits the vtable
  from the real class. The 138-entry hand array and 135 pre-mangled externs are gone from
  CfResTboxImpl.cpp.
- To make that vtable come out right, CfObjectObj's `reset`/`update` became the slot 0x48/0x60
  virtual overrides (`CObjectParam_UnkVirtualFunc4`/`CfObject_UnkVirtualFunc4`), and so did
  CfObjectTbox's `initTbox` (0x60). Retail CfObjectObj.o's vtable shows both overrides.
  Before this our compiled `__vt__Q22cf11CfObjectObj` had the base slots there. The Tbox ctor and
  dtor are now ✓.
- `CfObjectTbox_ForwardToImpl` became `CfObjectTbox::syncChildState(s16)`. The extern "C"
  definition and Walker's C++ `(void*, int)` declaration disagreed on linkage.
- EU splits for these units are text-only, so EU was left unchanged.
- Chain: CChainGauge has a ctor, reset() and set(float) (code_80296E20.cpp).
  CChainCombo::update/payout are members. requestCancelChain is plain C++. CChainCombo::update
  has a 99.3 residual: retail reuses r3 for the arts-type byte. Five local-order variants failed.

## cp251: hand `__dynamic_cast` calls replaced by C++ `dynamic_cast` (2026-12-14)

- ocUnit (7 sites), CTaskGameEff, pluginBtl, CfObjectImplWalker, CUIWindowManager and LODMemMan
  now use `dynamic_cast<T*>`. MWCC emits the same `__dynamic_cast(obj, vptr_off, target, source, 0)`
  call, and every changed function is byte-identical or better.
- The labels are the real RTTI records: `lbl_eu_80661CB0` = `__RTTI__Q22cf13CfObjectPoint` (weak
  copy in CfObjectColl.o, renamed). For the rest: 80661B00 = `cf::CfCamEvent` and 80661B30 =
  `cf::CfCam`; 806624C0/C8/D0/D8 = CScnItemModelNw4r / CfResPcImpl / CScnItemModel / CScnItem.
- CUIWindowManager's stand-in `IUIWindow`, `IUIWindowSubView` and `CTaskWindowFlags` are gone. It uses
  the real IUIWindow, whose 0x5C field is the window's `CTagProcessor* mTagProc` (CTalkWindow::Init).
  The cast target is CTalkWindow (field_AC). CTalkWindow.hpp's UIWin_Create{Quest,Shop,BEDE0}Win
  prototypes now match the extern "C" definitions.
- LODMemMan: `LODChildDesc` was CLight. registerChildSlot takes `(CLight*, const Mtx, int)`
  (renamed), its slot records are GXLightObj, and it calls the real LightCtlInitGXLight prototype.
  LODMemMan.o now emits weak CScnItem* RTTI copies. The linker keeps CfResPcImpl's, as in retail.
- Still hand-written (blocked on real classes): CfCam.cpp/CfCamEventManager.cpp (CfCam/CfCamEvent
  RTTI hand-defined in CfCam.cpp/CfCamEvent.cpp; CfCamFollow is `novtable`), and CfResPcImpl.cpp
  (hand CfResPcImpl vtable lbl_eu_80532774 and the RTTI tables). Each needs its class converted to
  a real one first.

## cp252: CfResPcImpl real class; CfResBuffer split into code_8018F8D8 (2026-12-14)

- `cf::CfResPcImpl` is now a real `class CfResPcImpl : public CfResImpl` with out-of-line virtual
  overrides. The compiler emits its vtable/RTTI, and the hand vtable (80532774), base lists, name
  strings and sdata RTTI pairs are gone. The ctor is `new (CfRes_getAllocHandle()) cf::CfResPcImpl(this)`
  at both callers (CfObjectNpc, CfObjectPc). Retail stores `field_00 = parent` after the vptr and
  the member inits, so `CfResImpl` gained a default ctor and the derived ctor assigns `field_00` in its body.
- `advance` uses `dynamic_cast<CScnItemModelNw4r*>` on the `loadModel` result.
- reload/advance/open/reloadStateMachine are members. The 0x30 PMF table is the function-local
  static in `ResObj_DispatchState_CCE0`, renamed `@LOCAL@…@table` to match the CfResObjImpl/CfResTboxImpl
  siblings.
- TU split: compiler vtable/RTTI data always comes at the end of a TU's `.data`. The retail area-event
  table at 805327F8 follows the vtable, so it (and the CfResBuffer map/file-event handlers
  0x80190584..) is the head of the next retail TU, `code_8018F8D8`. The table is now a plain named
  array `sMapAreaEventTable` (was a `__data_head` blob plus an opaque extern). `refreshMapAreaEvents`
  stays ✓ in the new TU.
- The retail compiler base lists 80532760/805327E0/805327EC were renamed `lbl_eu_*` → `@N`, so the
  weak-dedup view treats them as anonymous locals and drops the unreferenced weak
  `__vt__Q22cf9CfResImpl`. CfResPcImpl `.data` is now 200/200 identical.
- Allowance `data:.data 64`: the 0x40 table moved into code_8018F8D8, whose 0x240 retail `.data`
  is not yet defined, so it cannot score there yet.
- Open: reload 94.2, advance 93.2, open 91.4, CfResObj_unk5C 61.1 (all pre-existing).
- code_8018F8D8 command table: `pumpCommands` owns the 0x29-entry handler table as a function-local
  static. Any PMF cast in its initializer makes MWCC build the table at run time (guard variable,
  0xF8 → 0x4AC), so retail's handlers all shared `int (u16, u32, u32*, u32)`. 25 handlers were
  re-signed (`…FUsUlPUlUl`). None has a direct caller, and every handler that was ✓ stays ✓.
  dispatchSlotCleanup now returns its tail calls.
- CfCmd_PickChain: the hand `__ptmf_cmpr` against `lbl_eu_80532A28` is now
  `CBattleManager::isVisionState(&CVision::pollVisionSlots)` (mVision 0x219C + mState 0x261B8 =
  0x28354); 83.2 → 84.3. Open: retail `.data` has a 4-byte gap at 0x22C before that PMF constant
  (0x240 vs our 0x238), from an unidentified object, so the unit's `.data` still doesn't score.

## camreal: CfCam / CfCamFollow / CfCamEvent real classes; intf TUs merged into CfCamEvent (2026-12-14)

- `CfCam` and `CfCamFollow` are now real polymorphic classes (CfCamBase.hpp). The hand vtables
  `lbl_eu_80527260` and `lbl_eu_805272E8` and the hand RTTI pairs are gone. The compiler emits
  `__vt__Q22cf11CfCamFollow` (key function ~CfCamFollow) and `__vt__Q22cf5CfCam` in CfCam.o.
  Free "slot" functions became members: resetCamConsts, setTarget, setFov, updateFollowPos,
  resetCamEntry, initFollowState, frameDriver, postUpdate, setLookatSrc, setPosOfs, copyCamState,
  getActivePad, runCamAction and create. Tiny accessors are inline in the class.
- Merge: CfCamDirectionIntf, CfCamLookatIntf and CfCamTargetIntf are one TU with CfCamEvent.
  Retail CfCamEvent.o holds all three leaf vtables and RTTI, plus getCamIntf's three function-local
  statics (`@GUARD@/@LOCAL@getCamIntf…@sDirection/@sLookat@0/@sTarget@1`), so the leaf methods
  were compiled there. `CfCamIntf` is abstract. Its unreferenced weak vtable is dropped by the
  weak-dedup view.
- CfCamEvent: the 0x34 block at +0x25C is a `CfCamEventState` sub-object. Retail addresses
  resetCamConsts/getDir/setRotX/setRotY relative to `this+0x25C` held in one register. An inlined
  member `this` gets copy-propagated by MWCC, so the shape is an explicit local pointer to the
  block. `mType` is u32 because retail's 16..43 range test in cfCam_nop07C0 is unsigned.
- CfCamBlock48 is the 3x4 view matrix (rows right/up/dir, each with a translation term). It is
  typed by rows rather than padded with `u8[0x20]`.
- symbols.txt (US/EU): the hand blobs were split into vt + `@17478` base list, and
  `__vt__Q22cf5CfCam` + `lbl_eu_80527358`. The latter is retail's own unreferenced copy of the
  nw4r AcosRad/FSqrt assert strings. Base lists and type-name strings are renamed to `@N`.
  JP has no labels for those data symbols, so only the function renames applied there.
- Allowances: 3× `merge:CfCamEvent`; `CfCam split:CfCamEvent` (the weak inline accessors are
  emitted at the tail of CfCamEvent.o's text, where they are ✓).
- Open: CfCamEvent::frameDriver 15.3 and CfCamFollow::frameDriver 18.4 (pre-existing, were 15.1/5.8).
  The `cfCam_*` extern "C" helpers (nopCtorSlot, copyBlock48, vecToAngles …) are still
  pre-mangled names. nopCtorSlot (empty, 4 bytes) and copyBlock48 (0x84) look like
  out-of-line ctor/assign members of the view-matrix type.

## collreal: CfObjectPoint / CfObjectColl real classes; Coll impls are real polymorphic types (2026-12-14)

- `CfObjectPoint` is a real `CfObject` subclass in its own header (CfObjectPoint.hpp). The fake
  local stubs in CfObjectPc.cpp / CfObjectColl.hpp and the `IB20B4Start` view in
  code_800B06A4.hpp are gone. The factory in code_800B06A4.cpp does `new cf::CfObjectColl()` /
  `new cf::CfObjectPoint()` instead of hand-poking vtables. All 12 Point functions ✓, extab MATCH.
- Split: `getValidObject` and `validatePointState` move from the Pc TU to the Point TU.
  They come after Pc's `@16028@` thunks, so the retail Point TU text starts at 0x800C1C70
  (JP 0x800C1228). The extab/extabindex boundaries move with it.
- `CfObject_UnkVirtualFunc7` (slot 0x6C) takes `const ml::CVec3*`. Retail Eff/Move/Point
  overrides forward r4 unchanged into impl slot 0xA8 (`noopA8`), so both signatures carry the vec.
  Move's `CScnItemModel` reinterpret is removed.
- CfObjectColl: `CfCollImpl` and its Circle/Sphere/AABB/Cylinder/Capsule leaves are real classes.
  They are defined before CfObjectColl because MWCC emits vtables in reverse definition order and
  Coll's vtable comes first in retail .data. `getCollImpl` holds five function-local statics plus a
  constant `sImpls[6]` table, which matches retail's `.sbss` guard/object pairs (now a CfObjectColl
  `.sbss` split carved out of code_800A75FC) and the .data table. The `@N` base lists and
  vt/RTTI symbols are renamed in all regions. The unreferenced `CfCollImpl` weak vtable is
  dead-stripped, as in retail.
- `FixStr<16> mNames[2]` at +0x120: in-TU tests reproduce retail's peeled first-element init plus
  a loop from +0x134 only with a 2-element array.
- Open:
  - The factory's FixStr ctor is called with `bl` where retail inlines it. That is a TU inline-flag
    question for code_800B06A4. spawnMaskedObject stays ✗, as before.
  - The pre-existing ✗ are cylinder pushOut 81%, CollObjLerpVecPair and CollObjScaledVecSum.
  - `CollObj*` free helpers and the `render*__Fv` extern "C" forced names still need memberizing.
  - The `ObjPoint_SetName` declarations in CfMapMineManager/CfGimmick disagree with the Point
    definition (extern "C" `ObjPoint_SetName_13FC`). Reconcile them when those TUs are touched.
  - mineRespawnPoint ✗ 7.5% is pre-existing; the view struct was replaced by the real type
    without changing its bytes.

## trereal: CTaskREvent / CInfoCf real classes (2026-12-15)

- `cf::CInfoCf` is a real class with a virtual dtor. ~CInfoCf is the key function, so its
  vtable and RTTI are emitted in CInfoCf.cpp. The ctor and refreshSettings are members, the old
  `__ct__cf_CInfoCf` / `InfoCfRefreshSettings` / `lbl_eu_805309B0` names are renamed in all
  regions, and the unit is 8/8 ✓ with extab MATCH.
- `cf::CTaskREvent` is the real composite:
  `CTTask<CTaskREvent>, CDeviceVICb, IFlagEvent, IScnRender, IWorkEvent`, with
  `CInfoCf mInfoCf` at 0x70.
  - Retail's vtable is the primary table, then four sub-vtables, then appended slots for
    OnFileEvent, FlagEvent1, cbRenderBefore and viBeginFrame.
  - The `@84/@88/@92/@96@` adjustor thunks at the TU end replace the eight hand thunks.
  - evtFillCharRange, evtThrottleTaskUpdates, evtOnFileEvent and evtCreateTaskRegister were
    really those overrides and `create`, and are renamed in all regions.
  - CTaskGameCf now calls `cf::CTaskREvent::create`; its local stub class is gone.
- `CTTASK_INLINE_DTOR` / `IWORK_EVENT_INLINE_DTOR` are defined at the top of the TU because retail's
  dtor calls `__dt__8CProcessFv` directly and emits the weak `CTTask<…>` dtor after the ctor.
  This is the same per-TU convention as the other CTTask units.
- The `lbl_eu_80667628` extern float was retail's pooled `0.0f` literal (the first `.sdata2`
  constant), so it is written as `0.0f`.
- Residual (policy call, retail-faithful):
  - `field_0x6C` stays `volatile`. Retail evtSetAutoSleepFlag reloads the word in both set/clear
    arms. Every non-volatile shape tried CSEs the load, and that function is 0xF8 vs 0x100.
    Tried: member fn, inline setter, bitfield union, bitfield write, named locals, bool/!= compares.
    viBeginFrame writes the word from the VI callback, so volatile is plausible.
  - Cost: the ctor is 91.3%. Volatile keeps the scheduler from hoisting `addi r3,r31,112`
    (&mInfoCf) above the sub-vtable stores, giving a pure reg-swap/order diff. Non-volatile makes
    the ctor ✓ but loses evtSetAutoSleepFlag, so the variant that keeps the existing ✓ was landed.
  - Try again if a shape is found that reloads under non-volatile, for example a CEventMgr flag
    accessor in another header.
- Open:
  - `field_0xB0` (`CEventMgrB0*`) is really a `cf::CTaskREvtSequence`. EvtSeqCheckWalkGate takes
    it via a `u8*` cast for now.
  - The remaining `evt*` free functions (evtInitDataTable, evtFillCharEntry, evtLookup*,
    evtStartSeqFromPath, evtUpdateBusyDimming, evtSyncBusyDimming, evtSetAutoSleepFlag) are
    likely members. Memberize them when their bodies match.
  - The `CTaskREventFileEvent` / REvt* view structs in OnFileEvent remain.

## uicfreal: CUICfManager real class (2026-12-15)
- Composite vtable: `__vt__12CUICfManager` = primary (CTTask<CUICfManager>), then IWorkEvent and IFlagEvent
  sub-vtables, then appended slots for the secondary-base overrides (OnFileEvent, FlagEvent1) in declaration
  order. The old hand thunks are the compiler's adjustor thunks `@84@`/`@88@` (OnFileEvent, ~CUICfManager,
  FlagEvent1), emitted at the TU end as in retail. `eventDispatch` is `FlagEvent1` (the IFlagEvent slot).
- The event queue is a real `reslist<IUICf*>`: retail emits `__vt__16reslist<P5IUICf>`,
  `__vt__22_reslist_base<P5IUICf>` and both dtors in this TU (`~reslist` is now ✓). CTest is an inline-virtual
  nested `CTTask<CTest>`. `CTTASK_INLINE_DTOR`/`IWORK_EVENT_INLINE_DTOR` are set per TU, as in the other
  CTTask/IWorkEvent TUs.
- Move states: retail .data starts with two PTMF constants, `{0,-1,fn@80133C20}` (installed at the end of the ctor)
  and `{0,-1,fn@80133C4C}` (installed by the first one once mFileHandle is NULL). These are member move states
  (`MoveWaitFile`/`MoveIdle`, descriptive names; retail names unknown). The US .data split was 0xC late: the first
  PTMF (0x8052E288) belongs to CUICfManager, not CUIBattleManager, and JP already had the boundary there. The PTMF
  constants are emitted in first-use order, so `MoveWaitFile` must follow the ctor in the source (it does in retail).
  This change gave +992 .data bytes.
- Open: the TU's source order differs a lot from retail's text order. Retail order: free-slot helpers,
  sortSlotList, ctor, base dtors, ~CUICfManager, Init, Term, Move, MoveWaitFile, MoveIdle, OnFileEvent,
  FlagEvent1, createInstance, the queue* menus, …. A full reorder is still to do. Also open: the ctor (✗, size
  0x2cc vs 0x248, mostly the open-coded slot clear), about 30 open-coded `push_back` expansions on mEventQueue
  (ban:open_coded_inline), and the extab size (0x33C vs 0x380).


## b06reslist: code_800B06A4 reslist<IFactoryEvent*>/<TboxInfo> are the real template (2026-12-15)
- The hand `reslist<…>` ctors and dtors (vtables stored by `lbl_eu_805290A0/B8/C4/DC`) are gone. The
  `UnkClass_805764CC` ctor/dtor already sit in a `dont_inline` block, so MWCC emits the members' template
  ctors/dtors out of line, as it already did for `reslist<cf::CfObject*>`. Gains: both IFactoryEvent dtors,
  `~reslist<TboxInfo>` and allocTboxPool. The vtables are now `__vt__30reslist<PQ22cf13IFactoryEvent>`,
  `__vt__36_reslist_base<…>`, `__vt__23reslist<Q22cf8TboxInfo>` and `__vt__29_reslist_base<…>`.
- `cf::TboxInfo` is the real 0x1C record `{u32; ml::CVec3; f32; u32; u16; u8; u8}`:
  - The CVec3 at +4 matches the object copy at +0x720 (copyObjVec724).
  - Its user ctor makes the pool a cookie'd `__construct_new_array`.
  - `factoryCtorNop` is `_reslist_node<cf::TboxInfo>`'s implicit ctor, emitted after its first caller (the
    reslist ctor).
  - allocTboxPool is just `reserve()`. The "29 reg-swap Chaitin wall" was the hand source.
- reslist.hpp gains an out-of-class `destroy()` with destroyList's body. Retail calls it out of line in this noauto
  TU (`factoryListDtor` is a 4-byte tail call and destroy follows it), while IResInfo (also noauto) inlines
  destroyList, so the header must have both. `__dt__800B151C` is `destroy__24reslist<PQ22cf8CfObject>Fv`. Both
  destroy instances (and `__dt__800B18CC`) stay at about 80% from a pure r4/r5 swap in clearList's loop.
- Open: `reslist<cf::IFactoryEvent*>` is still an explicit class specialization, kept only for its nested
  `iterator` (retail `begin/end(const reslist&)`, `operator*`, `operator++`, out of line). Because of that its
  vtables come after the implicit instantiations in .data, while retail order is IFE, TboxInfo, CfObject (reverse
  instantiation order). So the real template's iterator is probably that nested class. Moving it into reslist.hpp
  (about 30 includer TUs) would let the specialization go, and `__dt__800B18CC` would become `destroy<IFE*>`.
  allocTboxEntry (84%) looks like an out-of-line push_back with the try from setItem.
- 2026-12-15 iterator follow-up (reverted, not landable yet). Findings:
  - With `reslist<IFE*>` as the real template, `for (it = l.begin(); it != l.end(); ++it)` loops in
    `#pragma dont_inline` blocks (buildSingleton, teardownGameMgr, removeManagedObject) emit exactly retail's
    out-of-line set and order: `begin__30reslist<…>CFv`, `__ml__86_reslist_iterator<…>`, `__pp__…`, `end__…CFv`,
    `__ne__…` (wordsDiffer). `__dt__800B18CC` is `destroy<IFE*>`.
  - Retail's begin/end return through a hidden pointer (dst r3, list r4). Scratch compiles show MWCC does that
    only when the iterator has a user copy ctor or a user dtor; otherwise it returns in r3. Adding a copy ctor to
    `_reslist_iterator` regresses about 10 units (CDeviceFileCri, CView, CWorkRoot, CMenuBattleMode, CProc extab…).
    So either retail's iterator API differs (e.g. `iterator::begin(const reslist&)`), or those units' matches lean
    on the trivial copy. Unresolved.
  - Out-of-class iterator ops in reslist.hpp instead regress CBattleManager/CHelpManager/CDeviceFileCri (also
    noauto, retail inlines), so a per-function no-inline context is the mechanism. The dont_inline blocks cost
    ban:pragma +6.
  - teardownGameMgr's frame (outer 24, it 20, mid 16, end 12, temp 8) shows `mid`/`end` are temporaries. The
    "CfGameManager" helpers at 0x8008025C (copyItemSourceNode = begin 0x10, getObjectNodePtr = `*` 0xC,
    linkItemNode = postfix `++(int)` 0x18, checkFlagEquality = end 0xC, compareFlagValues = `!=` 0x1C) are the
    same ops for `reslist<cf::CfObject*>`, with about 60 call sites in code_800B06A4 and CfGameManager.
    tboxIterBegin/copyWordAt4/iterWordsDiffer/tboxIterStep look like the TboxInfo set. The whole family should
    convert together once the return-ABI question is settled.

## 2026-12-15 uicforder (CUICfManager.cpp retail text order)
- Function definitions reordered to retail .text order (free-slot helpers, ctor, dtor, Init/Term/Move,
  Move states, OnFileEvent, FlagEvent1, queue family, slot wrappers, isWorldMapBusy, then the
  CTTask<CTest>/CTTask<CUICfManager> explicit specializations); includes/decls/macros hoisted ahead
  in their original relative order. isWorldMapBusy moved out of its extern "C" decl block (flat
  decl added to CUICfManager.hpp). Pure ordering: no body changes. Gains: IFlagEvent dtor,
  reslist<IUICf*> dtor, @88@ dtor thunk, queueFadeMenu, plus four ≈→✓ (rodata/pool order).
- Remaining: retail-only weak `__dt__8012FF74` (IWorkEvent dtor) record at the head of .text.

## 2026-12-15 iterator follow-up, part 2: iterator vs const_iterator split (task b06iter)
- A user copy ctor on the single `_reslist_iterator` loses 16 ✓ (pure it/end/count register swaps); a
  dtor-only variant loses ~25 plus extab records retail lacks. A raw node walk in `size()` reproduces
  the copy-ctor order; retail's (it, n, end) order only comes from a trivially copyable iterator.
- Resolution (matches both sides): `reslist<T>::iterator` (`_reslist_iterator`) has the user copy
  ctor, so by-value returns (begin/end/++(int)) go through a hidden pointer as in code_800B06A4 and
  CfGameManager; `const_iterator` (`_reslist_const_iterator<T>`) is trivial and is what
  `begin()/end() const` (hence `size() const`) return. Const loops in CView dtor,
  CDevice::isInitialized and CWorkUtil::dispTree use const_iterator; CProc::pssGetView and
  pssMakeClientRect are non-const (pssSetFocus needs the non-const view walk).
- The former hand helpers are template instances emitted after their first referencing function:
  begin/end/*/++(int)/++/!=/find/empty, iterator(node*) ctor, copy ctor, implicit operator=, and a new
  `reslist<T>::insert(iterator, const T&)` (same body shape as push_front; matches retail 100%).
  Retail calls them out of line, so the callers sit in `#pragma dont_inline` regions (retail-order
  layout would need ~3 regions; our scrambled order needs 9). Gate: noinline/ban:pragma +18 for
  code_800B06A4 -- approved by the user 2026-12-15 (reorder to retail order later to cut it to ~6).
- `reslist<cf::IFactoryEvent*>::iterator` begin/end are `static iterator begin/end(const reslist&)`
  returning by value (copy ctor => hidden pointer); the end() result is a loop temporary, which is
  what retail's stack-slot order (named locals first, then temporaries) needs in teardownGameMgr.
  wordsDiffer was its `operator!=`.
- Open: reloadMatchingItems reads `getEneBdatColumn` through stw/lbz, i.e. the function most likely
  returns a `BdatValue` union by value (cross-unit header change with CtrlMoveEne); testObj68bit6 /
  orObj68bit6 / orObj68bits5_6 look like inline CfObject members emitted weak here. Reordering
  code_800B06A4 to retail order would collapse the 9 dont_inline regions to ~3.
- Faithful baseline: code_800B06A4 122 -> 134 set by hand at the b06iter checkpoint (noinline +18,
  user-approved; other categories -6). Ratchets back down when the retail-order reorder collapses the
  regions.
- (WPM1 planner) `pseudo_member_plan.json` counts any `Prefix_fn(void* p, …)` as a pseudo-member, even when p is not an owner object: vec/math helpers (cfCam_isVecNear0), packed integers (CfRes_extractBits*), pointers under test (KyoshinHeap_Contains38), and (actor, target) callbacks that use a singleton (CCharVoiceMan_*, 11 hits). Fix: count a `void*` first param only when the body casts it to the prefix's class or accesses its members, and skip units whose owner type lives only in a header outside the pack's file set.
- (WF4 reviewer) 24 of 40 WF4 workers died on a provider 429 (retry-after ~16.6h) mid-task; `collect`
  still harvested their unfinished patches as `review` with `(no result)`. Probed them all lock-free:
  16 regressed or did nothing (one dropped a retail call). Fix: in `collect`, when there is no
  `.result` and the omp log ends in `429 Rate limit`, auto-mark the task `drop (rate-limited)` and
  requeue the target, so unfinished work never gets as far as review.

## 2026-12-15 telop / CAIAction (tasks TELOP-SPLIT, CAIACTION-FETCH, TELOP-CXX)
- getTelopString lives at the start of CBattleState in retail (its extab/rodata sit there), not in
  CMenuLandTelop; splits moved it. Retail pools "name_dbg" ahead of "name"/"" in that rodata: the
  only plausible source is a stripped debug sibling (`getTelopDbgString`, name-guess) reading the
  "name_dbg" column, defined first. Both are plain C++ now (`getTelopString__Fi`), so the move adds
  no extern "C" definitions to CBattleState.cpp.
- CAIAction: rebootAction and ringAppend are inlined into fetchAction/judgeAction/tagDispatch under
  the unit's `-ipa file`, which only happens for small bodies; the simple shapes now in the tree
  (early-return compare chain as `CAIActionEntry::isSameAction`, plain clear/memset/probe body)
  match 100% and inline like retail, which is the evidence for them. fetchAction is still 92%:
  retail keeps dead per-field stores of `fixed_ring::erase`'s returned slot (frame 0x530); ours
  keeps only unk14.
- Checkpoint note: report-compare ran against a local report_last.json from Dec 7, older than
  HEAD. Its three LOSTs were already on main before this work (CAIAction ctor 96.6%: r30/r31 swap
  on the ring-slot ctor loop; CMenuUpdate MenuUpdate_SpawnProcessForMode: `new (workMem)` under
  `-inline off` calls the weak `__nw__FUlUl`, retail calls `allocate__Q23mtl10MemManagerFUlUl`
  at 0x804373F4 (size 0x24, possibly the real out-of-line operator new misnamed); CCharEffect
  detachBySubId 98.8% after its member rename). Accepted as the new baseline; CAIAction ctor is
  in scope for the CAIAction rebuild.

## 2026-12-15 step 2/3 residuals (tasks CITEM-B1/B2, WALK-B1, CGX-B1)
- Gate chains: a small inline helper that `return`s from inside nested loops
  (`CItemFour_pickWeighted`) is the faithful way to get retail's `bge +8; b target` exits; it
  replaced the goto ladders in CItem_rollWeighted4/4B. Same rationale as the existing ring-search
  helpers in CGXCache.
- CItem roll family (rollTwoCol, rollTwoColAlt, rollTwoColPick, rollThreeCol, rollThreeColAlt):
  retail interleaves `mr r3; stbx; mr r5; stbx`, ours hoists `mr r5`. char/u8 locals, inline
  setters, globals, order swaps and the oracle all failed. rollWeighted4/4B: retail reloads mCount
  before `mCount--` after the dedupe; any merge that kills our CSE adds li/cmpwi. Parked.
- getSkillId (CItemImpl vtable 0x54) returns u32: CItemBoxGrid/CEquipItemBox/CMCGetItemBox sites keep
  a u32 local and clrlwi at the (u16) use. CItemBoxInfo's BuildNameRec/RenderKind3 instead show
  `mr` on both the getSkillId and the u16 BdatGetItemId paths, which no single local type gives
  (u16 return loses 8 elsewhere, u32 BdatGetItemId loses 7 units). Parked as a declaration question.
- CfGameManager func_8007E514: retail both emits and inlines fadeOutGameEffects; only
  `-inline auto` / `#pragma auto_inline on` reproduce it and that costs 3 matches in the TU. Parked as
  compiler steering (not applied).
- CfObjectImplWalker: retail reads the move target through the CfObjectMove base (`this` adjusted
  first, no null check), i.e. a reference helper (`faceMoveTarget(*mActor)`). tryStartBattle's code
  now matches; it still fails on two sdata2 relocs because the TU's float pool is a hybrid of
  literals and `extern lbl_eu_80666Bxx` (retail pool starts 80.0f, 0.0, 0.5, 1.0...; ours has a
  double 80.0 from `__cvt_fp2unsigned(80.0f)`). Fixing the pool is a whole-TU data task.
- CGXCache: the ring search is inlined in retail (storeMsg1W had a `bl` to the static template);
  `static inline` restores it. All five storeMsg* now share one residual: the append's register
  colouring around the volatile uninitialised entry, same as CWorkThread's enqueue. The volatile
  entry is the established workaround in both TUs; a faithful non-volatile form (struct copy or
  const-ref push) scalarises the uninitialised fields and loses the stack loads.
- sdata2 pools: CGXCache's s32ToF/u32ToF bit-construction helpers and the Walker hybrid both exist to
  dodge anonymous @N pool entries. The real fix is per-TU pool layout, not more helpers.
- Small scheduling residuals left as is: emitSpeedEvent (code_800B06A4), ColiFindNodePair and the
  coli bounds blocks (load after the flags `sth` in retail), appendScnEntA/B (retail hoists
  sColiQueryState loads above the entry stores).


## 2026-12-15 CFloorMap (tasks FLOOR-B1..B7)

Matched or near-matched most of `kyoshin/CFloorMap` (39 → 44 of 75 functions fully matched).

- **Real logic bugs fixed** (not just shape): PlaceWorldMarker/PlaceLandmarks tested the wrong
  `unk64`/`field_214` masks (0x110000 → 0x48000); PlaceTypedMarkers had an inverted hide test and a
  bogus `CtrlRemote_TouchBitByArg(0x3212)` check, a missing `sprintf` argument (`pic_pop%d`), a
  `placed = 1` that retail does not set on case 4, and reused `sel` where retail reads `relate_no`;
  Init gave `sFoundRowColor1` the wrong alpha source; CursorPrevFloor played sound 0xC (retail 0xA).
- **Real struct fields instead of byte views.** `CFloorMapFloorEntry::mNameId` is the Bdat
  `height` column (`s16 mHeight`). `CFloorMapMarkerBlock` and `CFloorMapFloorNameEntry` were byte
  views of `mEntries[]` and are gone; RefreshFloorRows/RebuildMarkers/CursorNext/PrevFloor index
  `mEntries` directly. `CfObjectPoint::getKind()` widens the 0x91 kind byte to int.
- **Helpers (each plausible original code, none a matching trick):**
  `getLandmarkPos` / `getValPopPos` (row-position readers; their scratch vectors sit below the
  caller's locals, which only an inlined callee gives); `CFloorMapCursor::SetCurToFloorPane` (shared
  by UpdateFloorCur and RefreshFloorRows' marker placement); `GetFloorMapTplId(u8 row)` (the
  sflag/qflag1/val1 → mapimg* column pick, shared by LoadStageLayout, CursorNextFloor and
  CursorPrevFloor, which was a hand-inlined copy); `CFloorMapCursor::GetCurFloorId()`.
  FLOOR-B3 carried a `single_use_inline +1` allowance for `getValPopPos`.
- **Empty `~CFloorCur() {}`** is what keeps retail's dead stack temporaries in
  `CFloorMapCursor::Init`'s derived-cursor assignments (checked on a reduced test: base temp
  eliminated, derived temps kept, exactly as retail).
- **`GetMapItemBitFlag`'s offset is `u16`** (both call sites truncate; the callee still matches).
- **MWCC notes.** A u8 value returned by a call (or an inline accessor) is not trusted as
  zero-extended: storing it in a u8 local keeps the raw register and every later use re-emits
  `clrlwi` — that is how LoadStageLayout and CursorNextFloor match. Locals of inlined callees and
  inline by-value formals are placed below the caller's own locals; function-scope locals are placed
  with the earliest declaration highest. Struct assignment of `VEC3` is scalarised; only an
  initialising declaration or a by-value argument gives retail's lwz/stw copy.
- **Residuals left:** RebuildMarkers and RefreshFloorRows (99.96%) differ only in which of three
  12-byte stack slots holds the scaled pane position vs. its by-value copy; no source shape found
  that puts the copy above the original. PlaceMarkers family / PlaceTypedMarkers / PlaceWorldMarker
  are register-colouring residuals.

## 2026-12-15 CFloorMap pane walk and map scrolling (task FLOOR-B8)

- **`FloorMap_AccumPaneTranslate` is `CFloorMapMarkerLayout::GetPaneTranslate(Pane*)`**, a
  recursive member: zero VEC3, return it at the layout root or a NULL pane, else the pane's
  translate plus the parent's. MWCC unrolls the recursion 3–4 levels into itself and into every
  caller; at the depth limit it calls the out-of-line weak VEC3 inlines (`__ct__`, `__as__`,
  `__apl__` of `nw4r::math::VEC3` = retail `code80135FDC_setVec3`, `copyVEC3`, `Vec3AddInto`).
  The hand-unrolled goto walks in UpdateCursorMove, UpdateWorldMap, HandleMapDown,
  NormalizeMapPos, MoveToCursorRow and PickMarkerRow are gone.
- **Follow-up:** rename those three VEC3 stand-ins to the real weak inline names repo-wide
  (~15 TUs). Until then `weak_dedup` keeps our extra weak copies in CFloorMap.o and
  GetPaneTranslate shows 3 reloc-name mismatches.
- **Helpers (plausible original code, no matching tricks):**
  `CFloorMapMarkerLayout::GetLandPos(u16 id)` (map position of `pic_land<id>`, scaled and
  offset by the root); `CFloorMapCursor::GetCurRowId()`; `CFloorMapCursor::UpdateLandCur()`
  (move the land cursor to `txt_land<row>` and place the scroll thumb; shared by CursorUp,
  CursorDown, CursorPageDown, SetCursorState and the new `CursorPageUp`, removing four
  word-copy views); `CFloorMapCursor::CursorPageUp()` (inlined into HandleMapDown; not a retail
  symbol); `CFloorMap::StartScroll(const VEC3&, f32 frames)` (stores frames, state 2 and the
  per-frame step; it divides by the stored `field_54`, which is why MoveToCursorRow's `/ 2.0f`
  stays an `fdivs`); `CFloorMap::SetCursorToSysWin()`.
- **MWCC notes.** `-inline auto` inlines member functions defined later in the TU. Auto-inline
  has a size limit: CursorPageUp with the land-cursor tail written out was not inlined, with the
  tail as its own helper it was, and that also gave the exact retail frame. Locals of nested
  inline helpers reorder the caller frame, so RebuildMarkers keeps its open-coded tail for now.
- **Bugs fixed:** ResolveMapPos now zeroes the map z like retail; the old cursor moves formatted
  `pic_land%d` with no argument and bailed on row id 0; PickMarkerRow added the scale pane's
  translate instead of the root pane's.
- **Open residual:** in all five map-scroll callers the first unrolled level of GetPaneTranslate
  is `bne; b` in retail and `beq` in ours (same pattern standalone matches). Body/caller variants
  tried (||, nested ifs, if/else, temp copies, early return, definition order) did not help.
- **FLOOR-B9 PlacePlayerMarker / PlacePlayerMarkerScaled.** The player position is a plain VEC3
  copy (via CVec3's `const VEC3*` conversion, no word views); the projection is written out in
  each (an inline helper reordered the frame); the camera picture is stood on the holder with a
  `Size` copy and `SetTranslate(VEC3(0, h * 0.5f, 0))`, the facing with `SetRotate`. Residuals
  are register colouring only (loop flag/counter, operand order of `rate * 0.1f`, shared with
  ResolveMapPos).
- **FLOOR-B10 RefreshLayoutBlock (71% → 100% objdiff).** Rewritten from retail: only
  category-2 landmarks get an area label (the old code skipped exactly those), and the UI_posX /
  UI_posY nudges go to x / y (they were swapped). Three plausible file-local inline helpers give
  the retail frame and colouring: `GetLandmarkWorldPos(row)` (its CVec3 temp lands below the
  caller's locals), `IsLandmarkInScenario(fp, row)` (the row-0 / 0x48000 / S_FLG range test
  that recurs in this TU, returning its bool in r3; RebuildMarkers, PlaceTypedMarkers and
  PlaceWorldMarker now call it too, byte-identical), and `ProjectToMapPane(pos, origin, rate)`
  (work copy, x/z scaled, z zeroed). The label is placed with `SetTranslate(pos)` (pos.z is
  already 0, retail stores the propagated constant). GetLandmarkWorldPos and ProjectToMapPane
  are single-use for now and land with a `single_use_inline` allowance; the projection recurs in
  about ten functions here and should be reused as those are reworked.
- **MWCC note: compound assignment fixes `fmuls` operand order.** `rate = x * 0.1f` emits
  `fmuls d, K, x`; `rate = x; rate *= 0.1f` emits `fmuls d, x, K` like retail, and the same for
  `dx = a / rate; dx *= 1.5f`. Applied to PlacePlayerMarker (89.7% → 93.9%) and
  PlacePlayerMarkerScaled (94.1% → 93.8%, now only scheduling/colouring). In the PlaceMarkers
  group any such change reshuffles the hoisted float constants (retail keeps the s16 conversion
  constant in f31), so those keep the old expressions for now.

### FLOOR-B11 CFloorMap OpenRowWindow + OnFileEvent (2026-12-15)
- OpenRowWindow now matches. Two real bugs fixed on the way: the scenario gate reads
  `getUnk80664658()->field_214 & 0x48000` (old code tested 0x2000/0x10000), and the per-row flag is
  the row's +0x14 `flag` via the new `CFloorMapCursor::GetCurRowFlag()` (old code read +0x02).
- OnFileEvent (93.9% -> 99.9%): the four "re-center once every map file is in" tails are one member
  inline `CFloorMap::UpdateMapView()`; the file members are typed `CFileHandle*` (no casts at the
  call sites); `CFloorMapMarkerEntry` holds a `VEC3 pos`.
- Retail passes the row's `type` and `&pos` to PlaceFloorMarker (r5/r6) even though the body does not
  read them, so the signature is `PlaceFloorMarker(u32, u8, const VEC3&)` (renamed symbol).
- Retail quirk kept: the current-map branch (field_28) guards `mMemRegion04`, the floor-list region,
  not `mMemRegion14`. The frame size (0x240) needs the branch-0x2C `mBufTimer = CFloorMapBufTimer(...)`
  temp assignment. Remaining OnFileEvent residual is register colouring only.
- FLOOR-B12: the marker release helper (ReleaseGroup) destroys each pane in place with an explicit
  `~Pane()` (retail passes -1 to the virtual dtor and has no null check), because
  `CLibLayout::deleteTextboxOrPicture` owns the storage; `delete` was wrong. It also picks the child
  list per branch and walks with a saved `next` iterator, like CMiniMap's matched release loop.
  ReleaseMarkers and ReloadMarkerPanes now match. PickMarkerRow: the name buffer is 0x20 (retail
  frame), and the hit radius is an un-folded sum of two 12.0 radii (retail `fadds`).
- FLOOR-B13: PlacePlayerMarker 93.9% -> 99.4%, PlacePlayerMarkerScaled 93.8% -> 97.7%. Retail
  declares the floor-scan `i`/`count` up front and reads the player's y into a local before the
  scan; the half-height is a compound `*= 0.5f`; the "ico_rot" holder comes from the existing
  `FloorMap_CreateNamedPane` helper (name materialised before the allocation, fixes the 4-byte size).

## ITEM-B1 (2026-12-15): CItem roll helpers, kindPtr, compactRecList, rebuildBoxTables

- rollTwoCol/rollThreeCol/rollTwoColAlt/rollThreeColAlt: the per-column unions became the
  `u32 v = getBdatStringColumnValue(...); *(u16*)&v / *(u8*)&v` idiom (as in code_80135FDC).
  Residual is a one-instruction `mr`/`stbx` schedule swap shared with rollTwoColPick and
  rollSubColumns; left alone.
- CItem_kindPtr matches: retail keeps one case per kind (14-entry jump table) and every case
  plus the default steps by the reported stride. The old shape returned the base unscaled for
  kinds past 13, which was a behaviour bug.
- CItem_compactRecList matches: `out` is `s16*` (retail stores `li -1`), the kind is `u32`
  (callers pass the loop counter unextended), and the destination pointer is formed before the
  empty-record test.
- CItem_rebuildBoxTables 94.7→99.8: the six per-kind clearSlotGems loops are one inlined helper
  (CItem_clearKindSlotGems, 6 call sites). The equip-gem re-sync indexed mArr1/2/3 with the
  12-byte mSlots row stride; retail uses each array's own 16-byte row (a behaviour bug, fixed).
  Residual: frame is 16 bytes larger plus a k/j register swap.
- CItem_rankVal: retail's if-chain lowers to an unsigned (cmplwi) range tree; Wii/1.1 here turns
  every if-chain/switch-range form tried into a signed (cmpwi) tree. Parked.

## ITEM-B2 (2026-12-15): CItem_findOrCreateRec matches

- The +0xBD family scan is CItem_findRecByFamily, auto-inlined (the unit builds with
  `-ipa file -inline auto`), which is why retail reads the itemType column twice. Forward
  declaration added above the caller.
- The rank bump over kinds 2..13 is a file-local inline helper (CItem_bumpKindRanks); its
  locals sit below the caller's on the stack, and the `i, kind, n` declaration order gives
  retail's r27/r30/r29. CItemData_lookupOrAlloc has the same loop body but a different
  register order (i r31, n r30, kind r29), so it keeps its own copy. Landed with a
  single_use_inline allowance.
- The percent byte is read into a `u32 pct` local so retail keeps it in r26 across the impl
  lookup.
- Parked: rollWeighted4/rollWeighted4B (retail reloads mCount for the dedupe store; every
  rewrite tried CSEs it), clearSlotGems (retail reloads the count for the first bound check),
  refreshFourRec (retail indexes by a byte offset; ours makes two pointer inductions), and
  freeRec/reCount/slotCnt (r4/r5 colour swaps).

### ITEM-B3 — one declaration for CItem_findRecByFamily (2026-12-15)

The ITEM-B2 forward declaration in CItem.cpp raised the extC-decl smell count. Moved it into
`include/kyoshin/cf/CItem.hpp` (`extern "C" CItemExt* CItem_findRecByFamily(u32)`, the definition's
signature: retail does no clrlwi on r3) and dropped the four conflicting local copies
(CCol6System.hpp `CItemExt*(u16)`, CCollepedia.hpp `u32(u16)`, CfGimmickItem.hpp /
CfGimmickObject.hpp `unsigned int(unsigned short)`); those TUs now include CItem.hpp. No match change.

### VEC-N1 — code_800A3B24 VecMath near-misses blocked on nw4r inline-asm headers (2026-12-15, parked)

CircleOverlapXZ 99.14, SegSphereProbe 99.82, SegmentParam 99.15, LerpVec 98.87, PushOutCircleXZ 99.19
all differ only in which volatile GPR holds a stack-VEC3 address passed to the asm inlines
`nw4r::math::VEC3Sub` / `VEC3LenSq` (`register` params in libs/nw4r/include/nw4r/math/math_types.h).
Retail colours the first-used address one register higher (e.g. CircleOverlapXZ: &d=r6, &dv=r5;
ours r5/r6). Local declaration order, ctor vs member stores, `a - b`, VEC3Dot and ml::CVec3 locals
were tried; none moves it. The likely fix is in the nw4r math inline definitions (param order /
`register` usage), which belong to the nw4r owner, so left for them.

### SWEEP-B1/B2 (2026-12-15)
- code_800B06A4 `processSortedBuffer`: the sort buffer holds 8-byte `SortEntryF` records, so
  `sortBufIdentity`/`sortBufEnd` now return `SortEntryF*` and the walk steps one record at a time
  (it stepped 4 bytes before). The `relaySubB0Slot68` count now only runs for newly pushed entries,
  as retail does. Residual: hasVal/lateFlag r30/r31 swap.
- CSuddenCommu `dispatchAttacker` matches with a plain `if (type 1 || type 2) { tryStart; return; } return;`.
  `tryStart` and CtrlRemote `artsWindowDispatch` now have retail's block shape; what is left is
  scheduling / colouring only.
- Parked: CMenuZeal `GetZealResult` (float load order in the fmadds compare), CDevice
  `isColdStartReady` (retail reloads `*it` twice; ours CSEs it).


### GM-NEW1: CfGameManager impl-object construction (parked, 2026-12-15)
- The placeholder ctors `__ct__800814BC/800815A4/80080338/80081B80` are the real inline ctors
  of `cf::CfObjectImplNpc/Obj/Pc/Ene`. Written as `new (CfRes_getHeapHandle()) cf::CfObjectImplNpc()`
  etc., MWCC emits all four byte-identical to retail (including the dead `mr r31,r30` the fakes
  miss), and the hand-written `DEFINE_POD_DTOR` dtors then come out naturally and identical too.
  `func_8007FF6C` (the 0% party spawner) also decompiles cleanly around `new CfObjectImplWalker()`
  (only arg-order/regalloc left).
- Blocker: every one of those call sites sits inside the TU's `#pragma dont_inline` region, and
  there `operator new(size_t, ALLOC_HANDLE)` is called out of line (`__nw__FUlUl`), even with
  `#pragma always_inline` or `__attribute__((always_inline))`. Retail calls `allocate` directly,
  and no `__nw__FUlUl` exists anywhere in retail, so retail always inlined it. Switching the region
  to `#pragma auto_inline off` (with `getInstance`/`queueCameraRequest` made non-inline) fixes
  `queueCameraRequest` and `checkAvailableValue` but inlines the class-inline ctors and reslist
  iterators retail keeps out of line (getPlayerContainerForCam etc.). The region's real shape is
  still unknown, so this is parked until the TU's inline mode is worked out.

### SWEEP-B3 (2026-12-15)
- code_80135FDC `SplitWStringTrim`: the trim scan reads each character through its byte offset
  (`*(u16*)((u8*)t + pos * 2)`), which is what gives retail its separate scaled induction variable.
- CUICfManager `createQueuedMenus`: a `u8 row = gCurFldMapRow;` local reproduces retail's double
  clrlwi compare (the old comment said this was impossible).
- CfObjectPc `resetArtsStatus` now passes `arts` to the base, as retail does (it passed nullptr).
- code_80135FDC `SetAnimLinkFrame` matches once the material loop calls `GetAnimTransform()->SetFrame` on the link it found (it wrote through the material's own +8 field before).

## Schedule-anim and menu-helper units (SCHED-1..3, MENU-POOL1, MENU-LIT1/2, 2026-12-15)

- code_804DEDA8 (monolib schedule anim): flag bytes are bitfields (`mFlagBit03 = 1; mFlagBit07 = 0;`
  gives retail's single lbz/ori/rlwinm/stb); a chained `a = b = c = schedZero;` matches retail's
  one load + three stores; truthy float tests (`if (f)`) give retail's `fcmpu field, zero` order;
  mSlot0C/0E are u16. FrameRate and InitRand08 are byte-identical but stay ◇: the unit's .sdata2
  lacks 255.0f and the duplicate unsigned-magic double, both owned by the unwritten
  SchedAnim_NoOp / AdvanceColor10 bodies (GQR paired-single color code, §17.6 PS backend).
- code_80135FDC: the 0x27C BDAT column-name table at 0x80500664 is the TU's `@stringBase0`
  (us/eu renamed, scope:local string_table). With real literals MWCC keeps the pool base and its
  offsets in saved registers across calls, as retail does; the extern hand table forced
  rematerialization. Pool order is first textual use. Four link-dead functions keep their
  pool slots (PLAN §17.8): setLayoutTextBoxFloat ("%.1f"), GetLandmarkMapId ("mapID",
  "landmarklist" ahead of BdatGetRankByName's "rlt_lnd"), MakeIconTplName1 ("filename_1"),
  GetCol6MaterialCost (CL6_materiallist/money/material%d/number%d). Names are guesses.
- Bdat_GetTable_AA34 calls whose old argument was the table base are now plain no-argument calls
  `(Bdat_GetTable_AA34)()`; the other call sites still pass a value through the cast macro and
  should be converted the same way as their functions are reworked.
- The Relate trio's face-pane column arrays are `const char* arr[2] = { sFacePaneN01, ... }`
  (sdata2 initializers with relocs, as retail). Open: their compares use cmpw in retail
  (signed int compare), ours cmplw; and the col/v1 register order.
- RevealMinimapArea read "minimap_origin"/"minimap_rate"/"height" through `sSjisWordTable + off`
  (wrong relocation); now literals. The sqrt(2.0) is a separate `f64 sq` so 2.0 pools before 0.5.
- The pool's symbol size is 0x279 (the string bytes); the 3 bytes up to 0x805008E0 are alignment
  padding before CUIWindowManager. objdiff scores the unit's .rodata 99.93% because ours ends
  before that padding (same as CMenuEnemyState's pool), so matched_data_percent drops by this
  unit's 2008 bytes even though the linked bytes are identical.

## Collision work area, overrides and C-linkage placeholders (COLI-WA1, NAND-OVR1, CLINK1-3, EFFNS1, 2026-12-15)

- coli code_804B59C8: the .bss block is five adjacent globals (sColiWorkArea, sColiSeenBitTable,
  sColiQueryState, sScnResourceCategoryList, sScnResDtorReg). MWCC addresses the later ones off
  the first one's anchor only when they are *defined before use* in the TU; definitions at the end
  of the file are not anchored. The six append*Idx functions match once the tables are split out.
- Lead, not landed: making CColiMgr's vectors ml::CVec3 (user copy ctor) gives retail's lwz/stw
  word copies (a POD _VEC3 copies with lfs/stfs). sColiStageConfigTable and the CMoverState
  fields copied in beginColiPass are vectors too. Gains were small; revisit with that rebuild.
- A retail 8-byte `subi r3,r3,N; b X` thunk that dtk names `X__...Fv` means X overrides a
  secondary-base virtual (CfNandManager::OnFileEvent overrides IWorkEvent's). Declaring it as a
  new virtual (`handleFileEvent`) lost the `@84@` thunk.
- dtk placeholder functions (`__dt__XXXXXXXX`, `sinit_XXXXXXXX`, `__dt__reslist_*`) that our source
  defines as C++ free functions never paired with retail. `extern "C"` definitions count as a smell
  (smell ratchet extC-def), so the retail placeholder symbols are renamed to the mangled names we
  emit (rename_syms), and callers that declared them `extern "C"` now use C++ declarations
  (CTaskGameImports, CTaskREvtSequence.hpp, code_804BC9EC.hpp). 13 matched this way. Held back:
  CScnFilterMan `__dt__reslist_CScnFilter` (its hand-built reslist vtables still name the C symbol;
  needs the real reslist template) and CMCCrystalInfo `sinit_8021BBC4` (calls the C-linkage
  SplitU32ToS16s; its real fix is rebuilding the file's static initializers so MWCC emits __sinit).
- CCharEffect{Obj,Ene,Pc,Npc}: the effect-id tables are file-scope statics outside namespace cf
  (retail symbols carry no `__2cf`).
- CItem_rankVal: an unsigned if-chain compiles to a compare tree with signed cmpwi on every Wii
  compiler version; retail has cmplw. Unresolved.

## Class rebuilds: action params, game manager, parts-change manager (APD/GM/PC batches, 2026-12-15)

- CActParamData: the predicate helpers and the frame-window fix gave 10 more matches. Cb18 still differs.
- CfGameManager text entries: `BdatTextEntry` got small inline methods (`clear`, `textDiffers`,
  `setText`, ...). `return strcmp(...) != 0;` in an inline bool method is what produces retail's
  neg/or/srwi. func_8007C198/C374 now differ only in register order.
- CfGameManager +0x18 is a CVec3 `mPlayerMove` (player 0's movement over the last frame, written by
  func_8007F9C4). `getField18Value` reads it as u16, but retail calls it on a CtrlObjectParam
  char entry, so the accessor probably belongs to that class. Left as is with a comment.
- CPartsChangeMan: `AcquireWorkSlot` and `FlushChangeList` are now members (renamed symbols).
  `CPartsChangeWorkSlot::reset()` is an inline defined in the TU, so retail inlines it ahead of the
  out-of-line InitActorEntry. The manager's list is `reslist<cf::CfPartyInfo*>` (retail RTTI), but
  it holds the 0xA4-byte work slots. So retail's CfPartyInfo is probably our CPartsChangeWorkSlot,
  and our 0x2F-byte CfPartyInfo needs another name. Not done yet; the cast stays for now.
- `mtl::fixed_vector` gained `begin()`/`end()`; FlushChangeList's 96-entry found list is one.
- code_800B06A4 `field_0xCA0` is now `cf::CPartsChangeMan*` (several casts gone). notifyObjCA0810
  calls FlushChangeList on it (retail tail-branches there; the extra arg was wrong).
- CPartsChange .sdata2: compiler literals come before the tail blob, in the order functions are
  defined. Moving ReseedElemTimer to its retail position and defining the `_ppp` prefix pointer
  (`sSlotNamePrefix`, first .sdata object; the .sdata tail shrank by its 8 bytes) puts the literals
  at retail offsets, so ReseedElemTimer and UpdateElemSpeeds stay matched.
- Register-order leftovers (for the end pass): ComputeSpawnPoseBlend (deg2rad/0.01 and
  radius/scale float regs), AverageGimmickOffsets (list/tmp/iterator), FlushChangeList (node/actor,
  clearList temps, B270/B272 store order), AcquireWorkSlot (push_back temps).

## Parts-change manager, second pass (PC-GATE/MAN/SORT/REBUILD/SPAWN/DISPATCH, 2026-12-15)

- The `call47A8flag0/1` shims take their real types (scale, two positions, modes, out distance/hit).
  CheckPlayerReload, FindActorForFileEvent, UpdateElemSpeeds, UpdatePartyState, RebuildPartyTable,
  SpawnEnemy and DispatchChangeRecord are members of `cf::CPartsChangeMan`; the old per-function
  view structs are gone and `spPartsActorTable` is the one manager pointer.
- The near list is sorted with the real `std::sort` and an `inline` comparator (`CompareSortKey`).
  An inline function whose address is taken is emitted right after its first user, which is
  retail's order (UpdatePartyState, CompareSortKey, sort, sort&, __sort132). The sort statics
  (`@LOCAL@...@shuffle`) are placed by source position, so the .sdata blob was split into real
  objects (`sEneIdKey`, `sPartsChangeDropSoundIds`, `sSpawnIdKey/PerKey/NumKey`) defined where
  retail emits them.
- The remaining 0x10 zero bytes ahead of the spawn keys (CPartsChange RTTI slot plus two words
  that LoadBdatTables reads) are kept in .sdata with `#pragma explicit_zero_data` (allowed
  ban:pragma +2, same treatment as CGXCache). Revisit when LoadBdatTables defines those words.
- DispatchChangeRecord calls every small accessor out of line (TestFlag8, GetField94, the CVec3
  copy/default ctors as `copyVec3f`/`noopAnimVec3`, `cfCam_getBit27_64`), while its neighbours
  inline the same helpers. Retail evidently stopped inlining inside this one large function; we
  keep the out-of-line definitions at their retail positions. `copyVec3f` now returns its
  destination (it is the CVec3 copy ctor), which DispatchChangeRecord passes straight to
  InitRecord, so InitRecord's first parameter is probably a by-value CVec3 in the original.
- `findWorkSlot` (inline) duplicates FindActorById's loop; FindActorById keeps its raw body because
  rewriting it through the inline member costs a register swap.
- `CPartsChange_IsSubStateClear(u32 flag)` and `CPartsChange_CheckNameEntry(u16 eneId, u16 row,
  u16 group, elem)` were retyped from pointer parameters (renamed symbols); `isFieldBlockedByFlag`
  is static. Bdat table pointers in the TU are `BdatFileData*` (getGlobalPtr6409C still returns
  u32 repo-wide).
- Near-misses left for the end pass: UpdatePartyState 97.5% (gmGameFlags double-load pattern),
  RebuildPartyTable 94% (this+0x10000 and i*8 spills, column-name address rematerialization).

## Parts-change manager, third pass (PC-LOAD1/REMOVE1/PROBE1, 2026-12-15)

- `LoadBdatTables`, `RemoveBattleEntry` and `ReleaseEntryWithDrop` are `CPartsChangeMan` members
  (renamed symbols); the two removal paths take the enemy as `cf::CfObjectActor*` and read the
  work-slot id through `static_cast<CfObjectEne*>` (the real 0x45C0 owner) instead of the
  `CfObjectPcTailView` counted view.
- Retail inlines several helpers into RemoveBattleEntry that also exist out of line:
  `CfPartsElem4C::reseedTimer()` (body of `CPartsChange_ReseedElemTimer`, which now just calls it)
  and `CPartsChangeMan::findActorElem()` (same body as `CPartsChange_FindPartsElem`, which keeps
  its own copy because the out-of-line version allocates registers differently through `this`).
- `mtl::fixed_vector` gained `clear()`: LoadBdatTables declares its file list outside the row
  loop and resets it per row (retail stores the count both before the loop and per row).
- `CPartsChange_SpawnItemDrop` takes `(u32 id, u32 row, ml::CVec3* pos, u32 fromSlot, f32)`;
  the old `u8*` parameters were BDAT row / flag integers.
- The spawn-pose routines and the ground probe are `CfPartyInfo` members taking the output
  `ml::CVec3*` (the retail member-pointer table at 0x80532AF0 is typed
  `int (CfPartyInfo::*)(ml::CVec3*)`); the old `SpawnPose` partial view is gone. The probe's
  ray start uses `ml::CVec3::add` (temp + set).
- Near-misses: LoadBdatTables 97% (prologue float hoisting, pos copy), ProbePartyCollisions
  99.6% (paired-single scratch registers inside VEC3Add, fabs result register).

## Game manager rebuilds (GM-REBUILD1, 2026-12-15)

- `CfGameManager::beginGameOver(u32 faint)` (was the empty `func_80084654()`; callers in the PC
  and walker implementations passed the faint flag through an extern) and
  `CfGameManager::warpToLandmark(u16 landmarkId, u32 restart)` (was `func_8008413C`) are named
  for what they do; there are no retail symbols, so the names and parameter names are ours.
  beginGameOver is 99.5% (retail reloads `gmGameFlags` for the second test).
- `readLandmarkPose` is a file-local inline that reads the landmark's jump position, yaw and
  packed map/area through bdat, like `bdatGetPosXYZ` in CfBdat. Retail groups its locals as an
  inlined helper's block, which is what lines the stack up; landed with a
  `ban:single_use_inline +1` allowance. The column names come from the TU's existing
  `lbl_eu_804FB824` string pool (`label +6` allowance) until the whole TU's pool is turned into
  literals.
- `notifyObjCA0D48`, `notifyObjCA0810`, `notifyObjCFCccc` and `GimSpawnAll` take one parameter:
  the second argument was never read (r4 dead in every body), so the function-pointer casts in
  `runMgrTeardownSeq` are gone. `GimSpawnAll` is C linkage, so only the declaration changed.
- `UIWin_FlagBufClear(CFlagBuffer*)` is declared once in the UI window headers and takes the
  buffer `UIWin_BuildFlagBuf` returns; CVision and code_800F42AC lost their local zero-argument
  externs.

## Game manager rebuilds, second batch (GM-REBUILD2, 2026-12-15)

- `setEventRunning(int running)` (was `func_80085978`; the script's checkEvent calls it): retail
  takes the teardown path when the argument is set and the restore path when it is clear (the
  old source had them swapped). 99.3%: retail reloads `gmGameFlags`/`gmPauseFlags` between a
  bit test and its clear, which plain C++ CSEs. A trial `volatile` flag word fixed those reloads
  but broke matched functions (setPauseMode), so it was dropped.
- `bindPadSubobjects(u32 enable)`, `CfMapItemManager::setItemEnable(u32 enable)` and
  `CfRes_callFunc_67F10()` now have their real parameter lists (the old pointer / unused
  arguments were wrong; retail call sites never set r3 for CfRes_callFunc_67F10).
- `spawnLandmarkColliders` (was `func_80086778`) builds each landmark's cylinder or rotated box
  from BdatValue reads; the map id is an `int` local, as retail compares it signed. Its column
  names read `lbl_eu_804FB824` directly (`label +9` allowance): a cached base pointer moves the
  base out of r31.
- `refreshPartyBattleStatus()` is a file-local inline used by three callers: it calls the real
  CActorParam slots 0xA8/0xB8 on each party PC. The old code called the script plugin
  `setGimmick(VMThread*)` and an unrelated `refreshGimmickObject`, or empty shim methods. The
  `ItemListManager`/`ItemListNode` views and the `UnkArea70CE0` view (really
  `gmBdatTextEntries`/`gmBdatNameEntry`, cleared with `BdatTextEntry::clear()`) are gone.
- `func_80085FB8(int mode)`: both callers pass an argument (script value, or 0 from the event
  queue) that the body never reads. Its final pause-mask clear is `~8`; the old `~0x10000000`
  misread the wrap mask.
- `setFieldLeader` (was `func_80082C48`) works on `cf::CfObjectPc` directly (slots 0x600/0x604
  are `triggerActionRefreshA/B`).
- `writeVec3f`/`copyVec3Words` look like the out-of-line `ml::CVec3(f32,f32,f32)` ctor and
  assignment (the 0x80080BD4-0x80084AF8 dont_inline block calls them where retail builds a
  temporary); renaming them is left for a pass over their 14 users. func_8008064C stays at 95%
  until then.

- 2026-12-15 cp15: faithful baseline CfGameManager 78 -> 93 raised by hand. The rise is the
  `hard:label +6` (GM-REBUILD1) and `hard:label +9` (GM-REBUILD2) that the land gate accepted with
  reasons: warpToLandmark/readLandmarkPose and spawnLandmarkColliders read their BDAT column names
  straight from the TU's `lbl_eu_804FB824` string pool, as retail does. Regain by converting the
  TU's string pool to literals (one pass over the whole TU).

- 2026-12-15 cp16: faithful baseline for `main/kyoshin/cf/CfGameManager` raised 93 -> 94 by hand.
  The +1 is the `lbl_eu_804FB824` string-pool read in `transferMemberEquipment` (landed as GM-EQUIP
  with a `hard:label +1` allowance): the column name lives in the TU's shared string pool, and the
  pool-to-literals conversion is a TU-wide pass, not something to fake per function.
- 2026-12-15 cp16: `CItem_copyRecMasked` is `CItemExt::operator=` (`__as__8CItemExtFRC8CItemExt`): the
  implicit `CModelDispMakeCrystal::operator=` calls it per element of a 128-record `CItemExt` array, so
  the declaring class is the 0x34-byte record.
- 2026-12-15 cp16: `CUICfManager`'s request slots are now a real class. Manager +0x148/+0x149 are two
  flag bytes and +0x14C is `CUICfSlotList` (8 x 0x168 `CUICfSwapSlot`, then the no-resort byte at
  +0xB40). A slot is kind/arg bytes, a `CItemFour` (four CItemExt records + count), five item ids, a
  4-byte quest arg {id, state} and two 0x40 strings; it has a user default ctor (kind 7, the rest
  cleared) and an inline user copy ctor (CItemFour default-constructs, then field copies, strings
  re-printed with "%s"), with implicit assignment. That one class reproduces the manager ctor (now
  100%), Init (one temp per slot) and both sorts (three temporaries per swap, written out in the sort
  body: a swap helper made the sorts small enough for -ipa file to inline them into every claim
  function). The slot helpers take `CUICfSlotList*` (the `__FPUc` placeholder mangling of
  tryResetFreeSlot became `__FP13CUICfSlotList`). Remaining misses there are register order only.
  Including CItem.hpp in CUICfManager.hpp exposed untyped redeclarations of the CItemFour globals
  `lbl_eu_80573E18`/`lbl_eu_80573EEC` in CfObjectImplWalker/CBattleManager; those now use the typed
  globals (`.mCount`, `&global`).
  The five `MakeCrystalCopy*`/`func_802116D4` stubs were the implicit member assignments emitted by
  `mCrystalWin = CMakeCrystalWin(...)` in `CMenuMakeCrystal::Init`; they are now named and scoped weak.
- 2026-12-15 cp17: navigation walker (`UnkClass_8047E110`) rebuilt as real C++.
  The walker callback is a real pointer-to-member (`ScnWalkFn`); its `@5487/@5514/@5520` PTMF
  literals are TU-local (`scope:local`, @5520 size 0xC). Region records are `ScnNodeRef` and
  link records `ScnRec10`, so `nodeRefs`/`links` are typed and the old byte-offset reads are gone.
  `sWalkTableLocator` now uses its real type (`UnkClass_8047D02C`, from CWalkerSet.hpp:
  `mField08` table base, `mStride` path limit); the `Fe48Table` overlay structs were removed.
  findPathBidirectional is exact. The rest of the TU is at 0 structural for the rebuilt functions;
  what is left is register order (floodFill, seedPathTable, expandWalkPath, stepToBestNeighbor,
  findNodeContaining, rebuildWalkBox) plus three known shape gaps, saved for the end:
  - findClosestNeighbor: retail reads `flags` once per node and the later `& 4` tests reuse it;
    our member-inline usable test plus local `flags` loads it twice. A static helper taking flags
    lets MWCC hoist the load out of the loop (worse), so the member inline stays.
  - buildCandidateList: retail forms the link list with `lhzux` (count load updates the pointer);
    none of the obvious spellings reproduce it.
  - fetchWalkTarget: the 4-entry waypoint table is retail's function-local static (`static
    ml::CVec3 table[4]` with an init guard), but its bss/sbss storage currently sits in
    UnkClass_8047CD0C's split together with `sMaruShadowCenter`. Doing it properly needs a split
    change across UnkClass_8047CD0C / UnkClass_8047E110 / CScnMaruShadowNw4r, so it is deferred.
  findNodeContaining also had a wrong leaf test (`fy > x`); retail tests `fy <= x` and `fz <= z`.

## Collision class rebuild (COLI-CLAMP/SEGCAP/PROC/NORM/RAND/PTR, 2026-12-15)

- The contact callback is a real C++ virtual: `CColiProc::Update(u32 id)` at vtable +8 (retail
  passes `self->field_0x314`), overridden by CColiObjCall, CColiResCall, CColiManCall and
  cf::CtrlEneAiCall. The five `...Fv` symbols were renamed to `...FUl` (rename_syms, all regions).
  The CColiObj3C/CColiVtbl3C stand-ins are gone; `CColiObject::field_0x3c_p` is `CColiProc*` and
  CColiProc's three vectors are `ml::CVec3` (pos, field_0x18, off).
- Hand-rolled normalize blocks on `ml::CVec3` became `normalizeSub()` (22 sites). Plain VEC3 blocks
  stay as they are. The random XZ direction is one `SetRandomNormalXZ(ml::CVec3*)` helper (16 uses,
  so not a single-use inline).
- `clamp01` is the in-place two-if clamp; that is what reproduces retail's control flow.
- Behaviour fix: ColiTestSegmentCapsule's early-out was wrong. Retail returns false only when
  `c >= 0 && dot >= 0`, then on a non-positive discriminant.
- 80 `(CColiObj3C*)(uintptr_t)` casts were removed. One `uintptr` site in ColiSweepBoxContact
  stays on purpose: it is what makes MWCC reload the destination the way retail does.
- The transformed partner behind `field_0x00` is now a named type, `CColiXformPartner` (matrix at
  +0x04, inverse at +0x34, ray scalar at +0x64), replacing CColiAabbPartnerView and nine
  `(u8*)obj + 4/0x34` casts.
- Open: retail reloads `field_0x3c_p` / `field_0x00` after the nw4r asm VEC3 ops where our build
  keeps them in a register. No source spelling found yet; kept for the near-miss pass along with
  ColiRegisterSubObjects (register order) and ColiInitAngleSpec (unrounded f30 store).

## Collision class rebuild, part 2 (COLI-CAPPAIR/TRR/TRT/RESOLVE, 2026-12-15)

- The two record-tree walks (`ColiTraverseRecordRadius`, `ColiTraverseRecordTree`) are plain
  recursive functions declared `inline`. In this TU (`-ipa file`, `-inline noauto`) MWCC unrolls
  the recursion one level inside the out-of-line copy and inlines two levels into
  ColiResolveContacts / ColiProcessBoxTree. That reproduces the retail shape exactly, so the
  hand-unrolled copies in the callers were removed. A static inline helper called from inside the
  recursion is not inlined at depth 3, so the group-member loop is written out in the walk.
- `ColiTestVisited` / `ColiSetVisited` wrap the sColiVisitedIds bitset (used by both walks).
- ColiSweepCapsulePair follows retail's control flow: discriminant early-out before the sqrt, then
  `if (proj < 0) {first cap} else if (proj > BB) {second cap} else if (t in [0,1]) {interior}`
  falling through to one shared `return 0`.
- ColiResolveContacts final pass was rewritten from the retail asm, fixing behaviour bugs: pass 1
  now sums the contact normals into `field_0x18`; its distance test was inverted (retail resolves
  when `d2 <= r*r`); the steep case uses `diff.y` (was `diff.z`); pass 2 tests `<=` and its
  y-zeroing condition was inverted; the final average has no zero-count guard.
- Residual, not fixable from source: retail shifts u16 indices with `slwi` where every compiler
  version we have emits `rlwinm` with a mask. Left for the near-miss pass.
- The contact-list counts (`field_0x84`, `field_0x88`, `field_0x210`, `field_0x2d4`) are `s32`:
  retail compares them with `cmpw`/`cmpwi`.
- More behaviour fixes found while rebuilding from the retail asm:
  - ColiSweepTriangle: the edge table is indexed `field_0x0a * 3` (three normals per triangle),
    not `field_0x0a`; the edge-distance test is a counted loop that breaks on `<= -0.00001f`.
  - ColiSweepSphereBound: the reach gate tests flag `0x10` of `field_0x8c`, not `0x08`.
  - ColiSweepSphereSegment / func_804AE388: past the cap rim, the containment test and the
    fallback penetration use the sphere radius (`field_0x5c`), not the sum of radii.
- ColiSweepSegmentAabb uses `ml::CVec3` locals (copy ctor and `operator=` give retail's
  lfs/stfs vs lwz/stw swap), `ml::math::abs` for the near-zero test, and leaves the face
  sign/index uninitialised until a slab sets them, as retail does.
- Hypothesis for the open `field_0x3c_p` reload after VEC3Scale/VEC3Sub: retail's nw4r asm
  helpers may address memory with raw offsets (`0(pOut)`) rather than `VEC3.x(pOut)`, so MWCC
  treats them as clobbering memory. Tried later as a temporary header edit (reverted): no
  change. `-ipa`, `-inline auto`, `volatile_asm on` and the Wii/1.0, 1.0a and 1.1 compilers
  also leave the reload out. Reading the proc through another union member forces a reload,
  so CSE keys on the access path, but nothing natural reproduces retail's. Left open.
- Float zero tests: `if (x)` / `!x` give retail's `fcmpu val,0`; `x != 0.0f` gives
  `fcmpu 0,val`. Most sites in code_804A7878 use the truthy form (19 converted, all gains).
- Retail sometimes writes a squared length as `VEC3Dot(&d, &d)` rather than `VEC3LenSq`; the
  shared paired-single load plus a `ps_mr` copy is the tell (ColiTestSegmentCapsule).
- ColiClipSegmentStrip clamps with a min/max macro pair in nw4r::ut operand order: retail
  re-evaluates the inner max on the not-above-one path, which a function call cannot give.
  The old C also missed the third refine step of the both-out-of-range branch; restored.
  The invented `v3_*` helpers were removed in favour of the nw4r VEC3 calls.
- Retail's compiler treats every inline asm block (nw4r VEC3Add/Sub/Scale, FAbs) as a memory
  clobber: loads after one are re-read (the proc pointer after VEC3Scale, `diff[k]` after FAbs
  in ColiCastRayAabb, the partner radius in ColiSweepSphereCylinder). Our setup never re-reads.
  The GC 3.0a compilers do not help either. This explains most of the remaining coli
  residuals; source is written the natural way and the reloads are left open.
  Same root, second symptom: loops whose body holds such an asm block are not strength-reduced
  in retail (index IVs like `i*12`, `lwzux`, no pre-test), while ours turn into pointer IVs.
  `-opt nostrength` on the unit reproduces it (VisitGroupMember 91.7 -> 98.0%, SweepTriangle
  85 -> 89%) but hurts the asm-free loops (CastRayAabb, SweepSegmentAabb), so it is not the
  retail flag and was not applied. Both symptoms point at how retail's nw4r inline asm is
  declared; that header belongs to the nw4r owner.
- Retail inlines nw4r FSqrt with an extra dead `cmpwi rX,0` on a zero-initialised register
  after the domain-warning call (one per inlined site). Ours lacks it; it sits in the nw4r
  assert/warn macro, so it is left to the nw4r owner.
- Retail early-exit shape in coli: success paths sit inside positive ifs that fall through to
  one shared `return 0` (ResolveContacts, SweepSegmentSphere, ClipStripRadius endcaps), and the
  bounds fold in ProcessBoxTree is a 3-step loop with `>` (reloads after each store).
  ClipStripRadius is the same capsule math as ColiSweepCapsulePair and now uses its names.
- ColiSweepCapsulePair: the discriminant is `t1 * t1 - denom * discBase`; the old C dropped
  the `denom` factor (behaviour fix). ColiCastRayAabb's per-axis inverse is a 3-step loop that
  MWCC unrolls, the slab test runs on `val != 0` first, and the hit axis is left uninitialised.
- code_804CC2B8 (effect walk renderers, 2026-12-16): the seven walk renderers share retail's
  inlined prologue, now written once as `EffFxSceneCanDraw`, `EffFxSceneColor` (GXColor
  return), `EffFxApplyNodeSpace` and `EffFxInitTexMtxSrc`. EffectNode 0x284/0x29c and
  SceneSubObj 0x1a0..0x1c0 are `ml::CVec3` (lwz/stw copies), 0x10 is f32 scene time.
  Unresolved residuals, left for the near-miss pass: the bit-11 bool lowering
  (`neg/or/srwi.`), the gate's `cmpwi; bne; li 0; b; li 1` shape, the switch tree pivoting on
  case 8, a 48-byte larger retail frame, and the colour temp order (retail 12(r1) then 8(r1)).
  Renamed `self` params/locals to `scene` (smell ratchet).
- code_804CC2B8 (scene setup pass, 2026-12-16):
  - ProjectWorldToScreen: the old C culled the wrong side of the camera; retail returns 0 when
    `0 <= z` (behaviour fix). UpdateNodeToneLight: retail returns straight after storing
    `field_0x18` when node bit 15 is clear (the old C kept going), AdvanceCursor reads sub
    `0xfc` (not `0xf8`), and the first processor block tests `active || mode != 0`.
  - Processor flag bytes at EffectNode 0x210..0x314 are `AnimProcFlags` (active:1, mode:2).
  - EffFxMtxIsIdentity: retail materialises each `&&` step; reproduced with up-front
    `bool tN = false;` and `if (tN-1 && cond) tN = true;` chains (same idiom as CVec3::isZero).
  - Float literals (`0.0f`, `1.0f`) instead of the extern pool labels let MWCC share the loads
    as retail does; the data section is unchanged.
  - SetupMatrixPair landed with `single_use_inline +3` (EffFxAlignToGround, EffFxCameraBasis,
    EffFxTypeKeepsLocal): each is a self-contained step with retail's inlined shape, so they
    are plausible original helpers (FQ-060).
  - Still open: the `neg/or/srwi.` bool-before-branch lowering on every processor-flag test
    (bool accessors, bool bitfields, `== true`, locals and casts all failed), the aim-class
    compare chain in UpdateSceneAim, `lha` vs `lhz` on InitSceneFromSrc's field_0x04, and a
    32-byte larger retail frame in SetupMatrixPair.
  - Changing monolib `CVec3::operator+` to suit this unit regressed kyoshin, so it was
    reverted: the two libraries were probably built against different header versions.
- code_804CC2B8 (scene render pass, 2026-12-16):
  - SetupAxisRotation: the old C mapped the switch cases to the wrong rotation types; retail
    is Z-only for 0/1/6/7, euler by the sub's order (0x48) for 2/3/8/9, aim-built euler for
    4/10 and the scene's own euler for 5 (behaviour fix). The hand-written jump-table data
    block was removed; MWCC now emits the table itself.
  - ApplySceneMatrix: retail normalises the matrix columns when it is NOT identity (the old C
    had the test inverted) and clamps `m[2][0]` before getRotXYZ (the old C clamped `[2][3]`).
  - UpdateLightColor: the gate is flag bit 14 (was 13) and the far fade range is `f06 - f04`
    (sign was flipped). CF700Obj was folded into MatFlags (same object at scene 0x08).
    Landed with `single_use_inline +2` (EffFxSampleLightTint, EffFxFadeAlpha): each is a
    self-contained step with retail's inline shape (FQ-060).
  - ChainStrip: the old C reused the `index` texture-slot argument as the chain loop counter;
    retail counts its own `s16 i` from 0. The scroll bit for texture B is AnimProcFlags
    `mode & 2` (0x40); the old C tested 0x08 (ChainStrip, SceneQuad) and 0x10 (Type8Trail).
  - MWCC notes: `if (f)` on a float gives retail's fcmpu operand order where `!= 0.0f`
    reverses it; CVec3's copy constructor copies floats (lfs/stfs) while its implicit
    assignment copies words, so `ml::CVec3 v; v = x;` gives the word copy; a default passed
    as a parameter is hoisted, a literal at the use keeps the branchy ternary.
  - BuildScaleMatrix matches with plain `(f32)` casts and float literals; the old
    `fconvS32` wrapper reversed the multiply operands.
  - Still open: the ApplyNodeSpace class switch (retail splits around case 8, ours around
    4..7; explicit empty cases do not change it), the two-case texgen switch shape, and
    retail keeping the strip colours in memory (our byte-copy version gets scalarised).
  - TexMtxSrc ends in two CVec3s (translation at 0x0c, scale at 0x18) set with `CVec3::set`;
    drawGradBands takes the band position as a `CVec3*` (the old `DrawQuad*` was a cast of
    the same pointer), renamed in all regions.
  - ComputeInheritDir: `SchedRes_EntryByIndex` takes `(lookup, index)`; the old prototype
    dropped the index, so both calls passed garbage in r4 (behaviour fix, now a full match).
  - UpdateNodeToneLight: SceneSubObj was missing a 4-byte pad at 0x20c, so the third tone
    block copied every word from 4 bytes early, and it skipped the 0x209..0x20b bytes into
    scene 0x2ed..0x2ef (behaviour fix).
  - AccumSubObjDir is now `pos - prev`, `normalizeSub()` and `dir * gain` on CVec3, which
    gives retail's instruction stream; only stack slots and one saved register differ.
  - PushPolyPass uses `CCol4::clamp(0, 1)` (same code as the hand-written chain).
  - Compiler-flag probe: `-opt nocse` on this unit lifts most walkers and ToneLight by 1-3%
    (retail reloads `scene->field_0x0c` in each branch) but drops ComputeInheritDir and
    SetupMatrixPair, so it is not retail's setting. Not adopted. The repeated reloads and the
    `neg/or/srwi.` flag tests stay open.

- code_804B59C8 (collision manager, 2026-12-16)
  - CColiMgr's vectors (ray origin/direction, reference position, AABB corners, OBB plane
    normals, sample points, sampled normal) are `ml::CVec3`; the old `nw4r::math::_VEC3`
    casts are gone. makeObbPlanes builds each axis pair with `axis * -1.0f` and
    VEC3Scale/VEC3Add/VEC3Dot per plane (11% to 50%).
  - resolveHitBwd/resolveHitFwd compute the hit position z, x, y, use `VEC3Sub` plus
    `CVec3::dot` for the edge tests, and pass `&pos` straight to the callback.
  - ScnResourceEntry is a hit position and a hit normal (`ml::CVec3`), the same layout
    code_804BD8E8 uses. The four registration callbacks take `const ml::CVec3*` pairs;
    appendScnEntA was renamed in all regions. regScnHitDist is `VEC3Sub` + `dot` with an
    early return when the threshold is below the distance.
  - clipTri6Plane works on `ml::CVec3 poly[9], out[9]` and `f32 dist[9]` (retail's frame
    has room for 9 vertices, the most a triangle clipped by six planes can have), with
    VEC3Sub/dot/VEC3Scale/VEC3Add for the intersection (45% to 77%).
  - segVolumePass: the ray direction is `pos2 - data` (retail ps_sub order); the old C
    computed `data - pos2` (behaviour fix). The raw u32 copy of the ray origin is now a
    CVec3 assignment.
  - Open: retail's 12-byte copy `lwz 0; lwz 4; stw 4; stw 0; lwz 8; stw 8` is MWCC's
    copy when it thinks source and destination may overlap (reproduced by
    `m->p = gm[i].q` with a global source and pointer destination). Retail uses it for
    param-to-global copies too, which our build treats as non-overlapping; no variant
    (types, unions, inline helpers, `-ipa off`, address-taken tables) reproduced that.
  - Open, larger: sColiStageConfigTable is a table of pointer-to-member-functions
    (each entry is MWCC's `{0, -1, fn}` PTMF), and CColiMoverState 0x7C..0xC0 are PTMF
    slots copied from it. Typing them for real means making the ~35 callbacks members of
    the collision classes (renames in all regions). Worth doing as one batch; the copies in
    segVolumePass/obbVolumePass/begin*Pass/updownRay*/scanVertQuery/initColiMover depend
    on it.

## Core scheduler rebuild (code_804DEDA8, SCHED-* landings, 2026-12-16)

- CSchedAnimItem::TintColor is the colour-tint kernel (was SchedAnim_NoOp). Its
  paired-single body is the one PLAN §17.6 PS-backend use in this unit
  (`CSchedAnimColor_ps.inl`, logged in attempts.jsonl as a policy exception). SplitHue and
  HsvToRgb became CSchedAnimItem members (pseudo_member fix) and are now exact; they sit
  after SchedAnim_RefreshScaleVec, as in retail .text. Their ◇ is sdata2 pool order:
  retail's pool has a second unsigned-int magic double (ResolveElem) and the
  InitRand3Ch/TintColor constants before 4.0/6.0. Open.
- SchedAnim_EvalSpline (19% to 45%) uses CVec3 operators. A CVec3::operator+ that goes
  through add() fits better here but breaks extab in kyoshin CfGimmickWarp and
  CfObjectModel, so the header is unchanged.
- SchedElem_ClaimNode was three functions merged by a tail call: split in symbols.txt
  into ClaimNode, SchedElem_BindFree and SchedElem_AddNode (all exact). EffObjFlags moved
  to CScheduleItem.hpp and CEffectObj::mObjFlags uses it.
- AdvanceQuad (24% to 99.5%): CSchedAnimItem's 0x10/0x28/0x34 triples are ml::CVec3
  (mVel10, mPos28, mMul34) and the body is a switch with direct nw4r VEC3Add/VEC3Scale
  (retail has no temporaries). CEntryVec10::mVec is an ml::CVec3.
- Resource entries: CResLookup, CSchedResMgr and DedccHdr were three views of one
  0x18-byte entry; they are now one CResEntry (typed tables, mHeapFlag bitfield).
  SchedRes_LookupKeyIndexed was renamed to the new mangling in all regions.
  __dt__804DEDCC (the bind/init function, despite the dtk name) now walks the resource's
  chunk chain at res+0x20 (the old C walked entry+0x20, a behaviour fix) and frees the
  entry through the shared inline SchedRes_FreeEntry that __dt__804DF068 also uses
  (46% to 95.5%). Open: retail lowers its 4-case switch as a binary tree and reloads the
  type, which only GC/3.0a5.2 reproduces (Wii/1.1 always emits a cmpwi chain for up to
  6 cases; empty cases are dropped). The unit is otherwise clearly Wii/1.1, so this is
  left as is. gEffectSystem's flag word is now bitfields (mResBank, mMem1Active).
- Pools: the schedule-item, effect-object and effect-node pools each have an inline
  claim() (ring scan from the last released handle). The three Claim* functions went
  from 64-70% to ~99.4%; the rest is a count/last register swap. CEffectObj is padded to
  its real 0x22C size so CEffectPool holds CEffectObj* directly (CEffectObject removed).
  ClaimConstruct's failure path is SchedFx_ReleaseIndex inlined.

## Scheduler and BDAT helpers, second pass (SCHED-RAND3CH/RESOLVE/SPLINE14/POSDIR/TEXCACHE, K135-BDATCOL/RANK6, 2026-12-16)

- Behaviour fixes found while matching code_804DEDA8: SchedEntry_ResolveElem took the
  modulo with the wrong element's limit, passed the advance count by value and read the
  channel byte from the third pick instead of the first. SchedAnim_UpdateSpline14 read
  its mode word from +0x00 (it is +0x0C, now CSchedAnimItem::mSplineMode), missed the
  early return on a negative rate and checked the wrong spline window slot.
- SchedRes_FindOrClaim matches through a bool-returning scan helper (SchedRes_IsLoaded);
  retail's li 1 / li 0 + test is that inline. A goto version also matched but goto is a
  smell counter, so the helper landed with a single_use_inline allowance (FQ-060).
- SchedAnim_AdvanceColor8 (92% to 99.7%): channel B rounds to 0.1 steps through a
  volatile u16 that retail stores to the stack and never reads back. The last 4 lines are
  a float register swap.
- sTexLoadCache is now CTexLoadCacheEntry[8] (same .bss size and address) and
  SchedTexLoadCached indexes it directly, which is retail's addressing. A register
  colouring difference is left.
- CVec3 operator+: SchedAnim_EvalSpline in monolib fits an operator+ built on add() (temp
  plus copy), while kyoshin CfGimmickWarp and CfObjectModel fit the current header. The
  libraries look like they were built against different header versions; the header is
  unchanged (the CVEC3-ADD trial was rejected on extab).
- code_80135FDC: the BDAT column getters hoist the column string, keep the table pointer
  in one local and test it once (MapSexFlagGroup, LookupItemTypeTable exact;
  BuildItemNameStr and BdatGetRankByName left with callee-saved register colouring).
  MapValueToRank6 is a switch now (no goto); its body and GetLandmarkMapId's are inline
  helpers that BdatGetRankByName also inlines. PaneMatGetS16QuadByName inlines a copy of
  PaneMatGetS16Quad's body (PaneTevColorS10, single_use_inline allowance under FQ-060;
  the unit builds with -inline noauto, so the copy comes from an inline helper).
- AccumPaneWorldPos/B and ScalePaneWorldPos look like one recursive inline function
  expanded three levels, with out-of-line calls to code80135FDC_setVec3, copyVEC3 and
  Vec3AddInto at the depth limit (retail emits those copies right after it). That needs
  the unit's inline flags worked out first; left open.
- Left for the register pass: SchedAnim_InitRandDir14 (a constant 1 is kept in r29 across
  PickRandom), SchedRes_AllocEntries, UpdateSpline14, the Claim* trio, AdvanceQuad,
  RerollSlots, TintColor.
- CScnEnvLgtCtrl int->float conversions: retail uses MWCC's native (f32)int casts
  (lis 0x4330 / xoris / lfd / fsubs against an anonymous magic-double literal), so the
  union-built doubles and the named kCurveIntToF64Magic / kLgtOneShared constants are gone
  from BlendCurveSlots and RefreshEntryFade. The anonymous literals are pooled first in
  .sdata2 (0.0f, 1.0f, the signed magic), which made .sdata2 byte-identical to retail.
  RefreshFogList and PushFogSlot0 still use the unsigned-byte union path
  (kFogByteToF64Magic); retail is native there too, left open.
- CScnEnvLgtCtrl fog types: the +0x1C rows start with an ml::CCol3 (whole-struct copies
  in RefreshLightRows), fog-gate entries are 0x3C bytes (CScnEnvLgtCtrlFogEnt) and the
  +0x44 array holds CScnEnvLgtCtrlFogKey keyframes (colour, start/end, u16 time/fade).
  field_0xE4 is s32 (retail compares signed). scnLgtWalkFogGateEntry reloads the entry
  flags through the raw entry pointer inside the slot-count loop, which retail does too.
  RecomputeSlotField walks the mBaseB list as CScnEnvLgtCtrlWorkEnt3C.
- Left for the register pass: scnLgtReadLightDataWords/Raw (a 576-way store-order search
  found nothing exact; best was 4 lines off).
- CfNandManager: MWCC ignores `__attribute__((packed))`, so the old packed CfNandEntryHead
  was 0x2C bytes and shifted every later field of the work entries and save images by 4
  (by 0x38 across the 14 entries). The head is now u16 + three 12-byte halfword records
  (retail copies them as word pairs), with the 0x28..0xE8 and 0xE8..0x17A ranges as
  whole-struct copies; the source-entry gaps are corrected to retail offsets (0x177C,
  0x17CC, 0x34D4). The CActorParam at source +0x17C is embedded (retail calls its vtable
  through the entry address); the entry still reads it as a pointer word, left open.
- NandImageMake returns int and fills each tagged region in retail order (FLAG, GAME, TIME,
  PCPM, CAMD, ITEM, WTHR, SNDS, MINE, THUM, TBOX, OPTD). Retail keeps image+0x10000 and
  image+0x20000 in callee-saved registers across the calls; ours rebuilds them, left for
  the register pass. NandDownsample reads 4x4-tiled RGBA8 and writes tiled RGB565 with a
  rounded nearest-pixel scale; the 164x116 size is held in int locals (retail converts
  them at run time).
- Collision mover unit (coli/code_804B59C8): the 0x3E8 .data block that was
  sColiStageConfigTable is 83 compiler-made member-function-pointer constants
  ({0, -1, fn}), one per `state->cb = &CColiMoverState::fn;` expression in creation
  order. The callbacks are now CColiMoverState members (typedefs TriCb, QueryCb, HitCb,
  ListCb, GateCb) and the old views (CColiSrc, CColiThing, CColiVolume, CColiObj,
  CColiEntry, CColiEntry2, CColiRegObj, CColiBitObj) are gone; symbols.txt carries the
  constants as scope:local @N objects. Eleven constants between segVolumePass's and
  updownRayPass's are referenced by no retail code: a sibling pass (sampleInFront +
  appendQryIdx4) that the linker dead-stripped. It is restored as segVolumeFrontPass and
  the linked view drops its code.
- MWCC aliasing: a `const T*` input parameter lets MWCC hoist loads above stores; retail
  allocMoverTbl and regColiVolume keep the interleaved order, so CColiInEntry is passed
  non-const. obbVolumePass seeds the query AABB from lbl_eu_8065F3F0 /
  sColiQueryBounds.max (it read past the old table before); those are ColiQueryVec while
  CColiMgr uses ml::CVec3, so the copy goes through a reference cast. Unifying the
  query-box types across code_804BAE10/code_804BC9EC is left open.
- Renamed lbl_eu_80665988 -> sColiHitCount and lbl_eu_8065F428 -> sColiHitList (the
  32-entry hit list filled by appendScnEntA/B). Still open in the unit: the GQR5 s16
  window in every pass function (mtgqr before Coli_CheckFlag) and the pass functions'
  register allocation.
- The coli unit's .data split now ends at 0x8056F8EC: retail's last word before
  0x8056F8F0 is the next TU's 8-byte alignment pad (data allowance 4, same as
  CfResPcImpl). The 83 @N names in symbols.txt follow the compiler's numbering and need a
  resync when an edit earlier in the TU shifts it (objdiff pairs data by name). JP still
  carries the block as lbl_80572D50; left as is.

## Effect scene unit split and pool order (fx2B8-1/split/2/3, 2026-12-18)

- TU split: retail `.sdata2` for code_804CC2B8 ends with 360.0 plus a 4-byte pad at
  0x8066B140, and 0.0/0.9/2.0/1.0/255.0 then repeat. Only func_804D401C and the
  PushPalette/PushPoly passes use the repeats, the `.rodata` palettes belong to them, and
  TU-wide dedup means a repeat in a later text-ordered group is a second TU. The 13
  functions from EffFxInitNodeHead (0x804D80D4) to the end moved to the new
  EffectNodeList.cpp (`split:` allowance, us splits only). eu/jp splits are coarser here
  (eu has no data sections for this unit) and were not mirrored.
- No TU-local views (owner, 2026-12-18): EffectInit, EffectStruct, EffectSceneFlags and
  Vend now live in EffectNodeList.hpp, and code_804C8718 uses them. ListOwner/EffectInfo and
  RenderTypeObj/SwapHolder were views of the head's 0x14/0x10 objects and are folded into
  RenderMat/MtxHolder. EffFxFindLinkSlot takes the RenderObj head
  (`EffFxFindLinkSlot__FP9RenderObjPC4Vend`).
- Definition order: under `-ipa file`, text order follows the forward declarations, but
  the float pool is created in definition order. TU1 defined its functions out of retail
  order, which drifted every pool offset (◇). Defining the 38 functions in retail text
  order fixed the pool; ResetPlacerColors' unreferenced 0xFFFFFFFF entry is a local
  `GXColor white = {0xff, 0xff, 0xff, 0xff}` (the old extern label is gone).
- TexMtxSrc is one 0x54-byte type in monolib/core/code_804F0258.hpp (texture scroll and
  repeat as CVec3, the 2x4 texture matrix at 0x24). It replaces core's QuadTexCtx (renamed
  drawMarkerTrail) and both local copies; the full size gives the node-walk renderers
  retail's 288-byte frame. EffResParam returns int (retail compares the byte signed), and
  the additive flag is `EffResFlag(res, ofs)` = `res != NULL ? res[ofs] != 0 : false`.
- Open in code_804CC2B8:
  - The extern labels lbl_eu_8066B0D8/B0DC (1.0f/0.0f) are load-bearing. A `0.0f`
    literal gives `fcmpu f0,f4` where retail has `fcmpu f4,f0` (AccumToneVec,
    SetupSceneMatrices), on either operand side.
  - The CanDraw tail is folded to neg/or in every spelling we tried (separate returns,
    BOOL, ternary, `== 0`, BOOL callee); retail branches.
  - The GXColor build/copy slots are swapped (we build at 8 and copy to 12; retail
    builds at 12). The same happens in PushPolyPass and in SegmentRegionTest's CVec3
    temps. Oracle frame: the higher-numbered (inline-time) temp gets the lower offset.
  - ApplyNodeSpace still has the case-8 binary-tree pivot. Probed 2026-12-18 with
    standalone files (`/tmp/xb/sw`, unit flags). All 9 walks share the identical retail tree
    (`cmpwi 8; beq; bge; cmpwi 0; beq; blt; cmpwi 4; bge; b; cmpwi 13; bge`).
    - MWCC only builds that tree when the five ranges 0 | 1-3 | 4-7 | 8 | 9-12 still
      have separate targets when the switch is lowered.
    - Wii/1.1 (also 1.0-1.7) merges any empty case into the switch exit before lowering.
      Tried: `break`, `(void)0`, `{}`, `do{}while(0)`, dead locals, empty inline or
      deferred-inline calls, and `return` inside an inline, both front-end and
      `-inline auto`/`deferred`.
    - Only a `return` in a function that is not inlined, or a live body, keeps the targets
      apart. A live body leaves code behind; for example, a dead int-to-float conversion
      keeps its stack stores.
    - GC/3.0a3-3.0a5.2 keeps explicit empty `case 1: case 2: case 3: break; case 8: break;`
      separate and emits retail's tree exactly. The whole TU under GC/3.0a5.2 drops from
      21 to 14 ✓, so it is not the retail compiler.
    - Reading the u32 class through the s32 `EffFxSubClass` gives our signed `cmpi` range
      chain; a plain int field gives the `subi/cmplwi` form.
    - Optimizer switches (`-opt nocse/noprop/nodead/nopeephole/nolifetimes`, -O2/-O3,
      `-ipa off/function`) change none of the four retail markers: the tree, the branchy
      CanDraw tail, the bit-10 bool materialisation and the `scene->field_0x0c` reloads.
    - Open; the walks cannot reach ✓ until this is explained.
    - Update 2026-12-18: the effect is explained, the trigger is not. All four markers are
      what MWCC emits when the IR optimizer is turned off for the function (in GC 2.6/RC1
      the flag is `DisableDueToAsm`; see
      mwcc-tools/gc2 `IroLinearForm.c` ST_ASM and `IrOptimizer.c`). With it set,
      IRO_RemoveLabels/OptimizeSwitches, CSE and conditional simplification are skipped,
      while TransformTree and the backend still run.
      - What sets it in the GC2 source (not yet verified for Wii 1.1): an asm statement whose effects are an optimisation barrier
        (side-effect opcodes such as nop/sync/dcb*/mtspr, `b` to an immediate, or a
        call/branch without labels). Under `#pragma optimizewithasm off`, any asm sets it,
        including register-variable asm such as `fctiwz`.
      - Probe evidence: an inline `asm { nop }` in the standalone walker reproduces the
        tree, the reload after the tree, the shared `lhz`, neg/or on both bits, and the
        reload at the else. Register-variable asm with optimizewithasm on, `__sync()`,
        volatile, dtors, function size, and asm in other or unreachable functions do not.
      - Real TU, diagnostic only: an `asm { nop }` at the top of Type5Walk takes it from
        117 to 54 diff lines. Every marker disappears; what is left is the GXColor slot
        swap and argument/init order.
      - `#pragma optimization_level 0` and `global_optimizer off` give partial
        reproductions. They are not retail: level 0 loses the shared `lhz`, and
        global_optimizer off loses the neg/or and adds a frame pointer.
      - Still open: which construct in retail carries the barrier. No barrier opcode
        is visible in retail's walkers, so it must come from asm whose instructions look
        compiler-generated.
      - Wii 1.1 gate, read from mwcceppc.exe: `IRO_Optimizer` (0x592110) sets the only
        disable flag (byte 0x79721a) from the statement check at 0x5e1f20. Nothing else
        writes it, and there is no size bailout. The check fails on:
        - an asm statement that the asm-effects hook reports as a barrier;
        - an expression or object whose qualifiers carry alignment bits (`& 0x1f000000`,
          via 0x455b30). Probes reproduce the tree with an `aligned(N)` local, a referenced
          aligned global, a member declared `aligned(4|16)`, or a typedef with
          `aligned(4)`, even when it is used only in a cast;
        - ENODE 63 (ETEMP by the CW enum layout). Struct temporaries, ternary structs,
          dtor temps, copy-ctor temps and inlined struct returns all failed to leave one.
        Ruled out:
        - aligned struct tags (as member, pointer, copy or field);
        - `#pragma pack` / `options align`;
        - other compilers (GC/3.0a5.2 and Wii 1.0–1.7 give the same or worse code).
      - Retail evidence:
        - Type5Walk uses the same stack slots as our build, so it has no extra local.
        - No header the TU includes carries an alignment attribute.
        - No scene field is shared by all 14 IRO-off functions and absent from the
          matched ones.
        The split is purely by size: every IRO-off function is >= 0x45c and every matched
        one is <= 0x2dc. AccumSubObjDir and SegmentRegionTest (0x220–0x24c) get worse under
        a barrier, so they are IRO-on in retail.
      - The binary-wide bool-tail fingerprint (`b; li 1; cmpwi`) is not specific to
        IRO-off: matched functions reproduce it with goto lattices (CtrlMoveBase).
      - Decision: do not land `asm { .align 4 }` / `asm { nop }` shims. With no retail
        construct found, whether to accept a barrier as a stand-in is the user's call. The
        render walkers, InitSceneFromSrc, UpdateLightColor, SceneAim, ToneLight,
        SetupMatrixPair and ApplySceneMatrix stay parked until then.
      - Member-alignment sweep (diagnostic builds, all reverted):
        - The `asm { .align 4 }` barrier breaks SetupSceneXforms, TestSegmentRegionA/B,
          TransformStoredDir, SetupAxisRotation, ComputeInheritDir, AccumSubObjDir and
          SegmentRegionTest. Those 8 are proven IRO-on in retail. TickDispatch,
          AccumToneVec, NormalizeDirDelta, SetupSceneMatrices, DriveAttachedLight,
          ProjectWorldToScreen and BuildScaleMatrix don't change, so they can't tell
          either way.
        - `aligned(4)` on `RenderNode::mtx` flips exactly the 8 render functions to the
          barrier shape and costs no ✓. Only this TU reads the slot table (stride 0x34,
          so any real attribute must be <= 4). There is no positive retail evidence.
        - `ml::CMat34` members flip SetupMatrixPair and ApplySceneMatrix. CMat34 is
          game-wide, though, so a real attribute there would turn IRO off far outside
          this TU. Implausible.
        - `EffectNode::field_0x08` flips the walkers, InitSceneFromSrc and
          UpdateLightColor, but breaks two proven IRO-on functions, so it is ruled out.
          `SceneSubObj::field_0x1c` flips only the 3 render functions that aren't walkers.
        - No member or type our source uses covers all 14 IRO-off functions and
          misses the 8 IRO-on ones. Covering them needs three or more unrelated aligned
          members, which is less likely than one construct we haven't modelled.
        - EffectNode now lives in `monolib/effect/EffectNode.hpp`. That folds the
          view code_804C8718 had of it; landed as fx2B8-hdr, both TUs byte-identical.
      - Further candidates (2026-12-18), diagnostic builds only:
        - Ruled out:
          - destructor temps: every extab entry is the same 8-byte, action-free form;
          - per-function `#pragma optimization_level` 1–3, `optimize_for_size`,
            `opt_propagation off` and `opt_common_subs off` (best is 102 diff lines on
            Type5Walk, against the barrier's 54);
          - conversion helpers using an `__fctiwz` intrinsic or asm with a union;
          - `#pragma pack(1|2)`.
        - Best candidate so far: a `GXColor` local declared `__attribute__((aligned(4)))`.
          - In `EffFxSceneColor` it flips exactly the 8 render functions.
          - In UpdateLightColor's `col` local it takes that function from 12.1% to 90.8%.
          - It costs no ✓ either way, and none of the 8 proven IRO-on functions touch
            GXColor.
          - Not proof: the colour stack slots stay swapped against retail (build at 8,
            copy at 12), exactly as with the barrier, whether the local sits in the helper
            or the caller.
          - Matched GXColor users elsewhere are all small, so they neither confirm nor
            refute the attribute.
        - Still unexplained: InitSceneFromSrc, UpdateNodeToneLight, UpdateSceneAim,
          SetupMatrixPair and ApplySceneMatrix. None has a colour local. SceneAim and
          ApplySceneMatrix inline nw4r helpers that call `nw4r::db::Warning`.
      - Landed 2026-12-18 (fx2B8-lightcol, fx2B8-walks), user-approved inference:
        - UpdateLightColor ✓ with an aligned `col` local.
        - Color slot order: the swap is fixed. Retail builds the color at sp+0xc and
          copies it to sp+0x8. Only one shape reproduces that: a walk-local aligned
          aggregate passed by value to `EffFxSetNodeColor(node, col)`. Every inlined
          builder fails; probed forms are helper return, helper return plus named local,
          out-pointer/reference, nested builder, and compound literal.
        - The other shape fixes, each with its evidence:
          - `EffectNode::field_0x19c` and `RenderNode::mtx` are `ml::CMat34`. Several
            sites already cast to it, and `getTranslation()` gives retail's reversed
            float registers for the walker `pos`.
          - 0x268..0x274 is an `ml::CVec4` (xy and zw are the two texgen scrolls).
            CETrail's `Trail_UpdateGeom` takes a `CVec4*` there.
          - `TexMtxSrc::init(tex, index)` and `setTrans(const f32* uv)`: retail loads
            every input before the member stores, which needs by-value arguments and a
            nested pointer read.
          - The texture-repeat bytes convert as `u8` (no xoris).
        - Type5Walk and Type7Walk are at 97%, with retail size. Two shared residuals are
          left; the regalloc explainer rates both unreachable by order:
          - the prologue `lis 0x4330` register (r0 vs r6, against the SceneCanDraw class
            load);
          - in the case-0x11 `PSMTXScaleApply` argument copies, retail sets r4 before r3.
            nw4r `MTX34Scale` does not change this.
        - Type6, Type4 and TypeC also have a scene/node/res GPR permutation.
    - Landed 2026-12-18 (fx2B8-walks3, fx2B8-walks4): Type5, Type7, Type6 and Type4 walks ✓
      (TU 24 → 28 ✓).
      - Case-0x11 argument order: retail's `mr r4` before `mr r3` appears only when the
        `PSMTXScaleApply` destination goes through a second local naming the node matrix
        (`ml::CMat34& out = node->mtx;`). An inline parameter is not enough: a static
        `CMat34::scaleApply(out, mat, scale)` and a const member both kept our order.
      - Prologue `lis 0x4330`: `setup_floating_conversion` (RC1, ≥4 int→float conversions)
        mints the constant before any statement code, so no source order can move it.
        What moves it is the SceneCanDraw class value held in a local
        (`s32 type = sub->field_0x04`): the low-numbered local is colored after the
        constant, which gives retail's r5 class value and r0 constant.
      - Scene/res permutation: passing the walk's `scene` local to the out-of-line
        projection kept `scene` from sharing the incoming argument register. Retail
        passes the walker's own incoming node. `EffFxProjectWorldToScreen` now takes
        `EffectNodeList*`, the type the dispatcher (code_804D3F60) hands every walker. Its
        `D3B14Cam`/`D3B14CamObj` view of the scene is gone; the camera comes from
        `scene->field_0x08`'s MatFlags. Walkers taking `EffectNode*` directly would explain
        the bytes equally. It was not taken because it moves the cast into all six
        dispatcher call sites and renames six symbols, with no evidence either way. With
        this fix the node-first declarations are no longer needed and were dropped.
      - Type4: the normalized time reads `scene->field_0x29c.z` twice (no `len` local), so
        retail loads the constant first.
      - TypeC is at 98.1%, parked. Retail evaluates the clamp argument
        `!EffFxSubScreenSpace(sub)` after the desktop load, yet keeps the inline bool
        normalization (`neg/or/srwi` before `cntlzw`). Every inline form is evaluated before
        the other arguments: through a sub parameter (an early object, r4) or through a
        scene parameter (a temp minted first). A desktop getter inline does not reorder this.
        A direct bitfield read gets retail's registers but drops the bool step; the front
        end folds `(bool)` casts, `!= 0` and `?:` on 0/1 values. Traces:
        `/tmp/xb/e5/c_{inline,direct,s,b}.json`.
    - Landed 2026-12-18 (fx2B8-quad, fx2B8-quad2, fx2B8-trail, fx2B8-chain): SceneQuad,
      Type8Trail and ChainStrip ✓ (TU 28 → 30 ✓, only TypeC left in the render group).
      - Texture setup: SceneQuad, ChainStrip and Type8Trail share one inline,
        `EffFxLoadSceneTextures(scene, CTexLoader*)`, which returns the texgen count as `u8`.
        Evidence: its two `ml::CMat44` scroll matrices sit in the ≤64 size class in
        locals-list order after the caller's Mtx temporaries, and the count is used as a
        `u8` directly, with no `tg` copy. The renderers' second argument is the
        texture loader in all three (ChainStrip's `index` included), so it is typed
        `CTexLoader*` instead of `void*`. The cached-count switch uses `case 2:`, not
        `default`, as retail's compare tree has three explicit targets.
      - SceneQuad: the quad corners write the literal `0.0f`, which reloads at each FIFO
        write. The extern `lbl_eu_8066B0DC` gets CSE'd and retail does not. The material colour
        compare reads the word, then passes `const GXColor& color = node2->col`, which stops
        value numbering from reusing the compared word for the store. TEV op is
        `GX_MODULATE` (retail `li r4, 0`). Same for ChainStrip.
      - Type8Trail: `SceneFlagBits` gains `b6` (0x0040), the "trail geometry dirty" bit.
        Retail tests the trail pointer twice (a second branch on the same compare), and
        evaluates the four tone bytes from -1 down to -4 (w first) before building the
        `CVec4`.
      - ChainStrip frame (864 → retail's 800):
        - The two edges are one `EffStripEdge edges[2]` (72 bytes, the same size class as
          the two 18-float coordinate arrays). Only then do they sit above the arrays
          (texB 448, texA 520, edges 592).
        - texA/texB are function-scope locals shared by both cases. Per-case arrays give
          three of them.
        - The strip colours are assigned (`prevCol = EffFxSceneColor(scene)`), not
          initialized: retail's word copy into a return temp is followed by a byte-wise
          `GXColor` assignment.
        - The prologue is an inline, `EffFxSnapshotRenderNode`: its slot-colour temporaries
          (built at 20, parameter copy at 16) come after the strip's return temps (24/28),
          which only a later inline expansion gives. It landed with a `single_use_inline`
          allowance.
        - The other six walkers also stay ✓ with this inline, but SceneQuad does not: its
          extra 4-byte local must sit below the colour temps. So SceneQuad's prologue is
          explicit in retail, and the others keep the explicit form they landed with.
      - ChainStrip edges:
        - The centre is `mtx.getTranslation()`, which fixes the x/y/z register order.
        - The side points go through `ml::CMat34::mul` inside a by-value inline
          (`EffFxMulPoint`). Both PSMTXMultVec pointers then come from inline conversions,
          so retail sets up `r5` (out) first. The shared raw-`Mtx` `EffFxMtxMulVec` keeps
          its other users' order (r4 first) and stays separate.
        - The chain link is read as `(s16)walk->field_0x02` (`lha`).
      - ChainStrip vertex colours are read through function-level references
        (`const GXColor& from = prevCol; const GXColor& to = nodeCol;`). The red byte
        (offset 0 through the reference) then becomes a plain temp, while green/blue/alpha
        stay GXColor4u8 parameter objects. That gives retail's r0/r3 for the two reds and
        r4–r9 for the rest. A wrapper inline around GXColor4u8 also separates the red byte,
        but mirrors green/blue/alpha (oracle traces `/tmp/xb/traces/chain{,2}.trace`). An
        unrolled `for (s16 j…)` over the three edge points stays a counted loop.
    - Landed 2026-12-18 (fx2B8-accum): AccumSubObjDir 66.7% → 93.2%.
      - `EffectNodeList* node` is declared at the top (C style). That swaps r29/r30 to retail's:
        node r30, refresh mode r29.
      - The mode is a `u8`, so no `& 0xFF`.
      - `dir` goes through `ml::CVec3& d = dir`. Retail holds `&dir` in r29 across the
        PSVECNormalize call and reuses it for the scale.
      - Left: work-register naming inside the nw4r paired-single asm inlines. Retail's
        VEC3Scale has work0=f1/work1=f0, and its temp/step address registers are swapped.
      - SegmentRegionTest (83.1%, parked) has the same symptom in VEC3Sub (retail
        work0=f1/work1=f2), plus the subtraction temp/`diff` slot order. Tried with no
        effect:
        - `diff = a - c`, as initialisation and as assignment;
        - `diff -= c`;
        - a direct `nw4r::math::VEC3Sub`;
        - a by-value squared-length inline.
      - Read the PSD decoder's W digit with care: it shows the parity of the base register,
        not the W bit.
    - Landed 2026-12-18 (fx2B8-isf, fx2B8-tone3, fx2B8-mpair): the IRO gate traced, and three
      shape fixes.
      - Gate (Wii 1.1 `IRO_CanThisIRBeOptimized`, VA 0x5e1f20, file offset 0x1e1320; RC1 0x5DC980 has
        the same body). Probes with the real compiler: an aligned member (`aligned(1)` too), a
        pointer to an aligned typedef, or an aligned local turns IRO off. A struct-level `aligned`,
        `#pragma pack`/`packed`, or an unaligned member of the same struct does not.
      - Forced compilers for classification: patch offset 0x1e1320 with `b0 01 c3` (IRO always on)
        or `30 c0 c3` (always off). Copies: `/tmp/xb/iro_stage/cc_{on,off}`. Diagnostic only.
        Retail is IRO-off for InitSceneFromSrc, UpdateNodeToneLight, UpdateSceneAim and
        ApplySceneMatrix. SetupMatrixPair is IRO-on.
      - Header `aligned(1)` sweep: only `EffectNode::field_0x1c` (fade countdown) flips exactly
        InitSceneFromSrc, ToneLight and SceneAim without touching an IRO-on function. There is no
        retail evidence for it, so it is not landed; landing it is the user's call. No member is
        exclusive to ApplySceneMatrix, and any aligned local there gives identical code, so its
        trigger cannot be identified from the output.
      - InitSceneFromSrc (47.3% → 51.6%): `field_0x04` is `s16`, the flag bits are stored straight
        into `out->flags`, and the tone tail goes through `field_0x14`. Forced-off leaves 18 lines,
        register numbering only.
      - UpdateNodeToneLight: forced-off is now an exact match. Changes:
        - `MatFlags::toneRestart` (bit 0x40) read through a `bool restart` local. A member
          accessor on the `(MatFlags*)` cast trips `scalar_this_cast`.
        - `AnimProcFlags::isActive()`.
        - C-style `u8 sel` / `u32 v, w` declarations before the `sub` local.
        - Under IRO-off, a 1-bit bitfield converted to bool emits `extrwi/neg/or/srwi.`.
      - SetupMatrixPair (65.5% → 86.2%, retail size). After the world concat, `field_0xb8` is
        added into the translation. `b`'s translation is copied per component through
        `((ml::CMat34*)a)->getTranslation()`, which gives retail's three dead CVec3 temps
        (sp+0x20/0x2c/0x38). Left: the GPR permutation of type/spA/spB (retail r26/r27/r28,
        ours r29/r26/r27). Using `type` directly, `u32 tp`, and moving the `fb`, `ground` or
        `local` declarations didn't fix it (best −4 lines).
      - Still open: UpdateSceneAim (forced-off 556 vs retail 584 instructions, retail frame 0x40
        larger, so locals are missing) and ApplySceneMatrix (forced-off same length, register
        coloring in the `EffFxMtxIsIdentity` inline; retail uses `_savegpr_16`).
      - Landed (fx2B8-fade, user-approved): `EffectNode::field_0x1c` is `f32 ALIGN(4)`. The
        exclusive-flip result above was the evidence, and the stock build confirms it:
        UpdateNodeToneLight → ✓, InitSceneFromSrc 51.6% → 95.7% at retail size, UpdateSceneAim
        0.3% → 3.8%. No other function in either TU moved. InitSceneFromSrc has three residuals
        left: obj r3/r4 and arg-load order before `SchedRes_ResetAnimViaTable`, the trail
        sub-object e8/e4 load order, and the tone `fmadds` operand order. Moving locals,
        reordering operands, and adding a `rnd` local or a split scale all leave the output
        byte-identical or worse. Using CETrail.cpp's parameter types (`s16`, `u8*`, `u8`) adds an
        `extsh` and drops the bool step, so retail's caller saw int/bool parameters.
      - Landed (fx2B8-aim1): UpdateSceneAim 3.8% → 18.3%. Changes:
        - `EffFxIsAimClass` reads the class as `s32` (retail `cmpwi`), with `if (...) return TRUE;
          return FALSE;`. That gives retail's single bool. AccumSubObjDir is unchanged.
        - The blend range test is `!(blend <= 0 || 1 <= blend)`: retail branches with
          `cror lt|eq` + `beq` on both compares.
        - `MatFlags::scaleByMat` (0x800) with an `isScaleByMat()` accessor: the bool conversion
          gives retail's `extrwi/neg/or/srwi.`. AccumToneVec keeps its explicit `-bit|bit` form
          because it is IRO-on, and the accessor loses its ✓ there.
      - UpdateSceneAim left: in retail every `CVec3 + CVec3` result gets one extra float copy
        into a temp (about 0x40 of the missing frame), plus the stack order and the yaw/pitch
        spills.
        - `ml::CVec3::operator+` implemented through `add(out, *this, rhs)` (the commented-out
          form in CVec3.hpp) reproduces the copy: frame 0x280 against retail 0x290.
        - The global change was rejected (cv3-opadd) on two extab regressions:
          - doWarp goes 74.8% → 30.7%. But with forced IRO-off, `add()` and
            `CVec3 probe = pos + CVec3(0,2,0)` (no `top` local), doWarp is at 46 diff lines
            against 100 stock. So doWarp looks IRO-off in retail, and its trigger is unknown.
          - CfObject_snapMoveTarget (IRO-on) improves to 24 diff lines against 28 with
            `add()` plus `ml::CVec3::add(lifted, probe, offset)`.
        - Next: find doWarp's IRO trigger with the aligned(1) member sweep, then land the
          operator+ change with both call-site fixes.
        - Correction, landed as cv3-opadd2: doWarp is IRO-on. The 16.8% figure came from an
          alignment shift; the stock compiler with `add()` gives 42 diff lines. It reaches ✓ with:
          - `ml::CVec3::operator+` through `add()`;
          - a member-wise CVec3 copy constructor (`x = vec.x; ...` instead of `set(...)`), which
            makes retail load x before z in the `&ml::CVec3(pos)` temp;
          - `dest` declared up front, `probe = pos + CVec3(0,2,0)` with no `top` local, and the
            fade colour as a `&ml::CCol4(...)` temp (temps sit below the named locals in
            creation order).
          CfObject_snapMoveTarget uses `ml::CVec3::add(lifted, probe, offset)`. No losses across
          the 454 units that include CVec3. UpdateSceneAim goes 18.3% → 27.7%.
      - Landed (fx2B8-aim2): UpdateSceneAim 27.7% → 80.7%, size and frame equal to retail.
        - Stack layout is the evidence for inline helpers. MWCC places an inlined callee's
          locals at the frame bottom in ascending declaration order. Retail has vecA 0x8,
          vecB 0x14, diff 0x20, ofs 0x2c and ang 0x38 that way. toA/toB sit high, next to the
          nested-inline temps. So the function is `if (!aim) { EffFxDriftScene; return; }
          EffFxAimScene(scene);`, with the anchor pull as a nested `EffFxPullAnchors`. These
          land under a `single_use_inline +3` allowance (FQ-060).
        - The center lerp and the eased fallback have no `span` local:
          `(vecB - vecA) * t + vecA`. Retail's 0x44/0x50/0x5c are the op+/op*/op- outs in that
          order.
        - Yaw/pitch is a `CVec3 ang`. The two anchor transforms, the offset rotation and the
          inverse transform go through `EffFxMulPoint` (CMat34::mul), which gives retail's
          output-pointer-first argument order. FSqrt takes `x*x + z*z`, and ofs is assigned
          member by member.
        - `CVec3::isZero`: retail's IRO-off colouring gives temp r3 and result r0, while ours
          gives the reverse. Declaring `temp` first fixes that (SceneAim 82.0%), and
          `bool temp; bool result = false; temp = false;` also fixes the `li` order. Both cost
          CMat34::getRotAxis its ✓, because it is IRO-on and needs the current order. The
          header change was landed (cv3-iszero), caught at checkpoint (report-compare LOST),
          and reverted (cv3-iszero-rv). Parked: no single isZero form fits both optimizer
          modes.
        - Left: the isZero register pair above; register naming inside the nw4r PS asm inlines
          (VEC3Scale/Sub/Add) in the pull, lerp and eased blocks; the non-aim block's mf/temp
          r5/r6 swap; and PSMTXInverse argument order.
        - AccumSubObjDir reads 93.2% → 91.2% in hexdiff, but the stock-compiled text is
          byte-identical before and after (13 lines, r29 vs r30 for `d`). This is a measurement
          shift, not a code change.
      - Landed (fx2B8-asm1): EffFxApplySceneMatrix → ✓ (0x5cc).
        - It is IRO-off in retail. The trigger is `nw4r::math::VEC3 col ALIGN(4)` in the column
          normalise loop. Under the forced IRO-off compiler the same source is byte-identical.
          IRO-off keeps the inline `ml::CMat34& m` parameter as a pointer variable, which
          explains retail's `&m` saved register and its base+offset lfsx/stfsx loop.
        - Frame layout shows two inline helpers below the named locals:
          `EffFxNormalizeColumns(m)` and `EffFxMtxToRot(a, rot)`. That is the copy, the
          identity test, the normalise, the ±1 clamp and getRotXYZ. They land under
          `single_use_inline +2` (FQ-060).
        - `setFlag(c[3])` uses an implicit float→bool, which gives retail's fcmpu operand order
          (`!= 0.0f` reverses it). `trans = a->getTranslation()` needs
          `CMat34::getTranslation() const`.
        - EffFxMtxIsIdentity conflict: the 11-flag chain's register map follows declaration
          order, and the two callers need opposite orders.
          - IRO-off ApplySceneMatrix matches only with `t11 … t1` declared and initialised in
            that order.
          - IRO-on SetupMatrixPair's two identity blocks match exactly (all but one saved
            register, r26/r27, assigned elsewhere) with **forward** declaration
            `bool t1, …, t11;` and **reverse** initialisation `t11 = false; … t1 = false;`.
            SetupMatrixPair goes 224 → 188 difflines, against 364 with the landed helper.
          - Other forms all fail in both modes: plain `&&` chain, `?:`, early-return,
            per-element inline `near()`, a 3×4 loop, sequential `bool tk = tk-1 && …`, s32 flags
            and the code_804C8718 c11-first layout.
          - Kept one shared helper in the IRO-off form: it gains ✓, and two helpers that differ
            only in declaration order have no evidence of two retail helpers. SetupMatrixPair
            drops 86.2% → 78.0% (still ✗).
          - Open: find one source whose IRO-on and IRO-off lowerings give these two maps. Next
            step is the IRO dump of the flag variables.
      - Landed (fx2B8-cw1): RenderTypeCWalk → ✓ and InitSceneFromSrc 95.7% → 97.1%.
        - RenderTypeCWalk: `MatFlags* mat = scene->field_0x08` is a local before
          drawScreenMarker, which gives retail's r3 = field_0x0c / r5 = field_0x08 colouring.
        - InitSceneFromSrc (IRO-off): `CScn* scn = obj->field_0x10` is loaded before the
          ResetAnimViaTable call. `f32 rnd = mtRand()/2147483600 - 0.5f` is a local, the same
          shape as code_804DEDA8's random-scale reads, which gives retail's fmadds operand order.
        - InitSceneFromSrc's last residual is the trail ctor call. Retail loads sub->field_0xe8
          before field_0xe4. A scratch probe with a real `CETrail(...)` ctor called as
          `new (gEffectSystem[1]) CETrail(...)` (the CERandomizerSimple shape) compiles to the
          same size and keeps the e4-first order, so the ctor conversion alone won't fix it.
      - SegmentRegionTest (83.1%): retail's stack layout puts `diff` (0x8) below
        CVec3::sub's temp (0x14) and `len` at 0x20. That fits an inlined distance-squared
        helper. With that helper the slots match, but the r3/r5 address colouring flips
        (110 vs 113 equal instructions), so it was not landed. The FP colouring of the abs
        block is also unresolved after six variants.
      - Landed (fx2B8-smp2): SetupMatrixPair 78.0% → 89.0%. Its only remaining difference
        is the identity-flag order.
        - **Semantic fix:** retail's parent matrix is `b = spA` when `local` is set and
          `b = field_0x130 * spA` otherwise. Our source had the two swapped. Same size, so
          only the branch sense (bne vs beq) showed it.
        - No `tp` copy: retail reassigns `type` itself (type sits in r26, the lowest saved
          register). The switch is a signed compare ladder. `switch ((s32)type)` is propagated
          away under IRO, so the basis switch is an inline `EffFxInitBasis(Mtx*, s32)`.
          Also exact is an `s32 type` parameter plus renaming the symbol to `…_flP3Vec…`
          (the `Ul` is our guess, not evidence). That rename was blocked: the main-tree
          targets.json holds the other session's unledgered edits, so isolated copy-back
          CONFLICTs. Revisit once they land.
        - `EffFxIsOriented(grounded, faceCamera)` inline: retail's keep-local `||` puts its
          `li r3,1` in the first block.
        - The scene-local block declares `Mtx tmp` before `Mtx rot`; retail has rot at 0xb0
          and tmp at 0xe0.
        - EffFxAlignToGround stores `ang.x` before `ang.z`; this fixes the FP colouring.
        - Identity flags: SetupMatrixPair is byte-exact (sd.sh 0) with `bool t1..t11;`
          plus `t11 = false … t1 = false` (s32 too). ApplySceneMatrix is byte-exact only with
          the landed `t11 … t1` declarations. Wrapping SetupMatrixPair's tests in an extra
          inline layer (depth probe) is worse (248/302), so the order follows the IRO mode,
          not inline depth. Kept the single landed helper. Both exact forms are recorded
          here for whoever finds the unifying source.
      - `__dt__804D6C60` is declared TU-locally with an `s32` count, while CETrail.cpp declares it
        with `s16` and says it is really the CETrail constructor. It should become the real ctor.
        Done in fx-cetrail (below).
      - Landed (fx2B8-smp3, user-requested): SetupMatrixPair takes `s32 type`, renamed to
        `…_flP3Vec…` in all regions and targets. The `EffFxInitBasis` inline is gone: its switch
        sits directly before `PSMTXScaleApply` (byte-identical, still 89.0%). The copy-back
        CONFLICT is fixed by a new JSON-aware three-way merge for `tools/coop/targets.json` in
        `tools/coop/land/isolated.py` (`merge_targets_json`, keyed by target id, keeps our byte
        format; tests in `tools/coop/tests/test_land_isolated.py`). That land's targets
        regeneration also re-homed 107 unit/source/callgraph_source entries. All 107 agree with
        `config/us/splits.txt` ranges (checked: 107 ok, 0 bad), so they were kept.
- CETrail real class (fx-cetrail, 2026-12-18): the POD struct with hand vtables became a real
  `class CETrail` in `monolib/effect/CETrail.hpp`. The ctor went from 6.2% to 69.5% (objdiff 99.26%); the unit
  is 8/13 ✓ (was 4); InitSceneFromSrc holds at 97.1% with
  `new (gEffectSystem[1]) CETrail(...)`. The compiler now emits the vtables, RTTI and type strings itself.
  - Evidence used: the vptr is at 0x184 (retail ctor/dtor store it there), so `virtual ~CETrail()` is
    declared after the data. MWCC places the vptr where the first virtual is declared. The member is
    `reslist<POINT> m_points` (retail sentinel/reserve shape, `_reslist_node<POINT>` ctor, the two
    reslist dtors). POINT has a by-value default-argument ctor (`CVec3::zero` copies in the node ctor).
    The vertex is 0x1C (retail DrawStrip stride; the old struct was 0x18). Its position is an
    `ml::CVec3`: only a class-type member makes MWCC pass the empty out-of-line
    `CETrailVertex::CETrailVertex()` to `__construct_new_array`, as retail does. A plain-float
    vertex passes 0. The ctor takes `s32 segCount` (retail `extsh` only at the
    `EffFxAllocCubicTable(f32**, s16)` call) and `bool flag158` (InitSceneFromSrc's neg/or bool
    conversion). The mode is `s32 type`, `(type != 7) ? 1 : 2` (cmpwi/beq order).
  - `reslist::back()` returned `*begin()`; fixed to `*--end()` (it had no users; retail
    AppendPoint reads the sentinel's prev).
  - IRO: retail's ctor keeps four empty `addi/cmplw/blt` loops for the CETrailStrip `CVec3[2]`
    arrays. Only an IRO-off function keeps those; the IRO pass deletes empty loops (probe: forced-off
    exe keeps them, stock and forced-on drop them; nw4r g3d_state's `__sinit` has the same shell).
    Forced-off cuts the ctor from 175 to 42 difflines. The dtors and ShuffleNodeLinks are IRO-on.
    Trigger search:
    - Aligned `gEffectSystem` also flips exactly the ctor, but the same decl in ScheduleList and
      code_804DEDA8 breaks ✓ functions there (add, RouteAddReq, FindOrClaim, ReleaseEntries).
      Refuted.
    - Aligned `CVec4` members don't flip it.
    - Landed: `static CVec4 zero __attribute__((aligned(8)))`. Its flip set is exactly the ctor. Its only other user,
      code_804DEDA8 SchedAnim_InitQuad14, stays ✓.
    - Caveat: `align:8` on every CVec4 static in symbols.txt is likely dtk's size heuristic, not
      evidence. The real evidence is the exclusive flip plus no contradiction. Revisit if a
      CVec4::zero user is found that retail compiles IRO-on.
  - Ctor residuals (27 difflines):
    - Register naming of the strip-array loop pointers (r10/r23 swapped).
    - Retail has one extra dead `cmpwi r3,0` after the verts null check. Not reproduced by empty
      ifs, duplicate checks or ternary stores; all are removed or add code.
  - Still far: DrawStrip 5.9%, UpdateGeom 23.9% (forced IRO-off is closer, 221 vs 238, so it may
    be IRO-off too), AppendPoint 3.2% (frame 0x110 vs retail 0x1a0: retail keeps many reslist
    iterator temps on the stack), BuildTrailSegments (stub).
  - AppendPoint slot map (parked 2026-12-18). Retail is IRO-on (direct cmplw/bne, strength-reduced
    free-slot loop). Each of the 4 `size()` calls stores begin/end into 5 stack pairs; only the last
    pair is read by the count loop:
    - Per-call pairs: call 1 temps 0xb8/0xbc and loop 0xb0/0xb4. Calls 2–4 sit at 0xa4/0x9c,
      0x94/0x8c and 0x74/0x6c.
    - Plus three pairs grouped by level at the frame bottom: level A 0x08–0x27, B 0x28–0x47,
      C 0x48–0x67, one 8-byte slot per call (the inlined static-helper layout).
    - Retail loads `mStartNodePtr` twice (begin and end are not CSE'd). We load it once and keep
      only temps + loop (2 pairs).
    - The IR dump (`wii_iro_dump -f AppendPoint`) shows our front end already makes just those
      2 objects before the IRO loop.
    - Tried, with no extra copies: distance→__distance tag dispatch (+`iterator_category(first)`),
      named locals in size(), `const_iterator(iterator)` conversion, a body-assign ctor, no default
      ctor, and named-return begin/end. A user copy ctor or non-const begin gives fewer copies
      (frame 0xd0).
    - CScnFilterMan's out-of-line expansion confirms end() is evaluated before begin(). The
      begin/end helpers construct through an out-of-line `iterator(node)` store and return by
      value in r3. countNodes gets the caller's temps by pointer, with no copy.
    - Also unexplained: pop_front stores its node (and, the second time, node->next) to 0xc8,
      0x88 and 0x84, like an `erase(begin())` that returns an iterator. The insert position is
      at 0x80, the result at 0x7c, the front() temp at 0x68, and the ageing iterator in memory at
      0xcc.
    - Next idea: the bottom three levels look like non-member template helpers (an MSL-style
      list algorithm layer). Find another retail reslist::size() user whose frame shows the same
      5-pair pattern before changing the hub header.
  - UpdateGeom (fx-ugeom): 23.9% → 80.4% (objdiff 91.4%), retail size. The changes came from
    retail's stack layout:
    - Named locals sit high and inline temporaries low. Case 2's `pos ± off` results and the
      default case's matrix products are bound temporaries copied into their own slots. Hence the
      inline `CETrail::AppendPoint(const CVec3&, const CVec3&, const CVec4&, const CVec4&)`
      overload and `Trail_MulVec`, which returns a copy of its PSMTXMultVec target; plain RVO
      forms drop the copy.
    - `CETrailLink` now has a real `Mtx m_mtx` at 0x18 and `getTrans()`; the z, y, x load order
      comes from the CVec3 ctor's arguments.
    - `m_mode` is s32 (cmpwi).
    - `0.5f` appears inline per use (retail reloads it); `-1.0f` is an `f32 c` local.
    - Left: case 2 address-register choice (r6/r7 vs r4/r8) and one store/mr swap.
  - DrawStrip (fx-dstrip): 5.9% → 16.5% (objdiff 83.4%).
    - The gate is per-branch `draw = false` plus `!((f32)color[3] <= 0.0f)`, which matches
      exactly.
    - Vertices go through GXPosition3f32/GXColor4u8/GXTexCoord2f32, with the shade passed as
      f32.
    - The BuildTrailSegments flag is `m_mode != 2` (subfic/subi/or/srwi).
    - Blocker: the empty EffFxBuildTrailSegments stub is auto-inlined, so the `bl` and its
      argument setup are missing (0x378 vs 0x3b0). With the stub kept out-of-line (scratch only)
      DrawStrip is at retail size with 90 difflines (position loads: retail `lfsx` x first;
      texcoord f0/f1 swap). Reconstructing BuildTrailSegments (723 instructions) unblocks it.
  - BuildTrailSegments (fx-btseg, 2026-12-18): stub replaced by the real body. DrawStrip is now
    at retail size, 16.5% → 77.1% (objdiff 89.8%). BuildTrailSegments is 3.5%, objdiff 54.7%,
    0xb0c/0xb4c.
    - Retyped as `(CETrailStrip*, CETrail*, const u8* color, u32 fade, u32 textured,
      const CVec4* texOfs, const CVec4* texScale)`, renamed in all regions and targets.
    - CETrailStrip fields are `m_ctrlA/m_tanA/m_ctrlB/m_tanB` (CVec3[2] at 0xC/0x24/0x3C/0x54)
      and `m_texOfs/m_texScale` (CVec4: word copies from the args).
    - Body: a Catmull-Rom/Hermite walk. EffFxShuffleNodeLinks fills `Node2* n[4]`; an array,
      because retail keeps the outputs ascending at 0x250..0x25c. A `Trail_Hermite` inline is
      used per edge.
    - Rejected shapes:
      - A `CETrailSide {ctrl[2], tan[2]}` struct. Retail hoists four separate bases
        (strip+0xC/+0x24/+0x3C/+0x54), not two.
      - Side loops (no unroll; 597 instructions).
      - A tangent helper.
      - Pointer locals (propagated, even with IRO off).
      - Bool-accessor and early-return null checks.
    - Residual features (score these, not difflines):
      - The four pre-loop strip bases: tanA spilled to 0x278, tanB in r31.
      - `&verts[n]` and `&verts[n+1]` computed up front in the A block.
      - The `neg/or/srwi.` null check.
      - `fdivs f25` (invAge) before `f26` (fadeRate).
      - One more saved GPR (savegpr_14; extab 0x9A vs 0x99).
    - Forced IRO-off with the Hermite helper reproduces retail's A-edge temp slots
      (0x10–0xa0) exactly, but has no other gain. No IRO-off trigger is known for this
      function.
  - IRO classification (fx-iro, 2026-12-18). Method: forced on/off compilers per function, scored
    by diff lines with registers.
    - Retail IRO-off:
      - ctor: empty loop shells; stock is already off through `CVec4::zero`.
      - AppendPoint: kept iterator copies; forced-off is 333 instructions vs on 296, retail 341.
      - EffFxBuildTrailSegments: the `neg/or/srwi.` null check, which only a bool local or helper
        gives and only with IRO off; `extsh/slwi` i*16 indexing that IRO-on would
        strength-reduce.
    - Retail IRO-on:
      - Trail_DrawStrip (90 vs 217 diff lines) and the dtor (0 vs 12).
      - Trail_UpdateGeom, despite 9 vs 58 diff lines under forced-off. Its linear
        `cmpwi 1/beq; cmpwi 2/beq` dispatch comes only from IRO_OptimizeSwitches, because the
        IRO-off backend (gc2 Switch.c treecompare) always emits a compare tree. Its gap is source
        shape in case 2.
    - Trigger: `CETrail::POINT::m_age ALIGN(4)` flips exactly AppendPoint and BuildTrailSegments.
      The aligned(1) sweep covered CETrail.hpp, reslist.hpp, CVec3.hpp, CVec4.hpp and the TU's own
      declarations, with branch operands normalised.
    - Refuted: the `CVec3 temp` local in `CVec3::sub` flips the same set here, but a whole-tree
      snapshot loses ✓ on CPlane::set, CSchedule::FeedTargetDist and CtrlMoveBase
      moveBaseChase/aimMoveTarget.
    - Result: BuildTrailSegments 3.5% → 6.9%. AppendPoint objdiff 77.3 → 78.9.
    - BuildTrailSegments under IRO-off: pointer locals for the four strip bases are still
      propagated (by backend copy propagation), so the retail `addi rX,r3,0xc/0x24/0x3c/0x54`
      bases come from something else. h1 (a tangent helper) hits exactly 723 instructions but
      has more diff lines.
    - AppendPoint lead:
      - Retail stores each begin()/end() of size() in five slot pairs (0xb8/0xbc, 0x20/0x24,
        0x40/0x44, 0x60/0x64, 0xb0/0xb4). It loops on 0xb0/0xb4 with a bare `cmplw` (no bool
        helper materialised).
      - An SGI-style `distance` that copies first/last into locals (scratch overlay) gives exactly
        341 instructions, but only three pairs.
      - A reslist/`<iterator>` reshape needs a whole-tree snapshot check (IRO-off users:
        CProc::pssCreateView, CScnFilterMan).
  - Renames (us/eu; jp already named): `__ct__7CETrailFllPvPUcPUcbUl`, the reslist node ctor and
    dtors, `__ct__13CETrailVertexFv`, `__vt__`/`__RTTI__` for CETrail and both reslist
    instantiations, `reslist_CETrail_POINT_hierarchy`, `*_typestr`.
  - Later: unify `gEffectSystem`, which is declared three ways (`u32[]`, `MemManGlob`,
    `CSchedMemGlob`).
- Faithful baseline: the faithful gate has no split rule, so the new unit was seeded at
  its current score (code_804D3F60: 9: view_struct 3, offset_cast 6, all moved from
  code_804CC2B8). The group goes from 76 to 71 (code_804CC2B8 ratchets to 62), the same
  group rule the land gate's `split:` allowance applies.

## CItemBoxInfo SetupDetail pass (CIB-BDATTY, CIB-SD, 2026-12-18)

- 107/110 matched. SetupDetail__12 went from 92.57% to 99.27%, SetupDetail__13 from 97.10%
  to 99.50%; RenderTripleRows is at 99.31%. Both SetupDetails now have retail size, and extab
  matches.
- CIB-SD5: the remaining 8-byte deficit in each function came from source shape:
  - The gem-record compare uses `int stateDiff`/`int valueDiff` locals, which gives retail's
    `subf.` then `subf`/`cmpwi`.
  - The record fields are read through the typed `CItemRec` bitfields (`mSlot.lo/hi`,
    `mWord.mB`). With these, the record state is extracted before the calls.
  - A redundant `(u16)` cast on `getSkillId` (which already returns u16) is gone.
  - In SD13 the unit string is hoisted as `const char* unit = BdatTouchStringCell(...)`
    ahead of `hide ? ... : ...`. Retail calls Bdat before the select, so the string-base
    `lis` is not CSE'd.
- CIB-REC: the TU-local `CItemBoxSubRecord` view is gone; every `getSlotGem` result is the
  real `CItemRec`. RenderTripleRows lost 0.04 objdiff points (99.35% to 99.31%), a
  register-colouring shift only, accepted as the faithful type.
- RenderTripleRows still open: the inner locals are declared `itemVal, itemCount, value, tex`.
  Retail's `li` order shows that order, so it stays. Declaring `itemCount` last scores 99.50%
  but contradicts retail's `li` order. Retail colours itemCount r24 and itemId r16.
- Jump tables: a switch only becomes a jump table here when the global it is keyed on is
  aligned(8). With 4-byte alignment MWCC emits a compare tree.
- Semantic fixes, made the retail-faithful way (each verified against retail asm):
  - In the armor path, the new agility leaves out s0E: `100 + eq2`.
  - The weapon "before" pair (wa/wb) adds the pre-equip base wpb to both CalcBonus calls.
  - In path 3 (the second armor copy), retail passes NULL to both "after" CalcBonus calls.
  - On the gem path, currentEquipBonus feeds only the old strength, physical, HP and
    agility values. The new values leave it out.
  - SumGemBonus and GetCondStat return s32. IdTable_SumValues returns s32 too, which
    confirms it.
  - CheckGemChain takes `(u16, void*)` (rename `…FUsPvPv` → `…FUsPv`).
- BDAT getters return `BdatFileData*`, and their locals are typed to match. Typing only the
  getter changed regalloc in BuildCmpRecord/BuildSlotFlags. Typing the locals too
  restored the match.
- s16 locals: `s16 x = floatexpr` with no `(s16)(s32)` cast, and the compound
  `x -= (s16)y`, both keep retail's lazy extsh.
- CItemBoxInfo.hpp GetPos: someone else's unledgered edit, carried at the owner's request
  (2026-12-18). It now uses `static_cast<const nw4r::math::VEC3&>(mPos[index])`
  (VEC3 derives from _VEC3) instead of reinterpret_cast.
- Isolated land: the gate's copy-back overwrites main-tree files. Restore a file that holds
  someone else's edits to its ledgered blob first, otherwise the gate stops with CONFLICT.
- The dead store to c_cur.v[0] in path 3 comes from an unused old-agility value,
  `s16 b27 = ... (stA->s1E - c_cur.v[2]) + GetEffect(member, 0x41, NULL)`. Its read of
  c_cur keeps the earlier struct store alive, MWCC drops the arithmetic and only the call
  remains. Retail shows this in both SetupDetails.
- Retail behaviour, verified against the asm (CIB-SD2..SD4):
  - The list builders put the current gem in listB only when `type != X || arg3 == NULL`.
    The candidate block is gated on `type == X && arg3 != NULL` and uses its
    `candidateWeapon` local.
  - The armor candidate falls through with `arg4 != 0 || arg3 != NULL`.
  - The slot colours are forced only when `arg3 != NULL && arg4 == 0`.
  - The compaction loops set `found = 0` before the `accum` test, so entries whose
    `accum` is 0 are still appended. The old `else if (accum)` dropped them.
  - The render loop numbers panes with a separate `row` counter that only counts
    non-empty entries. `u8 idx = 0.5f * row` with `row % 2` (int promotion), and the root
    pane is read once into `layoutRoot`.
  - The value arrays and caps are s32, so retail compares them signed.
  - The type-3 match uses if/else destination arms. Its record compares are
    `a - b == 0` (retail `subf.`).
  - In SetupDetail__13: agility uses `100 + eq2` (no s0E), attackDelta is separate from
    the agility delta, `bool hide = arg5 == 0` drives the displays, and the path-3 HP
    takes the SetupDetail__12 shape.
- CIB-RANK / CIB-SD6..SD9 (2026-12-18), all retail-shape evidence from the asm:
  - getRank is an inline member `CItemData::getRank()` (u16 return), not a free helper.
    The land gate bans `CItemData*`-first free functions as pseudo-members. The u16 return
    is what gives the unfolded `clrlwi 16` at the producer.
  - The member id is `u8 memberId = GetCollectedFlagByte(...); int member = memberId;`
    with `memberId` passed to `CtrlObjectParam_GetCharEntry`. That gives the extension at the
    def plus the separate one at the call argument.
  - `stC->s06 + (X + GetEffect(...))` groups the effect sum, which fixes the add operand order.
    The clamp `cap` locals are u16 (retail register order).
  - Two semantic fixes: the SetupDetail__13 cmp loop is `if (compareId == 0) continue;`
    before the `accum` test, and the `arg5 == 0` value clear sits inside the `else` after
    the string is set.
  - The ItemBoxInfoCopy/CItemBoxInfoEntry ctors take `e->mSlot.hi, (s16)e->mWord.mB,
    e->mWord.mC` from a typed `CItemRec*`. The kind nibble reads `mWord.mKind`.
  - Stripping every redundant `(u8)`/`(u16)` cast on Bdat getters broke RenderKind2 and
    StampSlotTex in both classes, so the casts stay per site.
  - Declaration order matters (CIB-SD8/SD9):
    - `s16 d2; s16 d1;` with d2 assigned first fixes the 0x2be0 spill.
    - `listA[8]; u8 listIdxA = 0; listB[8]; u8 listIdxB = 0;` interleaved makes the
      common-tail zero register a fresh `li` (SetupDetail__13 41 -> 12 structural).
    - In the type-3 block, `u8 destination = 0;` sits before the `equippedTypes` table
      (retail `li r14,0` before the copy loop).
- Still open (regalloc and scheduling only):
  - The agility float schedule (0x4b3c in SetupDetail__12, 0x37e0 in SetupDetail__13).
    Retail adds `diff + call` with c_new.v[2] loaded first. Source operand order and
    regrouping had no effect.
  - The int->float temp slots 1988/1996 are swapped from the first equip-recompute
    block on (SetupDetail__13 0x5a8). Expression regrouping and operand order did not move
    the slot choice.
  - `add r0,r3,r6` vs `r6,r3` at the `c_new.x = (stA - c_cur) + (GetEffect + c_new.x)`
    sites.
  - SetupDetail__12 tail: the cmp loop hoists the vals2 base (retail recomputes it
    because one more register is live: `cf` sits in r26 vs our r30).
  - RenderTripleRows' r16..r23 permutation. Oracle: idx, count and i are coloured in the
    opposite order to retail, which points to a different idx live range. Declaring `idx`
    before the first loop gives 99.35% (CIB-RTR2). Function-scope `idx`/`i`/`tag`/`pane`
    scored lower (99.26-99.34%). Retail keeps idx in r23 in both loops and record in r16.
    The rank read is `((CItemData*)rec)->getRank()`, byte-identical to the impl call.

## CItemBoxInfo cleanup pass (CIB-CL1..CL6, 2026-12-18)

Byte-neutral cleanup with the TU held at 107/110 (the three ✗ functions are unchanged).

- CL1: item pointers are typed as `CItemData*`, and ids and keys as `u32` in all member
  signatures (33 renames). `SetItem` callers retyped at the source:
  `CEquipChange::ResolveEquipItem`, `CEquipItemGrid::getEIBItemObj` and
  `CItemBoxGridFull::GetCellItemPtr` now return `CItemData*`. The 7 fn-ptr casts are now
  direct calls to the declared helpers.
- CL2: the item word is decoded through `CItemWord` (`mWord.mId`/`mKind`). `this` offsets
  are named (`mKind`, `mPage.mBytesA8/B4`). Constant `panes[k]` indexing is replaced by
  the named `mSlotPaneN` members. Retail's ctor stores all 20 panes one by one in
  initializer order, so separate members (not an array) are the faithful shape. The 26
  hand-expanded stat tint blocks became the `ITEMBOX_DELTA_COLOR`/`..._COLOR2` macros. A
  static inline is not expanded inside SetupDetail, which is past the auto-inline budget:
  -0x618 bytes plus an out-of-line copy. A macro is the shape that reproduces retail.
- CL3: the TU-local `D8EStat*`/`E43Stat*` views became the real `CActorParam` blocks.
  `CActorParam_getBaseStats`/`getBonusStats` now return `CActorParam_UnkStruct3*`/`4*`
  (`unk185C`/`unk18D4`).
- CL4: `setItemBoxVtxColor` is really the weak out-of-line
  `nw4r::lyt::Material::SetTevColor` (retail `Panic` line 0x8F, `@STRING@SetTevColor…`).
  Calls now go through the inline. Its speed-mode frame is reproduced by including
  `material.h` under `optimize_for_size off`, which replaces the hand-written wrapper's
  pragma. `isItemBoxType9Flagged` is the weak `CItemData::IsKind9State3() const`: it
  follows `CItemBoxPage::Clear` in `SetItem`'s call order. The inline now reads
  `mWord.mKind == 9 && mByte7.mState == 3`; the unsigned compare matches, and
  CItemBoxGrid/CMCGetItemBox are unchanged.
- CL5: the import declarations moved to their owning headers: `RoundHalfAway0` to
  CItemBoxGrid.hpp, `findObjB28ById` to code_800B06A4.hpp. Dead `func_801392C0`/
  `func_80127BD8` declarations were dropped.
- CL6: dropped 220 redundant `(Layout*)mpLayout` casts, string-literal casts and the
  `CItemBoxVecTable` this-view (`CItemBoxPage::Clear` uses `mItemIds`/`mPos`). Both
  `Activate` gotos became plain early returns, which are byte-identical.

Follow-ups (not done):
- `LayoutSetTextBoxInt`/`SetLayoutSelfText` take `Layout*`, but the body treats it as a
  TextBox pane. This forces 99 `(Layout*)mSlotPaneN` casts here. Retype to
  `nw4r::lyt::Pane*` (both extern "C", so names are unchanged) once
  `CMenuBattlePlayerState.cpp` (foreign dirty edits) can be touched.
- `SplitU32ToS16s` is defined in CItemBoxGrid.cpp with `s16*` but declared `void*` in
  CEquipItemBox.hpp/CArtsInfo.hpp and here. Unify on `GXColorS10*` across the six item-box
  units; it is probably a GXColorS10-from-u32 conversion inline.
- The remaining 32 `*(u32*)` reads are retail's 4-byte halfword-pair temporaries
  (`s16 lo[2]`, copied as words into `CItemBoxQuadColorView`). The original aggregate is
  not yet known.
- The `D8EEntry`/`E43Entry` word views and their `w04/_0C/_10/w14` alias macros are tied
  to the copy shapes of the two unmatched SetupDetail functions. Revisit together with
  those residuals.
- `LayoutRootPaneView` stays: `Layout::GetRootPane()` costs 8 reg-swaps in GetSlotPos
  (measured earlier).

Follow-up pass (CIB-CL7/CL8, 2026-12-18):
- CL7: `SplitU32ToS16s(GXColorS10* dst, u32 rgba)` is now declared once in CItemBoxGrid.hpp
  and defined with field stores (`dst->a/b/g/r`). The `void*`/`s16*` declarations in
  CItemBoxLine.cpp, CArtsInfo.hpp, CEquipItemBox.hpp, CMCCrystalInfo.cpp,
  CMenuKizunaTalk.cpp and CItemBoxInfo.cpp were dropped, with their `(short*)` casts. All
  eight units are byte-identical.
- CL8: the `D8EEntry`/`D8EArmorEntry`/`D8EComparisonStorage`/`D8ERenderQuad`/
  `D8EPartyData`/`E43Entry` views, the `applyArmorEffects`/`scaleArmorDefense` helpers and
  the `w04/_0C/_10/w14` alias macros were all dead (the one `comparisonStorage` local was
  unused). Removing them is byte-identical: 107/110, extab MATCH.
- The halfword-pair temporaries stay as they are. Two typed forms were tried and both miss:
  - A `GXColorS10 args[2] = {{…}}` aggregate init: SetupSlotPanes shrinks 0x20.
  - A 2-byte-aligned `struct { s16 x, y; }` pair copied by value: copies by halfword,
    +4 bytes.
  Retail's `sth;sth;lwz;stw` needs a 4-byte-aligned 2×s16 temp copied as a word. The
  original aggregate is still unknown, possibly a 4-aligned math/ut pair type.
- Still blocked: the `Layout*`→`Pane*` retype of `LayoutSetTextBoxInt`/`SetLayoutSelfText`.
  `CMenuBattlePlayerState.cpp` (a caller) still holds another session's unledgered edits.
- CL9 (supersedes the "halfword-pair temporaries stay" item above): the temporaries are
  two 8-byte `GXColorS10` locals filled field by field in the order **b, a, g, r**, then
  `GXColorS10 args[2] = {c0, c1}`. The retail stack slots sp+0x08..0x17 are the two
  colours, not four pairs.
  - Field order decides it: aggregate init gives 12 diffs, `a,b,g,r` 5, `a,r,g,b` 9,
    `b,a,g,r` ✓.
  - With that, the `CItemBoxQuadColorView` union went away: `mColorA`/`mColorB` are
    plain `GXColorS10`, and the `dimA/dimB` builders use `.r = .g = .b = 0`.
  - No `*(u32*)` reads remain. Byte-identical: 107/110, extab MATCH.
- LYT-PANE: `LayoutSetTextBoxInt`/`SetLayoutSelfText` take `nw4r::lyt::Pane*` and call
  `static_cast<TextBox*>(pane)->SetString` (retail vtable slot 0x7C). This removed 121
  `Layout*` casts at call sites: CItemBoxInfo 99, CItemBoxGridSubMenu 8, CPresentWin 6,
  CMenuBattlePlayerState 8. Byte-identical; both functions are extern "C", so the
  symbols are unchanged.
- Orphan CMenuBattlePlayerState.cpp/.hpp edits (unlanded, 23:51–00:11 on 2026-12-17/18; no live
  session claimed them). With user approval the files were reset to their landed state.
  - The full edits were rejected by the gate (`label +113`): they replace float literals
    with `lbl_eu_*` externs.
  - Salvaged as BPS-TBL: dropping the two `char* tbl = lbl_eu_804FD720` locals in
    `BpsStateUpdateSlotArts` makes its code identical (◇; only the .sdata2 pool address
    differs).
  - The originals and their diff are kept in `/tmp/xb/orphan_bps/` (not in the repo).
  - The other 13 menu files from the same unlanded batch were left untouched.

### 2026-12-18 CItemBoxInfo remaining three (CIB-RTR, CIB-SD2/SD2b, CIB-SD1/SD1b)
- RenderTripleRows ✓: two semantic fixes found from retail register sharing — the sub-gem path stores the
  skill id (`itemVal = sub->mSlot.hi`) into mItemIds and reads atr/rvs/name by it; the second loop formats
  `"%s%s", s, rec3.str` (arg order). C-style block-top decl order steers callee-saved order; `mPage.SetPos`.
- SetupDetail (both): `GetEffect(member, 0x41, …)` written inline in the b14 expression (a separate `c2`
  local reorders the schedule: structural); `f32 scale = 100.0f + (f32)v; scale *= 0.01f;` (one variable)
  reproduces retail FPR allocation for all 12 arm-type scale sites.
- CItemBoxInfo2::SetupDetail: weapon deltas declared d4 (s34) before d3 (s3C) and zeroed d4 first.
  Structural 12→0, regswaps 229→128.
- CItemBoxInfo::SetupDetail: semantic bug — the per-slot blanking condition is `slot != 0 || type == 2 ||
  !TestBdatFlag(...)` (retail tests the packed slot, r26), not `cf != 0`; the type-3 crystal search compares
  against `replacement`, not `arg3`. Structural 22→0, regswaps 394→232.
- Not reproducible yet: `add r0,r3,r6` (call result first) in `(GetEffect(…) + c_new.X)` — operand swap,
  reassociation, and casts don't flip it (7 sites per function).

### 2026-12-18 CItemBoxInfo SetupDetail follow-up (CIB-SD2c)
- Inline helpers ruled out: SetupDetail is past MWCC's inline budget — even a 3-line `static inline` scale
  helper is emitted out of line (size 0x6680 -> 0x6198), so retail's repeated blocks are plain code/macros.
- Oracle-guided renumbering works: `trace.search` hint "number %130 (dW) after %131 (b14)" -> declare
  `s16 dW;` before b27/b14 in CItemBoxInfo2's armor block: 128 -> 95; GPR allocation now fully matches.
- CItemBoxInfo2 residue (95 words): 7 commutative `add` operand flips + 88 int->float conversion stack-slot
  swaps (1984/1992) in the eq-gated three-conversion lines `(100 + (f32)a + (f32)eq) * (f32)(b + call)`;
  operand reorders, a named local and regrouping don't flip the slot choice.
- CItemBoxInfo::SetupDetail: search wants the getSkillValue temp of the three CItemBoxInfoEntry(...) ctor
  calls numbered early (retail evaluates the ctor args right-to-left: rank, value, id — same as ours);
  named locals/field stores change size. Operand flips: retail flips the `GetEffect + c_new` adds, ours
  flips `eq1 + GetEffect` — opposite sets, suggesting a function-wide condition; needs compiler RE.

## 2026-12-18 CItemBoxInfo: int->float conversion slot ring, dead "previous value" halves, SD1 semantic fixes

- **Mechanism (compiler RE, gc2 `Operands.c` `setup_floating_conversion` / `next_floating_conversion_slot`)**:
  on Wii 1.0RC1+ a function with >= 4 int->float conversions gets two shared stack slots (0x4330 high words
  stored once in the prologue); every `convert_integer_to_floating` lowering flips `next ^= 1` in codegen
  statement order. Conversions in expressions whose result is dead still flip the ring (the backend's dead-code
  pass removes the instructions later), so retail's "invisible" conversions show up only as slot-parity swaps.
- **Applied**: the bare `GetEffect(member, K, NULL);` / `RoundHalfAway0(...)` statements were the surviving calls of
  dead previous-value expressions. Restored them as the sibling blocks show them
  (`s16 pA = (0.01f*((100+(f32)field+(f32)eq1)*(f32)(base+GetEffect(..NULL))))`, `s16 pb = stA->field_10 + (f32)RoundHalfAway0(..eq1..)`,
  `barHp = ...` in the eq gate, and the embedded weapon block's `wpb`/`wnb` pair). CItemBoxInfo2::SetupDetail -> 100%.
- **Operand order**: commutative add order is fixed pre-RA by IRO reassociation (`(x+y)+call` -> `x+(call+y)`); the
  source regrouping was landed as CIB-OPORD.
- **SD1 real source errors fixed** (were counted as reg diffs, not structural): natural `items[0..4]` sum order,
  percent/agility delta panes (16/17, 6/7), HP tint = three value panes + one label pane (`ITEMBOX_DELTA_COLOR3`),
  ether -> panes 14/15 and defense -> 12/13, `rvs_type` 3/4 (not 0xFE/0xFF) and blank-on-preview inside the
  `val != 0` branch, armor `u8 cnt` slot count, `listB[slot-1] = candidate` unconditional after the type-3 search,
  `if (equipped ...) {}` wrapper instead of `continue`.
- **CItemData::getSkillId()/getSkillValue()** inline wrappers (shape of `getRank()`): the inlined wrapper's return local
  is what retail numbers next to getRank's; SD1 117 -> 62. d3/d4 declaration swap 62 -> 57.
- Remaining SD1 (57, all GPR numbering in the type-3 candidate search): the search's best solution needs temps
  renumbered among locals; no source shape found yet.

## 2026-12-18 CItemBoxInfo::SetupDetail parked at 57 (GPR colouring, type-3 gem search)

- All 57 diffs sit in the type-3 crystal-replacement search (0x59bc-0x5c1c). Structure is identical.
  Retail and ours use the same nonvolatile set (r14, r18-r24, r28, r29), only permuted
  (retail replacement r29 / destination r14; ours r20 / r21).
- Tried, no gain: C-style block-top decls (67), destination after the arrays (67), arrays swapped (78),
  if/else instead of `?:` for replacement (57), getSkillId/getSkillValue wrappers (57), impl locals
  inlined (57), inline helper for the whole search (179), ternary destination (structural break),
  dropping stateDiff/valueDiff (structural break).
- Renumbering-only Trace.search (20000 iterations, 6 restarts, 2 seeds) finds no exact solution.
  The best leaves 10 wrong and needs temp moves. So the residual is a graph/coalescing difference,
  not declaration order. Retail-faithful call: leave the shape as is; don't force it with numbering
  hacks. Colouring reference: gc2 `Coloring.c` (`simplifygraph` ascending-index push,
  `colorgraph` lowest free reg).

## 2026-12-18 Correction: CItemBoxInfo::SetupDetail 57 is order-only, not a graph difference

- The "graph/coalescing difference" conclusion above is wrong. SetupDetail's GPRs were coloured in a
  second round after a spill, and the spill round renumbered 10 degree-0 nodes (%88, %222, %265, %275,
  %277, %324, %603, %1295, %2380, %2465). Their derived targets were false, so the search kept scoring
  them as wrong. With those excluded (mwcc-tools `trace.target` now drops spill-renumbered targets),
  `trace.why` reports ORDER ONLY: a select order gives every target and only 11 nodes are wrong.
- New Wii 1.1 pass provenance (`ra.pass`, mwcc-tools `trace.nodes`): every wrong named local
  (recordState, itemIndex, count, equipped, equipmentIndex, destination) and the `replacement`
  ternary temp (@35513) are numbered in the up-front locals block. The optimizer adds only 6 GPRs
  (optimizeloops). `why` needs destination numbered above the statement temps %2190/%2196, equipped
  above %2170, and equipmentIndex above %2175. [Corrected 2026-12-22: wrong, see B1-KYOSHIN; moving two declarations fixed it.] No declaration order can do that, because named
  locals are always numbered before statement temps (gc2 `allocate_local_vregs`). Retail's values
  must come from a later-created register: a different copy/coalescing or inline shape. Still parked
  at 57; next try should target how destination/equipped get their registers, not their order.
- Follow-up probes (same day): a `trace.search` with graph edits allowed (drop/degree/unlink plus
  renumbering) still finds no exact colouring; the best leaves 3 wrong and needs 5 edits. Moving the
  crystal search into an inlined `static inline u8 FindGemDestination(charObj, replacement)` helper
  (to get later-numbered locals) inlines at the same size but goes 57 -> 179, with diffs spread over
  the whole function. `(void)&destination` gives no change; writing through a `u8*` breaks structure.
  Parked at 57: CItemBoxInfo is 109/110, SetupDetail 99.1% with 0 structural.
- Forced-order proof (mwcc-tools 0fad796, `capture.py --force-why`): making the real compiler select in
  `trace.why`'s order gives retail's SetupDetail exactly (0 of 6560 instructions differ). So the graph, the
  scheduling and the frame are right; only the select order differs. Caveat: forcing reorders the whole stack
  (2556 slots moved), so it proves an order exists, not that a renumbering within the simplify pass reaches it.
  Model replays that renumber the 11 nodes either way do not fix it (11 -> 11), so a degree/pass difference is
  likely involved too. Source variants tried (all worse or unchanged): loop counter/destination/count/index
  types (structural), inline helper (179), inline setter taking &destination (57), arg3 without the ternary
  (structural), pointer locals for the two arrays (59), const record (57), int candidateState (structural).
  Parked at 57.
- Restricted graph search (`trace.search nodes=` the 11 wrong vregs, degree/neighbours/link/unlink/drop, 7 seeds,
  up to 80k iterations): no exact shape; every seed bottoms out at 2 wrong (`count` and the `@` replacement-ternary
  temp swap r20/r29). Every 2-wrong shape numbers itemIndex/equipped/equipmentIndex/destination after the
  statement temps %2190/%2196 (or adds edges to unrelated temps). gc2 numbers all named locals before statements,
  so no source shape gives that. Widening to the whole locals block (%32..%399) is worse (4 wrong). So the 11
  nodes alone can't explain retail's order; the difference is spread wider than the model can search. Stays parked at 57.

## CColiMoverState shared header (2026-12-18)

- The 0xC4 .bss global (was `lbl_eu_8065F32C`, now `sColiMoverState`) had six per-TU views (`ScnResData` x2,
  `ScnResDataEx`, `ScnTblObj`, `ScnStateObj2`, `ColiObj`, `CColiObj2`, `CColiScan`, two `CColiMoverState` stubs).
  They are folded into `monolib/coli/CColiMoverState.hpp` with every word typed from the `Coli_ParseChunks`
  chunk switch, `installRayTables`, `Coli_StoreRange` and the coli walkers. Byte-identical in all four units.
  Three project-named free functions taking the state first became members (`hasTriTree`, `hasRayTable`,
  `installRayTables`); the names were invented, so this is the faithful shape.
- Open: the class probably has a constructor/destructor pair. `sinit_804BADB4` keeps the object address in r31
  across reset / clear 0x60 / initColiMover, the way an inlined constructor keeps `this`, and `__dt__804B5AD0`'s
  doubled null test is MWCC's inlined base-dtor guard (`ColiQuery_Reset` reads as the base ctor/dtor body;
  `__dt__804B5A7C` is the out-of-line base dtor). A plain `obj = &sColiMoverState` rematerializes the address,
  so the hand sinit keeps a cast local. Doing it properly means a base class + ctor/dtor and a compiler-generated
  sinit, which also points at the global being defined in coli/code_804B59C8 (the sinit lives there) rather than
  scn/code_804BC9EC. Needs .bss ownership evidence before moving it.
- IRO trigger found: an aligned(1) sweep over the shared class across all four units flips exactly
  {Coli_ParseChunks, resolveHitFwd, resolveHitBwd} for `field_0x20` and no ✓ function. With `u8* field_0x20 ALIGN(4)`,
  Coli_ParseChunks reaches retail size and goes ✓ once it writes `sColiMoverState.field` directly. resolveHitBwd
  reaches retail size (objdiff 63.0 -> 67.5) and resolveHitFwd goes 84.2 -> 86.9. Both are left for a later pass.

## Absent-function restoration (2026-12-19)

- `adxt_trap_entry` restored (FULL_MATCH 100%, `us-803879a4`): faithful baseline for
  `main/CriWare/src/adx/adxt/adx_tsvr` raised 6 -> 7 by hand for the accepted `hard:label +1`
  allowance. The real error path passes the TU string pool `lbl_eu_80516A88` to
  `ADXERR_CallErrFunc1_`, adding the second source reference to the already-declared retail data
  label. Regain by converting the TU string pool to literals in a whole-file pass.
- `func_8007FF6C` restored (FULL_MATCH 100%, `us-8008090c`): faithful baseline for
  `main/kyoshin/cf/CfGameManager` raised 94 -> 98 by hand for the accepted `hard:label +4`
  allowance. The missing factory body references the existing Bdat column name pool
  `lbl_eu_804FB824` twice and the real move-offset/yaw constants `lbl_eu_80666538` and
  `lbl_eu_8066653C` once each. No labels were added; regain by replacing the TU data-label
  spellings with their canonical source data names in a whole-file cleanup pass.
- `CScn::initSubsystems` restored (FULL_MATCH 100%, `us-8049a38c`): `CScn` now matches 52/52.
  TU-local helper declarations and minimal subsystem views live in `libs/monolib/src/scn/CScn.hpp`
  rather than duplicated in the `.cpp`; no smell/hard baseline raise needed.
- `CtrlPc::vfunc80` and `CtrlPc_DispatchPadAction` restored as honest partial matches
  (`us-800991e8` 88.4% static / 98.84% objdiff, `us-80098d90` 87.8% / 98.31%). Faithful baseline
  for `main/kyoshin/cf/CtrlPc` raised 6 -> 10 for the accepted `hard:label +4` allowance (the
  four-arm action setup stores existing `lbl_eu_80666720` once per arm for exact relocs), and
  smell baseline `pseudo_member` raised 2 -> 3 for the required unmangled free function
  `CtrlPc_DispatchPadAction(CtrlPc*, s8)`.
- `setupLodTev` restored (`us-80469b90`, 67.8% static / 97.38% objdiff partial, `0x788/0x788`):
  faithful baseline for `main/monolib/src/lod/LODGXState` raised 108 -> 137 for the accepted
  `hard:label +29` allowance. The restored body references existing renderer state and sdata2
  labels (`lbl_eu_806657F8`, `lbl_eu_80665820`, `lbl_eu_80665824`, `lbl_eu_8066A620`) for retail
  relocations; no labels were declared. Regain by giving those shared LOD state/pool variables
  canonical source names across the owning TUs.
- LOD draw TUs resplit and restored (`us-8046859c` 99.81% objdiff / 96.7% strict, `us-80468b54`
  99.81% / 96.7%, both `0x5b8/0x5b8`): added `configure.py` entries plus new
  `libs/monolib/src/lod/code_8046859C.cpp` and `libs/monolib/src/lod/code_80468B54.cpp`, renamed
  the symbols in all three regions to their real two-argument static-member manglings, and moved
  shared `LodDrawObj`/view members to `LODCurve.hpp`. Faithful baselines entered for
  the new TUs (9 and 6) for their accepted `hard:label` allowances referencing existing
  `lbl_eu_8066A5F0` / `lbl_eu_80657FB0|FBC|FC8` LOD constants; `LODGXState.cpp` remains 137.
  New-TU smell baselines registered with the single required static-member `self_params` count.
  Regain by naming the existing LOD data pools canonically across owning TUs.
- RESUSER (2026-12-20): real nw4r `ResUserData`/`ResUserDataItem`/`ResDic` API
  (`g3d_resuser.h`, `g3d_resuser_ac.h`, `g3d_resdict_ac.h`; fake `g3d_resuserdata.h` emptied)
  used by CMdlMaterial, CScnItemModelNw4r, CScnMaruShadowNw4r, CScn_80496B0C, CREvt*,
  CTaskREvtSequence and CMdlDynamics. 26 hand assert-string labels were renamed to their weak
  `@STRING@<func>[@0]` names in all regions (weak dedup needs the retail name). Retail-faithful
  choices: `ResUserData` is returned by value (one-word class, r3); assert macros use the
  `(void)(IsValid() || (Panic(..), 0))` form. The `_AC` macro member order stays
  ResClassName, ctor, `ref() const`, `ref()`: the reverse order matches CScnUtilNw4r's own .data
  but breaks weak dedup ✓ there, and it did not fix CTaskREvtSequence.
  Allowed losses, to regain as unit jobs:
  CTaskREvtSequence's 4 resolvers ✓→◇ (local `__FUNCTION__` slots sit before the missing
  RTTI-first `.sdata`; needs the real `cf::CTaskREvtSequence` class/vtable), and CMdlDynamics
  InitDictHolder ✗ plus GetEntry*/SetRotXYZ ◇. Retail BuildElem calls the nw4r inlines out of
  line (weak copies: IsValid, ResUserDataItem(void*), GetResUserDataItem, GetValueF32/S32Array,
  GetNumData, copy ctor, operator=), consistent with BuildElem exhausting the MWCC per-function
  inline budget. It is NOT TU-wide `-inline off`: tested, it out-of-lines MTX34's empty ctor in
  AddMatrix, which retail inlines.
- Land runner fix (2026-12-20): `runner.py` now writes used allowances into the ledger `reason`,
  as `land check` does; otherwise the checkpoint report-compare cannot see `lost:` allowances.
  The RESUSER entries for CMdlDynamics.cpp/CTaskREvtSequence.cpp were backfilled by hand with
  their queue allowances. Allowance keys must use the PRE-rename symbol names.
- SMELLFIX1/2 (2026-12-20): cleared checkpoint reds left by B90B-ABSENTB2 and a stale
  CScnFilterMan.cpp (an NM-BATCH4-era copy had dropped the e844d50b2 `extern "C"` fix; restored).
  CfNandManager: the 12-byte `{0,-1,fn}` at us 0x80536B20 is the PTMF constant for
  `&CfNandManager::NandFileEvent` (jp already splits it as the first CfNandManager .data
  object, lbl_8053A2D8). Resplit us CArtsInfo/CfNandManager .data at 0x80536B20, made
  `NandFileEvent` a member (`NandFileEvent__Q22cf13CfNandManagerFv`), and moved the ctor to the
  head of the file (retail emits it first), so the PTMF is the first .data object and
  NandResolveOp's jump table links again. CfHikariItemManager's sinit uses float literals
  instead of 18 extern sdata2 labels; sinit ✓→◇ is allowed until the TU's scrambled sdata2
  pool is fixed (src 0xE4 vs retail 0xF0). CErrMes's bdat table is typed `const u8*`.

## 2026-12-20 CTASKCLS: cf::CTaskREvtSequence is a real class

- `class CTaskREvtSequence : public CTTask<CTaskREvtSequence>, IWorkEvent, IScnRender`. The IWorkEvent/IScnRender bases are
  private because the retail `__RTTIBaseList__Q22cf17CTaskREvtSequence` is 0x24 and holds only the CTTask chain. CfNandManager's
  0x34 list has public bases.
- The move-callback states (BootSequence … FinishSequence, 10 functions) became members installed with
  `mMoveFunc = &CTaskREvtSequence::X`. MWCC now emits the 16 PTMF constants that were hand-held `sXxxCallbacks` tables.
  PumpCxStream became ✓ and UpdateSeqAlt went from 14% to 41%.
- The +0xA4 block is `resvector<UnkEvtListEntry*>`: the ctor's `mEvtList(mtl::INVALID_HANDLE)`, the inline
  reserve/push_back/destroy and the out-of-line `__dt__29resvector<…>Fv` (was `__dt__801682AC`) all match. mPath is
  `ml::FixStr<64>`.
- Open: the four nw4r resolvers stay ◇ because of linked data layout.
  - Retail .sdata is `[RTTI ×2, "." (weak inline-local, shared with CREvtModelObj/CPackItem), __FUNCTION__ ×3]`. Ours emits
    `__FUNCTION__` first.
  - Retail .data has one more PTMF (`{0,-1,FinishSequence}` at +0xC0) with no text reference.
  - Retail .data has a 0x98 all-zero, reloc-free block between the CTTask base list and the CProcess base list. It is exactly
    `__vt__10IScnRender` (0x10) + `__vt__10IWorkEvent` (0x88). CTaskREvent has the same block (0xA8, one more interface). So
    retail compiled these realtime-event TUs with an inline IWorkEvent view, which emitted weak vtables that the link zeroed.
  - Fixing this needs a decision on an inline IWorkEvent header for this TU family.

## 2026-12-20 VISLBL (kyoshin/menu/CMenuVision)
- Source reordered to retail definition order (Init first: `-ipa file` pools strings in definition order; text follows declaration order). String pool, pane/icon local-array initialisers, sdata colours, sdata2 floats and the CColorS10 static initializer are now real source; the compiler thunks replace the hand `fwdVision*` forwarders. Faithful 176 -> 3.
- Kept `extern "C" getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(u32)`: retail calls `CDeviceFont::getFontInfo` with r4 never set (one-argument call), which the real two-parameter declaration cannot produce.
- CColorS10(s16,s16,s16,s16) inline ctor is defined in the TU (same as CTitleAHelp.cpp); moving it into CColorS10.hpp would inline it in the -O4,s/-inline noauto TUs that retail shows calling it out of line.
- driveVisionUpdate 98.70% -> 99.68% (semantic fix: the status-icon loop continues when GetResource returns null; real CActorParam virtuals; VEC2 temporaries). Remaining: pure r25-r31 colouring.

## 2026-12-20 TAGASSERT (kyoshin/CTagProcessor + nw4r ut headers)
- nw4r `CharWriter`/`TextWriterBase` inline accessors got back their retail `NW4R_ASSERT_VALID_PTR` asserts. Evidence: retail keeps the weak `@STRING@<accessor>` file/message strings (`"CharWriter.h"`, `"TextWriterBase.h"`, `"NW4R:Pointer Error\n..."`), and their line numbers are encoded in the inlined `Panic` calls. Each body carries `#line N "<file>.h"` so `__LINE__`/`__FILE__` reproduce those operands. This is the approved nw4r-assert policy. `ban:line_directive` goes up once per accessor, with an allowance. The 50 hand `TagWriter*`/`lbl_eu_8052D*` labels became the real accessor and `@STRING@` names.
- `Print(const T*)` (TextWriterBase.h:256) and `SetFont`/`SetTagProcessor`/`SetCursor(x,y,z)` are now header inlines. Retail code_8025FB10 inlines them with the asserts, which proves they are header inlines. The CDeviceFont/code_8025FB10/CException hand `VALIDATE`/`*Checked` copies and the `#define private public` hack are gone.
- `ResetWidthLimit()` calls `SetWidthLimit(FLT_MAX)` instead of writing the member directly. With that, plus defining CTagCodeRuby's inline `CalcRect`/`Process` before CTagCodeLine, the weak-copy text order and the `@STRING@` pool order in CTagProcessor match retail.
- `$N` numbering: each new header inline costs one ID in every TU that includes ut.h. snd_SoundPlayer's `__arraydtor$6103` becomes `$6106`, so detail_SortPriorityList (✓→◇, name only) is allowed as lost. The base numbering already differs from retail in most TUs (snd_SoundSystem 9146 vs retail 9154, lyt_window 5490 vs 5521). Our snd headers include the `nw4r/ut.h` umbrella, so the old exact hit was a coincidence of composition. Fixing it properly means per-header ut includes in snd (ss shows specific ut headers).
- CException: the retail functions `setWriterFont`/`setExceptionColor`/`setWriterCursor`/`printExceptionMessage__10CExceptionFv` are really the weak out-of-line copies of `CharWriter::SetFont`, a Color helper, `CharWriter::SetCursor(f32,f32,f32)` and `TextWriterBase<wchar_t>::Print(const wchar_t*)`, emitted after their first caller, drawExceptionText (0x7F0 in retail; ours is still a stub). That is the next CException TU.

## 2026-12-20 CEXWEAK (monolib/core/CException)

- Four "CException" functions were the TU's weak copies of nw4r inlines (retail keeps the first copy in
  link order): `setWriterFont`→`CharWriter::SetFont`, `setExceptionColor`→`ut::Color(int,int,int,int)`,
  `setWriterCursor`→`CharWriter::SetCursor(fff)`, `printExceptionMessage`→`TextWriterBase<wchar_t>::Print(const wchar_t*)`.
  The wrappers are gone and the compiler emits the copies from the real headers.
- `drawExceptionText` is `static void drawExceptionText(const char* message)` (UTF-8 → UTF-16 through
  `ENCConvertStringUtf8ToUtf16` into a `wchar_t[0x200]` buffer). It is now written as real source: the
  TextWriterBase writer, the line-separator scan helpers and a single Mtx44. It is size-exact
  (0x7F0, 99.70%). What's left is only colouring: `exception` sits in r28 where retail has r29, and
  centerX in f27 where retail has f30. The oracle says centerX needs a number above the statement temp
  of `y += 28.0f`, which no declaration order can give. Parked.
- `CDeviceFont::findFontByDevice(u32 id)` is static and takes an id (retail compares getFlags()
  against r3). Retail callers of `getFontInfo` never set r4, so its real signature is a single
  `getFontInfo(u32)`. That rename has ~68 callers, several in menu files that hold the other session's
  unledgered edits, so it waits until those land. CException declares the current two-arg mangled
  name as an interim.
- Follow-up TU: retail passes the exception message as `const char*` (UTF-8). The
  createException/logExceptionMessage callers still use `const wchar_t*`.
- The CException split overflow (0x40) and the extab mismatch were already in the baseline:
  createException is +0x14, wkStandbyLogin -0x30, and there is an extra weak `CMsgParamEntry::operator=`.

## 2026-12-20 ERRMSG (exception/error message strings are UTF-8 `const char*`)

- Every error-screen message is a UTF-8 `const char*`: it comes from a code_mes bdat "name" cell, and
  CException::drawExceptionText converts it with ENCConvertStringUtf8ToUtf16. The old `const wchar_t*`
  spelling forced `reinterpret_cast<const char*>` at each use. Retyped:
  - CException::createException, logExceptionMessage and mMessage;
  - CException::setGlobalMessage, now `static (const char*)` (it was a member called through a
    `(CException*)` cast on the message pointer);
  - CGame::registerControllerErrorEntry;
  - CDeviceFileCri::setCriFilePathA/B/C and sCriFilePath*;
  - the CNReqtask set*NandErrorMessage setters and statics;
  - CDeviceFont_SetSharedText, now CDeviceFont::setSharedText(const char*).
  Renamed (all regions) to the matching mangled names.
- CErrMes getErrMesTextNN return `const char*` through one shared `getErrMesText(row)` inline
  (the u32→pointer cell conversion lives there, behind a reviewed ceiling raise). Their declarations
  now live only in CErrMes.hpp. Removed duplicates: main_imports.hpp, CfPadTask.cpp, CNandData.hpp,
  CMenuBattleDamage.hpp, CItemBoxGrid.hpp and CEquipItemBox.hpp.
- Still open: CMenuGetItemMulti.cpp keeps a local `char* getErrMesText15/16()` declaration. The other
  session has unledgered edits in that file, so it waits.

## 2026-12-20 ERRMES (kyoshin/CErrMes)

- The language path tables are `char* sErrMesLangTableN[8]`, each a null-terminated list of string
  literals ("ime/jp1", "ime/en2", ...). setErrMesLanguage writes bytes [4..6] in place; the trailing
  digit only keeps the literals distinct, so MWCC cannot pool them. This replaces the
  ErrMesLangEntry struct and its `(ErrMesLangEntry*)"..."` casts. getErrMesLangTableN return
  `char**`, and the CDeviceFile registration import takes `const char* const*`.
- Named the per-language code_mes bdat images (sErrMesBdatJapanese..Italian, the SC language order
  that loadErrMesTable indexes) and their table sErrMesBdatTable. The images stay outside any split.
  They are disc data extracted at build time, not source.
- setErrMesLanguage has C++ linkage (setErrMesLanguage__Fl). registerPackFile/removePackFile are
  declared once in CWorkSystemPack.hpp (C linkage, as defined) and no longer in CErrMes.

## 2026-12-20 FLOATLIT (sdata2 float externs -> literals, batch 1)

- `tools/coop/faithful/float_literals.py` honours XB_REPO_ROOT (it runs in a scratch workbench, as
  hexdiff does). Running `--apply --include-shared` over the 84 TUs with owned `.sdata2` float
  labels converted 97 references to literals, verified slot by slot.
  This also made five functions ✓: clpSetupDetPg, CPartsChangeMan::DispatchChangeRecord and
  SpawnEnemy, refreshMCGetItemBoxSlots, CREvtCamera::vfunc_1C. The pool gained 104 identical bytes.
- Not converted yet:
  - TUs whose pool only fits when converted whole (the per-label slot gate reverts an early
    label once a later one shifts);
  - 11 TUs where the tool drops block-scope `extern` declarations and breaks the build
    (CException, CtrlNpc, CfCamEvent_1, code_804645CC, ...).
  Next step is tool work: whole-pool conversion mode, plus keeping a block-scope decl while any
  use survives.

## 2026-12-20 FLOATLIT2 + STRLIT1

- `tools/coop/faithful/float_literals.py`: `DEFINITION_RE` now ignores `lbl == x` (a comparison is a use,
  not a definition); covered by `ComparisonUseTests`. Batch 2 converted CKizunagram, CException,
  CfObjectImplMove, UnkClass_8047E110.
- New `tools/coop/faithful/string_literals.py`: turns `.rodata` string-pool labels (`lbl + N`,
  `&lbl[N]`, bare `lbl`) back into literals, verified per label (no hexdiff regression, unit `.rodata`
  byte diff not larger). Batch over 82 TUs kept only CView, CfScript, CTaskCulling, CDeviceVI;
  CfObjectImplWalker passed the tool but lost ✓ in the whole-tree measure (reloc drift) and was reverted.
  Most labels fail because retail pools hold strings of dead-stripped functions (CCur08/17/21) or a
  different first-use order (CSaveLoad, CPartyStateWin: class-name strings first). Those need the
  pool rebuilt by hand per TU, not a mechanical pass.
- CDeviceVI: the three hand-placed `lbl_eu_80522A08/A14/A2C` arrays were duplicates of the RTTI names
  the compiler emits itself; all three removed (per-label removal looked worse on the byte metric,
  together it is the retail shape).
- CEXWEAK note: the `drawExceptionText` line-scan loop is open-coded instead of two single-use static
  helpers; codegen is identical and it avoids two `single_use_inline` entries without an allowance.

## 2026-12-20 CfCamEvent_1 pool order (parked, evidence)

Retail `.sdata2` starts 0.5f, 0.0f, magicU (0x43300000_00000000), then AdvanceShake's 1.0f, 0.001f,
40.74f, magicS. Within one function MWCC creates the floats in source order and the conversion doubles
after them, so a function *defined* before CamEvtAdvanceShake must have created {0.5f, 0.0f, magicU}.
No surviving retail function uses exactly that set first (start/setupFollowCam: 0.0f/0.5f only), so it is
a stripped or fully auto-inlined function. Not reconstructed (no evidence for its body). Side finding:
start() and setupFollowCam() share an inlined manager reset (field_0x40 = 0, flag 0x10000 off, three
shake-table resets 0.5f/0.0f/0.0f, field_0x3E = state); as a header inline `resetState()` start()
compiles byte-exact. Land it together with the unified shake-state type
(CfCamEventShakeTable / CfCamEventShakeUnit / CfCamShakeState are three views of one 0x178 struct).

## 2026-12-20 CPSWSTR: .rodata split repair (CfResTboxImpl / CPartyStateWin / CModelDisp)

- The US .rodata split gave CPartyStateWin 0x80507C60..CE8. Retail references show that
  0x80507C60 ("cf::CfResTboxImpl", the RTTI name used by `__RTTI__Q22cf13CfResTboxImpl`) belongs to
  CfResTboxImpl, and that 0x80507CD0/CDC are referenced only from CModelDisp. The JP splits already
  had the right boundaries; US now mirrors them (C60..C78 / C78..CD0 / CD0..D08).
- The three `{0x10, 0x100000, 0x200000}` tables are local aggregate initialisers
  (`u32 names[3] = {...}`, as in CItemBoxGrid/CEquipItemBox), not hand `src++` copies of extern
  arrays. The pool label is `@stringBase0` (0x36, data:string_table) and the strings are literals.
  Hexdiff's linked view drops the weak IWorkEvent/IScnRender RTTI names, so the pool lands at
  retail 0x80507C94 only with the corrected split start.

## 2026-12-20 reslist iterators: empty default constructors; gimmick-list walks

- `_reslist_iterator()` / `_reslist_const_iterator()` no longer null `mNode`. Retail
  `CDeviceFontLayer::CDeviceFontLayer` never stores to +0x1E4 (the replay cursor). The gate
  passed with CDeviceFontLayer's other 16 ✓ identical.
- `CDeviceFontLayer::mCurIt` is a `reslist<const LAYER_QUE*>::const_iterator`. replayQueue walks
  the queue with a const_iterator, so the per-case payload reloads come from real source (the
  `volatile` field of the duplicate `CDeviceFontLayerCmdNode` is gone).
- The CfGameManager gimmick lists (`getGimmickListHead` / `getGimmickList` / `spawnGimmickEntity`,
  all `reslist<cf::CfObject*>*`) are walked with iterators in CTaskREvtSequence, CActParamAnimGame,
  CREvtModelPc and CREvtModelMap. The `node->obj - 0x3E9C` container is `cf::CfObjectActor` (CfObjectMove
  base at +0x3E9C): +0x3F34 is `mSubObj98`, +0x3F28 is `unk8C_3`, and +0x4594/8 are `mField6F8[0/1]`.
- The CtrlRemote `void_ptr` ceiling raise (6 to 8, MC4) is for the zlib `zalloc`/`zfree`
  callbacks, whose `voidpf` signatures come from the real zlib API.

## 2026-12-20 MC10/MC11: CVS_THREAD_BATTLE_END_SP voice tables are per-record arrays

- The three `sdata2blob1`/`sdata2blob2`/`rodatablob` dumps and the `(u32)&blob[off]` sets
  (110 `ptr_to_int_cast`) are now named records in `const char*` sets. Each record is a
  `static const char` array: an id record (count, then `count` voice ids, no terminator) and
  command strings (trigger/param byte pairs plus one 0). Retail `create()` reads the id record as
  bytes `[0]` and `[1..count]`, so char data in a `const char*` table is the retail-faithful
  form.
- Record sizes come from the bytes: count-3 id records are 4 bytes with no NUL, so they cannot be
  string literals. Commands end in a single 0, because an 8-byte `{..,0,0}` array is 8-aligned
  and moves the next record. Definition order reproduces the retail .sdata2/.rodata layout.
- `BattleEndSpVoiceShutdownCmd` (was `lbl_eu_80668DB0`) is global with retail size 8. A 7-byte
  object left `create` at ≈ reloc drift. It is the one record written as a string literal
  (`[8] = "\x05\x0F\x04\x0E\x07\x0E"`): it must stay global to keep the retail reloc name,
  and an `extern` numeric array counts as `byte_blob`. Making it a `static` numeric array would need
  a local-scope symbol in symbols.txt; not tried.
- MC10 first landed a `const void*` table plus 3 hex-escaped literals, under a
  `raw_hex_escape_str` allowance. The smell ratchet then failed (`void*` 1 → 37, `hex-esc-str`
  0 → 3), so MC11 replaced it with the char-array form above.
- `tools/coop/land/bans.py` `byte_blob`: a `static const` byte array named whole on another line
  (decaying to a pointer, as in a pointer-table initializer) is now semantic data, like the
  existing by-subscript exemption. `&blob[off]`, `&blob`, `sizeof(blob)`, `lbl_` names,
  non-static and section-attributed arrays still count (tests in `test_land_gate.py`). A
  whole-tree measure of the ledgered tree showed no other unit's `byte_blob` changed. The snapshot
  was refreshed with the new scanner before MC11.

## 2026-12-20 MC12: CtrlMoveEne / CtrlEnemy / CtrlMoveBase memberized

- CtrlMoveEne 0x4C-0x5F is per-state storage (heading angle / pursuit-flee rate block /
  move-list goal + flags), modelled as an anonymous union of the three state structs; all
  `*(T*)((u8*)this + off)` puns removed. `CtrlMoveEne_UpdateBattleAI` is the member
  `UpdateBattleAI()`.
- CtrlEnemy embeds a real `CtrlMoveEne mMove` at +0x84 (0x1A0 bytes, so it ends at the
  0x224 allocation size). The old `field_0x1E0` / `field_0x200` were mMove.mLatchedActorId /
  mMove.mStateFlags. The ctor member-initialises it (no premangled ctor call). The 4-byte
  dtor trampoline is `CtrlMoveEne::releaseMoveNode()` (a tail call cannot be a real
  MWCC dtor, which always tests `this` and the delete flag).
- CBattleManager slots 0x1C/0x28 (`setPartyMaskFlag`, `CheckUnk84Flag`) are inline virtuals
  defined in CBattleManager.hpp; retail emits them in the first calling TU (CfGameManager /
  CtrlEnemy), same as the CActorParam inline virtuals. The free-function stand-ins and the
  `UnkFlags84Data` / `CBattleManagerSlot28` views are gone.
- The 16 `moveBase*` helpers are CtrlMoveBase members (updateMove, seekTo, aimMove,
  syncPosition, releaseWalkNode, clearMoveFlags, setFacing, chaseTarget, lerpVelocity,
  clearNodeFlags, setNodeSpeed, requestCachedRoute, swayMove, followRoute, dispatchScnCmd,
  queryWalkPair). The two node-view helpers write the real walk-node fields (mFlags /
  mSpeed). The three pre-existing near-misses (updateMove/seekTo/swayMove) are byte-identical
  to the free-function form.
- bans.py ptr_to_int_cast: float locals count as scalars (`(s32)rate` with `f32 rate`), so
  a same-named pointer param elsewhere no longer flags a float->int conversion.

## 2026-12-20 CfCam group (MC13-MC17)

- The camera-shake entries at CfCamEventManager+0x38 are a real `MenuFxList` (eight
  `MenuFxObj`, one 0xC40 allocation) declared in `src/kyoshin/code_802405F4.hpp`. The
  MapFx/MenuFx free functions are members (`MapFxChannel::update`, `MenuFxObj::update`,
  `MenuFxList::clear/update/apply/alloc/clearClampFlags/reset`).
  `CScnItemCamera::shiftBy` / `turnAim` replace the `ScnCam*` self functions.
- Shake parameters are `FxParams` (posWidth/rotWidth are ml::CVec3). `cfCamEventWeightTable`
  is a 12-row aggregate. The compiler-generated `__sinit_\CfCamEventManager_cpp` (scope:local)
  replaces the hand `sinit_8007BE74` and is objdiff 100%. Its ◇ is .sdata2 pool order, which
  stays open until the rest of the TU's float users match.
- `CamEvtForwardShakeFlag` / `MenuFxList::alloc` take `bool`. Retail's forwarder has no
  `clrlwi`, so the parameter is already bool-normalised. pluginCam's open-coded
  `(u32)(-b|b)>>31` is the compiler's own lowering of `boolParam != 0`.
- `lbl_eu_8066AF20` (0.7071f, monolibdata2 .sdata2) is named `ScnRes_slopeCos45`. It is
  declared once in `monolib/scn/ScnColi.hpp`.
- DEBT, CfGameManager string pool `lbl_eu_804FB824`: the pool cannot be converted to
  literals as things stand. "mapID"/"rlt_lnd" (0xB3/0xB9) are first used by a function
  retail dead-stripped, which sits between `syncGameTime` and `warpToLandmark`.
  `readLandmarkPose` only uses "mapID" after "jump_rotY", and no live code uses "rlt_lnd".
  No region names the stripped function, so the dead-strip policy keeps the label.

## 2026-12-20 IWorkEvent / CKizunagram / CtrlNpc (GM1, KT1, KZ1, CN1)

- `IWorkEvent` is header-inline only. Every member body lives in `IWorkEvent.hpp`, and the
  `IWORK_EVENT_INLINE_DTOR` pre-include define is gone. Retail places the weak copies as
  follows: CGame.o holds the default bodies, CTaskGame.o holds the dtor and vtable (through
  the ctor cleanup action), and CScnItemPool and CMenuUpdate call the dtor out of line
  (`#pragma dont_inline` covers the ctor and dtor in CScnItemPool). The unbuilt
  `libs/monolib/src/work/IWorkEvent.cpp` was deleted.
- PARKED, `CTTask<T>` inline dtor. An inline `virtual ~CTTask() {}` conflicts with the
  explicit `template<> CTTask<X>::~CTTask()` specialisations (error 10333). It also stops
  emitting `__dt__22CTTask<12CTaskGameEff>Fv` without `optimize_for_size`, and it breaks
  extab order in CfTaskMain, CMenuTitle, CTaskLOD and CTaskColiManager. Retail emits each
  `CTTask<X>` dtor first in X's TU, and nothing `bl`s to one. Keep the explicit
  specialisations until a form exists that reproduces first-in-TU emission.
- OPEN, `IUIWindow` dtor. 7 retail TUs call `__dt__9IUIWindowFv` out of line (CQuestWindow,
  CMenuKizunaTalk, CMenuPTChangeNotice, CMenuSelectShop, CMenuQstCnt, CMenuItemExchange,
  CMenuUpdate), while about 13 inline it. The `IUIWINDOW` pre-include define remains.
- CKizunagram: string pool and floats are literals, and functions are in retail definition
  order (the pool follows definition order). The constant locals that MWCC emitted as weak
  `@LOCAL@` .sdata2 objects are now plain locals (retail has no such objects). Three
  functions (lineCountUp, lineTickSelIn, lineTickSelOut) went ✓ -> ✗ in the linked view.
  Their own bytes did not change: the preceding buildKizEntryPanes and revealKizEntries
  still have the wrong size. Matching those two regains them.
- CtrlNpc: the `Sdata2_CtrlNpc` struct, its #define/#undef label macros and the hand RTTI
  name string are gone (the compiler emits `@17681`). `.sdata2` order needed two retail
  shape fixes:
  - RestartMoveTimer handles the progress-complete case first and converts elapsed frames
    as u32.
  - AdvanceWaypoint handles the arrived case first, and its speed ternary is
    `(cnt-1 != idx) ? 0.0625f : 0.0121f`.

  `mTargetPos` is a real `ml::CVec3` (struct copy), and CtrlNpcStoreTargetActivate takes
  `const ml::CVec3*`. The pool still lacks retail's unreferenced "no name" string, which
  probably comes from a dead-stripped function.
- CActParamAnimGame: `.sdata2` labels became literals, with function-local `static f32`
  constants in runBattleMove and retail function order. The `.sdata` boundary with
  CTimeLightGrp moved to 0x806619F8. snapActorDown matches with `vec.y += 1.0f` (operand
  order).
- CfCamEvent_1: labels are literals and the assert-string blob is now literal strings
  (`@stringBase0`). CfCamDataTable holds real `ml::CVec3` sPos/sLook/ePos/eLook.
  `CfCamEventManager::start` went ✓ -> ◇ by linked address only: retail interns 0.5, 0.0 and
  the u32 conversion double first, from a function that was dead-stripped before
  AdvanceShake. Open:
  - SolveAimPair's 0.3/0.024 order and the 0.01 position point to an inline helper that
    repeats 4 times.
- UnkClass_80471EC8 is two retail TUs. Retail's `.sdata2` pool restarts at 0x8066A7A0
  (0.0/0.5/2.0/255 repeat), and every section (text, extab, `.sdata`, `.sbss`, `.ctors`)
  splits cleanly at setupMapTexture 0x804774D0. The second TU is
  `monolib/src/mpfsys/code_804774D0.cpp`. Both pools now match retail exactly:
  - MpfBillboardIndexMask/InvCount are named `.sdata2` constants shared with
    MPFDrawBillLayTex.
  - sMpfWhiteColor is a static GXColor.
  - The tan argument evaluates the half-FOV into a local first (pool order).

  Type fixes:
  - `sBillboardCornerTable` is a real `Vec*` (4-byte `.sbss`), replacing the 12-byte-record
    array view.
  - `MpfSlotChainHead`/`MpfDrawWalkConfig` are `MPFDrawSlot*`/`MPFDrawCfg*`, declared once in
    MPFDrawDisplayList.hpp.
- CSaveLoad: the string pool is literals and the symbol is renamed to `@stringBase0`. Retail
  pool order puts "txt_sysmes01" ahead of loadSaveData's archive name, although its only
  uses are in execOp. That is the signature of a small out-of-line function defined after
  CSLSub::bindPane, auto-inlined into execOp's three message blocks and dead-stripped at
  link. It is reconstructed as `CSLSub::setMessage(const char*)`; the name is not attested,
  and the body holds only the inlined LayoutSetTextBoxFmtValue call. The linked view
  excludes it as dead-stripped. loadSaveData, confirm, openDel, execOp and OnFileEvent went
  ✓.
- UnkClass_80471EC8 +0x2D00 is a union of the initLayerRecords weight table and the 256-bit
  flag array (clearFlag/setFlag). pushLayerDraw publishes `mFlags` as
  `u32* sMpfDispListBitMaskTable`.
- sj_rbf: the string table is literals (`@stringBase0`). Symbols take JP's names:
  `SJRBF_GetNumData` (was fn_80397A74; US inlines JP's sjrbf_GetNumData into it),
  `sjrbf_obj`, `sjrbf_init_cnt`, `sjrbf_uuid`. Three validation functions are reconstructed
  as dead-stripped, following the sj_uni.c precedent. Their names are guesses; their
  positions and codes come from the string table:
  - SJRBF_CreateEx (E2005120201-03)
  - SJRBF_EntryPutFunc (E2006120701/02)
  - SJRBF_ResetFlowCnt (E2004090227/28)

  sjrbf_PutChunk and sjrbf_UngetChunk went ✓.
- code_800B06A4 (`-ipa file`): the `.sdata2` and string pools follow definition order. To
  match retail, these definitions moved into retail text order as whole blocks (comments,
  macros, dont_inline pragmas): spawnMaskedObject, checkAudibleDistance,
  gatherSpeedEntries, reloadMatchingItems and scanAcquireTarget. 0x806669C8 is a named
  global, `gmFieldCountdownStart` (180 frames), read by CfGameManager. Both pools now match
  retail exactly. OPEN: this TU's `.rodata` emits extra reslist RTTI name strings (retail
  keeps 5 before the pool). That is why setMgrFixStrName is ◇ (linked address only). Also
  open: `lbl_eu_80663F24` belongs with CMenuArtsSelect (the other agent's file).

## 2026-12-20 CriWare SJ family (sj_rbf / sj_mem / sj_uni)

- The per-function `#pragma push / opt_propagation off / pop` wrappers were not load-bearing for sj_rbf
  (13 fns) or sj_mem (11 fns): every function stays byte-identical without them, so they were removed.
  sj_uni keeps them only on sjuni_GetChunk/PutChunk/UngetChunk (dropping them loses Put/Unget ✓).
  The `const char *suffix = "...";` locals ARE load-bearing (inlining the literal into CRICRW_Strcat
  loses 13 sj_rbf fns): kept as the likely shape of CRI's error-message macro.
- sj_mem string pool as literals (`@stringBase0`). `SJMEM_GetBufPtr` reconstructed as a dead-stripped
  name-guess: CRI's SJ API pairs it with SJMEM_GetBufSize and retail keeps E2004090249/50 between
  sjmem_IsGetChunk's and SJMEM_GetBufSize's codes with no linked reference. Pool order now identical.
- JP-attested names: sjmem_uuid/sjmem_init_cnt/sjmem_obj, sjuni_uuid/sjuni_init_cnt/sjuni_obj.
  sjuni_uuid is a plain `const char[0x10]` (the `__declspec(section ".rodata")` is gone) and the
  SJUNI uuid field / SJUNI_GetUuid return are `const void*` like sj_mem/sj_rbf.
- OPEN: sjuni_Create (6.5%) and sjuni_GetChunk (94.1%) are matching residuals; sjuni Put/Unget still
  carry a goto-shaped body that only matches under opt_propagation off.

## 2026-12-20 CriWare typing, CCur, CtrlMovePC, CfObjectMap view removal

- adx_fs / adx_tlk2 / sud_lib / mwsfd: AdxFsWork and the partition table are typed (`AdxFsCb* sj`,
  `AdxFsPt* adxf_pttbl[256]`, `void* rdbuf`). ADXT_StartAfs takes `(patid, fid)` ints. SUD_SearchSudDat
  returns the SUD block through `char** / s32*` outs and MwlSfdFrmInf carries `char* sudDat / s32 sudLen`.
  The adx_tlk2 pool stays a blob: adxt_StartMem2/StartMem/StartMemIdx are dead-stripped and their
  bodies are unknown, so we can't reconstruct their strings with evidence.
- CCur: sCurPaneNameTable uses literals. The rest of the 0x408 pool stays a blob because its first
  three strings belong to the dead-stripped CCur08 class.
- CtrlMovePC: the state machine uses real `&cf::CtrlMovePC::fn` ptmf constants in retail definition
  order. That order came from the retail `.data` ptmf sequence, and the functions were reordered to
  follow it. Retail keeps 4 unreferenced constants that point at small auto-inlined helpers:
  - `resetState` (clearMoveFlags + enterApproach + releaseWalkNode, after the ctor)
  - `checkSlowStall` / `checkLongStall` (the stall counters in updateApproach)
  - `requestReposition` (the 9-site `mArr124[17] <= 0` → updateReposition block)
  All 20 `.data` relocs now match retail. Two call casts were wrong: ColiWalkSegment and
  Coli_SweepSegNodes are called with retail's full argument lists (probe segment points), which raised
  func_8019A9C4 and updateWalk.
  OPEN: the 36.0f literal still has to go through `lbl_eu_80667C40`. A literal lands in the wrong
  `.sdata2` slot because tickState/updatePairFollow don't match yet.
- `UnkClass_80083298` was a view of `cf::CfObjectMap`, and it is deleted. `getGameSubManager()` and
  `CfGameManager::unk90` are `cf::CfObjectMap*`. Field mapping:
  - field_0x70 → mTarget70
  - getEffectFlags → slot 0x74 CfObject_isMoveActiveNow (CfObjectMap overrides it)
  - `(char*)gm + 0x2F2C` → `&gm->field_0x2F2C`
  spawnObjFromRes/gmSpawnAfterAA2 return what spawnMaskedObject returns: retail passes r3 through, and
  the 0x200 spawn constructs a CfObjectMap. That fixes the void-vs-pointer ODR conflict.
  `UnkRes866A0` and the CfRes_getInstPtr{80,BC,F8,134} getters now have one declaration, in
  `kyoshin/cf/CfResInstPtr.hpp`, which both CfRes.hpp and CfObjectMap.hpp include. That retires 4
  conflicting char*/void/UnkRes866A0* forms.
- CScnItemModelNw4r: the whole `.sdata2` pool now matches retail, and all 50 labels are literals.
  - Retail keeps `100.0f` because of a dead-stripped inline helper, `CScnItemModelNw4rShadowNode::setRates`. It is defined just before the dtor, at the point where its constant sits in the pool.
  - Fog colour components are `/ 255.0f`, not hand-written u32→double conversions.
  - The `sqrt` calls are `(f32)sqrt(x)`, which gives `bl sqrt; frsp` and keeps the literals single precision.
- The CfResInstance +0x80/+0xBC/+0xF8/+0x134 anchors are typed `UnkRes866A0` (each 0x30 bytes, inside its 0x3C slot). The getters return the member address with no cast.
- CUICfManager menu queues: each `CUICfManager_queue*Menu` is `spInstance` null check → gates →
  factory → `reslist<IUICf*>& queue = spInstance->mEventQueue; queue.insert(queue.end(), menu)`.
  - Retail's stack slot for the created menu is the converted `IUICf*` temporary bound to
    `insert(iterator, const T&)`. The factories return derived pointers, so by-value `push_back`
    can't reproduce it.
  - Move's flag ladder calls these helpers. KeyAssign/SymbolMark/BattleMode/LvUp are reconstructed
    dead-stripped helpers that get auto-inlined (`-inline auto -ipa file`).
  - Flag reads go through the `getFlags() const` accessor. Wii CSE never merges a const-qualified
    load with plain loads, so each `mFlags &= ~bit` reloads as in retail.
  - The `gmGameFlags` tests use `gmTestGameFlags(mask)` (CfGameManagerData.hpp, const view) for
    retail's two separate loads.
  - The tail is natural reslist iterator loops; the compiler does the 8x unroll of the erase loop.
  OPEN: the unrolled erase schedule (retail does not hoist the `pending[k+1]` loads over the node
  stores).
- Menu factories with fabricated flat names now have C++ linkage (mangled symbols) and one header
  declaration each: createQuestLogMenu, createFadeMenu, MapSelectSCCreate,
  CollepediaCreateSingleton, UIWin_CreateItemMulti, CItemData_initFromFamily.
  - `CItemData_initFromFamily(CItemData*, u32 family, u32 count)`: CItemBoxGrid::DispatchItemEvt
    forwards its int param as the count (retail leaves r5 untouched), so the 2-arg prototype was
    wrong.
  OPEN (reviewed ceiling raises 2026-12-20):
  - CMenuGetItem_Create* stay extern "C" until CMenuGetItem.cpp (another session's pending edits)
    can take the rename.
  - `gQuestBdatTables` gets one `BdatFileData*` declaration in CfBdat.hpp once code_80228DE4.cpp
    stops reading it as u32.
  - CItemExt/CItemData are duplicate item-record views. Folding them removes the `(CItemData*)`
    casts at the CItemData_initFromFamily call sites.
- CUIWindowManager window factories and flag-buffer helpers (UIWin_*), CUICfManager_claimSlot*,
  TalkWin_Create_CC78 and eveTalkWinCreateRegister have C++ linkage, typed parameters and one
  declaration each in CUIWindowManagerApi.hpp / CUICfManager.hpp (2026-12-20).
  - Widths come from the retail callers: `UIWin_GetTimer` returns u32 (callers don't mask) from a
    u16 global (lhz); the claimSlotByIdState state is u32 (no clrlwi at the QuestWin caller).
  - The claimFreeSlotFormatted/ByTwoIds format blob starts with "%s", so those args are `const char*`.
  - `UIWin_CreateB4790Win` stores the `CMenuGetItemMulti*` from the typed
    `GetItemMulti_CreateSimple(CProcess*, CScn*, CItemFour*)`, and the derived-to-base temporary
    bound to `reslist::insert(iterator, const T&)` is retail's stack slot. It replaces the
    volatile + open-coded try/catch form.
  - The fake `__ct__CUIWindowManager` shim and the flat UIWin_ThunkCBB4/DtorAdaptor were the
    compiler's `@84@` MI thunks for FlagEvent1 / the dtor.
- Other session's parked edits (gated 2026-12-20). Dropped: lbl_ float-label hacks in
  CMenuArtsSelect/EnemyState/GetItem/LvUp/Zeal; they gained nothing or only through labels.
  - Landed: CMenuArtsSet::Init with "MNU_battle"/"name" literals. The label became the
    retail `@stringBase0` string table.
  - Landed: QstData's weak implicit dtor (0x80228EA8), emitted through two dead-stripped
    `delete` helpers. With one caller, -O4,s inlines the dtor and drops the weak copy. This
    replaces the `#ifdef QSTDATA_OUTLINE_DTOR` header switch.
  OPEN: MenuUpdate_SpawnProcessForMode. The TU is `-inline off` (retail: every accessor is out
  of line), yet retail calls `MemManager::allocate` directly instead of `__nw__FUlUl`.
  `#pragma always_inline` on the header operator new does not help. This is the same blocker as
  the CfGameManager region ctors. The premangled extern "C" ctor-call form is not acceptable.
- CMenuKizunagram's 0x5C member is the scene (`CScn* mScene`): ctor `(CScn*, int)`,
  `KizunagramCreateSingleton(CProcess*, CScn*, int)` and `KizunagramIsCreated()` have C++ linkage,
  one declaration each in CMenuKizunagram.hpp.
- Reviewed ceiling raises (2026-12-20):
  - CTalkWindow void* 1 -> 5. `findObjectById` returns void* tree-wide: 276 call sites and
    ~8 duplicate declarations. Next step: type it `cf::CfObject*` with one declaration.
  - CViewRoot void* 1 -> 2. `pushScissorRects__9CViewRootFPvPv` is a real member now; retail
    callers pass the first rect as `this`.

## 2026-12-20 — helper integration CUM4 (cf1 2-6, menu 3-7, mono 2-4, root 2-4)

- Four worktree helpers' stacked batches were merged as one cumulative 3-way patch and gated once (CUM4 PASS after
  pluginUi.hpp dropped its stale `CtrlObjectParam_SetWorkTailValue(int)` C decl for the owner header
  `CtrlObjectParamSymbols.hpp`).
- `CUIBattleManager::unk58` is the `CScn*` the ctor receives (all users cast it to `CScn*`); typed (UB1 PASS).
- Reviewed smell-ceiling raises (2026-12-20): `extern_cpp_decl` rises in CPartsChange/CMenuArtsSelect/
  CMenuBattlePlayerState are a reclassification — their `extern "C" {}` blocks were dissolved (extC 77->10, 168->3,
  28->5) and the data/label externs that sat inside now count as C++ decls; the right follow-up is moving those
  externs into owner headers. The small cast rises are call sites of APIs that now return real types instead of
  `void*` (findObjectById -> cf::CfObject*, SchedRes_* entries, TagProcRenderPage) where callers still hold views.
- Open from helper notes: IResInfo (17 defs) needs CfRes/CfResPcImpl/CfResReloadImpl decl unification;
  CollObj*/ObjPoint_SetName/Chain* callers disagree on arity; scnVlCreateAmb/scnVlDirFromVec stay C (kyoshin caller
  leaves f1 unset, as retail); CScnItemPool header fold blocked by explicit reslist<CScnItem*> specialisations;
  Coli node types (CColiQueryNode/CColiNode804B09C8/CColiObject) need unifying before Coli* memberize;
  CMenuBattlePlayerState's four float labels stay until its literal pool order (1.0f, 0.0f, 110, 86, -178) is met.

## 2026-12-20 — helper integration CUM5 (cf1 7-9, menu 8-10, mono 5-9, root 5-9)

- Chained renames across batches (root getPresentRank* -> free C++ -> CPresentWin members) must be composed
  into one old->final pair for the land gate's --rename (rename_syms can take them in order).
- The two retail `winTalk` locals (ocUnit us 0x8003DFEC, pluginUi us 0x80045E24) were split by address:
  winTalk__FP10_sVMThreadi / winTalk__FP10_sVMThread.
- MenuStateInitFlags gets C++ linkage; its hub re-declaration in CfGameManager.hpp is gone (CfGameManager.cpp and
  CTaskGameCf.cpp include code_80135FDC_State.hpp).
- Reviewed raises: header void* rises where memberizing moved declarations into class headers (EffectNodeList,
  EffectNode, CArtsParam.hpp); ScnData_Fwd* keep retail's unused r3 slot as void*.

## 2026-12-20 — pointer identity casts (RC1)

- New tool `tools/coop/faithful/redundant_casts.py`: clang-tidy `readability-redundant-casting` over
  compile_commands.json, applying only pointer-typed fixes (scalar identity casts can change MWCC codegen and are
  never applied). 783 casts removed in TUs no helper owned this round; gate PASS.
- One exception found: `*(u32*)&gmGameFlags` in CHelpManager (isHelpPopupReady/updateHelpManager) is load-bearing
  (✓ -> ✗ without it); kept. Treat `*(T*)&global` puns as suspect when the gate rejects.
- SC1 (2026-12-20): `redundant_casts.py --scalar` removed the scalar identity casts in unowned TUs; five files
  where they were load-bearing were reverted whole (CCol6System, CPartyState, CPcKizunagram extab, CItem
  refreshSlots, CView insetRectToView) -- those casts change MWCC codegen (narrowing/extension decisions) and stay.

## FB10 (2026-12-20) code_8025FB10 IdTable ladders - parked
- `IdTable_WalkToLast` written as plain recursion (`if (p->pField18) return IdTable_WalkToLast(p->pField18); return p;`) is ✓ on its own (MWCC self-inlines 4 levels + tail branch), but MWCC then auto-inlines it (deferred, even when defined after) into the six callers, adding 4 levels to their hand-written ladders: SumValues/MaxValueC/MaxValue10/QuerySumFloat/QuerySumMaxFloat lose ✓.
- A caller written as a bare `IdTable_WalkToLast(rec)` gives 4 inlined levels + call; retail has 16 + call. `#pragma inline_depth(8/16/32)`, an `inline` keyword and a static inline recursive wrapper all leave it at 4.
- Kept the nested-if WalkToLast and the 16-level goto ladders. Open question: what source makes the callers 16 deep (maybe a 12-level written ladder + the 4-level inline, or a different inline-recursion limit); try `mwcc-tools` inline trace before rewriting.

## CVM (2026-12-20) CCharVoiceMan node-append copies - parked
- ~47 sites hand-write the voice-list append (tail->mNext, head + mHeadOffset = (u32)node - (u32)&mArena[0], tail). Routing them all through the existing `static inline appendVoiceNode` makes MWCC (-inline auto) stop inlining it TU-wide (bl calls, ~40 ✓ lost), so retail cannot have used one inline function for all of them; routing a single site keeps it inline but swaps registers (65%). Likely a macro or per-site code in retail; left as is. The 40 `(u32)ptr` casts in the offset expression need some cast in any spelling.

## 2026-12-21 — smell floor = retail-faithful shapes (user decision)

Any smell that reflects the real retail source shape is the floor, not work to do: e.g. `#pragma` controls, inline asm the original used, `void*` in allocator/file/OS APIs, casts the retail code genuinely contains. Workers leave these in place with a one-line reason in their batch notes; never hide them from the scanner. Progress is measured against the cleanable remainder.

## 2026-12-21 — reslist.hpp is not retail-shaped (wave-4 mono finding)

CScnFilterMan (75/75 ✓) emits every reslist member out of line (inlining off), which exposes the
retail member set and bodies. The current `libs/monolib/util/reslist.hpp` differs from it: push_back
takes T by value (retail const T&); insert/push_front use findFirstEmptySlotIndex + setItem (retail:
allocNode returning a node, placement-new setItem with try/catch, then iterator(node)); postfix ++
advances inline (retail: copy ctor + prefix ++); reserve has an inline body (retail: a thunk to an
allocate body); clearList is 0x7c (retail 0x78). Members missing: setNode, getBegin/getEnd,
copyAdvance, countNodes. Decision (retail-faithful): rewrite reslist.hpp to the retail shape as one
dedicated change with tree-wide ✓ verification of every includer (~40 TUs, ~13 noauto ones tuned to
the current bodies), then convert CScnFilterMan's flattened helpers to the template.

## 2026-12-21 — CMCCrystalBox view_struct allowance (temporary)

Menu round 2 typed CMCCrystalBox and moved the shared LayoutRootPaneView reads into
updateCrystalBoxRows (hard view_struct +6, faithful score 2 -> 8, baseline set by hand). Landed with an
allowance because Layout::GetRootPane() costs an extra saved register there. Removal is menu round 3
item 1 (find the real-type source shape with the oracle). Restore the faithful baseline once it lands.

## 2026-12-21 — tag_mismatch scanner artifact (CMenuBattleCommu)

`tag_mismatch_counts` (tools/coop/faithful.py) compares struct/class tags by bare name, ignoring
namespaces and nesting. nw4r lyt_layout.h has both an unrelated `struct Layout` and
`class nw4r::lyt::Layout`, and LODCurve.cpp has a local `struct Layout`, so any unit that
forward-declares the real `nw4r::lyt::Layout` counts +1. CMenuBattleCommu landed with an allowance
and a hand-set faithful baseline (2 -> 3). Tool fix (namespace-aware tag keys) is a measurement change:
land it on its own with a snapshot refresh.

## 2026-12-21 — the two wave-5 "blocked" items

- **CfGameManager region ctors: resolved.** The block was that a real `new (CfRes_getHeapHandle()) cf::CfObjectImplX`
  calls `__nw__FUlUl` out of line, while the old tree called `mtl::MemManager::allocate` inline. The reslist round made the
  four MemManager handle operators real out-of-line functions. The byte evidence is that retail calls a separate 0x24-byte
  function at 0x804373F4, and every caller null-checks the result and then calls the ctor. Its name, `__nw__FUlUl`
  (formerly `allocate__Q23mtl10MemManagerFUlUl`), is our identification, not a retail symbol. A new-expression gives that
  shape exactly. The hand ctors `__ct__80080254/80080338/800814BC/800815A4/80081B80` are now
  the compiler-emitted `cf::CfObjectImplWalker/Pc/Npc/Obj/Ene()` (all ✓). The Unk*Object views, the `DEFINE_POD_DTOR`
  weak dtor copies and the hand `__vt__` externs are gone. The four callers went from ◇ to ✓, and .data gained 240 identical bytes.
- **`CBattleManager::listHasValue`: retyped to `(cf::CfObjectActor*)`.** An earlier note here called `(unsigned int)` the retail
  floor. That was wrong. `listHasValue__Q22cf14CBattleManagerFUi` was our own name, introduced in 0c5687b86 (before that it was
  `CBattleMan_ListHasValue__FPvUi`, also ours), so it was never retail evidence. Game-code symbols here are decomp names, not
  retail evidence. The list holds CfObjectActor* and every caller passes an actor, so the function is now
  `listHasValue(cf::CfObjectActor*)` and the ~20 `(unsigned int)` caller casts are gone. The object code is byte-identical
  (pointer and u32 compares both lower to cmplw); the gate showed no losses.
  Lesson: check `git log -S` on a mangled name before treating its parameter types as retail evidence.

## 2026-12-21 — CItemExt folded into CItemData

- Both `CItemData` (0x1C) and `CItemExt` (0x34) were our names for the same item record. The inventory tables store each
  record at its category size (`CItem_catSize`: 52/28/16/8), so the 0x1C type was just a short view of the 0x34 record.
  They are now one `struct CItemData` (0x34), with `mHalf04` covering the u16 read of bytes 4..5 that the sort comparators do.
  15 `8CItemExt` -> `9CItemData` renames were made, and 224 redundant `(CItemData*)` casts were removed.
- Views folded into the real record: `cf::CfMapMineManager::MineDrop` (the DropItem param, plus a stack `CItemData drop`
  whose ctor replaces the hand zeroing) and `CEquipWorkItem` (`sEquipChangeWorkItem` is a `CItemData`).
- `CfGameManager::getPackedResourceBits` became `CItemData::getItemId()` (it was always a read of the record's top 12 bits).
  `CItemBlock_getKindSlot` returns `CItemData*`. The CEquipItemBox page builders and `IsSkillItem` take `CItemData*`, and
  the latter is declared once in `CItemBoxGridApi.hpp`.
- Floor: the `(CItemData*)((char*)list + i*stride)` walks in CItem.cpp, and the 7 offset casts in `CItemBlock_getKindSlot`,
  are retail-faithful. The stride varies by category, so there is no typed array to index.

## 2026-12-21 — nw4r weak inlines replace hand stand-ins (TAGITER)

- Under `-O4,s -inline auto -ipa file`, small header inlines that take or return a class by value
  (`LinkList::GetBeginIter/GetEndIter`, `Iterator::operator!=`, `Iterator::operator++(int)`, `CItemBoxPage::GetPos`)
  and implicit copy-assignments (`lyt::Size=`, `ut::Color=`, `math::VEC3=`) are emitted out of line as weak copies once a
  TU uses them at least twice. With one use they inline. The hand-named stand-ins were these copies:
  `getContextStr/getContextStrPtr/TagCtxGetNodeHeader/TagCtxAdvanceHead/TagProcCompareIds/copyVEC2/copyVEC3`,
  `CopyTabSlotVec` (= `CItemBoxPage::GetPos(u8)`, by-value return through the hidden r3 slot) and `ArrayGet12`
  (= `CItemBoxPage::GetItemId(u8)`). All callers now use the real iterators, `SetTranslate`/`SetSize`/assignment and the
  page accessors. The TagContext/CIBLVec3/CibgTabSlot12/SArts32C78Pane views are gone.
- `layoutKizLinePanes` only matched again after *all* CKizunagram `copyVEC3` uses were converted: with a single
  `VEC3=` use the compiler inlined the copy. The scheduling difference was that, not an IPA barrier.
- CTitleAHelp `layoutHelpRow`: retail copy-constructs `newVec` inline at the first site and calls `VEC3=` at the second,
  so `newVec` is a loop-local `VEC3 newVec = oldVec;`.
- `CItemBoxPage::mPos` stays `_VEC3[12]` (a `VEC3` element would give the page an implicit ctor that retail does not
  call). Writes go through `static_cast<VEC3&>(mPos[i]) = v`, the same idiom as the existing `GetPos`.
- `LinkList<T>::Iterator::operator->` is spelled `T* p = GetPointerFromNode(...); return p;`. Xenoblade's nw4r keeps live
  asserts (GetPointerFromNode at line 573, operator* at line 403, which match our header), and retail keeps `operator->`
  out of line in CTagProcessor. The stock one-line form inlines it. The ogws/SS references (NDEBUG builds) don't settle the
  spelling. This form mirrors the adjacent `operator*`. The gate measured all 192 dependent units with no losses.
- Next: `code80135FDC_setVec3` = `VEC3(f32,f32,f32)` ctor, `Vec3AddInto` = `VEC3::operator+=`,
  `CMenuArtsSet_setPaneScale` = `Pane::SetScale(const VEC2&)` (same weak-copy pattern).

## 2026-12-21 — VEC3 by-value pane helpers (SETSCALE + VEC3CTOR)

- `CMenuArtsSet_setPaneScale` is `Pane::SetScale(const VEC2&)`. `code80135FDC_setVec3` is the weak
  `VEC3(f32,f32,f32)` ctor and `Vec3AddInto` is the weak `VEC3::operator+=` (same weak-copy pattern as TAGITER).
- The pane helpers return `VEC3` by value: `AccumPaneWorldPos(Pane*)`, `AccumPaneWorldPosB(Pane*)`,
  `ScalePaneWorldPos(Pane*, Pane*, Pane*)`, `CSysWin::getPaneScreenPos`, `ExWin_CopyPanePair`,
  `getPresentPaneWorldPos`, `clpCalcCurPos`, `GridSubMenu_GetCursorPos` and `getShopWinPanePos`.
  - Evidence: retail ScalePaneWorldPos inlines AccumPaneWorldPosB four levels deep and constructs straight into
    r3 (NRVO). The pointer-out spellings add a temp copy: frame 0x230, and AccumPaneWorldPosB drops to 73%.
  - code_80135FDC no longer needs `-inline noauto`; AccumPaneWorldPos self-inlines under `-inline auto`, as in retail.
- By-value class parameters: `CCur09::SetTwoPanes(VEC3, VEC3)`, `KizunaTreeSetLeafPos(CPcKizunaTreeRoot*, VEC3)`
  and `CKizunaLine::placeKizMarker(VEC3)`.
  - Evidence: retail copies the ctor result (or member) word-wise from r3 into an argument slot and then passes that
    slot's address. Earlier we imitated this with u32-array views (CPcKizunaVec3, CibgVec3, VecA/VecW).
  - All those views are gone, along with the CItemBoxPage SetPos `_VEC3` overload (folded into one in-class
    `SetPos(u8, VEC3)`).
- Stack-slot rules (from the wii_detour frame trace):
  - Named small locals are placed in reverse declaration order.
  - Temporaries (`&f()` rvalues) always take the lowest slots.
  - Arrays sit above the small locals.
  - When a by-value conversion swaps two slots, flip one site between the named form `VEC3 p = f(); g(&p);` and
    the temp form `g(&f());`.
  - `VEC3 p; p = f();` never matches: it adds a temp plus a `VEC3=` call.
- Residuals:
  - AccumPaneWorldPosB is 99.47% (an r3/r4 swap) and ScalePaneWorldPos is 97.94% (0x218 vs 0x220, from
    top-level `bne +8; b` pairs). Both were ✗ before this change.
  - CCol6System col6PadHandle, col6SwitchBox and col6WinScroll went ✓ to ✗, from slot order alone. Retail places
    the else-branch ScalePaneWorldPos result above the if-branch local, which needs a declaration order that
    initialize-at-declaration cannot express.
  - Ruled out for col6: named/temp combinations, an outer local plus assignment (+0x30 temp copy), `*&v =`,
    an inline `updateCursor()` helper and an else-only `calcRowPos()` helper (each shifts the string pool, 8 losses),
    and a pointer-out Scale (its own body mismatches).
  - Regain idea: retail may have used a real member helper that returns a `VEC3` reference. Re-try once
    CCol6System's members are fully typed.

## 2026-12-21 — CItemBoxPage::GetKind and CREvtRecord (GETKIND, EVTSEQREC)

- `ItemBoxGetTab` was the weak inline `CItemBoxPage::GetKind(u8)`. The evidence is that its body is emitted right
  after its first caller, which is how MWCC places weak inlines. Callers now use the member. CEquipItemBox writes
  `mBytesB4[i]` instead of `mBytesA8[i + 0xc]`.
- Realtime-event sequence records share an 8-byte header: `{ s32 type (-1 ends the list), u32 size/stride }`. That
  header is now `CREvtRecord` (`realtimeevt/CREvtRecord.hpp`), with `At(n)` and `GetNext()`. The sequence tables,
  `CREvtParam` and `CREvtMovieScript` derive from it.
- The camera and light ctors take `CREvtRecord*`, so `new CREvtCamera(entry)` and the other `new` calls replace
  the hand-written operator new + extern ctor calls.
- The `scaled += 4` pointer-walk loops were MWCC's own strength reduction of natural `mEvtList[n]` indexing.
  Every loop in the TU matches in the indexed form.
- A member `At()` was needed: a free template accessor shifted the register numbering in RefreshEventLod.
- Result: +1 ✓ (UpdateSequence). DispatchObjs went from 93.1% to 94.1%, using typed bind lists
  (`EvtSeq{Cam,Model,Effect,Light}Bind`).
- Stage 2 (EVTSEQOBJ): `mEvtList` is now `resvector<cf::CREvtObj*>` and `field_0x10C` is `cf::CREvtModel**`. The
  fake `UnkEvtListEntry`/`UnkEvtResolved` classes are gone.
  - The real virtuals map to the old absolute slots like this: +0xC `vfunc_04`, +0x10 `vfunc_08`, +0x14 `vfunc_0C`,
    +0x18 `vfunc_10`, +0x20 `isBusy`, +0x24 `vfunc_1C`, +0x2C `vfunc_24`, +0x34 `setEventData`, +0x3C `reset`.
  - `vfunc_0C` returns `CScnItemModel*`, which matches retail calling `vfuncA8` on its result. Camera `mField1C`
    and effect `mModel` are typed accordingly.
- One record type, `CREvtModelParam : CREvtRecord`, replaces the nine views of the model record:
  - The `CREvtModel::create` dispatch shows it is the type-3 table entry.
  - Folded: EvtSeqType3Entry, UnkEvtNameData, EvtBdabPtr1C, UnkEvtName2, UnkObj1C80168514, CREvtModelData,
    CREvtModelObjData, CREvtModelMapNameInfo and CREvtModelPcEvtData.
  - The CREvtModel/Map/Obj/Pc ctors and `create` take it.
- `CREvtModel::mField14` is `s32`, because retail compares it with `cmpwi`.
- StopSequence previously tested `+0x14 == 3`. Retail tests `CREvtObj::mType` (+4, `cmplwi`), which is now fixed.
- Memberized: `EvtSeqFindSameNameType3` and `SeqIsSameNameType3Busy` are `CREvtModelObj::findSameName` and
  `isSameNameBusy` (they test Obj fields 0x40/0x48). `SeqCheckRunGate` is `CREvtModelPc::checkRunGate`.
- Bind entries (EVTSEQBIND/EVTSEQRES/EVTSEQOFF):
  - `EvtSeq{Cam,Model,Effect,Light}Bind` live in CREvtRecord.hpp. They absorbed `CREvtCamFile` (camera bind,
    +4 flags) and `CBdatEntry` (effect bind: priority, then the model name id that `EvtSeqFindEventByNameData(u32)`
    matches with `cmplw`).
  - `REvtCam_SetupEvent` and the extern "C" `CREvtLight_SetResource` are now `CREvtCamera::setupEvent` and
    `CREvtLight::setResource`.
  - The camera, model and effect step data is `nw4r::g3d::ResFileData*`, since every callee passes it to
    `createItemAnim`. The sequence's `GetData<T>`/`GetBindList<T>` resolve offsets through one
    `EvtSeqOffsetPtr<T>` helper in CREvtRecord.hpp.
  - `GetBindList` must be written as `EvtSeqOffsetPtr<T>(GetData<u8>(off), 0xC)`. The form `(this, off + 0xC)`
    loses 0.2% in DispatchObjs.

## 2026-12-21 CTaskREvtSequence leftovers (EVTSEQEXTC / EVTSEQVIEWS / EVTSEQUSERDATA / TEXTSTATE)
- getScnCounter/updateScnCounter are C++ (retail `__Fv`/`__FUl`): CScnRootNw4r defines them as plain C++, every caller includes monolib/scn/CScnTexWorkMan.hpp (never inside an extern "C" block, which silently drops the mangling).
- Ad-hoc imports in CTaskREvtSequence.hpp replaced by owner headers (CfResReloadImpl, CTaskREvent, CTaskGame, CMiniMap, code_800AA008, CUICfManager). CUICfManager_createQueuedMenus/queueEventMenu are declared once in CUICfManager.hpp with their real CMenuMiniMap2*/CMenuEnemyState* returns.
- mCxBuffer is CXUncompContextLH (sizeof == 0x8A8 exactly); CFileHandle +0x8 is u8* mDest (the read destination; CEventFile::field_10 copies it), so the CX source position field_0x124 is const u8*.
- evtGetManagerAddr returns cf::CTaskREvent* (return type is not mangled); the EvtSeqMgrTaskView / CREvtCamTaskEvent views are gone. CScn views folded: +0x5C is CScnVirtualLight::valueD4, +0x7C is CScnEnvLgtCtrlResList::flags.
- CREvtMovie start/toggle playback are non-virtual members (text sits between the class's virtuals): startPlayback/togglePlayback, all 7 CREvtMovie functions byte-exact.
- UnkE8Table +0x10 is a per-type union (s8 mVolume for type 5, char mBgmName[] for BGM types).
- ResUserData getters: EvtSeqResolveAnmChr2 returns const s32** + count, EvtSeqFindResAddr returns const char**; CREvtCamera mField20/24 are CScnItemAnim*.
- TextState globals: message table/cursor are const u8*, processed text is u16* (Proc's return), font owner is CView* and getFontSlotData is called through it (retail's unchecked +0x1C4 this-adjust).
- Open: EvtSeqCheckRegionStatus still calls EvtSeqResolveAnmChr through a function-pointer cast; a direct call auto-inlines the 0x218 helper. The retail inline budget is exceeded somewhere in the nw4r ResAnmChr/ResUserData inline chain; not reproduced yet.

## 2026-12-21 code_800B06A4 reslist pass (B06DEAD … B06LOOKUPWORK)
- Hand-flattened void* list helpers (tbox iter/copy/erase/size, allocEventPool/allocNodePool/allocTboxPool, poolInsertBack/Front, get_u32_18) were really out-of-line `reslist<T>` template members. Retail calls them from specific callers in this `-inline noauto` TU, so those callers sit in `#pragma dont_inline on/reset` blocks (ban:pragma allowances), and the void* stand-ins and their fake node structs are gone. Several former 97% "colouring walls" matched once the real template was used.
- `reslist::erase` declares node, next, prev (node first): matches here and holds tree-wide. `reslist::remove` keeps the shared (curr, next, head) order because inlined users (CView, CDeviceVI, CChainActorList, CPartsChange) need it. The one out-of-line copy here wants head first, so it stays the typed free function `unlinkNodesByKey(reslist<cf::CfObject*>*, cf::CfObject* const&)`.
- `reslist::capacity()` added (retail reads +0x18 directly through the accessor).
- walkReslistByMask / resetTboxThenMask are UnkClass_805764CC members. lookupWorkAtAddr takes cf::CfObject* (declared once in code_800B06A4Api.hpp).
- CfMapObjList::mObjects is `cf::CfObject*[64]`. The MapProxy vtable view was a CfObject copy: retail spawnRow's 0xA8 call passes no float, so it is CfObject_syncMoveTarget, not a (pos, scale) placer. CfObject_getPosTriple returns ml::CVec3* (return type is not mangled).
- Open: Unk80EE4Data (CfGameManager spawn returns) is still opaque. ArtsWidgetView keeps only the +0x98 CScnItemModelNw4r slot, because CScnItemModelNw4r has no definition yet.
- Speed buffers (B06SPEEDBUF): SpeedSortBuffer / SpeedIdBuffer are plain structs with out-of-line clear/begin/end/size/operator[]/push_back members, not `mtl::fixed_vector`. Retail fixed_vector has a real constructor (the CLibHbm ctor stores unk238.mCount at 0x258 in member-init order), and retail never constructs these buffers; it only calls clear. Making them fixed_vector pulled out-of-line ctors into the TU.
- GimUpdateGlobal takes only the CGimmickGlobal* (retail overwrites r4 before reading it). notifyObjCFC5b4 / notifyObjCAC are UnkClass_805764CC members (the function-pointer casts are gone).
- TboxInfo (B06TBOXINFO) now lives in the existing `src/kyoshin/cf/object/TBoxInfo.hpp`. The upstream empty `class TBoxInfo {}` stub had no users and no retail evidence for its name, so it was replaced. CfObjectTbox holds `TboxInfo mTbox` at 0x720.
- CfObjectImplTbox (B06IMPLTBOX): spawnVoiceActor does `new (heap) cf::CfObjectImplTbox` through the real class. The hand `__ct__800B970C` extern is gone, and the CfObjectTbox setters are inline in-class (retail inlines them in this TU).

## 2026-12-21 — CfGameManager spawn/actor types (retail-faithful decisions)

- Spawn APIs (loadMapObjectByName, lookupResourceByKeys, createMapObjectInstance, createItemObjectWrapper,
  getOrCreateBdatObj, createBdatCollisionObj, createBattleActor/NpcActor, …) return `cf::CfObject*`; the opaque
  Unk80EE4Data / Unk8187CData / Unk81CA0Data views were folded. Callers downcast with `static_cast`, which is what
  retail's codegen shows (no adjust, no RTTI). Shim calls are the real CfObject virtuals.
- CfGimmickWork / CfGimmickItemMgr views are CfObjectEff (owner back-pointer = mFieldB0, an IObjectInfo*).
- getFirstGimmick/clearGimmickFlags return `reslist<CfObject*>*`; the camera-event and effect-chain node views were folded
  onto `_reslist_node<CfObject*>`.
- Scene-event queue (func_800838F4, queueSceneEventA/B/C) takes `const ml::CVec3* pos, const char* name`. This fixed a real
  bug: copyVec3Words copied from `first` instead of `pos` (retail r6).
- func_8007D84C: retail reloads gEventSequenceFlags after the test. A `const u32&` read reproduces it (Wii CSE does not merge
  const and non-const loads), and the function is now 100%.
- getDataArray219C(u8*) is `cf::CBattleManager::getVision()` (out-of-line, returns &mVision). Retail calls it after a second
  getInstance().

## 2026-12-21 — CfCamEvent_1 real types + CamEvtBlendSlotVecs

- CamEvtBlendSlotVecs was an empty compile stub for a 0x4E0-byte retail function. It is now decompiled from retail asm
  (Y-rotation frame from aim point + heading / attach matrix / midpoint, inline rigid inverse, PSMTXMultVec): 0.3% -> 91.5%.
  The remaining residual is the inline-asm VEC3Add/VEC3Scale operands: retail keeps addi base registers, ours folds the sp offsets.
  This is probably tied to the TU's GC/3.0a5.2 pin.
- The old "retail quirk" comment (the fourth blend call passing `first`) was wrong: retail passes r22 (`second`) to all four calls.
- CamEvtCreateSlotObj / CalcAimPoint / BlendSlotVecs / releaseThenFire / assignCameraTarget / start / notifyBattleSystem take
  `cf::CfObject*` (every member CalcAimPoint touches is a CfObject member). The CamEvtCreateSlotObj decl moved to
  CfCamEventApi.hpp, and the mismatched CfGameManager.cpp copy is gone. The opaque CfCamEventObj type is removed.
- The manager's 0x0C..0x34 region is now real members (mVoiceObj/Id/Aim, mFollowObj/Id/Aim, mFollowTarget). The
  CfCamEventAimRegion / CamEventAimObj / CinemVecOut / CamEventBody / CamEventTargetInfo views are folded.
- pickWeightedRow bug: retail reads the +0x5E/+0x60 fields from the battle-stats record's CAttackParam (unk50), not from the record
  itself. Column reads go through BdatValue::toU8 (retail stack round-trip). 84.1% -> 97.2%.
- CfTFile_TestField828(u8*) is now CfTFile::isFileIdle(). CfMapObjList::notifyAll takes `int enable` (retail cmpwi, not a pointer).

## 2026-12-21 — CtrlObjectParam real types; buildFollowState bdat reads

- CfCamEvent_1 `buildFollowState`: byte/half columns through `BdatValue::toU8/toU16`, the
  aim triplets as `ml::CVec3 v; v.z/v.y/v.x = 0.01f*(f32)(s32)col; tbl.X = v;` (retail pools
  the column strings z,y,x, so the reads run z first), shake times `t = hEA/30.0f` once.
  46.85% -> 68.3%; rodata identical.
- `_sAttackSet` is `u16 mArtsIds[6]` (the six arts ids; copyAtkSetBlock stays 100%).
  `getAtkParam(void*, int)` is `cf::CAttackSet::getAtkParam(int)` (renamed; callers in
  CAIAction/CActorParam/CfObjectEne/CtrlAct/CtrlObjectParam).
- CtrlObjectParam: item locals are `CItemData*` (31 casts gone), item word reads use
  `CItemWord` (mRow/mId); `CtrlObjectParamItemWord`, `CtrlObjectParamAtkView` (-> real
  `CAttackParam`, `mName = name` is FixStr::operator=) and `CtrlObjectParamStats` (-> real
  `CActorParam_UnkStruct3`, also in CBattleManager) views removed; arts-data level reads
  are `->field_00`. AccumCharLevelRank reads status through `entry->mParam` (kept 100%).
- Kept on purpose: the eight `*reinterpret_cast<u16*>(&row.arts[i])` copies. Retail moves
  the 2-byte state with lhz/sth, and the 0x49-byte row forbids 2-alignment (struct copy =
  byte copies, writeEquipSlot 85% -> 67%).
- Open: entry+0x34FC is an embedded `cf::CObjectParam` (0x38 bytes; vtable
  lbl_eu_805280E8 = __vt__Q22cf12CObjectParam, 0x54, data owned by code_800A3B24's split
  next to __vt__CObjectState). Folding it needs that vtable emitted from source first.
  The `lbl_eu_804FBCB0` hand string pool still needs converting to literals TU-wide.

## 2026-12-21 — CtrlObjectParam real-type pass 2 (COPLIST/COPSTATNAMES/COPTYPES3/COPWORKCTOR)

- Arts block list is a real class: `CtrlObjectParamArtsList::init/alloc/allocTail/free/getMaxFreeSize/getTotalFreeSize/writeEntry/scanRows`; the event table is `CEventDataTable` (own header) with `init()`.
- Stat-name table is real literals. Retail data order fixes the definition's place: .rodata puts the 9-byte literals before the perm tables, and .sdata2 puts "hp_lv99" between initArtsSlotSet's constant and rampArtsStatStep's floats. So the tables are defined just before `rampArtsStatStep`.
- The bdat column pool `lbl_eu_804FBCB0` is this TU's `@stringBase0` ("flag"…"attach", "KEY:%d"). It stays a hand pool on purpose: its first-use order has a block (`pc_arts`, `idx`, `cast` … `icon_base`, `act_idx`) that no live retail function references (0 offset relocs). That is a dead-stripped arts-row loader between refreshCharEntry and initArtsSlotSet, and its name is not attested, so under the stripped-function policy the label stays (debt).
- `__ct__8009D604` is `new (MEM1) CtrlObjectParamWork` (100%). Item slots, party (`field_00 = 0; clear()`), the entry header base (equip -1s and stats/arts-row memsets, in one ctor body, because CMenuGameClear's equip snapshots are built by an out-of-line `init()` call so the equip type has no ctor), then `CActorParam(&mObjParam, &mSkillTable)`, the inline `CObjectParam` ctor, and `CActorParamSkillTable()` (ex-KizunagramClearChart: it returns `self` and is only called here). 0x805280E8 is named `__vt__Q22cf12CObjectParam` (JP symbols attest it).
- WriteArtsSlotIn takes the item's gem `CItemRec*` (getSlotGem result, bitfields `mSlot.hi/lo`, `mWord.mB/mD`). `CArtsParam::unk88` is the claimed slot's `CtrlObjectParamArtsState*`.
- Open:
  - **CActorParam +0x3358 tension gauge.** The block is a 0x1C record: s16 value, s16 level, u8 per-level thresholds, f32 timer, f32 scale. Today it is viewed as `CfMapItem` (advanceItemTimer/stepItemNotch/initItemNotch/MapItemStoreBytes567 in CActorParam.cpp, CfObjectImplPc), as an s16 pair (CMenuBattlePlayerState) and as `CtrlObjectParamF2F4View`. It wants one real struct with member functions; retail's CActorParam ctor initialises it field by field (stw at +0x14), so it has no ctor.
  - **RefreshAllEquipImpls.** It keeps its 100% byte-cursor walk: the natural `entries[row].equip.items[j]` form strength-reduces the same way but colours the IV differently (98.4%).
  - **`__ct__8009F8B8`** (0xB3C, entry arts-set rebuild) is still an empty stub.

## 2026-12-22 — Hub typing pass 1 (CActorParam) + first worker batch

- **CTensionGauge (CActorParam +0x3358, 0x14 bytes).** One struct (`src/kyoshin/cf/object/CTensionGauge.hpp`): s16 mValue, s16 mLevel, u8 mThresholds[5], f32 mTimer, f32 mScale. It has no ctor, because retail CActorParam's ctor zeroes the fields itself, with scale 0. Its member functions (advance/add/resetToMid/setThresholds) replace the free `CfMapItem*` helpers. `add` and `advance` now match: `add` needed `switch (level)` and `mValue += delta`. The inline `setLevel` clamps the stored member (`if (mLevel < 0)`); that is what keeps retail's run-time compare of the constant 1 and removed the `static s16 sv` hack. The CfMapItem union views, `CtrlObjectParamF2F4View` and the s16-pair cast are gone. Virtual slots 0x2F0/0x2F4 are the const/non-const `CActorParam_getTensionGauge`.
  - Closed 2026-12-23 (it was `CTensionGauge`): `ItemWorkState` (CVision +0x47EC, CfNandManager scratch) has the same layout plus a ctor (scale 1.0). CfNandManager copies it as words (u32 at +4), so it stays a separate type until that copy is typed.
  - Floor: the `*(const s16*)&mTension.mLevel` reloads in Func158/159 are the const-qualified CSE split; a plain read loses ✓.
- **CActorParam base typing.** The ctor is `(CObjectParam*, CActorParamSkillTable*)`; `CActorState(CObjectState*)`; `unk15DC` is a `CObjectParam*`. The no-op `CObjectState*` casts on `CActorState::unk4` were stripped in 10 cf TUs (code_8028130C.cpp still has one), as were 72 redundant `CBattleStateEntry*` casts on `CBattleState_findStatusEntry`. The `reinterpret_cast<CBattleState*>(this)->` calls are plain base calls: retail passes this+8.
- **monolib coli (worker A).** The handlers sit in 4-byte .data function-pointer tables, so they stay free functions with an object first parameter (floor). The shape records are folded into code_804B2FF0.hpp. The model argument is CScnItemModelNw4r. Open: retype CColiWork::field_0x4 / CColiNode::mKind to the model class.
- **CMiniMap (worker B).** MiniMapInitTable3x5/MiniMapResetGimmickTables were out-of-line member ctors; CMMMapImg was folded into CMMTex. A string literal inside an explicitly `inline` function is not pooled into the TU's @stringBase; define it non-inline and let auto-inlining inline it. `MiniMapHasGlobalData` is C++ now (callers include CMiniMap.hpp). Floor: sinit_8011C418, because the 11.0f .sdata2 constant would land after the weak IUICf RTTI name.

## 2026-12-22 — Hub typing pass 2 (CfCam vectors, CItem block, CCharVoiceMan) + worker batches

- **Data-order debt (class2 pools).** The near-miss agent's named `.sdata2` pool constants (UnkClass_8046368C, CfGimmickObject, CfSoundMan, CtrlPc; reviewed ceiling raises) restore pool order. They are not source shape. Fold each back into a literal once the definition order that emits the pool is found (see the ipa definition-order note).
- **Weak inline identity (CfCam, open).** Several retail out-of-line CfCam helpers are byte-identical to inline math members:
  - `cfCam_psAddVec3` = `ml::CVec3::add`
  - `cfCam_psScaleVec` = nw4r `VEC3::operator*=`
  - `cfCam_vecLenSq` = `VEC3LenSq`
  - `cfCam_vecLength` = `VEC3Len`
  - `copyVec3Words` = the CVec3 copy
  - `noopAnimVec3` = the empty `CVec3()` ctor
  - `writeVec3f` = `CVec3(x, y, z)`
  
  Monolib TUs (CMdlDynamics, CScnVirtualLight) call the same addresses. They are most likely weak copies of the inline library functions, emitted out of line. Writing the inline form at a CfCam call site inlines it fully (`-inline noauto` TU; nopC1C8 drops to 43%). So they stay as named helpers until the emission rule is known. Retyping `writeVec3f`/`noopAnimVec3` to `ml::CVec3*` is a cross-TU project, because other headers declare them `void*`.
- **CfCam floor.** These stay:
  - the void* extern-C decls (getFP, noopAnimVec3, writeVec3f, memset)
  - the bdat `reinterpret_cast<short*>` cell pointer
  - the `sCameraDefaults.rest` tail casts and cfCam_getColiAabbMin
  - `(const f32*)out` into ScnRes_RegPassSelect_E2E8
  
  Vector locals and params are `ml::CVec3` throughout, which took severity from 181 to 86.
- **CItem block (ITEM-01..03).** `spItemBlock` is now a real `CItemBlock*` (0x12120 bytes). The layout is attested by CfNandManager's per-table save copy:
  - the six equipment kinds as `CItemData[0xA3]` (entry idx+0x96 = party member idx)
  - the packed kinds as byte tables (records are stored at their category size)
  - the per-member kind-3 sockets, the `CItemGemOwner` table, money, flags
  
  The old "u16 slot table" holds 2-byte (equip slot+1, gem index) owners: retail clears it with two `stb`. `getKindList` returns `CItemData*`. `CItem_resolveFamilyBdat(u32, u16*, u16*)` returns `BdatFileData*`; retail reads the outs with `lhz`, so CfMapMineManager's u8 outs were wrong. ItemPurifyKessyouImpl::setup reloads the word through a const accessor `getItemCat() const` (CSE qualifier split), which replaced the volatile ItemWordCat view.
  - Floor: the `(CItemData*)((char*)list + stride*i)` walks (variable record stride), the bdat `const char*` cells, and `rollTwoCol*` `*(u8*)&rate`. `BdatValue` there costs 97.6 -> 75%.
  - Open: refreshSlots' `cdc + 0x1c` byte walk. `cd->equip.items[s]` gives the same code with r26 colouring (100 -> 63%).
- **CCharVoiceMan (VOICE-01/02).** 34 hand-expanded list appends are `addVoiceThread(node)`, a bool inline. `EnqueueFaintVoice`/`AllocChainVoiceId` keep its result, and retail's null-first branch order matches. `tail` is declared before `m`, which gives retail's m=r4/tail=r5. Tick keeps the cached-manager `appendVoiceNode`: the reloading helper grows it.
  - Open: ResetAndAppend keeps the hand form. Its retail beq-to-end layout does not come from the bool helper, even with the result discarded.
  - The `void*` entry points are now `cf::CfObjectActor*`, declared once in CCharVoiceMan.hpp (the duplicate decls in CtrlRemote/CtrlAct/CfObjectImplPc/CfObjectImplMove/CActorParam were removed).
- **Worker notes.**
  - CScn_80496B0C floor: the 4-byte-stride walking-pointer casts, and the unmangled extern-C sim helpers called cross-TU.
  - CActParamData floor: 21 retail shared-tail gotos.
  - CPartyStateWin: retail keeps implicit copy-assignment helpers out of line, which our build inlines. Not yet reproduced.
- **CfNandManager (NAND-02) findings.**
  - Two non-POD struct copies inside one inline static helper (e.g. `CActParamAnim_UnkStruct3`, which has a user ctor) push the helper out of line. Raising `inline_max_size`/`inline_max_total_size` does not help; one copy still inlines. So the `expandWorkEntry` battle block stays the `CfNandBattleParams` view.
  - Retail copies 0x34 bytes for the party snapshot. As a 0x38 struct it scores worse, so `gCfNandPartySnapshot` stays `char[0x38]`.
- **Hub typing pass 3 (EVT-01, APA-01, ITEM-04/05, CAST-01).**
  - The IActParamEvent `src` param is the owning `CActParamAnim*`: every caller passes `CActParamData::mOwner`.
  - `simGetLeafActData` returns `ml::CAttrTransform*`; its callers' `+0x48/+0xB8/+0xC4` byte offsets are `mLocalMat/mPrevPos/mPrevRot`. Retail's 5-level unrolled walk plus self tail-call is not a recursive inline. MWCC neither inlines the recursion of a plain function nor emits an `inline` definition, so the hand-unrolled body stays.
  - The CActParamAnim vtable views (Vt0C/14/18F0/E4/EC/80/E8) were real virtual calls on `this`: getAttachedAnimTime/Rate, aimAtActorPos, stepAnimFrame, solveHeadRate, calcAnimBlendWeight, syncYawToLink. Byte-identical.
  - The `requestItemLoad`/`dispatchItemLoad` "loader" view was `cf::CActorState`, which reaches `unk4` (`CObjectState`) through vtable slots +0x20 `clearStateFlags8` and +0x18 `applyStateFlags`. `testActorStatus` is `(cf::CActorState*, u32*, u32)`. Callers' `int` state-word locals became `u32` (getStateData returns `u32*`). The `long testActorStatus(void*, void*, ...)` duplicates in CtrlAct.hpp/CAIAction.hpp had been silently overloading; they were removed.
  - CTitle.hpp's `CHelpBattleObj* getCfObjectPc` duplicate was folded onto the real `cf::CfObjectPc*` decl in CfObjectObj.hpp.
  - Open: ocUnit's `player - 0x3E9C` container_of and code_8018F8D8 `FuncActorRef` (a CfObjectActor view) are assigned to the monolib worker (now on plugin/chain).
- **Ceiling raise.** code_804DEDA8 c_style_ptr_cast 16 -> 17. `spEffectNodeWork` is typed `RenderNode*`, so the 32-byte-aligned integer-to-pointer cast is the floor.
- **LEAF-03 (code_800B06A4) unresolved.** The gate reports `CScnFilterMan` ctor ✓->✗ in the landtree, while hexdiff in the main tree with the patch applied shows 100%. It is probably weak-dedup/report placement; re-check after the next checkpoint.

## 2026-12-22 rulings (hub typing pass 12)
- code_800B06A4 sort: hand-written MSL `sort<SortEntryF*>` instantiation kept as floor. Retail calls `__selection_sort` out of line here while CPartsChange inlines it; no single `stl/algorithm` shape matches both TUs (LEAF-45 findings).
- CTaskEnvironment 24.0f .sdata2 slot: retail layout requires a linker-stripped function (60/24 constants) defined before DayFraction; no name evidence (35 fns in us/eu/jp, no string) so per dead-strip policy it stays debt; SetClock ◇ remains (MONO-65 findings).
- CTimeLightGrp real-class carve is blocked on CScnVirtualLight using a real `reslist<CVirtualLightObj*>` (retail RTTI). Queued as MONO-66.

## 2026-12-22 rulings (hub typing passes 13-15)
- CTimeLightGrp carve landed with MONO-66 (CScnVirtualLight real `reslist<CVirtualLightObj*>`, `-inline off`).
- FQ: CVec3/CQuat helper family (writeVec3f/scaleVec3f/addVec3f/copyVec3f/copyVec3Words/noopAnimVec3/noopAnimQuat) are the weak ml::CVec3/CQuat members. Their retail callers CActParamAnim/CfCam/CfGameManager/CMdlDynamics/CTaskEnvironment are non-inlining TUs (CfCam alone calls the empty CVec3() ctor 44x). A flag flip alone costs -65/-51/-45/-13/-8 ✓, so each unit needs a source conversion to real objects before the rename, CActParamAnim first (it holds the kept weak copies). copyCol4 has no member identity: CCol4::operator= costs 31 ✓ tree-wide because the other TUs copy colours inline (MONO-66b findings).
- FQ: cfCam_nopCtorSlot is the out-of-line `nw4r::math::MTX34::MTX34()` copy (called by bl from CfCam, CMdlDynamics, code_804CC2B8 and passed to `__construct_array` by UnkClass_8046368C). It belongs to the same non-inlining-TU family as the CVec3 helpers. Rename it together with that conversion.
- FQ: CScnItemModelNw4r pool carve. Retail allocPool (0x8048C998) and the inlined copy in scnImN4AllocFromBuf reload +0x860 after the free-space check, but vfuncD4/D8 share the check read and reload only for the carve. Plain members, volatile, a const accessor and an inline allocPool all fail one side, so the `CScnItemModelNw4rAlloc` volatile view stays for now (POOL-01 findings).

## 2026-12-22 rulings (hub typing pass 16)

- Resolved (2026-12-22, task 67): retail extab of `__dt__804B5AD0` is a DESTROYBASE action at offset 0 naming
  `__dt__804B5A7C`, so the leading 0x14 bytes are a real base class. It is now `CColiTriTree` (name invented;
  members tris/verts/indices/tris2/indices2, methods reset/hasTriTree/setBvh, inline ctor `reset()`, out-of-line
  dtor `reset()`), and `CColiMoverState : CColiTriTree` has an inline ctor (`field_0x60 = NULL; initColiMover();`)
  and an out-of-line dtor (`initColiMover();`). `CColiMoverState sColiMoverState;` is defined in
  coli/code_804B59C8.cpp; MWCC generates the retail sinit, the 0xC chain block (`@3139`) and the object in retail
  .bss order. The BAE10 walkers/queries stay on the derived class: they call `DispatchRegCb`, `setSeenBitLst` and
  `rayBoxHitTest`, which read derived fields (0x3C..0xAC), so making them base members would need a downcast.
  US .bss split: 59C8 now ends at 0x8065F3F0 (BC9EC starts there). EU splits carry no .bss for these units and
  JP's 59C8 .bss range already spans the object, so neither changes.
- ENVLGT-01..03: CScnEnvLgtCtrl light-entry overlays folded. LgtParamCtl -> CtorCtl (+0x30), CtorElem2 -> FogGate,
  CtorElem5 -> LgtCtl; FadeEntry/LgtCmd/LgtParamEntry/LgtItem30/LgtRankRow/LgtRow50/64/WorkItem*/WorkEnt* -> one
  0x28-byte CScnEnvLgtCtrlLgtEntry header (id/flags/color|colorBits/weight/start/count/handler/entry40/sel20/sel22/
  rowBase) with derived LgtEntry30/3C (mDir) / LgtPosEntry (mPos, outer, inner) -> LgtEntry50 (attn) / LgtEntry64
  (mDir, attn, spot), one per CtorCtl sub-array (ambient/directional/point/spot). Fixed a layout bug on the way:
  FadeEntry put sel20 at +0x1C; retail reads +0x20 (scnLgtRefreshEntryFade residual is unrelated to this).
- SCNCOLI-01: scn/code_804BC9EC's handle object is now `class CScnColiHandle` (name invented) with
  `CScnColiHandle sScnHandleObj;` + `getScnHandle()`. Evidence: every caller does `bl getScnHandle` and keeps r3 for
  the following call (parseChunks/hasTriTree/reset/clrSeenBit/setSeenBit/updateMover/getOutMatrix/clearOutFlag/
  getMoverEntry/render), so they are members; the former `getScnHandle(); ScnData_FwdBC9A0();` pairs were one call
  `getScnHandle()->hasTriTree()`. The hand-written `ScnRmObj` sinit/dtor in code_804BD8E8 was the class's own
  inline ctor/dtor: MWCC emits the generated `__sinit_\code_804BC9EC_cpp`, then the weak `__dt__14CScnColiHandleFv`
  right after it (first-use emission), and puts the 0xC registration block (`@2648`) at the end of BC9EC .bss. So
  the retail TU boundary moves: BC9EC .text now ends at the dtor (US/EU 0x804C1AA8, JP 0x804BD94C), BC9EC owns the
  extra extab/extabindex entry (EU/JP), and US .bss ends at 0x8065F428. Landed with a `split:` allow (BD8E8 -> BC9EC).
  `CColiMtx` moved into CColiMoverState.hpp (shared by updateMover callers).
- Task 68 (CGXCache self-params): floor. Retail out-of-lines each inline ctor only inside that one ctor, which no
  faithful source shape reproduces short of a banned pragma. Inventing extra types with late ctors would clear 4 of
  6 self-param smells but has no retail evidence, so it is declined; the 6 stay as retail-faithful floor.
- FOGMAN-01 (2026-12-22): `CScnFogMan` has only a virtual destructor. The 4th word of `__vt__10CScnFogMan`
  (symbol size 0x10) is padding before the 16-aligned `sScnFogManFileName`, not a pure virtual: MWCC rejects
  `new` on an abstract class (error 10194), and CScn.cpp does `new (group) CScnFogMan(this)`. The invented
  `release(int) = 0` and the duplicate class in src/scn/CScn.hpp are removed; CScn.cpp uses the real header.
  Remaining data residual: our TU emits the vtable after the strings (retail puts it first), as it did before.
- FOG-01/02 (2026-12-22): the fog fade globals are real `nw4r::g3d::FogData` (0x30) in CETrailLight.hpp;
  `ScnRoot::GetFog` returns the 4-byte `Fog` handle in r3, and the retail field-by-field 0x18 copy is
  `copyFogParams(dst, fog)` (type, z ranges, color; the adjustment table is untouched). `sSceneIsActiveRoot`
  is one `bool` (retail size 1, cntlzw store in code_804C8718), declared once in the header.

## 2026-12-22 — B1-G3D (7 nw4r g3d units promoted)
- `AnmObj::Release()` is declared pure virtual. ogws and Skyward Sword declare it non-pure without defining it. Decided on compiler
  evidence: with it pure, g3d_obj emits retail's function order and `__vt__Q34nw4r3g3d6AnmObj` is no longer an undefined reference.
- `AnmObj{TexSrt,MatClr,TexPat}Node` are dead-stripped reconstructions. Names and position come from Skyward Sword's symbols; bodies follow
  our matched `AnmObjChrNode`, so the bodies themselves are not confirmed by retail bytes. The object report shows `.rodata` at 95.45%
  because it counts their type names before the linker strips them; `run.py data diff` is an exact match.
- Open: `ut::Color::operator&` / `operator|` are probably in-class inlines in `ut_Color.h`; they still sit out of line in g3d_anmclr.cpp.

## 2026-12-22 — B1-CRIWARE (4 units promoted, 2 left)
- sfh_ver2 `VER2_IsSfdHeader` 99.65% (10 register swaps) and sfd_tst `sftst_CalcSub` 99.81% (23 swaps) are each their unit's last function.
  Ruled out for IsSfdHeader: defining AnlyHdrToolVer first (wrong text order), `-inline deferred` (reverses order), a duplicated body (hack),
  `-ipa file` (18 of 149 CriWare units lose matches, 1 gains). For CalcSub: about 15,000 local order/type variants. Neither has had a compiler trace yet.
- `SfdErr` (sfd_err.h) is our name. Retail's compare-and-return shape needs an enum return. Next: use it for the other SFLIB_SetErr / SFTRN_*
  declarations; sfd_lib `fn_803C3400` shows the same idiom.

## 2026-12-22 — B1-KYOSHIN (CItemBoxInfo and CfGimmickJump promoted)
- `CItemBoxInfo::SetupDetail` matches. `recordState` and `recordValue` are declared at the top of the block, before `destination`, which keeps five loop
  locals at a high enough degree to be coloured in a later simplify pass. A "parked, order-only" colouring residual can still be a declaration-order fix.
- `getRiderAnim` in CfGimmickJump is an inferred one-line accessor. The real `CfObjectMove::getAnimTarget()` was tried as an in-class inline: CfGameManager and
  CfGimmickJump match, but CfCam loses 4 functions because retail calls it out of line there. `-inline off` and `-O4,s` are both worse for CfCam. Declaration shape still open.
- Last function open: CfGimmickLock `Refresh` 99.90% (load order of gmCurrentView/gmScene), CfGimmickElv `moveLift` 99.19%, code_8016F2E0 `reloadInRange` 99.84%
  (a volatile read matches but has no evidence, so it was not used).

## 2026-12-22 — B2-NW4R (8 units promoted, lyt_material left)
- `FileStream::Seek` is pure virtual (defined nowhere; same reasoning as `AnmObj::Release`). ogws/SS declare it non-pure, also without a definition.
- `snd_SoundArchiveLoader` is linked through `link_order_callback` in configure.py: retail linked that TU and dead-stripped all of it, so splits.txt has no range.
- `MidiSeqPlayer` is named after its file only. ogws and SS use the class the same way.
- lyt_material (78/78) is blocked at link by `lbl_eu_80669DA0`. Using 0.0f for it, or moving the helpers in-class, makes MWCC inline them into `Material(res)` and
  loses 7 functions. Skyward Sword uses `dont_inline`, which we don't allow. Open: what kept those helpers out of line in retail.

## 2026-12-22 — B2-MONOLIB (CScriptCode, code_804B06FC, CDeviceFontInfoExt promoted)
- `CColiAabb::SetMinMax` returns `this`: retail keeps r3 live to both returns, though no caller uses it. `CPlane::set` does the same.
- `convertUtf8ToUtf16` in CDeviceFontInfoExt is a single-use helper with our name (allowance recorded; retail's frame layout shows an inlined callee).
- Open: CAttrTransform `update` is order-only. With `-ipa off` the three rotation copies match and only the translation load registers are wrong.
- Open lead: if `CVec3::scale` copies through a cast `Vec*` local, as add/sub do, every register in `CPlane::getCross` matches and only the first ~14
  instructions are out of order. Not measured on the header's other users. `mpfQueryRadiusNodes` shows the same entry-schedule problem.

## 2026-12-22 — B2-KYOSHIN (CErrMes, CSysWinBuff + code_80274B20, CTimeLightGrp, CMenuItemExchange, CMenuPTGauge, pluginBtl, CHelp_LandMark promoted)
- `IFlagEvent::FlagEvent1` is pure virtual: it is never defined and absent from retail. `CfAward::processAward(int)` sits in that vtable slot, so it is
  `FlagEvent1(int, int, int)`; the two extra parameters come from the base signature, not from its own code.
- Two empty functions after CSysWinBuff's vtable thunks moved to a new TU, `code_80274B20`: MWCC emits thunks last in a TU. They could instead be the head of
  ICamControl; nothing links them to it.
- CTimeLightGrp includes `CScnVirtualLight.hpp` first because retail's RTTI order needs `reslist<CVirtualLightObj*>` complete earlier. That retail used this header is inference.
- pluginBtl: 0x805038C8..0x805039B8 is code_801862C0's string pool (US split corrected). Open: that TU still reads it through `lbl_eu_805038C8` instead of literals.
- Allowed `.data` drops in CUICfManager (512) and CUIWindowManager (336) are a measurement effect: retail's bytes and relocations still match exactly; the objects
  gained a weak `IFlagEvent` vtable that the linker strips.

## 2026-12-22 — B2-RVL (AXFXReverbStdExp, AXFXReverbStdExpDpl2, CXStreamingUncompression, GXFifo, GXFrameBuf, GXTexture promoted)
- On Wii/1.1 a load through a pointer-to-const parameter is not killed by stores through other pointers. The GX prototypes became `const` on that codegen evidence;
  reference headers disagree with each other. Older notes calling these functions scheduler or allocator walls are wrong.
- `AXFXReverbStdExpGetMemSize*` takes a non-const pointer although the ss reference header says const: 24/24 instructions against 11/24. FQ-064 is resolved without the peephole pragma.
- `CXReadUncompLH`: `offset += bit & 1u` was found by trying spellings; no reference source. `(u32)bit & 1` gives the same bytes. Kept as the plain-C form that matches.
- Texture register tables are named after Petari's GXTexture.c.
- Allowed `ban:byte_blob` +8 in GXTexture: the tables hold named register constants and are indexed by name. Retail has them in writable `.sdata`, so they cannot be `const`.

## 2026-12-22 — B3-CRIWARE (sfd_mpvf, sfd_see, adx_fs, gcci, mfci, adx_inis promoted)
- adx_inis: `adxini_SetCbSvr` is a single-use helper with our name (allowance recorded). Evidence: ADXT_Init's schedule breaks around the three SVM registrations.
- The US split gave gcci the LSC banner at 0x805183E8; it now belongs to lsc_ini, as in the JP splits. `lsc_version_string` is our name.
- mfci globals take their names and sizes from the JP symbol map, replacing one cast struct over the whole block.
- Debt: sfd_mpvf keeps two search helpers that differ only in declaration order (`sfmpvf_SearchVfrm`, `sfmpvf_SearchVfrmAdd`), both older than this batch. About 100
  single-helper forms were tried and none matches both callers.
- Open: sfd_lib matches 10/10 but cannot be linked; retail inlines `SFLIB_CheckHn` into a function that precedes it. `-ipa file` is an untested explanation.
- Open: `lsc.c` holds MFCI's banner (`lbl_eu_80518810`), the same split error as gcci. JP gives it to mfci.
- Allowed `ptr_to_int_cast` +2 in adx_fs: both request-log casts existed before as `(s32)c`; the detector only sees them now that the parameter is named `buf`.

## 2026-12-22 — jump-table gate
- hexdiff and `data diff` never compared where jump-table entries point, so a switch with wrong `case` labels counted as matched. Found by relinking.
  20 of 162 matched functions with jump tables were wrong, three of them in units already linked (CArtsInfo, CMenuBattleChain).
- `run.py jump-table-gate` now checks every matched function and runs at each checkpoint. Baseline: `docs/evidence/jump_table_baseline.json` (shrink-only).

## 2026-12-22 — B3-KYOSHIN (CMenuKizunagram, CMenuArtsSet, CTitleAHelp, CMCCrystalSupport, CMenuPlayAward, CMenuGameClear, CMenuTutorialList, CSystemWindow, CModelDisp, CTitle promoted)
- CMenuKizunagram: `Move` sent states 7..10 to the wrong handlers; labels now follow retail. Debt: helper names such as `AdvanceToState9` still use the old numbers.
- `ClearMenu_GetGlobal10` and its `.sbss` slot moved to CfHikariItemManager. This lowers unmatched `hikariTickRecord` from 85.74% to 82.60%.
- Open: CfHikariItemManager.cpp is two retail TUs. Its `.sdata2` pool restarts at 0x80668EF8, and functions from `hikariResetQuadCountsAndPublishAnchor` on use only the second pool.
- Open: COption's source looks right (relink identical), but `data diff` drops a zeroed 0x8C hole that mwld keeps where a weak vtable was stripped. Needs a tool fix.
- Lead: per-function `optimize_for_size` pragmas may mean the whole TU is `-O4,s`, as in CTitle. Try CSaveLoad, CPartyStateWin, CArtsInfo, CTagProcessor, CPassiveSkill, CQstLogList, CMCCrystalSupport.
- MFCI's version banner moved from lsc to mfci, as in the JP splits. `mfci_version_string` is our name.

## 2026-12-22 — B4-RETRY (CPlane, code_8047CA88 promoted; CVec3::scale changed)
- `CVec3::scale` copies through a `Vec*` local like `add` and `sub`. Whole-tree build: no exact function lost, three gained elsewhere (`VecMath_LerpVec`, `CollObjLerpVecPair`,
  `CETrail::updateGeom`). Six inexact functions moved slightly away. Allowance: `ban:cast_addr_alias` +1 in CVec3.hpp.
- `CPlane::getCross` is a non-const member returning by value, which its caller's code supports. `mpfQueryRadiusNodes` takes a non-const node.
- `getOrigin()` in code_8047CA88 is a single-use const accessor with our name; retail loads that pointer twice and only a mixed const read explains it.
- Declined: the CAttrTransform patch. It needs an accessor spelling found by about 270 trials plus `-ipa off`, and the natural form of that accessor breaks three matched functions.
- Open, all order-only with an exact forced trace: CfGimmickLock `Refresh`, CfGimmickElv `moveLift`, code_8016F2E0 `reloadInRange`, `VER2_IsSfdHeader`. `sftst_CalcSub` needs a graph change.
- Lead: CfObjectColl is now 78/78 but fails text order on five functions (weak accessor groups come out reversed).

## 2026-12-22 — comparison tool: zeroed holes; COption promoted
- mwld can strip a weak data object and leave its space as unrelocated zeros (COption's 0x88 copy of `__vt__10IWorkEvent`). The linked view always cut it out, so
  COption's `.data` looked 0x8C too short. `weak_dedup._retail_holes` now keeps the space when retail shows the hole and the section sizes agree exactly.
- Checked on every unit: only COption changes. What makes mwld keep the space is unknown; the `...data.0` anchor alone does not (CREvtModelMap and HBMBase have it and were cut).

## 2026-12-22 — B6-JUMPTABLES (19 wrong switches corrected, +1 function)
- Case labels in 16 units now follow retail's tables. Most mappings are confirmed by the state values the handlers write; `UpdateArtsRow`, `applyChainColorScheme`,
  `mapKindToSpawn`, `gateEventCmd` and `onConfirm` rest on the table alone. `IResInfoPc::checkLimit` had wrong size limits and now matches.
- Renamed to follow the corrected labels: `CArtsInfo::AnimStateN` and `FmtRowNN`, `CItemBoxLine::EnterStateN`, the chain T3/T4/T5/T7 colour sets.
- Open, wrong labels in functions that do not match yet: `CChain::TickChain`, `CtrlAct::handleActKind`, `CTalkWindow::Init` (blocks start at case 0, retail at 1). To check:
  `TagProcStepMessage`, `CToken::matchKeyWords`, `CDeviceFileCri::wkUpdate`.

## 2026-12-22 — comparison tool: pooled data of dead functions
- mwld drops the statics and literals of a dead function that are reached only through the pool base (`...data.0`). The linked view kept them, so db_assert, pluginCam and
  CfObjectEff looked too big. They now go when the retail object proves the bytes are absent. No verdict of a finished unit changed.

## 2026-12-22 — B5-MONOLIB (code_804DB938 + code_804DD754, CScnItemLight, CDeviceFileJobReadDvd, CScn, CScnNw4r, CWorkSystemPack, db_assert, snd_Lfo, g3d_state, lyt_material promoted)
- CWorkSystemPack, CPackItem and CArcItem are one TU: all three use one string pool at 0x80524714, and the vtable order agrees.
- `FixStr::copy`, the 3-argument constructor and `substr` take a non-const string, and `rfind` has one return. Units not used to derive it improved: `EvtSeqXorSeqBuffer` 74.85 to 99.76%,
  `LoadScript` 98.27 to 99.84%.
- Open: `CDevice::isColdStartReady` (retail loads `*it` twice with one flag test, about 20 shapes ruled out). CMdlAnmUV and CScnEffectActNw4r: retail places the two g3d `__FUNCTION__`
  strings after the weak RTTI. SOLVED 2026-12-23 with a precompiled header (see that section). CScnRootNw4r: `AttachQueued` or `AttachCamOne` is exact, not both.

## 2026-12-22 — B7-KYOSHIN (code_802B8A3C + code_802B8D4C, CVS_THREAD + code_802A3EF0, CfAward, CTaskGameEff, CCharEffect, CREvtModelPc, pluginCam, CMenuLandTelop, CMenuBattleMode promoted)
- MWCC emits a TU's vtables last in `.data`, so data that follows a vtable belongs to the next TU. That gave both new splits.
- CfPadTask passes every check but stays NonMatching: its `.sdata2` order depends on `CfPadTaskPoolHelper()`, an invented function that nothing calls.
- Open: CfObjectEff has one wrong extab byte. An inline `CfGameManager::isGlobalCamFlagSet` fixes it and breaks three matched functions.
- Lead: the CREvtModelMap/CREvtModelObj `.data` boundary should be 0x80531EF8 (as in jp); the retail-hole rule may now accept it.

## 2026-12-22 — units wrongly marked Matching
- 38 units were flagged `Matching` although code, data or size differs from retail (list below). Unit counts reported before this date were too high by that amount.
  36 went back to `NonMatching`. AXVPB and MWRTTI were fixed instead (B9): AXVPB calls the double `cos` in `AXGetLpfCoefs`, and MWRTTI has the real dead-stripped
  `__get_typeid` in place of a fake string holder.
- New.cp now has the real weak `operator new/delete` that throw `std::bad_alloc`, and so emits the weak `std::exception` RTTI other units need. Retail dead-stripped every
  function of that file, so it has no `.text` split; the linked view now treats a data-only unit's unreferenced functions as dead (it used to skip such units).
- Those operators call `malloc` and `__unexpected`, which MSL also dead-strips and our alloc.c/Gecko_ExceptionPPC.cp do not define. mwld strips before resolving and does not
  report them, so `link-gate` now follows mwld's own undefined list when that list is complete. Three names are really missing (`lbl_eu_8051C550`, `lbl_eu_80656C40`,
  `lbl_eu_80656C64`). The operator bodies are the standard library shape; retail keeps no bytes to check them against.
- The new `complete-unit-gate` fails when a unit marked `Matching` is unfinished. Its baseline holds units that differ only in
  relocation names, `.bss` alignment or padding symbols.
- Units: CriWare/src/adx/lsc/lsc_svr, CriWare/src/sofdec/sfdcore/uty/uty_tmr, CriWare/src/sofdec/sfx/sfx_set, PowerPC_EABI_Support/src/Runtime/MWRTTI, 
  RVL_SDK/src/revolution/ax/AXVPB, RVL_SDK/src/revolution/axfx/AXFXChorusExp, RVL_SDK/src/revolution/axfx/AXFXChorusExpDpl2, RVL_SDK/src/revolution/bte/stack/btm/btm_inq, 
  RVL_SDK/src/revolution/bte/stack/l2cap/l2c_link, RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_window, RVL_SDK/src/revolution/hbm/synctrl, kyoshin/CFade, kyoshin/cf/CVision, 
  kyoshin/cf/CfGimmick, kyoshin/cf/CfGimmickItem, kyoshin/cf/CfScript, kyoshin/cf/CtrlMoveNpc, kyoshin/cf/chain/CChainActorList, kyoshin/cf/voice/cvsys/CVS_THREAD_BATTLE_BEGIN, 
  kyoshin/code_800A75FC, kyoshin/menu/CMenuOption, kyoshin/menu/CMenuPTState, kyoshin/menu/CMenuQuestLog, monolib/src/core/CProc, monolib/src/device/CDeviceGX, 
  monolib/src/lib/CLibCriMoviePlay, monolib/src/lib/CLibCriStreamingPlay, monolib/src/lib/CLibHbm, monolib/src/lib/CLibLayout, monolib/src/lib/UnkClass_80460308, 
  monolib/src/scn/CMdlAnmEye, monolib/src/scn/CMdlMouth, monolib/src/scn/CScnFogMan, monolib/src/scn/CScnLightMan, monolib/src/work/CProcess, monolib/src/work/CWorkSystemCache, 
  nw4r/src/math/math_triangular, nw4r/src/snd/snd_SoundPlayer

## 2026-12-22 — B8-KYOSHIN
- CfObjectImplTbox: tickState0/tickState1 match in code but use the constants in the wrong `.sdata2` order (retail puts the opening effect's before tickState0's 0.001f). tickState1
  only counted before through a fake `extern "C" lbl_eu_806689E8`. The retail order says `spawnOpenEffect` (our name) was an earlier function that was inlined and dead-stripped.
- code_802B371C (split from CfHikariItemManager): only `hikariEmitSparkle` is left, a register-order residual. CfHikariItemManager: only `cbRenderBefore`.
- `hikariScale/hikariAdd/hikariDistSq` are our names for one extra inline level that retail's registers require.
- `CCharVoiceMan_Tick`, `Tok_ParseFile` and `reloadOccFrustums`: register-numbering residuals; what was ruled out is in the batch notes (`docs/handoff/lanes-2026-12-22/B8-NOTES.md`).

## 2026-12-22 — B9-FALSEFLAGS
- 14 of the units that lost or doubted their `Matching` flag are finished properly: CFade, CMenuQuestLog, CMenuOption, AXCL, bte_main, hbm lyt_window, math_triangular,
  CDeviceGX, CLibHbm, CWorkSystemCache, snd_SoundPlayer, snd_SoundSystem, uty_tmr, CScnFogMan. Byte blobs, a fake jump table and absorb pads are gone.
- `reinitSlots` (CVS_THREAD_BATTLE_BEGIN) was recorded as FULL_MATCH but is a stub (0x20 of 0x424 bytes); the registry now says so.
- code_800A75FC: all code and extab match. Its `.sdata2` has one conversion constant nothing uses; check whether mwld drops an unreferenced `@N`, and if so teach the linked view.
- monolib/scn `.sdata` order: retail puts the `__FUNCTION__` string "ref" after pointers and RTTI, ours first (CMdlAnmEye, CMdlMouth and most scn units). Compiling the headers as a
  precompiled header gives retail's order; SOLVED 2026-12-23, see that section (the `$N` ids are our own, not retail's).
- CtrlMoveNpc: retail's string order suggests a stripped function that calls `isNpcRowUsable`; its name is not attested, so it was not added.
- What was tried on the units left (CScnLightMan, CLibLayout, btm_inq, CfGimmickItem, lsc_svr, synctrl, sfx_set, AXFXChorusExp, l2c_link): `docs/handoff/lanes-2026-12-22/B9-NOTES.md`.

## 2026-12-22 — B10 (first part)
- code_800A75FC is finished: mwld drops an unreferenced `@N` constant (shown with a micro-link), and the linked view now does the same when retail lacks the bytes.
- `ml::FixStr::rfind` names the end of its walk, and `CPathUtil::removeExt` is a template that CfScript::LoadScript calls. Leads with it: `CfRes_stripExtension` (18 -> 9 register
  swaps) and `Tok_ParseFile` (19 -> 10) through `removeExt`.
- CScnItemPool uses the real `reslist` members and `std::find`; its `-inline noauto` flag became `dont_inline`, because retail emits each member right after its first caller.
- The template form of `removeExt` is supported by retail: it keeps one weak `"."` per FixStr size (32 and 128), and CWorkSystemPack's reference resolves to the 32-byte copy in
  another unit. The two string symbols carry the template spelling now; before, the 128 copy was a hand-made `sExtensionSeparator`.

## 2026-12-22 — B11-KYOSHIN1
- Finished: CMenuZeal, CMenuVision, CMenuKizunaTalk, code_8025FB10 and the new code_802618D8 split from it, CMenuUpdate, CSkipTimer, CfObjectMap, CMenuBattleEnd, code_80272AD8.
- The split of code_8025FB10 at US 0x80263B68 rests on the `.sdata2` pool restarting 8-aligned at 0x806688C0; the old file forced both pools into one hand-made struct.
- Weak evidence, kept because it matches: CSkipTimer's `hour`/`minute` locals (only sign is the larger JP body) and `setMessage` in code_802618D8 (our name; retail tests the pointer twice).
- OPEN BUG: CREvtEffect `updateEffects` has two inverted frame-delta tests (`< 0.001f`, retail `>=`), marked FIXME. Correcting them gives 90.6% but makes the function 8 bytes too long, so the
  unit's extab stops matching and the land gate refuses it (there is no extab allowance, and none was added). Fix them together with the rest, which looks like the IR optimizer being off in
  retail; no trigger is attested. The type cleanup from the same patch landed. CfCamEvent `frameDriver` used ray mask 0x04000000 where retail has 0x00040000 (now 93.3%).
- CMenuLvUp `create`/`registerAction` also look IRO-off. `data diff` passed CMenuKizunaTalk while `sKizunaBdatTable` was undefined; only the link gate noticed. Notes: `docs/handoff/lanes-2026-12-22/B11-NOTES.md`.

## 2026-12-22 — B10 (second part)
- Finished: CToken (`matchKeyWords` written from scratch), CScnItemId, code_8049431C, CScnBloom, CScnBloomBase, CScnBloomView, CETrailLight.
- `CDeviceFont::getFontInfo` takes one argument; the layout callers "passed" only what `mLayout->GetRootPane()` had left in r4.
- `CPathUtil::getNoPathExtName` returns the FixStr by value. The strtold function "strtod" at US 0x802C66AC is `atof` (one argument, its only caller is CToken).
- Guessed names in CToken: the `ETokenType` constants and the inline `getFormatWord` (retail shows an inlined bool helper).
- CDeviceFont: all code matches; its `.sdata2` starts with both int-to-float constants, so a stripped earlier function used them. Its name is not attested and it was not added.
- HELD, 006 CScnVirtualLight (89/89, data and extab match): it needs hand-mangled `extern "C"` names for CVec3/CCol4 members, which the faithful gate counts. The way in is out-of-line
  members of the real classes. Patches: `docs/handoff/lanes-2026-12-22/B10-held-006/`; everything else tried: `B10-NOTES.md` there.

## 2026-12-22 — kyoshin and monolib are built with Wii/1.3
- Difference found: with an inline-asm store (`psq_st`) in the function, 1.3 turns the IR optimizer off in some cases where 1.1 leaves it on (every loop in a standalone test; read-only asm
  such as VEC3LenSq keeps it on). The exact trigger is not decoded: 1.3 also keeps the optimizer on for 31 matched functions with asm stores, and retail agrees with it there.
- Evidence: of 48 matched functions with an asm store where optimizer on and off give different code, 1.1 reproduces retail in 34 and 1.3 in 42 (44 with the source fixes below).
  CREvtEffect updateEffects, CFloorMap (5), ScalePaneWorldPos, SweepSphereBound, hikariEmitGradQuad and EffFxApplySceneMatrix need no steering on 1.3.
- Four of the five game functions that matched only on 1.1 match on 1.3 with plainer source: testMoveProximity (CVec3 operator-), hikariSpawnSlot (one `slot` local, exact on 1.3 only),
  AdvanceColor10 (no local), EffFxAccumToneVec (plain s16 to f32 conversions).
- CMenuTitle `sStateFuncs` was declared const; 1.3 puts it in .rodata, retail has .data. It was the only const member-function table in the tree; const dropped.
- Exception: CSchedAnimItem stays on 1.1 for InitPosDir. Retail kept the optimizer on (conversion slots 8/16/24); 1.3 gives 8/8/8. Operators, pointer locals and value locals ruled out.
- Still open on every version: TestCappedSphere, TestPartnerRows, setDist, advanceLodAnim. ALIGN(4) is still needed by the EffectNode and code_804BC9EC functions.
- Retried on 1.3, no gain: code_804A7878 TestSphereOverlap/TestCappedSphere/TestPartnerRows/TestSphereCone with `ml::CVec3` operators (6 or more instructions too long, so these are
  nw4r VEC3s), raw VEC3Sub, or the length taken first; ColiTestQueryRadius with VEC3LenSq (8 -> 10 lines); setDist with the matrix passed directly (still 2 lines).
- RVL_SDK stays on 1.1 (GXTransform __GXSetProjection is lost on 1.3). 1.5 and later break CFloorMap.
- An unguarded counted loop is not proof of IRO off: retail has many in IRO-on functions.

## 2026-12-23 — batch 12 leftovers
Full ruled-out lists: `docs/handoff/lanes-2026-12-22/B12-NOTES.md`.
- CChainActorList RebuildLinks (3 register lines), CfGimmick CfGimmick_PostGimmickName (register only), CVision setupVisionEngagement (register only): the oracle reports colouring order only.
- CLibCriStreamingPlay wkUpdate: `lfs f30` (0.0f) scheduled early in the loop preheader. CVision matchVisionModelCallback: 0.0 load and compare scheduled late.
- CPartyStateWin: BuildRectQuad, PushRingRecord, StateEquipDisplay open. OpenWindow uses `dont_inline` (retail calls its small helpers out of line).
- CfGameManager: retail's last 0x10 .data bytes are a base list for a class derived from IActParamEvent that our source lacks.
- An `aligned(8)` on any object also turns the IR optimizer off. Other files still contain `aligned(`; check them on Wii/1.3 without it.

## 2026-12-23 — precompiled nw4r g3d header
- Retail built game units with a precompiled header. MWCC writes a `__FUNCTION__` string from a normally included header before the unit's own
  data, but one from a `.mch` after its data and RTTI, next to the class-name string. All ten monolib units with these strings fit the second pattern.
- The earlier objection was circular: the `__FUNCTION__$N` ids in symbols.txt were copied from our own objects (73d1e716c).
- `include/nw4r_g3d.pch++` (name is ours) is included first by 13 units. Strings come out in reverse parse order, so retail parsed ResDic, ResNode,
  ResMdl, ResTev, ResMat. The const-first `ref()` workaround in g3d_rescommon.h is gone.
- A precompiled header may not define a non-inline static function, so the RVL_SDK header helpers are now `static inline`.
- A scratch sweep of all 521 game units: 503 unchanged. Not included: CfSoundMan (its unnamed-namespace NonCopyable would be named after the
  header) and units where it changes nothing.
- CMdlDynamics, CScn_80496B0C and CScnItemAnim now include it too. Their hand-written "ref", "Object not valid" and file-name strings are gone.
  `ResAnmChr` moved to `g3d_resanmchr_ac.h` with its check on line 39 and is parsed before ResNode, so the order is ResDic, ResAnmChr, ResNode,
  ResMdl, ResTev, ResMat.
- CMdlDynamics keeps `-ipa off`, which emits the data of header inlines the unit never calls. mwld drops that data (micro-links: unused
  `__FUNCTION__` strings, `static const` tables, weak vtables, RTTI and literals), so `weak_dedup.py` now drops it too.
- `CScnNode80496B0C::mResAnm` is a `ResAnmChr` by value, not a u32 id: retail's CrossfadeStep copies it with no alignment check.
- The node returns its animation by value (`GetResAnm()`), which gives retail's `subf` operand order in `CScn80496B0C::IsComplete` and
  `ChildIdsDiffer`. The resource `operator==` itself stays by reference: by value breaks `DrawResMdlLoop` in g3d_draw.cpp.
- CrossfadeStep phase 2 bound to the wrong child when the first child had no node. Fixed. Remaining diff (96.6%): retail reloads the head node for the
  item argument and gives the phase-1 ResAnmChr a lower stack slot. Ruled out: by-value argument, phase 1 as one inline helper.

## Compiler version and flag checks that came back negative (measured 2026-12-21)
Kept from the deleted `docs/COMPILER_VERSION_FLAG_AUDIT.md`. Library units only: its kyoshin/monolib results predate the move to Wii/1.3.
Counts are from that day's source. Don't change these without new evidence.
- `uusb_ppc.c`: every retail function starts on a multiple of 16, so `-func_align 4` is wrong. Wii/1.1 matched 7/11, GC/3.0a5.2 5/11.
- bte GC pins (`bta_dm_act`, `bta_dm_pm`, `btm_acl`, `btm_inq`, `btm_sec`, `btu_hcif`, `l2c_link`, `l2c_main`, `l2c_utils`, `sdp_db`,
  `sdp_main`): the pin was best or equal in each; Wii/1.x lost 2-19 functions. `gki_buffer.c` keeps `-func_align 16`.
- `WPAD.c` needs Wii/1.0a (68/77, 66/77 under Wii/1.1). `KPAD.c` scored the same under every Wii version.
- nw4r: GC/3.0a5.2 was best in every incomplete unit swept; Wii/1.x lost 1-9 functions.
- libmwsfdwii: Wii/1.1 was best or tied in the 21 incomplete units swept. `cftyp422_ppc.c` was 0/2 under every version, so it needs source work.
- `WUD.c`: leave the unit at `-O4,p`; its `optimize_for_size` regions are intentional (`MWCC_CASES.md`).

## 2026-12-23 — multi-agent round 1 (w1, w2, w4)
- Finished: code_804B2FF0, CfObjectMove, CfObjectImplWalker, CfObjectActor, inflate (UnkClass_80460C34) and inftrees, code_804D854C (fog) and code_804D8B28,
  ScheduleList, CMdlMaterial, CDevice. inflate and the fog unit were each two retail TUs; the fog cut point is inferred.
- `CfObject::isKind(mask)` (`bool` from `unk64 & mask`) gives retail's double `cntlzw`; CBattleManager and CfObjectModel still use the intrinsics.
- `ItemWorkState` was `CTensionGauge`. Collision handlers end by calling their record type's Expand function; hand-inlined copies of it blocked nine functions.
- Weakest spellings, to revisit: `(int)targetId == 0` in the Walker (retail repeats the test), `f32 sign = -1.0f` in buildRayTriCb/C2, `lerpFog`.
- CDeviceFont is blocked only by `.sdata2`: a stripped function (JP func_80452A5C) used the two int-to-float constants first.
- w6 (CriWare sfd): sfd_tim finished. The single-use helpers in sfd_mpv.c have guessed names; retail re-forms the same pointers inside the callers, which separate
  function bodies explain. Rename leads from the JP map: fn_803C99C8 = sfmpv_SetStartTtu, lbl_eu_8051C4E0 = SFD_tr_ad_adxt.
- w3 (kyoshin): code_800AA008, CREvtEffect, CMapSel finished. checkArtsFull and mkCrystalBuildWin have the exact size but do not match yet. Leads: CQstLogList and
  code_80228DE4 look like one TU; CPartyStateWin mixes size- and speed-optimised code. `CMsgParam::enqueue` copies an uninitialised entry.
- w5 (kyoshin rewrites): RTTI names are emitted in reverse class declaration order, so header order fixes .rodata/.sdata (8 functions in CMenuArtsSelect). Close:
  handleConfirm, Move, updateSlotStates, updatePageMode, refreshPaneTextures (98.9-99.8%). Leads: CUIWindowManager is two TUs (US .text 0x8013FC48-0x80141E90 is a
  separate CFlagBuffer file); CSuddenCommu sinit_801BC86C is the initialiser of a 14-entry member-function table; CfGameManager func_80080888 is
  `CfObjectMove* (u16, u32)`. CQuat operator bodies and several names are reconstructions.
- w4 round 2 (monolib): CWorkThread (with CWorkThreadSystem merged in) and CDesktop finished. CGXCache landed WITHOUT the delivered `#pragma dont_inline` around its
  constructor: with the default `-ipa file` retail's constructor calls appear without any pragma, so `-ipa off` is probably wrong for the file. Open question: why
  dispatchCmdGX, getCmdPayload and findRingEntry stay out of line in the setters. Answering it should drop the flag and regain __ct__CRect16, __ct__CMat44 and
  __ct__CGXBlendParam. WPAD is 77/77 but blocked by the FAKE_ALIGNMENT array and __wpadBssPin before __rvl_wpadcb.
- w2 round 2 (CtrlAct/actor), Wii/1.3 findings: `f(a + b)` with a const reference parameter schedules differently from `f(&(a + b))`; `if (x)` on a float gives
  `fcmpu x,0`, every written comparison gives `fcmpu 0,x`; const on pointer parameters decides load order. Leads: CfObject_getPosSample should return ml::CMat34*;
  tickTargetAct wants reference-taking wrappers around the segment queries. Walker sweepMoveEffects keeps `(int)targetId == 0`: no evidence for a better form.
- w6 round 2 (CriWare): sfx_cnv and sfx_zmv finished. Close: sfmpv_DecodeFrm (3), sfmpv_DecodePicAtr (5), lsc_StatWait (1, retail loads the constant 1 twice),
  adxsjd_decode_prep (4). mwsfcre_CreateSfd has the right length and instructions, registers only. SFD_Create's definition in sfd_ply.c is still untyped.
- w1 round 2 (coli): code_804BAE10 finished. sColiVisitedIds is ALIGN(32) (retail address 0x8065CFA0, and exactly its four users show the IR optimizer off).
  Open: `f32 sign = -1.0f` in buildRayTriCb/C2, ClassifyEntries (one `mr`), makeObbPlanes, resolveHitBwd. The .bss move from code_804BC9EC is recorded for US only.
- Decision 2026-12-23: accepted inline asm `OSSetGQR5` (monolib/coli/code_804B59C8.hpp), taken by the lander under the user's delegated decisions. It is one
  instruction, retail executes it, and leaving it out reads the packed normals at the wrong scale. To undo it, revert that commit alone. Next user: scn/code_8047D2AC.
- w3 round 2 (kyoshin): CQstLogList (with code_80228DE4 merged in), CMenuLvUp, CSaveLoad, CKizunaTalkList finished. CQstLogInfo 25/26 and CMCCrystalInfo 32/33 differ
  in registers only. Two extern "C" sprintf declarations (CCol6System.hpp, CModelDispEquip.hpp) still lack the nothrow mark. CItemData::IsKind9State2 duplicates
  IsSkillItem in CItemBoxGrid.cpp. SYSMES_ROW_57/58 are placeholder names.
- w4 round 3: CGXCache question above is answered: dispatchCmdGX, getCmdPayload and findRingEntry are a separate TU (CStateCacheMsg.cpp, name ours), so `-ipa off`
  is gone and the three constructors match. A large constructor exhausts the inliner, so retail calls even empty constructors after it. CViewRoot 18/21: setCurrent and
  invalidCurrent use the real reslist and are 4 bytes off. CSplitFrame's last two differ in 6 registers. CException wkStandbyLogin is still open (operator= stays a call).
- w6 round 3: ADXSTM_Create and ADXSJD_ExecServer both need retail's missing loop strength reduction; `-opt nostrength` over the library loses 56 functions, so the
  cause is per TU and unknown (an aligned object would do it, but nothing supports one). ADXSJD_ExecServer went 34 -> 44 instructions off with the typed loop.
  mps_lib MPS_Init: retail keeps two dead branches of an inlined init helper. MWSFD_CnvFrmInfToSfx: try GetZfrmRange in its own TU. Left untyped: adx_tlk, adx_tsvr,
  adx_fs, lsc, lsc_svr and mwstm still declare ADXSTM/ADXSJD functions with void*. SKG_GenerateKey is two static copies that differ in retail.
- w5 round 2: CfCamEvent_1 runs with default flags. classId is auto-inlined there but called in retail, so releaseMappedSlot and releaseThenFire are open again.
  Ruled out: noinline (hack), the old `-inline noauto` (setupFollowCam, stepShake and updateFrame get worse), returns per case, slot set in a default case.
  Best lead: noopAnimVec3 is very likely the out-of-line ml::CVec3 constructor (about ten units, needs one owner).
- Report data score after b9e0e969a: 56.82 -> 56.35 is scoring, not lost bytes. True symbol sizes turn alignment bytes into gap_* objects in the retail object, and a
  data section scores all or nothing. Do not pad the sizes back.
- CUIWindowManager stays NonMatching although every function matches and it links: complete-unit-gate still reports .data and .rodata. (1) our object carries the weak
  `__vt__Q22cf10IFlagEvent`; retail's copy (probably in CUICfManager) has no such name in symbols.txt. (2) linked_view drops the unused base-class RTTI records but does not
  re-apply the alignment of the records after them, so .rodata comes out 4 bytes off. Fix the name first, then the tool, on its own.
- w1 round 3: CastRayAabb and SweepSegmentAabb match if ml::math::abs takes `const float&`, but EffFxApplySceneMatrix, which passes expressions, then loses its match: find a
  signature or overload that fits both. findWalkRoute's target stays const void* until kyoshin's CVoicePos is typed as CVec3. Accepted: ColiYaw as a shared inline
  (three call sites, two units). Traverse*, ProcessBoxTree, clipTri6Plane, resolveHitBwd and makeObbPlanes had two rounds without new information.
- w3 round 3: retail's precompiled headers also cover monolib (monolib.pch++, name and contents are guesses): CView's inlines in the -O4,s unit CPartyStateWin have the -O4,p shape.
  Adding CView.hpp to nw4r_g3d.pch++ instead costs CTaskREvtSequence two functions. Unsure spellings: CScnItemAnim::getChrNum (register evidence only), setMsgFlag4, CPnt16(int, int).
  Leads: const on the other EvtSeq*Bind parameters; CfScript needs only its extab; writeVec3f and its siblings look like ml::CVec3/CMat33 members (nine units, one owner, together
  with w5's noopAnimVec3).
- w4 round 4: CDeviceFile::readCommonArchiveFile's first argument is a destination buffer, kept as u32 with one cast because void* touches about 25 callers: worth one change of its own.
  CDeviceFile::createReadJob is a dead-stripped reconstruction (string-pool order). Unsure spellings: registerHandle/addHandle and removeHandle/destroyHandle levels, the fallthrough in
  CFileHandle::destroy, CLight's rotate(). CDeviceFileCri still has its own CFileHandle view. Left on registers: CLibLayout::layoutAllocCallback (12), CFileHandle::destroy (6),
  CDeviceFontLayer::measureTextWidth (13) and drawTextGrid (51).
- w2 round 3: BDAT columns are left-justified in the returned word, so `(u8)word` / `(u16)word` reads the wrong end; use BdatValue. Fixed in CtrlObjectParam and CfObjectEne.
  Same narrowing still in CfMapEffectManager (10), CfMapMineManager (10), CfMapItemManager (4), CfCamEvent_1 (3): not checked against retail yet.
  code_800A34C8 (heap block list) is its own TU; its class still has the historical CtrlObjectParamArtsList name. CtrlObjectParamArtsState is a packed union: retail copies a
  pair with one halfword at an odd stride. Unsure spellings: two stripped prints in scanRows, static updateWeaponPower/raiseArtsLevelIfDue taking self, and in functions still open the
  `if (count < val)` guard in rampArtsLevel (kept only because it scores better), `2 < diff` ranges, and the lvColumn local in the enemy setup.
- w6 round 4 (CriWare): `-ipa file` is set per unit on adx_tlk, lsc, mwsfdsl, mwsfdply and sfd_pl2, each because retail inlines a function it defines after the caller. It may be a
  library-wide flag: cri_cvfs improves slightly under it. Variable names follow the JP symbol map. mwsfdset keeps aligned(8) on its message struct from before: it keeps mwPlyGetTime
  matching, and what turned the optimizer off in retail is unknown. Bodies of dead functions in adx_tlk/adx_tlk2 are guesses named by their own error texts. eu config edited, not built.

## 2026-12-23: w5 round 3 (CfCam, CfCamEvent_1, CUIWindowManager)

- **CfCam has no file-wide inlining switch.** Retail expands inline functions inside CfCam's own code (nw4r FSqrt in
  cfCam_xzLength, `operator=` in setPos, the rotations in cfCam_buildDirFrame, FixStr in cfCam_reloadDefaults) and calls the
  CVec3/CMat34 members elsewhere. `-inline off` would break 52 matching functions. No flag, no region, and the out-of-line
  members keep their present names. The proposed member for each name is in the round 3 notes; calls are all-or-none per
  function, which looks like an inline budget running out.
- **weak_dedup re-pads every object behind a cut** at its own alignment. Five sections changed; CTaskREvtSequence `.data` went
  from 532 to 540 differing bytes (it did not match before either).
- Spellings kept because they match, not because retail proves them: `range` in CfCamFollow::frameUpdate, `shortBlend` in
  blendCamHistory, `row` declared at the top of correctCamGround.
- Open in CfCam: frameDriver (branchless ring index), selectCamTarget (r30/r31), __sinit (shake table base), selectDistance,
  quatSlerp, scaleClamp, nop2194. spawnMaskedObject and CamEvtProgramEventCam look IRO-off in retail; trigger unknown.

## 2026-12-23: w1 round 4 (LOD, collision)

- Behaviour fixes read off retail, not run in-game: CColiNode::ResolveMove (flag tests, z translation, neighbour walks), the LOD spring
  loop's overrun and wrong axis, updateSubViewFrame (was an empty stub).
- `ml::math::abs(const float&)` is the one signature; EffFxMtxIsIdentity uses `(f32)ml::math::fabs` because the reference form
  loses EffFxApplySceneMatrix.
- `aligned(8)` on sLodLinkSentinel and LodMemCachedScale had switched the frontend optimizer off in every function using them. Dropped;
  rebuildFromSharedBuffer goes 93.2% -> 91.3%, already unmatched.
- Guessed names: CColiAabb::SetEmpty, clampComponents, setRotationBetween, CColiManCall::Start.
- Open: ResolveMove (16 registers), LOD batches 0/1/2 (saved-register numbering), updateSubViewFrame (98.2%).

## 2026-12-23: w2 round 4 (CPartsChange split, map managers, CItem)

- The old CPartsChange range is three translation units: CPartsChange, CfSpawnPose, CPartsChangeMan. Float literals and `@stringBase0` are
  duplicated and every data section has 8-aligned padding at the same two places.
- CfMapEffectManager has a private IObjectInfo base: the destructor record destroys an IObjectInfo at +0 while the RTTI lists no base, and MWCC
  leaves only non-public bases out of that list.
- CPartsChangeMan keeps `-inline noauto` (53 instead of 59 matches without it). DispatchChangeRecord and ResolveActorEntry inline nothing in
  retail; an exceeded inline budget is the next thing to test.
- Kept because they match, not proven natural: CfMapItem::clear() and collectItems store order, the refreshSlots cursor walk, the
  rampArtsLevel guard.

## 2026-12-23: w6 round 5 (CriWare: svm, adx_mwii, ax_rna, cri_cvfs, mpv_bdec)

- `-ipa file` is a per-unit choice in CriWare. Matched sofdec functions keep a `bl` to small functions defined later in the same file, which
  the flag would inline, so it is not the library's setting. Units that need it: adx_tlk, lsc, mwsfdply, mwsfdsl, sfd_pl2, ax_rna.
- Our own `aligned(N)`/`section(...)` attributes had switched the IR optimizer off in the functions using those objects. Removed in ax_rna,
  adx_inis, adx_fs, adx_mwii, mpv_vlc and mpv_bdec. mwsfdset keeps one on its message struct: no retail cause found.
- `volatile` on eleven adx_mwii/svm flags: threads share them and retail reloads them or keeps their stores in order.
- mpv_hdec copied the default quantizer matrix from the address of the pointer table; fixed from retail.
- `adxm_cur_prio` was our name for `adxm_main_thread_def_prio`; in JP it names another object. Never rename it with the global tool.
- Guessed: AXRNA_GetPlaySw, AXRNA_GetTransSw, AXRNA_SetSrcType, AXRNA_SetAdjSfreqFlag, `axrna_mes`, axrna_sfreq, axrna_chunk_pool.
- Open: AXRNA_SetPlaySw, criware_8039A8E0, cvFsOpen/cvFsGetFileSize/cvFsAddDev, MPVBDEC_Init (register order), mpv_vlc table builders.

## 2026-12-23: w10 round 1 (game manager, action params, save, plugins)

- CfGameManager uses real string literals instead of a pool label with offsets. Ten functions have retail's code with the pool 0x14 lower;
  eight of them were full matches before (allowed in the gate). Cause: retail emits the RTTI names of cf::CfObjectImpl and IActParamEvent in
  this unit, ours emits CScheduleChild's. Next round.
- gmLandmarkMapId and gmNpcLandmark are link-dead in retail and rebuilt from their string-pool slots only; names and bodies are guesses.
- Behaviour read off retail, not run in-game: save header dates and play time, NAND event queue ends and image sizes, several game and pause
  flag masks, setEneBtlState, getUnitObject.
- Kept because they match, not proven natural: the goto dispatch in walkParamType9/walkParamRecords, `const CActParamDataSub& sub`,
  `f32 z` before `angle` and `Vec offset` in func_8008064C, `right`/`left` in fillPcSpawnRecord.

## 2026-12-23: real vector members in the game code; item model recursion (batch B2)

- The vector/quaternion/matrix helpers that kyoshin called through made-up free functions are the out-of-line copies
  of `ml::CVec3`, `ml::CQuat`, `ml::CMat33`, `ml::CCol4` and `ml::math` members. Renamed in all regions. Evidence: same
  body, and MWCC emits the weak copy at retail's place. Weaker (body and call sites only): `CVec3::operator+=`,
  `operator*(float)`, the copy constructor, `ml::math::sqrt`.
- Units where MWCC expands the member and retail calls it still call it by symbol name, declared once in
  `monolib/math/MathCalls.hpp`. Open question: why retail kept those calls (probably the inline budget).
- `CQuat::setFromTo` and `setAxisAngle` are one pair for both CActParamAnim and CMdlLook. Names ours.
- `CScnItemModel`: about 20 members were recursion unrolled by hand and `-ipa off` hid it. Written as recursion, the
  default flags expand them to retail's depth. Any unit with hand-unrolled chains and `-ipa off` is a candidate.
- `l2c_link` builds with GC/3.0a3.4 like four other bte units.
- `setRotY` loses its mark in CTaskEnvironment: the code is equal, the literal pool order of that unit is not retail's yet.
- CTaskEnvironment: code complete, not promotable. A dropped function probably stood before BuildLights; not attested, so
  not reconstructed.
- **Debt made visible, not new:** the renames raise the `premangled` counters by 436 (362 in CfCam, 42 in CMdlDynamics).
  The same calls were there before under invented names, which the counter does not see. Allowed on that ground. They are
  still a workaround: the original used the members. Finding why retail kept them out of line removes all of them.
- `sdata2-prefix` of CfMapItemManager may drop: the old constant order came from a hand-hoisted local (`kB8 = 3600.0f`)
  in a function that does not match. Retail has 3600.0 before 100.0 there; open.
- Checkpoint exception for this batch: `sdata2-prefix` reported three drops, accepted. CfGameManager and CScnVirtualLight are
  false alarms: the extra constant is used only by weak copies the linker drops (the linked view excludes it), but the
  ratchet reads the raw object. CfMapItemManager is the real swap described above. TODO: measure the ratchet on the linked view.

## 2026-12-23: w3 round 4 (event sequence, error window, party state)

- CUIErrMesWin is two source files in retail, cut at us 0x802B7BB8: the weak template members and thunks that end a unit
  sit there. The name CErrMesSub.cpp is a guess from the class.
- CTaskREvent owns the subtitle table and the data after it; its shuffle, event and table names are written out.
- `math_capsule.h` is separate from `math_geometry.h`: in the latter it renumbers names and costs snd_SoundPlayer two marks.
- Guessed names: EvtClockKey, ml::CCapsule, CGimmickGlobal::pushRefreshValue/updateGimmicks/releaseAll.
- `anyFlag(const u32&, u32)` in CTaskREvent matches ten flag tests; not proven natural.
- CREvtLight::setResource takes `(void*, const EvtSeqLightBind*)`: w4's buffer type and w3's const together.

## 2026-12-23: w8 round 1 (CCol6System, item boxes, crystal, kizunagram, code_80135FDC)

- The us/eu splits gave the end of CCol6System's .data and .sdata2 to the wrong file; CTaskREvent owns it (sCTaskREventSubtitleTable).
- CKizunagram's two paired-single copies are nw4r VEC3Add and VEC3Scale emitted out of line by the compiler.
- code_80135FDC: name tables are initializers of local arrays, not globals; the whole .rodata still matches.
- Guessed names: ReplaceLineMarks, placeCursor, showCursor, openJoinBanner, finishRewards, SetPage, CopySlot, CMCCrystalProb fields.
- Kept because they match, not proven natural: `a += -0x6F` in the relate functions, the own-page pointer in SetPage, `last` in
  SetMapAllBits, `diagonal` in RevealMinimapArea.
- Open: TickRise, placeKizMarker (float registers), buildTabEntries (one register), CMakeCrystalWin and CMCCrystalInfo OnFileEvent.

## 2026-12-23: views, effect and scene file splits (w9 round 1); battle menus (w7 round 1)

- File cuts from repeated .sdata2 constants (a file never stores one twice): code_804F0258 is six files, code_804BD8E8
  and code_804C8718 two each. File names are inferred. `-ipa off` and `-inline noauto` were not needed after the cuts.
- CView::getScreenFramePos keeps one `const_cast`: retail reads mParent twice in getParentView, and only a const caller matches.
- `CMat44::operator*` goes through a static `multiply` (retail needs one more inline level); name inferred.
- Function-local statics replace five globals and their guard bytes in code_804F3988.
- Retail has the nw4r accessor asserts in `g3d_res*_ac.h`; those headers now exist, hand-made copies are removed.
- `CMcaFile::getResFile()` is a reconstructed dead-stripped member (evidence: that unit owns the first copy of the ResFile
  assert strings with no surviving user). Name guessed.
- `getUnk80664658()->findPosByRow` in CMenuSymbolMark uses w3's `ml::CVec3` type.
- Open: CMenuEnemyState::Move, CMenuBattlePlayerState::Move (constant colours; lead `hpRatio = 0.0f`), two CMenuSymbolMark
  functions; EffRoot_AddSchedReq; CView::updateMsg; code_804BE62C ground-height reset steps.
- w2 round 5: CActorParam `testActorStatus` is `||` lists of calls to itself and returns bool. CtrlMovePC planner conditions
  and flag masks corrected from retail's branches. CfMapItemManager `tickRespawn` is an ordinary member (its spare copy is
  dead-stripped), which restores retail's constant order there. CItem name buffers and lengths are function-local statics.
- CCharEffect has a private `IObjectInfo` base: consistent with the RTTI, not proven. `ensureTask` is a guessed name.

## 2026-12-23: CfCam with real members, CMdlDynamics, virtual lights, move controllers, chain attack

- **CfCam `#pragma dont_inline` region (approved by the user, this file only).** Retail keeps every ml:: member call out of
  line from cfCam_initCamConsts to the end of the file, also in two-instruction functions. The inline budget, the command-line
  flags and about 1,090 other pragma names do not reproduce that; one on/reset pair does. CfGameManager shows the same single
  block. The exact pragma and its limits are inferred, not proven. Any other file needs its own evidence.
  The faithful baseline of CfCam goes 0 -> 2 for the two pragma lines (reviewed exception).
- The 32 `aligned(4)` attributes on CfCam's tuning floats were wrong: they switched the expression optimiser off. One stays
  (cfCamVar_0p4f), because nop07C0 needs the optimiser off; which operand carried it in retail is not known.
- `cfCam_*` maths helpers are ml:: members now (length, lenSq, setZero, isZero, CMat34 operators). `length`, `getLengthXZ`,
  `distSq`, `invertRigid`, `normalizeAxes` are our names.
- CMdlDynamics: `-ipa off` was wrong, it switches the inline budget off and hid the real shape. solveBall/solvePlane/
  solveCylinder/solvePair/pushPlane are inline helpers without a retail symbol, inferred from the stack layout.
  `resvector::destroyItems()` is inferred too. Behaviour corrected in update, buildElem, buildLists, pushSphere, contacts.
  Two retail bugs are kept on purpose (reach vector reads x twice, findElem assigns instead of comparing).
- `CMat34 * CMat34` now means this * rhs. It was reversed; all users are adapted.
- CScnVirtualLight is Matching. Its hand-written asm subtract was a thunk into VEC3Sub; `CScn::getRoot()` replaces a flat helper.
- CLightEnv (float pool restarts at 8066AA98) and CChainActor (second 0.0f, vtable closes the sections) are own files.
- CChainList was our own name for CChainMember; one class now. CtrlMoveEne and CtrlMovePC flag masks, distance tests and probe
  directions corrected from retail's branches. isSegmentBlocked, probeVertical, isChainRunning, isLastHit: names are guesses.
- CItem hierarchy labels take JP's names and local scope in us/eu; .data then equals retail.
- Leads: CModelDispEquip .bss item 0x80576568 belongs to CEquipChange (probably a function-local static); CfCamFollow's small helpers are probably in-class members
  (emission order, extab); `attachAnimObj` should take a pointer.

## 2026-12-23: weak_dedup keeps the locals behind a zero hole

Retail's CTaskREvent .data keeps the space of three dropped interface vtables as zeros, and the base lists behind them stay
in place. The comparison now leaves such a section uncut, but only if its size equals retail's and every dropped object is
either zero and unrelocated in retail or present there at its raw offset. A whole-tree snapshot is identical before and after.

## 2026-12-23: crystal and item-box menus (w8 round 2), MPV decoder (w6), event tasks (w3 round 5)

- Four menu units finished (code_80135FDC, CMCGetItemBox, CMCCrystalInfo, CMakeCrystalWin), and cf/CfMapObjList and mpv_hdec.
- Item prices: retail reads the money column from the item type's own table, takes the type from bits 16..19, and rounds grid
  type 9 down to tens. Ours read the skill list and bits 12 and up.
- Menu cursor, page and counter bytes are s8 members. `field++; if (field >= n) field = 0;` then gives retail's code without casts.
- OnFileEvent functions have no cached locals in retail: reload the layout members and nest the arguments.
- `CActorParamSkillTable::GetActiveSkillName()` and `CfMapObjList::updateRow()` are reconstructed dead-stripped members. Evidence:
  two pool strings no surviving function uses, and the pool order of "erase", "action", "act_*". Both names are guesses.
- code_801862C0 and cf/CfMapObjList are two files (cut at 0x80187A00): two 8-aligned .sbss slots, all pools on one side.
- CfMapObjList rotations and scale read the right end of their columns; the display flag is 0x10000000.
- MPV: handles are opaque in the API and copied to a typed local. Seven kernels keep small asm helpers with C fallbacks (PLAN
  17.6), logged in attempts.jsonl. Wrong tables and byte order in mpv_vlc and mpv_umc corrected.
- `pib` in mwsfdcre is our name for a word that US has and JP does not.
- Open: StartCharge/CModelDispMakeCrystal merge (w8 round 3), the three price functions' register order, CTaskREvent::Move.

## 2026-12-23: LOD, scene walk and CScn_80496B0C (w1 round 5), views and scene resources (w9 round 2)

- Finished: UnkClass_8046368C, code_80468434, CScn_80496B0C, code_804F0258, code_804F2E44, code_804F3988, CAnimPlayerRef.
- code_804CC2B8 loses `-inline noauto`: its helpers are `inline`, which puts the callers over the inline budget as in retail.
  No code calls the CMat34 constructor by name any more, so MathCalls.hpp drops it.
- Real static objects replace hand-written initialisers (CMat34 arrays, ScnResourceEntry array, sUnkSceneMgrBlock in its owner).
- CScn_80496B0C: crossfade end tests were inverted, and slot 1's weight was added twice. LOD: wrong wrap bits, masks and one missing
  indirection in LodCurrentResFile. Corrected from retail's branches.
- `getNodeCenter` (UnkClass_8047E110) is a reconstructed dead-stripped member: retail pools 0.25 before a constant no
  surviving earlier function uses. Name guessed. Also guessed: CVec3::clamp, isLinked, isCandidatesDisjoint, isOpaqueWhite.
- ResTex/ResPltt alignment asserts test 0x1f, from retail's assert strings.
- Lead: `python tools/coop/link_gate.py` run directly prints nothing; use `python -m tools.coop.run link-gate`.
- Open: ScnRes_ResolveGroundHeight, ScnRes_ProjectTracked; the weak-copy comparison in code_804645CC (w1 round 6).

## 2026-12-23: weak_dedup padding after two cuts

When one dropped object shifts a later one and re-packing takes the shift back, the padding kept behind the second dropped
object is removed as well, as mwld does. Needed for code_800B06A4's string pool once CfGameManager emits two more RTTI names.

## 2026-12-23: game manager, plugins, save data, object lists and resources (w10 round 2)

- `gObjectMoveRateScale` now has its owner, CfGameManager: it is the first word of that unit's .sdata, and the unit's RTTI names
  follow it. Retail keeps the zero as initialised data. About 30 plain spellings and a static local in the inline getter all go to
  .sbss, so `#pragma explicit_zero_data` surrounds the one variable. Inferred, not proven. This replaces the earlier note that left
  it undefined; eleven functions depend on its address.
- Script functions in ocUnit, ocMsg, ocLog and the plugins have the names of the game's own script tables.
- CVec3::isZero is one expression and CMat33 `operator*` goes through `mul`; both measured over the whole tree, no loss.
- ScnRes_VertRayForward_E398 is (pos, rayLen, yBound, filterA, mode, flag) and MenuSnd_RestartBGM_88D34 is (name, f1, f2, flag):
  only these orders give the callers' code. All callers converted.
- `ml::CFlags<T>` (util/flagword.hpp) is the flag-word class. w4's CFlag<T> is the same idea; one of them stays (w4 round 7).
- CfNandSaveBuf is the whole 0x9C80-byte slot. Object list filters, resource tags and ray offsets corrected from retail's branches.
- NandListHasFile, NandMakeDummyImage, NandMakeEmptyImage, distToSegmentXZ, trackPlayerMove: names are guesses.
- MathCalls.hpp is down to two CVec3 constructors, used only by CPartsChangeMan::DispatchChangeRecord. Lead there: declaring the
  unit's helpers `inline` pushes the caller over the inline budget and brings the calls back, with one call too many.
- Open: goto dispatch in walkParamType9/walkParamRecords, NandSaveBuild, NandApplySave, gmGameFlags/gmPauseFlags as flag words.
- CfCam's `dont_inline` region turns CFlags members into real calls, so the 0x4EC and 0x530 getters there read `mBits` directly.

## 2026-12-23: maps, menu manager and chain attack (w7 round 2, w2 round 7)

- `CTTask<T>::Move/Draw/~CTTask` have one generic body. The per-unit switches and explicit specialisations are gone; five units define
  their constructor where retail emits the implicit destructor.
- CChain.cpp is two retail files: CChainVoice.cpp starts where the float pool restarts in .sdata2.
- Chain states were numbered one too low. The jump table sends 0 to the exit and the bodies are 1..26.
- `CfObjectModel::mMcaRes94` is `u8*` and goes to attachAnimObj / pushAnimNode as such.
- CfGimmickObject's column-name tables are statics of its constructor (reload and string-pool order).
- Inferred, no retail copy to compare: CMMClock::FadeOut and SyncHand (pool order), CUICfSlotList::Reset, CMenuItem::create's u32 flag,
  CMiniMapGimmickData::ClampToRadius, CBattleState::clearHeldStatus, CfObjectMove::getMoveState, CfObjectModel::getAmbientColor.
- Open: CUICfManager Move, openSaveMenu, dispatchFreeSlot; CMiniMap OnFileEvent and UpdateMapIcons; CFloorMap PlacePlayerMarker;
  checkVoice; CVision setupVisionEngagement; CfObjectImplMove groundProbeB.
- Tool: `_uncut_holes` declines when a weak vtable was dropped by dead-strip and not by dedup (CVision .data is equal byte for byte).

## 2026-12-23: comparison keeps weak strings retail carries (tool, w4)

- weak_dedup no longer cuts a weak string whose bytes retail has at the same offset of the same section. Four `.data` sections now
  compare equal (CfCam, CtrlMoveEne, CtrlMovePC, code_804645CC); no other result changed.
- Not covered: a zeroed weak vtable dropped by dead-strip and not by dedup (CVision `.data`).

## 2026-12-23: display lists, scene queries and views (w9 rounds 2 and 3)

- The effect code at 804D9274 is cut at 804D9364: retail repeats the .sdata2 constants there. Both files are Matching.
- MPFDrawDisplayList: a grid entry is a leaf when its top bit is set, the row stride is `countZ`, and the third vertex of a ground
  triangle is its own index.
- drawPlainList and drawColoredList walk the entries by byte offset, as retail does (offset, +0x20, +0xBE0 are kept apart).
- Inferred: `MpfDrawWalkConfig` as `u8*` (three functions convert it where they read it), ALIGN(32) on the two GX arrays, and the
  unused `isSlope` in ScnRes_ValidateCrossing (pool order; ScnRes_RecordCrossing reads the same value at the same point).
- UnkClass_80471EC8: 0x2D00 is 8 flag words followed by 16 view points. The weight table and the reset overlay did not exist.

## 2026-12-23: cameras, spawn records and flag words (w5 round 6)

- CPartsChangeMan has two `dont_inline` regions of one function each (DispatchChangeRecord, ResolveActorEntry), approved on this
  evidence: the same ordinary helpers are expanded in their other callers and called only here, ResolveActorEntry has 34 instructions,
  and six duplicate copies plus `-inline noauto` are gone. The pragma spelling is inferred. Drop a region if an ordinary cause turns up.
- MathCalls.hpp is deleted: no by-name maths call is left in the tree.
- Flag words: retail most likely has two types. `ml::CFlags<T>` has a clearing default constructor and an ordinary copy assignment (both out
  of line in CfCam, after the CfCamHistory templates). w4's plain CFlag32 comes before the reslist templates in CScnFilterMan and
  code_800B06A4. `field4A8` is a plain u32: its constructor stores nothing.
- CfSpawnPose::InitRecord is the constructor. CTaskColiManager's "Aabb" getters return mHitPos and mHitNormal.
- Event camera: slot flag 0x80000000 (was 0x8000), ray mask 0x44A05 (was 0x4044A05).
- Not sure natural: CPlane::set calls nw4r's VEC3Dot directly, and CMenuArtsSelect::Move repeats the slot mask expression.
- Open lead: retail may have empty case groups in CfCamEvent_1's classId.

## 2026-12-23: talk window, crystals, passive skills (w8 round 3) and CriWare/RVL types (w6 round 7)

- Wii/1.3 treats u8 and u16 parameters as already clean. An s8 field passed with a plain lbz therefore means the callee takes u8.
- CTalkWindow Init: every case label was one too low (only the jump table shows it). CCollepedia's work region is 0x18000.
- CfObject's node matrix getters return ml::CMat34*. `CItemData::getRank()` is a u16 inline over the u32 virtual.
- uusb_ppc, esp.c and scsystem.c: `li rX,0` plus `cmplw` for a NULL test means the optimizer is off in that function. The entry in
  docs/MWCC_CASES.md that calls it an allocator artifact is wrong.
- mpv_dec called skipFunc without its count argument. sofdec picture buffers are u8*.
- Names are guesses: uusb_OpenDevice, sfmpv_CalcRefPlane, sfmpv_CalcRfbPlane, CMCCrystalProb::start and draw.
- WUD keeps optimize_for_size on two functions: retail moves no loop invariant out there, and nothing else reproduces it yet.
- CPassiveSkill's thunk1b8 keeps its attribute; `-ipa file` folds it otherwise. Untested guess: a file boundary.

## 2026-12-23: menu sound, arts panel, text tags (w3 round 6)

- CTagProcessor: SE tag operands were read at +6 instead of +10, tag 3 and 0xD were swapped, and several pad masks were wrong.
- code_80231950 claimSlot(-1) swaps the arts of the two cursors.
- `BdatValue::asU8() const`: a read through a const inline member is not merged with the caller's own read (checkAvail).
- MenuSndFlags, EVENT_BGM, gEventWindowFlags, isFirstPalette and GetText are guessed names.
- Several declaration orders in code_80187F14, code_80231950 and CTagProcessor were found by search. They are ordinary code but not evidence.
- Open: the .extab record of MenuSnd_SetMasterAndPush_9510 (size 0xDC, retail 0x80) is not explained; RequestPlay (two `li` swapped);
  StepMessage (11 registers); RenderPage recomputes `m / 2` on each pass in retail.

## 2026-12-23: light control, model items, animation schedule (w4 round 7)

- CFlag32 / CFlag16 (monolib/util/CFlag.hpp) are the plain flag-word classes; ml::CFlags<T> stays for the cameras and the action params.
  Two types, because retail emits the plain class before the reslist templates and the template after the CfCamHistory ones.
- Lost, accepted: scnLgtDispatchFadeEntries (9 instructions, registers only). The old match walked a typed array as a byte offset on a
  cast base; 22 typed forms were tried.
- Strings and vtables from headers come out in reverse parse order. The declaration order in the g3d res headers was derived from
  CScnItemModelNw4r's .data strings. g3d_resmdl_ac.h and g3d_restev_ac.h are guessed file names.
- CScnItemModelNw4r uses resvector<CScnItemModelNode> and resvector<u32>. CScnItemModelNw4r's .sdata2 split starts at 0x8066A8D0.
- PushFogSlot0 had fog types 0 and 1 swapped.
- code_804B59C8 and code_804BAE10 form pointers as file start plus stored offset, which raises their cast counters.
- Lead: CColiMover is really the 0x14-byte triangle record; the rename touches all of coli/.
- Guessed names: CAABB, IScnItemModelCallback, updateBoundFromBox, isLightOff, CScn_80496B0C's `init`, CSchedVec3Params getters.

## 2026-12-23: memory manager, schedules, markers, script VM (w9 round 4)

- `reslist::remove` is one iterator loop; the separate removeAll is gone. All users keep their code.
- code_804DEDA8: one of three `auto_inline off` regions is gone, and the `(-x | x) >> 31` spellings are `x ? 1 : 0`.
- Inferred: `ALIGN(32)` on SchedResChunk. Chunks and payloads lie on 32-byte boundaries, and retail compiles SchedRes_BindEntry, the only
  reader, without the IR optimizer, as it does for other functions that read an aligned member.
- MemManager: `global_optimizer off` and an empty try/catch are gone. MEM1 starts at `mem1RegionMax`. drawScreenMarkerFan is built from four inline steps, since retail reads the screen size anew for each.
- ml::CVec3 deriving from nw4r VEC3 was measured over 13 units: none improved, six lost functions. The simple form is refuted.

## 2026-12-23: collision, map draw, LOD (w1 round 6) and light control data (w4)

- nw4r FSqrt's warning is an expression, `(void)((exp) || (Warning(...), 0))`: retail still compares the unused 0 when the IR optimizer
  is off. AsinRad/AcosRad test a bool in an `if`. Hence two macros; the name NW4R_DB_CHECK_WARN is ours.
- code_8047BB54 is two retail files: the .sdata2 pool restarts at 0x8066A860 behind padding. The second one is code_8047C034.
- Map draw: setMpfCamera (guessed name) fills the camera position, view direction, rotation and view matrices from one world matrix.
- Behaviour fixed: billboard index lists start at word 1, the cross setup without the layer flag writes the corners untransformed,
  buildDisplayList divides by 0x1980, ResolveContacts adds the running correction, mpfDrawLayerOpa draws the unflagged layers.
- Open: drawBillIndexed and drawBillPaired (registers), setupBillDraw (retail reads the billboard count twice), mpfCullMarkLayers.
- CScnEnvLgtCtrl: four symbol sizes included link padding that our sources used to declare. They are corrected in the maps. The report
  still shows some of these data sections below 100 because of tail padding and one weak destructor; `data diff` agrees with retail.
- code_80135FDC CheckViewAngle60 takes the two lengths in locals; with the FSqrt form above one product expression evaluates them in the
  other order.

## 2026-12-23: game flags, action params, resources (w10 round 3); kizunagram, menu camera effects (w8 round 4)

- gmGameFlags / gmPauseFlags are `ml::CFlags<u32>` objects declared once in CfGameManagerData.hpp. Evidence: retail's __sinit constructs
  them. Nothing shows whether retail used the template or the plain CFlag32 there.
- `flags & mask` through the conversion operator can move registers; `.test(mask)` is right in CfResPcImpl::advance.
- Retail loads a member before the constants of the same expression only when the member comes from an inlined getter. The names of the
  new getters in CActParamAnim, CActInput and CActParamAnimGame, and of moveTo, resolveAt and probeFloor, are guesses.
- Behaviour fixed: masks, inverted tests and swapped arguments in trackGroundAt, runBattleMove, initAnimBlendVectors, func_80080888.
- CfRes stays unpromoted: the extab order of its three destructors is not explained.
- Open: the goto dispatch in walkParamType9 / walkParamRecords. A switch in `for (;;)` gives retail's compares, but at the loop top.
- CtrlObjectParam_GetCharEntry and the CItemBoxInfo condition getters take u16 ids.

## 2026-12-24: std::sort, item and party code (w7 round 3); actor params, battle manager, NPC control (w2 round 8)

- code_800B06A4's five sort functions are `std::sort` instantiations. `__selection_sort` is a plain template (not `inline`): this unit calls
  it out of line, CItem, CPartsChangeMan and g3d get it through auto-inlining.
- A 4-byte union returned by value comes back in r3 and is stored to an expression temporary: `getEneBdatColumn` returns BdatValue.
  getBdatStringColumnValue may be the same; not tried.
- `CVec3::sub` returns `*this`. CBattleManager's by-value helper `actorOffset` is a guessed name; the same body in operator- loses
  other units, so both shapes exist in retail.
- CTensionGauge::setScale and `roundToInt` are rebuilt from their constants in .sdata2 (inlined everywhere and dropped by the linker). They
  add two extabindex records that retail lacks; not explained.
- updateBattleAction keeps an unread `isArtsHit` local for a dead test in retail. An inline call with an unused result would explain it too.
- Behaviour fixed in scanAcquireTarget, gatherSpeedEntries, checkAudibleDistance, func_800DCB54, the rank/grade rolls (compared the wrong
  way round), updateStatusEntries, resetArtsStatus and others. commitHeadAngle belongs to CtrlNpc.

## 2026-12-24: collision triangles, camera manager, round shadows (w4 round 8)

- The 0x14-byte collision record is a triangle, `CColiFace`; `ScnIdFile::getData<T>(offset)` is the one accessor for "file start plus stored
  offset". Both names, `getFaces` and `CMat33::rotate` are guesses. Chunk 0xD of the mover state is stored and never read.
- CScnCameraMan is two retail files (code_8049F680 is the second): .sdata2 has an alignment gap at 0x8066AB48.
- CScnMaruShadowNw4r: `setupColor` is rebuilt as a stripped function; its conversion constant sits in .sdata2 ahead of its caller's.
  Flag masks and one inverted test were corrected from retail.
- Lead: ml::CFrustum is a view of CScnItemCamera (matrix, previous position, planes). Users: ICulling, COccCulling, CTaskCulling,
  CScnRootNw4r. It should become the real class.
- Lead: CfObjectImplEffectIntf is IScnItemModelCallback; the plan is in the lane's notes and needs CfObjectImpl.hpp.

## 2026-12-24: member dot, string and rectangle types (w1 round 7, w3 round 7, w9 step C)

- Inline depth changes the register numbers of an asm inline: the same `VEC3Dot` gets other temporaries depending on how many inline calls
  (conversion operators included) lie between it and the caller. The member `CVec3::dot` calls VEC3Dot directly, which matches
  updateElementsByDesc and improves refreshGroupFromList, writeDispList, ResolveMove, mpfCullMarkLayers and CMdlLook::aim.
  A copy of the asm with permuted temporaries also matched, but that was a fitted order, not a second retail inline.
  CChainActor::checkReady calls `VEC3Dot` itself. Lead: the same may explain psq register swaps around VEC3Add, VEC3Sub and VEC3Scale.
- `FixStr::operator+=` is written in the class and returns `FixStr<N>&`; that form fits CfScript (`-inline noauto`) and CTaskGame.
- CActParamDataSub::mField00 / mField04 are not `ml::CFlags`: its user copy assignment breaks the `__as__` of CMCrystalDispSub and
  CActParamAnimGame. Plain `CFlag32` is the next thing to try (takeAnimBit18, about 35 users). They stay u32 for now.
- CRect16 replaces the hand-made CRect. `isRunning` is an inline CWorkThread member. CMsgParamData is the message parameter record.
- CMainMenu: four functions the linker dropped are rebuilt from the order of their strings and constants; their names are guesses.
- Behaviour fixed: the mask in decideAction, CfObjectPc flags, the pointer advance in mpfCullMarkLayers, alpha and shadow in CDeviceFontLayer.
- Double cntlzw is closed on Wii/1.3 for the pad queries: a const helper returning bool with
  `const CPad* pad = getActivePad(); return pad->field & mask;`. This replaces the open entry of 2026-12-10.

## 2026-12-24: CriWare phases, archive fonts (w6 round 8); effect objects, trail strip, schedule items (w8 round 5)

- MWCC numbers the locals of an inlined function apart from the caller's, so a difference in registers only can mean that a phase was its own
  function (DCT_IsrInit, MPVBDEC_Init, sfmpv_ClearRepFld). The helper names are ours. Least certain: `sfadxt_CopySrc` under `sfadxt_ReadSrc`,
  and `char *dev = devp` in cvfs_getIfn.
- CSchedAnimItem builds with Wii/1.3 like the rest of the game code. InitPosDir loses its match with that: on 1.3 the inlined vector asm turns
  the IR optimizer off, so retail wrote VEC3Add / VEC3Scale there in another way. Open.
- `CEffectObj::updateNodes` is an inline member: retail keeps its locals at the bottom of EffFrame_Update's frame, below the caller's.
- `EffectNode::field_0x10` carries the ALIGN(4) that was on field_0x1c. It fits most readers; AccumSubObjDir contradicts it. Not settled.
- Trail strips are `CETrail::STRIP` with two `CURVE` members. EffFade and EffRange tables are typed.
- Behaviour fixed in code_804C8718: the spawn count uses the camera distance factor, spawn timers sit at node+0x20, range table 0xe0, fade table 0xdc.

## 2026-12-24: movement controllers and AI actions (w2 round 9)

- An inline setter or getter keeps the object pointer in a register of its own (`mpDataPtr->setMoveRate(0.0f)`, `mColi.setLevel(x)`,
  `getFloat508() * 0.5f`). `diff.sub(a, b).lenSq()` is one expression in retail. A run of float locals takes its saved registers in order.
- `CVec3::operator-()` goes through the static `scale` with -1.0f: retail has the paired multiply at the CtrlMovePC sites.
- CActorParam::unk161C is signed: its readers and three switches in CMenuEnemyState compare it that way.
- ~CChainTime and ~CChainState are defined in their headers: retail emits them with the other weak chain destructors.
- Behaviour fixed in CtrlMoveBase::updateMove: ground filter 0x44A05 (was 0x4A05), and no ground probe for a zero direction.
- Not settled: CfObject::getPosX/Y/Z next to `getPos()`; one of the two may be the wrong form of the same accessor.
- CtrlEnemy has all functions but is not promoted: inline virtuals are emitted in the order the source first names them, and in
  pickNearestEnemy retail names the range getter before the cone getter while calling it after. So the three getters are arguments of one
  call (evaluated right to left), probably of an inlined helper. Assignments inside the argument list reproduce it; not used, contrived.
- CBattleManager's extra extab record is the weak IObjectInfo destructor, which retail's object does not emit.
- `sPartyRangeSq` {1600, 10000, 3600} belongs to CtrlMoveEne, not CtrlMoveBase: only that unit uses it and the JP split starts there. US split corrected.
- CEffectObj::buildEmitMtx negates Euler angles by component; it is not `operator-()`, which retail multiplies by -1.0f elsewhere.

## 2026-12-24: culling camera, model callbacks, light control records (w4 round 9)

- `ml::CFrustum` is gone: the name was ours and every user passes a CScnItemCamera.
- `IScnItemModelCallback` is the +0xC base of CfObjectImplMove and the element type of the model's callback list. Names are guesses.
- Loads through a `const T*` parameter move above the prologue's register saves only when T is a plain struct: no base class, no constructor,
  no member whose class has one. When retail reads a record between the prologue's stores, make the record plain first.
- `a.add(a, b)` and `a += b` take the operand addresses in a different order, which decides saved registers for loop-invariant addresses.
- Behaviour fixed in scnLgtUpdateSceneLights: the 0x200 flag follows only a ray hit, the frame counter is signed, scnLgtGetFogCount has one argument.

## 2026-12-24: column reads, vector helpers, chain and key-assign menu (w5 round 7, w7 round 4)

- `getBdatStringColumnValue` returns `BdatValue` by value; readers name the member they want (`.b`, `.h`, `.s`, `.w`, `.str`). The conversion helpers are gone.
- A column name that is edited in place is a function-local `static char* name = "col1"`. In CItem the .sdata order follows the functions, which fits.
- code_800A3B24 takes const references and `ml::CMat34`. Its .data split was wrong: 0x805280E8..0x80528178 belongs to CtrlObjectParam, which emits
  the CObjectState vtable right after its name table. Who emits the CObjectParam vtable is not proven, so that unit now shows the gap.
- CtrlAct rotateActPose wants `CVec3::scale` to pass its source as a `VEC3*`, CtrlMovePC updateFollow wants the reference. Left as it was until the vector operators are settled together.
- Behaviour fixed: refreshCharEntry rebuilds the arts only when its argument is 0; PickChain tested status 0xb the wrong way round and used ring flag 0x10
  for 0x8; CMenuKeyAssign showed the wrong button sets on the classic and Wii paths and tested NPC flag 0x10000000 for 0x8.
- Not settled: in PushOutBoxMtx retail very likely had a plane projection inline (99.8 with it, 92.1 without), but no second user or name is known.
- Not settled: CtrlAct testFacingGap wants `CMat33::operator*` to build its result directly, CfObjectEnumList filterInSweep wants it through `mul`.
- `CfModel_GetSpeedRate` had C linkage only because our name for it did; it is declared in CfObjectModel.hpp now.

## 2026-12-24: CtrlEnemy, enemy movement, battle state (w2 round 10)

- CfEnumListHolder has inline methods that forward to `get()`: the arguments are evaluated before the call, and the inline virtuals come out in retail's order.
  That was the missing cause for CtrlEnemy, now promoted. The method names are guesses.
- An inline helper with `const CVec3&` parameters is not the same as `&(a + b)` passed to a pointer parameter (`checkSegment`, `probeFloor`).
- Table constants are read in place (`distSq < sPartyRangeSq[0]`); the loop optimiser hoists them. `int x = a || b;` differs from the if form.
- The definition order of a .cpp decides its extab order: CBattleState and CtrlMovePC match since their functions follow retail's order.
- Open: InitMoveList has the stack layout of an inlined helper after `routeID`, but every form tried swaps registers. Not used.
- Open: in CBattleManager retail emits the reslist destructors before the constructor. The extra IObjectInfo destructor has no reference and would be stripped.

## 2026-12-24: scene root, light environment, monolib core (w4 round 10, w6 round 9)

- An `int` index passed through a `u32` parameter, and a pointer passed as `const T*`, put the address in another CSE class: retail recomputes it at every use.
  That finished setupLodTev, CLightEnv::init and CLibHbmControl::wkUpdate.
- A matrix copied from a `const T&` is loaded whole and then stored; through a pointer it is copied in pairs of words. CScnColiHandle::render takes references.
- code_804DEDA8 starts with four small functions that retail calls out of line. In a file of their own (CResEntry, our name) they match without any
  no-inline marker. The end of the cut is the earliest possible one; ClearBuf60 and what follows could belong to either side.
- getScnCounter and updateScnCounter belong to CScnTexWorkMan: they follow the thunks that end CScnRootNw4r, and use only that unit's variables.
- The tex-gen functions take (GXTexCoordID, const LodTexSel*); the fake class pointer that carried the coordinate number is gone.
- The home menu's diagonal cursor speed uses 0.7071f, not 1/sqrt(2) in full precision.

## 2026-12-24: vector operators, effect units (w1 801, w8 round 6)

- One rule for ml::CVec3: members hand their vectors to the nw4r functions with plain casts, not through the conversion operators. Each conversion is one more
  inline call, and the depth decides the register numbers of the paired-single inlines. The same rule improves about ten open functions and breaks none,
  so the per-function conflict noted before (rotateActPose against updateFollow) is gone. CMat34::invert follows it too.
- ALIGN settled for the effect code: the aligned type is the halfword of the effect resource tables (`EffResU16`), not EffectNode::field_0x10.
  Checked with 1.3 compiler copies that have the IR optimizer forced on or off: retail has it off exactly in the functions that read those tables.
- An argument read through a getter gets its own temporary, in another order than a direct member read.
- A dead compare after an allocation is an inlined `bool create()` whose result the caller ignores (CETrail constructor).
- The script VM's copyArg takes a const source: the compiler does not merge a const with a non-const load, which explains the reload. No volatile.

## 2026-12-24: action parameters, OS and WUD leftovers (w10 round 4)

- CActParamDataSub +0x00/+0x04 are CFlag32: the constructor does the zeroing, and bool tests are numbered as inlined calls.
- CScnItemModel::bindChrAnim takes u16 frames and a bool; bindChrAnimChain takes u16 frames.
- Behaviour fixed: 21 entries of sActParamTbl1 were missing; several conditions in switchSubAnim were wrong (blend refresh, 0x2000000 flag, step start, link sync, heading store).
- us/config.yml names relocations that dtk does not find (arena and debugger stack symbols, the textBox destructor's vtable word). US only: the EU and JP DOLs are not here.
- CREvtModel::insertRtEvent is exact with `count = (seq = spEvtSeqState)->field_0x110`. Not used: nobody writes that, and it only changes register numbers. Open.
- CMat33::operator* returning its vector directly breaks filterInSweep and CScnItemCamera::turnAim, and fixes testFacingGap. Not settled.

## 2026-12-24: CMat33::operator*, CView::renderView (w1 802, w6 908/909)

- Settles the note above: `CMat33::operator*` returns `CVec3(...)` directly. The two functions that contradicted it went through helpers of ours
  (CMat33::rotate, a file-local rotateY) that made up for the extra inline level of the old body. Both helpers are removed.
- Rule: when a shared inline fits all callers but a few, look for a compensating helper in those few before doubting the shared body.
- CVec3 exceptions kept on evidence: member add keeps the conversions, += and *= keep VEC3's operators, normalizeSub keeps its conversion to Vec*.
- CView::renderView is down to 79 of 813 instructions. getScissorRect, getPaneRect and getSplitRect are guessed names; the nested calls follow from the
  stack slots and the result pointer. `CViewRectData::mScroll` is a CPnt16.
- yvm2: one opcode reader (`vmDataGet`) replaces three copies that differed only to fit registers; walks over tables are indexed. vmState is 0x490C bytes, what follows is
  alignment padding. The SDK's `OSf32tou16` explains the stack slot in CSchedAnimItem, no volatile.
- `tools/coop/iro_forced.py` (docs/iro_forced_compilers.md) says whether retail had the IR optimizer on for a function. Of 237 open functions, four disagree with our source
  (retail off, ours on): CtrlMoveEne::initMove (exact with it forced off), CPartsChange_SubmitSpawnRequest, writeDispList, stepAnimState (weak). The switch is not found yet.

## 2026-12-24: retail file boundaries, FixStr, camera events (w3 701-707, w2 1101-1110, w5 801-807)

- CtrlPc.cpp was three retail files: CtrlPad.cpp, CtrlPc.cpp and the start of CtrlRemote.cpp; code_8009D2CC.cpp holds the buffer functions. Evidence: .data alternates
  table and vtable, .sdata2 pools break on 8-byte boundaries, .rodata alignment restarts. GimObjPoolTailZero in CfGimmickObject.cpp may mark another boundary.
- `ml::FixStr<N>::format` and both `operator+=` are defined outside the class: retail emits each size once, at the end of the first unit that uses it (CTaskGame <32>,
  pluginUi <64>, CActParamData <16>, CfScript <128>, CfRes). The hand specializations are gone. A separate out-of-class append_back pair fits CTaskGame too; operator+=
  was kept because it also explains CfRes and CfScript.
- CfScriptManager::getInstance has a function-local static. `#pragma no_static_dtors` around it, as in CNand.cpp: retail registers no destructor there.
- CTaskGame inherits its interfaces privately (they are missing from retail's RTTI base list). Including a unit's own header first gives retail's vtable and RTTI order.
- Equal constant arguments copied with `mr` mean bool or u8 parameters (CMenuSave, CMenuGetItemMulti, CUICfManager).
- `CVec3::difference(lhs, rhs)` is a guessed name: the by-value difference whose length retail measures (CBattleManager, CAIAction); operator- gives other code there.
- CCol6System was Matching with two vtable slots swapped; no gate compared the targets of pointer tables. A vtable slot gate follows (w2 1201), with fixes for the other
  units it finds.
- Chosen for register numbers only, no evidence against: getTalentArtId's out parameter, one saved-level variable per branch in CtrlMovePC::updateWalk and
  CtrlAct::tickTargetAct, declarations at the top in a few functions.

## 2026-12-24: chain units, parts change, ADX, vtable slot gate (w4 1101-1106, w5 WIP-901, w6 1001-1003, w7 501/502/504/505, w8 802, w10 501/502, w2 1201)

- New `run.py vtable-slot-gate` compares the targets of pointer tables with retail's. It is not in the checkpoint yet: it finds 35 wrong slots in seven finds, all in units
  marked Matching (main, CfGimmickItem, CMCEffStart, mwsfdlib, CfObjectPoint, WPADEncrypt and vi3in1, snd_SoundArchivePlayer). They are wrong in our source, two are real bugs.
  Wire it in together with the fixes.
- Enum rule (Wii/1.3): when retail branches to choose between two neighbouring constants and ours is branch-free, the constants were an enum. No integer type gives that code.
  First use: CQuestWindow::refreshQuestContent. That unit has 30/30 functions and stays NonMatching: retail emits Pane::SetSize after setPaneVisible, ours before it.
- CObjectParam's virtuals are all inline in the class: retail scatters their copies next to each first use and only CtrlObjectParam holds the vtable.
- `FixStr<16>`'s constructor is inline (no out-of-line copy in retail); <32> and <64> have one.
- CPartsChangeMan uses `mtl::fixed_vector` for both of its lists. FindActorForFileEvent reports a change for every object whose row is no longer active.
- The blend times of scnLgtPushSlotBlend are function-local statics.
- code_804BC9EC: several GX arguments were wrong and now have retail's values.
- `CView::drawBackground` and `adxsjd_decode_exec` are guessed inline steps with one user each; the register order of the callers needs them nested.
- Held back: writeDispList with a word-aligned GXColor written through a u32 cast (43 to 10 instructions, no match): try nw4r::ut::Color, whose word assignment is the real
  idiom. NandSaveBuild with one index running over the three id arrays (matches): CtrlObjectParamPartyIds needs its real type first.

## 2026-12-24: CfTime split, fixed_array, CMat34 (w9 701-708, w1 901, w8 801)

- CfTFile.cpp was two retail files: CfTime.cpp has the play clock, calendar and frame timer. Evidence: a vtable and RTTI ahead of plain globals, two string pools. The start-up
  function is the constructor of a real `CfFrameTimer` object. The file name is a guess. The jp splits are calculated, not built.
- `CmText_FindEntryBySeq` stays a free function: retail tests its table pointer for null. dtk had merged it with findEntryByKey, a tail call.
- `mtl::fixed_array` (guessed name): element constructors run one inline level below the owner's. CfMapItemManager and CfMapMineManager use it; cf::CfCamHistory is the same kind of class.
- `BdatValue::asU8` returns a reference: the byte is read before a following call.
- CMat34 follows the one rule for vector arguments; the member-by-member copy in operator*(CVec3) is gone. 84 more forms in the math headers brought nothing closer.
- writeDispList (43 to 10 instructions): the packed colour is an nw4r::ut::Color assigned as one word. It is word-aligned because retail stores the word and reads the bytes back.
- One declaration moved to the head of a function or block fixed three register-only functions (RefreshSlotEntries, updateStatePanes, spawnMaskedObject). Used only where it reads naturally.
- An exact match with the optimizer forced off does not prove that retail had it off when all differences are one register (initMove).

## 2026-12-24: pane methods, party ids, CQuat (w3 101-104, w5 101-104)

- setPaneVisible, isPaneVisible and CBaseCur::SetPaneTranslate were weak out-of-line copies of nw4r::lyt::Pane::SetVisible, IsVisible and SetTranslate. All callers use the
  methods now and CQuestWindow_Pane.hpp is gone. That gives CQuestWindow retail's function order. Lead: small "helpers" of ours that many units call may be library inlines.
- CtrlObjectParamPartyIds is a union of the three groups and `all[12]`: retail walks both forms. NandSaveBuild copies with `while (count--)`; a plain `for` unrolls.
- CtrlNpc: the fallback name is "no name".
- CQuat's operator* and operator+ go through static by-value `scale` and `add` (guessed names), shown by the stack order in slerp.
- reslist has one iterator template; const_iterator is `_reslist_iterator<T, const T&, const T*>`.
- About 55 `*_hierarchy` labels in symbols.txt lack `scope:local`.

## 2026-12-24: wrong pointers in finished units, linked image gate (w2 100-109)

- Two gates are wired into the checkpoint. `vtable-slot-gate` compares pointer tables of the objects (also in precheck). `linked-image-gate` links the built objects and compares the
  image with the retail DOL for every finished unit: it found tables without pointers, functions the linker dropped, and `NANDCore.c`, whose shutdown callback was never registered.
- `faithful` tag_mismatch compares qualified names. Its drop from 72 to 0 comes from the counter, not from the source.
- btm_sco.c: four stripped functions written back. Retail still carries their trace strings in this order; the bodies follow the Broadcom stack.
- `CTaskGameCf::tickExitCheck` and code_80471450 lost their `volatile`: a const reader next to a non-const writer makes the compiler read twice.
- In doubt: `LODPoolBlock::getSize()` (one use, found by search), `nandIsReservedErrorCode` (two compares whose answer is unused).
- Guessed names: `SfdTrIf`, `SfdTrLst`, `freePoolBlock`, `initPool`, `VSNPrintfImpl`, `StrLenImpl`.
- Leads: `tBTM_CB` in btm_int.h is not retail's 0x27C4 layout, so seven files keep their own view. Two `CfGimmickObject` types. Four hand-written initialisers nothing calls
  (code_800B06A4, CfNandManager, CFloorMap, sinit_804CC2B4).

## 2026-12-24: EffectRoot, billboard accessors (w6 101-104)

- EffectRoot.cpp owns `gEffectSystem`; its matrix member's empty constructor makes the static initialiser that a hand-written stub had stood in for. ScheduleEntry and CScheduleEntryData
  were one record, and CSchedule::field_0x0c is a CResEntry*. The jp splits are calculated, not built.
- Rule (Wii/1.3): an inline that returns a const scalar by value keeps its own read. getBillboardCount and getBillboardInvCount (guessed names) rest on setupBillDraw and scanBillboard.
- Rule: a list or ring reached both through a local reference and through the member is not merged. Seen in sortChildViews and updateMsg.
- encodeScrambleSub lost its pragma, noinline and macros at the same score; it is still 20 bytes short.
- In doubt: `CView::removeWorkID`, a single-use step (updateMsg copies the id once, 16 to 5 differences).

## 2026-12-24: sweeps with the compiler rules (w4 101-106)

- `tools/coop/edit_sweep.py` writes small declaration and type edits for every open function of a unit and ranks them. A hit is a hint, not a finding.
- CPartsChangeMan's lists are kyoshin's `fixvector` (unsigned size); mtl's size() has to stay int. `ml::math::square`, `getKind`, `isQuestActive`, `GetItemMulti_GetFlag` are guessed names.
- `isQuestActive` has one call site: retail's UpdatePartyState builds the inner result as a bool before the outer one, so there are two inline levels.
- In doubt: `const u16 kind` (RebuildPartyTable) and `const u16 group` (FindActorForFileEvent) rest on code generation only and may stand in for an accessor.
- Lead: definition order differs from retail in about ten open units (CCollepedia, CMenuEnemyState, CBattleManager, CView, CActParamAnim, CActParamData, CMenuArtsSelect, code_800A3B24,
  CtrlObjectParam, CAIAction, CfNandManager).

## 2026-12-24: register capture for Wii/1.3, operand order rule (w3 201-207)

- `tools/coop/wii13_capture.py` shows the register allocator's view of game code (usage and rules in docs/wii13_capture.md). Checked on 603 matched functions: identical objects, no wrong
  colouring decision. It needs mwcc-tools' Docker image.
- The front end orders the operands of `*` and `+` by cost while parsing: a variable costs 1, a call 4, also one that is inlined later. A lone swapped operand therefore shows whether a
  value was read through an accessor or a call (findNodeContaining, SolveRowDirection, ComputeSpawnPoseBlend). `pi / 2.0f` keeps pi on the left, `pi * 0.5f` does not.
- `CAIActionRing::erase` (guessed name): retail numbers the locals of fixed_ring::erase the other way round than in CVision, so there is one more inline call.
- In doubt: `n = n * 20u` in scnLgtWalkFogGateEntry (a reassigned unsigned product is the only form found), and `erase` in code_800B06A4.
- Open: updateFrame has one value over the neighbour limit. The extra reload in sortChildViews happens before colouring.
- CScnEnvLgtWork is finished. Its last object was a stand-in `lbl_sd_12`; `main` cleared the same byte as "gErrMesInitFlag", a name of ours. It is one `bool` that starts true and that no
  remaining code reads, now `gScnEnvLgtAnimFlag` (guessed name).
- Lead: `func_eu_804520B0` in main_imports.hpp is still declared extern "C" with a placeholder name.

## 2026-12-24: item boxes, ocUnit, real initialisers (w5 201-204)

- CEquipItemData's constructor, copy constructor and assignment, and CColorS10's assignment, were free helpers of ours (setEIBItem, copyEIBItem, CopyVec4s). CMCCrystalBox is finished.
- code_800B06A4, CFloorMap and CfNandManager have real globals; the compiler makes their initialisers.
- ocUnit: strings instead of offsets into the pool, separate tables behind the functions of their class. Type info of the bases comes out in reverse order of class definition, so it shows
  retail's include order: CAIAction.hpp does not include the battle managers.
- Function order of about a dozen units follows retail. Every `*_hierarchy` label has scope:local in us and eu.
- No stripped functions with guessed names were added for CfRes, CTaskEnvironment and CfNandManager.
- Guessed names: CMCCrystalIdCount, getCrystalRankRate (file-local in two files, retail has the table in both), swapEIBCells, the ocUnit table names.
- One function short of finished: CMenuBattlePlayerState (Move), CfObjectPc (refreshGauge), CFloorMap (PlacePlayerMarker), CModelDispMakeCrystal (AppendItemSteps).
- Leads: more weak-copy candidates (RoundHalfAway0, clearReslistLinks, CPartsChange_CountListNodes, testWordFlag, clearWordFlag, isGameFlagMaskSet, copyTagParam, isCrystalKindGem);
  CPassiveSkill reads a pool constant by label; mwsfdcre and targimpl do not define a symbol that retail has in them.

## 2026-12-24: CView and CException finished (w6 201-203)

- The message ring and reslist stay unchanged. The callers reach them differently, and the compiler does not merge loads made through different paths or constness: begin/end through
  `getChildren()`, size/front through `getWorkIDList() const`, flags through `checkState() const`, two enqueues through one local reference.
- pushScissorRects takes references. `validateExceptionType` was the in-class `convertToException`.
- Wrong function order also shows as extabindex differences (CView, code_8046A530).
- In doubt, supported by generated code only: `CException::create` with the view id, `hasHistory` and `addHistory` in CViewRoot, `getContent`, and the local `queue` reference (weakest).
- encodeScrambleSub: git history, compiler version and about 1000 forms ruled out. Nearest is a carry loop (13 differences, 4 bytes too long).
- Leads: STRIP::build 370 to 361 with pointer walks. LODMemMan is out of retail's function order.

## 2026-12-24: Bluetooth types, labels as literals, tail rule (w2 201-208)

- `tBTM_CB` is one real type with retail's layout (0x27C4); the seven per-file views are gone, and the same was done for l2cap, HID host, ptim and bta_sys. `-DREVOLUTION=1` selects the
  Wii settings. `__arraydtor$6217` in snd_SoundPlayer counts named parameters of these headers: it proves the total, not the exact declarations that were added.
- Finished Bluetooth units and wenc were built without `-func_align 4`, which shifted .text by 0x20. Unfinished units link retail's split object, so they cannot move addresses.
- `data_match` accepts a tail up to the alignment that the next object proves. Pad objects in hcisu_h2, seq, OSPlayTime and snd_SoundThread are gone.
- `link_gate` asks for the full hash only when nothing is missing and no unit is open.
- code_803A3AE4.c was two files: the tables are code_8051BF50.c. CCur owns the names of three stripped cursor classes (08, 17, 21), written as such.
- The zero holes in CVision and CREvtModelObj also appear in a real link with our objects.
- In doubt: the named `0.0f` in CChainTime, `GetChannelPan` in synctrl.
- Leads: five pairs that are probably one retail file each (LodPickDispatchTable with CLODCacheManagerS, code_804645CC, code_804B2FF0 with code_804B0924, CETrailLight with code_804CC2B8,
  CScnEffectActNw4r with code_8049F680). No header for the BTA internals.
- Checkpoint's `sdata2-prefix` counts a finished unit in full. It read the unlinked object, where CCur and CfObjectPoint still hold the constants of their stripped functions, and reported
  a loss that is not in the image. `linked-image-gate` compares those bytes with retail in the same checkpoint. Open units are measured as before.

## 2026-12-24: item ids, constant order, destructors (w4 201-208)

- CfObjectImplPc is finished. CActParamData follows retail's order. CBattleManager has retail's order since three hand-written empty destructors are implicit ones.
- The item functions take the id as u16: retail masks it at the callers. `CfObjectEne::GetField45C6() const` replaces the const local noted in doubt for batch 35.
- Rule: a constant of an inlined helper that stands in the pool before the caller's first constant means an ordinary function defined right before the caller, which the linker dropped
  (`tickRespawn`). Rule: `x = 1; if (!a && !b) x = 0;` in retail is `bool x = a || b;`. Rule: an extra mask on a u16 local means the result of an inlined u16 function.
- GimObjPoolTailZero was not in retail: the split was 4 bytes too long.
- In doubt: `playBattleBgm` (one call site, 21 rows off without it), `const u16 group` in FindActorForFileEvent. Guessed names: getSlotRowId, getItemColumn16.
- Leads: CMenuEnemyState, CMenuArtsSelect and CtrlObjectParam only need plain moves for retail's order.

## 2026-12-24: the linked main.dol equals retail (w2 301-305)

- `build/us/main.dol` has retail's sha1. Open units, and six pieces of data without a file, still link retail's split object, so this proves the finished units, the file borders and the
  order of the variables. It says nothing about the open units.
- None of the suspected file pairs was one file: variables stood in the wrong one of two neighbours. `code_8046765C.cpp` is a new unit between CLODCacheManagerS and UnkClass_8046368C
  (.sdata2, .sbss and .data start again there, JP has the border too). getLodCacheObject could belong to either side of it.
- Rule: MWCC lays out uninitialised C variables by first use and initialised ones by definition. Retail has definition order in eleven C files, so they are written with `= 0`.
  Object comparison cannot see this order, only the link shows it.
- `link-gate`, and with it the checkpoint, now requires the hash. A finished unit with its variables in another order fails there; precheck does not link.
- `align(4)` stays on the declaration of sFogOverrideColor. It moves no bytes, but resolveEffectFog matches only with it; the real cause is open.
- Leads: `ScnRes_slopeCos45` (0x8066AF20) probably belongs to code_804BD8E8. CDeviceGX's cacheInstance is still imported by mangled name in three files.

## 2026-12-24: values read through inline getters (w3 301-311)

- CItemBoxLine and CfObjectPc are finished. 18 functions match since a value is read through an inline getter, a loop or test is an inline function, or a variable is used twice.
  The register trace shows that the value was the result of an inlined call. It never shows which function that was, so every getter name is a guess.
  Rules, and the functions behind them, in `docs/wii13_capture.md`.
- Strongest evidence: `CfBdat` table getters (5 functions in 5 units), `CItemData::getId` (3), the `CtrlObjectParam` getters (5). In doubt, one function each: `CArtsSet::getRadius`, `getArts`,
  `getPageNo`, `CtrlMoveEne::hasNoParty`. Also in doubt: the two-step `hour` in CTaskREvent and `palette = !palette`.
- Getters are not used everywhere on purpose: in some matched functions of the same units only the direct read matches.
- Leads: PlacePlayerMarker 17 to 2 and CfObjectEne vfunc4 10 to 2; StepMoveList has two registers swapped; CTaskREvent::Move and updateItemAvail lack one dead branch each
  (about 50 spellings failed); 29 `void*` table locals should be `BdatHeader*`.

## 2026-12-24: tag parameters, item kinds, five units finished (w5 301-307)

- Finished: CActParamAnimGame, CfObjectSelectorObj, CtrlMovePC, CQstLogInfo, CEquipChange.
- TagParam has four constructors and an assignment operator; the callers build a temporary, copy it and destroy it, as retail does. `reslist::size()` replaces a counting helper,
  RoundHalfAway0 is inline in the header (three units use it, retail has one copy after its first caller), the kind and flag tests are members.
- Rules: arguments are evaluated right to left, so the parameter order of an inline helper shows in the order of the calls (isInCone). `T x = NULL;` at the declaration changes the order of
  first appearance although the store is removed.
- Guessed names: IsKind9State1, ResInfoEntryTable::checkMask and clearMask. In doubt: `(u16)` on a u16 field in cbRenderBefore.
- Leads: CPartsChange_RemoveListNode and unlinkNodesByKey are probably one non-inline list template. CfRes has every function equal, the position of a stripped CfResTask constructor blocks it.

## 2026-12-24: CriWare round (w7 101-106)

- Finished: sfx_set, adx_dcd5, sfd_buf, sfd_mps. mpv_umc has 12 of 16, sfd_mpv 49 of 51.
- What helped in this library (Wii/1.1): use a variable again instead of adding a local; round or convert arguments at the call of an inlined helper; if/else instead of `?:` for pointers; one
  exit through `ret`; a local for a struct field.
- In doubt: sfd_mps has two nearly equal copy helpers, because retail lays out the two chunks the opposite way round in the two callers. `sfx_ShiftPlane` and both copy helpers are guessed names.
- `aligned(8)` on sfbuf_sjrbf_uuid is gone; the address does not change.
- Leads: `sfadxt_AdjustSync` 21 to 8 in an unproven form. WUD keeps a real local for the list pointer; writing the index out at each use makes it worse.

## 2026-12-24: object factory, weak copies show where inlines were used (w4 round 3)

- Rule: the compiler puts the weak copy of an inline function after the first function whose source uses it, also when that use is inlined away. Order in a group: ordinary inline functions by
  first use, template copies, implicit constructors and destructors. A small function in the middle of such a group is an inline member.
- code_800B06A4: about 40 small accessors are inline members for that reason; the object ring is `mtl::fixed_ring<CfObject*, 0x2BE>`, the speed buffers are fixvector. IFactoryEvent's empty
  virtuals are inline: retail has no vtable of the class. 21 `dont_inline` regions became 4. The four fit retail's calls, their cause is unknown.
- In doubt: `ringErase` as a second, unsigned erase (the shared one is 30 rows off). Guessed names: ringErase, ringLowerBound, findRingEntry, isFalling.
- Six labels in CBattleManager and CCharVoiceMan are compiler-made tables and have `@N` names now, like the other symbols of that kind. The comparison then knows that
  IFactoryEvent's unused vtable is a weak copy that the linker drops.
- Leads: dropped functions of unknown body in CDeviceFont (pool), CActParamAnim, CfCam and CfGameManager (18 places); scanAcquireTarget 113 to 58 by declaration order alone, not used,
  because nothing but the search supports that order. 12 units are not swept.

## 2026-12-24: four monolib units finished (w6 301-305)

- Finished: code_8047C034, code_804BD8E8, code_804B0924, CColiProc. LODMemMan and CScnEnvLgtCtrl follow retail's function order.
- `ScnRes_slopeCos45` is a constant of code_804BD8E8, whose header declares it: with it the unit's .sdata2 starts on an 8-byte boundary. CColiProc's vtable belongs to CColiProcBase, beside the
  constructor. The base class's Update is empty in the class (a weak copy follows its first caller).
- `operator new` and `new[]` share `MemManager::allocate`; its return type is one more `void*` in the header, as for the functions beside it.
- In doubt: `getCullHeightScale` by reference beside `getBillboardProbeScaleA` by value. The operand order shows that both values came through an inlined function, not which one or how.
  Also scnLgtEvalTypeFades, `CVec3::add(rhs)` and `align = -align`. Guessed names: those, getLevel, allocate.
- Leads: jp calls the constant mlib_invsqrt2. Seven monolib units are one function short with nothing else open (list in the lane notes): CScnItemCamera, CMdlLook, code_804BC9EC, CLibLayout,
  code_804F1F18, CViewRoot, MemManager.

## 2026-12-24: Bluetooth headers, message tables, owners of data (w2 401-406)

- BTA has its internal headers (bta_dm_int.h, bta_hh_int.h, utl.h); the private copies of these types in the sources are gone. Sizes agree with retail (tBTA_DM_CB 0x104, tBTA_DM_SEARCH_CB
  0x7C, tBTA_DM_MSG 0x110). `__arraydtor$6217` in snd_SoundPlayer counts declarations in the public Bluetooth headers: the total is proven, the choice of declarations is not
  (BLE discovery result and BTA_DmAddDevWithName removed, L2CA_RegisterCompression declared).
- CErrMes defines its six message tables. The bytes are game text: dtk reads them from the user's main.dol at build time into build/, nothing of them is in the repository. JP has neither the names
  nor an extract, so CErrMes.cpp needs both before a JP build.
- New unit CfChainPick (from the end of code_8018F8D8): .data and .sdata2 start again on 8 bytes there in US and JP.
- CPassiveSkillCur::startOpenAnim is a stripped function, reconstructed from the constant retail's pool has at its place, the state that is handled but never set, and its counterpart
  CBaseCur::SetActive. The name is a guess.
- `align(4)` on sFogOverrideColor stays: the GXColor objects of the same effect code are word-aligned in retail.
- Guessed names: gMapEffectDefaultFlashScale, addLanguagePathTable, LodBillboardCmd, LodMtxBillboardCmd, four Bluetooth event and constant names.
- Leads: InfoCfGetUiFlags and two SysWinLog functions stand at split edges, so those file borders are probably wrong. Open units with missing or extra data are listed in the lane notes.

## 2026-12-24: matched data in the linked game

- The checkpoint prints a second data figure next to objdiff's: 98.4% against 64.8%. objdiff does not count a section that differs only in the linker's alignment padding or in what the linker
  drops. The existing `report-credit` proves such sections for open units, `linked-image-gate` covers finished ones. Nothing is gated on the new figure, and report.json is unchanged.

## Batch 49 (2026-12-24, lane w5 round 4)

- code_801A929C, menu/code_80231950 and cf/CVision finished. `CtrlStateTable` (the 128 sound states with begin/end/clear) is a guessed name for a real level: retail keeps the array end in one register only when the element code is one inline level below the constructor.
- `ArtsMessage` and `getBattleText(u16)` in code_80231950: retail branches between two adjacent constants (an enum) and narrows the row at the call. Names guessed.
- The last pair of the arts range table is {0x80, 16}. The word 0x80100000 looks like an address, so the split object held zeros and `data diff` said MATCH; only link-gate saw it. Lead: other data words 0x80xxxxxx in open units may be hidden the same way.
- `getRoundedDamage` uses ml::math::round and writes the sum at both uses.

## Batch 50 (2026-12-24, lane w2 round 5)

- Three file borders: code_8028130C was three files (two noinlines existed only because functions of the next file call the helpers out of line); getWorkThread belongs to CWorkUtil; Tutorial_ResetSharedFlags is a file of its own, built for speed. Signs of a border that proved useful: a helper inlined in one part of a unit and called in another; the first or last function needing another optimisation mode. Counter-proof: private constants or @stringBase0 shared across the address.
- Whole-unit flags replace optimize_for_size pragmas around single functions in seven units.
- Bluetooth HCI commands typed in hcimsgs.h. cerand* and CERot* have C++ linkage: the unmangled names were ours, not retail's.
- WUD: the word 0x80010138 in _wudPatchData is thumb code of the controller firmware, not an address; the false relocation is blocked in config/us/config.yml and the patch is one array.
- Doubted, reconstructed around one leftover string each: `CActorParam_getDefaultText` and `sfadxt_IsHdrEnd` (names and bodies inferred). CInfoCf uses -inline noauto because retail calls a one-line getter of the same file.
- JP and EU are out of scope (user, 2026-12-24).

## Batch 51 (2026-12-24)

- w3 round 4: ten functions through existing or new getters, exact result types and declaration order; CItem finished. Rule: a local whose type is exactly the call's return type is replaced by the result; another type or a redundant cast keeps the named local.
- Doubted: `getColiHit` (fixes ScnRes_RecordCrossing only, ScnRes_ValidateCrossing keeps the direct read); getter names getLayerScale, getFoldedLayerScale, getFetchCache, getSkillTable.
- CTaskREvent::Move matches with a statement in an else that leaves no instruction, such as assigning a float to itself. Not taken: nothing shows which statement it was. The function stays open.
- w6 round 4: CScnEnvLgtCtrl, code_804F1F18 and code_804BC9EC finished. streamGradStrip has plain named locals (two single-use helpers of ours are gone). `CCol3::set(const float*)`: one user; retail reads the cell z, y, x, the order of call arguments.
- Doubted: in CScnColiHandle::render one chunk address is computed in place while the other tables come from getData. CColiMoverState::getFaces does the same; why retail has both forms is unexplained.

## Batch 52 (2026-12-24, lane w7 round 2)

- cri_cvfs is built with -ipa file (cvFsOpen 43 to 0 rows, cvFsGetFileSize 21 to 0). sfd_lib of the same library already needs the flag for its function order. `cvfs_init_cnt` is global now: with the flag an unused static is dropped and .bss moves; JP's symbols list it as global.
- snd_SoundPlayerAlloc.cpp removed: from another SDK version, no caller, no symbol in any region. Its declarations stay in snd_SoundPlayer.h, because removing them changes the number in `__arraydtor$6217`.
- mpv_umc MPVUMC_Intra matches with the macroblock position passed to mpvumc_CalcOfst. mwsfcre_CreateSfd 138 to 4 (`mwsfcre_CreateSkg` is a guessed name). mpv_mcy OneRefV2 reads the first word of case 2 as a halfword, as mpv_mc does.

## Batch 53 (2026-12-24, lane w4 round 4)

- `-inline noauto` was our workaround in 26 units. With the default flags everything matches when about 100 small functions are members or header inlines, where retail has their copies, and the stretches retail compiled with inlining off are marked (CfGameManager 2, CfRes 2, CfScript 1, IResInfo 1). CfRes finished.
- Retail probably marked single functions rather than stretches: an inline member inside a stretch still expands what it calls. The stretch form is kept because it needs one pragma instead of a hundred.
- FixStr: both operator= return the string, there is an operator const char*, CPathUtil::removeExt returns bool. Several free helpers were these operators.
- Doubted: `CFileHandle* none = NULL` compared in two CfRes functions (retail compares with a variable that is zero). `&manager->unk94[0];` as a bare statement in CfGameManager (retail makes the operator call and drops the result).
- CfGameManager has 352 of 352 functions and stays open: 46 extab bytes, a stripped function between createMapObjectInstance and createPlayerEffectInstance made an object with a CfObjectImplObj driver. No evidence for its body.
- CriWare -ipa file, measured over 150 units by w7: 9 need it and have it, 21 would lose functions, so it stays a flag per file.

## Batch 54 (2026-12-24, lane w8 round 1)

- code_801862C0, cfsys/CfObjectImplMove, makecrystal/CModelDispMakeCrystal and CFloorMap finished. Each function was written anew from retail's code before comparing with our version; several had resisted hundreds of variants.
- An impossible-looking switch order was an if / else-if with `||` and a ternary (driveMoveSounds). The same block in two sibling functions was an ordinary member whose own copy is dead-stripped (`isOnFloor`).
- code_801A929C: mtl::fixed_array<CtrlState, 128> replaces our CtrlStateTable. Both are exact; the array type exists already and has the same constructor evidence in two other classes.
- Doubted, names guessed: `scaleValue(value, scale)` in CModelDispMakeCrystal, three uses (retail multiplies the value first, a literal in the expression always goes left), `CtrlWork::clear`, `isOnFloor`.
## Batch 55 (2026-12-24, lane w6 round 5)

- lod/LODSwing finished (updateLodBatch0/1/2), plus UnkClass_80471EC8::simulateLayer, LODMemMan updateLodFrame and MPFDrawDisplayList::testDrawEntry.
- The random scales are statics inside the function that reads them, one per function: three equal 0.005f words next to each other are not one shared constant.
- Doubted, names guessed: `LODOut48::getSpeed/getTime`, `velocityScale`, `wobbleScale`, `jitterScale`.
- Doubted: 11 written-out casts from `ml::CVec3*` to `nw4r::math::VEC3*`, the same way CVec3's own members do it. Retail passes these operands without the inline call of our conversion operators. If CVec3 derives from nw4r::math::VEC3, all of them go away. This is tested as its own shared-header job.
## Batch 56 (2026-12-24, lanes w5 round 5 and w7 round 3)

- cf::CtrlObjectParamArtsTable: the two arts rows of a character are one class. The save code copies both as one struct, and five functions take them as first argument (now isLearned, setFlag80, setFlag40, setPaletteArt, checkLevelAwards; class and member names are guesses).
- CfCamEvent_1: four more functions. One local assigned again shows in retail as a first temporary in its normal place and the later ones ascending from the frame bottom (InitMoveList, adjustOffset).
- CfCamEvent_1 classId has dont_inline around it: retail calls it from all three users and inlines functions of similar size in the same stretch. The retail reason is unknown.
- CriWare mwsfdcre finished. mwPlyCalcWorkCprmSfd has the frame buffer calculation written out, CreateSfd keeps the helper: retail numbers width and height the other way round in the two, so they do not share one body. DOUBT: which of the two has it written out is not determined, both give retail.
- mwsfdcre .bss tail: `mwsfd_sisjadr` is named by the JP map. The 0x8C bytes after it have no known name or type. Declared as `mwsfd_unreferenced`; it may be several variables.
- docs/MWCC_PATTERNS.md: how Wii/1.1 numbers and colours values, read from the compiler oracle.
## Batch 57 (2026-12-24, lane w9, first fresh reading)

- MPFDrawCross::draw and drawPaired: `draw(void*, void*)` copies its raw parameter to a typed local first and goes on using the raw one for the comparison with the last draw data. One form fits all six draw functions of the unit.
- `sLastBillDrawData` had three declarations (u32 and two record types). It takes billboard and model data, so it is one `void*` in MpfDrawState.hpp. The smell ceiling for void* goes up by one in two files for that.
- LOD::UnkClass_8046D144::refreshGroupFromList takes a const list. LODMemMan is finished with it.
- Not applied: `dot(normal, pos)` in CPlane::set takes CScnItemCamera::rebuild from 9 rows to 7. There is no evidence for that order besides the count.
- Doubt: comparing and storing the raw parameter instead of the typed local was chosen by the match.
## Batch 58 (2026-12-24, lane w8 round 2)

- CMenuBattlePlayerState, CMiniMap and CPartyState finished; code_800B06A4 has all functions, but one std::find instance is out of text order. Retail first used it in a function the linker dropped, no name is attested, none was invented, the unit stays NonMatching.
- Rule: when retail colours several values before all named locals, in call order, they are results of inlined functions (scanAcquireTarget). The helper usually exists already.
- cf::CfObjectColl::getCenterPos and getLerpPos return by value (were free functions with an out pointer). For getLerpPos the bytes do not decide.
- isSkillLocked returns int: DOUBT, the reason is the registers of rebuildPartySelect.
- Guessed names: getCenterPos, getLerpPos, createClockPanes, updateSlotRecast, Tok_GetParam1/2/3.
- Leads: cf/code_8018F8D8, code_800AA008, CfTFile, CfObjectMap and CfBdat unpack tokens by hand and could use Tok_GetParam1/2/3. CtrlObjectParam_AvgPartyArtsLevel can use isSkillLocked().
## Batch 59 (2026-12-24, lane w2 round 6, cleanliness)

- KyoshinHeap: about 45 free functions `KyoshinHeap_GetFieldNN` are static members named after the resource class that uses the buffer (cf::IResInfo*, RTTI). The heap's block list is cf::HeapBlockList (was called CtrlObjectParamArtsList, a wrong guess).
- cf::CREvtMem and cf::CInfoCf: functions are members; memory is void* where it was int or u32, so void* ceilings go up in ten files (reasons in smell_baseline.json).
- CSkipTimer, CSkipTimer2, CMenuSkipTimer: the screen that changes the time of day; functions as members, states as enums, the layout is an nw4r Layout instead of a made-up class.
- Menu screens: one scheme, `create`, `isCreated`, `sInstance`, as members; the scene argument is CScn* where it was CProcess* with a cast. Singleton pointers are 4 bytes in symbols.txt, the other 4 were alignment, two fake two-element arrays are gone.
- cf::CfObjectMap fields named after the file extensions and functions that take them.
- Names are guesses except classes and pane or file names; retail keeps no function names.
- Left because retail has it: the repeated block in CSkipTimer::confirm/cancel, the parameter copies in CSkipTimer2::setTimeText, HeapBlockList::printInfo formatting unread strings, CInfoCf::InfoCfNoopVirt (empty, meaning unknown).
## Batch 60 (2026-12-24, lane w6 round 6)

- coli resolveHitBwd (82 rows) and SweepTriangle, vm vmc_send, scn computeWalkDirection. Causes: the SDK's two-argument OSs16tof32 instead of `x = __OSs16tof32(..)`, vertex pointers of nw4r's VEC3 type, vmIdPoolGet instead of a cast void*, one variable per axis set with if/else.
- vmSelectorSearch indexes selectors[i] each time, visible only where it is inlined.
- UnkClass_8047E110::buildCandidateList has its link-group loops written out twice: retail numbers their values as locals of the function itself, an inline member does not. The member collectGroupLinks was ours and is gone.
- Doubts: two written-out casts from CVec3 to VEC3 (outputs with a variable index), the `table` local in resolveHitBwd and resolveHitFwd, `line` and `step` in buildDrawItem (still open).
- Lead: other uses of `x = __OSs16tof32(p)` may be the two-argument form.

Lane w4 round 5 (cleanliness):
- ml::CVec3 does NOT derive from nw4r::math::VEC3. Retail has both copy assignments out of line: VEC3's copies floats, CVec3's copies words, and a derived class would use its base's. Measured on the whole tree: 0 gained, 108 lost. The casts at call sites stay.
- Effect scene: CFBC8Target and CCA64VirtObj were hand-written vtables of IEffectAct, CTexLoader is CResEntry, CResHolder is CScn, CETrailLightParam is CCol4, the texture tables are the SDK's TPL types.
- CDeviceFont::getFontInfo returns IDeviceFontInfo*, getFontSlotData returns nw4r::ut::Font*. About 70 casts and two copies of the interface are gone.
- CToken values are a union, CfRes slot tables are mtl::fixed_array, CCol4 has operator== (was a CfGameManager function), the walk node pool is typed.
- CriWare functions used by the game are declared in public headers (cri_adxt.h, cri_adxf.h, cri_mwply.h). CWorkSystemPack and CDeviceFile functions are static members.
- Units that need -inline noauto: CfSoundMan, code_80471450, CToken, CSchedule, CMCCylinderGauge. CInfoCf and CVS_THREAD_BATTLE_MAIN would only trade it for a pragma.
- Names guessed from use: attachNodes, the no-disc, read-error and retry messages, drive check, language override, EffectNode fields.
## Batch 61 (2026-12-24, lane w1, fresh reading)

- CSuddenCommu and CfGimmickObject finished. CSuddenCommu: a writable table that one function reads past a store is a function-local static (1.3 moves loads from it like from a const table, not for a table at file scope). CfGimmickObject: three inline members replace eight copied LOD loops; a loop counter coloured before the named locals sits in an inlined function.
- CfCamEvent_1 setupFollowCam and CamEvtCreateSlotObj: values through getters of their exact type (getTargetId, getMainTargetId, getSlotIndex).
- CFlagBuffer: the quest table searches are plain nested loops, target is int.
- Rule: `a && b && c` assigned to a bool gives one bool per step. Hand-written ladders of bools are such chains.
- CTaskREvent::Move and CFlagBuffer::updateItemAvail (one dead `b` each): a memory test with a body that does nothing, `if (x == 0) { (void)0; }`, gives retail's code in both. Probably a stripped debug print or assert. NOT applied: nothing shows which condition was tested.
- Doubts: isVisionFree is written with `? true : false` (the registers differ without it), UIWin_BuildFlagBufRec keeps `u32 i` though retail compares signed. Helper names are guesses.
## Batch 62 (2026-12-24, lane w7 round 4, cleanliness of the libraries)

- About 440 comments on matching history are gone, 17 new shared headers replace private prototypes and struct copies.
Source shape, with evidence:
- SeqSound::Prepare calls the member LoadData instead of writing through a private overlay of the class: exact.
- SoundArchivePlayer::SetupMram calls SetupSeqSound, SetupStrmSound, SetupWaveSound and SetupSeqTrack, and Setup calls SetupStrmBuffer. These members were already in the source as dead copies; the private helpers and the
  stand-in class are gone. Retail inlines all of them.
- StrmSound is 0x10D0 bytes: retail multiplies the sound count by it in GetRequiredMemSize and SetupMram. The last word, field_0x10CC, has no known use.
- Group and GroupContainer (lyt) use Layout::NewObj and DeleteObj.
- btm_sec l2cap_access_req: `is_originator == FALSE || (is_originator != FALSE && cur_service == NULL)` gives retail's double test without gotos. GKI_getbuf is a plain for loop.
- HBM synthesizer inline helpers. GetEnvelopeTime: 2.0 is first in the constant pool and a dead "none" test is left. StopFinishedSeqs and GetDecibel (HBMAxSound): register numbering and pool order. seq.c ReadVarLength, EndTrack,
  SkipEvent, RunMetaEvent, SetTempo, RunMidiMessage, RunEvent, AddToList: the same blocks appear at several places in retail. HBMSEQSetState has the variable-length read written out; the helper changes its registers.
- vi3in1: the byte table lbl_80560584 was the file name and panic text of VISetCGMS, a function nothing calls. It is a stripped function now, with the condition left out.
- nw4hbm math_triangular: AtanFIdx restored (dead-stripped); its constants stand before those of Atan2FIdx.


Kept because retail has it:
- Paired-single kernels (g3d_calcvtx, math_types, g3d_calcview, g3d_transform), the PoolImpl and buffer `void*` of the sound units (SoundArchivePlayer: allocator buffers), MMIO volatile, trace strings of stripped functions.
- mwsfdset aligned table, sTmrConfigKey aligned(8), mwsfd_ver_str, `!= (void*)NULL` in uusb_ppc and OSLaunch (unsigned compare in retail).
- lyt_pane (nw4hbm): the unused 1.0f holds a place in the constant pool. Its user is unknown.


Open:
- `__arraydtor$N` in snd_SoundPlayer is a compiler counter over the included headers. The US number is ours (4226 in JP, then 6103, 6207, 6211, 6217 here) and becomes 6236. Other header patches in the same batch move it again.
- CopiedMatAccess::GetResMatIndMtxAndScaleEx returns mPix and GetResMatTexCoordGenEx returns mTevColor: GetResMatPixEx and GetResMatTevColorEx would fit. The only caller is CScnItemModelNw4r.cpp (monolib).
- btm_default_dev_class: retail's object has 4 bytes, so the source was probably the string macro "\x00\x1F\x00". The faithful gate counts such a literal as packed, so it stays an array.
- HBMBase: the destructor calls go through a stand-in class (VtblObj); HBMGUIManager needs opt_propagation off. Both need a new look.
- cvFsAddDev probably has a third parameter: the caller passes 0.

## Batch 64 (2026-12-24, lane w8 round 3)

- CCollepedia finished. buildPages: retail's jump table comes from a chain of `==` tests around a loop with `continue`, not from a switch. Leads for the same cause: CLibHbmControl::wkUpdate, SArts3042C::syncSlots and getSelectedId, CQstLogList::OnFileEvent.
- CPassiveSkill: refreshSkillCell, handleInput and updateSkillTabs match. refreshSkillCell had a wrong branch: the last two calls belong to the else side only. A pointer coloured before all named locals suggests an inline getter that returns an address (getSkillTable, getLinkedSlot; names are guesses, as is the enum PassiveSkillTypeMsg).
- CMenuGetItemMulti::Init matches (u8 category). Token fields and the skill lock go through the shared getters everywhere now.
## Batch 65 (2026-12-24, lane w4 round 6)

- CDeviceFont: the private header with its own view of the class is gone, the ten copied searches are one inline member (findLayer, name-guess) and the eight volatile re-reads of the singleton are plain getInstance() calls. `sDeviceFontUtf16Buf` belongs to CDeviceFont (split moved). All 25 functions match. The unit stays NonMatching because the order of its .sdata2 differs.
- CScn, CScnMem, CScnFrame, CSchedule, CLibCri::setStreamPanVolume and the scene item classes take real types (CMat44, CVec3, CScnItemCamera, ScnInitParam) in place of byte pointers. New names are marked as guesses.
- CVec4, CQuat, CMat34 and CCol4 do not derive from nw4r types: their copies use words, and no function gains.
- Lead: CTaskGameScnCreateParam is ScnInitParam (0 differences), PartyGaugeRecord has the same layout. Then CScnNw4r::create can drop its void*.
## Batch 66 (2026-12-24, lane w5, fresh reading of library functions)

- sfd_adxt and btm_inq finished. sfadxt_AdjustSync: the end-code loop stands in the function itself (an inlined helper gives its pointer the wrong number). btm_process_inq_results goes through `tBTM_CB *p_cb = &btm_cb`, as btm_sec.c does.
- mpv_mcy OneRef1p, OneRefV2, OneRefH2 and mpv_mc OneRefV2 match: loaded words are shifted in place, a loop walks its own copy of the pointer, the halves of a row are finished one after the other. Declaration orders come from the retail registers. The names line, p and blkEnd are guesses.
- Open: both OneRef4p functions. Proven from the retail schedule: pixels in named variables, sums computed downward, `+= 2` before each of the two stores.
## Batch 67 (2026-12-24, lanes w6 fresh reading and w3 sweep)

- CMdlDynamics finished: pushPole has two variables with the same value (radius, height: the second name is a guess), the solve helpers use `.add(push)`, and ResNode::GetMtxID returns one conditional expression as the ResMat accessors do.
- MPFDrawDisplayList::buildDrawItem 29 -> 2 rows: the sum of the grid offsets is not a named local. The order of its terms was chosen by score.
- CLibLayout and CKizunagram finished: the allocation is an inline member of the region (allocFromFrmHeap, name-guess), the marker code multiplies vectors with the operator.
- CtrlPc::dispatchPadAction matches through CfObjectActor::getActionNo (name-guess), also used by CSuddenCommu and CfObjectImplPc.
- Refuted: other forms of CVec3::operator+= lose 2 to 14 functions and gain none.
## Batch 68 (2026-12-24, lane w10, fresh reading: actors and AI)

- CtrlAct, ocUnit and CfObjectEne finished. Also matched: stepAnimState, adjustPartyArtsLevel, reapplyArtsSet.
- The short virtuals of CActorParam and CBattleState are inline in the headers: retail emits them once, in the first object with the vtable (CfObjectEne). The order in which it emits them also shows which slots share a name (getOwner const, getHateTable: names are guesses).
- CTaskColiManager's queries have overloads that take the points by reference; callers pass temporaries.
- CActParamAnim::addMove is a reconstructed stripped function: retail emits CVec3's += and * right after setAnimOwner, so a function there used them first. updateStepLength was no function, both callers have the code written out.
- Method: compare the order of the weak functions in retail's object and ours. A difference points to an overload, a stripped function or an inline body in the wrong place.
## Batch 67 (2026-12-24, lane w7, CriWare video units)

- The seven video units that other lanes had open (mpv_vlc, mpv_mcy, mpv_mc, mpv_umc, dct_isr, sfd_mpv, sfd_adxt) use the public headers and typed tables now, together with the header changes this needs. Objects are the same as before.
- MpvHn::intraWork is coef and cfgImg is cond. SFTIM_ChkRegularTime and SFTIM_GetTimeOneFrmVideo take s32*, SFPLY_AddDecPic and SFPLY_AddSkipPic take the picture type instead of a pointer.
## Batch 68 (2026-12-24, lane w9, fresh reading: managers and plugins)

- CfTFile, CfMapItemManager and pluginCfs finished. Also matched: NandImageMake, NandDownsample, CfCamFollow::nop2194, VecMath_PushOutBoxMtx, CPartsChangeMan::UpdatePartyState.
- pluginCfs: setMapJumpArea, setMapJumpAreaBox and setWarpArea read their script arguments in the wrong order before (radius and return positions, box size and position, top and bottom). Found by following each argument to the register it ends in. Behaviour changes, now as in retail.
- CfObjectColl::setupVecsState6 takes u32 ids.
- NandSetTag takes void* and copies it to a typed pointer (a typed parameter costs 78 rows): raw parameter still used after the typed copy, as in other functions.
- Names showItem, getTable, CmText_FindFirstEntry3, NandPackFlags, NandPackWeather, releaseEmptyParties are guesses. Doubts: `rate = rate * gain` step by step in nop2194, declarations before the loop in releaseEmptyParties.
## Batch 69 (2026-12-24, lane w7 round 5, library cleanup)

- One public CVFS_IF (device entry points) replaces three private versions in cri_cvfs, gcci and mfci. cvFsAddDev has an unused third parameter: both callers load 0, the callee never reads it.
- ADX header, loop and AINF parts are structs instead of offsets, gammaSet is VIGammaObj[31], OSExec has its partition tables as structs, GXTexture's eleven named constants are literals, HBMBase destroys its real types.
- C_QUATNormalize is a reconstructed stripped function: the constant pool has its values in its order before PSQUATNormalize's. The name follows the C_/PS pairs of the header (name-guess).
- 35 renames. Three from retail texts (MWSFD_Malloc, SFD_SetErrFn, MWSFSVR_IdleThrdProc), three from the JP map, the rest by use (marked). Weakest: SFPLY_StartVideo, SFD_IsMpsTerm.
- Made-up padding removed, which lowers matched data: gPacketSeq 8 -> 2, signal_funcs 0x20 -> 0x1C, gammaSet 0x420 -> 0x41E, _wpadCheckCnt, _wpadSleepTime and _wpadRegisterShutdownFunc 2 -> 1, float_8066C010 8 -> 4.
- Not done for lack of evidence: sud_lib's stripped tag writer.
- Leads: SJRBF_GetFlowCnt into a header, a real file name for code_803A3AE4.c (memory part of the player).

## Batch 71 (2026-12-24, lanes w2 round 7, w4 round 7, w1)

- Names in finished kyoshin units: CUICfManager with its request list, CUIWindowManager's creators, the battle fonts, cf::CHelp, CPresentWin (gift window), the menu state block, the option class CGameOption, CMCGetItemBox and the cf::CfResImpl family. The evidence is what each creator allocates and loads, pane and message ids, BDAT columns and callers. Two older guesses were wrong: requestWeaponModel loads effects and requestWeaponAnim loads sound. Class names CGameOption, CMCGetItemList and CUICfRequestList are guesses.
- CGameOption::init clears itself with memset. The class has no vtable. The old form named the first member with the size of the whole object, which only hid it from the counter.
- ScnInitParam (monolib) replaces two private copies of the scene set-up record.
- Map detail code: file headers, elements, visibility boxes and animation curves are structs. Casts sit in getData<T>(offset) of the headers instead of at each caller. Most member names are guesses, FLAG_PAINT_MODE among them. ~MemRegion still has assignments in its condition, 18 other spellings failed.
- CREvtModelObj::stepSetup writes the KYP search out, stepLoad uses the inline one: the two have different register orders in retail. The section address is an integer sum (offset first), an allowance.
- CAIAction::installEntry and CfCamEventManager::getSlotIndex are name-guesses.
- cfCamEventSdaFloat was two bytes too long: hexdiff did not show it, objdiff did.
- Leads: a const int& local stops the range fold of t == 3 || t == 4.

## Batch 72 (2026-12-25, lane w6)

- yvm2 encodeScrambleSub: low bits kept in their own array, shift and merge in place. CPlane::set casts to VEC3 pointers as CVec3's own members do, which finishes CScnItemCamera.
- CETrail: STRIP holds one SPLINE object (table pointer and the curves of both edges). Evidence: EffFxAllocCubicTable's unused first argument is that object's address and the CETrail constructor builds four separate arrays. All names there are guesses. build 80.5 to 98.7 percent, still open.
- makeObbPlanes (open, 225 to 190 rows): CVec3 operators instead of nw4r calls, as the rest of the file.
- ScnRes_ProjectTracked: a cast would give 10 rows instead of 39, not applied since nothing but the match speaks for it.
- CPartsChange_SubmitSpawnRequest (lane w9): the ladder over the eight part slots is a 16-bit loop that the compiler unrolled. u16 matches as well as s16.
- plugin commands: fade times and volumes, character ids and voice ids were named the wrong way round in pluginSnd, pluginEve, pluginCam and pluginVoice.
- lbl_eu_804FCC78 is CBattleManager's string table, now named @stringBase0 in the US symbols.

## Batch 73 (2026-12-25)

- Lane w10: CtrlObjectParam finished (rebuildArtsSet reads the arts table through getPaletteArt, a name-guess). applyArtsRankUp casts the found object to CfObjectPc: party members are of that class, and a call through CActorParam leaves a weak copy that retail does not have.
- CActorParam::updateStatusEntries passes CMenuBattleDamage::DamageType values. applyDamage still takes int.
- Weak-function order: 60 of 68 open units have retail's order. The other eight point to stripped functions (table in /tmp/xb/team/weak_order.md): CfCam has two of them (after initCamConsts and after recomputeEyeTarget), CfGameManager two, CTaskEnvironment, CActParamAnim, code_800B06A4 and CTagProcessor one each.

## Batch 74 (2026-12-25, lane w7, types and control flow in kyoshin, first round)

- Archives have one type per kind. The sound manager uses CfObject, CVec3 and CMat34 instead of invented view classes.
- The control data of the remote is a class with a function-local static instance (CtrlRemoteData, name-guess): that is where retail's guard variable and its nine copies of the set-up come from.
- CtrlMoveNpc::tickNpcMove is a member, its first state a real pointer-to-member constant. Its compiler name (@18710) is in the symbol files and changes if declarations before it change.
- Gotos became switches, loops and returns. Left on purpose: CCharVoiceMan_Tick (every other form changes at least five registers), HpVoice_PickIdleVoice, HpVoice_CountActiveVoices, HpVoice_CheckIdleGate.
- Five single-use helpers have retail evidence (two exits with a stored result, or a test made twice), see the allowances of the commit.
- Open: voice table in CVS_THREAD_BATTLE_MAIN, casts that go when callers take the archive types.

## Batch 76 (2026-12-25, lane w9)

- CfCam finished. selectDistance matches when cfCamTuneScratch3 is const: its load may then pass other stores. The five neighbouring tuning values are not const, so this is a doubt, the only sign is the order of that load.
- Two stripped functions of CfCam are written back (cfCam_limitLength, CfCamFollow::localToWorld). Evidence: retail's weak functions isZero, abs, length, *= float and CMat34 * CVec3, getLocalMtx stand after initCamConsts and after recomputeEyeTarget, before their first surviving callers. The bodies and names are guesses.
- ItemImpl::getSlotNum, setSlotNum and CfObjectMove::CfObject_getCurrentTarget are inline class members, as their place in pluginCfs's object shows.

## Batch 77 (2026-12-25, lane w4 round 8, monolib)

- Fonts: the font queue uses the list's push_back instead of copies of it, the commands are an enum, and the font info getters are named after the OS font fields they return (texture width, height and format). Colour setters had each other's meaning: setBackgroundColor sets the text colour.
- CFileHandle: read types and flags are enums. UnkClass_80460C34 is zlib's inflate with its real state type. Schedules, effects and pools have typed entries.
- 28 class and variable names replace address names, most used: CLayoutRegion (was UnkClass_8045F564), CLayoutRegionScope, CWalkGraph and CWalker, MpfDrawState, MpfMapPart, LODObjectDraw, LODElemDraw. All are guesses from use. File names are not changed yet, the proposals are in the lane's notes: lib/inflate, lib/CLayoutRegion, core/CEffectPool, lod/LODGXState, lod/LODElemDraw, lod/LODObjectDraw, lod/LODSwing, lod/LODManager, scn/CWalker*, mpfsys/Mpf*.
- ~MemRegion keeps the assignments inside its condition: retail does not read the handle again, and plain statements do.
- Odd source that stays: CSchedule::Update walks the handles through s16*, CResEntry::findName walks by byte offset (other forms change registers).
- The zlib state struct is inflate_state now, so fix_identical_residuals.py and its test look for the new relocation target name.

## Batch 78 (2026-12-25, lane w1, SDK and CriWare leftovers)

- ax_rna finished: AXRNA_SetPlaySw converts the buffer addresses to samples once, criware_8039A8E0 takes a u8 (its only caller passes a constant, so the type rests on the code alone).
- KPADInitEx loops with do-while, as other loops of the SDK: a for hoists the loop constants in another order.
- WUD: __wudSyncVirginStandard and __wudInitDevInfo match. The search for an unused device entry, the simple-sync case and the test for a known standard device are functions of their own (names are guesses). __wudGetInitDevInfo makes the same choice as __wudGetNewDevInfo, but retail takes the address of the control block after the interrupts are off there and before in the other. Whether the original had two functions is unknown.
- Still open: read_kpad_ext, cvFsAddDev, lsc_StatWait, ConstructOpAnalyzeGLGRPacked, WUDiMoveTopOfDisconnectedSmpDevice and ...StdDevice. The Smp one matches only with optimization_level 3 and a cast, not applied.

## Batch 79 (2026-12-25, lane w6)

- MemManager finished: the buffer of allocateImpl, allocate and getTailBuffer is a u32 address, which is what makes retail's two stores to the block count as overlapping. MemBlock::getStartAddr and getEndAddr return addresses too (the return type is a guess from the names).
- CMdlLook finished with the default flags. Its `-ipa off` came from the time of Wii/1.1. A per-unit flag of that age is the first thing to question in a stubborn unit.
- Not applied: a single-use lerp helper in CETrail STRIP::build (54 to 48 rows) and an unexplained cast in ScnRes_ProjectTracked (39 to 10).

## Batch 80 (2026-12-25, lane w7 round 2, managers)

- CCol6System, CUICfManager, CMCCrystalBox, CItemBoxInfo, CfGameManager and the battle voice table: real types and members instead of views, casts, offsets and gotos. All menus go through CUICfManager::addMenu. The two flag-event functions take cf::IFlagEvent*. New names are guesses.
- Each row of the battle voice table is one event with named pools (start, attack, special, by weapon move, by HP ratio, gated).
- CTaskREvent::viBeginFrame has an empty if with else return: the plain form is one instruction shorter than retail.
- Repeated blocks in CMCCrystalBox and CItemBoxInfo stay: these units are compiled for size, where a shared helper becomes a call.
- Open: CBattleManager (61 gotos), casts in callers of the archive functions, about 400 casts in CItemBoxInfo to look at.
- Leads: isEffectReady seems to start the camera move, gmGlobalFlag34 seems to mean "under a roof".

## Batch 81 (2026-12-25, lane w8, menus, text and items)

- Item ids are u16 in the item functions (getId, getKind, CItem_sumFamilyByte6, ShowDetail, SetInfo2Item). That matches CFlagBuffer::updateItemAvail and CMenuGetItemMulti::ShowDetail. BdatGetItemType, BdatGetItemId, ShowEquipped and ShowSlotCounts probably take u16 too.
- CTaskREvent, CPassiveSkill and CMenuArtsSelect finished, CTagProcessor's Proc and TagProcStepMessage match (locals of a case declared at its top).
- Two empty branches in retail (CTaskREvent::Move, CFlagBuffer::updateItemAvail) are written as an empty else-if, probably a debug print or assert of the original. The tested conditions are guesses and marked in the source. nextSlot is a name-guess.

## Batch 82 (2026-12-25, lane w9, script commands, sound, weather, game manager)

- What was called "reload" (code_8016F2E0) is the field weather: the wa_* and wb_* columns of the field map list describe two areas with a weather of their own, the wind columns are wind_M/D/E/N/WA/WB, and the value is compared with the column "weather". Hence CfWeather_* (guessed names) and CfNandWeatherBlock. The arts conditions 11 to 23 are the weather, not the chapter: ARTS_COND_WEATHER_n.
- Sound manager: the float of the stop functions is a fade time. MenuSnd_* functions lose their address suffixes and are named after what the script commands ask for.
- CfGameManager's functions that script commands call have names from those commands (startFade, setFieldBgm, jumpMap, startEvent and others). Clock functions return hour, minute, second.
- ocMsg has two queues of ten messages with real types (yuka and npc). vmOCRegist is declared once, in yvm2.h.
- With real names two workarounds went: six locals in CfWeather_load and a `+ 0x10000` range test in CfWeather_updateWeather.
- CfCam: the tuning values that nothing writes (0, 1, 3) are const. Only 3 is proven by the code. General lead: a dynamically initialised global that nothing writes was const in retail, its loads move over stores.
- Two stripped functions of CfGameManager, not written: a getter or player of a BGM entry's name after func_8007C374, and an "obj" twin of createMapObjectInstance.

## Batch 83 (2026-12-25, lane w10, names and types of the actor family)

- 183 virtual functions of the actor classes have names, the same one in every overriding class, and 71 inline forwarders are gone. Evidence: the enemy setup passes one BDAT column to each setter (size, scale, chest_height, search_range, detects, spike_*, faint_grd, down_grd, anti_state, resi_state, exp, ap), status 0x10 is stopped by down_grd and 0xF by faint_grd.
- CActorMove, CActorStats, CActorStatRates, CActorHate, CElemTolerance, CBattleStateGem replace CActorParam_UnkStruct1 to 6. cf::DamageType moved to CActorParam.hpp.
- CObjectParam +0x34 is the id of the TARGET (script commands getTargetOC and getTargetID read it); CfObject +0x74 is the object's own id. The old names said the opposite.
- CBattleManager called slots of the driver (a CfObjectImpl) through a CfObject cast; these are sweepReposition, resetStateDriver and scanTimelineCount.
- CActorState::mObjectState was unk4. CfStatusEntry was a copy of CBattleStateEntry.
- Guessed names are marked name-guess in the source: atkPhy/atkEth, addPastExp/mUsedExp, addTpForAttack/Damage, getSelectedMove, getBuffSlot/getDebuffSlot, mHeldStatusId, mAttackTimer, attackAngle, CfObject_reset.
- Left neutral because nothing explains them: CActorParam slot 0x348, CBattleState slot 0x50, CfObject slot 0x6C, a few stats fields.

## Batch 84 (2026-12-25, lane w5, CriWare video)

- mpv_umc, mpv_vlc and mpv_mc are finished. The motion code tables are written with two macros, since every loop has the same form. The block copies step their pointers inside the copy macros.
- CFT_Ycc420plnToY84C44 is written anew from retail, but in plain C: the lane's version with an inline `stfdu` macro matches and is held back, because PLAN.md 17.6 wants evidence that the vendor wrote the function in assembler. The function stays open.

## Batch 85 (2026-12-25, lane w3)

- CActorParam's constructor matches: the four tolerance bytes of the stats blocks are a class of their own (CElemToleranceTable, guessed name). The evidence is that the constructor addresses the end of the bytes apart from the flag word behind them.
- spCurParamSub belongs to CActParamData.cpp, the only file that uses it. The JP splits already said so.
- variants.py reports the compile error, not an earlier warning.

## Batch 86 (2026-12-25, lane w2 round 8, names of the object family)

- Virtual functions of CfObject, CfObjectModel, CfObjectMove and CfObjectActor are named after the script commands that call them (command tables of plugin/ocUnit.cpp) or after what they read or forward to. A name without such proof carries name-guess, slots without any stay vfuncNN.
- The entries of the resource table have names (map, preload map, id, lod, object, sound, bdat, effect, tbox, and per party character motion, weapon, weapon motion, battle motion, sound, effect).
- CfObject::ObjectKind names the low bits of mKindFlags. Evidence: spawnMaskedObject creates one class per bit, the script functions isPC, isENE and isNPC test the same bits. Masks above 0xFFFF stay numbers.
- CtrlNpcApi.hpp is gone, its functions are members of CtrlNpc. CfObjectMove::stopSound was extern "C" with three private declarations.
- CfObjectEff::createEffect calls bindPartnerO_ and setTargetObj_ where our source had copies of their bodies.
- Doubts: getActBranch and mActBranch (inferred only), isSameSide (rests on the PC and ENE bits).
- Open: CtrlRemote_TouchBitByArg reads a game flag and CtrlRemote_SetSharedBit writes one, both need names. bindPartnerO_, setTargetObj_, setChild5CFl_ and setEffLockFg_ have odd endings that are ours.

## Batch 87 (2026-12-25, lane w1, engine functions read anew)

- MPFDrawBillLayTex is finished. `__declspec(align(4))` on two u32 tables switched the IR optimizer off in the functions that read them, so every earlier test of a plain conditional failed. Attribute and helper function are gone. Lead: other align attributes without a reason may hide the same thing, and results of variants tried under them are void.
- CScnLightMan is finished. The light is created in a loop over a count of 1, like the ten lights of CScnCameraMan. The count is inferred from the instruction order and that sibling. Its list types were copies of CScnItemList.

## Batch 88 (2026-12-25, lane w4 round 9, monolib)

- The parameter blocks in front of the effect entry blobs are structs with getters, 45 raw offsets such as blob[-0x1c] are gone. Four cast ceilings rise for it: one cast per getter. CSchedEmitterParams holds a union because source and target use the same two bytes differently.
- CLayoutRegion has member names and no written operator=. CMenuGetItemMulti assigned a CSysWin where our source copied member by member.
- The scene collision queries (ScnRes_*) are free C++ functions ScnColi_*. No sign of a class behind them: r3 is never an object.
- Guessed names, marked in the source: ScnColi_IsOutdoor, ScnColi_TestBlocked*, the sScnColi* state, mRangeStart and mRangeEnd (nothing sets them but the constructor).
- Next, alone: 29 files with address names get real names (script move-files-round9.py), adler32.c and inffast.c become two files as in zlib.

## Batch 89 (2026-12-25, lane w5, CriWare video)

- mpv_mcy is finished. MPVMC16_OneRef4p_TuneC reads the pixels one after the other through moving pointers. Doubts: the order of the declarations was found by search and is partly irregular, and `src0 -= 17` followed by `src0 += pitch` stays as two statements because retail adds the pitch late.
- CFT_Ycc420plnToY84C44 stays open. 17612 test compiles over 28 compiler versions give no C form that keeps four separate stfdu, so the vendor probably used inline assembler. No vendor source shows it and the macro alone does not match the function (6 rows left), so it is not used.
- Unmoved by any compiler version or flag set: cvFsAddDev (18 rows), lsc_StatWait (1).

## Batch 90 (2026-12-25, lane w10 round 14, arts and action records)

- CAttackParam members carry the names of the BDAT columns loaded into them (pc_arts, ene_arts, ene_atk). CAIActionSlot, CVisionSub and CVisionSlot say which ids are actors and targets.
- 93 places that copied the object state and tested it call hasActorStatus. Each was tried alone and kept only where the code stayed equal. Three places change with every spelling and stay (CUIBattleManager, CMenuEnemyState, CChain).
- hasActorStatus belongs to CfObjectActor: on CActorState it breaks the code of CChainActor::checkVoice and the string order of four units.
- CHelp_ArtsAttack read the state through a raw offset and a dummy class. With the accessor its object gains a weak getStateData, as its neighbours have.
- Guesses: mOrderTargetId, ARTS_PROC_DOWN_FIXED. unk2B and CVisionSub::field_08 have no evidence and stay neutral.

## Batch 91 (2026-12-25, lane w9 round 14, game manager)

- CfGameManager is finished. The two stripped functions its weak function order asks for are written: a getter of the town BGM name and a by-name creator for CfObjectImplObj. Names and bodies are guesses after their neighbours, marked in the source.
- Its functions, parameters and members have names from the script commands and from what the bodies do. All are guesses.
- "A global that nothing writes was const" is wrong as a rule: sClockFrameOffset and sObjSelectorConeAngle are never written and lose their match as const. Const needs a load that moved over a store. cfCamTuneScratch0 and 1 are plain again, only 3 is const.
- Three ladders are loops, four are assignment chains. CtrlMovePC needs the chain, a loop gives other code.
- probePartnerSegment reads its spot through a const pointer, which gives the load order of retail. Six rows left.
- File name proposals for the next move: code_8016F2E0 to CfWeather.cpp, code_80187F14 to MenuSnd.cpp. CfModel_GetSpeedRate passes on a colour and needs another name.

## Batch 92 (2026-12-25, lane w3, action records)

- CActParamData is finished. The records are read through const pointers, and CActParamRec has its head as first member instead of a base class. Evidence: with the base class evalParamRecord keeps 3 rows, because the compiler moves a load over a store only when it goes through a const pointer to a plain struct. This rules out the base class, not a flat list of the same fields.

## Batch 93 (2026-12-25, lane w2, game flags)

- getGameFlag and setGameFlag are declared once, in kyoshin/cf/CfGameFlag.hpp, with C++ linkage. Evidence for the words: the script commands getFlag and setFlag. The spelling of the symbols is ours.
- GameFlag groups follow the bdat columns and the packed ranges in CtrlNpc.cpp. Tutorial flags follow the table in CHelpManager.cpp, where tutorial n has flag 0x333F + n in every row. The names of single tutorials are guesses and marked so.
- The flags called Collepedia before belong to the named enemies. Ids and object flag bits without evidence stay numeric.

## Batch 94 (2026-12-25, lanes w8, w7, w1)

- Item ids are u16 parameters in all item windows. Evidence: retail masks the id with clrlwi before the calls and never on a compare or copy of the parameter. About 100 casts at the callers are gone. CMenuGetItemMulti is finished.
- The members of the CTagProcessor handlers are inline. Evidence: retail emits them behind the other functions, in reverse class order.
- CBattleManager: gotos became loops and returns where the object stays the same. The gotos that remain are shared exits in retail, and the forms tried there are longer.
- makeObbPlanes takes its centre as a const value. The function never writes it, and retail moves loads of it over stores, which the compiler does only for const objects.
- Four align attributes changed nothing and are gone. The remaining ones switch the optimiser off in functions that retail compiled unoptimised, for an unknown reason.
- Open: rebuildEIBKind2Cells matches with a const_cast. Held back until the getters are const.

## Batch 95 (2026-12-25, lanes w6, w3)

- Every pragma, align and used attribute in kyoshin and monolib was removed in turn and the whole object compared. Those that change nothing are gone. The packed records of CItemBoxInfo.hpp, CtrlObjectParam.hpp and ocBdat.hpp need theirs.
- CfCamFollow::nop07C0: the range test is `0x10 <= mType && mType <= 0x2B`. Wii/1.3 keeps both compares for this form only, as retail does. The align attribute that stood in for it is gone.
- installArtsAction: one shared inline artsFlatIndex, already used by CAIAction.
- fetchAction: retail tests flag 1 twice, the second time with an unused result. A value chosen by the flag, equal both ways, gives this. The variable and its meaning are guesses and marked so.
- judgeAction: retail tests the arts with the drawn position, not with the slot number.

## Batch 96 (2026-12-25, lane w3, NAND manager and event sequence)

- CfNandManager is finished. NandMakeFileName is one function, inlined at both places and stripped by the linker: its strings still stand in front of NandSaveBuild's "name", so it and NandSaveBuild come earlier in the file.
- NandFlushEvts: retail compares the request with 14 and uses no result. Written as an empty branch, the content is a guess (empty branches are allowed where retail shows them). Request 16 has the same constant condition as request 33, where retail shows it.
- Doubt: makeDummyImage and makeEmptyImage have one caller each. Only the second has register evidence.
- CTaskREvtSequence: RequestFinish and EvtSeqMakeTimeText are guessed names for stripped functions. Retail keeps the unused member pointer and the strings "%d:", "0", "%d" of them. The body of the second is a guess.
- The four resource lookups have nested ifs. With them the compiler no longer inlines EvtSeqResolveAnmChr into its sibling, and the call through a function pointer cast is gone.

## Batch 97 (2026-12-25, lane w6, compiler settings)

- The Bluetooth library is two parts. gki, hci and main use Wii/1.1 with 16-byte functions, like the SDK. From bd.c on it is GC/3.0a3.4 with 4-byte functions, one setting for the whole part in place of a pin per file. Any version from 3.0a3 to 3.0a5 fits, 3.0a5.2 does not.
- Eight bte sources were written in reverse order and needed `-ipa off`. They are in retail order now, without the setting.
- Three new files: CScheduleItem, CWalkerPool, BmVoiceTable. Evidence: retail calls small functions there which the compiler would inline within one file, and no private data is used on both sides. Not proven: `-inline noauto` on the whole file explains the same calls. The border was chosen because the game needs no special setting then. File names are guesses.
- CriWare: some units need `-ipa file` and others contradict it, unexplained, so the pins stay per file. The .bss order says nothing about it.

## Batch 98 (2026-12-25, lane w10, real types and linkage in kyoshin)

- CBdat is the singleton class of the bdat tables: getInstance has a static local, retail has its guard byte. Every table is a BdatHeader*, where there were u32, void*, char* and int before.
- The cell reader takes a const BdatHeader*, the five BdatGet*Direct functions a plain one. Evidence: CtrlObjectParam_WriteArtsSlotIn fits only with the first, MakeTplNameSysFile and MakeIconTplName only with the second.
- About 60 functions were extern "C" only because we had given them plain names. They have C++ linkage now. The mangled spellings are ours.
- CWorkThread::isStopped is an inline member, emitted after its first caller as in retail. The name is a guess.
- CSysWin2 is a class the linker stripped. Retail keeps its name, its archive and layout names, in this order. Base class and bodies are guessed after CSysWin.
- HpVoice.cpp: playChange calls the small PickIdleVoice out of line. File name and exact cut are guesses, as for the borders of batch 97.
- What stays and why (volatile in CSuddenCommu, DONT_INLINE of COccCulling::clear, the do/while in CBdat::getFlagValue, memset(this)): retail needs it, forms tried are in the lane notes.

## Batch 99 (2026-12-25, lanes w8 and w2, item getters and window members)

- The slot getters of CItemData and CItemImpl take a const record. getSlotGem does not: with const, CtrlObjectParam_WriteArtsSlotIn no longer reloads the record as retail does.
- 376 members and methods of the item box, equipment, passive skill, kizunagram and arts windows have names. Evidence per class: layout, pane and animation names in the loaders, bdat columns. About 45 are inferred from use and marked name-guess.
- mIdle is 1 when no animation runs. The old comments called it active.

## Batch 100 (2026-12-25, lane w9, gimmicks)

- 2260 uses of placeholder names in the gimmick classes and CTaskLOD have names, with a GimmickType enum. Evidence: bdat columns read into the members and the script commands. Names of the step functions and of the gGimmick globals are inferred from use.
- CfGimmickLodFrame was a second view of the step struct and is folded into it.

## Batch 101 (2026-12-25, lanes w8, w5, w11)

- rebuildEIBKind2Cells matches and CEquipItemBox is finished. It reads the item through a const pointer. CItemData::getGemSlot is const and casts once, because getSlotGem cannot take a const record (see batch 99). The const_cast follows from these two types.
- MSID_JRevDctDense is the public j_rev_dct (Berkeley and IJG frame) with the fast AAN arithmetic, and dct_isr is finished. The variable names are guesses. The order of the declarations and the reuse of variables come from retail's registers.
- tools/coop/wii_iro_dump.py works for Wii/1.3: the listing code is complete in that compiler and only switched off. Objects of the patched copy equal the stock compiler's for 27 units of Wii/1.3 and 8 of Wii/1.1.

## Batch 102 (2026-12-25, lane w9)

- Members of the cameras, CTaskGame, CSuddenCommu, CtrlNpc, CActInput and the object manager have names. CfObjectColl has the enums AreaType, Shape and AreaFlag. Evidence: the setup functions, the script commands and the CfColl*Impl classes. Names taken only from use are marked name-guess at the declaration.
- Left without a name for lack of evidence: CTaskGame unkE0 and unkFC, CfCam unk1D8 and unk252, CfCamEventState unk2C, CSuddenCommu unk28 and unk2C, class UnkClass_805764CC (the object manager, retail has no RTTI name for it).

## Batch 103 (2026-12-25, lanes w7, w1, w3, w11)

- Object movement, resources, sound, script plugins, the quest log panel and code_80135FDC: shared types in their headers, real parameter types, no gotos in code_80135FDC. CfMoveContact is folded into CfMoveReqParam, whose position is the SDK Vec (CVec3 changes CModelDispEquip::dispatchRequest).
- ocUnit movePoint relied on two locals being neighbours on the stack. It is one array of ten points now.
- solveHeadRate matches: the length comes from getLengthXZ, as in the twin block of the file.
- CfMapMineManager: mMsgs is in the initialiser list of the constructor.
- CMenuEnemyState::Move matches and the unit is finished: drawLayout0Flag and hasActorStatus are bool, the detect kind is a switch.
- tools/coop/mutate.py searches the source of one function at random. Its hits are hints, each needs a reason of its own.
- Held: probePartnerSegment. Retail's registers show CVec3::sub one inline call deeper than a direct call. A helper that only forwards gives 0 rows, but nothing shows that this helper existed, so it is not applied.
- One more reinterpret_cast in CfRes.cpp: CfRes_extType returns the typed file data at a byte offset in the archive, before it returned a char pointer.

## Batch 104 (2026-12-25, lanes w9, w3)

- Members of CActParamAnim, CActParamAnimGame, CActInput and the chain classes have names. Nearly all are inferred from use and marked name-guess.
- Fake views are gone: CChainFlag, CChainManager/CChainNode, GlistList/GlistNode, EneOwnerObj. The lists are walked as reslist<CfObject*>.
- Corrected meanings: chain head +0x14 is the heading of the member, +0xC an object id. CChainState is the single turn given to a party member, not a chain attack. CChainActorPc::isLocked is about Sharla.
- Left without a name: CActParamAnim field44C/450/454, 4BC/4BD/4BF/4E0, fireBlendGate, chain head field_9 and field_B.
- CfMapMineManager is finished (its constructor matched in batch 103).
- UnkClass_8027AD70.* holds CChainActorPool. The file name changes in the file-move batch.

## Batch 105 (2026-12-25, lane w2)

- 591 members and methods in 42 menu classes have names. Evidence: layout and animation names in the loaders, bdat columns. Names taken only from behaviour are marked name-guess.
- menu/code_80231950 is CArtsList and menu/code_80272AD8 is CPlayAwardList: RTTI, memory region and archive have these names. The file names follow CItemBoxInfo.cpp and are not in retail.
- CSysWin::isActive returned 1 when no window animation runs: now isIdle. CMenuArtsSelect::shouldStayOpen returned 1 to close: now shouldClose.
- Eight accessors of CArtsInfo are deleted: no symbol in any region and no caller.
- Placeholders left for lack of evidence: CMenuArtsSelect unk288 and unk32C, CArtsList 0x2A4 and 0x2A5, MenuEnemyPanel unk08 and unk10, CMCEffUpPrm unk4, CMCCrystalBox unk2CF and unk2D2, CMCCrystalInfo mUnk52 and mUnk5A.

## Batch 106 (2026-12-25, lanes w4, w11)

- monolib collision, scene models, lights, fog and schedules: members, functions and flags have names, flag words have enums. field_0x words in libs/monolib fall from about 3000 to about 265. Guesses are marked name-guess. Least certain: CScn::mMoveStopped, CSchedule::mTargetAct, CScheduleFlags::mRestart, the slot names of CLightEnv, CScnFogMan::Mode, the entry flags of the collision.
- Hit category 0x8000 means indoors, not outdoors: lights of slot 3 do not follow the time of day there and the directional light is weaker.
- The accessors of CVirtualLight are members now, 75 lines lose their C linkage. C stays for the script interpreter (C units), the runtime, SDK and zlib.
- Kept as retail has it: disableVolume clamps one word past the table (id above 320), ColiExpandCylinder uses the top offset for the lower bound, CScnChrAnm::crossfadeAnim never resets mFadeTime.
- Unknown and left alone: model flag 0x4000, vfuncBC, CVirtualLightObj::mField30, CScheduleFlags::b9, CColiObjCall::field_0x44.
- TagProcMeasureText matches: the widths are an int array that is read directly, the count is an int.

## Batch 107 (2026-12-25, lanes w9, w7)

- CActParamData records and tracks are typed, the state data of CtrlMoveEne is a union with one group per movement state, CtrlAct, CtrlRemote, CtrlObjectParam and IResInfo have names. Left and right were exchanged in CtrlAct (CtrlRemote::decideAction shows it).
- driveTransition takes the ended record as a pointer. It was a u32 with two casts.
- 81 gotos are gone with identical code: CfObjectImplWalker, CfObjectImplEne, CTaskGame, CMainMenu and CActorParam::updateStatusEntries.
- Gotos that stay: CBattleManager (57) and CActParamData fireLeaveEvents and fireLeaveItemMounts (10). Every structured form tried changes the code.
- CTaskREvtSequence and CTaskREvent have names and flag enums, their copied blocks are inline members.
- CPartsChangeMan holds the enemy spawn points and enemy parties of a map, not parts. The record is CfPopPoint now. The class and file names are ours and still wrong.
- Names taken only from use are marked name-guess.

## Batch 108 (2026-12-25, lanes w1, w3)

- FindActorForFileEvent matches and CPartsChangeMan is finished: CfObjectMove::getGroupId(index, slot) splits the packed enemy id, the counterpart of setGroupId. CfObjectEne::CObjectParam_loadRow and CfGimmickObject::GimObjScanIdTable match exactly through it too, and loadRow fixes the order of its two lines. FindPartsElem does not match through it and reads the member. The name is a guess.
- switchSubAnim matches: the start angle and the turned angle are one variable, the walk speed is read through a getter. Doubt: blendFrames is set to 0 at its declaration and that value is never read, like leafRate and leafRate2 in the same function.
- CActParamAnim is not finished: the order of the weak copy constructor of CVec3 is still open.
- mutate.py tries two more kinds of edit: a value through a reference parameter, and an if chain against a switch.

## Batch 109 (2026-12-25, lane w2)

- Members and states of the floor map, collepedia, main menu, tag processor, title, quest list, tutorial, party and battle windows have names. Names taken only from use are marked name-guess.
- The gotos of CMenuPause, CMenuPTGauge, CMenuKizunagram, CItemBoxGrid, CItemBoxLine and CQstLogList are gone with identical code.
- CChain::isRunning and isTryExtend replace the helper chainIsBattleType and two copies of its test.
- Doubt: CItemData::isKind9 is a const read next to the non-const getKind. The badge test needs it (getKind: 5 rows).
- Placeholders left: CTagProcessorBase field_808 and field_80c, CFloorMap field_43.

## Batch 110 (2026-12-25, lane w9)

- Members of the task environment, event camera and models, vision, map effects, spawn poses, AI actions, items and occlusion culling have names. The curves of CREvtCamera have the names the event files use. Guesses are marked name-guess.
- Three views are gone: CTaskEnvGlobal (the task itself), CREvtCamObj (CScnItemCamera), CLibLayoutModel (unused).
- Corrected meanings: "region code" of the environment is the part of the day, the "guest" and "emote model" of CREvtModelMap are the field map.
- Left without a name for lack of evidence: CTaskEnvironment 0xE9 and 0xEA, CItemData 0x04, 0x05, 0x1A, 0x32, 0x33, CfResExtRec 0x00, 0x04, 0x14, CVision 0x15E4, 0x26234, 0x26238, CVisionSub 0x08, CTaskREvent field_0x1B8, CItemBlock mCount08 and mCount10.

## Batch 111 (2026-12-25, lane w4): files get names

- 46 files named after an address or UnkClass get the name of the class whose functions they hold. Those class names are partly guesses, marked in the code.
- No class, named after the prefix of their functions: ScnColi, ScnColiHits, CfWeather, MenuSnd.
- Doubtful: core/CEffectPool holds the template CEffectPool and its three pools, but the functions are SchedRes, EffDrawList, SchedItem, SchedFx and SchedNode.
- The zlib unit is split into adler32.cpp and inffast.cpp, the two files of zlib 1.2.3. They meet where inflate_fast starts. Seven empty headers are deleted.
- Kept: core/code_804F0258 (free functions, nothing gives a name) and effect/code_804CC2B8.hpp (no type of its own).
- Pending patches are mapped with map-patch.py of lane w4.

## Batch 112 (2026-12-25, lanes w3 and w7): CActParamAnim finished

- CActParamAnim is finished. Two dead-stripped functions are written back, getVelocity and getDownhillDot. Evidence: retail emits CVec3's copy constructor and its static dot at those places, with no user left there. Their names and what they return are guesses.
- CPartsChangeMan was two classes: the manager of the spawn points is CfPopManager with CfPopPoint (name-guess). The file is renamed later with the other files.
- Four local declarations of the event sequence functions with a wrong return type replaced by EvtSeqApi.hpp. Further gotos replaced by real control flow, item records typed.
- Held: the comment sweep of round 6. Some comments said a change of form changes the code without a measurement.

## Batch 113 (2026-12-25, lane w9): last placeholder names in monolib core, device and lib

- CView, CViewFrame, CLibHbm, CGXCache, CEventFile, CDeviceVI, LODSwing, CWalker, EffectNode, CfTFile and CfNandManager: members, flags and messages named from their use. Guesses are marked.
- setHbmActiveFlag is now setHomeIgnored: true switches the HOME button off.
- CBM_DONE and CBM_FAILED are guesses from CFileHandle::call.
- Removed: two static members of CLibHbm and one CDeviceVI function that were declared but defined nowhere.
- Members that are only cleared or never used stay unnamed.

## Batch 114 (2026-12-25, lane w4): symbol sizes and .bss names

- 766 sizes (us) and 759 (eu) in symbols.txt included the padding behind an object. They now have the object's own size.
- 48 .bss/.sbss entries per region get the name, size and scope the JP table has at the same place of the same unit, among them CriWare's mwsfd_libwork, mwsfd_init_flag and mwg_sfd_errstr. The numbers behind $ and @ are those of the JP map, the us and eu ones are not known.
- MpvLibWork and SFXZmvGlobal lose a last member that was only padding.
- Matched data rises because objects now have retail's borders, no byte changes. Units whose border would be a guess are left alone.
- CriWare's version strings name the compiler MW4302, WII30Jul2008Patch04, which we do not have.

## Batch 115 (2026-12-25, lane w10): free functions become members

- 926 symbols: functions written as Owner_name(owner, ...) are members of their class now, static ones where they only work on the data of the class. That a function was a member at all is a guess from its use: for a function with the object in r3 the compiled code is the same.
- Kept free, with a plain name: helpers without a known owner (weather, voice, vector and token helpers, plugin functions of the VM).
- One type CfNandCallback for the completion callbacks of the NAND requests. void* parameters with one visible type have that type. 16-bit text is wchar_t.
- Nine headers that only declared these functions a second time are deleted.
- CTagProcessorBase::mBuf stays u16: wchar_t costs three matched functions.

## Batch 116 (2026-12-25, lane w7): comments that say what the code does, simpler forms

- Comments in cf, cfsys, plugin and realtimeevt describe the code instead of the matching work (203 files). "... changes the code" stands only where it was measured on Wii/1.3 (70 places).
- 24 files lose code whose note said the compiler needs it: on Wii/1.3 the plain form gives the same code. Hand-made row pointers are array indices again, declarations stand at first use.
- CPcEffect07: nine functions named after what they do (guesses).
- Bugs of retail itself that stay, each with a comment: addBaseMaxHp compares the amount with itself, pushMove writes one entry behind mMoves, countWaitingOf(0) never ends (no caller passes 0).
- Lead: many old compiler notes in the menu files and CTagProcessor are probably out of date as well.

## Batch 117 (2026-12-25, lane w2): comments of the menu, item and window files

- Comments in 138 files describe the code instead of the matching work. The one "... changes the code" that is left was measured on Wii/1.3.
- 25 structs that nothing used are dropped from CItemBoxGrid, CMenuShopBuy, CMenuCollepedia and CMenuGetItemMulti.hpp. Six declarations stand at first use.
- 1467 needless this-> are gone and the texture resource type is written with its name in 460 places.
- Doubt: isEIBSelectBlocked returns 0 when blocked, its name looks reversed.

## Batch 118 (2026-12-25, lane w10): members without the class prefix, real types for views

- 136 members drop the name of their class. About 30 new names say something the old one did not (tryEngageVision, raiseDamage), they are guesses from the bodies.
- CActorParam_copyAll is written as operator= (name-guess): same code, the callers read as assignments.
- Six structs that were views of a real class are gone (CfObject, CfPadData, CActorStats, TPL descriptors, CtrlObjectParamEntry). Textures are TPLPalette*, fonts are font pointers.
- CMenuLvUp::placeEntry is written with the real calls.
- Tool: sweep.py also starts when nice is already set.
- Refused: a class CQuestTable that makes CFlagBuffer::updateRecord match. Only one of the four functions with the same lookups would use it, the other three match only without it, and it works because it stores the address of a file constant.

## Batch 119 (2026-12-25, lane w1): probePartnerSegment

- probePartnerSegment matches with the subtraction inside a small helper (getDifference, name-guess). Its registers show one more inline level than a direct CVec3::sub, about 18,000 direct forms do not give it, and CfGimmick.cpp has a helper of the same kind. Which function it was is not known.
- Rule for helpers that are used once: accepted when retail shows something the direct forms cannot give and nothing speaks against it, refused when code that does the same matches only without it.

## Batch 120 (2026-12-25, lane w9): types instead of casts in cf

- Save image, voice file names (ml::FixStr<32>), thread states and slot arrays have their types: counted cast and void* lines in cf 294 to 170. Four structs nobody used are gone.
- clearEquipGems and detachIfUsing are inline steps of one loop each (name-guess). The plain index loop differs from retail in registers only, with the step it is identical.
- getNullPtrC returns u32: it takes a flag mask and always returns 0, the return type is a guess.
- What keeps void* or a cast, and why, by file: buffers for files of any kind, records walked by a stride known at run time, zlib callback types, memory handed to the sound library.

## Batch 120 (2026-12-25, lane w4): compilers of the SDK and CriWare, CfPopManager.cpp

- RVL SDK builds with Wii/1.0: every version string in its libraries says (0x4302_145), which is that compiler. The pins of GXBump, KPAD, WPAD and sc are gone, and three functions take the plain expression.
- CriWare builds with Wii/1.1. Its string MW4302 means Wii/1.0 or Wii/1.1. All 149 units give the same objects with both, so 1.1 stays because the analysis tools support it. The two Wii/1.0a pins (mps_dec, mps_del) only served sources written with goto. A plain switch matches with every Wii compiler.
- 30Jul2008Patch04 in the CriWare strings is the version of the SDK, not of the compiler.
- The version is not the cause of the open CriWare functions: same score with five compilers.
- CPartsChangeMan.cpp is now CfPopManager.cpp, after its class.

## Batch 120 (2026-12-25, lane w10): unnamed functions, storeFloat4, locals

- storeFloat4 is ml::CCol4::set. CCollepedia::updateProg works on the page types instead of byte offsets. CTaskGame holds its parent as CProc*, getCfObjectPc takes a CfObject*.
- Names that are guesses: calcMoveDamage, applyBattleEvent, applySelfEvent, isEventBusy, isOnFlaggedFloor, tickBattle (the weakest).
- Texture results stay void* in four menu units: retail copies the result after the null test, so there were two variables.

## Batch 121 (2026-12-25, lane w9): CfScriptManager members

- The 16 CfScript_* functions are static members of CfScriptManager. Names are guesses from what callers put in the slots: map, area (day or night) and event script.
- CMcaFile::mResFile is a ResFileData*, mHasHeader says whether a .mca header stands in front of it.

## Batch 122 (2026-12-25, lane w1): sphereHitsCapsule

- Retail keeps the address of the capsule's start in a register and loads through it. That needs a local `const nw4r::math::VEC3*`, one use through CVec3::add, and the pointer read from the object again. The cast to CVec3 is the one this file uses wherever an nw4r vector pointer comes in.
- isPointInCapsule and segmentHitsCapsule use plain VEC3Add. They do not keep the address in retail either.

## Batch 123 (2026-12-25, lane w4): control flow of CriWare and the SDK

- About 30 library files lost their gotos: they were switches, loops, early returns and small static functions that we had written out. mpvabdec.c went from 4,900 lines to macros for its two repeated steps.
- IPCRequestEx::callback is ALIGN(32): size 0x40, only the first 0x20 bytes are flushed, and the optimizer is off in IpcReplyHandler as it is for any function that uses an aligned member. Two raw opcode blocks are gone with it. An aligned local OSContext would match as well.
- OSPlayTime.c has two empty switches: retail has the compares, what stood in them is not known.
- Helper names are guesses where marked.
- Gotos that stay: one in mpvabdec and the error exits of two scsystem functions (plain forms tried), and those nobody tried yet (MyNandCallback, dvdDeviceError, OSFatal, SetAnmObj, WUD).

## Batch 124 (2026-12-25, lane w9): fields and types

- applyEnemyReward and refreshGauge were the damage floors (table FldDmObjList): both are applyDamageFloor.
- CfEneSetupBuf was a copy of CBattleStateEntry and is gone. CfWalkerCore.hpp was used nowhere.
- Least certain names: mFullDamage, mMargin, actFailRate.
Stays, and why:
- createCommonEffect, createMapEffect return CfObject*: CTaskGameEff::bindIndexedEffect dynamic_casts the result, so
  the declared type was the base.
- CfObjectModel::mModelData u8*: CfResTboxImpl puts an archive in it first, then the model found in it.
- CfResObjImpl: buf64 is addressed directly at each use; setSpec gets the collision data from an archive.
- CtrlAct::aimVoiceOwner and pluginBtl::selectTgt: the cast gives retail's pointer adjustment.
- CActParamAnim::mEventReceiver u32: as IActParamEvent* setActParamParent gets inlined into two functions of
  CModelDispEquip; retail calls it.
- CBdat: file offsets; setBdatEntry and clearEntries take any buffer; decodeValue any cell.
- CREvtMem, CREvtObj operator new/delete, CREvtRecord (EvtSeqOffsetPtr): raw memory and file offsets.
- CREvtLight::setResource, CREvtModelMap::mFileData2/3, CREvtEffect::mEffectRes, sWeaponEffectData: the receivers
  take void*. CREvtEffect::mPtr18: only cleared.
- CREvtModelObj: offsets into a KYP archive. CREvtModelPc: `void* mem` buffers.
- CActParamAnim: the .mca is a byte stream; the last word of a record is a number or a pointer.
- CActParamData::recordBehind: records of different size. fireLeaveEvents: one cast, the list there holds requests only.
- ocUnit: a handle gives a CfObject*, the command needs the derived class.
- CfObjectImplMove: CMat34 against nw4r's MTX34. `(OCSelectorFunc)`: the type of the table takes an int handle.

Wrapper groups:
Made static members: fireLvUpCombo/Mode2/Mode4 -> CMenuLvUp::showLevelUp/showLinkPoint/showSkillLearned (they stand
among the members of CMenuLvUp; names from the panes pic_kiz, pic_at, pic_ps).
Complete groups left as they are:
- code_800B06A4 (gm*, first*Object, next*Object, get*ObjList, about 60 functions, one object manager). Ten forwarders
  have the name and the parameters of the member they call (removeObject, addPopId, initManager ...), so they cannot be
  static members beside it, and the class has no known name. A class of its own around the manager would be a guess.
- code_8009D2CC (getGameFlag, setGameFlag, addFlagEvent, removeFlagEvent, initSharedBuf, getSharedBuf, fetchSharedBuf):
  all serve CtrlRemoteData, but that class is private to its file and its name is ours. 475 lines call getGameFlag.
- code_80135FDC (isMiniMapShown ... isSymbolMarkShown, 10): they read CGameOption, whose own members are in another
  file (code_80296898) far away in the text. Free helpers of the menu file.
- CChainVoice (reset/retire/discard/queryChainVoice): they work on the file's own sChainVoiceId.
- playUISound, stopSoundSlots: two helpers of code_80135FDC, no group.
Xxx_Yyy names left are single helpers, no group: FloorMap_*, CItem_*, CfRes_*, CfWeather_debugName,
CtrlRemote_GetFixedSize1214, CmText_FindFirstEntry3, PlugTime_GetControllerWord, GetItemMulti_*, Tok_*, and the pool
anchors CfObjectActor_PoolAnchor and CfObjectImplMove_PoolFour.


## Batch 125 (2026-12-25, lane w10): one declaration per function, helpers as members

- 57 free functions had two to six hand-written declarations; each now stands once in the header of its unit.
- 35 file-local helpers are inline members of the class they work on. Their names are guesses, retail has no symbol.
- updateWeaponPower, levelUpIfDue, CPartsChange findPartNode, CMainMenu showSubBasePanes and CfMapMineManager minePoint
  stay file-local: they hold string literals. In an inline member the compiler puts a literal into a weak object of its
  own instead of the string pool, and the code changes. So they were not inline members in retail. Good test for others.
- CAIAction.hpp must not include CBattleState.hpp: ocUnit.o then emits its RTTI in another order than retail.
- pushTboxInfo keeps its steps of 0x24, every typed form differs. gGimmickBdatColumns stays const char*.
- CCol4::set is weak in symbols.txt, as an inline member called out of line.

## Batch 126 (2026-12-25, lanes w6 and w9): judgeAction, tagDispatch, field names

- judgeAction: the kinds and values of the two conditions are a small class with `const int& operator[](u32) const`, and the
  outer loop holds `const int& kind`. Retail reads the element again after every call, one unsigned offset for both. The class
  name is a guess. The "" in front of the unit's string belongs to a function the linker stripped (clearArtsName, a guess).
- tagDispatch: CVec3::sub(lhs, rhs) converts its operands through CVec3's conversion operators instead of casting them, one
  inline level more. No other function changes.
- The script VM members, CObjectState (its method names said "set" for clear and for a getter), CActorStatRates (same members as
  CActorStats from hp on), the walker (its "battle leave" opens a treasure chest), the map part header and others have names
  for what they hold. Guesses are marked at the declaration.
- Left without a name, no use tells the meaning: CActorStats field_08/14/34/50, CActorMove unk0/unk7C, CActorParam unk336C.

## Batch 127 (2026-12-25, lanes w2 and w5): plain source in the windows and menus

- 213 files of the top level, menu/ and makecrystal/: declarations at first use, no self pointers, no copies used once. Each
  form was kept only where the object stayed the same. Comments that explained matching tricks for Wii/1.1 are gone.
- Forms Wii/1.3 really needs: the constructors of CMenuGameClear, CMCEffUpPrm and CActorParamSkillTable, CActorSkillSave
  pack/unpack, checkLevelAwards / scanAwardSegmentSlots / sweepAwardSlotPressure, the fraction local in countEIBPages, p2
  before p1 in CTalkWindow.
- isEIBSelectBlocked is canConfirmEIB: it is 1 when the sort menu is open or the selected item can be put on.
- CREvtModel::isLoadDue: every expression stands where it is used, 17 to 11 rows. Left: the load order of mLoadStep and mStep,
  and the step address through At().

## Batch 128 (2026-12-25, lane w8): KPAD and WUD finished

- WUDiMoveTopOfDisconnectedSmpDevice / StdDevice: `status > 1` was `status != 0 && status != 1`. The IR optimizer folds the pair into
  the range test, and in a loop that leaves strength reduction, loop invariants and copy propagation undone. The
  optimize_for_size pragmas and the list local that stood in for this are gone; the text is that of WUDiMoveTopOfUnusedStdDevice.
- read_kpad_ext: a local copy of the data format, shared by all branches, was ours. The format is read in each condition. The
  else-if chain is a choice, retail does not decide between it and nested ifs with returns.

## Batch 129 (2026-12-25, lanes w5 and w10): isLoadDue, members, weak scopes

- isLoadDue: the n-th record of a sequence table is reached through a macro (EVT_SEQ_RECORD, a guessed name), not a member: retail
  loads the table pointer twice. All other uses of the former At() allow the macro too. CTaskREvtSequence is finished.
- 32 free functions with a symbol of their own are members of the class they stand among; none is called on null. Weakest
  evidence: resetObjectSerial, applyLightMan (class members on one side only), getVoicePriority.
- Left free: Scn_SetCurrentScene, getObjectEff, NandImageMake, NandCheckSave (null reaches them).
- symbols.txt: 1767 / 1579 / 1551 (us/eu/jp) inline functions, their strings, template vtables and statics are weak, as our
  finished units emit them. Only the binding in the split objects changes. Not taken: thunks, static locals, RTTI.

## Batch 130 (2026-12-25, lanes w2 (Neon) and w7): lsc_StatWait, MPS_Init, plain source in cf

- Wii/1.1 IRO does not fold a store and the following test of the same member through the same pointer. The code generator
  forwards the constant and deletes the compare, the join label or the else branch stays. This gives the second `li r0,1` of
  lsc_StatWait and the `b next, b epilogue` of MPS_Init.
- lsc_StatWait: the start of the stream stands behind `rdFlag == 0` in lsc_StartRead (name-guess). rdFlag was written and never
  read before, so the test gives it a purpose. The test inside the function without a helper gives the same code.
- MPS_Init: a test with `else { return err; }` is certain from the jumps, what it tests is a guess: mpslib_InitErr returns the
  error it has just cleared.
- cf, cfsys, action, plugin, realtimeevt: declarations at first use, no self pointers, getTranslation and set in place of
  hand-ordered copies. Comments about registers and declaration order were mostly false on Wii/1.3 and are gone.

## Batch 131 (2026-12-25, lanes w8, w9, w11)

- CItemBoxGrid::HandleConfirmBtn matches without the cached local for the category of the tab; the test is a switch over the Category enum. The unit is finished: the extra weak vtable and its name string are dropped by the linker.
- CtrlPc is finished: all functions matched already, the gates pass and the linked image is identical.
- CDeviceFont stays open: retail's constant pool begins with the integer conversions and 1.0f, so a function that the linker removed came first. Its body is unknown.
- snd_StrmPlayer: the optimizer pragmas around LoadHeader are gone, all functions still match.
- New class names are guesses by use: CfObjectManager (UnkClass_805764CC), CArtsComboTimer, CPartyGauge, CmTextCallbackTable, CPadListener. CScnFilter is a timer: frames are added up to a limit, then the callback runs.
- About 220 offset names in monolib and cf stay: padding, members that are only cleared, or no evidence for a meaning.

## Batch 132 (2026-12-25, lane w4)

- Hand-written walks over reslist nodes in monolib go through the container (iterator, size, empty, erase, remove). Exceptions: CProc::wkStandbyLogout, CView::detachRenderWork, the CScnLightMan constructor.
- Sign-bit arithmetic such as `(u32)(-x | x) >> 31` is a plain comparison in 15 units, the code is the same.
- EffectRoot, EffectNode, EffectNodeList and CEffectObj: the members lose the prefixes of the time when they were free functions (EffFx, EffSys, EffObj, EffRender). The names are guesses.
- CWorkSystemCache: 172 bytes of unwind data less, they belong to a function that the linker drops.
- docs/MWCC_PATTERNS.md: three goto rules are marked as outdated, two new rules.

## Batch 133 (2026-12-25, lanes w6 and w7)

- CtrlMoveEne::StepMoveList matches and the unit is finished. The first flag test after the arrival reads `entry[mCurrMoveEntryIndex].mFlags` directly, the pointer to the entry is made after it. The backend makes the pointer a copy of the first address, so it is numbered like a temporary and not like a named local. Worth trying wherever a pointer local has a number that no declaration order gives.
- src/kyoshin: casts that repeat the implicit conversion, locals that only held a member for one use and comments about registers and offsets are gone (about 110 files, code unchanged).
- Names (guesses): CFloorMapMarkerLayout::PlaceCameraMarker and PlacePlayerMarker (the old names were exchanged), CGimmickGlobal::setActorSpeed, CfObjectImplWalker::hideOtherNpcs.

## Batch 134 (2026-12-25, lanes w3, w8 and w11, the last two Neon)

- COccCulling::isRayOccluded matches, the unit is finished. The CPlane helpers isDifferentSide, isWithinDistance, isOnPositiveSide and isOnNegativeSide were ours and are gone: the distances are compared directly. getPointDistance calls nw4r VEC3Dot as CPlane::set does, which is one inline level less.
- catmullRom matches with the scalar on the left (`0.5f * (p2 - p0)`), through a friend operator*(float, const CVec3&) with a scale body of its own. Both are guesses, no other function shows them. The extab of the unit matches since then. The unit stays open: retail's constant pool shows a function that the linker removed.
- CETrail::STRIP::build: 54 to 16 rows, the age is a call of a shared ml::math::lerp, which CSchedAnimItem had as a static function. A getter for m_posA in evalA only gives 10 and was refused, since the same getter in evalB makes it worse.
- g3d_restev: argument asserts in all functions of the file in place of a dont_inline pragma. They compile to nothing, but count for the inline budget. Their exact text is a guess.
- targimpl: __TRK_set_MSR is an asm function like __TRK_get_MSR, the pragma is gone.
- Finding for CErrMesSub::playVoice (6 rows): `T* const& obj = static_cast<T*>(*it);` gives 0 rows, but nobody writes that. The natural source of such a temporary is not found.

## Batch 135 (2026-12-25, lanes w3 (Neon) and w6)

- CWalkGraph::findPathBfs matches: two fixed buffer pointers and two that are exchanged, the same set of locals as testPortalCrossing in this file.
- CBattleState::isStatusActive matches: the element is a local of an enum type, and classifyBattleCommand returns that enum (a guess). `Element` stands in CBattleState.hpp now, CItemBoxInfo uses the same one.
- CBattleManager::updateBattleAction matches: the whole getter chain stands at each use, no cached pointer. CActParamAnim::getActParam is a guessed name.
- CAttackParam::checkUse matches: type and side are locals, as the range type behind them; the radius and the angle go through getRadius and degToRad as in the sibling function.
- The three units are finished.

## Batch 136 (2026-12-25, lanes w2 (Neon), w7, w9 and w10)

- CMenuSymbolMark::Move matches: the map icon helper takes one object and is called in the loop. The shop and target helpers were measured in the same form (18 and 19 rows) and stay as loops.
- CDeviceFont, CTaskEnvironment and code_800B06A4 are finished. The retail link removed one function from each; constants or inline functions that only it can have caused stand in the game. The bodies written for them (getTextWidth, ApplyClock, isFoundArea) are marked as guesses in the source, with the evidence. The user approved this for these three files only.
- CDeviceFont::wkRender starts with `fade = 1.0f`, a value never read: the constant pool has 1.0f first, and the sibling CException::drawExceptionText starts its alpha the same way.
- CViewRoot::invalidCurrent matches and the unit is finished: CView::mPriority is an enum (only fixed values are ever stored in it) and is read through getPriority(), without a local for the view. The names of the enum values are guesses.
- PackedFont::ConstructOpAnalyzeGLGRPacked matches and the unit is finished: the buffer position and the sheet size are read through getters (GetBufferPos is not const, because retail loads the member again after the const GetRemainBufferSize); the sheet size is no longer declared at the top. The getter names are guesses.
- Names: the MenuFx classes are the camera shake (CamShake), several CriWare functions and fields have names from their use and their neighbours. Guesses are marked in the source.

## Batch 137 (2026-12-25, lanes w3, w5 and w10)

- CTagProcessor::renderPage matches: the loop bound goes through an inline that halves its own by-value parameter (`count /= 2; return count;`), so the compiler computes it in every pass, as retail does. The helper and its name are a guess. It is not used in TagProcMeasureText, which halves the count once before its loop and does not match with it.
- CTagProcessor is finished. Retail's object begins with the destructor of ut::Color, so a function removed by the linker stood before the tag classes. The body written for it (writeColorTag) is marked as a guess; the user approved this file as the fourth and last so far. It makes a color and does not copy one: a stand-in that calls SetTextColor also moves the assignment operator of ut::Color to the front, which retail has after stepMessage.
- CfObjectEnumList: two RTTI base lists are local symbols in US and EU, as in JP; the gate then drops the unreferenced QSort vtable as the linker does.
- ScnColi_CalcHitColor and CColiMoverState::clipTri6Plane match, ScnColiHits and code_804B59C8 are finished. Array elements go to nw4r's VEC3 functions through a cast, not through the conversion operator of CVec3. Evidence: of 18 functions in monolib that pass such elements, all match with the cast everywhere and 10 do not match without it. This replaces the earlier decision to refuse the cast, which looked at one function only.

## Batch 138 (2026-12-25, lanes w6, w8 and w10)

- MPFDrawDisplayList::buildDrawItem matches and the unit is finished: `spot` adds its terms in the plain order, and allocateDrawSlot takes the grid position as const parameters in its definition, as makeObbPlanes does with its center. The const keeps the sum passed there apart from the equal sum in `spot`.
- CActorParam::updateStats matches and the unit is finished: CActorStats::add adds eth before evasion, which is the order of the stores in retail, and the second half of updateStats works through a pointer to mCurrentStats. That the pointer was to this object and not to mTotalStats is a guess.
- The coefficient loop of the three block decoders in mpvabdec.c stands once, in mpvabdec_ac.h. Whether the original had an included file or a macro cannot be seen, an inline function is ruled out.
- List walks go through the members of reslist. unlinkNodesByKey and CfPopManager::unlinkParty stay copies of reslist::remove: with one shared body either CBattleManager or the order of functions in two units is lost.
- Weak functions, vtables and RTTI names are marked weak in symbols.txt.

## Batch 139 (2026-12-25, lane w1)

- cvFsAddDev matches and cri_cvfs is finished. The registration is the global function addDevice, which JP still has right after cvFsAddDev; the names are upper-cased inside it (the JP sizes of the functions fit only that way). The spelling of cvfs_upper is inferred from the registers.
## Batch 140 (2026-12-25, lane w4)

- sfmpv_ChkBufSiz matches. The size helper takes the raw picture size and rounds it to macroblocks inside, as mwsfcre_CalcFrmSiz in mwsfdcre.c does; the locals w, h and the int parameters of sfmpv_CalcRfbPlane were ours and are gone. That sfmpv_CalcRfbPlane writes the pitches out at each use is inferred from the registers (locals for them leave 8 rows).
## Batch 141 (2026-12-25, lane w2)

- MpfDrawState::buildDisplayList matches and MpfDrawState is finished. entries and capacity are written twice: first for the whole area behind the header, then for what the lists leave. Evidence: the constant of the division is made before node->itemCount is read, so an earlier division by the same constant stood there, and its stores were removed as overwritten. The helper setEntryArea and the exact value of the first capacity are guesses (a first division by another constant leaves 8 rows, no first entries store leaves 2).
## Batch 142 (2026-12-25, lane w10, round 22, no change of the compiled code)

- CFileHandle::getData returns the u8* it holds; about 55 void* locals and members are u8* now. Eight callers know the record (TPLPalette, ResFileData, EvtSeqData) and convert with reinterpret_cast.
- EffectRoot::startup takes the pool memory as a pointer (CTaskGameEff::mMemAlloc too).
- Elements with a variable index given to nw4r VEC3 functions are written (VEC3*)&arr[i] everywhere. Retail shows this form wherever the two forms differ (10 functions of 18 measured); in the others it is uniformity.
- 23 FmtRow functions of CArtsInfo, six sort functions and CfObjectImplPc::createPcEffect are named after the column, stat or getter in their bodies (guesses). Rows with equal bodies or constants keep their numbers.
- Left on evidence: MpfDrawWalkConfig as u8* (typed, paintDrawNode differs in 20 forms), Coli_GetWorkArea as u32*, getResourceBase as void*.
## Batch 143 (2026-12-25)

- CfResBuffer::partyRebuild matches and code_8018F8D8 is finished. restorePartyPlacement reads the byte through CfGameManager::getVoiceFlag6D(), a weak function in retail (US and JP) and so an inline; its body now stands in the class. The slot loop is an inline of its own (refreshPartyParams, name and existence are guesses: without it 12 rows). partyMove uses the same restorePartyPlacement and stays exact.

## Batch 146: decisions on three functions
- `CFT_Ycc420plnToY84C44`: the step local carries three values (forced by the registers). The four `stfdu` go through `cft_Stfdu`, a one-instruction asm helper like `cft_Dcbz`/`cft_Dcbt` in the same file. C stores leave exactly those four instructions different, because the compiler joins their steps. The unit stays NonMatching: 0x48 bytes of `.rodata` belong to colour converters that the linker dropped.
- `sfmpv_DecodePicAtr`: the one-case `switch` in `sfmpv_ReformTc` is a guess, a `goto` compiles to the same code. The helper split is needed for automatic inlining.
- `CErrMesSub::playVoice`: the mark is written through `u8& blocksView` in all three loops. Only the third loop needs it, the code is the only evidence. The order of the four size constants in `.sdata2` is not explained.

## Batch 147
- `CfObjEnumList::sortEntriesByScreenX` matches and the unit is finished. The entries are read through the existing `fixvector::operator[]`, object first, then the entry pointer. All functions of the file now use the operator in place of `mItems[]`, and all stay exact. The order of the two reads in pass 1 is known from the registers only.

## Batch 148: file names
- 59 units called code_XXXXXXXX (57 of ours, the two chain units) are named after the class or the functions they hold; list, reasons and weak guesses: free functions (ResToken, StagedText, GradQuad ...) have descriptive names. CfSoundMan.cpp is now CfSoundRecord.cpp and LODMemMan.cpp is LODManager.cpp, because the classes CfSoundMan and LODMemMan live in other files, which got those names.
- Kept, no evidence: code_800A3B24, code_80135FDC, code_80274B20, code_8029DB60, code_803BFD20.c.
- code_804CC2B8.hpp is folded into EffectNode.hpp, sfd_tst.hpp (included nowhere, older form of SfdTst) is deleted.

## Batch 149: removed functions of cftyp422_ppc
- The unit is finished. 0x48 bytes of `.rodata` belonged to functions that the linker dropped; four marked reconstructions now hold them (`CFT_MakeYccToArgbTbl`, `CFT_MakeAlp3110Tbl`, `CFT_MakeAlpLumiTbl`, `CFT_MakeAlp3211Tbl`). Evidence: the constants, their order, and the table callbacks of `sfx_cnv.c`. Names, bodies and table layouts are guesses; the YCbCr table is the weakest.
- `CErrMesSub`: no reconstruction written. Building the capsule brings 0.0 into the pool and breaks its order; only functions that return sizes would be left, and nothing but the pool order points to them. The unit stays NonMatching for its `.sdata2` order.
- Batch 148 follow-up: `smell_report.py --check` reported `CfSoundMan.cpp: void* 1 → 3` before the commit. No new `void*`: the path now belongs to the former `code_801C1064.cpp`, whose ceiling was already 3.

## Batch 150
- `CErrMesSub` stays NonMatching: `playVoice` is exact, only the order of its five `.sdata2` constants is open (retail 1.75 0.75 0.1 1.0 0.0). It comes out right when the four sizes are class constants (`static const f32`, defined in the .cpp) that inline functions in the header read BEFORE the definition: getters returning `const f32&`, or a check two inline levels deep. `CActorHate::sDefaultRate` (CActorParam) is the one finished case of that mechanism. Refused for now: it needs four invented constants plus invented header helpers, and nothing besides the order points to them. The straight form, constants defined above `playVoice` and used directly, folds them and leaves nine floats instead of five. Reopen if a header with such sizes or helpers turns up. JP and EU hold the same five constants.
- `code_800A3B24` is finished. Retail's 100000 and -100000 stand before the constants of `probeGroundDown`, which has no 100000, so a function in front of it used both and was dropped by the linker. `hasGroundNear` is a marked guess for it (approved by the user, who preferred it to an invented `farPoint` helper inside the two live probes). The FSqrt assert strings and the 8 extra `.text` bytes are weak copies that retail keeps in CActParamAnim and ocUnit.

## Batch 151: the four open functions are parked
- Each has a known form with the exact code, and each of these forms is refused, because nothing besides the match speaks for it and finished sibling functions contradict it. Common shape in `buildCandidateList` and `updateRecord`: a value that is changed through its address, so that the first optimizer pass does not see a plain local. A search of the first IR dump of 493 finished units found no such use of a plain pointer or integer.
- `CWalkGraph::buildCandidateList` (4): exact with a pointer class whose `operator+=` works through a `T*& base()`. The same class loses the match in 11 of 12 edge walks of the siblings.
- `CFlagBuffer::updateRecord` (35): the counter half is explained by `++(int&)i` on an enum counter. The address of the id table must also sit in a one-pointer temporary. No natural form known, the three siblings read the table without it.
- `CETrail::STRIP::build`: three vanishing instructions are missing at the address of the last curve point.
- `CMenuSymbolMark::addMarkerRowMarks` (42, registers): exact in simulation if the related quest number were still live at the start of the two object loops. No source found.
- Four blind readings by one model family and three by another end at the present structure, so it is probably right. Reopen a function only with new evidence (a header, a container, a helper).
- Cleanup round 26 (four lanes). kyoshin and monolib: casts removed by correcting the type of the member, parameter or return value behind them. nw4r had its first round: `const` in the signatures (five GX and OSFastCast functions too, on the evidence of their bodies), macros that stood for casts are typed locals. `MWSFDPLY` 0x74 is `cnvBottomUp` (its only setter and getter are mwPlySet/GetCnvBottomUp), not `sibSiz`. `func_801135C8` had no counterpart in retail and is gone.
- `CETrail::STRIP::build`: one `hermite` function for both edges in place of two equal copies, 54 to 18 rows.
- Tried and kept: 54 `goto` in `CBattleManager::emitBattleMoveEvents` (retail has each exit once), 10 in `CActParamData`, 10 in `g3d_scnmdlsmpl`.

### Batch 152: CFlagBuffer::updateRecord (CFlagBuffer finished)

- 35 to 0 rows. Proven by retail: one copy of the 28 first quest ids per turn of the table loop, passed by value twice (a named local), and a signed counter that no integer type gives (u32 7 rows, int 102, u16 and u8 58).
- Inferred from the code only, marked as reconstructions in the source: the class around the ids with its `getIds()`, and the enum `QuestTableNo` with `operator++`. No string, symbol or second user confirms them. The three sibling loops keep an `int` counter (the enum breaks them).
- Why this is taken although invented classes were refused elsewhere (entry and pointer classes in `addMarkerRowMarks` and `buildCandidateList`, the constants in `CErrMesSub`): every part has a use in the function as written (the local is read twice, the accessor is how the class gives out its member, an enum counter needs an `operator++`), nothing is there twice or in an order that needs explaining, and the result does not hang on the spelling: 0 rows with other enumerators, a literal bound, a pointer or a conversion operator as the accessor. In `buildCandidateList` the 0-row form needs a copy of a pointer class that has no purpose.
- Reopen if the table class or an enum for the quest tables turns up in another unit.

### Batch 153: CETrail::STRIP::build (CETrail finished)

- 18 to 0 rows. Three types were wrong at once, and none of the corrections shows a gain alone: the weight table has rows of four floats (`WEIGHTS`), not a flat `f32*`; the terms of the curve multiply with the scalar on the left, as `catmullRom` does; `eval` takes the step as an `int`, before the two vertices.
- `EffFxAllocCubicTable` is `SPLINE::allocTable` now: `create` passes the address of the spline, which the function never reads, so it is the object of a member function and not an unused `f32**`.
- Guesses: the names `WEIGHTS`, `allocTable` and `eval`, and the order of the parameters of `eval` (only the registers show it). A record with four named floats gives the same code but needs a second cast, because retail fills the table through one running index.

### Batch 154: cleanup round 27

- `CSchedAnimItem`: the blob pointers have the type of the parameter block that stands before them (`blob[-1]`), 53 casts gone. The CETrail constructor takes that type too and reads it through the accessors of the block instead of raw offsets.
- `SysCacheFetchIndexedEntry` has one declaration with the types its callers show. `CPcEffect07::start` takes the object, not a number. `CGimmickGlobal::findPosByRow` returns a reference (it hands out the address of a temporary when nothing is found, as retail does).
- `CLibLayout::destroyPane` (name-guess) replaces three written-out copies. A second definition of the collision bounds is gone.
- Names: 77 functions and globals after what they do, enums for the flags of `CTaskGame` and `CGimmickGlobal`. All guesses are marked at the declaration.
- `CWalkGraph::buildCandidateList` stays at 4 rows. A form with 0 exists and is not taken: the edge pool as a one-pointer class, read through an accessor that returns it by const reference. Only two other functions read the link list of a region (`expandWalkPath`, `floodFillWalkTable`), and with the same accessors both lose their match (8 to 12 rows).
- `CMenuSymbolMark::addMarkerRowMarks` stays at 42 rows. A form with 10 exists (`object` and `questFP` declared before `row`, a local for the position), not taken: only the registers speak for that order.

### Batch 155: CWalkGraph finished
- `CWalkGraph::buildCandidateList` is exact. The link lists are read through two accessors, `ScnNodeRef::getLinkList()` and `CWalkGraph::getEdge(index)`; `edges` stays a plain `u16*`, there is no pointer class.
- Why this is taken although two earlier exact forms were refused: `expandWalkPath` and `floodFillWalkTable`, which contradicted those forms, stay exact with these accessors, and so does every other reader of a list in the file. `findNodeContaining` keeps the direct access: it takes the base of the lists of the kd-tree, not a list with a count.
- This replaces the entry of batch 154 on this function.
- What stays a guess: the names, and `const` on the local `count` (needed here, absent in the other readers).
- Cause: the result of the first accessor is copied into the parameter of the second. The two sums are different for the first round of common subexpression elimination and equal for the second.

### Batch 156: CMenuSymbolMark finished, no open function left
- `CMenuSymbolMark::addMarkerRowMarks` is exact; `Move` and the other functions of the unit stay exact. The objects of the two id lists are fetched by `getCharacter(i)` and `getPoint(i)`, and points are typed as `CfObjectPoint` where they are read as points.
- The weakest part: two overloads of `storeNear` for a place that is no object, `(id, pos)` and `(id, pos, trackObject)`; the second is only called by the first. Evidence is the inline depth alone: the four calls with a bare position need two more levels than the calls with an object (no level 176 rows, one level 80, two levels 0).
- The middle overload takes `trackObject`, not the matrix. With `(id, pos, posSample)` the code is the same, but then six calls that pass a matrix and `false` should use it too, and each of them loses its match (17 to 27 rows). No call speaks against the form taken.
- Tested for the same two levels and not exact: one shared step for the story / near block that cases 3 to 6 repeat (256 rows and more), helpers for the kind, helpers around the distance (they move the calls with an object as well).
- `getCharacter` is not needed for the match; it is there because it is the same step as `getPoint`.

### Batch 157: cleanup round 28

- `gGimmickBdatColumns` is `char*[]`, because the gimmick code writes a letter into the names; the names are read through a const view, which also gives the second load retail has. `applyBattleDamage` takes two `CfObjectActor*`. The voice queue takes a `CActorMove*`, `setGemTable` the whole table.
- The null of a pointer to member function is `nullptr`; the eight hand-written declarations of `__ptmf_null` are gone.
- `CFloorMap::Draw` without goto: `drawFloorCursor` (name-guess) draws the floor list with its cursors.
- 151 names after what the code does. Guesses are marked at the declaration. Members that nothing reads keep their offset.
- Refused: one shared helper for the gem texture switch. It is not exact at all 14 sites (two menus call it out of line, five read the element again in each case).
- `CEvent1` was a second view of `CToken` (0x1104 is `m_data`), and its two functions stand directly behind CToken.cpp in the link order: one unit now, by inference from layout and order. The script events take a `CToken*` and a `CEventScript*` (name-guess).
- `CRsrc::entry` and the functions of the file cache have the types their callers show. The allocators of the scene root are named after the strings of their regions. `CScnItem::getType` is the inline member that `CScnItemPool` calls out of line.

### Batch 158: CErrMesSub finished, all units match

- `CErrMesSub`: four plain getters (`getPcBodyHeight`, `getPcBodyRadius`, `getTboxBodyHeight`, `getTboxBodyRadius`) above `playVoice`, which calls all four. Accepted by the user on 2026-12-26 as a marked guess. This replaces the entries that keep the unit NonMatching.
- Evidence: a literal gets its place in `.sdata2` when the function that holds it is generated, in the order of definition. `playVoice` alone gives 0.75 1.75 0.0 1.0 0.1; retail has 1.75 0.75 0.1 1.0 0.0. So the four sizes were held by code before `playVoice`. That they were functions, four of them, and their names is a guess.
- Not exact: one function by kind with two out parameters (9 rows at best, about 60 arrangements), by struct (218 and more), by an enum of the four sizes (4 rows), two getters by kind (wrong order).
- `CFlagBuffer::updateRecord`: comments corrected. The enum counter is not forced: an int read through a reference is exact too, with a pointer to the table of ids set before the loop. Both forms lose the match of the three sibling loops, so neither has more support; the source stays. Lookup helpers that take the number by reference: 6 rows at best.

### Batch 159: no object is changed before the link

- The nine `link_transform` entries and their support code are gone; `main.dol` is linked from the objects as compiled.
- `__sinit_` functions are `scope:local` in all three symbol tables. "Retail's is global" only repeated our own table, the image has no names; the entry in `.ctors` keeps the functions in the link. The "Ignored" warnings of the linker are gone with it.
- `CDeviceClock`: the compiler already writes the names our table has. `HBMSEQ*`: the undefined symbols of 2026-08 do not come back, also not with 40,000 more global functions; what caused them then is not known (`docs/MWCC_CASES.md`).

### Batch 160: cleanup round 29, flags

- `GameStateFlag` and `PauseFlag` name the bits of `gmGameFlags` and `gmPauseFlags`; script commands prove about a third of the names, the others are marked guesses. A bit whose meaning does not show keeps `..._BIT_nn`.
- Pad masks use `PadInputFlags`; `CfObjEnumList` has `EnumKind`, `EnumOption` and `Mark`. Shifts stay numbers where retail tests a bit by its number.
- Probably wrong names, for the review of names: `isLeavingMap` tests the flag of the script command clearEventSkip, `isGlobalCamFlagSet` and `CfRes_setE28Mask` work on the game and pause words, `CfRes_getE30` returns `gmPreloadedEvent`, `setPresentationFlag` stops the time.

### Batch 161: cleanup round 30, enumerations for the menus, and new quality counters

- `ItemKind` names the 13 item kinds after their tables. Kind 3 is the gems (`BTL_skilllist`, `ItemKessyouImpl`) and kind 9 the crystals (`ITM_crystallist`); the old names called 3 a crystal.
- `cf::CharaId` names the characters 1 to 8. The code shows 1, 4, 5 and 7, and 3 with 8 as one column; 2 and 6 follow by elimination. Ids from 9 up stay numbers.
- The states of the menu windows are enumerations of their class; all names are marked guesses.
- `smell_report.py` counts copied blocks, bare case numbers, raw masks, names like `temp_r3`, names made of offsets, and whole numbers used as truth values (the last one is shown only). Today's counts are the ceilings; they may only go down.

### Batch 162: cleanup round 29, types and casts

- The save slot had three descriptions: `CfNandSaveBlock` with `CfNandSaveBuf` is the one that stays, after what `CfNandSaveImage::build` writes. Wrong fields: the "award record" was the party, the "gender" the area id, the "class index" the flag of a finished game, the "character id" the level.
- Effect files are `SchedResData*` and motion files (`.mca`) `ActParamStream*` from the loader on. Lookups in an archive return `void*`, because they return a file of any kind.
- `CfMapObjList` holds `CfObjectObj*`; `ml::CSphere` (a guess after `CPlane` and `CAABB`) is what `testSphere` reads.
- `onBattleChange` and `fireLeaveEvents` keep their `goto`: five and nine forms without it do not match.

### Batch 163: findings of a clang audit

- `run.py prototype-gate` compares every caller with the definition through clang's PowerPC IR and runs in the checkpoint. No difference is left. Four units are not covered, clang cannot parse them (`docs/PC_PORT_RISKS.md`).
- The start conditions of `CActParamData` return what the members they call return, and take the three parameters of their table. The casts that stay in the table are for functions that return `bool`: retail does not widen the result.
- `FxSoundSlot` used a private copy of `AxManager`; the real class has the inline member now. Its name `IsAuxFadeFinished` is a guess, its range check and file name are retail's.
- Values that retail works out and never uses stay, each with a comment.
- 60 literals stay writable: they are patched in place, or `const` changes the code (`CToken::matchKeyWords`).

### Batch 164: review of the guessed names, and enumerations for the battle and the objects

- A fresh reader compared about 2,400 functions with their names: 85 said something the code does not do, 28 were too narrow or too wide, 49 said nothing (`call82C48`). All have new names. No string proves any of them, the marks stay. Examples: `dispatchItemLoad` sets the state of an actor (`setActorStatus`), `playVoice` of the chain camera marks what hides the target, `cursorUp` and `cursorDown` of the passive skills were exchanged.
- `CErrMesEntry` is `CChainCamera` and `CErrMesSub` is `CViewBlockers`; neither has to do with error messages. The files keep their names for now.
- `cf::BattleStatus` names 221 status ids after what the code does with them; 253 uses of ids whose meaning does not show stay numbers. AI conditions, results of a move, flags of an actor and the states of the gimmicks are enumerations too. Row ids of tables stay numbers.
- Least certain: the types of `CSuddenCommu`, some result flags of a move, `ACTOR_FLAG_IMMOBILE`, the reasons of the AI.
- Doubtful names that nobody could improve are listed here: `validateHeap`, `dispatchScnCmd`, `closeEIBSortMenu`, `windowGate`, `isBattleType` of `CChain`.

### Batch 165: copied blocks of CItemBoxInfo.cpp

- The compiler flag decides whether a repeated block can have been an inline function. Measured on Wii/1.3: with `-O4,s` an inline function used twice or more is expanded only when it is tiny (about 6 calls, 2 stores, one small `if`), a bigger one becomes a separate function. Retail has none in these units, so their large repeated blocks were text there too, and stay. With `-O4,p` every inline function is expanded, whatever its size.
- `CItemBoxPage` got `SetItemId`, `SetKind` and `SetRank` (38 sites in four units) and one `Clear` for all of them, `GetFilledItemId` covers 14 sites. The names are guesses.
- The formula `0.01f * ((100.0f + rate) * value)` stays written out at its 101 sites: a helper fits only the 64 without a bonus.

### Batch 166: cleanup round 35, monolib

- The flags of the LOD classes, the states of the file, NAND, font and movie tasks and the kinds of the effects are enumerations now; every name is a guess. `CEffectObj::mBlendMode` was no blend mode, it says how the nodes are shown and turned (`mNodeStyle`).
- No global is declared `extern` in two files any more.
- Comments about registers, instructions and the order of the code are gone. The diff of this batch holds them; whoever breaks such a place sees it in the land gate.
- Left: lead bytes of Shift-JIS, constants of algorithms, bits and effect types of unknown meaning, padding.

### Batch 167: cleanup round 35, menus, battle code and copied blocks of the engine

- Flags and states of the actors, moves, cameras, gimmicks and battle results are enumerations now, most local variables called `v1`, `tmp` or `r5` have a name. Bare masks in the battle code went from 1344 to 43, unnamed locals from 553 to 37. All these names are guesses and marked.
- Blocks copied inside a unit became helpers where every function stays exact (`endBattleStance`, `haltAct`, `getGuardStateBit`, `setupBillLight` and others). In `-O4,p` units every inline function is expanded, so the match says that retail may have had them, not that it did.
- Three foldings were exact but only with a tuned order of declarations or a reference for its own sake. They were left out: the sphere movers of `CColiMoverState`, `scaleRandomly` of `LODSwing`, the cylinder normal of `CColiObject`.
- Odd code that retail has too: `!mListFlags & LIST_NO_WAIT` in `CtrlMoveEne::StepMoveList` (the `!` binds first), and `CVision::routeSlotFx` tests the bit of tile 2 for a change of target.
- Not named, because their use shows no meaning: about 25 camera flags, the arts flag 0x8, the result flag 0x20, the `CfObjectImpl` flags, the status ids 0xEA to 0x10C.

### Batch 168: copied blocks in eight menus

- 1600 lines of copied blocks went down to 454 in `CFloorMap`, `CMenuGetItemMulti`, `CMenuBattleCommu`, `CMenuKeyAssign`, `CMenuEnemyState`, `CMenuVision`, `CMenuMapSelect` and `CCol6System`. All units are `-O4,p`, all functions stay exact, the names of the helpers are guesses.
- Six helpers write to a variable of the caller by reference, because the forms that return the value are not exact. Six members are not declared `inline`: an `inline` member would address its strings on their own, and retail addresses them from the string base of the caller. The linker drops the spare copies.
- Refused, because no form is exact: the marker loops of the map, the pane lists of the item window, the target info of the enemy window, the reached level of the colony. The two help blocks of `CMenuKeyAssign` call different functions.

### Batch 169: cleanup round 36, bare numbers, padding and names of members

- More enumerations at places that still had numbers: animation flags, sort orders of the item screens, quest states, tension levels, tutorial pages, entries of the main menu, the requests of `CObjectState` and the flags of `CfObjectImplBase`. All names are guesses and marked. Weakest: `FLAG_AIM_SUSPENDED`, `FLAG_PARTNER_TALK`. Flag 0x400 has two names, because the player and the other objects use it for different things.
- 263 members nobody reads or writes are `pad_NN` now. Members that are written and never read keep their old names, also three file records (`SchedResData`, `ColiFaceChunk`, `CScnEnvLgtAnimCtl`).
- No number is cast to a GX enumeration any more. `CDrawGX.cpp` named two wrong enumerators of the same value.
- The compiler decides two spellings: `kind < ITEM_KIND_ARTS + 1` in `CItem.cpp` and the plain 0 beside `QUEST_STATE_FINISHED_A` in `CTutorialFlags.cpp`.
- Stays bare: tables from one number to another, steps of algorithms, camera flags, status ids and enemy families of unknown meaning.

### Batch 170: a second reader for the doubtful names

- 154 names that were wrong or empty say what the code does now. The largest groups: the "damage queue" of the battle screen shows the rewards after a battle (`CMenuBattleRewardQueue`), the Top/Bottom colours of the item boxes are the black and white colours of the texture stage, `visionSharedStateFlags` is the flag word of the play clock, an item box entry holds a skill and its rank.
- `CErrMesSub.cpp` is `CViewBlockers.cpp`, `CErrMesEntry.hpp` is `CChainCamera.hpp`, after the classes in them.
- `LODManager::handleViewUpdate(int)` was declared and never defined. It is gone.
- Least certain: `gCfTPlayClockFlags`, `CVision::resumeBattle`, `stopPump`, `lastHitNumber`, the effect types `TYPE_VIEW_COPIES`, `TYPE_VIEW_BANDS`, `TYPE_VIEW_FAN`.
- Kept: names of functions that exist twice in retail with the same body, `validateHeap` (no proven purpose), `getValue08` and its family, `isSpecialKind`, `unlockLevel7/10`, `mCarryArmFlag`.
- Lead: `CUIErrMesWin.cpp` holds the methods of `CChainCamera`.

### Batch 171: nullptr

- Every null pointer in the game code and monolib is written `nullptr`. Clang listed the places (`-Wzero-as-null-pointer-constant`, about 10,800 in 563 units), and `nullptr` is a macro for 0 in this tree, so the compiler reads the same tokens. 75 places used `NULL` as a number (`itemId != NULL`, the answer of `dispatchById`); they say 0 now.
- The SDK, nw4r, CriWare and other libraries keep `NULL`. New game code: `nullptr` for pointers, never `NULL` or a bare 0.

### Where the cleanup stands after batch 171

What stays, and why:

- Copied blocks: most are text in retail. In `-O4,s` units an inline function used twice is only expanded when it is tiny, so the large repeated blocks there (`CItemBoxInfo.cpp` first) were copies in the original. In `-O4,p` units copies may have been functions. 19 of them are done, with the refused foldings at batches 167 and 168; about 1,800 lines in 40 smaller `-O4,p` units are the next round.
- Bare `case` numbers: tables from one number to another, steps of algorithms, and ids whose meaning the code does not show (status groups, enemy families, camera types, award ids).
- Bare masks: single bits nothing explains, and bit arithmetic (random numbers, CRC, inflate).
- Names after an offset: members that are written or copied and never read, and three file records.
- `goto`, inline asm and `register`: retail shapes, with their reason beside the code.
- All enumerators and most names are guesses. No text in the game confirms them; the marks stay.

Leads that are still open: the camera flags; the methods of `CChainCamera` in `CUIErrMesWin.cpp`; colour pairs in seven files (notes of batch 170); effect types 9 to 11; `CLayoutRegion::validateHeap`; the `getValue08` family. `clean_tier.py` cannot find the source of about 10,300 finished functions, so its "clean" number covers only a part.

### Batch 172: copied blocks, second round for the units built for speed

- About 800 lines of copied blocks went away in 40 `-O4,p` units; 23 of them have none left. Everything stays exact. Several copies were the hand-expanded body of a function that exists: `CChain::reset` in the constructor, `CMat34::setRotY`, `getMoveRate`, `SinRad`/`CosRad`, `getOptInt`. All names of new helpers are guesses.
- `isInsideClose` returns int like the checker functions it calls; as bool the code changes. `setBoxSize` takes its size by value, retail makes the copy. `readButtons` of the main menu is exact for two orders of its locals out of five; the order is that of its parameters.
- `CREvtMovie::mStartedPaused` was the wrong way round, it is `mPlaying`. The comments of the four value filters of `CfObjEnumList` said the opposite of the code.
- Refused, every form changes the code: the operators of `yvm2.c`, the chain cases of `CAIAction`, `CDeviceFile::findInPack`, the cone tests of `LODManager`, closing the gaps in `CMenuGetItem`, the text functions of `code_80135FDC`, `CGimmickGlobal::teardownAll`, the story mark of `CMiniMap`, the vectors of `CActParamAnim`.
- With this round the folding is finished: copies that are left were tried, stand in `-O4,s` units, or are declarations and file layouts. Not tried: the clear and release of `CEffectObj`, the skip of a proc in `CColiProc`, the start of the `LODBillboard` draw, the setters `CMat34` and `CMat44` share.

### Batch 173: leftovers, the end of the cleanup rounds

- The colour pairs of seven more files are called Black and White, unused members of the menus of batch 168 are `pad_NN`, `CFloorMap::ScrollUp` and its siblings are `MoveView...` after what they do. Stale comments in 68 files are corrected.
- `readButtons` of the main menu: its callers declare their locals in the order the code had before the helper, not in that of the parameters as the note of batch 172 says.
- The switch that picks the picture of a crystal (`atr_type`) stands 14 times in the tree. Only one of its units is `-O4,p`, and that one has a helper already, so the copies stay.
- Checked for the closing list: every `-O4,p` file with copied blocks was worked on. The round announced at batch 171 was batch 172; `CItemBoxInfo.hpp` (84 lines) is declarations of two classes.
- Casts and `void*`: the reasons for the ones that stay were measured in the type rounds. They are downcasts, resources of any kind, lists whose stride is known only at run time, allocators, file and task interfaces, and forms without the cast that change the code.
- Not a goal and not built: jp and eu.

### Batch 174: the clean tier sees every function

- `clean_tier.py` could not find the body of 10,340 of 14,751 accepted functions, because it went by the `function` label of targets.json. The new `tools/coop/def_index.py` finds the body from the compiled symbol, in the unit, in a header or in a macro. No function is unlocated now: 13,411 are clean, 725 are not (project 473, nw4r 252; the old report showed 339), and 615 were written by the compiler and have no body.
- `rename_syms.py` keeps the `function` label in step with the symbol, and `--labels` refreshed all of them once. `_display_name` in `tools/coop/lib/targets.py` still writes the old form and has to land on its own.
- The style counters were run once over nw4r. Most hits are in the public decompilation of the same library too, so nw4r stays out of the ratchet. A few real finds are left for a small batch: three `BUFFER_` flags, three `WaveFile::FORMAT_` cases, five `G3dProc` parameter lists.

### Batch 175: one writer for the labels of targets.json

- `function_label` moved to `tools/coop/lib/mwcc_demangle.py`; `targets sync` and `rename_syms.py` both use it, so new rows get the same readable label. 24 rows named a source file that no longer exists or no longer holds the function (`code_80228DE4.cpp`, `ColiLodXform.cpp`, three `CfCam...Intf.cpp`); they point to the right one now.

### Batch 176: yes or no is bool, camera flags and colours

- Functions that answer yes or no return `bool` in the whole game code (scanner 1133 before, about 90 after), with their families, the members behind them and the tests of the callers (`if (isDead())`). The compiled code is the same everywhere. What still returns a number has a reason: 25 script commands (they return the count of values), the entries of `sColiTestTable`, `isEntryPaused`, `isTalking`, `isCylinder`, `isAwardEarned`, which differ as bool, and `isLit`, which returns a float.
- Wii/1.3 tests a bool result with `cmpwi`, like an int. A `cmpwi` after a call is no evidence for int.
- Names that say something else than the code and are still open: `CMenuArtsSelect::isSlotAvailable` (true when it is not), `CSelShopWin::isShopWinAnimActive` (true at rest), `CMenuLandTelop::isIdle` (tests the mode of system messages), `CTitleAHelp::isActive` (returns `mLoaded`), `CfRes::isLocalResReady` (three states), `isSegmentBlocked` (a count).
- Camera and follow flags are named where their use shows the meaning; the colour pairs of the vision, affinity and help windows are black/white or top/bottom; three path kinds of effects are named.
- `CCollepedia.cpp`: the openings of `onCancel` and `onConfirm` are equal text now, so the counter of repeated blocks sees them. A common helper is not inlined.

### Batch 177: tests of a yes/no function read like one

- `isDead() != 0` and `hasActorStatus(..) == 0` are `isDead()` and `!hasActorStatus(..)` at the 671 places where the function returned `bool` before the last batch. Locals that only hold such an answer are bool.
- In four functions a local keeps the answer as `f() != 0`: `collectShownObjects`, `removeByPopTime`, `changeLeader`, `updateGround`. Without the comparison the code differs, so they stay.
- `== false` stays in `CDeviceException::wkStandbyLogout`, `CChainState::advance` and `canStart`: with `!` the two branches swap.

### Batch 178: leftovers of nw4r

- `AxfxImpl` is a real member of the Dpl2 sound effects; it holds the heap and a counter (8 bytes), each effect keeps its own `mIsActive`. Three casts and a view struct are gone. `FxChorus`, `FxDelay`, `FxReverbHi` and `FxReverbHiDpl2` were changed along with it; no unit of the game builds them, they were compiled by hand only.
- `StrmSound`: the stream buffer is at 0xED0, not at 0xECC. Enumerators and constants that existed already stand in place of numbers; casts whose cause was a wrong type are gone.
- The dirty functions of nw4r went from 252 to 246. What is left was read by cause: buffers and callbacks with `void*`, asm, `const_cast`. Most of these lines are the same in the public decompilation. nw4r is done.

### Batch 179: the first round of fresh readers

Readers who did not know the code went through it file by file and asked what each function says it does. No counter had shown these finds, and they were not getting thin in the `.cpp` files.

- Names that said something else than the code: the move pipeline of `CBattleManager` (`calcBattleDamage` worked out a heal), the AI targets (`TARGET_ENEMY` was the actor itself, `TARGET_OWN_SIDE` its opponents), the `IActParamEvent` family (`matchIdSetRegion` switches collision, now `onSetColi`), the object list filters (named for what they throw out), the cursor functions of seven windows (up and down swapped with left and right), the local for button A in 14 handlers, `EVT_NONE` of the engine (ends a thread, now `EVT_EXIT`), `CView::hasCurrent` (true when the view is not current).
- Numbers with a meaning: 41 scene commands, the kinds of resources (two enumerations for the same thing are one now), about 150 AI filters (two copies are one), skills, party commands, camera kinds.
- 600 symbols renamed. New names are guesses from use and marked where the evidence is thin.
- Dead files of monolib removed, five statics declared as arrays of two are single objects, which corrects their sizes in symbols.txt.
- `rename_syms.py` applies all pairs at once, so names can change places.
- Forms that look odd and are retail are listed in the notes of the code (`updateBattleBgm`, `isFileIdle`, `isSegmentBlocked`, now `probeSegment`, returns a count).

### Batch 180: shared headers

- `harness_catalog.hpp` and `.h`, headers of the decompilation that 193 files included, are gone. About 20 `...Api`, `...Symbols` and `...Imports` headers are dissolved: a declaration stands in the header of the file that defines it.
- `code_80135FDC` is `MenuUtil`, `code_800A3B24` is `cf/CfGeometry`, `CtrlRemoteData.cpp` is `cf/CfGameFlag.cpp`: what was called control data are the game flags (`CfGameFlags`). The file names are guesses after the contents.
- Helpers named after what they do: `BdatGetStrByTableKey` (was `BdatTouchStringCell`), `PaneSetTevColor...`, `TextBoxSetColor...`, `RevealMap`, `ShowCol6Parts`.

### Batch 181: fresh readers, second round

- Seven more readers went through the game code: items and awards, voices and event sequences, the menus, the item and party windows, monolib's core and devices, scenes and lights, the small files and the plugins. About 1900 symbols have a name after what they do, wrong comments are gone and numbers have enumerators.
- Voices: a line is named after its event (`playJumpVoice`, `playLevelUpVoice`, `playTpVoice`, `playEncounterVoice`, `findEnemyHitVoice`, ...).
- The members of the menus share one set of names for their steps (`beginOpen`, `waitOpen`, `handleInput`, `waitClose`). Some copied blocks are equal text now, so the limits of five files for repeated blocks rise.

### Batch 182: fresh readers, third round

- Seven new readers went through the game code and monolib a second time, settled the open leads of the earlier rounds and counted untrue names apart from polish. Untrue names are rare now in the menus, voices, plugins, devices and core; they were still common in the item boxes, the skill table, `CtrlObjectParam`, `CtrlAct` and the walk graph, which had been read less.
- Things that said the opposite: `SCN_COLI_OUTDOORS` and the outdoors flag of the movers mean indoors, the update functions of the resource grid free files, the two halves of the skill table had each other's names.
- Enumerators for the skills, statuses, action ids, effect slots, equipment slots, times of day, files of a map archive and pad buttons in place of numbers.
- Odd in retail and kept: `CfObjectPoint::setPosXZ` tests for the scene the wrong way round, so its height stays -1.

### Batch 183: files and classes

- 24 files have the name of what they hold (`EncounterVoice`, `TpVoice`, `Subtitles`, `CQuestData`, `CScriptObjectTable`, `CMapSounds`, `CfPartyCommandPick`, `CVisionTell`, `LODCurve`, `ViewFan`, `ViewBands`, `ScreenTint`, `ViewCopies`, `CScnEnvLgtAnim`, `CColiWork`, ...); no replaced name stood in the image, where it has one (`CfObjEnumList`, `CChainMember`) that one is used.
- The class called `EffectScene` was one node and `EffectNode` the list of them: `EffectNode` and `EffectNodeList` now. `CActorParamStatusTable` is the table of skills: `CActorParamSkillTable`, with `CActorSkillSlot` and `CActorSkillEntry`.
- 17 headers that only passed others on and 18 empty files are gone, includes stand at the top of the headers, unused forward declarations are out.
- The limits for `LODCurve.hpp` rise by two casts that moved there from a private header, where the counter does not look.

### Batch 184: closing round of the reading

- What the third round had listed as open is settled: the dense files of the game core, the windows, the leads across areas and the last classes of monolib with a name for something else (`EffDriftTable`, `EffLifeTable`, `MpfSwayChain`, `MPFDrawSprite`, `CSchedAnim...` after the member that they fill).
- What was called flinch is the dodge (`ACTION_DODGE`): it starts only when an attack fails its hit roll. `PlayAward` names every award number that the code raises.
- Reading ends here. In the last round untrue names were left mostly in details; the reasons for what stays are below.
- Stays without a name, as nothing in the code shows the meaning: `CActorStats::field_08`, statuses 8, 0xA, 0xD, 0xE, 0x30, 0x5E, 0x77, 0x99, skills 0x1B and 0x1C, quest genre 3, game flags 0x3212 and 0x3213, talk motions 0x21 to 0x2A, `CScnBloomView::mUnk50`, camera flags 0x20000, 0x200000 and 0x2000000, voice and interface sound numbers, enemy ids that are only compared.
- Stays in its odd form, as the plain one compiles differently: the bit tests `(x >> n) & 1` with a comment beside them, `CScnRootNw4r` callbacks, `CSchedule::StepTime`, the scroll bar and translation copies in `CFloorMap`.
- Likely mistakes of the original, kept with a comment: `CfObjectPoint::setPosXZ` (scene test the wrong way round), `CScnBloomBase::extractBright` (tests the wrong pointer), `ColiTestRayBox` (half segment read as inverse direction), `CfResBuffer::waitVoice` (its test is always true), `BuildWeaponRec` (compares the damage rate before it is set).

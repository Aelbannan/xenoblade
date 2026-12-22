# b8-nearmiss (worktree HEAD 1a205eb05)

`tools/coop/targets.json` is excluded from every patch: replay the renames below with rename_syms.py, or take the
symbols.txt part from config-latest.patch and run the renames for targets.json only. Gates below were run on a full
worktree build (link of main.elf fails as at HEAD on unrelated undefined symbols).

## kyoshin/cf/object/CfObjectColl: NonMatching -> Matching (flip is in config-latest.patch)
- before 78/78 but 5 functions out of order; after 77/77, extab/data MATCH, size PASS, order equal to retail.
- needs three patches together: 001, HEADER-REQUEST-CfObject, REQUEST-CfObjectEff, plus the Coll/Eff .text split move.
- armAnimSlot0/0N/UVF41 and armAnimSlot1/1N/UVF44 are overload sets. MWCC emits inline virtuals in reverse
  declaration order, but the members of one overload set forwards (probe confirmed; vtable slots stay in declaration
  order). That is retail's order for both weak groups. The third overload is `()`: its real parameters are unknown
  (body ignores them). CBattleManager's slot-0x100 call goes through a CfObjectImpl, so it is not evidence.
- CollObjHasFlag64Bit5 belongs to CfObjectEff: each object unit opens with its own downcast helper, and it is first
  in Eff once the boundary moves by 0x1C. Allowance for the lander: `split:` for 1 function moved Coll -> Eff.
- volatile read of field_0x158 replaced with a const reference local (Wii CSE does not merge const and non-const loads).
- CfObjectEff (another worker's file): 52/52 -> 53/53, its 1-byte extab diff is unchanged.
- HEADER-REQUEST: CfObject.hpp, CfObjectMove.hpp/.cpp. Whole-tree report compare: no function lost.

Renames:
CfObject_armAnimSlot0N__Q22cf8CfObjectFUlUl=CfObject_armAnimSlot0__Q22cf8CfObjectFUlUl
CfObject_UnkVirtualFunc41__Q22cf8CfObjectFv=CfObject_armAnimSlot0__Q22cf8CfObjectFv
CfObject_armAnimSlot1N__Q22cf8CfObjectFUlUl=CfObject_armAnimSlot1__Q22cf8CfObjectFUlUl
CfObject_UnkVirtualFunc44__Q22cf8CfObjectFv=CfObject_armAnimSlot1__Q22cf8CfObjectFv
CfObject_armAnimSlot0N__Q22cf12CfObjectMoveFUlUl=CfObject_armAnimSlot0__Q22cf12CfObjectMoveFUlUl
CfObject_armAnimSlot1N__Q22cf12CfObjectMoveFUlUl=CfObject_armAnimSlot1__Q22cf12CfObjectMoveFUlUl

## kyoshin/cf/CfHikariItemManager -> split into CfHikariItemManager + code_802B371C (JP address); neither flipped yet
- before: 14 + 2 ring of 25, size FAIL. After: 9/10 and 14/15; code_802B371C: extab/data MATCH, size PASS.
  CfHikariItemManager: data MATCH, size PASS, extabindex differs only by cbRenderBefore's size.
- confirmed as two units: .sdata2 literals restart at 0x80668EF8; .bss, .ctors and __sinit belong to the second.
- new files: src/kyoshin/cf/code_802B371C.cpp/.hpp (hpp is in 002; the manager header includes it, so apply
  HEADER-REQUEST-CfHikariItemManager together with 002). Includers code_800B06A4 and CfMapItemManager compile and lose nothing.
- evidence for shapes:
  - type is the LAST parameter of hikariSpawnSlot/hikariInitRandomEntry (callers schedule `lha r5` after the floats).
  - hikariEmitGradQuad's corners parameter is non-const.
  - hikariEmitSparkle and hikariEmitGradQuad are IRO-off in retail (copied zeros, unrolled loop with per-element
    `addi rX,r1`, no strength reduction); quad0/quad1/tick/update, which share every struct with them, are IRO-on.
    So the trigger is local: their nw4r VEC3 locals are ALIGN(4), as already landed in code_804CC2B8.
  - JUDGEMENT CALL: hikariScale/hikariAdd/hikariDistSq (header inlines). hikariTickRecord, hikariEmitGradQuad and all
    three cbRenderBefore quads get retail's registers only when the nw4r kernels are inlined one level deeper;
    the oracle calls the direct form ORDER ONLY. Names are ours. hikariDistSq has one caller.
  - CfHikariItemRecord::beginFrame(): same reason, shared by tick and update.
  - corners is ml::CVec3[5]; [4] is the shared up offset (retail stack 0x28..0x64, contiguous and ascending).
- left, hikariEmitSparkle (99.5%, 3 GPRs): order only (capture --force-why reaches EXACT). Retail numbers the hoisted
  constant 4 above `record + i*4`; ours the reverse. Ruled out: operand order, flag/word/progress/colour locals and
  references, accessor inlines, const record, continue form, u32/s16 index, declaration order and scope, `1 << (i+2)`.
- left, cbRenderBefore (98.9%): (1) the parked double-cntlzw idiom on gmGameFlags; (2) gmCurrentView loaded before
  gmScene, the same as CfGimmickLock's only residual (ruled out there: locals, inline accessors for either or both
  operands, 2-argument inlines either way round, const and volatile reads); (3) the delete in the tick loop recomputes
  &records[i]; (4) order of srawi/clrlwi in one slot test. No helper form changed (3).

Renames:
__sinit_\CfHikariItemManager_cpp=__sinit_\code_802B371C_cpp
hikariInitFreshRecord__FP18CfHikariItemRecordUs=__ct__18CfHikariItemRecordFUs
__dt__802B37B4=__dt__18CfHikariItemRecordFv
hikariResetQuadCountsAndPublishAnchor__FPC18CfHikariItemRecord=hikariResetQuadCountsAndPublishAnchor__FPCQ22ml5CVec3
hikariGradColor__FPfPCfPCfi=hikariGradColor__FPfPCQ22ml5CCol4PCfi
hikariInitRandomEntry__FP18CfHikariItemRecordPCQ22ml5CVec3Usf=hikariInitRandomEntry__FP16CfHikariParticlePCQ22ml5CVec3fs
hikariUpdateFadeRecord__FP18CfHikariItemRecord=hikariUpdateFadeRecord__FP16CfHikariParticle
hikariUpdateSlotRecord__FP18CfHikariItemRecordf=hikariUpdateSlotRecord__FP16CfHikariParticlef
hikariEmitGradQuad__FP18CfHikariItemRecordPC19CfHikariQuadCorners=hikariEmitGradQuad__FP16CfHikariParticlePQ22ml5CVec3
hikariSpawnSlot__FPQ22cf19CfHikariItemManagerPCQ22ml5CVec3sff=hikariSpawnSlot__FPQ22cf19CfHikariItemManagerPCQ22ml5CVec3ffs
hikariEmitQuad0__FP18CfHikariItemRecordPC19CfHikariQuadCorners=hikariEmitQuad0__FP18CfHikariItemRecordPCQ22ml5CVec3
hikariEmitQuad1__FP18CfHikariItemRecordPC19CfHikariQuadCorners=hikariEmitQuad1__FP18CfHikariItemRecordPCQ22ml5CVec3
hikariEmitSparkle__FP18CfHikariItemRecordPC19CfHikariQuadCorners=hikariEmitSparkle__FP18CfHikariItemRecordPCQ22ml5CVec3
sHikariGradientRows=sHikariParticleColors

Gates (full build): text-order 893 audited / 13 out of order (baseline 892 / 13), extab OK, jump-table OK, link OK.

# Task 3 (one-function-short units)
Main moved to 2117f93f3 during the batch. The worktree is still at 1a205eb05. `config-latest.patch` is rebased on
2117f93f3; `config-latest-on-1a205eb05.patch` is the same change on the worktree base.

## kyoshin/cf/CfResReloadImpl: NonMatching -> Matching (003)
- before 23/24, after 24/24; extab/data MATCH, size PASS.
- The Wii/1.0a pin was wrong and is removed: Wii/1.1 matches the same 23 functions, and the pin hid the real shape of
  runReloadDrive (it was matched with `(a & X) | (a & Y)`, which only 1.0a folds; retail is a combined mask).
- runReloadDrive: gmTestGameFlags() for both flag tests, altLoad as `(unk64 & 0x10000) != 0`, no cached parent pointer,
  locals declared at first use. All from register numbering (first-declared local is coloured first).

## kyoshin/cf/object/CfObjectModel: NonMatching -> Matching (needs HEADER-REQUEST-CVec3; no source patch of its own)
- before 60/61, after 61/61; extab/data MATCH, size PASS.
- HEADER-REQUEST-CVec3: ml::CVec3::add passes both operands as plain casts, like the `out` cast beside it, instead of the
  conversion operator. Evidence: snapMoveTarget and tickState0 (CfObjectImplTbox) both need it, independently.
  Whole tree: +1 function, 0 lost; 18 unmatched functions move by up to 0.4% (8 down, largest ProbePartyCollisions
  99.63 -> 99.48). Casting lhs only also fixes snapMoveTarget and leaves ProbePartyCollisions alone, but not tickState0.

## kyoshin/makecrystal/CMenuMakeCrystal: NonMatching -> Matching (needs HEADER-REQUEST-CActParam, REQUEST-CfGimmick)
- before 16/17 with data FAIL, after 17/17; extab/data MATCH, size PASS. The data result needs main's weak_dedup.py
  (8e3b1f3f4 or later); I ran it with that file copied in and then restored the worktree's own.
- CActParamData::mBytes28 is [1], not [4]: appendParamByte refuses a second entry, and the copy moves one byte.
  CActParamAnimGame::field534/536/538 are s16: every reader cast them, and the copy uses lha.
- us .sbss 0x806646BC-C8 (gGimmickPartyFlags, gGimmickInitFlags) moved to CfGimmick, as in the JP splits. The two had only
  extern declarations; REQUEST-CfGimmick defines them. CfGimmick stays 45/51, its data still MATCH.
- us/eu symbols: lbl_eu_80535AD0 -> __vt__16CMenuMakeCrystal (JP name), lbl_eu_80535B08 -> @21837 (local base list).
  Edited directly in symbols.txt. `extern u32 lbl_eu_80535AD0[3]` in CMenuBattleDamage.hpp:231 is unused and wrong; left.

## kyoshin/cfsys/CfObjectImplTbox: not flipped (004, needs HEADER-REQUEST-CVec3) - LANDER DECIDES
- tickState0 99.15 -> 100% and tickState1 stays 100% in the report, but hexdiff marks BOTH as linked-address mismatch:
  the strict count goes 11/12 -> 10/12, because tickState1 loses its tick.
- Why: tickState1 only had it through `extern "C" lbl_eu_806689E8`; it now uses 1.0f. Only the .sdata2 order is wrong:
  retail has the opening effect's constants before tickState0's 0.001f, ours after.
- JUDGEMENT CALL: spawnOpenEffect and attachChildEffect (names are ours) are inlined helpers. Evidence: tickState0's stack
  layout and all its registers fit only that shape, and tickState1's body is the second helper. spawnOpenEffect has one
  caller. The retail pool order also says it was a separate, earlier function.
- An emitted out-of-line copy defined before tickState0 gives retail's pool, but its name is not attested, so not added.
  A plain `static` relying on auto-inlining stays out of line: it is over the size limit, also with the colour copy or the
  lift moved into its own helper, or with mDriver read directly. It inlines only if the colour block is deleted outright.
- us .rodata 0x8050EC48-60 (its RTTI name) moved here from CMenuLvUp, as in JP: .rodata of both units now matches.
- Removed UnkPosContainer (it is CScnItemModelNw4r::mEnvLight.mAmbMul), CfObjectEffB0, the lbl extern and tboxDriver().

## kyoshin/cf/voice/CCharVoiceMan: not matched (CCharVoiceMan_Tick 99.89%), no change
- order only: `oldInteract`/`match` want r29, the hoisted &voiceNoopPmfEntry and the CollectIdle count want r28.
- ruled out: interact block as an inline (4 forms, int/s8), `match` as an inline or && expression, count declared at the top,
  split from its assignment, or assigned in the condition. .sdata2 also differs (0x20 vs 0x34), so it would not flip.

## kyoshin/code_800AA008 Tok_ParseFile (98.93%) and kyoshin/cf/CTaskCulling reloadOccFrustums (98.43%): not matched, no change
- same cause, ml::FixStr::rfind's local numbering. Neither unit would flip (several data sections differ in both).
- found: copy() must read the source length through a non-const view (retail reloads it); this fixes one instruction in Tok.
- found: locals of a singly inlined callee are coloured last-declared first. A named `end` pointer with the order
  end, p, length, strLength leaves only path/p swapped in reloadOccFrustums, and in Tok only `length`, which stays last.
- ruled out: all 24 declaration orders, length as u32/size_t/long or via size(), non-const rfind, indexed p, FixStr::unkInline1
  for the trim, path as reference/top-level local/inline parameter, no path local.

Full build + gates with all of the above (worktree base, main's weak_dedup.py/run.py): 17912 at 100%; text-order 896 / 13,
extab OK, jump-table 162 / 19, link OK. The build ends in mwldeppc undefined symbols; the list was the same before and after the
task 3 flips, but I did not check it against an unmodified HEAD.
NOT CHECKED: nothing was built on top of 2117f93f3. Only `git apply --check` was run there.

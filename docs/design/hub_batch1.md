# Hub / header design — batch 1 (2026-11-29)

Opus design pass (PLAN_TO_DONE §4a, Opus work item 2). Each section gives one decision backed by retail
evidence and an edit list that a single-owner hy4 sweep can apply. Evidence comes from retail split asm
(`build/us/asm`), retail objects (`build/us/obj`, dumped with `tools/coop/faithful/vt.py`), and
`config/{us,jp,eu}/symbols.txt`. Some claims rest on MWCC scratch compiles (Wii/1.1 or GC/3.0a5.2 with
the unit's cflags, under `/tmp/hub_q*`). /tmp may be wiped, so re-derive those before relying on them.
No hexdiff was run, because the tree was mid-converter. Every "measure" item below is still unverified.

Line numbers are as of checkpoint 31 plus the in-flight converter. Workers should re-grep and not trust
them blindly. `*.ctx.c` files are generated: never edit them, regenerate them.

General rules for every sweep below:
- One owner per hub header.
- Run `wave census` after landing.
- Symbol renames go through `tools/coop/faithful/rename_syms.py` in all three regions, together with
  `targets.json`.

---

## Q1. CfObject vtable slot +0x88 (`CfObject_pushRefreshValue`) and its +0x90 sibling

**Decision.** This is one virtual, `virtual void CfObject_pushRefreshValue(float)`, with `void` throughout
the chain. The `void*` return and `return this;` are decomp artifacts. The +0x90 sibling
`CfObject_pushRefreshExtra(float)` has the same defect and takes the same fix.

The name is a project placeholder, but US, JP and EU all carry the same `CfObject_pushRefreshValue__…Ff`
names, so there is nothing to recover. Keep the name: the return type is not mangled, so no symbol
changes.

**Evidence.**
- **Slot +0x88 is the same virtual everywhere:**
  - `__vt__Q22cf8CfObject` (in CfObjectModel.o): `CfObject::` at +0x88. CfObjectColl, CfObjectModel and
    CfObjectPoint inherit it.
  - CfObjectMove, Obj, Npc and Tbox (CfResTboxImpl.o): `CfObjectMove::` at +0x88.
  - In `__vt__Q22cf13CfObjectActor`, the CfObjectMove-in-Actor secondary table starts at +0x37C (RTTI,
    then −0x3E9C). +0x404 = +0x37C + 0x88 holds `@16028@…CfObjectActorFf` (0x800B0F58, an 8-byte thunk).
  - +0x5C4 is the **same override** appended to the actor's *primary* table. MWCC appends overrides of
    non-primary-base virtuals there. CfObjectPc and CfObjectEne are identical.
- **Two overriders the follow-up missed:**
  - CfObjectEff `setChildF50____Q22cf11CfObjectEffFv` (0x800AD508).
  - CfObjectMap `setMapScale__Q22cf11CfObjectMapFv` (0x800BAF70).
  - Both consume f1, so their `Fv` mangles are wrong.
- **Every body is consistent only with `void`:**
  - CfObject (0x800ACEA0) is a bare `blr`, which settles nothing on its own.
  - CfObjectMove (0x800BEB30) never writes r3. `this` survives in r3 only because nothing clobbers it.
  - **CfObjectActor (0x80173924) proves `void`.** It ends `bctrl` (slot 0x5C4) → epilogue → `blr` with
    `this` in r31 and no `mr r3,r31` (re-verified by the orchestrator).
  - CfObjectMap tail-calls (`mr r3,r0; b simSetLeafDist7B0`).
  - CfObjectEff overwrites r3 (`lwz r3,0x94(r3)`).
  - Overrides share one return type, so the type is `void`.
- **No caller uses the result.** The comment at CfObjectMove.cpp:~826 admits that `return this` is a
  register-allocation workaround: in the `void` form r3 takes the third load, where retail uses r4.

**Edit list** (`void*` → `void`, delete `return this;`; apply the same change to `pushRefreshExtra`):

| File | Lines |
|---|---|
| src/kyoshin/cf/object/CfObject.hpp | ~45, ~47 |
| CfObjectColl.cpp | ~659, ~663 |
| CfObjectMove.hpp | ~435 and the Extra declaration |
| CfObjectMove.cpp | ~830/842 and ~960/973 |
| CfObjectActor.hpp | ~94 |
| CfObjectActor.cpp | ~448, plus the `return this` at ~473 |
| src/kyoshin/cf/CtrlAct.hpp | ~93, ~95, ~176 |
| CfObjectPoint.cpp | ~127, ~129 |

- Callers need no change: CSuddenCommu, CfGimmick, CBattleManager, ocUnit and CfObjectActor.cpp:~470.
- Hand-table entries (CfObjectModel.cpp, CfObjectMove.cpp, CfResTboxImpl.cpp) are unaffected.
- **Deferred to the CfObjectEff/CfObjectMap class tasks:** CfObjectEff.hpp:~158 `setChildF50__()` and
  CfObjectMap.hpp:~173 `setMapScale()` become `void CfObject_pushRefreshValue(float)` overrides once their
  vtables are compiler-emitted. That also renames their symbols to `CfObject_pushRefreshValue__Q22cf11CfObject{Eff,Map}Ff`.

**Risk.**
- CfObjectMove's two bodies will probably lose ✓: 3 register swaps (r3 vs r4).
- Allowed shapes for regaining it:
  - three calls to a small inline member setter;
  - a `mTarget[3]` loop;
  - re-reading the member at each test.
- **Not** allowed: a `return this` / `void*` return.
- A ✓ drop here is an accepted, documented debt (the shape is correct). CfObjectActor's body is expected
  to gain ✓.
- **Measure:** hexdiff `CfObject_pushRefreshValue__Q22cf12CfObjectMoveFf`, `…pushRefreshExtra…`, the
  actor body and the thunk.

## Q2. CScnEnvLgtCtrlLgtVec3f / CScnEnvLgtCtrlLgtVec4 (libs/monolib/src/scn/CScnEnvLgtCtrl.*)

**Decision.** Retype both and add no constructor to the invented structs:
- `CScnEnvLgtCtrlLgtVec4` → `ml::CCol4`. It is a light colour (r, g, b, a = 1).
- `CScnEnvLgtCtrlLgtVec3f` → `ml::CCol3`.
- Add the inline `ml::CCol3 CCol3::operator*(float s) const { return CCol3(r*s, g*s, b*s); }`.
- Use `ml::CCol3`, not `ml::CVec3`: CVec3's `operator*` goes through `VEC3Scale` (paired-single), while
  retail uses scalar `fmuls`.

**Evidence.**
- The CScnEnvLgtCtrl ctor copies `lbl_eu_80656C58` into +0x90 and +0x9C. symbols.txt names that address
  `black__Q22ml5CCol3` (.bss, 0xC; verified). So both members are `ml::CCol3` set to `CCol3::black`.
- `LightCtlSetColor` (0x804C494C) copies 4 words into CLight+0x10..0x1C. It multiplies by 255, runs
  `fctiwz` and packs a GXColor, so the type is a CCol4 colour.
- **scnLgtFillLightVec4 (0x804C80B4):** loads run z, x, y and multiplies run z, y, x. Stores go
  a, b, r, g, plus a dead stack temporary.
  - Scratch compile: `CCol3 tmp = col * s; out->set(tmp.r, tmp.g, tmp.b, 1.0f);` reproduces branches 1
    and 2 byte-for-byte.
  - A direct `CCol3(x*s, y*s, z*s)` reproduces the current x/y swap residual instead.
  - The only remaining delta is a pre-existing prologue order (`lwz r0,4(r5)` before `stwu`), which also
    shows up without the real types.

**Edit list.**
1. `libs/monolib/include/monolib/math/CCol3.hpp`: add the `operator*(float) const` above.
   CCol3 has no `operator*` today.
2. `CScnEnvLgtCtrl.hpp:~54-68`:
   - Delete both structs.
   - In CScnEnvLgtCtrl.cpp (~1301-1548), rename `.x/.y/.z/.w` to `.r/.g/.b/.a`.
3. `hpp:~536-541`:
   - Replace f32 0x90/94/98, and the +0x90/+0x9C word views of `CtorCopy`, with two `ml::CCol3` members.
   - Ctor (cpp:~776): `= ml::CCol3::black`.
4. `hpp:~1023` `CScnEnvLgtCtrlLgtItem20`: replace x/y/z with an `ml::CCol3`. This also drops the
   `CScnEnvLgtCtrlV3` word-copy union.
5. `hpp:~1309` / `cpp:~1521`:
   - `scnLgtFillLightVec4(..., ml::CCol4* out, const CScnEnvLgtCtrlLgtParamEntry* ctl, float)`. Keep the
     `const …ParamEntry* ctl` from held W3-27.
   - Branches 1/2: `ml::CCol3 tmp = col * (f1 * item->f); out->set(tmp.r, tmp.g, tmp.b, 1.0f);`.
   - Branch 3 unchanged.
6. `hpp:~1465`: `LightCtlSetColor(CLight*, const ml::CCol4*)`. It is extern "C", so the symbol is
   unchanged.
7. symbols.txt ×3: rename the invented name to
   `scnLgtFillLightVec4__FP14CScnEnvLgtCtrlPQ22ml5CCol4PC27CScnEnvLgtCtrlLgtParamEntryf`. Use the exact
   mangle the compiler emits for the final signature.
8. Then retry W3-27 and look for the same z,y,x two-store pattern at cpp:~1361, ~1409, ~1479 and in
   `scnLgtApplyLightCmd` (+0x8000 path: `CCol3(...)` → `CCol4(c.r, c.g, c.b, 1)`).

**Risk.** Low. The types are used only in CScnEnvLgtCtrl.{hpp,cpp}. **Measure:** hexdiff
scnLgtFillLightVec4, scnLgtApplyLightCmd and the two siblings, plus the whole unit's ✓ count.

## Q3. MPS_SYSHDR (libs/CriWare/src/sofdec/sfdcore/mps/mps_types.h:~30)

**Decision.**
- **No retype to 64-bit or pairs.** The "high-word-first pair loads" are the **Wii/1.1 struct-copy
  idiom**: mps_dec.c and mps_get.c were built with Wii/1.1, not GC/3.0a5.2.
- Keep the 8 × 32-bit layout and give the fields their MPEG-1 system-header names.

**Evidence.**
- **mpsdec_DecSysHd writes hn+0x28.. word by word, in bitstream order:**

  | Offset | Field | Width |
  |---|---|---|
  | 0x28 | header_length | 16 |
  | 0x2C | rate_bound | 22 |
  | 0x30 | audio_bound | 6 |
  | 0x38 / 0x3C / 0x40 / 0x44 | fixed / CSPS / audio_lock / video_lock | 1 each |
  | 0x34 | video_bound | 5 |

- **DecHdMpeg1 tests 0x30 and 0x34 as separate words.** That excludes a 64-bit member.
- **Scratch compiles:**
  - The unchanged mps_dec.c gives DecHdMpeg1 10 diffs under GC and 0 under Wii/1.0 and Wii/1.1. The
    `slwi; lwz 0x2c; add; lwz 0x28` sequence reproduces exactly. No GC type variant (~15 tried)
    reproduces it.
  - mps_get.c with plain struct assignments (`*hd = work->sys;`) gives 0 diffs under Wii/1.1 and 4–10
    under GC.
- **Precedent:** sfd_mps.c and adx_tlk2.c are already Wii/1.1 (configure.py:1586).

**Edit list.**
1. `mps_types.h` MPS_SYSHDR: `s32 hdlen, rate_bound, audio_bound, video_bound, fixed_flag, csps_flag,
   audio_lock, video_lock;` at 0x00..0x1C. Mark the names `// name-guess: MPEG-1 system_header field
   order`. Choosing s32 or u32 makes no codegen difference.
2. `configure.py:~1574` (mps_dec.c) and `~1576` (mps_get.c): `mw_version="Wii/1.1"`.
   - Leave mps_del on GC: it gets 1 diff under Wii.
   - This is a configure.py edit, so the orchestrator's prestep owns it.
3. `mps_dec.c`:
   - DecOneHd: replace the goto chain with `switch (delim)`, cases 0x10000/0x20000/0x40000.
   - Define DecOneHd **after** MPSDEC_DecHdMpeg1 with a prototype above it. This keeps retail text
     order and avoids auto-inlining.
   - Rename `sys.w0/w2/w3` uses to `hdlen/audio_bound/video_bound`.
4. `mps_get.c`: the four getters become struct assignment. `MPS_GetSysHd(MPS_WORK*, MPS_SYSHDR*, s32
   index)` has no source callers.

**Risk.**
- mps_get is currently `Matching` under GC. Flip and rewrite it in the **same** change, and accept it
  only if the unit stays fully matched.
- In mps_dec, mpsdec_DecPackHd / DecPketHd are HIGH_MATCH under GC and unmeasured under Wii/1.1.
- **Measure:** whole-unit function % before and after for mps_dec and mps_get, plus the text-order gate.
  Decide per unit.

## Q4. The 1..24 "chain in progress" predicate (checkArtUsable / CfObjectPc UVF88)

**Decision.**
- **The predicate is a const inline member of `cf::CChain`** in `src/kyoshin/cf/chain/CChain.hpp`, over
  the chain-state byte (`mHead.field_2`, CBattleManager+0x1A8+2 = +0x1AA):

  ```cpp
  int isChainActive() const { return mHead.field_2 >= 1 && mHead.field_2 <= 24; }  // name-guess
  ```

  - The name is guessed: 1..24 are in-progress states, 25 and 26 are wind-down.
  - The return type is `int`, not `bool`.
- **Add an accessor on CBattleManager:**

  ```cpp
  CChain* getChain() { return &mChain; }  // name-guess
  ```

**Evidence.**
- **Identical sequence at every site:** `lbz rX,0x1aa(rB); li r0,0; cmplwi rX,1; blt; cmplwi rX,0x18;
  bgt; li r0,1; cmpwi r0,0`. That is checkArtUsable at 0x80109290 and CfObjectPc UVF88 at 0x800C165C,
  right after `bl getInstance__Q22cf14CBattleManagerFv`.
  - 42 `lbz …,0x1aa(` sites in kyoshin asm (orchestrator count), across about 20 TUs.
  - CChain's own TU reads `this+2` (CChain_ValidateTarget, isValidChain, ProbeActorReady,
    HasMemberEntry).
- **Out-of-line instances exist in code_800B06A4 (`-inline noauto`), emitted after their user
  `tickSpeedPass`:**
  - `getPtr_1A8__17UnkClass_805764CCFv` = `addi r3,r3,0x1a8; blr` (the accessor).
  - `isTypeId1to24__FPv` (0x800B70C8; JP 0x800B67CC) (the predicate).
- **CMenuKeyAssign::Move** does `addic. r3,r3,0x1a8; beq`, a null test on the returned pointer, which
  fits an accessor.
- **CChain_TickChain** switches on field_2 over 0..0x1A.
- **Return type:** the out-of-line caller does `mr r31,r3; cmpwi r31,0` with no `clrlwi`, which means
  the return is `int`.
- **checkArtUsable needs a second, TU-local composite inline** (4 copies, all in CMenuArtsSelect:
  checkArtUsable, and func_80104454 at +0x503C/+0x53E8/+0x5814):
  - `bm->unk20C8 != 0`
  - `|| getInstance()->getChain()->isChainActive()`
  - `|| (player(0) && player->CActorParam_getHp() <= 0)` (slot 0x128)

  It belongs in CMenuArtsSelect.cpp as a `static inline` with a guessed name.

**Edit list.**
1. CChain.hpp:~74: add `isChainActive()`.
2. CBattleManager.hpp near `mChain` (~100): add `getChain()`.
3. Replace the open-coded checks:

   | File | Lines |
   |---|---|
   | CMenuArtsSelect.cpp | ~1455, ~1590, ~1711, ~3418–3427 (the 3418 one via the composite inline) |
   | CfObjectPc.cpp | ~554–556 |
   | CMenuKeyAssign.cpp | ~233, ~422 |
   | CChain.cpp | ~1621, ~1635, ~1660, ~1692 |
   | CBattleManager.cpp | ~1310, ~8849, ~8970 |
   | CtrlMoveEne.cpp | ~380 |
   | CfGimmickWarp.cpp | ~468 |
   | CArtsParam.cpp | ~367 |
   | CtrlMovePC.cpp | ~248, ~481 |

   Then grep the remaining `0x1AA`/`field_1AA` views: CtrlPc.hpp:~233, CtrlRemote.hpp:~476,
   CtrlMoveEne.hpp:~478, CfObjectImplWalker.hpp:~896, code_8018F8D8.hpp:~73 and `ArtsBmWindow::mField1AA`.
4. code_800B06A4.cpp:~1113/~1123: delete the free copies. In symbols.txt ×3, rename
   `isTypeId1to24__FPv` → `isChainActive__Q22cf6CChainCFv` and `getPtr_1A8__17UnkClass_805764CCFv` →
   `getChain__Q22cf14CBattleManagerFv`. Use the exact mangles the compiler emits.
5. Leave CfCmd_PickChain, CSuddenCommu and CtrlPc_IsPadIdle alone: their `== 0` shapes differ.

**Risk.**
- The code_800B06A4 note says Wii/1.1 folds the range check to `(u8)(v-1) <= 23`, yet the inlined sites
  are unfolded. Codegen may therefore depend on the inline's spelling.
- **Pilot before the sweep:** hexdiff checkArtUsable and `CActorParam_UnkVirtualFunc88__Q22cf10CfObjectPcFUlUlUl`
  with the `&&` form versus `int r = 0; if (...) r = 1; return r;`, and `int` versus `bool`. Then
  `isTypeId1to24`/`tickSpeedPass` (GC/3.0a5.2) and one CBattleManager site (`updateBattleAction`).
- Lock the spelling first, then sweep.

## Q5. `getFrame2ViewRect__10CViewFrameFR7CRect16PC10CViewFrame`

**Decision.** It is a **non-static const member returning `ml::CRect16` by value**:

```cpp
ml::CRect16 getFrame2ViewRect(const ml::CRect16& rect) const;
```

- r3 is the hidden struct-return pointer, r4 is `this` and r5 is the rect.
- `CRect16` is `ml::CRect16`. There is no global ::CRect16.
- The current symbol is a guess. Sibling: `ml::CPnt16 getFrame2ViewOffset() const;`.

**Evidence.**
- **0x80444888 (re-verified):** loads `lha 0..6(r5)`, stores `sth 0..6(r3)`, then `lwz r8,4(r4)`
  (mOwner) and `lha 0x58(r4)` (mBorder). It uses three registers.
- **The only caller is CView::updateViewRect (0x8043F688):** r3 = sp+0x20 (temp), r4 = this+0x1DC
  (mFrame), r5 = rect.
- **MWCC's struct-return ABI puts this in r4.** Repo precedent: `nw4hbm::lyt::Pane::GetPaneRect() const`.
- **getFrame2ViewOffset (0x80442600)** uses r3/r4 and writes only +0/+2. All ~35 callers read only
  +0/+2, which gives `CPnt16`.
- **The name is unreliable:**
  - The same name appears in all three regions.
  - Only these two symbols mangle `7CRect16`; 11 others use `Q22ml7CRect16`.
  - JP also contains obviously invented names (`CView_UnkVirtualFunc8__10CViewFrameFv`).

**Edit list.**
1. `libs/monolib/include/monolib/core/CViewFrame.hpp`:
   - Add both const members.
   - Delete the extern "C" declaration and inline wrapper (~48-53).
2. `CViewFrame.cpp:~1359`: define the member, ending `ml::CRect16 r(...); …; return r;`. Make
   `~685` the CPnt16 member.
3. **Callers:**
   - CView.cpp: drop the declaration at ~27; at ~2348 write `tmp = mFrame.getFrame2ViewRect(*rect);`.
   - getFrame2ViewOffset callers:
     - CView.cpp (~1194–1466)
     - CSplitFrame.cpp (~76/157/253)
     - CProc.cpp:~9 (declaration)
     - CViewRoot.hpp:~84 and CViewRoot.cpp:~812
     - CPartyStateWin.cpp:~1443
     - CfObjectEnumList.cpp:~1259 (plus one more site)
     - CMakeCrystalWin (through the removed wrapper)

     Also drop the `(ml::CRect16*)&ifPos` casts.
4. symbols.txt ×3 via rename_syms:
   - `getFrame2ViewRect__10CViewFrameFR7CRect16PC10CViewFrame` → `getFrame2ViewRect__10CViewFrameCFRCQ22ml7CRect16`
   - `getFrame2ViewOffset__…` → `getFrame2ViewOffset__10CViewFrameCFv`
5. Delete the dead stub `libs/monolib/src/core/CViewFrame.hpp`, which nothing includes.

**Risk.**
- The asm cannot tell const from non-const, or a reference from a pointer. `const&` is the idiomatic
  choice.
- By-value returns can move caller stack slots (MWCC by-value rule), so measure all of CView.o.
- getFrame2ViewOffset is currently 99.3% and getFrame2ViewRect 89.4%.
- CProc.cpp is part of the Q8 CProc hub task: sequence the two, do not run them in parallel.

## Q6. CPartyStateWin `CopyPTSubBlob` (0x801933A4, 0x5E0)

**Decision.** It is the compiler-generated **`cf::CActParamAnimGame::operator=`** (sizeof 0x53C). The
whole CPartyStateWin copy family consists of implicit `operator=`s of real classes:

| Current symbol | Real operator= |
|---|---|
| CopyPTSubBlob | `__as__Q22cf17CActParamAnimGameFRCQ22cf17CActParamAnimGame` |
| PartyStateWin_CopyBlockFF0 | `__as__13CModelDispSubFRC13CModelDispSub` |
| PartyStateWin_CopyWinBlob | `__as__10CModelDispFRC10CModelDisp` |
| PartyStateWin_CopyBlob10C0 | `__as__15CModelDispEquipFRC15CModelDispEquip` |
| PartyStateWin_CopyStateBlob58 | `__as__11CPartyStateFRC11CPartyState` |
| CopyEquipChange | `CEquipChange::operator=` |

**Evidence.**
- `__ct__13CModelDispSubFv` (0x801FDB74, weak) builds a CActParamAnimGame at +0xC and calls
  `__construct_array(+0x550, …, 0x53C, 2)`.
- CopyPTSubBlob skips +0x0 (the CActParamAnimGame vptr) and +0x10 (the vptr of the embedded polymorphic
  `CActParamData mData`). It makes no calls and returns r3. That is the MWCC implicit `operator=`
  pattern (MWCC_CASES: polymorphic implicit operator= is out of line, and the vptr is preserved).
- CopyBlockFF0 ends `mr r3,r30`.
- CopyWinBlob skips +0, so **CModelDisp is polymorphic**. The header's `u32* mVtbl` is wrong.
- All three regions use the invented `CopyPTSubBlob__FPUcPCUc`.
- The emitted copy sits in CMenuPTState.o, which comes first in link order and inlines the
  CPartyStateWin copy in Init. CPartyStateWin.o only calls it.

**Edit list.** Run these in strict order, with one owner for the CActParamAnim/CActParamData headers.
1. **Type the members the implicit copy needs.** Copy map: `lfs` = float, `lwz` = word,
   `lbz`/`lhz`/`lha` = u8/u16/s16, pair/loop = aggregate.
   - **CActParamData:**
     - +0x28 is `u8`.
     - `_pad215` is a real u8.
     - +0x260..0x2DF and +0x2E0..0x35F are two 0x80-byte aggregates.
   - **CActParamAnim:**
     - `ml::CVec3` at 0x3A8, 0x3B4, 0x3C0, 0x3CC, 0x3D8, 0x3E4, 0x3F0, 0x3FC, 0x408 and 0x424.
     - 8-byte aggregates at 0x414 and 0x41C.
     - s16 at 0x4D4, 0x4D6, 0x4D8 and 0x4DC.
   - **CActParamAnimGame:**
     - field514..51C and field520..528 → `ml::CVec3`; drop `vec520()`.
     - field532..538 → s16.
2. **CModelDisp.hpp:**
   - Give CModelDisp a real virtual (the vptr) in place of `u32* mVtbl`.
   - CModelDispSub: replace mSlotPtrA/B, mFlagFD0/FD4 and `_FD8` with `u32 mFC8[2]; u32 mFD0[8];`.
3. **CPartyStateWin.hpp:**
   - Delete CPartyStateWinSubBlock, CPartyStateWinBlock and CPartyStateWinBlob10C0 (~86-117, ~495-535),
     plus the forwarding inline operator=.
   - Delete CopyPTSubBlob (CMenuPTState.cpp:~711) and its SCopy view.
   - Use plain `=` on the real members.
4. Rename the symbols as in the table above (×3 regions; they keep weak scope).

**Risk.**
- CActParamAnim and CActParamData are hub headers. Field retypes must be layout-neutral, so check
  `sizeof` and offsets with static asserts, then census all includers.
- Inlining differs per TU: copies are inlined in CMenuPTState::Init but out of line in the
  CPartyStateWin ctor.
- Weak duplicates in CPartyStateWin.o must dedup against CMenuPTState's range.
- **Measure:** both units' ✓ counts and .text sizes against the split budget.

## Q7. EvtSeq / bdat follow-ups

| Item | Status | Decision / edit |
|---|---|---|
| (a) EvtSeqGetCounter100 | **Resolved** | One declaration, `extern "C" int`, at EvtSeqApi.hpp:23. The definition is CTaskREvtSequence.cpp:~1798 (FULL_MATCH). Every retail caller is signed (`cmpwi`, `xoris 0x8000`, `cmpw`). No strays. Optional and cheap: it is the only extern "C" left in EvtSeqApi.hpp and the name is invented, so it can join the T1 unextern_c pass as `EvtSeqGetCounter100__Fv`. Drop the redundant casts at CREvtCamera.cpp:~228/231 and in CREvtEffect. |
| (b) BdatValue union | **Open; decided by the user 2026-11-24; ~5× larger than the note** | Retail has 755 `stw r3` → `lbz`/`lhz`/`lha` +0 sites (397/254/59) across 45 units. Source has 146 pointer puns in 15 files (code_80135FDC.cpp 63), 254 assignments into 108 ad-hoc local unions (CItem.cpp 75, CtrlMoveEne 22, CUIWindowManager ColSlot), and ~100 `(u8)`/`(u16)getBdat…` truncation casts (CfObjectEne 42, CfCamEvent_1 15, CfMapMine/MapEffect 10 each). The casts read the *low* byte, which is semantically wrong against retail's +0 (high-byte) read; they only match where the codegen happens to coincide. Edit: add `union BdatValue { u32 w; u16 h; s16 sh; u8 b; };` to `src/kyoshin/plugin/ocBdat.hpp`. Getters keep returning `u32`, because a union return switches to the hidden-pointer ABI. Call sites become `BdatValue v; v.w = getBdat…(...); use v.b`. Sweep per TU, with the 15 pun files first, then the local-union files, then the casts, each gated on ✓. Remove the stray getter re-declarations at CfBdat.cpp:~16/~144, CPartsChange.cpp:~120 and CAIAction.hpp:~205 (that one adds a default argument). Bdat_DecodeValue_B6A0 (ocBdat.cpp:~211) writes through the same union. |
| (c) bdatResolveItem itemId | **Open, low impact** | The only retail caller is func_8009E120's tail call (`clrlwi r4,r5,16`, CtrlObjectParam.s:~1900). The CItem/CMenuGameClear callers in the note do not exist. The callee (0x80142A78, FULL_MATCH as u32) uses r4 unextended. Proposal: `u32 bdatResolveItem(u32 owner, u16 itemId, u32 flags)` at CfBdat.cpp:~151 and CtrlObjectParam.hpp:~61, drop `DECOMP_PPC_RLWINM` at CtrlObjectParam.cpp:~465, rename to `bdatResolveItem__FUlUsUl` (×3). **Measure:** whether MWCC adds a `clrlwi` in the callee. If it does, keep u32 and find another cause for the caller-side narrowing. Follow-up lines 22 and 59 are duplicates of this item. |
| (d) BdatGetItemType | **Resolved: u16 is correct; no hub change** | The definition (0x80139CA8) ends `stw r3,8(r1); lhz r3,8(r1); blr`. Retail callers: 38 discard the result, 11 `clrlwi 16`, 15 `clrlwi 24`, 13 `mr`. The `clrlwi 24` sites are caller-side u8 locals, so W6-27 should write `u8 t = BdatGetItemType(x);`. Leave code_80135FDC_State.hpp:~82 unchanged. BdatGetItemId (u16) is the same, and its body is a (b) pun site. |
| (e) SortGridByKindNameAlt (W6-08) | Not a bdat-header issue | It is blocked by the CItemBoxGrid string-pool order (T5). |

## Q8. The 12 rtti_off base units (class-recovery phase 1)

**Headline.** **Every one of the 12 was compiled with RTTI on in retail.** Every retail vtable's slot 0
is a relocation to a real `__RTTI__` record; none is NULL. This was re-verified for ut_ResFontBase. So
none of the `-RTTI off` flags is legitimate.

Three configure.py comments assert false facts and must be rewritten when their flags are removed:
- **CfObjectPoint:** "byte-identical". In fact our slot 0 is 0 and data matches 16/588.
- **CTaskGamePic:** "no `__RTTI__`".
- **CChainActorList:** "no `__RTTI__`".

Also, CChildListNode no longer has the flag (T2 class B already removed it); the queue entry is stale.

**MWCC facts used below** (retail and scratch-verified; add them to `docs/MWCC_CASES.md` when landing):
- **Base list format:** `{RTTI, offset}` pairs for every ancestor, root first, ended by one 0 word. One
  base gives 0xC bytes, two give 0x14; the 0x18 retail sizes include the split's 8-byte pad.
- **Data order:** each base list is emitted straight after its vtable in .data.
- **Type-name placement:** names of 8 bytes or less go to `.sdata2`; longer names go to `.rodata`, ahead
  of `@stringBase0`.
- **A *private* base (`class X : IWorkEvent`) yields RTTI `{name, 0}` with no base list.** A protected
  or public base gets a list.
- **Vtable placement:** a vtable goes to the TU defining the first non-inline virtual (the key function),
  even when an inline dtor is declared first. Inline virtuals become weak copies at the end of the
  emitting TU's .text.
- **Weak RTTI and vtables dedup to the first TU in link order.** The CVision precedent shows our extra
  weak copies vanish in the linked view.

**Shared prerequisites, already real:**
- IWorkEvent: vtable `lbl_eu_80525A10` in CTaskGame; RTTI in CGame.
- CWorkThread: `__vt__11CWorkThread` 0x8056B110, RTTI on.
- CDoubleListNode / CDoubleListHeader.
- The `reslist<T>` / `_reslist_base<T>` templates.
- `__RTTI__5CProc`, `__RTTI__11CWorkThread` and `__RTTI__10IWorkEvent` (.sdata 0x80661898/8A0/8A8) and
  their names and base lists (`@4187..@4191`) are CGame.cpp locals. CGame is already 100%.

**Note.** CProcRoot, CLib and CWorkRootThread derive **directly from CWorkThread**, not from CProc. Their
base lists are `{IWorkEvent,0, CWorkThread,0, 0}`, the same as CProc's.

**Common edit for the monolib units:** remove `#include "monolib/data_vtables.hpp"` from the TU. Its
`extern "C" void* __RTTI__10IWorkEvent/11CWorkThread` declarations are the 10322 trigger under `-ipa file`.
Then delete the hand tables, drop `__declspec(novtable)`, remove the flag, and delete any UNIT_RULE the
flag existed to support.

### 8.1 ut_ResFontBase (nw4hbm)
- **Decision:** remove `-RTTI off` (configure.py:~1277). No source change.
- **Evidence:**
  - `__vt__Q46nw4hbm2ut6detail11ResFontBase` and `__vt__Q36nw4hbm2ut4Font` both have slot 0 =
    `__RTTI__…` (verified).
  - The RTTI records live in ut_ResFont.o, which links earlier and is RTTI on and Matching.
  - The library default `cflags_hbm` is `-RTTI on` (configure.py:338).
- **Current state:** only the flag nulls slot 0, so data matches 0/192.
- **Risk:** our weak copies must dedup. Measure the data % and the link.

### 8.2 CTaskGamePic (kyoshin)
- **Retail:**
  - vtable 0x80538AD8 (0xC4) → `__RTTI__12CTaskGamePic` (.sdata 0x80662B20).
  - Secondary tables at +0x24 (IWorkEvent, −0x54) and +0xAC (IScnRender, −0x58).
  - Base list 0x80538B9C = {CDoubleListNode, CChildListNode, CProcess, CTTask<CTaskGamePic>}.
  - `CTTask<CTaskGamePic>` vtable 0x80538BC0 and weak RTTI 0x80662B28.
  - Names at 0x8050FDB0 and 0x8050FDC0.
  - This is the same shape as **CTaskGameEvt**, which already matches with RTTI on.
- **Current source:** a hand `extern "C" __ct__CTaskGamePic` (~l.31) stores `lbl_eu_80538AD8`/`80538BC0`
  raw, uses PTMF copies, and hand-defines the name strings (~l.381-382).
- **Decision:**
  - Copy the CTaskGameEvt template: a real `CTaskGamePic(CScn*)` ctor initialising mScene 0x5C,
    0x60–0x68, colours 0x90/0xA0/0xB0, and 0xC0/0xC4.
  - Delete the externs and strings and remove the flag. Keep `-O4,s -func_align 4`.
  - Rename `__ct__CTaskGamePic` (a placeholder, not in JP) → `__ct__12CTaskGamePicFP4CScn`.
- **Risk:** ctor scheduling under -O4,s.

### 8.3 CPackItem (monolib/core)
- **Retail:**
  - `__vt__9CPackItem` 0x8056FF58 (0x88): RTTI, 0, `__dt__`, IWorkEvent slots, `OnFileEvent` at +0x10.
  - `__RTTI__9CPackItem` .sdata 0x80663BF8 (weak) = `{"CPackItem" 0x805246FC, 0}` with **no base list**
    (verified).
- **Current source:** hand name plus `__RTTI__9CPackItem[2]` (CPackItem.cpp:~307-310). The comment says
  RTTI on adds a 0xC base list.
- **Decision:**
  - `class CPackItem : IWorkEvent` (**private** inheritance, the class default). This reproduces
    `{name, 0}` in scratch.
  - Virtuals: `~CPackItem`, `OnFileEvent`.
  - Members as in the current header (0x04–0x88); sizeof 0x8C (CWorkSystemPack `li r3,0x8c`).
  - Remove the flag.
  - **Same fix for CArcItem and CLibStaticData::CItem** (same retail `{name, 0}`), queued with this task.
- **Risk:**
  - Private inheritance breaks implicit `CPackItem*` → `IWorkEvent*` conversions outside members. grep
    them first; they must go through member functions or `static_cast` inside the class.
  - ctor 99.5%, extab 58%.
  - `lbl_eu_80524714` sits outside CPackItem's .rodata range: a separate split question.

### 8.4 CWorkRoot (anonymous-namespace `CWorkRootThread`)
- **Retail:**
  - vtable `lbl_eu_8056B938` (JP: weak `__vt__Q223@unnamed@CWorkRoot_cpp@15CWorkRootThread`, 0xA0).
    Overrides `__dt__` and `wkStandbyLogout`.
  - Base list 0x8056B9D8 `{IWorkEvent,0, CWorkThread,0, 0}`.
  - RTTI .sdata 0x806635C0 → name 0x80522718 (0x29 bytes).
- **Current source:** the class is already real and inline (CWorkRoot.cpp:~370-409). Only the RTTI is
  hand-written (~421-430: `lbl_eu_80522718`, `lbl_eu_806635C0`, `RttiBaseList2 lbl_eu_8056B9D8`). It
  emits the list *before* the vtable, which explains .data at 13%.
- **Decision:** delete the three hand objects and the data_vtables include, then remove the flag. sizeof
  is 0x208.
- **Risk:**
  - The local reslist "mirror" emits weak `reslist<P11CWorkThread>` and `_reslist_base` vtables. With
    RTTI on it also emits their RTTI, names and lists, which retail owns in CWorkThread.cpp (0x80663528).
    These must dedup.
  - Better: include the real `reslist.hpp`.

### 8.5 CProcRoot (monolib/core)
- **Retail:**
  - vtable `lbl_eu_8056B2A8` (JP `__vt__9CProcRoot`, 0xA0): `__dt__9CProcRoot`, plus
    `wkStandbyLogin`/`Logout` at +0x94/+0x98.
  - Base list 0x8056B348.
  - Weak `__RTTI__9CProcRoot` 0x80663548 → "CProcRoot" 0x80522508.
  - .rodata: the type name, then `@stringBase0` "CDesktop\0CProcRoot".
- **Current source:**
  - Hand tables at CProcRoot.cpp:~20-58.
  - `__declspec(novtable)` at CProcRoot.hpp:5.
  - `create` calls the pre-mangled `__ct__11CWorkThreadFPCcP11CWorkThreadi` and stores the vptr by hand
    (~108-110).
- **Decision:**
  - `class CProcRoot : public CWorkThread` with an inline ctor:
    `(name, parent) : CWorkThread(name, parent, MAX_CHILD) { spInstance = this; mType = THREAD_CPROCROOT; }`.
  - `create` uses the `new (getWorkMem()) CProcRoot(...)` shape.
  - Member `u32 unk1C4`; sizeof 0x1C8.
  - `sProcRootInstance` → `static CProcRoot* spInstance;`. This is the JP name for .sbss 0x806655A0.
- **Risk:** the `create` extab (24 bytes, currently matching). The dtor has no vptr store in retail, which
  MWCC also skips for CWorkRootThread and CLib, so the risk is low.

### 8.6 CLib (monolib/lib) — split fixes first
- **Retail:**
  - `__vt__4CLib` = `lbl_eu_8056CDA0` (0xA0): dtor, `wkStandbyLogin`/`Logout`.
  - Base list 0x8056CE40.
  - `__RTTI__4CLib` = `lbl_eu_80663788` → "CLib" in **.sdata2** at 0x8066A4C8.
- **Current source:**
  - `__declspec(novtable)` at CLib.hpp:11.
  - Hand vptr store at CLib.cpp:~29.
  - Hand tables at ~139-175.
  - A UNIT_RULE (postprocess_reloc_names.py:~1319) maps `@stringBase0` to `lbl_eu_80522F88`.
- **Split prerequisites (verify, then land as presteps):**
  - .sdata2 0x8066A4C8–0x8066A4D0 is unowned, between CException and CLibCri. It is CLib's type name; the
    "CGXCache pool" comment is wrong.
  - .rodata 0x80522F88–0x80522FD8 sits in CException's range but holds CLib's pool ("CLibHbm", …, "CLib").
  - .sbss 0x806656D0 (`spInstance__4CLib` in JP) and 0x806656D8 (`spInstance__7CLibCri`) sit in
    CException's .sbss range.
- **Decision:** `class CLib : public CWorkThread`, `u32 unk1C4`, sizeof 0x1C8. There is no out-of-line
  `__ct__4CLib` in retail, so the ctor is inline. Remove the flag and retire the UNIT_RULE.
- **Risk:** only 3 of 6 functions match. Weak CWorkThread/IWorkEvent names and lists must dedup ahead of
  `@stringBase0`.

### 8.7 CProc (monolib/core) — hub, last of the monolib group
- **Retail CProc.o:**
  - `__vt__5CProc` 0x8056B1E0 (dtor, `wkStandbyLogin`/`Logout`).
  - `__vt__11reslist<Ul>` 0x8056B280 and its list 0x8056B28C `{__RTTI__17_reslist_base<Ul>,0,0}`.
  - `__vt__17_reslist_base<Ul>` 0x8056B298.
  - .sdata `__RTTI__11reslist<Ul>` 0x80663538 and `__RTTI__17_reslist_base<Ul>` `{name, 0}` 0x80663540.
  - .rodata: the two template names, then "(View)".
  - CProc's own RTTI lives in CGame.
- **Current source:**
  - Hand tables at CProc.cpp:~14-74.
  - A `CProcInitVptr` comma hack at ~82-99.
  - `__declspec(novtable)` at CProc.hpp:15.
  - A UNIT_RULE (postprocess_reloc_names.py:~1215) that swaps and injects the template blocks.
- **Decision:**
  - `class CProc : public CWorkThread` with `reslist<WORK_ID> mViewIDList` at 0x1C4 (0x20), `unk1E4` and
    `unk1E8`; sizeof 0x1EC.
  - A plain init-list ctor: base ctor, vptr, then the inline reslist ctors. W6 already reports a
    byte-identical `__ct__5CProcFPCcP11CWorkThreads` without novtable.
  - Remove the flag and retire the UNIT_RULE.
- **Risk:**
  - The hub header recompiles every derived class: CDesktop, CException, CLibHbmControl, CGame and
    CGameRestart, plus the kyoshin procs. That means a full `--all` regression sweep and a single owner.
  - Weak `__RTTI__5CProc`, its sdata2 name and its 0x14 list must dedup to CGame.
  - Sequence it after Q5, which also edits CProc.cpp.

### 8.8 CChildListNode (monolib/util) — verify only
- **Retail:**
  - `__vt__14CChildListNode` 0x8056BBA0 `{RTTI, 0, __dt__, Reset}`.
  - `__vt__34TChildListHeader<14CChildListNode>` 0x8056BBB0, with RTTI .sdata 0x806635E0
    `{"TChildListHeader<CChildListNode>", 0}`. There is no list because the base is private
    (`: private CDoubleListHeader`, as in the header).
  - Its own `__RTTI__14CChildListNode` (0x80661950, weak) and `__RTTI__15CDoubleListNode` sit in
    CTaskGameCf's .sdata, while their names and the 0x80525AAC list sit in CTaskGame's range. A
    CTaskGame/CTaskGameCf .sdata boundary (0x80661948–0x80661960) is probably mis-cut; that is a T5
    split item.
- **Decision:** no source change. The flag was already removed.
- **Measure:** whether the gate's linked (weak_dedup) view drops our extra `@132`/`@133`/`@135` locals.
  The raw objdiff shows .data 36.9% and .rodata 71%.

### 8.9 HBMBase (RVL_SDK/hbm)
- **Retail .data (+0xC50…+0xD18):**
  - `__vt__HomeButtonEventHandler` {RTTI, 0, onEvent, gui::EventHandler::setManager}, then its name and
    list {EventHandler}.
  - The gui::EventHandler vtable → RTTI {name, 0}.
  - Then +0xCD0 0x20 zero bytes, +0xCF0 "homebutton::gui::Interface", +0xD0C 0xC zero bytes. That is a
    **zero-filled weak Interface vtable plus RTTI**, whose real copy HBMGUIManager owns (linked earlier;
    `__RTTI__homebutton_gui_Interface` 0x80548DD0).
  - Every sibling HBM object carries type names, and the library default is `-RTTI on`.
- **Current source:** a novtable forward-declaration hack (~l.7) and hand tables (~3263-3304) with a
  `filler{0}` stand-in. Data currently matches 100%.
- **Decision:** use the real HBM headers, drop the novtable hack (Interface is not novtable) and the hand
  tables, and remove the flag.
- **Risk / measure first:** our object will carry *relocated* bytes in the dead Interface block, while
  retail has zeros there. That retail zero-retention of a deduped weak copy is unexplained. Probe objdiff
  plus the final DOL bytes before landing. Do not regress the 100% data without a documented reason.

### 8.10 CfObjectPoint (kyoshin/cf/object)
- **Retail:**
  - `__vt__Q22cf13CfObjectPoint` .data 0x8052A3B0 (0x178), slot 0 → `__RTTI__Q22cf13CfObjectPoint`
    (0x80661CB0).
  - Overrides: +0x48 loadPointData, +0x54 dtor, +0x58/+0x5C/+0x60/+0x68/+0x6C/+0x70/+0x9C/+0xA0/+0x158/+0x160.
  - Point's RTTI {"cf::CfObjectPoint" 0x804FC120, list 0x8052883C = {CObjectState, CObjectParam,
    CfObject}} lives in **CfObjectColl**'s range.
  - Weak inline virtuals: `isCollEnabled` 0x800ACED0 (end of CfObjectColl .text) and `func_80047814`
    0x80047DFC.
- **Current source:** lines ~20-260 re-declare the whole CObjectState→CfObjectPoint hierarchy locally as
  "novtable", and `~CfObject` hand-stores `__vt__Q22cf8CfObject` (~l.107).
- **Decision:**
  - New shared `src/kyoshin/cf/object/CfObjectPoint.hpp` on top of CfObject.hpp: `class CfObjectPoint :
    public CfObject`, sizeof 0x94.
  - Members: 0x70 `u8* mPtr70`, 0x78 `char mName[0x14]`, 0x8C `u16 mIndex8C`, 0x90/0x91 flags (all
    name-guess).
  - `isCollEnabled` and `func_80047814` defined inline in the class.
  - Delete the local hierarchy and the hand vptr store, then remove the flag.
  - Do this **after Q1**, which edits the same slot +0x88 in this file.
- **Risk:** CfObjectColl.hpp:~27 has a second, conflicting `CfObjectPoint` declaration (non-virtual
  `isCollEnabled`). The two must merge into the new header in one change, so this task owns both headers.

### 8.11 CfObjectColl (kyoshin/cf/object) — splits first
- **Retail** (.data 0x80528600–0x80528858, .sdata 0x80661C78–0x80661CB8):
  - The Coll vtable 0x80528600 (0x178) → `__RTTI__Q22cf12CfObjectColl`. Overrides: +0x54 dtor, +0x58
    resetCollTimer, +0x5C enableCollision, +0x6C refreshCollLink, +0xA8 syncCollVectors, +0xB8
    copyCollPosition.
  - Base list {CObjectState, CObjectParam, CfObject, CfObjectPoint}.
  - Then five 0x10 impl vtables {RTTI, 0, draw, query}, each with list {CfCollImpl}: Capsule 0x805287A0,
    Cylinder 0x805287C0, AABB 0x805287E0, Sphere 0x80528800, Circle 0x80528820.
  - Then Point's list.
  - `__RTTI__CfCollImpl` 0x80661CA8 has no list, and there is no `__vt__CfCollImpl` anywhere.
  - A scratch one-TU probe (Circle, Sphere, AABB, Cylinder, Capsule, then Coll, plus function-local
    statics) reproduces the retail vtable, RTTI and name order and sizes exactly.
- **Split prerequisites (US vs JP):**
  1. .rodata should start at 0x804FC088 (the RTTI names). US gives 0x804FC088–0x804FC0F8 to
     CfCollSphereImpl.cpp; JP starts CfObjectColl .rodata at its type strings.
  2. .data should start at 0x805285E8: a 0x18 registry {&Sphere, &Circle, &Sphere, &AABB, &Cyl,
     &Capsule}, currently under code_800AA008. In JP, `lbl_8052BDB8` starts CfObjectColl .data.
  3. .sbss 0x80663EA0–0x80663EC8 (the five guard byte + object local statics) is under code_800A75FC;
     JP gives it to CfObjectColl.
  4. Key-function rule: the impl vtables in Coll's data imply the impl virtuals are defined in the
     **same TU**. So the `CfColl{Circle,Sphere,AABB,Cylinder,Capsule}Impl.cpp` text ranges
     (0x800AB4A0–0x800ABC9C) are probably the head of CfObjectColl.cpp. Decide the merge with JP split
     evidence; do not invent it.
- **Current source:**
  - `class __declspec(novtable) CfObjectColl` (hpp:~35).
  - vptr stores through `extern u8 lbl_eu_805287A0[]…` (hpp:~117-121, cpp:~51-67).
  - A CfCollImpl view with wrong slot names (hpp:~92).
  - Impl methods as free functions like `CollCapsule_DrawDebugShape(void*, CfCollCapsuleImpl*)`, whose
    second parameter is really `CfObjectColl*`.
- **Decision:**
  - `class CfObjectColl : public CfObjectPoint`, fields 0x94–0x162, sizeof 0x164 (name-guess on
    fields; verify sizeof from the allocation site).
  - `class CfCollImpl { virtual void draw(CfObjectColl*) = 0; virtual int query(CfObjectColl*, CfObject*,
    ml::CVec3*, float) = 0; };`, probably `novtable`, because retail has no CfCollImpl vtable. Here
    novtable is the real attribute, not a hack; cite this evidence.
  - Five empty leaf impl classes.
  - The registry function holds five `static` leaf objects and a `static CfCollImpl* const tbl[6]`.
- **Risk:** the split moves touch three neighbouring units. Land them as presteps with JP evidence first,
  and only then do the class task.

### 8.12 CChainActorList (kyoshin/cf/chain) — split question first
- **Retail** (.data 0x8053826C–0x80538358):
  - {RTTI, 0, dtor} vtables for CChainChance, Timer and Member.
  - CChainActor 0x80538290 (0x78, 28 slots) and CChainActorList 0x80538308.
  - `reslist` 0x80538314 plus list 0x80538320, `_reslist_base` 0x8053832C, CChainTemp 0x80538338,
    `Flusher<CfObjectActor>` 0x80538348.
  - Weak RTTI at .sdata 0x80662A40–0x80662A88 and names at 0x8050ED18…. No base lists except reslist's.
  - The Chance/Timer/Member/Temp/Flusher dtors are weak copies in CBattleManager .text
    (0x800D9744–0x800D9998), so those classes have inline virtual dtors.
- **Split anomalies:**
  - CChainActor's virtuals sit in "CChain.cpp" .text (0x8027B284–0x8027CED4, ending in `~CChainActor` at
    0x8027CE54, the shape weak copies have), yet CChain.cpp owns no vtable or RTTI.
  - By the key-function rule, a CChainActor TU (≈0x8027BFA8–0x8027CED4) should own .data
    0x8053826C–0x80538308, .sdata 0x80662A40–0x80662A60 and .rodata 0x8050ED18–0x8050ED68.
  - JP has the same cuts, so there is no independent check yet.
  - Also suspicious: the Pc/Ene final vtables 0x80538458/0x805384E0 sit under CEquipItemBox's .data.
- **Current source:** hand `__RTTI__…[2]` in .sdata, `void*[]` vtables `lbl_eu_8053826C…` and extern "C"
  slot functions (~965-1092); the ctors store `&lbl_eu_80538290` by hand (~67-91).
- **Decision:**
  - A real `cf::CChainActor` with 28 virtuals in vtable order and no polymorphic base.
  - Chance/Timer/Member/Temp, each with an inline `virtual ~X() {}`.
  - The real `reslist<T>` / `_reslist_base<T>` (`monolib/util/reslist.hpp`) and `cf::Flusher<T>`
    (`src/kyoshin/cf/util/Flusher.hpp`).
  - Remove the flag.
  - Blocked on the split decision.
- **Risk:** .rodata gaps: 7 bytes after the 0x11-byte names (0x8050ED29, 0x8050ED51). Check MWCC name
  alignment before assuming they are padding.

### Leaf-first order (Q8)
0. Prerequisites, already real: IWorkEvent, CWorkThread, CDoubleListNode/Header, reslist templates.
1. **ut_ResFontBase**: flag flip only.
2. **CChildListNode**: verify only.
3. **CPackItem**: private base. Then CArcItem and CLibStaticData::CItem.
4. **CWorkRoot**: delete the hand RTTI and flip.
5. **CTaskGamePic**: CTaskGameEvt template plus ctor rename.
6. **CProcRoot**.
7. **CLib**: after its 3 split presteps.
8. **CProc**: hub, single owner, `--all` sweep, after Q5.
9. **HBMBase**: after the zero-block probe.
10. **CfObjectPoint**: after Q1, owning CfObjectPoint.hpp and the CfObjectColl.hpp duplicate.
11. **CfObjectColl splits**, then the CfColl*Impl TU decision, then **CfObjectColl**.
12. **CChain / CChainActor / CChainActorList split decision**, then **CChainActorList**.

---

## Ready for hy4 sweep vs needs measurement

| Item | Status | Gate before or with the sweep |
|---|---|---|
| Q1 void chain (pushRefreshValue/Extra) | **ready** | Mechanical edit. Accept a documented CfObjectMove ✓ drop; regain later with allowed shapes. |
| Q2 CCol3/CCol4 retype + `CCol3::operator*` | **ready** | One owner for CScnEnvLgtCtrl.* and CCol3.hpp. Scratch is byte-exact; hexdiff the 4 functions. |
| Q5 CViewFrame const members + renames | **ready** | Whole-CView.o hexdiff. Sequence before CProc (8.7). |
| Q7a EvtSeqGetCounter100 | resolved | Optional unextern_c rename. |
| Q7d BdatGetItemType | resolved (no hub change) | Retry W6-27 with a `u8` local. |
| Q8.1 ut_ResFontBase flag | **ready** | Data % and link. |
| Q8.2 CTaskGamePic | **ready** | Ctor ✓ under -O4,s. |
| Q8.3 CPackItem (+CArcItem, CLibStaticData::CItem) | **ready** | grep implicit base conversions first. |
| Q8.4 CWorkRoot | **ready** | Data via the weak_dedup view. |
| Q8.5 CProcRoot | **ready** | `create` extab. |
| Q3 MPS_SYSHDR + Wii/1.1 flip | needs measurement | Whole-unit % for mps_dec and mps_get under Wii/1.1. mps_get is Matching today. |
| Q4 CChain::isChainActive + getChain | needs measurement | Pilot the spelling (`int`/`bool`, `&&`/if-form) on checkArtUsable, UVF88, isTypeId1to24 and updateBattleAction, then sweep ~20 TUs. |
| Q6 implicit operator= family | needs measurement | Hub-header retypes (CActParamAnim/Data) with sizeof/offset static asserts and an includer census. |
| Q7b BdatValue union | needs measurement (decided) | Pilot 1–2 pun TUs, then sweep 45 units in three passes. |
| Q7c bdatResolveItem u16 | needs measurement | Whether the callee gains a `clrlwi`. |
| Q8.6 CLib | needs measurement | 3 split presteps first. |
| Q8.7 CProc | needs measurement | Hub: `--all` sweep and single owner. |
| Q8.8 CChildListNode | needs measurement | weak_dedup view of the extra locals. |
| Q8.9 HBMBase | needs measurement | Probe the retail zeroed Interface block versus our relocated copy. |
| Q8.10 CfObjectPoint | needs measurement | After Q1; merge the duplicate declaration in CfObjectColl.hpp. |
| Q8.11 CfObjectColl | needs measurement | 3 US split fixes plus the CfColl*Impl TU-merge decision (JP evidence). |
| Q8.12 CChainActorList | needs measurement | CChain/CChainActor TU-boundary decision first. |

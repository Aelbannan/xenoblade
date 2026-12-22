# PC port risks in matched code

Audit date: 2026-12-23, at `eb3c5c495`. Scope: `src/kyoshin`, `libs/monolib`, `libs/nw4r` and `include`.
`RVL_SDK` and `CriWare` were not audited.

A byte match proves that our source is right for one compiler and one ABI: MWCC on 32-bit big-endian PowerPC.
It does not prove that the source is right anywhere else. This file lists what we found that a PC build would
expose, how it was found, and how to repeat the check.

All counts are **minimums**: the first pass could parse 573 of 683 TUs, and the prototype and layout checks cover only those.
The audit now parses 663; group 1 was redone with that coverage, the counts for the other groups are from the first pass.

## Summary

| # | Group | Size | Effect on PC |
|---|---|---|---|
| 1 | Prototypes that disagree with the definition | 50 mismatches, about 15 harmful, plus 24 found later. All fixed | Links, then misbehaves silently |
| 2 | Assembly without a fallback | 28 blocks in 10 nw4r files, 9 more in `OSFastCast.h` | Returns uninitialised values |
| 3 | 32-bit pointer assumptions | 549 pointer-to-integer and 490 integer-to-pointer casts, 88 raw-offset lines | Crashes on 64-bit |
| 4 | Port-wide decisions | Endianness, null `this`, argument order | Depends on compiler and flags |

## 1. Prototypes that disagree with the definition

Status of the fixes: see [Group 1 status](#group-1-status).

**Returns nothing, but the caller uses the result.** On PPC the callee's own tail call leaves the right value in `r3`.

- `CfRes_readCommonArchive` (defined `void`; `CfScript.cpp` stores the returned `CFileHandle*`)
- `CHelp_ForwardPartyNotice` (defined `void`; `CHelpListHolder.cpp` tests it)
- `CfRes::delegateOp0`, `CfRes::delegateOp1` (declared `int`, no `return`)

**Returns `bool`, but the caller uses the result as a pointer.**

- `BattleGaugeTierVoiceGate`, called from `CCharVoiceMan_EnqueueGaugePairVoice`

**The caller leaves out an argument** that happens to be in the right register already.

- `scnImN4AddFrameId`, called from `CMdlLook::markFrame` without the frame id
- `TutorialList_PlayTutorialVoice`, called from `CCharVoiceMan_EnqueuePcStateVoice` without the actor
- `__ct__CScnItemLightNw4r`, called from `constructItemLightNw4r` without the user data
- `ScnCamPointAt`, called from `CModelDispMakeCrystal::UnlinkFileSlot` without the roll angle. This one is wrong on
  Wii too: retail loads `f1` before the call and our build does not.

**The caller passes `double`, the callee takes `f32`.** Both travel in the same PPC register.

- `cerandRandDir`, `cerandRandBox`, `cerandRandCylinder`, called from `CEffectObj::PickEmitVec`.
  Retail computes the radius with `fdivs`/`fsubs`, so `f32` is right.

**The callee returns `bool` or `u8`, the caller reads `int`.** The upper bits are undefined on x86.

- `isBattleEventKind3`, `ShopBuy_HasInstance`, `MenuShopSellIsCreated`, `MapSelectSCIsCreated`, `DevFile_GetByteA9`

**Can reach the end of a non-void function.**

- `CChainActorList::FindOrCreateActor`, when it creates a new actor. Both callers ignore the result.

### Lower-risk mismatches, not part of the group 1 fix

- **Pointer passed as `u32`** (breaks on 64-bit only): `BtlDmg_FilterNotifyDamage`, `CfSoundMan_PlayActorParam`,
  `CmText_ParseWithStaticProc`, `InfoCfGetUnk0C`, `InfoCfGetUnk10`, `ObjPoint_SetName_13FC`, `SchedRes_AllocEntries`,
  `Tok_FormatRes`, `drawScreenMarker`, `requestOrderConfigVoice`
- **Float in a different position** (breaks on Win64, where argument slots are shared): the extra pointer argument to
  `CERotYMatrix`. `ScnCamPointAt` had the same problem in `CModelDisp.cpp` and `CModelDispEquip.cpp`; the group 1 patch fixes it.
- **Width or unused-result differences:** the rest of the 50. Run the tool for the full list.

## 2. Assembly without a fallback

`PLAN.md` §17.6 requires every paired-single backend to have a portable fallback. These blocks have no `__MWERKS__` or
`NONMATCHING` guard, so with assembly disabled the functions return an uninitialised local (for example `FAbs`, `FInv`).

| File | Blocks |
|---|---|
| `libs/nw4r/src/math/math_types.cpp` | 7 |
| `libs/nw4r/include/nw4r/math/math_types.h` | 6 |
| `libs/nw4r/include/nw4r/math/math_arithmetic.h` | 3 |
| `libs/nw4r/include/nw4r/g3d/platform/g3d_cpu.h` | 3 |
| `libs/nw4r/src/g3d/platform/g3d_cpu.cpp` | 3 |
| `libs/nw4r/src/math/math_triangular.cpp` | 2 |
| `ut_algorithm.h`, `g3d_fog.cpp`, `math_arithmetic.cpp`, `db_assert.cpp` | 1 each |

The blocks that do have a guard were not tested for correct fallback results.

## 3. 32-bit pointer assumptions

- **Casts.** The most pointer-to-integer casts are in `code_800A75FC.cpp` (34), `CItemBoxLine.cpp` (29) and
  `CBattleManager.cpp` (28).
- **Raw offsets.** 88 lines match the pattern; some are harmless arithmetic. Start with `CScn_80496B0C.cpp` (16),
  `CFloorMap.cpp` (14) and `CArtsParam.cpp` (4), which step through objects by fixed byte offsets.
- **Classes with a different layout in different TUs.** 19 names were flagged. About 8 are templates or nested types
  that differ legitimately. The ones to unify: `CFileHandle`, `CEventFile`, `CDeviceFileJob`, `CLibLayout`,
  `PackedFont`, `ArchiveFontBase` (and its `ConstructContext`), `ResFontBase`, `FontInformation`, `AxManager`, `Vec3`.
  `CDeviceFileDvd.cpp` also calls through a hand-numbered dummy vtable.
- **No size checks.** The audited source has no compile-time assertion on any structure size, so a layout change on a new
  platform would go unnoticed.

A 32-bit PC build would avoid most of this group at first.

## 4. Port-wide decisions

- **Endianness.** Clang cannot detect this. Start with file loading (BDAT, BRRES, layouts, saves), then the 138 bitfield
  lines, 130 pointer-pun lines and 58 four-character-tag lines.
- **Null `this`.** 19 checks compare `this` with null. Modern compilers delete them; build with
  `-fno-delete-null-pointer-checks`. These are probably retail's own code.
- **Argument evaluation order.** 8 calls in `pluginCfs.cpp` and `pluginSnd.cpp` use `idx` (or `argPos`) and its
  post-increment in one argument list. The result depends on the compiler.
- **Returned address of a local.** `CGimmickGlobal::findPosByRow` (`code_801F3BE0.cpp:514`).
- **Uninitialised on some paths.** `reloadInRange` (`radius`), `CtrlAct::snapFacingAng` (`facingPairA`), and four places
  in nw4r `snd`. Check each against retail before "fixing" it: the bug may be Nintendo's or Monolith's.
- **Fixed address.** `MemManager::initialize` assumes MEM1 starts at `0x80000000`.

## How these were found

`tools/coop/port_audit.py` repeats the whole scan. It only reads the tree, and takes about a minute:

```bash
.venv/bin/python3 tools/coop/port_audit.py --out /tmp/xb/port-audit --list protos
```

`--list` also accepts `layouts`, `ub`, `ptr64` and `text`. Full results, including the TUs that could not be parsed, go
to `summary.json` in the output directory. It needs a full LLVM clang (`brew install llvm`).

1. **Parse every TU with clang**, using `compile_commands.json`. Two additions were needed to get past the headers:
   `-I.`, and a small shim that provides `std::strlen`. This raised the parsed count from 197 to 570 TUs.
   A TU clang still rejects is preprocessed and parsed again without the declarations that only MWCC accepts (mixed
   language linkage, late explicit specialisations), then as C++11. That gives 663.
2. **Compare prototypes through LLVM IR.** Each TU is compiled for 32-bit PPC, and the type of every function definition
   is compared with the type each caller used. All pointers have the same IR type, so only differences the ABI can see
   are reported. Neither the linker nor `hexdiff` sees these: `extern "C"` names and C++ return types are not in the symbol.
3. **Compare class layouts** by name across the same IR.
4. **Collect undefined-behaviour warnings** (missing return, uninitialised read, unsequenced arguments).
5. **Parse again as 64-bit x86** and collect casts that change pointer width.
6. **Search the source text** for raw offsets, fixed addresses, unguarded assembly, bitfields and tags. Generated `.ctx.c`
   files are excluded; including them gives meaningless counts.
7. **Check suspicious sites against retail assembly** in `build/us/asm`, to separate our mistakes from retail's own code.

### Limits

- TUs that clang cannot parse are skipped by the prototype and layout checks. Clang also reports fewer warnings in them.
- Two callers that agree with each other but not with retail are not detected.
- A wrong type with the same size and register class, or a wrong name, is not detected.
- Endianness, timing, and GX or hardware behaviour are not covered.

## Group 1 status

Fixed on 2026-12-23: the audit reports **0 mismatches** in the 663 TUs it can parse. Rechecked after rebasing onto `a69ca94b7`. No matched function was lost.

The wider coverage added 24 mismatches to the original 50. The harmful ones:

- `ErrWin_PlayBattleVoice_5970`: called from `CCharVoiceMan_EnqueueRebindVoice` without its three arguments
- `CActorParam::CActorParam_getCopyParam`: empty body, but its callers copy from the returned pointer. It now returns `this`,
  which compiles to the same single `blr`
- `CfObjectMove_relaySubB0Slot58`: one caller passed a fourth argument that does not exist
- `bool` or `u8` results read as `int`: `isBattleEventKind1`, `classifyBattleCommand`, `hasQuestWindow`, `isVisionAnimating`,
  `isQuestLogMenuActive`, `isKizunaTalkActive`, `TalkWin_IsActive_CD24` and others

MWCC masks a narrow return value at the call site. If retail does not mask it, the function returned `int`; this decided
whether to fix the declaration or the definition.

Still open:

- **`scaleVec3f` and its siblings are `ml::CVec3` members under made-up names.** `initLights2` in `CScnVirtualLight` proves
  it: written as `ml::CVec3(x, y, z) * 4.0f`, all 173 instructions equal retail and only the callee names differ. No
  wrapper is needed, and the audit reports no mismatch.

  | Stand-in | Real member |
  |---|---|
  | `scaleVec3f`, `subVec3f`, `cfCam_psAddVec3` | `operator*`, `operator-`, `operator+` |
  | `copyVec3f`, `copyVec3Words` | copy constructor, `operator=` |
  | `writeVec3f`, `noopAnimVec3` | `CVec3(x, y, z)`, `CVec3()` |

  The other callers (`CfCam`, `CMdlDynamics`, `CPartsChange` and more) still use the stand-ins, with one pointer signature
  everywhere, so they are safe to port. Converting them is open work. `CfCam` calls these members but inlines the nw4r
  helpers, so `-inline off` for the whole file is wrong there (exact matches fell from 151 to 124). Declaring the members
  non-inline in `CVec3.hpp` lost 51 matches in 13 units, because units such as `code_804CC2B8` do inline them.
- **`CScnLightMan` constructor.** Correct, but not matched (89%). Passing the user data costs 4 bytes, so it landed with an
  `extab` allowance (`docs/land_gate.md`).
- **20 TUs clang cannot parse.** `summary.json` lists them.
- **No gate yet.** Nothing stops new mismatches from landing. `tools/coop/port_audit.py` could become that gate.

# Float-pool (.sdata2) near-misses: findings and fix plan

Status: investigation, 2026-11-30. No source, config or split edits were made. All scripts are in
`tools/coop/floatpool/ (evidence: docs/evidence/floatpool/)` (copy them to `tools/coop/` if they should survive a reboot). The numbers below
come from the build objects present on 2026-11-30, while a wave was editing the tree, so expect
small drift.

## TL;DR

* A function whose code bytes match but whose `@N` pool relocs land at the wrong address can
  **never be fixed inside that function**. objdiff's `reloc_eq` accepts a pool reloc only when the
  symbol names match or the *section offsets* match. The offset of a literal depends on every
  literal the TU emitted before it. So ✓ for pool users is a **per-TU property**: the TU's
  `.sdata2` has to be reproduced in order, at least up to that slot.
* We confirmed MWCC's pool rules with the real compiler and flags (`tools/coop/floatpool/ (evidence: docs/evidence/floatpool/)exp/order/t1..t7`):
  - one pool per TU, deduplicated TU-wide;
  - entries are created function by function in emission order;
  - only constants used by emitted code get an entry (an unused inline or static adds nothing);
  - inline-body constants are created where the inline is expanded, not where it is defined;
  - int→float magic doubles (`0x4330000080000000` signed, `0x4330000000000000` unsigned) are
    created during that function's codegen, after its own literals;
  - doubles are 8-aligned, with padding.
* In our tree these properties are broken in four systematic ways. Each has an honest fix, and
  none of them is "add a label":
  1. **Split boundaries (wrong TU).** Retail pools contain a value twice in clean text-ordered
     groups, or one split's code references another split's literal. Since MWCC dedups per TU,
     that is impossible inside one TU, so the dtk split is wrong. The fix is a split edit.
  2. **Label crutches.** 103 units reference 475 of their *own* retail pool slots through
     `extern f32 lbl_eu_…`, and 22 files define pool slots with `__declspec(section ".sdata2")`.
     A labelled constant occupies no slot in our pool, so every literal after it shifts. Any new
     literal in such a TU is ◇ by construction. The fix is a TU-wide "pool flip" from labels to
     literals.
  3. **Pool-prefix blockers.** A non-matching function earlier in the TU emits the wrong literals:
     a double where retail has a float, a missing signed conversion, `const s32` locals that land
     in `.sdata2`, or an unpaired retail function. The fix is to match that function first. It is
     a normal wave target, chosen by pool order.
  4. **Dead-stripped/unreferenced slots** (81 units have retail pool slots with no retail
     reference). These need either the neighbour split (1) or reconstruction of a stripped
     function under the dead-strip policy.
* **Census:** 1170 units scanned; 489 have a retail `.sdata2`. 207 already match byte-for-byte, and
  185 of those use only literals, which shows the all-literal end state works. 282 differ.
  **125 functions in 53 units are pool-only near-misses**: code identical after masking relocs, all
  differing relocs into `.sdata2`/`.sdata`, values equal. Another 2 point at different values. 122
  of the 125 already show 100% fuzzy in the report, so they are exactly the "◇ not ✓" rows.
* **Expected ✓ gain**, where "after" means after the actions in §5:
  - about 4 functions immediately, from flip-only units;
  - about 25–35 after the split fixes plus flips in those TUs;
  - the remaining ~90 come in as their pool-prefix blocker functions match (§4.3). With a
    pool-order selection rule they become cheap wave targets: the blocker list is
    `tools/coop/floatpool/ (evidence: docs/evidence/floatpool/)blockers.txt`.

## 1. How the comparison works (why ◇)

`tools/coop/lib/full_match.py` and objdiff compare a reloc pair as equal when
`section_name_eq && (name+addend equal || target address equal)`.

* An extern `lbl_eu_X` matches the retail local `lbl_eu_X` **by name**. That is why
  functions that use labels stay ✓ even when our pool is totally different.
* An `@N` literal matches only **by address**: our `@N`'s offset in our `.sdata2` must equal the
  retail slot's offset in the retail split.

So a function can become byte-identical and still be ◇. That is what WREG1-03, WREG1-07,
WREG3-07, WREG4-01 and WREG4-07 hit. The census check (`census.py`) uses the same rule: mask reloc
fields, then compare relocs by name or by section+address.

## 2. MWCC pool rules (verified experimentally)

Compiled with the project's flags (`-O4,p -ipa file -inline auto -str reuse,pool,readonly …`) using
`build/compilers/Wii/1.1/mwcceppc.exe`. Sources are in `tools/coop/floatpool/ (evidence: docs/evidence/floatpool/)exp/order/`.

| test | source shape | emitted `.sdata2` | rule |
|---|---|---|---|
| t2 | a: `0.5f, 9.0f`; b: `3.0f`; c: `7.0f + 0.5f` | 0.5, 9, 3, 7 | TU-wide dedup, function order |
| t3 | unused `inline` (0.711) and unused `static` (0.25) | 0.5, 3 | only constants of emitted code |
| t5 | extern `dead()` uses 42.0 | 0.5, 42, 3, pad, magicS, magicU | non-static functions always emit; magic created during codegen, after that function's literals, 8-aligned |
| t6 | a: `(float)int * 0.5f` then b: `3.0f` | 0.5, pad, magicS, 3, … | magic belongs to the function that converts, not to the end of the TU |
| t7 | `inline h` (0.711) defined first, used only in d; c: `5.0f` | 5, 0.711, 6 | inline-body constants are created at the expansion site |

Consequences:

* If the source has the original shape (all literals, real inline helpers, retail function order,
  the same float/double typing), the compiler reproduces the retail pool. The 185 literal-only
  byte-equal units confirm this.
* A pool **order** mismatch in a TU with no labels is always a symptom of a source-shape difference
  in some function at or before the divergence point. Examples: a literal written as `double`
  instead of `float`, a hand-expanded inline, or an inline in our header that retail's header did
  not have. `math_geometry` is an example: our `TanDeg`/`TanFIdx` constants are emitted before
  `FRUSTUM::Set`'s `0.5f`, while retail emits `0.5f`, then `Set#2`'s `0.0f`, then the trig
  constants. That points at our inline expansion of `TanDeg` in `Set(fovy…)`.
* Retail duplicates of one value inside one split, in **text-ordered groups**, can only mean two
  TUs (rule: TU-wide dedup). Duplicates whose text ranges overlap are legitimate named const
  objects or small `readonly` string literals (`-str readonly` puts them in `.sdata2`). The
  `mixed` rows in `splitcheck.txt` are of this kind.

## 3. Census (`tools/coop/floatpool/ (evidence: docs/evidence/floatpool/)`)

| script | output | what it finds |
|---|---|---|
| `census.py --json census.json` | `census.txt` | pool-only near-miss functions (masked code equal, only pool relocs differ) + per-unit pool profile |
| `classify.py -v` | `classify.txt/json` | root-cause tags per differing unit (EXTERN / UNPAIRED / UNREF / RETAIL_DUP / EXTRA / MISSING / LOCAL_STATIC / ORDER) |
| `splitcheck.py` | `splitcheck.txt` | (a) dedup-group split evidence; (b) retail cross-split `.sdata2` references |
| `blockers.py` | `blockers.txt` | per near-miss unit: first diverging pool offset and the retail function that first uses it |
| `poolusers.py <unit>` | — | each retail slot → referencing retail functions |
| `tuscan.py <unit…>` / `rangesplit.py <unit> <cuts…>` | — | per-function data-section ref ranges, for picking split cuts |
| `pooldump.py <unit> [fn]` | — | retail vs ours pool side by side, plus per-function slot lists |
| `trycompile.py <unit> <modified.cpp>` | `exp/` | compiles a modified copy out of tree and reports exact-match functions gained or lost (no `build/` writes) |

Repo-wide numbers:

* Units with a retail `.sdata2`: **489**. Byte-equal: **207**, of which 185 are literal-only and 6
  use labels only. Differing: **282**.
* Pool-only near-miss functions: **125 in 53 units**, plus 2 value-diff. The largest:
  - CArtsInfo 17
  - KPAD 10
  - CPcKizunagram 8
  - CBattleManager 5+1
  - CActorParam 5
  - CScrollBar 5
  - CMenuPTGauge 4
  - CPartsChange 4
  - math_geometry 4
* Root-cause tags over the 282 differing units (one unit can have several):
  - EXTERN 103
  - EXTRA 94: values we emit that retail does not
  - ORDER-only 91
  - UNREF 80
  - RETAIL_DUP 67
  - MISSING 51
  - UNPAIRED 40
  - LOCAL_STATIC 33: `@LOCAL@…` function-static consts that retail does not have
* Primary bucket (first applicable), with the pool-only functions in each:

  | bucket | units | pool-only fns |
  |---|---|---|
  | SPLIT (clean dedup groups or a neighbour cross-ref) | 40 | 29 |
  | UNPAIRED retail pool user | 27 | 8 |
  | UNREF retail slots (dead-strip or neighbour) | 54 | 28 |
  | VALUES (code mismatch, double/float, local statics) | 76 | 38 |
  | ORDER-only (same values, wrong order) | 66 | 17 |
  | EXTERN-only (flip-ready: values all present) | 19 | 4 |

* Split evidence:
  - 20 units have clean text-ordered dedup groups, and 12 of them have two or more *referenced*
    groups.
  - 37 `lbl_` cross-split references exist in retail. Single-neighbour cases are split errors.
    Cases with several foreign users (CfColl*Impl ×5, CfCamEvent ×3 Intf, `auto_11_8066AF20`
    ×10) are real named global constants and need real names, not literals.
* `__declspec(section ".sdata2")` pool definitions in real sources: 22 files. The largest are:
  - CVision 17 (byte-equal today, but that is forced-section reconstruction)
  - CfCollCylinderImpl 7
  - CfGimmickEne 6
  - CBattleManager 5
  - CfGimmickItem 4

## 4. Per-unit findings

### 4.1 `libs/monolib/src/lod/LODMemMan.cpp` (WREG1-03, WREG4-01)

Retail pool `0x8066A6C0..0x8066A728` (0x68 bytes):

`0, 0.001f, 1.2d, 0.004d, 1.0f, magicU, magicS, -1, 0.5, 40.74(256/2π), 2, 90, π/128, 100, 255, 0.1, 360 | 1.0f, 0x000000ff, 255.0f(+pad)`

* **Split:** the second group, `0x8066A718..0x8066A728` (`1.0f` duplicated, `0xff`, `255.0f`), is
  used only by text `+0x448c..` (`initLightScales`, `reloadChildGxLights`), and that text also
  touches its own `.rodata[+0x10]` and `.sbss[+0x8]`. It is the head of the next TU. The next split
  `UnkClass_80471EC8` starts at `0x8066A728` (`MpfBillboardCount`), and its pool is also
  referenced cross-split by MPFDraw*. So the LODMemMan split tail is a separate TU. Its text start
  is somewhere in `0x80475420` (`setLightScale`, +0x4470) … `0x8047543C` (+0x448c). The exact cut
  needs the extab and `.rodata`/`.sbss` check below.
* **Labels:** `lbl_eu_8066A6C0`, `6D8`, `6E0`, `70C` and `718` are referenced by about 25 sites,
  mostly in functions that are already ✓. Our pool therefore starts with
  `0.001d, 1.2d, 0.004d, magic, 1, 0, …`.
* **Prefix blocker:** `rebuildFromSharedBuffer` (86%) is the first pool user. Retail emits
  `0.0f, 0.001f, 1.2d, 0.004d, 1.0f` from it. Ours emits `0.001` as a **double** (`3f50624de0000000`,
  from `const f32 cScale` multiplied in f64) and adds three `@LOCAL@` statics (`cFIdx`, `cScale`,
  `kMul`, `kBase`). Retail also has `90.0f` and a signed magic that no function of ours emits.
* **Experiment** (`trycompile.py`):
  - held WREG4-01 patch with labels: +3 exact (`resetAndReload`, `resetFrameFields`,
    `unlinkElement`);
  - the same patch with *all* labels flipped to literals: 64 vs 66 before. The pool still diverges
    at +0x4 because of the `rebuildFromSharedBuffer` problems above.

  So in LODMemMan the flip alone is not enough. It has to come after (a) the split cut and (b)
  `rebuildFromSharedBuffer` emitting the retail literal set.
* `updateElementLod` (WREG1-03, needs slot `0x8066A710 = 0.1f`) becomes ✓ when the prefix up to +0x50
  matches.

### 4.2 `src/kyoshin/cf/CBattleManager.cpp` (WREG1-07)

Retail pool `0x80666DD0..0x80666E90`: 40 entries, no clean dedup groups (the split is fine).

Ours is 0x128 bytes, against 0xC0 in retail:

* Lines 213–226 **define** `lbl_eu_80666DD0/DD4/DE0/DE8/E08/E10` as forced-section `.sdata2` data
  (0.6, 1, 2×magic, 0.5, π/128). They are referenced 115 times. They occupy offsets 0..0x1C in
  retail-declaration order, not first-use order. Retail is `0.6, 1, 0.01, 0, magicU, 0.5, …`.
* `spreadChainArtsHits` puts five `const s32` locals (`cSel13`, `cSel5A`, `cEvType2`, `cVal1000`,
  `cArt35`) into `.sdata2` as `@LOCAL@` objects. Retail has no integers in this pool. This is a
  code-shape error in that function, not a pool problem.
* Doubles `100d, 0.01d, 0d, 200d, 0.1d, 2.5d` at the tail come from a non-matching function that
  computes in `double` where retail uses `float`.
* The retail functions `initBattleActorState` and `prepareBattleMove` are unpaired, so their
  literals are missing.

The held WREG1-07 patch adds `lbl_eu_80666DDC` references. Slot DDC (0.0f) sits at retail +0xC,
after `0.01f` at +0x8. It can only be reached once the definitions block is gone and every earlier
function emits `0.6, 1, 0.01, 0`. The first diverging slot is +0x8, first used by
`CBattleMan_ApplyStatusRate` (99.79%). Fixing that function's `0.01f` is the actual blocker.

Review note: the patch also hand-expands `reslist<T>::push_back` twice ("written out because the
member call rotates scratch coloring"). That is an inlined-helper rewrite and should be held on its
own merits.

### 4.3 `libs/monolib/src/coli/code_804B2FF0.cpp` (WREG3-07) and `CColiProc.cpp`

Retail pool, split `0x8066AEA8..0x8066AED0`:

`+0 0.0f [UNREFERENCED here; referenced by CColiProc] | +8 0, 1, 0.5 (+pad) | +0x18 0, 1, 1e6 (+pad)`

That is three TUs:

* `0x8066AEA8` is **CColiProc**'s own `0.0f`. Our `CColiProc.cpp` has
  `extern "C" const f32 lbl_eu_8066AEA8` with the comment "Retail compares against the shared 0.0f
  pool entry … not a TU-local literal". That diagnosis is wrong: it *is* CColiProc's TU-local
  literal, and the CColiProc split simply has no `.sdata2` line.
* Group 2 is used by text `+0x428..+0x12e8` (`ColiSet*/ColiXform*/ColiUpdate*`, sbss 0x0..0xC).
* Group 3 is used by text `+0x1b10..end` (`ColiList*`, `Coli_Walk*`, `CTaskColiManager`, bss and
  `.data[+0xa8..+0x130]`, sbss +0x14). `__dt__16CTaskColiManagerFv` (+0x1aac) already touches
  sbss +0x14, so the cut is at `+0x1a54` (`__dt__26CTTask<16CTaskColiManager>Fv`) =
  **0x804B8C7C**.

With one TU, MWCC dedups group 3's `0/1` onto group 2's, so `lbl_eu_8066AEC0/AEC4` can never be
reached by literals. The held patch's `lbl_eu_8066AEB0/B4/C0` references are exactly the symptom.
`Coli_WalkQuery` even reads `*(const volatile f32*)&lbl_eu_8066AEC8`, a hack that the split fix
also removes.

### 4.4 `libs/monolib/src/effect/code_804CC2B8.cpp` (WREG4-07) and `CETrail.cpp`

Retail pool `0x8066B0D8..0x8066B188` splits into three clean groups (`poolusers.py`):

| group | pool | text (unit-relative) | users |
|---|---|---|---|
| A | `0x8066B0D8..0x8066B140` (1, 0, 2³¹, 0.5, magicU/S, … 360) | `+0x0..+0x7cc0` | `EffFxInitSceneFromSrc` … `EffFxBuildScaleMatrix` |
| B | `0x8066B140..0x8066B158` (0, 0.9, 2, 1, 255 +pad), all duplicates of A | `+0x7cc0..+0x9cb4` | EffectInit/EffectNode/RenderObj passes; touches `.rodata[0..0x20]` |
| C | `0x8066B158..0x8066B188` (1, 0, 2, 3, −2, magic, 0.5, magic) | `+0x9cb4..` | `EffFxAllocCubicTable`, `EffFxBuildTrailSegments` |

Group C is also referenced by retail **CETrail** (`__dt__804D6C60`, `TrailNode_Init`,
`Trail_DrawStrip`, `Trail_UpdateGeom`, `Trail_AppendPoint`: B158/B15C/B178/B180). Group C is the
head of the CETrail TU:

* CETrail's text starts at `0x804D0414+0x9cb4 =` **0x804DA0C8**, which is the `EffFxAllocCubicTable`
  address in symbols.txt;
* its `.sdata2` starts at **0x8066B158**.

CETrail's current split (`0x8066B188..0x8066B1B8`) also contains duplicates of 0, 1, 3 and a third
magic. `CETrailLight::Drive` (+0x1500) uses `0x8066B198..`, so `CETrailLight` is a further TU
starting at text `0x804DC1F0` (`Init__12CETrailLight`, CETrail +0x141c). It owns
`.bss[0..0x30]` and `.sdata[0x18..]`. The slot `0x8066B190` (197.33, referenced nowhere) sits at the
boundary. It is either the tail of CETrail or a dead-stripped constant; decide with the
`.sdata2`-alignment check below.

`func_804CD9EC` (TU A, slots +0x4..+0x28) needs TU A's pool prefix. The first divergence is +0x0,
whose first user is `EffFxInitSceneFromSrc` at 66%. Five label refs (`ext_labels=5`) shift it too.
`EffFxAllocCubicTable` becomes reachable as soon as TU C is its own TU, because it is TU C's first
pool user.

### 4.5 WREG4-11 (`code_804BD8E8`)

`lbl_eu_8065F428` is a `.bss` table (size 0x480) inside this TU's own `.bss`, not a pool slot. The
label counter fired because the patch added a second reference. The honest fix is to define and
name that table in this TU (a static array with the real element type). That is a
data-reconstruction task, not a float-pool one.

## 5. Patch plan

The orchestrator applies these. No new labels, no forced sections.

### 5.1 Split edits (mechanical, prestep scripts; verify each with `tuscan.py`/`rangesplit.py`, then the checkpoint gates)

Before writing the lines, confirm each cut against extab/extabindex (the function at the cut must
be the first extabindex entry of the new TU when it has one), `.ctors`, and `.rodata`/`.data`
first-reference offsets (`rangesplit.py <unit> <cut>`). `.sdata2` cuts must be 8-aligned, and the
values in the table already are.

| # | unit(s) | change | evidence |
|---|---|---|---|
| S1 | `monolib/src/coli/CColiProc.cpp` | add `.sdata2 start:0x8066AEA8 end:0x8066AEB0` | only CColiProc references AEA8 |
| S2 | `monolib/src/coli/code_804B2FF0.cpp` | `.sdata2 start:0x8066AEB0 end:0x8066AEC0`; `.text` end `0x804B8C7C`; move `.bss` (all), `.data` from `0x8056F468`, `.sbss` from `0x80665954` (or `…58`, check the TU1 sbss tail), and `.ctors` if its sinit is in TU2 → **new unit** `monolib/src/coli/CTaskColiManager.cpp` (`.text 0x804B8C7C..0x804B9B24`, `.sdata2 0x8066AEC0..0x8066AED0`) | dedup groups; sbss/bss/data partition |
| S3 | `monolib/src/effect/code_804CC2B8.cpp` | `.text` end **0x804DA0C8**, `.sdata2` end `0x8066B158`; recommended second cut: new unit for B at text `0x804D80D4` (+0x7cc0) … `0x804DA0C8`, `.sdata2 0x8066B140..0x8066B158`, `.rodata 0x80524500..0x80524520` | 3 dedup groups |
| S4 | `monolib/src/effect/CETrail.cpp` | `.text` start **0x804DA0C8**, `.sdata2` start **0x8066B158**, end `0x8066B190`/`0x8066B198`; new unit `CETrailLight.cpp` from text `0x804DC1F0` with `.sdata2` from the remainder, `.bss 0x8065FCA0..0x8065FD00`, `.sdata` from `0x80663B38` | retail CETrail refs to B158..B180; duplicate 0/1/3/magic |
| S5 | `monolib/src/lod/LODMemMan.cpp` | `.sdata2` end `0x8066A718`; `.text` end at the cut (`0x80475420` or `0x8047543C`); new unit for the tail (`.sdata2 0x8066A718..0x8066A728`, `.rodata` from `0x80523D90`, `.sbss` from `0x80665830`) | duplicate 1.0/255; MPF cross-refs |
| S6 | pairs from `splitcheck.txt` "cross-split" with a single neighbour: CMenuBattleDamage↔CMenuBattlePlayerState(+_ct), code_804E36DC→CSchedule, code_804645CC↔UnkClass_80466348, UnkClass_8046368C→code_804645CC/80468434, CActorParam→CfMapItemManager, code_800B06A4→CfGameManager, CfObjectPc→CfResPcImpl, `auto_11_80667700`→CfGameManager | move the referenced slots to the referrer's split, after the same check | one Opus/DeepSeek split-audit task per pair; the evidence is in the scripts |

Multi-user cases (CfCollCircleImpl/CylinderImpl slots used by 4–5 Coll TUs, `lbl_eu_80666268` by 3
CfCam*Intf, `lbl_eu_8066AF20` by 10 TUs) are **named global constants**. Rename them in symbols.txt
to their real names when known (header design, Opus). They must stay externs and must not be
flipped.

A split edit changes unit membership. Run `census_fixes.py splits`, the link/extab/text-order gates
and `registry_check` as for LYTMATERIAL-SBSS2. A new unit needs its source file, built by moving
the functions verbatim from the old `.cpp`. That is an agent task with an owned-file pair.

### 5.2 TU-wide pool flip (agent task type `pool-flip`, one TU per agent, hy4 is sufficient)

Brief:

1. In TU X, replace every reference to a label inside X's own retail `.sdata2` range with the typed
   literal of its retail value. Use `pooldump.py` for value and size: `size 4` → `f32`, an aligned
   `size 8` double → `f64`, and an 8-byte "float" whose second word is 0 at the end of the TU is a
   float plus linker padding, not `float[2]`.
2. Delete the `extern` lines and any `__declspec(section ".sdata2")` definitions of those slots.
3. Leave cross-TU named globals alone (the §5.1 multi-user list).
4. Accept only if `trycompile.py` (or hexdiff `--all`) shows **no lost ✓** and the unit's
   `.sdata2` equals retail up to linker padding. Otherwise drop the flip; that TU is
   blocker-gated (§5.3).

Flip-ready now (values all present, no split, unpaired or unref issue; 19 units):

CArtsParam, CTaskREvtSequence, cf/code_8018F8D8, COccCulling, code_801A929C, CPartyStateWin,
CEquipChange, CItemBoxGridSubMenu, CPresentWin, menu/code_80231950, code_8027513C, code_8028130C,
g3d_draw, snd_SoundArchivePlayer, snd_StrmPlayer, ut_CharWriter, CQuat, CViewFrame, CScnVirtualLight.

Verified: CQuat flip (`lbl_eu_8066A270[0]` → `1.0f`) keeps 4/4 ✓ and the pool becomes
`40.74, 0, 1` (equal up to linker padding). Expected: labels −50 or so, ✓ +4
(code_8018F8D8 1, CItemBoxGridSubMenu 1, snd_SoundArchivePlayer 2).

After S1–S5, flip the resulting TUs (CColiProc, code_804B2FF0, CTaskColiManager, code_804CC2B8,
CETrail, LODMemMan, LOD tail). Re-run `census.py`; the WREG3-07/WREG4-07 targets should then land
from their literal form.

### 5.3 Pool-order wave selection (wave planner change)

* `wave select` should **skip pool-only ◇ functions** as targets. They cannot be fixed
  function-locally. Instead it should select the **first-user blocker** from `blockers.py` when that
  blocker is < 100%. Examples:
  - `CBattleMan_ApplyStatusRate` (99.8%)
  - `rebuildFromSharedBuffer` (86%)
  - `EffFxInitSceneFromSrc` (66%)
  - `CMainMenu_DispatchState` (99.9%)
  - `TexMan_CountSubtreeNodes` (99.8%)
  - `CMat34::getRotAxis` (99.6%)
  - `__ct__Q22cf19CfHikariItemManagerFv` (99.9%)
  - `CfGameManager::resetGameFlags` (99.2%)
* The hint for that agent: "this function's literals must be `<retail slot values in order>`". Get
  the list from `poolusers.py`, which flags double-vs-float and `const int` locals.
* When the blocker is ✓ only via labels (many rows show `[100.0%]`), the TU is a flip candidate.
  When it is `UNPAIRED`, it needs the unpaired-function work first (CfGimmickEne
  `__ct__cf_CfGimmickEne`, CScnItemCamera `__ct__CScnItemCamera`).
* Agents may still **land the literal form** of a pool-only function when the gate shows no ✓ loss.
  It is the faithful shape and becomes ✓ automatically once the prefix is fixed. Tag it
  `pool-blocked:<unit>` in wave history so it is not re-selected.

### 5.4 Gate/tooling (optional, cheap)

* Add `census_fixes.py floatpool`, a wrapper around `census.py` + `splitcheck.py`, so this appears
  with the other mechanical censuses.
* Add a per-TU ratchet `sdata2_prefix_bytes` (longest retail-equal prefix, padding-tolerant) to the
  checkpoint report. A flip or blocker fix then shows progress even before any ✓ moves.
* Treat `__declspec(section ".sdata2")` float/double definitions as a faithful-ratchet counter
  (22 files). CVision's 17 are byte-equal today but are forced-section reconstruction and should
  be flipped like the rest.

## 6. Expected ✓ gain

| step | ✓ gain (functions) | confidence |
|---|---|---|
| 5.2 flips on the 19 flip-ready units | +4 (labels −50 or so) | high (CQuat verified) |
| 5.1 S1–S5 + flips of the resulting TUs | +5–10 (WREG3-07 ×4 via literals, `EffFxAllocCubicTable`, LOD tail `reloadChildGxLights`/`initLightScales` cases; `func_804CD9EC` still needs TU A's prefix) | medium (cuts need the extab check) |
| 5.1 S6 neighbour pairs + flips | +10–20 (SPLIT bucket holds 29 pool-only functions) | medium |
| 5.3 blocker-first selection | most of the remaining ~90, each blocker unlocking 1–17 near-misses (CArtsInfo 17, KPAD 10, CPcKizunagram 8) | depends on matching rate |

The hard ceiling per TU comes from the UNREF slots (81 units). They need neighbour-split moves or
dead-strip reconstruction with evidence; no source trick in the TU reaches them.

## 7. Landing report: §5.1 splits + §5.2 flips (2026-11-30)

Measured against the land-gate baseline (`tools/coop/land/state/last_snapshot.json`: hexdiff marks
by symbol across units, per-section identical data, extab) and `build/us/checkpoints/report_last.json`.
Final tree: full build 0 FAILED; `run.py link-gate` / `extab-gate` / `text-order-gate` OK;
`registry_check` OK; report LOST 0, matched_data 926964 → 927372 (+408). Hexdiff ✓ LOST 0, GAIN 2.
Gate data on the touched units: `.rodata` +24, `.sdata2` +72, no section drops. No unit's extab went
from passing to failing; the new CETrailLight and code_80471450 units pass extab. There are no symbol
renames; `/tmp/xb/floatpool/split.renames` lists the unit moves.

| step | landed | ✓ / data | labels |
|---|---|---|---|
| S1 CColiProc | `.sdata2 0x8066AEA8..AEB0` | ✓ =; pool = retail | −`lbl_eu_8066AEA8` (literal 0.0f) |
| S2 code_804B2FF0 → **CTaskColiManager.cpp** (new) | text 0x804B8C7C..0x804B9B24, `.ctors`, `.rodata 0x80524428..68`, `.data` from 0x8056F468, `.bss`, `.sdata` from 0x80663AB0, `.sbss` from 0x80665958, `.sdata2 0x8066AEC0..AED0`; default flags (same as parent) | 14/17 ✓ (same as before the move); CTaskColiManager pool = retail | AEC0/AEC4 flipped; AEC8 flipped everywhere except one site (below). Header decls AEB0/AEB4/AEC0/AEC4 removed. |
| S3/S4 group C → CETrail | code_804CC2B8 text end 0x804DA0C8 / `.sdata2` end 0x8066B158; CETrail text from 0x804DA0C8 (AllocCubicTable, EmptyStub, BuildTrailSegments stub, ShuffleNodeLinks) | +1 ✓ (EffFxAllocCubicTable ◇→✓) | −`lbl_eu_8066B15C` (CETrail), header decls B158/B15C removed |
| S4 CETrail → **CETrailLight.cpp** (new) | text 0x804DC1F0..0x804DC6C0 (Init, `__dt__804D80F0`, Drive, Trail_SnapFog, Trail_RestoreFog), `.sdata2 0x8066B198..B1B8`, `.bss 0x8065FCA0..FD00`, `.sbss 0x806659BC..C8`, `.sdata 0x80663B38..B40`; default flags | ✓ =; CETrailLight pool = retail (+32 B `.sdata2`); extab passes | Drive was already literal |
| S5 LODMemMan → **code_80471450.cpp** (new; JP addr of setLightScale) | cut at setLightScale 0x80475420 (no data refs; it shares the +0x96C..0x974 light-scale fields with initLightScales/reloadChildGxLights; extabindex is continuous so it cannot settle the cut); tail `.sdata2 0x8066A718..A728`, `.rodata 0x80523D90..98`, `.sbss 0x80665830..60`; same `-inline noauto` as LODMemMan | 21/21 ✓ in the tail, +1 ✓ (reloadChildGxLights ◇→✓); head `.rodata` now matches (+24 B, the RTTI name string is at +0); tail pool = retail (+16 B) | −`lbl_eu_8066A718` (1.0f) |

Notes on S5:
- The JP map has `__dt__Q23LOD9LODMemManFv` and `__vt__Q23LOD9LODMemMan` as `scope:global`.
  `~LODMemMan` is now declared in the header and defined `inline` out of class in LODMemMan.cpp,
  right after the `UnkClass_8046D144` ctor (0x804710D4), on the same pattern as the existing
  `inline LODMemMan::LODMemMan()`.
- With the header-inline dtor, the key function became OnFileEvent and MWCC moved the vtable and
  RTTI into the tail TU (non-retail).
- A plain out-of-line dtor put them back but stopped `~UnkClass_8046D144` inlining it (✓ lost).
  The `inline` definition keeps both.
- LODElem20 and LODPoolBlock moved into `LODMemMan.hpp`, since both TUs use them. LODElemList,
  LODBuf74 and LODArchiveHdr are tail-only.
- delegateMergeToSub now reads `self->mElementList`, not a `LODMemManLayout` cast.

UNIT_RULES: removed the `CETrail.o` entry (156 → 155, `check_unit_rules_frozen --ratchet` OK). Its
`.sbss` alignment field became a no-op once `.sbss` moved to CETrailLight. Its `pool_patterns`
rename of the signed magic onto `lbl_eu_8066B1B0` now hit AllocCubicTable's B170 copy, and that slot
belongs to CETrailLight. The `code_804B2FF0.o` and `LODMemMan.o` entries are still live (census: no
no-op fields).

### Flips not done (§5.3 blockers, labels left as they were)

- **code_804B2FF0 (TU1)**: the pool is not retail-equal because of ColiUpdateCapsule's `@LOCAL@`
  `const` seedX/seedYZ locals and non-retail function order.
- **CTaskColiManager `Coli_WalkQuery`**: keeps one `*(const volatile f32*)&lbl_eu_8066AEC8` read.
  The literal form loses ✓ because the volatile read pins the load schedule. The pool is still
  retail-equal (0, 1, 1e6).
- **CETrail**: the pool diverges at +0x20 because EffFxBuildTrailSegments is a 4-byte stub (retail
  0xB4C); its pool users are 176/1/0/0.5. `lbl_eu_8066B190` is retail's `"CETrail"` RTTI name string
  in `.sdata2`, referenced from `.sdata`, so it stays.
- **LODMemMan head**: as in §4.1, rebuildFromSharedBuffer emits 0.001 as a double plus four
  `@LOCAL@` statics, so the pool diverges at +0. Labels A6C0/A6D8/A6E0/A70C stay.
- **code_804CC2B8**: not flipped. About 100 `lbl_eu_8066B0D8`/`B0DC` sites, and the pool still
  covers groups A + B. The S3 "recommended second cut" was not done. Group B is 13 functions at text
  0x804D80D4..0x804DA0C8 (9 ✓, including the 0xE84 EffFxRenderDispatch), interleaved with group-A
  types and declarations across about 1,100 source lines in non-retail order. It needs its own task:
  `.sdata2 0x8066B140..B158`, `.rodata 0x80524500..0x80524530` (both palettes), JP name
  `code_804D3F60`, `-inline noauto`.

### S6: one pair audited and held; the rest not started

- **CSchedule ↔ code_804E36DC (held, reverted)**. These aren't the two slots §5.1 listed. The real
  boundary is the class edge at `ClearSlots__13CScheduleItemFv` (0x804E8224).
  - code_804E36DC's pool holds a duplicated int→float magic: B2E8 is used by `CSchedule::Update`,
    B2F0 by `CScheduleItem::TickLifetime`.
  - So CSchedule = text 0x804E7730..0x804E8224, `.sdata2 0x8066B2E0..B2F0` (1, 0, magic), and
    code_804E36DC = text 0x804E8224..0x804E87D0, `.sdata2 0x8066B2F0..B2F8`. extabindex is
    consistent: ClearSlots is a leaf and the next entry is ReleaseSlots.
  - With the move and flip, the CSchedule pool equals retail and Init gains ✓ (net +1). One wording
    change was needed: schedSetStepIntervals uses `if (!accumulator)` / `if (!interval)`, because
    `== 0.0f` swaps the fcmpu operands.
  - It was **reverted** because CSchedule's extab goes from passing to failing in the land gate. The
    moved FeedTargetDist was already ✗ with size 0x158 vs 0x160 (an `addi r0,sp,44`/`or r3,r0,r0`
    detour at both PSVECMag calls, consistent with an inline CVec3→Vec* conversion). Land it
    together with a FeedTargetDist match. The patch is `docs/evidence/floatpool/S6-CSchedule.held.patch`.
- The other seven pairs were not started: CMenuBattleDamage↔PlayerState, code_804645CC↔UnkClass_80466348,
  UnkClass_8046368C→code_804645CC/80468434, CActorParam→CfMapItemManager, code_800B06A4→CfGameManager,
  CfObjectPc→CfResPcImpl, `auto_11_80667700`→CfGameManager. The CSchedule audit shows a
  "single-neighbour" slot reference can mean a text boundary moved by whole functions. Check each
  pair for duplicate pool values in the owner (tuscan/splitcheck) before moving any slot.

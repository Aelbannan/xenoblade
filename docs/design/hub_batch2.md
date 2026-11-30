# Hub / header design — batch 2: unblocking the real-class RTTI wave (2026-11-30)

Opus design pass for the `rtti_real` plan (`docs/evidence/rtti/rtti_plan.json`: 58 non-hub tasks, 61
`hub_units`). Pilot waves WRTTI1/WRTTI2 had 22 workers. Eight BLOCKED on the CVS_THREAD family, one on
CCharVoiceMan's foreign RTTI data, one on CLibCriStreamingPlay's secondary base, and three for
other reasons. Format and rules follow `docs/design/hub_batch1.md`: one owner per hub header, renames
through `tools/coop/faithful/rename_syms.py` in all three regions plus `targets.json`, and `wave census`
after landing.

**Evidence sources:**
- retail objects in `build/us/obj`, dumped with `tools/coop/faithful/vt.py <unit>.o .data .sdata`;
- retail asm in `build/us/asm`;
- `config/{us,jp}/symbols.txt` and `splits.txt`.

The raw dumps are in `/tmp/xb/hub2/`, which may be wiped:
- `cvs_vt.txt`: all CVS_THREAD vtables;
- `bases.txt`: the foreign RTTI each rtti unit references;
- `plan_summary.txt`.

No hexdiff or scratch compile was run, because a matching wave owns the tree. Every "verify" line below
is still open.

**JP names are only partly real.** For the CVS family, the real JP symbols are the vtable, typestr,
hierarchy and RTTI names (`__vt__Q22cf10CVS_THREAD`, `cf_CVS_THREAD_DOWN_typestr`, …). Every function
name is a project placeholder, including `__ct__cf_CVS_THREAD`, `PlayThreadVoice`,
`downVoiceFixed240__Fv` and `create__15CVS_THREAD_DOWNF…`. Renaming those is therefore free (rule:
choose one name and use it in all three regions). It does not lose retail information.

---

## Ranking (unblocked tasks per unit of risk)

| # | Item | Unblocks (rtti tasks) | Touches | ✓-risk | Parallel? |
|---|---|---|---|---|---|
| Q0 | Split fix: CChainEffect / CCharVoice / CCharVoiceMan `.data`/`.sdata` | data half of CCharVoiceMan (WRTTI2-07); pre-req for Q2 | `config/us/splits.txt` + 3 TUs | low | single prestep |
| Q1 | Real `cf::CVS_THREAD` base + family conversion | **18**: 16 non-hub CVS_THREAD_* tasks + `code_802B8A3C` (ORDER) + hub `CVS_THREAD_REVIVE` (19 with CCharVoiceMan via Q0/Q2) | CVS_THREAD.hpp/.cpp, CCharVoiceMan.{hpp,cpp}, 18 derived TUs, code_802B8A3C.hpp | medium (one landing unit; ~18 `create` ✓ ride on the template) | prep per TU in parallel, land as **one** group |
| Q2 | Real `cf::CCharVoice` (namespace `cf`, virtual dtor, vptr at +0x3C) | CCharVoiceMan (with Q0); fixes Q1's mangled param type | CCharVoice.hpp (17 includers, 51 non-cvsys refs) | low–medium | single owner; land **before** Q1 |
| Q3 | Real `cf::CtrlMoveBase` (replace `CCtrlMoveBase` view) | 2: CtrlMoveNpc + hub CtrlMoveBase | CtrlMoveBase.hpp (133 includers) | medium | single owner |
| Q4 | `cf::IResInfo` interface family (13 classes, 19-slot vtable) | 3: CfScript, CfRes + hub IResInfo | IResInfo.hpp (15 includers), IResInfo.cpp, CfScript.cpp, CfRes.cpp | high (large flat family) | single owner; design pass first |
| Q5 | CLibCriStreamingPlay's private 3-slot secondary interface | 1: CLibCriStreamingPlay | CLibCriStreamingPlay.hpp only (TU-local) | low | normal wave task (no hub change) |
| Q6 | `cf::CfObjectImplMove` real vtable (0x108 primary + 2 secondaries) | 3: CfObjectImplWalker, CfObjectImplNpc + hub CtrlPc | CfObjectImplMove.hpp (123 includers, ~380 virtual lines) | high | **defer** to its own batch |

**Order of work:**
1. Q0 + Q2 (one landing).
2. Q1 (template first, then fan-out, landed as one group).
3. Q5 (re-queue as an ordinary task).
4. Q3.
5. Q4 and Q6 after separate design passes.

Q0+Q2+Q1 alone unblock **19 of the 21** type-blocked tasks.

---

## Q0. Split fix: the 0x30 bytes CCharVoiceMan "owns" belong to CChainEffect.cpp and CCharVoice.cpp

**Decision.** In US, `CCharVoiceMan.cpp .data` begins one object pair too early, and the `.sdata`
ranges are shifted by one TU. Move the boundaries to match JP. This is the WRTTI2-07 blocker: "this TU's
6 hand RTTI refs own 0x30 .data bytes". Per CLAUDE.md, that is a split problem, not an extern problem.

**Evidence.**
- **JP (`config/jp/splits.txt`)** gives each TU its own `.data` and `.sdata`:
  - CChainEffect.cpp: `.data 0x8053D020–0x8053D040` (`__vt__Q22cf12CChainEffect` + `cf_CChainEffect_hierarchy`) and `.sdata 0x80665588–90`
    (`__RTTI__Q22cf12CChainEffect`);
  - CCharVoice.cpp: `.data 0x8053D040–50` (`__vt__Q22cf10CCharVoice`) and `.sdata 0x80665590–A0`;
  - CCharVoiceMan.cpp: `.data` from `0x8053D050`.
- **US** gives CChainEffect.cpp no `.data`/`.sdata` and gives CCharVoice.cpp no `.data`, but
  CCharVoiceMan.cpp `.data` starts at `0x80539890` (US `__vt__Q22cf12CChainEffect`). US `.sdata`:
  - `__RTTI__Q22cf12CChainEffect` (0x80662C90) sits in CCharVoice.cpp's range;
  - `__RTTI__Q22cf10CCharVoice` (0x80662CA0) sits in CCharVoiceMan's range.
- **Text placement confirms the owners:**
  - CChainEffect's only out-of-line virtual, `chainClearLinkOnObjMatch` (vtable slot +0x0C, 0x802A3214),
    is in CChainEffect.cpp text (0x802A2F28–0x802A3230). That TU is the key-function owner, so its
    vtable is emitted there.
  - CCharVoice's ctor `__ct__CCharVoice` (0x802A3230) is the first function of CCharVoice.cpp and
    stores `lbl_eu_805398B0`.

**Edit (US `splits.txt`).** EU has no entries for these TUs.

| TU | `.data` | `.sdata` |
|---|---|---|
| CChainEffect.cpp | `0x80539890–0x805398B0` (new) | `0x80662C90–0x80662C98` (new) |
| CCharVoice.cpp | `0x805398B0–0x805398C0` (new) | `0x80662C98–0x80662CA8` (was `…C90–CA0`) |
| CCharVoiceMan.cpp | `0x805398C0–0x805398F8` (was `0x80539890–…`) | `0x80662CA8–0x80662CB0` (was `CA0–CB0`) |

- Renames (JP names):
  - `lbl_eu_805398A0=cf_CChainEffect_hierarchy`
  - `lbl_eu_805398B0=__vt__Q22cf10CCharVoice`
- Verify `lbl_eu_80662C98` (4-byte `.sdata`) against JP 0x80665590 before moving it.

**Landing.** Moving the bytes requires the two receiving TUs to emit them, or the whole-tree data
ratchet rejects the change. Land Q0 together with:
- **Q2** (the CCharVoice vtable and RTTI);
- **CChainEffect.cpp emission:** `cf::CChainEffect : public IObjectInfo` is already a real class in
  `src/kyoshin/cf/chain/CChainEffect.hpp`. Confirm the out-of-line `chainClearLinkOnObjMatch` override
  is defined in CChainEffect.cpp, so MWCC emits the vtable there. Its current placeholder symbol
  `chainClearLinkOnObjMatch__FPQ22cf12CChainEffectUl` becomes a member rename.

**Risk.** Low. Three TUs. No hub header changes except CCharVoice.hpp (Q2). It can be written as one
prestep plus one patch.

---

## Q2. `cf::CCharVoice`: real polymorphic class in namespace `cf`

**Decision.**
- Move CCharVoice into `namespace cf` (retail `__RTTI__Q22cf10CCharVoice`).
- Make the hand `void* mVtable` at +0x3C a real vptr by declaring the inline virtual dtor.
- The ctor becomes a real ctor. `__ct__CCharVoice` (placeholder) → `__ct__Q22cf10CCharVoiceFv`. Check the
  real argument list from the call sites in CfObjectActor before renaming.

```cpp
namespace cf {
class CVoiceOwnerIntf;
class CCharVoice {
public:
    CCharVoice();                       // out-of-line, CCharVoice.cpp (0x802A3230)
    virtual ~CCharVoice() {}            // weak; retail copy at 0x80080EA0 (first user TU) -> inline
    void voiceNoop();
    // … existing non-virtual members unchanged …
    CVoiceOwnerIntf* mOwner;   // 0x00
    s32  mVoiceId;             // 0x04
    s32  mPriorityCheck;       // 0x08
    s32  mSoundHandle;         // 0x0C
    char mFileName[0x20];      // 0x10
    u32  mFileNameLen;         // 0x30
    s32  mField34;             // 0x34
    u16  mBattleSndHandle;     // 0x38
    // vptr at 0x3C (MWCC: after the members of the introducing class)
};
}
```

**Evidence.**
- Retail vtable `lbl_eu_805398B0` (JP `__vt__Q22cf10CCharVoice`, 0x10 bytes) is `{RTTI, 0, __dt__Q22cf10CCharVoiceFv, pad}`. That is
  exactly one virtual: the dtor.
- `__RTTI__Q22cf10CCharVoice` has no base list.
- `__dt__Q22cf10CCharVoiceFv` (size 0x40) lives at 0x80080EA0. It sits between the IObjectInfo and
  CfObjectImplMove dtors, in a weak-dtor cluster of an early cf TU, so it is an inline dtor emitted
  weak.
- CVS_THREAD_* RemoveVoice slots take `CCharVoice*`. The `handle ? &handle->voice : 0` pattern at +0x3E9C
  in every CVS TU is a null-checked derived→base conversion: CCharVoice is a **base** of the actor class at +0x3E9C. That
  matches batch1 Q1's CfObjectActor secondary table at +0x37C (−0x3E9C).
  - Out of scope here; record it for the CfObjectActor batch.
  - `CVoiceHandle` in CVS_THREAD.hpp is that actor view.

**Edits.**
- CCharVoice.hpp: namespace and virtual dtor; delete `mVtable`.
- CCharVoice.cpp: real ctor; delete the hand vptr store.
- The 17 includers: update to `cf::CCharVoice`. Most of them already sit inside `namespace cf`.
- Do **not** add a global `using cf::CCharVoice;` shim.
- Rename every placeholder that mangles `P10CCharVoice` to `PQ22cf10CCharVoice`. There are 28
  symbols.txt hits for `CCharVoice[^M]`, all project placeholders. Q1 renames most of them again anyway,
  so if Q1 lands right after, merge the two rename lists.

**Risk.**
- Low–medium. The vptr is already at +0x3C and the ctor already stores it, so codegen should not move.
- **Verify:** CCharVoice.cpp ctor and the CfObjectActor ctor (inline base-ctor call) stay ✓.
- Single owner. **Land before Q1**, so that Q1's mangled names are final:
  `DetachThreadVoice__Q22cf10CVS_THREADFPQ22cf10CCharVoice`.

---

## Q1. Real `cf::CVS_THREAD` base and the CVS_THREAD_* family

**Decision.** `cf::CVS_THREAD` is a real abstract class with five virtuals. It has no virtual dtor and
no base. Every CVS_THREAD_* subclass is a real `public` subclass that overrides slot +0x0C and slot +0x10
(both always), and slot +0x18 (CHAIN and SUDDEN only).

```cpp
// src/kyoshin/cf/voice/cvsys/CVS_THREAD.hpp
namespace cf {
class CCharVoice;
class CVS_THREAD {
public:
    CVS_THREAD();                                   // 0x802A61B4 (CVS_THREAD.cpp)

    void (CVS_THREAD::*mState)();   // 0x00  installed state handler (ptmf)
    CVS_THREAD* mNext;              // 0x0C  CCharVoiceMan node list (ctor zeroes it)
    CVoiceHandle* mTarget;          // 0x10  voice target (released by DetachThreadVoice)
    s32  mTargetSub;                // 0x14
    u32  mId;                       // 0x18  CCharVoiceMan_MakeVoiceEventId(...)
    // vptr at 0x1C

    virtual void PlayThreadVoice();                          // +0x08  CVS_THREAD.cpp 0x802A6284
    virtual void DetachThreadVoice(CCharVoice* voice);       // +0x0C  CVS_THREAD.cpp 0x802A6320
    virtual int  GetPriority() = 0;                          // +0x10  pure (0 in base vtable)
    virtual bool IsReleasable();                             // +0x14  CCharVoiceMan.cpp 0x802A45D4
    virtual int  PlayVoice(CCharVoice* voice, int voiceId);  // +0x18  CCharVoiceMan.cpp 0x802A5E74
};
}
```

Notes on the declaration:
- **Names.** The member names are chosen names (retail has none).
  - `PlayThreadVoice` and `DetachThreadVoice` keep the existing placeholders.
  - `GetPriority`, `IsReleasable` and `PlayVoice` describe observed use.
- **Member order.** Keep the current order, with data first and the vptr after it at +0x1C. The existing
  header already gets +0x1C this way.
- **Out-of-line bodies in CCharVoiceMan.cpp.** `IsReleasable` (`return true;`) and `PlayVoice` (`return 0;`) are defined in
  **CCharVoiceMan.cpp**, not inline: see the evidence list below.

**Evidence.**
- **Base vtable:** `__vt__Q22cf10CVS_THREAD` (US `lbl_eu_80539910`, CVS_THREAD.o .data+0x18, 0x20 bytes) is
  `{RTTI, 0, PlayThreadVoice, DetachThreadVoice, 0, CCharVoiceMan_AlwaysTrue__Fv,
  CCharVoiceMan_NullVoiceDispatch__FPv, pad}`.
  - Slot +0x10 is 0, so it is pure.
  - There is no dtor slot, so there is no virtual dtor.
  - `__RTTI__Q22cf10CVS_THREAD` has no base list.
- **All 18 derived vtables** (0x1C bytes each, dumped in `/tmp/xb/hub2/cvs_vt.txt`) share
  `{RTTI, 0, PlayThreadVoice, <RemoveVoice>, <prio>, CCharVoiceMan_AlwaysTrue__Fv, <slot6>}`:
  - `<slot6>` is `CCharVoiceMan_NullVoiceDispatch__FPv` except CHAIN (`chainVoicePlayById(CHAIN*, CCharVoice*, int)`) and
    SUDDEN (`SuddenVxPlayVoice(…, CCharVoice*, int)`). That gives slot 6 the signature `(CCharVoice*, int)`.
  - BATTLE_MAIN and ORDER keep the base `DetachThreadVoice` at +0x0C.
  - Each TU's base list is `{__RTTI__Q22cf10CVS_THREAD, 0}`, so the base is public, at offset 0, and
    non-virtual.
- **Slot +0x10 is a priority, not a buffer size.** Each `create` calls `CCharVoiceMan_DispatchById(P, …)` with P
  equal to that class's slot +0x10 constant:

  | Class | P |
  |---|---|
  | BATTLE_END | 0x46 |
  | BUF | 0x104 |
  | CHAIN | 0x12C/0xA vs 1 (see note) |
  | EHP | 0xB4 |
  | FAINT | 0xF0 |
  | HP | 0xD2 |
  | TENSION_UP | 0x82 |
  | VISION_BREAK | 0xF |
  | DOWN | 0xF0 |

  `CCharVoiceMan_DispatchById` compares `node->slot10()` against its argument (`blank1() < a`). The
  placeholder names (`EndVoice_AllocSize`, `downVoiceFixed240`, `blank1`, …) all read slot +0x10, so
  name it `GetPriority`.
  - CHAIN's +0x10 returns 1 and its create probes other ids. Check it during the CHAIN task.
- **Slot +0x14** is called in `CCharVoiceMan_ReleaseVoices` (`if (node->slot14()) releaseThreadVoice(node)`).
  **Slot +0x18** is forwarded by `CCharVoiceMan_ForwardNodeCall(id, b, c)`, which returns `node->slot18(b, c)`.
- **IsReleasable and PlayVoice are out-of-line in CCharVoiceMan.cpp:**
  - Their bodies sit mid-text in CCharVoiceMan.o: 0x802A45D4, between ReleaseVoices and
    CVoiceActorState::TryPlayCharVoice, and 0x802A5E74.
  - No vtable in CCharVoiceMan.o references them, so they are not weak inline emissions.
- **Ctor (0x802A61B4):** stores the vptr at +0x1C, zeroes +0x0C and +0x10, and stores
  `MakeVoiceEventId(...)` at +0x18. It leaves `mState` alone. This matches the declaration above.
- **CCharVoiceMan's `cf::CSoundNode` is a view of CVS_THREAD:** `next` at +0xC, `field_18` (id) at +0x18,
  `field_1C` (vptr) at +0x1C. So is the local `__declspec(novtable) VoiceNode` class in CCharVoiceMan.cpp
  (same five slots). CCharVoiceMan.hpp already forward-declares `cf::CVS_THREAD`.
- **JP symbols typo:** `__vt__Q22cf10CVS_THREAD_ORDER` should be `__vt__Q22cf16CVS_THREAD_ORDER`; retail
  RTTI is `__RTTI__Q22cf16CVS_THREAD_ORDER`. Fix it in the rename list for code_802B8A3C.

**Base renames** (placeholder → member; all three regions):

| old | new |
|---|---|
| `__ct__cf_CVS_THREAD` | `__ct__Q22cf10CVS_THREADFv` |
| `PlayThreadVoice` | `PlayThreadVoice__Q22cf10CVS_THREADFv` |
| `DetachThreadVoice` | `DetachThreadVoice__Q22cf10CVS_THREADFPQ22cf10CCharVoice` |
| `CCharVoiceMan_AlwaysTrue__Fv` | `IsReleasable__Q22cf10CVS_THREADFv` |
| `CCharVoiceMan_NullVoiceDispatch__FPv` | `PlayVoice__Q22cf10CVS_THREADFPQ22cf10CCharVoicei` |

**Per-derived-TU shape** (template on CVS_THREAD_DOWN):

```cpp
namespace cf {
class CVS_THREAD_DOWN : public CVS_THREAD {
public:
    CVS_THREAD_DOWN(CVoiceHandle* a, CVoiceHandle* b) : m20(a), m24(b) {}   // inline
    static CVS_THREAD_DOWN* create(CVoiceHandle* a, CVoiceHandle* b);
    virtual void DetachThreadVoice(CCharVoice* voice);   // calls CVS_THREAD::DetachThreadVoice(voice) first
    virtual int  GetPriority();                          // return 0xF0;
    void advanceSlot1(); void advanceSlot2(); void onComplete();
    CVoiceHandle* m20;   // 0x20
    CVoiceHandle* m24;   // 0x24
};
}
```

- **`create`.** It becomes `new (CCharVoiceMan_AllocVoiceArena(sizeof(CVS_THREAD_DOWN))) CVS_THREAD_DOWN(a, b)`. Retail's null re-check and
  CATCHBLOCK around the ctor are the compiler's new-expression EH region. They are not a hand
  `try { } catch (...) { __throw(0,0,0); }`.
  - **Verify on DOWN first** (scratch compile) which placement `operator new` / `operator delete` pair
    reproduces the CATCHBLOCK and the `li r3,0 ×3; bl __throw`.
  - If none does, record that, and keep the hand region as a documented residual for this family only.
- **Delete** in every derived TU: the hand vtable arrays (`lbl_eu_80539A8C` etc.), the `*_raw` layout
  views, the extern "C" `__ct__cf_CVS_THREAD` / `DetachThreadVoice` / `IsThreadVoiceActive(CVS_THREAD*)`
  redeclarations and the `CVS_THREAD_*_Vtbl` padding classes.
  - The `CVS_THREAD_DOWN_Vtbl`-style 173-slot padding view is a CVoiceHandle (actor) virtual. Leave it
    until the CfObjectActor batch, but move it out of the CVS headers into one shared place.
- **Derived renames:** per TU (`<X>` = `Q22cf<len><name>`):
  - RemoveVoice placeholder → `DetachThreadVoice__<X>FPQ22cf10CCharVoice`;
  - priority placeholder → `GetPriority__<X>Fv`;
  - state handlers `advanceSlot1__15CVS_THREAD_DOWNFv` → `advanceSlot1__Q22cf15CVS_THREAD_DOWNFv`;
  - `create__…` likewise;
  - CHAIN and SUDDEN slot 6 → `PlayVoice__<X>FPQ22cf10CCharVoicei`;
  - vt/hierarchy/typestr labels from `rtti_plan.json` renames.

**Why it must land as one group.**
- Every derived TU references the five base symbols:
  - hand vtables (`.data` relocs);
  - `__ct__cf_CVS_THREAD(self)` calls in `create`;
  - `DetachThreadVoice(self, v)` in RemoveVoice.
- Renaming the base symbols without converting the derived TUs breaks the link (missing names).
- The only C-linkage bridge would be pre-mangled declarations (`ban:premangled_c_decl`).
- So the base change cannot land alone, and no derived task can land before it. That is exactly the
  WRTTI1/2 BLOCKED pattern ("renames beyond the two planned").

**Execution plan** (minimise orchestrator turns):
1. **Template (one DeepSeek or Opus agent, not hy4).**
   - Owns CVS_THREAD.hpp, CVS_THREAD.cpp, CCharVoiceMan.{hpp,cpp}, CVS_THREAD_DOWN.{hpp,cpp} and
     code_802B8A3C.hpp.
   - Converts the base, CCharVoiceMan (retires `VoiceNode` and `CSoundNode` in favour of `cf::CVS_THREAD`,
     and defines `IsReleasable`/`PlayVoice` as members) and DOWN.
   - Emits a `.renames` covering the base and DOWN.
   - It may build only in an isolated landtree. The other 17 TUs fail to link there, and that is
     expected. Measure hexdiff per unit.
2. **Fan-out (17 hy4 tasks, disjoint files).**
   - Each worker gets the template patch applied in its isolated landtree and owns one
     `CVS_THREAD_<X>.{hpp,cpp}` pair. ORDER owns `code_802B8A3C.{hpp,cpp}`, and REVIVE is included.
   - Each copies the DOWN shape and writes its own `.renames`.
   - WRTTI1/2 results show the per-TU work is mechanical once the base exists. BATTLE_BEGIN also needs
     TU-local empty mixins `cf::CVS_THREAD_LIB` / `cf::EVS_THREAD_LIB`: its base list is
     `{CVS_THREAD,0}, {EVS_THREAD_LIB,0x80000021}, {CVS_THREAD_LIB,0x21}`, and both typestrs are in
     BATTLE_BEGIN's .rodata. **No hub change is needed for that.**
3. **Land.** Concatenate the 18 patches and rename files into **one plan** (one `.multi` line, prestep
   for config renames), then `apply --isolated`.
   - Allowances: `lost:` only for derived `create` functions whose CATCHBLOCK shape the template could
     not reproduce. Each such `lost:` line names a symbol and logs the regain in
     `docs/orchestrator_followups.md`.

**Out of scope (follow-ups):**
- `IsThreadVoiceActive`, `TryRequestVoice`, `StopThreadVoice`, `releaseThreadVoice`, `FindThreadVoiceNode`,
  `SelectBattleVoice` and the others are extern "C" placeholders. They are probably non-virtual members
  of CVS_THREAD, and the namespace change does not affect them (C linkage).
- Memberise them in a later cleanup pass with one rename list.
- `CVoiceHandle` → the real actor class (CfObjectActor/CfObjectMove, CCharVoice base at +0x3E9C) belongs
  to the CfObjectActor batch.

**Risk.**
- **Medium.** Most current ✓ in these TUs are state handlers and RemoveVoice bodies. Those keep their codegen and only
  change their symbol names (rename-mapped).
- Real exposure:
  - the 18 `create` functions (placement-new EH region);
  - the base ctor;
  - CCharVoiceMan's node loops: `VoiceNode*` cast → `cf::CVS_THREAD*`, same slots, so the dispatch should
    be byte-identical.
- Data improves: 68 `ban:hand_vtable` hits and 69 own-label hits are removed across the 19 units
  (rtti_plan counters).

---

## Q3. `cf::CtrlMoveBase`: real class instead of `CCtrlMoveBase` + `CCtrlMoveBaseFields`

**Decision.**
- Rename the novtable view `CCtrlMoveBase` (src/kyoshin/cf/CtrlMoveBase.hpp:34) to
  `cf::CtrlMoveBase`. Fold `CCtrlMoveBaseFields` into it.
- Drop `__declspec(novtable)`.
- Keep the single virtual at +0x08 (vptr at +0x48 per the existing comment).

```cpp
namespace cf {
class CtrlMoveBase {
public:
    // … fields 0x00–0x47 (from CCtrlMoveBaseFields) …
    virtual void moveBaseHook();   // +0x08; body = emptyMoveBaseHook__Fv (blr)
};
}
```

**Evidence.**
- CtrlMoveBase.o `.data` holds `lbl_eu_80527808` = `{__RTTI__Q22cf12CtrlMoveBase, 0, emptyMoveBaseHook}`, the vtable.
- `__RTTI__Q22cf12CtrlMoveBase` has no base list.
- CtrlMoveNpc.o: vtable `{__RTTI__Q22cf11CtrlMoveNpc, 0, emptyMoveBaseHook__Fv}` with base list
  `{__RTTI__Q22cf12CtrlMoveBase, 0}`. CtrlMoveNpc is a public subclass that does not override the hook.
- **Verify** whether `emptyMoveBaseHook__Fv` is out-of-line in CtrlMoveBase.cpp or weak, from its address and
  neighbours, before choosing inline or out-of-line.
- The same TU has `cf::CtrlEneAiCall : CColiProc` (base list `{__RTTI__9CColiProc}`). It belongs to the
  hub CtrlMoveBase unit task, not to this header item.

**Unblocks:** CtrlMoveNpc (non-hub) and the hub unit CtrlMoveBase.

**Risk.**
- Medium: 133 includers and 80 `CCtrlMoveBase` source references.
- The rename is mechanical (sed plus re-grep).
- Any placeholder symbols that mangle `CCtrlMoveBase` go through rename_syms.
- Single owner, because the header is a hub.

---

## Q4. `cf::IResInfo` interface family (needs its own design pass)

**Finding.** Retail has a 13-class interface family under `cf::IResInfo`:
- IResInfoEneNpc, IResInfoEneNpcEvent, IResInfoPc, IResInfoObj, IResInfoMap, IResInfoMapBdat,
  IResInfoEffect, IResInfoID, IResInfoLOD, IResInfoPreloadMap, IResInfoSe and IResInfoTBox;
- `IResInfoEneNpcEvent : IResInfoEneNpc : IResInfo`, per the base list `lbl_eu_80526998`.

Each vtable has 19 slots (0x50–0x54 bytes), and every slot is a flat placeholder (`CfRes_lookupNameSlot0__FiP12ResInfoEntry`,
`isResFlag1__Fv`, `resNoop__Fv`, …). The repo has no class for any of them: IResInfo.hpp has only `ResInfoEntry`
views. The vtables are spread over IResInfo.o, CfScript.o and CfRes.o.

**Unblocks:** CfScript, CfRes (non-hub) and the hub IResInfo unit, which is 3 tasks.

**Recommendation.**
- Do not hand this to hy4 as a header item yet.
- Run a dedicated Opus pass that:
  - tabulates the 13 vtables slot-by-slot (shared vs overridden);
  - maps the `(int, ResInfoEntry*)` free-function signatures to `this`-calls (the `int` first arg is
    probably the `this` of a type-indexed view);
  - decides the member names.
- Then land the family the same way as Q1: one template plus disjoint fan-out, as one group.
- The cost is about 13 classes for 3 tasks, so it ranks below Q1–Q3.

---

## Q5. CLibCriStreamingPlay: private 3-slot secondary base (TU-local, not a hub change)

**Finding.** Retail `__vt__20CLibCriStreamingPlay` (0xB4 bytes) has:
- the CWorkThread primary (0xA0);
- a secondary group at +0xA0: `{RTTI(CLibCriStreamingPlay), −0x1C4, onViDestroy, onViBeginFrame,
  clearAllStreams}`. That is **3** slots, and they are direct entries, not `@n@` thunks.

The base list `lbl_eu_8056D0DC` has only `{IWorkEvent, CWorkThread}`. The +0x1C4 base is missing from the
list, and per batch1 Q8.3 that means a **non-public** base.

By contrast, CLibCriMoviePlay's +0x1C4 secondary is a public `CDeviceVICb` (4 slots, listed with offset
0x1C4). WRTTI2-05 tried IException (2 slots) and CDeviceVICb (4 slots), and both are wrong.

**Recommendation.**
- Declare a 3-virtual interface privately inherited by CLibCriStreamingPlay, in
  CLibCriStreamingPlay.hpp. Possibly CDeviceVICb's older shape: check the JP names at the three slot
  addresses first.
- No hub header changes. Re-queue as an ordinary rtti task with this hint, on DeepSeek, since hy4
  already failed it once.

---

## Q6. `cf::CfObjectImplMove` (deferred)

CfObjectImplWalker's retail vtable is 0x108 bytes:
- a 0xB4 primary;
- secondaries at −0x0C and −0x10;
- about 60 flat placeholder slots, some borrowed from `cf::CfGameManager` names (ICF candidates or
  wrong labels).

CfObjectImplMove.hpp (123 includers) declares a non-polymorphic `class CfObjectImplMove`. This needs its own
batch design together with CfObjectImplPc/Npc/Obj, and it overlaps batch1's CfObject chain. It
unblocks 3 tasks, but the risk is the highest here. **Defer.**

---

## rtti_plan non-hub tasks: status and blocker class

Hub-type blockers resolved above: 19 tasks via Q0/Q1/Q2, 1 via Q3, 2 via Q4 and 1 via Q5 (TU-local),
plus 2 deferred via Q6.

**Blocked for other reasons:**

| Task (unit) | Pilot | Reason class | Note |
|---|---|---|---|
| code_800B06A4 | WRTTI2-00 | **template-shape** (reslist value-type dtor) | `reslist<cf::TboxInfo>` dtor: MWCC emits an extra derived-vptr store and a base-dtor call; retail has neither. The pointer-T reslists (CTimeLightGrp) work, so suspect `_reslist_base<T>` for non-pointer T in `reslist.hpp`. Shared with CfMapMineManager, CETrail, CScnFilterMan and CPartsChange. Needs a reslist.hpp design check (hub). |
| CSaveLoad | WRTTI1-01 | **type-missing, TU-local** | `cf::CfAward : cf::CAwardBase`, and CAwardBase does not exist in the repo. The worker read the failure as an MWCC limit; it is the missing base. Declare CAwardBase locally (base list in CSaveLoad.o) and retry on DeepSeek. |
| CETrail | WRTTI1-04 | **ctor-shape** | Real class emits the vptr store before retail's null check (+4 B). Probably an inline base ctor or member-init order issue with `reslist<POINT>` members; see the code_800B06A4 row. |
| CfHikariItemManager | WRTTI1-02 (held) | **review hold** (`ban:hand_vtable +1`) | It is not type-blocked; re-run with the ban fixed. CUIErrMesWin references `__RTTI__Q22cf19CfHikariItemManager`, so **land this before CUIErrMesWin**. |
| CUIWindowManager | WRTTI1-07 (partial) | **ownership/rename** | 2 hand `__RTTI__9IUIWindow` refs. IUIWindow is real (src/kyoshin/IUIWindow.hpp), so this is a rename/ownership follow-up, not a missing type. |
| CfGimmickEne | WRTTI1-00 (held) | **review hold** (label/premangled) | `.sdata2` 0x58 vs 0x48 is a float-pool split question (Checkpoint 47 S-series). |
| CPartyStateWin, CMenuPTGauge, CfGimmickElv | held | **review hold** (premangled / hand_vtable / section) | DONE by the worker; the gate held them on counters. Retry cleanup only. |

**Not type-blocked** (all foreign bases are real classes; queue normally):
- CScnItemId, CScnItemAnim, CtrlNpc, CfCam, CfMapMineManager (no foreign RTTI; reslist caveat above);
- CLibCriMoviePlay (CDeviceVICb/CWorkThread are real);
- CfGimmickWarp, CfGimmickJump (CfGimmick: Elv landed);
- CSimpleEveTalkWin, CMenuKizunaTalk, CMenuLandTelop, CMenuBattleDamage, CMenuFade, CUIErrMesWin
  (after CfHikariItemManager), CTaskREvent, CModelDisp, CModelDispEquip, CPassiveSkill, CKizunagram,
  CMCEffStart (CMCEff* bases exist in CMCEffStart.hpp);
- CtrlEnemy. Bases IActParamEvent and IObjectInfo are `__declspec(novtable)` views. That has worked for
  CfGimmick*, but watch it.

---

## Expected unblock counts

| After | Tasks unblocked (cumulative) |
|---|---|
| Q0 + Q2 | 1 (CCharVoiceMan's data and type half) |
| Q1 | 19 (+18: 16 remaining non-hub CVS tasks, ORDER, hub REVIVE) |
| Q5 (task hint only) | 20 |
| Q3 | 22 (CtrlMoveNpc + hub CtrlMoveBase) |
| Q4 | 25 |
| Q6 | 28 |

Q0+Q2+Q1 should be the next RTTI landing. About 20 further non-hub tasks are not type-blocked and can be
waved now, in parallel with the Q1 template, because their files are disjoint.

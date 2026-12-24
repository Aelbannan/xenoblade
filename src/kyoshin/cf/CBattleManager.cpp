// (startAct now has a single unified decl on CfObjectMove.hpp; only one
// form exists, so no pre-include rename is needed here.)
// (single-owner-decl cleanup: all six pre-include renames are gone.
// getArtsSlotRC / getArtsParamRC2 resolve via the single owner decl pair on
// chain/CChainActorList.hpp (CAIAction.hpp's foreign copies removed);
// CtrlObjectParam_GetCharEntry resolves via the aligned u32 owner-form decls (CfObjectPc.hpp
// / CVision.hpp; defined in CtrlObjectParam.cpp); getTableValueByPair__Q2..Fv shares aligned extern "C" decls between CChainActorList.hpp /
// CfGameManagerUnityHelpers.hpp / CChainTimer.hpp; ml::pi keeps its
// owner decl on action/CActParamAnim.hpp, with this TU's copies aligned to
// CChain.hpp's const form (const is load-bearing for chain-TU scheduling).)
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/menu/CMenuBattleDamage.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
// ml::pi: CChain.hpp's const f32 form is kept (load-bearing for
// chain-TU scheduling); CfObjectEne.hpp and this TU's local decl are aligned
// to it, so no pre-include rename is needed.
#include "kyoshin/cf/CBattleManagerImports.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/code_8028130C.hpp" // SysWinLog_PollBattleStart (C++ linkage)
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/Random.hpp"
#include <nw4r/math/math_triangular.h>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/db/db_assert.h>
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"  // cf::CtrlObjectParamStats (arts data block)
// BMIf removed: CVision real vt used via mVision.
#include "kyoshin/UnkClass_805764CC.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
// (showModel/setupModel/getUnk80664658/BasicSound + the C-ABI import
// names below now resolve via their single owner-header decls; only the
// other agents' guards (lbl_eu_*) remain.)
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
// The include/kyoshin/cf/CfGameManager.hpp C-ABI import tail conflicts with
// the cfsys/chain walker decls already visible in this TU for the few names
// it shares; guard only those (call sites bind to the global-scope decls,
// same retail symbol names).
// (updateBattleManager: CfGameManager.hpp's copy is gone; single decl on
// kyoshin/cf/CBattleManager.hpp, included via CBattleManager.hpp above.)
// (getEffOwner: CfObjectMove.hpp and CfGameManager.hpp now carry the
// identical void*(void*) C++-linkage form - no guard needed.)
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
// (UIWin_BuildFlagBuf is owned by kyoshin/CUIWindowManager.hpp; single decl.)
#include "monolib/work.hpp"
#include "kyoshin/cf/code_800F42AC.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/plugin/ocBdat.hpp"


// Arts-data row returned by CtrlObjectParam_GetCharEntry: the per-entry table scanned by
// scanArtsEntries starts at +0x1C (passed to CtrlObjectParam_GetArtsStatsRow). (CtrlObjectParam_GetCharEntry
// itself resolves via the aligned u32 owner-form decls: CfObjectPc.hpp /
// CVision.hpp; defined in CtrlObjectParam.cpp - no local copy needed.)

// Status add/remove helper (retail startAct). The shared headers carry
// two incompatible extern "C" forms ((u8*,...) and (void*,...)); this TU uses
// the u8* form throughout, declared once here.

// Cross-actor id lookup used by func_800F3970's dispatch table (/100 scale).
// (getTableValueByPair__Q2..Fv resolves via the single extern "C" s32 owner decl on
// chain/CChainActorList.hpp, included above - no local copy needed.)

// (Former CBmVFn2C4/CBmVFn2BC manual-slot typedefs removed: slot 0x2C4
// is CfObjectActor::addHate (override form) and slot
// 0x2BC is CActorParam::isDead; call sites use the
// real virtuals directly.)
// (Former CBmBS27Fn manual-slot typedef removed: slot 0x70 on the
// +0x3ED4 holder is the CfObjectImpl (rebindHandler); call sites use the
// real virtual directly.)

// lbl_eu_8052B110 (0xC, first word of this TU's .data) is the vision
// default-state member pointer that initBattleActorState compares against.
__attribute__((used)) cf::CVision::StateFunc lbl_eu_8052B110 = &cf::CVision::runVisionResetWindows;


// ============================================================
// Retail .sdata RTTI records 0x80661D58..0x80661D90 (CBattleManager, the four
// reslist/_reslist_base specializations, CChainTime, IFactoryEvent) and the
// .data hierarchy lists (0x8052BD20/BD38/BD5C) are emitted by the compiler
// from the real classes (-RTTI on); no hand records.
// ============================================================

// ============================================================
// File-local .rodata. MWCC lays these out in definition order and, in a
// function that touches three or more of them, addresses them off one
// pooled base (`...rodata.0` + offset): the retail lis/addi pairs against
// 0x804FC828 with large offsets are that pooling, not one big table.
// ============================================================

// Tension/score adjustments dispatched by func_800F3970 (selector picks the
// actor(s); val 999 means "reset to state 4"; byteVal scales a pair lookup).
static const BattleTableEntry sBattleEventTable[28] = {
    {3, 100, 0, 0, 50},
    {3, 50, 0, 0, 50},
    {3, 50, 0, 1, 0},
    {0, 5, 0, 0, 0},
    {0, 10, 0, 0, 0},
    {0, 10, 0, 0, 0},
    {1, 0, 5, 1, 0},
    {1, 25, 5, 1, 0},
    {1, 25, 5, 1, 0},
    {1, 25, 5, 1, 0},
    {0, 50, 0, 0, 0},
    {0, 5, 0, 0, 0},
    {0, -25, 0, 0, 0},
    {0, -25, 0, 0, 0},
    {0, -10, 0, 0, 0},
    {0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0},
    {0, -100, 0, 0, 0},
    {0, -200, 0, 0, 0},
    {0, -100, 0, 0, 0},
    {0, -100, 0, 0, 0},
    {0, -25, 0, 0, 0},
    {0, -40, 0, 0, 0},
    {3, 999, 0, 0, 0},
    {3, 100, 0, 0, 0},
    {3, 50, 0, 0, 0},
    {3, 25, 0, 0, 0},
    {3, 20, 0, 0, 0},
};

// Per-status-count rate bonus (index = getTensionLevel()).
static inline f32 getStatusCountRate(cf::CfObjectActor* actor) {
    f32 rates[5] = {0.0f, 0.0f, 0.0f, 0.1f, 0.2f};
    return rates[actor->getTensionLevel()];
}

// Hit-effect ids per element: {normal, 0x100 variant, 0x200 variant}.
static const u32 sElementEffectTable[10][3] = {
    {61, 61, 61},
    {61, 62, 77},
    {63, 64, 78},
    {64, 64, 79},
    {66, 66, 66},
    {76, 76, 76},
    {68, 68, 68},
    {70, 70, 70},
    {74, 74, 74},
    {72, 72, 72}
};

// Attack sound ids per element type.
static const u32 sAttackSoundIdTable[10] = {
    0x000, 0x1AD, 0x1AA, 0x1B0, 0x1B6, 0x1BA, 0x1B5, 0x1B7, 0x1B8, 0x1B9
};

// Critical-rate bonus per status count.
static const s16 sCritRateByStatusCount[6] = {-20, -10, 0, 15, 30, 0};

// Required count per status count (emitBattleMoveEvents).
static const s16 sStatusCountTable[6] = {0, 0, 10, 15, 30, 0};



// Global battle manager instance pointer (defined later in this file)
// Voice action helper:

namespace cf {

// Static member definition (storage for the singleton pointer)
CBattleManager* cf::CBattleManager::spInstance = nullptr;
}
// func_800EC918 (retail 0x800ED400, 0x6E1C) - main battle-event processor.
// The callers below pass ABI-compatible args; the typed definition follows.
// (unmangled), so they must be declared extern "C" for reloc-name matching.
// isBattleStatusActive / findBattleStatusEntry are already declared in
// object/CAIAction.hpp / CVision.hpp (included via CBattleManager.hpp).
// Retail C wrapper (this += 0x18, tail-call): the actor is forwarded in r4 as
// the Chain_FindOrCreateActor key.
bool isBattleEventKind1(int);
int classifyBattleCommand(int);
// 0.01f (existing lbl_80666DD8 without eu_ is a different symbol)

// --- updateBattleManager imports (retail-unmangled names) ---
// (memberized: CChain_UpdatePerFrame -> CChain::UpdatePerFrame; declaration moved into class CChain)


// --- shared battle-helper externs used by the updateBattleAction / processBattleMove ports ---
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/CFlagBuffer.hpp"
// --- forward decls for same-TU battle functions defined later in this file ---
// Retail bool-normalize for (byte & mask): neg/or/rlwinm -> 0/1 (not >>n&1).
#define bmByteBit01(byte, mask) \
    ((s32)((u32)(-(s32)(u8)((byte) & (mask)) | (u8)((byte) & (mask))) >> 31))




// Bdat_GetTable_AA34: already declared (void form) by a visible shared header.



extern f32 lbl_80666DD4; // 1.0f

extern f32 lbl_80666DD8; // 0.001f

// Actor/Sub/SubObj/Block deleted: use CfObjectActor / CActorMove / UnkStruct2


// Same-TU battle helper (retail-unmangled name; defined later in this file).

// func_800DCB54 is defined later in this TU with a cf::CActorMove* param;
// forward-declare the incomplete type so the declaration matches and the
// call site below stays consistent with the retail tail.

// Move/event data (r31).

// Param struct returned by vf0x224 (r23 = attacker's, r22 = target's).



// E921SlotAcc deleted: use cf::CActorMove

// 0xBC-byte move snapshot block copied by value across the damage-preview
// paths. The retail copy codegen is: single words at +0x00/+0x04, eight
// 8-byte chunks +0x08..+0x44, three singles +0x48..+0x50, seven floats
// +0x54..+0x6C, two s16s, a word pair +0x74/+0x78, a single +0x7C, a u16
// +0x80, six word pairs +0x84..+0xB0, then two singles +0xB4/+0xB8.
// evalBattleTarget helpers.



// r19: battle-status struct from actor vtable[0x224]


// 0x34-byte battle-event struct consumed by func_800EC918


// ---------------------------------------------------------------------------
// The reconstructed function
// ---------------------------------------------------------------------------


// ============================================================================
// followUpBattleMove / preCalcTotalDamage / spreadChainArtsHits /
// dispatchBattleMove -- move-type dispatchers and chain-arts spread helpers
// ============================================================================

// ---- vtable slots used only by these five functions ------------------------
// (Former vfBC/vf29C/e_vf304/e_vf150/e_vfA4/e_vf2A4/e_vf298/e_vf2AC/e_vf2B4/
// e_vf2B8/e_vf128 manual-dispatch helpers removed: slots 0xBC/0x29C/0x304/
// 0x150/0xA4/0x2A4/0x298/0x2AC/0x2B4/0x2B8/0x128 are CActorParam
// Func10/130/156/47/4/132/129/134/136/137/37; call sites use the real
// virtuals directly.)

// ---- small object views (byte-precise offsets) -----------------------------

// ---- imports (retail-unmangled names) --------------------------------------


// Battle damage menu functions (CMenuBattleDamage)
// Dispatches battle event calls to actor objects based on the dispatch-table
// entry at sBattleEventTable[idx]: selector 0 -> obj1, 1 -> obj2, 2 -> both,
// anything else -> every entry of the manager's second actor list.
// Signature matches the single shared decl on CBattleManager.hpp; the
// typed views are recovered up front (pointer casts emit no code).
// Performs battle cleanup: chain maintenance, enum list iteration with virtual calls,
// actor list flag updates, and action cleanup.
// Retail linker names for helpers called from CBattleManager::refreshChainEnum / CBattleManager::onActorsEmpty.

// (.data absorb deleted: typified above as B080/B110/B784/B790 +
// switch-slot reservations; the MWCC vtable run closes the section.)
// (rodata absorb deleted: typified above as tables + strings)
// (sdata2 absorb deleted: typified above as individual .sdata2 defs)

// Forward declarations (definitions below follow retail .text order).
namespace cf {
void applyBattleDamage(CfObjectPc* pObjectPc, CfObjectEne* pObjectEne);
}
s32 findFreeBattleSlot(cf::CActorMove* obj);
// CBattleMan_SetPartyFlagReset..DropBattleFlag10 are now cf::CBattleManager members.


// Re-arm every enumerated kind-0x20 object (battle-capable actors) once the
// battle lists empty: re-run setup, refresh the battle status and reset the
// status counter. Shared tail of FactoryEvent2 / unregisterBattleActor.
static inline void resetEnumeratedBattleActors() {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x20, 0);

    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CActorParam* actor = (cf::CActorParam*)MapFx_ResolveOwner(holder.get()->getObjectAt(i));
        actor->clearRecasts();
        actor->clearTimedStatuses();
        actor->initTension();
    }

}

// Arts-data category (+0x3C) / art type (+0x40), read as int (retail cmpwi).
static inline int artsCategory(const cf::CAttackParam* arts) { return arts->mAtkType; }
static inline int artsType(const cf::CAttackParam* arts) { return arts->mElem; }

// Battle-actor registration: actors already in mActorList1 only refresh the
// busy check; unregistered idle actors are pushed into the lists, notified
// through their vtable holders and the battle-event chain, and reset the
// sudden-commu voice state when they become the lone list-2 member.
// World position of an actor (its CfObjectMove sub-object).
static inline ml::CVec3* actorPos(cf::CfObjectActor* actor) {
    return static_cast<cf::CfObjectMove&>(*actor).getPosVector();
}

// Half-width of an actor's frontal hit cone.
static inline f32 halfHitRange(cf::CActorParam* actor) {
    f32 range = actor->getFrontAngle();
    // The retail 0.5f cone scale lives in the shared .sdata2 pool constant;
    // reading it into a local keeps the multiply's operand slots in source
    // order (retail fmuls f0, f1, f0), which a folded literal reverses.
    f32 scale = 0.5f;
    return range * scale;
}

// Bounds of an actor's side hit window: the half cone widened by the
// window center (getFrontAngleRest).
static inline f32 sideConeMin(cf::CActorParam* actor) {
    f32 center = actor->getFrontAngleRest();
    f32 range = actor->getFrontAngle();
    f32 scale = 0.5f;
    return -(range * scale + center);
}
static inline f32 sideConeMax(cf::CActorParam* actor) {
    f32 center = actor->getFrontAngleRest();
    f32 range = actor->getFrontAngle();
    f32 scale = 0.5f;
    return range * scale + center;
}

// Bearing of (x, z) in radians (FIdx -> rad), relative to the given facing.
static inline f32 relativeBearing(f32 x, f32 z, f32 facing) {
    f32 bearing = nw4r::math::Atan2Rad(x, z);
    return bearing - facing;
}

// Party slot (1-based) an arts record belongs to.
static inline int artsOwnerSlot(const cf::CAttackParam* arts) { return arts->mDmgTime; }


// emitBattleEvents (retail 0x800E13D0, 0x125C bytes): battle-event emission and
// move-state update shared by the move-type dispatchers. Resolves the event
// source (arg1 vs arg2 via the 0xF7 status / 0x5C0 self-check), runs the
// arts-type jump table, emits the event via emitBattleMoveEvents, then applies the
// counter / dot / proc-rate damage math on the move block.
// Superseded draft kept as dead code (never called; dropped by the linker).

// previewBattleDamage (retail 0x800E9D04, 0x934 bytes): battle damage-preview setup.
// Computes the damage preview for the party's selected arts: resolves the
// target sub-object/action, clears all player selection flags, fills the
// actor stat block and per-member move snapshots, then accumulates the
// rounded damage sum into *outDamage.
static inline s32 roundedMoveDamage(cf::CActorMove* slot) {
    f32 sum = slot->mDamage + slot->mAddedDamage;
    if (sum < 0.0f) return 0;
    if (slot->mFlags[0].flags & 0x80) return 0;
    return (s32)(sum + (sum > 0.0f ? 0.5 : -0.5));
}
static inline void accumulateMoveDamage(f32& total, cf::CActorMove* slot) {
    total += (f32)roundedMoveDamage(slot);
}

// ================ updateBattleAction reconstruction ================

// Calculates accumulated damage/healing value from various status effects.
// Returns a float clamped to >= 0.


// ---------------------------------------------------------------------------
// Battle event payload built on the stack and handed to func_800EC918.
// 0x34 bytes; fields are filled per call site.
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// vtable dispatch helpers (r23/r24 are CfObjectActor-derived; every slot
// below goes through the owning-class real virtual directly)
// ---------------------------------------------------------------------------

// (Former e_vf/vf/subVf manual-dispatch helpers removed
// goes through the owning-class real virtual directly at the call site.)



// status id of an object = *(CObjectState::Func11(unk4-holder)) -- slot 0x30
// on the move sub-object reached through CActorState::mObjectState.
static inline u32 getStatusId(cf::CfObjectActor* o) {
    return *o->mObjectState->getStateData();
}
static inline s32 hasStatus(cf::CfObjectActor* o, int id) {
    u32 sid = (int)getStatusId(o);
    return testActorStatus(o, &sid, id);
}


static inline void installSlot(cf::CfObjectActor* obj, cf::CfObjectActor* src, u8 typeByte) {
    cf::CAIActionSlot slot;
    slot.mTargetId = src->mObjectId;
    slot.entry.b9 = typeByte;
    slot.entry.b10 = 0x64;
    slot.mArtsSlot = -1;
    slot.mDelay = 0.0f;
    slot.entry.flags = 0;
    slot.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
    obj->ringPrepend(&slot);
}






// ---------------------------------------------------------------------------
// Externs for processBattleMove (retail symbols; only NEW ones - duplicates of
// file-scope / header decls above are omitted to avoid C-linkage overloads)
// ---------------------------------------------------------------------------


// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------



// (Former e64_VFn* manual-slot typedefs removed: slots 0x2BC/0x290/0x5C0/
// 0x2C4/0x120/0x11C/0x12C/0x154/0x184/0x1A4/0x224/0x5B4/0x128/0x130/
// 0x2F8/0x0C4/0xAC/0x4C/0xC4/0x20C are CActorParam Func138/127,
// CfObjectActor Func9, CActorParam Func140/35/34/38/48/60/68/100,
// CfObjectActor Func6, CActorParam Func37/39/153/12, CfObject UVF23/29
// and CfObjectMove Func18; the +8/+4 slots are CBattleState Func20 and
// CObjectState Func11/Func7. Call sites use the real virtuals directly.)

// Resist bit for an effect category in byte unk70[idx] of the battle params.
static inline u8 resistMask(const cf::CActorStats* bs, int idx, u8 mask) {
    return bs->elemTol.mEntries[idx].mBits & mask;
}
static inline bool resistBit(const cf::CActorStats* bs, int idx, int cat) {
    switch (cat) {
    case 1: case 2: case 3: return resistMask(bs, idx, 0x80) != 0;
    case 4: return resistMask(bs, idx, 0x01) != 0;
    case 5: return resistMask(bs, idx, 0x02) != 0;
    case 6: return resistMask(bs, idx, 0x04) != 0;
    case 7: return resistMask(bs, idx, 0x08) != 0;
    case 8: return resistMask(bs, idx, 0x10) != 0;
    case 9: return resistMask(bs, idx, 0x20) != 0;
    default: return false;
    }
}
// Status categories 4..9 also resist once their resistance value reaches the threshold.
static inline int resistCheck(const cf::CActorStats* bs, int idx, int cat, int threshold) {
    switch (cat) {
    case 1: case 2: case 3:
        return resistBit(bs, idx, cat);
    case 0:
        return 0;
    default:
        if (value16(bs, cat) >= threshold) return 1;
        return resistBit(bs, idx, cat);
    }
}

// Weakness check: categories 1..3 reuse the nullify bit (idx 2); 4..9 are
// weak once their resistance value is negative, else via the idx-3 bits.
static inline int weakCheck(const cf::CActorStats* bs, int cat) {
    switch (cat) {
    case 1: case 2: case 3:
        return resistBit(bs, 2, cat);
    case 0:
        return 0;
    default:
        if (value16(bs, cat) < 0) return 1;
        return resistBit(bs, 3, cat);
    }
}

// sound id (0x7F54 switch): {1:0x1AD 2:0x1AA 3:0x1B0 4:0x1B6 5:0x1BA
//                            6:0x1B5 7:0x1B7 8:0x1B8 9:0x1B9}
static inline u32 statusSound(int cat) {
    switch (cat) {
        case 1: return 0x1AD;
        case 2: return 0x1AA;
        case 3: return 0x1B0;
        case 4: return 0x1B6;
        case 5: return 0x1BA;
        case 6: return 0x1B5;
        case 7: return 0x1B7;
        case 8: return 0x1B8;
        case 9: return 0x1B9;
        default: return 0;
    }
}

// The damage call's flag word: the hit flags without the 0x80000002 and 0x8000041A bits.
static inline int damageFlags(const cf::CActorMove* m) {
    int flags = m->mFlags[0].flags & ~0x80000002;
    flags &= ~0x8000041A;
    return flags;
}

// ---------------------------------------------------------------------------
// Small static helpers (semantic clarity; each maps 1:1 to retail code).
// ---------------------------------------------------------------------------

// Heap-range validity test used twice in the cmd-227 handler and once for the
// stat block in the same handler:
//   ((u32)p & 3) == 0 && (u32)p >= 0x80000000 && (u32)p < 0x93800000
static inline int IsValidPtr(const void* p) {
    int ok = 0;
    if (((u32)p & 3) == 0 && (u32)p >= 0x80000000u && (u32)p < 0x93800000u) ok = 1;
    return ok;
}

// (Former ActorVfunc/Sub4/Sub8 manual-dispatch helpers removed: every slot
// now goes through the owning-class real virtual directly at the call site:
// CActorParam Func100/138/127/129/29/38/49/157/163/164, CObjectState Func11
// via CActorState::mObjectState, CBattleState Func31/33/22 on the +8 sub-object.)


namespace cf {

    //Plays attack sound effects when a player character hits an enemy?
    void applyBattleDamage(CfObjectPc* pObjectPc, CfObjectEne* pObjectEne){
        CActorMove* param = pObjectPc->getMove();
        cf::CfObjectActor* ene = (cf::CfObjectActor*)pObjectEne;

        if(param->mFlags[0].flags & CActorMove::FLAG_BIT_1){
            CfSoundMan::playActorSound(0, 0x192, 0, 0, 0.6f);
            CfSoundMan::playActorSound(0, 0x191, 0, 0, 0.6f);
        }else if(param->mFlags[0].flags & 0x2000){
            CfSoundMan::playActorSound(0, 0x1C5, 0, 0, 0.6f);
        }else{
            cf::CAttackParam* sub = param->mArts;

            if(sub != nullptr){
                if(sub->mFlags & CActorMove::FLAG_BIT_24){
                    if((s32)pObjectEne->getFamily() == 1 ||
                    (s32)pObjectEne->getFamily() == 2){
                        if(!(sub->mFlags & CActorMove::FLAG_BIT_9)){
                            CfSoundMan::playActorSound(0, 0x1B4, 0, 0, 0.6f);
                            return;
                        }
                    }else if(!(sub->mFlags & CActorMove::FLAG_BIT_9)){
                        CfSoundMan::playActorSound(0, 0x1B5, 0, 0, 0.6f);
                        return;
                    }
                }else if((sub->mFlags & CActorMove::FLAG_BIT_25)
                && !(sub->mFlags & CActorMove::FLAG_BIT_9)){
                    CfSoundMan::playActorSound(0, 0x1B5, 0, 0, 0.6f);
                    return;
                }
                
                u16 type = sub->mElem;
                if((s32)type == 1){
                    if(sub->mFlags & CActorMove::FLAG_BIT_8){
                        CfSoundMan::playActorSound(0, 0x1AF, 0, 0, 0.6f);
                    }else{
                        //likely an inline
                        if(pObjectEne != nullptr && (ene->mKindFlags & cf::CfObject::KIND_PC)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParam_GetCharEntry(ene->mDataIndex);
                            arts->equip.getStats(1);
                        }

                        if((s32)pObjectEne->getFamily() == 1 ||
                        (s32)pObjectEne->getFamily() == 2){
                            CfSoundMan::playActorSound(0, 0x1AE, 0, 0, 0.6f);
                        }else{
                            CfSoundMan::playActorSound(0, 0x1AD, 0, 0, 0.6f);
                        }
                    }
                }else if((s32)type == 2){
                    if(sub->mFlags & CActorMove::FLAG_BIT_8){
                        CfSoundMan::playActorSound(0, 0x1AC, 0, 0, 0.6f);
                    }else{
                        //likely an inline
                        if(pObjectEne != nullptr && (ene->mKindFlags & cf::CfObject::KIND_PC)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParam_GetCharEntry(ene->mDataIndex);
                            arts->equip.getStats(1);
                        }

                        if((s32)pObjectEne->getFamily() == 1 ||
                        (s32)pObjectEne->getFamily() == 2){
                            CfSoundMan::playActorSound(0, 0x1AB, 0, 0, 0.6f);
                        }else{
                            CfSoundMan::playActorSound(0, 0x1AA, 0, 0, 0.6f);
                        }
                    }
                }else{
                    u32 soundId = sAttackSoundIdTable[type];
                    CfSoundMan::playActorSound(0, soundId, 0, 0, 0.6f);
                }
            }
        }
    }
}

// A move block is free when its flag-1 bit 0 is clear, or when its parent move
// (unkB8) no longer has a live participant of its own and the block's first
// non-empty participant id is the block's own id.
s32 findFreeBattleSlot(cf::CActorMove* obj) {
    s32 result = 0;
    if ((obj->mFlags[1].flags & 1) == 0) {
        result = 1;
    } else {
        cf::CActorMove* parent = obj->mParent;
        if (parent != nullptr) {
            if (!parent->hasParticipant() || findObjectById((s32)parent->mTargetId) == 0) {
                // The first non-empty participant slot decides: free when it
                // holds the block's own id.
                for (s32 j = 0; j < 16; j++) {
                    if (obj->mTargetIds[j] != 0) {
                        u32 id = obj->mTargetIds[j];
                        if (id == obj->mTargetId) {
                            result = 1;
                        }
                        break;
                    }
                }
            }
        }
    }
    return result;
}
// NOTE: retail symbol names for these battle helpers are C-linkage
// --- shared battle-helper externs used by the updateBattleAction / processBattleMove ports ---

// Calculates accumulated damage/healing value from various status effects.
// Returns a float clamped to >= 0.
f32 CBattleMan_ApplyStatusRate(cf::CfObjectActor* obj, cf::CActorMove* targetData) {
    if (obj == nullptr || targetData == nullptr) return 1.0f;

    f32 result = 1.0f;
    u32 targetFlags = targetData->mFlags[1].flags;
    s32 stackVal;

    if (targetFlags & 0x200) {
        if (obj->isStatusActive(0xB4)) {
            cf::CBattleStateEntry* entry = obj->findStatusEntry(0xB4);
            result -= 0.01f * (f32)entry->mValue;
        }
    } else if (targetFlags & 0xC00) {
        if (obj->isStatusActive(0xB5)) {
            cf::CBattleStateEntry* entry = obj->findStatusEntry(0xB5);
            result -= 0.01f * (f32)entry->mValue;
        }
    }

    if (obj->isStatusActive(0xB3)) {
        cf::CBattleStateEntry* entry = obj->findStatusEntry(0xB3);
        result += 0.01f * (f32)entry->mValue;
    }

    if (obj->isStatusActive(0xB6)) {
        cf::CBattleStateEntry* entry = obj->findStatusEntry(0xB6);
        result -= 0.01f * (f32)entry->mValue;
    }

    // Fetch the stat object through getStatusTable (vtable slot
    // 0x290); each CActorParamStatusTable::GetSum receives its return value as arg1
    if (obj->getStatusTable() != nullptr) {
        // Reload flags from target (retail: lwz r0, 0x78(r31))
        if (targetData->mFlags[1].flags & 0xC00) {
            if (obj->getStatusTable()->GetSum(0x64, &stackVal)) {
                result -= 0.01f * (f32)stackVal;
            }
        }

        if (targetData->mDamage > 0.0f) {
            if (obj->getStatusTable()->GetSum(0x6F, &stackVal)) {
                result += 0.01f * (f32)stackVal;
            }
        }

            if (obj->getStatusTable()->GetSum(0x71, &stackVal)) {
            if (obj->mHeldStatusId != 0) {
                result -= 0.01f * (f32)stackVal;
            }
        }

            if (obj->getStatusTable()->GetSum(0x70, &stackVal)) {
            if (obj->mActorFlags & 0x200000) {
                result += 0.01f * (f32)stackVal;
            }
        }
    }

    if (result < 0.0f) result = 0.0f;
    return result;
}

// Calculates the cumulative damage multiplier from status / chain / arts bonuses.
float cf::CBattleManager::calcBattleDamage(cf::CfObjectActor* obj, cf::CfObjectActor* target,
                                           cf::CActorMove* source) {
    float result = 1.0f;
    s32 v;
    cf::CAttackParam* src;

    // Linked source arts object at +0x50 (or null if there is no source).
    if (source != nullptr) {
        src = source->mArts;
    } else {
        src = nullptr;
    }

    // ---- Target-side bonuses ----
    if (target != nullptr) {
        if (target->isStatusActive(0x8f) != 0) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x8f);
            result += 0.01f * (f32)entry->mValue;
        } else if (target->isStatusActive(0x8e) != 0) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x8e);
            result += 0.01f * (f32)entry->mValue;
        }

        if (target->getStatusTable() != nullptr && src != nullptr &&
            (src->mFlags & 0x40000000) && artsCategory(src) == 3) {
            if (target->getStatusTable()->GetSum(0x3e, &v) != 0) {
                result += 0.01f * (f32)v;
            }
        }
    }

    // ---- Attacker-side bonuses ----
    if (obj != nullptr) {
        // Chain gauge when the source is a chain art (or absent).
        if (src == nullptr || artsCategory(src) == 3) {
            if (cf::CBattleManager::spInstance->mChain.HasMemberEntry(obj) != 0) {
                result += cf::CBattleManager::spInstance->mChain.mChainCombo.mGauge.mVal1;
            }
        }

        if (obj->getStatusTable() != nullptr) {
            if (src != nullptr && (src->mFlags & 0x40000000) && artsCategory(src) == 3) {
                if (obj->getStatusTable()->GetSum(0x3d, &v) != 0) {
                    result += 0.01f * (f32)v;
                }
            }

            // Art type 5 on the source: 0x42 value
            if (src != nullptr && (src->mFlags & 0x40000000) && artsType(src) == 5) {
                if (obj->getStatusTable()->GetSum(0x42, &v) != 0) {
                    result += 0.01f * (f32)v;
                }
            }

            // Generic 0x3f value against the target's move-flag / hit-rate gate
            if (src != nullptr && (src->mFlags & 0x40000000)) {
                if (obj->getStatusTable()->GetSum(0x3f, &v) != 0 &&
                    target != nullptr &&
                    obj->isSameSide(target) != 0 &&
                    target->getHpRatio() < 0.5f) {
                    result += 0.01f * (f32)v;
                }
            }
        }
    }

    return result;
}
namespace cf {

    CBattleManager::CBattleManager() : unk84(0) {
        mtl::ALLOC_HANDLE heapIndex = CWorkThreadSystem::getWorkMem();
        mActorList1.reserve(heapIndex, 64);
        mActorList2.reserve(heapIndex, 8);
        mActorList3.reserve(heapIndex, 56);
        mBattleEventList.reserve(heapIndex, 4);
        ::getInstance()->registerFactoryEvent(this);
        // Retail tail of the ctor: zero the trailing f32 timer slot.
        mVision.unk26238 = 0.0f;
    }

    // CChainCombo's dtor is inline in CChainCombo.hpp: retail only keeps the
    // weak copy at 0x800D9704 and the vtable in CChainCombo.o's .data run.

    // CChainMember/CChainChance/CChainEffect dtors are inline too (their
    // vtables live in CChain.o / CChainEffect.o); their weak copies land here
    // like CChainCombo's.

    CBattleManager::~CBattleManager(){
        // Deregister from the holder. MWCC emits the vptr store from the
        // virtual destructor declaration (retail symbol
        // __vt__Q22cf14CBattleManager).
        ::getInstance()->unlinkFactoryById(this);
    }

CBattleManager* CBattleManager::getInstance() {
    return cf::CBattleManager::spInstance;
}

    void CBattleManager::getBattleStateA(){
        cf::CBattleManager::spInstance = new (mtl::MemManager::getHandleMEM1()) CBattleManager();
    }

    void CBattleManager::getBattleStateB(){
        if(cf::CBattleManager::spInstance != nullptr){
            delete cf::CBattleManager::spInstance;
            cf::CBattleManager::spInstance = nullptr;
        }
    }

    void CBattleManager::resetBattleState(){
        mActorList1.clear();
        mActorList2.clear();
        mActorList3.clear();
        mVision.reset();
        unk19C.reset();
        mChain.CChain_ResetChainState();
        unk20C8.Tmr_Reset();
        mSuddenCommu.resetPairingState();
        // Single read of the named 0.0f global (retail does one lfs from
        // 0.0f, then reuses f0 for all three stfs). Naming the
        // global (instead of writing 0) keeps the sda21 reloc on the retail
        // symbol rather than an MWCC pool constant @N.
        mSuddenCommu.resetPairTimer();
        unk88 = 0.0f;
        unk8C = 0;
        unk90 = 0.0f;
        mVision.unk26234 = 0;
        unk94.clear();
        setPartyMaskFlag(2, 0);
    }
}
// Per-frame battle-manager update: drains the art-countdown timer (unk88),
// resets the sub-systems, and every full second (accumulator at +0x283D4)
// sweeps mActorList1, unregistering every dead actor from all three lists
// and handing it to unregisterBattleActor when the actor-id gate passes.
void cf::CBattleManager::updateBattleManager() {
    // Frame-delta scaled to seconds (1/30 s per frame).
    f32 delta = gmScene->getFrameDelta() * (1.0f / 30.0f);

    if (CheckUnk84Flag(0x10)) {
        CBattleMan_ClearStateMask(0x10);
        gmGameFlags |= 0x10000000;
    }

    mVision.driveVisionRingFx();
    unk194.tickDecay();
    unk19C.updateTimer();
    mChain.UpdatePerFrame();
    unk20C8.Tmr_Update();
    mSuddenCommu.driveFrame();
    SysWinBuff_EmptyStubB20(&mSuddenCommu.unk28);
    SysWinLog_PollBattleEnd();

    if (unk88 > 0.0f) {
        unk88 -= delta;
        if (unk88 < 0.0f) {
            CBattleMan_ResetTimer();
        } else {
            refreshBattleActors(unk90, unk8C);
        }
    }

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
        // Once per second, drop actors that left the field and hand dead
        // actors to unregisterBattleActor (one per sweep; the list mutates).
        mVision.unk26238 += delta;
        if (mVision.unk26238 >= 1.0f) {
            _reslist_node<cf::CfObjectActor*>* node = mActorList1.mStartNodePtr->mNext;
            while (node != mActorList1.mStartNodePtr) {
                cf::CfObjectActor* obj = node->mItem;
                if (cf::CfGameManager::isObjectAlive(obj) == 0) {
                    mActorList1.remove(obj);
                    _reslist_node<cf::CfObjectActor*>* n;
                    for (n = mActorList2.mStartNodePtr->mNext; n != mActorList2.mStartNodePtr; n = n->mNext) {
                        cf::CfObjectActor* item = n->mItem;
                        if (obj == item) {
                            mActorList2.remove(item);
                            break;
                        }
                    }
                    for (n = mActorList3.mStartNodePtr->mNext; n != mActorList3.mStartNodePtr; n = n->mNext) {
                        cf::CfObjectActor* item = n->mItem;
                        if (obj == item) {
                            mActorList3.remove(item);
                            break;
                        }
                    }
                    break;
                }
                if (obj != nullptr) {
                    u32 state = *obj->mObjectState->getStateData();
                    if (testActorStatus(obj, &state, 0x802)) {
                        unregisterBattleActor(obj);
                        break;
                    }
                }
                node = node->mNext;
            }
            mVision.unk26238 = 0.0f;
        }
    }
}
namespace cf {

    void CBattleManager::FactoryEvent2(CfObject* obj){
        // Removed-object callback from the factory manager; obj->mKindFlags holds
        // the object's spawn-kind flags.
        if(obj->mKindFlags & cf::CfObject::KIND_EFFECT){
            this->CBattleMan_EmitVisionEvent(dynamic_cast<cf::CfObjectEff*>(obj));
            return;
        }

        // Kinds 0x02 / 0x04 are battle actors: drop them from the lists.
        if(!(obj->mKindFlags & cf::CfObject::KIND_PC) && !(obj->mKindFlags & cf::CfObject::KIND_ENE)) return;

        cf::CfObjectActor* target = MapFx_ResolveOwner(obj);

        // If the target is a member of mActorList1, unregister it everywhere.
        if(mActorList1.find(target) != mActorList1.end()){
            mActorList1.remove(target);
            mChain.NotifyStateChange((u32)target);

            if(target->mKindFlags & cf::CfObject::KIND_PC){
                mActorList2.remove(target);
            }else{
                mActorList3.remove(target);
            }

            if(((cf::CBattleManager*)cf::CBattleManager::spInstance)->mActorList3.size() != 0) return;
            onActorsEmpty();
            if(((cf::CBattleManager*)cf::CBattleManager::spInstance)->mActorList1.size() != 0) return;

            for(int i = 0; i < 3; i++){
                cf::CfObjectActor* action = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
                if(action != nullptr){
                    action->mObjectState->clearStateFlags8(0x400000);
                    action->mObjectState->clearStateFlags8(0x800000);
                    action->mObjectState->clearStateFlags8(0x80000000);
                    action->dispatchItemLoad(0x8000000);
                    action->dispatchItemLoad(0x10000000);
                }
            }

            setPartyMaskFlag(1, 1);
            // Clear the bit-28 global state flag (rlwinm mask 29..27).
            gmPauseFlags &= ~0x8;
            mChain.discardVoice();

            resetEnumeratedBattleActors();
        }
    }
}

void cf::CBattleManager::registerBattleActor(cf::CfObjectActor* actor) {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) return;

    if (actor->mActorFlags & 0x08000000) return;
    if (actor->mActorFlags & 0x00002000) return;

    // Is the actor already registered in mActorList1?
    if (mActorList1.find(actor) == mActorList1.end() && actor->isDead() == 0) {
        // Register the actor in the lists.
        mActorList1.push_back(actor);
        mChain.chkActorList(actor);
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            mActorList2.push_back(actor);
        } else {
            mActorList3.push_back(actor);
        }

        // Notify the vtable-holder sub-object.
        actor->mImpl->sweepReposition();
        broadcastBattleDamage(actor, 0, 0, 0, 0, 0);

        // Notify every registered battle event (vtable slot 0xC).
        _reslist_node<cf::IBattleEvent*>* ev =
            mBattleEventList.mStartNodePtr->mNext;
        while (ev != mBattleEventList.mStartNodePtr) {
            ((cf::IBattleEvent*)ev->mItem)->onActorRegister(actor);
            ev = ev->mNext;
        }

        // A solo (or empty) party resets the voice state.
        int count = getPartyActorCount();
        if (count <= 1 && (actor->mKindFlags & cf::CfObject::KIND_PC)) {
            CCharVoiceMan_ResetAndAppend();
            SysWinLog_ResetState();
            mSuddenCommu.resetPairTimer();
        }

        if (actor->mKindFlags & cf::CfObject::KIND_ENE) {
            static_cast<cf::CfObjectImplEne*>(actor->mImpl)->scanTimelineCount();
            CCharVoiceMan_LatchPendingVoiceId(actor);
        }
    } else {
        // Already registered or busy: retail re-runs the check call.
        actor->isDead();
    }
}
void cf::CBattleManager::unregisterBattleActor(cf::CfObjectActor* target) {
    if(cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) return;

    // Only proceed if the target is actually a member of mActorList1.
    if(mActorList1.find(target) != mActorList1.end()){
        mActorList1.remove(target);
        mChain.NotifyStateChange((u32)target);

        // Check target flag bit 0x02 at +0x3F00 to decide list
        if(target->mKindFlags & cf::CfObject::KIND_PC){
            mActorList2.remove(target);
        }else{
            mActorList3.remove(target);
        }
    }else{
        return;
    }

    // Call vfunc at +0x3ED4 object's vtable[0x7C]
    target->mImpl->resetStateDriver();

    // Call target's vtable[0x2E4]
    target->initHateTable();

    // If target flag bit 0x04 at +0x3F00 is set, do extra cleanup
    if(target->mKindFlags & cf::CfObject::KIND_ENE){
        target->clearRecasts();
        target->clearTimedStatuses();
        // Call secondary vtable at +0x3E9C, vtable[0x50]
        target->CObjectParam_setTargetId(0);
    }

    // Notify all battle events (retail re-reads the sentinel each pass)
    {
        _reslist_node<cf::IBattleEvent*>* cur = mBattleEventList.mStartNodePtr->mNext;
        while(cur != mBattleEventList.mStartNodePtr){
            cf::IBattleEvent* event = cur->mItem;
            event->onActorUnregister(target);
            cur = cur->mNext;
        }
    }

    // Drain mActorList1 sentinel loop
    {
        _reslist_node<cf::CfObjectActor*>* cur = mActorList1.mStartNodePtr->mNext;
        _reslist_node<cf::CfObjectActor*>* head = mActorList1.mStartNodePtr;
        while(cur != head) cur = cur->mNext;
    }

    // Global list state gates (sequential, with CBattleManager::onActorsEmpty between)
    if(((cf::CBattleManager*)cf::CBattleManager::spInstance)->mActorList3.size() != 0) return;
    onActorsEmpty();
    if(!(target->mKindFlags & cf::CfObject::KIND_ENE)){
        if(((cf::CBattleManager*)cf::CBattleManager::spInstance)->mActorList1.size() != 0) return;
    }

    // Player cleanup loop
    for(int i = 0; i < 3; i++){
        cf::CActorParam* player = (cf::CActorParam*)cf::CfGameManager::getPlayer(i);
        cf::CActorParam* action = (cf::CActorParam*)MapFx_ResolveOwner(player);
        if(action != nullptr){
            action->mObjectState->clearStateFlags8(0x400000);
            action->mObjectState->clearStateFlags8(0x800000);
            action->mObjectState->clearStateFlags8(0x80000000);
            action->dispatchItemLoad(0x8000000);
            action->dispatchItemLoad(0x10000000);
        }
    }

    // Call virtual setPartyMaskFlag(mgr, 1, 1)
    setPartyMaskFlag(1, 1);

    // Clear global flag (rlwinm mask 29..27 clears bit 28)
    gmPauseFlags &= ~0x8;
    mChain.discardVoice();

    resetEnumeratedBattleActors();
}

// True when actor is in mActorList1 (the battle participants).
bool cf::CBattleManager::listHasValue(cf::CfObjectActor* actor) {
    _reslist_node<CfObjectActor*>* sentinel = mActorList1.mStartNodePtr;
    _reslist_node<CfObjectActor*>* current = sentinel->mNext;
    while (current != sentinel && current->mItem != actor)
        current = current->mNext;
    return current != sentinel;
}

void cf::CBattleManager::initBattleActorState(cf::CfObjectActor* actor, u32 param) {
    // int->double conversion temporaries (0x4330 trick), pre-seeded once.

    // ptmf gate: process only while the manager's 0x28354 event handler is not
    // the default handler recorded in lbl_eu_8052B110.
    if (mVision.isState(lbl_eu_8052B110)) {
        return;
    }

    // Register the actor into the manager list when missing.
    if (mActorList1.find(actor) == mActorList1.end()) {
        registerBattleActor(actor);
    }

    // Linked move record (vt 0x2A4) and its payload at +0x50.
    cf::CActorMove* sub = (actor)->getSelectedMove();
    cf::CAttackParam* subObj = sub->mArts;
    if (subObj == nullptr) return;
    if (sub->mActionNo == 0) return;

    // Dispatch target: actor flag bit1 selects the arts-data path.
    u32 targetId;
    if (actor->mKindFlags & cf::CfObject::KIND_PC) {
        cf::CfObjectPc* pc = getCfObjectPc(static_cast<cf::CfObjectMove*>(actor));
        targetId = sub->mTargetId == 0 ? pc->CObjectParam_getTargetId() : sub->mTargetId;
        if (targetId == 0) return;
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (static_cast<cf::CfObjectMove*>(pc) == player) {

            CheckUnk84Flag(1);
        }
    } else {
        targetId = actor->CObjectParam_getTargetId();
    }

    // The target must carry one of the two active bits.
    cf::CfObject* targetObj = findObjectById(targetId);
    if (targetObj == nullptr) return;
    if (!(targetObj->mKindFlags & cf::CfObject::KIND_ENE) && !(targetObj->mKindFlags & cf::CfObject::KIND_PC)) return;
    cf::CfObjectActor* res = MapFx_ResolveOwner(targetObj);

    // Reset the move record when the 0x08000000 flag is clear.
    if (!(sub->mFlags[1].flags & 0x08000000)) {
        sub->mFlags[0].flags = 0;
        sub->mFlags[1].flags &= 0xFFFF0F00;
        std::memset(sub->mTargetIds, 0, sizeof(sub->mTargetIds));
        sub->mTargetHp = res->getHp();
    }

    CCharVoiceMan_CheckAutoTalk(actor);
    mChain.StartArtsCombo(actor);
    dispatchBattleAI(actor, res, sub);

    // Enumeration mask per target type (row: subObj->unk5C), column 0 for
    // party actors, column 1 for everything else.
    u32 enumMask[12][2] = {
        {0x00, 0x00}, {0x100, 0x20}, {0x20, 0x100}, {0x20, 0x100},
        {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00},
        {0x00, 0x00}, {0x00, 0x00}, {0x00, 0x00}, {0x20, 0x100}
    };

    {
        CfEnumListHolder holder;

        f32 power = subObj->getRadius();
        f32 range = ml::math::degToRad(subObj->mRangeVal);
        u32 mask = enumMask[subObj->mTargetType][!(actor->mKindFlags & cf::CfObject::KIND_PC)];
        s32 shape = subObj->mRangeType;

        // Skill modifier 0x77 raises the base power inside its window.
        s32 bonus;
        if (actor->getStatusTable() != 0 &&
            actor->getStatusTable()->GetSum(0x77, &bonus) != 0 &&
            (subObj->mFlags & 0x40000000) && 20.0f >= power && power >= 15.0f) {
            power += (f32)bonus;
            if (power > 25.0f) {
                power = 25.0f;
            }
        }

        // Doubled power for the flagged actor class.
        if ((subObj->mFlags & 0x40000000) && (actor->mKindFlags & cf::CfObject::KIND_ENE) &&
            subObj->mCast) {
            power *= 2.0f;
        }

        // Origin: the 0x64 sample point (else the actor position), with the
        // height eased halfway back to the actor; the remaining drop extends
        // the reach.
        ml::CMat34* sample = actor->getEffectPointMatrix(0x64);
        ml::CVec3 origin;
        origin.set(sample != nullptr
            ? sample->getTranslation()
            : *actor->getPosVector());
        origin.y -= (origin.y - actor->getPosVector()->y) / 2.0f;
        f32 dy = origin.y - actor->getPosVector()->y;
        if (dy) {
            power = nw4r::math::FSqrt(dy * dy + power * power);
        }

        f32 facing = actor->getAdjustedFacing();
        if (cf::CBattleManager::spInstance->mChain.isBattleType()) {
            origin = *actor->getPosVector();
        }

        // Status 0x95 forces a cone with its own angle.
        if (!(subObj->mFlags & 0x40000000)) {
            cf::CBattleStateEntry* entry = actor->findStatusEntry(0x95);
            if (entry != nullptr) {
                range = (f32)entry->mValue * ml::deg2rad;
                shape = cf::CAttackParam::ARTS_RANGE_TYPE_CONE;
            }
        }

        u32 filter = 8;
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            filter = 0;
        }
        if (actor->mKindFlags & cf::CfObject::KIND_ENE) {
            u16 id = actor->mDataIndex;
            if (id == 0x8B3 || id == 0x8B4 || id == 0x8A0 || id == 0x6C5 || id == 0x5F2 ||
                id == 0x607 || id == 0x60B || id == 0x11C || id == 0x9C5) {
                filter = 0;
            }
        }

        if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_CONE) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->rebuildByDistanceCone(&origin, filter, power, range, facing);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->rebuildByDistanceCone(&origin, filter, power, range, facing + ml::pi);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_DUAL_CONE) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->rebuildByDualCone(&origin, filter, power, range, facing + ml::pi / 2.0f,
                                            range, facing - ml::pi / 2.0f);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_RANGE) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->filterInRange(&origin, filter, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_SWEEP) {
            holder.get()->startEnumObjects(mask, 0x1000);
            range = (f32)subObj->mRangeVal / 100.0f;
            holder.get()->filterInSweep(&origin, power, range, facing, filter);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_TARGET_RANGE) {
            holder.get()->startEnumObjects(mask, 0x1000);
            range = (f32)subObj->mRangeVal / 100.0f;
            ml::CVec3* pos = res->getPosVector();
            holder.get()->filterInRange(pos, filter, range);
        } else if (shape == cf::CAttackParam::ARTS_RANGE_TYPE_ENUM_ONLY) {
            holder.get()->startEnumObjects(mask, 0x1000);
        } else {
            holder.get()->clear();
            if ((int)subObj->mTargetType == 2) {
                holder.get()->appendObjectById(actor->mObjectId);
            } else {
                holder.get()->appendObjectById(res->mObjectId);
                holder.get()->filterInRange(&origin, 0, power);
            }
        }

        // Self-targeting arts always include the user.
        if ((int)subObj->mTargetType == 2) {
            bool found = false;
            u32 selfId;
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                selfId = actor->mObjectId;
                u32 objId = holder.get()->getObjectIdAt(i);
                if (objId == selfId) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                holder.get()->appendObjectById(actor->mObjectId);
            }
        }

        // Record the participants that are not battle-locked.
        cf::CfObjEnumList* list = holder.get();
        std::memset(sub->mTargetIds, 0, sizeof(sub->mTargetIds));
        u32 i = 0;
        int n = 0;
        for (; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* o = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
            if (o->isDead() == 0 &&
                ((int)subObj->mTargetType != 0xB || o != actor)) {
                sub->mTargetIds[n++] = o->mObjectId;
            }
        }
    }

    // Snapshot the 0xBC state block through vt 0x298, then publish it back via
    // vt 0x2A0 (vt 0x2B4 fires for side effects only when its flag is clear).
    if (!(sub->mFlags[1].flags & 0x08000000)) {
        actor->clearMoves();
    }
    cf::CActorMove* snapshot = actor->getMove();
    *snapshot = *sub;
    *actor->getMoveSnapshot() = *snapshot;

    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        if (!actor->isStatusActive(0x2F)) {
            subObj->mRecastLeft = subObj->getRecast();
        }
        if (!actor->isStatusActive(0x30)) {
            actor->addValue08(0.0f);
        }
        if (!actor->isStatusActive(0x31)) {
            f32 penalty = (f32)(s32)subObj->mTp;
            if (penalty < 0.0f) {
                if (actor->isStatusActive(0x12C)) {
                    cf::CBattleStateEntry* entry = actor->findStatusEntry(0x12C);
                    if (entry != nullptr) {
                        penalty *= 1.0f -
                                   (f32)entry->mValue / 100.0f;
                    }
                }
            }
            actor->addTp(-penalty);
        }
    }

    if (actor->mDataIndex == 1 && (actor->mKindFlags & cf::CfObject::KIND_PC) &&
        (subObj->mFlags & 0x4000)) {
        cf::CArtsSet* artsSet = actor->getArtsSet();
        artsSet->unk0 = 0;
        actor->clearStatusId(0xEA);
    }

    if (subObj->mFlags & 0x40000000) {
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            if (subObj->mArtsId != 1) {
                bindIndexedEffect(0x7A, static_cast<cf::CfObjectMove*>(actor));
                s32 voiceId = 0;
                if (actor->getStatusTable() != 0) {
                    cf::CActorParamStatusTable* skill2 = actor->getStatusTable();
                    skill2->GetSum(0x3B, &voiceId);
                }
                cf::CBattleManager::spInstance->func_800F3970(actor, nullptr, 0x0B, voiceId);
            }
        } else {
            if (subObj->mFlags & 0x80000000) {
                bindIndexedEffect(0x7D, static_cast<cf::CfObjectMove*>(actor));
            } else {
                bindIndexedEffect(0x7C, static_cast<cf::CfObjectMove*>(actor));
            }
        }
        SysWinLog_AdvanceOwnerLadder(actor);
        CCharVoiceMan_EnqueueFreqAndLevelVoice(actor);
    } else {
        CCharVoiceMan_EnqueueDownedActorVoice(actor);
        if (sub->mFlags[1].flags & 0x02000000) {
            BtlDmg_FilterNotifyDamage(actor->mObjectId, 2, 0x10);
        } else if (sub->mFlags[1].flags & 0x01000000) {
            BtlDmg_FilterNotifyDamage(actor->mObjectId, 1, 0x10);
        }
    }

    if (actor->getStatusTable() != 0) {
        if (findFreeBattleSlot(sub) != 0) {
            cf::CActorParamStatusTable* skill3 = actor->getStatusTable();
            if (skill3->TestBit(0x3C) != 0) {
                if (sub->mFlags[1].flags & 0x800) {
                    if (subObj->mArtsId != 1) {
                        actor->setTensionLevel(actor->getTensionLevel() + 1);
                    }
                } else if (sub->mFlags[1].flags & 0x400) {
                    if (subObj->mFlags & 0x4000) {
                        actor->setTensionLevel(actor->getTensionLevel() + 1);
                    }
                }
            }
        }
    }
}

// dispatchBattleAI: per-move ai dispatch. Fills the 13-entry ai table in arg4,
// computes the bearing to the enemy (nw4r paired-single vector math), sets
// the aim-sector flags, then dispatches to the arts-specific helpers by the
// linked sub-object's type.
void cf::CBattleManager::dispatchBattleAI(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    if(enemy == nullptr) return;

    if(move->mFlags[1].flags & 0x10) return;

    // 13-entry random ai table; the two vt[0x28] flags pin entries 0 and 4.
    for(int i = 0; i < 13; i++){
        if(move->mFlags[1].flags & 0x40) continue;
        move->mRolls[i] = ml::math::mtRand(100);
        if(CheckUnk84Flag(0x2000) != 0){
            if(i == 4 || i == 0) move->mRolls[i] = 0x63;
        }else if(CheckUnk84Flag(0x4000) != 0){
            if(i == 4 || i == 0) move->mRolls[i] = 0;
        }
    }

    move->mFlags[1].flags |= 0x40000040;
    cf::CAttackParam* sub = move->mArts;
    if(sub == nullptr) return;

    // Bearing from the move source to the enemy (paired-single subtract).
    ml::CVec3* objPos = actorPos(obj);
    ml::CVec3 diff = *actorPos(enemy) - *objPos;

    // Relative angle, wrapped into [-pi, pi).
    f32 angle;
    if(enemy->mKindFlags & cf::CfObject::KIND_PC){
        f32 bearing = nw4r::math::Atan2Rad(diff.x, diff.z);
        angle = bearing - enemy->getRotY();
        while(ml::pi <= angle) angle -= ml::tau;
        while(angle < -ml::pi) angle += ml::tau;
    }else{
        CActInput* input = static_cast<CActInput*>(enemy->getController());
        angle = relativeBearing(diff.x, diff.z, input->mFieldC);
        while(ml::pi <= angle) angle -= ml::tau;
        while(angle < -ml::pi) angle += ml::tau;
    }

    // Aim-sector flags from the enemy's facing cone.
    if(-halfHitRange(enemy) <= angle &&
       angle <= halfHitRange(enemy)){
        move->mFlags[0].flags |= 0x82000000;
    }else{
        if(sideConeMin(enemy) <= angle &&
           angle <= sideConeMax(enemy)){
            move->mFlags[0].flags |= 0x84000000;
        }else{
            move->mFlags[0].flags |= 0x81000000;
        }
    }

    // Dispatch by the linked sub-object's move type.
    switch(sub->mAtkType){
    case cf::CAttackParam::ARTS_ATK_TYPE_1:
    case cf::CAttackParam::ARTS_ATK_TYPE_2:
        setupBattleMove(obj, enemy, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_3:
        handleBattleMoveEvent(obj, enemy, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_4:
    case cf::CAttackParam::ARTS_ATK_TYPE_5:
    case cf::CAttackParam::ARTS_ATK_TYPE_6:
        handleMoveType45(obj, enemy, move);
        break;
    }

    move->mFlags[1].flags |= 0x40000010;
    // u16 dispatch counter at +0x80 of the move block.
    move->mSerial = mVision.unk26234;
    mVision.unk26234++;
}

// Battle move/arts setup: initialises the move block, routes to prepareBattleMove
// or the combo path from the arts object's flag, then runs the damage-gap
// checks (status windows, arts-type gates) that set the counter/knockback
// flags on move->mFlagsArray[0] before the shared func_800DCB54 tail.
void cf::CBattleManager::setupBattleMove(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    if (enemy == 0) return;


    move->mDamageRate = 1.0f;
    cf::CAttackParam* arts = move->mArts;
    move->mBaseDamage = 1.0f;
    move->mDamage = 0.0f;
    move->mAddedDamage = 0.0f;
    move->unk64 = 0.0f;

    if (obj->mKindFlags & cf::CfObject::KIND_PC) {
        if (move->mFlags[1].flags & 0x400) {
            unk19C.refreshAccum(obj);
        }
    }

    if (arts->mFlags & 0x8) {
        move->mFlags[0].flags |= 0x80000001;
    } else {
        prepareBattleMove(obj, enemy, move);
    }

if (mChain.HasMemberEntry(obj) != 0) {
        move->mFlags[0].flags |= 0x80004000;
    }

    if (move->mFlags[1].flags & 0x20) return;

    if ((move->mFlags[0].flags & 1) && !(move->mFlags[0].flags & 2) &&
        !(enemy->mActorFlags & 0x1000) &&
enemy->getMoveSpeedRate() &&
        enemy->isStatusActive(0x32) == 0) {
        s32 flag = 0;

            if (enemy->isStatusActive(0xCE) && (move->mFlags[1].flags & 0x800)) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)enemy->findTopStatusEntry(0xCE);
                s32 val = arts->getArtsLevel();
                if (entry->mValue >= val) flag = 1;
            }

        if (flag == 0 &&
            (!(arts->mFlags & 0x2000) ||
             artsOwnerSlot(arts) == obj->getMoveIndex() + 1)) {
            int type = arts->mKbType;
            if (type == 1) {
                if (!enemy->isStatusActive(0xF) &&
                    !enemy->isStatusActive(0x10)) {
                    if (enemy->isStatusActive(0x29)) {
                        cf::CBattleStateEntry* e = enemy->findStatusEntry(0x29);
                        if ((s32)move->mRolls[12] >= e->mValue) {
                            move->mFlags[0].flags |= 0x80010000;
                        }
                    } else {
                        move->mFlags[0].flags |= 0x80010000;
                    }
                }
            } else if (type == 2) {
                int canApply = 1;
                if (enemy->getStatusTable()) {
                    if (enemy->getStatusTable()->TestBit(0x76)) canApply = 0;
                }
                if (enemy->isStatusActive(0x28)) {
                    cf::CBattleStateEntry* e = enemy->findStatusEntry(0x28);
                    if ((s32)move->mRolls[12] < e->mValue) canApply = 0;
                }
                if (canApply) move->mFlags[0].flags |= 0x80020000;
            }
        }
    }

    func_800DCB54(obj, enemy, move);
}
// Battle event handler: the damage-gap checks of setupBattleMove (status
// windows, arts-type gates) that set the counter/knockback flags on
// move->mFlagsArray[0], followed by the emitBattleEvents tail.
void cf::CBattleManager::handleBattleMoveEvent(cf::CfObjectActor* attacker, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    if (enemy == nullptr) return;

    cf::CAttackParam* arts = move->mArts;

    move->mFlags[1].flags |= 0x40000100;

    if (!(move->mFlags[0].flags & 2) &&
        !(enemy->mActorFlags & 0x1000) &&
        enemy->getMoveSpeedRate() &&
        enemy->isStatusActive(0x32) == 0) {
        s32 flag = 0;

        if (enemy->isStatusActive(0xCE) && (move->mFlags[1].flags & 0x800)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)enemy->findTopStatusEntry(0xCE);
            s32 val = arts->getArtsLevel();
            if (entry->mValue >= val) flag = 1;
        }

        if (flag == 0) {
            int type = arts->mKbType;
            if (type == 1) {
                if (!enemy->isStatusActive(0xF) &&
                    !enemy->isStatusActive(0x10)) {
                    if (enemy->isStatusActive(0x29)) {
                        cf::CBattleStateEntry* e = enemy->findStatusEntry(0x29);
                        if ((s32)move->mRolls[12] >= e->mValue) {
                            move->mFlags[0].flags |= 0x80010000;
                        }
                    } else {
                        move->mFlags[0].flags |= 0x80010000;
                    }
                }
            } else if (type == 2) {
                int canApply = 1;
                if (enemy->getStatusTable()) {
                    if (enemy->getStatusTable()->TestBit(0x76)) canApply = 0;
                }
                if (enemy->isStatusActive(0x28)) {
                    cf::CBattleStateEntry* e = enemy->findStatusEntry(0x28);
                    if ((s32)move->mRolls[12] < e->mValue) canApply = 0;
                }
                if (canApply) move->mFlags[0].flags |= 0x80020000;
            }
        }
    }

    emitBattleEvents(attacker, enemy, move);
}

void cf::CBattleManager::handleMoveType45(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorMove* move) {
    cf::CAttackParam* subObj = move->mArts;
    if (subObj == nullptr) return;
    
    if (obj->mKindFlags & cf::CfObject::KIND_PC) {
        if (obj->mDataIndex == 7) {
            if (move->mFlags[1].flags & 0x400) {
                int result = getFirstFreeSlot();
                if (result != -1) {
                    spawnPcEffect(subObj->mElem, -1);
                }
            }
        }
    }
    
    switch (subObj->mAtkType) {
    case cf::CAttackParam::ARTS_ATK_TYPE_5:
    case cf::CAttackParam::ARTS_ATK_TYPE_6:
        setupBattleMove(obj, enemy, move);
        break;
    }
}
// prepareBattleMove (retail 0x800DBACC, 0x838 bytes): target-selection / hit-intent
// gate for the shared move dispatchers. Runs the status + art-type gates on the
// target, computes hit / critical intent from the sub-object stats and
// level/party modifiers, then sets the appropriate field_74 flag (1 = hit,
// 2 = miss, 3 = dodge-class) or falls through to the damage-splash tail.

// Target deleted: use CfObjectActor

// Sub deleted: use cf::CAttackParam

// Move deleted: use CActorMove

void cf::CBattleManager::prepareBattleMove(cf::CfObjectActor* arg1, cf::CfObjectActor* arg2, cf::CActorMove* move) {
    if (arg2 == nullptr) return;

    cf::CActorStats* prm1 = arg1->getCurrentStats();
    cf::CActorStats* prm2 = arg2->getCurrentStats();
    cf::CAttackParam* sub = move->mArts;

    s32 hitVal = 0;
    s32 res = 0;
    if (sub->mFlags & 0x8) res = 2;
    if ((arg1->mKindFlags & cf::CfObject::KIND_ENE) && (sub->mFlags & 0x80000000)) res = 2;
    if (move->mFlags[1].flags & 0x1000) res = 2;

    if (res == 0) {
        // The target must be able to react at all.
        if (!hasStatus(arg2, 0x805) && !arg2->isStatusActive(0x9) &&
            !arg2->isStatusActive(0xb) && !arg2->isStatusActive(0xf) &&
            !hasStatus(arg2, 0x4) && !hasStatus(arg2, 0x19) && !hasStatus(arg2, 0x1a) &&
            !hasStatus(arg2, 0x1b) && !arg2->isStatusActive(0x32) &&
            !arg2->isStatusActive(0xf8) && !arg2->isStatusActive(0xeb) &&
            !arg2->isStatusActive(0xf0) && !arg2->isStatusActive(0xf1) &&
            !arg2->isStatusActive(0xf8) && !arg2->isStatusActive(0xf7) &&
            !arg2->isStatusActive(0x106) && arg2->mTarget[0] != nullptr &&
            arg2->mTarget[0]->getAnimModelId() != 0x31) {
            f32 chance = 0.0f;
            if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
                (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
                // Evade chance.
                f32 lo = 0.0f;
                f32 hi = 95.0f;
                f32 mod = 1.0f;
                chance = lo;
                if (arg1->getStatusTable() != 0) {
                    s32 q;
                    if (arg1->getStatusTable()->GetSum(0x1D, &q)) {
                        mod -= (f32)q / 100.0f;
                    }
                    if (arg1->getStatusTable()->GetSum(0x7E, &q) &&
                        (move->mFlags[0].flags & 0x2000000)) {
                        chance = lo - (f32)q;
                    }
                }
                if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->getTensionLevel() == 0) res = 1;
                if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->getTensionLevel() == 1) chance += 50.0f * mod;
                if (arg2->isStatusActive(0x116)) res = 1;
                s32 lv = arg2->getLevel() - arg1->getLevel();
                if (lv < -10) {
                    lv = -10;
                } else if (lv > 10) {
                    lv = 10;
                }
                if (lv < -5 || lv > 5) {
                    chance += (f32)(lv * 20);
                } else if (lv < -2 || lv > 2) {
                    chance += (f32)(lv * 8);
                }
                chance -= (f32)prm2->evasion;
                if (arg1->mKindFlags & cf::CfObject::KIND_PC) chance += 0.25f * (f32)prm1->evasion;
                if ((int)cf::CfGameManager::getTimeOfDay() == 4) {
                    if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->isStatusActive(0xa2)) {
                        chance -= (f32)arg1->findStatusEntry(0xa2)->mValue;
                    } else if ((arg2->mKindFlags & cf::CfObject::KIND_PC) && arg2->isStatusActive(0xa2)) {
                        chance += (f32)(arg2->findStatusEntry(0xa2)->mValue / 2);
                    }
                }
                if (arg2->isStatusActive(0xd1)) chance += 200.0f;
                if (arg2->isStatusActive(0xf5)) {
                    chance += 50.0f;
                    if (arg2->getHpRatio() < 0.15f) chance += 25.0f;
                } else if (arg1->isStatusActive(0xf5)) {
                    chance -= 50.0f;
                    if (arg2->getHpRatio() < 0.15f) chance -= 25.0f;
                }
                if (arg2->isStatusActive(0x114)) chance += 200.0f;
                chance -= (f32)(sub->mDex * sub->getArtsLevel());
                f32 rate = chance + (f32)(prm2->agi - prm1->agi);
                if (rate < lo) {
                    rate = lo;
                } else if (rate > hi) {
                    rate = hi;
                }
                if (res == 0 && (s32)move->mRolls[1] % 100 < (int)rate) res = 1;
                hitVal = (int)rate;
            } else {
                // Block chance.
                f32 lo = chance;
                f32 hi = 90.0f;
                if ((int)arg2->getFamily() == 2 || (int)arg2->getFamily() == 0xa) {
                    if ((arg1->mActorFlags & 0x4000) && !(arg1->mActorFlags & 0x8000)) res = 3;
                }
                if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->getTensionLevel() == 0) res = 3;
                if (arg2->isStatusActive(0x116)) res = 3;
                if ((arg1->mKindFlags & cf::CfObject::KIND_PC) && arg1->getTensionLevel() == 1) chance += 25.0f;
                if (arg1->getStatusTable() != 0) {
                    if (arg1->getStatusTable()->TestBit(0x82)) {
                        chance -= (f32)(sub->mDex * sub->getArtsLevel());
                    }
                    s32 q;
                    if (arg1->getStatusTable()->GetSum(0x7E, &q) &&
                        (move->mFlags[0].flags & 0x2000000)) {
                        chance -= (f32)q;
                    }
                }
                s32 lv = arg2->getLevel() - arg1->getLevel();
                if (lv < -10) {
                    lv = -10;
                } else if (lv > 10) {
                    lv = 10;
                }
                if (lv < -5 || lv > 5) {
                    chance += (f32)(lv * 11);
                } else if (lv < -2 || lv > 2) {
                    chance += (f32)(lv * 6);
                }
                if (arg1->mKindFlags & cf::CfObject::KIND_PC) chance -= (f32)(sub->mDex * sub->getArtsLevel());
                if (chance < lo) {
                    chance = lo;
                } else if (chance > hi) {
                    chance = hi;
                }
                if (res == 0 && (s32)move->mRolls[1] % 100 < (int)chance) res = 3;
                hitVal = (int)chance;
            }
        }
        if (res == 0) res = 2;
    }

    // Apply the intent flag: 1 = evaded, 2 = hit, 3 = blocked.
    if (res == 1) move->mFlags[0].flags |= 0x80000004;
    if (res == 2) move->mFlags[0].flags |= 0x80000001;
    if (res == 3) move->mFlags[0].flags |= 0x80000008;

    if (move->mFlags[1].flags & 0x1000) return;

    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
        (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
        // Guard: a hit on a target that can still react may be turned into a
        // guaranteed full-damage guard by the target type.
        if (!(sub->mFlags & 0x8) && (move->mFlags[0].flags & 1)) {
            s32 threshold = 100;
            if ((int)arg2->getFamily() == 1) {
                if (arg2->isStatusActive(0x9) || arg2->isStatusActive(0xf) ||
                    arg2->isStatusActive(0x10)) {
                    threshold = 0;
                }
                if (!arg1->isStatusActive(0xea) && !arg1->isStatusActive(0xcf) &&
                    !arg1->isStatusActive(0xd0) && !(arg1->mActorFlags & 0x4000) &&
                    (s32)move->mRolls[1] < threshold) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= 0x80000041;
                    goto guarded;
                }
            } else if ((int)arg2->getFamily() == 2) {
                if (arg2->isStatusActive(0x9) || arg2->isStatusActive(0xf) ||
                    arg2->isStatusActive(0x10)) {
                    threshold = 0;
                }
                if (!(arg1->mActorFlags & 0x8000) && !arg1->isStatusActive(0xd0) &&
                    (s32)move->mRolls[1] < threshold) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= 0x80000041;
                    goto guarded;
                }
            } else if ((int)arg2->getFamily() == 0xa) {
                if ((arg1->mActorFlags & 0x4000) && !(arg1->mActorFlags & 0x8000) && (s32)move->mRolls[1] < 100) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= 0x80000041;
                    goto guarded;
                }
            }
        }
    } else if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_2 ||
               (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_6) {
        if (arg2->isStatusActive(0xf7) && arg2->isSameSide(arg1) == 0 &&
            (move->mFlags[0].flags & 1)) {
            arg2->findStatusEntry(0xf7);
            u32 f78 = move->mFlags[1].flags;
            if ((f78 & 0x200) || ((f78 & 0x400) && !(f78 & 0x800))) {
                move->mFlags[0].flags |= 0x80000080;
            }
        }
    }

    if (!(move->mFlags[0].flags & 1)) return;

    // Critical hit.
    {
        s32 crit = 0;
        if (hasStatus(arg2, 0x805) || hasStatus(arg2, 0x4) || hasStatus(arg2, 0x19) ||
            hasStatus(arg2, 0x1a) || hasStatus(arg2, 0x1b) || arg2->isStatusActive(0x9) ||
            arg2->isStatusActive(0xb) || arg2->isStatusActive(0xf) ||
            arg2->isStatusActive(0xf0) || arg2->isStatusActive(0xf1) ||
            arg2->isStatusActive(0xf8)) {
            crit = 1;
        }
        if (crit == 0 && (int)sub->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_1) crit = 1;
        if (crit == 0 && arg2->isStatusActive(0xeb) && !(move->mFlags[1].flags & 0x800)) crit = 2;
        if (crit == 0 && arg2->isStatusActive(0x10c) && !(move->mFlags[1].flags & 0x800)) crit = 2;
        if (crit == 0 && (arg1->mKindFlags & cf::CfObject::KIND_ENE) && (sub->mFlags & 0x80000000)) crit = 1;
        if (sub->mFlags & 0x8) crit = 1;
        if (crit == 0) {
            s32 thr;
            if (arg2->mKindFlags & cf::CfObject::KIND_PC) {
                thr = prm2->guardRate;
                s32 d = arg2->getLevel() - arg1->getLevel();
                if (d < -2 || d > 2) thr += d * 5;
            } else {
                thr = hitVal + prm2->guardRate;
            }
            if (thr < 0) {
                thr = 0;
            } else if (thr > 0x5f) {
                thr = 0x5f;
            }
            if ((s32)move->mRolls[2] % 100 < thr) crit = 2;
        }
        if (crit == 2) move->mFlags[0].flags |= 0x80000002;
    }
    return;

guarded:
    // Guard: full ratio, tagged with the next shared dispatch serial.
    move->mDamage = move->mBaseDamage * move->mDamageRate;
    if (arg2->isStatusActive(0x1)) move->mDamage = 0.0f;
    move->mFlags[1].flags |= 0x40000020;
    move->mSerial = mVision.unk26234;
    mVision.unk26234++;
}

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names kept verbatim)
// ---------------------------------------------------------------------------

// (Former VFn* manual-slot typedefs removed: slots 0x224/0x20C/0x328/0x2A4/
// 0x108/0xE0/0x290/0x308/0x158/0x12C/0x2BC/0x30/0x54/0x5C are
// CActorParam Func100/94/165/132/29/19/127/157/49/38/138,
// CObjectState Func11 and CBattleState Func20/22; call sites use the real
// virtuals directly.)

// (Former d_vf290/d_vfAC manual-dispatch helpers removed: slot 0x290 is
// CActorParam::getStatusTable and slot 0xAC on the +0x3E9C
// move sub-object is CfObject::getPosVector; call sites use
// the real virtuals directly.)

// ---------------------------------------------------------------------------
// func_800DCB54
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names kept verbatim)
// ---------------------------------------------------------------------------

// Static tables decoded from retail .data (see notes for full listing).

void cf::CBattleManager::func_800DCB54(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    // ----------------------------------------------------------
    // 0x5150 prologue / early guards
    // ----------------------------------------------------------
    cf::CAttackParam* sub;
    s32 roll;

    if (target == 0) return;                        // 0x5154 cmpwi r5,0

    // 0x51C0: load tag, init ratios (58/54/5C/60/64), then bit0 gate
    {
        u32 tag = move->mFlags[0].flags;
        f32 zero = 0.0f;
        f32 one = 1.0f;
        move->mDamageRate = one;                       // 0x51D0
        move->mBaseDamage = one;                       // 0x51D4
        move->mDamage = zero;                      // 0x51D8
        move->mAddedDamage = zero;                      // 0x51DC
        move->unk64 = zero;                      // 0x51E0
        if (!(tag & 0x1)) return;                   // 0x51CC/0x51E4
    }

    // 0x51E8: grab params (sub loaded before first vcall -- retail r21)
    sub = move->mArts;
    cf::CActorStats* atkParam =
        attacker->getCurrentStats();
    cf::CActorStats* tgtParam =
        target->getCurrentStats();
    {
        cf::CActorStats* res20C = target->getTableStats();

        // 0x5230: type gate -- only 1 and 5 take the main block (lhz + signed cmpi)
        if ((s32)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
            (s32)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
        // MAIN BLOCK (types 1/5), 0x800DD730
        // ================================================================
        f32 baseRate;
        f32 rateGap;
        {
            baseRate = (f32)res20C->elemPhx / 100.0f;
            rateGap = (f32)tgtParam->elemPhx / 100.0f;
            rateGap -= baseRate;
        }
        s32 atkValue = atkParam->atkPhy;
        s32 tgtValue = tgtParam->armPhy;
        // --- hit-flag conditional zero of f26 (0x800DD78C) ---
        // Reload field_74 after float convert (retail lwz after fdivs).
        {
            u32 tag = move->mFlags[0].flags;
            // Retail: field_74 bits 6/5/7 gate hf bits 0x2/0x4/0x1 (rlwinm 30/29/31).
            if (tag & 0x2000000) {
                u16 hf = *target->getElemTolDir();
                if (!(hf & 0x2)) baseRate = 0.0f;
            } else if (tag & 0x4000000) {
                u16 hf = *target->getElemTolDir();
                if (!(hf & 0x4)) baseRate = 0.0f;
            } else if (tag & 0x1000000) {
                u16 hf = *target->getElemTolDir();
                if (!(hf & 0x1)) baseRate = 0.0f;
            }
        }
        rateGap += baseRate;                                     // 0x800DD804

        // 0x800DD80C: sub->unk78 bit24 (0x80) -> average r25
        if (sub->mFlags & 0x80) {
            atkValue = (atkValue + atkParam->agi) / 2;
        }

        // --- clamp [-1.0, 0.9] ---
        if (rateGap < -1.0f) rateGap = -1.0f;
        else if (rateGap > 0.9f) rateGap = 0.9f;

        // --- zero ratio under data-map flags ---
        // Retail: li r26,0 then f28=(f32)r26 via xoris/fsubs (not lfs 0.0).
        if (target->isStatusActive(0x13)) {
            tgtValue = 0;
            rateGap = (f32)tgtValue;
        }
        if (attacker->isKind(cf::CfObject::KIND_ENE) &&
            (move->mFlags[1].flags & 0x800)) {
            tgtValue = 0;
            rateGap = (f32)tgtValue;
        }

        // --- hit quality flags (0x800DD8B8) ---
        // Literal-first compares -> retail fcmpo operand order (f0,f28).
        if (0.0f < rateGap && rateGap < 0.5f) {
            move->mFlags[0].flags |= 0x80100000;
        } else if (0.5f <= rateGap && rateGap < 1.0f) {
            move->mFlags[0].flags |= 0x80200000;
        }

        // --- guard path: move->mFlagsArray[1].flags bit21 (0x200) ---
        if (move->mFlags[1].flags & 0x200) {
            s32 rangeValue = sub->getRate(0);
            if (attacker->isKind(cf::CfObject::KIND_PC)) {
                // Dual fctiwz spills (retail sp+168/176): keep both floats live.
                atkValue += atkParam->dmgLow;
                atkValue += (s32)move->mRolls[4] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
            } else {
                f32 rate = (s32)move->mRolls[4] % 21 + 90;
                rangeValue *= rate / 100.0f;
            }
            s32 diff = atkValue - tgtValue;
            move->mBaseDamage = (f32)diff * (f32)rangeValue / 100.0f;

            if (attacker->isStatusActive(0xC8)) {
                attacker->findStatusEntry(0xC8);       // presence (retail always fetches)
                move->mBaseDamage *= 0.5f;
            }
            if (move->mBaseDamage < 1.0f)
                move->mBaseDamage = 1.0f;
            move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;
        } else if (move->mFlags[1].flags & 0xC00) {
            // --- non-guard: move->mFlagsArray[1].flags bits 20-21 (0xC00) ---
            // 0x800DDAB0: same r25 variance as above
            if (attacker->isKind(cf::CfObject::KIND_PC)) {
                atkValue += atkParam->dmgLow;
                atkValue += (s32)move->mRolls[4] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
            }
            // three sub-vtable calls; lo/hi stay live across call3 (retail r18/r19)
            s32 lo = sub->getRate(0);
            s32 hi = sub->getRate(1);
            roll = move->mRolls[4];
            s32 base = sub->getRate(0);
            s32 picked = base + roll % (hi - lo + 1);
            s32 diff = atkValue - tgtValue;
            move->mBaseDamage = (f32)diff * (f32)picked / 100.0f;

            // 0x800DDBF0: clamp + apply ratio
            if (move->mBaseDamage < 1.0f)
                move->mBaseDamage = 1.0f;
            move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;

            // 0x800DDC10: 0x93 -> field_58 += 0.5 ; 0xC0 -> += val/10 - 1
            if (attacker->isStatusActive(0x93)) {
                move->mDamageRate += 0.5f;
            }
            if (attacker->isStatusActive(0xC0)) {
                cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xC0);
                move->mDamageRate +=
                    (f32)(s32)(u32)entry->mValue / 10.0f - 1.0f;
            }
            // MAIN: no 0x4E/0x55/0x56 status block (ALT-only at 0x800DEF20).
        }

        // ================================================================
        // MAIN-BLOCK TAIL (0x800DDC80): combo / level-diff / vf0x308
        // ================================================================
        // --- 0x800DDC80: target vf0x2A4 (combo) checks ---
        {
            cf::CActorMove* p = target->getSelectedMove();
            if (p->mFlags[1].flags & 0x400) {
                // MAIN: bonus applies when combo target type != 1
                if ((target->hasActorStatus(0x806) != 0 || (target->trailer.entry.flags & 0x20)) &&
                    target->getSelectedMove()->mArts != nullptr &&
                    (s32)target->getSelectedMove()->mArts->mAtkType != cf::CAttackParam::ARTS_ATK_TYPE_1 &&
                    target->getSelectedMove()->mArts->getArtsType() != 1) {
                    move->mDamageRate += 0.5f;                 // 0x800DDD48
                }
            }
        }

        // --- 0x800DDD58: level-difference multiplier (main thresholds) ---
        {
            s32 tl = (s32)(target)->getLevel();
            s32 al = (s32)(attacker)->getLevel();
            s32 diff = tl - al;
            if (diff >= -2) {
                if (diff >= 6) move->mBaseDamage *= 0.5f;
                else if (diff >= 3) move->mBaseDamage *= 0.75f;
            } else {
                if (diff < -9) move->mBaseDamage *= 2.0f;
                else if (diff < -5) move->mBaseDamage *= 1.5f;
                else move->mBaseDamage *= 1.25f;
            }
        }

        // --- 0x800DDE18: field_74 bit15 (0x4000) -> vf0x308 table ---
        // Retail: u32-copy 5 words to stack, vcall, lfsx from the copy.
        if (move->mFlags[0].flags & 0x4000) {
            move->mDamageRate += getStatusCountRate(attacker);
        }

        // --- 0x800DDE7C: art-type dispatch (guard: !data 0x13) ---
        if (!target->isStatusActive(0x13)) {
            if (resistCheck(tgtParam, 2, sub->mElem, 200)) {
                move->mFlags[0].flags |= 0x80000800;
                move->mBaseDamage *= -1.0f;
            } else if (resistCheck(tgtParam, 0, sub->mElem, 100)) {
                move->mBaseDamage *= 0.5f;
            } else if (weakCheck(tgtParam, sub->mElem)) {
                move->mDamageRate += 0.25f;
            }
        }
        // ================================================================
        // 0x800DE590 (post-dispatch, shared): position-diff, 0xCE reaction,
        // crit block.
        // ================================================================
        // --- 0x800DE590: attacker/target chain-pos diff -> field_58 ---
        if (target->mActorFlags & 0x20000) {
            f32 ty = target->getPosVector()->y;
            f32 d = __fabs(attacker->getPosVector()->y - ty);
            if (d >= 10.0f) move->mDamageRate += 2.0f;         // 0x800DE5E8
        }

        // --- 0x800DE5F8: 0xCE reaction block ---
        if (target->isStatusActive(0xCE)) {
            if (move->mFlags[1].flags & 0x800) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->findTopStatusEntry(0xCE);
                if ((s32)(u32)entry->mValue >= sub->getArtsLevel()) {
                    move->mBaseDamage = 1.0f;
                    move->mFlags[0].flags |= 0x80002000;
                }
            }
        }

        // --- 0x800DE660: field_74 bit1 (0x2) -> direct ratio clamp, else crit ---
        if (move->mFlags[0].flags & 0x2) {
            // 0x800DE66C: field_54 *= (0.5 - (f32)targetParam->field_54)
            f32 rate = 0.5f;
            rate -= tgtParam->field_54;
            move->mBaseDamage *= rate;
        } else {
            // ================================================================
            // CRIT BLOCK (0x800DE698..0x800DE8DC) -- r20 accumulation
            // ================================================================
        s32 critRate = atkParam->critRate;
        if (attacker->isKind(cf::CfObject::KIND_PC)) {
            critRate += sCritRateByStatusCount[attacker->getTensionLevel()];
        }
        bool critBoost = false;
        if ((sub->mFlags & 0x4) &&
            (target->mActorFlags & 0x100)) {   // bit23 -> 0x100
            critBoost = true;
            critRate += 0x19;
        }
        if (sub->testFlag(0x10)) {
            critRate += attacker->getTp() / 2;
        }
        if (sub->mFlags & 0x2) {
            critRate = 100;
        }
        {
            cf::CActorParamStatusTable* st = attacker->getStatusTable();
            if (st != 0) {
                st = attacker->getStatusTable();
                if (st->TestBit(0x59) && (move->mFlags[1].flags & 0x2000000)) {
                    critRate = 100;
                }
                st = attacker->getStatusTable();
                if (st->TestBit(0x5A) && (move->mFlags[1].flags & 0x1000000)) {
                    critRate = 100;
                }
            }
        }
        if (target->isStatusActive(0xC2)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0xC2);
            critRate -= (s32)(u32)entry->mValue;
        }
        // 0x800DE804: signed (field_98 % 100) < r20 -> crit (mulhw), else skip
        if ((s32)move->mRolls[5] % 100 < critRate) {
            f32 critBonus = 0.25f;
            if (target->isStatusActive(0xF) ||
                target->isStatusActive(0x10)) {
                critBonus += 0.25f;                            // 0.5 total
            }
            if (critBoost) critBonus += 0.25f;
            if (attacker->getStatusTable() != nullptr) {
                s32 sv;
                if (attacker->getStatusTable()->GetSum(0x51, &sv)) {
                    critBonus += (f32)sv / 100.0f;
                }
            }
            move->mDamageRate += critBonus;
            move->mFlags[0].flags |= 0x80000100;
        }

        }
        } else {
            // ============================================================
            // ALT BLOCK (0x800DE8FC): same shape as main, uses +0x62 ranges,
            // r23+0x30 / r22+0x32 hit positions.
            // ============================================================
            f32 baseRate;
            f32 rateGap;
            {
                baseRate = (f32)res20C->elemEth / 100.0f;
                rateGap = (f32)tgtParam->elemEth / 100.0f;
                rateGap -= baseRate;
            }
            s32 atkValue = atkParam->atkEth;
            s32 tgtValue = tgtParam->armEth;

            // --- hit-flag conditional zero of f26 (0x800DE948) ---
            {
                u32 tag = move->mFlags[0].flags;
                if (tag & 0x2000000) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & 0x2)) baseRate = 0.0f;
                } else if (tag & 0x4000000) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & 0x4)) baseRate = 0.0f;
                } else if (tag & 0x1000000) {
                    u16 hf = *target->getElemTolDir();
                    if (!(hf & 0x1)) baseRate = 0.0f;
                }
            }
            rateGap += baseRate;                                 // 0x800DE9D0

            // --- clamp [-1.0, 0.9] ---
            if (rateGap < -1.0f) rateGap = -1.0f;
            else if (rateGap > 0.9f) rateGap = 0.9f;

            // --- zero ratio under data-map flags ---
            if (target->isStatusActive(0x13)) { // 0x800DE9F8
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }
            if (attacker->isKind(cf::CfObject::KIND_ENE) &&
                (move->mFlags[1].flags & 0x800)) {             // 0x800DEA24
                tgtValue = 0;
                rateGap = (f32)tgtValue;
            }

            // --- hit quality flags (0x800DEA64) ---
            if (0.0f < rateGap && rateGap < 0.5f) {
                move->mFlags[0].flags |= 0x80400000;
            } else if (0.5f <= rateGap && rateGap < 1.0f) {
                move->mFlags[0].flags |= 0x80800000;
            }

            // --- guard path: move->mFlagsArray[1].flags bit21 (0x200) ---
            if (move->mFlags[1].flags & 0x200) {
                // 0x800DEAC0: variance computation
                s32 rangeValue = sub->getRate(0);
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    atkValue += atkParam->dmgLow;
                    atkValue += (s32)move->mRolls[4] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
                } else {
                    // 0x800DEB60: (f94 % 21) + 90 over 100
                    f32 rate = (s32)move->mRolls[4] % 21 + 90;
                    rangeValue *= rate / 100.0f;
                }
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)rangeValue / 100.0f;

                if (attacker->isStatusActive(0xC8)) {
                    attacker->findStatusEntry(0xC8);
                    move->mBaseDamage *= 0.5f;
                }
                if (move->mBaseDamage < 1.0f) move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;
            } else if (move->mFlags[1].flags & 0xC00) {
                // --- non-guard: move->mFlagsArray[1].flags bits 20-21 (0xC00) ---
                // 0x800DEC58: same r25 variance as above
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    atkValue += atkParam->dmgLow;
                    atkValue += (s32)move->mRolls[4] % (s32)(atkParam->dmgHi - atkParam->dmgLow + 1.0f);
                }
                // three sub-vtable calls; lo/hi stay live across call3 (retail r18/r19)
                s32 lo = sub->getRate(0);
                s32 hi = sub->getRate(1);
                roll = move->mRolls[4];
                s32 base = sub->getRate(0);
                s32 picked = base + roll % (hi - lo + 1);
                s32 diff = atkValue - tgtValue;
                move->mBaseDamage = (f32)diff * (f32)picked / 100.0f;

                // --- 0x800DED98: vf0xE0-based half-damage selection ---
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    f32 f26b = 1.0f;
                    s32 etype = (s32)(target)->getFamily();
                    if (etype == 1) {
                        if (attacker->mDataIndex != 1 && attacker->mDataIndex != 8 &&
                            !attacker->isStatusActive(0xCF) &&
                            !attacker->isStatusActive(0xD0) &&
                            !(attacker->mActorFlags & 0x4000)) {
                            f26b = 0.5f;
                        }
                    } else {
                        s32 etype2 = (s32)(target)->getFamily();
                        if (etype2 == 2) {
                            if (attacker->mDataIndex != 8 &&
                                !attacker->isStatusActive(0xD0) &&
                                !(attacker->mActorFlags & 0x8000)) {
                                f26b = 0.5f;
                            }
                        }
                    }
                    move->mBaseDamage *= f26b;                 // 0x800DEE70
                }

                // --- 0x800DEE7C: 0x10A bonus ---
                if ((move->mFlags[1].flags & 0x800) &&
                    attacker->isStatusActive(0x10A)) {
                    move->mDamageRate += 1.0f;
                }

                // 0x800DEEAC: clamp + apply ratio
                if (move->mBaseDamage < 1.0f) move->mBaseDamage = 1.0f;
                move->mBaseDamage = move->mBaseDamage - move->mBaseDamage * rateGap;

                // 0x800DEEC4: 0xC0 skill -> field_58 += val/10 - 1
                if (attacker->isStatusActive(0xC0)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xC0);
                    move->mDamageRate +=
                        (f32)(s32)(u32)entry->mValue / 10.0f - 1.0f;
                }
                // ALT only (0x800DEF20): attacker status 0x4E / 0x55 / 0x56
                {
                    cf::CActorParamStatusTable* st = attacker->getStatusTable();
                    if (st != 0) {
                        s32 sv;
                        st = attacker->getStatusTable();
                        if (st->GetSum(0x4E, &sv)) {
                            move->mDamageRate += (f32)sv / 100.0f;
                        }
                        if ((int)sub->mElem == 6) {
                            st = attacker->getStatusTable();
                            if (st->GetSum(0x55, &sv)) {
                                move->mDamageRate += (f32)sv / 100.0f;
                            }
                        }
                        if ((int)sub->mElem == 8) {
                            st = attacker->getStatusTable();
                            if (st->GetSum(0x56, &sv)) {
                                move->mDamageRate += (f32)sv / 100.0f;
                            }
                        }
                    }
                }
            }
            // ============================================================
            // ALT-BLOCK TAIL (0x800DF050): combo / level-diff / vf0x308
            // ============================================================
            // --- 0x800DF050: target vf0x2A4 (combo) checks ---
            {
                cf::CActorMove* p = target->getSelectedMove();
                if (p->mFlags[1].flags & 0x400) {
                    // ALT: bonus applies when combo target type == 1
                    if ((target->hasActorStatus(0x806) != 0 || (target->trailer.entry.flags & 0x20)) &&
                        target->getSelectedMove()->mArts != nullptr &&
                        (s32)target->getSelectedMove()->mArts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 &&
                        target->getSelectedMove()->mArts->getArtsType() != 1) {
                        move->mDamageRate += 0.5f;             // 0x800DF11C
                    }
                }
            }

            // --- 0x800DF128: level-difference multiplier (alt thresholds) ---
            {
                s32 tl = (s32)(target)->getLevel();
                s32 al = (s32)(attacker)->getLevel();
                s32 diff = tl - al;
                if (diff >= 7) move->mBaseDamage *= 0.5f;
                else if (diff >= 4) move->mBaseDamage *= 0.75f;
                else if (diff <= -7) move->mBaseDamage *= 1.5f;
                else if (diff <= -4) move->mBaseDamage *= 1.25f;
            }

            // --- 0x800DF1C4: field_74 bit15 (0x4000) -> vf0x308 table ---
            if (move->mFlags[0].flags & 0x4000) {
                move->mDamageRate += getStatusCountRate(attacker);
            }

            // --- 0x800DF228: art-type dispatch (guard: !data 0x13) ---
            if (!target->isStatusActive(0x13)) {
                if (resistCheck(tgtParam, 2, sub->mElem, 200)) {
                    move->mFlags[0].flags |= 0x80000800;
                    move->mBaseDamage *= -1.0f;
                } else if (resistCheck(tgtParam, 0, sub->mElem, 100)) {
                    move->mBaseDamage *= 0.5f;
                } else if (weakCheck(tgtParam, sub->mElem)) {
                    move->mDamageRate += 0.25f;
                }
            }
            // Only for ether arts (0x800DF93C): the attacker's status 0x4E raises element 6.
            if ((int)sub->mElem == 6) {
                if (attacker->isStatusActive(0x4E)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0x4E);
                    move->mDamageRate += 0.01f * (f32)(s32)(u32)entry->mValue;
                }
            }
            // ================================================================
            // ALT post-dispatch (0x800DF990): pos-diff, 0xCE, crit.
            // ================================================================
            if (target->mActorFlags & 0x20000) {
                f32 ty = target->getPosVector()->y;
                f32 d = __fabs(attacker->getPosVector()->y - ty);
                if (d >= 10.0f) move->mDamageRate += 2.0f;
            }

            if (target->isStatusActive(0xCE)) {
                if (move->mFlags[1].flags & 0x800) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->findTopStatusEntry(0xCE);
                    if ((s32)(u32)entry->mValue >= sub->getArtsLevel()) {
                        move->mBaseDamage = 1.0f;
                        move->mFlags[0].flags |= 0x80002000;
                    }
                }
            }

            // ALT: field_74 bit3 (0x8) skips crit entirely (no field_54 clamp).
            if (!move->testFlag(cf::CActorMove::FLAG_BIT_3)) {
                // CRIT BLOCK ALT -- base atkParam->unk3A (not field_38)
                s32 critRate = atkParam->unk3A;
                if (attacker->isKind(cf::CfObject::KIND_PC)) {
                    critRate += sCritRateByStatusCount[attacker->getTensionLevel()];
                }
                bool critBoost = false;
                if ((sub->mFlags & 0x4) &&
                    (target->mActorFlags & 0x100)) {
                    critBoost = true;
                    critRate += 0x19;
                }
                if (sub->testFlag(0x10)) {
                    critRate += attacker->getTp() / 2;
                }
                if (sub->mFlags & 0x2) {
                    critRate = 100;
                }
                // ALT crit: no 0x59/0x5A status checks (MAIN-only).
                if (target->isStatusActive(0xC2)) {
                    cf::CBattleStateEntry* entry = target->findStatusEntry(0xC2);
                    critRate -= (s32)(u32)entry->mValue;
                }
                // ALT gate: rem < r20 OR (rem >= r20 && has 0x10) -> crit
                s32 rem = (s32)move->mRolls[5] % 100;
                if (rem < critRate || target->isStatusActive(0x10)) {
                    f32 critBonus = 0.25f;
                    if (target->isStatusActive(0xF) ||
                        target->isStatusActive(0x10)) {
                        critBonus += 0.25f;
                    }
                    if (critBoost) critBonus += 0.25f;
                    if (attacker->getStatusTable() != nullptr) {
                        s32 sv;
                        if (attacker->getStatusTable()->GetSum(0x51, &sv)) {
                            critBonus += (f32)sv / 100.0f;
                        }
                    }
                    move->mDamageRate += critBonus;
                    move->mFlags[0].flags |= 0x80000100;
                }
            }


        dispatch_alt_done:;
        }
    }

post_dispatch:;
    // pos/CE/crit duplicated at end of MAIN (main_post) and ALT (alt_post);
    // retail emits both copies rather than a shared fallthrough.

    // ================================================================
    // 0x800DFC5C: 0xF/0x83 and 0x10/0x84 data-map pairs
    // ================================================================
    if (target->isStatusActive(0xF)) {
        if (attacker->isStatusActive(0x83)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(0x83);
            move->mDamageRate +=
                (f32)(s32)(u32)entry->mValue / 100.0f;
        }
    }
    if (target->isStatusActive(0x10)) {
        if (attacker->isStatusActive(0x84)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(0x84);
            move->mDamageRate +=
                (f32)(s32)(u32)entry->mValue / 100.0f;
        }
    }

    // ================================================================
    // 0x800DFD1C: field_74 bit25 (0x2000000) -- bonus vs targets outside the battle list
    // ================================================================
    if (move->mFlags[0].flags & 0x2000000) {
        // Retail: lis r5,2048 -> 0x08000000; plain cmpi (no bool ok).
        if (attacker->hasActorStatus(0x08000000) != 0) {
            if (!isBattleActor(target)) {
                move->mDamageRate += 1.0;                  // f64 1.0 -> fadd
                move->mFlags[1].flags |= 0x40000002;
            }
        }
        if (attacker->isStatusActive(0xB2)) {
            cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xB2);
            move->mDamageRate +=
                (f32)(s32)(u32)entry->mValue / 100.0f;
        }
    }

    // ================================================================
    // 0x800DFE08: member check 0x08000000 + attacker skill values
    // ================================================================
    {
        if (attacker->hasActorStatus(0x08000000) != 0) {
            if (attacker->isStatusActive(0xB1)) {
                cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xB1);
                move->mDamageRate +=
                    (f32)(s32)(u32)entry->mValue / 100.0f;
            }
            {
                cf::CActorParamStatusTable* st = attacker->getStatusTable();
                if (st != 0) {
                    s32 sv;
                    st = attacker->getStatusTable();
                    if (st->GetSum(0x52, &sv)) {
                        move->mDamageRate += (f32)sv / 100.0f;
                    }
                }
            }
        }
        {
            // Separate null gate for 0x53 (retail 0x800DFEF8) -- not shared with 0x52.
            cf::CActorParamStatusTable* st = attacker->getStatusTable();
            if (st != 0) {
                s32 sv;
                st = attacker->getStatusTable();
                if (st->GetSum(0x53, &sv) &&
                    attacker->mHeldStatusId != 0 &&
                    (s32)(target)->getFamily() == 9) {
                    move->mDamageRate += (f32)sv / 100.0f;
                }
            }
        }
        if (attacker->isKind(cf::CfObject::KIND_PC) &&
            (attacker->mDataIndex) == 5 &&
            (move->mFlags[1].flags & 0x400)) {
            f32 artsGauge = attacker->getTp();
            move->mDamageRate += artsGauge / 150.0f;
        }
        if (target->isStatusActive(0x9)) {
            move->mDamageRate += 0.5f;
            if (attacker->getStatusTable() != nullptr) {
                s32 sv;
                if (attacker->getStatusTable()->GetSum(0x58, &sv)) {
                    move->mDamageRate += (f32)sv / 100.0f;
                }
            }
            move->mFlags[0].flags |= 0x80000100;
        }
    }

    // ================================================================
    // 0x800E0090: sub->unk48 == 0x108 -- count active skill entries
    // ================================================================
    if ((s32)sub->mStType == 0x108) {
        s32 count = 0;
        for (f32 i = 0.0f; i < 32.0f; i += 1.0f) {
            if (target->getDebuffEntry((s32)i)->mId != 0) count++;
        }
        move->mDamageRate += (f32)count;
    }

    // ================================================================
    // 0x800E010C: 0x10C / 0xFD penalty
    // ================================================================
    if (attacker->isStatusActive(0x10C) ||
        attacker->isStatusActive(0xFD)) {
        move->mDamageRate -= 0.25f;
    }

    // ================================================================
    // 0x800E0144: target vf0x290 damage-resist skills
    // ================================================================
    // Retail calls getStatusTable once for the null check, then again per
    // query (CSE would drop a bcctrl -- force the reload like siblings).
    {
        cf::CActorParamStatusTable* st = target->getStatusTable();
        if (st != 0) {
            s32 sv;
            if (move->mFlags[1].flags & 0x400) {
                st = target->getStatusTable();
                if (st->GetSum(0x4E, &sv) && (int)sub->mElem == 6) {
                    move->mDamageRate += (f32)sv / 100.0f;
                }
                st = target->getStatusTable();
                if (st->GetSum(0x4E, &sv) && (int)sub->mElem == 8) {
                    move->mDamageRate += (f32)sv / 100.0f;
                }
            }
            if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
                (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
                st = target->getStatusTable();
                if (st->GetSum(0x4F, &sv)) {
                    move->mDamageRate *= 1.0f - (f32)sv / 100.0f;
                }
            } else {
                st = target->getStatusTable();
                if (st->GetSum(0x50, &sv)) {
                    move->mDamageRate *= 1.0f - (f32)sv / 100.0f;
                }
                st = target->getStatusTable();
                if (st->GetSum(0x54, &sv) && sub->mRangeType != cf::CAttackParam::ARTS_RANGE_TYPE_NORMAL) {
                    move->mDamageRate *= 1.0f - (f32)sv / 100.0f;
                }
            }
        }
    }

    // ================================================================
    // 0x800E0364: chain membership -> chain gauge bonus ; event dispatch
    // ================================================================
    if (mChain.HasMemberEntry(attacker)) {
        f32 gauge = mChain.mChainCombo.mGauge.mVal0;
        move->mDamageRate += gauge;
    }
    emitBattleEvents(attacker, target, move);        // 0x800E0388

    // ================================================================
    // 0x800E039C: field_5C clamp
    // ================================================================
    if (target->isStatusActive(0x1)) {
        move->mDamage = 0.0f;
    } else if (!(move->mFlags[0].flags & 0x8000) && move->mDamage < 1.0f) {
        move->mDamage = 1.0f;
    }

    // ================================================================
    // 0x800E03DC: field_68 rounding block (f64 0.5/-0.5 rounding)
    // ================================================================
    if (!(move->mFlags[0].flags & 0x80)) {
        if (!(move->mFlags[0].flags & 0x8000) || roundedMoveDamage(move) > 0) {
            move->mTargetHp -= (f32)roundedMoveDamage(move);
        }
    }

    // ================================================================
    // 0x800E04B8: status blocks 0x92 / 0xFC / 0x100 (dot/counter)
    // ================================================================
    if (!(move->mFlags[1].flags & 0x1000) &&
        target->isDead() == 0 &&
        move->mDamage > 0.0f) {
        // ---- 0x92 counter block (0x800E04F0) ----
        if (target->isStatusActive(0x92)) {
            s32 extra = 0;
            if (target->isStatusActive(0xA1)) {
                cf::CBattleStateEntry* e = target->findStatusEntry(0xA1);
                extra = (s32)(u32)e->mValue;
            }
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x92);
            if (entry != 0 && move->mTargetHp <= 0.0f) {
                s32 procRate = (s32)(u32)entry->mValue;
                if (entry->mSource == 0x2000) procRate += extra;
                if ((s32)move->mRolls[9] % 100 < procRate) {
                    move->mFlags[0].flags |= 0xA0000000;
                    move->mTargetHp = 1.0f;
                }
            }
        }
        // ---- 0xFC block (0x800E05B0) ----
        if (!(move->mFlags[1].flags & 0x2000) &&
            target->isStatusActive(0xFC)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0xFC);
            if (entry != 0 && move->mTargetHp <= 0.0f) {
                move->mFlags[1].flags |= 0x40002000;
                f32 dmgScale = target->getMaxHp();
                move->mTargetHp = 0.01f * ((f32)(s32)(u32)entry->mValue * dmgScale);
            }
        }
        // ---- 0x100 block (0x800E064C) ----
        if (!(move->mFlags[1].flags & 0x2000) &&
            target->isStatusActive(0x100)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x100);
            if (entry != 0 && move->mTargetHp <= 0.0f) {
                move->mFlags[1].flags |= 0x40002000;
                f32 dmgScale = target->getMaxHp();
                move->mTargetHp = 0.01f * ((f32)(s32)(u32)entry->mValue * dmgScale);
            }
        }
    }

    // ================================================================
    // 0x800E06D8: status blocks 0x36 / 0x37 / 0x11E (dot ticks)
    // ================================================================
    if (!(move->mFlags[1].flags & 0x1000) &&
        target->isDead() == 0) {
        // ---- 0x36 block (0x800E070C) ----
        if (!(move->mFlags[1].flags & 0x4000) &&
            target->isStatusActive(0x36)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x36);
            if (entry != 0 && move->mTargetHp > 0.0f) {
                s32 v = (s32)(u32)entry->mValue;
                v *= calcBattleDamage(0, target, 0);
                move->mTargetHp += (f32)v;
                if (entry->mValue2 > 0) {
                    if (move->mHitsLeft == 0) {
                        move->mHitsLeft = entry->mValue2;
                    }
                    move->mHitsLeft -= 1;
                    if (move->mHitsLeft <= 0) {
                        move->mHitsLeft = 0;
                        move->mFlags[1].flags |= 0x40004000;
                    }
                }
            }
        }
        // ---- 0x37 block (0x800E07E4) ----
        if (target->isStatusActive(0x37)) {
            s32 extra = 0;
            if (target->isStatusActive(0xA1)) {
                cf::CBattleStateEntry* e = target->findStatusEntry(0xA1);
                extra = (s32)(u32)e->mValue;
            }
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x37);
            if (entry != 0 && move->mTargetHp > 0.0f) {
                s32 procRate = entry->mRate;
                if (entry->mSource == 0x2000) procRate += extra;
                if ((s32)move->mRolls[9] % 100 < procRate) {
                    s32 v = (s32)(u32)entry->mValue;
                    v *= calcBattleDamage(0, target, 0);
                    move->mTargetHp += (f32)v;
                }
            }
        }
        // ---- 0x11E block (0x800E08E4) ----
        if (!(move->mFlags[1].flags & 0x4000) &&
            target->isStatusActive(0x11E)) {
            cf::CBattleStateEntry* entry = target->findStatusEntry(0x11E);
            if (entry != 0 && move->mTargetHp > 0.0f) {
                f32 dmgScale = target->getMaxHp();
                s32 v = (s32)((f32)(s32)entry->mValue2 * dmgScale / 100.0f);
                v *= calcBattleDamage(0, target, 0);
                move->mTargetHp += (f32)v;
                if ((s32)(u32)entry->mValue > 0) {
                    if (move->mHitsLeft == 0) {
                        move->mHitsLeft = (s16)(u32)entry->mValue;
                    }
                    move->mHitsLeft -= 1;
                    if (move->mHitsLeft <= 0) {
                        move->mHitsLeft = 0;
                        move->mFlags[1].flags |= 0x40004000;
                    }
                }
            }
        }
    }

    // ================================================================
    // 0x800E09FC: field_68 <= 0 -> "dot expired" flag
    // ================================================================
    if (move->mTargetHp <= 0.0f) {
        move->mFlags[1].flags |= 0x40001000;
    }

    // ================================================================
    // 0x800E0A20: 0x106 block -- final rounded damage to field_6C
    // ================================================================
    if (target->isStatusActive(0x106)) {
        target->findStatusEntry(0x106);
        if (!(move->mFlags[1].flags & 0x800)) {
            if (move->mArts == nullptr) return;

            s32 rem = (s32)move->mRolls[11] % 100;
            f32 mult = 1.0f;
            s32 th[3] = { move->mArts->getArtsLevel() / 2 + 3, move->mArts->getArtsLevel() + 10, 100 };
            f32 rates[3] = { 8.0f, 4.0f, 2.0f };
            for (int i = 0; i < 3; i++) {
                if ((rem -= th[i]) < 0) {
                    mult = rates[i];
                    break;
                }
            }
            if (target->getStatusTable() != nullptr) {
                s32 sv;
                if (target->getStatusTable()->GetSum(0x5B, &sv)) {
                    mult *= 1.0f + (f32)sv / 100.0f;
                }
            }
            // rounded damage (0x800E0BA0..0x800E0CA0)
            f32 dmg = (f32)roundedMoveDamage(move);
            s32 rounded = (s32)(dmg + (dmg > 0.0f ? 0.5 : -0.5));
            move->mAttackerHp -= (f32)(s32)(rounded * mult + (rounded * mult > 0.0f ? 0.5 : -0.5));
        }
    }

    // ================================================================
    // 0x800E0CA4: guards before the art loop
    // ================================================================
    if (target->isStatusActive(0x10)) {
        if (!(target->mActorFlags & 0x40000)) return;  // bit13
        if (target->hasActorStatus(0x17) == 0) return;
    }
    if (target->isStatusActive(0x117)) return;
    if (move->mFlags[0].flags & 0x80) return;

    // ================================================================
    // 0x800E0D4C: art loop -- slots 0x40..0x67 (64 entries)
    // ================================================================
    for (int id = 0x40; id < 0x68; id++) {
        cf::CBattleStateEntry* entry = target->getEntryByIndex(id);
        int skillId = 0;
        switch (entry->mId) {
        case 0x6E: case 0x78:
            skillId = classifyBattleCommand(0x6E);
            break;
        case 0x6F: case 0x79:
            skillId = classifyBattleCommand(0x6F);
            break;
        case 0x70: case 0x7A:
            skillId = classifyBattleCommand(0x70);
            break;
        case 0x71: case 0x7B:
            skillId = classifyBattleCommand(0x71);
            break;
        }

        if (skillId != 0 && entry->mValue2 != 0 &&
            PSVECMag(ml::CVec3::difference(*attacker->getPosVector(), *target->getPosVector())) > (f32)entry->mValue2) {
            skillId = 0;
        }
        if (skillId == 0) continue;

        // attacker param + entry value (0x800E0E74)
        cf::CActorStats* atkP =
            attacker->getCurrentStats();
        s32 val = entry->mValue;
        // Unused in retail too: its int->float conversion still takes a conversion slot (slot parity of the formulas below).
        f32 baseVal = val;
        f32 rateMul = 1.0f;
        s32 sv;
        if (target->getStatusTable() != nullptr) {
            if (target->findStatusEntry(0x6F) != 0 ||
                target->findStatusEntry(0x79) != 0) {
                if (target->getStatusTable()->GetSum(0x5B, &sv)) {
                    val = (s32)((f32)val *
                                (1.0f + (f32)sv / 100.0f));
                }
            }
        }
        // 0x800E0F3C: 0x8D / vf0x290 0x57 reductions
        if (attacker->isStatusActive(0x8D)) {
            cf::CBattleStateEntry* e = attacker->findStatusEntry(0x8D);
            rateMul -= 0.01f * (f32)(s32)(u32)e->mValue;
        }
        if (attacker->getStatusTable() != nullptr) {
            if (attacker->getStatusTable()->GetSum(0x57, &sv)) {
                rateMul -= 0.01f * (f32)sv;
            }
        }
        val *= rateMul;                                 // 0x800E0FD0
        if (val < 1) val = 0;
        if (attacker->isStatusActive(0x1)) val = 0;

        // skill dispatch (0x800E1014): plain-bit resist tests (>>n&1)
        if (resistTest(atkP, 2, skillId, 200)) {
            val -= val * 2;                             // 0x800E11A0 negate
        } else if (resistTest(atkP, 0, skillId, 100)) {
            val *= 0.5f;                                // 0x800E1344 halve
        }

        // 0x800E1358: apply
        if (val != 0) {
            move->mAttackerHp -= (f32)val;
        }
    }
    // 0x800E1388 epilogue: restore + blr (void return)
}

// emitBattleEvents (retail 0x800E13D0, 0x125C bytes): battle-event emission and
// move-state update shared by the move-type dispatchers. A target holding the
// 0xF7 reflect status sends the move back at the attacker; the arts condition
// (sub+0x66) gates the primary event (sub+0x67), then the secondary event
// (sub+0x48), the 0x33 barrier and the dot/proc-rate statuses are applied.
void cf::CBattleManager::emitBattleEvents(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) && target->isStatusActive(0xF7) &&
        target->isSameSide(attacker) == 0) {
        target->findStatusEntry(0xF7);
        if ((move->mFlags[1].flags & 0x200) ||
            ((move->mFlags[1].flags & 0x400) && !(move->mFlags[1].flags & 0x800))) {
            target = attacker;
            move->mFlags[0].flags |= 0x80000080;
        }
    }

    move->mAddedDamage = 0.0f;
    cf::CAttackParam* subObj = move->mArts;
    move->unk64 = 0.0f;
    attacker->getCurrentStats();
    target->getCurrentStats();

    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) || (subObj->mFlags & 0x800)) {
        s32 hit = 0;
        if (!(subObj->mFlags & 0x2000) || artsOwnerSlot(subObj) == attacker->getMoveIndex() + 1) {
            u8 kind = subObj->mSpCond;
            switch (kind) {
            case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_PARTY:
                if (attacker->mActorFlags & 0x8000) {
                    if ((int)target->getFamily() == 1 || (int)target->getFamily() == 2) hit = 1;
                } else {
                    if ((int)target->getFamily() == 1) hit = 1;
                }
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_MECHON:
                if ((int)target->getFamily() == 3) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_01:
                if (move->mFlags[0].flags & 0x01000000) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04:
                if (move->mFlags[0].flags & 0x04000000) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_02:
                if (move->mFlags[0].flags & 0x02000000) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_ATTACKER_STATUS_C1:
                if (attacker->isStatusActive(0xC1)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_DOWN:
                if (target->isStatusActive(0x10)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_TARGET_FAINT:
                if (target->isStatusActive(0x0F)) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_SELF_TARGET:
            {
                u32 selfId = attacker->mObjectId;
                u32 id = target->CObjectParam_getTargetId();
                if (id == selfId) hit = 1;
                break;
            }
            case cf::CAttackParam::ARTS_COND_TARGET_HP_BELOW_POWER:
                if (move->mDamage >= target->getHp()) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_NONE:
                if (subObj->mSpProc != cf::CAttackParam::ARTS_PROC_NONE) hit = 1;
                break;
            case cf::CAttackParam::ARTS_COND_WEATHER_1: case cf::CAttackParam::ARTS_COND_WEATHER_2:
            case cf::CAttackParam::ARTS_COND_WEATHER_3: case cf::CAttackParam::ARTS_COND_WEATHER_4:
            case cf::CAttackParam::ARTS_COND_WEATHER_5: case cf::CAttackParam::ARTS_COND_WEATHER_6:
            case cf::CAttackParam::ARTS_COND_WEATHER_7: case cf::CAttackParam::ARTS_COND_WEATHER_8:
            case cf::CAttackParam::ARTS_COND_WEATHER_9: case cf::CAttackParam::ARTS_COND_WEATHER_10:
            case cf::CAttackParam::ARTS_COND_WEATHER_11: case cf::CAttackParam::ARTS_COND_WEATHER_12:
            case cf::CAttackParam::ARTS_COND_WEATHER_13:
            {
                u16 weather = CfWeather_get();
                if (weather == kind - (cf::CAttackParam::ARTS_COND_WEATHER_1 - 1)) hit = 1;
                break;
            }
            case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04_PARTY:
                if (move->mFlags[0].flags & 0x04000000) {
                    if ((int)target->getFamily() == 1 || (int)target->getFamily() == 2) hit = 1;
                }
                break;
            case cf::CAttackParam::ARTS_COND_HIT_RATE_LOW:
                if (target->getHpRatio() < 0.15f) hit = 1;
                break;
            }

            if ((subObj->mFlags & 0x800) && findFreeBattleSlot(move) == 0) hit = 0;
            if (!(move->mFlags[0].flags & 0x10000000)) {
                move->mDamage = move->mBaseDamage * move->mDamageRate;
            }

            if (hit) {
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                switch (subObj->mSpProc) {
                case cf::CAttackParam::ARTS_PROC_POWER_MOD:
                    if (move->mFlags[1].flags & 0x10) break;
                    move->mDamageRate += (f32)(subObj->mSpVal1 - 1);
                    move->mDamage = move->mBaseDamage * move->mDamageRate;
                    if (attacker->getStatusTable() != 0 &&
                        attacker->getStatusTable()->TestBit(0x9C) &&
                        (int)subObj->mSpCond == cf::CAttackParam::ARTS_COND_MOVE_FLAG_02) {
                        move->mDamageRate += 1.0f;
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_DOWN:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0x10;
                    ev.mValue = 0;
                    ev.mTimeLeft = (f32)subObj->mSpVal1;
                    ev.mInterval = 0.0f;
                    if (subObj->mFlags & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_DOWN_OTHERS: {
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0x10;
                    ev.mValue = 3;
                    ev.mTimeLeft = 3.0f;
                    ev.mInterval = 0.0f;
                    CfEnumListHolder holder;
                    holder.get()->startEnumObjects(0x80000000, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* o = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                        if (o != target) {
                            emitBattleMoveEvents(attacker, o, &ev, move);
                        }
                    }
                    break;
                }
                case cf::CAttackParam::ARTS_PROC_DOWN_FIXED:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0x10;
                    ev.mValue = 3;
                    ev.mTimeLeft = 3.0f;
                    ev.mInterval = 0.0f;
                    emitBattleMoveEvents(attacker, target, &ev, move);
                    break;
                case cf::CAttackParam::ARTS_PROC_FAINT:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0x0F;
                    ev.mValue = 0;
                    ev.mTimeLeft = (f32)subObj->mSpVal1;
                    ev.mInterval = 0.0f;
                    if (subObj->mFlags & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_EVENT_DC:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = 0xDC;
                    ev.mValue = subObj->mSpVal1;
                    if (subObj->mFlags & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case cf::CAttackParam::ARTS_PROC_EVENT_DEFAULT:
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = (u32)subObj;
                    ev.mId = (s32)subObj->mSpVal1;
                    ev.mValue = subObj->mSpVal2;
                    ev.mTimeLeft = subObj->getStatusTime();
                    ev.mInterval = subObj->mStInterval;
                    if (subObj->mFlags & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                }
            }
        }
    }

    if (!(move->mFlags[0].flags & 0x10000000)) {
        move->mDamage = move->mBaseDamage * move->mDamageRate;
    }

    // Secondary event (sub+0x48).
    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) || (subObj->mFlags & 0x400)) {
        if (!(subObj->mFlags & 0x2000) || artsOwnerSlot(subObj) == attacker->getMoveIndex() + 1) {
            if (subObj->mStType != 0) {
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                ev.mGiverId = attacker->mObjectId;
                ev.mSourceKey = (u32)subObj;
                ev.mId = subObj->mStType;
                ev.mValue = subObj->getStatusValue();
                ev.mValue2 = subObj->mStVal2;
                ev.mTimeLeft = subObj->getStatusTime();
                ev.mInterval = subObj->mStInterval;
                if (subObj->mFlags & 0x400) {
                    emitBattleMoveEvents(attacker, attacker, &ev, move);
                } else {
                    emitBattleMoveEvents(attacker, target, &ev, move);
                }
            }
        }
    }

    // 0x33 barrier: absorbs damage up to the entry's capacity.
    if (move->getRoundedDamage() > 0) {
        if (!(move->mFlags[0].flags & 0x10000000) && target->isStatusActive(0xF7) &&
            target->isSameSide(attacker) == 0 &&
            ((move->mFlags[1].flags & 0x200) ||
             ((move->mFlags[1].flags & 0x400) && !(move->mFlags[1].flags & 0x800)))) {
            move->mFlags[0].flags |= 0x80000080;
        }
        u32 active = move->mFlags[0].flags & 0x8000;
        if ((active && (move->mFlags[1].flags & 0x8000)) ||
            (!active && !(move->mFlags[1].flags & 0x8000)) || active) {
            if (target->isStatusActive(0x33)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x33);
                if (entry != nullptr) {
                    if (move->mFlags[1].flags & 0x04000000) {
                        s16 cap = entry->mValue2;
                        if (cap > 0 && move->mAbsorbLeft != -1) {
                            if (move->mAbsorbLeft == 0) {
                                move->mAbsorbLeft = cap;
                            }
                            move->unk64 = move->getRoundedDamage();
                            move->mDamage -= move->mAbsorbLeft;
                            move->mFlags[0].flags |= 0x80008000;
                            if (move->getRoundedDamage() > 0) {
                                move->mFlags[1].flags |= 0x40008000;
                                move->mAbsorbLeft = -1;
                            } else {
                                move->mAbsorbLeft = -move->mDamage;
                            }
                        }
                    } else if (entry->mValue2 > 0) {
                        move->unk64 = move->getRoundedDamage();
                        move->mDamage -= entry->mValue2;
                        move->mFlags[0].flags |= 0x80008000;
                    }
                }
            }
        }
    }

    // Arts-type 3: HP damage plus the dot / proc-rate statuses.
    if ((int)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3 && move->getRoundedDamage() > 0) {
        if (!(move->mFlags[1].flags & 0x10)) {
            move->mTargetHp -= move->getRoundedDamage();
        }
        if (!(move->mFlags[1].flags & 0x1000) && target->isDead() == 0) {
            if (target->isStatusActive(0x92)) {
                s32 extra = 0;
                if (target->isStatusActive(0xA1)) {
                    extra = (target->findStatusEntry(0xA1))->mValue;
                }
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x92);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    s32 procRate = entry->mValue;
                    if (entry->mSource == 0x2000) procRate += extra;
                    if ((s32)move->mRolls[9] % 100 < procRate) {
                        move->mFlags[0].flags |= 0xA0000000;
                        move->mTargetHp = 1.0f;
                    }
                }
            }
            if (!(move->mFlags[1].flags & 0x2000) && target->isStatusActive(0xFC)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0xFC);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    move->mFlags[1].flags |= 0x40002000;
                    move->mTargetHp = 0.01f * ((f32)entry->mValue * target->getMaxHp());
                }
            }
            if (!(move->mFlags[1].flags & 0x2000) && target->isStatusActive(0x100)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x100);
                if (entry != nullptr && move->mTargetHp <= 0.0f) {
                    move->mFlags[1].flags |= 0x40002000;
                    move->mTargetHp = 0.01f * ((f32)entry->mValue * target->getMaxHp());
                }
            }
            if (!(move->mFlags[1].flags & 0x4000) && target->isStatusActive(0x36)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x36);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 v = entry->mValue;
                    v *= calcBattleDamage(0, target, 0);
                    move->mTargetHp += (f32)v;
                    if (entry->mValue2 > 0) {
                        if (move->mHitsLeft == 0) {
                            move->mHitsLeft = entry->mValue2;
                        }
                        if (--move->mHitsLeft <= 0) {
                            move->mHitsLeft = 0;
                            move->mFlags[1].flags |= 0x40004000;
                        }
                    }
                }
            }
            if (target->isStatusActive(0x37)) {
                s32 extra = 0;
                if (target->isStatusActive(0xA1)) {
                    extra = (target->findStatusEntry(0xA1))->mValue;
                }
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x37);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 procRate = entry->mRate;
                    if (entry->mSource == 0x2000) procRate += extra;
                    if ((s32)move->mRolls[9] % 100 < procRate) {
                        s32 v = entry->mValue;
                        v *= calcBattleDamage(0, target, 0);
                        move->mTargetHp += (f32)v;
                    }
                }
            }
            if (!(move->mFlags[1].flags & 0x4000) && target->isStatusActive(0x11E)) {
                cf::CBattleStateEntry* entry = target->findStatusEntry(0x11E);
                if (entry != nullptr && move->mTargetHp > 0.0f) {
                    s32 v = (s32)((f32)entry->mValue2 * target->getMaxHp() / 100.0f);
                    v *= calcBattleDamage(0, target, 0);
                    move->mTargetHp += (f32)v;
                    if (entry->mValue > 0) {
                        if (move->mHitsLeft == 0) {
                            move->mHitsLeft = entry->mValue;
                        }
                        if (--move->mHitsLeft <= 0) {
                            move->mHitsLeft = 0;
                            move->mFlags[1].flags |= 0x40004000;
                        }
                    }
                }
            }
        }
        if (move->mTargetHp <= 0.0f) {
            move->mFlags[1].flags |= 0x40001000;
        }
    }
}

void cf::CBattleManager::evalBattleTarget(cf::CfObjectActor* actor) {
    cf::CActorMove* src = actor->getMove();
    cf::CActorMove* dst = actor->getMoveSnapshot();

    // Both move blocks must name the same arts / attack param.
    if (!src->isSameMove(dst)) return;
    if (actor->mTarget[0] == 0) return;

    cf::CfObjectActor* action =
        MapFx_ResolveOwner(findObjectById((s32)src->mTargetId));
    cf::CAttackParam* targetPtr = src->mArts;
    cf::CActorMove copy(*src);

    if (action != nullptr && action->mTarget[0] != 0) {
        if ((action->mKindFlags & cf::CfObject::KIND_ENE) == 0 && (action->mKindFlags & cf::CfObject::KIND_PC) == 0) return;
        if (targetPtr == nullptr) return;

        // Broadcast path: target has the 0x8000 flag - poke every party
        // member's 0x118 hook.
        if (action->isDead() == 0 &&
            !cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) &&
            (targetPtr->mFlags & 0x8000)) {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x20, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CActorParam* o = (cf::CActorParam*)MapFx_ResolveOwner(
                    holder.get()->getObjectAt(i));
                o->setHp(0.0f);
            }
            return;
        }

        if (src->hasParticipant()) {
            int ok = 1;
            if ((actor->mKindFlags & cf::CfObject::KIND_PC) && actor->mDataIndex == 7 &&
                (src->mFlags[1].flags & 0x800) &&
                actor->getMoveIndex() != 1) {
                ok = 0;
            }
            if (ok) {
                mChain.RegisterCombo(actor);
                unk20C8.Tmr_CheckArts(actor);
            }
            SysWinBuff_EmptyStubB24(&mSuddenCommu.unk28, actor);
            CCharVoiceMan_HookBattleSlotVoice(actor, action);
            dispatchBattleMove(actor, action, src);
            if (action->mKindFlags & cf::CfObject::KIND_ENE) {
                static_cast<cf::CfObjectImplEne*>(action->mImpl)->scanTimelineCount();
            }
        }
    }

    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) {
        // Chain the move onto every other participant: each gets a copy of
        // the snapshot with the damage pack cleared, tagged with its own id
        // and linked back to the snapshot.
        for (int i = 0; i < 16; i++) {
            if (copy.mTargetIds[i] == 0) continue;
            cf::CfObjectActor* pl =
                MapFx_ResolveOwner(findObjectById((s32)copy.mTargetIds[i]));
            if (pl == nullptr || pl->isDead() != 0) {
                copy.mTargetIds[i] = 0;
                continue;
            }
            if (pl == action) continue;

            cf::CActorMove ws = copy;
            ws.mBaseDamage = 0.0f;
            ws.mDamageRate = 0.0f;
            ws.mDamage = 0.0f;
            ws.mAddedDamage = 0.0f;
            ws.unk64 = 0.0f;
            ws.unk7C = 0;
            ws.mFlags[0].flags = 0;
            ws.mFlags[1].flags &= ~0xFF;
            ws.mTargetId = pl->mObjectId;
            ws.mParent = &copy;
            ws.mFlags[1].flags |= 0x40000001;

            dispatchBattleAI(actor, pl, &ws);
            dispatchBattleMove(actor, pl, &ws);

            if (mActorList1.find(pl) == mActorList1.end() && (pl->mKindFlags & cf::CfObject::KIND_ENE) &&
                !(pl->mActorFlags & 0x08000000)) {
                registerBattleActor(pl);
            }
        }
    }

    // Status reset: clear status 0xC0 through the actor's status object when
    // the target is a type-1/2 object with the 0x400 move flag.
    if (actor->isStatusActive(0xC0)) {
        if (targetPtr != nullptr) {
            if ((u32)(targetPtr->mAtkType - cf::CAttackParam::ARTS_ATK_TYPE_1) <= 1) {
                if (src->mFlags[1].flags & 0x400) {
                    actor->clearStatusId(0xC0);
                }
            }
        }
    }

    // Player-actor special case: install an AI action slot for player 0.
    if (actor->mDataIndex == 5) {
        if (actor->mKindFlags & cf::CfObject::KIND_PC) {
            if (static_cast<cf::CfObjectMove*>(actor) == cf::CfGameManager::getPlayer(0)) {
                if (targetPtr != nullptr) {
                    if ((targetPtr->mFlags & 0x40000000) && (int)targetPtr->mStType == 9) {
                        cf::CAIActionSlot slot;
                        slot.mTargetId = actor->mObjectId;
                        slot.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_1;
                        slot.entry.b10 = 0x64;
                        slot.mArtsSlot = 0;
                        slot.mDelay = 5.0f;
                        slot.entry.flags = 0;
                        slot.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
                        actor->ringPrepend(&slot);
                    }
                }
            }
        }
    }

    if (actor->mKindFlags & cf::CfObject::KIND_PC) {
        if (((cf::CBattleManager*)(this))->CheckUnk84Flag(1)) {
            ((cf::CBattleManager*)(this))->CBattleMan_ClearStateMask(1);
        }
    }

    // Status-id gate: run testActorStatus against the actor's live status id.
    u32 sid = getStatusId(actor);
    if (testActorStatus(actor, &sid, 0x8000000)) {
        actor->mObjectState->clearStateFlags8(0x8000000);
    }

    if ((cf::CBattleManager::spInstance ? mVision.getActiveSub() : 0) != nullptr) {
        mVision.matchVisionModelCallback(actor, action);
    }

    // Re-run the dispatcher when the selected arts level exceeds the actor's.
    if (src->mTargetId != 0) {
        if ((s32)copy.mActionNo == (s32)src->mActionNo) {
            cf::CAttackParam* arts = src->mArts;
            actor->pushMove();    // result discarded in retail
            if (arts != nullptr) {
                s32 lv = arts->mDmgTime;
                s32 cur = actor->getMoveIndex();
                if (lv > cur) {
                    cf::CActorMove* src2 = actor->getMove();
                    dispatchBattleAI(actor, action, src2);
                }
            }
        }
    }
}
void cf::CBattleManager::CBattleMan_ClearStateMask(u32 mask) {
    unk84 &= ~mask;
}

// ---- dispatchBattleMove (0x800E307C) --------------------------------------------
// Move dispatcher for sub-object types 1..6: mirrors the move block onto the
// stack, routes to followUpBattleMove / updateBattleAction / processBattleMove, then applies
// status/event follow-ups keyed on the local copy's field_78 bits.
void cf::CBattleManager::dispatchBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    cf::CfObjectActor* giver = actor;       // the giver
    cf::CfObjectActor* victim = target;
    cf::CActorMove* moveArg = move;

    if (victim == nullptr) return;                              // 0x800E30A4

    if (!(moveArg->mFlags[1].flags & 0x10)) {               // 0x800E30A8
        dispatchBattleAI(actor, target, move);
    }

    cf::CAttackParam* sub = moveArg->mArts;                       // r31 (0x800E30B8)
    if (sub == nullptr) return;
    if (sub->mFlags & 0x8000) return;         // 0x800E30C4

    if (CheckUnk84Flag(0x10)) return;                           // 0x800E30D0
    giver->addTpForAttack(moveArg);                                          // 0x800E30F0

    cf::CActorMove local = *moveArg;  // 0x800E3108 copy

    switch (sub->mAtkType) {
    case cf::CAttackParam::ARTS_ATK_TYPE_1:
    case cf::CAttackParam::ARTS_ATK_TYPE_2:
        updateBattleAction(actor, target, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_3:
        processBattleMove(actor, target, move);
        break;
    case cf::CAttackParam::ARTS_ATK_TYPE_4:
    case cf::CAttackParam::ARTS_ATK_TYPE_5:
    case cf::CAttackParam::ARTS_ATK_TYPE_6:
        followUpBattleMove(actor, target, move);
        break;
    }


    if (local.mFlags[1].flags & 0x2) {                              // 0x800E32F4
        if ((u32)(giver)->getTensionLevel() == 0) {
            giver->setTensionLevel(2);
        }
    }

    if (local.mFlags[1].flags & 0xC00) {                            // 0x800E3334
        bool canCounter = false;
        if (sub != nullptr) {
            if (sub->mFlags & 0x80000000) {
                u16 id28 = sub->mArtsId;
                if ((id28 >= 0x2A && id28 <= 0x2C) || (id28 >= 0x3D && id28 <= 0x3E) || id28 == 1) {
                    canCounter = true;
                }
            }
        }
        if (!canCounter) {
            // 0x800E3394: 0x91 counter status event
            if (giver->isStatusActive(0x91)) {
                cf::CBattleStateEntry* entry = giver->findStatusEntry(0x91);
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                ev.mGiverId = giver->mObjectId;
                ev.mId = 0xD5;
                ev.mValue = entry->mValue;
                ev.mSource = 0x00008000;

                if (moveArg->mTargetId != 0) {
                    func_800EC918(giver, giver, &ev, moveArg);
                } else {
                    func_800EC918(giver, giver, &ev, &local);
                }
            }
        }
    }

    if (local.mFlags[1].flags & 0xC00) {                            // 0x800E342C
        if (giver->isStatusActive(0xC1)) {
            if ((sub->mFlags & 0x2000) &&
                (artsOwnerSlot(sub) != giver->getMoveIndex() + 1) &&

                (local.mFlags[0].flags & 1) && !(local.mFlags[0].flags & 0x2) &&
                !(local.mFlags[0].flags & 0x40)) {
                // guarded status -- leave the entry untouched
            } else {
                cf::CBattleStateEntry* entryC1 = (cf::CBattleStateEntry*)(giver)->findStatusEntry(0xC1);
                if (entryC1->mSourceKey != (u32)sub) {
                    giver->clearStatusId(0xC1);
                }
            }
        }
    }

    if (local.mFlags[1].flags & 0x800) {                            // 0x800E34C8
        if (victim->isStatusActive(0xCE)) {
            if (giver != victim) {                                // 0x800E34E8
                if (sub->mFlags & 0x2000) {
                    if (artsOwnerSlot(sub) != giver->getMoveIndex() + 1) return;
                }
                if ((local.mFlags[0].flags & 1) || (local.mFlags[1].flags & 0x100)) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)(victim)->findTopStatusEntry(0xCE);
                    if (entry->mMoveSerial != local.mSerial) {      // 0x800E3548
                        victim->removeStatusEntry(entry);
                    }
                }
            }
        }
    }
}

// ============================================================================
// Main candidate
// ============================================================================
void cf::CBattleManager::updateBattleAction(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorMove* move) {
    s32 appliedDamage;
    cf::CAttackParam* sub = move->mArts;
    cf::CActorMove localMove;

    if (target == nullptr) return;

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
        if (target->isDead() != 0) return;
        if (target->isStatusActive(0xF8)) return;
    }
    if (target->mActorFlags & 0x08000000) return;
    if (attacker->mTarget[0] == nullptr || target->mTarget[0] == nullptr) return;

    // Guard status 0xCE: a hit at or above the arts' flag byte is fully blocked.
    if (target->isStatusActive(0xCE) &&
        (move->mFlags[1].flags & 0x800) && !(move->mFlags[0].flags & 0x2000)) {
        cf::CBattleStateEntry* guard = (cf::CBattleStateEntry*)target->findTopStatusEntry(0xCE);
        if (guard->mValue >= sub->getArtsLevel()) {
            move->mBaseDamage = 1.0f;
            move->mDamage = 1.0f;
            move->mFlags[0].flags = (move->mFlags[0].flags | 0x80002000) & ~0x30000;
        }
    }

    // Status 0xEB halves type-1/5 arts damage.
    if (target->isStatusActive(0xEB) && !(move->mFlags[0].flags & 0x2)) {
        if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 ||
            (int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_5) {
            move->mFlags[0].flags &= ~0x30000;
            if (!move->testFlag1(0x800)) {
                move->mFlags[0].flags |= 0x80000002;
                move->mBaseDamage *= 0.5f;
                move->mDamage = move->mBaseDamage * move->mDamageRate;
            }
        }
    }

    if (move->testFlag(cf::CActorMove::FLAG_BIT_0)) {
        f32 rateMul = 1.0f;

        if (target->isStatusActive(0xF7) && target->isSameSide(attacker) == 0) {
            target->findStatusEntry(0xF7);
            if ((move->mFlags[1].flags & 0x200) ||
                ((move->mFlags[1].flags & 0x400) && !(move->mFlags[1].flags & 0x800))) {
                target = attacker;
                move->mFlags[0].flags |= 0x80000080;
            }
        } else {
            move->mFlags[0].flags &= ~0x80;
        }

        if (target->isStatusActive(0x106)) {
            target->findStatusEntry(0x106);
            if (!(move->mFlags[1].flags & 0x800)) {
                if (move->mArts == nullptr) return;

                s32 rem = (s32)move->mRolls[11] % 100;
                f32 rate = 1.0f;
                s32 th[3] = { move->mArts->getArtsLevel() / 2 + 3, move->mArts->getArtsLevel() + 10, 100 };
                f32 rates[3] = { 8.0f, 4.0f, 2.0f };
                for (int i = 0; i < 3; i++) {
                    if ((rem -= th[i]) < 0) {
                        rate = rates[i];
                        break;
                    }
                }

                if (target->getStatusTable() != 0) {
                    s32 v;
                    if (target->getStatusTable()->GetSum(0x5B, &v)) {
                        rate += 0.01f * (f32)v;
                    }
                }

                int dmgFlags = damageFlags(move);
                s32 power = move->getRoundedDamage();
                if (move->getRoundedDamage() <= 0) {
                    f32 v = move->unk64;
                    power = (s32)(v + (v > 0.0f ? 0.5 : -0.5));
                }
                attacker->applyDamage((f32)-(s32)(power * rate + (power * rate > 0.0f ? 0.5 : -0.5)), cf::DAMAGE_TYPE_SPIKE, 0, dmgFlags);
                CCharVoiceMan_EnqueueDamageVoice(attacker, target, (s32)(-move->mDamage * rate));
                CCharVoiceMan_ClearPlayerVoiceCount(target);
                SysWinLog_PollSequenceProgress(target, (s32)(move->mDamage * rate), move);
                attacker->addTpForDamage(move);
            }
        }

        // Set and never read in retail too: only the flag test is left of it (0x800E4EA4).
        bool isArtsHit = false;
        if (move->mFlags[1].flags & 0x200) {
            isArtsHit = true;
        }
        if (move->mArts == nullptr) return;
        if (!(sub->mFlags & 0x2000) || artsOwnerSlot(sub) == attacker->getMoveIndex() + 1) {
            processBattleMove(attacker, target, move);
        }

        {
            appliedDamage = ml::math::round(move->mDamage * rateMul);
            if (move->mArts == nullptr) return;
            if (move->mFlags[0].flags & 0x2) CCharVoiceMan_HookPendingBattleVoice(attacker);
            else if (move->mFlags[0].flags & 0x60) CCharVoiceMan_HookPendingBattleVoice(attacker);


            // ---- 0x3CC8: per-tag attack parameter emission ----
            if (move->mArts == nullptr) return;          // 0x3CB0
            if (move->mFlags[1].flags & 0x200) {
                // Arts-hit statuses on the attacker: each fires its follow-up
                // event when the hit's roll (unk84[9]) is under its chance.
                s32 bonus = 0;
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                if (attacker->isStatusActive(0xA0)) {
                    bonus = (attacker->findStatusEntry(0xA0))->mValue;
                }

#define EMIT_TAG(tag, evType, value, extra)                                          \
    if (attacker->isStatusActive(tag)) {                                \
        cf::CBattleStateEntry* entry = attacker->findStatusEntry(tag); \
        s32 chance = entry->mRate;                                                   \
        if (entry->mSource == 0x4000) chance += bonus;                                 \
        if ((s32)move->mRolls[9] < chance) {                                          \
            std::memset(&ev, 0, sizeof(ev));                                         \
            ev.mGiverId = attacker->mObjectId;                                         \
            ev.mId = evType;                                                       \
            ev.mValue = value;                                                        \
            ev.mTimeLeft = 10.0f;                                                        \
            extra                                                                    \
            ev.mSource = 0x8000;                                                       \
            func_800EC918(attacker, target, &ev, move);                              \
        }                                                                            \
    }

                EMIT_TAG(0xA3, 0x52, entry->mValue, )
                EMIT_TAG(0xA4, 0x53, entry->mValue, )
                EMIT_TAG(0xA5, 0x54, entry->mValue, )
                EMIT_TAG(0xAC, 0x3C, entry->mValue, )
                EMIT_TAG(0xAD, 0x3D, entry->mValue, )
                EMIT_TAG(0x7E, 0x66, entry->mValue, ev.mInterval = 2.0f;)
                EMIT_TAG(0x7F, 0x67, entry->mValue, ev.mInterval = 2.0f;)
                EMIT_TAG(0x80, 0x68, entry->mValue, ev.mInterval = 2.0f;)
                EMIT_TAG(0x81, 0x69, entry->mValue, ev.mInterval = 2.0f;)

                if (attacker->isStatusActive(0x82)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0x82);
                    std::memset(&ev, 0, sizeof(ev));
                    ev.mGiverId = attacker->mObjectId;
                    ev.mId = 0x6A;
                    ev.mValue = entry->mValue;
                    ev.mTimeLeft = ev.mInterval = 0.35f;
                    ev.mSource = 0x8000;
                    func_800EC918(attacker, target, &ev, move);
                }

                if (attacker->isStatusActive(0xA8)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xA8);
                    s32 chance = entry->mRate;
                    if (entry->mSource == 0x4000) chance += bonus;
                    if ((s32)move->mRolls[9] < chance) {
                        std::memset(&ev, 0, sizeof(ev));
                        ev.mGiverId = attacker->mObjectId;
                        ev.mId = 0xDF;
                        ev.mValue = entry->mValue;
                        ev.mValue2 = entry->mValue;
                        ev.mSource = 0x8000;
                        func_800EC918(attacker, target, &ev, move);
                    }
                }

                EMIT_TAG(0xA9, 0x07, 0x4B, )
                EMIT_TAG(0xAA, 0x12, entry->mValue, )
                EMIT_TAG(0xA6, 0x04, 0x32, )
                EMIT_TAG(0xA7, 0x06, entry->mValue, )

#undef EMIT_TAG

                if (!(move->mFlags[0].flags & 0x40)) {
                    cf::CBattleStateEntry* entry = attacker->findStatusEntry(0xCF);
                    if (entry != nullptr ||
                        (entry = attacker->findStatusEntry(0xD0)) != nullptr) {
                        if ((int)target->getFamily() == 1 || (int)target->getFamily() == 2) {
                            cf::CBattleStateEntry ev2;
                            std::memset(&ev2, 0, sizeof(ev2));
                            ev2.mGiverId = attacker->mObjectId;
                            ev2.mSourceKey = 0;
                            ev2.mId = 0x7D;
                            ev2.mValue = entry->mValue;
                            ev2.mTimeLeft = ev2.mInterval = 0.35f;
                            func_800EC918(attacker, target, &ev2, move);
                        }
                    }
                }

                if (attacker->getStatusTable() != 0) {
                    s32 value, chance;
                    if (attacker->getStatusTable()->GetSumMax(0x6D, &value, &chance) &&
                        (s32)move->mRolls[11] < chance) {
                        cf::CBattleStateEntry ev3;
                        std::memset(&ev3, 0, sizeof(ev3));
                        ev3.mGiverId = attacker->mObjectId;
                        ev3.mSourceKey = 0;
                        ev3.mId = 0xE2;
                        ev3.mValue = value;
                        func_800EC918(attacker, target, &ev3, move);
                    }
                }
            }

            // ================================================================
            // 0x474C: local copy + player index + HP application
            // ================================================================
            localMove = *move;
            s32 attackerKind = 0;

            if (attacker->isKind(cf::CfObject::KIND_PC)) {
                cf::CfObjectMove* sub2 = attacker;
                if (sub2 != cf::CfGameManager::getPlayer(0)) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(0x20, 0);
                    list = holder.get();
                    if (list->mObjList.mCount == 2) {
                        attackerKind = 1;
                    } else {
                        cf::CtrlObjectParamSlots* table = CtrlObjectParam_GetSlotTableBase();
                        u16 id = attacker->mDataIndex;
                        if (id != (s32)table->ids.arr1[1]) attackerKind = 1;
                        else if (id != (s32)table->ids.arr1[2]) attackerKind = 2;
                    }
                }
            }

            cf::DamageType mvType = move->getDamageType();

            target->applyDamage((f32)-appliedDamage, mvType, attackerKind, move->mFlags[0].flags);
            CCharVoiceMan_EnqueueDamageVoice(target, attacker, -appliedDamage);
            CCharVoiceMan_ClearPlayerVoiceCount(attacker);
SysWinLog_PollSequenceProgress(attacker, appliedDamage, move);
            if (move->mArts == nullptr) return;

            if (appliedDamage >= 0) mSuddenCommu.dispatchAttacker(attacker, target, &localMove);

            // ---- 0x4A44: element-type sound selection ----
            {
                if (attacker->mTarget[0]->mData.getLiveParamPtr() != nullptr) {
                    u32 kind = attacker->mTarget[0]->mData.getLiveParamPtr()->unk0C & 0x7F;
                    CActParamData* data;
                    cf::CfObjectActor* who = target;
                    if (!kind) who = attacker;
                    data = &attacker->mTarget[0]->mData;
                    attachEffectById(who, attacker, data->getLiveParamPtr()->unk0A, data->getLiveParamPtr()->unk08);
                } else {
                    if (sub->mFlags & 0x100) {
                        attachEffectById(target, attacker, sElementEffectTable[sub->mElem][1], 0);
                    } else if (sub->mFlags & 0x200) {
                        attachEffectById(target, attacker, sElementEffectTable[sub->mElem][2], 0);
                    } else {
                        attachEffectById(target, attacker, sElementEffectTable[sub->mElem][0], 0);
                    }
                }
            }

            // ---- 0x4B30: r14 guard (whole 0x4B50..0x5090 chain runs only
            // when isGlobalCamFlagSet(0x400) == 0; otherwise only e_vfC4 runs) ----
            bool slotInstalled = false;
            bool isSelfTarget = true;
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
                u32 attackerId = attacker->mObjectId;
                if (attackerId != (u32)target->CObjectParam_getTargetId()) {
                    isSelfTarget = false;
                }
                if (hasStatus(target, 0x802)) isSelfTarget = false;
                if (hasStatus(target, 0x801) ||
                    target->isStatusActive(0x7) ||
                    target->isStatusActive(0xB) ||
                    target->isStatusActive(0x9) ||
                    target->isStatusActive(0xF) ||
                    target->isStatusActive(0x10)) {
                    isSelfTarget = false;
                }

                // ---- 0x4C48 / 0x4CC0 ----
                if (target->isDead() != 0) {
                    if (!(move->mFlags[1].flags & 0x1)) attacker->dispatchItemLoad(0x400000);
                    if (mChain.isBattleType()) {
                        unk194.addClamped(0x64);
                    }
                    SysWinLog_DrivePair(target, attacker);
                    isSelfTarget = false;
                } else {
                    if ((localMove.mFlags[0].flags & 0x100) && target->isKind(cf::CfObject::KIND_PC)) {
                        cf::CBattleManager::spInstance->func_800F3970(target, 0, 0x16, 0);
                    }
                }

                // ---- 0x4D00: AI slot install (target side) ----
                // used later at 0x5B50.
                if (isSelfTarget && (localMove.mFlags[1].flags & 0x200)) {
                    if ((slotInstalled = target->isCounterRoll(localMove.mRolls[6]))) {
                        installSlot(target, attacker, cf::CAIActionEntry::AI_ACTION_TYPE_84);
                    }
                }

                // ---- 0x4DAC: attacker status / chain events ----
                {
                    if (hasStatus(attacker, 0x8000000)) {
                        if (localMove.mFlags[0].flags & 0x02000000) {
                            if (CheckUnk84Flag(1) != 0) {
                                cf::CBattleManager::spInstance->func_800F3970(attacker, target, 2, 0);
                            }
                        }
                    }
                    if (localMove.mFlags[0].flags & 0x100) {
                        if (attacker->isKind(cf::CfObject::KIND_PC)) {
                            s32 v = 0;
                            if (attacker->getStatusTable()) attacker->getStatusTable()->GetSum(0x3A, &v);
                            cf::CBattleManager::spInstance->func_800F3970(attacker, target, 3, v);
                            unk194.addClamped(0xA);
                        }
                    }
                    if (attacker->isKind(cf::CfObject::KIND_PC)) {
                        if ((localMove.mFlags[0].flags & 0x2) || (localMove.mFlags[0].flags & 0x40)) {
                            if (attacker->getTensionLevel() == 4) unk194.addClamped(0xA);
                        }
                    }
                    if (localMove.mFlags[1].flags & 0xC00) {
                        if (target->isStatusActive(0x10)) {
                            cf::CBattleManager::spInstance->func_800F3970(attacker, target, 4, 0);
                        }
                        if (target->isStatusActive(0xF) ||
                            target->isStatusActive(0x9)) {
                            cf::CBattleManager::spInstance->func_800F3970(attacker, target, 5, 0);
                        }
                    }
                }

                // ---- 0x4F84 ----
                {
                    s32 v = 0;
                    if (attacker->getStatusTable()) attacker->getStatusTable()->GetSum(0x74, &v);
                    if (localMove.mFlags[0].flags & 0x18) {
                        cf::CBattleManager::spInstance->func_800F3970(attacker, 0, 0xD, v);
                    }
                    if (localMove.mFlags[0].flags & 0x2) {
                        cf::CBattleManager::spInstance->func_800F3970(attacker, 0, 0xE, v);
                    }
                    if (target->isStatusActive(0xF)) {
                        if (attacker->findStatusEntry(0xBD) != nullptr) {
                            attacker->addTension((attacker->findStatusEntry(0xBD))->mValue);
                        }
                    }
                }

                attacker->applyStatusHeal(&localMove);
                target->addTpForDamage(&localMove);
            } else {
                target->addTpForDamage(&localMove);                 // 0x5094
            }

            if (!target->isStatusActive(0x10) ||
                ((target->mActorFlags & 0x40000) && hasStatus(target, 0x17))) {
                if (!target->isStatusActive(0x117) && !(localMove.mFlags[0].flags & 0x80)) {
                    for (int id = 0x40; id < 0x68; id++) {
                        cf::CBattleStateEntry* st = target->getEntryByIndex(id);
                        int cat = 0;
                        switch (st->mId) {
                        case 0x6E: case 0x78:
                            cat = classifyBattleCommand(0x6E);
                            break;
                        case 0x6F: case 0x79:
                            cat = classifyBattleCommand(0x6F);
                            break;
                        case 0x70: case 0x7A:
                            cat = classifyBattleCommand(0x70);
                            break;
                        case 0x71: case 0x7B:
                            cat = classifyBattleCommand(0x71);
                            break;
                        case 0x72: case 0x7C:
                            if (!mChain.isBattleType()) {
                                if (st->mValue2 == 0 ||
                                    PSVECMag(ml::CVec3::difference(*attacker->getPosVector(), *target->getPosVector())) <= (f32)st->mValue2) {
                                    cf::CBattleStateEntry ev;
                                    std::memset(&ev, 0, sizeof(ev));
                                    ev.mGiverId = attacker->mObjectId;
                                    ev.mSourceKey = 0;
                                    ev.mId = st->mValue3;
                                    ev.mValue = st->mMaxValue;
                                    ev.mTimeLeft = 10.0f;
                                    ev.mInterval = 0.0f;
                                    ev.mFlags |= 0x20000;
                                    func_800EC918(target, attacker, &ev, &localMove);
                                    bindIndexedEffect(0x42, static_cast<cf::CfObjectMove*>(attacker));
                                    cf::CfSoundMan::playActorSound(0, 0x1B6, 0, 0, 0.6f);
                                }
                            }
                            break;
                        }

                        if (cat != 0 && st->mValue2 != 0 &&
                            PSVECMag(ml::CVec3::difference(*attacker->getPosVector(), *target->getPosVector())) > (f32)st->mValue2) {
                            cat = 0;
                        }
                        if (cat == 0) continue;

                        cf::CActorStats* bs = attacker->getCurrentStats();
                        s32 val = st->mValue;
                        // Unused in retail too: its int->float conversion still takes a conversion slot (slot parity of the formulas below).
                        f32 baseVal = val;
                        f32 rate = 1.0f;
                        s32 v;
                        if (target->getStatusTable() != 0 &&
                            (target->findStatusEntry(0x6F) != nullptr || target->findStatusEntry(0x79) != nullptr)) {
                            if (target->getStatusTable()->GetSum(0x5B, &v)) {
                                val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                            }
                        }
                        if (attacker->isStatusActive(0x8D)) {
                            rate -= 0.01f * (f32)(attacker->findStatusEntry(0x8D))->mValue;
                        }
                        if (attacker->getStatusTable() != 0) {
                            if (attacker->getStatusTable()->GetSum(0x57, &v)) {
                                rate -= 0.01f * (f32)v;
                            }
                        }
                        val = (s32)((f32)val * rate);
                        if (val < 1) val = 0;
                        if (attacker->isStatusActive(0x01)) val = 0;

                        if (resistTest(bs, 2, cat, 200)) {
                            val -= val * 2;
                        } else if (resistTest(bs, 0, cat, 100)) {
                            val *= 0.5f;
                        }

                        if (val != 0) {
                            attacker->applyDamage((f32)-val, cf::DAMAGE_TYPE_SPIKE, 0, 0);
                        }
                        bindIndexedEffect(effectClass(cat), static_cast<cf::CfObjectMove*>(attacker));
                        cf::CfSoundMan::playActorSound(0, statusSound(cat), 0, 0, 0.6f);
                    }
                }
            }

            // ---- 0x5A00 ----
            if (target->isDead() != 0) {
                CCharVoiceMan_PlayPairVoice(attacker, target);
                CCharVoiceMan_TriggerBattleOrPlainVoice(target);
            } else {
                bool gaugeVoice = true, breakVoice = true;
                if (!(localMove.mFlags[0].flags & 0x100)) {
                    if (hasStatus(target, 0x19) == 0) breakVoice = false;
                }
                if (!breakVoice) {
                    if (hasStatus(target, 0x1A) == 0) gaugeVoice = false;
                }
                CCharVoiceMan_EnqueueBreakAndGaugeVoice(target, attacker, gaugeVoice ? 1 : 0);
            }

            applyBattleDamage((cf::CfObjectPc*)attacker, (cf::CfObjectEne*)target);

            bool frozen = false;
            if (target->isKind(cf::CfObject::KIND_ENE) && target->mDataIndex != 0 &&
                (u32)target->mDataIndex >= 0x9C5 && 0x9C7 >= (u32)target->mDataIndex && hasStatus(target, 0x806)) {
                frozen = true;
            }


            if (!slotInstalled && !hasStatus(target, 0x16) && !hasStatus(target, 0x18) &&
                !hasStatus(target, 0x19) && !hasStatus(target, 0x1A) && !hasStatus(target, 0x1B) && !frozen) {
                if (localMove.mFlags[0].flags & 0x2) {
                    if (!hasStatus(target, 0xA) && !hasStatus(target, 0xB)) {
                        attacker->startAct(0x2D, 0, -1, 1);
                        if (mChain.HasMemberEntry(target) == 0) {
                            target->startAct(0x2E, 0, -1, 1);
                        }
                    }
                } else if (localMove.mFlags[0].flags & 0x60) {
                    if (!hasStatus(target, 0xA) && !hasStatus(target, 0xB)) {
                        attacker->startAct(0x2D, 0, -1, 1);
                        if (localMove.mFlags[0].flags & 0x40) {
                            bindIndexedEffect(0xB0, static_cast<cf::CfObjectMove*>(target));
                        }
                    }
                } else if (!hasStatus(target, 0x1000) && !hasStatus(target, 0x7) &&
                           !hasStatus(target, 0x8) && !hasStatus(target, 0x4)) {
                    if (localMove.mFlags[0].flags & 0x10000) {
                        if (!hasStatus(target, 0xA) && !hasStatus(target, 0xB)) {
                            if (!(static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field530 & 1)) {
                                target->setRotY(ml::pi + attacker->getRotY());
                            }
                            ml::CVec3 d = *target->getPosVector() - *attacker->getPosVector();
                            if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = attacker->getRotY();
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                            }
                            if (!mChain.isBattleType()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = getArtsFacing(sub);
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = 0.0f;
                            }
                            target->startAct(0x1D, 0, -1, 1);
                        }
                    } else if (localMove.mFlags[0].flags & 0x20000) {
                        if (target->isKind(cf::CfObject::KIND_PC)) {
                            if (!(static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field530 & 1)) {
                                target->setRotY(ml::pi + attacker->getRotY());
                            }
                            ml::CVec3 d = *target->getPosVector() - *attacker->getPosVector();
                            if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = attacker->getRotY();
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                            }
                            if (!mChain.isBattleType()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(getArtsClampedRate(sub), getArtsScaledSpeed(sub));
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(0.0f, ml::math::min(getArtsScaledSpeed(sub), 1.0f));
                            }
                            if (getArtsGaugeRate(sub)) {
                                cf::CBattleStateEntry ev;
                                std::memset(&ev, 0, sizeof(ev));
                                ev.mGiverId = attacker->mObjectId;
                                ev.mSourceKey = (u32)sub;
                                ev.mId = 0xF;
                                ev.mGroup = 0xF;
                                if (emitBattleMoveEvents(attacker, target, &ev, &localMove) != 0) {
                                    target->setFaintTime(getArtsGaugeRate(sub));
                                    target->addFaintGauge(1);
                                }
                            }
                            target->startAct(0x1E, 0, -1, 1);
                        }
                    } else if (!hasStatus(target, 0x800) && !hasStatus(target, 0x1D) &&
                               !hasStatus(target, 0x801) && appliedDamage > 0) {
                        target->startAct(0x4, 0, -1, 1);
                    }
                }
            }

            // ---- 0x6360 ----
            if (target->isDead() != 0) {
                spreadChainArtsHits(target, attacker, &localMove);
                unregisterBattleActor(target);
            }
        }
    } else {
        // ====================================================================
        // PATH B -- field_74 bits 2/3 (0x63A0..0x6C6C)
        // ====================================================================
        if (move->testFlag(cf::CActorMove::FLAG_BIT_2) || move->testFlag(cf::CActorMove::FLAG_BIT_3)) {
            localMove = *move;
            s32 attackerKind = 0;

            if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
                cf::CfObjectMove* sub2 = attacker;
                if (sub2 != cf::CfGameManager::getPlayer(0)) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(0x20, 0);
                    list = holder.get();
                    if (list->mObjList.mCount == 2) {
                        attackerKind = 1;
                    } else {
                        cf::CtrlObjectParamSlots* table = CtrlObjectParam_GetSlotTableBase();
                        u16 id = attacker->mDataIndex;
                        if (id != (s32)table->ids.arr1[1]) attackerKind = 1;
                        else if (id != (s32)table->ids.arr1[2]) attackerKind = 2;
                    }
                }
            }

            BtlDmg_SetField779(0);
            BtlDmg_SetByte778(0);
            if (move->testFlag(cf::CActorMove::FLAG_BIT_3)) {
                BtlDmg_SetDamageType(cf::DAMAGE_TYPE_8);
            } else {
                BtlDmg_SetDamageType(cf::DAMAGE_TYPE_4);
            }
            BtlDmg_SetDamageDir(attackerKind);
            BtlDmg_NotifyDamage(target->mObjectId, 0);

            {
                s32 v = 0;
                if (attacker->getStatusTable()) attacker->getStatusTable()->GetSum(0x74, &v);
                cf::CBattleManager::spInstance->func_800F3970(attacker, 0, 0xC, v);
            }
            mSuddenCommu.dispatchPartner(attacker, target);

            u32 attackerId = attacker->mObjectId;
            bool idMatch = true;
            if (attackerId != (u32)target->CObjectParam_getTargetId()) {
                idMatch = false;
            }
            {
                if (hasStatus(target, 0x801) ||
                    target->isStatusActive(0x7) ||
                    target->isStatusActive(0xB) ||
                    target->isStatusActive(0x9) ||
                    target->isStatusActive(0xF) ||
                    target->isStatusActive(0x10)) {
                    idMatch = false;
                }
            }
            if (idMatch && (localMove.mFlags[1].flags & 0x200)) {
                if (target->isCounterRoll(localMove.mRolls[6])) {
                    installSlot(target, attacker, cf::CAIActionEntry::AI_ACTION_TYPE_84);
                }
            }

            if (!hasStatus(target, 0x801) && !hasStatus(target, 0x16) &&
                !hasStatus(target, 0x18) && !hasStatus(target, 0x19) &&
                !hasStatus(target, 0x1A) && !hasStatus(target, 0x1B)) {
                if (mChain.HasMemberEntry(target) == 0) {
                    s32 chainSlot = 0;
                    if (localMove.mFlags[1].flags & 0x200) {
                        chainSlot = sub->mIdx;
                        if (chainSlot >= 3) chainSlot -= 3;
                    } else if (localMove.mFlags[1].flags & 0x400) {
                        if (rand() & 1) chainSlot = 1;
                    }
                    static_cast<CActInput*>(target->getController())->mField1C = chainSlot;
                    if (!hasStatus(target, 0x802)) {
                        target->startAct(0x2C, 0, -1, 1);
                    }
                }
            }

            if (target->isStatusActive(0xF4)) {
                target->addTp(5.0f);
            }

            if (attacker->getStatusTable() != 0) {
                s32 value, chance;
                f32 rate;
                if (attacker->getStatusTable()->QuerySumMaxFloat(0x32, &value, &chance, &rate) &&
                    (s32)localMove.mRolls[8] < chance) {
                    cf::CBattleStateEntry ev;
                    std::memset(&ev, 0, sizeof(ev));
                    ev.mId = 2;
                    ev.mValue = value;
                    ev.mTimeLeft = rate;
                    ev.mGiverId = attacker->mObjectId;
                    ev.mSourceKey = 0x32;
                    ev.mSource = 0x1000;
                    ev.mFlags |= 0x1800;
                    cf::CBattleManager::spInstance->func_800EC918(0, attacker, &ev, 0);
                    BtlDmg_FilterNotifyDamage(attacker->mObjectId, 0x32, 9);
                }
            }

            SysWinLog_TickCounter0B(attacker);
            CCharVoiceMan_TickPlayerVoiceCount(attacker);
        } else {
            if (move->testFlag1(0x800)) {
                localMove = *move;                    // 0x6AF4
            }
            // else: localMove keeps the prologue zeroed value (0x6AE8 -> 0x6C6C)
        }
    }

    // ========================================================================
    // 0x6C6C tail (shared)
    // ========================================================================
    if (localMove.mFlags[0].flags & 0x1) {
        if ((localMove.mFlags[1].flags & 0x200) &&
            !(localMove.mFlags[1].flags & 0x01000000) &&
            !(localMove.mFlags[1].flags & 0x02000000)) {
            if (!target->isStatusActive(0x7)) {
                if (attacker->isDoubleAttackRoll(localMove.mRolls[7])) {
                    // note: retail uses *target*->field_3F10 here, installed
                    // on *attacker*+0x3380
                    installSlot(attacker, target, cf::CAIActionEntry::AI_ACTION_TYPE_85);
                }
            }
        }
    }

    f32 statusRate = CBattleMan_ApplyStatusRate(attacker, &localMove);
    f32 rateMul = 1.0f;
    if (target->getStatusTable() != nullptr) {
        s32 tmp;
        if (target->getStatusTable()->GetSum(0x6E, &tmp)) {
            rateMul = rateMul + (f32)tmp / 100.0f;
        }
    }
    if (target->isStatusActive(0xFE)) rateMul = 0.0f;
    if (statusRate < 0.0f) statusRate = 0.0f;
    if (rateMul < 0.0f) rateMul = 0.0f;

    s32 hateBase = (s32)localMove.mDamage;
    if (localMove.mFlags[0].flags & 0x8000) {
        if (localMove.mDamage < 0.0f) hateBase = (s32)localMove.unk64;
        else hateBase = (s32)(localMove.unk64 - localMove.mDamage);
    }

    target->addHate(attacker, statusRate * (0.5f * hateBase), 0.0f, 0.0f);
    if (!(localMove.mFlags[0].flags & 0x8000) || !(localMove.mDamage < 0.0f)) {
        attacker->addHate(target, rateMul * (-hateBase * statusRate), 0.0f, 0.0f);
    }

    if ((u32)(target)->CObjectParam_getTargetId() == 0) {
        target->CObjectParam_setTargetId((int)(attacker->mObjectId));
    }

    if (hasStatus(target, 0x10000000)) {
        target->mObjectState->clearStateFlags8(0x10000000);
    }
}

void cf::CBattleManager::processBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;

    if (move->mFlags[0].flags & 0x80) {
        target = actor;
    } else {
        target = MapFx_ResolveOwner(findObjectById(move->mTargetId));
    }

    if (target->isDead() != 0) return;
    if (target->isStatusActive(0xF8)) return;

    emitBattleEvents(actor, target, move);
    cf::CAttackParam* sub = move->mArts;

    if (move->mFlags[1].flags & 0x1) {
        if (!isBattleActor(target) && target->isSameSide(actor) != 0) {
            return;
        }
    }

    // Arts-type 3: counter-hit damage and the reflect statuses.
    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3 && move->getRoundedDamage() > 0) {
        if (target->isStatusActive(0x106)) {
            target->findStatusEntry(0x106);
            if (!(move->mFlags[1].flags & 0x800)) {
                if (move->mArts == nullptr) return;

                s32 rem = (s32)move->mRolls[11] % 100;
                f32 rate = 1.0f;
                s32 th[3] = { move->mArts->getArtsLevel() / 2 + 3, move->mArts->getArtsLevel() + 10, 100 };
                f32 rates[3] = { 8.0f, 4.0f, 2.0f };
                for (int i = 0; i < 3; i++) {
                    if ((rem -= th[i]) < 0) {
                        rate = rates[i];
                        break;
                    }
                }

                if (target->getStatusTable() != 0) {
                    s32 v;
                    if (target->getStatusTable()->GetSum(0x5B, &v)) {
                        rate *= 1.0f + (f32)v / 100.0f;
                    }
                }

                int dmgFlags = damageFlags(move);
                f32 dmg = move->getRoundedDamage();
                s32 power = (s32)(dmg + (dmg > 0.0f ? 0.5 : -0.5));
                actor->applyDamage((f32)-(s32)(power * rate + (power * rate > 0.0f ? 0.5 : -0.5)), cf::DAMAGE_TYPE_SPIKE, 0, dmgFlags);
                CCharVoiceMan_EnqueueDamageVoice(actor, target, (s32)(rate * (f32)-move->getRoundedDamage()));
                CCharVoiceMan_ClearPlayerVoiceCount(target);
                SysWinLog_PollSequenceProgress(target, (s32)(rate * (f32)move->getRoundedDamage()), move);
                actor->addTpForDamage(move);
            }
        }

        if (!target->isStatusActive(0x10) ||
            ((target->mActorFlags & 0x40000) && hasStatus(target, 0x17))) {
            if (!target->isStatusActive(0x117) && !(move->mFlags[0].flags & 0x80)) {
                for (int id = 0x40; id < 0x68; id++) {
                    cf::CBattleStateEntry* st = target->getEntryByIndex(id);
                    int cat = 0;
                    switch (st->mId) {
                    case 0x6E: case 0x78:
                        cat = classifyBattleCommand(0x6E);
                        break;
                    case 0x6F: case 0x79:
                        cat = classifyBattleCommand(0x6F);
                        break;
                    case 0x70: case 0x7A:
                        cat = classifyBattleCommand(0x70);
                        break;
                    case 0x71: case 0x7B:
                        cat = classifyBattleCommand(0x71);
                        break;
                    case 0x72: case 0x7C:
                        if (!mChain.isBattleType()) {
                            if (st->mValue2 == 0 ||
                                PSVECMag(ml::CVec3::difference(*actor->getPosVector(), *target->getPosVector())) <= (f32)st->mValue2) {
                                cf::CBattleStateEntry ev;
                                std::memset(&ev, 0, sizeof(ev));
                                ev.mGiverId = actor->mObjectId;
                                ev.mSourceKey = 0;
                                ev.mId = st->mValue3;
                                ev.mValue = st->mMaxValue;
                                ev.mTimeLeft = 10.0f;
                                ev.mInterval = 0.0f;
                                ev.mFlags |= 0x20000;
                                func_800EC918(target, actor, &ev, move);
                                bindIndexedEffect(0x42, static_cast<cf::CfObjectMove*>(actor));
                                cf::CfSoundMan::playActorSound(0, 0x1B6, 0, 0, 0.6f);
                            }
                        }
                        break;
                    }

                    if (cat != 0 && st->mValue2 != 0 &&
                        PSVECMag(ml::CVec3::difference(*actor->getPosVector(), *target->getPosVector())) > (f32)st->mValue2) {
                        cat = 0;
                    }
                    if (cat == 0) continue;

                    cf::CActorStats* bs = actor->getCurrentStats();
                    s32 val = st->mValue;
                    // Unused in retail too: its int->float conversion still takes a conversion slot (slot parity of the formulas below).
                    f32 baseVal = val;
                    f32 rate = 1.0f;
                    s32 v;
                    if (target->getStatusTable() != 0 &&
                        (target->findStatusEntry(0x6F) != nullptr || target->findStatusEntry(0x79) != nullptr)) {
                        if (target->getStatusTable()->GetSum(0x5B, &v)) {
                            val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                        }
                    }
                    if (actor->isStatusActive(0x8D)) {
                        rate -= 0.01f * (f32)(actor->findStatusEntry(0x8D))->mValue;
                    }
                    if (actor->getStatusTable() != 0) {
                        if (actor->getStatusTable()->GetSum(0x57, &v)) {
                            rate -= 0.01f * (f32)v;
                        }
                    }
                    val = (s32)((f32)val * rate);
                    if (val < 1) val = 0;
                    if (actor->isStatusActive(0x01)) val = 0;

                    if (resistCheck(bs, 2, cat, 200)) {
                        val -= val * 2;
                    } else if (resistCheck(bs, 0, cat, 100)) {
                        val *= 0.5f;
                    }

                    if (val != 0) {
                        actor->applyDamage((f32)-val, cf::DAMAGE_TYPE_SPIKE, 0, 0);
                    }
                    bindIndexedEffect(effectClass(cat), static_cast<cf::CfObjectMove*>(actor));
                    cf::CfSoundMan::playActorSound(0, statusSound(cat), 0, 0, 0.6f);
                }
            }
        }
    }

    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) && target->isStatusActive(0xF7) &&
        target->isSameSide(actor) == 0) {
        target->findStatusEntry(0xF7);
        if ((move->mFlags[1].flags & 0x200) ||
            ((move->mFlags[1].flags & 0x400) && !(move->mFlags[1].flags & 0x800))) {
            target = actor;
            move->mFlags[0].flags |= 0x80000080;
        }
    }

    s32 hit = 0;
    f32 rateBonus = 0.0f;
    if (!move->testFlag(cf::CActorMove::FLAG_BIT_3) || (sub->mFlags & 0x800)) {
        u8 kind = sub->mSpCond;
        switch (kind) {
        case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_PARTY:
            if (actor->mActorFlags & 0x8000) {
                if ((int)target->getFamily() == 1 || (int)target->getFamily() == 2) hit = 1;
            } else {
                if ((int)target->getFamily() == 1) hit = 1;
            }
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_ACTOR_TYPE_MECHON:
            if ((int)target->getFamily() == 3) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_01:
            if (move->mFlags[0].flags & 0x01000000) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04:
            if (move->mFlags[0].flags & 0x04000000) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_02:
            if (move->mFlags[0].flags & 0x02000000) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_ATTACKER_STATUS_C1:
            if (actor->isStatusActive(0xC1)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_DOWN:
            if (target->isStatusActive(0x10)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_TARGET_FAINT:
            if (target->isStatusActive(0x0F)) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_SELF_TARGET:
        {
            u32 selfId = actor->mObjectId;
            u32 id = target->CObjectParam_getTargetId();
            if (id == selfId) hit = 1;
            break;
        }
        case cf::CAttackParam::ARTS_COND_TARGET_HP_BELOW_POWER:
            if (move->mDamage >= target->getHp()) {
                hit = 1;
                actor->stopEffect(0x2B);
            }
            break;
        case cf::CAttackParam::ARTS_COND_NONE:
            if (sub->mSpProc != cf::CAttackParam::ARTS_PROC_NONE) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_WEATHER_1: case cf::CAttackParam::ARTS_COND_WEATHER_2:
        case cf::CAttackParam::ARTS_COND_WEATHER_3: case cf::CAttackParam::ARTS_COND_WEATHER_4:
        case cf::CAttackParam::ARTS_COND_WEATHER_5: case cf::CAttackParam::ARTS_COND_WEATHER_6:
        case cf::CAttackParam::ARTS_COND_WEATHER_7: case cf::CAttackParam::ARTS_COND_WEATHER_8:
        case cf::CAttackParam::ARTS_COND_WEATHER_9: case cf::CAttackParam::ARTS_COND_WEATHER_10:
        case cf::CAttackParam::ARTS_COND_WEATHER_11: case cf::CAttackParam::ARTS_COND_WEATHER_12:
        case cf::CAttackParam::ARTS_COND_WEATHER_13:
        {
            u16 weather = CfWeather_get();
            if (weather == kind - (cf::CAttackParam::ARTS_COND_WEATHER_1 - 1)) hit = 1;
            break;
        }
        case cf::CAttackParam::ARTS_COND_MOVE_FLAG_04_PARTY:
            if ((move->mFlags[0].flags & 0x04000000) && (int)target->getFamily() == 1) hit = 1;
            break;
        case cf::CAttackParam::ARTS_COND_HIT_RATE_LOW:
            if (target->getHpRatio() < 0.15f) hit = 1;
            break;
        }

        if ((sub->mFlags & 0x800) && findFreeBattleSlot(move) == 0) hit = 0;
        if (hit && (u32)(sub->mSpCond - cf::CAttackParam::ARTS_COND_WEATHER_1) > 12 &&
            sub->mSpCond != cf::CAttackParam::ARTS_COND_NONE) {
            move->mFlags[0].flags |= 0x80000400;
        }
        if (hit) {
            if (actor->isKind(cf::CfObject::KIND_PC) && sub->mSpCond != cf::CAttackParam::ARTS_COND_NONE) {
                unk194.addClamped(0x14);
            }
            if ((int)sub->mSpProc == cf::CAttackParam::ARTS_PROC_SPECIAL) {
                rateBonus += (f32)sub->mSpVal1 / 10.0f;
            }
        }
    }

    // Secondary event (sub+0x48).
    if ((!move->testFlag(cf::CActorMove::FLAG_BIT_3) || (sub->mFlags & 0x400)) && sub->mStType != 0) {
        cf::CBattleStateEntry ev;
        std::memset(&ev, 0, sizeof(ev));
        ev.mGiverId = actor->mObjectId;
        ev.mSourceKey = (u32)sub;
        ev.mId = sub->mStType;
        ev.mValue = sub->getStatusValue();
        ev.mValue2 = sub->mStVal2;
        ev.mTimeLeft = rateBonus + sub->getStatusTime();
        ev.mInterval = sub->mStInterval;
        switch (ev.mId) {
        case 0xD5:
        case 0x107:
            ev.mValue = (s32)-move->mDamage;
            CCharVoiceMan_EnqueueHurtVoice(target, actor, move);
            break;
        case 0xCF:
            if (actor->mActorFlags & 0x8000) ev.mId = 0xD0;
            break;
        }
        if (sub->mFlags & 0x400) {
            func_800EC918(actor, actor, &ev, move);
        } else {
            func_800EC918(actor, target, &ev, move);
        }
    }

    if (hit) {
        cf::CBattleStateEntry ev;
        std::memset(&ev, 0, sizeof(ev));
        switch (sub->mSpProc) {
        case cf::CAttackParam::ARTS_PROC_ARTS_GAUGE:
            actor->addTp((f32)sub->mSpVal1);
            break;
        case cf::CAttackParam::ARTS_PROC_DOWN:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x10;
            ev.mValue = 0;
            ev.mTimeLeft = (f32)sub->mSpVal1;
            ev.mInterval = 0.0f;
            if (sub->mFlags & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_DOWN_OTHERS: {
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x10;
            ev.mValue = 3;
            ev.mTimeLeft = 3.0f;
            ev.mInterval = 0.0f;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x80000000, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* o = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                if (o != target) {
                    func_800EC918(actor, o, &ev, move);
                }
            }
            break;
        }
        case cf::CAttackParam::ARTS_PROC_DOWN_FIXED:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x10;
            ev.mValue = 3;
            ev.mTimeLeft = 3.0f;
            ev.mInterval = 0.0f;
            func_800EC918(actor, target, &ev, move);
            break;
        case cf::CAttackParam::ARTS_PROC_TENSION:
            actor->addTension(sub->mSpVal1);
            break;
        case cf::CAttackParam::ARTS_PROC_FAINT:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x0F;
            ev.mValue = 0;
            ev.mTimeLeft = (f32)sub->mSpVal1;
            ev.mInterval = 0.0f;
            if (sub->mFlags & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_HP_DAMAGE:
            if (sub->mFlags & 0x800) {
                s16 amount = sub->mSpVal1;
                f32 rate = actor->getMaxHp() / 100.0f;
                actor->addHp(-(rate * amount));
            } else {
                s16 amount = sub->mSpVal1;
                f32 rate = actor->getMaxHp() / 100.0f;
                target->addHp(-(rate * amount));
            }
            break;
        case cf::CAttackParam::ARTS_PROC_EVENT_DC:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0xDC;
            ev.mValue = sub->mSpVal1;
            if (sub->mFlags & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_EVENT_DEFAULT:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = (s32)sub->mSpVal1;
            ev.mValue = sub->mSpVal2;
            ev.mTimeLeft = sub->getStatusTime();
            ev.mInterval = sub->mStInterval;
            if (sub->mFlags & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, target, &ev, move);
            }
            break;
        case cf::CAttackParam::ARTS_PROC_EVENT_C1:
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0xC1;
            ev.mTimeLeft = 5.0f;
            func_800EC918(actor, actor, &ev, move);
            break;
        }
    }

    // Arts-type 3: hit reaction animation.
    if ((int)sub->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3 &&
        !hasStatus(target, 0x0A) && !hasStatus(target, 0x0B) &&
        !hasStatus(target, 0x16) && !hasStatus(target, 0x18) && !hasStatus(target, 0x19) &&
        !hasStatus(target, 0x1A) && !hasStatus(target, 0x1B)) {
        if (move->mFlags[0].flags & 0x2) {
            actor->startAct(0x2D, 0, -1, 1);
            if (mChain.HasMemberEntry(target) == 0) {
                target->startAct(0x2E, 0, -1, 1);
            }
        } else if (move->mFlags[0].flags & 0x60) {
            actor->startAct(0x2D, 0, -1, 1);
            if (move->mFlags[0].flags & 0x40) {
                bindIndexedEffect(0xB0, static_cast<cf::CfObjectMove*>(target));
            }
        } else if (!hasStatus(target, 0x1000) && !hasStatus(target, 0x7) && !hasStatus(target, 0x8)) {
            if (move->mFlags[0].flags & 0x10000) {
                if (!(static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field530 & 1)) {
                    target->setRotY(ml::pi + actor->getRotY());
                }
                ml::CVec3 d = *target->getPosVector() - *actor->getPosVector();
                if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = actor->getRotY();
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                }
                if (!mChain.isBattleType()) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = getArtsFacing(sub);
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = 0.0f;
                }
                target->startAct(0x1D, 0, -1, 1);
            } else if (move->mFlags[0].flags & 0x20000) {
                if (!(static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field530 & 1)) {
                    target->setRotY(ml::pi + actor->getRotY());
                }
                ml::CVec3 d = *target->getPosVector() - *actor->getPosVector();
                if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = actor->getRotY();
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                }
                if (!mChain.isBattleType()) {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(getArtsClampedRate(sub), getArtsScaledSpeed(sub));
                } else {
                    static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(0.0f, ml::math::min(getArtsScaledSpeed(sub), 1.0f));
                }
                if (getArtsGaugeRate(sub)) {
                    target->setFaintTime(getArtsGaugeRate(sub));
                    target->addFaintGauge(1);
                }
                target->startAct(0x1E, 0, -1, 1);
            } else if (!hasStatus(target, 0x800) && !hasStatus(target, 0x1D)) {
                hasStatus(target, 0x801);
            }
        }
    }

    if (actor->isSameSide(target) == 0) {
        target->addHate(actor, 1.0f, 0.0f, 0.0f);
    } else if (hasStatus(target, 0x10000000)) {
        target->mObjectState->clearStateFlags8(0x10000000);
    }
}

// ---- followUpBattleMove (0x800E90D8) --------------------------------------------
// Move-type 4/5/6 follow-up: validates the giver, fires the 0x12E status (or
// its default event), mirrors the first move block, then either runs the
// counter/chain logic or recurses into processBattleMove.
void cf::CBattleManager::followUpBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorMove* move) {
    if (target == nullptr) return;
    cf::CAttackParam* sub = move->mArts;
    if (!(actor->mKindFlags & cf::CfObject::KIND_PC)) return;
    if (actor->mDataIndex != 7) return;

    s32 freeSlot = findFreeBattleSlot(move);
    if ((move->mFlags[1].flags & 0x800) && actor->getMoveIndex() == 0 && freeSlot != 0) {
        // Chain-arts pass: pick the follow-up art per chain type.
        int boosted = actor->isStatusActive(0x10A);
        s32 type = startPcEffect((u32)(uintptr_t)static_cast<cf::CfObjectMove*>(target), -1, boosted, 0);
        switch (type) {
        case 6:
            actor->playSound(0x67 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 4:
            actor->playSound(0x69 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 7:
            actor->playSound(0x6B + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 8:
            actor->playSound(0x6D + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 9:
            actor->playSound(0x6F + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 5:
            actor->playSound(0x71 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        }

        if (actor->isStatusActive(0x12E)) {
            cf::CBattleStateEntry* entry = actor->findStatusEntry(0x12E);
            if (entry->mValue != type) actor->addTp(5.0f);
            entry->mValue = type;
            entry->mTimeLeft = 5.0f;
        } else {
            cf::CBattleStateEntry ev;
            std::memset(&ev, 0, sizeof(ev));
            ev.mGiverId = actor->mObjectId;
            ev.mSourceKey = (u32)sub;
            ev.mId = 0x12E;
            ev.mValue = type;
            ev.mTimeLeft = 5.0f;
            func_800EC918(actor, actor, &ev, 0);
        }
        actor->addTp(10.0f);
        cf::CActorMove* src = actor->getMoveAt(0);
        cf::CActorMove* dst = actor->getMoveAt(1);
        *dst = *src;
    } else if (move->mFlags[1].flags & 0x800) {
        if (actor->getMoveIndex() != 1) return;
        int boosted = actor->isStatusActive(0x10A);
        if (sub == nullptr) return;
        if ((u32)(sub->mAtkType - cf::CAttackParam::ARTS_ATK_TYPE_5) <= 1) {   // types 5,6
            updateBattleAction(actor, target, move);
        } else {
            processBattleMove(actor, target, move);
        }
        if (boosted) {
            u32 tbl[5] = { 80, 60, 40, 25, 10 };
            s32 points = move->mRolls[3];
            if (points < (s32)tbl[actor->getTensionLevel()]) {
                actor->setTp(0.0f);
            }
        }
    } else {
        processBattleMove(actor, target, move);
    }
}

// Damage a finalised move block deals: field_5C + field_60 rounded half away
// from zero; negative totals and blocked hits (field_74 & 0x80) deal none.

// ---- preCalcTotalDamage (0x800E965C) -------------------------
// Sums the pending party damage: for each of the outCount entries it lets
// dispatchBattleAI finalise the 0x298 move block, adds the rounded
// field_5C+field_60 amount, then restores a clean copy of the block.
void cf::CBattleManager::preCalcTotalDamage(cf::CfObjectActor* actor, f32* outDamage, u32* outCount) {
    // r3 (this) is not used by the retail body
    cf::CfObjectActor* obj = actor;                                       // r27

    cf::CAttackParam* sub = obj->getSelectedMove()->mArts;         // r31
    cf::CfObjectActor* action = MapFx_ResolveOwner(
        findObjectById((s32)obj->getSelectedMove()->mTargetId)); // r30

    *outDamage = 0.0f;                            // 0x800E96C4
    *outCount = 0;
    if (action == nullptr) return;
    if (sub == nullptr) return;

    // Hit count: 1 per sub-object flag, else a single hit.
    if ((s32)sub->mDmgType == 1) *outCount = sub->mDmgTime;
    else *outCount = 1;

    // Clear the selection flag on the action, the 3 party members, and obj.
    action->updateStats(nullptr);                                       // 0x800E9708
    for (s32 i = 0; i < 3; i++) {                            // 0x800E9724
        cf::CfObjectActor* p = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
        if (p != nullptr && p != action) p->updateStats(nullptr);
    }
    obj->updateStats(nullptr);                                          // 0x800E9760
    action->updateStats(nullptr);                                       // 0x800E9778
    obj->clearMoves();                                            // 0x800E9790

    // Seed the workspace block with the target's current move data.
    *obj->getMove() = *obj->getSelectedMove();

    // Store the base damage into the workspace (0x6C/0x68) and zero ticks.
    (obj->getMove())->mAttackerHp = obj->getHp();
    (obj->getMove())->mTargetHp = action->getHp();

    (obj->getMove())->mHitsLeft = 0;     // 0x800E99B0
    (obj->getMove())->mAbsorbLeft = 0;

    // Accumulation loop: run the dispatcher per hit and add the rounded
    // damage. The int->float conversion is left to the compiler: its own
    // 2^52 pool constant is the retail .sdata2 int->float magic.

    s32 idx = 0;
    while (idx < (s32)*outCount) {                           // 0x800E99F8
        cf::CActorMove* slot = obj->getMove();
        slot->mFlags[1].flags |= 0x44000000;
        cf::CBattleManager::spInstance->dispatchBattleAI(obj, action, slot);
        slot->mFlags[1].flags = (slot->mFlags[1].flags & ~0x04000000) | 0x48000000;

        *outDamage += (f32)roundedMoveDamage(slot);

        obj->pushMove();                                        // 0x800E9AB4
        idx++;
    }

    // Restore a clean move-data copy into the target block.
    obj->resetMoveIndex();                                            // 0x800E9AD4
    (obj->getMove())->mHitsLeft = 0;
    (obj->getMove())->mAbsorbLeft = 0;

    cf::CActorMove* srcB = obj->getMove();
    cf::CActorMove* dstB = (obj)->getSelectedMove();
    *dstB = *srcB;

    if (*outDamage < 0.0f) *outDamage = 0.0f;
  // 0x800E9CCC
}
void cf::CBattleManager::previewBattleDamage(cf::CVisionSub* actor, cf::CActorParam* obj, f32* outDamage, s32* outFlag) {

    // r23: selected target sub-object from obj's move slot; r31: its action.
    cf::CAttackParam* subObj = obj->getMove()->mArts;
    cf::CfObjectActor* action = MapFx_ResolveOwner(findObjectById(
        (s32)obj->getMove()->mTargetId));

    *outDamage = 0.0f;
    *outFlag = 0;
    std::memset(actor->mStatusIds, 0, sizeof(actor->mStatusIds));

    if (action == nullptr) return;
    if (subObj == nullptr) return;

    // Talent-gauge-full one-round path: the preview becomes the computed value.
    if (actor->mFlags & 0x20000) {  // bit14 (rlwinm 14,14)
        *outDamage = (f32)(s32)(intptr_t)actor->getVisionDamage();
        return;
    }

    // Party size / arts-count gate for the preview loop.
    if ((s32)subObj->mDmgType == 1) {
        *outFlag = subObj->mDmgTime;
    } else {
        *outFlag = 1;
    }

    // Clear the selection flag on the action, the 3 party members, and obj.
    action->updateStats(0);
    for (s32 i = 0; i < 3; i++) {
        cf::CfObjectActor* player = MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
        if (player != nullptr && player != action) {
            player->updateStats(0);
        }
    }
    obj->updateStats(0);
    action->updateStats(0);

    actor->mMove.mFlags[1].flags &= ~0x1000;

    // Store the base damage into the target move slots (0x6C/0x68) and zero
    // the tick counters (each store re-fetches the slot via 0x298).
    {
        f32 dmg = obj->getHp();
        (obj->getMove())->mAttackerHp = dmg;
    }
    {
        f32 dmg = action->getHp();
        (obj->getMove())->mTargetHp = dmg;
    }
    (obj->getMove())->mHitsLeft = 0;
    (obj->getMove())->mAbsorbLeft = 0;

    // Reset each party member's move slot.
    for (s32 i = 0; i < *outFlag; i++) {
        cf::CActorMove* slot = obj->getMoveAt(i);
        slot->mFlags[0].flags = 0;
        slot->mFlags[1].flags = (slot->mFlags[1].flags & 0xFFFF0000) | (slot->mFlags[1].flags & 0x00000FC0);
        slot->mBaseDamage = 0.0f;
        slot->mDamageRate = 0.0f;
        slot->mDamage = 0.0f;
        slot->mAddedDamage = 0.0f;
        slot->unk64 = 0.0f;
    }

    // Per-party-member preview loop: run the ai dispatcher, snapshot the
    // stat block / per-member move data, accumulate the rounded damage.
    s32 idx = 0;
    while (idx < *outFlag) {
        cf::CActorMove* slot = obj->getMove();   // r29
        slot->mFlags[1].flags |= 0x44000000;
        cf::CBattleManager::spInstance->dispatchBattleAI((cf::CfObjectActor*)obj, action, slot);
        slot->mFlags[1].flags &= ~0x04000000;

        if (obj->getMoveIndex() == 0) {
            // Snapshot into the actor's displayed stat block (0x10..0xC8).
            actor->mMove = *obj->getMove();
        } else {
            u32 fl = (obj->getMove())->mFlags[0].flags;
            if (fl & 0x80000000) {
                actor->mMove.mFlags[0].flags |= fl;
            } else {
                actor->mMove.mFlags[1].flags |= fl;
            }
        }

        // Per-member move snapshot at actor + v2A8()*0xBC + 0xCC.
        *(cf::CActorMove*)(&actor->items[obj->getMoveIndex()]) =
            *(const cf::CActorMove*)slot;

        if (slot->mFlags[1].flags & 0x1000) {
            actor->mStatusIds[0] = 0;
            actor->mMove.mFlags[1].flags |= 0x40001000;
            actor->mStatusIds[1] = 0;
        }

        // Round base+variance to the nearest int and accumulate.
        accumulateMoveDamage(*outDamage, slot);
        obj->pushMove();

        if (slot->mAttackerHp < 0.0f) break;
        idx++;
    }

    // Final snapshot into the 0x2A4 target block.
    obj->resetMoveIndex();
    cf::CActorMove* src = obj->getMove();
    cf::CActorMove* dst = obj->getSelectedMove();
    *dst = *src;

    if (*outDamage < 0.0f) *outDamage = 0.0f;
    if (*outFlag > 1) actor->mMove.mDamage = *outDamage;
}

// ---- spreadChainArtsHits (0x800EA63C) --------------------------------------------
// Chain-arts hit spread: refreshes the arts rows, then for each player action
// found in the (0x20, 0x800) enum list emits chain events (0x35 arts / 0x13
// counter) and re-installs the AI slot via BtlDmg_FilterNotifyDamage.
void cf::CBattleManager::spreadChainArtsHits(cf::CfObjectActor* target, cf::CfObjectActor* attacker, cf::CActorMove* move) {
    s32 out14, out10;
    f32 out0c;
    cf::CBattleStateEntry ev;
    u32 sid;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {                       // 0x800EA664 (lis r3,0x400)
        target->clearTimedStatuses();
        return;
    }

    // 0x800EA68C: status-id via the +4 holder, then the 0x2000000 gate
    {
        cf::CObjectState* holder4 = target->mObjectState;
        sid = *holder4->getStateData();
        if (testActorStatus(target, &sid, 0x02000000)) return;
    }

target->resetBattleValues();                            // slot 0xC8 (0x800EA6C0)

    if (attacker != nullptr && (target->mKindFlags & cf::CfObject::KIND_ENE)) {
        // 0x800EA6E8: find target in the this+8 list, then the 0x800EA71C call
        _reslist_node<cf::CfObjectActor*>* s = mActorList1.mStartNodePtr;
        _reslist_node<cf::CfObjectActor*>* c;
        for (c = s->mNext; c != s && c->mItem != target; c = c->mNext) {}
        // retail: the D9978 call fires when the target was NOT found in the list
        if (c == s) {
            registerBattleActor(target);
        }
    }

    if (attacker == nullptr) {                               // 0x800EA720
        s32 subId = target->CObjectParam_getTargetId();
        attacker = MapFx_ResolveOwner(findObjectById(subId));
    }

    if (attacker != nullptr &&
        (attacker->mKindFlags & cf::CfObject::KIND_PC) &&
        (target->mKindFlags & cf::CfObject::KIND_ENE)) {  // 0x800EA748
        if (!(target->mActorFlags & 0x04000000)) {
            // 0x800EA778: refresh the eight arts rows
            for (s32 i = 1; i <= 8; i++) {
                s32 flag = (move != nullptr)
                    ? (s32)((move->mFlags[0].flags >> 14) & 1)
                    : 0;
                cf::CtrlObjectParamEntry* arts = CtrlObjectParam_GetCharEntry((u16)i);
                arts->runPartyArtsFlow(
                    ((cf::CActorParam*)target)->getExp(),
                    ((cf::CActorParam*)target)->getAp(),
                    ((cf::CActorParam*)target)->getLevel(), flag, 0, 0);
            }
        }

        // 0x800EA80C: count the mActorList3 members (sentinel at self+0x48)
        {
            _reslist_node<cf::CfObjectActor*>* cur;
            s32 cnt = 0;
            _reslist_node<cf::CfObjectActor*>* sentinel = mActorList3.mStartNodePtr;
            for (cur = sentinel->mNext; cur != sentinel; cur = cur->mNext) { cnt++; }
            if (cnt <= 1) {
                CCharVoiceMan_FlagBattleActiveVoice();
                SysWinLog_PollBattleStart();
                cf::CHelpManager::sInstance->dispatchScenarioHelp();
            } else if (attacker->mKindFlags & cf::CfObject::KIND_PC) {
                // ---- 0x800EA854: enum-list walk ----
                CfEnumListHolder holder;
                holder.get()->startEnumObjects(0x20, 0x800);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* obj = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    cf::CfObjectActor* listActor = obj;
                    if (obj == attacker) {                       // 0x800EA8A0
                        if (((cf::CActorParam*)obj)->getStatusTable() &&       // called twice (retail)
                            ((cf::CActorParam*)obj)->getStatusTable()->QuerySumMaxFloat(0x35, &out14, &out10, &out0c) &&
                            (s32)ml::math::mtRand(100) < out10) {
                            // 0x800EA908: propagate the (0x35, 0x1000) chain event
                            // to every listed actor.
                            std::memset(&ev, 0, sizeof(ev));
                            ev.mValue = out14;
                            ev.mTimeLeft = out0c;
                            ev.mId = 2;
                            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                                cf::CfObjectActor* sub = MapFx_ResolveOwner(holder.get()->getObjectAt(j));
                                ev.mGiverId = sub->mObjectId;
                                ev.mSourceKey = 0x35;
                                ev.mSource = 0x1000;
                                ev.mFlags |= 0x1800;
                                cf::CBattleManager::spInstance->func_800EC918(0, sub, &ev, 0);
                                BtlDmg_FilterNotifyDamage(sub->mObjectId, 0x35, 9);
                            }
                        }
                    }
                    if (listActor != attacker) {                       // 0x800EA9A8
                        if (listActor->getStatusTable() &&
                            listActor->getStatusTable()->QuerySumFloat(0x13, &out14, &out0c)) {
                            // 0x800EA9F8: counter event (0x5A / 0x13)
                            std::memset(&ev, 0, sizeof(ev));
                            ev.mValue = out14;
                            ev.mTimeLeft = out0c;
                            ev.mId = 0x5A;
                            ev.mGiverId = listActor->mObjectId;
                            ev.mSourceKey = 0x13;
                            ev.mSource = 0x1000;
                            ev.mFlags |= 0x1800;
                            cf::CBattleManager::spInstance->func_800EC918(0, listActor, &ev, 0);
                            BtlDmg_FilterNotifyDamage(listActor->mObjectId, 0x13, 9);
                        }
                    }
                }
            }
        }
    } else {
        // 0x800EAA88: target is a player -- rescue via the help manager
        if (target->mKindFlags & cf::CfObject::KIND_PC) {
            cf::CHelpManager::sInstance->updateBattleHelpState(target);
        }
    }

    // 0x800EAAA0: shared tail
    CCharVoiceMan_TriggerBattleOrPlainVoice(target);
    target->dispatchItemLoad(0x2000000);
}

// Iterates through one of the actor lists (mActorList3 for the flags&2 path,
// else mActorList2) and broadcasts the arts-damage triple (arg2/arg3/arg4 as
// floats) to every idle actor; when arg5 == 1 the broadcast is gated on the
// actor's sub-object id (vtable slot 0x4C) matching arg6.
// Spreads hate (arg2/arg3/arg4 as floats) from target to every idle actor on
// the opposing list (mActorList3 when target is a party member, else
// mActorList2); with checkId == 1 only actors whose sub-object id matches id.
void cf::CBattleManager::broadcastBattleDamage(cf::CfObjectActor* target, s32 arg2, s32 arg3, s32 arg4, s32 checkId, u32 id) {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) {
        return;
    }

    if (target->isStatusActive(0x101)) {
        if (arg2 != 0) arg2 = 1;
        if (arg3 != 0) arg3 = 1;
        if (arg4 != 0) arg4 = 1;
    }

    if (target->mKindFlags & cf::CfObject::KIND_PC) {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin();
             it != mActorList3.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && obj->isDead() == 0) {
                if (checkId == 1) {
                    u32 targetId = obj->CObjectParam_getTargetId();
                    if (targetId == id) {
                        obj->addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                    }
                } else {
                    obj->addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                }
            }
        }
    } else {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList2.begin();
             it != mActorList2.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && obj->isDead() == 0) {
                if (checkId == 1) {
                    u32 targetId = obj->CObjectParam_getTargetId();
                    if (targetId == id) {
                        obj->addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                    }
                } else {
                    obj->addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                }
            }
        }
    }
}
// Iterates through a list of actors based on flags in arg1.
// For each actor not matching arg1, calls vtable[0x2C8] with arg1->+0x3f10.
void cf::CBattleManager::sendActorEvent(cf::CfObjectActor* arg1) {
    if (arg1 == nullptr) return;

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) return;

    // Iterate through one of the actor lists, calling vtable[0x2C8] on each
    // actor that doesn't match arg1, with arg1->mObjectId as the argument.
    // The list choice depends on arg1->mKindFlags bit 0x02.
    if (arg1->mKindFlags & cf::CfObject::KIND_PC) {
        _reslist_node<cf::CfObjectActor*>* cur = mActorList3.mStartNodePtr->mNext;
        while (cur != mActorList3.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            if (actor != arg1) {
                actor->clearHate(arg1->mObjectId);
            }
            cur = cur->mNext;
        }
    } else {
        _reslist_node<cf::CfObjectActor*>* cur = mActorList2.mStartNodePtr->mNext;
        while (cur != mActorList2.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            if (actor != arg1) {
                actor->clearHate(arg1->mObjectId);
            }
            cur = cur->mNext;
        }
    }
}
// First actor in mActorList1, or null when the list is empty.
cf::CfObjectActor* cf::CBattleManager::getFirstActor() {
    // Retail reloads the head after the empty() test (no CSE with the inline
    // accessor), so the item is read straight off the node.
    if (mActorList1.empty()) return nullptr;
    return mActorList1.mStartNodePtr->mNext->mItem;
}
// The mActorList1 actor after the one whose CfObject part is obj, or null.
cf::CfObjectActor* cf::CBattleManager::getNextActor(CfObject* obj) {
    if (obj == nullptr) return nullptr;

    _reslist_node<CfObjectActor*>* sentinel = mActorList1.mStartNodePtr;
    _reslist_node<CfObjectActor*>* cur = sentinel->mNext;
    while (cur != sentinel && static_cast<CfObject*>(cur->mItem) != obj)
        cur = cur->mNext;
    if (cur != sentinel) {
        _reslist_node<CfObjectActor*>* next = cur->mNext;
        if (next != sentinel) return next->mItem;
    }
    return nullptr;
}
int cf::CBattleManager::CBattleMan_TickVision(cf::CfObjectActor* obj, cf::CActorMove* move) {
    return mVision.tryEngageVisionCutscene(obj, move);
}
int cf::CBattleManager::CBattleMan_QueryVision(cf::CfObjectActor* obj, cf::CfObjectActor* obj2) {
    if (cf::CBattleManager::spInstance != nullptr) {
        return mVision.setupVisionEngagement(obj, obj2);
    }
    return 0;
}
cf::CVisionSub* cf::CBattleManager::CBattleMan_FetchVisionObj() {
    return cf::CBattleManager::spInstance ? mVision.getActiveSub() : 0;
}
void cf::CBattleManager::CBattleMan_SetTimers(float a, float b, unsigned long c) {
    unk88 = b;
    unk8C = c;
    unk90 = a;
    refreshBattleActors(a, c);
}
void cf::CBattleManager::CBattleMan_ResetTimer() {
    unk88 = 0.0f;
    refreshBattleActors(1.0f, unk8C);
}
// Mirror vtable routing slots 0x88 and 0x5C4 through MWCC's canonical r12
// virtual-call sequence (cf. ActorVtableMirror). All other slots are unused
// placeholders declared against the enum-cast objects' real vtables.
// ---- refreshBattleActors (0x800EAF6C) --------------------------------------------
// Update dispatch for the battle-manager refresh flags (bits 0x1 player list,
// 0x2 player pairs, 0x4 vision actors, 0x8 enemy scene, 0x10 raygun, 0x20 /
// 0x40 targeted filters). Each enabled step re-filters an enum list created by
// __ct__16CfEnumListHolderFv and broadcasts the given value over vtable slot 0x88 on the
// matching objects.
void cf::CBattleManager::refreshBattleActors(f32 value, int flags) {

    if (flags & 0x8) {                                       // 0x800EAF78
        gmScene->setTimeScale(value);
    }

    CfEnumListHolder h1;
    {
        CfEnumListHolder h2;

        if (flags & 0x1) {                                       // 0x800EAFAC
            h1.get()->startEnumObjects(0x408, 0);
            for (u32 i = 0; i < h1.get()->mObjList.mCount; i++) {
                cf::CfObject* o = (cf::CfObject*)h1.get()->getObjectAt(i);
                cf::CfObjectModel* c = dynamic_cast<cf::CfObjectModel*>(o);
                ((cf::CfObject*)c)->setActSpeed((float)value);
            }
        }

        if (flags & 0x2) {                                       // 0x800EB020
            h1.get()->startEnumObjects((0x40 << 16) + 0x320, 1);
            h2.get()->startEnumObjects(0x80000, 0);
            for (u32 i = 0; i < h1.get()->mObjList.mCount; i++) {
                cf::CfObject* o = (cf::CfObject*)h1.get()->getObjectAt(i);
                cf::CfObjectModel* actorObj = dynamic_cast<cf::CfObjectModel*>(o);
                ((cf::CfObject*)actorObj)->setActSpeed((float)value);
                for (u32 j = 0; j < h2.get()->mObjList.mCount; j++) {
                    cf::CfObject* o2 = (cf::CfObject*)h2.get()->getObjectAt(j);
                    cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(o2);
                    if (typeObj->mCaster == actorObj)
                        ((cf::CfObject*)typeObj)->setActSpeed((float)value);
                    cf::CfObjectActor* a = MapFx_ResolveOwner(findObjectById((s32)(uintptr_t)actorObj));
                    if (a != nullptr) {
                        u32 b = a->mPartnerId;
                        if (b != 0) {
                            cf::CfObjectMove* c = static_cast<cf::CfObjectMove*>(MapFx_ResolveOwner(findObjectById((s32)(uintptr_t)b)));
                            if (typeObj->mCaster == c)
                                ((cf::CfObject*)typeObj)->setActSpeed((float)value);
                        }
                    }
                }
            }
        }

        if (flags & 0x10) {                                      // 0x800EB170
            getEffectTask()->field_0x6C = value;
        }

        if (flags & 0x20) {                                      // 0x800EB180
            h1.get()->startEnumObjects(0x80000, 0);
            for (u32 i = 0; i < h1.get()->mObjList.mCount; i++) {
                cf::CfObject* o = (cf::CfObject*)h1.get()->getObjectAt(i);
                cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(o);
                // int local over the u16 field: retail emits a zero-extending
                // lhz but signed cmpi chains.
                int t = typeObj->mDataIndex;
                // 0x800EB1CC: four type ranges trigger the broadcast. Written as
                // a sparse switch so MWCC lowers it to the same binary-search
                // comparison tree as retail.
                switch (t) {
                case 0x3D: case 0x3E: case 0x3F: case 0x40: case 0x41:
                case 0x42: case 0x43: case 0x44: case 0x45: case 0x46:
                case 0x47: case 0x48: case 0x49: case 0x4A: case 0x4B:
                case 0x4C:
                case 0x51: case 0x52: case 0x53: case 0x54: case 0x55:
                case 0x56: case 0x57: case 0x58: case 0x59:
                case 0x65: case 0x66:
                case 0x79: case 0x7A: case 0x7B: case 0x7C: case 0x7D:
                    ((cf::CfObject*)typeObj)->setActSpeed((float)value);
                    break;
                default:
                    break;
                }
            }
        }

        if (flags & 0x40) {                                      // 0x800EB244
            h1.get()->startEnumObjects(0x80000, 0);
            for (u32 i = 0; i < h1.get()->mObjList.mCount; i++) {
                cf::CfObject* o = (cf::CfObject*)h1.get()->getObjectAt(i);
                cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(o);
                int t = typeObj->mDataIndex;
                if ((u32)(t - 0xA1) <= 3 || (u32)(t - 0xC0) <= 2 || t == 0xB8)
                    ((cf::CfObject*)typeObj)->setActSpeed((float)value);
            }
        }

        if (flags & 0x4) {                                       // 0x800EB2DC
            cf::CVisionSub* vision;
            if (cf::CBattleManager::spInstance != 0) {
                vision = mVision.getActiveSub();
            } else {
                vision = nullptr;
            }
            if (vision != nullptr) {
                cf::CfObjectActor* ownerA = MapFx_ResolveOwner(findObjectById((s32)vision->mActorId));
                cf::CfObjectActor* ownerB = MapFx_ResolveOwner(findObjectById((s32)vision->mTargetId));
    ownerA->setActSpeed((float)value);
    ownerB->setActSpeed((float)value);
                h2.get()->startEnumObjects(0x80000, 0);
                for (u32 i = 0; i < h2.get()->mObjList.mCount; i++) {
                    cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(static_cast<cf::CfObject*>(h2.get()->getObjectAt(i)));
                    // Match the cast object's +0x9C pointer against either vision
                    // actor (or its embedded move sub-object at +0x3E9C).
                    if (typeObj->mCaster == static_cast<cf::CfObjectMove*>(ownerA) ||
                        typeObj->mCaster == static_cast<cf::CfObjectMove*>(ownerB))
                        ((cf::CfObject*)typeObj)->setActSpeed((float)value);
                    if (ownerA != nullptr) {
                        u32 b = ownerA->mPartnerId;
                        if (b != 0) {
                            cf::CfObjectMove* c = static_cast<cf::CfObjectMove*>(MapFx_ResolveOwner(findObjectById((s32)(uintptr_t)b)));
                            if (typeObj->mCaster == c)
                                ((cf::CfObject*)typeObj)->setActSpeed((float)value);
                        }
                    }
                }
            }
        }

    }
}
void cf::CBattleManager::CBattleMan_EmitVisionEvent(cf::CfObjectEff* effect) {
    mVision.detachVisionEffect(effect);
}

void cf::CBattleManager::fireActorEvent918(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, u32 id, u32 arg) {
    event->mGiverId = actor->mObjectId;
    event->mSourceKey = id;
    event->mSource = 0x1000;
    event->mFlags |= 0x1800;
    cf::CBattleManager::spInstance->func_800EC918(0, actor, event, 0);
    if (id != 0) {
        BtlDmg_FilterNotifyDamage(actor->mObjectId, id, 9);
    }
}

// ---------------------------------------------------------------------------
// emitBattleMoveEvents
// ---------------------------------------------------------------------------
s32 cf::CBattleManager::emitBattleMoveEvents(cf::CfObjectActor* actorA /*r25*/, cf::CfObjectActor* actorB /*r26*/, cf::CBattleStateEntry* evt /*r27*/, cf::CActorMove* stat /*r28*/) {
    // ---- Prologue: classifier object of actorA (used by cmd 213/263). ----
    cf::CActorStats* a224 = actorA->getCurrentStats();   // r30 (kept across the whole body)
    actorB->getCurrentStats();                // result discarded by retail

    // ---- Sub-object / event fixups. ----
    cf::CAttackParam* subObj = (cf::CAttackParam*)evt->mSourceKey;  // r29
    if (subObj == nullptr && stat != nullptr) {
        subObj = (cf::CAttackParam*)stat->mArts;
    }
    if (stat != nullptr) {
        evt->mMoveSerial = stat->mSerial;
    }

    // ---- Game-state gate. ----
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000)) return 0;

    // ---- Actor gates. ----
    if (actorB->isDead()) return 0;
    if (stat != nullptr && (stat->mFlags[1].flags & 0x1000)) return 0;

    // ---- Sub8 art-state gates (pre-switch). ----
    if (actorB->hasAntiState((u32)(evt->mId))) goto fail_1000;

    if (actorB->hasResiState((u32)(evt->mId))) {
        // ---- "Hit chance" threshold block. ----
        s32 threshold = 50;                                // r31
        if (evt->mId == 18) {
            s32 type = actorB->mSize;
            if (type == 1) threshold = 20;
            if (type == 2) threshold -= 20;
            if (type == 3) threshold += 20;
            if (type == 4) threshold += 50;
            if (type == 5) threshold += 50;
            if (actorB->mActorFlags & 0x100) threshold += 30;
            if (mChain.isBattleType()) threshold = 0;
        }
        if (stat != nullptr) {
            if ((s32)stat->mRolls[11] % 100 < threshold) goto fail_10;
        } else {
            if (ml::math::mtRand(100) < threshold) return 0;
        }
    }

    // ---- Skill 39 block (cmd 17 / same-actor exception). ----
    if (actorB->isStatusActive(39) != nullptr) {
        if (actorB != actorA || evt->mId != 17) {
            if (isBattleEventKind1(evt->mId)) {
                cf::CBattleStateEntry* e = actorB->findStatusEntry(39);
                if (e != nullptr) {
                    s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
                    if (roll < e->mValue) goto fail_10;
                }
            }
        }
    }

    // ---- Skill 206 block (physical-attack + stat bit 11 gate). ----
    if (actorB->isStatusActive(206) != nullptr) {
        if (stat != nullptr && (stat->mFlags[1].flags & 0x800)) {
            if (isBattleStatusKind1(evt->mId)) {
                cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->findTopStatusEntry(206);
                if (e->mValue >= (s32)subObj->getArtsLevel()) {
                    stat->mFlags[0].flags |= 0x80002000;
                    goto fail_10;
                }
            }
        }
    }

    // ---- Classifier state checks (two inlined copies). ----
    {
        int sel = classifyBattleCommand(evt->mId);   // r31
        cf::CActorStats* bs = actorB->getCurrentStats();
        if (resistTest(bs, 1, sel, 150)) goto fail_1000;
        if (resistTest(bs, 0, sel, 100)) {
            if (stat != nullptr) {
                if ((s32)stat->mRolls[10] % 100 < 50) goto fail_10;
            } else {
                if (ml::math::mtRand(100) < 50) goto fail_10;
            }
        }
    }

    // ---- Physical-attack + stat-124 value block. ----
    if (actorB->getStatusTable() != nullptr) {
        s32 val;
        if (stat != nullptr) {
            if (isBattleStatusKind1(evt->mId) &&
                actorB->getStatusTable()->GetSum(124, &val) &&
                (s32)stat->mRolls[12] < val) goto fail_10;
        } else {
            if (isBattleStatusKind1(evt->mId) &&
                actorB->getStatusTable()->GetSum(124, &val) &&
                ml::math::mtRand(100) < val) goto fail_10;
        }
    }

    // ========================================================================
    // Big dispatch on the command id (u16 at evt+0x0C).
    // ========================================================================
    switch (evt->mId) {

    // ---- cmd 17: skill 34 roll (same-actor exception). ----
    case 17:
        if (actorB->isStatusActive(34) != nullptr) {
            if (actorB != actorA) {
                cf::CBattleStateEntry* e = actorB->findStatusEntry(34);
                s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
                if (roll < e->mValue) goto fail_10;
            }
        }
        break;

    // ---- cmd 4: skill 21 roll. ----
    case 4:
        if (actorB->isStatusActive(21) != nullptr) {
            cf::CBattleStateEntry* e = actorB->findStatusEntry(21);
            s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
            if (roll < e->mValue) goto fail_10;
        }
        break;

    // ---- cmd 5: no-op (retail -> default). ----
    case 5:
        break;

    // ---- cmd 9: skill 26 roll. ----
    case 9:
        if (actorB->isStatusActive(26) != nullptr) {
            cf::CBattleStateEntry* e = actorB->findStatusEntry(26);
            s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
            if (roll < e->mValue) goto fail_10;
        }
        break;

    // ---- cmd 6: skill 23 roll. ----
    case 6:
        if (actorB->isStatusActive(23) != nullptr) {
            cf::CBattleStateEntry* e = actorB->findStatusEntry(23);
            s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
            if (roll < e->mValue) goto fail_10;
        }
        break;

    // ---- cmd 7: skill 24 roll. ----
    case 7:
        if (actorB->isStatusActive(24) != nullptr) {
            cf::CBattleStateEntry* e = actorB->findStatusEntry(24);
            s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
            if (roll < e->mValue) goto fail_10;
        }
        break;

    // ---- cmd 8: no-op (retail -> default). ----
    case 8:
        break;

    // ---- cmd 10: no-op (retail -> default). ----
    case 10:
        break;

    // ---- cmd 19: skill 36 roll. ----
    case 19:
        if (actorB->isStatusActive(36) != nullptr) {
            cf::CBattleStateEntry* e = actorB->findStatusEntry(36);
            s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
            if (roll < e->mValue) goto fail_10;
        }
        break;

    // ---- cmd 11: skill 28 roll. ----
    case 11:
        if (actorB->isStatusActive(28) != nullptr) {
            cf::CBattleStateEntry* e = actorB->findStatusEntry(28);
            s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
            if (roll < e->mValue) goto fail_10;
        }
        break;

    // ---- cmd 12: skill 29 roll. ----
    case 12:
        if (actorB->isStatusActive(29) != nullptr) {
            cf::CBattleStateEntry* e = actorB->findStatusEntry(29);
            s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
            if (roll < e->mValue) goto fail_10;
        }
        break;

    // ---- cmd 227: chain-break / recursive re-dispatch. ----
    case 227: {
        if (((u32)actorA & 3) != 0) break;
        if ((u32)actorA < 0x80000000u) break;
        if ((u32)actorA >= 0x93800000u) break;
        if (((u32)actorB & 3) != 0) break;
        if ((u32)actorB < 0x80000000u) break;
        if ((u32)actorB >= 0x93800000u) break;

        cf::CActorMove* a298 = actorA->getMove();                       // r31
        u32 brk = 0;                                             // r29
        if (*actorB->getDownGuard() == 7) brk = 1;
        s32 d = (s32)actorB->getLevel() - (s32)actorA->getLevel();   // r30/r3
        if (d > 10) brk = 1;

        if (brk == 0 && !hasStatus(actorB, 0x802) &&
            actorB->isStatusActive(50) == nullptr) {
            // power table by enemy type (retail f29 loads).
            f32 power = 0.0f;
            s32 type = actorB->mSize;
            if (type == 1) power = 75.0f;
            else if (type == 2) power = 50.0f;
            else if (type == 3) power = 25.0f;
            else if (type == 4) power = 15.0f;
            else if (type == 5) power = 10.0f;
            else if (type == 6) power = 0.0f;
            cf::CAttackParam* sub = a298->mArts;
            if (((u32)sub & 3) == 0 && (u32)sub >= 0x80000000u && (u32)sub < 0x93800000u) {
                power += 2.5f * (f32)sub->getArtsLevel();
            }
            s32 roll = IsValidPtr(stat) ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
            if ((s32)power <= roll) brk = 1;
        } else {
            brk = 1;
        }

        // Recursive event: a struct copy of *evt (retail copies all 13 words),
        // then the id/value overrides.
        cf::CBattleStateEntry buf = *evt;
        buf.mId = 16;
        buf.mTimeLeft = (f32)evt->mValue;
        buf.mValue = 3;

        if (brk) {
            buf.mId = 6;
            if (!emitBattleMoveEvents(actorA, actorB, &buf, stat)) goto fail_10;
        } else {
            buf.mFlags |= 0x800;
            if (emitBattleMoveEvents(actorA, actorB, &buf, stat) == 0) {
                buf.mFlags &= ~0x800;
                buf.mId = 6;
                if (!emitBattleMoveEvents(actorA, actorB, &buf, stat)) goto fail_10;
            }
        }
        break;
    }

    // ---- cmd 16: "talent art" handler (retail 0x13E48). ----
    case 16: {
        if (hasStatus(actorB, 0xA)) {
            if (actorB->getMove()->mFlags[1].flags & 0x08000000) goto fail;
        }
        if (actorB->mKindFlags & cf::CfObject::KIND_PC) {
            if (mActorList3.size() == 0) goto fail;
        }
        if (actorA != nullptr) {
            cf::CActorMove* tgt = stat != nullptr ? stat : actorA->getMove();   // r31
            if (tgt->mFlags[0].flags & 4) goto fail;
            if (tgt->mFlags[0].flags & 2) goto fail;
            if (hasStatus(actorB, 0x802)) goto fail;
            if (!(evt->mValue & 4)) {
                u32 r = 0;                                   // r29
                if (*actorB->getDownGuard() & 8) r = 1;
                if (actorB->isStatusActive(58) != nullptr) r = 1;
                if (actorB->isStatusActive(50) != nullptr) r = 1;
                if (r) goto fail_1000;
            }
            u32 r = 0;                                       // r29
            if (!(evt->mValue & 5)) {
                if (actorB->isStatusActive(33) != nullptr) {
                    cf::CBattleStateEntry* e = actorB->findStatusEntry(33);
                    s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
                    if (roll < e->mValue) r = 1;
                }
                if (actorB->mActorFlags & 0x80) {
                    if (!(tgt->mFlags[0].flags & 0x4000)) r = 1;
                }
            }
            if (!(evt->mValue & 6)) {
                if (actorB->isStatusActive(18) == nullptr &&
                    actorB->isStatusActive(16) == nullptr &&
                    (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                if (r) goto fail_10;
            }
        } else {
            if (hasStatus(actorB, 0x802)) goto fail;
            if (!(evt->mValue & 4)) {
                u32 r = 0;
                if (*actorB->getDownGuard() & 8) r = 1;
                if (actorB->isStatusActive(58) != nullptr) r = 1;
                if (actorB->isStatusActive(50) != nullptr) r = 1;
                if (r) goto fail_1000;
            }
            u32 r = 0;                                       // r30
            if (!(evt->mValue & 5)) {
                if (actorB->isStatusActive(33) != nullptr) {
                    cf::CBattleStateEntry* e = actorB->findStatusEntry(33);
                    s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
                    if (roll < e->mValue) goto fail_10;
                }
            }
            if (!(evt->mValue & 6)) {
                if (actorB->isStatusActive(18) == nullptr &&
                    actorB->isStatusActive(16) == nullptr &&
                    (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                if (r) goto fail_10;
            }
        }
        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    // ---- cmd 15: "break-art" handler (retail 0x141D0). ----
    case 15: {
        if (hasStatus(actorB, 0xA)) {
            if (actorB->getMove()->mFlags[1].flags & 0x08000000) goto fail;
        }
        if (actorB->mKindFlags & cf::CfObject::KIND_PC) {
            // mActorList3 node count (sentinel at this+0x48).
            if (mActorList3.size() == 0) goto fail;
        }
        if (actorA != nullptr) {
            cf::CActorMove* tgt = stat != nullptr ? stat : actorA->getMove();   // r31
            if (tgt->mFlags[0].flags & 4) goto fail;
            if (tgt->mFlags[0].flags & 2) goto fail;
            if (hasStatus(actorB, 0x802)) goto fail;
            if (!(evt->mFlags & 0x80)) {
                if (!(evt->mValue & 4)) {
                    u32 r = 0;                                   // r29
                    if (*actorB->getFaintGuard() & 8) r = 1;
                    if (actorB->isStatusActive(59) != nullptr) r = 1;
                    if (actorB->isStatusActive(50) != nullptr) r = 1;
                    if (r) goto fail_10;
                }
                u32 r = 0;                                       // r29
                if (!(evt->mValue & 5)) {
                    if (actorB->isStatusActive(32) != nullptr) {
                        cf::CBattleStateEntry* e = actorB->findStatusEntry(32);
                        s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
                        if (roll < e->mValue) r = 1;
                    }
                    if (actorB->mActorFlags & 0x80) {
                        if (!(tgt->mFlags[0].flags & 0x4000)) r = 1;
                    }
                }
                if (!(evt->mValue & 6)) {
                    if (actorB->isStatusActive(16) == nullptr && (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                    if (r) goto fail_10;
                }
                // Skill 154/155 power scaling of evt->+0x20.
                if (actorA->isStatusActive(154) != nullptr) {
                    s32 v = actorA->findStatusEntry(154)->mValue;
                    f32 ratio = (f32)v / 100.0f;
                    evt->mTimeLeft = evt->mTimeLeft * (1.0f + ratio);
                } else if (actorA->isStatusActive(155) != nullptr) {
                    s32 v = actorA->findStatusEntry(155)->mValue;
                    f32 ratio = (f32)v / 100.0f;
                    evt->mTimeLeft = evt->mTimeLeft / (1.0f + ratio);
                }
            }
        } else {
            if (hasStatus(actorB, 0x802)) goto fail;
            if (actorB->isStatusActive(50) != nullptr) goto fail;
            if (!(evt->mFlags & 0x80)) {
                if (!(evt->mValue & 4)) {
                    u32 r = 0;
                    if (*actorB->getFaintGuard() & 8) r = 1;
                    if (actorB->isStatusActive(59) != nullptr) r = 1;
                    if (actorB->isStatusActive(50) != nullptr) r = 1;
                    if (r) goto fail_10;
                }
                u32 r = 0;                                       // r30
                if (!(evt->mValue & 5)) {
                    if (actorB->isStatusActive(32) != nullptr) {
                        cf::CBattleStateEntry* e = actorB->findStatusEntry(32);
                        s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
                        if (roll < e->mValue) r = 1;
                    }
                }
                if (!(evt->mValue & 6)) {
                    if (actorB->isStatusActive(16) == nullptr && (actorB->mKindFlags & cf::CfObject::KIND_ENE)) r = 1;
                    if (r) goto fail_10;
                }
            }
        }
        evt->mSourceKey = 0;
        evt->mGiverId = 0;
        break;
    }

    // ---- cmd 18: no-op (retail -> default). ----
    case 18:
        break;

    // ---- cmd 102-105: retail 0x800ECAF8.. one skill each (134/136/138/140). ----
    case 102:
        if (actorB->isStatusActive(134) != nullptr) {
            if (actorB->findStatusEntry(134)->mValue >= 100) goto fail_10;
        }
        break;
    case 103:
        if (actorB->isStatusActive(136) != nullptr) {
            if (actorB->findStatusEntry(136)->mValue >= 100) goto fail_10;
        }
        break;
    case 104:
        if (actorB->isStatusActive(138) != nullptr) {
            if (actorB->findStatusEntry(138)->mValue >= 100) goto fail_10;
        }
        break;
    case 105:
        if (actorB->isStatusActive(140) != nullptr) {
            if (actorB->findStatusEntry(140)->mValue >= 100) goto fail_10;
        }
        break;

    // ---- cmd 82: retail 0x800ECBB8. ----
    case 82:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x7B)) goto fail_10;
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    // ---- cmd 84: retail 0x800ECC20. ----
    case 84:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x7D)) goto fail_10;
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    // ---- cmds 83, 87: retail 0x800ECC88. ----
    case 83:
    case 87:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    // ---- cmds 60, 61: retail 0x800ECCCC. ----
    case 60:
    case 61:
        if (actorB->getStatusTable() != nullptr) {
            if (actorB->getStatusTable()->TestBit(0x66)) goto fail_10;
        }
        break;

    // ---- cmd 220: skill 38 roll + stat/vision updates. ----
    case 220:
        if (actorB->isStatusActive(38) != nullptr) {
            cf::CBattleStateEntry* e = actorB->findStatusEntry(38);
            s32 roll = stat != nullptr ? (s32)stat->mRolls[12] : ml::math::mtRand(100);
            if (roll < e->mValue) goto fail_10;
        }
        if (stat != nullptr) {
            if ((s32)stat->mRolls[11] % 100 >= evt->mValue) goto fail;
            // Both arms of the sub-object type split are identical in retail
            // (0x148C0 and 0x14904); kept as two blocks to mirror the codegen.
            if (subObj != nullptr && (int)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
                if (actorA != actorB) {
                    if (stat->mDamage < actorB->getMaxHp()) stat->mDamage = actorB->getMaxHp();
                }
            } else {
                if (actorA != actorB) {
                    if (stat->mDamage < actorB->getMaxHp()) stat->mDamage = actorB->getMaxHp();
                }
            }
        } else {
            if (ml::math::mtRand(100) >= evt->mValue) goto fail_10;
        }
        if (stat != nullptr) {
            stat->mFlags[0].flags |= 0x90000000;
            actorB->isStatusActive(252);
            actorB->isStatusActive(256);
        }
        break;

    // ---- cmd 223: damage span calculation (retail 0x800ECE70). ----
    case 223: {
        if (stat == nullptr) break;
        s32 span = (s32)evt->mValue2 - evt->mValue + 1;
        s32 base = evt->mValue + ((s32)stat->mRolls[11] % span);       // r29
        stat->mAddedDamage = (f32)base;
        base *= stat->mDamageRate + calcBattleDamage(actorA, actorA, stat);
        stat->unk64 = (f32)base;
        break;
    }

    // ---- cmd 224: damage calculation via sub-object art levels (0x14A1C). ----
    case 224: {
        if (stat == nullptr) break;
        s32 base = subObj->getStatusValue();   // r29
        base = (s32)(0.01f * ((f32)base * actorB->getMaxHp()));
        stat->mAddedDamage = (f32)base;
        base *= stat->mDamageRate + calcBattleDamage(actorA, actorA, stat);
        stat->unk64 = (f32)base;
        break;
    }

    // ---- cmds 213, 263: knock-back / damage multiplier calculation. ----
    case 213:
    case 263: {
        if (stat == nullptr) break;
        s16 mult = a224->atkEth;                            // r30
        // f29 = 0.01f * (f32)stat->unk84[0]   (kept live across the vfunc calls)
        f32 scaled = 0.01f * (f32)(s32)stat->mRolls[0];
        // first vfunc_C: art level of sub-object +0x84 vtable[0x0C]
        s32 v1 = subObj->getRate(0);       // r31
        // second vfunc_C: recompute level (retail calls it again)
        s32 v2 = subObj->getRate(1);
        // scaled *= (v2 - v1)
        f32 power = scaled * (f32)(v2 - v1);
        // round-half-away-from-zero (retail: +0.5 / -0.5 doubles + fctiwz)
        f64 rnd = power > 0.0f ? 0.5 : -0.5;
        f32 rounded = (f32)(s32)(power + rnd);                          // f29
        // recompute v2 with a THIRD vfunc_C call, then store the new power.
        s32 v2b = subObj->getRate(0);
        f32 pct = 0.01f * (rounded + (f32)v2b);
        stat->mDamage = (f32)mult * pct;
        // accumulate from the damage helper.
        f32 dmg = calcBattleDamage(actorA, actorB, stat);
        f32 total = stat->mDamageRate + dmg;
        if (actorA->mKindFlags & cf::CfObject::KIND_PC) {
            if (actorA->mDataIndex == 5) {
                s16 bonus = subObj->mTp;
                f32 gauge = actorA->getTp();
                s32 v = (s32)(gauge + (f32)bonus);
                if (v < 0) v = 0;
                else if (v > 100) v = 100;
                total += (f32)(50 - v) / 200.0f;
            }
        }
        if (subObj->mStType == 263) {
            s32 count = 0;
            for (f32 x = 0.0f; x < 32.0f; x += 1.0f) {
                if (actorB->getDebuffEntry((int)x)->mId != 0) count++;
            }
            total += 0.1f * (f32)count;
        }
        if (actorA->mKindFlags & cf::CfObject::KIND_PC) {
            s32 idx = actorA->getTensionLevel();
            if ((s32)stat->mRolls[5] % 100 < sStatusCountTable[idx]) {
                total += 0.25f;
                stat->mFlags[0].flags |= 0x80000200;
            }
        }
        stat->mDamage *= total;
        stat->mDamage *= -1.0f;
        break;
    }

    // ---- no-op cases and the default dispatch straight to 0x14DD4. ----
    default:
        break;
    }

    // ---- Shared default block (retail 0x14DD4): vision sub-object command
    // recording. Reached by every case `break` AND the default case.
    {
        cf::CVisionSub* vobj = cf::CBattleManager::spInstance != 0 ? mVision.getActiveSub() : nullptr;
        if (vobj != nullptr && actorA != nullptr) {
            if (actorA->mObjectId == vobj->mActorId &&
                actorB->mObjectId == vobj->mTargetId) {
                if (evt->mGroup == 0 || (evt->mFlags & 2)) {
                    if (evt->mId != 220 && isBattleStatusKind1(evt->mId)) {
                        if (vobj->mStatusIds[0] == 0) {
                            vobj->mStatusIds[0] = evt->mId;
                        } else {
                            vobj->mStatusIds[1] = evt->mId;
                        }
                    }
                }
            }
        }
    }
    return 1;

fail_10:
    // retail 0x14E7C
    if (stat != nullptr) stat->mFlags[0].flags |= 0x80000010;
    return 0;

fail_1000:
    // retail 0x14E9C
    if (stat != nullptr) stat->mFlags[0].flags |= 0x80001000;
    return 0;

fail:
    return 0;
}

void cf::CBattleManager::runBattleEvent(cf::CfObjectActor* accessor, cf::CBattleStateEntry* event, cf::CActorMove* target) {
    func_800EC918(0, accessor, event, target);
}
#pragma push
#pragma inline_max_size(10000)
#pragma inline_max_total_size(100000)

s32 cf::CBattleManager::func_800EC918(cf::CfObjectActor* pc, cf::CfObjectActor* acc, cf::CBattleStateEntry* evt, cf::CActorMove* tgt) {
    f32 power = 0.0f;
    cf::CAttackParam* artsData = nullptr;
    u32 objId;
    u16 artsId;

    if (tgt != nullptr) {
        artsData = tgt->mArts;
    }

    // evt->unk2C = tgt->unk80
    if (tgt != nullptr) {
        evt->mMoveSerial = tgt->mSerial;
    }

    // ---- Guard 1: game flag 0x1000 ----
    {
        // (real cf::CfGameManager::getInstance() declaration in its header)
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000)) {
            return 0;
        }
    }

    // ---- Guard 2: actor vfunc 0x2BC ----
    {
        if (acc->isDead()) {
            return 0;
        }
    }

    // ---- Guard 3: actor state disallows battle-event processing ----
    if (acc->mActorFlags & 0x08000000) {
        return 0;
    }

    // ---- Guard 4: Confirmation gate (flag 0x04000000) ----
    {
        // (real cf::CfGameManager::getInstance() declaration in its header)
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
            bool rejectsConfirmation = false;

            {
                if (!mVision.isState(&cf::CVision::runVisionTierWindows)) {
                    if (!mVision.isState(&cf::CVision::gateVisionByFusionParam)) {
                        rejectsConfirmation = true;
                    }
                }
            }

            if (rejectsConfirmation) {
                return 0;
            }

            evt->mFlags |= 0x10;
        }
    }

    // ---- Entry fixups ----
    if (isBattleEventKind3(evt->mId)) {
        if (evt->mGiverId == 0 || acc->mObjectId == evt->mGiverId) {
            u32 stagingId = acc->mHeldStatusId;
            if (stagingId != 0) {
                acc->clearStatusId(stagingId);
            }
        }
    }

    // ---- Counter-attack block ----
    if (artsData != nullptr && tgt != nullptr && pc != nullptr) {
        power = CBattleMan_ApplyStatusRate(pc, tgt);

        if (evt->mGroup == 0 || (evt->mFlags & 0x2)) {
            if (isBattleStatusKind1(evt->mId)) {
                u16 artsId = artsData->mHate;
                s32 level = pc->getLevel();
                s32 product = (s32)artsId * (level + 14);
                f32 fprod = (f32)product;
                acc->addHate(pc, 0.0f, power * fprod, 0.0f);

            } else if (isBattleEventKind3(evt->mId)) {
                u16 artsId = artsData->mHate;
                s32 level = pc->getLevel();
                s32 product = (s32)artsId * (level + 14);
                s32 damage = (s32)(power * (f32)product);
                this->broadcastBattleDamage(pc, 0, damage, 0, 1, acc->mObjectId);

            } else if (isBattleStatusKind0(evt->mId)) {
                if (evt->mGroup == 0) {
                    u16 artsId = artsData->mHate;
                    s32 level = pc->getLevel();
                    s32 product = (s32)artsId * (level + 14);
                    s32 damage = (s32)(power * (f32)product);
                    this->broadcastBattleDamage(pc, 0, damage, 0, 1, acc->mObjectId);
                }
            }
        }
    }

    // ---- subAccessor vfunc 0x80 ----
    {
        if (acc->hasAntiState(evt->mId)) {
            return applyHitStop9(acc, evt, tgt);
        }
    }

    // ---- subAccessor vfunc 0x88 ----
    {
        if (acc->hasResiState(evt->mId)) {
            bool resisted = false;
            s32 resistanceChance = 0x32;

            if (evt->mId == 0x12) {
                s32 f15E4 = acc->mSize;
                if (f15E4 == 1) resistanceChance = 0x14;
                if (f15E4 == 2) resistanceChance -= 0x14;
                if (f15E4 == 3) resistanceChance += 0x14;
                if (f15E4 == 4) resistanceChance += 0x32;
                if (f15E4 == 5) resistanceChance += 0x32;

                if (acc->mActorFlags & 0x100) {
                    resistanceChance += 0x1E;
                }

                if (mChain.isBattleType()) resistanceChance = 0;
            }

            if (tgt != nullptr) {
                if ((s32)tgt->mRolls[11] % 100 < resistanceChance) {
                    resisted = true;
                    tgt->mFlags[0].flags |= 0x80000010;
                }
            } else {
                if (ml::math::mtRand(100) < resistanceChance) resisted = true;
            }

            if (resisted) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
    }

    // ---- Status check: 0x27 ----
    if (acc->isStatusActive(0x27)) {
        if (!(acc == pc && evt->mId == 0x11)) {
            if (isBattleEventKind1(evt->mId)) {
                cf::CBattleStateEntry* entry27 = acc->findStatusEntry(0x27);
                if (entry27 != nullptr) {
                    s32 rollVal2;
                    if (tgt != nullptr) {
                        rollVal2 = (s32)tgt->mRolls[12];
                    } else {
                        rollVal2 = ml::math::mtRand(100);
                    }
                    s32 rate = entry27->mValue;
                    if (rollVal2 < rate) {
                        return applyHitStop10(acc, evt, tgt);
                    }
                }
            }
        }
    }

    // ---- Status check: 0xCE ----
    if (acc->isStatusActive(0xCE) && tgt != nullptr && (tgt->mFlags[1].flags & 0x800) &&
        isBattleStatusKind1(evt->mId)) {
        cf::CBattleStateEntry* entryCE = (cf::CBattleStateEntry*)acc->findTopStatusEntry(0xCE);
        if (entryCE->mValue >= artsData->getArtsLevel()) {
            tgt->mFlags[0].flags |= 0x80002000;
            return applyHitStop10(acc, evt, tgt);
        }
    }

    // ---- classifyBattleCommand result gate: categories 1-3 test the resist
    // bits, 4-9 a resist value (>= threshold forces the gate) then the bit.
    int sel = classifyBattleCommand(evt->mId);
    cf::CActorStats* bs = acc->getCurrentStats();
    if (resistTest(bs, 1, sel, 150)) return 0;
    if (resistTest(bs, 0, sel, 100)) {
        if (tgt != nullptr) {
            if ((s32)tgt->mRolls[10] % 100 < 50) return applyHitStop10(acc, evt, tgt);
        } else {
            if (ml::math::mtRand(100) < 50) return applyHitStop10(acc, evt, tgt);
        }
    }

    // ---- Stat multiplier: 0x75 ----
    if (pc != nullptr) {
        cf::CActorParamStatusTable* statObj = pc->getStatusTable();
        if (statObj != nullptr) {
            if (isBattleEventKind3(evt->mId)) {
                s32 stackVal;
                if (pc->getStatusTable()->GetSum(0x75, &stackVal)) {
                    f32 statMul = (f32)stackVal;
                    evt->mTimeLeft += statMul;
                }
            }
        }
    }

    // ---- Stat multiplier: 0x7C ----
    if (acc->getStatusTable() != nullptr) {
        s32 stackVal2;
        if (tgt != nullptr) {
            if (isBattleStatusKind1(evt->mId) &&
                acc->getStatusTable()->GetSum(0x7C, &stackVal2) &&
                (s32)tgt->mRolls[12] < stackVal2) {
                return applyHitStop10(acc, evt, tgt);
            }
        } else {
            if (isBattleStatusKind1(evt->mId) &&
                acc->getStatusTable()->GetSum(0x7C, &stackVal2) &&
                ml::math::mtRand(100) < stackVal2) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
    }

    // ---- isBattleStatusKind0 check + CCharVoiceMan_EnqueueBattleEventVoice ----
    if (isBattleStatusKind0(evt->mId)) {
        CCharVoiceMan_EnqueueBattleEventVoice(acc, pc, tgt);
    }

    // ================================================================
    // MAIN DISPATCH: switch (evt->unk0C - 4)
    // jumptable at lbl_eu_8052B79C; default falls to shared tail.
    // ================================================================

    switch (evt->mId) {

    case 17: {
        // Skill roll: status 0x22 (resist/evade gate)
        if (acc->isStatusActive(0x22)) {
            if (acc != pc) {  // cmplw r24,r23; beq
                cf::CBattleStateEntry* entry22 = acc->findStatusEntry(0x22);
                s32 rollVal;
                if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
                else rollVal = ml::math::mtRand(100);
                s32 rate = entry22->mValue;
                if (rollVal < rate) {
                    return applyHitStop10(acc, evt, tgt);
                }
            }
        }

        // Clear status 0x11 through the sub-acc
        if (acc->isStatusActive(0x11)) {
            acc->clearStatusId(0x11);   // lwz r12,8(r24); lwz r12,0x20(r12); bctrl
        }

        s32 initialValue = evt->mValue;
        if (initialValue != 0) break;         // bne .L_800F4000
        if (evt->mValue2 != 0) break;       // bne .L_800F4000

        // Preserve the original for the follow-up, then process the primary
        // event in place.
        cf::CBattleStateEntry case17Followup = *evt;
        evt->mValue = pc->mObjectId;

        if (tgt != nullptr && (tgt->mFlags[1].flags & 1)) {  // clrlwi. 0,0,31
            evt->mValue2 = 1;
        }

        s32 subResult = func_800EC918(pc, acc, evt, tgt);
        if (!subResult) {                       // beq 0x800EE0B4
            return applyHitStop10(acc, evt, tgt);
        }

        // Rebind acc's driver impl (CfObjectImpl slot 0x70) to pc's actor id.
        acc->mImpl->rebindHandler(pc->mObjectId);

        // If the acc's sub-identifier object == player 0 -> HUD refresh
        cf::CfObjectMove* subIdent = static_cast<cf::CfObjectMove*>(acc);
        if (subIdent == cf::CfGameManager::getPlayer(0)) {
            Selector_GetInstance()->updateFilter((unsigned int)(pc)->mObjectId);
        }

        // Second half: only when the tgt lacks bit0 of field_78
        if (tgt == nullptr || !(tgt->mFlags[1].flags & 1)) {
            case17Followup.mId = 0x11;
            case17Followup.mValue = acc->mObjectId;
            case17Followup.mFlags |= 0x800;

            func_800EC918(pc, pc, &case17Followup, tgt);

            // Rebind pc's driver impl to acc's actor id.
            pc->mImpl->rebindHandler(acc->mObjectId);

            cf::CfObjectMove* pcSubIdent = static_cast<cf::CfObjectMove*>(pc);
            if (pcSubIdent == cf::CfGameManager::getPlayer(0)) {
                Selector_GetInstance()->updateFilter((unsigned int)(acc)->mObjectId);
            }
        }
        return 1;                               // li r3,1; b .L_800F41D4
    }

    case 4: {
        if (acc->isStatusActive(0x15)) {
            cf::CBattleStateEntry* entry15 = acc->findStatusEntry(0x15);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
            else rollVal = ml::math::mtRand(100);
            s32 rate = entry15->mValue;
            if (rollVal < rate) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        // .L_800EE200
        evt->mGroup = evt->mId;      // lhz r3,0xc(r25); sth r3,0x2e(r25)
        cf::CBattleStateEntry case4Followup = *evt;
        evt->mFlags |= 2;
        case4Followup.mId = 5;
        func_800EC918(pc, acc, &case4Followup, tgt);
        break;                                  // b .L_800F4000
    }

    case 9: {
        if (acc->isStatusActive(0x1A)) {
            cf::CBattleStateEntry* entry1A = acc->findStatusEntry(0x1A);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry1A->mValue) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 6: {
        if (acc->isStatusActive(0x17)) {
            cf::CBattleStateEntry* entry17 = acc->findStatusEntry(0x17);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry17->mValue) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 7: {
        if (acc->isStatusActive(0x18)) {
            cf::CBattleStateEntry* entry18 = acc->findStatusEntry(0x18);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry18->mValue) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 19: {
        if (acc->isStatusActive(0x24)) {
            cf::CBattleStateEntry* entry24 = acc->findStatusEntry(0x24);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry24->mValue) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 11: {
        if (acc->isStatusActive(0x1C)) {
            cf::CBattleStateEntry* entry1C = acc->findStatusEntry(0x1C);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry1C->mValue) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 12: {
        if (acc->isStatusActive(0x1D)) {
            cf::CBattleStateEntry* entry1D = acc->findStatusEntry(0x1D);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry1D->mValue) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 147: {
        if (evt->mTimeLeft == 0.0f) {            // fcmpu cr0, f1(0.0), f0; bne tail
            evt->mTimeLeft = 5.0f;               // lfs f0, 80666E6C; stfs 0x20(r25)
        }
        break;                                  // b .L_800F4000
    }

    case 280: {
        u32 fmt = acc->mGroupId >> 4;                 // lhz + srawi r3,r3,4
        u16 artsId = (u16)evt->mValue;                     // clrlwi r4, r0, 16
        CPartsChange_SubmitSpawnRequest(fmt, artsId);
        break;                                  // b .L_800F4000
    }

    case 299: {
        // bl getInstance (result unused), then lis r3, 0x400 (0x04000000)
        if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
            CfWeather_setArea(evt->mValue);       // lwz r3,0x10(r25); bl CfWeather_setArea
        }
        break;                                  // b .L_800F4000
    }

    case 227: {
        if (pc == nullptr) break;               // cmpwi r23,0; beq .L_800F4000

        // r15 = pc->getMove() (stat object); r16 = flag
        cf::CActorMove* pcStat = pc->getMove();      // 0x800EE538
        s32 flag = 0;                           // li r16, 0

        // acc->vf324()[0] == 7 (u16)
        if (*acc->getDownGuard() == 7) flag = 1;  // lhz + cmplwi 7

        s32 d = (s32)acc->getLevel() - (s32)pc->getLevel();
        if (d > 10) flag = 1;

        if (flag == 0 && !hasStatus(acc, 0x802) && !acc->isStatusActive(0x32)) {
            // power base by acc->unk15E4, plus 2.5 per arts level.
            f32 power = 0.0f;
            s32 state = acc->mSize;
            if (state == 1) power = 75.0f;
            else if (state == 2) power = 50.0f;
            else if (state == 3) power = 25.0f;
            else if (state == 4) power = 15.0f;
            else if (state == 5) power = 10.0f;
            else if (state == 6) power = 0.0f;
            cf::CAttackParam* pcArts = pcStat->mArts;
            if (pcArts != nullptr) {
                power += 2.5f * (f32)pcArts->getArtsLevel();
            }
            s32 rollVal = tgt != nullptr ? (s32)tgt->mRolls[12] : ml::math::mtRand(100);
            if ((s32)power <= rollVal) flag = 1;
        } else {
            flag = 1;
        }

        cf::CBattleStateEntry case227Event = *evt;
        case227Event.mId = 0x10;
        case227Event.mTimeLeft = (f32)evt->mValue;
        case227Event.mValue = 3;

        if (flag) {                             // cmpwi r16,0; beq .L_800EE798
            case227Event.mId = 6;
            if (func_800EC918(pc, acc, &case227Event, tgt)) {
                break;
            }
            return 0;
        }

        // .L_800EE798 -- flag == 0 path
        case227Event.mFlags |= 0x2000;
        if (func_800EC918(pc, acc, &case227Event, tgt)) {
            break;
        }
        case227Event.mId = 6;
        if (func_800EC918(pc, acc, &case227Event, tgt)) {
            break;
        }
        return 0;                               // li r3,0; b .L_800F41D4
    }

    case 16: {
        if (hasStatus(acc, 0xA)) {       // beq .L_800EE84C
            cf::CActorMove* accStat = acc->getMove();   // acc->getMove()
            if (accStat->mFlags[1].flags & 0x08000000) {  // rlwinm. 0,0,4,4
                return 0;                               // li r3,0; b .L_800F41D4
            }
        }

        // acc->mKindFlags & cf::CfObject::KIND_PC -> walk self->0x48 list; empty -> return 0
        if (acc->mKindFlags & cf::CfObject::KIND_PC) {               // rlwinm. 0,0,30,30; beq
            if (mActorList3.size() == 0) {               // reslist walk count; cmpwi 0
                return 0;                               // li r3,0; b .L_800F41D4
            }
        }

        // .L_800EE888 -- pc != nullptr main branch; r14 = tgt ? tgt : pc->getMove()
        if (pc != nullptr) {
            cf::CActorMove* targetStats;
            if (tgt != nullptr) targetStats = tgt; // mr r14, r26
            else targetStats = pc->getMove();              // pc->getMove()

            // Retail lays the shared `return 0` after this body.
            if (!(targetStats->mFlags[0].flags & 0x4) && !(targetStats->mFlags[0].flags & 0x2)) {
                if (!(evt->mValue & 0x4)) {                // rlwinm. 0,0,29,29; bne .L_800EE950
                    // Menu gate: vf324()[0] & 0x8, status 0x3A, status 0x32
                    s32 menuFlag = 0;                       // li r15, 0
                    if (*acc->getDownGuard() & 0x8) menuFlag = 1;  // rlwinm. 0,0,28,28
                    if (acc->isStatusActive(0x3A)) menuFlag = 1;
                    if (acc->isStatusActive(0x32)) menuFlag = 1;
                    if (menuFlag) {                         // cmpwi r15,0; beq .L_800EE950
                        return applyHitStop9(acc, evt, targetStats);
                    }
                }

                // .L_800EE950 -- roll gate (runs even when field_10 & 0x4)
                s32 rollFlag = 0;                           // li r15, 0
                if (!(evt->mValue & 0x5)) {                // andi. r0, r0, 0x5; bne .L_800EE9C8
                    if (acc->isStatusActive(0x21)) {
                        cf::CBattleStateEntry* entry21 = acc->findStatusEntry(0x21);
                        s32 rollVal;
                        if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
                        else rollVal = ml::math::mtRand(100);
                        if (rollVal < entry21->mValue) rollFlag = 1;
                    }
                    if ((acc->mActorFlags & 0x80) &&    // rlwinm. 0,0,24,24; beq
                        !(targetStats->mFlags[0].flags & 0x4000)) {  // rlwinm. 0,0,17,17; bne
                        rollFlag = 1;
                    }
                }
                if (!(evt->mValue & 0x6)) {                // rlwinm. 0,0,29,30; bne .L_800EEA2C
                    if (!acc->isStatusActive(0x12) &&
                        !acc->isStatusActive(0x10)) {
                        if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;  // rlwinm. 0,0,29,29
                    }
                    if (rollFlag) {                             // cmpwi r15,0; beq .L_800EEA2C
                        return applyHitStop10(acc, evt, targetStats);
                    }
                }

                // .L_800EEA2C -- pc skills 0x9C (multiply) / 0x9D (divide)
                if (pc->isStatusActive(0x9C)) {
                    cf::CBattleStateEntry* entry9C = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x9C);
                    evt->mTimeLeft *= 1.0f + (f32)entry9C->mValue / 100.0f;
                } else if (pc->isStatusActive(0x9D)) {
                    cf::CBattleStateEntry* entry9D = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x9D);
                    evt->mTimeLeft /= 1.0f + (f32)entry9D->mValue / 100.0f;
                }
            } else {
                return 0;
            }
        } else {
            // .L_800EEAE4 -- pc == nullptr branch
            if (!(evt->mValue & 0x4)) {                // rlwinm. 0,0,29,29; bne .L_800EEB68
                s32 menuFlag = 0;                       // li r14, 0
                if (*acc->getDownGuard() & 0x8) menuFlag = 1;
                if (acc->isStatusActive(0x3A)) menuFlag = 1;
                if (acc->isStatusActive(0x32)) menuFlag = 1;
                if (menuFlag) {                         // cmpwi r14,0; beq .L_800EEB68
                    return applyHitStop9(acc, evt, tgt);
                }
            }

            // .L_800EEB68 -- roll gate (no 0x3374 check here)
            s32 rollFlag = 0;                           // li r15, 0
            if (!(evt->mValue & 0x5)) {                // andi. r0, r0, 0x5; bne .L_800EEBC4
                if (acc->isStatusActive(0x21)) {
                    cf::CBattleStateEntry* entry21 = acc->findStatusEntry(0x21);
                    s32 rollVal;
                    if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
                    else rollVal = ml::math::mtRand(100);
                    if (rollVal < entry21->mValue) rollFlag = 1;
                }
            }
            if (!(evt->mValue & 0x6)) {                // rlwinm. 0,0,29,30; bne .L_800EEC28
                if (!acc->isStatusActive(0x12) &&
                    !acc->isStatusActive(0x10)) {
                    if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                }
                if (rollFlag) {                             // cmpwi r15,0; beq .L_800EEC28
                    return applyHitStop10(acc, evt, tgt);
                }
            }
        }

        // .L_800EEC28 -- clear event head, fall to shared tail
        evt->mSourceKey = 0;                               // li r0,0; stw 0x4(r25)
        evt->mGiverId = 0;                               // stw r0, 0x0(r25)
        break;                                          // b .L_800F4000
    }

    case 15: {
        if (hasStatus(acc, 0xA)) {       // beq .L_800EEC94
            cf::CActorMove* accStat = acc->getMove();
            if (accStat->mFlags[1].flags & 0x08000000) {
                return 0;                               // li r3,0; b .L_800F41D4
            }
        }

        if (acc->mKindFlags & cf::CfObject::KIND_PC) {               // rlwinm. 0,0,30,30; beq .L_800EECD0
            if (mActorList3.size() == 0) {               // reslist walk count; cmpwi 0
                return 0;                               // li r3,0; b .L_800F41D4
            }
        }

        // .L_800EECD0 -- pc != nullptr main branch
        if (pc != nullptr) {
            cf::CActorMove* targetStats;
            if (tgt != nullptr) targetStats = tgt; // mr r14, r26
            else targetStats = pc->getMove();              // pc->getMove()

            if (!(targetStats->mFlags[0].flags & 0x4) && !(targetStats->mFlags[0].flags & 0x2)) {
                // field_30 & 0x80 -> skip everything, clear + tail (.L_800EF0A4)
                if (!(evt->mFlags & 0x80)) {               // rlwinm. 0,0,24,24; bne .L_800EF0A4
                    if (!(evt->mValue & 0x4)) {            // rlwinm. 0,0,29,29; bne .L_800EEDA4
                        // Menu gate: vf320()[0] & 0x8, status 0x3B, status 0x32
                        s32 menuFlag = 0;                   // li r15, 0
                        if (*acc->getFaintGuard() & 0x8) menuFlag = 1;  // rlwinm. 0,0,28,28
                        if (acc->isStatusActive(0x3B)) menuFlag = 1;
                        if (acc->isStatusActive(0x32)) menuFlag = 1;
                        if (menuFlag) {                     // cmpwi r15,0; beq .L_800EEDA4
                            return applyHitStop9(acc, evt, targetStats);
                        }
                    }

                    // .L_800EEDA4 -- roll gate (runs even when field_10 & 0x4)
                    s32 rollFlag = 0;                       // li r15, 0
                    if (!(evt->mValue & 0x5)) {            // andi. r0, r0, 0x5; bne .L_800EEE1C
                        if (acc->isStatusActive(0x20)) {
                            cf::CBattleStateEntry* entry20 = acc->findStatusEntry(0x20);
                            s32 rollVal;
                            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
                            else rollVal = ml::math::mtRand(100);
                            if (rollVal < entry20->mValue) rollFlag = 1;
                        }
                        if ((acc->mActorFlags & 0x80) &&      // .L_800EEE00
                            !(targetStats->mFlags[0].flags & 0x4000)) {
                            rollFlag = 1;
                        }
                    }
                    if (!(evt->mValue & 0x6)) {            // rlwinm. 0,0,29,30; bne .L_800EEE7C
                        if (!acc->isStatusActive(0x10)) {
                            if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                        }
                        if (rollFlag) {                         // cmpwi r15,0; beq .L_800EEE7C
                            targetStats->mFlags[0].flags |= 0x80000010;  // oris 0x8000; ori 0x10
                            return applyHitStop10(acc, evt, tgt);
                        }
                    }

                    // .L_800EEE7C -- pc skills 0x9A (multiply) / 0x9B (divide)
                    if (pc->isStatusActive(0x9A)) {
                        cf::CBattleStateEntry* entry9A = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x9A);
                        evt->mTimeLeft *= 1.0f + (f32)entry9A->mValue / 100.0f;
                    } else if (pc->isStatusActive(0x9B)) {
                        cf::CBattleStateEntry* entry9B = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x9B);
                        evt->mTimeLeft /= 1.0f + (f32)entry9B->mValue / 100.0f;
                    }
                }
            } else {
                return 0;                               // .L_800EEF2C: li r3,0
            }
        } else {
            // .L_800EEF34 -- pc == nullptr branch
            if (!acc->isStatusActive(0x32)) {
                if (!(evt->mFlags & 0x80)) {               // rlwinm. 0,0,24,24; bne .L_800EF0A4
                    if (!(evt->mValue & 0x4)) {            // rlwinm. 0,0,29,29; bne .L_800EEFD8
                        s32 menuFlag = 0;                   // li r14, 0
                        if (*acc->getFaintGuard() & 0x8) menuFlag = 1;
                        if (acc->isStatusActive(0x3B)) menuFlag = 1;
                        if (acc->isStatusActive(0x32)) menuFlag = 1;
                        if (menuFlag) {                     // cmpwi r14,0; beq .L_800EEFD8
                            return applyHitStop9(acc, evt, tgt);
                        }
                    }

                    // .L_800EEFD8 -- roll gate (no 0x3374 check)
                    s32 rollFlag = 0;                       // li r15, 0
                    if (!(evt->mValue & 0x5)) {            // andi. r0, r0, 0x5; bne .L_800EF034
                        if (acc->isStatusActive(0x20)) {
                            cf::CBattleStateEntry* entry20 = acc->findStatusEntry(0x20);
                            s32 rollVal;
                            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];
                            else rollVal = ml::math::mtRand(100);
                            if (rollVal < entry20->mValue) rollFlag = 1;
                        }
                    }
                    if (!(evt->mValue & 0x6)) {            // rlwinm. 0,0,29,30; bne .L_800EF0A4
                        if (!acc->isStatusActive(0x10)) {
                            if (acc->mKindFlags & cf::CfObject::KIND_ENE) rollFlag = 1;
                        }
                        if (rollFlag) {                         // cmpwi r15,0; beq .L_800EF0A4
                            if (tgt != nullptr) {            // cmpwi r26,0; beq .L_800EF084
                                tgt->mFlags[0].flags |= 0x80000010;  // oris 0x8000; ori 0x10; stw
                            }
                            return applyHitStop10(acc, evt, tgt);
                        }
                    }
                }
            } else {
                return 0;                               // .L_800EF09C: li r3,0
            }
        }

        // .L_800EF0A4 -- clear event head, fall to shared tail
        evt->mSourceKey = 0;                               // li r0,0; stw 0x4(r25)
        evt->mGiverId = 0;                               // stw r0, 0x0(r25)
        break;                                          // b .L_800F4000
    }

    case 102: {
        if (acc->isStatusActive(0x86)) {
            cf::CBattleStateEntry* entry86 = acc->findStatusEntry(0x86);
            if (entry86->mValue >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        // .L_800EF0F8 -- field_10 = (s32)((f64)field_10 * round(sum)/100)
        if (evt->mSource != 0x8000 && tgt != nullptr) {  // cmplwi 0x8000; beq / cmpwi r26; beq
            f32 sum = tgt->mDamage + tgt->mAddedDamage;  // fadds f1, f2, f1
            s32 roundVal;
            if (sum < 0.0f) {
                roundVal = 0;
            } else if (tgt->mFlags[0].flags & 0x80) {
                roundVal = 0;                               // li r0, 0
            } else {
                roundVal = (s32)((f64)sum + (sum > 0.0f ? 0.5 : -0.5));
            }
            evt->mValue = (s32)((f32)evt->mValue *
                                 ((f32)roundVal / 100.0f));  // fsubs+fdivs+fmuls+fctiwz
        }

        // .L_800EF1A4 -- pc skill 0x85: field_10 += field_10/100 * entry
        if (pc != nullptr && pc->isStatusActive(0x85)) {
            cf::CBattleStateEntry* entry85 = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x85);
            s32 entryVal = entry85->mValue;
            evt->mValue = (s32)(((f32)evt->mValue / 100.0f) *
                                 (f32)entryVal + (f32)evt->mValue);  // fmadds + fctiwz
        }
        break;                                          // b .L_800F4000
    }

    case 103: {
        if (acc->isStatusActive(0x88)) {
            cf::CBattleStateEntry* entry88 = acc->findStatusEntry(0x88);
            if (entry88->mValue >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->mSource != 0x8000 && tgt != nullptr) {
            f32 sum = tgt->mDamage + tgt->mAddedDamage;
            s32 roundVal;
            if (sum < 0.0f) {
                roundVal = 0;
            } else if (tgt->mFlags[0].flags & 0x80) {
                roundVal = 0;
            } else {
                roundVal = (s32)((f64)sum + (sum > 0.0f ? 0.5 : -0.5));
            }
            evt->mValue = (s32)((f32)evt->mValue *
                                 ((f32)roundVal / 100.0f));  // fsubs+fdivs+fmuls+fctiwz
        }

        if (pc != nullptr && pc->isStatusActive(0x87)) {
            cf::CBattleStateEntry* entry87 = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x87);
            s32 entryVal = entry87->mValue;
            evt->mValue = (s32)(((f32)evt->mValue / 100.0f) *
                                 (f32)entryVal + (f32)evt->mValue);
        }
        if (pc != nullptr && pc->getStatusTable() != nullptr) {
            s32 bonus;
            if (pc->getStatusTable()->GetSum(0x80, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;                                          // b .L_800F4000
    }

    case 104: {
        if (acc->isStatusActive(0x8A)) {
            cf::CBattleStateEntry* entry8A = acc->findStatusEntry(0x8A);
            if (entry8A->mValue >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->mSource != 0x8000 && tgt != nullptr) {
            f32 sum = tgt->mDamage + tgt->mAddedDamage;
            s32 roundVal;
            if (sum < 0.0f) {
                roundVal = 0;
            } else if (tgt->mFlags[0].flags & 0x80) {
                roundVal = 0;
            } else {
                roundVal = (s32)((f64)sum + (sum > 0.0f ? 0.5 : -0.5));
            }
            evt->mValue = (s32)((f32)evt->mValue *
                                 ((f32)roundVal / 100.0f));  // fsubs+fdivs+fmuls+fctiwz
        }

        if (pc != nullptr && pc->isStatusActive(0x89)) {
            cf::CBattleStateEntry* entry89 = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x89);
            s32 entryVal = entry89->mValue;
            evt->mValue = (s32)(((f32)evt->mValue / 100.0f) *
                                 (f32)entryVal + (f32)evt->mValue);
        }
        if (pc != nullptr && pc->getStatusTable() != nullptr) {
            s32 bonus;
            if (pc->getStatusTable()->GetSum(0x7F, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;                                          // b .L_800F4000
    }

    case 105: {
        if (acc->isStatusActive(0x8C)) {
            cf::CBattleStateEntry* entry8C = acc->findStatusEntry(0x8C);
            if (entry8C->mValue >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->mSource != 0x8000 && tgt != nullptr) {
            f32 sum = tgt->mDamage + tgt->mAddedDamage;
            s32 roundVal;
            if (sum < 0.0f) {
                roundVal = 0;
            } else if (tgt->mFlags[0].flags & 0x80) {
                roundVal = 0;
            } else {
                roundVal = (s32)((f64)sum + (sum > 0.0f ? 0.5 : -0.5));
            }
            evt->mValue = (s32)((f32)evt->mValue *
                                 ((f32)roundVal / 100.0f));  // fsubs+fdivs+fmuls+fctiwz
        }

        if (pc != nullptr && pc->isStatusActive(0x8B)) {
            cf::CBattleStateEntry* entry8B = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x8B);
            s32 entryVal = entry8B->mValue;
            evt->mValue = (s32)(((f32)evt->mValue / 100.0f) *
                                 (f32)entryVal + (f32)evt->mValue);
        }
        if (pc != nullptr && pc->getStatusTable() != nullptr) {
            s32 bonus;
            if (pc->getStatusTable()->GetSum(0x81, &bonus)) {
                evt->mTimeLeft += (f32)bonus;
            }
        }
        break;                                          // b .L_800F4000
    }

    case 106: {
        if (pc != nullptr && pc->isStatusActive(0x4E)) {
            cf::CBattleStateEntry* entry4E = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x4E);
            s32 entryVal = entry4E->mValue;
            evt->mValue = (s32)(((f32)evt->mValue / 100.0f) *
                                 (f32)entryVal + (f32)evt->mValue);  // fmadds + fctiwz
        }
        break;                                          // b .L_800F4000
    }

    case 51: {
        if (artsData != nullptr) {                    // cmpwi r16,0; beq .L_800EF880
            // lbz 0x6f; subi 1; lha 0x4a; mullw; add; mulli 10; sth 0x14
            evt->mValue2 = artsData->getStatusValue() * 10;
        } else {
            // .L_800EF880: acc->getMaxHp() float scale -> field_14
            //   f1 = vf12C(acc); (f32)(s32)field_10 / 100.0f * f1; fctiwz
            evt->mValue2 = (s16)((f32)evt->mValue / 100.0f *
                                 acc->getMaxHp());
        }
        break;                                      // b .L_800F4000
    }

    case 206: {
        if (evt->mValue != 0) break;               // bne .L_800F4000
        if (artsData != nullptr) {                  // beq .L_800F4000
            evt->mValue = artsData->getArtsLevel();          // stw r3, 0x10(r25)
        }
        break;                                      // b .L_800F4000
    }

    case 54: {
        if (artsData != nullptr) {                  // beq .L_800F4000
            // subi r3, r3, 1; lha r0, 0x14(r25); extsh; add; sth
            evt->mValue2 += (s16)(artsData->getArtsLevel() - 1);
        }
        break;                                      // b .L_800F4000
    }

    case 82: {
        if (acc->getStatusTable() != nullptr) {  // beq .L_800F4000
            if (acc->getStatusTable()->TestBit(0x7B)) {
                return applyHitStop10(acc, evt, tgt);
            }
            if (acc->getStatusTable()->TestBit(0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 84: {
        if (acc->getStatusTable() != nullptr) {  // beq .L_800F4000
            if (acc->getStatusTable()->TestBit(0x7D)) {
                return applyHitStop10(acc, evt, tgt);
            }
            if (acc->getStatusTable()->TestBit(0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 83:
    case 87: {
        if (acc->getStatusTable() != nullptr) {  // beq .L_800F4000
            if (acc->getStatusTable()->TestBit(0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 60:

    case 61: {
        if (acc->getStatusTable() != nullptr) {  // beq .L_800F4000
            if (acc->getStatusTable()->TestBit(0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 197: {
        if (acc != nullptr &&                  // cmpwi r24,0; beq tail
            acc->isDead() == 0) {        // bne tail
            f32 factor = 100.0f * CBattleMan_ApplyStatusRate(pc, tgt);  // fmuls f4, f0(100), f1
            // fctiwz((f64)(s32)field * factor) for each field
            evt->mValue = (s32)((f32)evt->mValue * factor);  // stw
            evt->mValue2 = (s16)((f32)(s32)evt->mValue2 * factor);  // sth
            evt->mValue3 = (s16)((f32)(s32)evt->mValue3 * factor);  // sth
        }
        break;                                      // b .L_800F4000
    }

    case 198: {
        f32 factor = 100.0f * CBattleMan_ApplyStatusRate(pc, tgt);
        evt->mValue = (s32)((f32)evt->mValue * factor);
        evt->mValue2 = (s16)((f32)(s32)evt->mValue2 * factor);
        evt->mValue3 = (s16)((f32)(s32)evt->mValue3 * factor);
        break;                                      // b .L_800F4000
    }

    case 212: {
        if (evt->mValue != 0) {                    // beq .L_800EFD60
            // field_10 != 0 path (0x800EFC60..0x800EFD5C)
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x80000000, 0);  // lis r4,0x8000
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                // ((cf::CActorParam*)actorAcc)->findHateEntry(acc->3F10) -> hit result (or 0)
                cf::CActorHate* res = actorAcc->findHateEntry(acc->mObjectId);
                if (res != nullptr) {               // beq .L_800EFD38
                    // Apply the percentage independently to each vector component.
                    res->mFixed *=
                        1.0f - (f32)evt->mValue / 100.0f;
                    res->mTimed1 *=
                        1.0f - (f32)evt->mValue / 100.0f;
                    res->mTimed2 *=
                        1.0f - (f32)evt->mValue / 100.0f;
                }
            }
        } else {
            // .L_800EFD60: field_10 == 0 path
            sendActorEvent(pc);                // mr r3,r22; mr r4,r23; bl
        }
        break;                                      // b .L_800F4000
    }

    case 213:
    case 263: {
        if (acc->isDead() != 0) break;   // bne .L_800F4000
        if (acc->isStatusActive(0x120)) break;  // bne .L_800F4000

        s32 dmgBase = evt->mValue;                     // lwz r17, 0x10(r25)
        if (evt->mSource == 0x8000) {               // cmplwi r0,0x8000; bne .L_800EFDE4
            // calcBattleDamage(pc, acc, tgt); r17 = (s32)((f32)(s32)field_10 * f1)
            dmgBase *= calcBattleDamage(pc, acc, tgt);
        }

        f32 statusRate = CBattleMan_ApplyStatusRate(pc, tgt);        // .L_800EFDE4: fmr f28, f1
        if (pc != nullptr) {                        // cmpwi r23,0; beq .L_800EFE98
            objId = acc->mObjectId;         // lwz r14, 0x3f10(r24)
            f32 prod;
            if (artsData != nullptr) {              // beq .L_800EFE44
                // lhz r15, 0x46(r16); pc->getLevel(); addi +0xe; mullw
                artsId = artsData->mHate;
                s32 level = pc->getLevel();
                prod = statusRate * (f32)((s32)artsId * (level + 14));
            } else {
                prod = 0.0f;                        // .L_800EFE44
            }
            this->broadcastBattleDamage(pc, (s32)(1.25f * (f32)dmgBase * statusRate), (s32)prod, 0, 1, objId);
        }

        // .L_800EFE98: acc->takeDamageValue((f32)(s32)r17, tgt->mFlagsArray[0].flags)
        {
            acc->takeDamageValue((f32)dmgBase, tgt->mFlags[0].flags);  // lwz r4, 0x74(r26)
        }
        break;                                      // b .L_800F4000
    }

    case 214: {
        if (acc->isDead() != 0) {        // beq .L_800F4000 (body runs when != 0)
            // r4 = acc != 0 ? acc + 0x3E9C : acc(0); bindIndexedEffect(0x4C, r4)
            cf::CfObjectMove* obj = acc;
            bindIndexedEffect(0x4C, obj);

            s32 scaleInt = (s32)acc->getMaxHp();  // fctiwz; lwz 0x85c(r1)
            acc->revive(0);            // ecVfAC(acc, 0)

            BtlDmg_SetDamageType(cf::DAMAGE_TYPE_RECOVERY);                       // li r3,3; bl
            BtlDmg_SetDamageDir(0);                       // li r3,0; bl
            BtlDmg_NotifyDamage(acc->mObjectId, scaleInt);  // lwz 3f10; mr r4,r14; bl
        }
        break;                                      // b .L_800F4000
    }

    case 215: {
        if (acc->isDead() != 0) break;   // bne .L_800F4000

        evt->mGroup = evt->mId;          // lhz + sth 0x2e
        cf::CBattleStateEntry case215Event = *evt;
        evt->mFlags |= 2;

        for (s32 i = 0; i < 0x20; i++) {            // li r14,0; cmpwi r14,0x20; blt
            cf::CBattleStateEntry* evt2 = (cf::CBattleStateEntry*)acc->getDebuffEntry(i);  // slot 0x5C
            // prevEventType classifier 0 AND (field_08 & 0x7000) == 0
            if (isBattleEventKind3(evt2->mGroup) == 0 &&
                (evt2->mSource & 0x7000) == 0) {   // rlwinm 17-19
                acc->removeStatusEntry(evt2);   // slot 0x24
            }
        }

        case215Event.mId = 0x27;                    // li r3,0x27; sth 0x770(r1)
        case215Event.mValue = 0x64;                     // li r0,0x64; stw 0x774(r1)
        func_800EC918(pc, acc, &case215Event, tgt);
        break;                                      // b .L_800F4000
    }

    case 216: {
        if (acc->isDead() != 0) break;   // bne .L_800F4000

        s32 slot = evt->mValue;                     // lwz r4, 0x10(r25)
        if (slot == -1) {                            // cmpwi r4,-1; bne .L_800F019C
            // Start at a random slot and wrap through all 32 signed indices.
            s32 start = rand() % 32;
            for (s32 i = 0; i < 0x20; i++) {        // cmpwi r14,0x20; blt
                cf::CBattleStateEntry* evt2 = (cf::CBattleStateEntry*)acc->getBuffEntry((start + i) % 32);
                if (evt2->mId != 0 &&
                    (evt2->mGroup == 0 ||
                     isBattleEventKind3(evt2->mGroup) == 0) &&
                    (evt2->mSource & 0x7000) == 0) {
                    acc->removeStatusEntry(evt2);   // slot 0x24
                    if (evt->mValue2 != 0) {        // lha 0x14; beq tail
                        // pc->addTp((f32)(s32)field_14 * (vf15C(pc)/100))
                        f32 f = pc->getMaxTp() / 100.0f;
                        pc->addTp((f32)(s32)evt->mValue2 * f);
                    }
                    break;   // retail: b .L_800F4000 (success exits the case)
                }
            }
        } else if (slot == 0) {                     // cmpwi r4,0; bne .L_800F0274
            for (s32 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* evt2 = (cf::CBattleStateEntry*)acc->getBuffEntry(i);
                if (evt2->mId != 0 &&
                    (evt2->mGroup == 0 ||
                     isBattleEventKind3(evt2->mGroup) == 0) &&
                    (evt2->mSource & 0x7000) == 0) {
                    if (evt->mValue2 != 0) {        // lha 0x14; beq .L_800F024C
                        f32 f = pc->getMaxTp() / 100.0f;
                        pc->addTp((f32)(s32)evt->mValue2 * f);
                    }
                    acc->removeStatusEntry(evt2);   // slot 0x24
                }
            }
        } else {
            // .L_800F0274: ((cf::CBattleState*)sub)->clearStatusId(field_10) -- clear that status id
            acc->clearStatusId((u32)slot);  // slot 0x20
            if (evt->mValue2 != 0) {                // lha 0x14; beq tail
                f32 f = pc->getMaxTp() / 100.0f;
                pc->addTp((f32)(s32)evt->mValue2 * f);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 217: {
        if (acc->isDead() != 0) break;   // bne .L_800F4000
        acc->clearStatusId(0x111);              // slot 0x20, li r4,0x111
        acc->clearStatusId(0x112);
        acc->clearStatusId(0x113);
        acc->clearStatusId(0x114);
        acc->clearStatusId(0x115);
        break;                                      // b .L_800F4000
    }

    case 218: {
        cf::CfObjectActor* hateOwner = MapFx_ResolveOwner(findObjectById(evt->mGiverId));  // bl 800B708C; bl 8016FE34
        f32 statusRate = CBattleMan_ApplyStatusRate(pc, tgt);        // fmr f28, f1
        s32 product = evt->mValue * (pc->getLevel() + 14);  // mullw
        // acc->addHate(r14, 0.0f, statusRate * (f32)(s32)product, 0.0f)
        acc->addHate(hateOwner, 0.0f, statusRate * (f32)product, 0.0f);
        break;                                      // b .L_800F4000
    }

    case 219: {
        cf::CfObjectActor* hateOwner = MapFx_ResolveOwner(findObjectById(evt->mGiverId));
        // r17 = field_10 * 100 + (level - 1) * 120   (mulli 0x64 / mulli 0x78)
        s32 hateBase = evt->mValue * 100 + (pc->getLevel() - 1) * 120;

        f32 power = CBattleMan_ApplyStatusRate(pc, tgt);        // fmr f28, f1
        if (pc != nullptr) {                        // cmpwi r23,0; beq .L_800F051C
            if (pc->getStatusTable() != nullptr) {    // beq .L_800F051C
                s32 sv;
                // pc->getStatusTable()->GetSum(0x67, &sv) -> f28 += sv/100
                if (pc->getStatusTable()->GetSum(0x67, &sv)) {
                    power += (f32)sv / 100.0f;
                }
                // .L_800F04B0: 0x68 bonus only when acc->3E9C ecVf4C() != pc->3F10
                if (pc->getStatusTable()->GetSum(0x68, &sv)) {
                    objId = pc->mObjectId;
                    u32 targetId = (acc)->CObjectParam_getTargetId();
                    if (targetId != objId) {
                        power += (f32)sv / 100.0f;
                    }
                }
            }
        }
        // .L_800F051C: status 0xEE on pc -> +0.25
        if (pc->isStatusActive(0xEE)) {
            power += 0.25f;                      // lfs 80666E1C; fadds
        }

        // .L_800F0538: r15 = (s32)((f32)(s32)r17 * f28)
        s32 hateTotal = (s32)((f32)hateBase * power);

        if (pc->isStatusActive(0xED)) {
            // .L_800F0570: status 0xED path -- AOE via filtered actor list
            f32 f28b = (artsData != nullptr) ? artsData->mRange
                                             : 0.0f;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x100, 0);  // li r4,0x100; li r5,0

            ml::CVec3* idObj = pc->getPosVector();   // slot 0xAC

            // filterInRange(list, f28b, idObj, 8)
            holder.get()->filterInRange(idObj, 8, f28b);

            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                // ((cf::CActorParam*)actorAcc)->addHate(pc, 0.0f, 0.0f, (f32)(s32)r15)
                actorAcc->addHate(pc, 0.0f, 0.0f, (f32)hateTotal);
            }
        } else {
            // .L_800F0644: acc->addHate(r14, 0.0f, 0.0f, (f32)(s32)r15)
            acc->addHate(hateOwner, 0.0f, 0.0f, (f32)hateTotal);
        }

        // .L_800F0678: pc->setTp(0.0f)
        pc->setTp(0.0f);
        break;                                      // b .L_800F4000
    }

    case 220: {
        // Skill roll: status 0x26
        if (acc->isStatusActive(0x26)) {
            cf::CBattleStateEntry* entry26 = acc->findStatusEntry(0x26);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->mRolls[12];  // cmpwi r26,0
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry26->mValue) {  // cmpw; bge skip
                return applyHitStop10(acc, evt, tgt);
            }
        }

        // .L_800F06F4: tgt != 0 path
        if (tgt != nullptr) {
            // r5 = field_B0; 0x51EB851F fixed-point -> (s32)(field_B0 % 100)
            if ((s32)tgt->mRolls[11] % 100 >= evt->mValue) {  // cmpw; blt .L_800F0734
                return 0;                           // li r3,0; b .L_800F41D4
            }
            // .L_800F0734
            if (artsData != nullptr && (int)artsData->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
                if (pc != acc) {               // cmplw r23,r24; beq .L_800F0780
                    // vf11C(acc, -vf12C(acc))
                    acc->addHp(-acc->getMaxHp());
                } else {
                    acc->setHp(0.0f);  // lfs 0.0; slot 0x118
                }
            } else {
                // .L_800F079C
                if (pc != acc) {               // beq .L_800F07E4
                    if (evt->mFlags & 0x20000) {   // rlwinm 0,14,14; beq .L_800F084C
                        // acc->takeDamageValue(-vf12C(acc), 0x90000000)
                        acc->takeDamageValue(-acc->getMaxHp(), 0x90000000);
                    }
                } else {
                    acc->setHp(0.0f);
                }
            }
        } else {
            // .L_800F0800: tgt == 0 path -- plain rand(100) gate
            if (ml::math::mtRand(100) >= evt->mValue) {
                return 0;                           // li r3,0; b .L_800F41D4
            }
            // .L_800F081C: acc->takeDamageValue(-vf128(acc), 0x90000000)
            acc->takeDamageValue(-acc->getHp(), 0x90000000);
        }

        // .L_800F084C: status 0x33 clear
        if (acc->isStatusActive(0x33)) {
            acc->clearStatusId(0x33);           // slot 0x20
        }
        if (tgt != nullptr) {
            tgt->mFlags[0].flags |= 0x90000000;         // oris r0,r0,0x9000; stw 0x74
            acc->isStatusActive(0xFC);  // results unused
            acc->isStatusActive(0x100);
        }
        // .L_800F08A4: when acc == pc, flag 0x04000000 + event bit 0x800
        if (acc == pc) {                       // cmplw r24,r23; bne tail
            acc->mActorFlags |= 0x04000000;     // oris 0x400
            evt->mFlags |= 0x800;                  // ori 0x800
        }
        break;                                      // b .L_800F4000
    }

    case 221: {
        if (pc == nullptr) break;                   // beq .L_800F4000

        // total = tgt->unk58 + calcBattleDamage(pc, acc, tgt)
        f32 total = tgt->mDamageRate + calcBattleDamage(pc, acc, tgt);

        // r17 = (s32)((f32)(s32)field_10 * vf12C(pc) / 100)
        s32 pcAddedHp = (s32)((f32)evt->mValue * pc->getMaxHp() / 100.0f);
        // r14 = (s32)((f32)(s32)field_14 * vf12C(pc) / 100)  (vf12C called again)
        s32 pcSubHp = (s32)((f32)(s32)evt->mValue2 * pc->getMaxHp() / 100.0f);
        // retail 0x800F097C: r17 is re-scaled by f28 (fmuls f0, f0, f28; fctiwz)
        pcAddedHp *= total;

        acc->addHp((f32)pcAddedHp);   // slot 0x11C on acc
        pc->addHp((f32)(-pcSubHp));      // neg r0,r14 on pc

        f32 dmg = CBattleMan_ApplyStatusRate(pc, tgt);        // fmr f28, f1 (overwrites f28)
        if (pc != nullptr) {                        // cmpwi r23,0; beq tail
            objId = acc->mObjectId;        // lwz r14, 0x3f10(r24)
            f32 prod;
            if (artsData != nullptr) {              // beq .L_800F0A40
                artsId = artsData->mHate;  // lhz r15, 0x46(r16)
                s32 level = pc->getLevel();
                prod = dmg * (f32)((s32)artsId * (level + 14));
            } else {
                prod = 0.0f;                        // .L_800F0A40
            }
            this->broadcastBattleDamage(pc, (s32)(1.25f * (f32)pcAddedHp * dmg), (s32)prod, 0, 1, objId);
        }
        break;                                      // b .L_800F4000
    }

    case 282: {
        if (pc == nullptr) break;                   // beq .L_800F4000
        acc->addTp((f32)evt->mValue);  // slot 0x154
        break;                                      // b .L_800F4000
    }

    case 222: {
        // fmuls f1, f2(field_14), f1(vf12C); fdivs /100; fneg
        acc->addHp(-((f32)(s32)evt->mValue2 * acc->getMaxHp() / 100.0f));
        acc->addTp((f32)evt->mValue);
        break;                                      // b .L_800F4000
    }

    case 269: {
        acc->addHp(-((f32)(s32)evt->mValue2 * acc->getHp() / 100.0f));
        acc->addTp((f32)evt->mValue);
        break;                                      // b .L_800F4000
    }

    case 223: {
        if (pc != nullptr && tgt != nullptr) {   // beq .L_800F0CD0
            if (evt->mSource == 0x8000) {           // cmplwi r0,0x8000; bne .L_800F0C98
                // r14 = field_10 + rand() % (field_14 - field_10 + 1)
                s32 eventHp = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
                acc->addHp((f32)(-eventHp));  // neg r0,r14
                eventHp *= calcBattleDamage(pc, pc, tgt);    // fctiwz
                pc->addHp((f32)eventHp);
            } else {
                // .L_800F0C98: vf11C(pc, field_64); vf11C(acc, -field_60)
                pc->addHp(tgt->unk64);   // lfs f1, 0x64(r26)
                acc->addHp(-tgt->mAddedDamage);  // fneg f1, f0
            }
        } else {
            // .L_800F0CD0 (pc==0 or tgt==0): rand range + field_58 add
            s32 eventHp = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
            acc->addHp((f32)(-eventHp));
            // r14 *= tgt->unk58 + calcBattleDamage(...)
            eventHp *= tgt->mDamageRate + calcBattleDamage(pc, pc, tgt);
            pc->addHp((f32)eventHp);
        }
        break;                                      // b .L_800F4000
    }

    case 224: {
        if (pc != nullptr && tgt != nullptr) {   // beq .L_800F0DCC
            pc->addHp(tgt->unk64);
            acc->addHp(-tgt->mAddedDamage);
        } else {
            // .L_800F0DCC: r14 = (s32)(0.01f * (f32)(s32)field_10 * vf12C(acc))
            s32 eventHp = evt->mValue;
            eventHp = (s32)(0.01f * ((f32)eventHp * acc->getMaxHp()));
            acc->addHp((f32)(-eventHp));
            eventHp *= tgt->mDamageRate + calcBattleDamage(pc, pc, tgt);
            pc->addHp((f32)eventHp);
        }
        break;                                      // b .L_800F4000
    }

    case 225: {
        if (tgt != nullptr) {                    // beq .L_800F4000
            // f1 = 0.01f * field_5C * (f32)(s32)field_10
            f32 v = 0.01f * (tgt->mDamage * (f32)evt->mValue);
            // fcmpo vs 0.0; fadd +/-0.5 (f64); fctiwz -- round to nearest
            s32 eventHp = (s32)((f64)v + ((v > 0.0f) ? 0.5 : -0.5));
            f32 f = calcBattleDamage(pc, pc, tgt);
            s32 scaledHp = (s32)((f32)eventHp * f);
            pc->addHp((f32)scaledHp);
        }
        break;                                      // b .L_800F4000
    }

    case 226: {
        if (pc == nullptr) break;                   // beq .L_800F4000
        if (acc == pc) break;                  // cmplw r24,r23; beq tail
        s32 gaugeAmt;
        if (tgt != nullptr) {                    // cmpwi r26,0; beq .L_800F0F90
            // divw remainder: r14 = field_10 + (field_B0 % (field_14-field_10+1))
            gaugeAmt = evt->mValue +
                  ((s32)tgt->mRolls[11] % (evt->mValue2 - evt->mValue + 1));
        } else {
            gaugeAmt = evt->mValue + (rand() % (evt->mValue2 - evt->mValue + 1));
        }
        // .L_800F0FB4
        acc->addTp((f32)(-gaugeAmt));  // neg r0,r14; slot 0x154
        pc->addTp((f32)gaugeAmt);
        break;                                      // b .L_800F4000
    }

    case 234: {
        evt->mGroup = evt->mId;          // sth r4, 0x2e(r25)  (r4 = eventType)
        evt->mFlags |= 2;                          // ori r0,r0,2; stw 0x30(r25)
        cf::CArtsSet* artsSet = acc->getArtsSet();   // slot 0x27C
        artsSet->unk0 = 1;                          // li r0,1; sth r0, 0x0(r3)
        break;                                      // b .L_800F4000
    }

    case 235: {
        if (acc->isStatusActive(0xEB)) {
            acc->clearStatusId(0xEB);           // slot 0x20
            return 0;                               // li r3,0; b .L_800F41D4
        }
        // .L_800F1070
        evt->mGroup = evt->mId;          // lhz + sth 0x2e
        cf::CBattleStateEntry case235Event = *evt;
        evt->mFlags |= 2;
        case235Event.mId = 0x32;                    // li r8,0x32; sth 0x73c(r1)
        case235Event.mValue = 0;                        // li r0,0; stw 0x740(r1)
        func_800EC918(pc, acc, &case235Event, tgt);
        break;                                      // b .L_800F4000
    }

    case 237: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case237Event = *evt;
        evt->mFlags |= 2;

        case237Event.mId = 0x58;                 // sth r0(0x58), +0x0C
        func_800EC918(pc, acc, &case237Event, tgt);

        case237Event.mId = 0x95;                 // li r3,0x95
        case237Event.mValue = 0x78;                  // li r0,0x78
        func_800EC918(pc, acc, &case237Event, tgt);

        case237Event.mId = 0x3C;                 // li r3,0x3C
        case237Event.mValue = 0x19;                  // li r0,0x19
        func_800EC918(pc, acc, &case237Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 238: {
        if (pc == nullptr) {
            break; // cmpwi r23,0; beq .L_800F4000
        }
        evt->mGroup = evt->mId;

        // case238PlayerEvent (stack 0x6C8): plain copy; field_30 keeps the pre-|2 value.
        cf::CBattleStateEntry case238PlayerEvent = *evt;
        evt->mFlags |= 2;
        cf::CBattleStateEntry case238ActorEvent = *evt;

        // case238ActorEvent (stack 0x694): copy with field_30 |= 2, eventType 0x11,
        // field_10 = pc->field_3F10.
        case238ActorEvent.mId = 0x11;                    // li r14,0x11
        case238ActorEvent.mValue = pc->mObjectId;
        if (!func_800EC918(pc, acc, &case238ActorEvent, tgt)) {
            return 0; // cmpwi r3,0; beq -> li r3,0; b .L_800F41D4
        }

        // Rebind acc's driver impl to pc's actor id
        // (retail has no null check here).
        acc->mImpl->rebindHandler(pc->mObjectId);
        acc->mImpl->rebindHandler(pc->mObjectId);   // retail calls it twice

        // eventType 0xEE recursion with pc=0 and acc=pc (!).
        case238PlayerEvent.mId = 0xEE;                    // li r0,0xEE
        func_800EC918(0, pc, &case238PlayerEvent, tgt);

        // eventType 0x11 recursion with field_10 = acc->mObjectId,
        // field_30 |= 0x800; acc=pc again.
        case238PlayerEvent.mId = 0x11;                    // sth r14, +0x0C
        case238PlayerEvent.mValue = acc->mObjectId;
        case238PlayerEvent.mFlags |= 0x800;                   // ori r0,r0,0x800
        func_800EC918(pc, pc, &case238PlayerEvent, tgt);
        return 1; // li r3,1; b .L_800F41D4
    }

    case 253: {
        evt->mGroup = evt->mId;
        s16 savedField16 = evt->mValue3;         // lha r14, 0x16(r25)
        cf::CBattleStateEntry case253Event = *evt;
        evt->mFlags |= 2;
        case253Event.mId = 0x44;                 // li r0,0x44
        func_800EC918(pc, acc, &case253Event, tgt);

        // eventType 0x6F with field_10 = pcStat->+0x30 (s16) * 2
        case253Event.mId = 0x6F;                 // li r0,0x6F
        {
            cf::CActorStats* pcStat = pc->getCurrentStats();
            case253Event.mValue = (s32)pcStat->atkEth * 2; // lha+slwi
        }
        func_800EC918(pc, acc, &case253Event, tgt);

        // eventType 0x97 with field_10=0x14, field_14=2,
        // field_16=original field_16, field_24=1.0f
        case253Event.mId = 0x97;                 // li r3,0x97
        case253Event.mValue = 0x14;                  // li r6,0x14
        case253Event.mValue2 = 2;                     // li r0,0x2
        case253Event.mValue3 = savedField16;          // sth r14, +0x16
        case253Event.mInterval = 1.0f;                 // stfs f0(1.0f), +0x24
        func_800EC918(pc, acc, &case253Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 243: {
        // Single enum-list holder reused by all three passes (retail r1+0x58);
        // constructed before the arts reads, destroyed once at the end.
        CfEnumListHolder holder;
        f32 artsRange = artsData != nullptr ? artsData->mRange : 0.0f;
        u32 artsId = artsData != nullptr ? artsData->mHate : 0;

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case243Event = *evt;
        evt->mFlags |= 2;
        case243Event.mId = 0x58;                 // li r0,0x58

        {

            // Pass 1 (0x800F14B4-0x800F15C0): filter (0x20, 0x800) then
            // filterInRange(list, f28, pc->subIdent->vfAC(), 0);
            // apply event 0x58 to every listed actor via recursion.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(0x20, 0x800);

                ml::CVec3* idObj = pc->getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 0, artsRange);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    func_800EC918(pc, actorAcc, &case243Event, tgt);
                }
            }

            // Pass 2 (0x800F15C4-0x800F1610): same list, subAcc->vf20(0x0B) on
            // every actor except the acc itself.
            {
                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    if (actorAcc == acc) continue; // cmplw r3,r24; beq
                    actorAcc->clearStatusId(0x0B);
                }
            }

            // Damage factor: statusRate = CBattleMan_ApplyStatusRate(pc, tgt).
            f32 statusRate = CBattleMan_ApplyStatusRate(pc, tgt);

            // Pass 3 (0x800F1624-0x800F1714): refilter (0x100, 0) then
            // filterInRange(list, f28, pc->subIdent->vfAC(), 8);
            // apply scaled arts damage to each listed actor.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(0x100, 0);

                ml::CVec3* idObj = pc->getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 8, artsRange);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    if (actorAcc == acc) continue; // cmplw r3,r24; beq .L_800F1700

                    // skip actors whose subIdent->vf4C() == pc->field_3F10
                    {
                        objId = pc->mObjectId;
                        u32 targetId = actorAcc->CObjectParam_getTargetId();
                        if (targetId == objId) continue; // beq .L_800F1700

                        // level = pc->vf108(); product = artsId * (level + 14)
                        s32 product = artsId * (pc->getLevel() + 14);   // mullw r0,r14,r0
                        actorAcc->addHate(pc, 0.0f, statusRate * (f32)product, 0.0f);       // slot 0x2C4
                    }
                }
            }
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 254: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case254Event = *evt;
        evt->mFlags |= 2;
        case254Event.mId = 0x28;                 // li r0,0x28
        func_800EC918(pc, acc, &case254Event, tgt);

        case254Event.mId = 0x29;                 // li r0,0x29
        func_800EC918(pc, acc, &case254Event, tgt);

        case254Event.mId = 0xC6;                 // li r3,0xC6
        case254Event.mValue = 2;                     // li r6,0x2
        case254Event.mValue2 = 0;                     // li r0,0x0
        case254Event.mInterval = 1.0f;                 // stfs f0, +0x24
        func_800EC918(pc, acc, &case254Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 244: {
        if (pc == nullptr) {
            break; // cmpwi r23,0; beq .L_800F4000
        }
        evt->mGroup = evt->mId;

        cf::CBattleStateEntry case244PlayerEvent = *evt;

        evt->mFlags |= 2;

        cf::CBattleStateEntry case244ActorEvent = *evt;

        case244ActorEvent.mId = 0x11;                    // li r14,0x11
        case244ActorEvent.mValue = pc->mObjectId;
        if (!func_800EC918(pc, acc, &case244ActorEvent, tgt)) {
            return 0; // li r3,0; b .L_800F41D4
        }

        // Rebind acc's driver impl to pc's actor id
        acc->mImpl->rebindHandler(pc->mObjectId);

        // eventType 0x60 recursion with pc=0, acc=pc.
        case244PlayerEvent.mId = 0x60;                    // li r3,0x60
        case244PlayerEvent.mValue = 0x19;                     // li r0,0x19
        func_800EC918(0, pc, &case244PlayerEvent, tgt);

        // eventType 0xF4 recursion with pc=0, acc=pc.
        case244PlayerEvent.mId = 0xF4;                    // li r0,0xF4
        func_800EC918(0, pc, &case244PlayerEvent, tgt);

        // eventType 0x11 recursion: field_10 = acc->mObjectId,
        // field_30 |= 0x800, acc=pc.
        case244PlayerEvent.mId = 0x11;                    // sth r14, +0x0C
        case244PlayerEvent.mValue = acc->mObjectId;
        case244PlayerEvent.mFlags |= 0x800;                   // ori r0,r0,0x800
        func_800EC918(pc, pc, &case244PlayerEvent, tgt);
        return 1; // li r3,1; b .L_800F41D4
    }

    case 239: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case239Event = *evt;
        evt->mFlags |= 2;
        case239Event.mId = 0x2D;                 // li r0,0x2D
        func_800EC918(pc, acc, &case239Event, tgt);

        case239Event.mId = 0xCA;                 // li r0,0xCA
        case239Event.mValue = 0;                     // li r14,0x0
        func_800EC918(pc, acc, &case239Event, tgt);

        case239Event.mId = 0xCD;                 // li r0,0xCD
        case239Event.mValue = 0;
        func_800EC918(pc, acc, &case239Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 240: {
        // Status 0xF1 gate: if the actor has this status, reject the event.
        if (acc->isStatusActive(0xF1)) {
            return 0; // li r3,0; b .L_800F41D4
        }

        // amount = 0x23 / ((0x64 - stat[0x83]) / 100.0f), single precision
        s32 amount = 0x23;                       // li r14,0x23
        if (acc->getStatusTable() != nullptr) {
            s32 sv;
            if (acc->getStatusTable()->GetSum(0x83, &sv)) {
                amount /= (f32)(0x64 - sv) / 100.0f;   // subfic + fdivs + fctiwz
            }
        }

        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case240Event = *evt;
        evt->mFlags |= 2;
        case240Event.mId = 0x94;                 // li r8,0x94
        case240Event.mValue = amount;                // stw r14, +0x10
        case240Event.mValue2 = 0xF0;                  // li r0,0xF0
        case240Event.mInterval = 1.0f;                 // stfs f0, +0x24
        func_800EC918(pc, acc, &case240Event, tgt);

        case240Event.mId = 0x34;                 // li r3,0x34
        case240Event.mValue = 0;                     // li r14,0x0
        case240Event.mValue2 = 3;                     // li r0,0x3
        case240Event.mInterval = 1.0f;
        func_800EC918(pc, acc, &case240Event, tgt);

        case240Event.mId = 0x2E;                 // li r0,0x2E
        case240Event.mValue = 0;
        func_800EC918(pc, acc, &case240Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 241: {
        // amount = 0x0F / ((0x64 - stat[0x83]) / 100.0f), single precision
        evt->mGroup = evt->mId;
        s32 amount = 0x0F;                       // li r14,0x0F
        cf::CBattleStateEntry case241Event = *evt;
        evt->mFlags |= 2;
        if (acc->getStatusTable() != nullptr) {
            s32 sv;
            if (acc->getStatusTable()->GetSum(0x83, &sv)) {
                amount /= (f32)(0x64 - sv) / 100.0f;
            }
        }

        case241Event.mId = 0x94;                 // li r3,0x94
        case241Event.mValue = amount;
        case241Event.mValue2 = 0xF1;                  // li r0,0xF1
        case241Event.mInterval = 1.0f;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.mId = 0x34;                 // li r3,0x34
        case241Event.mValue = 0;
        case241Event.mValue2 = 3;                     // li r0,0x3
        case241Event.mInterval = 1.0f;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.mId = 0x2E;                 // li r0,0x2E
        case241Event.mValue = 0;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.mId = 0xCB;                 // li r0,0xCB
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.mId = 0xCC;                 // li r0,0xCC
        func_800EC918(pc, acc, &case241Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 242: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case242Event = *evt;
        evt->mFlags |= 2;
        case242Event.mId = 0xD4;                 // li r0,0xD4
        func_800EC918(pc, acc, &case242Event, tgt);

        case242Event.mId = 0xC7;                 // li r3,0xC7
        case242Event.mValue = 0;                     // li r0,0x0
        func_800EC918(pc, acc, &case242Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 246: {
        // rnd = mtRand(evt->mValue2, evt->mValue)  [lha +0x14 / lwz +0x10]
        s32 rnd = ml::math::mtRand(evt->mValue2, evt->mValue);

        // acc->vf154((f32)(-rnd));  pc->vf154((f32)rnd);
        {
            acc->addTp((f32)(-rnd));
        }
        {
            pc->addTp((f32)rnd);
        }

        // cap: if (pc->vf158() > 99.0f) pc->vf150(99.0f);
        {
            if (pc->getTp() > 99.0f) {
                pc->setTp(99.0f);
            }
        }

        evt->mGroup = evt->mId;
        evt->mTimeLeft = (f32)rnd;                 // stfs f0, 0x20(r25)
        cf::CBattleStateEntry case246Event = *evt;
        evt->mFlags |= 2;
        case246Event.mId = 0xC3;                 // li r0,0xC3
        case246Event.mValue = 0;                     // li r14,0x0
        func_800EC918(pc, acc, &case246Event, tgt);

        case246Event.mId = 0x120;                // li r0,0x120
        case246Event.mValue = 0;
        func_800EC918(pc, acc, &case246Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 247: {
        evt->mValue = 0;                        // li r0,0; stw r0, 0x10(r25)
        break; // b .L_800F4000 (shared tail)
    }

    case 274: {
        if (acc->isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case274Event = *evt;
        evt->mFlags |= 2;
        case274Event.mId = 0x58;                 // li r8,0x58
        case274Event.mValue = 0x19;                  // li r0,0x19
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.mId = 0x02;                 // li r3,0x2
        case274Event.mValue = 0x32;                  // li r0,0x32
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.mId = 0x3B;                 // li r0,0x3B
        case274Event.mValue = 0;                     // li r14,0x0
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.mId = 0x3A;                 // li r0,0x3A
        case274Event.mValue = 0;
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.mId = 0x15;                 // li r3,0x15
        case274Event.mValue = 0x64;                  // li r0,0x64
        func_800EC918(pc, acc, &case274Event, tgt);

        // acc->vf150(0.0f)
        {
            acc->setTp(0.0f);
        }

        // Target the actor owning the accessory/unit id; if unavailable,
        // pick a random actor from the party list.
        {
            void* obj = findObjectById((int)(acc)->CObjectParam_getTargetId());
            cf::CfObjectActor* acc = MapFx_ResolveOwner(obj);
            if (acc != nullptr) {
                if (acc->isDead() == 0) {
                    evt->mValue = acc->mObjectId;
                    break; // b .L_800F4000 (shared tail)
                }
            }
        }

        // fallback: random party member from enum list
        {
            CfEnumListHolder holder;
            cf::CfObjEnumList* list = holder.get();
            list->startEnumObjects(0x20, 0x800);

            if (holder.get()->mObjList.mCount != 0) {
                u32 idx = rand() % holder.get()->mObjList.mCount;   // divwu/mullw/subf
                cf::CfObject* item = static_cast<cf::CfObject*>(holder.get()->getObjectAt(idx));
                evt->mValue = item->mObjectId;
            }
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 273: {
        if (acc->isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        evt->mGroup = evt->mId;
        evt->mFlags |= 2;

        // level = acc->vf108(); pick a count from level bands.
        {
            s32 level = acc->getLevel();
            s32 count;
            if (level < 0x0A) {
                count = 0;
            } else if (level < 0x14) {
                count = rand() % 2 + 1;
            } else if (level < 0x1E) {
                count = rand() % 2 + 2;
            } else if (level < 0x28) {
                count = rand() % 2 + 2;
            } else if (level < 0x32) {
                count = rand() % 2 + 2;
            } else if (level < 0x3C) {
                count = rand() % 3 + 2;
            } else if (level < 0x46) {
                count = rand() % 3 + 2;
            } else if (level < 0x50) {
                count = rand() % 3 + 2;
            } else if (level < 0x5A) {
                count = rand() % 3 + 2;
            } else {
                s32 roll = rand() % 3;
                count = roll + 2;
            }

            if (count != 0) {
                // if (acc->getFamily() == 5) --count;
                {
                    if ((s32)acc->getFamily() == 5) {
                        count--;
                    }
                }

                Bdat_GetTable_AA34();
                BdatHeader* file = getFP(acc->mObjectName);
                // The BDAT columns are 16-bit growth values, read back as
                // the high half of the stored cell word.
                BdatValue str, agi, eth;
                str = getBdatStringColumnValue(file, "Lv_up_str", acc->mDataIndex);
                agi = getBdatStringColumnValue(file, "Lv_up_agi", acc->mDataIndex);
                eth = getBdatStringColumnValue(file, "Lv_up_eth", acc->mDataIndex);

                evt->mValue = count;
                evt->mValue2 = count * str.h;
                evt->mValue3 = count * agi.h;
                evt->mMaxValue = count * eth.h;
            }
        }

        // acc->vf150(0.0f)
        {
            acc->setTp(0.0f);
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 275: {
        if (acc->isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case275Event = *evt;
        evt->mFlags |= 2;
        case275Event.mId = 0x34;                 // li r9,0x34
        case275Event.mValue = 0;                     // li r8,0x0
        case275Event.mValue2 = 4;                     // li r0,0x4
        case275Event.mInterval = 2.0f;                 // stfs f0(2.0f), +0x24
        func_800EC918(pc, acc, &case275Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 276: {
        if (acc->isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        break; // beq .L_800F4000 (shared tail)
    }

    case 277: {
        if (acc->isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        evt->mGroup = evt->mId;
        evt->mFlags |= 2;
        break; // b .L_800F4000 (shared tail)
    }

    case 278: {
        if (acc->isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        break; // beq .L_800F4000 (shared tail)
    }

    case 236: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case236Event = *evt;
        evt->mFlags |= 2;
        case236Event.mFlags |= 0x800;
        case236Event.mId = 0x44;
        func_800EC918(pc, acc, &case236Event, tgt);

        case236Event.mId = 0x45;
        func_800EC918(pc, acc, &case236Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 281: {
        unk194.addClamped(evt->mValue);
        break; // b .L_800F4000 (shared tail)
    }

    case 255: {
        return 1; // li r3,1; b .L_800F41D4
    }

    case 193: {
        evt->mTimeLeft = 5.0f;                    // stfs f0(5.0f), 0x20(r25)
        break; // b .L_800F4000 (shared tail)
    }

    case 153: {
        // acc->vf154((f32)evt->mValue)
        {
            acc->addTp((f32)evt->mValue);
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 257: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case257Event = *evt;
        evt->mFlags |= 2;
        case257Event.mId = 0xD4;                 // li r8,0xD4
        case257Event.mValue = 0;                     // li r0,0x0
        func_800EC918(pc, acc, &case257Event, tgt);

        case257Event.mId = 0x62;                 // li r3,0x62
        case257Event.mValue = 0x64;                  // li r0,0x64
        func_800EC918(pc, acc, &case257Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 258: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case258Event = *evt;
        evt->mFlags |= 2;
        case258Event.mId = 0x02;                 // li r0,0x2
        func_800EC918(pc, acc, &case258Event, tgt);

        // sweep slots 0..31: purge events that are not class-0x45C00 and
        // whose field_08 lacks the 0x1C00 bits.
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* r = (cf::CBattleStateEntry*)acc->getDebuffEntry((u32)i);

            if (isBattleEventKind3(r->mGroup)) continue; // bne
            if (r->mSource & 0x7000) continue;       // rlwinm 17-19

            acc->removeStatusEntry(r);
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 259: {
        if (pc != nullptr && pc->mHeldStatusId != 0) {   // lwz r0, 0x1530(r23); beq .L_800F29CC
            cf::CBattleStateEntry case259Event = *evt;                        // (no prevEventType, no |2)
            case259Event.mId = 0x0F;                 // li r8,0x0F
            case259Event.mValue = 0x03;                  // li r0,0x3
            func_800EC918(pc, acc, &case259Event, tgt);
        } else {
            return 0;                                  // .L_800F29CC
        }
        return 1; // .L_800F29D4: li r3,1; b .L_800F41D4
    }

    case 283: {
        {
            CfEnumListHolder actorList;
            actorList.get()->startEnumObjects(0x80000000, 0);  // lis r4,0x8000 ; li r5,0
            for (u32 i = 0; i < actorList.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = MapFx_ResolveOwner(actorList.get()->getObjectAt(i));
                cf::CActorHate* result = actor->findHateEntry(acc->mObjectId);
                if (result != nullptr) {
                    // Each vector component is evaluated independently in the original.
                    actor->addHate(pc, result->mFixed * ((f32)evt->mValue / 100.0f), result->mTimed1 * ((f32)evt->mValue / 100.0f), result->mTimed2 * ((f32)evt->mValue / 100.0f));
                    result->mFixed *=
                        1.0f - ((f32)evt->mValue / 100.0f);
                    result->mTimed1 *=
                        1.0f - ((f32)evt->mValue / 100.0f);
                    result->mTimed2 *=
                        1.0f - ((f32)evt->mValue / 100.0f);
                }
            }
        }
        break;                                         // b .L_800F4000
    }

    case 284: {
        if (acc->mHeldStatusId != 0) {               // lwz r4,0x1530 ; beq tail
            cf::CBattleStateEntry* entry = acc->findStatusEntry(acc->mHeldStatusId);
            s32 prevType = entry->mGroup; // lhz r15, 0x2e
            if (prevType != 0) {
                for (s32 i = 0; i < 0x68; i++) {      // cmpwi 0x68
                    cf::CBattleStateEntry* item = acc->getEntryByIndex(i);
                    if (item->mGroup == prevType) {
                        if (item->mTimeLeft > 0.0f) {   // fcmpo vs 0.0
                            item->mTimeLeft += evt->mTimeLeft;
                            if (item->mId == 0x11) {  // cmplwi 0x11
                                cf::CfObjectActor* actor = MapFx_ResolveOwner(
                                    findObjectById(item->mValue));
                                if (actor != nullptr &&
                                    actor->isStatusActive(0x11)) {
                                    cf::CBattleStateEntry* entry2 = actor->findStatusEntry(0x11);
                                    if (entry2 != nullptr) {
                                        entry2->mTimeLeft += evt->mTimeLeft;
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                if (entry->mTimeLeft > 0.0f) {
                    entry->mTimeLeft += evt->mTimeLeft;
                }
            }
            // actor-list walker, filter (0x20, 0x800)
            CfEnumListHolder actorList;
            actorList.get()->startEnumObjects(0x20, 0x800);
            for (u32 i = 0; i < actorList.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = MapFx_ResolveOwner(actorList.get()->getObjectAt(i));
                if (actor != nullptr && actor != acc) {   // cmplw r3,r24 ; beq
                    for (s32 j = 0; j < 0x20; j++) {  // vfunc 0x58 list
                        if (prevType == ((cf::CBattleStateEntry*)actor->getBuffEntry(j))->mGroup) {
                            ((cf::CBattleStateEntry*)actor->getBuffEntry(j))->mTimeLeft += evt->mTimeLeft;
                        }
                    }
                    for (s32 j = 0; j < 0x20; j++) {  // vfunc 0x60 list
                        if (prevType == ((cf::CBattleStateEntry*)actor->getOtherEntry(j))->mGroup) {
                            ((cf::CBattleStateEntry*)actor->getOtherEntry(j))->mTimeLeft += evt->mTimeLeft;
                        }
                    }
                }
            }
        }
        break;                                         // b .L_800F4000
    }

    case 285: {
        acc->addTension((u32)evt->mValue);
        break;                                         // b .L_800F4000
    }

    case 249: {
        evt->mGroup = evt->mId;      // sth r4, 0x2e(r25)
        cf::CBattleStateEntry case249Event = *evt;
        evt->mFlags |= 2;
        if (pc == acc) {                   // cmplw r23,r24 ; bne .L_800F2E58
            const s32 eventTypes[5] = { 0x58, 0x59, 0x5A, 0x5B, 0x5C };
            case249Event.mId = eventTypes[ml::math::mtRand(5)];
            func_800EC918(pc, acc, &case249Event, tgt);
        }
        // .L_800F2E58
        case249Event.mId = 0xBF;
        case249Event.mValue = 0;
        func_800EC918(pc, acc, &case249Event, tgt);
        if (pc == acc) {
            break;                              // beq .L_800F4000 -> shared tail
        }
        return 1;                               // li r3,1 ; b .L_800F41D4
    }

    case 260: {
        const s32 weights[6] = { 2, 5, 40, 25, 25, 100 };
        s32 roll = ml::math::mtRand(100);          // r16
        s32 chosen = 0;                                // r15
        s32 i = 0;                                     // r17 start index
        s32 f15F0 = acc->mNamed;              // lwz r0,0x15f0(r24)
        if ((f15F0 != 2 && f15F0 != 0) || sCItemFourSharedBlock.mCount >= 4) {
            i = 3;                                     // .L_800F2F00
        }
        if ((s32)(acc->getLevel() - pc->getLevel()) > 10) i = 5;   // subf; cmpwi 0xa
        for (; i < 6; i++) {                           // mtctr(6-i) ; bdnz
            roll -= weights[i];                        // subf. r16,r0,r16
            if (roll < 0) { chosen = i; break; }       // bge next ; mr r15,r17
        }
        s32 clearedValue = 0;
        u32 inheritedFlag = 0x10000;
    reselect:                                          // .L_800F2FAC
        s32 chainLevel = 0;                                   // selected chain level
        s32 chainResult = -1;                                  // selected chain result
        s32 selectedArts = 0;                                   // selected arts id
        switch (chosen) {
        case 0: chainLevel = 3; selectedArts = 0; break;               // .L_800F2FEC
        case 1: chainLevel = 2; selectedArts = 1; break;               // .L_800F2FF8
        case 2: chainLevel = 1; selectedArts = 2; break;               // .L_800F3004
        case 3: {                                      // .L_800F3010 arts radar
            if (pc != nullptr) {
                cf::CActorParamStatusTable* statObj = pc->getStatusTable();
                if (statObj != nullptr) {
                    statObj = pc->getStatusTable();      // retail calls vf290 twice
                    if (statObj->TestBit(0x78)) {
                        for (s32 n = 1; n <= 8; n++) { // li r16,1 ; ble 8
                            cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry((u16)n);
                            obj->runPartyArtsFlow(acc->getExp() >> 1, 0, acc->getLevel(), 0, 1, 0);
                        }
                        chainResult = 1; selectedArts = 3;
                        break;
                    }
                }
            }
            chosen = 5;                                // .L_800F30CC: li r15,5
            goto reselect;                             // b .L_800F2FAC
        }
        case 4: {                                      // .L_800F30D4 arts radar (2)
            if (pc != nullptr) {
                cf::CActorParamStatusTable* statObj = pc->getStatusTable();
                if (statObj != nullptr) {
                    statObj = pc->getStatusTable();
                    if (statObj->TestBit(0x79)) {
                        for (s32 n = 1; n <= 8; n++) {
                            cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry((u16)n);
                            obj->runPartyArtsFlow(0, acc->getAp() >> 1, acc->getLevel(), 0, 1, 0);
                        }
                        chainResult = 2; selectedArts = 4;
                        break;
                    }
                }
            }
            chosen = 5;                                // .L_800F3190: li r15,5
            goto reselect;
        }
        case 5: {                                      // .L_800F3198
            // ---- build case260ActorEvent (stack 0x2EC) and case260PlayerEvent (stack 0x2B8) ----
            cf::CBattleStateEntry case260ActorEvent = *evt;
            case260ActorEvent.mId = clearedValue;              // sth r30(0), 0x2f8
            case260ActorEvent.mValue = clearedValue;               // stw r30(0), 0x2fc
            case260ActorEvent.mTimeLeft = 0.0f;                       // stfs f29(0.0), 0x30c
            case260ActorEvent.mSource = inheritedFlag;              // stw r31(0x10000), 0x2f4
            case260ActorEvent.mFlags |= 0x500;                     // stw r6(evt->30|0x500), 0x31c
            cf::CBattleStateEntry case260PlayerEvent = case260ActorEvent;
            case260PlayerEvent.mFlags |= 0x4;
            getCfObjectPc(static_cast<cf::CfObjectMove*>(pc));
            switch (rand() % 4) {                      // bl rand ; %4 idiom
            case 0: {                                  // .L_800F32A0 knockback
                s32 k = (s32)(0.5f * pc->getMaxHp());  // f30 = 0.5 (80666DE8)
                acc->addHp((f32)-k);            // neg r0,r15
                k *= calcBattleDamage(pc, pc, tgt);
                pc->addHp((f32)k);
                chainResult = 3; selectedArts = 8;
                break;
            }
            case 1: {                                  // .L_800F334C
                case260ActorEvent.mId = 0x52;                  // r17 = 0x52
                case260ActorEvent.mValue = 10;                     // r18 = 0xa
                case260PlayerEvent.mId = 0x58;                  // r19 = 0x58
                {
                    cf::CActorStats* accArts = acc->getTableStats();
                    s32 pct = ml::math::round(0.1f * accArts->str);
                    cf::CActorStats* pcArts = (pc)->getTableStats();
                    s32 v2 = pcArts->str;
                    case260PlayerEvent.mMaxValue = 50;                     // r21 = 0x32
                    case260PlayerEvent.mValue = pct * 100 / v2;     // mulli 0x64 ; divw
                }
                chainResult = 4; selectedArts = 5;
                break;
            }
            case 2: {                                  // .L_800F33DC
                case260ActorEvent.mId = 0x53;                  // r20 = 0x53
                case260ActorEvent.mValue = 10;
                case260PlayerEvent.mId = 0x59;                  // r14 = 0x59
                {
                    cf::CActorStats* accArts = acc->getTableStats();
                    s32 pct = ml::math::round(0.1f * accArts->agi);
                    cf::CActorStats* pcArts = (pc)->getTableStats();
                    s32 v2 = pcArts->agi;
                    case260PlayerEvent.mMaxValue = 50;                     // r21 = 0x32
                    case260PlayerEvent.mValue = pct * 100 / v2;
                }
                chainResult = 5; selectedArts = 7;
                break;
            }
            case 3: {                                  // .L_800F346C
                case260ActorEvent.mId = 0x54;
                case260ActorEvent.mValue = 10;
                case260PlayerEvent.mId = 0x5A;
                {
                    cf::CActorStats* accArts = acc->getTableStats();
                    s32 pct = ml::math::round(0.1f * accArts->eth);
                    cf::CActorStats* pcArts = (pc)->getTableStats();
                    s32 v2 = pcArts->eth;
                    case260PlayerEvent.mMaxValue = 50;                     // r21 = 0x32
                    case260PlayerEvent.mValue = pct * 100 / v2;
                }
                chainResult = 6; selectedArts = 6;
                break;
            }
            }
            // .L_800F3500
            if (case260ActorEvent.mId != 0) {                  // lhz r0,0x2f8 ; beq .L_800F355C
                if (!func_800EC918(pc, acc, &case260ActorEvent, tgt)) return 0;
                if (!func_800EC918(pc, pc, &case260PlayerEvent, tgt)) return 0;  // acc=pc
            }
            break;
        }
        }
        // .L_800F355C
        if (chainLevel != 0) {
            if (!CItem_rollBoxEntry(chainLevel, acc->mDataIndex)) {
                chosen = 5;                            // li r15,5 ; b .L_800F2FAC
                goto reselect;
            }
            chainResult = 0;
        }
        CUICfManager::queueGetItemMultiMenu((u8)chainResult);
        CCharVoiceMan_EnqueueArtsVoice(pc, selectedArts);
        return 1;                                      // li r3,1 ; b .L_800F41D4
    }

    case 261: {
        evt->mGroup = evt->mId;
        evt->mFlags |= 0x2;
        if (acc->isStatusActive(0x112)) {
            cf::CAttackParam* artsData = tgt->mArts;
            s32 artsVal;
            artsVal = artsData->getArtsLevel();
            s32 rate = artsVal * 5 + 50;               // slwi 2 ; add ; addi 0x32
            if (pc->getTensionLevel() == 1) rate -= 25;   // subi r14,r14,0x19
            if (pc->getTensionLevel() == 0) rate = 0;     // li r14,0
            if (ml::math::mtRand(100) < rate) {    // cmpw ; bge skip
                acc->clearStatusId(0x112);         // vfunc 0x20: clear status
            }
        }
        cf::CBattleStateEntry case261Event = *evt;
        case261Event.mId = 7;                             // sth r0(7), 0x290
        case261Event.mValue = pc->mObjectId;      // stw pc->3F10, 0x294
        if (!func_800EC918(pc, acc, &case261Event, tgt)) return 0;
        break;                                         // b .L_800F4000
    }

    case 264: {
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* item = (cf::CBattleStateEntry*)acc->getDebuffEntry(i);
            if (!isBattleEventKind3(item->mGroup)) {
                if (!(item->mSource & 0x7000)) {   // rlwinm 0,17,19
                    acc->removeStatusEntry(item);
                }
            }
        }
        break;                                         // b .L_800F4000
    }

    case 287: {
        s32 artsNo = spawnBankByte();                  // bl spawnBankByte
        if (artsNo < 0) return 0;                      // bge .L_800F3768 ; li r3,0
        if (ml::math::mtRand(100) < evt->mValue) {
            spawnBankByte();                           // bl again; return ignored
        }
        s32 artsNumbers[6] = { 6, 4, 7, 8, 9, 5 };
        s32 eventTypes[6] = { 0x125, 0x126, 0x127, 0x128, 0x129, 0x12A };
        cf::CBattleStateEntry case287Event;
        memset(&case287Event, 0, sizeof(case287Event));                  // memset(0x250, 0, 0x34)
        case287Event.mGiverId = pc->mObjectId;      // stw pc->3F10, 0x250
        for (s32 i = 0; i < 6; i++) {                  // mtctr 6 ; bdnz
            if (artsNo != artsNumbers[i]) continue;           // cmpw r14,r0 ; bne .L_800F38EC
            if (pc->isStatusActive(eventTypes[i])) break;   // bne -> return 1
            for (s32 idx = 0; idx <= 1; idx++) {       // r17=0 ; cmpwi 1 ; ble
                for (s32 slot = 0; slot < 8; slot++) { // r18=0 ; cmpwi 8 ; blt
                    cf::CArtsParam* artsParam = pc->getArtsSet()->getArtsParamRC2(idx, slot);
                    if ((int)artsParam->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_4 &&
                        artsNo == artsParam->mElem) {
                        case287Event.mId = eventTypes[i];       // lwzx ; sth 0x25c
                        case287Event.mValue = artsParam->getStatusValue();
                        case287Event.mValue2 =
                                     artsParam->mStVal2;   // sth 0x264
                        cf::CBattleManager::spInstance->func_800EC918(pc, acc, &case287Event, nullptr);
                        break;                         // b .L_800F38DC (outer cont.)
                    }
                }
            }
            break;                                     // b .L_800F38F8 (return 1)
        }
        return 1;                                      // li r3,1 ; b .L_800F41D4
    }

    case 250: {
        for (s32 i = 0; i < 0x20; i++) {        // li r14,0 ; cmpwi 0x20 ; blt
            cf::CBattleStateEntry* item = (cf::CBattleStateEntry*)acc->getDebuffEntry(i);
            if (!isBattleEventKind3(item->mGroup)) {
                if (!(item->mSource & 0x7000)) {   // rlwinm 0,17,19
                    acc->removeStatusEntry(item);
                }
            }
        }
        evt->mGroup = evt->mId;      // lhz r3,0xc(r25) ; sth r3,0x2e(r25)
        cf::CBattleStateEntry case250Event = *evt;
        evt->mFlags |= 2;
        case250Event.mId = 0x34;                   // sth r0(0x34), 0x228(r1)
        func_800EC918(pc, acc, &case250Event, tgt);
        break;                                  // b .L_800F4000
    }

    case 251: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case251Event = *evt;
        evt->mFlags |= 2;
        case251Event.mId = 2;
        func_800EC918(pc, acc, &case251Event, tgt);
        case251Event.mId = 0x60;
        case251Event.mValue = 25;                      // li r14,0x19 ; stw r14,0x1f8
        func_800EC918(pc, acc, &case251Event, tgt);
        case251Event.mId = 0x3C;
        case251Event.mValue = 25;
        func_800EC918(pc, acc, &case251Event, tgt);
        break;                                  // b .L_800F4000
    }

    case 267: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case267PrimaryEvent = *evt;
        evt->mFlags |= 0x2;
        cf::CBattleStateEntry case267SecondaryEvent = *evt;
        case267SecondaryEvent.mId = 0x11;                          // sth r14(0x11), 0x18c
        case267SecondaryEvent.mValue = pc->mObjectId;      // stw pc->3F10, 0x190
        if (!func_800EC918(pc, acc, &case267SecondaryEvent, tgt)) return 0;
        // .L_800F3BC0: rebind acc's driver impl to pc's actor id.
        acc->mImpl->rebindHandler(pc->mObjectId);
        case267PrimaryEvent.mId = 0x62;                          // sth r3(0x62), 0x1c0
        case267PrimaryEvent.mValue = 0x32;                           // stw r0(0x32), 0x1c4
        func_800EC918(pc, pc, &case267PrimaryEvent, tgt);     // acc arg = pc
        case267PrimaryEvent.mId = 0x121;
        case267PrimaryEvent.mValue = 5;
        func_800EC918(pc, pc, &case267PrimaryEvent, tgt);
        case267PrimaryEvent.mId = 0x11;
        case267PrimaryEvent.mValue = acc->mObjectId;  // ORIGINAL acc
        case267PrimaryEvent.mFlags |= 0x800;                         // ori 0x800, 0x1e4
        func_800EC918(pc, pc, &case267PrimaryEvent, tgt);
        acc = pc;       // mr r24,r23
        break;                                         // b .L_800F4000
    }

    case 290: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case290Event = *evt;
        evt->mFlags |= 2;
        case290Event.mFlags |= 0x400;                         // ori 0x400, 0x17c
        case290Event.mId = 0x54;                          // sth r0(0x54), 0x158
        if (!func_800EC918(pc, acc, &case290Event, tgt)) return 0;
        // .L_800F3D10
        case290Event.mId = 0x5A;
        cf::CBattleStateEntry* entry = pc->matchStatusEntry(0x5A, case290Event.mGiverId, case290Event.mSourceKey, 0);
        if (entry != nullptr) {
            entry->mValue += 5;           // addi r0,r4,0x5
            entry->mTimeLeft = evt->mTimeLeft; // stfs evt->20
            break;                                     // b .L_800F4000
        }
        func_800EC918(pc, pc, &case290Event, tgt);     // acc arg = pc
        break;                                         // b .L_800F4000
    }

    case 291: {
        evt->mGroup = evt->mId;
        cf::CBattleStateEntry case291Event = *evt;
        evt->mFlags |= 2;
        case291Event.mFlags |= 0x400;                         // ori 0x400, 0x148
        case291Event.mId = 0x52;                          // sth r0(0x52), 0x124
        if (!func_800EC918(pc, acc, &case291Event, tgt)) return 0;
        // .L_800F3E1C
        case291Event.mId = 0x58;
        cf::CBattleStateEntry* entry = pc->matchStatusEntry(0x58, case291Event.mGiverId, case291Event.mSourceKey, 0);
        if (entry != nullptr) {
            entry->mValue += 5;
            entry->mTimeLeft = evt->mTimeLeft;
            break;                                     // b .L_800F4000
        }
        func_800EC918(pc, pc, &case291Event, tgt);     // acc arg = pc
        break;                                         // b .L_800F4000
    }

    case 292: {
        u16 tgtId;
        for (s32 i = 0; i < 0x20; i++) {               // vfunc 0x58 list
            if (!isBattleEventKind3(acc->getBuffEntry(i)->mGroup)) {
                if (tgt != nullptr) {
                    tgtId = tgt->mSerial;
                    u16 ownerId = acc->getBuffEntry(i)->mMoveSerial;
                    if (ownerId == tgtId) continue;   // beq .L_800F3F04
                }
                acc->clearStatusId(acc->getBuffEntry(i)->mId);
            }
        }
        for (s32 i = 0; i < 0x20; i++) {               // vfunc 0x5C list
            if (!isBattleEventKind3(acc->getDebuffEntry(i)->mGroup)) {
                if (tgt != nullptr) {
                    tgtId = tgt->mSerial;
                    u16 ownerId = acc->getDebuffEntry(i)->mMoveSerial;
                    if (ownerId == tgtId) continue;   // beq .L_800F3F9C
                }
                acc->clearStatusId(acc->getDebuffEntry(i)->mId);
            }
        }
        break;                                         // b .L_800F4000
    }

    case 50: {
        if (pc != nullptr) {
            if ((pc->mKindFlags & cf::CfObject::KIND_PC) && (pc->mDataIndex == 0x2)) {
                if (pc->isStatusActive(0x32)) {
                    pc->clearStatusId(0x32);
                    return 0;   // li r3,0 ; b .L_800F41D4
                }
            }
        }
        break;   // beq .L_800F4000 -> shared tail
    }

    default:
        break;
    }

    // ================================================================
    // SHARED TAIL (.L_800F4000)
    // ================================================================

    // ---- Part 1: isBattleEventKind3 -> synthesize type 0x34 event ----
    if (isBattleEventKind3(evt->mId)) {
        cf::CBattleStateEntry* data90 = acc->findStatusEntry(0x90);
        if (data90 != nullptr) {
            cf::CBattleStateEntry tailEvent = *evt;
            tailEvent.mId = 0x34;
            tailEvent.mGiverId = acc->mObjectId;
            tailEvent.mSourceKey = 0x90;
            tailEvent.mValue = data90->mValue;
            tailEvent.mValue2 = 0;
            tailEvent.mInterval = 2.0f;
            tailEvent.mFlags |= data90->mFlags;
            func_800EC918(pc, acc, &tailEvent, tgt);
        }
    }

    // ---- Part 2: slot 0x9E multiplier (isBattleStatusKind0 gate) ----
    if (pc != nullptr) {
        if (isBattleStatusKind0(evt->mId)) {
            cf::CBattleStateEntry* data9E = acc->findStatusEntry(0x9E);
            if (data9E != nullptr) {
                if (evt->mSource == 0x8000) {
                    s32 val9E = data9E->mValue;
                    evt->mTimeLeft *= (1.0f + (f32)val9E / 100.0f);
                }
            }
        }
    }

    // ---- Part 3: slot 0x9F multiplier (isBattleStatusKind1 gate, on pc+8) ----
    if (pc != nullptr) {
        if (isBattleStatusKind1(evt->mId)) {
            cf::CBattleStateEntry* data9F = (cf::CBattleStateEntry*)(pc)->findStatusEntry(0x9F);
            if (data9F != nullptr) {
                if (evt->mSource == 0x8000) {
                    s32 val9F = data9F->mValue;
                    evt->mTimeLeft *= (1.0f + (f32)val9F / 100.0f);
                }
            }
        }
    }

    // ---- Part 4: apply event to actor (vfunc 0x18) ----
    {
        acc->enterStatusEntry(evt);
    }

    return 1;
}
#pragma pop

// Handles battle event. Sets flags on arg4, checks arg3 conditions,
// and updates the battle damage display.
// Returns 0 always (retail: li r3, 0 before blr).
s32 cf::CBattleManager::applyHitStop9(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target) {
    // this (r3) is unused by the logic but was stored in r31 per retail

    if (target != nullptr) {
        u32* flags = &target->mFlags[0].flags;
        *flags = *flags | 0x80000000 | 0x1000;
    }

    u32 evtFlags = evt->mFlags;
    if (evtFlags & 0x800) return 0;
    if (evtFlags & 0x2000) return 0;

    cf::CAttackParam* subObj = (target != nullptr) ? target->mArts : nullptr;
    if (subObj == nullptr || (s32)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
        BtlDmg_SetField779(0);
        BtlDmg_SetByte778(0);
        BtlDmg_SetByte777(0);
        BtlDmg_SetDamageType(cf::DAMAGE_TYPE_9);
        BtlDmg_SetDamageDir(0);
        BtlDmg_NotifyDamage(accessor->mObjectId, 0);
    }
    return 0;
}

// Similar to CBattleMan_ApplyHitStop9 but with additional checks on event->+0x2e and event->+0x30.
// Sets flags on targetArg, checks conditions, and updates the battle damage display.
// Returns 0 always.
s32 cf::CBattleManager::applyHitStop10(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorMove* target) {

    if (target != nullptr) {
        u32* flags = &target->mFlags[0].flags;
        *flags = *flags | 0x80000000 | 0x10;

        // Check if bit 0x1000 is now set (retail: rlwinm. 0, 19, 19)
        if (*flags & 0x1000) return 0;
    }

    u32 evtFlags = evt->mFlags;
    if (evtFlags & 0x800) return 0;
    if (evtFlags & 0x2000) return 0;

    // Check evt->+0x2e: if non-zero AND 0x402 bits not set, skip to ret0
    u16 val2e = evt->mGroup;
    if (val2e != 0 && (evtFlags & 0x402) == 0) {
        // goto ret0 (skip function calls)
    } else {
        cf::CAttackParam* subObj = (target != nullptr) ? target->mArts : nullptr;
        if (subObj == nullptr || (s32)subObj->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_3) {
            BtlDmg_SetField779(0);
            BtlDmg_SetByte778(0);
            BtlDmg_SetByte777(0);
            BtlDmg_SetDamageType(cf::DAMAGE_TYPE_8);
            BtlDmg_SetDamageDir(0);
            BtlDmg_NotifyDamage(accessor->mObjectId, 0);
        }
    }

    return 0;
}

void cf::CBattleManager::clearEventNotify(cf::CfObjectActor* actor, u16 subId) {
    cf::CBattleStateEntry buf;
    std::memset(&buf, 0, sizeof(buf));
    buf.mId = subId;
    buf.mFlags |= 1;
    func_800EC918(0, actor, &buf, 0);
}

// Thunk: dispatch through secondary vtable at +0x8, calling vtable[0x20] on
// the sub-object, passing (subobj, id).
void cf::CBattleManager::clearActorStatus(cf::CfObjectActor* actor, u32 id) {
    actor->clearStatusId(id);
}
void cf::CBattleManager::func_800F3970(cf::CfObjectActor* obj1, cf::CfObjectActor* obj2, s32 idx, s32 addVal) {
    s32 selector = sBattleEventTable[idx].selector;
    s32 val3 = sBattleEventTable[idx].val;
    s32 val2 = -1;

    if (val3 == 0x3e7) {
        val2 = 4;
        val3 = 0;
    }

    val3 += addVal;

    if (sBattleEventTable[idx].byteVal != 0) {
        // Cross-actor id lookup (CfGameManager); feeds a /1000 multiplier.
        s32 result = cf::CfGameManager::getAffinity(
            obj1->mDataIndex,
            obj2->mDataIndex);
        if (result != -1) {
            // mulhw 0x10624DD3 with >>38 is the signed /1000 magic (not /100).
            val3 += (result / 1000) * sBattleEventTable[idx].byteVal;
        }
    }

    if (selector == 0) {
        if (val2 != -1) {
            obj1->setTensionLevel(val2);
            obj1->setTensionValue(val3);
        } else {
            obj1->addTension(val3);
        }
    } else if (selector == 1) {
        if (val2 != -1) {
            obj2->setTensionLevel(val2);
            obj2->setTensionValue(val3);
        } else {
            obj2->addTension(val3);
        }
    } else if (selector == 2) {
        if (val2 != -1) {
            obj1->setTensionLevel(val2);
            obj1->setTensionValue(val3);
        } else {
            obj1->addTension(val3);
        }

        if (val2 != -1) {
            obj2->setTensionLevel(val2);
            obj2->setTensionValue(val3);
        } else {
            obj2->addTension(val3);
        }
    } else {
        // Iterate every node of mActorList2, dispatching to each item.
        _reslist_node<cf::CfObjectActor*>* cur =
            mActorList2.mStartNodePtr->mNext;
        while (cur != mActorList2.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            if (val2 != -1) {
                ((cf::CActorParam*)actor)->setTensionLevel(val2);
                ((cf::CActorParam*)actor)->setTensionValue(val3);
            } else {
                ((cf::CActorParam*)actor)->addTension(val3);
            }
            cur = cur->mNext;
        }
    }
}
void cf::CBattleManager::setPartyFlagReset(u32 arg) {
    setPartyMaskFlag(2, arg);
    if (arg != 0) {
        std::memset(&unk94, 0, sizeof(cf::CBattleManager_Struct2));
    }
}
// Searches through unk94 slot array for a matching key. If found, increments count.
// If not found, inserts into the first empty slot (key==0) with count=1.
void cf::CBattleManager::bumpUnk94Key(s32 key) {
    // Gate: vtable slot 0x28 (CheckUnk84Flag) with mask 2.
    if (!CheckUnk84Flag(2)) return;

    // Scan all 32 slots for a matching key (increment its count), else
    // remember the first empty slot and insert there.
    cf::CBattleManager_Struct1* slot = unk94.unk0;
    s32 best = -1;

    for (s32 i = 0; i < 32; i++) {
        if (slot->key == key) {
            slot->count++;
            return;
        }
        if (slot->key == 0 && best < 0) {
            best = i;
        }
        slot++;
    }

    // Insert into the first empty slot: store the key and bump the count
    // (retail lbz/addi/stb read-modify-write).
    if (best == -1) return;
    cf::CBattleManager_Struct1* chosen = &unk94.unk0[best];
    chosen->key = key;
    chosen->count++;
}
// Count recorded for key in the unk94 table (see bumpUnk94Key), or 0.
int cf::CBattleManager::getUnk94Count(int key) {
    const CBattleManager_Struct1* item = unk94.unk0;
    for (int i = 0; i < 32; ++i) {
        if (item->key == key) return item->count;
        item++;
    }
    return 0;
}
// Searches for an actor with field_0x15F0 matching arg1.
// Pass 1 scans mActorList3 directly; pass 2 counts mActorList3 (empty list
// falls through); pass 3 scans mActorList1, resolving each actor's move
// sub-object probe through findObjectById/MapFx_ResolveOwner.
// Returns 1 if found, 0 otherwise.
s32 cf::CBattleManager::findActorByKind(s32 arg1) {
    // Pass 1: search mActorList3 for a direct type-id match.
    _reslist_node<cf::CfObjectActor*>* end = mActorList3.mStartNodePtr;
    _reslist_node<cf::CfObjectActor*>* cur = end->mNext;
    while (cur != end) {
        if (cur->mItem->mNamed == arg1)
            return 1;
        cur = cur->mNext;
    }

    // Pass 2: a non-empty mActorList3 means no candidate exists; pass 3 only
    // runs when it is empty. Both fall through to the shared `return 0`.
    if (mActorList3.size() == 0) {
        // Pass 3: scan mActorList1 via each actor's move sub-object probe.
        cur = mActorList1.mStartNodePtr->mNext;
        while (cur != mActorList1.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            s32 vresult = actor->CObjectParam_getTargetId();
            if (vresult != 0) {
                cf::CfObjectActor* found =
                    MapFx_ResolveOwner(findObjectById(vresult));
                if (found != nullptr && (found->mKindFlags & cf::CfObject::KIND_ENE) &&
                    found->mNamed == arg1) {
                    return 1;
                }
            }
            cur = cur->mNext;
        }
    }

    return 0;
}


void cf::CBattleManager::raiseBattleFlag10() {
    CBattleMan_ClearStateMask(0x10);
    gmGameFlags |= 0x10000000;
}

void cf::CBattleManager::dropBattleFlag10() {
    CBattleMan_ClearStateMask(0x10);
    gmGameFlags &= ~0x10000000;
}
// Set CfObject flag 0x40 on every mActorList3 actor.
void cf::CBattleManager::markList3ActorsFlag40() {
    _reslist_node<CfObjectActor*>* node = mActorList3.mStartNodePtr->mNext;
    while (node != mActorList3.mStartNodePtr) {
        node->mItem->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
        node = node->mNext;
    }
}


void cf::CBattleManager::refreshChainEnum() {
    // Chain maintenance
    mChain.discardVoice();

    // Setup enum list holder
    {
        CfEnumListHolder holder;
        cf::CfObjEnumList* list = holder.get();
        list->startEnumObjects(0x20, 0);

        // Loop with check at bottom, using unsigned comparison to match retail cmplw.
        // element declared first: retail claims r31 (first-born saved) for it,
        // r30 for the counter.
        cf::CActorParam* element = nullptr;
        u32 i = 0;
        while (i < holder.get()->mObjList.mCount) {
            element = (cf::CActorParam*)MapFx_ResolveOwner(holder.get()->getObjectAt(i));
            // Retail uses canonical r12 virtual dispatch (slots 0xB0/0xB8/0x314).
            element->clearRecasts();
            element->clearTimedStatuses();
            element->initTension();
            i++;
        }

    }

    // Iterate through mActorList3 (sentinel at offset 0x48)
    // Retail: stores flags unconditionally, then checks null for moveBase calc
    {
        _reslist_node<cf::CfObjectActor*>* cur =
            mActorList3.mStartNodePtr->mNext;
        while (cur != mActorList3.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            // Retail: store flags first, then the null-checked
            // CfObjectActor -> CfObjectMove base conversion.
            actor->mObjectFlags |= cf::CfObject::OBJ_REMOVE;

            {
                cf::CfObjectEne* result = getEffOwner__(actor);
                if (result != nullptr) {
                    result->mLoadFlags |= 0x8000000;
                    CPartsChange_ResetBattleEntry(result, 0, 0);
                }
            }

            cur = cur->mNext;
        }
    }

    // Iterate through mActorList2 (sentinel at offset 0x28)
    {
        _reslist_node<cf::CfObjectActor*>* cur =
            mActorList2.mStartNodePtr->mNext;
        while (cur != mActorList2.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            actor->startAct(0x31, 0, -1, 1);
            cur = cur->mNext;
        }
    }
}
// Handles battle finish / state transition logic.
// Checks various battle state flags and performs cleanup.
void cf::CBattleManager::onActorsEmpty() {
    if (sCItemFourSharedBlock.mCount == 0) return;

    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(4)) {
        if (!cf::CfGameManager::getInstance()->checkFlags_48000()) {
            if (!cf::CfGameManager::getInstance()->getE24Bit22()) {
                // Main path: set up enum list and iterate
                {
                    // __ct__16CfEnumListHolderFv / get__16CfEnumListHolderFv / __dt__16CfEnumListHolderFv come from
                    // CVision.hpp as extern "C" (void* params); no local re-declaration.

                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(0x20, 0x800);

                    list = holder.get();
                    if (list->mObjList.mCount != 0) {
                        CUIWindowManager::createGetItemMulti(&sCItemFourSharedBlock, 0);

                        CItem_clearSharedBox();

                        for (int i = 0; i < 3; i++) {
                            // (real cf::CfGameManager::getPlayer(int) declaration in its header)
                            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
                            if (player != nullptr) {
                                if (player->mDataIndex == 6) {
                                    cf::CfObjectActor* action = MapFx_ResolveOwner(player);
                                    CCharVoiceMan_EnqueueItemVoice(action);
                                    break;
                                }
                            }
                        }
                    } else {
                        CItem_clearSharedBox();
                    }
                }
                return;
            }
        }
    }
    CItem_clearSharedBox();
}
void cf::CBattleManager::CBattleMan_ZeroStateMask() {
    unk84 = 0;
}

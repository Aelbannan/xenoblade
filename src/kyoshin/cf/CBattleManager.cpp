// (CfObjectMove_setAnimModeArgs now has a single unified decl on CfObjectMove.hpp; only one
// form exists, so no pre-include rename is needed here.)
// (single-owner-decl cleanup: all six pre-include renames are gone.
// getArtsSlotRC / getArtsParamRC2 resolve via the single owner decl pair on
// chain/CChainActorList.hpp (CAIAction.hpp's foreign copies removed);
// CtrlObjectParam_GetCharEntry resolves via the aligned u32 owner-form decls (CfObjectPc.hpp
// / CVision.hpp; defined in CtrlObjectParam.cpp); getTableValueByPair__Q2..Fv and
// IdTable_SumValues share aligned extern "C" decls between CChainActorList.hpp /
// CfGameManagerUnityHelpers.hpp / CChainTimer.hpp; ml::pi keeps its
// owner decl on action/CActParamAnim.hpp, with this TU's copies aligned to
// CChain.hpp's const form (const is load-bearing for chain-TU scheduling).)
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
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
// (CfModel_SyncVisFlag/CfObjectMove_initAnimTarget/getUnk80664658/BasicSound + the C-ABI import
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


// Arts-data row returned by CtrlObjectParam_GetCharEntry: the per-entry table scanned by
// scanArtsEntries starts at +0x1C (passed to CtrlObjectParam_GetArtsStatsRow). (CtrlObjectParam_GetCharEntry
// itself resolves via the aligned u32 owner-form decls: CfObjectPc.hpp /
// CVision.hpp; defined in CtrlObjectParam.cpp - no local copy needed.)

// Status add/remove helper (retail CfObjectMove_setAnimModeArgs). The shared headers carry
// two incompatible extern "C" forms ((u8*,...) and (void*,...)); this TU uses
// the u8* form throughout, declared once here.

// Game state check function (name already contains __Fi; extern "C" prevents
// MWCC from double-mangling it to isGlobalCamFlagSet__Fi__Fi).


// C linkage: the retail symbols for these reset helpers are unmangled, and
// they are called as free functions (not member calls) so the call relocs
// keep the retail names.
extern "C" void __ct__80192C10(cf::UnkClass_80192BF4* btlMgr);
// Generic-object holder register/deregister (retail unmangled: the static
// member UnkClass_805764CC::getInstance would mangle to
// getInstance__17UnkClass_805764CCFv; the Fv-suffix here is the retail
// symbol as-is).
extern "C" UnkClass_805764CC* getInstance__Fv();
extern "C" void registerFactoryEvent__FPvPQ22cf13IFactoryEvent(UnkClass_805764CC* holder, cf::IFactoryEvent* ev);
extern "C" void unlinkFactoryById(UnkClass_805764CC* holder, cf::IFactoryEvent* ev);
// Cross-actor id lookup used by func_800F3970's dispatch table (/100 scale).
// (getTableValueByPair__Q2..Fv resolves via the single extern "C" s32 owner decl on
// chain/CChainActorList.hpp, included above - no local copy needed.)

// (Former CBmVFn2C4/CBmVFn2BC manual-slot typedefs removed: slot 0x2C4
// is CfObjectActor::CActorParam_addHate (override form) and slot
// 0x2BC is CActorParam::CActorParam_isBattleLocked; call sites use the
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

// Per-status-count rate bonus (index = CActorParam_getStatusCount()).
static inline f32 getStatusCountRate(cf::CfObjectActor* actor) {
    f32 rates[5] = {0.0f, 0.0f, 0.0f, 0.1f, 0.2f};
    return rates[actor->CActorParam_getStatusCount()];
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
// isBattleStatusActive / findBattleStatusEntry / Counter_TestBit are already declared in
// object/CAIAction.hpp / CVision.hpp (included via CBattleManager.hpp).
// Retail C wrapper (this += 0x18, tail-call): the actor is forwarded in r4 as
// the Chain_FindOrCreateActor key.
int isBattleEventKind1(int);
int classifyBattleCommand(int);
int isBattleEventKind3(int);
// 0.01f (existing lbl_80666DD8 without eu_ is a different symbol)

// --- updateBattleManager imports (retail-unmangled names) ---
void updatePtStateTimer(cf::UnkClass_80192BF4* btlMgr);
extern "C" void refreshPtStateAccum(cf::UnkClass_80192BF4* btlMgr);
// (memberized: CChain_UpdatePerFrame -> CChain::UpdatePerFrame; declaration moved into class CChain)
extern "C" void SysWinBuff_EmptyStubB20(void* btlMgr);
void SysWinLog_PollBattleEnd();

// --- registerBattleActor imports
void CCharVoiceMan_ResetAndAppend();
extern "C" void CCharVoiceMan_LatchPendingVoiceId(void* actor);
void SysWinLog_ResetState();

// --- shared battle-helper externs used by the updateBattleAction / processBattleMove ports ---
u16 getReloadParam0();                              // current chapter/episode
extern "C" f32 getArtsFacing(void*);                         // table[clamp(idx,0,4)] @0x80501978
extern "C" f32 getArtsClampedRate(void*);                         // table[clamp(idx,0,5)] @0x80501990
f32 getArtsScaledSpeed(const u8* btlMgr);                         // per-frame-scaled table @0x805019A8
extern "C" f32 getArtsGaugeRate(void*);                         // table[clamp(idx,0,5)] @0x805019C0
extern "C" void CCharVoiceMan_EnqueueDamageVoice(void*, void*, void*);          // battle-voice enqueue (3 args)
extern "C" void CCharVoiceMan_ClearPlayerVoiceCount(void*);                        // battle-voice clear
extern "C" void CCharVoiceMan_EnqueueHurtVoice(void*, void*, void*);          // battle-voice enqueue (3 args)
extern "C" void seedReloadTmr(s32);
extern "C" s32 CPartsChange_SubmitSpawnRequest(u32, u16);
extern "C" void CCharVoiceMan_EnqueueBattleEventVoice(void*, void*, void*);
extern "C" void CCharVoiceMan_HookPendingBattleVoice(void*);
extern "C" void CCharVoiceMan_EnqueueBreakAndGaugeVoice(void*, void*, int);
extern "C" void CCharVoiceMan_PlayPairVoice(void*, void*);
extern "C" void CCharVoiceMan_TriggerBattleOrPlainVoice(void*);
extern "C" void CCharVoiceMan_TickPlayerVoiceCount(void*);
#include "kyoshin/code_8028130C.hpp"
extern "C" void* getLiveParamPtr(void*);
extern "C" void attachEffectById(void*, void*, u32, u32);
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
extern "C" void BtlDmg_FilterNotifyDamage(void*, u32, int);
void BtlDmg_SetField779(u8);
void BtlDmg_SetByte778(u8);
void BtlDmg_SetByte777(u8);
void BtlDmg_SetDamageType(u8);
void BtlDmg_SetDamageDir(u8);
extern "C" void BtlDmg_NotifyDamage(void*, u32);
// --- forward decls for same-TU battle functions defined later in this file ---
f32 CBattleMan_ApplyStatusRate(u8* obj, void* target);
// Arts-data auxiliary dispatch (vtable pointer at sub+0x84, this = sub);
// defined later in this file (owner: CAttackParam-compatible count slot).
static inline s32 artsSubGetMax(void* sub);
static inline f32 artsSubGetF14(void* sub);
// Retail bool-normalize for (byte & mask): neg/or/rlwinm -> 0/1 (not >>n&1).
#define bmByteBit01(byte, mask) \
    ((s32)((u32)(-(s32)(u8)((byte) & (mask)) | (u8)((byte) & (mask))) >> 31))
// Word bit-test -> double cntlzw/rlwinm (CtrlAct / CfObjectMove pattern).
#define bmFlagBit(flags, mask) \
    (((u32)__cntlzw((u32)__cntlzw((flags) & (mask)) >> 5) >> 5) != 0)




extern "C" void* getFP__FPCc(const char* str);
// Bdat_GetTable_AA34: already declared (void form) by a visible shared header.

extern "C" s32 CItem_rollBoxEntry(s32 a, u16 b);
s32 spawnBankByte(void);
extern "C" void CCharVoiceMan_EnqueueArtsVoice(void* pc, s32 v);


extern "C" float calcBattleDamage(void* obj, void* target, void* source);



extern f32 lbl_80666DD4; // 1.0f

extern f32 lbl_80666DD8; // 0.001f

// Actor/Sub/SubObj/Block deleted: use CfObjectActor / CActorParam_UnkStruct1 / UnkStruct2

extern "C" void CCharVoiceMan_CheckAutoTalk(void*);
extern "C" void CCharVoiceMan_EnqueueDownedActorVoice(void*);
extern "C" void SysWinLog_AdvanceOwnerLadder(void*);
void CCharVoiceMan_EnqueueFreqAndLevelVoice(void*);

// Same-TU battle helper (retail-unmangled name; defined later in this file).

// func_800DCB54 is defined later in this TU with a cf::CActorParam_UnkStruct1* param;
// forward-declare the incomplete type so the declaration matches and the
// call site below stays consistent with the retail tail.

// Move/event data (r31).

// Param struct returned by vf0x224 (r23 = attacker's, r22 = target's).



// E921SlotAcc deleted: use cf::CActorParam_UnkStruct1

// 0xBC-byte move snapshot block copied by value across the damage-preview
// paths. The retail copy codegen is: single words at +0x00/+0x04, eight
// 8-byte chunks +0x08..+0x44, three singles +0x48..+0x50, seven floats
// +0x54..+0x6C, two s16s, a word pair +0x74/+0x78, a single +0x7C, a u16
// +0x80, six word pairs +0x84..+0xB0, then two singles +0xB4/+0xB8.
// evalBattleTarget helpers.
extern "C" void SysWinBuff_EmptyStubB24(void*, void*);
extern "C" void CCharVoiceMan_HookBattleSlotVoice(void*, void*);



// r19: battle-status struct from actor vtable[0x224]


// 0x34-byte battle-event struct consumed by func_800EC918


// ---------------------------------------------------------------------------
// The reconstructed function
// ---------------------------------------------------------------------------
extern "C" void CfSoundMan_playActorSound(u32 a, u32 b, u32 c, u32 d, f32 vol);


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
void CCharVoiceMan_FlagBattleActiveVoice();
extern "C" void dispatchScenarioHelp(void*);
extern "C" void updateBattleHelpState(void*, void*);
extern void BtlDmg_FilterNotifyDamage(void* ptr, u32 id, int arg);


// Battle damage menu functions (CMenuBattleDamage)
extern void BtlDmg_SetField779(u8 val);
extern void BtlDmg_SetByte778(u8 val);
extern void BtlDmg_SetByte777(u8 val);
extern void BtlDmg_SetDamageType(u8 val);
extern void BtlDmg_SetDamageDir(u8 val);
extern void BtlDmg_NotifyDamage(void* ptr, u32 val);
// Dispatches battle event calls to actor objects based on the dispatch-table
// entry at sBattleEventTable[idx]: selector 0 -> obj1, 1 -> obj2, 2 -> both,
// anything else -> every entry of the manager's second actor list.
// Signature matches the single shared decl on CBattleManager.hpp; the
// typed views are recovered up front (pointer casts emit no code).
// Performs battle cleanup: chain maintenance, enum list iteration with virtual calls,
// actor list flag updates, and action cleanup.
// Retail linker names for helpers called from CBattleManager::refreshChainEnum / CBattleManager::onActorsEmpty.
extern "C" void CPartsChange_ResetBattleEntry(void*, u32, u32);
void CItem_clearSharedBox();
class IUIWindow;
extern "C" IUIWindow* UIWin_CreateB4790Win(u32, u32);
extern "C" void CCharVoiceMan_EnqueueItemVoice(void*);

// (.data absorb deleted: typified above as B080/B110/B784/B790 +
// switch-slot reservations; the MWCC vtable run closes the section.)
// (rodata absorb deleted: typified above as tables + strings)
// Retail cf::CBattleManager::spInstance is an 8-byte .sbss object: the singleton pointer above
// + one trailing word that no code in this TU names (zero at boot). A plain
// tentative definition is enough: MWCC auto-routes small zero-init data to
// .sbss, and an explicit section declspec is rejected here (error 33044).
// Typed so the section raw-matches without an absorb blob.
// (sdata absorb deleted: typified above as six .sdata pointer tables)
unsigned int lbl_eu_80663F00_tail[1];
// (sdata2 absorb deleted: typified above as individual .sdata2 defs)

// Forward declarations (definitions below follow retail .text order).
namespace cf {
void applyBattleDamage(CfObjectPc* pObjectPc, CfObjectEne* pObjectEne);
}
s32 findFreeBattleSlot(cf::CActorParam_UnkStruct1* obj);
f32 CBattleMan_ApplyStatusRate(u8* obj, void* target);
extern "C" float calcBattleDamage(void* obj, void* target, void* source);
// CBattleMan_SetPartyFlagReset..DropBattleFlag10 are now cf::CBattleManager members.


// Re-arm every enumerated kind-0x20 object (battle-capable actors) once the
// battle lists empty: re-run setup, refresh the battle status and reset the
// status counter. Shared tail of FactoryEvent2 / unregisterBattleActor.
static inline void resetEnumeratedBattleActors() {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x20, 0);

    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CActorParam* actor = (cf::CActorParam*)MapFx_ResolveOwner(holder.get()->getObjectAt(i));
        actor->CActorParam_setupActorState();
        actor->CActorParam_refreshBattleStatus();
        actor->CActorParam_initStatusCounter();
    }

}

// Arts-data category (+0x3C) / art type (+0x40), read as int (retail cmpwi).
static inline int artsCategory(const cf::CAttackParam* arts) { return arts->unk3C; }
static inline int artsType(const cf::CAttackParam* arts) { return arts->unk40; }

// Battle-actor registration: actors already in mActorList1 only refresh the
// busy check; unregistered idle actors are pushed into the lists, notified
// through their vtable holders and the battle-event chain, and reset the
// sudden-commu voice state when they become the lone list-2 member.
// World position of an actor (its CfObjectMove sub-object).
static inline ml::CVec3* actorPos(cf::CfObjectActor* actor) {
    return static_cast<cf::CfObjectMove&>(*actor).CfObject_getPosVector();
}

// Half-width of an actor's frontal hit cone.
static inline f32 halfHitRange(cf::CActorParam* actor) {
    f32 range = actor->CActorParam_getHitRange();
    // The retail 0.5f cone scale lives in the shared .sdata2 pool constant;
    // reading it into a local keeps the multiply's operand slots in source
    // order (retail fmuls f0, f1, f0), which a folded literal reverses.
    f32 scale = 0.5f;
    return range * scale;
}

// Bounds of an actor's side hit window: the half cone widened by the
// window center (CActorParam_getHitCenter).
static inline f32 sideConeMin(cf::CActorParam* actor) {
    f32 center = actor->CActorParam_getHitCenter();
    f32 range = actor->CActorParam_getHitRange();
    f32 scale = 0.5f;
    return -(range * scale + center);
}
static inline f32 sideConeMax(cf::CActorParam* actor) {
    f32 center = actor->CActorParam_getHitCenter();
    f32 range = actor->CActorParam_getHitRange();
    f32 scale = 0.5f;
    return range * scale + center;
}

// Bearing of (x, z) in radians (FIdx -> rad), relative to the given facing.
static inline f32 relativeBearing(f32 x, f32 z, f32 facing) {
    f32 bearing = nw4r::math::Atan2Rad(x, z);
    return bearing - facing;
}

// Party slot (1-based) an arts record belongs to.
static inline int artsOwnerSlot(const cf::CAttackParam* arts) { return arts->unk44; }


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
static inline s32 roundedMoveDamage(cf::CActorParam_UnkStruct1* slot) {
    f32 sum = slot->unk5C + slot->unk60;
    if (sum < 0.0f) return 0;
    if (slot->mFlagsArray[0].flags & 0x80) return 0;
    return (s32)(sum + (sum > 0.0f ? 0.5 : -0.5));
}
static inline void accumulateMoveDamage(f32& total, cf::CActorParam_UnkStruct1* slot) {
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


// Arts-data auxiliary dispatch (vtable pointer at sub+0x84, this = sub).
// Slot 0x0C returns the s32 count/index (CAttackParam::getMax shape, cf.
// CtrlAct.cpp - the arts rows share that vtable for the count slot).
// CAttackParam lays its vptr after the 0x84-byte record prefix, so these are
// plain virtual calls of the real class.
static inline s32 artsSubGetMax(void* sub) {
    return ((cf::CAttackParam*)sub)->getArtsFlagByte();
}
// Slot 0x14 sibling (returns f32).
static inline f32 artsSubGetF14(void* sub) {
    return ((cf::CAttackParam*)sub)->getArtsGaugeMax();
}

// status id of an object = *(CObjectState::Func11(unk4-holder)) -- slot 0x30
// on the move sub-object reached through CActorState::unk4.
static inline u32 getStatusId(void* o) {
    void* holder = (void*)((cf::CActorState*)o)->unk4;
    void* p = ((cf::CObjectState*)holder)->getStateData();
    return *(u32*)p;
}
static inline s32 hasStatus(void* o, int id) {
    int sid = (int)getStatusId(o);
    return testActorStatus((u8*)o, &sid, id);
}


static inline void installSlot(cf::CfObjectActor* obj, cf::CfObjectActor* src, u8 typeByte) {
    cf::CAIActionSlot slot;
    slot.unk00 = src->field_0x74;
    slot.entry.b9 = typeByte;
    slot.entry.b10 = 0x64;
    slot.unk12 = -1;
    slot.unk14 = 0.0f;
    slot.entry.flags = 0;
    slot.entry.b2 = 0x25;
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
static inline u8 resistMask(const cf::CActorParam_UnkStruct3* bs, int idx, u8 mask) {
    return bs->unk70[idx].unk0 & mask;
}
static inline bool resistBit(const cf::CActorParam_UnkStruct3* bs, int idx, int cat) {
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
// value16: switch(cat){4:mS64 5:mS66 6:mS68 7:mS6A 8:mS6C 9:mS6E}
static inline s16 value16(const cf::CActorParam_UnkStruct3* bs, int cat) {
    switch (cat) {
        case 4: return bs->field_64;
        case 5: return bs->field_66;
        case 6: return bs->field_68;
        case 7: return bs->field_6A;
        case 8: return bs->field_6C;
        case 9: return bs->field_6E;
        default: return 0;
    }
}
// Status categories 4..9 also resist once their resistance value reaches the threshold.
static inline int resistCheck(const cf::CActorParam_UnkStruct3* bs, int idx, int cat, int threshold) {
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
static inline int weakCheck(const cf::CActorParam_UnkStruct3* bs, int cat) {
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

// Plain-bit form of resistBit/resistCheck (updateBattleAction's copy of the
// counter-status loop tests the bits without the u8 narrowing).
static inline bool resistBitPlain(const cf::CActorParam_UnkStruct3* bs, int idx, int cat) {
    switch (cat) {
    case 1: case 2: case 3: return (bs->unk70[idx].unk0 & 0x80) != 0;
    case 4: return (bs->unk70[idx].unk0 & 0x01) != 0;
    case 5: return (bs->unk70[idx].unk0 & 0x02) != 0;
    case 6: return (bs->unk70[idx].unk0 & 0x04) != 0;
    case 7: return (bs->unk70[idx].unk0 & 0x08) != 0;
    case 8: return (bs->unk70[idx].unk0 & 0x10) != 0;
    case 9: return (bs->unk70[idx].unk0 & 0x20) != 0;
    default: return false;
    }
}
static inline int resistTest(const cf::CActorParam_UnkStruct3* bs, int idx, int cat, int threshold) {
    switch (cat) {
    case 1: case 2: case 3: return resistBitPlain(bs, idx, cat);
    case 0: return 0;
    default:
        if (value16(bs, cat) >= threshold) return 1;
        return resistBitPlain(bs, idx, cat);
    }
}
// effect class for the actor (0x7ED8 switch): {4:0x42 5:0x4C 6:0x44 7:0x46
//                                             8:0x4A 9:0x48}
static inline u32 effectClass(int cat) {
    switch (cat) {
        case 4: return 0x42;
        case 5: return 0x4C;
        case 6: return 0x44;
        case 7: return 0x46;
        case 8: return 0x4A;
        case 9: return 0x48;
        default: return 0;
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

// Distance between two actors' positions.
static inline f32 actorDistance(cf::CfObjectActor* from, cf::CfObjectActor* to) {
    ml::CVec3 d = *from->CfObject_getPosVector() - *to->CfObject_getPosVector();
    return PSVECMag((const Vec*)&d);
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
// via CActorState::unk4, CBattleState Func31/33/22 on the +8 sub-object.)


namespace cf {

    //Plays attack sound effects when a player character hits an enemy?
    void applyBattleDamage(CfObjectPc* pObjectPc, CfObjectEne* pObjectEne){
        CActorParam_UnkStruct1* param = pObjectPc->CActorParam_getBattleStats();
        cf::CfObjectActor* ene = (cf::CfObjectActor*)pObjectEne;

        if(param->mFlagsArray[0].flags & CActorParam_UnkStruct1::FLAG_BIT_1){
            CfSoundMan::playActorSound(0, 0x192, 0, 0, 0.6f);
            CfSoundMan::playActorSound(0, 0x191, 0, 0, 0.6f);
        }else if(param->mFlagsArray[0].flags & 0x2000){
            CfSoundMan::playActorSound(0, 0x1C5, 0, 0, 0.6f);
        }else{
            cf::CAttackParam* sub = param->unk50;

            if(sub != nullptr){
                if(sub->unk78 & CActorParam_UnkStruct1::FLAG_BIT_24){
                    if((s32)pObjectEne->CActorParam_getActorType() == 1 ||
                    (s32)pObjectEne->CActorParam_getActorType() == 2){
                        if(!(sub->unk78 & CActorParam_UnkStruct1::FLAG_BIT_9)){
                            CfSoundMan::playActorSound(0, 0x1B4, 0, 0, 0.6f);
                            return;
                        }
                    }else if(!(sub->unk78 & CActorParam_UnkStruct1::FLAG_BIT_9)){
                        CfSoundMan::playActorSound(0, 0x1B5, 0, 0, 0.6f);
                        return;
                    }
                }else if((sub->unk78 & CActorParam_UnkStruct1::FLAG_BIT_25)
                && !(sub->unk78 & CActorParam_UnkStruct1::FLAG_BIT_9)){
                    CfSoundMan::playActorSound(0, 0x1B5, 0, 0, 0.6f);
                    return;
                }
                
                u16 type = sub->unk40;
                if((s32)type == 1){
                    if(sub->unk78 & CActorParam_UnkStruct1::FLAG_BIT_8){
                        CfSoundMan::playActorSound(0, 0x1AF, 0, 0, 0.6f);
                    }else{
                        //likely an inline
                        if(pObjectEne != nullptr && (ene->unk64 & 0x2)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParam_GetCharEntry(ene->unk8C_3);
                            arts->equip.getStats(1);
                        }

                        if((s32)pObjectEne->CActorParam_getActorType() == 1 ||
                        (s32)pObjectEne->CActorParam_getActorType() == 2){
                            CfSoundMan::playActorSound(0, 0x1AE, 0, 0, 0.6f);
                        }else{
                            CfSoundMan::playActorSound(0, 0x1AD, 0, 0, 0.6f);
                        }
                    }
                }else if((s32)type == 2){
                    if(sub->unk78 & CActorParam_UnkStruct1::FLAG_BIT_8){
                        CfSoundMan::playActorSound(0, 0x1AC, 0, 0, 0.6f);
                    }else{
                        //likely an inline
                        if(pObjectEne != nullptr && (ene->unk64 & 0x2)){
                            cf::CtrlObjectParamEntry* arts = CtrlObjectParam_GetCharEntry(ene->unk8C_3);
                            arts->equip.getStats(1);
                        }

                        if((s32)pObjectEne->CActorParam_getActorType() == 1 ||
                        (s32)pObjectEne->CActorParam_getActorType() == 2){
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

// Searches for a matching value in this->field_B8 entries and this->+8 array.
// Returns 1 if field_78 bit 0 is clear, or if a matching non-zero element is
// found without a live actor bound to it. Returns 0 otherwise.
s32 findFreeBattleSlot(cf::CActorParam_UnkStruct1* obj) {
    s32 result = 0;
    s32 i;
    u8* p;
    u32* kp;
    u32* entryBase;
    // Retail 0x800D880C shape notes: the 16-word scan is a counted loop that
    // MWCC unrolls 8x into a two-trip CTR loop, keeping the dead induction
    // update (li r4,0 / addi r4,r4,7). The key cursor (kp) and the byte scan
    // cursor (p) stay distinct locals so the match flag lands in r0; the
    // loop-exit goto keeps that r0 allocation (see MWCC_PATTERNS
    // "Counted loop unrolls to CTR + dead induction counter"). The second
    // pass keeps the obj+j*4 entry temp (e) for the retail rlwinm/add shape.
    // kp mirrors entryBase (fixed key base); p is the advancing scan cursor.
    // i is the counted-loop index MWCC converts to CTR (dead update kept).
    // s holds the per-check scan word so the scan side loads first.

    // If bit 0 of field_78 is clear, report 1
    if ((obj->mFlagsArray[1].flags & 1) == 0) {
        result = 1;
    } else {
        entryBase = obj->unkB8;
        if (entryBase != nullptr) {
            u32 found;
            kp = entryBase;
            p = (u8*)entryBase;
            for (i = 0; i < 16; i++) {
                u32 s = *(u32*)(p + 8);
                if (s == kp[1]) { found = 1; goto out; }
                p += 4;
            }
            found = 0;
        out:
            if (!found || findObjectById((s32)kp[1]) == 0) {
                // Second pass: walk the u32 array at obj+8 (up to 16 entries); stop at
                // the first non-zero word and report whether it equals obj->unk4.
                {
                    u8* scan = (u8*)obj;
                    for (s32 j = 0; j < 16; j++) {
                        if (*(u32*)(scan + 8) != 0) {
                            u8* e = (u8*)obj + j * 4;
                            if (*(u32*)(e + 8) == obj->unk4) {
                                result = 1;
                            }
                            break;
                        }
                        scan += 4;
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
f32 CBattleMan_ApplyStatusRate(u8* obj, void* target) {
    if (obj == nullptr || target == nullptr) return 1.0f;

    f32 result = 1.0f;
    cf::CActorParam_UnkStruct1* targetData = (cf::CActorParam_UnkStruct1*)target;
    u32 targetFlags = targetData->mFlagsArray[1].flags;
    s32 stackVal;

    if (targetFlags & 0x200) {
        if (((cf::CBattleState*)(obj + 8))->CBattleState_isStatusActive(0xB4)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)((cf::CBattleState*)(obj + 8))->CBattleState_findStatusEntry(0xB4);
            result -= 0.01f * (f32)(s32)entry->unk10;
        }
    } else if (targetFlags & 0xC00) {
        if (((cf::CBattleState*)(obj + 8))->CBattleState_isStatusActive(0xB5)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)((cf::CBattleState*)(obj + 8))->CBattleState_findStatusEntry(0xB5);
            result -= 0.01f * (f32)(s32)entry->unk10;
        }
    }

    if (((cf::CBattleState*)(obj + 8))->CBattleState_isStatusActive(0xB3)) {
        cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)((cf::CBattleState*)(obj + 8))->CBattleState_findStatusEntry(0xB3);
        result += 0.01f * (f32)(s32)entry->unk10;
    }

    if (((cf::CBattleState*)(obj + 8))->CBattleState_isStatusActive(0xB6)) {
        cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)((cf::CBattleState*)(obj + 8))->CBattleState_findStatusEntry(0xB6);
        result -= 0.01f * (f32)(s32)entry->unk10;
    }

    // Fetch the stat object through CActorParam_getStatusTable (vtable slot
    // 0x290); each IdTable_GetSum receives its return value as arg1
    if (((cf::CActorParam*)obj)->CActorParam_getStatusTable() != nullptr) {
        // Reload flags from target (retail: lwz r0, 0x78(r31))
        if (targetData->mFlagsArray[1].flags & 0xC00) {
            if (IdTable_GetSum(((cf::CActorParam*)obj)->CActorParam_getStatusTable(), 0x64, &stackVal)) {
                result -= 0.01f * (f32)(s32)stackVal;
            }
        }

        if (targetData->unk5C > 0.0f) {
            if (IdTable_GetSum(((cf::CActorParam*)obj)->CActorParam_getStatusTable(), 0x6F, &stackVal)) {
                result += 0.01f * (f32)(s32)stackVal;
            }
        }

            if (IdTable_GetSum(((cf::CActorParam*)obj)->CActorParam_getStatusTable(), 0x71, &stackVal)) {
            if (((cf::CfObjectActor*)obj)->unk1528 != 0) {
                result -= 0.01f * (f32)(s32)stackVal;
            }
        }

            if (IdTable_GetSum(((cf::CActorParam*)obj)->CActorParam_getStatusTable(), 0x70, &stackVal)) {
            if (((cf::CActorParam*)obj)->unk3374 & 0x200000) {
                result += 0.01f * (f32)(s32)stackVal;
            }
        }
    }

    if (result < 0.0f) result = 0.0f;
    return result;
}

// Calculates the cumulative damage multiplier from status / chain / arts bonuses.
extern "C" float calcBattleDamage(void* obj, void* target, void* source){
    float result = 1.0f;
    s32 v;
    cf::CAttackParam* src;
    cf::CfObjectActor* status = (cf::CfObjectActor*)target;

    // Linked source arts object at +0x50 (or null if there is no source).
    if (source != nullptr) {
        src = ((cf::CActorParam_UnkStruct1*)source)->unk50;
    } else {
        src = nullptr;
    }

    // ---- Target-side bonuses ----
    if (target != nullptr) {
        if (status->CBattleState_isStatusActive(0x8f) != 0) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)status->CBattleState_findStatusEntry(0x8f);
            result += 0.01f * (f32)entry->unk10;
        } else if (status->CBattleState_isStatusActive(0x8e) != 0) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)status->CBattleState_findStatusEntry(0x8e);
            result += 0.01f * (f32)entry->unk10;
        }

        if (((cf::CActorParam*)target)->CActorParam_getStatusTable() != nullptr && src != nullptr &&
            (src->unk78 & 0x40000000) && artsCategory(src) == 3) {
            if (IdTable_GetSum(((cf::CActorParam*)target)->CActorParam_getStatusTable(), 0x3e, &v) != 0) {
                result += 0.01f * (f32)v;
            }
        }
    }

    // ---- Attacker-side bonuses ----
    if (obj != nullptr) {
        // Chain gauge when the source is a chain art (or absent).
        if (src == nullptr || artsCategory(src) == 3) {
            if (cf::CBattleManager::spInstance->mChain.HasMemberEntry((cf::CfObjectActor*)obj) != 0) {
                result += cf::CBattleManager::spInstance->mChain.mChainCombo.mGauge.mVal1;
            }
        }

        if (((cf::CActorParam*)obj)->CActorParam_getStatusTable() != nullptr) {
            if (src != nullptr && (src->unk78 & 0x40000000) && artsCategory(src) == 3) {
                if (IdTable_GetSum(((cf::CActorParam*)obj)->CActorParam_getStatusTable(), 0x3d, &v) != 0) {
                    result += 0.01f * (f32)v;
                }
            }

            // Art type 5 on the source: 0x42 value
            if (src != nullptr && (src->unk78 & 0x40000000) && artsType(src) == 5) {
                if (IdTable_GetSum(((cf::CActorParam*)obj)->CActorParam_getStatusTable(), 0x42, &v) != 0) {
                    result += 0.01f * (f32)v;
                }
            }

            // Generic 0x3f value against the target's move-flag / hit-rate gate
            if (src != nullptr && (src->unk78 & 0x40000000)) {
                if (IdTable_GetSum(((cf::CActorParam*)obj)->CActorParam_getStatusTable(), 0x3f, &v) != 0 &&
                    target != nullptr &&
                    ((cf::CfObjectActor*)obj)->CfObjectActor_sharesMoveFlags((cf::CfObjectActor*)target) != 0 &&
                    ((cf::CActorParam*)target)->CActorParam_getHitRate() < 0.5f) {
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
        UnkClass_805764CC* classPtr = getInstance__Fv();
        registerFactoryEvent__FPvPQ22cf13IFactoryEvent(classPtr, (cf::IFactoryEvent*)this);
        // Retail tail of the ctor: zero the trailing f32 timer slot.
        mVision.unk26238 = 0.0f;
    }

    // CChainCombo's dtor is inline in CChainCombo.hpp: retail only keeps the
    // weak copy at 0x800D9704 and the vtable in CChainCombo.o's .data run.

    // CChainMember/CChainChance/CChainEffect dtors are inline too (their
    // vtables live in CChain.o / CChainEffect.o); their weak copies land here
    // like CChainCombo's.

    inline CChainTime::~CChainTime() {
        // MWCC emits the +0x14 vptr store for the virtual destructor
        // (__vt__Q22cf10CChainTime); the body only resets the timer.
        resetChainTime();
    }

    inline CChainState::~CChainState() {
    }

    CBattleManager::~CBattleManager(){
        // Deregister from the holder. MWCC emits the vptr store from the
        // virtual destructor declaration (retail symbol
        // __vt__Q22cf14CBattleManager); retail calls getInstance__Fv /
        // unlinkFactoryById with C linkage.
        unlinkFactoryById(getInstance__Fv(), this);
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
        __ct__80192C10(&unk19C);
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
    updatePtStateTimer(&unk19C);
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
                if (cf::CfGameManager::isGimmickActive(obj) == 0) {
                    mActorList1.remove(obj);
                    _reslist_node<cf::CfObjectActor*>* n;
                    for (n = mActorList2.mStartNodePtr->mNext; n != mActorList2.mStartNodePtr; n = n->mNext) {
                        cf::CfObjectActor* item = n->mItem;
                        if (obj == item) {
                            mActorList2.removeAll(item);
                            break;
                        }
                    }
                    for (n = mActorList3.mStartNodePtr->mNext; n != mActorList3.mStartNodePtr; n = n->mNext) {
                        cf::CfObjectActor* item = n->mItem;
                        if (obj == item) {
                            mActorList3.removeAll(item);
                            break;
                        }
                    }
                    break;
                }
                if (obj != nullptr) {
                    int state = *(u32*)((cf::CObjectState*)((cf::CfActorField04*)obj)->field_0x04)->getStateData();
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
        // Removed-object callback from the factory manager; obj->unk64 holds
        // the object's spawn-kind flags.
        if(obj->unk64 & 0x20){
            this->CBattleMan_EmitVisionEvent(dynamic_cast<cf::CfObjectEff*>(obj));
            return;
        }

        // Kinds 0x02 / 0x04 are battle actors: drop them from the lists.
        if(!(obj->unk64 & 0x02) && !(obj->unk64 & 0x04)) return;

        cf::CfObjectActor* target = (cf::CfObjectActor*)MapFx_ResolveOwner(obj);

        // If the target is a member of mActorList1, unregister it everywhere.
        if(mActorList1.find((CfObjectActor*)target) != mActorList1.end()){
            mActorList1.removeAll((CfObjectActor*)target);
            mChain.NotifyStateChange((u32)target);

            if(target->unk64 & 0x02){
                mActorList2.remove((CfObjectActor*)target);
            }else{
                mActorList3.remove((CfObjectActor*)target);
            }

            if(((cf::CBattleManager*)cf::CBattleManager::spInstance)->mActorList3.size() != 0) return;
            onActorsEmpty();
            if(((cf::CBattleManager*)cf::CBattleManager::spInstance)->mActorList1.size() != 0) return;

            for(int i = 0; i < 3; i++){
                void* player = cf::CfGameManager::getPlayer(i);
                cf::CfObjectActor* action = MapFx_ResolveOwner(player);
                if(action != nullptr){
                    ((cf::CObjectState*)((cf::CActorState*)action)->unk4)->clearStateFlags8(0x400000);
                    ((cf::CObjectState*)((cf::CActorState*)action)->unk4)->clearStateFlags8(0x800000);
                    ((cf::CObjectState*)((cf::CActorState*)action)->unk4)->clearStateFlags8(0x80000000);
                    dispatchItemLoad(action, 0x8000000);
                    dispatchItemLoad(action, 0x10000000);
                }
            }

            setPartyMaskFlag(1, 1);
            // Clear the bit-28 global state flag (rlwinm mask 29..27).
            gmPauseFlags &= ~0x8;
            CChain_ForwardVoiceClear(&mChain);

            resetEnumeratedBattleActors();
        }
    }
}

void cf::CBattleManager::registerBattleActor(cf::CfObjectActor* actor) {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) return;

    if (actor->unk3374 & 0x08000000) return;
    if (actor->unk3374 & 0x00002000) return;

    // Is the actor already registered in mActorList1?
    if (mActorList1.find(actor) == mActorList1.end() && actor->CActorParam_isBattleLocked() == 0) {
        // Register the actor in the lists.
        mActorList1.push_back(actor);
        mChain.chkActorList(actor);
        if (actor->unk64 & 0x2) {
            mActorList2.push_back(actor);
        } else {
            mActorList3.push_back(actor);
        }

        // Notify the vtable-holder sub-object.
        ((cf::CfObject*)actor->mSubObj38)->CfObject_forwardSubObject();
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
        if (count <= 1 && (actor->unk64 & 0x2)) {
            CCharVoiceMan_ResetAndAppend();
            SysWinLog_ResetState();
            mSuddenCommu.resetPairTimer();
        }

        if (actor->unk64 & 0x4) {
            ((cf::CfObject*)actor->mSubObj38)->CfObject_notifyActiveMember();
            CCharVoiceMan_LatchPendingVoiceId(actor);
        }
    } else {
        // Already registered or busy: retail re-runs the check call.
        actor->CActorParam_isBattleLocked();
    }
}
void cf::CBattleManager::unregisterBattleActor(cf::CfObjectActor* target) {
    if(cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) return;

    // Only proceed if the target is actually a member of mActorList1.
    if(mActorList1.find(target) != mActorList1.end()){
        mActorList1.removeAll(target);
        mChain.NotifyStateChange((u32)target);

        // Check target flag bit 0x02 at +0x3F00 to decide list
        if(target->unk64 & 0x02){
            mActorList2.remove(target);
        }else{
            mActorList3.remove(target);
        }
    }else{
        return;
    }

    // Call vfunc at +0x3ED4 object's vtable[0x7C]
((cf::CfObject*)target->mSubObj38)->CfObject_notifyMemberRemoved();

    // Call target's vtable[0x2E4]
    target->CActorParam_resetGaugeEntries();

    // If target flag bit 0x04 at +0x3F00 is set, do extra cleanup
    if(target->unk64 & 0x04){
        target->CActorParam_setupActorState();
        target->CActorParam_refreshBattleStatus();
        // Call secondary vtable at +0x3E9C, vtable[0x50]
        target->CObjectParam_signalActionEnd(0);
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
    if(!(target->unk64 & 0x04)){
        if(((cf::CBattleManager*)cf::CBattleManager::spInstance)->mActorList1.size() != 0) return;
    }

    // Player cleanup loop
    for(int i = 0; i < 3; i++){
        cf::CActorParam* player = (cf::CActorParam*)cf::CfGameManager::getPlayer(i);
        cf::CActorParam* action = (cf::CActorParam*)MapFx_ResolveOwner(player);
        if(action != nullptr){
            ((cf::CObjectState*)((cf::CActorState*)action)->unk4)->clearStateFlags8(0x400000);
            ((cf::CObjectState*)((cf::CActorState*)action)->unk4)->clearStateFlags8(0x800000);
            ((cf::CObjectState*)((cf::CActorState*)action)->unk4)->clearStateFlags8(0x80000000);
            dispatchItemLoad(action, 0x8000000);
            dispatchItemLoad(action, 0x10000000);
        }
    }

    // Call virtual setPartyMaskFlag(mgr, 1, 1)
    setPartyMaskFlag(1, 1);

    // Clear global flag (rlwinm mask 29..27 clears bit 28)
    gmPauseFlags &= ~0x8;
    CChain_ForwardVoiceClear(&mChain);

    resetEnumeratedBattleActors();
}

// True when value is an actor in mActorList1 (the battle participants).
bool cf::CBattleManager::listHasValue(unsigned int value) {
    _reslist_node<CfObjectActor*>* sentinel = mActorList1.mStartNodePtr;
    _reslist_node<CfObjectActor*>* current = sentinel->mNext;
    while (current != sentinel && (unsigned int)current->mItem != value)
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
    cf::CActorParam_UnkStruct1* sub = (actor)->CActorParam_getMoveRecord();
    cf::CAttackParam* subObj = sub->unk50;
    if (subObj == nullptr) return;
    if (sub->unk48 == 0) return;

    // Dispatch target: actor flag bit1 selects the arts-data path.
    u32 targetId;
    if (actor->unk64 & 0x02) {
        cf::CfObjectPc* pc = getCfObjectPc(static_cast<cf::CfObjectMove*>(actor));
        targetId = sub->unk4 == 0 ? pc->CObjectParam_getSelfObjectId() : sub->unk4;
        if (targetId == 0) return;
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
        if (static_cast<cf::CfObjectMove*>(pc) == player) {

            CheckUnk84Flag(1);
        }
    } else {
        targetId = actor->CObjectParam_getSelfObjectId();
    }

    // The target must carry one of the two active bits.
    cf::CfObject* targetObj = (cf::CfObject*)findObjectById(targetId);
    if (targetObj == nullptr) return;
    if (!(targetObj->unk64 & 0x04) && !(targetObj->unk64 & 0x02)) return;
    cf::CfObjectActor* res = MapFx_ResolveOwner(targetObj);

    // Reset the move record when the 0x08000000 flag is clear.
    if (!(sub->mFlagsArray[1].flags & 0x08000000)) {
        sub->mFlagsArray[0].flags = 0;
        sub->mFlagsArray[1].flags &= 0xFFFF0F00;
        std::memset(sub->unk8, 0, sizeof(sub->unk8));
        sub->unk68 = res->CActorParam_getHp();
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

        f32 power;
        f32 range = (f32)subObj->unk64 * ml::deg2rad;
        power = subObj->unk60;
        u32 mask = enumMask[subObj->unk5C][!(actor->unk64 & 0x02)];
        s32 shape = subObj->unk5E;

        // Skill modifier 0x77 raises the base power inside its window.
        s32 bonus;
        if (actor->CActorParam_getStatusTable() != 0 &&
            IdTable_GetSum(actor->CActorParam_getStatusTable(), 0x77, &bonus) != 0 &&
            (subObj->unk78 & 0x40000000) && 20.0f >= power && power >= 15.0f) {
            power += (f32)bonus;
            if (power > 25.0f) {
                power = 25.0f;
            }
        }

        // Doubled power for the flagged actor class.
        if ((subObj->unk78 & 0x40000000) && (actor->unk64 & 0x04) &&
            subObj->unk2C) {
            power *= 2.0f;
        }

        // Origin: the 0x64 sample point (else the actor position), with the
        // height eased halfway back to the actor; the remaining drop extends
        // the reach.
        ml::CMat34* sample = (ml::CMat34*)actor->CfObject_getPosSample(0x64);
        ml::CVec3 origin;
        origin.set(sample != nullptr
            ? sample->getTranslation()
            : *actor->CfObject_getPosVector());
        origin.y -= (origin.y - actor->CfObject_getPosVector()->y) / 2.0f;
        f32 dy = origin.y - actor->CfObject_getPosVector()->y;
        if (dy) {
            power = nw4r::math::FSqrt(dy * dy + power * power);
        }

        f32 facing = actor->CfObjectActor_getAdjustedFacing();
        if (cf::CBattleManager::spInstance->mChain.isBattleType()) {
            origin = *actor->CfObject_getPosVector();
        }

        // Status 0x95 forces a cone with its own angle.
        if (!(subObj->unk78 & 0x40000000)) {
            cf::CBattleStateEntry* entry = actor->CBattleState_findStatusEntry(0x95);
            if (entry != nullptr) {
                range = (f32)(s32)entry->unk10 * ml::deg2rad;
                shape = 1;
            }
        }

        u32 filter = 8;
        if (actor->unk64 & 0x02) {
            filter = 0;
        }
        if (actor->unk64 & 0x04) {
            u16 id = actor->unk8C_3;
            if (id == 0x8B3 || id == 0x8B4 || id == 0x8A0 || id == 0x6C5 || id == 0x5F2 ||
                id == 0x607 || id == 0x60B || id == 0x11C || id == 0x9C5) {
                filter = 0;
            }
        }

        if (shape == 1) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->rebuildByDistanceCone(&origin, filter, power, range, facing);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == 2) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->rebuildByDistanceCone(&origin, filter, power, range, facing + ml::pi);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == 3) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->rebuildByDualCone(&origin, filter, power, range, facing + ml::pi * 0.5f,
                                            range, facing - ml::pi * 0.5f);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == 4) {
            holder.get()->startEnumObjects(mask, 0x1000);
            holder.get()->filterInRange(&origin, filter, power);
        } else if (shape == 5) {
            holder.get()->startEnumObjects(mask, 0x1000);
            range = (f32)subObj->unk64 / 100.0f;
            holder.get()->filterInSweep(&origin, power, range, facing, filter);
            holder.get()->filterInRange(&origin, 0, power);
        } else if (shape == 6) {
            holder.get()->startEnumObjects(mask, 0x1000);
            range = (f32)subObj->unk64 / 100.0f;
            ml::CVec3* pos = res->CfObject_getPosVector();
            holder.get()->filterInRange(pos, filter, range);
        } else if (shape == 7) {
            holder.get()->startEnumObjects(mask, 0x1000);
        } else {
            holder.get()->clear();
            if ((int)subObj->unk5C == 2) {
                holder.get()->appendObjectById(actor->field_0x74);
            } else {
                holder.get()->appendObjectById(res->field_0x74);
                holder.get()->filterInRange(&origin, 0, power);
            }
        }

        // Self-targeting arts always include the user.
        if ((int)subObj->unk5C == 2) {
            bool found = false;
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                u32 selfId = actor->field_0x74;
                if (holder.get()->getObjectIdAt(i) == selfId) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                holder.get()->appendObjectById(actor->field_0x74);
            }
        }

        // Record the participants that are not battle-locked.
        cf::CfObjEnumList* list = holder.get();
        std::memset(sub->unk8, 0, sizeof(sub->unk8));
        u32 i = 0;
        int n = 0;
        for (; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* o = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
            if (o->CActorParam_isBattleLocked() == 0 &&
                ((int)subObj->unk5C != 0xB || o != actor)) {
                sub->unk8[n++] = o->field_0x74;
            }
        }
    }

    // Snapshot the 0xBC state block through vt 0x298, then publish it back via
    // vt 0x2A0 (vt 0x2B4 fires for side effects only when its flag is clear).
    if (!(sub->mFlagsArray[1].flags & 0x08000000)) {
        actor->CActorParam_initBattleStats();
    }
    cf::CActorParam_UnkStruct1* snapshot = actor->CActorParam_getBattleStats();
    *snapshot = *(cf::CActorParam_UnkStruct1*)sub;
    *actor->CActorParam_getStagingStats() = *snapshot;

    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        if (!actor->CBattleState_isStatusActive(0x2F)) {
            subObj->unk80 = artsSubGetF14(subObj);
        }
        if (!actor->CBattleState_isStatusActive(0x30)) {
            actor->CActorParam_addHitCharge(0.0f);
        }
        if (!actor->CBattleState_isStatusActive(0x31)) {
            f32 penalty = (f32)(s32)subObj->unk34;
            if (penalty < 0.0f) {
                if (actor->CBattleState_isStatusActive(0x12C)) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)actor->CBattleState_findStatusEntry(0x12C);
                    if (entry != nullptr) {
                        penalty *= 1.0f -
                                   (f32)(s32)entry->unk10 / 100.0f;
                    }
                }
            }
            actor->CActorParam_addArtsGauge(-penalty);
        }
    }

    if (actor->unk8C_3 == 1 && (actor->unk64 & 0x02) &&
        (subObj->unk78 & 0x4000)) {
        cf::CArtsSet* artsSet = actor->CActorParam_getArtsSet();
        artsSet->unk0 = 0;
        actor->CBattleState_clearStatusId(0xEA);
    }

    if (subObj->unk78 & 0x40000000) {
        if (actor->unk64 & 0x02) {
            if (subObj->unk28 != 1) {
                bindIndexedEffect(0x7A, static_cast<cf::CfObjectMove*>(actor));
                s32 voiceId = 0;
                if (actor->CActorParam_getStatusTable() != 0) {
                    cf::CActorParamStatusTable* skill2 = actor->CActorParam_getStatusTable();
                    IdTable_GetSum(skill2, 0x3B, &voiceId);
                }
                cf::CBattleManager::spInstance->func_800F3970(actor, nullptr, 0x0B, (s32)voiceId);
            }
        } else {
            if (subObj->unk78 & 0x80000000) {
                bindIndexedEffect(0x7D, static_cast<cf::CfObjectMove*>(actor));
            } else {
                bindIndexedEffect(0x7C, static_cast<cf::CfObjectMove*>(actor));
            }
        }
        SysWinLog_AdvanceOwnerLadder(actor);
        CCharVoiceMan_EnqueueFreqAndLevelVoice(actor);
    } else {
        CCharVoiceMan_EnqueueDownedActorVoice(actor);
        if (sub->mFlagsArray[1].flags & 0x02000000) {
            BtlDmg_FilterNotifyDamage((void*)actor->field_0x74, 2, 0x10);
        } else if (sub->mFlagsArray[1].flags & 0x01000000) {
            BtlDmg_FilterNotifyDamage((void*)actor->field_0x74, 1, 0x10);
        }
    }

    if (actor->CActorParam_getStatusTable() != 0) {
        if (findFreeBattleSlot((cf::CActorParam_UnkStruct1*)sub) != 0) {
            cf::CActorParamStatusTable* skill3 = actor->CActorParam_getStatusTable();
            if (Counter_TestBit(skill3, 0x3C) != 0) {
                if (sub->mFlagsArray[1].flags & 0x800) {
                    if (subObj->unk28 != 1) {
                        actor->CActorParam_resetTensionState(actor->CActorParam_getStatusCount() + 1);
                    }
                } else if (sub->mFlagsArray[1].flags & 0x400) {
                    if (subObj->unk78 & 0x4000) {
                        actor->CActorParam_resetTensionState(actor->CActorParam_getStatusCount() + 1);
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
void cf::CBattleManager::dispatchBattleAI(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorParam_UnkStruct1* move) {
    if(enemy == nullptr) return;

    if(move->mFlagsArray[1].flags & 0x10) return;

    // 13-entry random ai table; the two vt[0x28] flags pin entries 0 and 4.
    for(int i = 0; i < 13; i++){
        if(move->mFlagsArray[1].flags & 0x40) continue;
        move->unk84[i] = ml::math::mtRand(100);
        if(CheckUnk84Flag(0x2000) != 0){
            if(i == 4 || i == 0) move->unk84[i] = 0x63;
        }else if(CheckUnk84Flag(0x4000) != 0){
            if(i == 4 || i == 0) move->unk84[i] = 0;
        }
    }

    move->mFlagsArray[1].flags |= 0x40000040;
    cf::CAttackParam* sub = move->unk50;
    if(sub == nullptr) return;

    // Bearing from the move source to the enemy (paired-single subtract).
    ml::CVec3* objPos = actorPos(obj);
    ml::CVec3 diff = *actorPos(enemy) - *objPos;

    // Relative angle, wrapped into [-pi, pi).
    f32 angle;
    if(enemy->unk64 & 0x02){
        f32 bearing = nw4r::math::Atan2Rad(diff.x, diff.z);
        angle = bearing - enemy->CfObject_getMoveHeadAngle();
        while(ml::pi <= angle) angle -= ml::tau;
        while(angle < -ml::pi) angle += ml::tau;
    }else{
        cf::CfObject* target = (cf::CfObject*)((cf::CfObject*)((u8*)enemy + 0x3E9C))->CfObject_getCurrentTarget();
        angle = relativeBearing(diff.x, diff.z, *(f32*)((u8*)target + 0xC));
        while(ml::pi <= angle) angle -= ml::tau;
        while(angle < -ml::pi) angle += ml::tau;
    }

    // Aim-sector flags from the enemy's facing cone.
    if(-halfHitRange(enemy) <= angle &&
       angle <= halfHitRange(enemy)){
        move->mFlagsArray[0].flags |= 0x82000000;
    }else{
        if(sideConeMin(enemy) <= angle &&
           angle <= sideConeMax(enemy)){
            move->mFlagsArray[0].flags |= 0x84000000;
        }else{
            move->mFlagsArray[0].flags |= 0x81000000;
        }
    }

    // Dispatch by the linked sub-object's move type.
    switch(sub->unk3C){
    case 1:
    case 2:
        setupBattleMove(obj, enemy, move);
        break;
    case 3:
        handleBattleMoveEvent(obj, enemy, move);
        break;
    case 4:
    case 5:
    case 6:
        handleMoveType45(obj, enemy, move);
        break;
    }

    move->mFlagsArray[1].flags |= 0x40000010;
    // u16 dispatch counter at +0x80 of the move block.
    move->unk80 = mVision.unk26234;
    mVision.unk26234++;
}

// Battle move/arts setup: initialises the move block, routes to prepareBattleMove
// or the combo path from the arts object's flag, then runs the damage-gap
// checks (status windows, arts-type gates) that set the counter/knockback
// flags on move->mFlagsArray[0] before the shared func_800DCB54 tail.
void cf::CBattleManager::setupBattleMove(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorParam_UnkStruct1* move) {
    if (enemy == 0) return;


    move->unk58 = 1.0f;
    cf::CAttackParam* arts = move->unk50;
    move->unk54 = 1.0f;
    move->unk5C = 0.0f;
    move->unk60 = 0.0f;
    move->unk64 = 0.0f;

    if (obj->unk64 & 0x2) {
        if (move->mFlagsArray[1].flags & 0x400) {
            refreshPtStateAccum(&unk19C);
        }
    }

    if (arts->unk78 & 0x8) {
        move->mFlagsArray[0].flags |= 0x80000001;
    } else {
        prepareBattleMove(obj, enemy, move);
    }

if (mChain.HasMemberEntry(obj) != 0) {
        move->mFlagsArray[0].flags |= 0x80004000;
    }

    if (move->mFlagsArray[1].flags & 0x20) return;

    if ((move->mFlagsArray[0].flags & 1) && !(move->mFlagsArray[0].flags & 2) &&
        !(enemy->unk3374 & 0x1000) &&
enemy->CfObject_getMoveFactor() &&
        enemy->CBattleState_isStatusActive(0x32) == 0) {
        s32 flag = 0;

            if (enemy->CBattleState_isStatusActive(0xCE) && (move->mFlagsArray[1].flags & 0x800)) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)enemy->CBattleState_findTopStatusEntry(0xCE);
                s32 val = arts->getArtsFlagByte();
                if (entry->unk10 >= val) flag = 1;
            }

        if (flag == 0 &&
            (!(arts->unk78 & 0x2000) ||
             artsOwnerSlot(arts) == obj->CActorParam_getStatsSlot() + 1)) {
            int type = arts->unk58;
            if (type == 1) {
                if (!enemy->CBattleState_isStatusActive(0xF) &&
                    !enemy->CBattleState_isStatusActive(0x10)) {
                    if (enemy->CBattleState_isStatusActive(0x29)) {
                        cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)enemy->CBattleState_findStatusEntry(0x29);
                        if ((s32)move->unk84[12] >= e->unk10) {
                            move->mFlagsArray[0].flags |= 0x80010000;
                        }
                    } else {
                        move->mFlagsArray[0].flags |= 0x80010000;
                    }
                }
            } else if (type == 2) {
                int canApply = 1;
                if (enemy->CActorParam_getStatusTable()) {
                    if (Counter_TestBit(enemy->CActorParam_getStatusTable(), 0x76)) canApply = 0;
                }
                if (enemy->CBattleState_isStatusActive(0x28)) {
                    cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)enemy->CBattleState_findStatusEntry(0x28);
                    if ((s32)move->unk84[12] < e->unk10) canApply = 0;
                }
                if (canApply) move->mFlagsArray[0].flags |= 0x80020000;
            }
        }
    }

    func_800DCB54(obj, enemy, move);
}
// Battle event handler: the damage-gap checks of setupBattleMove (status
// windows, arts-type gates) that set the counter/knockback flags on
// move->mFlagsArray[0], followed by the emitBattleEvents tail.
void cf::CBattleManager::handleBattleMoveEvent(cf::CfObjectActor* attacker, cf::CfObjectActor* enemy, cf::CActorParam_UnkStruct1* move) {
    if (enemy == nullptr) return;

    cf::CAttackParam* arts = move->unk50;

    move->mFlagsArray[1].flags |= 0x40000100;

    if (!(move->mFlagsArray[0].flags & 2) &&
        !(enemy->unk3374 & 0x1000) &&
        enemy->CfObject_getMoveFactor() &&
        enemy->CBattleState_isStatusActive(0x32) == 0) {
        s32 flag = 0;

        if (enemy->CBattleState_isStatusActive(0xCE) && (move->mFlagsArray[1].flags & 0x800)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)enemy->CBattleState_findTopStatusEntry(0xCE);
            s32 val = arts->getArtsFlagByte();
            if (entry->unk10 >= val) flag = 1;
        }

        if (flag == 0) {
            int type = arts->unk58;
            if (type == 1) {
                if (!enemy->CBattleState_isStatusActive(0xF) &&
                    !enemy->CBattleState_isStatusActive(0x10)) {
                    if (enemy->CBattleState_isStatusActive(0x29)) {
                        cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)enemy->CBattleState_findStatusEntry(0x29);
                        if ((s32)move->unk84[12] >= e->unk10) {
                            move->mFlagsArray[0].flags |= 0x80010000;
                        }
                    } else {
                        move->mFlagsArray[0].flags |= 0x80010000;
                    }
                }
            } else if (type == 2) {
                int canApply = 1;
                if (enemy->CActorParam_getStatusTable()) {
                    if (Counter_TestBit(enemy->CActorParam_getStatusTable(), 0x76)) canApply = 0;
                }
                if (enemy->CBattleState_isStatusActive(0x28)) {
                    cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)enemy->CBattleState_findStatusEntry(0x28);
                    if ((s32)move->unk84[12] < e->unk10) canApply = 0;
                }
                if (canApply) move->mFlagsArray[0].flags |= 0x80020000;
            }
        }
    }

    emitBattleEvents(attacker, enemy, move);
}

void cf::CBattleManager::handleMoveType45(cf::CfObjectActor* obj, cf::CfObjectActor* enemy, cf::CActorParam_UnkStruct1* move) {
    cf::CAttackParam* subObj = move->unk50;
    if (subObj == nullptr) return;
    
    if (obj->unk64 & 0x2) {
        if (obj->unk8C_3 == 7) {
            if (move->mFlagsArray[1].flags & 0x400) {
                int result = getFirstFreeSlot();
                if (result != -1) {
                    spawnPcEffect(subObj->unk40, -1);
                }
            }
        }
    }
    
    switch (subObj->unk3C) {
    case 5:
    case 6:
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

// Move deleted: use CActorParam_UnkStruct1

void cf::CBattleManager::prepareBattleMove(cf::CfObjectActor* arg1, cf::CfObjectActor* arg2, cf::CActorParam_UnkStruct1* move) {
    if (arg2 == nullptr) return;

    cf::CActorParam_UnkStruct3* prm1 = arg1->CActorParam_getBattleParams();
    cf::CActorParam_UnkStruct3* prm2 = arg2->CActorParam_getBattleParams();
    cf::CAttackParam* sub = move->unk50;

    s32 hitVal = 0;
    s32 res = 0;
    if (sub->unk78 & 0x8) res = 2;
    if ((arg1->unk64 & 0x4) && (sub->unk78 & 0x80000000)) res = 2;
    if (move->mFlagsArray[1].flags & 0x1000) res = 2;

    if (res == 0) {
        // The target must be able to react at all.
        if (!hasStatus(arg2, 0x805) && !arg2->CBattleState_isStatusActive(0x9) &&
            !arg2->CBattleState_isStatusActive(0xb) && !arg2->CBattleState_isStatusActive(0xf) &&
            !hasStatus(arg2, 0x4) && !hasStatus(arg2, 0x19) && !hasStatus(arg2, 0x1a) &&
            !hasStatus(arg2, 0x1b) && !arg2->CBattleState_isStatusActive(0x32) &&
            !arg2->CBattleState_isStatusActive(0xf8) && !arg2->CBattleState_isStatusActive(0xeb) &&
            !arg2->CBattleState_isStatusActive(0xf0) && !arg2->CBattleState_isStatusActive(0xf1) &&
            !arg2->CBattleState_isStatusActive(0xf8) && !arg2->CBattleState_isStatusActive(0xf7) &&
            !arg2->CBattleState_isStatusActive(0x106) && arg2->mTarget[0] != nullptr &&
            arg2->mTarget[0]->getAnimModelId() != 0x31) {
            f32 chance = 0.0f;
            if ((int)sub->unk3C == 1 || (int)sub->unk3C == 5) {
                // Evade chance.
                f32 lo = 0.0f;
                f32 hi = 95.0f;
                f32 mod = 1.0f;
                chance = lo;
                if (arg1->CActorParam_getStatusTable() != 0) {
                    s32 q;
                    if (IdTable_GetSum(arg1->CActorParam_getStatusTable(), 0x1D, &q)) {
                        mod -= (f32)q / 100.0f;
                    }
                    if (IdTable_GetSum(arg1->CActorParam_getStatusTable(), 0x7E, &q) &&
                        (move->mFlagsArray[0].flags & 0x2000000)) {
                        chance = lo - (f32)q;
                    }
                }
                if ((arg1->unk64 & 0x2) && arg1->CActorParam_getStatusCount() == 0) res = 1;
                if ((arg1->unk64 & 0x2) && arg1->CActorParam_getStatusCount() == 1) chance += 50.0f * mod;
                if (arg2->CBattleState_isStatusActive(0x116)) res = 1;
                s32 lv = arg2->CActorParam_getActorLevel() - arg1->CActorParam_getActorLevel();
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
                chance -= (f32)prm2->field_36;
                if (arg1->unk64 & 0x2) chance += 0.25f * (f32)prm1->field_36;
                if ((int)cf::CfGameManager::getCurrentSlotIndex() == 4) {
                    if ((arg1->unk64 & 0x2) && arg1->CBattleState_isStatusActive(0xa2)) {
                        chance -= (f32)arg1->CBattleState_findStatusEntry(0xa2)->unk10;
                    } else if ((arg2->unk64 & 0x2) && arg2->CBattleState_isStatusActive(0xa2)) {
                        chance += (f32)(arg2->CBattleState_findStatusEntry(0xa2)->unk10 / 2);
                    }
                }
                if (arg2->CBattleState_isStatusActive(0xd1)) chance += 200.0f;
                if (arg2->CBattleState_isStatusActive(0xf5)) {
                    chance += 50.0f;
                    if (arg2->CActorParam_getHitRate() < 0.15f) chance += 25.0f;
                } else if (arg1->CBattleState_isStatusActive(0xf5)) {
                    chance -= 50.0f;
                    if (arg2->CActorParam_getHitRate() < 0.15f) chance -= 25.0f;
                }
                if (arg2->CBattleState_isStatusActive(0x114)) chance += 200.0f;
                chance -= (f32)(sub->unk36 * artsSubGetMax(sub));
                f32 rate = chance + (f32)(prm2->field_1E - prm1->field_1E);
                if (rate < lo) {
                    rate = lo;
                } else if (rate > hi) {
                    rate = hi;
                }
                if (res == 0 && (s32)move->unk84[1] % 100 < (int)rate) res = 1;
                hitVal = (int)rate;
            } else {
                // Block chance.
                f32 lo = chance;
                f32 hi = 90.0f;
                if ((int)arg2->CActorParam_getActorType() == 2 || (int)arg2->CActorParam_getActorType() == 0xa) {
                    if ((arg1->unk3374 & 0x4000) && !(arg1->unk3374 & 0x8000)) res = 3;
                }
                if ((arg1->unk64 & 0x2) && arg1->CActorParam_getStatusCount() == 0) res = 3;
                if (arg2->CBattleState_isStatusActive(0x116)) res = 3;
                if ((arg1->unk64 & 0x2) && arg1->CActorParam_getStatusCount() == 1) chance += 25.0f;
                if (arg1->CActorParam_getStatusTable() != 0) {
                    if (Counter_TestBit(arg1->CActorParam_getStatusTable(), 0x82)) {
                        chance -= (f32)(sub->unk36 * artsSubGetMax(sub));
                    }
                    s32 q;
                    if (IdTable_GetSum(arg1->CActorParam_getStatusTable(), 0x7E, &q) &&
                        (move->mFlagsArray[0].flags & 0x2000000)) {
                        chance -= (f32)q;
                    }
                }
                s32 lv = arg2->CActorParam_getActorLevel() - arg1->CActorParam_getActorLevel();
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
                if (arg1->unk64 & 0x2) chance -= (f32)(sub->unk36 * artsSubGetMax(sub));
                if (chance < lo) {
                    chance = lo;
                } else if (chance > hi) {
                    chance = hi;
                }
                if (res == 0 && (s32)move->unk84[1] % 100 < (int)chance) res = 3;
                hitVal = (int)chance;
            }
        }
        if (res == 0) res = 2;
    }

    // Apply the intent flag: 1 = evaded, 2 = hit, 3 = blocked.
    if (res == 1) move->mFlagsArray[0].flags |= 0x80000004;
    if (res == 2) move->mFlagsArray[0].flags |= 0x80000001;
    if (res == 3) move->mFlagsArray[0].flags |= 0x80000008;

    if (move->mFlagsArray[1].flags & 0x1000) return;

    if ((int)sub->unk3C == 1 || (int)sub->unk3C == 5) {
        // Guard: a hit on a target that can still react may be turned into a
        // guaranteed full-damage guard by the target type.
        if (!(sub->unk78 & 0x8) && (move->mFlagsArray[0].flags & 1)) {
            s32 threshold = 100;
            if ((int)arg2->CActorParam_getActorType() == 1) {
                if (arg2->CBattleState_isStatusActive(0x9) || arg2->CBattleState_isStatusActive(0xf) ||
                    arg2->CBattleState_isStatusActive(0x10)) {
                    threshold = 0;
                }
                if (!arg1->CBattleState_isStatusActive(0xea) && !arg1->CBattleState_isStatusActive(0xcf) &&
                    !arg1->CBattleState_isStatusActive(0xd0) && !(arg1->unk3374 & 0x4000) &&
                    (s32)move->unk84[1] < threshold) {
                    move->unk54 = 1.0f;
                    move->mFlagsArray[0].flags |= 0x80000041;
                    goto guarded;
                }
            } else if ((int)arg2->CActorParam_getActorType() == 2) {
                if (arg2->CBattleState_isStatusActive(0x9) || arg2->CBattleState_isStatusActive(0xf) ||
                    arg2->CBattleState_isStatusActive(0x10)) {
                    threshold = 0;
                }
                if (!(arg1->unk3374 & 0x8000) && !arg1->CBattleState_isStatusActive(0xd0) &&
                    (s32)move->unk84[1] < threshold) {
                    move->unk54 = 1.0f;
                    move->mFlagsArray[0].flags |= 0x80000041;
                    goto guarded;
                }
            } else if ((int)arg2->CActorParam_getActorType() == 0xa) {
                if ((arg1->unk3374 & 0x4000) && !(arg1->unk3374 & 0x8000) && (s32)move->unk84[1] < 100) {
                    move->unk54 = 1.0f;
                    move->mFlagsArray[0].flags |= 0x80000041;
                    goto guarded;
                }
            }
        }
    } else if ((int)sub->unk3C == 2 || (int)sub->unk3C == 6) {
        if (arg2->CBattleState_isStatusActive(0xf7) && arg2->CfObjectActor_sharesMoveFlags(arg1) == 0 &&
            (move->mFlagsArray[0].flags & 1)) {
            arg2->CBattleState_findStatusEntry(0xf7);
            u32 f78 = move->mFlagsArray[1].flags;
            if ((f78 & 0x200) || ((f78 & 0x400) && !(f78 & 0x800))) {
                move->mFlagsArray[0].flags |= 0x80000080;
            }
        }
    }

    if (!(move->mFlagsArray[0].flags & 1)) return;

    // Critical hit.
    {
        s32 crit = 0;
        if (hasStatus(arg2, 0x805) || hasStatus(arg2, 0x4) || hasStatus(arg2, 0x19) ||
            hasStatus(arg2, 0x1a) || hasStatus(arg2, 0x1b) || arg2->CBattleState_isStatusActive(0x9) ||
            arg2->CBattleState_isStatusActive(0xb) || arg2->CBattleState_isStatusActive(0xf) ||
            arg2->CBattleState_isStatusActive(0xf0) || arg2->CBattleState_isStatusActive(0xf1) ||
            arg2->CBattleState_isStatusActive(0xf8)) {
            crit = 1;
        }
        if (crit == 0 && (int)sub->unk3C != 1) crit = 1;
        if (crit == 0 && arg2->CBattleState_isStatusActive(0xeb) && !(move->mFlagsArray[1].flags & 0x800)) crit = 2;
        if (crit == 0 && arg2->CBattleState_isStatusActive(0x10c) && !(move->mFlagsArray[1].flags & 0x800)) crit = 2;
        if (crit == 0 && (arg1->unk64 & 0x4) && (sub->unk78 & 0x80000000)) crit = 1;
        if (sub->unk78 & 0x8) crit = 1;
        if (crit == 0) {
            s32 thr;
            if (arg2->unk64 & 0x2) {
                thr = prm2->field_55;
                s32 d = arg2->CActorParam_getActorLevel() - arg1->CActorParam_getActorLevel();
                if (d < -2 || d > 2) thr += d * 5;
            } else {
                thr = hitVal + prm2->field_55;
            }
            if (thr < 0) {
                thr = 0;
            } else if (thr > 0x5f) {
                thr = 0x5f;
            }
            if ((s32)move->unk84[2] % 100 < thr) crit = 2;
        }
        if (crit == 2) move->mFlagsArray[0].flags |= 0x80000002;
    }
    return;

guarded:
    // Guard: full ratio, tagged with the next shared dispatch serial.
    move->unk5C = move->unk54 * move->unk58;
    if (arg2->CBattleState_isStatusActive(0x1)) move->unk5C = 0.0f;
    move->mFlagsArray[1].flags |= 0x40000020;
    move->unk80 = mVision.unk26234;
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
// CActorParam::CActorParam_getStatusTable and slot 0xAC on the +0x3E9C
// move sub-object is CfObject::CfObject_getPosVector; call sites use
// the real virtuals directly.)

// ---------------------------------------------------------------------------
// func_800DCB54
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names kept verbatim)
// ---------------------------------------------------------------------------

// Static tables decoded from retail .data (see notes for full listing).

// ---------------------------------------------------------------------------
void cf::CBattleManager::func_800DCB54(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move) {
    // ----------------------------------------------------------
    // 0x5150 prologue / early guards
    // ----------------------------------------------------------
    cf::CAttackParam* sub;
    // Shared out-param for testActorStatus (lifetimes don't overlap). One slot
    // keeps frame at -336; five separate locals grew it to -352.
    s32 outVal;

    if (target == 0) return;                        // 0x5154 cmpwi r5,0

    // 0x51C0: load tag, init ratios (58/54/5C/60/64), then bit0 gate
    {
        u32 tag = move->mFlagsArray[0].flags;
        f32 zero = 0.0f;
        f32 one = 1.0f;
        move->unk58 = one;                       // 0x51D0
        move->unk54 = one;                       // 0x51D4
        move->unk5C = zero;                      // 0x51D8
        move->unk60 = zero;                      // 0x51DC
        move->unk64 = zero;                      // 0x51E0
        if (!(tag & 0x1)) return;                   // 0x51CC/0x51E4
    }

    // 0x51E8: grab params (sub loaded before first vcall -- retail r21)
    sub = move->unk50;
    cf::CActorParam_UnkStruct3* atkParam =
        attacker->CActorParam_getBattleParams();
    cf::CActorParam_UnkStruct3* tgtParam =
        target->CActorParam_getBattleParams();
    {
        cf::CActorParam_UnkStruct3* res20C = target->CActorParam_getArtsDataBlock();

        // 0x5230: type gate -- only 1 and 5 take the main block (lhz + signed cmpi)
        if ((s32)sub->unk3C == 1 || (s32)sub->unk3C == 5) {
        // MAIN BLOCK (types 1/5), 0x800DD730
        // ================================================================
        f32 f26;
        f32 f28;
        {
            f26 = (f32)res20C->field_60 / 100.0f;
            f28 = (f32)tgtParam->field_60 / 100.0f - f26;
        }
        s32 atkValue = atkParam->field_2C;
        s32 tgtValue = tgtParam->field_2E;
        // --- hit-flag conditional zero of f26 (0x800DD78C) ---
        // Reload field_74 after float convert (retail lwz after fdivs).
        {
            u32 tag = move->mFlagsArray[0].flags;
            // Retail: field_74 bits 6/5/7 gate hf bits 0x2/0x4/0x1 (rlwinm 30/29/31).
            if (tag & 0x2000000) {
                u16 hf = *(u16*)(target)->CActorParam_getBattleHitFlags();
                if (!(hf & 0x2)) f26 = 0.0f;
            } else if (tag & 0x4000000) {
                u16 hf = *(u16*)(target)->CActorParam_getBattleHitFlags();
                if (!(hf & 0x4)) f26 = 0.0f;
            } else if (tag & 0x1000000) {
                u16 hf = *(u16*)(target)->CActorParam_getBattleHitFlags();
                if (!(hf & 0x1)) f26 = 0.0f;
            }
        }
        f28 += f26;                                     // 0x800DD804

        // 0x800DD80C: sub->unk78 bit24 (0x80) -> average r25
        if (sub->unk78 & 0x80) {
            atkValue = (atkValue + atkParam->field_1E) / 2;
        }

        // --- clamp [-1.0, 0.9] ---
        if (f28 < -1.0f) f28 = -1.0f;
        else if (f28 > 0.9f) f28 = 0.9f;

        // --- zero ratio under data-map flags ---
        // Retail: li r26,0 then f28=(f32)r26 via xoris/fsubs (not lfs 0.0).
        if (target->CBattleState_isStatusActive(0x13)) {
            tgtValue = 0;
            f28 = (f32)(s32)tgtValue;
        }
        if (bmFlagBit(attacker->unk64, 0x4) &&
            (move->mFlagsArray[1].flags & 0x800)) {
            tgtValue = 0;
            f28 = (f32)(s32)tgtValue;
        }

        // --- hit quality flags (0x800DD8B8) ---
        // Literal-first compares -> retail fcmpo operand order (f0,f28).
        if (0.0f < f28 && f28 < 0.5f) {
            move->mFlagsArray[0].flags |= 0x80100000;
        } else if (0.5f <= f28 && f28 < 1.0f) {
            move->mFlagsArray[0].flags |= 0x80200000;
        }

        // --- guard path: move->mFlagsArray[1].flags bit21 (0x200) ---
        if (move->mFlagsArray[1].flags & 0x200) {
            s32 vf = artsSubGetMax(sub);
            s32 rangeValue = sub->unk38[0] + (s32)sub->unk6C[0] * (vf - 1);
            if (bmFlagBit(attacker->unk64, 0x2)) {
                // Dual fctiwz spills (retail sp+168/176): keep both floats live.
                f32 f2 = atkParam->field_24;
                f32 atkValueF = (f32)(s32)atkValue;
                f32 f1 = atkParam->field_28 - f2;
                u32 rollValue = move->unk84[4];
                f32 dF = 1.0f + f1;
                s32 d = (s32)dF;
                f32 sumF = atkValueF + f2;
                atkValue = (s32)sumF + ((s32)rollValue % d);
            } else {
                rangeValue = (s32)((f32)(s32)rangeValue *
                           (f32)(s32)(((s32)move->unk84[4] % 21) + 90) /
                           100.0f);
            }
            move->unk54 =
                (f32)(s32)(atkValue - tgtValue) * (f32)(s32)rangeValue / 100.0f;

            if (attacker->CBattleState_isStatusActive(0xC8)) {
                attacker->CBattleState_findStatusEntry(0xC8);       // presence (retail always fetches)
                move->unk54 *= 0.5f;
            }
            if (move->unk54 < 1.0f)
                move->unk54 = 1.0f;
            move->unk54 = move->unk54 - move->unk54 * f28;
            goto main_tail;
        }

        // --- non-guard: move->mFlagsArray[1].flags bits 20-21 (0x600) ---
        if (move->mFlagsArray[1].flags & 0x600) {
            // 0x800DDAB0: same r25 variance as above
            if (bmFlagBit(attacker->unk64, 0x2)) {
                f32 f2 = atkParam->field_24;
                f32 atkValueF = (f32)(s32)atkValue;
                f32 f1 = atkParam->field_28 - f2;
                u32 rollValue = move->unk84[4];
                f32 dF = 1.0f + f1;
                s32 d = (s32)dF;
                f32 sumF = atkValueF + f2;
                atkValue = (s32)sumF + ((s32)rollValue % d);
            }
            // three sub-vtable calls; lo/hi stay live across call3 (retail r18/r19)
            s32 lo = sub->unk38[0] + (s32)sub->unk6C[0] * (artsSubGetMax(sub) - 1);
            s32 hi = sub->unk38[1] + (s32)sub->unk6C[1] * (artsSubGetMax(sub) - 1);
            s32 roll = (s32)move->unk84[4];
            s32 vmax = artsSubGetMax(sub);
            s32 span = hi - lo + 1;
            s32 picked = sub->unk38[0] + (s32)sub->unk6C[0] * (vmax - 1) +
                         (s32)(roll % span);
            move->unk54 =
                (f32)(s32)(atkValue - tgtValue) * (f32)(s32)picked / 100.0f;       // 0x800DDBE4

            // 0x800DDBF0: clamp + apply ratio
            if (move->unk54 < 1.0f)
                move->unk54 = 1.0f;
            move->unk54 = move->unk54 - move->unk54 * f28;

            // 0x800DDC10: 0x93 -> field_58 += 0.5 ; 0xC0 -> += val/10 - 1
            if (attacker->CBattleState_isStatusActive(0x93)) {
                move->unk58 += 0.5f;
            }
            if (attacker->CBattleState_isStatusActive(0xC0)) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0xC0);
                move->unk58 +=
                    (f32)(s32)(u32)entry->unk10 / 10.0f - 1.0f;
            }
            // MAIN: no 0x4E/0x55/0x56 status block (ALT-only at 0x800DEF20).
        }

    main_tail:;
        // ================================================================
        // MAIN-BLOCK TAIL (0x800DDC80): combo / level-diff / vf0x308
        // ================================================================
        // --- 0x800DDC80: target vf0x2A4 (combo) checks ---
        {
            cf::CActorParam_UnkStruct1* p = target->CActorParam_getMoveRecord();
            if (p->mFlagsArray[1].flags & 0x400) {
                void* f4 = target->CActorState::unk4;
                outVal = *(s32*)(((cf::CObjectState*)(f4))->getStateData());
                // Retail: cmpi r3,0 (no bool-normalize neg/or).
                if (testActorStatus(target, &outVal, 0x806) == 0 &&
                    !(target->trailer.entry.flags & 0x20))
                    goto main_combo_skip;
                cf::CActorParam_UnkStruct1* sub2 = (target)->CActorParam_getMoveRecord();
                if (sub2->unk50 == 0) goto main_combo_skip;
                cf::CActorParam_UnkStruct1* sub3 = (target)->CActorParam_getMoveRecord();
                cf::CAttackParam* sub4 = sub3->unk50;
                // MAIN: bonus applies when combo target type != 1
                if ((s32)sub4->unk3C == 1) goto main_combo_skip;
                cf::CActorParam_UnkStruct1* sub5 = (target)->CActorParam_getMoveRecord();
                cf::CAttackParam* sub6 = sub5->unk50;
                if ((s32)sub6->unk42 == 1) goto main_combo_skip;
                move->unk58 += 0.5f;                 // 0x800DDD48
            }
        main_combo_skip:;
        }

        // --- 0x800DDD58: level-difference multiplier (main thresholds) ---
        {
            s32 tl = (s32)(target)->CActorParam_getActorLevel();
            s32 al = (s32)(attacker)->CActorParam_getActorLevel();
            s32 diff = tl - al;
            if (diff >= -2) {
                if (diff >= 6) move->unk54 *= 0.5f;
                else if (diff >= 3) move->unk54 *= 0.75f;
            } else {
                if (diff < -9) move->unk54 *= 2.0f;
                else if (diff < -5) move->unk54 *= 1.5f;
                else move->unk54 *= 1.25f;
            }
        }

        // --- 0x800DDE18: field_74 bit15 (0x4000) -> vf0x308 table ---
        // Retail: u32-copy 5 words to stack, vcall, lfsx from the copy.
        if (move->mFlagsArray[0].flags & 0x4000) {
            move->unk58 += getStatusCountRate(attacker);
        }

        // --- 0x800DDE7C: art-type dispatch (guard: !data 0x13) ---
        if (!target->CBattleState_isStatusActive(0x13)) {
            if (resistCheck(tgtParam, 2, sub->unk40, 200)) {
                move->mFlagsArray[0].flags |= 0x80000800;
                move->unk54 *= -1.0f;
            } else if (resistCheck(tgtParam, 0, sub->unk40, 100)) {
                move->unk54 *= 0.5f;
            } else if (weakCheck(tgtParam, sub->unk40)) {
                move->unk58 += 0.25f;
            }
        }
        // ================================================================
        // 0x800DE590 (post-dispatch, shared): position-diff, 0xCE reaction,
        // crit block.
        // ================================================================
        // --- 0x800DE590: attacker/target chain-pos diff -> field_58 ---
        if (target->unk3374 & 0x20000) {
            f32 ty = target->CfObject_getPosVector()->y;
            f32 d = __fabs(attacker->CfObject_getPosVector()->y - ty);
            if (d >= 10.0f) move->unk58 += 2.0f;         // 0x800DE5E8
        }

        // --- 0x800DE5F8: 0xCE reaction block ---
        if (target->CBattleState_isStatusActive(0xCE)) {
            if (move->mFlagsArray[1].flags & 0x800) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findTopStatusEntry(0xCE);
                if ((s32)(u32)entry->unk10 >= artsSubGetMax(sub)) {
                    move->unk54 = 1.0f;
                    move->mFlagsArray[0].flags |= 0x80002000;
                }
            }
        }

        // --- 0x800DE660: field_74 bit1 (0x2) -> direct ratio clamp, else crit ---
        if (move->mFlagsArray[0].flags & 0x2) {
            // 0x800DE66C: field_54 *= (0.5 - (f32)targetParam->field_54)
            move->unk54 *= 0.5f - (f32)tgtParam->field_54;
        } else {
            // ================================================================
            // CRIT BLOCK (0x800DE698..0x800DE8DC) -- r20 accumulation
            // ================================================================
        s32 critRate = atkParam->unk38;
        if (bmFlagBit(attacker->unk64, 0x2)) {
            critRate += sCritRateByStatusCount[attacker->CActorParam_getStatusCount()];
        }
        bool critBoost = false;
        if ((sub->unk78 & 0x4) &&
            (target->unk3374 & 0x100)) {   // bit23 -> 0x100
            critBoost = true;
            critRate += 0x19;
        }
        if (sub->unk78 & 0x10) {
            f32 f1 = attacker->CActorParam_getArtsGauge();
            critRate = (s32)((f32)(s32)critRate + f1 * 0.5f);
        }
        if (sub->unk78 & 0x2) {
            critRate = 100;
        }
        {
            cf::CActorParamStatusTable* st = attacker->CActorParam_getStatusTable();
            if (st != 0) {
                st = attacker->CActorParam_getStatusTable();
                if (Counter_TestBit(st, 0x59) && (move->mFlagsArray[1].flags & 0x2000000)) {
                    critRate = 100;
                }
                st = attacker->CActorParam_getStatusTable();
                if (Counter_TestBit(st, 0x5A) && (move->mFlagsArray[1].flags & 0x1000000)) {
                    critRate = 100;
                }
            }
        }
        if (target->CBattleState_isStatusActive(0xC2)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0xC2);
            critRate -= (s32)(u32)entry->unk10;
        }
        // 0x800DE804: signed (field_98 % 100) < r20 -> crit (mulhw), else skip
        if ((s32)move->unk84[5] % 100 < critRate) {
            f32 f26 = 0.25f;
            if (target->CBattleState_isStatusActive(0xF) ||
                target->CBattleState_isStatusActive(0x10)) {
                f26 += 0.25f;                            // 0.5 total
            }
            if (critBoost) f26 += 0.25f;
            if ((void*)(attacker)->CActorParam_getStatusTable() != 0) {
                s32 sv;
                if (IdTable_GetSum(attacker->CActorParam_getStatusTable(), 0x51, &sv)) {
                    f26 += (f32)(s32)sv / 100.0f;
                }
            }
            move->unk58 += f26;
            move->mFlagsArray[0].flags |= 0x80000100;
        }

        }
        } else {
            // ============================================================
            // ALT BLOCK (0x800DE8FC): same shape as main, uses +0x62 ranges,
            // r23+0x30 / r22+0x32 hit positions.
            // ============================================================
            f32 f26;
            f32 f28;
            {
                f26 = (f32)res20C->field_62 / 100.0f;
                f28 = (f32)tgtParam->field_62 / 100.0f - f26;
            }
            s32 atkValue = atkParam->field_30;
            s32 tgtValue = tgtParam->field_32;

            // --- hit-flag conditional zero of f26 (0x800DE948) ---
            {
                u32 tag = move->mFlagsArray[0].flags;
                if (tag & 0x2000000) {
                    u16 hf = *(u16*)(target)->CActorParam_getBattleHitFlags();
                    if (!(hf & 0x2)) f26 = 0.0f;
                } else if (tag & 0x4000000) {
                    u16 hf = *(u16*)(target)->CActorParam_getBattleHitFlags();
                    if (!(hf & 0x4)) f26 = 0.0f;
                } else if (tag & 0x1000000) {
                    u16 hf = *(u16*)(target)->CActorParam_getBattleHitFlags();
                    if (!(hf & 0x1)) f26 = 0.0f;
                }
            }
            f28 += f26;                                 // 0x800DE9D0

            // --- clamp [-1.0, 0.9] ---
            if (f28 < -1.0f) f28 = -1.0f;
            else if (f28 > 0.9f) f28 = 0.9f;

            // --- zero ratio under data-map flags ---
            if (target->CBattleState_isStatusActive(0x13)) { // 0x800DE9F8
                tgtValue = 0;
                f28 = (f32)(s32)tgtValue;
            }
            if (bmFlagBit(attacker->unk64, 0x4) &&
                (move->mFlagsArray[1].flags & 0x800)) {             // 0x800DEA24
                tgtValue = 0;
                f28 = (f32)(s32)tgtValue;
            }

            // --- hit quality flags (0x800DEA64) ---
            if (0.0f < f28 && f28 < 0.5f) {
                move->mFlagsArray[0].flags |= 0x80400000;
            } else if (0.5f <= f28 && f28 < 1.0f) {
                move->mFlagsArray[0].flags |= 0x80800000;
            }

            // --- guard path: move->mFlagsArray[1].flags bit21 (0x200) ---
            if (move->mFlagsArray[1].flags & 0x200) {
                // 0x800DEAC0: variance computation
                s32 vf = artsSubGetMax(sub);
                s32 rangeValue = sub->unk38[0] + (s32)sub->unk6C[0] * (vf - 1);
                if (bmFlagBit(attacker->unk64, 0x2)) {
                    f32 f2 = atkParam->field_24;
                    f32 atkValueF = (f32)(s32)atkValue;
                    f32 f1 = atkParam->field_28 - f2;
                    u32 rollValue = move->unk84[4];
                    f32 dF = 1.0f + f1;
                    s32 d = (s32)dF;
                    f32 sumF = atkValueF + f2;
                    atkValue = (s32)sumF + ((s32)rollValue % d);
                } else {
                    // 0x800DEB60: (f94 % 21) + 90 over 100
                    rangeValue = (s32)((f32)(s32)rangeValue *
                               (f32)(s32)(((s32)move->unk84[4] % 21) + 90) / 100.0f);
                }
                move->unk54 = (f32)(s32)(atkValue - tgtValue) * (f32)(s32)rangeValue / 100.0f;

                if (attacker->CBattleState_isStatusActive(0xC8)) {
                    attacker->CBattleState_findStatusEntry(0xC8);
                    move->unk54 *= 0.5f;
                }
                if (move->unk54 < 1.0f) move->unk54 = 1.0f;
                move->unk54 = move->unk54 - move->unk54 * f28;
                goto ratio_done;
            }

            // --- non-guard: move->mFlagsArray[1].flags bits 20-21 (0x600) ---
            if (move->mFlagsArray[1].flags & 0x600) {
                // 0x800DEC58: same r25 variance as above
                if (bmFlagBit(attacker->unk64, 0x2)) {
                    f32 f2 = atkParam->field_24;
                    f32 atkValueF = (f32)(s32)atkValue;
                    f32 f1 = atkParam->field_28 - f2;
                    u32 rollValue = move->unk84[4];
                    f32 dF = 1.0f + f1;
                    s32 d = (s32)dF;
                    f32 sumF = atkValueF + f2;
                    atkValue = (s32)sumF + ((s32)rollValue % d);
                }
                // three sub-vtable calls; lo/hi stay live across call3 (retail r18/r19)
                s32 lo = sub->unk38[0] + (s32)sub->unk6C[0] * (artsSubGetMax(sub) - 1);
                s32 hi = sub->unk38[1] + (s32)sub->unk6C[1] * (artsSubGetMax(sub) - 1);
                s32 roll = (s32)move->unk84[4];
                s32 vmax = artsSubGetMax(sub);
                s32 span = hi - lo + 1;
                s32 picked = sub->unk38[0] + (s32)sub->unk6C[0] * (vmax - 1) +
                             (s32)(roll % span);
                move->unk54 =
                    (f32)(s32)(atkValue - tgtValue) * (f32)(s32)picked / 100.0f;   // 0x800DED94

                // --- 0x800DED98: vf0xE0-based half-damage selection ---
                f32 f26b = 1.0f;
                if (bmFlagBit(attacker->unk64, 0x2)) {
                    s32 etype = (s32)(target)->CActorParam_getActorType();
                    u16 f28t = (attacker->unk8C_3);
                    if (etype == 1) {
                        if (f28t != 1 && f28t != 8 &&
                            !attacker->CBattleState_isStatusActive(0xCF) &&
                            !attacker->CBattleState_isStatusActive(0xD0) &&
                            !(attacker->unk3374 & 0x4000)) {
                            f26b = 0.5f;
                        }
                    } else {
                        s32 etype2 = (s32)(target)->CActorParam_getActorType();
                        if (etype2 == 2) {
                            if (f28t != 8 &&
                                !attacker->CBattleState_isStatusActive(0xD0) &&
                                !(attacker->unk3374 & 0x8000)) {
                                f26b = 0.5f;
                            }
                        }
                    }
                }
                move->unk54 *= f26b;                 // 0x800DEE70

                // --- 0x800DEE7C: 0x10A bonus ---
                if ((move->mFlagsArray[1].flags & 0x800) &&
                    attacker->CBattleState_isStatusActive(0x10A)) {
                    move->unk58 += 1.0f;
                }

                // 0x800DEEAC: clamp + apply ratio
                if (move->unk54 < 1.0f) move->unk54 = 1.0f;
                move->unk54 = move->unk54 - move->unk54 * f28;

                // 0x800DEEC4: 0xC0 skill -> field_58 += val/10 - 1
                if (attacker->CBattleState_isStatusActive(0xC0)) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0xC0);
                    move->unk58 +=
                        (f32)(s32)(u32)entry->unk10 / 10.0f - 1.0f;
                }
                // ALT only (0x800DEF20): attacker status 0x4E / 0x55 / 0x56
                {
                    cf::CActorParamStatusTable* st = attacker->CActorParam_getStatusTable();
                    if (st != 0) {
                        s32 sv;
                        st = attacker->CActorParam_getStatusTable();
                        if (IdTable_GetSum(st, 0x4E, &sv)) {
                            move->unk58 += (f32)(s32)sv / 100.0f;
                        }
                        if (sub->unk40 == 6) {
                            st = attacker->CActorParam_getStatusTable();
                            if (IdTable_GetSum(st, 0x55, &sv)) {
                                move->unk58 += (f32)(s32)sv / 100.0f;
                            }
                        }
                        if (sub->unk40 == 8) {
                            st = attacker->CActorParam_getStatusTable();
                            if (IdTable_GetSum(st, 0x56, &sv)) {
                                move->unk58 += (f32)(s32)sv / 100.0f;
                            }
                        }
                    }
                }
            }
        ratio_done:;
            // ============================================================
            // ALT-BLOCK TAIL (0x800DF050): combo / level-diff / vf0x308
            // ============================================================
            // --- 0x800DF050: target vf0x2A4 (combo) checks ---
            {
                cf::CActorParam_UnkStruct1* p = target->CActorParam_getMoveRecord();
                if (p->mFlagsArray[1].flags & 0x400) {
                    void* f4 = target->CActorState::unk4;
                    outVal = *(s32*)(((cf::CObjectState*)(f4))->getStateData());
                    if (testActorStatus(target, &outVal, 0x806) == 0 &&
                        !(target->trailer.entry.flags & 0x20))
                        goto alt_combo_skip;
                    cf::CActorParam_UnkStruct1* sub2 = (target)->CActorParam_getMoveRecord();
                    if (sub2->unk50 == 0) goto alt_combo_skip;
                    cf::CActorParam_UnkStruct1* sub3 = (target)->CActorParam_getMoveRecord();
                    cf::CAttackParam* sub4 = sub3->unk50;
                    // ALT: bonus applies when combo target type == 1
                    if ((s32)sub4->unk3C != 1) goto alt_combo_skip;
                    cf::CActorParam_UnkStruct1* sub5 = (target)->CActorParam_getMoveRecord();
                    cf::CAttackParam* sub6 = sub5->unk50;
                    if ((s32)sub6->unk42 == 1) goto alt_combo_skip;
                    move->unk58 += 0.5f;             // 0x800DF11C
                }
            alt_combo_skip:;
            }

            // --- 0x800DF128: level-difference multiplier (alt thresholds) ---
            {
                s32 tl = (s32)(target)->CActorParam_getActorLevel();
                s32 al = (s32)(attacker)->CActorParam_getActorLevel();
                s32 diff = tl - al;
                if (diff >= 7) move->unk54 *= 0.5f;
                else if (diff >= 4) move->unk54 *= 0.75f;
                else if (diff <= -7) move->unk54 *= 1.5f;
                else if (diff <= -4) move->unk54 *= 1.25f;
            }

            // --- 0x800DF1C4: field_74 bit15 (0x4000) -> vf0x308 table ---
            if (move->mFlagsArray[0].flags & 0x4000) {
                move->unk58 += getStatusCountRate(attacker);
            }

            // --- 0x800DF228: art-type dispatch (guard: !data 0x13) ---
            if (!target->CBattleState_isStatusActive(0x13)) {
                if (resistCheck(tgtParam, 2, sub->unk40, 200)) {
                    move->mFlagsArray[0].flags |= 0x80000800;
                    move->unk54 *= -1.0f;
                } else if (resistCheck(tgtParam, 0, sub->unk40, 100)) {
                    move->unk54 *= 0.5f;
                } else {
                    if (weakCheck(tgtParam, sub->unk40)) {
                        move->unk58 += 0.25f;
                    }
                    // ALT only (0x800DF93C): sub->unk40 == 6 -> attacker 0x4E * 0.01
                    if (sub->unk40 == 6) {
                        if (attacker->CBattleState_isStatusActive(0x4E)) {
                            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0x4E);
                            move->unk58 +=
                                0.01f * (f32)(s32)(u32)entry->unk10;
                        }
                    }
                }
            }
            // ================================================================
            // ALT post-dispatch (0x800DF990): pos-diff, 0xCE, crit.
            // ================================================================
            if (target->unk3374 & 0x20000) {
                f32 ty = target->CfObject_getPosVector()->y;
                f32 d = __fabs(attacker->CfObject_getPosVector()->y - ty);
                if (d >= 10.0f) move->unk58 += 2.0f;
            }

            if (target->CBattleState_isStatusActive(0xCE)) {
                if (move->mFlagsArray[1].flags & 0x800) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findTopStatusEntry(0xCE);
                    if ((s32)(u32)entry->unk10 >= artsSubGetMax(sub)) {
                        move->unk54 = 1.0f;
                        move->mFlagsArray[0].flags |= 0x80002000;
                    }
                }
            }

            // ALT: field_74 bit3 (0x8) skips crit entirely (no field_54 clamp).
            if (!(move->mFlagsArray[0].flags & 0x8)) {
                // CRIT BLOCK ALT -- base atkParam->unk3A (not field_38)
                s32 critRate = atkParam->unk3A;
                if (bmFlagBit(attacker->unk64, 0x2)) {
                    critRate += sCritRateByStatusCount[attacker->CActorParam_getStatusCount()];
                }
                bool critBoost = false;
                if ((sub->unk78 & 0x4) &&
                    (target->unk3374 & 0x100)) {
                    critBoost = true;
                    critRate += 0x19;
                }
                if (sub->unk78 & 0x10) {
                    f32 f1 = attacker->CActorParam_getArtsGauge();
                    critRate = (s32)((f32)(s32)critRate + f1 * 0.5f);
                }
                if (sub->unk78 & 0x2) {
                    critRate = 100;
                }
                // ALT crit: no 0x59/0x5A status checks (MAIN-only).
                if (target->CBattleState_isStatusActive(0xC2)) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0xC2);
                    critRate -= (s32)(u32)entry->unk10;
                }
                // ALT gate: rem < r20 OR (rem >= r20 && has 0x10) -> crit
                s32 rem = (s32)move->unk84[5] % 100;
                if (rem < critRate || target->CBattleState_isStatusActive(0x10)) {
                    f32 f26 = 0.25f;
                    if (target->CBattleState_isStatusActive(0xF) ||
                        target->CBattleState_isStatusActive(0x10)) {
                        f26 += 0.25f;
                    }
                    if (critBoost) f26 += 0.25f;
                    if ((void*)(attacker)->CActorParam_getStatusTable() != 0) {
                        s32 sv;
                        if (IdTable_GetSum(attacker->CActorParam_getStatusTable(), 0x51, &sv)) {
                            f26 += (f32)(s32)sv / 100.0f;
                        }
                    }
                    move->unk58 += f26;
                    move->mFlagsArray[0].flags |= 0x80000100;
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
    if (target->CBattleState_isStatusActive(0xF)) {
        if (attacker->CBattleState_isStatusActive(0x83)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0x83);
            move->unk58 +=
                (f32)(s32)(u32)entry->unk10 / 100.0f;
        }
    }
    if (target->CBattleState_isStatusActive(0x10)) {
        if (attacker->CBattleState_isStatusActive(0x84)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0x84);
            move->unk58 +=
                (f32)(s32)(u32)entry->unk10 / 100.0f;
        }
    }

    // ================================================================
    // 0x800DFD1C: field_74 bit25 (0x2000000) -- party-list membership bonus
    // ================================================================
    if (move->mFlagsArray[0].flags & 0x2000000) {
        void* f4 = attacker->CActorState::unk4;
        outVal = *(s32*)(((cf::CObjectState*)(f4))->getStateData());
        // Retail: lis r5,2048 -> 0x08000000; plain cmpi (no bool ok).
        if (testActorStatus(attacker, &outVal, 0x08000000) != 0) {
            // walk self->mActorList1 sentinel (self+8) looking for target
            void* sentinel = mActorList1.mStartNodePtr;
            void* cur = *(void**)sentinel;
            s32 found = 0;
            while (cur != sentinel) {
                if (*(void**)((u8*)cur + 0x8) == target) { found = 1; break; }
                cur = *(void**)cur;
            }
            if (found != 0) {
                move->unk58 += 1.0;                  // f64 1.0 -> fadd
                move->mFlagsArray[1].flags |= 0x40000002;
            }
        }
        if (attacker->CBattleState_isStatusActive(0xB2)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0xB2);
            move->unk58 +=
                (f32)(s32)(u32)entry->unk10 / 100.0f;
        }
    }

    // ================================================================
    // 0x800DFE08: member check 0x08000000 + attacker skill values
    // ================================================================
    {
        void* f4 = attacker->CActorState::unk4;
        outVal = *(s32*)(((cf::CObjectState*)(f4))->getStateData());
        if (testActorStatus(attacker, &outVal, 0x08000000) != 0) {
            if (attacker->CBattleState_isStatusActive(0xB1)) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0xB1);
                move->unk58 +=
                    (f32)(s32)(u32)entry->unk10 / 100.0f;
            }
            {
                cf::CActorParamStatusTable* st = attacker->CActorParam_getStatusTable();
                if (st != 0) {
                    s32 sv;
                    st = attacker->CActorParam_getStatusTable();
                    if (IdTable_GetSum(st, 0x52, &sv)) {
                        move->unk58 += (f32)(s32)sv / 100.0f;
                    }
                }
            }
            {
                // Separate null gate for 0x53 (retail 0x800DFEF8) -- not shared with 0x52.
                cf::CActorParamStatusTable* st = attacker->CActorParam_getStatusTable();
                if (st != 0) {
                    s32 sv;
                    st = attacker->CActorParam_getStatusTable();
                    if (IdTable_GetSum(st, 0x53, &sv) &&
                        attacker->unk1528 != 0 &&
                        (s32)(target)->CActorParam_getActorType() == 9) {
                        move->unk58 += (f32)(s32)sv / 100.0f;
                    }
                }
            }
            if (bmFlagBit(attacker->unk64, 0x2) &&
                (attacker->unk8C_3) == 5 &&
                (move->mFlagsArray[1].flags & 0x400)) {
                f32 f1 = attacker->CActorParam_getArtsGauge();
                move->unk58 += f1 / 150.0f;
            }
            if (target->CBattleState_isStatusActive(0x9)) {
                move->unk58 += 0.5f;
                if ((void*)(attacker)->CActorParam_getStatusTable() != 0) {
                    s32 sv;
                    if (IdTable_GetSum(attacker->CActorParam_getStatusTable(), 0x58, &sv)) {
                        move->unk58 += (f32)(s32)sv / 100.0f;
                    }
                }
                move->mFlagsArray[0].flags |= 0x80000100;
            }
        }
    }

    // ================================================================
    // 0x800E0090: sub->unk48 == 0x108 -- count active skill entries
    // ================================================================
    if (sub->unk48 == 0x108) {
        s32 count = 0;
        for (f32 i = 0.0f; i < 32.0f; i += 1.0f) {
            void* e = target->CBattleState_getEventEntry((int)((u32)(s32)i));
            if (*(u16*)((u8*)e + 0xC) != 0) count++;
        }
        move->unk58 += (f32)(s32)count;
    }

    // ================================================================
    // 0x800E010C: 0x10C / 0xFD penalty
    // ================================================================
    if (attacker->CBattleState_isStatusActive(0x10C) ||
        attacker->CBattleState_isStatusActive(0xFD)) {
        move->unk58 -= 0.25f;
    }

    // ================================================================
    // 0x800E0144: target vf0x290 damage-resist skills
    // ================================================================
    // Retail calls getStatusTable once for the null check, then again per
    // query (CSE would drop a bcctrl -- force the reload like siblings).
    {
        cf::CActorParamStatusTable* st = target->CActorParam_getStatusTable();
        if (st != 0) {
            s32 sv;
            if (move->mFlagsArray[1].flags & 0x400) {
                st = target->CActorParam_getStatusTable();
                if (IdTable_GetSum(st, 0x4E, &sv) && sub->unk40 == 6) {
                    move->unk58 += (f32)(s32)sv / 100.0f;
                }
                st = target->CActorParam_getStatusTable();
                if (IdTable_GetSum(st, 0x4E, &sv) && sub->unk40 == 8) {
                    move->unk58 += (f32)(s32)sv / 100.0f;
                }
            }
            if (sub->unk3C == 1 || sub->unk3C == 5) {
                st = target->CActorParam_getStatusTable();
                if (IdTable_GetSum(st, 0x4F, &sv)) {
                    move->unk58 *= 1.0f - (f32)(s32)sv / 100.0f;
                }
            } else {
                st = target->CActorParam_getStatusTable();
                if (IdTable_GetSum(st, 0x50, &sv)) {
                    move->unk58 *= 1.0f - (f32)(s32)sv / 100.0f;
                }
                st = target->CActorParam_getStatusTable();
                if (IdTable_GetSum(st, 0x54, &sv) && sub->unk5E != 0) {
                    move->unk58 *= 1.0f - (f32)(s32)sv / 100.0f;
                }
            }
        }
    }

    // ================================================================
    // 0x800E0364: chain membership -> self->field_20A8 ; event dispatch
    // ================================================================
    if (mChain.HasMemberEntry(attacker)) {
        move->unk58 += *(f32*)((u8*)this + 0x20A8);
    }
    emitBattleEvents(attacker, target, move);        // 0x800E0388

    // ================================================================
    // 0x800E039C: field_5C clamp
    // ================================================================
    if (target->CBattleState_isStatusActive(0x1)) {
        move->unk5C = 0.0f;
    } else if (!(move->mFlagsArray[0].flags & 0x8000) && move->unk5C < 1.0f) {
        move->unk5C = 1.0f;
    }

    // ================================================================
    // 0x800E03DC: field_68 rounding block (f64 0.5/-0.5 rounding)
    // ================================================================
    if (!(move->mFlagsArray[0].flags & 0x80)) {
        if (!(move->mFlagsArray[0].flags & 0x8000) || roundedMoveDamage(move) > 0) {
            move->unk68 -= (f32)roundedMoveDamage(move);
        }
    }

    // ================================================================
    // 0x800E04B8: status blocks 0x92 / 0xFC / 0x100 (dot/counter)
    // ================================================================
    if (!(move->mFlagsArray[1].flags & 0x1000) &&
        target->CActorParam_isBattleLocked() == 0 &&
        move->unk5C > 0.0f) {
        // ---- 0x92 counter block (0x800E04F0) ----
        if (target->CBattleState_isStatusActive(0x92)) {
            s32 extra = 0;
            if (target->CBattleState_isStatusActive(0xA1)) {
                cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0xA1);
                extra = (s32)(u32)e->unk10;
            }
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x92);
            if (entry != 0 && move->unk68 <= 0.0f) {
                s32 procRate = (s32)(u32)entry->unk10;
                if (entry->unk08 == 0x2000) procRate += extra;
                if ((s32)move->unk84[9] % 100 < procRate) {
                    move->mFlagsArray[0].flags |= 0xA0000000;
                    move->unk68 = 1.0f;
                }
            }
        }
        // ---- 0xFC block (0x800E05B0) ----
        if (!(move->mFlagsArray[1].flags & 0x2000) &&
            target->CBattleState_isStatusActive(0xFC)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0xFC);
            if (entry != 0 && move->unk68 <= 0.0f) {
                move->mFlagsArray[1].flags |= 0x40002000;
                f32 f1 = target->CActorParam_getDamageScale();
                move->unk68 = 0.01f * (f32)(s32)(u32)entry->unk10 * f1;
            }
        }
        // ---- 0x100 block (0x800E064C) ----
        if (!(move->mFlagsArray[1].flags & 0x2000) &&
            target->CBattleState_isStatusActive(0x100)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x100);
            if (entry != 0 && move->unk68 <= 0.0f) {
                move->mFlagsArray[1].flags |= 0x40002000;
                f32 f1 = target->CActorParam_getDamageScale();
                move->unk68 = 0.01f * (f32)(s32)(u32)entry->unk10 * f1;
            }
        }
    }

    // ================================================================
    // 0x800E06D8: status blocks 0x36 / 0x37 / 0x11E (dot ticks)
    // ================================================================
    if (!(move->mFlagsArray[1].flags & 0x1000) &&
        target->CActorParam_isBattleLocked() == 0) {
        // ---- 0x36 block (0x800E070C) ----
        if (!(move->mFlagsArray[1].flags & 0x4000) &&
            target->CBattleState_isStatusActive(0x36)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x36);
            if (entry != 0 && move->unk68 > 0.0f) {
                s32 v = (s32)(u32)entry->unk10;
                f32 f1 = calcBattleDamage(0, target, 0);
                v = (s32)((f32)(s32)v * f1);
                move->unk68 += (f32)(s32)v;
                if (entry->unk14 > 0) {
                    if (move->unk70 == 0) {
                        move->unk70 = entry->unk14;
                    }
                    move->unk70 -= 1;
                    if (move->unk70 <= 0) {
                        move->unk70 = 0;
                        move->mFlagsArray[1].flags |= 0x40004000;
                    }
                }
            }
        }
        // ---- 0x37 block (0x800E07E4) ----
        if (target->CBattleState_isStatusActive(0x37)) {
            s32 extra = 0;
            if (target->CBattleState_isStatusActive(0xA1)) {
                cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0xA1);
                extra = (s32)(u32)e->unk10;
            }
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x37);
            if (entry != 0 && move->unk68 > 0.0f) {
                s32 procRate = entry->unk1A;
                if (entry->unk08 == 0x2000) procRate += extra;
                if ((s32)move->unk84[9] % 100 < procRate) {
                    s32 v = (s32)(u32)entry->unk10;
                    f32 f1 = calcBattleDamage(0, target, 0);
                    v = (s32)((f32)(s32)v * f1);
                    move->unk68 += (f32)(s32)v;
                }
            }
        }
        // ---- 0x11E block (0x800E08E4) ----
        if (!(move->mFlagsArray[1].flags & 0x4000) &&
            target->CBattleState_isStatusActive(0x11E)) {
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x11E);
            if (entry != 0 && move->unk68 > 0.0f) {
                f32 f1 = target->CActorParam_getDamageScale();
                s32 v = (s32)((f32)(s32)entry->unk14 * f1 / 100.0f);
                f1 = calcBattleDamage(0, target, 0);
                v = (s32)((f32)(s32)v * f1);
                move->unk68 += (f32)(s32)v;
                if ((s32)(u32)entry->unk10 > 0) {
                    if (move->unk70 == 0) {
                        move->unk70 = (s16)(u32)entry->unk10;
                    }
                    move->unk70 -= 1;
                    if (move->unk70 <= 0) {
                        move->unk70 = 0;
                        move->mFlagsArray[1].flags |= 0x40004000;
                    }
                }
            }
        }
    }

    // ================================================================
    // 0x800E09FC: field_68 <= 0 -> "dot expired" flag
    // ================================================================
    if (move->unk68 <= 0.0f) {
        move->mFlagsArray[1].flags |= 0x40001000;
    }

    // ================================================================
    // 0x800E0A20: 0x106 block -- final rounded damage to field_6C
    // ================================================================
    if (target->CBattleState_isStatusActive(0x106)) {
        target->CBattleState_findStatusEntry(0x106);
        if (!(move->mFlagsArray[1].flags & 0x800)) {
            // Reload sub from move (retail lwz 0x50(r31) before each virt).
            void* sub106 = move->unk50;
            if (sub106 == 0) return;                    // 0x800E0A50

            // rem = field_B0 % 100 first -- must live across virt calls (r18).
            s32 rem = (s32)move->unk84[11] % 100;

            u32 steps[3] = { (u32)(artsSubGetMax(sub106) / 2 + 3), (u32)(artsSubGetMax(move->unk50) + 10), 100 };
            f32 rates[3] = { 8.0f, 4.0f, 2.0f };

            f32 mult = 1.0f;
            {
                u32* pTh = steps;
                s32 idx = 0;
                s32 count = 3;
                while (count != 0) {
                    rem -= (s32)*pTh;
                    if (rem < 0) {
                        mult = rates[idx];
                        break;
                    }
                    pTh++;
                    idx++;
                    count--;
                }
            }
            if ((void*)(target)->CActorParam_getStatusTable() != 0) {
                s32 sv;
                if (IdTable_GetSum(target->CActorParam_getStatusTable(), 0x5B, &sv)) {
                    mult *= 1.0f + (f32)(s32)sv / 100.0f;
                }
            }
            // rounded damage (0x800E0BA0..0x800E0CA0)
            f32 dmg = (f32)roundedMoveDamage(move);
            s32 rounded = (s32)(dmg + (dmg > 0.0f ? 0.5 : -0.5));
            move->unk6C -= (f32)(s32)(rounded * mult + (rounded * mult > 0.0f ? 0.5 : -0.5));
        }
    }

    // ================================================================
    // 0x800E0CA4: guards before the art loop
    // ================================================================
    if (target->CBattleState_isStatusActive(0x10)) {
        if (!(target->unk3374 & 0x40000)) return;  // bit13
        void* f4 = target->CActorState::unk4;
        outVal = *(s32*)(((cf::CObjectState*)(f4))->getStateData());
        if (testActorStatus(target, &outVal, 0x17) == 0) return;
    }
    if (target->CBattleState_isStatusActive(0x117)) return;
    if (move->mFlagsArray[0].flags & 0x80) return;

    // ================================================================
    // 0x800E0D4C: art loop -- slots 0x40..0x67 (64 entries)
    // ================================================================
    // Nested block: buffers share stack with earlier 0x106 Triples (retail),
    // but pointers stay live across art-loop calls -> _savegpr_18.
    {
    f32 magArg[3];
    f32 delta[3];
    f32* pMag = magArg;
    f32* pDel = delta;
    for (s32 idx = 0x40; idx < 0x68; idx++) {
        cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_getEntryByIndex((int)(idx));
        u16 type = *(u16*)((u8*)entry + 0xC);
        s32 skillId = 0;
        switch (type) {                                 // jt 0x8052B1BC
            case 0x6E: case 0x78: skillId = (s32)classifyBattleCommand(0x6E); break;
            case 0x6F: case 0x79: skillId = (s32)classifyBattleCommand(0x6F); break;
            case 0x70: case 0x7A: skillId = (s32)classifyBattleCommand(0x70); break;
            case 0x71: case 0x7B: skillId = (s32)classifyBattleCommand(0x71); break;
            default: skillId = 0; break;
        }
        if (skillId == 0) continue;                     // 0x800E0DCC
        if (entry->unk14 == 0) continue;  // 0x800E0DD4

        // distance check via VEC3Sub + stack copy + PSVECMag (0x800E0DE0)
        {
            nw4r::math::VEC3* vT = (nw4r::math::VEC3*)target->CfObject_getPosVector();
            nw4r::math::VEC3* vA = (nw4r::math::VEC3*)attacker->CfObject_getPosVector();
            nw4r::math::VEC3Sub((nw4r::math::VEC3*)pDel, vA, vT);
            pMag[0] = pDel[0];
            pMag[1] = pDel[1];
            pMag[2] = pDel[2];
            if (PSVECMag((const struct Vec*)pMag) > (f32)(s32)entry->unk14) {
                skillId = 0;
            }
        }
        if (skillId == 0) continue;

        // attacker param + entry value (0x800E0E74)
        cf::CActorParam_UnkStruct3* atkP =
            attacker->CActorParam_getBattleParams();
        s32 val = (s32)entry->unk10;
        f32 f27 = 1.0f;
        if ((void*)(target)->CActorParam_getStatusTable() != 0) {
            if (target->CBattleState_findStatusEntry(0x6F) != 0 ||
                target->CBattleState_findStatusEntry(0x79) != 0) {
                s32 sv;
                if (IdTable_GetSum(target->CActorParam_getStatusTable(), 0x5B, &sv)) {
                    val = (s32)((f32)(s32)val *
                                (1.0f + (f32)(s32)sv / 100.0f));
                }
            }
        }
        // 0x800E0F3C: 0x8D / vf0x290 0x57 reductions
        if (attacker->CBattleState_isStatusActive(0x8D)) {
            cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0x8D);
            f27 = 1.0f - 0.01f * (f32)(s32)(u32)e->unk10;
        }
        if ((void*)(attacker)->CActorParam_getStatusTable() != 0) {
            s32 sv;
            if (IdTable_GetSum(attacker->CActorParam_getStatusTable(), 0x57, &sv)) {
                f27 = 1.0f - 0.01f * (f32)(s32)sv;
            }
        }
        val = (s32)((f32)(s32)val * f27);               // 0x800E0FD0
        if (val < 1) val = 0;
        if (attacker->CBattleState_isStatusActive(0x1)) val = 0;

        // skill dispatch (0x800E1014): plain-bit resist tests (>>n&1)
        if (resistTest(atkP, 2, skillId, 200)) {
            val -= val * 2;                             // 0x800E11A0 negate
        } else if (resistTest(atkP, 0, skillId, 100)) {
            val = (s32)((f32)(s32)val * 0.5f);          // 0x800E1344 halve
        }

        // 0x800E1358: apply
        if (val != 0) {
            move->unk6C -= (f32)(s32)val;
        }
    }
    } // art-loop buffer block
    // 0x800E1388 epilogue: restore + blr (void return)
}

// emitBattleEvents (retail 0x800E13D0, 0x125C bytes): battle-event emission and
// move-state update shared by the move-type dispatchers. A target holding the
// 0xF7 reflect status sends the move back at the attacker; the arts condition
// (sub+0x66) gates the primary event (sub+0x67), then the secondary event
// (sub+0x48), the 0x33 barrier and the dot/proc-rate statuses are applied.
void cf::CBattleManager::emitBattleEvents(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move) {
    if (target == nullptr) return;

    if (!(move->mFlagsArray[0].flags & 0x08) && target->CBattleState_isStatusActive(0xF7) &&
        target->CfObjectActor_sharesMoveFlags(attacker) == 0) {
        target->CBattleState_findStatusEntry(0xF7);
        if ((move->mFlagsArray[1].flags & 0x200) ||
            ((move->mFlagsArray[1].flags & 0x400) && !(move->mFlagsArray[1].flags & 0x800))) {
            target = attacker;
            move->mFlagsArray[0].flags |= 0x80000080;
        }
    }

    move->unk60 = 0.0f;
    cf::CAttackParam* subObj = move->unk50;
    move->unk64 = 0.0f;
    attacker->CActorParam_getBattleParams();
    target->CActorParam_getBattleParams();

    if (!(move->mFlagsArray[0].flags & 0x08) || (subObj->unk78 & 0x800)) {
        s32 hit = 0;
        if (!(subObj->unk78 & 0x2000) || artsOwnerSlot(subObj) == attacker->CActorParam_getStatsSlot() + 1) {
            u8 kind = subObj->unk66;
            switch (kind) {
            case 9:
                if (attacker->unk3374 & 0x8000) {
                    if ((int)target->CActorParam_getActorType() == 1 || (int)target->CActorParam_getActorType() == 2) hit = 1;
                } else {
                    if ((int)target->CActorParam_getActorType() == 1) hit = 1;
                }
                break;
            case 10:
                if ((int)target->CActorParam_getActorType() == 3) hit = 1;
                break;
            case 1:
                if (move->mFlagsArray[0].flags & 0x01000000) hit = 1;
                break;
            case 2:
                if (move->mFlagsArray[0].flags & 0x04000000) hit = 1;
                break;
            case 3:
                if (move->mFlagsArray[0].flags & 0x02000000) hit = 1;
                break;
            case 4:
                if (attacker->CBattleState_isStatusActive(0xC1)) hit = 1;
                break;
            case 5:
                if (target->CBattleState_isStatusActive(0x10)) hit = 1;
                break;
            case 6:
                if (target->CBattleState_isStatusActive(0x0F)) hit = 1;
                break;
            case 7:
            {
                u32 selfId = attacker->field_0x74;
                u32 id = target->CObjectParam_getSelfObjectId();
                if (id == selfId) hit = 1;
                break;
            }
            case 8:
                if (move->unk5C >= target->CActorParam_getHp()) hit = 1;
                break;
            case 0:
                if (subObj->unk67 != 0) hit = 1;
                break;
            case 11: case 12: case 13: case 14: case 15: case 16: case 17:
            case 18: case 19: case 20: case 21: case 22: case 23:
            {
                u16 chapter = getReloadParam0();
                if (chapter == kind - 10) hit = 1;
                break;
            }
            case 25:
                if (move->mFlagsArray[0].flags & 0x04000000) {
                    if ((int)target->CActorParam_getActorType() == 1 || (int)target->CActorParam_getActorType() == 2) hit = 1;
                }
                break;
            case 24:
                if (target->CActorParam_getHitRate() < 0.15f) hit = 1;
                break;
            }

            if ((subObj->unk78 & 0x800) && findFreeBattleSlot(move) == 0) hit = 0;
            if (!(move->mFlagsArray[0].flags & 0x10000000)) {
                move->unk5C = move->unk54 * move->unk58;
            }

            if (hit) {
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                switch (subObj->unk67) {
                case 3:
                    if (move->mFlagsArray[1].flags & 0x10) break;
                    move->unk58 += (f32)(subObj->unk68 - 1);
                    move->unk5C = move->unk54 * move->unk58;
                    if (attacker->CActorParam_getStatusTable() != 0 &&
                        Counter_TestBit(attacker->CActorParam_getStatusTable(), 0x9C) &&
                        (int)subObj->unk66 == 3) {
                        move->unk58 += 1.0f;
                    }
                    break;
                case 7:
                    ev.unk00 = attacker->field_0x74;
                    ev.unk04 = (u32)subObj;
                    ev.unk0C = 0x10;
                    ev.unk10 = 0;
                    ev.unk20 = (f32)subObj->unk68;
                    ev.unk24 = 0.0f;
                    if (subObj->unk78 & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case 11: {
                    ev.unk00 = attacker->field_0x74;
                    ev.unk04 = (u32)subObj;
                    ev.unk0C = 0x10;
                    ev.unk10 = 3;
                    ev.unk20 = 3.0f;
                    ev.unk24 = 0.0f;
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
                case 13:
                    ev.unk00 = attacker->field_0x74;
                    ev.unk04 = (u32)subObj;
                    ev.unk0C = 0x10;
                    ev.unk10 = 3;
                    ev.unk20 = 3.0f;
                    ev.unk24 = 0.0f;
                    emitBattleMoveEvents(attacker, target, &ev, move);
                    break;
                case 8:
                    ev.unk00 = attacker->field_0x74;
                    ev.unk04 = (u32)subObj;
                    ev.unk0C = 0x0F;
                    ev.unk10 = 0;
                    ev.unk20 = (f32)subObj->unk68;
                    ev.unk24 = 0.0f;
                    if (subObj->unk78 & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case 6:
                    ev.unk00 = attacker->field_0x74;
                    ev.unk04 = (u32)subObj;
                    ev.unk0C = 0xDC;
                    ev.unk10 = subObj->unk68;
                    if (subObj->unk78 & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                case 1:
                    ev.unk00 = attacker->field_0x74;
                    ev.unk04 = (u32)subObj;
                    ev.unk0C = (s32)subObj->unk68;
                    ev.unk10 = subObj->unk6A;
                    ev.unk20 = subObj->getLevelRate();
                    ev.unk24 = subObj->unk54;
                    if (subObj->unk78 & 0x800) {
                        emitBattleMoveEvents(attacker, attacker, &ev, move);
                    } else {
                        emitBattleMoveEvents(attacker, target, &ev, move);
                    }
                    break;
                }
            }
        }
    }

    if (!(move->mFlagsArray[0].flags & 0x10000000)) {
        move->unk5C = move->unk54 * move->unk58;
    }

    // Secondary event (sub+0x48).
    if (!(move->mFlagsArray[0].flags & 0x08) || (subObj->unk78 & 0x400)) {
        if (!(subObj->unk78 & 0x2000) || artsOwnerSlot(subObj) == attacker->CActorParam_getStatsSlot() + 1) {
            if (subObj->unk48 != 0) {
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                ev.unk00 = attacker->field_0x74;
                ev.unk04 = (u32)subObj;
                ev.unk0C = subObj->unk48;
                ev.unk10 = subObj->getLevelValue();
                ev.unk14 = subObj->unk4C;
                ev.unk20 = subObj->getLevelRate();
                ev.unk24 = subObj->unk54;
                if (subObj->unk78 & 0x400) {
                    emitBattleMoveEvents(attacker, attacker, &ev, move);
                } else {
                    emitBattleMoveEvents(attacker, target, &ev, move);
                }
            }
        }
    }

    // 0x33 barrier: absorbs damage up to the entry's capacity.
    if (move->getRoundedDamage() > 0) {
        if (!(move->mFlagsArray[0].flags & 0x10000000) && target->CBattleState_isStatusActive(0xF7) &&
            target->CfObjectActor_sharesMoveFlags(attacker) == 0 &&
            ((move->mFlagsArray[1].flags & 0x200) ||
             ((move->mFlagsArray[1].flags & 0x400) && !(move->mFlagsArray[1].flags & 0x800)))) {
            move->mFlagsArray[0].flags |= 0x80000080;
        }
        u32 active = move->mFlagsArray[0].flags & 0x8000;
        if ((active && (move->mFlagsArray[1].flags & 0x8000)) ||
            (!active && !(move->mFlagsArray[1].flags & 0x8000)) || active) {
            if (target->CBattleState_isStatusActive(0x33)) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x33);
                if (entry != nullptr) {
                    if (move->mFlagsArray[1].flags & 0x04000000) {
                        s16 cap = entry->unk14;
                        if (cap > 0 && move->unk72 != -1) {
                            if (move->unk72 == 0) {
                                move->unk72 = cap;
                            }
                            move->unk64 = move->getRoundedDamage();
                            move->unk5C -= move->unk72;
                            move->mFlagsArray[0].flags |= 0x80008000;
                            if (move->getRoundedDamage() > 0) {
                                move->mFlagsArray[1].flags |= 0x40008000;
                                move->unk72 = -1;
                            } else {
                                move->unk72 = -move->unk5C;
                            }
                        }
                    } else if (entry->unk14 > 0) {
                        move->unk64 = move->getRoundedDamage();
                        move->unk5C -= entry->unk14;
                        move->mFlagsArray[0].flags |= 0x80008000;
                    }
                }
            }
        }
    }

    // Arts-type 3: HP damage plus the dot / proc-rate statuses.
    if ((int)subObj->unk3C == 3 && move->getRoundedDamage() > 0) {
        if (!(move->mFlagsArray[1].flags & 0x10)) {
            move->unk68 -= move->getRoundedDamage();
        }
        if (!(move->mFlagsArray[1].flags & 0x1000) && target->CActorParam_isBattleLocked() == 0) {
            if (target->CBattleState_isStatusActive(0x92)) {
                s32 extra = 0;
                if (target->CBattleState_isStatusActive(0xA1)) {
                    extra = ((cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0xA1))->unk10;
                }
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x92);
                if (entry != nullptr && move->unk68 <= 0.0f) {
                    s32 procRate = entry->unk10;
                    if (entry->unk08 == 0x2000) procRate += extra;
                    if ((s32)move->unk84[9] % 100 < procRate) {
                        move->mFlagsArray[0].flags |= 0xA0000000;
                        move->unk68 = 1.0f;
                    }
                }
            }
            if (!(move->mFlagsArray[1].flags & 0x2000) && target->CBattleState_isStatusActive(0xFC)) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0xFC);
                if (entry != nullptr && move->unk68 <= 0.0f) {
                    move->mFlagsArray[1].flags |= 0x40002000;
                    move->unk68 = 0.01f * ((f32)(s32)entry->unk10 * target->CActorParam_getDamageScale());
                }
            }
            if (!(move->mFlagsArray[1].flags & 0x2000) && target->CBattleState_isStatusActive(0x100)) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x100);
                if (entry != nullptr && move->unk68 <= 0.0f) {
                    move->mFlagsArray[1].flags |= 0x40002000;
                    move->unk68 = 0.01f * ((f32)(s32)entry->unk10 * target->CActorParam_getDamageScale());
                }
            }
            if (!(move->mFlagsArray[1].flags & 0x4000) && target->CBattleState_isStatusActive(0x36)) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x36);
                if (entry != nullptr && move->unk68 > 0.0f) {
                    s32 v = entry->unk10;
                    v *= calcBattleDamage(0, target, 0);
                    move->unk68 += (f32)v;
                    if (entry->unk14 > 0) {
                        if (move->unk70 == 0) {
                            move->unk70 = entry->unk14;
                        }
                        if (--move->unk70 <= 0) {
                            move->unk70 = 0;
                            move->mFlagsArray[1].flags |= 0x40004000;
                        }
                    }
                }
            }
            if (target->CBattleState_isStatusActive(0x37)) {
                s32 extra = 0;
                if (target->CBattleState_isStatusActive(0xA1)) {
                    extra = ((cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0xA1))->unk10;
                }
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x37);
                if (entry != nullptr && move->unk68 > 0.0f) {
                    s32 procRate = entry->unk1A;
                    if (entry->unk08 == 0x2000) procRate += extra;
                    if ((s32)move->unk84[9] % 100 < procRate) {
                        s32 v = entry->unk10;
                        v *= calcBattleDamage(0, target, 0);
                        move->unk68 += (f32)v;
                    }
                }
            }
            if (!(move->mFlagsArray[1].flags & 0x4000) && target->CBattleState_isStatusActive(0x11E)) {
                cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)target->CBattleState_findStatusEntry(0x11E);
                if (entry != nullptr && move->unk68 > 0.0f) {
                    s32 v = (s32)((f32)entry->unk14 * target->CActorParam_getDamageScale() / 100.0f);
                    v *= calcBattleDamage(0, target, 0);
                    move->unk68 += (f32)v;
                    if ((s32)entry->unk10 > 0) {
                        if (move->unk70 == 0) {
                            move->unk70 = entry->unk10;
                        }
                        if (--move->unk70 <= 0) {
                            move->unk70 = 0;
                            move->mFlagsArray[1].flags |= 0x40004000;
                        }
                    }
                }
            }
        }
        if (move->unk68 <= 0.0f) {
            move->mFlagsArray[1].flags |= 0x40001000;
        }
    }
}

void cf::CBattleManager::evalBattleTarget(cf::CfObjectActor* actor) {
    cf::CActorParam_UnkStruct1* src = actor->CActorParam_getBattleStats();
    cf::CActorParam_UnkStruct1* dst = actor->CActorParam_getStagingStats();

    // Both move blocks must name the same arts / attack param.
    if (!src->isSameMove(dst)) return;
    if (actor->mTarget[0] == 0) return;

    cf::CfObjectActor* action =
        MapFx_ResolveOwner((void*)(intptr_t)findObjectById((s32)src->unk4));
    cf::CAttackParam* targetPtr = src->unk50;
    cf::CActorParam_UnkStruct1 copy(*src);

    if (action != nullptr && action->mTarget[0] != 0) {
        if ((action->unk64 & 0x4) == 0 && (action->unk64 & 0x2) == 0) return;
        if (targetPtr == nullptr) return;

        // Broadcast path: target has the 0x8000 flag - poke every party
        // member's 0x118 hook.
        if (action->CActorParam_isBattleLocked() == 0 &&
            !cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) &&
            (targetPtr->unk78 & 0x8000)) {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x20, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CActorParam* o = (cf::CActorParam*)MapFx_ResolveOwner(
                    holder.get()->getObjectAt(i));
                o->CActorParam_setHp(0.0f);
            }
            return;
        }

        if (src->hasParticipant()) {
            int ok = 1;
            if ((actor->unk64 & 0x2) && actor->unk8C_3 == 7 &&
                (src->mFlagsArray[1].flags & 0x800) &&
                actor->CActorParam_getStatsSlot() != 1) {
                ok = 0;
            }
            if (ok) {
                mChain.RegisterCombo(actor);
                unk20C8.Tmr_CheckArts(actor);
            }
            SysWinBuff_EmptyStubB24(&mSuddenCommu.unk28, actor);
            CCharVoiceMan_HookBattleSlotVoice(actor, action);
            dispatchBattleMove(actor, action, src);
            if (action->unk64 & 0x4) {
                ((cf::CfObject*)action->mSubObj38)->CfObject_notifyActiveMember();
            }
        }
    }

    if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) {
        // Chain the move onto every other participant: each gets a copy of
        // the snapshot with the damage pack cleared, tagged with its own id
        // and linked back to the snapshot.
        for (int i = 0; i < 16; i++) {
            if (copy.unk8[i] == 0) continue;
            cf::CfObjectActor* pl =
                MapFx_ResolveOwner((void*)(intptr_t)findObjectById((s32)copy.unk8[i]));
            if (pl == nullptr || pl->CActorParam_isBattleLocked() != 0) {
                copy.unk8[i] = 0;
                continue;
            }
            if (pl == action) continue;

            cf::CActorParam_UnkStruct1 ws = copy;
            ws.unk54 = 0.0f;
            ws.unk58 = 0.0f;
            ws.unk5C = 0.0f;
            ws.unk60 = 0.0f;
            ws.unk64 = 0.0f;
            ws.unk7C = 0;
            ws.mFlagsArray[0].flags = 0;
            ws.mFlagsArray[1].flags &= ~0xFF;
            ws.unk4 = pl->field_0x74;
            ws.unkB8 = (u32*)&copy;
            ws.mFlagsArray[1].flags |= 0x40000001;

            dispatchBattleAI(actor, pl, &ws);
            dispatchBattleMove(actor, pl, &ws);

            if (mActorList1.find(pl) == mActorList1.end() && (pl->unk64 & 0x4) &&
                !(pl->unk3374 & 0x08000000)) {
                registerBattleActor(pl);
            }
        }
    }

    // Status reset: clear status 0xC0 through the actor's status object when
    // the target is a type-1/2 object with the 0x400 move flag.
    if (actor->CBattleState_isStatusActive(0xC0)) {
        if (targetPtr != nullptr) {
            if ((u32)(targetPtr->unk3C - 1) <= 1) {
                if (src->mFlagsArray[1].flags & 0x400) {
                    actor->CBattleState_clearStatusId(0xC0);
                }
            }
        }
    }

    // Player-actor special case: install an AI action slot for player 0.
    if (actor->unk8C_3 == 5) {
        if (actor->unk64 & 0x2) {
            if (static_cast<cf::CfObjectMove*>(actor) == cf::CfGameManager::getPlayer(0)) {
                if (targetPtr != nullptr) {
                    if ((targetPtr->unk78 & 0x40000000) && (int)targetPtr->unk48 == 9) {
                        cf::CAIActionSlot slot;
                        slot.unk00 = actor->field_0x74;
                        slot.entry.b9 = 1;
                        slot.entry.b10 = 0x64;
                        slot.unk12 = 0;
                        slot.unk14 = 5.0f;
                        slot.entry.flags = 0;
                        slot.entry.b2 = 0x25;
                        actor->ringPrepend(&slot);
                    }
                }
            }
        }
    }

    if (actor->unk64 & 0x2) {
        if (((cf::CBattleManager*)(this))->CheckUnk84Flag(1)) {
            ((cf::CBattleManager*)(this))->CBattleMan_ClearStateMask(1);
        }
    }

    // Status-id gate: run testActorStatus against the actor's live status id.
    int sid = getStatusId(actor);
    if (testActorStatus(actor, &sid, 0x8000000)) {
        ((cf::CObjectState*)((cf::CActorState*)actor)->unk4)->clearStateFlags8(0x8000000);
    }

    if ((cf::CBattleManager::spInstance ? mVision.getActiveSub() : 0) != nullptr) {
        mVision.matchVisionModelCallback(actor, action);
    }

    // Re-run the dispatcher when the selected arts level exceeds the actor's.
    if (src->unk4 != 0) {
        if ((s32)copy.unk48 == (s32)src->unk48) {
            cf::CAttackParam* arts = src->unk50;
            actor->CActorParam_pushBattleStats();    // result discarded in retail
            if (arts != nullptr) {
                s32 lv = arts->unk44;
                s32 cur = actor->CActorParam_getStatsSlot();
                if (lv > cur) {
                    cf::CActorParam_UnkStruct1* src2 = actor->CActorParam_getBattleStats();
                    dispatchBattleAI(actor, static_cast<cf::CfObjectActor*>(action), src2);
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
void cf::CBattleManager::dispatchBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move) {
    cf::CfObjectActor* giver = actor;       // the giver
    cf::CfObjectActor* victim = target;
    cf::CActorParam_UnkStruct1* moveArg = move;

    if (victim == nullptr) return;                              // 0x800E30A4

    if (!(((cf::CActorParam_UnkStruct1*)moveArg)->mFlagsArray[1].flags & 0x10)) {               // 0x800E30A8
        dispatchBattleAI(actor, target, (cf::CActorParam_UnkStruct1*)move);
    }

    void* sub = ((cf::CActorParam_UnkStruct1*)moveArg)->unk50;                       // r31 (0x800E30B8)
    if (sub == nullptr) return;
    if (((cf::CAttackParam*)sub)->unk78 & 0x8000) return;         // 0x800E30C4

    if (CheckUnk84Flag(0x10)) return;                           // 0x800E30D0
    giver->CActorParam_applyTargetEvent((cf::CActorParam10Arg*)(moveArg));                                          // 0x800E30F0

    cf::CActorParam_UnkStruct1 local = *((cf::CActorParam_UnkStruct1*)moveArg);  // 0x800E3108 copy

    switch (((cf::CAttackParam*)sub)->unk3C) {
    case 1:
    case 2:
        updateBattleAction(actor, target, move);
        break;
    case 3:
        processBattleMove(actor, target, move);
        break;
    case 4:
    case 5:
    case 6:
        followUpBattleMove(actor, target, move);
        break;
    }


    if (local.mFlagsArray[1].flags & 0x2) {                              // 0x800E32F4
        if ((u32)(giver)->CActorParam_getStatusCount() == 0) {
            giver->CActorParam_resetTensionState((int)(2));
        }
    }

    if (local.mFlagsArray[1].flags & 0xC00) {                            // 0x800E3334
        bool canCounter = false;
        if (sub != nullptr) {
            if (((cf::CAttackParam*)sub)->unk78 & 0x80000000) {
                u16 id28 = ((cf::CAttackParam*)sub)->unk28;
                if ((id28 >= 0x2A && id28 <= 0x2C) || (id28 >= 0x3D && id28 <= 0x3E) || id28 == 1) {
                    canCounter = true;
                }
            }
        }
        if (!canCounter) {
            // 0x800E3394: 0x91 counter status event
            if (giver->CBattleState_isStatusActive(0x91)) {
                cf::CBattleStateEntry* entry = giver->CBattleState_findStatusEntry(0x91);
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                ev.unk00 = giver->field_0x74;
                ev.unk0C = 0xD5;
                ev.unk10 = entry->unk10;
                ev.unk08 = 0x00008000;

                if (((cf::CActorParam_UnkStruct1*)moveArg)->unk4 != 0) {
                    func_800EC918(giver, giver, &ev, moveArg);
                } else {
                    func_800EC918(giver, giver, &ev, &local);
                }
            }
        }
    }

    if (local.mFlagsArray[1].flags & 0xC00) {                            // 0x800E342C
        if (giver->CBattleState_isStatusActive(0xC1)) {
            if ((((cf::CAttackParam*)sub)->unk78 & 0x2000) &&
                (artsOwnerSlot((cf::CAttackParam*)sub) != giver->CActorParam_getStatsSlot() + 1) &&

                (local.mFlagsArray[0].flags & 1) && !(local.mFlagsArray[0].flags & 0x2) &&
                !(local.mFlagsArray[0].flags & 0x40)) {
                // guarded status -- leave the entry untouched
            } else {
                cf::CBattleStateEntry* entryC1 = (cf::CBattleStateEntry*)(giver)->CBattleState_findStatusEntry(0xC1);
                if (entryC1->unk04 != (u32)sub) {
                    giver->CBattleState_clearStatusId(0xC1);
                }
            }
        }
    }

    if (local.mFlagsArray[1].flags & 0x800) {                            // 0x800E34C8
        if (victim->CBattleState_isStatusActive(0xCE)) {
            if (giver != victim) {                                // 0x800E34E8
                if (((cf::CAttackParam*)sub)->unk78 & 0x2000) {
                    if (artsOwnerSlot((cf::CAttackParam*)sub) != giver->CActorParam_getStatsSlot() + 1) return;
                }
                if ((local.mFlagsArray[0].flags & 1) || (local.mFlagsArray[1].flags & 0x100)) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)(victim)->CBattleState_findTopStatusEntry(0xCE);
                    if (entry->unk2C != local.unk80) {      // 0x800E3548
                        victim->CBattleState_applyEventEntry((cf::CBattleStateEntry*)entry);
                    }
                }
            }
        }
    }
}

// ============================================================================
// Main candidate
// ============================================================================
void cf::CBattleManager::updateBattleAction(cf::CfObjectActor* attacker, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move) {
    cf::CAttackParam* sub = move->unk50;
    cf::CActorParam_UnkStruct1 localMove;

    if (target == nullptr) return;

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
        if (target->CActorParam_isBattleLocked() != 0) return;
        if (target->CBattleState_isStatusActive(0xF8)) return;
    }
    if (target->unk3374 & 0x08000000) return;
    if (attacker->mTarget[0] == nullptr || target->mTarget[0] == nullptr) return;

    // Guard status 0xCE: a hit at or above the arts' flag byte is fully blocked.
    if (target->CBattleState_isStatusActive(0xCE) &&
        (move->mFlagsArray[1].flags & 0x800) && !(move->mFlagsArray[0].flags & 0x2000)) {
        cf::CBattleStateEntry* guard = (cf::CBattleStateEntry*)target->CBattleState_findTopStatusEntry(0xCE);
        if ((s32)guard->unk10 >= sub->getArtsFlagByte()) {
            move->unk54 = 1.0f;
            move->unk5C = 1.0f;
            move->mFlagsArray[0].flags = (move->mFlagsArray[0].flags | 0x80002000) & ~0x30000;
        }
    }

    // Status 0xEB halves type-1/5 arts damage.
    if (target->CBattleState_isStatusActive(0xEB) && !(move->mFlagsArray[0].flags & 0x2)) {
        if ((int)sub->unk3C == 1 || (int)sub->unk3C == 5) {
            move->mFlagsArray[0].flags &= ~0x30000;
            if (!(move->mFlagsArray[1].flags & 0x800)) {
                move->mFlagsArray[0].flags |= 0x80000002;
                move->unk54 = move->unk54 * 0.5f;
                move->unk5C = move->unk54 * move->unk58;
            }
        }
    }

    if (move->mFlagsArray[0].flags & 0x1) {
        f32 f26 = 1.0f;

        if (target->CBattleState_isStatusActive(0xF7) && target->CfObjectActor_sharesMoveFlags(attacker) == 0) {
            target->CBattleState_findStatusEntry(0xF7);
            if ((move->mFlagsArray[1].flags & 0x200) ||
                ((move->mFlagsArray[1].flags & 0x400) && !(move->mFlagsArray[1].flags & 0x800))) {
                target = attacker;
                move->mFlagsArray[0].flags |= 0x80000080;
            }
        } else {
            move->mFlagsArray[0].flags &= ~0x80;
        }

        if (target->CBattleState_isStatusActive(0x106)) {
            target->CBattleState_findStatusEntry(0x106);
            if (!(move->mFlagsArray[1].flags & 0x800)) {
                if (move->unk50 == nullptr) return;

                s32 rem = (s32)move->unk84[11] % 100;
                f32 rate = 1.0f;
                s32 th[3] = { move->unk50->getArtsFlagByte() / 2 + 3, move->unk50->getArtsFlagByte() + 10, 100 };
                f32 rates[3] = { 8.0f, 4.0f, 2.0f };
                for (int i = 0; i < 3; i++) {
                    if ((rem -= th[i]) < 0) {
                        rate = rates[i];
                        break;
                    }
                }

                if (target->CActorParam_getStatusTable() != 0) {
                    s32 v;
                    if (IdTable_GetSum(target->CActorParam_getStatusTable(), 0x5B, &v)) {
                        rate += 0.01f * (f32)v;
                    }
                }

                u32 dmgFlags = move->mFlagsArray[0].flags & ~0x80000002 & ~0x8000041A;
                s32 power = move->getRoundedDamage();
                if (move->getRoundedDamage() <= 0) {
                    f32 v = move->unk64;
                    power = (s32)(v + (v > 0.0f ? 0.5 : -0.5));
                }
                attacker->CActorParam_applyDamage((f32)-(s32)(power * rate + (power * rate > 0.0f ? 0.5 : -0.5)), 2, 0, dmgFlags);
                CCharVoiceMan_EnqueueDamageVoice(attacker, (void*)target, (void*)(s32)(rate * -move->unk5C));
                CCharVoiceMan_ClearPlayerVoiceCount(target);
                SysWinLog_PollSequenceProgress(target, (s32)(move->unk5C * rate), (CScenarioLogArg2*)move);
                attacker->CActorParam_applyEventStatus((cf::CActorParam12Arg*)move);
            }
        }

        if (move->mFlagsArray[1].flags & 0x200) {
        }
        if (move->unk50 == nullptr) return;
        if (!(sub->unk78 & 0x2000) || sub->unk44 != attacker->CActorParam_getStatsSlot() + 1) {
            processBattleMove(attacker, target, move);
        }

        {
            f32 d = move->unk5C * f26;
            s32 appliedDamage = (s32)((f64)d + (d > 0.0f ? 0.5 : -0.5));
            if (move->unk50 == nullptr) return;
            if (move->mFlagsArray[0].flags & 0x2) CCharVoiceMan_HookPendingBattleVoice(attacker);
            else if (move->mFlagsArray[0].flags & 0x60) CCharVoiceMan_HookPendingBattleVoice(attacker);


            // ---- 0x3CC8: per-tag attack parameter emission ----
            if (move->unk50 == nullptr) return;          // 0x3CB0
            if (move->mFlagsArray[1].flags & 0x200) {
                // Arts-hit statuses on the attacker: each fires its follow-up
                // event when the hit's roll (unk84[9]) is under its chance.
                s32 bonus = 0;
                cf::CBattleStateEntry ev;
                std::memset(&ev, 0, sizeof(ev));
                if (attacker->CBattleState_isStatusActive(0xA0)) {
                    bonus = ((cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0xA0))->unk10;
                }

#define EMIT_TAG(tag, evType, value, extra)                                          \
    if (attacker->CBattleState_isStatusActive(tag)) {                                \
        cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(tag); \
        s32 chance = entry->unk1A;                                                   \
        if (entry->unk08 == 0x4000) chance += bonus;                                 \
        if ((s32)move->unk84[9] < chance) {                                          \
            std::memset(&ev, 0, sizeof(ev));                                         \
            ev.unk00 = attacker->field_0x74;                                         \
            ev.unk0C = evType;                                                       \
            ev.unk10 = value;                                                        \
            ev.unk20 = 10.0f;                                                        \
            extra                                                                    \
            ev.unk08 = 0x8000;                                                       \
            func_800EC918(attacker, target, &ev, move);                              \
        }                                                                            \
    }

                EMIT_TAG(0xA3, 0x52, entry->unk10, )
                EMIT_TAG(0xA4, 0x53, entry->unk10, )
                EMIT_TAG(0xA5, 0x54, entry->unk10, )
                EMIT_TAG(0xAC, 0x3C, entry->unk10, )
                EMIT_TAG(0xAD, 0x3D, entry->unk10, )
                EMIT_TAG(0x7E, 0x66, entry->unk10, ev.unk24 = 2.0f;)
                EMIT_TAG(0x7F, 0x67, entry->unk10, ev.unk24 = 2.0f;)
                EMIT_TAG(0x80, 0x68, entry->unk10, ev.unk24 = 2.0f;)
                EMIT_TAG(0x81, 0x69, entry->unk10, ev.unk24 = 2.0f;)

                if (attacker->CBattleState_isStatusActive(0x82)) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0x82);
                    std::memset(&ev, 0, sizeof(ev));
                    ev.unk00 = attacker->field_0x74;
                    ev.unk0C = 0x6A;
                    ev.unk10 = entry->unk10;
                    ev.unk20 = 0.35f;
                    ev.unk24 = 0.35f;
                    ev.unk08 = 0x8000;
                    func_800EC918(attacker, target, &ev, move);
                }

                if (attacker->CBattleState_isStatusActive(0xA8)) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0xA8);
                    s32 chance = entry->unk1A;
                    if (entry->unk08 == 0x4000) chance += bonus;
                    if ((s32)move->unk84[9] < chance) {
                        std::memset(&ev, 0, sizeof(ev));
                        ev.unk00 = attacker->field_0x74;
                        ev.unk0C = 0xDF;
                        ev.unk10 = entry->unk10;
                        ev.unk14 = entry->unk10;
                        ev.unk08 = 0x8000;
                        func_800EC918(attacker, target, &ev, move);
                    }
                }

                EMIT_TAG(0xA9, 0x07, 0x4B, )
                EMIT_TAG(0xAA, 0x12, entry->unk10, )
                EMIT_TAG(0xA6, 0x04, 0x32, )
                EMIT_TAG(0xA7, 0x06, entry->unk10, )

#undef EMIT_TAG

                if (!(move->mFlagsArray[0].flags & 0x40)) {
                    cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0xCF);
                    if (entry != nullptr ||
                        (entry = (cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0xD0)) != nullptr) {
                        if ((int)target->CActorParam_getActorType() == 1 || (int)target->CActorParam_getActorType() == 2) {
                            cf::CBattleStateEntry ev2;
                            std::memset(&ev2, 0, sizeof(ev2));
                            ev2.unk00 = attacker->field_0x74;
                            ev2.unk04 = 0;
                            ev2.unk0C = 0x7D;
                            ev2.unk10 = entry->unk10;
                            ev2.unk20 = 0.35f;
                            ev2.unk24 = 0.35f;
                            func_800EC918(attacker, target, &ev2, move);
                        }
                    }
                }

                if (attacker->CActorParam_getStatusTable() != 0) {
                    s32 value, chance;
                    if (IdTable_GetSumMax(attacker->CActorParam_getStatusTable(), 0x6D, &value, &chance) &&
                        (s32)move->unk84[11] < chance) {
                        cf::CBattleStateEntry ev3;
                        std::memset(&ev3, 0, sizeof(ev3));
                        ev3.unk00 = attacker->field_0x74;
                        ev3.unk04 = 0;
                        ev3.unk0C = 0xE2;
                        ev3.unk10 = value;
                        func_800EC918(attacker, target, &ev3, move);
                    }
                }
            }

            // ================================================================
            // 0x474C: local copy + player index + HP application
            // ================================================================
            localMove = *move;
            s32 attackerKind = 0;

            if (bmFlagBit(attacker->unk64, 0x2)) {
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
                        u16 id = attacker->unk8C_3;
                        if (id != (s32)table->ids.arr1[1]) attackerKind = 1;
                        else if (id != (s32)table->ids.arr1[2]) attackerKind = 2;
                    }
                }
            }

            u32 mvType = 0;
            if (move->mFlagsArray[0].flags & 0x00001000) mvType = 7;
            else if (move->mFlagsArray[0].flags & 0x2) mvType = 5;
            else if (move->mFlagsArray[0].flags & 0x10) mvType = 6;
            else if (move->mFlagsArray[0].flags & 0x00000800) mvType = 3;

            target->CActorParam_applyDamage((f32)-appliedDamage, mvType, attackerKind, move->mFlagsArray[0].flags);
            CCharVoiceMan_EnqueueDamageVoice(target, attacker, (void*)(-appliedDamage));
            CCharVoiceMan_ClearPlayerVoiceCount(attacker);
SysWinLog_PollSequenceProgress(attacker, appliedDamage, (CScenarioLogArg2*)move);
            if (move->unk50 == nullptr) return;

            if (appliedDamage >= 0) mSuddenCommu.dispatchAttacker(attacker, target, &localMove);

            // ---- 0x4A44: element-type sound selection ----
            {
                void* elem = getLiveParamPtr((u8*)(*(u32*)((u8*)attacker + 0x3F60)) + 0x10);
                if (elem != nullptr) {
                    void* who = (*(u8*)((u8*)getLiveParamPtr((u8*)(*(u32*)((u8*)attacker + 0x3F60)) + 0x10) + 0xC) & 0x7F) ? target : attacker;
                    u8 b8 = *(u8*)((u8*)getLiveParamPtr((u8*)(*(u32*)((u8*)attacker + 0x3F60)) + 0x10) + 0x08);
                    u16 hA = *(u16*)((u8*)getLiveParamPtr((u8*)(*(u32*)((u8*)attacker + 0x3F60)) + 0x10) + 0x0A);
                    attachEffectById(who, attacker, hA, b8);
                } else {
                    if (sub->unk78 & 0x100) {
                        attachEffectById(target, attacker, sElementEffectTable[sub->unk40][1], 0);
                    } else if (sub->unk78 & 0x200) {
                        attachEffectById(target, attacker, sElementEffectTable[sub->unk40][2], 0);
                    } else {
                        attachEffectById(target, attacker, sElementEffectTable[sub->unk40][0], 0);
                    }
                }
            }

            // ---- 0x4B30: r14 guard (whole 0x4B50..0x5090 chain runs only
            // when isGlobalCamFlagSet(0x400) == 0; otherwise only e_vfC4 runs) ----
            bool slotInstalled = false;
            bool isSelfTarget = true;
            if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
                if (attacker->field_0x74 != (u32)target->CObjectParam_getSelfObjectId()) {
                    isSelfTarget = false;
                }
                int sid = (int)getStatusId(target);
                if (testActorStatus((u8*)target, &sid, 0x802)) isSelfTarget = false;
                sid = (int)getStatusId(target);
                if (testActorStatus((u8*)target, &sid, 0x801) ||
                    target->CBattleState_isStatusActive(0x7) ||
                    target->CBattleState_isStatusActive(0xB) ||
                    target->CBattleState_isStatusActive(0x9) ||
                    target->CBattleState_isStatusActive(0xF) ||
                    target->CBattleState_isStatusActive(0x10)) {
                    isSelfTarget = false;
                }

                // ---- 0x4C48 / 0x4CC0 ----
                if (target->CActorParam_isBattleLocked() != 0) {
                    if (!(move->mFlagsArray[1].flags & 0x1)) dispatchItemLoad(attacker, 0x400000);
                    if (mChain.isBattleType()) {
                        unk194.addClamped(0x64);
                    }
                    SysWinLog_DrivePair(target, attacker);
                    isSelfTarget = false;
                } else {
                    if ((localMove.mFlagsArray[0].flags & 0x100) && bmFlagBit(target->unk64, 0x2)) {
                        cf::CBattleManager::spInstance->func_800F3970(target, 0, 0x16, 0);
                    }
                }

                // ---- 0x4D00: AI slot install (target side) ----
                // used later at 0x5B50.
                if (isSelfTarget && (localMove.mFlagsArray[1].flags & 0x200)) {
                    if ((slotInstalled = target->CActorParam_isGradeBelow(localMove.unk84[6]))) {
                        installSlot(target, attacker, 0x54);
                    }
                }

                // ---- 0x4DAC: attacker status / chain events ----
                {
                    int sid2 = (int)getStatusId(attacker);
                    if (testActorStatus((u8*)attacker, &sid2, 0x8000000)) {
                        if (localMove.mFlagsArray[0].flags & 0x02000000) {
                            if (CheckUnk84Flag(1) != 0) {
                                cf::CBattleManager::spInstance->func_800F3970(attacker, target, 2, 0);
                            }
                        }
                    }
                    if (localMove.mFlagsArray[0].flags & 0x100) {
                        if (bmFlagBit(attacker->unk64, 0x2)) {
                            s32 v = 0;
                            if (attacker->CActorParam_getStatusTable()) IdTable_GetSum(attacker->CActorParam_getStatusTable(), 0x3A, &v);
                            cf::CBattleManager::spInstance->func_800F3970(attacker, target, 3, (s32)v);
                            unk194.addClamped(0xA);
                        }
                    }
                    if (bmFlagBit(attacker->unk64, 0x2)) {
                        if ((localMove.mFlagsArray[0].flags & 0x2) || (localMove.mFlagsArray[0].flags & 0x40)) {
                            if ((int)attacker->CActorParam_getStatusCount() == 4) unk194.addClamped(0xA);
                        }
                    }
                    if (localMove.mFlagsArray[1].flags & 0xC00) {
                        if (target->CBattleState_isStatusActive(0x10)) {
                            cf::CBattleManager::spInstance->func_800F3970(attacker, target, 4, 0);
                        }
                        if (target->CBattleState_isStatusActive(0xF) ||
                            target->CBattleState_isStatusActive(0x9)) {
                            cf::CBattleManager::spInstance->func_800F3970(attacker, target, 5, 0);
                        }
                    }
                }

                // ---- 0x4F84 ----
                {
                    s32 v = 0;
                    if (attacker->CActorParam_getStatusTable()) IdTable_GetSum(attacker->CActorParam_getStatusTable(), 0x74, &v);
                    if (localMove.mFlagsArray[0].flags & 0x18) {
                        cf::CBattleManager::spInstance->func_800F3970(attacker, 0, 0xD, (s32)v);
                    }
                    if (localMove.mFlagsArray[0].flags & 0x2) {
                        cf::CBattleManager::spInstance->func_800F3970(attacker, 0, 0xE, (s32)v);
                    }
                    if (target->CBattleState_isStatusActive(0xF)) {
                        if (attacker->CBattleState_findStatusEntry(0xBD) != nullptr) {
                            attacker->CActorParam_accumulateTension(((cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0xBD))->unk10);
                        }
                    }
                }

                attacker->CActorParam_applyStatusHeal((cf::CActorParam11Arg*)(&localMove));
                target->CActorParam_applyEventStatus((cf::CActorParam12Arg*)(&localMove));
            } else {
                target->CActorParam_applyEventStatus((cf::CActorParam12Arg*)(&localMove));                 // 0x5094
            }

            if (!target->CBattleState_isStatusActive(0x10) ||
                ((target->unk3374 & 0x40000) && hasStatus(target, 0x17))) {
                if (!target->CBattleState_isStatusActive(0x117) && !(localMove.mFlagsArray[0].flags & 0x80)) {
                    for (int id = 0x40; id < 0x68; id++) {
                        cf::CBattleStateEntry* st = (cf::CBattleStateEntry*)target->CBattleState_getEntryByIndex(id);
                        int cat = 0;
                        switch (st->unk0C) {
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
                                if (st->unk14 == 0 ||
                                    actorDistance(attacker, target) <= (f32)st->unk14) {
                                    cf::CBattleStateEntry ev;
                                    std::memset(&ev, 0, sizeof(ev));
                                    ev.unk00 = attacker->field_0x74;
                                    ev.unk04 = 0;
                                    ev.unk0C = st->unk16;
                                    ev.unk10 = st->unk18;
                                    ev.unk20 = 10.0f;
                                    ev.unk24 = 0.0f;
                                    ev.unk30 |= 0x20000;
                                    func_800EC918(target, attacker, &ev, &localMove);
                                    bindIndexedEffect(0x42, static_cast<cf::CfObjectMove*>(attacker));
                                    cf::CfSoundMan::playActorSound(0, 0x1B6, 0, 0, 0.6f);
                                }
                            }
                            break;
                        }

                        if (cat != 0 && st->unk14 != 0 &&
                            actorDistance(attacker, target) > (f32)st->unk14) {
                            cat = 0;
                        }
                        if (cat == 0) continue;

                        cf::CActorParam_UnkStruct3* bs = attacker->CActorParam_getBattleParams();
                        s32 val = st->unk10;
                        f32 rate = 1.0f;
                        if (target->CActorParam_getStatusTable() != 0 &&
                            (target->CBattleState_findStatusEntry(0x6F) != nullptr || target->CBattleState_findStatusEntry(0x79) != nullptr)) {
                            s32 v;
                            if (IdTable_GetSum(target->CActorParam_getStatusTable(), 0x5B, &v)) {
                                val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                            }
                        }
                        if (attacker->CBattleState_isStatusActive(0x8D)) {
                            rate -= 0.01f * (f32)((cf::CBattleStateEntry*)attacker->CBattleState_findStatusEntry(0x8D))->unk10;
                        }
                        if (attacker->CActorParam_getStatusTable() != 0) {
                            s32 v;
                            if (IdTable_GetSum(attacker->CActorParam_getStatusTable(), 0x57, &v)) {
                                rate -= 0.01f * (f32)v;
                            }
                        }
                        val = (s32)((f32)val * rate);
                        if (val < 1) val = 0;
                        if (attacker->CBattleState_isStatusActive(0x01)) val = 0;

                        if (resistTest(bs, 2, cat, 200)) {
                            val -= val * 2;
                        } else if (resistTest(bs, 0, cat, 100)) {
                            val = (s32)((f32)val * 0.5f);
                        }

                        if (val != 0) {
                            attacker->CActorParam_applyDamage((f32)-val, 2, 0, 0);
                        }
                        bindIndexedEffect(effectClass(cat), static_cast<cf::CfObjectMove*>(attacker));
                        cf::CfSoundMan::playActorSound(0, statusSound(cat), 0, 0, 0.6f);
                    }
                }
            }

            // ---- 0x5A00 ----
            if (target->CActorParam_isBattleLocked() != 0) {
                CCharVoiceMan_PlayPairVoice(attacker, target);
                CCharVoiceMan_TriggerBattleOrPlainVoice(target);
            } else {
                bool gaugeVoice = true, breakVoice = true;
                if (!(localMove.mFlagsArray[0].flags & 0x100)) {
                    int sid = (int)getStatusId(target);
                    if (testActorStatus((u8*)target, &sid, 0x19) == 0) breakVoice = false;
                }
                if (!breakVoice) {
                    int sid = (int)getStatusId(target);
                    if (testActorStatus((u8*)target, &sid, 0x1A) == 0) gaugeVoice = false;
                }
                CCharVoiceMan_EnqueueBreakAndGaugeVoice(target, attacker, gaugeVoice ? 1 : 0);
            }

            applyBattleDamage((cf::CfObjectPc*)attacker, (cf::CfObjectEne*)target);

            bool frozen = false;
            if ((target->unk64 & 0x4) && target->unk8C_3 != 0 &&
                (u32)target->unk8C_3 >= 0x9C5 && 0x9C7 >= (u32)target->unk8C_3 && hasStatus(target, 0x806)) {
                frozen = true;
            }


            if (!slotInstalled && !hasStatus(target, 0x16) && !hasStatus(target, 0x18) &&
                !hasStatus(target, 0x19) && !hasStatus(target, 0x1A) && !hasStatus(target, 0x1B) && !frozen) {
                if (localMove.mFlagsArray[0].flags & 0x2) {
                    if (!hasStatus(target, 0xA) && !hasStatus(target, 0xB)) {
                        attacker->setAnimModeArgs(0x2D, 0, -1, 1);
                        if (mChain.HasMemberEntry(target) == 0) {
                            target->setAnimModeArgs(0x2E, 0, -1, 1);
                        }
                    }
                } else if (localMove.mFlagsArray[0].flags & 0x60) {
                    if (!hasStatus(target, 0xA) && !hasStatus(target, 0xB)) {
                        attacker->setAnimModeArgs(0x2D, 0, -1, 1);
                        if (localMove.mFlagsArray[0].flags & 0x40) {
                            bindIndexedEffect(0xB0, static_cast<cf::CfObjectMove*>(target));
                        }
                    }
                } else if (!hasStatus(target, 0x1000) && !hasStatus(target, 0x7) &&
                           !hasStatus(target, 0x8) && !hasStatus(target, 0x4)) {
                    if (localMove.mFlagsArray[0].flags & 0x10000) {
                        if (!hasStatus(target, 0xA) && !hasStatus(target, 0xB)) {
                            if (!(static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field530 & 1)) {
                                target->CfObject_setMoveHeadAngle(ml::pi + attacker->CfObject_getMoveHeadAngle());
                            }
                            ml::CVec3 d = *target->CfObject_getPosVector() - *attacker->CfObject_getPosVector();
                            if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = attacker->CfObject_getMoveHeadAngle();
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field46C = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                            }
                            if (!mChain.isBattleType()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = getArtsFacing(sub);
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field468 = 0.0f;
                            }
                            target->setAnimModeArgs(0x1D, 0, -1, 1);
                        }
                    } else if (localMove.mFlagsArray[0].flags & 0x20000) {
                        if (bmFlagBit(target->unk64, 0x2)) {
                            if (!(static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field530 & 1)) {
                                target->CfObject_setMoveHeadAngle(ml::pi + attacker->CfObject_getMoveHeadAngle());
                            }
                            ml::CVec3 d = *target->CfObject_getPosVector() - *attacker->CfObject_getPosVector();
                            if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = attacker->CfObject_getMoveHeadAngle();
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->field478 = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                            }
                            if (!mChain.isBattleType()) {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(getArtsClampedRate(sub), getArtsScaledSpeed((const u8*)sub));
                            } else {
                                static_cast<cf::CActParamAnimGame*>(target->mTarget[0])->setLaunchSpeed(0.0f, nw4r::ut::Min(getArtsScaledSpeed((const u8*)sub), 1.0f));
                            }
                            if (getArtsGaugeRate(sub) != 0.0f) {
                                cf::CBattleStateEntry ev;
                                std::memset(&ev, 0, sizeof(ev));
                                ev.unk00 = attacker->field_0x74;
                                ev.unk04 = (u32)sub;
                                ev.unk0C = 0xF;
                                ev.unk2E = 0xF;
                                if (emitBattleMoveEvents(attacker, target, &ev, &localMove) != 0) {
                                    target->CActorParam_setGaugeRateB(getArtsGaugeRate(sub));
                                    target->CActorParam_addSecondGauge(1);
                                }
                            }
                            target->setAnimModeArgs(0x1E, 0, -1, 1);
                        }
                    } else if (!hasStatus(target, 0x800) && !hasStatus(target, 0x1D) &&
                               !hasStatus(target, 0x801) && appliedDamage > 0) {
                        target->setAnimModeArgs(0x4, 0, -1, 1);
                    }
                }
            }

            // ---- 0x6360 ----
            if (target->CActorParam_isBattleLocked() != 0) {
                spreadChainArtsHits(target, attacker, &localMove);
                unregisterBattleActor(target);
            }
        }
    } else {
        // ====================================================================
        // PATH B -- field_74 bits 2/3 (0x63A0..0x6C6C)
        // ====================================================================
        if ((move->mFlagsArray[0].flags & 0x4) || (move->mFlagsArray[0].flags & 0x8)) {
            localMove = *move;
            s32 attackerKind = 0;

            if (attacker->unk64 & 0x2) {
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
                        u16 id = attacker->unk8C_3;
                        if (id != (s32)table->ids.arr1[1]) attackerKind = 1;
                        else if (id != (s32)table->ids.arr1[2]) attackerKind = 2;
                    }
                }
            }

            BtlDmg_SetField779(0);
            BtlDmg_SetByte778(0);
            if (move->mFlagsArray[0].flags & 0x8) {
                BtlDmg_SetDamageType(8);
            } else {
                BtlDmg_SetDamageType(4);
            }
            BtlDmg_SetDamageDir(attackerKind);
            BtlDmg_NotifyDamage((void*)(target)->field_0x74, 0);

            {
                s32 v = 0;
                if (attacker->CActorParam_getStatusTable()) IdTable_GetSum(attacker->CActorParam_getStatusTable(), 0x74, &v);
                cf::CBattleManager::spInstance->func_800F3970(attacker, 0, 0xC, (s32)v);
            }
            mSuddenCommu.dispatchPartner(attacker, target);

            u32 attackerId = attacker->field_0x74;
            bool idMatch = true;
            if (attackerId != (u32)target->CObjectParam_getSelfObjectId()) {
                idMatch = false;
            }
            {
                int sid = (int)getStatusId(target);
                if (testActorStatus((u8*)target, &sid, 0x801) ||
                    target->CBattleState_isStatusActive(0x7) ||
                    target->CBattleState_isStatusActive(0xB) ||
                    target->CBattleState_isStatusActive(0x9) ||
                    target->CBattleState_isStatusActive(0xF) ||
                    target->CBattleState_isStatusActive(0x10)) {
                    idMatch = false;
                }
            }
            if (idMatch && (localMove.mFlagsArray[1].flags & 0x200)) {
                if (target->CActorParam_isGradeBelow(localMove.unk84[6])) {
                    installSlot(target, attacker, 0x54);
                }
            }

            if (!hasStatus(target, 0x801) && !hasStatus(target, 0x16) &&
                !hasStatus(target, 0x18) && !hasStatus(target, 0x19) &&
                !hasStatus(target, 0x1A) && !hasStatus(target, 0x1B)) {
                if (mChain.HasMemberEntry(target) == 0) {
                    s32 chainSlot = 0;
                    if (localMove.mFlagsArray[1].flags & 0x200) {
                        chainSlot = sub->unk77;
                        if (chainSlot >= 3) chainSlot -= 3;
                    } else if (localMove.mFlagsArray[1].flags & 0x400) {
                        if (rand() & 1) chainSlot = 1;
                    }
                    *(s32*)((u8*)(target)->CfObject_getCurrentTarget() + 0x1C) = chainSlot;
                    if (!hasStatus(target, 0x802)) {
                        target->setAnimModeArgs(0x2C, 0, -1, 1);
                    }
                }
            }

            if (target->CBattleState_isStatusActive(0xF4)) {
                target->CActorParam_addArtsGauge(5.0f);
            }

            if (attacker->CActorParam_getStatusTable() != 0) {
                s32 value, chance;
                f32 rate;
                if (IdTable_QuerySumMaxFloat(attacker->CActorParam_getStatusTable(), 0x32, &value, &chance, &rate) &&
                    (s32)localMove.unk84[8] < chance) {
                    cf::CBattleStateEntry ev;
                    std::memset(&ev, 0, sizeof(ev));
                    ev.unk0C = 2;
                    ev.unk10 = value;
                    ev.unk20 = rate;
                    ev.unk00 = attacker->field_0x74;
                    ev.unk04 = 0x32;
                    ev.unk08 = 0x1000;
                    ev.unk30 |= 0x1800;
                    cf::CBattleManager::spInstance->func_800EC918(0, attacker, &ev, 0);
                    BtlDmg_FilterNotifyDamage((void*)attacker->field_0x74, 0x32, 9);
                }
            }

            SysWinLog_TickCounter0B(attacker);
            CCharVoiceMan_TickPlayerVoiceCount(attacker);
        } else {
            if (move->mFlagsArray[1].flags & 0x00000800) {
                localMove = *move;                    // 0x6AF4
            }
            // else: localMove keeps the prologue zeroed value (0x6AE8 -> 0x6C6C)
        }
    }

    // ========================================================================
    // 0x6C6C tail (shared)
    // ========================================================================
    if (localMove.mFlagsArray[0].flags & 0x1) {
        if ((localMove.mFlagsArray[1].flags & 0x200) &&
            !(localMove.mFlagsArray[1].flags & 0x01000000) &&
            !(localMove.mFlagsArray[1].flags & 0x02000000)) {
            if (!target->CBattleState_isStatusActive(0x7)) {
                if (attacker->CActorParam_isRankBelow(localMove.unk84[7])) {
                    // note: retail uses *target*->field_3F10 here, installed
                    // on *attacker*+0x3380
                    installSlot(attacker, target, 0x55);
                }
            }
        }
    }

    f32 f25 = CBattleMan_ApplyStatusRate((u8*)attacker, &localMove);
    f32 f26 = 1.0f;
    if ((void*)(target)->CActorParam_getStatusTable()) {
        s32 tmp;
        if (IdTable_GetSum(target->CActorParam_getStatusTable(), 0x6E, &tmp)) {
            f26 = f26 + (f32)tmp / 100.0f;
        }
    }
    if (target->CBattleState_isStatusActive(0xFE)) f26 = 0.0f;
    if (f25 < 0.0f) f25 = 0.0f;
    if (f26 < 0.0f) f26 = 0.0f;

    s32 hateBase = (s32)localMove.unk5C;
    if (localMove.mFlagsArray[0].flags & 0x8000) {
        if (localMove.unk5C < 0.0f) hateBase = (s32)localMove.unk64;
        else hateBase = (s32)(localMove.unk64 - localMove.unk5C);
    }

    target->CActorParam_addHate(attacker, f25 * (0.5f * hateBase), 0.0f, 0.0f);
    if (!(localMove.mFlagsArray[0].flags & 0x8000) || !(localMove.unk5C < 0.0f)) {
        attacker->CActorParam_addHate(target, f26 * (-hateBase * f25), 0.0f, 0.0f);
    }

    if ((u32)(target)->CObjectParam_getSelfObjectId() == 0) {
        target->CObjectParam_signalActionEnd((int)(attacker->field_0x74));
    }

    if (hasStatus(target, 0x10000000)) {
        ((cf::CObjectState*)(*(void**)((u8*)target + 4)))->clearStateFlags8((int)(0x10000000));
    }
}

void cf::CBattleManager::processBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move) {
    if (target == nullptr) return;

    cf::CfObjectActor* victim;
    if (move->mFlagsArray[0].flags & 0x80) {
        victim = actor;
    } else {
        victim = MapFx_ResolveOwner(findObjectById(move->unk4));
    }

    if (victim->CActorParam_isBattleLocked() != 0) return;
    if (victim->CBattleState_isStatusActive(0xF8)) return;

    emitBattleEvents(actor, victim, move);
    cf::CAttackParam* sub = move->unk50;

    if (move->mFlagsArray[1].flags & 0x1) {
        if (!isBattleActor(victim) && victim->CfObjectActor_sharesMoveFlags(actor) != 0) {
            return;
        }
    }

    // Arts-type 3: counter-hit damage and the reflect statuses.
    if ((int)sub->unk3C == 3 && move->getRoundedDamage() > 0) {
        if (victim->CBattleState_isStatusActive(0x106)) {
            victim->CBattleState_findStatusEntry(0x106);
            if (!(move->mFlagsArray[1].flags & 0x800)) {
                if (move->unk50 == nullptr) return;

                s32 rem = (s32)move->unk84[11] % 100;
                f32 rate = 1.0f;
                s32 th[3] = { move->unk50->getArtsFlagByte() / 2 + 3, move->unk50->getArtsFlagByte() + 10, 100 };
                f32 rates[3] = { 8.0f, 4.0f, 2.0f };
                for (int i = 0; i < 3; i++) {
                    if ((rem -= th[i]) < 0) {
                        rate = rates[i];
                        break;
                    }
                }

                if (victim->CActorParam_getStatusTable() != 0) {
                    s32 v;
                    if (IdTable_GetSum(victim->CActorParam_getStatusTable(), 0x5B, &v)) {
                        rate *= 1.0f + (f32)v / 100.0f;
                    }
                }

                u32 dmgFlags = move->mFlagsArray[0].flags & ~0x80000002 & ~0x8000041A;
                f32 dmg = move->getRoundedDamage();
                s32 power = (s32)(dmg + (dmg > 0.0f ? 0.5 : -0.5));
                actor->CActorParam_applyDamage((f32)-(s32)(power * rate + (power * rate > 0.0f ? 0.5 : -0.5)), 2, 0, dmgFlags);
                CCharVoiceMan_EnqueueDamageVoice(actor, (void*)victim, (void*)(s32)(rate * (f32)-move->getRoundedDamage()));
                CCharVoiceMan_ClearPlayerVoiceCount(victim);
                SysWinLog_PollSequenceProgress(victim, (s32)(rate * (f32)move->getRoundedDamage()), (CScenarioLogArg2*)move);
                actor->CActorParam_applyEventStatus((cf::CActorParam12Arg*)move);
            }
        }

        if (!victim->CBattleState_isStatusActive(0x10) ||
            ((victim->unk3374 & 0x40000) && hasStatus(victim, 0x17))) {
            if (!victim->CBattleState_isStatusActive(0x117) && !(move->mFlagsArray[0].flags & 0x80)) {
                for (int id = 0x40; id < 0x68; id++) {
                    cf::CBattleStateEntry* st = (cf::CBattleStateEntry*)victim->CBattleState_getEntryByIndex(id);
                    int cat = 0;
                    switch (st->unk0C) {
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
                            if (st->unk14 == 0 ||
                                actorDistance(actor, victim) <= (f32)st->unk14) {
                                cf::CBattleStateEntry ev;
                                std::memset(&ev, 0, sizeof(ev));
                                ev.unk00 = actor->field_0x74;
                                ev.unk04 = 0;
                                ev.unk0C = st->unk16;
                                ev.unk10 = st->unk18;
                                ev.unk20 = 10.0f;
                                ev.unk24 = 0.0f;
                                ev.unk30 |= 0x20000;
                                func_800EC918(victim, actor, &ev, move);
                                bindIndexedEffect(0x42, static_cast<cf::CfObjectMove*>(actor));
                                cf::CfSoundMan::playActorSound(0, 0x1B6, 0, 0, 0.6f);
                            }
                        }
                        break;
                    }

                    if (cat != 0 && st->unk14 != 0 &&
                        actorDistance(actor, victim) > (f32)st->unk14) {
                        cat = 0;
                    }
                    if (cat == 0) continue;

                    cf::CActorParam_UnkStruct3* bs = actor->CActorParam_getBattleParams();
                    s32 val = st->unk10;
                    f32 rate = 1.0f;
                    if (victim->CActorParam_getStatusTable() != 0 &&
                        (victim->CBattleState_findStatusEntry(0x6F) != nullptr || victim->CBattleState_findStatusEntry(0x79) != nullptr)) {
                        s32 v;
                        if (IdTable_GetSum(victim->CActorParam_getStatusTable(), 0x5B, &v)) {
                            val = (s32)((f32)val * (1.0f + (f32)v / 100.0f));
                        }
                    }
                    if (actor->CBattleState_isStatusActive(0x8D)) {
                        rate -= 0.01f * (f32)((cf::CBattleStateEntry*)actor->CBattleState_findStatusEntry(0x8D))->unk10;
                    }
                    if (actor->CActorParam_getStatusTable() != 0) {
                        s32 v;
                        if (IdTable_GetSum(actor->CActorParam_getStatusTable(), 0x57, &v)) {
                            rate -= 0.01f * (f32)v;
                        }
                    }
                    val = (s32)((f32)val * rate);
                    if (val < 1) val = 0;
                    if (actor->CBattleState_isStatusActive(0x01)) val = 0;

                    if (resistCheck(bs, 2, cat, 200)) {
                        val -= val * 2;
                    } else if (resistCheck(bs, 0, cat, 100)) {
                        val = (s32)((f32)val * 0.5f);
                    }

                    if (val != 0) {
                        actor->CActorParam_applyDamage((f32)-val, 2, 0, 0);
                    }
                    bindIndexedEffect(effectClass(cat), static_cast<cf::CfObjectMove*>(actor));
                    cf::CfSoundMan::playActorSound(0, statusSound(cat), 0, 0, 0.6f);
                }
            }
        }
    }

    if (!(move->mFlagsArray[0].flags & 0x08) && victim->CBattleState_isStatusActive(0xF7) &&
        victim->CfObjectActor_sharesMoveFlags(actor) == 0) {
        victim->CBattleState_findStatusEntry(0xF7);
        if ((move->mFlagsArray[1].flags & 0x200) ||
            ((move->mFlagsArray[1].flags & 0x400) && !(move->mFlagsArray[1].flags & 0x800))) {
            victim = actor;
            move->mFlagsArray[0].flags |= 0x80000080;
        }
    }

    s32 hit = 0;
    f32 rateBonus = 0.0f;
    if (!(move->mFlagsArray[0].flags & 0x08) || (sub->unk78 & 0x800)) {
        u8 kind = sub->unk66;
        switch (kind) {
        case 9:
            if (actor->unk3374 & 0x8000) {
                if ((int)victim->CActorParam_getActorType() == 1 || (int)victim->CActorParam_getActorType() == 2) hit = 1;
            } else {
                if ((int)victim->CActorParam_getActorType() == 1) hit = 1;
            }
            break;
        case 10:
            if ((int)victim->CActorParam_getActorType() == 3) hit = 1;
            break;
        case 1:
            if (move->mFlagsArray[0].flags & 0x01000000) hit = 1;
            break;
        case 2:
            if (move->mFlagsArray[0].flags & 0x04000000) hit = 1;
            break;
        case 3:
            if (move->mFlagsArray[0].flags & 0x02000000) hit = 1;
            break;
        case 4:
            if (actor->CBattleState_isStatusActive(0xC1)) hit = 1;
            break;
        case 5:
            if (victim->CBattleState_isStatusActive(0x10)) hit = 1;
            break;
        case 6:
            if (victim->CBattleState_isStatusActive(0x0F)) hit = 1;
            break;
        case 7:
        {
            u32 selfId = actor->field_0x74;
            u32 id = victim->CObjectParam_getSelfObjectId();
            if (id == selfId) hit = 1;
            break;
        }
        case 8:
            if (move->unk5C >= victim->CActorParam_getHp()) {
                hit = 1;
                actor->CfObjectMove_transferSlotBits(0x2B);
            }
            break;
        case 0:
            if (sub->unk67 != 0) hit = 1;
            break;
        case 11: case 12: case 13: case 14: case 15: case 16: case 17:
        case 18: case 19: case 20: case 21: case 22: case 23:
        {
            u16 chapter = getReloadParam0();
            if (chapter == kind - 10) hit = 1;
            break;
        }
        case 25:
            if ((move->mFlagsArray[0].flags & 0x04000000) && (int)victim->CActorParam_getActorType() == 1) hit = 1;
            break;
        case 24:
            if (victim->CActorParam_getHitRate() < 0.15f) hit = 1;
            break;
        }

        if ((sub->unk78 & 0x800) && findFreeBattleSlot(move) == 0) hit = 0;
        if (hit && (u32)(sub->unk66 - 11) > 12 && sub->unk66 != 0) {
            move->mFlagsArray[0].flags |= 0x80000400;
        }
        if (hit) {
            if (bmFlagBit(actor->unk64, 0x2) && sub->unk66 != 0) {
                unk194.addClamped(0x14);
            }
            if ((int)sub->unk67 == 9) {
                rateBonus += (f32)sub->unk68 / 10.0f;
            }
        }
    }

    // Secondary event (sub+0x48).
    if ((!(move->mFlagsArray[0].flags & 0x08) || (sub->unk78 & 0x400)) && sub->unk48 != 0) {
        cf::CBattleStateEntry ev;
        std::memset(&ev, 0, sizeof(ev));
        ev.unk00 = actor->field_0x74;
        ev.unk04 = (u32)sub;
        ev.unk0C = sub->unk48;
        ev.unk10 = sub->getLevelValue();
        ev.unk14 = sub->unk4C;
        ev.unk20 = rateBonus + sub->getLevelRate();
        ev.unk24 = sub->unk54;
        switch (ev.unk0C) {
        case 0xD5:
        case 0x107:
            ev.unk10 = (s32)-move->unk5C;
            CCharVoiceMan_EnqueueHurtVoice(victim, actor, move);
            break;
        case 0xCF:
            if (actor->unk3374 & 0x8000) ev.unk0C = 0xD0;
            break;
        }
        if (sub->unk78 & 0x400) {
            func_800EC918(actor, actor, &ev, move);
        } else {
            func_800EC918(actor, victim, &ev, move);
        }
    }

    if (hit) {
        cf::CBattleStateEntry ev;
        std::memset(&ev, 0, sizeof(ev));
        switch (sub->unk67) {
        case 2:
            actor->CActorParam_addArtsGauge((f32)sub->unk68);
            break;
        case 7:
            ev.unk00 = actor->field_0x74;
            ev.unk04 = (u32)sub;
            ev.unk0C = 0x10;
            ev.unk10 = 0;
            ev.unk20 = (f32)sub->unk68;
            ev.unk24 = 0.0f;
            if (sub->unk78 & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, victim, &ev, move);
            }
            break;
        case 11: {
            ev.unk00 = actor->field_0x74;
            ev.unk04 = (u32)sub;
            ev.unk0C = 0x10;
            ev.unk10 = 3;
            ev.unk20 = 3.0f;
            ev.unk24 = 0.0f;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x80000000, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* o = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                if (o != victim) {
                    func_800EC918(actor, o, &ev, move);
                }
            }
            break;
        }
        case 13:
            ev.unk00 = actor->field_0x74;
            ev.unk04 = (u32)sub;
            ev.unk0C = 0x10;
            ev.unk10 = 3;
            ev.unk20 = 3.0f;
            ev.unk24 = 0.0f;
            func_800EC918(actor, victim, &ev, move);
            break;
        case 12:
            actor->CActorParam_accumulateTension(sub->unk68);
            break;
        case 8:
            ev.unk00 = actor->field_0x74;
            ev.unk04 = (u32)sub;
            ev.unk0C = 0x0F;
            ev.unk10 = 0;
            ev.unk20 = (f32)sub->unk68;
            ev.unk24 = 0.0f;
            if (sub->unk78 & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, victim, &ev, move);
            }
            break;
        case 5:
            if (sub->unk78 & 0x800) {
                s16 amount = sub->unk68;
                actor->CActorParam_addHp(-(actor->CActorParam_getDamageScale() / 100.0f * amount));
            } else {
                s16 amount = sub->unk68;
                victim->CActorParam_addHp(-(actor->CActorParam_getDamageScale() / 100.0f * amount));
            }
            break;
        case 6:
            ev.unk00 = actor->field_0x74;
            ev.unk04 = (u32)sub;
            ev.unk0C = 0xDC;
            ev.unk10 = sub->unk68;
            if (sub->unk78 & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, victim, &ev, move);
            }
            break;
        case 1:
            ev.unk00 = actor->field_0x74;
            ev.unk04 = (u32)sub;
            ev.unk0C = (s32)sub->unk68;
            ev.unk10 = sub->unk6A;
            ev.unk20 = sub->getLevelRate();
            ev.unk24 = sub->unk54;
            if (sub->unk78 & 0x800) {
                func_800EC918(actor, actor, &ev, move);
            } else {
                func_800EC918(actor, victim, &ev, move);
            }
            break;
        case 10:
            ev.unk00 = actor->field_0x74;
            ev.unk04 = (u32)sub;
            ev.unk0C = 0xC1;
            ev.unk20 = 5.0f;
            func_800EC918(actor, actor, &ev, move);
            break;
        }
    }

    // Arts-type 3: hit reaction animation.
    if ((int)sub->unk3C == 3 && !hasStatus(victim, 0x0A) && !hasStatus(victim, 0x0B) &&
        !hasStatus(victim, 0x16) && !hasStatus(victim, 0x18) && !hasStatus(victim, 0x19) &&
        !hasStatus(victim, 0x1A) && !hasStatus(victim, 0x1B)) {
        if (move->mFlagsArray[0].flags & 0x2) {
            actor->setAnimModeArgs(0x2D, 0, -1, 1);
            if (mChain.HasMemberEntry(victim) == 0) {
                victim->setAnimModeArgs(0x2E, 0, -1, 1);
            }
        } else if (move->mFlagsArray[0].flags & 0x60) {
            actor->setAnimModeArgs(0x2D, 0, -1, 1);
            if (move->mFlagsArray[0].flags & 0x40) {
                bindIndexedEffect(0xB0, static_cast<cf::CfObjectMove*>(victim));
            }
        } else if (!hasStatus(victim, 0x1000) && !hasStatus(victim, 0x7) && !hasStatus(victim, 0x8)) {
            if (move->mFlagsArray[0].flags & 0x10000) {
                if (!(static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->field530 & 1)) {
                    victim->CfObject_setMoveHeadAngle(ml::pi + actor->CfObject_getMoveHeadAngle());
                }
                ml::CVec3 d = *victim->CfObject_getPosVector() - *actor->CfObject_getPosVector();
                if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                    static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->field46C = actor->CfObject_getMoveHeadAngle();
                } else {
                    static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->field46C = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                }
                if (!mChain.isBattleType()) {
                    static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->field468 = getArtsFacing(sub);
                } else {
                    static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->field468 = 0.0f;
                }
                victim->setAnimModeArgs(0x1D, 0, -1, 1);
            } else if (move->mFlagsArray[0].flags & 0x20000) {
                if (!(static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->field530 & 1)) {
                    victim->CfObject_setMoveHeadAngle(ml::pi + actor->CfObject_getMoveHeadAngle());
                }
                ml::CVec3 d = *victim->CfObject_getPosVector() - *actor->CfObject_getPosVector();
                if (d.x * d.x + d.z * d.z <= 0.1f * 0.1f) {
                    static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->field478 = actor->CfObject_getMoveHeadAngle();
                } else {
                    static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->field478 = nw4r::math::Atan2FIdx(d.x, d.z) * 0.024543693f;
                }
                if (!mChain.isBattleType()) {
                    static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->setLaunchSpeed(getArtsClampedRate(sub), getArtsScaledSpeed((const u8*)sub));
                } else {
                    static_cast<cf::CActParamAnimGame*>(victim->mTarget[0])->setLaunchSpeed(0.0f, nw4r::ut::Min(getArtsScaledSpeed((const u8*)sub), 1.0f));
                }
                if (getArtsGaugeRate(sub) != 0.0f) {
                    victim->CActorParam_setGaugeRateB(getArtsGaugeRate(sub));
                    victim->CActorParam_addSecondGauge(1);
                }
                victim->setAnimModeArgs(0x1E, 0, -1, 1);
            } else if (!hasStatus(victim, 0x800) && !hasStatus(victim, 0x1D)) {
                hasStatus(victim, 0x801);
            }
        }
    }

    if (actor->CfObjectActor_sharesMoveFlags(victim) == 0) {
        victim->CActorParam_addHate(actor, 1.0f, 0.0f, 0.0f);
    } else if (hasStatus(victim, 0x10000000)) {
        ((cf::CObjectState*)((cf::CActorState*)victim)->unk4)->clearStateFlags8(0x10000000);
    }
}

// ---- followUpBattleMove (0x800E90D8) --------------------------------------------
// Move-type 4/5/6 follow-up: validates the giver, fires the 0x12E status (or
// its default event), mirrors the first move block, then either runs the
// counter/chain logic or recurses into processBattleMove.
void cf::CBattleManager::followUpBattleMove(cf::CfObjectActor* actor, cf::CfObjectActor* target, cf::CActorParam_UnkStruct1* move) {
    if (target == nullptr) return;
    cf::CAttackParam* sub = move->unk50;
    if (!(actor->unk64 & 0x2)) return;
    if (actor->unk8C_3 != 7) return;

    s32 freeSlot = findFreeBattleSlot(move);
    if ((move->mFlagsArray[1].flags & 0x800) && actor->CActorParam_getStatsSlot() == 0 && freeSlot != 0) {
        // Chain-arts pass: pick the follow-up art per chain type.
        int boosted = actor->CBattleState_isStatusActive(0x10A);
        s32 type = startPcEffect((u32)(uintptr_t)static_cast<cf::CfObjectMove*>(target), -1, boosted, 0);
        switch (type) {
        case 6:
            actor->relaySubB0Slot54(0x67 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 4:
            actor->relaySubB0Slot54(0x69 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 7:
            actor->relaySubB0Slot54(0x6B + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 8:
            actor->relaySubB0Slot54(0x6D + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 9:
            actor->relaySubB0Slot54(0x6F + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        case 5:
            actor->relaySubB0Slot54(0x71 + (boosted != 0), 0, 0, 0.6f, 30.0f);
            break;
        }

        if (actor->CBattleState_isStatusActive(0x12E)) {
            cf::CBattleStateEntry* entry = actor->CBattleState_findStatusEntry(0x12E);
            if (entry->unk10 != type) actor->CActorParam_addArtsGauge(5.0f);
            entry->unk10 = type;
            entry->unk20 = 5.0f;
        } else {
            cf::CBattleStateEntry ev;
            std::memset(&ev, 0, sizeof(ev));
            ev.unk00 = actor->field_0x74;
            ev.unk04 = (u32)sub;
            ev.unk0C = 0x12E;
            ev.unk10 = type;
            ev.unk20 = 5.0f;
            func_800EC918(actor, actor, &ev, 0);
        }
        actor->CActorParam_addArtsGauge(10.0f);
        cf::CActorParam_UnkStruct1* src = actor->CActorParam_getStatsEntry(0);
        cf::CActorParam_UnkStruct1* dst = actor->CActorParam_getStatsEntry(1);
        *dst = *src;
    } else if (move->mFlagsArray[1].flags & 0x800) {
        if (actor->CActorParam_getStatsSlot() != 1) return;
        int boosted = actor->CBattleState_isStatusActive(0x10A);
        if (sub == nullptr) return;
        if ((u32)(sub->unk3C - 5) <= 1) {   // types 5,6
            updateBattleAction(actor, target, move);
        } else {
            processBattleMove(actor, target, move);
        }
        if (boosted) {
            u32 tbl[5] = { 80, 60, 40, 25, 10 };
            s32 points = move->unk84[3];
            if (points < (s32)tbl[actor->CActorParam_getStatusCount()]) {
                actor->CActorParam_setTensionPoints(0.0f);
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

    cf::CAttackParam* sub = obj->CActorParam_getMoveRecord()->unk50;         // r31
    cf::CActorParam* action = (cf::CActorParam*)MapFx_ResolveOwner(
        (void*)(intptr_t)findObjectById((s32)obj->CActorParam_getMoveRecord()->unk4)); // r30

    *outDamage = 0.0f;                            // 0x800E96C4
    *outCount = 0;
    if (action == nullptr) return;
    if (sub == nullptr) return;

    // Hit count: 1 per sub-object flag, else a single hit.
    if ((s32)sub->unk43 == 1) *outCount = sub->unk44;
    else *outCount = 1;

    // Clear the selection flag on the action, the 3 party members, and obj.
    ((cf::CActorParam*)(action))->CActorParam_resetArtsStatus((void*)(0));                                       // 0x800E9708
    for (s32 i = 0; i < 3; i++) {                            // 0x800E9724
        cf::CActorParam* p = (cf::CActorParam*)MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
        if (p != nullptr && p != action) ((cf::CActorParam*)(p))->CActorParam_resetArtsStatus((void*)(0));
    }
    obj->CActorParam_resetArtsStatus((void*)(0));                                          // 0x800E9760
    ((cf::CActorParam*)(action))->CActorParam_resetArtsStatus((void*)(0));                                       // 0x800E9778
    obj->CActorParam_initBattleStats();                                            // 0x800E9790

    // Seed the workspace block with the target's current move data.
    *obj->CActorParam_getBattleStats() = *obj->CActorParam_getMoveRecord();

    // Store the base damage into the workspace (0x6C/0x68) and zero ticks.
    (obj->CActorParam_getBattleStats())->unk6C = obj->CActorParam_getHp();
    (obj->CActorParam_getBattleStats())->unk68 = ((cf::CActorParam*)(action))->CActorParam_getHp();

    (obj->CActorParam_getBattleStats())->unk70 = 0;     // 0x800E99B0
    (obj->CActorParam_getBattleStats())->unk72 = 0;

    // Accumulation loop: run the dispatcher per hit and add the rounded
    // damage. The int->float conversion is left to the compiler: its own
    // 2^52 pool constant is the retail .sdata2 int->float magic.

    s32 idx = 0;
    while (idx < (s32)*outCount) {                           // 0x800E99F8
        cf::CActorParam_UnkStruct1* slot = obj->CActorParam_getBattleStats();
        slot->mFlagsArray[1].flags |= 0x44000000;
        cf::CBattleManager::spInstance->dispatchBattleAI(obj, (cf::CfObjectActor*)action, slot);
        slot->mFlagsArray[1].flags = (slot->mFlagsArray[1].flags & ~0x04000000) | 0x48000000;

        *outDamage += (f32)roundedMoveDamage(slot);

        obj->CActorParam_pushBattleStats();                                        // 0x800E9AB4
        idx++;
    }

    // Restore a clean move-data copy into the target block.
    obj->CActorParam_resetStatsSlot();                                            // 0x800E9AD4
    (obj->CActorParam_getBattleStats())->unk70 = 0;
    (obj->CActorParam_getBattleStats())->unk72 = 0;

    cf::CActorParam_UnkStruct1* srcB = obj->CActorParam_getBattleStats();
    cf::CActorParam_UnkStruct1* dstB = (obj)->CActorParam_getMoveRecord();
    *dstB = *srcB;

    if (*outDamage < 0.0f) *outDamage = 0.0f;
  // 0x800E9CCC
}
void cf::CBattleManager::previewBattleDamage(cf::CVisionSub* actor, cf::CActorParam* obj, f32* outDamage, s32* outFlag) {

    // r23: selected target sub-object from obj's move slot; r31: its action.
    cf::CAttackParam* subObj = (cf::CAttackParam*)obj->CActorParam_getBattleStats()->unk50;
    cf::CActorParam* action = (cf::CActorParam*)MapFx_ResolveOwner((void*)(intptr_t)findObjectById(
        *(s32*)((u8*)obj->CActorParam_getBattleStats() + 4)));

    *outDamage = 0.0f;
    *outFlag = 0;
    std::memset(actor->field_828, 0, sizeof(actor->field_828));

    if (action == nullptr) return;
    if (subObj == nullptr) return;

    // Talent-gauge-full one-round path: the preview becomes the computed value.
    if (actor->field_824 & 0x20000) {  // bit14 (rlwinm 14,14)
        *outDamage = (f32)(s32)(intptr_t)actor->getSummedInt();
        return;
    }

    // Party size / arts-count gate for the preview loop.
    if ((s32)subObj->unk43 == 1) {
        *outFlag = subObj->unk44;
    } else {
        *outFlag = 1;
    }

    // Clear the selection flag on the action, the 3 party members, and obj.
    action->CActorParam_resetArtsStatus(0);
    for (s32 i = 0; i < 3; i++) {
        cf::CActorParam* player =
            (cf::CActorParam*)MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
        if (player != nullptr && player != action) {
            player->CActorParam_resetArtsStatus(0);
        }
    }
    obj->CActorParam_resetArtsStatus(0);
    action->CActorParam_resetArtsStatus(0);

    actor->unk10.mFlagsArray[1].flags &= ~0x1000;

    // Store the base damage into the target move slots (0x6C/0x68) and zero
    // the tick counters (each store re-fetches the slot via 0x298).
    {
        f32 dmg = obj->CActorParam_getHp();
        (obj->CActorParam_getBattleStats())->unk6C = dmg;
    }
    {
        f32 dmg = action->CActorParam_getHp();
        (obj->CActorParam_getBattleStats())->unk68 = dmg;
    }
    (obj->CActorParam_getBattleStats())->unk70 = 0;
    (obj->CActorParam_getBattleStats())->unk72 = 0;

    // Reset each party member's move slot.
    for (s32 i = 0; i < *outFlag; i++) {
        cf::CActorParam_UnkStruct1* slot = obj->CActorParam_getStatsEntry(i);
        slot->mFlagsArray[0].flags = 0;
        slot->mFlagsArray[1].flags = (slot->mFlagsArray[1].flags & 0xFFFF0000) | (slot->mFlagsArray[1].flags & 0x00000FC0);
        slot->unk54 = 0.0f;
        slot->unk58 = 0.0f;
        slot->unk5C = 0.0f;
        slot->unk60 = 0.0f;
        slot->unk64 = 0.0f;
    }

    // Per-party-member preview loop: run the ai dispatcher, snapshot the
    // stat block / per-member move data, accumulate the rounded damage.
    s32 idx = 0;
    while (idx < *outFlag) {
        cf::CActorParam_UnkStruct1* slot = obj->CActorParam_getBattleStats();   // r29
        slot->mFlagsArray[1].flags |= 0x44000000;
        cf::CBattleManager::spInstance->dispatchBattleAI((cf::CfObjectActor*)obj, (cf::CfObjectActor*)action, slot);
        slot->mFlagsArray[1].flags &= ~0x04000000;

        if (obj->CActorParam_getStatsSlot() == 0) {
            // Snapshot into the actor's displayed stat block (0x10..0xC8).
            actor->unk10 = *obj->CActorParam_getBattleStats();
        } else {
            u32 fl = (obj->CActorParam_getBattleStats())->mFlagsArray[0].flags;
            if (fl & 0x80000000) {
                actor->unk10.mFlagsArray[0].flags |= fl;
            } else {
                actor->unk10.mFlagsArray[1].flags |= fl;
            }
        }

        // Per-member move snapshot at actor + v2A8()*0xBC + 0xCC.
        *(cf::CActorParam_UnkStruct1*)(&actor->items[obj->CActorParam_getStatsSlot()]) =
            *(const cf::CActorParam_UnkStruct1*)slot;

        if (slot->mFlagsArray[1].flags & 0x1000) {
            actor->field_828[0] = 0;
            actor->unk10.mFlagsArray[1].flags |= 0x40001000;
            actor->field_828[1] = 0;
        }

        // Round base+variance to the nearest int and accumulate.
        accumulateMoveDamage(*outDamage, slot);
        obj->CActorParam_pushBattleStats();

        if (slot->unk6C < 0.0f) break;
        idx++;
    }

    // Final snapshot into the 0x2A4 target block.
    obj->CActorParam_resetStatsSlot();
    cf::CActorParam_UnkStruct1* src = obj->CActorParam_getBattleStats();
    cf::CActorParam_UnkStruct1* dst = obj->CActorParam_getMoveRecord();
    *dst = *src;

    if (*outDamage < 0.0f) *outDamage = 0.0f;
    if (*outFlag > 1) actor->unk10.unk5C = *outDamage;
}

// ---- spreadChainArtsHits (0x800EA63C) --------------------------------------------
// Chain-arts hit spread: refreshes the arts rows, then for each player action
// found in the (0x20, 0x800) enum list emits chain events (0x35 arts / 0x13
// counter) and re-installs the AI slot via BtlDmg_FilterNotifyDamage.
void cf::CBattleManager::spreadChainArtsHits(cf::CfObjectActor* target, cf::CfObjectActor* attacker, cf::CActorParam_UnkStruct1* move) {
    s32 out14, out10;
    f32 out0c;
    cf::CBattleStateEntry ev;
    u32 sid;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {                       // 0x800EA664 (lis r3,0x400)
        ((cf::CActorParam*)target)->CActorParam_refreshBattleStatus();
        return;
    }

    // 0x800EA68C: status-id via the +4 holder, then the 0x2000000 gate
    {
        cf::CObjectState* holder4 = reinterpret_cast<cf::CObjectState*>(reinterpret_cast<cf::CActorState*>(target)->unk4);
        sid = *(u32*)holder4->getStateData();
        if (testActorStatus(target, (int*)&sid, 0x02000000)) return;
    }

((cf::CActorParam*)target)->CActorParam_resetGaugesAndRefresh();                            // slot 0xC8 (0x800EA6C0)

    if (attacker != nullptr && (((cf::CfObjectActor*)target)->unk64 & 0x4)) {
        // 0x800EA6E8: find target in the this+8 list, then the 0x800EA71C call
        SimpleListNode* s = (SimpleListNode*)mActorList1.mStartNodePtr;
        SimpleListNode* c;
        for (c = s->next; c != s && c->data != target; c = c->next) {}
        // retail: the D9978 call fires when the target was NOT found in the list
        if (c == s) {
            registerBattleActor((cf::CfObjectActor*)target);
        }
    }

    if (attacker == nullptr) {                               // 0x800EA720
        s32 subId = ((cf::CfObjectActor*)target)->CObjectParam_getSelfObjectId();
        attacker = (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById(subId));
    }

    if (attacker != nullptr &&
        (((cf::CfObjectActor*)attacker)->unk64 & 0x2) &&
        (((cf::CfObjectActor*)target)->unk64 & 0x4)) {  // 0x800EA748
        if (!(((cf::CfObjectActor*)target)->unk3374 & 0x04000000)) {
            // 0x800EA778: refresh the eight arts rows
            for (s32 i = 1; i <= 8; i++) {
                s32 flag = (move != nullptr)
                    ? (s32)((move->mFlagsArray[0].flags >> 14) & 1)
                    : 0;
                cf::CtrlObjectParamEntry* arts = CtrlObjectParam_GetCharEntry((u16)i);
                arts->runPartyArtsFlow(
                    ((cf::CActorParam*)target)->CActorParam_getSpentCurrency(),
                    ((cf::CActorParam*)target)->CActorParam_getSecondCurrency(),
                    ((cf::CActorParam*)target)->CActorParam_getActorLevel(), flag, 0, 0);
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
                dispatchScenarioHelp((void*)cf::CHelpManager::sInstance);
            } else if (((cf::CfObjectActor*)attacker)->unk64 & 0x2) {
                // ---- 0x800EA854: enum-list walk ----
                CfEnumListHolder holder;
                holder.get()->startEnumObjects(0x20, 0x800);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* obj = (cf::CfObjectActor*)MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    cf::CfObjectActor* listActor = obj;
                    if (obj == attacker) {                       // 0x800EA8A0
                        if (((cf::CActorParam*)obj)->CActorParam_getStatusTable() &&       // called twice (retail)
                            IdTable_QuerySumMaxFloat(((cf::CActorParam*)obj)->CActorParam_getStatusTable(),
                                          0x35, &out14, &out10, &out0c) &&
                            (s32)ml::math::mtRand(100) < out10) {
                            // 0x800EA908: propagate the (0x35, 0x1000) chain event
                            // to every listed actor.
                            std::memset(&ev, 0, sizeof(ev));
                            ev.unk10 = out14;
                            ev.unk20 = out0c;
                            ev.unk0C = 2;
                            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                                cf::CfObjectActor* sub = (cf::CfObjectActor*)MapFx_ResolveOwner(holder.get()->getObjectAt(j));
                                ev.unk00 = ((cf::CfObjectActor*)sub)->field_0x74;
                                ev.unk04 = 0x35;
                                ev.unk08 = 0x1000;
                                ev.unk30 |= 0x1800;
                                cf::CBattleManager::spInstance->func_800EC918(0, (cf::CfObjectActor*)sub, &ev, 0);
                                BtlDmg_FilterNotifyDamage((void*)((cf::CfObjectActor*)sub)->field_0x74, 0x35, 9);
                            }
                        }
                    }
                    if (listActor != attacker) {                       // 0x800EA9A8
                        if (((cf::CActorParam*)listActor)->CActorParam_getStatusTable() &&
                            IdTable_QuerySumFloat(((cf::CActorParam*)listActor)->CActorParam_getStatusTable(),
                                          0x13, &out14, &out0c)) {
                            // 0x800EA9F8: counter event (0x5A / 0x13)
                            std::memset(&ev, 0, sizeof(ev));
                            ev.unk10 = out14;
                            ev.unk20 = out0c;
                            ev.unk0C = 0x5A;
                            ev.unk00 = ((cf::CfObjectActor*)listActor)->field_0x74;
                            ev.unk04 = 0x13;
                            ev.unk08 = 0x1000;
                            ev.unk30 |= 0x1800;
                            cf::CBattleManager::spInstance->func_800EC918(0, (cf::CfObjectActor*)listActor, &ev, 0);
                            BtlDmg_FilterNotifyDamage((void*)((cf::CfObjectActor*)listActor)->field_0x74, 0x13, 9);
                        }
                    }
                }
            }
        }
    } else {
        // 0x800EAA88: target is a player -- rescue via the help manager
        if (((cf::CfObjectActor*)target)->unk64 & 0x2) {
            updateBattleHelpState((void*)cf::CHelpManager::sInstance, target);
        }
    }

    // 0x800EAAA0: shared tail
    CCharVoiceMan_TriggerBattleOrPlainVoice(target);
    dispatchItemLoad(target, 0x2000000);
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

    if (target->CBattleState_isStatusActive(0x101)) {
        if (arg2 != 0) arg2 = 1;
        if (arg3 != 0) arg3 = 1;
        if (arg4 != 0) arg4 = 1;
    }

    if (target->unk64 & 0x2) {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList3.begin();
             it != mActorList3.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && obj->CActorParam_isBattleLocked() == 0) {
                if (checkId == 1) {
                    // Pointer compare keeps the call result as the left cmplw
                    // operand (MWCC commutes integer call-vs-local compares).
                    if ((void*)static_cast<cf::CfObjectMove&>(*obj).CObjectParam_getSelfObjectId() == (void*)id) {
                        obj->CActorParam_addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                    }
                } else {
                    obj->CActorParam_addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                }
            }
        }
    } else {
        for (reslist<cf::CfObjectActor*>::iterator it = mActorList2.begin();
             it != mActorList2.end(); ++it) {
            cf::CfObjectActor* obj = *it;
            if (obj != target && obj->CActorParam_isBattleLocked() == 0) {
                if (checkId == 1) {
                    if ((void*)static_cast<cf::CfObjectMove&>(*obj).CObjectParam_getSelfObjectId() == (void*)id) {
                        obj->CActorParam_addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                    }
                } else {
                    obj->CActorParam_addHate(target, (f32)arg2, (f32)arg3, (f32)arg4);
                }
            }
        }
    }
}
// Mirror of the actor vtable used to reach slot 0x2C8 as a direct virtual
// call: MWCC then routes the dispatch through r12 (retail order) instead of a
// general temp register. The 177 placeholder slots (0x04..0x2C4) are never
// called - only the 0x2C8 slot is used, against the actor's real vtable.
// Iterates through a list of actors based on flags in arg1.
// For each actor not matching arg1, calls vtable[0x2C8] with arg1->+0x3f10.
void cf::CBattleManager::sendActorEvent(cf::CfObjectActor* arg1) {
    if (arg1 == nullptr) return;

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) return;

    // Iterate through one of the actor lists, calling vtable[0x2C8] on each
    // actor that doesn't match arg1, with arg1->field_0x74 as the argument.
    // The list choice depends on arg1->unk64 bit 0x02.
    if (arg1->unk64 & 0x02) {
        _reslist_node<cf::CfObjectActor*>* cur = mActorList3.mStartNodePtr->mNext;
        while (cur != mActorList3.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            if (actor != (cf::CfObjectActor*)arg1) {
                // Direct vtable[0x2C8] dispatch so MWCC uses r12 (retail order).
                ((cf::CActorParam*)actor)->CActorParam_resetGaugeEntry((void*)arg1->field_0x74);
            }
            cur = cur->mNext;
        }
    } else {
        _reslist_node<cf::CfObjectActor*>* cur = mActorList2.mStartNodePtr->mNext;
        while (cur != mActorList2.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            if (actor != (cf::CfObjectActor*)arg1) {
                // Direct vtable[0x2C8] dispatch so MWCC uses r12 (retail order).
                ((cf::CActorParam*)actor)->CActorParam_resetGaugeEntry((void*)arg1->field_0x74);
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
int cf::CBattleManager::CBattleMan_TickVision(cf::CfObjectActor* obj, cf::CActorParam_UnkStruct1* move) {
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
                cf::CfObjectModel* c = dynamic_cast<cf::CfObjectModel*>(static_cast<cf::CfObject*>(o));
                ((cf::CfObject*)c)->CfObject_pushRefreshValue((float)value);
            }
        }

        if (flags & 0x2) {                                       // 0x800EB020
            h1.get()->startEnumObjects((0x40 << 16) + 0x320, 1);
            h2.get()->startEnumObjects(0x80000, 0);
            for (u32 i = 0; i < h1.get()->mObjList.mCount; i++) {
                cf::CfObject* o = (cf::CfObject*)h1.get()->getObjectAt(i);
                cf::CfObjectModel* actorObj = dynamic_cast<cf::CfObjectModel*>(static_cast<cf::CfObject*>(o));
                ((cf::CfObject*)actorObj)->CfObject_pushRefreshValue((float)value);
                for (u32 j = 0; j < h2.get()->mObjList.mCount; j++) {
                    cf::CfObject* o2 = (cf::CfObject*)h2.get()->getObjectAt(j);
                    cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(static_cast<cf::CfObject*>(o2));
                    if (typeObj->mField9C == actorObj)
                        ((cf::CfObject*)typeObj)->CfObject_pushRefreshValue((float)value);
                    cf::CfObjectActor* a = (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById((s32)(uintptr_t)actorObj));
                    if (a != nullptr) {
                        u32 b = ((cf::CfObjectActor*)a)->mActionSrcHandle;
                        if (b != 0) {
                            cf::CfObjectMove* c = static_cast<cf::CfObjectMove*>((cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById((s32)(uintptr_t)b)));
                            if (typeObj->mField9C == c)
                                ((cf::CfObject*)typeObj)->CfObject_pushRefreshValue((float)value);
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
                cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(static_cast<cf::CfObject*>(o));
                // int local over the u16 field: retail emits a zero-extending
                // lhz but signed cmpi chains.
                int t = typeObj->unk8C_3;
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
                    ((cf::CfObject*)typeObj)->CfObject_pushRefreshValue((float)value);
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
                cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(static_cast<cf::CfObject*>(o));
                int t = typeObj->unk8C_3;
                if ((u32)(t - 0xA1) <= 3 || (u32)(t - 0xC0) <= 2 || t == 0xB8)
                    ((cf::CfObject*)typeObj)->CfObject_pushRefreshValue((float)value);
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
                cf::CfObjectActor* ownerA = (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById((s32)vision->field_00));
                cf::CfObjectActor* ownerB = (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById((s32)vision->field_04));
    ((cf::CfObjectActor*)ownerA)->CfObject_pushRefreshValue((float)value);
    ((cf::CfObjectActor*)ownerB)->CfObject_pushRefreshValue((float)value);
                h2.get()->startEnumObjects(0x80000, 0);
                for (u32 i = 0; i < h2.get()->mObjList.mCount; i++) {
                    cf::CfObjectEff* typeObj = dynamic_cast<cf::CfObjectEff*>(static_cast<cf::CfObject*>(h2.get()->getObjectAt(i)));
                    // Match the cast object's +0x9C pointer against either vision
                    // actor (or its embedded move sub-object at +0x3E9C).
                    if (typeObj->mField9C == static_cast<cf::CfObjectMove*>((cf::CfObjectActor*)ownerA) ||
                        typeObj->mField9C == static_cast<cf::CfObjectMove*>((cf::CfObjectActor*)ownerB))
                        ((cf::CfObject*)typeObj)->CfObject_pushRefreshValue((float)value);
                    if (ownerA != nullptr) {
                        u32 b = ((cf::CfObjectActor*)ownerA)->mActionSrcHandle;
                        if (b != 0) {
                            cf::CfObjectMove* c = static_cast<cf::CfObjectMove*>((cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById((s32)(uintptr_t)b)));
                            if (typeObj->mField9C == c)
                                ((cf::CfObject*)typeObj)->CfObject_pushRefreshValue((float)value);
                        }
                    }
                }
            }
        }

    }
}
void cf::CBattleManager::CBattleMan_EmitVisionEvent(void* effect) {
    mVision.detachVisionEffect(static_cast<cf::CfObjectEff*>(effect));
}

void cf::CBattleManager::fireActorEvent918(cf::CfObjectActor* actor, cf::CBattleStateEntry* event, u32 id) {
    event->unk00 = actor->field_0x74;
    event->unk04 = id;
    event->unk08 = 0x1000;
    event->unk30 |= 0x1800;
    cf::CBattleManager::spInstance->func_800EC918(0, actor, event, 0);
    if (id != 0) {
        BtlDmg_FilterNotifyDamage((void*)actor->field_0x74, id, 9);
    }
}

// ---------------------------------------------------------------------------
// emitBattleMoveEvents
// ---------------------------------------------------------------------------
s32 cf::CBattleManager::emitBattleMoveEvents(cf::CfObjectActor* actorA /*r25*/, cf::CfObjectActor* actorB /*r26*/, cf::CBattleStateEntry* evt /*r27*/, cf::CActorParam_UnkStruct1* stat /*r28*/) {
    // ---- Prologue: classifier object of actorA (used by cmd 213/263). ----
    void* a224 = actorA->CActorParam_getBattleParams();   // r30 (kept across the whole body)
    actorB->CActorParam_getBattleParams();                // result discarded by retail

    // ---- Sub-object / event fixups. ----
    cf::CAttackParam* subObj = (cf::CAttackParam*)evt->unk04;  // r29
    if (subObj == nullptr && stat != nullptr) {
        subObj = (cf::CAttackParam*)stat->unk50;
    }
    if (stat != nullptr) {
        evt->unk2C = stat->unk80;
    }

    // ---- Game-state gate. ----
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000)) return 0;

    // ---- Actor gates. ----
    if (actorB->CActorParam_isBattleLocked()) return 0;
    if (stat != nullptr && (stat->mFlagsArray[1].flags & 0x1000)) return 0;

    // ---- Sub8 art-state gates (pre-switch). ----
    if (actorB->CBattleState_getEventMask((u32)(evt->unk0C))) goto fail_1000;

    if (actorB->CBattleState_getStatusMask((u32)(evt->unk0C))) {
        // ---- "Hit chance" threshold block. ----
        s32 threshold = 50;                                // r31
        if (evt->unk0C == 18) {
            s32 type = actorB->unk15E4;
            if (type == 1) threshold = 20;
            if (type == 2) threshold -= 20;
            if (type == 3) threshold += 20;
            if (type == 4) threshold += 50;
            if (type == 5) threshold += 50;
            if (actorB->unk3374 & 0x100) threshold += 30;
            if (mChain.isBattleType()) threshold = 0;
        }
        if (stat != nullptr) {
            if ((s32)stat->unk84[11] % 100 < threshold) goto fail_10;
        } else {
            if (ml::math::mtRand(100) < threshold) return 0;
        }
    }

    // ---- Skill 39 block (cmd 17 / same-actor exception). ----
    if (actorB->CBattleState_isStatusActive(39) != nullptr) {
        if (actorB != actorA || evt->unk0C != 17) {
            if (isBattleEventKind1(evt->unk0C)) {
                cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(39);
                if (e != nullptr) {
                    s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
                    if (roll < (s32)e->unk10) goto fail_10;
                }
            }
        }
    }

    // ---- Skill 206 block (physical-attack + stat bit 11 gate). ----
    if (actorB->CBattleState_isStatusActive(206) != nullptr) {
        if (stat != nullptr && (stat->mFlagsArray[1].flags & 0x800)) {
            if (isBattleStatusKind1(evt->unk0C)) {
                cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findTopStatusEntry(206);
                if ((s32)e->unk10 >= (s32)artsSubGetMax(subObj)) {
                    stat->mFlagsArray[0].flags |= 0x80002000;
                    goto fail_10;
                }
            }
        }
    }

    // ---- Classifier state checks (two inlined copies). ----
    {
        int sel = classifyBattleCommand(evt->unk0C);   // r31
        cf::CActorParam_UnkStruct3* bs = actorB->CActorParam_getBattleParams();
        if (resistTest(bs, 1, sel, 150)) goto fail_1000;
        if (resistTest(bs, 0, sel, 100)) {
            if (stat != nullptr) {
                if ((s32)stat->unk84[10] % 100 < 50) goto fail_10;
            } else {
                if (ml::math::mtRand(100) < 50) goto fail_10;
            }
        }
    }

    // ---- Physical-attack + stat-124 value block. ----
    if ((void*)actorB->CActorParam_getStatusTable() != nullptr) {
        s32 val;
        if (stat != nullptr) {
            if (isBattleStatusKind1(evt->unk0C) &&
                IdTable_GetSum(actorB->CActorParam_getStatusTable(), 124, &val) &&
                (s32)stat->unk84[12] < val) goto fail_10;
        } else {
            if (isBattleStatusKind1(evt->unk0C) &&
                IdTable_GetSum(actorB->CActorParam_getStatusTable(), 124, &val) &&
                ml::math::mtRand(100) < val) goto fail_10;
        }
    }

    // ========================================================================
    // Big dispatch on the command id (u16 at evt+0x0C).
    // ========================================================================
    switch (evt->unk0C) {

    // ---- cmd 17: skill 34 roll (same-actor exception). ----
    case 17:
        if (actorB->CBattleState_isStatusActive(34) != nullptr) {
            if (actorB != actorA) {
                cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(34);
                s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
                if (roll < (s32)e->unk10) goto fail_10;
            }
        }
        break;

    // ---- cmd 4: skill 21 roll. ----
    case 4:
        if (actorB->CBattleState_isStatusActive(21) != nullptr) {
            cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(21);
            s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
            if (roll < (s32)e->unk10) goto fail_10;
        }
        break;

    // ---- cmd 5: no-op (retail -> default). ----
    case 5:
        break;

    // ---- cmd 9: skill 26 roll. ----
    case 9:
        if (actorB->CBattleState_isStatusActive(26) != nullptr) {
            cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(26);
            s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
            if (roll < (s32)e->unk10) goto fail_10;
        }
        break;

    // ---- cmd 6: skill 23 roll. ----
    case 6:
        if (actorB->CBattleState_isStatusActive(23) != nullptr) {
            cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(23);
            s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
            if (roll < (s32)e->unk10) goto fail_10;
        }
        break;

    // ---- cmd 7: skill 24 roll. ----
    case 7:
        if (actorB->CBattleState_isStatusActive(24) != nullptr) {
            cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(24);
            s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
            if (roll < (s32)e->unk10) goto fail_10;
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
        if (actorB->CBattleState_isStatusActive(36) != nullptr) {
            cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(36);
            s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
            if (roll < (s32)e->unk10) goto fail_10;
        }
        break;

    // ---- cmd 11: skill 28 roll. ----
    case 11:
        if (actorB->CBattleState_isStatusActive(28) != nullptr) {
            cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(28);
            s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
            if (roll < (s32)e->unk10) goto fail_10;
        }
        break;

    // ---- cmd 12: skill 29 roll. ----
    case 12:
        if (actorB->CBattleState_isStatusActive(29) != nullptr) {
            cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(29);
            s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
            if (roll < (s32)e->unk10) goto fail_10;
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

        void* a298 = (void*)actorA->CActorParam_getBattleStats();                       // r31
        u32 brk = 0;                                             // r29
        if (*(u16*)actorB->CActorParam_getActorModeFlags() == 7) brk = 1;
        s32 d = (s32)actorB->CActorParam_getActorLevel() - (s32)actorA->CActorParam_getActorLevel();   // r30/r3
        if (d > 10) brk = 1;

        if (brk == 0 && !hasStatus(actorB, 0x802) &&
            actorB->CBattleState_isStatusActive(50) == nullptr) {
            // power table by enemy type (retail f29 loads).
            f32 power = 0.0f;
            s32 type = actorB->unk15E4;
            if (type == 1) power = 75.0f;
            else if (type == 2) power = 50.0f;
            else if (type == 3) power = 25.0f;
            else if (type == 4) power = 15.0f;
            else if (type == 5) power = 10.0f;
            else if (type == 6) power = 0.0f;
            void* sub = *(void**)((u8*)a298 + 0x50);
            if (((u32)sub & 3) == 0 && (u32)sub >= 0x80000000u && (u32)sub < 0x93800000u) {
                power += 2.5f * (f32)artsSubGetMax(sub);
            }
            s32 roll = IsValidPtr(stat) ? (s32)stat->unk84[12] : ml::math::mtRand(100);
            if ((s32)power <= roll) brk = 1;
        } else {
            brk = 1;
        }

        // Recursive event: a struct copy of *evt (retail copies all 13 words),
        // then the id/value overrides.
        cf::CBattleStateEntry buf = *evt;
        buf.unk0C = 16;
        buf.unk20 = (f32)evt->unk10;
        buf.unk10 = 3;

        if (brk) {
            buf.unk0C = 6;
            if (!emitBattleMoveEvents(actorA, actorB, &buf, stat)) goto fail_10;
        } else {
            buf.unk30 |= 0x800;
            if (emitBattleMoveEvents(actorA, actorB, &buf, stat) == 0) {
                buf.unk0C = 6;
                buf.unk30 &= ~0x800;
                if (!emitBattleMoveEvents(actorA, actorB, &buf, stat)) goto fail_10;
            }
        }
        break;
    }

    // ---- cmd 16: "talent art" handler (retail 0x13E48). ----
    case 16: {
        if (hasStatus(actorB, 0xA)) {
            if (*(u32*)((u8*)(void*)actorB->CActorParam_getBattleStats() + 0x78) & 0x08000000) goto fail;
        }
        if (actorB->unk64 & 2) {
            if (mActorList3.size() == 0) goto fail;
        }
        if (actorA != nullptr) {
            cf::CActorParam_UnkStruct1* tgt = stat != nullptr ? stat : actorA->CActorParam_getBattleStats();   // r31
            if (tgt->mFlagsArray[0].flags & 4) goto fail;
            if (tgt->mFlagsArray[0].flags & 2) goto fail;
            if (hasStatus(actorB, 0x802)) goto fail;
            if (!(evt->unk10 & 4)) {
                u32 r = 0;                                   // r29
                if (*(u16*)actorB->CActorParam_getActorModeFlags() & 8) r = 1;
                if (actorB->CBattleState_isStatusActive(58) != nullptr) r = 1;
                if (actorB->CBattleState_isStatusActive(50) != nullptr) r = 1;
                if (r) goto fail_1000;
            }
            u32 r = 0;                                       // r29
            if (!(evt->unk10 & 5)) {
                if (actorB->CBattleState_isStatusActive(33) != nullptr) {
                    cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(33);
                    s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
                    if (roll < (s32)e->unk10) r = 1;
                }
                if (actorB->unk3374 & 0x80) {
                    if (!(tgt->mFlagsArray[0].flags & 0x4000)) r = 1;
                }
            }
            if (!(evt->unk10 & 6)) {
                if (actorB->CBattleState_isStatusActive(18) == nullptr &&
                    actorB->CBattleState_isStatusActive(16) == nullptr &&
                    (actorB->unk64 & 4)) r = 1;
                if (r) goto fail_10;
            }
        } else {
            if (hasStatus(actorB, 0x802)) goto fail;
            if (!(evt->unk10 & 4)) {
                u32 r = 0;
                if (*(u16*)actorB->CActorParam_getActorModeFlags() & 8) r = 1;
                if (actorB->CBattleState_isStatusActive(58) != nullptr) r = 1;
                if (actorB->CBattleState_isStatusActive(50) != nullptr) r = 1;
                if (r) goto fail_1000;
            }
            u32 r = 0;                                       // r30
            if (!(evt->unk10 & 5)) {
                if (actorB->CBattleState_isStatusActive(33) != nullptr) {
                    cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(33);
                    s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
                    if (roll < (s32)e->unk10) goto fail_10;
                }
            }
            if (!(evt->unk10 & 6)) {
                if (actorB->CBattleState_isStatusActive(18) == nullptr &&
                    actorB->CBattleState_isStatusActive(16) == nullptr &&
                    (actorB->unk64 & 4)) r = 1;
                if (r) goto fail_10;
            }
        }
        evt->unk04 = 0;
        evt->unk00 = 0;
        break;
    }

    // ---- cmd 15: "break-art" handler (retail 0x141D0). ----
    case 15: {
        if (hasStatus(actorB, 0xA)) {
            if (*(u32*)((u8*)(void*)actorB->CActorParam_getBattleStats() + 0x78) & 0x08000000) goto fail;
        }
        if (actorB->unk64 & 2) {
            // mActorList3 node count (sentinel at this+0x48).
            if (mActorList3.size() == 0) goto fail;
        }
        if (actorA != nullptr) {
            cf::CActorParam_UnkStruct1* tgt = stat != nullptr ? stat : actorA->CActorParam_getBattleStats();   // r31
            if (tgt->mFlagsArray[0].flags & 4) goto fail;
            if (tgt->mFlagsArray[0].flags & 2) goto fail;
            if (hasStatus(actorB, 0x802)) goto fail;
            if (!(evt->unk30 & 0x80)) {
                if (!(evt->unk10 & 4)) {
                    u32 r = 0;                                   // r29
                    if (*(u16*)actorB->CActorParam_getStateFlags() & 8) r = 1;
                    if (actorB->CBattleState_isStatusActive(59) != nullptr) r = 1;
                    if (actorB->CBattleState_isStatusActive(50) != nullptr) r = 1;
                    if (r) goto fail_10;
                }
                u32 r = 0;                                       // r29
                if (!(evt->unk10 & 5)) {
                    if (actorB->CBattleState_isStatusActive(32) != nullptr) {
                        cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(32);
                        s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
                        if (roll < (s32)e->unk10) r = 1;
                    }
                    if (actorB->unk3374 & 0x80) {
                        if (!(tgt->mFlagsArray[0].flags & 0x4000)) r = 1;
                    }
                }
                if (!(evt->unk10 & 6)) {
                    if (actorB->CBattleState_isStatusActive(16) == nullptr && (actorB->unk64 & 4)) r = 1;
                    if (r) goto fail_10;
                }
                // Skill 154/155 power scaling of evt->+0x20.
                if (actorA->CBattleState_isStatusActive(154) != nullptr) {
                    s32 v = *(s32*)((u8*)actorA->CBattleState_findStatusEntry(154) + 0x10);
                    f32 ratio = (f32)v / 100.0f;
                    evt->unk20 = evt->unk20 * (1.0f + ratio);
                } else if (actorA->CBattleState_isStatusActive(155) != nullptr) {
                    s32 v = *(s32*)((u8*)actorA->CBattleState_findStatusEntry(155) + 0x10);
                    f32 ratio = (f32)v / 100.0f;
                    evt->unk20 = evt->unk20 / (1.0f + ratio);
                }
            }
        } else {
            if (hasStatus(actorB, 0x802)) goto fail;
            if (actorB->CBattleState_isStatusActive(50) != nullptr) goto fail;
            if (!(evt->unk30 & 0x80)) {
                if (!(evt->unk10 & 4)) {
                    u32 r = 0;
                    if (*(u16*)actorB->CActorParam_getStateFlags() & 8) r = 1;
                    if (actorB->CBattleState_isStatusActive(59) != nullptr) r = 1;
                    if (actorB->CBattleState_isStatusActive(50) != nullptr) r = 1;
                    if (r) goto fail_10;
                }
                u32 r = 0;                                       // r30
                if (!(evt->unk10 & 5)) {
                    if (actorB->CBattleState_isStatusActive(32) != nullptr) {
                        cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(32);
                        s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
                        if (roll < (s32)e->unk10) r = 1;
                    }
                }
                if (!(evt->unk10 & 6)) {
                    if (actorB->CBattleState_isStatusActive(16) == nullptr && (actorB->unk64 & 4)) r = 1;
                    if (r) goto fail_10;
                }
            }
        }
        evt->unk04 = 0;
        evt->unk00 = 0;
        break;
    }

    // ---- cmd 18: no-op (retail -> default). ----
    case 18:
        break;

    // ---- cmd 102-105: retail 0x800ECAF8.. one skill each (134/136/138/140). ----
    case 102:
        if (actorB->CBattleState_isStatusActive(134) != nullptr) {
            if (*(s32*)((u8*)actorB->CBattleState_findStatusEntry(134) + 0x10) >= 100) goto fail_10;
        }
        break;
    case 103:
        if (actorB->CBattleState_isStatusActive(136) != nullptr) {
            if (*(s32*)((u8*)actorB->CBattleState_findStatusEntry(136) + 0x10) >= 100) goto fail_10;
        }
        break;
    case 104:
        if (actorB->CBattleState_isStatusActive(138) != nullptr) {
            if (*(s32*)((u8*)actorB->CBattleState_findStatusEntry(138) + 0x10) >= 100) goto fail_10;
        }
        break;
    case 105:
        if (actorB->CBattleState_isStatusActive(140) != nullptr) {
            if (*(s32*)((u8*)actorB->CBattleState_findStatusEntry(140) + 0x10) >= 100) goto fail_10;
        }
        break;

    // ---- cmd 82: retail 0x800ECBB8. ----
    case 82:
        if ((void*)actorB->CActorParam_getStatusTable() != nullptr) {
            if (Counter_TestBit(actorB->CActorParam_getStatusTable(), 0x7B)) goto fail_10;
            if (Counter_TestBit(actorB->CActorParam_getStatusTable(), 0x66)) goto fail_10;
        }
        break;

    // ---- cmd 84: retail 0x800ECC20. ----
    case 84:
        if ((void*)actorB->CActorParam_getStatusTable() != nullptr) {
            if (Counter_TestBit(actorB->CActorParam_getStatusTable(), 0x7D)) goto fail_10;
            if (Counter_TestBit(actorB->CActorParam_getStatusTable(), 0x66)) goto fail_10;
        }
        break;

    // ---- cmds 83, 87: retail 0x800ECC88. ----
    case 83:
    case 87:
        if ((void*)actorB->CActorParam_getStatusTable() != nullptr) {
            if (Counter_TestBit(actorB->CActorParam_getStatusTable(), 0x66)) goto fail_10;
        }
        break;

    // ---- cmds 60, 61: retail 0x800ECCCC. ----
    case 60:
    case 61:
        if ((void*)actorB->CActorParam_getStatusTable() != nullptr) {
            if (Counter_TestBit(actorB->CActorParam_getStatusTable(), 0x66)) goto fail_10;
        }
        break;

    // ---- cmd 220: skill 38 roll + stat/vision updates. ----
    case 220:
        if (actorB->CBattleState_isStatusActive(38) != nullptr) {
            cf::CBattleStateEntry* e = (cf::CBattleStateEntry*)actorB->CBattleState_findStatusEntry(38);
            s32 roll = stat != nullptr ? (s32)stat->unk84[12] : ml::math::mtRand(100);
            if (roll < (s32)e->unk10) goto fail_10;
        }
        if (stat != nullptr) {
            if ((s32)stat->unk84[11] % 100 >= (s32)evt->unk10) goto fail;
            // Both arms of the sub-object type split are identical in retail
            // (0x148C0 and 0x14904); kept as two blocks to mirror the codegen.
            if (subObj != nullptr && (int)subObj->unk3C == 3) {
                if (actorA != actorB) {
                    if (stat->unk5C < actorB->CActorParam_getDamageScale()) stat->unk5C = actorB->CActorParam_getDamageScale();
                }
            } else {
                if (actorA != actorB) {
                    if (stat->unk5C < actorB->CActorParam_getDamageScale()) stat->unk5C = actorB->CActorParam_getDamageScale();
                }
            }
        } else {
            if (ml::math::mtRand(100) >= (s32)evt->unk10) goto fail_10;
        }
        if (stat != nullptr) {
            stat->mFlagsArray[0].flags |= 0x90000000;
            actorB->CBattleState_isStatusActive(252);
            actorB->CBattleState_isStatusActive(256);
        }
        break;

    // ---- cmd 223: damage span calculation (retail 0x800ECE70). ----
    case 223: {
        if (stat == nullptr) break;
        s32 span = (s32)evt->unk14 - evt->unk10 + 1;
        s32 base = evt->unk10 + ((s32)stat->unk84[11] % span);       // r29
        stat->unk60 = (f32)base;
        base *= stat->unk58 + calcBattleDamage(actorA, actorA, stat);
        stat->unk64 = (f32)base;
        break;
    }

    // ---- cmd 224: damage calculation via sub-object art levels (0x14A1C). ----
    case 224: {
        if (stat == nullptr) break;
        s32 base = subObj->getLevelValue();   // r29
        base = (s32)(0.01f * ((f32)base * actorB->CActorParam_getDamageScale()));
        stat->unk60 = (f32)base;
        base *= stat->unk58 + calcBattleDamage(actorA, actorA, stat);
        stat->unk64 = (f32)base;
        break;
    }

    // ---- cmds 213, 263: knock-back / damage multiplier calculation. ----
    case 213:
    case 263: {
        if (stat == nullptr) break;
        s16 mult = *(s16*)((u8*)a224 + 0x30);                            // r30
        // f29 = 0.01f * (f32)stat->unk84[0]   (kept live across the vfunc calls)
        f32 scaled = 0.01f * (f32)(s32)stat->unk84[0];
        // first vfunc_C: art level of sub-object +0x84 vtable[0x0C]
        s32 v1 = subObj->getRangeValue(0);       // r31
        // second vfunc_C: recompute level (retail calls it again)
        s32 v2 = subObj->getRangeValue(1);
        // scaled *= (v2 - v1)
        f32 power = scaled * (f32)(v2 - v1);
        // round-half-away-from-zero (retail: +0.5 / -0.5 doubles + fctiwz)
        f64 rnd = power > 0.0f ? 0.5 : -0.5;
        f32 rounded = (f32)(s32)(power + rnd);                          // f29
        // recompute v2 with a THIRD vfunc_C call, then store the new power.
        s32 v2b = subObj->getRangeValue(0);
        stat->unk5C = (f32)mult * (0.01f * (rounded + (f32)v2b));
        // accumulate from the damage helper.
        f32 dmg = calcBattleDamage(actorA, actorB, stat);
        f32 f31 = stat->unk58 + dmg;
        if (actorA->unk64 & 2) {
            if (actorA->unk8C_3 == 5) {
                s16 bonus = subObj->unk34;
                s32 v = (s32)(actorA->CActorParam_getArtsGauge() + (f32)bonus);
                if (v < 0) v = 0;
                else if (v > 100) v = 100;
                f31 += (f32)(50 - v) / 200.0f;
            }
        }
        if (subObj->unk48 == 263) {
            s32 count = 0;
            for (f32 x = 0.0f; x < 32.0f; x += 1.0f) {
                void* o = (void*)actorB->CBattleState_getEventEntry((int)x);
                if (*(u16*)((u8*)o + 0xC) != 0) count++;
            }
            f31 += 0.1f * (f32)count;
        }
        if (actorA->unk64 & 2) {
            s32 idx = actorA->CActorParam_getStatusCount();
            if ((s32)stat->unk84[5] % 100 < sStatusCountTable[idx]) {
                f31 += 0.25f;
                stat->mFlagsArray[0].flags |= 0x80000200;
            }
        }
        stat->unk5C *= f31;
        stat->unk5C *= -1.0f;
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
            if (actorA->field_0x74 == vobj->field_00 &&
                actorB->field_0x74 == vobj->field_04) {
                if (evt->unk2E == 0 || (evt->unk30 & 2)) {
                    if (evt->unk0C != 220 && isBattleStatusKind1(evt->unk0C)) {
                        if (*(u32*)((u8*)vobj + 0x828) == 0) {
                            *(u32*)((u8*)vobj + 0x828) = evt->unk0C;
                        } else {
                            *(u32*)((u8*)vobj + 0x82C) = evt->unk0C;
                        }
                    }
                }
            }
        }
    }
    return 1;

fail_10:
    // retail 0x14E7C
    if (stat != nullptr) stat->mFlagsArray[0].flags |= 0x80000010;
    return 0;

fail_1000:
    // retail 0x14E9C
    if (stat != nullptr) stat->mFlagsArray[0].flags |= 0x80001000;
    return 0;

fail:
    return 0;
}

void cf::CBattleManager::runBattleEvent(cf::CfObjectActor* accessor, cf::CBattleStateEntry* event, cf::CActorParam_UnkStruct1* target) {
    func_800EC918(0, accessor, event, target);
}
#pragma push
#pragma inline_max_size(10000)
#pragma inline_max_total_size(100000)

s32 cf::CBattleManager::func_800EC918(cf::CfObjectActor* pc, cf::CfObjectActor* acc, cf::CBattleStateEntry* evt, cf::CActorParam_UnkStruct1* tgt) {
    f32 f28 = 0.0f;
    void* artsData = nullptr;

    if (tgt != nullptr) {
        artsData = tgt->unk50;
    }

    // evt->unk2C = tgt->unk80
    if (tgt != nullptr) {
        evt->unk2C = tgt->unk80;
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
        if (acc->CActorParam_isBattleLocked()) {
            return 0;
        }
    }

    // ---- Guard 3: actor state disallows battle-event processing ----
    if (acc->unk3374 & 0x08000000) {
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

            evt->unk30 |= 0x10;
        }
    }

    // ---- Entry fixups ----
    if (isBattleEventKind3(evt->unk0C)) {
        if (evt->unk00 == 0 || acc->field_0x74 == evt->unk00) {
            u32 stagingId = acc->unk1528;
            if (stagingId != 0) {
                acc->CBattleState_clearStatusId(stagingId);
            }
        }
    }

    // ---- Counter-attack block ----
    if (artsData != nullptr && tgt != nullptr && pc != nullptr) {
        f28 = CBattleMan_ApplyStatusRate((u8*)pc, tgt);

        if (evt->unk2E == 0 || (evt->unk30 & 0x2)) {
            if (isBattleStatusKind1(evt->unk0C)) {
                u16 artsId = ((cf::CAttackParam*)artsData)->unk46;
                s32 level = pc->CActorParam_getActorLevel();
                s32 product = (s32)artsId * (level + 14);
                f32 fprod = (f32)(s32)product;
                acc->CActorParam_addHate(pc, 0.0f, f28 * fprod, 0.0f);

            } else if (isBattleEventKind3(evt->unk0C)) {
                u16 artsId = ((cf::CAttackParam*)artsData)->unk46;
                s32 level = pc->CActorParam_getActorLevel();
                s32 product = (s32)artsId * (level + 14);
                s32 damage = (s32)(f28 * (f32)(s32)product);
                this->broadcastBattleDamage(pc, 0, damage, 0, 1, acc->field_0x74);

            } else if (isBattleStatusKind0(evt->unk0C)) {
                if (evt->unk2E == 0) {
                    u16 artsId = ((cf::CAttackParam*)artsData)->unk46;
                    s32 level = pc->CActorParam_getActorLevel();
                    s32 product = (s32)artsId * (level + 14);
                    s32 damage = (s32)(f28 * (f32)(s32)product);
                    this->broadcastBattleDamage(pc, 0, damage, 0, 1, acc->field_0x74);
                }
            }
        }
    }

    // ---- subAccessor vfunc 0x80 ----
    {
        if (acc->CBattleState_getEventMask(evt->unk0C)) {
            return applyHitStop9(acc, evt, tgt);
        }
    }

    // ---- subAccessor vfunc 0x88 ----
    {
        if (acc->CBattleState_getStatusMask(evt->unk0C)) {
            bool resisted = false;
            s32 resistanceChance = 0x32;

            if (evt->unk0C == 0x12) {
                s32 f15E4 = acc->unk15E4;
                if (f15E4 == 1) resistanceChance = 0x14;
                if (f15E4 == 2) resistanceChance -= 0x14;
                if (f15E4 == 3) resistanceChance += 0x14;
                if (f15E4 == 4) resistanceChance += 0x32;
                if (f15E4 == 5) resistanceChance += 0x32;

                if (acc->unk3374 & 0x100) {
                    resistanceChance += 0x1E;
                }

                if (mChain.isBattleType()) resistanceChance = 0;
            }

            if (tgt != nullptr) {
                if ((s32)tgt->unk84[11] % 100 < resistanceChance) {
                    resisted = true;
                    tgt->mFlagsArray[0].flags |= 0x80000010;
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
    if (acc->CBattleState_isStatusActive(0x27)) {
        if (!(acc == pc && evt->unk0C == 0x11)) {
            if (isBattleEventKind1(evt->unk0C)) {
                cf::CBattleStateEntry* entry27 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x27);
                if (entry27 != nullptr) {
                    s32 rollVal2;
                    if (tgt != nullptr) {
                        rollVal2 = (s32)tgt->unk84[12];
                    } else {
                        rollVal2 = ml::math::mtRand(100);
                    }
                    s32 rate = entry27->unk10;
                    if (rollVal2 < rate) {
                        return applyHitStop10(acc, evt, tgt);
                    }
                }
            }
        }
    }

    // ---- Status check: 0xCE ----
    if (acc->CBattleState_isStatusActive(0xCE) && tgt != nullptr && (tgt->mFlagsArray[1].flags & 0x800) &&
        isBattleStatusKind1(evt->unk0C)) {
        cf::CBattleStateEntry* entryCE = (cf::CBattleStateEntry*)acc->CBattleState_findTopStatusEntry(0xCE);
        if ((s32)entryCE->unk10 >= artsSubGetMax(artsData)) {
            tgt->mFlagsArray[0].flags |= 0x80002000;
            return applyHitStop10(acc, evt, tgt);
        }
    }

    // ---- classifyBattleCommand result gate: categories 1-3 test the resist
    // bits, 4-9 a resist value (>= threshold forces the gate) then the bit.
    int sel = classifyBattleCommand(evt->unk0C);
    cf::CActorParam_UnkStruct3* bs = acc->CActorParam_getBattleParams();
    if (resistTest(bs, 1, sel, 150)) return 0;
    if (resistTest(bs, 0, sel, 100)) {
        if (tgt != nullptr) {
            if ((s32)tgt->unk84[10] % 100 < 50) return applyHitStop10(acc, evt, tgt);
        } else {
            if (ml::math::mtRand(100) < 50) return applyHitStop10(acc, evt, tgt);
        }
    }

    // ---- Stat multiplier: 0x75 ----
    if (pc != nullptr) {
        cf::CActorParamStatusTable* statObj = pc->CActorParam_getStatusTable();
        if (statObj != nullptr) {
            if (isBattleEventKind3(evt->unk0C)) {
                s32 stackVal;
                if (IdTable_GetSum(pc->CActorParam_getStatusTable(), 0x75, &stackVal)) {
                    f32 statMul = (f32)(s32)stackVal;
                    evt->unk20 += statMul;
                }
            }
        }
    }

    // ---- Stat multiplier: 0x7C ----
    if ((void*)acc->CActorParam_getStatusTable() != nullptr) {
        s32 stackVal2;
        if (tgt != nullptr) {
            if (isBattleStatusKind1(evt->unk0C) &&
                IdTable_GetSum(acc->CActorParam_getStatusTable(), 0x7C, &stackVal2) &&
                (s32)tgt->unk84[12] < stackVal2) {
                return applyHitStop10(acc, evt, tgt);
            }
        } else {
            if (isBattleStatusKind1(evt->unk0C) &&
                IdTable_GetSum(acc->CActorParam_getStatusTable(), 0x7C, &stackVal2) &&
                ml::math::mtRand(100) < stackVal2) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
    }

    // ---- isBattleStatusKind0 check + CCharVoiceMan_EnqueueBattleEventVoice ----
    if (isBattleStatusKind0(evt->unk0C)) {
        CCharVoiceMan_EnqueueBattleEventVoice(acc, pc, tgt);
    }

    // ================================================================
    // MAIN DISPATCH: switch (evt->unk0C - 4)
    // jumptable at lbl_eu_8052B79C; default falls to shared tail.
    // ================================================================

    switch (evt->unk0C) {

    case 17: {
        // Skill roll: status 0x22 (resist/evade gate)
        if (acc->CBattleState_isStatusActive(0x22)) {
            if (acc != pc) {  // cmplw r24,r23; beq
                cf::CBattleStateEntry* entry22 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x22);
                s32 rollVal;
                if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
                else rollVal = ml::math::mtRand(100);
                s32 rate = entry22->unk10;
                if (rollVal < rate) {
                    return applyHitStop10(acc, evt, tgt);
                }
            }
        }

        // Clear status 0x11 through the sub-acc
        if (acc->CBattleState_isStatusActive(0x11)) {
            acc->CBattleState_clearStatusId(0x11);   // lwz r12,8(r24); lwz r12,0x20(r12); bctrl
        }

        s32 initialValue = evt->unk10;
        if (initialValue != 0) break;         // bne .L_800F4000
        if (evt->unk14 != 0) break;       // bne .L_800F4000

        // Preserve the original for the follow-up, then process the primary
        // event in place.
        cf::CBattleStateEntry case17Followup = *evt;
        evt->unk10 = pc->field_0x74;

        if (tgt != nullptr && (tgt->mFlagsArray[1].flags & 1)) {  // clrlwi. 0,0,31
            evt->unk14 = 1;
        }

        s32 subResult = func_800EC918(pc, acc, evt, tgt);
        if (!subResult) {                       // beq 0x800EE0B4
            return applyHitStop10(acc, evt, tgt);
        }

        // Rebind acc's driver impl (CfObjectImpl slot 0x70) to pc's actor id.
        acc->mSubObj38->rebindHandler(pc->field_0x74);

        // If the acc's sub-identifier object == player 0 -> HUD refresh
        cf::CfObjectMove* subIdent = static_cast<cf::CfObjectMove*>(acc);
        if (subIdent == cf::CfGameManager::getPlayer(0)) {
            Selector_GetInstance()->updateFilter((unsigned int)(pc)->field_0x74);
        }

        // Second half: only when the tgt lacks bit0 of field_78
        if (tgt == nullptr || !(tgt->mFlagsArray[1].flags & 1)) {
            case17Followup.unk0C = 0x11;
            case17Followup.unk10 = acc->field_0x74;
            case17Followup.unk30 |= 0x800;

            func_800EC918(pc, pc, &case17Followup, tgt);

            // Rebind pc's driver impl to acc's actor id.
            pc->mSubObj38->rebindHandler(acc->field_0x74);

            cf::CfObjectMove* pcSubIdent = static_cast<cf::CfObjectMove*>(pc);
            if (pcSubIdent == cf::CfGameManager::getPlayer(0)) {
                Selector_GetInstance()->updateFilter((unsigned int)(acc)->field_0x74);
            }
        }
        return 1;                               // li r3,1; b .L_800F41D4
    }

    case 4: {
        if (acc->CBattleState_isStatusActive(0x15)) {
            cf::CBattleStateEntry* entry15 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x15);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
            else rollVal = ml::math::mtRand(100);
            s32 rate = entry15->unk10;
            if (rollVal < rate) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        // .L_800EE200
        evt->unk2E = evt->unk0C;      // lhz r3,0xc(r25); sth r3,0x2e(r25)
        cf::CBattleStateEntry case4Followup = *evt;
        evt->unk30 |= 2;
        case4Followup.unk0C = 5;
        func_800EC918(pc, acc, &case4Followup, tgt);
        break;                                  // b .L_800F4000
    }

    case 9: {
        if (acc->CBattleState_isStatusActive(0x1A)) {
            cf::CBattleStateEntry* entry1A = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x1A);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry1A->unk10) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 6: {
        if (acc->CBattleState_isStatusActive(0x17)) {
            cf::CBattleStateEntry* entry17 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x17);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry17->unk10) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 7: {
        if (acc->CBattleState_isStatusActive(0x18)) {
            cf::CBattleStateEntry* entry18 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x18);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry18->unk10) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 19: {
        if (acc->CBattleState_isStatusActive(0x24)) {
            cf::CBattleStateEntry* entry24 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x24);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry24->unk10) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 11: {
        if (acc->CBattleState_isStatusActive(0x1C)) {
            cf::CBattleStateEntry* entry1C = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x1C);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry1C->unk10) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 12: {
        if (acc->CBattleState_isStatusActive(0x1D)) {
            cf::CBattleStateEntry* entry1D = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x1D);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry1D->unk10) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                  // b .L_800F4000
    }

    case 147: {
        if (evt->unk20 == 0.0f) {            // fcmpu cr0, f1(0.0), f0; bne tail
            evt->unk20 = 5.0f;               // lfs f0, 80666E6C; stfs 0x20(r25)
        }
        break;                                  // b .L_800F4000
    }

    case 280: {
        u32 fmt = (*(u16*)((u8*)acc + 0x456C)) >> 4;   // lhz + srawi r3,r3,4
        u16 artsId = (u16)evt->unk10;                     // clrlwi r4, r0, 16
        CPartsChange_SubmitSpawnRequest(fmt, artsId);
        break;                                  // b .L_800F4000
    }

    case 299: {
        // bl getInstance (result unused), then lis r3, 0x400 (0x04000000)
        if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
            seedReloadTmr(evt->unk10);        // lwz r3,0x10(r25); bl seedReloadTmr
        }
        break;                                  // b .L_800F4000
    }

    case 227: {
        if (pc == nullptr) break;               // cmpwi r23,0; beq .L_800F4000

        // r15 = pc->CActorParam_getBattleStats() (stat object); r16 = flag
        void* pcStat = pc->CActorParam_getBattleStats();      // 0x800EE538
        s32 flag = 0;                           // li r16, 0

        // acc->vf324()[0] == 7 (u16)
        if (*(u16*)acc->CActorParam_getActorModeFlags() == 7) flag = 1;  // lhz + cmplwi 7

        s32 d = (s32)acc->CActorParam_getActorLevel() - (s32)pc->CActorParam_getActorLevel();
        if (d > 10) flag = 1;

        if (flag == 0 && !hasStatus(acc, 0x802) && !acc->CBattleState_isStatusActive(0x32)) {
            // power base by acc->unk15E4, plus 2.5 per arts level.
            f32 f28 = 0.0f;
            s32 state = acc->unk15E4;
            if (state == 1) f28 = 75.0f;
            else if (state == 2) f28 = 50.0f;
            else if (state == 3) f28 = 25.0f;
            else if (state == 4) f28 = 15.0f;
            else if (state == 5) f28 = 10.0f;
            else if (state == 6) f28 = 0.0f;
            void* pcArts = ((cf::CActorParam_UnkStruct1*)pcStat)->unk50;
            if (pcArts != nullptr) {
                f28 += 2.5f * (f32)artsSubGetMax(pcArts);
            }
            s32 rollVal = tgt != nullptr ? (s32)tgt->unk84[12] : ml::math::mtRand(100);
            if ((s32)f28 <= rollVal) flag = 1;
        } else {
            flag = 1;
        }

        cf::CBattleStateEntry case227Event = *evt;
        case227Event.unk0C = 0x10;
        case227Event.unk20 = (f32)(s32)evt->unk10;
        case227Event.unk10 = 3;

        if (flag) {                             // cmpwi r16,0; beq .L_800EE798
            case227Event.unk0C = 6;
            if (func_800EC918(pc, acc, &case227Event, tgt)) {
                break;
            }
            return 0;
        }

        // .L_800EE798 -- flag == 0 path
        case227Event.unk30 |= 0x2000;
        if (func_800EC918(pc, acc, &case227Event, tgt)) {
            break;
        }
        case227Event.unk0C = 6;
        if (func_800EC918(pc, acc, &case227Event, tgt)) {
            break;
        }
        return 0;                               // li r3,0; b .L_800F41D4
    }

    case 16: {
        if (hasStatus(acc, 0xA)) {       // beq .L_800EE84C
            void* accStat = acc->CActorParam_getBattleStats();   // acc->CActorParam_getBattleStats()
            if (((cf::CActorParam_UnkStruct1*)accStat)->mFlagsArray[1].flags & 0x08000000) {  // rlwinm. 0,0,4,4
                return 0;                               // li r3,0; b .L_800F41D4
            }
        }

        // acc->unk64 & 0x2 -> walk self->0x48 list; empty -> return 0
        if (acc->unk64 & 0x2) {               // rlwinm. 0,0,30,30; beq
            if (mActorList3.size() == 0) {               // reslist walk count; cmpwi 0
                return 0;                               // li r3,0; b .L_800F41D4
            }
        }

        // .L_800EE888 -- pc != nullptr main branch; r14 = tgt ? tgt : pc->CActorParam_getBattleStats()
        if (pc != nullptr) {
            cf::CActorParam_UnkStruct1* targetStats;
            if (tgt != nullptr) targetStats = (cf::CActorParam_UnkStruct1*)tgt; // mr r14, r26
            else targetStats = pc->CActorParam_getBattleStats();              // pc->CActorParam_getBattleStats()

            // Retail lays the shared `return 0` after this body.
            if (!(targetStats->mFlagsArray[0].flags & 0x4) && !(targetStats->mFlagsArray[0].flags & 0x2)) {
                if (!(evt->unk10 & 0x4)) {                // rlwinm. 0,0,29,29; bne .L_800EE950
                    // Menu gate: vf324()[0] & 0x8, status 0x3A, status 0x32
                    s32 menuFlag = 0;                       // li r15, 0
                    if (*(u16*)acc->CActorParam_getActorModeFlags() & 0x8) menuFlag = 1;  // rlwinm. 0,0,28,28
                    if (acc->CBattleState_isStatusActive(0x3A)) menuFlag = 1;
                    if (acc->CBattleState_isStatusActive(0x32)) menuFlag = 1;
                    if (menuFlag) {                         // cmpwi r15,0; beq .L_800EE950
                        return applyHitStop9(acc, evt, targetStats);
                    }
                }

                // .L_800EE950 -- roll gate (runs even when field_10 & 0x4)
                s32 rollFlag = 0;                           // li r15, 0
                if (!(evt->unk10 & 0x5)) {                // andi. r0, r0, 0x5; bne .L_800EE9C8
                    if (acc->CBattleState_isStatusActive(0x21)) {
                        cf::CBattleStateEntry* entry21 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x21);
                        s32 rollVal;
                        if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
                        else rollVal = ml::math::mtRand(100);
                        if (rollVal < entry21->unk10) rollFlag = 1;
                    }
                    if ((acc->unk3374 & 0x80) &&    // rlwinm. 0,0,24,24; beq
                        !(targetStats->mFlagsArray[0].flags & 0x4000)) {  // rlwinm. 0,0,17,17; bne
                        rollFlag = 1;
                    }
                }
                if (!(evt->unk10 & 0x6)) {                // rlwinm. 0,0,29,30; bne .L_800EEA2C
                    if (!acc->CBattleState_isStatusActive(0x12) &&
                        !acc->CBattleState_isStatusActive(0x10)) {
                        if (acc->unk64 & 0x4) rollFlag = 1;  // rlwinm. 0,0,29,29
                    }
                }
                if (rollFlag) {                             // cmpwi r15,0; beq .L_800EEA2C
                    return applyHitStop10(acc, evt, targetStats);
                }

                // .L_800EEA2C -- pc skills 0x9C (multiply) / 0x9D (divide)
                if (pc->CBattleState_isStatusActive(0x9C)) {
                    cf::CBattleStateEntry* entry9C = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x9C);
                    evt->unk20 *= 1.0f + (f32)(s32)(entry9C->unk10) / 100.0f;
                } else if (pc->CBattleState_isStatusActive(0x9D)) {
                    cf::CBattleStateEntry* entry9D = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x9D);
                    evt->unk20 /= 1.0f + (f32)(s32)(entry9D->unk10) / 100.0f;
                }
            } else {
                return 0;
            }
        } else {
            // .L_800EEAE4 -- pc == nullptr branch
            if (!(evt->unk10 & 0x4)) {                // rlwinm. 0,0,29,29; bne .L_800EEB68
                s32 menuFlag = 0;                       // li r14, 0
                if (*(u16*)acc->CActorParam_getActorModeFlags() & 0x8) menuFlag = 1;
                if (acc->CBattleState_isStatusActive(0x3A)) menuFlag = 1;
                if (acc->CBattleState_isStatusActive(0x32)) menuFlag = 1;
                if (menuFlag) {                         // cmpwi r14,0; beq .L_800EEB68
                    return applyHitStop9(acc, evt, tgt);
                }
            }

            // .L_800EEB68 -- roll gate (no 0x3374 check here)
            s32 rollFlag = 0;                           // li r15, 0
            if (!(evt->unk10 & 0x5)) {                // andi. r0, r0, 0x5; bne .L_800EEBC4
                if (acc->CBattleState_isStatusActive(0x21)) {
                    cf::CBattleStateEntry* entry21 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x21);
                    s32 rollVal;
                    if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
                    else rollVal = ml::math::mtRand(100);
                    if (rollVal < entry21->unk10) rollFlag = 1;
                }
            }
            if (!(evt->unk10 & 0x6)) {                // rlwinm. 0,0,29,30; bne .L_800EEC28
                if (!acc->CBattleState_isStatusActive(0x12) &&
                    !acc->CBattleState_isStatusActive(0x10)) {
                    if (acc->unk64 & 0x4) rollFlag = 1;
                }
            }
            if (rollFlag) {                             // cmpwi r15,0; beq .L_800EEC28
                return applyHitStop10(acc, evt, tgt);
            }
        }

        // .L_800EEC28 -- clear event head, fall to shared tail
        evt->unk04 = 0;                               // li r0,0; stw 0x4(r25)
        evt->unk00 = 0;                               // stw r0, 0x0(r25)
        break;                                          // b .L_800F4000
    }

    case 15: {
        if (hasStatus(acc, 0xA)) {       // beq .L_800EEC94
            void* accStat = acc->CActorParam_getBattleStats();
            if (((cf::CActorParam_UnkStruct1*)accStat)->mFlagsArray[1].flags & 0x08000000) {
                return 0;                               // li r3,0; b .L_800F41D4
            }
        }

        if (acc->unk64 & 0x2) {               // rlwinm. 0,0,30,30; beq .L_800EECD0
            if (mActorList3.size() == 0) {               // reslist walk count; cmpwi 0
                return 0;                               // li r3,0; b .L_800F41D4
            }
        }

        // .L_800EECD0 -- pc != nullptr main branch
        if (pc != nullptr) {
            cf::CActorParam_UnkStruct1* targetStats;
            if (tgt != nullptr) targetStats = (cf::CActorParam_UnkStruct1*)tgt; // mr r14, r26
            else targetStats = pc->CActorParam_getBattleStats();              // pc->CActorParam_getBattleStats()

            if (!(targetStats->mFlagsArray[0].flags & 0x4) && !(targetStats->mFlagsArray[0].flags & 0x2)) {
                // field_30 & 0x80 -> skip everything, clear + tail (.L_800EF0A4)
                if (!(evt->unk30 & 0x80)) {               // rlwinm. 0,0,24,24; bne .L_800EF0A4
                    if (!(evt->unk10 & 0x4)) {            // rlwinm. 0,0,29,29; bne .L_800EEDA4
                        // Menu gate: vf320()[0] & 0x8, status 0x3B, status 0x32
                        s32 menuFlag = 0;                   // li r15, 0
                        if (*(u16*)acc->CActorParam_getStateFlags() & 0x8) menuFlag = 1;  // rlwinm. 0,0,28,28
                        if (acc->CBattleState_isStatusActive(0x3B)) menuFlag = 1;
                        if (acc->CBattleState_isStatusActive(0x32)) menuFlag = 1;
                        if (menuFlag) {                     // cmpwi r15,0; beq .L_800EEDA4
                            return applyHitStop9(acc, evt, targetStats);
                        }
                    }

                    // .L_800EEDA4 -- roll gate (runs even when field_10 & 0x4)
                    s32 rollFlag = 0;                       // li r15, 0
                    if (!(evt->unk10 & 0x5)) {            // andi. r0, r0, 0x5; bne .L_800EEE1C
                        if (acc->CBattleState_isStatusActive(0x20)) {
                            cf::CBattleStateEntry* entry20 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x20);
                            s32 rollVal;
                            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
                            else rollVal = ml::math::mtRand(100);
                            if (rollVal < entry20->unk10) rollFlag = 1;
                        }
                        if ((acc->unk3374 & 0x80) &&      // .L_800EEE00
                            !(targetStats->mFlagsArray[0].flags & 0x4000)) {
                            rollFlag = 1;
                        }
                    }
                    if (!(evt->unk10 & 0x6)) {            // rlwinm. 0,0,29,30; bne .L_800EEE7C
                        if (!acc->CBattleState_isStatusActive(0x10)) {
                            if (acc->unk64 & 0x4) rollFlag = 1;
                        }
                    }
                    if (rollFlag) {                         // cmpwi r15,0; beq .L_800EEE7C
                        targetStats->mFlagsArray[0].flags |= 0x80000010;  // oris 0x8000; ori 0x10
                        return applyHitStop10(acc, evt, tgt);
                    }

                    // .L_800EEE7C -- pc skills 0x9A (multiply) / 0x9B (divide)
                    if (pc->CBattleState_isStatusActive(0x9A)) {
                        cf::CBattleStateEntry* entry9A = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x9A);
                        evt->unk20 *= 1.0f + (f32)(s32)(entry9A->unk10) / 100.0f;
                    } else if (pc->CBattleState_isStatusActive(0x9B)) {
                        cf::CBattleStateEntry* entry9B = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x9B);
                        evt->unk20 /= 1.0f + (f32)(s32)(entry9B->unk10) / 100.0f;
                    }
                }
            } else {
                return 0;                               // .L_800EEF2C: li r3,0
            }
        } else {
            // .L_800EEF34 -- pc == nullptr branch
            if (!acc->CBattleState_isStatusActive(0x32)) {
                if (!(evt->unk30 & 0x80)) {               // rlwinm. 0,0,24,24; bne .L_800EF0A4
                    if (!(evt->unk10 & 0x4)) {            // rlwinm. 0,0,29,29; bne .L_800EEFD8
                        s32 menuFlag = 0;                   // li r14, 0
                        if (*(u16*)acc->CActorParam_getStateFlags() & 0x8) menuFlag = 1;
                        if (acc->CBattleState_isStatusActive(0x3B)) menuFlag = 1;
                        if (acc->CBattleState_isStatusActive(0x32)) menuFlag = 1;
                        if (menuFlag) {                     // cmpwi r14,0; beq .L_800EEFD8
                            return applyHitStop9(acc, evt, tgt);
                        }
                    }

                    // .L_800EEFD8 -- roll gate (no 0x3374 check)
                    s32 rollFlag = 0;                       // li r15, 0
                    if (!(evt->unk10 & 0x5)) {            // andi. r0, r0, 0x5; bne .L_800EF034
                        if (acc->CBattleState_isStatusActive(0x20)) {
                            cf::CBattleStateEntry* entry20 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x20);
                            s32 rollVal;
                            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];
                            else rollVal = ml::math::mtRand(100);
                            if (rollVal < entry20->unk10) rollFlag = 1;
                        }
                    }
                    if (!(evt->unk10 & 0x6)) {            // rlwinm. 0,0,29,30; bne .L_800EF0A4
                        if (!acc->CBattleState_isStatusActive(0x10)) {
                            if (acc->unk64 & 0x4) rollFlag = 1;
                        }
                    }
                    if (rollFlag) {                         // cmpwi r15,0; beq .L_800EF0A4
                        if (tgt != nullptr) {            // cmpwi r26,0; beq .L_800EF084
                            tgt->mFlagsArray[0].flags |= 0x80000010;  // oris 0x8000; ori 0x10; stw
                        }
                        return applyHitStop10(acc, evt, tgt);
                    }
                }
            } else {
                return 0;                               // .L_800EF09C: li r3,0
            }
        }

        // .L_800EF0A4 -- clear event head, fall to shared tail
        evt->unk04 = 0;                               // li r0,0; stw 0x4(r25)
        evt->unk00 = 0;                               // stw r0, 0x0(r25)
        break;                                          // b .L_800F4000
    }

    case 102: {
        if (acc->CBattleState_isStatusActive(0x86)) {
            cf::CBattleStateEntry* entry86 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x86);
            if (entry86->unk10 >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        // .L_800EF0F8 -- field_10 = (s32)((f64)field_10 * round(sum)/100)
        if (evt->unk08 != 0x8000 && tgt != nullptr) {  // cmplwi 0x8000; beq / cmpwi r26; beq
            f32 sum = tgt->unk5C + tgt->unk60;  // fadds f1, f2, f1
            s32 roundVal;
            if (sum < 0.0f) {
                roundVal = 0;
            } else if (tgt->mFlagsArray[0].flags & 0x80) {
                roundVal = 0;                               // li r0, 0
            } else {
                roundVal = (s32)((f64)sum + (sum > 0.0f ? 0.5 : -0.5));
            }
            evt->unk10 = (s32)((f32)(s32)evt->unk10 *
                                 ((f32)(s32)roundVal / 100.0f));  // fsubs+fdivs+fmuls+fctiwz
        }

        // .L_800EF1A4 -- pc skill 0x85: field_10 += field_10/100 * entry
        if (pc != nullptr && pc->CBattleState_isStatusActive(0x85)) {
            cf::CBattleStateEntry* entry85 = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x85);
            s32 entryVal = entry85->unk10;
            evt->unk10 = (s32)(((f32)(s32)evt->unk10 / 100.0f) *
                                 (f32)(s32)entryVal + (f32)(s32)evt->unk10);  // fmadds + fctiwz
        }
        break;                                          // b .L_800F4000
    }

    case 103: {
        if (acc->CBattleState_isStatusActive(0x88)) {
            cf::CBattleStateEntry* entry88 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x88);
            if (entry88->unk10 >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->unk08 != 0x8000 && tgt != nullptr) {
            f32 sum = tgt->unk5C + tgt->unk60;
            s32 roundVal;
            if (sum < 0.0f) {
                roundVal = 0;
            } else if (tgt->mFlagsArray[0].flags & 0x80) {
                roundVal = 0;
            } else {
                roundVal = (s32)((f64)sum + (sum > 0.0f ? 0.5 : -0.5));
            }
            evt->unk10 = (s32)((f32)(s32)evt->unk10 *
                                 ((f32)(s32)roundVal / 100.0f));  // fsubs+fdivs+fmuls+fctiwz
        }

        if (pc != nullptr && pc->CBattleState_isStatusActive(0x87)) {
            cf::CBattleStateEntry* entry87 = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x87);
            s32 entryVal = entry87->unk10;
            evt->unk10 = (s32)(((f32)(s32)evt->unk10 / 100.0f) *
                                 (f32)(s32)entryVal + (f32)(s32)evt->unk10);
        }
        if (pc != nullptr && pc->CActorParam_getStatusTable() != nullptr) {
            s32 bonus;
            if (IdTable_GetSum(pc->CActorParam_getStatusTable(), 0x80, &bonus)) {
                evt->unk20 += (f32)bonus;
            }
        }
        break;                                          // b .L_800F4000
    }

    case 104: {
        if (acc->CBattleState_isStatusActive(0x8A)) {
            cf::CBattleStateEntry* entry8A = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x8A);
            if (entry8A->unk10 >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->unk08 != 0x8000 && tgt != nullptr) {
            f32 sum = tgt->unk5C + tgt->unk60;
            s32 roundVal;
            if (sum < 0.0f) {
                roundVal = 0;
            } else if (tgt->mFlagsArray[0].flags & 0x80) {
                roundVal = 0;
            } else {
                roundVal = (s32)((f64)sum + (sum > 0.0f ? 0.5 : -0.5));
            }
            evt->unk10 = (s32)((f32)(s32)evt->unk10 *
                                 ((f32)(s32)roundVal / 100.0f));  // fsubs+fdivs+fmuls+fctiwz
        }

        if (pc != nullptr && pc->CBattleState_isStatusActive(0x89)) {
            cf::CBattleStateEntry* entry89 = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x89);
            s32 entryVal = entry89->unk10;
            evt->unk10 = (s32)(((f32)(s32)evt->unk10 / 100.0f) *
                                 (f32)(s32)entryVal + (f32)(s32)evt->unk10);
        }
        if (pc != nullptr && pc->CActorParam_getStatusTable() != nullptr) {
            s32 bonus;
            if (IdTable_GetSum(pc->CActorParam_getStatusTable(), 0x7F, &bonus)) {
                evt->unk20 += (f32)bonus;
            }
        }
        break;                                          // b .L_800F4000
    }

    case 105: {
        if (acc->CBattleState_isStatusActive(0x8C)) {
            cf::CBattleStateEntry* entry8C = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x8C);
            if (entry8C->unk10 >= 0x64) {
                return applyHitStop10(acc, evt, tgt);
            }
        }

        if (evt->unk08 != 0x8000 && tgt != nullptr) {
            f32 sum = tgt->unk5C + tgt->unk60;
            s32 roundVal;
            if (sum < 0.0f) {
                roundVal = 0;
            } else if (tgt->mFlagsArray[0].flags & 0x80) {
                roundVal = 0;
            } else {
                roundVal = (s32)((f64)sum + (sum > 0.0f ? 0.5 : -0.5));
            }
            evt->unk10 = (s32)((f32)(s32)evt->unk10 *
                                 ((f32)(s32)roundVal / 100.0f));  // fsubs+fdivs+fmuls+fctiwz
        }

        if (pc != nullptr && pc->CBattleState_isStatusActive(0x8B)) {
            cf::CBattleStateEntry* entry8B = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x8B);
            s32 entryVal = entry8B->unk10;
            evt->unk10 = (s32)(((f32)(s32)evt->unk10 / 100.0f) *
                                 (f32)(s32)entryVal + (f32)(s32)evt->unk10);
        }
        if (pc != nullptr && pc->CActorParam_getStatusTable() != nullptr) {
            s32 bonus;
            if (IdTable_GetSum(pc->CActorParam_getStatusTable(), 0x81, &bonus)) {
                evt->unk20 += (f32)bonus;
            }
        }
        break;                                          // b .L_800F4000
    }

    case 106: {
        if (pc != nullptr && pc->CBattleState_isStatusActive(0x4E)) {
            cf::CBattleStateEntry* entry4E = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x4E);
            s32 entryVal = entry4E->unk10;
            evt->unk10 = (s32)(((f32)(s32)evt->unk10 / 100.0f) *
                                 (f32)(s32)entryVal + (f32)(s32)evt->unk10);  // fmadds + fctiwz
        }
        break;                                          // b .L_800F4000
    }

    case 51: {
        if (artsData != nullptr) {                    // cmpwi r16,0; beq .L_800EF880
            // lbz 0x6f; subi 1; lha 0x4a; mullw; add; mulli 10; sth 0x14
            evt->unk14 = ((cf::CAttackParam*)artsData)->getLevelValue() * 10;
        } else {
            // .L_800EF880: acc->CActorParam_getDamageScale() float scale -> field_14
            //   f1 = vf12C(acc); (f32)(s32)field_10 / 100.0f * f1; fctiwz
            evt->unk14 = (s16)((f32)(s32)evt->unk10 / 100.0f *
                                 acc->CActorParam_getDamageScale());
        }
        break;                                      // b .L_800F4000
    }

    case 206: {
        if (evt->unk10 != 0) break;               // bne .L_800F4000
        if (artsData != nullptr) {                  // beq .L_800F4000
            evt->unk10 = artsSubGetMax(artsData);          // stw r3, 0x10(r25)
        }
        break;                                      // b .L_800F4000
    }

    case 54: {
        if (artsData != nullptr) {                  // beq .L_800F4000
            // subi r3, r3, 1; lha r0, 0x14(r25); extsh; add; sth
            evt->unk14 += (s16)(artsSubGetMax(artsData) - 1);
        }
        break;                                      // b .L_800F4000
    }

    case 82: {
        if (acc->CActorParam_getStatusTable() != nullptr) {  // beq .L_800F4000
            if (Counter_TestBit(acc->CActorParam_getStatusTable(), 0x7B)) {
                return applyHitStop10(acc, evt, tgt);
            }
            if (Counter_TestBit(acc->CActorParam_getStatusTable(), 0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 84: {
        if (acc->CActorParam_getStatusTable() != nullptr) {  // beq .L_800F4000
            if (Counter_TestBit(acc->CActorParam_getStatusTable(), 0x7D)) {
                return applyHitStop10(acc, evt, tgt);
            }
            if (Counter_TestBit(acc->CActorParam_getStatusTable(), 0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 83:
    case 87: {
        if (acc->CActorParam_getStatusTable() != nullptr) {  // beq .L_800F4000
            if (Counter_TestBit(acc->CActorParam_getStatusTable(), 0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 60:

    case 61: {
        if (acc->CActorParam_getStatusTable() != nullptr) {  // beq .L_800F4000
            if (Counter_TestBit(acc->CActorParam_getStatusTable(), 0x66)) {
                return applyHitStop10(acc, evt, tgt);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 197: {
        if (acc != nullptr &&                  // cmpwi r24,0; beq tail
            acc->CActorParam_isBattleLocked() == 0) {        // bne tail
            f32 factor = 100.0f * CBattleMan_ApplyStatusRate((u8*)pc, tgt);  // fmuls f4, f0(100), f1
            // fctiwz((f64)(s32)field * factor) for each field
            evt->unk10 = (s32)((f32)(s32)evt->unk10 * factor);  // stw
            evt->unk14 = (s16)((f32)(s32)evt->unk14 * factor);  // sth
            evt->unk16 = (s16)((f32)(s32)evt->unk16 * factor);  // sth
        }
        break;                                      // b .L_800F4000
    }

    case 198: {
        f32 factor = 100.0f * CBattleMan_ApplyStatusRate((u8*)pc, tgt);
        evt->unk10 = (s32)((f32)(s32)evt->unk10 * factor);
        evt->unk14 = (s16)((f32)(s32)evt->unk14 * factor);
        evt->unk16 = (s16)((f32)(s32)evt->unk16 * factor);
        break;                                      // b .L_800F4000
    }

    case 212: {
        if (evt->unk10 != 0) {                    // beq .L_800EFD60
            // field_10 != 0 path (0x800EFC60..0x800EFD5C)
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x80000000, 0);  // lis r4,0x8000
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                // ((cf::CActorParam*)actorAcc)->CActorParam_findGaugeEntry(acc->3F10) -> hit result (or 0)
                void* res = ((cf::CActorParam*)actorAcc)->CActorParam_findGaugeEntry(acc->field_0x74);
                if (res != nullptr) {               // beq .L_800EFD38
                    // Apply the percentage independently to each vector component.
                    *(f32*)((u8*)res + 0x10) *=
                        1.0f - (f32)(s32)evt->unk10 / 100.0f;
                    *(f32*)((u8*)res + 0x00) *=
                        1.0f - (f32)(s32)evt->unk10 / 100.0f;
                    *(f32*)((u8*)res + 0x04) *=
                        1.0f - (f32)(s32)evt->unk10 / 100.0f;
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
        if (acc->CActorParam_isBattleLocked() != 0) break;   // bne .L_800F4000
        if (acc->CBattleState_isStatusActive(0x120)) break;  // bne .L_800F4000

        s32 dmgBase = evt->unk10;                     // lwz r17, 0x10(r25)
        if (evt->unk08 == 0x8000) {               // cmplwi r0,0x8000; bne .L_800EFDE4
            // calcBattleDamage(pc, acc, tgt); r17 = (s32)((f32)(s32)field_10 * f1)
            dmgBase = (s32)((f32)dmgBase * calcBattleDamage(pc, acc, tgt));
        }

        f32 f28 = CBattleMan_ApplyStatusRate((u8*)pc, tgt);        // .L_800EFDE4: fmr f28, f1
        if (pc != nullptr) {                        // cmpwi r23,0; beq .L_800EFE98
            u32 accObjId = acc->field_0x74;         // lwz r14, 0x3f10(r24)
            f32 prod;
            if (artsData != nullptr) {              // beq .L_800EFE44
                // lhz r15, 0x46(r16); pc->CActorParam_getActorLevel(); addi +0xe; mullw
                u16 artsId = ((cf::CAttackParam*)artsData)->unk46;
                s32 level = pc->CActorParam_getActorLevel();
                prod = f28 * (f32)(s32)((s32)artsId * (level + 14));
            } else {
                prod = 0.0f;                        // .L_800EFE44
            }
            s32 broadcastArg6 = (s32)prod;                     // fctiwz; lwz 0x854(r1)
            // r5 = (s32)(1.25f * (f32)(s32)r17 * f28)
            s32 broadcastArg5 = (s32)(1.25f * (f32)(s32)dmgBase * f28);
            // broadcastBattleDamage(self, pc, r5, r6, 0, 1, acc->3F10)
            this->broadcastBattleDamage(pc, broadcastArg5, broadcastArg6, 0, 1, accObjId);
        }

        // .L_800EFE98: acc->CfObjectActor_takeDamageValue((f32)(s32)r17, tgt->mFlagsArray[0].flags)
        {
            acc->CfObjectActor_takeDamageValue((f32)(s32)dmgBase, tgt->mFlagsArray[0].flags);  // lwz r4, 0x74(r26)
        }
        break;                                      // b .L_800F4000
    }

    case 214: {
        if (acc->CActorParam_isBattleLocked() != 0) {        // beq .L_800F4000 (body runs when != 0)
            // r4 = acc != 0 ? acc + 0x3E9C : acc(0); bindIndexedEffect(0x4C, r4)
            void* obj = static_cast<cf::CfObjectMove*>(acc);
            bindIndexedEffect(0x4C, obj);

            s32 scaleInt = (s32)acc->CActorParam_getDamageScale();  // fctiwz; lwz 0x85c(r1)
            acc->CActorParam_resetActorState(0);            // ecVfAC(acc, 0)

            BtlDmg_SetDamageType(3);                       // li r3,3; bl
            BtlDmg_SetDamageDir(0);                       // li r3,0; bl
            BtlDmg_NotifyDamage((void*)(uintptr_t)acc->field_0x74, (u32)scaleInt);  // lwz 3f10; mr r4,r14; bl
        }
        break;                                      // b .L_800F4000
    }

    case 215: {
        if (acc->CActorParam_isBattleLocked() != 0) break;   // bne .L_800F4000

        evt->unk2E = evt->unk0C;          // lhz + sth 0x2e
        cf::CBattleStateEntry case215Event = *evt;
        evt->unk30 |= 2;

        for (s32 i = 0; i < 0x20; i++) {            // li r14,0; cmpwi r14,0x20; blt
            cf::CBattleStateEntry* evt2 = (cf::CBattleStateEntry*)acc->CBattleState_getEventEntry(i);  // slot 0x5C
            // prevEventType classifier 0 AND (field_08 & 0x7000) == 0
            if (isBattleEventKind3(evt2->unk2E) == 0 &&
                (evt2->unk08 & 0x7000) == 0) {   // rlwinm 17-19
                acc->CBattleState_applyEventEntry(evt2);   // slot 0x24
            }
        }

        case215Event.unk0C = 0x27;                    // li r3,0x27; sth 0x770(r1)
        case215Event.unk10 = 0x64;                     // li r0,0x64; stw 0x774(r1)
        func_800EC918(pc, acc, &case215Event, tgt);
        break;                                      // b .L_800F4000
    }

    case 216: {
        if (acc->CActorParam_isBattleLocked() != 0) break;   // bne .L_800F4000

        s32 f10 = evt->unk10;                     // lwz r4, 0x10(r25)
        if (f10 == -1) {                            // cmpwi r4,-1; bne .L_800F019C
            // Start at a random slot and wrap through all 32 signed indices.
            s32 start = rand() % 32;
            for (s32 i = 0; i < 0x20; i++) {        // cmpwi r14,0x20; blt
                cf::CBattleStateEntry* evt2 = (cf::CBattleStateEntry*)acc->CBattleState_fetchStatusEntry((start + i) % 32);
                if (evt2->unk0C != 0 &&
                    (evt2->unk2E == 0 ||
                     isBattleEventKind3(evt2->unk2E) == 0) &&
                    (evt2->unk08 & 0x7000) == 0) {
                    acc->CBattleState_applyEventEntry(evt2);   // slot 0x24
                    if (evt->unk14 != 0) {        // lha 0x14; beq tail
                        // pc->CActorParam_addArtsGauge((f32)(s32)field_14 * (vf15C(pc)/100))
                        f32 f = pc->CActorParam_getArtsScale() / 100.0f;
                        pc->CActorParam_addArtsGauge((f32)(s32)evt->unk14 * f);
                    }
                    break;   // retail: b .L_800F4000 (success exits the case)
                }
            }
        } else if (f10 == 0) {                     // cmpwi r4,0; bne .L_800F0274
            for (s32 i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* evt2 = (cf::CBattleStateEntry*)acc->CBattleState_fetchStatusEntry(i);
                if (evt2->unk0C != 0 &&
                    (evt2->unk2E == 0 ||
                     isBattleEventKind3(evt2->unk2E) == 0) &&
                    (evt2->unk08 & 0x7000) == 0) {
                    if (evt->unk14 != 0) {        // lha 0x14; beq .L_800F024C
                        f32 f = pc->CActorParam_getArtsScale() / 100.0f;
                        pc->CActorParam_addArtsGauge((f32)(s32)evt->unk14 * f);
                    }
                    acc->CBattleState_applyEventEntry(evt2);   // slot 0x24
                }
            }
        } else {
            // .L_800F0274: ((cf::CBattleState*)sub)->CBattleState_clearStatusId(field_10) -- clear that status id
            acc->CBattleState_clearStatusId((u32)f10);  // slot 0x20
            if (evt->unk14 != 0) {                // lha 0x14; beq tail
                f32 f = pc->CActorParam_getArtsScale() / 100.0f;
                pc->CActorParam_addArtsGauge((f32)(s32)evt->unk14 * f);
            }
        }
        break;                                      // b .L_800F4000
    }

    case 217: {
        if (acc->CActorParam_isBattleLocked() != 0) break;   // bne .L_800F4000
        acc->CBattleState_clearStatusId(0x111);              // slot 0x20, li r4,0x111
        acc->CBattleState_clearStatusId(0x112);
        acc->CBattleState_clearStatusId(0x113);
        acc->CBattleState_clearStatusId(0x114);
        acc->CBattleState_clearStatusId(0x115);
        break;                                      // b .L_800F4000
    }

    case 218: {
        cf::CfObjectActor* hateOwner = MapFx_ResolveOwner(findObjectById(evt->unk00));  // bl 800B708C; bl 8016FE34
        f32 f28 = CBattleMan_ApplyStatusRate((u8*)pc, tgt);        // fmr f28, f1
        s32 level = pc->CActorParam_getActorLevel();             // addi r4, r3, 0xe
        s32 product = evt->unk10 * (level + 14);  // mullw
        // acc->CActorParam_addHate(r14, 0.0f, f28 * (f32)(s32)product, 0.0f)
        acc->CActorParam_addHate(hateOwner, 0.0f, f28 * (f32)(s32)product, 0.0f);
        break;                                      // b .L_800F4000
    }

    case 219: {
        cf::CfObjectActor* hateOwner = MapFx_ResolveOwner(findObjectById(evt->unk00));
        s32 level = pc->CActorParam_getActorLevel();
        // r17 = field_10 * 100 + (level - 1) * 120   (mulli 0x64 / mulli 0x78)
        s32 hateBase = evt->unk10 * 100 + (level - 1) * 120;

        f32 f28 = CBattleMan_ApplyStatusRate((u8*)pc, tgt);        // fmr f28, f1
        if (pc != nullptr) {                        // cmpwi r23,0; beq .L_800F051C
            if (pc->CActorParam_getStatusTable() != nullptr) {    // beq .L_800F051C
                s32 sv;
                // IdTable_GetSum(pc->CActorParam_getStatusTable(), 0x67, &sv) -> f28 += sv/100
                if (IdTable_GetSum(pc->CActorParam_getStatusTable(), 0x67, &sv)) {
                    f28 += (f32)(s32)sv / 100.0f;
                }
                // .L_800F04B0: 0x68 bonus only when acc->3E9C ecVf4C() != pc->3F10
                if (IdTable_GetSum(pc->CActorParam_getStatusTable(), 0x68, &sv)) {
                    u32 pcId = pc->field_0x74;
                    if ((u32)(acc)->CObjectParam_getSelfObjectId() != pcId) {
                        f28 += (f32)(s32)sv / 100.0f;
                    }
                }
            }
            // .L_800F051C: status 0xEE on pc -> +0.25
            if (pc->CBattleState_isStatusActive(0xEE)) {
                f28 += 0.25f;                      // lfs 80666E1C; fadds
            }
        }

        // .L_800F0538: r15 = (s32)((f32)(s32)r17 * f28)
        s32 hateTotal = (s32)((f32)(s32)hateBase * f28);

        if (pc->CBattleState_isStatusActive(0xED)) {
            // .L_800F0570: status 0xED path -- AOE via filtered actor list
            f32 f28b = (artsData != nullptr) ? ((cf::CAttackParam*)artsData)->unk60
                                             : 0.0f;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(0x100, 0);  // li r4,0x100; li r5,0

            ml::CVec3* idObj = pc->CfObject_getPosVector();   // slot 0xAC

            // filterInRange(list, f28b, idObj, 8)
            holder.get()->filterInRange(idObj, 8, f28b);

            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                // ((cf::CActorParam*)actorAcc)->CActorParam_addHate(pc, 0.0f, 0.0f, (f32)(s32)r15)
                ((cf::CfObjectActor*)actorAcc)->CActorParam_addHate(pc, 0.0f, 0.0f, (f32)(s32)hateTotal);
            }
        } else {
            // .L_800F0644: acc->CActorParam_addHate(r14, 0.0f, 0.0f, (f32)(s32)r15)
            acc->CActorParam_addHate(hateOwner, 0.0f, 0.0f, (f32)(s32)hateTotal);
        }

        // .L_800F0678: pc->CActorParam_setTensionPoints(0.0f)
        pc->CActorParam_setTensionPoints(0.0f);
        break;                                      // b .L_800F4000
    }

    case 220: {
        // Skill roll: status 0x26
        if (acc->CBattleState_isStatusActive(0x26)) {
            cf::CBattleStateEntry* entry26 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x26);
            s32 rollVal;
            if (tgt != nullptr) rollVal = (s32)tgt->unk84[12];  // cmpwi r26,0
            else rollVal = ml::math::mtRand(100);
            if (rollVal < entry26->unk10) {  // cmpw; bge skip
                return applyHitStop10(acc, evt, tgt);
            }
        }

        // .L_800F06F4: tgt != 0 path
        if (tgt != nullptr) {
            // r5 = field_B0; 0x51EB851F fixed-point -> (s32)(field_B0 % 100)
            if ((s32)tgt->unk84[11] % 100 >= (s32)evt->unk10) {  // cmpw; blt .L_800F0734
                return 0;                           // li r3,0; b .L_800F41D4
            }
            // .L_800F0734
            if (artsData != nullptr && (int)((cf::CAttackParam*)artsData)->unk3C == 3) {
                if (pc != acc) {               // cmplw r23,r24; beq .L_800F0780
                    // vf11C(acc, -vf12C(acc))
                    acc->CActorParam_addHp(-acc->CActorParam_getDamageScale());
                } else {
                    acc->CActorParam_setHp(0.0f);  // lfs 0.0; slot 0x118
                }
            } else {
                // .L_800F079C
                if (pc != acc) {               // beq .L_800F07E4
                    if (evt->unk30 & 0x20000) {   // rlwinm 0,14,14; beq .L_800F084C
                        // acc->CfObjectActor_takeDamageValue(-vf12C(acc), 0x90000000)
                        acc->CfObjectActor_takeDamageValue(-acc->CActorParam_getDamageScale(), 0x90000000);
                    }
                } else {
                    acc->CActorParam_setHp(0.0f);
                }
            }
        } else {
            // .L_800F0800: tgt == 0 path -- plain rand(100) gate
            if (ml::math::mtRand(100) >= evt->unk10) {
                return 0;                           // li r3,0; b .L_800F41D4
            }
            // .L_800F081C: acc->CfObjectActor_takeDamageValue(-vf128(acc), 0x90000000)
            acc->CfObjectActor_takeDamageValue(-acc->CActorParam_getHp(), 0x90000000);
        }

        // .L_800F084C: status 0x33 clear
        if (acc->CBattleState_isStatusActive(0x33)) {
            acc->CBattleState_clearStatusId(0x33);           // slot 0x20
        }
        if (tgt != nullptr) {
            tgt->mFlagsArray[0].flags |= 0x90000000;         // oris r0,r0,0x9000; stw 0x74
            acc->CBattleState_isStatusActive(0xFC);  // results unused
            acc->CBattleState_isStatusActive(0x100);
        }
        // .L_800F08A4: when acc == pc, flag 0x04000000 + event bit 0x800
        if (acc == pc) {                       // cmplw r24,r23; bne tail
            acc->unk3374 |= 0x04000000;     // oris 0x400
            evt->unk30 |= 0x800;                  // ori 0x800
        }
        break;                                      // b .L_800F4000
    }

    case 221: {
        if (pc == nullptr) break;                   // beq .L_800F4000

        // f28 = tgt->unk58 + calcBattleDamage(pc, acc, tgt)
        f32 f28 = tgt->unk58 + calcBattleDamage(pc, acc, tgt);

        // r17 = (s32)((f32)(s32)field_10 * vf12C(pc) / 100)
        s32 pcAddedHp = (s32)((f32)(s32)evt->unk10 * pc->CActorParam_getDamageScale() / 100.0f);
        // r14 = (s32)((f32)(s32)field_14 * vf12C(pc) / 100)  (vf12C called again)
        s32 pcSubHp = (s32)((f32)(s32)evt->unk14 * pc->CActorParam_getDamageScale() / 100.0f);
        // retail 0x800F097C: r17 is re-scaled by f28 (fmuls f0, f0, f28; fctiwz)
        pcAddedHp = (s32)((f32)(s32)pcAddedHp * f28);

        acc->CActorParam_addHp((f32)(s32)pcAddedHp);   // slot 0x11C on acc
        pc->CActorParam_addHp((f32)(s32)(-pcSubHp));      // neg r0,r14 on pc

        f32 dmg = CBattleMan_ApplyStatusRate((u8*)pc, tgt);        // fmr f28, f1 (overwrites f28)
        if (pc != nullptr) {                        // cmpwi r23,0; beq tail
            u32 accObjId = acc->field_0x74;        // lwz r14, 0x3f10(r24)
            f32 prod;
            if (artsData != nullptr) {              // beq .L_800F0A40
                u16 artsId = ((cf::CAttackParam*)artsData)->unk46;  // lhz r15, 0x46(r16)
                s32 level = pc->CActorParam_getActorLevel();
                prod = dmg * (f32)(s32)((s32)artsId * (level + 14));
            } else {
                prod = 0.0f;                        // .L_800F0A40
            }
            s32 broadcastArg6 = (s32)prod;                     // fctiwz; lwz 0x854(r1)
            s32 broadcastArg5 = (s32)(1.25f * (f32)(s32)pcAddedHp * dmg);
            this->broadcastBattleDamage(pc, broadcastArg5, broadcastArg6, 0, 1, accObjId);
        }
        break;                                      // b .L_800F4000
    }

    case 282: {
        if (pc == nullptr) break;                   // beq .L_800F4000
        acc->CActorParam_addArtsGauge((f32)(s32)evt->unk10);  // slot 0x154
        break;                                      // b .L_800F4000
    }

    case 222: {
        // fmuls f1, f2(field_14), f1(vf12C); fdivs /100; fneg
        acc->CActorParam_addHp(-((f32)(s32)evt->unk14 * acc->CActorParam_getDamageScale() / 100.0f));
        acc->CActorParam_addArtsGauge((f32)(s32)evt->unk10);
        break;                                      // b .L_800F4000
    }

    case 269: {
        acc->CActorParam_addHp(-((f32)(s32)evt->unk14 * acc->CActorParam_getHp() / 100.0f));
        acc->CActorParam_addArtsGauge((f32)(s32)evt->unk10);
        break;                                      // b .L_800F4000
    }

    case 223: {
        if (pc != nullptr && tgt != nullptr) {   // beq .L_800F0CD0
            if (evt->unk08 == 0x8000) {           // cmplwi r0,0x8000; bne .L_800F0C98
                // r14 = field_10 + rand() % (field_14 - field_10 + 1)
                s32 eventHp = evt->unk10 + (rand() % (evt->unk14 - evt->unk10 + 1));
                acc->CActorParam_addHp((f32)(s32)(-eventHp));  // neg r0,r14
                f32 f = calcBattleDamage(pc, pc, tgt);
                eventHp = (s32)((f32)(s32)eventHp * f);    // fctiwz
                pc->CActorParam_addHp((f32)(s32)eventHp);
            } else {
                // .L_800F0C98: vf11C(pc, field_64); vf11C(acc, -field_60)
                pc->CActorParam_addHp(tgt->unk64);   // lfs f1, 0x64(r26)
                acc->CActorParam_addHp(-tgt->unk60);  // fneg f1, f0
            }
        } else {
            // .L_800F0CD0 (pc==0 or tgt==0): rand range + field_58 add
            s32 eventHp = evt->unk10 + (rand() % (evt->unk14 - evt->unk10 + 1));
            acc->CActorParam_addHp((f32)(s32)(-eventHp));
            f32 f = calcBattleDamage(pc, pc, tgt);
            // r14 = (s32)((f32)(s32)r14 * (tgt->unk58 + f))
            eventHp = (s32)((f32)(s32)eventHp * (tgt->unk58 + f));
            pc->CActorParam_addHp((f32)(s32)eventHp);
        }
        break;                                      // b .L_800F4000
    }

    case 224: {
        if (pc != nullptr && tgt != nullptr) {   // beq .L_800F0DCC
            pc->CActorParam_addHp(tgt->unk64);
            acc->CActorParam_addHp(-tgt->unk60);
        } else {
            // .L_800F0DCC: r14 = (s32)(0.01f * (f32)(s32)field_10 * vf12C(acc))
            s32 eventHp = evt->unk10;
            eventHp = (s32)(0.01f * ((f32)eventHp * acc->CActorParam_getDamageScale()));
            acc->CActorParam_addHp((f32)(s32)(-eventHp));
            f32 f = calcBattleDamage(pc, pc, tgt);
            eventHp = (s32)((f32)(s32)eventHp * (tgt->unk58 + f));
            pc->CActorParam_addHp((f32)(s32)eventHp);
        }
        break;                                      // b .L_800F4000
    }

    case 225: {
        if (tgt != nullptr) {                    // beq .L_800F4000
            // f1 = 0.01f * field_5C * (f32)(s32)field_10
            f32 v = 0.01f * (tgt->unk5C * (f32)(s32)evt->unk10);
            // fcmpo vs 0.0; fadd +/-0.5 (f64); fctiwz -- round to nearest
            s32 eventHp = (s32)((f64)v + ((v > 0.0f) ? 0.5 : -0.5));
            f32 f = calcBattleDamage(pc, pc, tgt);
            s32 scaledHp = (s32)((f32)(s32)eventHp * f);
            pc->CActorParam_addHp((f32)(s32)scaledHp);
        }
        break;                                      // b .L_800F4000
    }

    case 226: {
        if (pc == nullptr) break;                   // beq .L_800F4000
        if (acc == pc) break;                  // cmplw r24,r23; beq tail
        s32 gaugeAmt;
        if (tgt != nullptr) {                    // cmpwi r26,0; beq .L_800F0F90
            // divw remainder: r14 = field_10 + (field_B0 % (field_14-field_10+1))
            gaugeAmt = evt->unk10 +
                  ((s32)tgt->unk84[11] % (evt->unk14 - evt->unk10 + 1));
        } else {
            gaugeAmt = evt->unk10 + (rand() % (evt->unk14 - evt->unk10 + 1));
        }
        // .L_800F0FB4
        acc->CActorParam_addArtsGauge((f32)(s32)(-gaugeAmt));  // neg r0,r14; slot 0x154
        pc->CActorParam_addArtsGauge((f32)(s32)gaugeAmt);
        break;                                      // b .L_800F4000
    }

    case 234: {
        evt->unk2E = evt->unk0C;          // sth r4, 0x2e(r25)  (r4 = eventType)
        evt->unk30 |= 2;                          // ori r0,r0,2; stw 0x30(r25)
        void* res = acc->CActorParam_getArtsSet();       // slot 0x27C
        *(u16*)res = 1;                             // li r0,1; sth r0, 0x0(r3)
        break;                                      // b .L_800F4000
    }

    case 235: {
        if (acc->CBattleState_isStatusActive(0xEB)) {
            acc->CBattleState_clearStatusId(0xEB);           // slot 0x20
            return 0;                               // li r3,0; b .L_800F41D4
        }
        // .L_800F1070
        evt->unk2E = evt->unk0C;          // lhz + sth 0x2e
        cf::CBattleStateEntry case235Event = *evt;
        evt->unk30 |= 2;
        case235Event.unk0C = 0x32;                    // li r8,0x32; sth 0x73c(r1)
        case235Event.unk10 = 0;                        // li r0,0; stw 0x740(r1)
        func_800EC918(pc, acc, &case235Event, tgt);
        break;                                      // b .L_800F4000
    }

    case 237: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case237Event = *evt;
        evt->unk30 |= 2;

        case237Event.unk0C = 0x58;                 // sth r0(0x58), +0x0C
        func_800EC918(pc, acc, &case237Event, tgt);

        case237Event.unk0C = 0x95;                 // li r3,0x95
        case237Event.unk10 = 0x78;                  // li r0,0x78
        func_800EC918(pc, acc, &case237Event, tgt);

        case237Event.unk0C = 0x3C;                 // li r3,0x3C
        case237Event.unk10 = 0x19;                  // li r0,0x19
        func_800EC918(pc, acc, &case237Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 238: {
        if (pc == nullptr) {
            break; // cmpwi r23,0; beq .L_800F4000
        }
        evt->unk2E = evt->unk0C;

        // case238PlayerEvent (stack 0x6C8): plain copy; field_30 keeps the pre-|2 value.
        cf::CBattleStateEntry case238PlayerEvent = *evt;
        evt->unk30 |= 2;
        cf::CBattleStateEntry case238ActorEvent = *evt;

        // case238ActorEvent (stack 0x694): copy with field_30 |= 2, eventType 0x11,
        // field_10 = pc->field_3F10.
        case238ActorEvent.unk0C = 0x11;                    // li r14,0x11
        case238ActorEvent.unk10 = pc->field_0x74;
        if (!func_800EC918(pc, acc, &case238ActorEvent, tgt)) {
            return 0; // cmpwi r3,0; beq -> li r3,0; b .L_800F41D4
        }

        // Rebind acc's driver impl to pc's actor id
        // (retail has no null check here).
        acc->mSubObj38->rebindHandler(pc->field_0x74);
        acc->mSubObj38->rebindHandler(pc->field_0x74);   // retail calls it twice

        // eventType 0xEE recursion with pc=0 and acc=pc (!).
        case238PlayerEvent.unk0C = 0xEE;                    // li r0,0xEE
        func_800EC918(0, pc, &case238PlayerEvent, tgt);

        // eventType 0x11 recursion with field_10 = acc->field_0x74,
        // field_30 |= 0x800; acc=pc again.
        case238PlayerEvent.unk0C = 0x11;                    // sth r14, +0x0C
        case238PlayerEvent.unk10 = acc->field_0x74;
        case238PlayerEvent.unk30 |= 0x800;                   // ori r0,r0,0x800
        func_800EC918(pc, pc, &case238PlayerEvent, tgt);
        return 1; // li r3,1; b .L_800F41D4
    }

    case 253: {
        evt->unk2E = evt->unk0C;
        s16 savedField16 = evt->unk16;         // lha r14, 0x16(r25)
        cf::CBattleStateEntry case253Event = *evt;
        evt->unk30 |= 2;
        case253Event.unk0C = 0x44;                 // li r0,0x44
        func_800EC918(pc, acc, &case253Event, tgt);

        // eventType 0x6F with field_10 = pcStat->+0x30 (s16) * 2
        case253Event.unk0C = 0x6F;                 // li r0,0x6F
        {
            void* pcStat = pc->CActorParam_getBattleParams();
            case253Event.unk10 = (s32)((cf::CActorParam_UnkStruct3*)pcStat)->field_30 * 2; // lha+slwi
        }
        func_800EC918(pc, acc, &case253Event, tgt);

        // eventType 0x97 with field_10=0x14, field_14=2,
        // field_16=original field_16, field_24=1.0f
        case253Event.unk0C = 0x97;                 // li r3,0x97
        case253Event.unk10 = 0x14;                  // li r6,0x14
        case253Event.unk14 = 2;                     // li r0,0x2
        case253Event.unk16 = savedField16;          // sth r14, +0x16
        case253Event.unk24 = 1.0f;                 // stfs f0(1.0f), +0x24
        func_800EC918(pc, acc, &case253Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 243: {
        // Single enum-list holder reused by all three passes (retail r1+0x58);
        // constructed before the arts reads, destroyed once at the end.
        CfEnumListHolder holder;
        f32 f28 = artsData != nullptr ? ((cf::CAttackParam*)artsData)->unk60 : 0.0f;
        u32 artsId = artsData != nullptr ? ((cf::CAttackParam*)artsData)->unk46 : 0;

        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case243Event = *evt;
        evt->unk30 |= 2;
        case243Event.unk0C = 0x58;                 // li r0,0x58

        {

            // Pass 1 (0x800F14B4-0x800F15C0): filter (0x20, 0x800) then
            // filterInRange(list, f28, pc->subIdent->vfAC(), 0);
            // apply event 0x58 to every listed actor via recursion.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(0x20, 0x800);

                ml::CVec3* idObj = pc->CfObject_getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 0, f28);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    func_800EC918(pc, (cf::CfObjectActor*)actorAcc, &case243Event, tgt);
                }
            }

            // Pass 2 (0x800F15C4-0x800F1610): same list, subAcc->vf20(0x0B) on
            // every actor except the acc itself.
            {
                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    if (actorAcc == acc) continue; // cmplw r3,r24; beq
                    actorAcc->CBattleState_clearStatusId(0x0B);
                }
            }

            // Damage factor: f29 = CBattleMan_ApplyStatusRate((u8*)pc, tgt).
            f32 f29 = CBattleMan_ApplyStatusRate((u8*)pc, tgt);

            // Pass 3 (0x800F1624-0x800F1714): refilter (0x100, 0) then
            // filterInRange(list, f28, pc->subIdent->vfAC(), 8);
            // apply scaled arts damage to each listed actor.
            {
                cf::CfObjEnumList* list = holder.get();
                list->startEnumObjects(0x100, 0);

                ml::CVec3* idObj = pc->CfObject_getPosVector();

                list = holder.get();
                list->filterInRange(idObj, 8, f28);

                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actorAcc = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
                    if (actorAcc == acc) continue; // cmplw r3,r24; beq .L_800F1700

                    // skip actors whose subIdent->vf4C() == pc->field_3F10
                    {
                        u32 pcId = pc->field_0x74;
                        if ((u32)((cf::CfObjectActor*)actorAcc)->CObjectParam_getSelfObjectId() == pcId) continue; // beq .L_800F1700

                        // level = pc->vf108(); product = artsId * (level + 14)
                        s32 product = artsId * (pc->CActorParam_getActorLevel() + 14);   // mullw r0,r14,r0
                        actorAcc->CActorParam_addHate(pc, 0.0f, f29 * (f32)product, 0.0f);       // slot 0x2C4
                    }
                }
            }
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 254: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case254Event = *evt;
        evt->unk30 |= 2;
        case254Event.unk0C = 0x28;                 // li r0,0x28
        func_800EC918(pc, acc, &case254Event, tgt);

        case254Event.unk0C = 0x29;                 // li r0,0x29
        func_800EC918(pc, acc, &case254Event, tgt);

        case254Event.unk0C = 0xC6;                 // li r3,0xC6
        case254Event.unk10 = 2;                     // li r6,0x2
        case254Event.unk14 = 0;                     // li r0,0x0
        case254Event.unk24 = 1.0f;                 // stfs f0, +0x24
        func_800EC918(pc, acc, &case254Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 244: {
        if (pc == nullptr) {
            break; // cmpwi r23,0; beq .L_800F4000
        }
        evt->unk2E = evt->unk0C;

        cf::CBattleStateEntry case244PlayerEvent = *evt;

        evt->unk30 |= 2;

        cf::CBattleStateEntry case244ActorEvent = *evt;

        case244ActorEvent.unk0C = 0x11;                    // li r14,0x11
        case244ActorEvent.unk10 = pc->field_0x74;
        if (!func_800EC918(pc, acc, &case244ActorEvent, tgt)) {
            return 0; // li r3,0; b .L_800F41D4
        }

        // Rebind acc's driver impl to pc's actor id
        acc->mSubObj38->rebindHandler(pc->field_0x74);

        // eventType 0x60 recursion with pc=0, acc=pc.
        case244PlayerEvent.unk0C = 0x60;                    // li r3,0x60
        case244PlayerEvent.unk10 = 0x19;                     // li r0,0x19
        func_800EC918(0, pc, &case244PlayerEvent, tgt);

        // eventType 0xF4 recursion with pc=0, acc=pc.
        case244PlayerEvent.unk0C = 0xF4;                    // li r0,0xF4
        func_800EC918(0, pc, &case244PlayerEvent, tgt);

        // eventType 0x11 recursion: field_10 = acc->field_0x74,
        // field_30 |= 0x800, acc=pc.
        case244PlayerEvent.unk0C = 0x11;                    // sth r14, +0x0C
        case244PlayerEvent.unk10 = acc->field_0x74;
        case244PlayerEvent.unk30 |= 0x800;                   // ori r0,r0,0x800
        func_800EC918(pc, pc, &case244PlayerEvent, tgt);
        return 1; // li r3,1; b .L_800F41D4
    }

    case 239: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case239Event = *evt;
        evt->unk30 |= 2;
        case239Event.unk0C = 0x2D;                 // li r0,0x2D
        func_800EC918(pc, acc, &case239Event, tgt);

        case239Event.unk0C = 0xCA;                 // li r0,0xCA
        case239Event.unk10 = 0;                     // li r14,0x0
        func_800EC918(pc, acc, &case239Event, tgt);

        case239Event.unk0C = 0xCD;                 // li r0,0xCD
        case239Event.unk10 = 0;
        func_800EC918(pc, acc, &case239Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 240: {
        // Status 0xF1 gate: if the actor has this status, reject the event.
        if (acc->CBattleState_isStatusActive(0xF1)) {
            return 0; // li r3,0; b .L_800F41D4
        }

        // amount = 0x23 / ((0x64 - stat[0x83]) / 100.0f), single precision
        s32 amount = 0x23;                       // li r14,0x23
        if (acc->CActorParam_getStatusTable() != nullptr) {
            s32 sv;
            if (IdTable_GetSum(acc->CActorParam_getStatusTable(), 0x83, &sv)) {
                amount /= (f32)(0x64 - sv) / 100.0f;   // subfic + fdivs + fctiwz
            }
        }

        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case240Event = *evt;
        evt->unk30 |= 2;
        case240Event.unk0C = 0x94;                 // li r8,0x94
        case240Event.unk10 = amount;                // stw r14, +0x10
        case240Event.unk14 = 0xF0;                  // li r0,0xF0
        case240Event.unk24 = 1.0f;                 // stfs f0, +0x24
        func_800EC918(pc, acc, &case240Event, tgt);

        case240Event.unk0C = 0x34;                 // li r3,0x34
        case240Event.unk10 = 0;                     // li r14,0x0
        case240Event.unk14 = 3;                     // li r0,0x3
        case240Event.unk24 = 1.0f;
        func_800EC918(pc, acc, &case240Event, tgt);

        case240Event.unk0C = 0x2E;                 // li r0,0x2E
        case240Event.unk10 = 0;
        func_800EC918(pc, acc, &case240Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 241: {
        // amount = 0x0F / ((0x64 - stat[0x83]) / 100.0f), single precision
        evt->unk2E = evt->unk0C;
        s32 amount = 0x0F;                       // li r14,0x0F
        cf::CBattleStateEntry case241Event = *evt;
        evt->unk30 |= 2;
        if (acc->CActorParam_getStatusTable() != nullptr) {
            s32 sv;
            if (IdTable_GetSum(acc->CActorParam_getStatusTable(), 0x83, &sv)) {
                amount /= (f32)(0x64 - sv) / 100.0f;
            }
        }

        case241Event.unk0C = 0x94;                 // li r3,0x94
        case241Event.unk10 = amount;
        case241Event.unk14 = 0xF1;                  // li r0,0xF1
        case241Event.unk24 = 1.0f;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.unk0C = 0x34;                 // li r3,0x34
        case241Event.unk10 = 0;
        case241Event.unk14 = 3;                     // li r0,0x3
        case241Event.unk24 = 1.0f;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.unk0C = 0x2E;                 // li r0,0x2E
        case241Event.unk10 = 0;
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.unk0C = 0xCB;                 // li r0,0xCB
        func_800EC918(pc, acc, &case241Event, tgt);

        case241Event.unk0C = 0xCC;                 // li r0,0xCC
        func_800EC918(pc, acc, &case241Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 242: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case242Event = *evt;
        evt->unk30 |= 2;
        case242Event.unk0C = 0xD4;                 // li r0,0xD4
        func_800EC918(pc, acc, &case242Event, tgt);

        case242Event.unk0C = 0xC7;                 // li r3,0xC7
        case242Event.unk10 = 0;                     // li r0,0x0
        func_800EC918(pc, acc, &case242Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 246: {
        // rnd = mtRand(evt->unk14, evt->unk10)  [lha +0x14 / lwz +0x10]
        s32 rnd = ml::math::mtRand(evt->unk14, evt->unk10);

        // acc->vf154((f32)(-rnd));  pc->vf154((f32)rnd);
        {
            acc->CActorParam_addArtsGauge((f32)(-rnd));
        }
        {
            pc->CActorParam_addArtsGauge((f32)rnd);
        }

        // cap: if (pc->vf158() > 99.0f) pc->vf150(99.0f);
        {
            if (pc->CActorParam_getArtsGauge() > 99.0f) {
                pc->CActorParam_setTensionPoints(99.0f);
            }
        }

        evt->unk2E = evt->unk0C;
        evt->unk20 = (f32)rnd;                 // stfs f0, 0x20(r25)
        cf::CBattleStateEntry case246Event = *evt;
        evt->unk30 |= 2;
        case246Event.unk0C = 0xC3;                 // li r0,0xC3
        case246Event.unk10 = 0;                     // li r14,0x0
        func_800EC918(pc, acc, &case246Event, tgt);

        case246Event.unk0C = 0x120;                // li r0,0x120
        case246Event.unk10 = 0;
        func_800EC918(pc, acc, &case246Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 247: {
        evt->unk10 = 0;                        // li r0,0; stw r0, 0x10(r25)
        break; // b .L_800F4000 (shared tail)
    }

    case 274: {
        if (acc->CBattleState_isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case274Event = *evt;
        evt->unk30 |= 2;
        case274Event.unk0C = 0x58;                 // li r8,0x58
        case274Event.unk10 = 0x19;                  // li r0,0x19
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.unk0C = 0x02;                 // li r3,0x2
        case274Event.unk10 = 0x32;                  // li r0,0x32
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.unk0C = 0x3B;                 // li r0,0x3B
        case274Event.unk10 = 0;                     // li r14,0x0
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.unk0C = 0x3A;                 // li r0,0x3A
        case274Event.unk10 = 0;
        func_800EC918(pc, acc, &case274Event, tgt);

        case274Event.unk0C = 0x15;                 // li r3,0x15
        case274Event.unk10 = 0x64;                  // li r0,0x64
        func_800EC918(pc, acc, &case274Event, tgt);

        // acc->vf150(0.0f)
        {
            acc->CActorParam_setTensionPoints(0.0f);
        }

        // Target the actor owning the accessory/unit id; if unavailable,
        // pick a random actor from the party list.
        {
            void* obj = findObjectById((int)(acc)->CObjectParam_getSelfObjectId());
            cf::CfObjectActor* acc = MapFx_ResolveOwner(obj);
            if (acc != nullptr) {
                if (acc->CActorParam_isBattleLocked() == 0) {
                    evt->unk10 = acc->field_0x74;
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
                void* item = holder.get()->getObjectAt(idx);
                evt->unk10 = *(u32*)((u8*)item + 0x74);
            }
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 273: {
        if (acc->CBattleState_isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        evt->unk2E = evt->unk0C;
        evt->unk30 |= 2;

        // level = acc->vf108(); pick a count from level bands.
        {
            s32 level = acc->CActorParam_getActorLevel();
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
                s32 randomValue = rand();
                count = randomValue % 3;
                count += 2;
            }

            if (count != 0) {
                // if (acc->CActorParam_getActorType() == 5) --count;
                {
                    if ((s32)acc->CActorParam_getActorType() == 5) {
                        count--;
                    }
                }

                Bdat_GetTable_AA34();
                void* file = getFP__FPCc((const char*)((u8*)acc + 0x3F14));
                // The BDAT columns are 16-bit growth values, read back as
                // the high half of the stored cell word.
                BdatValue str, agi, eth;
                str.w = getBdatStringColumnValue(file, "Lv_up_str", acc->unk8C_3);
                agi.w = getBdatStringColumnValue(file, "Lv_up_agi", acc->unk8C_3);
                eth.w = getBdatStringColumnValue(file, "Lv_up_eth", acc->unk8C_3);

                evt->unk10 = count;
                evt->unk14 = count * str.h;
                evt->unk16 = count * agi.h;
                evt->unk18 = count * eth.h;
            }
        }

        // acc->vf150(0.0f)
        {
            acc->CActorParam_setTensionPoints(0.0f);
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 275: {
        if (acc->CBattleState_isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case275Event = *evt;
        evt->unk30 |= 2;
        case275Event.unk0C = 0x34;                 // li r9,0x34
        case275Event.unk10 = 0;                     // li r8,0x0
        case275Event.unk14 = 4;                     // li r0,0x4
        case275Event.unk24 = 2.0f;                 // stfs f0(2.0f), +0x24
        func_800EC918(pc, acc, &case275Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 276: {
        if (acc->CBattleState_isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        break; // beq .L_800F4000 (shared tail)
    }

    case 277: {
        if (acc->CBattleState_isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        evt->unk2E = evt->unk0C;
        evt->unk30 |= 2;
        break; // b .L_800F4000 (shared tail)
    }

    case 278: {
        if (acc->CBattleState_isStatusActive(0x117)) {
            return 0; // li r3,0; b .L_800F41D4
        }
        break; // beq .L_800F4000 (shared tail)
    }

    case 236: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case236Event = *evt;
        evt->unk30 |= 2;
        case236Event.unk0C = 0x44;
        case236Event.unk30 |= 0x800;
        func_800EC918(pc, acc, &case236Event, tgt);

        case236Event.unk0C = 0x45;
        func_800EC918(pc, acc, &case236Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 281: {
        unk194.addClamped(evt->unk10);
        break; // b .L_800F4000 (shared tail)
    }

    case 255: {
        return 1; // li r3,1; b .L_800F41D4
    }

    case 193: {
        evt->unk20 = 5.0f;                    // stfs f0(5.0f), 0x20(r25)
        break; // b .L_800F4000 (shared tail)
    }

    case 153: {
        // acc->vf154((f32)evt->unk10)
        {
            acc->CActorParam_addArtsGauge((f32)evt->unk10);
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 257: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case257Event = *evt;
        evt->unk30 |= 2;
        case257Event.unk0C = 0xD4;                 // li r8,0xD4
        case257Event.unk10 = 0;                     // li r0,0x0
        func_800EC918(pc, acc, &case257Event, tgt);

        case257Event.unk0C = 0x62;                 // li r3,0x62
        case257Event.unk10 = 0x64;                  // li r0,0x64
        func_800EC918(pc, acc, &case257Event, tgt);
        break; // b .L_800F4000 (shared tail)
    }

    case 258: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case258Event = *evt;
        evt->unk30 |= 2;
        case258Event.unk0C = 0x02;                 // li r0,0x2
        func_800EC918(pc, acc, &case258Event, tgt);

        // sweep slots 0..31: purge events that are not class-0x45C00 and
        // whose field_08 lacks the 0x1C00 bits.
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* r = (cf::CBattleStateEntry*)acc->CBattleState_getEventEntry((u32)i);

            if (isBattleEventKind3(r->unk2E)) continue; // bne
            if (r->unk08 & 0x1C00) continue;       // rlwinm 17-19

            acc->CBattleState_applyEventEntry((cf::CBattleStateEntry*)r);
        }
        break; // b .L_800F4000 (shared tail)
    }

    case 259: {
        if (pc != nullptr && pc->unk1528 != 0) {   // lwz r0, 0x1530(r23); beq .L_800F29CC
            cf::CBattleStateEntry case259Event = *evt;                        // (no prevEventType, no |2)
            case259Event.unk0C = 0x0F;                 // li r8,0x0F
            case259Event.unk10 = 0x03;                  // li r0,0x3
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
                void* result = ((cf::CActorParam*)actor)->CActorParam_findGaugeEntry(acc->field_0x74);
                if (result != nullptr) {
                    // Each vector component is evaluated independently in the original.
                    ((cf::CfObjectActor*)actor)->CActorParam_addHate(pc, *(f32*)((u8*)result + 0x10) * ((f32)(s32)evt->unk10 / 100.0f), *(f32*)((u8*)result + 0x00) * ((f32)(s32)evt->unk10 / 100.0f), *(f32*)((u8*)result + 0x04) * ((f32)(s32)evt->unk10 / 100.0f));
                    *(f32*)((u8*)result + 0x10) *=
                        1.0f - ((f32)(s32)evt->unk10 / 100.0f);
                    *(f32*)((u8*)result + 0x00) *=
                        1.0f - ((f32)(s32)evt->unk10 / 100.0f);
                    *(f32*)((u8*)result + 0x04) *=
                        1.0f - ((f32)(s32)evt->unk10 / 100.0f);
                }
            }
        }
        break;                                         // b .L_800F4000
    }

    case 284: {
        if (acc->unk1528 != 0) {               // lwz r4,0x1530 ; beq tail
            cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(acc->unk1528);
            s32 prevType = entry->unk2E; // lhz r15, 0x2e
            if (prevType != 0) {
                for (s32 i = 0; i < 0x68; i++) {      // cmpwi 0x68
                    cf::CBattleStateEntry* item = (cf::CBattleStateEntry*)acc->CBattleState_getEntryByIndex(i);
                    if (item->unk2E == prevType) {
                        if (item->unk20 > 0.0f) {   // fcmpo vs 0.0
                            item->unk20 += evt->unk20;
                            if (item->unk0C == 0x11) {  // cmplwi 0x11
                                cf::CfObjectActor* actor = MapFx_ResolveOwner(
                                    findObjectById(item->unk10));
                                if (actor != nullptr &&
                                    actor->CBattleState_isStatusActive(0x11)) {
                                    cf::CBattleStateEntry* entry2 = (cf::CBattleStateEntry*)actor->CBattleState_findStatusEntry(0x11);
                                    if (entry2 != nullptr) {
                                        entry2->unk20 += evt->unk20;
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                if (entry->unk20 > 0.0f) {
                    entry->unk20 += evt->unk20;
                }
            }
            // actor-list walker, filter (0x20, 0x800)
            CfEnumListHolder actorList;
            actorList.get()->startEnumObjects(0x20, 0x800);
            for (u32 i = 0; i < actorList.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* actor = MapFx_ResolveOwner(actorList.get()->getObjectAt(i));
                if (actor != nullptr && actor != acc) {   // cmplw r3,r24 ; beq
                    for (s32 j = 0; j < 0x20; j++) {  // vfunc 0x58 list
                        if (prevType == ((cf::CBattleStateEntry*)actor->CBattleState_fetchStatusEntry(j))->unk2E) {
                            ((cf::CBattleStateEntry*)actor->CBattleState_fetchStatusEntry(j))->unk20 += evt->unk20;
                        }
                    }
                    for (s32 j = 0; j < 0x20; j++) {  // vfunc 0x60 list
                        if (prevType == ((cf::CBattleStateEntry*)actor->CBattleState_getStatusEntry(j))->unk2E) {
                            ((cf::CBattleStateEntry*)actor->CBattleState_getStatusEntry(j))->unk20 += evt->unk20;
                        }
                    }
                }
            }
        }
        break;                                         // b .L_800F4000
    }

    case 285: {
        acc->CActorParam_accumulateTension((u32)evt->unk10);
        break;                                         // b .L_800F4000
    }

    case 249: {
        evt->unk2E = evt->unk0C;      // sth r4, 0x2e(r25)
        cf::CBattleStateEntry case249Event = *evt;
        evt->unk30 |= 2;
        if (pc == acc) {                   // cmplw r23,r24 ; bne .L_800F2E58
            const s32 eventTypes[5] = { 0x58, 0x59, 0x5A, 0x5B, 0x5C };
            case249Event.unk0C = eventTypes[ml::math::mtRand(5)];
            func_800EC918(pc, acc, &case249Event, tgt);
        }
        // .L_800F2E58
        case249Event.unk0C = 0xBF;
        case249Event.unk10 = 0;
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
        s32 f15F0 = acc->unk15F0;              // lwz r0,0x15f0(r24)
        if ((f15F0 != 2 && f15F0 != 0) || lbl_eu_80573EEC.mCount >= 4) {
            i = 3;                                     // .L_800F2F00
        }
        if ((s32)(acc->CActorParam_getActorLevel() - pc->CActorParam_getActorLevel()) > 10) i = 5;   // subf; cmpwi 0xa
        for (; i < 6; i++) {                           // mtctr(6-i) ; bdnz
            roll -= weights[i];                        // subf. r16,r0,r16
            if (roll < 0) { chosen = i; break; }       // bge next ; mr r15,r17
        }
        s32 clearedValue = 0;
        u32 inheritedFlag = 0x10000;
    reselect:                                          // .L_800F2FAC
        s32 selectedArts = 0;                                   // selected arts id
        s32 chainResult = -1;                                  // selected chain result
        s32 chainLevel = 0;                                   // selected chain level
        switch (chosen) {
        case 0: chainLevel = 3; selectedArts = 0; break;               // .L_800F2FEC
        case 1: chainLevel = 2; selectedArts = 1; break;               // .L_800F2FF8
        case 2: chainLevel = 1; selectedArts = 2; break;               // .L_800F3004
        case 3: {                                      // .L_800F3010 arts radar
            if (pc != nullptr) {
                cf::CActorParamStatusTable* statObj = pc->CActorParam_getStatusTable();
                if (statObj != nullptr) {
                    statObj = pc->CActorParam_getStatusTable();      // retail calls vf290 twice
                    if (Counter_TestBit(statObj, 0x78)) {
                        for (s32 n = 1; n <= 8; n++) { // li r16,1 ; ble 8
                            cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry((u16)n);
                            obj->runPartyArtsFlow((u32)acc->CActorParam_getSpentCurrency() >> 1, 0, acc->CActorParam_getActorLevel(), 0, 1, 0);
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
                cf::CActorParamStatusTable* statObj = pc->CActorParam_getStatusTable();
                if (statObj != nullptr) {
                    statObj = pc->CActorParam_getStatusTable();
                    if (Counter_TestBit(statObj, 0x79)) {
                        for (s32 n = 1; n <= 8; n++) {
                            cf::CtrlObjectParamEntry* obj = CtrlObjectParam_GetCharEntry((u16)n);
                            obj->runPartyArtsFlow(0, (u32)acc->CActorParam_getSecondCurrency() >> 1, acc->CActorParam_getActorLevel(), 0, 1, 0);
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
            case260ActorEvent.unk0C = clearedValue;              // sth r30(0), 0x2f8
            case260ActorEvent.unk10 = clearedValue;               // stw r30(0), 0x2fc
            case260ActorEvent.unk20 = 0.0f;                       // stfs f29(0.0), 0x30c
            case260ActorEvent.unk08 = inheritedFlag;              // stw r31(0x10000), 0x2f4
            case260ActorEvent.unk30 |= 0x500;                     // stw r6(evt->30|0x500), 0x31c
            cf::CBattleStateEntry case260PlayerEvent = case260ActorEvent;
            case260PlayerEvent.unk30 |= 0x4;
            getCfObjectPc(static_cast<cf::CfObjectMove*>(pc));
            switch (rand() % 4) {                      // bl rand ; %4 idiom
            case 0: {                                  // .L_800F32A0 knockback
                s32 k = (s32)(0.5f * pc->CActorParam_getDamageScale());  // f30 = 0.5 (80666DE8)
                acc->CActorParam_addHp((f32)-k);            // neg r0,r15
                k = (s32)((f32)k * calcBattleDamage(pc, pc, tgt));
                pc->CActorParam_addHp((f32)k);
                chainResult = 3; selectedArts = 8;
                break;
            }
            case 1: {                                  // .L_800F334C
                case260ActorEvent.unk0C = 0x52;                  // r17 = 0x52
                case260ActorEvent.unk10 = 10;                     // r18 = 0xa
                case260PlayerEvent.unk0C = 0x58;                  // r19 = 0x58
                {
                    cf::CtrlObjectParamStats* accArts = (cf::CtrlObjectParamStats*)acc->CActorParam_getArtsDataBlock();
                    s32 v1 = accArts->field_1C;
                    f32 t = 0.1f * (f32)(s32)v1;       // f28 = 0.1 (80666E84)
                    s32 pct = (s32)((f64)t + (t > 0.0f ? 0.5 : -0.5));  // E58/E60
                    cf::CtrlObjectParamStats* pcArts = (cf::CtrlObjectParamStats*)(pc)->CActorParam_getArtsDataBlock();
                    s32 v2 = pcArts->field_1C;
                    case260PlayerEvent.unk18 = 50;                     // r21 = 0x32
                    case260PlayerEvent.unk10 = pct * 100 / v2;     // mulli 0x64 ; divw
                }
                chainResult = 4; selectedArts = 5;
                break;
            }
            case 2: {                                  // .L_800F33DC
                case260ActorEvent.unk0C = 0x53;                  // r20 = 0x53
                case260ActorEvent.unk10 = 10;
                case260PlayerEvent.unk0C = 0x59;                  // r14 = 0x59
                {
                    cf::CtrlObjectParamStats* accArts = (cf::CtrlObjectParamStats*)acc->CActorParam_getArtsDataBlock();
                    s32 v1 = accArts->field_1E;
                    f32 t = 0.1f * (f32)(s32)v1;
                    s32 pct = (s32)((f64)t + (t > 0.0f ? 0.5 : -0.5));
                    cf::CtrlObjectParamStats* pcArts = (cf::CtrlObjectParamStats*)(pc)->CActorParam_getArtsDataBlock();
                    s32 v2 = pcArts->field_1E;
                    case260PlayerEvent.unk18 = 50;                     // r21 = 0x32
                    case260PlayerEvent.unk10 = pct * 100 / v2;
                }
                chainResult = 5; selectedArts = 7;
                break;
            }
            case 3: {                                  // .L_800F346C
                case260ActorEvent.unk0C = 0x54;
                case260ActorEvent.unk10 = 10;
                case260PlayerEvent.unk0C = 0x5A;
                {
                    cf::CtrlObjectParamStats* accArts = (cf::CtrlObjectParamStats*)acc->CActorParam_getArtsDataBlock();
                    s32 v1 = accArts->field_20;
                    f32 t = 0.1f * (f32)(s32)v1;
                    s32 pct = (s32)((f64)t + (t > 0.0f ? 0.5 : -0.5));
                    cf::CtrlObjectParamStats* pcArts = (cf::CtrlObjectParamStats*)(pc)->CActorParam_getArtsDataBlock();
                    s32 v2 = pcArts->field_20;
                    case260PlayerEvent.unk18 = 50;                     // r21 = 0x32
                    case260PlayerEvent.unk10 = pct * 100 / v2;
                }
                chainResult = 6; selectedArts = 6;
                break;
            }
            }
            // .L_800F3500
            if (case260ActorEvent.unk0C != 0) {                  // lhz r0,0x2f8 ; beq .L_800F355C
                if (!func_800EC918(pc, acc, &case260ActorEvent, tgt)) return 0;
                if (!func_800EC918(pc, pc, &case260PlayerEvent, tgt)) return 0;  // acc=pc
            }
            break;
        }
        }
        // .L_800F355C
        if (chainLevel != 0) {
            if (!CItem_rollBoxEntry(chainLevel, acc->unk8C_3)) {
                chosen = 5;                            // li r15,5 ; b .L_800F2FAC
                goto reselect;
            }
            chainResult = 0;
        }
        CUICfManager_queueMultiGetItemMenu((u8)chainResult);
        CCharVoiceMan_EnqueueArtsVoice(pc, selectedArts);
        return 1;                                      // li r3,1 ; b .L_800F41D4
    }

    case 261: {
        evt->unk2E = evt->unk0C;
        evt->unk30 |= 0x2;
        if (acc->CBattleState_isStatusActive(0x112)) {
            void* artsData = *(void**)((u8*)tgt + 0x50);
            s32 artsVal;
            artsVal = artsSubGetMax(artsData);
            s32 rate = artsVal * 5 + 50;               // slwi 2 ; add ; addi 0x32
            if (pc->CActorParam_getStatusCount() == 1) rate -= 25;   // subi r14,r14,0x19
            if (pc->CActorParam_getStatusCount() == 0) rate = 0;     // li r14,0
            if (ml::math::mtRand(100) < rate) {    // cmpw ; bge skip
                acc->CBattleState_clearStatusId(0x112);         // vfunc 0x20: clear status
            }
        }
        cf::CBattleStateEntry case261Event = *evt;
        case261Event.unk0C = 7;                             // sth r0(7), 0x290
        case261Event.unk10 = pc->field_0x74;      // stw pc->3F10, 0x294
        if (!func_800EC918(pc, acc, &case261Event, tgt)) return 0;
        break;                                         // b .L_800F4000
    }

    case 264: {
        for (s32 i = 0; i < 0x20; i++) {
            cf::CBattleStateEntry* item = (cf::CBattleStateEntry*)acc->CBattleState_getEventEntry(i);
            if (!isBattleEventKind3(item->unk2E)) {
                if (!(item->unk08 & 0xE000)) {   // rlwinm 0,17,19
                    acc->CBattleState_applyEventEntry((cf::CBattleStateEntry*)item);
                }
            }
        }
        break;                                         // b .L_800F4000
    }

    case 287: {
        s32 artsNo = spawnBankByte();                  // bl spawnBankByte
        if (artsNo < 0) return 0;                      // bge .L_800F3768 ; li r3,0
        if (ml::math::mtRand(100) < evt->unk10) {
            spawnBankByte();                           // bl again; return ignored
        }
        const s32 artsNumbers[6] = { 6, 4, 7, 8, 9, 5 };
        const s32 eventTypes[6] = { 0x125, 0x126, 0x127, 0x128, 0x129, 0x12A };
        cf::CBattleStateEntry case287Event;
        memset(&case287Event, 0, sizeof(case287Event));                  // memset(0x250, 0, 0x34)
        case287Event.unk00 = pc->field_0x74;      // stw pc->3F10, 0x250
        for (s32 i = 0; i < 6; i++) {                  // mtctr 6 ; bdnz
            if (artsNo != artsNumbers[i]) continue;           // cmpw r14,r0 ; bne .L_800F38EC
            if (pc->CBattleState_isStatusActive(eventTypes[i])) break;   // bne -> return 1
            for (s32 idx = 0; idx <= 1; idx++) {       // r17=0 ; cmpwi 1 ; ble
                for (s32 slot = 0; slot < 8; slot++) { // r18=0 ; cmpwi 8 ; blt
                    void* artsParam = pc->CActorParam_getArtsSet()->getArtsParamRC2(idx, slot);
                    if ((int)((cf::CAttackParam*)artsParam)->unk3C == 4 &&
                        artsNo == ((cf::CAttackParam*)artsParam)->unk40) {
                        case287Event.unk0C = eventTypes[i];       // lwzx ; sth 0x25c
                        case287Event.unk10 = ((cf::CAttackParam*)artsParam)->getLevelValue();
                        case287Event.unk14 =
                                     (s16)((cf::CAttackParam*)artsParam)->unk4C;   // sth 0x264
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
            cf::CBattleStateEntry* item = (cf::CBattleStateEntry*)acc->CBattleState_getEventEntry(i);
            if (!isBattleEventKind3(item->unk2E)) {
                if (!(item->unk08 & 0xE000)) {   // rlwinm 0,17,19
                    acc->CBattleState_applyEventEntry((cf::CBattleStateEntry*)item);
                }
            }
        }
        evt->unk2E = evt->unk0C;      // lhz r3,0xc(r25) ; sth r3,0x2e(r25)
        cf::CBattleStateEntry case250Event = *evt;
        evt->unk30 |= 2;
        case250Event.unk0C = 0x34;                   // sth r0(0x34), 0x228(r1)
        func_800EC918(pc, acc, &case250Event, tgt);
        break;                                  // b .L_800F4000
    }

    case 251: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case251Event = *evt;
        evt->unk30 |= 2;
        case251Event.unk0C = 2;
        func_800EC918(pc, acc, &case251Event, tgt);
        case251Event.unk0C = 0x60;
        case251Event.unk10 = 25;                      // li r14,0x19 ; stw r14,0x1f8
        func_800EC918(pc, acc, &case251Event, tgt);
        case251Event.unk0C = 0x3C;
        case251Event.unk10 = 25;
        func_800EC918(pc, acc, &case251Event, tgt);
        break;                                  // b .L_800F4000
    }

    case 267: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case267PrimaryEvent = *evt;
        evt->unk30 |= 0x2;
        cf::CBattleStateEntry case267SecondaryEvent = *evt;
        case267SecondaryEvent.unk0C = 0x11;                          // sth r14(0x11), 0x18c
        case267SecondaryEvent.unk10 = pc->field_0x74;      // stw pc->3F10, 0x190
        if (!func_800EC918(pc, acc, &case267SecondaryEvent, tgt)) return 0;
        // .L_800F3BC0: rebind acc's driver impl to pc's actor id.
        acc->mSubObj38->rebindHandler(pc->field_0x74);
        case267PrimaryEvent.unk0C = 0x62;                          // sth r3(0x62), 0x1c0
        case267PrimaryEvent.unk10 = 0x32;                           // stw r0(0x32), 0x1c4
        func_800EC918(pc, pc, &case267PrimaryEvent, tgt);     // acc arg = pc
        case267PrimaryEvent.unk0C = 0x121;
        case267PrimaryEvent.unk10 = 5;
        func_800EC918(pc, pc, &case267PrimaryEvent, tgt);
        case267PrimaryEvent.unk0C = 0x11;
        case267PrimaryEvent.unk10 = acc->field_0x74;  // ORIGINAL acc
        case267PrimaryEvent.unk30 |= 0x800;                         // ori 0x800, 0x1e4
        func_800EC918(pc, pc, &case267PrimaryEvent, tgt);
        acc = pc;       // mr r24,r23
        break;                                         // b .L_800F4000
    }

    case 290: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case290Event = *evt;
        evt->unk30 |= 2;
        case290Event.unk0C = 0x54;                          // sth r0(0x54), 0x158
        case290Event.unk30 |= 0x400;                         // ori 0x400, 0x17c
        if (!func_800EC918(pc, acc, &case290Event, tgt)) return 0;
        // .L_800F3D10
        case290Event.unk0C = 0x5A;
        cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)matchBattleStatusEntry((u8*)pc + 8, 0x5A, case290Event.unk00, case290Event.unk04, 0);
        if (entry != nullptr) {
            entry->unk10 += 5;           // addi r0,r4,0x5
            entry->unk20 = evt->unk20; // stfs evt->20
            break;                                     // b .L_800F4000
        }
        func_800EC918(pc, pc, &case290Event, tgt);     // acc arg = pc
        break;                                         // b .L_800F4000
    }

    case 291: {
        evt->unk2E = evt->unk0C;
        cf::CBattleStateEntry case291Event = *evt;
        evt->unk30 |= 2;
        case291Event.unk0C = 0x52;                          // sth r0(0x52), 0x124
        case291Event.unk30 |= 0x400;                         // ori 0x400, 0x148
        if (!func_800EC918(pc, acc, &case291Event, tgt)) return 0;
        // .L_800F3E1C
        case291Event.unk0C = 0x58;
        cf::CBattleStateEntry* entry = (cf::CBattleStateEntry*)matchBattleStatusEntry((u8*)pc + 8, 0x58, case291Event.unk00, case291Event.unk04, 0);
        if (entry != nullptr) {
            entry->unk10 += 5;
            entry->unk20 = evt->unk20;
            break;                                     // b .L_800F4000
        }
        func_800EC918(pc, pc, &case291Event, tgt);     // acc arg = pc
        break;                                         // b .L_800F4000
    }

    case 292: {
        for (s32 i = 0; i < 0x20; i++) {               // vfunc 0x58 list
            if (!isBattleEventKind3(acc->CBattleState_fetchStatusEntry(i)->unk2E)) {
                if (tgt != nullptr) {
                    u16 tgtId = tgt->unk80;
                    if (acc->CBattleState_fetchStatusEntry(i)->unk2C == tgtId) continue;   // beq .L_800F3F04
                }
                acc->CBattleState_clearStatusId(acc->CBattleState_fetchStatusEntry(i)->unk0C);
            }
        }
        for (s32 i = 0; i < 0x20; i++) {               // vfunc 0x5C list
            if (!isBattleEventKind3(acc->CBattleState_getEventEntry(i)->unk2E)) {
                if (tgt != nullptr) {
                    u16 tgtId = tgt->unk80;
                    if (acc->CBattleState_getEventEntry(i)->unk2C == tgtId) continue;   // beq .L_800F3F9C
                }
                acc->CBattleState_clearStatusId(acc->CBattleState_getEventEntry(i)->unk0C);
            }
        }
        break;                                         // b .L_800F4000
    }

    case 50: {
        if (pc != nullptr) {
            if ((pc->unk64 & 0x2) && (pc->unk8C_3 == 0x2)) {
                if (pc->CBattleState_isStatusActive(0x32)) {
                    pc->CBattleState_clearStatusId(0x32);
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
    if (isBattleEventKind3(evt->unk0C)) {
        cf::CBattleStateEntry* data90 = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x90);
        if (data90 != nullptr) {
            cf::CBattleStateEntry tailEvent = *evt;
            tailEvent.unk0C = 0x34;
            tailEvent.unk00 = acc->field_0x74;
            tailEvent.unk04 = 0x90;
            tailEvent.unk10 = data90->unk10;
            tailEvent.unk14 = 0;
            tailEvent.unk20 = 2.0f;
            tailEvent.unk30 |= data90->unk30;
            func_800EC918(pc, acc, &tailEvent, tgt);
        }
    }

    // ---- Part 2: slot 0x9E multiplier (isBattleStatusKind0 gate) ----
    if (pc != nullptr) {
        if (isBattleStatusKind0(evt->unk0C)) {
            cf::CBattleStateEntry* data9E = (cf::CBattleStateEntry*)acc->CBattleState_findStatusEntry(0x9E);
            if (data9E != nullptr) {
                if (evt->unk08 == 0x8000) {
                    s32 val9E = data9E->unk10;
                    evt->unk20 *= (1.0f + (f32)(s32)val9E / 100.0f);
                }
            }
        }
    }

    // ---- Part 3: slot 0x9F multiplier (isBattleStatusKind1 gate, on pc+8) ----
    if (pc != nullptr) {
        if (isBattleStatusKind1(evt->unk0C)) {
            cf::CBattleStateEntry* data9F = (cf::CBattleStateEntry*)(pc)->CBattleState_findStatusEntry(0x9F);
            if (data9F != nullptr) {
                if (evt->unk08 == 0x8000) {
                    s32 val9F = data9F->unk10;
                    evt->unk20 *= (1.0f + (f32)(s32)val9F / 100.0f);
                }
            }
        }
    }

    // ---- Part 4: apply event to actor (vfunc 0x18) ----
    {
        acc->CBattleState_enterStatusEntry((cf::CBattleStateEntry*)evt);
    }

    return 1;
}
#pragma pop

// Handles battle event. Sets flags on arg4, checks arg3 conditions,
// and updates the battle damage display.
// Returns 0 always (retail: li r3, 0 before blr).
s32 cf::CBattleManager::applyHitStop9(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorParam_UnkStruct1* target) {
    // this (r3) is unused by the logic but was stored in r31 per retail

    if (target != nullptr) {
        u32* flags = &target->mFlagsArray[0].flags;
        *flags = *flags | 0x80000000 | 0x1000;
    }

    u32 evtFlags = evt->unk30;
    if (evtFlags & 0x800) return 0;
    if (evtFlags & 0x2000) return 0;

    cf::CAttackParam* subObj = (target != nullptr) ? target->unk50 : nullptr;
    if (subObj == nullptr || (s32)subObj->unk3C == 3) {
        BtlDmg_SetField779(0);
        BtlDmg_SetByte778(0);
        BtlDmg_SetByte777(0);
        BtlDmg_SetDamageType(9);
        BtlDmg_SetDamageDir(0);
        BtlDmg_NotifyDamage((void*)accessor->field_0x74, 0);
    }
    return 0;
}

// Similar to CBattleMan_ApplyHitStop9 but with additional checks on event->+0x2e and event->+0x30.
// Sets flags on targetArg, checks conditions, and updates the battle damage display.
// Returns 0 always.
s32 cf::CBattleManager::applyHitStop10(cf::CfObjectActor* accessor, cf::CBattleStateEntry* evt, cf::CActorParam_UnkStruct1* target) {

    if (target != nullptr) {
        u32* flags = &target->mFlagsArray[0].flags;
        *flags = *flags | 0x80000000 | 0x10;

        // Check if bit 0x1000 is now set (retail: rlwinm. 0, 19, 19)
        if (*flags & 0x1000) return 0;
    }

    u32 evtFlags = evt->unk30;
    if (evtFlags & 0x800) return 0;
    if (evtFlags & 0x2000) return 0;

    // Check evt->+0x2e: if non-zero AND 0x402 bits not set, skip to ret0
    u16 val2e = evt->unk2E;
    if (val2e != 0 && (evtFlags & 0x402) == 0) {
        // goto ret0 (skip function calls)
    } else {
        cf::CAttackParam* subObj = (target != nullptr) ? target->unk50 : nullptr;
        if (subObj == nullptr || (s32)subObj->unk3C == 3) {
            BtlDmg_SetField779(0);
            BtlDmg_SetByte778(0);
            BtlDmg_SetByte777(0);
            BtlDmg_SetDamageType(8);
            BtlDmg_SetDamageDir(0);
            BtlDmg_NotifyDamage((void*)accessor->field_0x74, 0);
        }
    }

    return 0;
}

void cf::CBattleManager::clearEventNotify(cf::CfObjectActor* actor, u16 subId) {
    cf::CBattleStateEntry buf;
    std::memset(&buf, 0, sizeof(buf));
    buf.unk0C = subId;
    buf.unk30 |= 1;
    func_800EC918(0, actor, &buf, 0);
}

// Thunk: dispatch through secondary vtable at +0x8, calling vtable[0x20] on
// the sub-object, passing (subobj, id).
void cf::CBattleManager::clearActorStatus(cf::CfObjectActor* actor, u32 id) {
    actor->CBattleState_clearStatusId(id);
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
        s32 result = cf::CfGameManager::getTableValueByPair(
            obj1->unk8C_3,
            obj2->unk8C_3);
        if (result != -1) {
            // mulhw 0x10624DD3 with >>38 is the signed /1000 magic (not /100).
            val3 += (result / 1000) * sBattleEventTable[idx].byteVal;
        }
    }

    if (selector == 0) {
        if (val2 != -1) {
            obj1->CActorParam_resetTensionState(val2);
            obj1->CActorParam_raiseTensionValue(val3);
        } else {
            obj1->CActorParam_accumulateTension(val3);
        }
    } else if (selector == 1) {
        if (val2 != -1) {
            obj2->CActorParam_resetTensionState(val2);
            obj2->CActorParam_raiseTensionValue(val3);
        } else {
            obj2->CActorParam_accumulateTension(val3);
        }
    } else if (selector == 2) {
        if (val2 != -1) {
            obj1->CActorParam_resetTensionState(val2);
            obj1->CActorParam_raiseTensionValue(val3);
        } else {
            obj1->CActorParam_accumulateTension(val3);
        }

        if (val2 != -1) {
            obj2->CActorParam_resetTensionState(val2);
            obj2->CActorParam_raiseTensionValue(val3);
        } else {
            obj2->CActorParam_accumulateTension(val3);
        }
    } else {
        // Iterate every node of mActorList2, dispatching to each item.
        _reslist_node<cf::CfObjectActor*>* cur =
            mActorList2.mStartNodePtr->mNext;
        while (cur != mActorList2.mStartNodePtr) {
            cf::CfObjectActor* actor = cur->mItem;
            if (val2 != -1) {
                ((cf::CActorParam*)actor)->CActorParam_resetTensionState(val2);
                ((cf::CActorParam*)actor)->CActorParam_raiseTensionValue(val3);
            } else {
                ((cf::CActorParam*)actor)->CActorParam_accumulateTension(val3);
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
        if (cur->mItem->unk15F0 == arg1)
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
            s32 vresult = ((cf::CfObjectActor*)actor)->CObjectParam_getSelfObjectId();
            if (vresult != 0) {
                cf::CfObjectActor* found =
                    (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById(vresult));
                if (found != nullptr && (found->unk64 & 4) &&
                    found->unk15F0 == arg1) {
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
        node->mItem->mFlags68 |= 0x40;
        node = node->mNext;
    }
}


void cf::CBattleManager::refreshChainEnum() {
    // Chain maintenance
    CChain_ForwardVoiceClear(&mChain);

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
            ((cf::CActorParam*)element)->CActorParam_setupActorState();
            ((cf::CActorParam*)element)->CActorParam_refreshBattleStatus();
            ((cf::CActorParam*)element)->CActorParam_initStatusCounter();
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
            ((cf::CfObjectActor*)actor)->mFlags68 |= 0x40;

            {
                cf::CfObjectEne* result = getEffOwner__(actor);
                if (result != nullptr) {
                    result->field_0x6C |= 0x8000000;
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
            actor->setAnimModeArgs(0x31, 0, -1, 1);
            cur = cur->mNext;
        }
    }
}
// Handles battle finish / state transition logic.
// Checks various battle state flags and performs cleanup.
void cf::CBattleManager::onActorsEmpty() {
    struct Player8CView { u8 _00[0x8c]; u16 field_8c; };
    if (lbl_eu_80573EEC.mCount == 0) return;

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
                        UIWin_CreateB4790Win((u32)(uintptr_t)&lbl_eu_80573EEC, 0);

                        CItem_clearSharedBox();

                        for (int i = 0; i < 3; i++) {
                            // (real cf::CfGameManager::getPlayer(int) declaration in its header)
                            cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
                            if (player != nullptr) {
                                if (((Player8CView*)player)->field_8c == 6) {
                                    cf::CfObjectActor* action = (cf::CfObjectActor*)MapFx_ResolveOwner(player);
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

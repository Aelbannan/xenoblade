#pragma once
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CtrlActApi.hpp"
#include "kyoshin/cf/CtrlBase.hpp"
#include <nw4r/math/math_types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CMat33.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CtrlPlayerObj.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

namespace cf {
class CtrlAct;
class CfObjectActor;
class CActParamAnimGame;
// Forward declarations for the real slot signatures of the CfObject/CfObjectPc
// vtables below (the owning headers are not included here).
class CBattleState;
struct CBattleStateEntry;
struct CBattleStateSrcEntry;
class CActorParamStatusTable;
struct CActorParam_UnkStruct1;
struct CActorParam_UnkStruct3;
struct CActorParam_UnkStruct4;
struct CActorParam10Arg;
struct CActorParam11Arg;
struct CActorParam12Arg;
} // namespace cf
using cf::CBattleState;
using cf::CBattleStateEntry;
using cf::CBattleStateSrcEntry;
using cf::CActorParamStatusTable;
using cf::CActorParam_UnkStruct1;
using cf::CActorParam_UnkStruct3;
using cf::CActorParam_UnkStruct4;
using cf::CActorParam10Arg;
using cf::CActorParam11Arg;
using cf::CActorParam12Arg;

// 4-byte flag word at cf::CtrlAct+0x58. MWCC lays bitfields out MSB-first:
// the first-declared field occupies the most significant bits, so
// mKind(28-31)/mPhase(26-27)/mAngleState(24-25)/mParam(16-23) map to the
// retail rlwimi masks (28,0-3), (26,4-5), (24,6-7), (16,8-15).
struct CtrlActFlags {
    u32 mKind : 4;        // 28-31 action kind (switch in ctrlActSetupActionKind)
    u32 mPhase : 2;       // 26-27 phase counter (incremented by progressPhase)
    u32 mAngleState : 2;  // 24-25 facing state (snapFacingAng)
    u32 mParam : 8;       // 16-23 action parameter
    u32 mBit15 : 1;       // 15
    u32 mBit14 : 1;       // 14 (0x4000, set by testFacingGap)
    u32 mBit13 : 1;       // 13 (0x2000, latched by testFacingGap)
    u32 : 13;             // 0-12

    enum Phase {
        CTRL_ACT_PHASE_SETUP = 0,
        CTRL_ACT_PHASE_UPDATE = 1
    };

    enum ActionKind {
        CTRL_ACT_KIND_SETUP_TIMER = 0,
        CTRL_ACT_KIND_PROGRESS_PHASE = 1,
        CTRL_ACT_KIND_ROTATE_POSE = 2,
        CTRL_ACT_KIND_STORE_PARAM = 3,
        CTRL_ACT_KIND_MOVE_CASE4 = 4,
        CTRL_ACT_KIND_TEST_AIM_WOBBLE = 5,
        CTRL_ACT_KIND_STEP_MOTION = 6,
        CTRL_ACT_KIND_LOAD_ACTION_SRC = 7,
        CTRL_ACT_KIND_CLEAR_STATE = 8,
        CTRL_ACT_KIND_DECAY_TIMER_A = 9,
        CTRL_ACT_KIND_DECAY_TIMER_B = 10
    };
};






namespace cf { struct CAIActionSlot; }


// cf::CtrlAct: the action controller shared by CtrlEnemy/CtrlPc/CtrlRemote.
// Abstract (slots 0x0C and 0x8C are pure). Its vtable is emitted here
// (US .data 0x8052B080); the inline 0x80/0x84 bodies' weak copies land in
// CtrlEnemy, the first TU that emits a vtable using them.
namespace cf {
class CtrlAct : public CtrlBase {
public:
    CtrlAct(void* owner);
    virtual ~CtrlAct() {}

    // 0x14 (CActInput::vfunc14): no action latched.
    virtual u32 vfunc14();
    virtual void parseActEntry();                                          // 0x58
    virtual void aimVoiceOwner();                                          // 0x5C
    virtual void updateActMain();                                          // 0x60
    virtual int computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src,
                              int flag, int gate);                         // 0x64
    virtual int aimAtTarget(ml::CVec3* out, const CVoicePos* pos);         // 0x68
    virtual int faceTargetVec(ml::CVec3* out);                             // 0x6C
    virtual int probeTargetReset(ml::CVec3* out, int flag);                // 0x70
    virtual int checkBlockedProbe(ml::CVec3* out);                         // 0x74
    virtual int dispatchEntry(CAIActionSlot* entry);                  // 0x78
    virtual int runArtsAttack(CAIActionSlot* entry);                  // 0x7C
    virtual int vfunc80() { return 1; }                                    // 0x80
    virtual void vfunc84() {}                                              // 0x84
    virtual int handleActKind();                                           // 0x88
    virtual void decideAction() = 0;                                       // 0x8C

    ml::CVec3 mPos30;          // 0x30 (start of the 0x2C-byte block cleared in the handlers)
    f32 mField3C;              // 0x3C
    f32 mField40;              // 0x40
    f32 mField44;              // 0x44
    f32 mField48;              // 0x48
    f32 mField4C;              // 0x4C (facing angle written by progressPhase)
    f32 mField50;              // 0x50
    f32 mField54;              // 0x54 action timer
    CtrlActFlags mFlags58;     // 0x58
    CfObjectActor* mPlayer;    // 0x5C player actor object
    ml::CVec3 mPos60;          // 0x60 position block (tickTargetAct walks it)
    f32 mField6C;              // 0x6C (facing reference, tickTargetAct)
    f32 mField70;              // 0x70 (facing blend value, updateActMain)
    u16 mField74;              // 0x74 (action state bits 1-3, testHeightGap)
    s16 mField76;              // 0x76 (countdown, updateActMain)
    u8 mField78;               // 0x78 (probe countdown, scanPlayerTgt)
    u8 mField79;               // 0x79
    u8 mField7A;               // 0x7A (cleared by handleActKind kind 9/10)
    u8 mField7B;               // 0x7B (probe counter, scanPlayerTgt)
};
} // namespace cf

// Stack frame block built by rotateActPose phase 0: the rotated placement
// offset followed by a Y-rotation basis (cos/sin columns and the CFC y-scale).
// Retail writes the whole block but only reads the offset back.
struct CtrlActRotFrame {
    ml::CVec3 mOffset;  // 0x00 rotated/scaled direction (fed into mPos30)
    ml::CVec3 mAxisX;   // 0x0C (cos, 0, -sin)
    ml::CVec3 mAxisY;   // 0x18 (0, CFC, 0)
    ml::CVec3 mAxisZ;   // 0x24 (sin, 0, cos)
};


// (case 22 dispatches through the real cf::CAttackParam virtual
// getArtsGaugeMax, CArtsSet.hpp; no local pad.)




// Chain-object view for the getEffOwner path of parseActEntry.
struct CtrlActChainObj {
    u8 _00[0xA0];
    u16 mFieldA0;            // 0xA0 (bit 1 latch)
};

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------
long testActorStatus(void* actor, void* outVal, unsigned long flags); // matches CfMapItemManager.hpp

// updateActMain / tickTargetAct extra imports (retail C-ABI names).
f32 CfCmd_GetThreshold();                    // battle-list fallback height
// Chain-start gate (chain/CChain.cpp); retail call site uses the plain name.
// monolib coli segment probes (retail C-ABI names).
extern "C" int ColiQuerySpecDispatch(void* self, void* src, int a, int b);
extern "C" int Coli_WalkQuery(void* a, void* b, void* c, int d, int e, int f);
extern "C" int ColiWalkSegment(void* a, void* b, void* c, void* d, int e, int f, void* g);
extern "C" int Coli_SweepSegNodes(void* a, void* b, void* c, int d, int e);
// runArtsAttack imports: arts-param lookups, battle-manager sub-views and the
// arts-id predicate. (getInstance__Q22cf14CBattleManagerFv is declared in
// kyoshin/cf/CBattleManager.hpp.)
extern "C" int getArtsSlotByFlatIdx(const void* artsSet, int idx);
int isBattleEventKind3(int val);
// parseActEntry imports: status-block timers, battle-entry fetch, effect
// requests and the chain/battle helpers.
void CCharVoiceMan_EnqueueCtrlActVoiceA(void* a, void* b);
void CCharVoiceMan_EnqueueCtrlActVoiceB(void* a, void* b);
void CCharVoiceMan_EnqueueCtrlActVoiceC(void* a, void* b);
// getEffOwner is declared (mangled C++) in CfGameManager.hpp.
extern "C" void* CPartsChange_GetActorTable(void);
extern "C" void* CPartsChange_FindActorById(void* table, u32 id);
// In-TU kind setter used by the parseActEntry switch arms.
void ctrlActSetupActionKind(cf::CtrlAct* self, u32 kind, int param);
// Collision-query API: ScnRes_VertRayForward_E398 is declared in CtrlMoveBase.hpp
// (retail C-ABI name; 6-arg probe passing two FP args after the GPR args).
// Attack-param table lookup (CArtsSet.cpp): base + index*0x88 + 0x10.
extern "C" cf::CAttackParam* getAtkParam(void* base, int index);
// Enum-list actor-id query (target 5 scan loop).
// findFirstCleanObjectId is a cf::CfObjEnumList member (CfObjectEnumList.hpp).
// In-TU facing helper called by progressPhase (retail plain C name).
int testFacingGap(cf::CtrlAct* self, cf::CfObjectActor* src);

// C++-mangled retail helper findObjectById__Fi (actor id -> action source).
void* findObjectById(int id);

// cf::CfGameManager singleton accessor (mangles to getInstance__Q22cf13CfGameManagerFv)
// and the presentation/event flag probe isGlobalCamFlagSet__Fi.


// In-TU action-handler entry points: C linkage so the call relocs carry the
// retail plain names (testFacingGap convention).
void setupActTimer(cf::CtrlAct* self);
void progressPhase(cf::CtrlAct* self);
void rotateActPose(cf::CtrlAct* self);
void ctrlActState4Handler(cf::CtrlAct* self);
void testAimWobble(cf::CtrlAct* self);
void stepActMotion(cf::CtrlAct* self);
extern "C" void loadActionSrc(cf::CtrlAct* self);
void ctrlActHandleCase4Move(cf::CtrlAct* self);
void aimNearestFoe(cf::CtrlAct* self);
extern "C" void snapFacingAng(cf::CtrlAct* self);
void scanPlayerTgt(cf::CtrlAct* self, ml::CVec3* pos);
int isMoveBlocked(cf::CtrlAct* self);
int testHeightGap(cf::CtrlAct* self, int flag);

// Scene object pointer fed to CScn::getFrameDelta (.sbss).
class CScn;


// Sub-object resolver used by the cf::CtrlAct ctor (retail plain C name).
namespace cf { class CfObjectMove; }
extern "C" cf::CfObjectMove* func_800BBC0C(void* param);

// sdata2 float constants (const so MWCC references the retail pool slots).
extern const f32 lbl_eu_80666CF8;   // 0.0f

// 3-word enum-list filter table (.rodata) fed to startEnumObjects (target 5).
extern const u32 lbl_eu_804FC810[3];

// Label string fed to the voice-owner slot 0x1AC (.rodata).
extern char lbl_eu_804FC81C[];

// Global collision-probe object pointer (.sbss; monolib coli unit).

// nw4r db Warning() file/format strings (.rodata; also used by CtrlNpc.cpp).

// In-TU action entry points matched to retail (C linkage keeps the plain
// call reloc names).
void tickTargetAct(cf::CtrlAct* self, ml::CVec3* pos, cf::CfObjectActor* src, int flag);

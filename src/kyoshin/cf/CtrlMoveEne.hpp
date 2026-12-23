#pragma once
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include <nw4r/math/math_triangular.h>
#include <monolib/math/CVec3.hpp>
#include "monolib/util/reslist.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

namespace cf {


// One entry of the move-list array at +0x78 (0x14 bytes each): a position,
// a flags halfword, two bytes and a scaled float.
struct CfMoveSubEntry {
    ml::CVec3 mPos;             // 0x00 bdat "posX"/"posY"/"posZ" columns
    u16 mFlags;                 // 0x0C flags (bdat "p_type" column, plus line_type bit 0x8000)
    u8 mWaitTime;               // 0x0E bdat "wait_time" column (x30 frames into mStepTimer)
    u8 mPatTime;                // 0x0F bdat "pat_time" column (x30 frames into field_0x72)
    f32 mPatR;                  // 0x10 bdat "patR" column
};


class CtrlEnemy;

class CtrlMoveEne : public CtrlMoveBase {
public:
    CtrlMoveEne(CtrlEnemy* owner);
    // Battle-move (re)initialisation (vtable slot 2; was CtrlMoveEne_InitBattleMove).
    virtual void initMove();

    // Start the owner's move animation unless the model blocks it (flag 0x10000).
    void startMoveAnim(CfObjectMove* obj);  // name-guess
    // Turn the owner to `angle` (radians) and start its move animation.
    void faceAngle(f32 angle);              // name-guess

    // 0x4C-0x5F: per-state storage. The heading state keeps an angle, the
    // pursuit/flee states a flag word, rate selector, timer, rate and probe
    // radius, and the move-list states a goal position plus list flags.
    union {
        f32 mHeading;                  // 0x4C heading state: move-head angle
        struct {
            u32 mRateFlags;            // 0x4C pursuit/flee flags (1/2 flee turn, 4/8 pursuit restart)
            u32 mRateSel;              // 0x50 sRateSelectors index
            s32 mRateTimer;            // 0x54 frames left at the current rate
            f32 mRate;                 // 0x58 move rate (setMoveFacing)
            f32 mProbeRadius;          // 0x5C ProbeApproachPoint radius
        };
        struct {
            ml::CVec3 mGoalPos;        // 0x4C move-list goal position
            s16 mMoveEntryCount;       // 0x58 used entries of mMoveEntries
            s16 mCurrMoveEntryIndex;   // 0x5A name-guess: current move-list entry index (indexes mMoveEntries)
            u32 mListSel;              // 0x5C sRateSelectors index / wander seed
        };
        struct {
            u8 mMachinePad[0xC];       // 0x4C (not used by the state machine)
            u16 mMachineFlags;         // 0x58 name-guess: RunMoveStateMachine flags
            u16 mMachineCounter;       // 0x5A name-guess: RunMoveStateMachine frame counter
        };
    };
    union {
        f32 field_0x60;                 // 0x60 wander radius / battle speed (float states)
        s32 mStepTimer;                 // 0x60 name-guess: move-list / gimmick-scan step timer
                                        //      (stw/lwz in StepMoveList; Rate selectors' timer)
    };
    f32 field_0x64;                    // 0x64 turn target / smoothed speed
    f32 field_0x68;                    // 0x68 turn current / latched arts speed
    union {
        f32 field_0x6C;                // 0x6C move-list rate (sRateSelectors output)
        struct {
            s16 mWanderTimer;          // 0x6C name-guess: state-machine wander countdown
            s16 mWanderHaltTimer;      // 0x6E name-guess: state-machine halt countdown
        };
    };
    union {
        u16 field_0x70;                // 0x70 flags
        s16 mStallTimer;               // 0x70 name-guess: state-machine frames near mGoalPos / halt countdown
    };
    union {
        u16 field_0x72;                // 0x72 gate
        s16 mTurnTimer;                // 0x72 name-guess: state-machine slow-turn countdown
    };
    s16 field_0x74;                    // 0x74 timer
    s16 field_0x76;                    // 0x76 halt timer / party-probe counter
    CfMoveSubEntry mMoveEntries[8];    // 0x78-0x117 move-list entries
    u8 unk_118[0x12C - 0x118];         // 0x118-0x12B (never touched)
    void (CtrlMoveEne::*mMoveHook)();  // 0x12C-0x137 ptmf hook (CtrlMoveEne_DispatchMoveHook / ctor)
    ml::CVec3 mVec138;                  // 0x138 (ctor copies ml::CVec3::zero)
    ml::CVec3 mVec144;                  // 0x144 (ctor copies ml::CVec3::zero)
    ml::CVec3 mVec150;                  // 0x150 re-approach target point
    int mLatchedActorId;                    // 0x15C latched actor id (TryLatchTargetActor / ConsumeTargetResolve)
    f32 mTargetHeight;                    // 0x160 name-guess: latched target Y (ctor 10.0f; set from the goal/player y or the scaled "p_type" column at init, read against the sub y in StepMoveList)
    f32 mApproachHeight;                  // 0x164 name-guess: latched approach height from the owner/ground probe in UpdateBattleAI (reused while mApproachHeightTimer > 0)
    f32 field_0x168;                    // 0x168 (zeroed by CtrlMoveEne_ResetMoveState)
    f32 mAvoidDistSq;            // 0x16C name-guess: squared avoid-distance threshold ("avoid" column squared, default 2500)
    f32 mSpeedScaleTarget;       // 0x170 name-guess: speed-class scale target (sSpeedClassScale / 0.7f default)
    f32 mSpeedScaleSmoothed;     // 0x174 name-guess: speed scale lerped 10% per frame toward mSpeedScaleTarget
    f32 field_0x178;                    // 0x178 (zeroed by CtrlMoveEne_ResetMoveState)
    u32 mStateFlags;                    // 0x17C name-guess: controller state flags word (0x1000 gate, 0x08000000 battle latch, heading/turn bits)
    u32 mMoveFlags;                     // 0x180 name-guess: move-request flags word (bits mirrored from the battle object / bdat columns in InitMoveList; ctor raises 0x800)
    u16 mIdleTimer;              // 0x184 name-guess: frames spent idle near the mVec138 waypoint (capped at 60)
    u16 mEscapeTimer;            // 0x186 name-guess: out-of-reach/escape frame count (capped at 600)
    s16 mAnimDelayTimer;                  // 0x188 name-guess: CheckKeepMoving countdown (mtRand(60)+30)*30 to the delayed startAnimSlot restart
    u16 field_0x18A;                    // 0x18A (ctor stores mtRand(0x3C))
    u16 mMoveMode;               // 0x18C name-guess: setup-path state (0 reset, 1 move-list, 2 pursuit/flee, 3 battle-init)
    s16 mPartsMode;                       // 0x18E name-guess: parts-elem mode 1/2/3 from the +0x24 byte bits 0x10/0x20 (selects the snap/anim path; 0 = none)
    u16 field_0x190;                    // 0x190 (zeroed by CtrlMoveEne_ResetMoveState)
    s16 mApproachHeightTimer;    // 0x192 name-guess: while >0 (set to 60) the latched approach height mApproachHeight is reused
    s16 mFallHoldTimer;          // 0x194 name-guess: fall-state hold countdown (set to 15 on a fall probe)
    s16 field_0x196;                    // 0x196 (zeroed by CtrlMoveEne_ResetMoveState)
    s16 mBattleTickTimer;                 // 0x198 name-guess: battle-update frame counter (capped at 300; >=90 lets TickMoveControl reset the move state)
    u8 unk_19A[2];                     // 0x19A-0x19B (never touched)
    f32 field_0x19C;                    // 0x19C (zeroed by CtrlMoveEne_ResetMoveState)

    // Retail installs these as pointer-to-member hooks: the 12-byte ptmf
    // records in sEneMoveHookTable hold each member's address, and CtrlMoveEne
    // copies them into its +0x12C move hook. Bodies in CtrlMoveEne.cpp.
    void RateZeroFlat(s32* out1, f32* out2);    // rate 0.0f
    void RateDivisorSlot0(s32* out1, f32* out2);
    void RateDivisorSlot12C(s32* out1, f32* out2);
    void RateDivisorSlot258(s32* out1, f32* out2);
    void RateDivisorSlot384(s32* out1, f32* out2);
    void RateUnitFlat(s32* out1, f32* out2);    // rate 1.0f
    void RateUnitSlot12C(s32* out1, f32* out2);
    void RateUnitSlot258(s32* out1, f32* out2);
    void RateUnitSlot384(s32* out1, f32* out2);
    void RateRandGate50Slot0(s32* out1, f32* out2);
    void RateRandGate46Slot12C(s32* out1, f32* out2);
    void RateRandGate3CSlot258(s32* out1, f32* out2);
    void RateRandGate32Slot384(s32* out1, f32* out2);
    void RateSelectDuel50(s32* out1, f32* out2);
    void RateSelectTriple5A3C(s32* out1, f32* out2);

    // Movement rate relative to the move sub-object's rate scale (0 while
    // the scale is 0).
    inline f32 getMoveRate();

    // Move-hook switches (inlined into every caller).
    void markGimmickTarget(int flag, int actorId);
    void startMoveHeading();
    void startPursuit();
    void startMoveList();
    void startFleeWander();
    void startStateMachine();
    int checkGimmickScan();
    int checkTalkHold();
    int checkWaypointLatch();
    void finishReturn(CfObjectEne* obj);
    int isDisabled();                                                  // name-guess
    int checkStationary(f32 frameStep);                                // name-guess
    int checkFallDeath(CfObjectEne* obj, CActParamAnimGame* anim);     // name-guess
    int checkHoldBattle(CfObjectEne* obj, CActParamAnimGame* anim);    // name-guess
    void calcGoalDirection(ml::CVec3* dir);  // name-guess

    // Move-state setup (called from the +0x08 virtual on battle start).
    void InitMoveHook();
    void InitMoveList();
    // Per-frame move hooks installed into mMoveHook (+0x12C).
    void UpdateMoveHeading();
    void UpdatePursuit();
    void UpdateFleeWander();
    void StepMoveList();
    void StepMoveEntry();
    void ScanGimmickTargets();
    void RunMoveStateMachine();
    // TU-local helpers formerly free CtrlMoveEne_* functions.
    int ProbeApproachPoint(ml::CVec3* out, const ml::CVec3* center, f32 f1, f32 f2, int arg);
    void CheckActorState(CfObjectEne* obj, int active, u32 keep);
    void dispatchMoveHook();
    // Per-frame battle-AI update (CtrlEnemy calls it on its +0x84 move controller).
    void UpdateBattleAI();
    // Release the pooled move node (CtrlEnemy::~CtrlEnemy).
    void releaseMoveNode();
    void updateBattleMove();
    int tryLatchTargetActor(int arg);
    void markActiveSteady();
    int consumeTargetResolve();
    void TickMoveControl();
    int CheckPursuitStop(ml::CVec3* out, f32 dist);
    void TrackMoveTarget(ml::CVec3* out, const ml::CVec3* src, f32 f1);
    void ResetMoveState(CfObjectEne* obj, int flag);
    int CheckKeepMoving();
};


 // Proximity threshold table (retail .data floats indexed by the +0x17C
// mode bits in CtrlMoveEne_UpdateBattleAI).
extern const f32 lbl_eu_804FB9C8[];

} // namespace cf

inline f32 cf::CtrlMoveEne::getMoveRate() {
    return *mpDataPtr->mField28->CfObject_getMoveRateScale()
               ? mpDataPtr->mField28->getRateRatio()
               : 0.0f;
}

// Global coli probe object (typed C-linkage declaration in the monolib coli owner header).
#include "monolib/coli/code_804B2FF0.hpp"
// Battle-object probe (code_800B06A4.cpp) and parts-element lookup (CPartsChange.cpp).
cf::CfPartyInfo* lookupCA0ById(u32 id);
// C runtime rand() for the StepMoveList turn jitter.
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include "kyoshin/code_801F3BE0.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"


// CActParamAnim page-id query (retail unmangled name; same form as CtrlAct.hpp).

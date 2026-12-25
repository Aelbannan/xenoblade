#pragma once

#include <types.h>
#include "monolib/util/fixed_ring.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CAIActionSlot.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "monolib/core/CSchedule.hpp"

namespace cf{
    class CfObjectActor;
    struct CBattleStateEntry;
    class CfObjectEff;

    // name-guess: a HUD tile (mTile) that a vision keeps for mTimeLeft seconds.
    struct CVisionTileTimer {
        CVisionTileTimer() {
            mTile = 0;
            mTimeLeft = 0.0f;
            c = 0;
        }
        CVisionTileTimer(int a_, f32 b_, u32 c_) {
            mTile = a_;
            mTimeLeft = b_;
            c = c_;
        }

        int mTile;   // 0x00
        f32 mTimeLeft; // 0x04
        u32 c;   // 0x08 only cleared
    };



    // 5-float argument block; f[4] is also the scale in routeVisionSlotFx's
    // player loop.
    struct CVisionArg5 {
        f32 f[5];
    };

    class CVisionSub {
    public:
        u32 mActorId;          // 0x00 object id of the actor whose art is foreseen (0 = free record)
        u32 mTargetId;         // 0x04 object id of its target
        u32 field_08;          // 0x08
        CAttackParam* mArts;   // 0x0C foreseen art
        CActorMove mMove;      // 0x10
        CActorMove mMoves[10];  // 0xCC
        u32 mFlags;            // 0x824
        u32 mStatusIds[2];     // 0x828
        f32 mTimeMax;          // 0x830 cast time the countdown started from (getRatio divides by it)

        CVisionSub() {
            mFlags = 0;
            reset();
        }

        // Defined in kyoshin/cf/code_800F42AC.cpp.
        f32 getTimeLeft();
        f32 getRatio();
        void reset();
        int getVisionDamage();
        int isDistinctFrom(CfObjectActor* actor);
        int decodeFlagPriority();
        CAttackParam* getArts();
        CAttackParam* getOptArts();
        // name-guess: isOwner. The vision belongs to the actor with this id.
        bool isOwner(u32 id) const { return mActorId == id; }
    };

    // Member-function pointer triplet (ptmf) at CVision+0x261B8.
    struct CVisionPtmf {
        u32 mPfn;    // 0x00
        u32 mObj;    // 0x04
        u32 mDelta;  // 0x08
    };


    // One of the 0x4818-byte members of CVision::mSlots: a standalone copy
    // of an actor's battle parameters (the same component types as
    // CActorParam). Its members construct in declaration order. The members at the end are named after the
    // members of the actor they are copied from.
    class CVisionSlot {
    public:
        // us-801a4acc / us-801a4df0: inline; retail emits both right after
        // CVision::CVision (their first use, the mSlots array ctor), ahead of
        // the fixed_ring dtor.
        CVisionSlot() {
            reset();
        }
        ~CVisionSlot() {}

        void reset() {
            mAttackTimer = 0.0f;
            mFaintGauge = 0;
            mDownGauge = 0;
            mLastTargetId = 0;
            mTargetId = 0;
            mHeadAngle = 0.0f;
            mActionId = 0;
            mAnimTime = 0.0f;
            for (int i = 0; i < 2; i++) {
                mPartActionIds[i] = 0;
                mPartAnimTimes[i] = 0.0f;
                mPartMoveStates[i] = 0;
            }
        }

        CObjectState mState;            // 0x00
        CBattleState mBattleState;      // 0x10
        u32 unk15E4;                    // 0x15E4
        float mAttackTimer;                   // 0x15E8
        s16 mDownGauge;                 // 0x15EC
        s16 mFaintGauge;                // 0x15EE
        CActorStats mTableStats; // 0x15F0
        CActorStats mCurrentStats; // 0x1668
        CBattleStateEntryList mStatusEntries;  // 0x16E0
        CActorHateTable mHateTable; // 0x2C00
        u32 mTargetId;                     // 0x2CC0
        u32 mLastTargetId;                     // 0x2CC4
        CArtsSet mArtsSet;              // 0x2CC8
        CAttackSet mAttackSet;          // 0x3A20
        ml::CVec3 mPos;                 // 0x3D60 CfObject position
        float mHeadAngle;               // 0x3D6C
        ml::CVec3 mAnimPos;             // 0x3D70 anim target's mVelocity (setAnimVelocity)
        ml::CVec3 mWallDir;        // 0x3D7C anim target's mWallDir
        float mFallStartY;                   // 0x3D88 anim target's mFallStartY
        CAIActionSlotQueue mActionQueue;     // 0x3D8C queued AI action slots
        CAIActionSlot mCurrentAction;          // 0x3F9C
        s32 mActionId;                     // 0x3FBC anim id of the primary anim target
        float mAnimTime;                   // 0x3FC0
        s32 mMoveState;                     // 0x3FC4 its anim counter (mMoveState)
        CActorMove mMoves[10]; // 0x3FC8
        CActorMove mMoveSnapshot; // 0x4720
        u32 mMoveIndex;                 // 0x47DC
        u32 mActionNo;                  // 0x47E0
        u32 mDamageVariant;             // 0x47E4
        s32 mActBranch;                 // 0x47E8 of the staging move
        CTensionGauge mTension;         // 0x47EC
        u32 mPartActionIds[2];                  // 0x4800 anim ids of the two sub anim targets
        float mPartAnimTimes[2];                // 0x4808 their anim times
        s32 mPartMoveStates[2];                  // 0x4810 their anim counters
    };

    //size: 0x2623C
    class CVision : public IObjectInfo {
    public:
        // Vision state handler, installed with setState and run every frame
        // by driveVisionRingFx.
        typedef void (CVision::*StateFunc)();

        CVision();
        virtual ~CVision();
        virtual void releaseEffect(CfObjectEff* eff);                               //0x0C
        virtual int tryEngageVisionCutscene(CfObjectActor* obj, CActorMove* move); //0x10
        virtual int setupVisionEngagement(CfObjectActor* obj, CfObjectActor* obj2);  //0x14
        virtual void driveVisionFxUpdates();                                        //0x18
        virtual void checkVisionCallbackState();                                    //0x1C
        virtual void teardownVisionFx(int releaseFx);                               //0x20
        virtual void detachVisionEffect(CfObjectEff* eff);                        //0x24
        virtual void matchVisionModelCallback(CfObjectActor* obj, CfObjectActor* other);     //0x28
        virtual void createVisionEffect(int index);                                 //0x2C
        virtual void clearVisionEffect(int index);                                  //0x30
        virtual void clearAllVisionEffects();                                       //0x34
        void setEffectScale(u32 active);
        int installVisionStateCallback(CfObjectActor* obj);
        void routeVisionSlotFx(CVisionSub* slot, int mode, int voiceEnabled, cf::CfObjectActor* voiceActor);
        void driveVisionRingFx();
        // The engaged pair record, or NULL when no vision is active.
        CVisionSub* getActiveSub();
        CVisionSub* findSub(u32 id) {
            for (int i = 0; i < 4; i++) {
                if (sub[i].isOwner(id)) {
                    return &sub[i];
                }
            }
            return 0;
        }

        // State handlers (installed through setState).
        void openVisionPairEngage();
        void manageVisionPlayerCallbacks();
        void openVisionForPairs();
        void runVisionIdleWindows();
        void resumeVisionFromFader();
        void checkSecondFusionVision();
        void showSecondFusionVision();
        void runVisionTierWindows();
        void gateVisionByFusionParam();
        void forwardVisionShowRequests();
        void runVisionResetWindows();
        void evalVisionTrigger();
        void pollVisionSlots();
        void manageVisionSlotFx(cf::CfObjectActor* actor, const cf::CBattleStateEntry* entry);
        void driveSubVisionFx();

        // name-guess: setState. Switches the state handler and restarts the
        // state clock from the current time.
        void reset();

        void setState(StateFunc state) {
            mState = state;
            mStateTime = 0.0f;
            mStateStart = mTime;
            if (state) {
            }
        }

        // name-guess: isState.
        bool isState(StateFunc state) const { return mState == state; }

        // name-guess: isStateTimeReached. True on the frame the time spent in
        // the current state reaches `time`.
        bool isStateTimeReached(f32 time) const {
            if (mPrevTime - mStateStart <= time && time < mTime - mStateStart) {
                return true;
            }
            return false;
        }

        //0x0: vtable
        //0x0-4: IObjectInfo
        CVisionSub sub[4]; //0x04 (4 x 0x834 bytes, ends 0x20D4)
        CVisionSlot mSlots[8]; //0x20D4 (0x240C0 bytes, ends 0x26194)
        f32 mTime; //0x26194 name-guess (all four): the clock of the visions, in seconds
        f32 mPrevTime; //0x26198 the clock one frame earlier
        f32 mStateTime; //0x2619C
        f32 mStateStart; //0x261A0 the clock when setState installed the state
        u8 field_261A4; //0x261A4
        u8 unk261A5[3]; //0x261A5
        CfObjectEff* mEffects[4]; //0x261A8 (four vision effects; their mListener points back here)
        StateFunc mState; //0x261B8
        mtl::fixed_ring<CVisionTileTimer, 8> mTileTimers; //0x261C4 (size 0x70)
        u16 unk26234; //0x26234 (battle-move serial)
        u8 unk26236[2]; //0x26236
        f32 unk26238; //0x26238 (ends 0x2623C)
    };

}

// Save an actor's battle state into a vision slot, and restore it (CfObjectActor.cpp).
void Vision_CopyEngageActor(cf::CfObjectActor* obj, cf::CVisionSlot* dst);
void Vision_CopyFxActor(cf::CfObjectActor* obj, cf::CVisionSlot* src);

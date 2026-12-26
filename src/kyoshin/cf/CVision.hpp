#pragma once

#include <types.h>
#include "monolib/util/fixed_ring.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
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



    // 5-float argument block; f[4] is also the scale in routeSlotFx's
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
        u32 mFlags;            // 0x824 VisionFlag
        u32 mStatusIds[2];     // 0x828
        f32 mTimeMax;          // 0x830 cast time the countdown started from (getRatio divides by it)

        // name-guess: bits of mFlags, named after their use.
        enum VisionFlag {
            VISION_ATTACKER_DEAD = 0x1, // VisionChange 5 to 1
            VISION_ATTACKER_STOPPED = 0x2,
            VISION_NEW_TARGET = 0x4,
            VISION_NEW_DAMAGE = 0x8,
            VISION_WENT_DOWN = 0x10,
            VISION_TILE_1_TURNED = 0x20, // the tile of the degree has turned over
            VISION_TILE_2_TURNED = 0x40,
            VISION_TILE_3_TURNED = 0x80,
            VISION_TILE_4_TURNED = 0x100,
            VISION_TILE_5_TURNED = 0x200,
            VISION_TARGET_DIES = 0x400,
            VISION_CHANGED = 0x4000,
            VISION_TIME_OVER = 0x10000,
            VISION_FATAL = 0x20000, // art with ARTS_FLAG_FATAL_VISION
            VISION_ZEAL = 0x40000, // of four single enemies, opens the zeal menu
            VISION_ZEAL_DONE = 0x80000, // the zeal menu closed with result 1 or 2
            VISION_CARRIED_OUT = 0x100000 // the foreseen attack has started
        };

        CVisionSub() {
            mFlags = 0;
            reset();
        }

        // Defined in kyoshin/cf/CVisionSub.cpp.
        f32 getTimeLeft();
        f32 getRatio();
        void reset();
        int getVisionDamage();
        bool isDistinctFrom(CfObjectActor* actor);
        int decodeFlagPriority();
        CAttackParam* getArts();
        CAttackParam* getOptArts();
        // name-guess: isOwner. The vision belongs to the actor with this id.
        bool isOwner(u32 id) const { return mActorId == id; }
    };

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
        // Inline: both copies stand behind the constructor of CVision, which uses them first.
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
        u32 pad_15E4;                   // 0x15E4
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
        // by driveRingFx.
        typedef void (CVision::*StateFunc)();

        CVision();
        virtual ~CVision();
        virtual void releaseEffect(CfObjectEff* eff);                               //0x0C
        virtual int tryEngageCutscene(CfObjectActor* obj, CActorMove* move); //0x10
        virtual int setupEngagement(CfObjectActor* obj, CfObjectActor* obj2);  //0x14
        virtual void driveFxUpdates();                                        //0x18
        virtual void checkCallbackState();                                    //0x1C
        virtual void teardownFx(int releaseFx);                               //0x20
        virtual void detachEffect(CfObjectEff* eff);                        //0x24
        virtual void onHit(CfObjectActor* obj, CfObjectActor* other);     //0x28
        virtual void createEffect(int index);                                 //0x2C
        virtual void clearEffect(int index);                                  //0x30
        virtual void clearAllEffects();                                       //0x34
        void setEffectScale(u32 active);
        int installStateCallback(CfObjectActor* obj);
        // name-guess: what changed a vision, see routeSlotFx.
        enum VisionChange {
            CHANGE_NONE = 0,
            CHANGE_WENT_DOWN = 1, // the attacker or its target
            CHANGE_DAMAGE = 2, // other damage or statuses
            CHANGE_TARGET = 3,
            CHANGE_STOPPED = 4, // the attacker
            CHANGE_DEAD = 5 // the attacker
        };

        void routeSlotFx(CVisionSub* slot, int mode, int voiceEnabled, cf::CfObjectActor* voiceActor);
        void driveRingFx();
        // The engaged pair record, or NULL when no vision is active.
        CVisionSub* getActiveSub();
        CVisionSub* findSub(u32 id) {
            for (int i = 0; i < 4; i++) {
                if (sub[i].isOwner(id)) {
                    return &sub[i];
                }
            }
            return nullptr;
        }

        // State handlers (installed through setState).
        void showStill();
    void openPairEngage();
        void managePlayerCallbacks();
        void openForPairs();
        void runIdleWindows();
        void resumeFromFader();
        void checkSecondFusion();
        void showSecondFusion();
        void runTierWindows();
        void gateByFusionParam();
        void forwardShowRequests();
        void runResetWindows();
        void resumeBattle();
        void pollSlots();
        void manageSlotFx(cf::CfObjectActor* actor, const cf::CBattleStateEntry* entry);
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

        CVisionSub sub[4]; //0x04 (4 x 0x834 bytes, ends 0x20D4)
        CVisionSlot mSlots[8]; //0x20D4 (0x240C0 bytes, ends 0x26194)
        f32 mTime; //0x26194 name-guess (all four): the clock of the visions, in seconds
        f32 mPrevTime; //0x26198 the clock one frame earlier
        f32 mStateTime; //0x2619C
        f32 mStateStart; //0x261A0 the clock when setState installed the state
        u8 mChainStarted; // 0x261A4 a chain attack was started during this vision
        u8 pad_261A5[3]; //0x261A5
        CfObjectEff* mEffects[4]; //0x261A8 (four vision effects; their mListener points back here)
        StateFunc mState; //0x261B8
        mtl::fixed_ring<CVisionTileTimer, 8> mTileTimers; //0x261C4 (size 0x70)
        u16 mNextMoveSerial; // 0x26234 CActorMove::mSerial of the next move
        u8 pad_26236[2]; //0x26236
        f32 mCleanUpTimer; // 0x26238 seconds since CBattleManager::update last removed actors that left
    };

}


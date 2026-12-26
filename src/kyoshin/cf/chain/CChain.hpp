#pragma once

#include <types.h>
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainMember.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/chain/CChainTime.hpp"
#include "kyoshin/cf/chain/CChainChance.hpp"
#include "kyoshin/cf/chain/CChainCombo.hpp"
#include "kyoshin/menu/CBattleChainMenuState.hpp"
#include "kyoshin/CChainCamera.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"


namespace cf {

    enum CChainHeadState {
        CHAIN_STATE_IDLE = 0, // no chain running
        CHAIN_STATE_START = 1,
        CHAIN_STATE_LINK_SCAN = 2,
        CHAIN_STATE_LINK_CHECK = 3,
        CHAIN_STATE_ADVANCE_LINK = 4,
        CHAIN_STATE_TRY_EXTEND = 5,
        CHAIN_STATE_EXTEND = 6,
        CHAIN_STATE_LINK_ACCEPT = 7,
        CHAIN_STATE_LINK_TIMER_A = 8,
        CHAIN_STATE_LINK_TIMER_B = 9,
        CHAIN_STATE_SET_TIMERS = 10,
        CHAIN_STATE_DRIVE_EXTEND = 11,
        CHAIN_STATE_WAIT_VOICE = 12,
        CHAIN_STATE_MEMBER_ADVANCE = 13,
        CHAIN_STATE_MEMBER_RELINK = 14,
        CHAIN_STATE_MEMBER_SWITCH = 15,
        CHAIN_STATE_CHANCE_ROLL = 16,
        CHAIN_STATE_ACTION_SELECT = 17,
        CHAIN_STATE_TALENT_TIMER = 18,
        CHAIN_STATE_TARGET_STATUS = 19,
        CHAIN_STATE_ACTION_CHECK = 20,
        CHAIN_STATE_ARTS_CHECK = 21,
        CHAIN_STATE_COUNTER_DRAIN = 22,
        CHAIN_STATE_CANCEL = 23,
        CHAIN_STATE_END_VOICES = 24,
        CHAIN_STATE_END_VOICES_LAST = 25,
        CHAIN_STATE_TEARDOWN = 26,
    };

    //size: 0x1F0C?
    class CChain {
    public:
        CChain();
        void addDamage(cf::CfObjectActor* target, float damage); // name-guess
        void StartArtsCombo(cf::CfObjectActor* target);
        void tick();
        // Whether a chain is running and its members are not leaving yet. The constant stands first so that
        // the two compares stay apart. name-guess
        bool isRunning() const {
            bool ok = false;
            if (CHAIN_STATE_START <= mHead.mState && mHead.mState <= CHAIN_STATE_END_VOICES) ok = true;
            return ok;
        }
        // name-guess
        bool isTryExtend() const {
            if (isRunning() && mHead.mState == CHAIN_STATE_TRY_EXTEND) return true;
            return false;
        }
        // name-guess: the inline helpers of tick.
        CChainActor* getCurrentActor() { return mChainMember.getActor(mHead.mMemberIndex); }
        CfObjectActor* getMemberObject(int index) {
            CChainActor* actor = mChainMember.getActor(index);
            return actor != nullptr ? actor->mObj : nullptr;
        }
        CfObjectActor* getCurrentObject() { return getMemberObject(mHead.mMemberIndex); }
        s8 getNextIndex() { return mChainMember.stepIndex(mHead.mMemberIndex, mHead.mIsBackward); }
        // Points every member at the actor's target.
        void setTargetIds(CChainActor* actor) { mChainMember.setTargetIds(actor->getTargetId()); }
        inline bool isChainBroken();
        inline void endChain();
        bool isActing(); // name-guess: a member is carrying out its art
        void advanceLink();
        void discardVoice();
        void TryExtend();
        void driveExtend();
        int tryActivate(cf::CfObjectActor* starter);
        int CheckActivateReady(cf::CfObjectActor* starter);
        bool isValid(CfObjectActor* actor, int sharlaToo);
        int ScanGimmickArts();
        int ProbeActorReady(CfObjectActor* target);

        // Whether a chain is running and its members are not leaving yet.
        bool isActive() {
            bool ok = false;
            if (cf::CHAIN_STATE_START <= mHead.mState &&
                mHead.mState <= cf::CHAIN_STATE_END_VOICES) {
                ok = true;
            }
            return ok;
        }

        // State of the running chain. name-guess, except mTargetId.
        struct CChainHeadFields {
            s8 mMemberIndex;     //0x0 member that has its turn
            s8 mLastMemberIndex; //0x1 member before, -1 in the first turn
            u8 mState;           //0x2 CChainHeadState
            u8 mHasHit;          //0x3 the art of this turn has hit
            u8 mIsLastHit;       //0x4 and that was its last hit
            u8 mIsBackward;      //0x5 the turns go round the other way
            u8 mIsWaiting;       //0x6 the member has not settled yet
            u8 mIsFirstRound;    //0x7
            u8 mIsPcChain;       //0x8 chain of the party, not of enemies
            u8 mIsArtUnusable;   //0x9 the art fails isArtsUsable(mStType, 1); picks the damage bonus
            u8 mIsTimedOut;      //0xA no art was usable in this turn
            u8 pad_0B;           //0xB
            u32 mTargetId;       //0xC object id
            bool mIsTalentTurn;  //0x10 the member uses its talent art
            u8 pad_11[3];        //0x11
            f32 mHeading;        //0x14 of the member, to see that it has settled
        };
        void reset();
        void addActor(CfObjectActor* actor);
        void RegisterCombo(CfObjectActor* target);
        void NotifyStateChange(cf::CfObjectActor* obj);
        bool ValidateTarget(CfObjectActor* target);
        bool HasMemberEntry(CfObjectActor* target);
        bool isLeaderTalentTurn(CfObjectActor* target);  // name-guess

        CChainHeadFields mHead; //0x0
        CChainActorList mChainActorList; //0x18
        CChainMember mChainMember; //0x1DC8
        CChainTimer mChainTimer1; //0x1EB4
        CChainTimer mChainTimer2; //0x1EBC
        CChainTime mChainTime; //0x1EC4
        CChainChance mChainChance; //0x1EDC
        CChainCombo mChainCombo; //0x1EF4
        CBattleChainMenuState mChainMenu; //0x1F0C
        CChainCamera mCamera; //0x1F14
        void UpdatePerFrame();
    };

}

#include "kyoshin/cf/chain/CChainApi.hpp"

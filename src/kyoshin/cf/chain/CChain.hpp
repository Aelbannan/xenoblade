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

    enum ChainState {
        CHAIN_STATE_IDLE = 0, // no chain running
        CHAIN_STATE_START = 1,
        CHAIN_STATE_WAIT_READY = 2,
        CHAIN_STATE_TURN_START = 3,
        CHAIN_STATE_PC_TURN_START = 4,
        CHAIN_STATE_PC_SELECT = 5,
        CHAIN_STATE_ENE_TURN_START = 6,
        CHAIN_STATE_ENE_WAIT_ARTS = 7,
        CHAIN_STATE_ENE_WAIT = 8,
        CHAIN_STATE_ENE_SLOW = 9,
        CHAIN_STATE_ARTS_START = 10,
        CHAIN_STATE_ARTS_RUN = 11,
        CHAIN_STATE_WAIT_VOICE = 12,
        CHAIN_STATE_TURN_END = 13,
        CHAIN_STATE_CALL_NEXT = 14,
        CHAIN_STATE_WAIT_CALL = 15,
        CHAIN_STATE_CHANCE_ROLL = 16,
        CHAIN_STATE_CHANCE_BUTTON = 17,
        CHAIN_STATE_MONADO_START = 18,
        CHAIN_STATE_MONADO_WAIT = 19,
        CHAIN_STATE_RETARGET_START = 20,
        CHAIN_STATE_RETARGET_WAIT = 21,
        CHAIN_STATE_SHOW_TOTAL = 22,
        CHAIN_STATE_WAIT_END = 23,
        CHAIN_STATE_END_VOICES = 24,
        CHAIN_STATE_END_VOICES_LAST = 25,
        CHAIN_STATE_TEARDOWN = 26,
    };

    //size: 0x1F0C?
    class CChain {
    public:
        CChain();
        void addDamage(cf::CfObjectActor* target, float damage); // name-guess
        void onArtsStart(cf::CfObjectActor* target);
        void tick();
        // Whether a chain is running and its members are not leaving yet. The constant stands first so that
        // the two compares stay apart. name-guess
        bool isRunning() const {
            bool ok = false;
            if (CHAIN_STATE_START <= mHead.mState && mHead.mState <= CHAIN_STATE_END_VOICES) ok = true;
            return ok;
        }
        // name-guess
        bool isSelectingArts() const {
            if (isRunning() && mHead.mState == CHAIN_STATE_PC_SELECT) return true;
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
        void startPcTurn();
        void discardVoice();
        void selectArts();
        void waitArtsEnd();
        int tryActivate(cf::CfObjectActor* starter);
        int CheckActivateReady(cf::CfObjectActor* starter);
        bool isArtsBlocked(CfObjectActor* actor, int isTalent);
        int isKillingArtsRunning();
        int isKeptAlive(CfObjectActor* target);

        // State of the running chain. name-guess, except mTargetId.
        struct CChainHeadFields {
            s8 mMemberIndex;     //0x0 member that has its turn
            s8 mLastMemberIndex; //0x1 member before, -1 in the first turn
            u8 mState;           //0x2 ChainState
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
        void onHit(CfObjectActor* target);
        void removeObject(cf::CfObjectActor* obj);
        bool canAct(CfObjectActor* target);
        bool isMember(CfObjectActor* target);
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

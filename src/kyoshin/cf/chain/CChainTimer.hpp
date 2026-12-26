#pragma once

#include <types.h>
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/chain/CChainTime.hpp"
#include "kyoshin/cf/chain/CChainTemp.hpp"
#include "kyoshin/cf/chain/CChainBattleObj.hpp"
#include "kyoshin/cf/util/Flusher.hpp"
#include <nw4r/math/math_types.h>

namespace cf {
    //size: 0x8
    class CChainTimer {
    public:
        s16 mFrames;      // 0x0 frames left
        u8 pad_02[2];
        CChainTimer() {
            mFrames = 0;
        }
        virtual ~CChainTimer(){}
    };

    // The warning of a vision: the player tells another party member what will happen, who gets one turn while time
    // stands still (CBattleManager::mVisionTell). Not a chain attack, but it shares its parts. Size 0xA4.
    // name-guess: the class after its voice, CVS_THREAD_VISION_TELL; the members are named by use.
    class CVisionTell {
    public:
        // name-guess: values of mState.
        enum State {
            STATE_IDLE = 0,
            STATE_START = 1,
            STATE_CHOOSE_ARTS = 2,
            STATE_END = 3
        };

        CVisionTell();

        void reset();
        void update();
        void raiseDamage(CfObjectActor* obj);
        void advance();
        void setActive(int active);
        int start(CfObjectActor* caller, CfObjectActor* actor, u32 targetId);
        bool isArtsBlocked(CfObjectActor* obj, int isTalent, int slot) const;
        bool canStart(CfObjectActor* obj);
        bool isUsable(CfObjectActor* obj);
        bool hasUsableArts(CfObjectActor* obj, int needTp);

        // name-guess: whether such a turn is running.
        bool isRunning() const { return mState != 0; }

        s16 mState;                   // 0x0 0 idle, 1 start, 2 choosing the art, 3 end
        u8 pad_02[2];                 // 0x2
        CfObjectActor* mCaller;       // 0x4 member that gives the order
        CfObjectActor* mActor;        // 0x8 member that gets the turn
        u32 mTargetId;                // 0xC object id
        Flusher<CfObjectActor> mWave; // 0x10 makes mActor flash
        CChainTemp mChainTemp;        // 0x1C recast times of mActor
        CChainTime mChainTime;        // 0x84
        CChainTimer mChainTimer;      // 0x9C
    };
}

#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

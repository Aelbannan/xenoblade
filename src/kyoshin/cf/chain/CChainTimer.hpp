#pragma once

#include <types.h>
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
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
        u8 unk2[2];
        //0x4: vtable
        CChainTimer() {
            mFrames = 0;
        }
        virtual ~CChainTimer(){}
    };


    // One turn given to another party member while time stands still
    // (CBattleManager::mChainState). Not a chain attack, but it shares its parts.
    // name-guess: the members are named by use. Size 0xA4.
    class CChainState {
    public:
        CChainState();

        void Tmr_Reset();
        void Tmr_Update();
        void Tmr_CheckArts(CfObjectActor* obj);
        void Tmr_Advance();
        void Tmr_SetActive(int val);
        int Tmr_Start(CfObjectActor* p1, CfObjectActor* p2, u32 actorId);
        int Tmr_GateArts(CfObjectActor* obj, int flag, int cnt) const;
        int Tmr_StartUsable(CfObjectActor* obj);
        int Tmr_IsUsable(CfObjectActor* obj);
        int Tmr_ScanUsable(CfObjectActor* obj, int flag);

        // name-guess: whether such a turn is running.
        bool isRunning() const { return mState != 0; }

        s16 mState;                   // 0x0 0 idle, 1 start, 2 choosing the art, 3 end
        u8 unk2[2];                   // 0x2
        CfObjectActor* mCaller;       // 0x4 member that gives the order
        CfObjectActor* mActor;        // 0x8 member that gets the turn
        u32 mTargetId;                // 0xC object id
        Flusher<CfObjectActor> mWave; // 0x10 makes mActor flash
        CChainTemp mChainTemp;        // 0x1C recast times of mActor
        CChainTime mChainTime;        // 0x84
        CChainTimer mChainTimer;      // 0x9C
    };
}

#include "kyoshin/code_8025FB10.hpp"

// TU-private imports for kyoshin/cf/chain/CChainTimer.cpp (moved out of the public
// CChainTimer.hpp, which keeps the classes).

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)

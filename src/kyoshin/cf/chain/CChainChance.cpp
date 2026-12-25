#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/chain/CChainChance.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
// NOTE: CfObjectActor.hpp deliberately not included - it drags in
// CAIAction.hpp whose C-linkage import decls (testActorStatus/CtrlObjectParam_GetCharEntry)
// conflict with the owner declarations in CfMapItemManager.hpp.
namespace cf { class CfObjectActor; }
#include "kyoshin/cf/chain/CChainCombo.hpp"
#include "kyoshin/menu/CMenuBattleChain.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/math/Random.hpp"
#include <new>
#include <cstring>
#include "kyoshin/cf/chain/CChainActorListImports.hpp"
#include "kyoshin/cf/chain/CChainCombo.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// Members that had their turn in the running chain.
static int sChainActorEventCount = 1;

// Base chance by tension level.
static const u16 sStatusChanceTable[8] = { 0, 15, 20, 25, 30 };
// Playback rate of the chain sound per step.
static const f32 sChainSoundRates[4] = { 1.0f, 1.2f, 1.4f, 1.6f };

// Counts the chains the party has started and reports the 1st, 50th, 200th and 1000th.
void Chain_EmitThresholdEvents(cf::CfObjectActor* actor) {
    if (actor->cf::CfObject::mKindFlags & cf::CfObject::KIND_PC) {
        u32 v = SysWinLog_BumpEventValue(0x2f, 1);
        if (v >= 1) {
            SysWinLog_QueueEvent(0x2f);
        }
        if (v >= 0x32) {
            SysWinLog_QueueEvent(0x30);
        }
        if (v >= 0xc8) {
            SysWinLog_QueueEvent(0x31);
        }
        if (v >= 0x3e8) {
            SysWinLog_QueueEvent(0x32);
        }
        sChainActorEventCount = 1;
    }
}


// Reports a total damage above 3000, 30000 and 100000.
void Chain_EmitTallyEvents(unsigned int param) {
    if (param >= 0xBB8) {
        SysWinLog_QueueEvent(0x33);
    }
    if (param >= 0x7530) {
        SysWinLog_QueueEvent(0x34);
    }
    if (param >= 0x186A0) {
        SysWinLog_QueueEvent(0x35);
    }
}


void Chain_EmitCountEvents(cf::CfObjectActor* actor) {
    if (actor->cf::CfObject::mKindFlags & cf::CfObject::KIND_PC) {
        sChainActorEventCount++;
        if (sChainActorEventCount >= 4) {
            SysWinLog_QueueEvent(0x36);
        }
        if (sChainActorEventCount >= 5) {
            SysWinLog_QueueEvent(0x37);
        }
    }
}



void cf::CChainChance::reset() {
    mWait.mFrames = 0;
    mRollCount = 0;
    mSoundStep = 0;
    mIsPerfect = 0;
}


// Each time the wait runs out: plays the next, higher sound of the roll.
void cf::CChainChance::tickCount() {
    int flag;
    s16 count = mWait.mFrames;
    if (count < 1) {
        flag = 0;
    } else {
        count--;
        mWait.mFrames = count;
        flag = count <= 0;
    }
    if (flag != 0) {
        float snd = sChainSoundRates[mSoundStep];
        CUICfManager::queueZealMenu(3, snd);
        int nextB = mRollCount + 1;
        int nextA = mSoundStep + 1;
        mSoundStep = nextA;
        mRollCount = nextB;
        if ((s16)nextA >= 4) mSoundStep = 3;
    }
}


// Rolls whether the chain goes on; if so, waits 10 frames before the sounds.
int cf::CChainChance::rollActivation(cf::CfObjectActor* target, cf::CfObjectActor* source) {
    if (checkChanceRoll(target, source) != 0) {
        chainResolveMemberPtr(0xc3, 0);
        mWait.mFrames = 0xa;
        return 1;
    }
    return 0;
}


// Rolls whether the chain goes on from objA to objB. The chance is the sum of a base by the tension of objA,
// its status value 0x6B, 20 points after a perfect button press (used up here), and the affinity of the
// pair: up to 30 points for the first 5000, then up to 20 for the rest.
int cf::CChainChance::checkChanceRoll(cf::CfObjectActor* objA,
                                      cf::CfObjectActor* objB) {
    if (mRollCount >= 15) {
        return 0;
    }
    u16 base = sStatusChanceTable[objA->getTensionLevel()];
    u16 affinity = cf::CfGameManager::getAffinity(objA->mDataIndex, objB->mDataIndex);
    u16 capped = affinity;
    u16 bonus = objA->getStatusTable() != 0
                    ? objA->getStatusTable()->SumValues(0x6b)
                    : 0;
    int step = mIsPerfect ? 20 : 0;
    mIsPerfect = 0;

    if (affinity > 5000) {
        capped = 5000;
    }
    int total = bonus;
    total += base;
    u16 chance = step + total + (int)(30.0f * capped / 5000.0f);
    if (affinity > 5000) {
        u16 rest = affinity - 5000;
        chance = chance + (int)(20.0f * rest / 5000.0f);
    }
    return ml::math::mtRand(100) < chance;
}


// Reads the button of the burst affinity prompt. Returns whether it was pressed; *out is the result.
int cf::CChainChance::readButton(u8* out){
    if (mWait.mFrames > 0) return 0;
    CMenuZeal* sel = GetZealObjPtr();
    if (sel == 0) {
        *out = 0;
        return 1;
    }
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 bit = (cf::CfGameManager::isClassicController(-1) != 0)
                  ? (pad->mPressedButtonFlags >> 22) & 1
                  : (pad->mPressedButtonFlags >> 5) & 1;
    if (bit != 0) {
        int action = sel->getZealResult();
        switch (action) {
        default:
            mIsPerfect = 0;
            *out = 0;
            return 1;
        case 1:
            chainResolveMemberPtr(0xca, 0);
            mIsPerfect = 0;
            *out = 1;
            return 1;
        case 2:
            chainResolveMemberPtr(0xc9, 0);
            mIsPerfect = 1;
            *out = 1;
            return 1;
        }
    }
    return 0;
}

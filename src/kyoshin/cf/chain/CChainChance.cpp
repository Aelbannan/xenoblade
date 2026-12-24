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

// Successful chains in a row since the last threshold report.
static int sChainActorEventCount = 1;

// Base chance per number of statuses on the target.
static const u16 sStatusChanceTable[8] = { 0, 15, 20, 25, 30 };
// Playback rate of the chain sound per step.
static const f32 sChainSoundRates[4] = { 1.0f, 1.2f, 1.4f, 1.6f };

// When the chain flag bit 1 is set, query a value and emit threshold events.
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


// Emits chain-tally threshold events based on the accumulated counter.
// Thresholds 0xBB8/0x7530/0x186A0 queue SysWin events 0x33/0x34/0x35.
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



// Resets the chain-chance state: clears the chain count, both step counters
// and the step flag byte.
void cf::CChainChance::reset() {
    mTimer.unk0 = 0;
    mField08 = 0;
    mField0A = 0;
    mField0C = 0;
}


// Decrements the chain count; plays the indexed chain sound at the wrap
// point and advances the step counters (field_8 / field_A wraps at 4).
void cf::CChainChance::tickCount() {
    int flag;
    s16 count = mTimer.unk0;
    if (count < 1) {
        flag = 0;
    } else {
        count--;
        mTimer.unk0 = count;
        flag = count <= 0;
    }
    if (flag != 0) {
        float snd = sChainSoundRates[mField0A];
        CUICfManager::queueZealMenu(3, snd);
        // Both counters are read before either store; the wrap check uses
        // the already-updated field0A value.
        int nextB = mField08 + 1;
        int nextA = mField0A + 1;
        mField0A = nextA;
        mField08 = nextB;
        if ((s16)nextA >= 4) mField0A = 3;
    }
}


// Rolls the chain activation; on success sets the chain count to 0xa.
// The roll takes this call's own (this, target, source) unchanged, so no
// argument moves precede the bl.
int cf::CChainChance::rollActivation(cf::CfObjectActor* target, cf::CfObjectActor* source) {
    if (checkChanceRoll(target, source) != 0) {
        chainResolveMemberPtr(0xc3, 0);
        mTimer.unk0 = 0xa;
        return 1;
    }
    return 0;
}


// Rolls the dice on continuing the chain from @p objA to @p objB. The chance is
// the sum of a base per status on objA, objA's status table entry 0x6B, 20
// points when the step flag is set (it is consumed), and the affinity of the
// pair: up to 30 points for the first 5000, then up to 20 for the rest.
int cf::CChainChance::checkChanceRoll(cf::CfObjectActor* objA,
                                      cf::CfObjectActor* objB) {
    if (mField08 >= 15) {
        return 0;
    }
    u16 base = sStatusChanceTable[objA->getTensionLevel()];
    u16 affinity = cf::CfGameManager::getTableValueByPair(objA->mDataIndex, objB->mDataIndex);
    u16 capped = affinity;
    u16 bonus = objA->getStatusTable() != 0
                    ? objA->getStatusTable()->SumValues(0x6b)
                    : 0;
    int step = mField0C ? 20 : 0;
    mField0C = 0;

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


// Reads the current pad press. If a chain-trigger button is held, performs the
// action selected by getZealResult; writes result to *out and returns 1.
int cf::CChainChance::readPadAction(u8* out){
    if (mTimer.unk0 > 0) return 0;
    CMenuZeal* sel = GetZealObjPtr();
    if (sel == 0) {
        *out = 0;
        return 1;
    }
    CPad* pad = cf::CfGameManager::getCurrentPad();
    // The chain-trigger pad bit depends on controller type (classic vs wii).
    u32 bit = (cf::CfGameManager::isClassicController(-1) != 0)
                  ? (pad->mPressedButtonFlags >> 22) & 1
                  : (pad->mPressedButtonFlags >> 5) & 1;
    if (bit != 0) {
        int action = sel->getZealResult();
        switch (action) {
        default:
            mField0C = 0;
            *out = 0;
            return 1;
        case 1:
            chainResolveMemberPtr(0xca, 0);
            mField0C = 0;
            *out = 1;
            return 1;
        case 2:
            chainResolveMemberPtr(0xc9, 0);
            mField0C = 1;
            *out = 1;
            return 1;
        }
    }
    return 0;
}

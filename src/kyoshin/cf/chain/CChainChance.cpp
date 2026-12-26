#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/chain/CChainChance.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/chain/CChain.hpp"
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
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// Members that had their turn in the running chain.
static int sChainActorEventCount = 1;

// Base chance by tension level.
static const u16 sTensionChances[8] = { 0, 15, 20, 25, 30 };
// Speed of the button prompt: it is faster after each roll, up to the last.
static const f32 sChainPromptSpeeds[4] = { 1.0f, 1.2f, 1.4f, 1.6f };

// Counts the chains the party has started and reports the 1st, 50th, 200th and 1000th.
void emitChainThresholdEvents(cf::CfObjectActor* actor) {
    if (actor->cf::CfObject::mKindFlags & cf::CfObject::KIND_PC) {
        u32 v = addAwardProgress(AWARD_CHAINS_1, 1);
        if (v >= 1) {
            raiseAward(AWARD_CHAINS_1);
        }
        if (v >= 50) {
            raiseAward(AWARD_CHAINS_50);
        }
        if (v >= 200) {
            raiseAward(AWARD_CHAINS_200);
        }
        if (v >= 1000) {
            raiseAward(AWARD_CHAINS_1000);
        }
        sChainActorEventCount = 1;
    }
}


// Reports a total damage above 3000, 30000 and 100000.
void emitChainTallyEvents(unsigned int totalDamage) {
    if (totalDamage >= 3000) {
        raiseAward(AWARD_CHAIN_DAMAGE_3000);
    }
    if (totalDamage >= 30000) {
        raiseAward(AWARD_CHAIN_DAMAGE_30000);
    }
    if (totalDamage >= 100000) {
        raiseAward(AWARD_CHAIN_DAMAGE_100000);
    }
}


void emitChainCountEvents(cf::CfObjectActor* actor) {
    if (actor->cf::CfObject::mKindFlags & cf::CfObject::KIND_PC) {
        sChainActorEventCount++;
        if (sChainActorEventCount >= 4) {
            raiseAward(AWARD_CHAIN_LENGTH_4);
        }
        if (sChainActorEventCount >= 5) {
            raiseAward(AWARD_CHAIN_LENGTH_5);
        }
    }
}



void cf::CChainChance::reset() {
    mWait.mFrames = 0;
    mRollCount = 0;
    mSpeedStep = 0;
    mIsPerfect = 0;
}


// When the wait runs out: opens the button prompt, faster than the one before.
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
        float speed = sChainPromptSpeeds[mSpeedStep];
        CUICfManager::createZealMenu(CMenuZeal::KIND_CHAIN, speed);
        int nextB = mRollCount + 1;
        mSpeedStep++;
        mRollCount = nextB;
        if (mSpeedStep >= 4) mSpeedStep = 3;
    }
}


// Rolls whether the chain goes on; if so, the button prompt opens after 10 frames.
int cf::CChainChance::rollActivation(cf::CfObjectActor* target, cf::CfObjectActor* source) {
    if (checkChanceRoll(target, source) != 0) {
        chainStartEffect(0xc3, nullptr);
        mWait.mFrames = 0xa;
        return 1;
    }
    return 0;
}


// Rolls whether the chain goes on from objA to objB. The chance is the sum of a base by the tension of objA,
// its skill SKILL_CHAIN_CHANCE_UP, 20 points after a perfect button press (used up here), and the affinity of the
// pair: up to 30 points for the first 5000, then up to 20 for the rest.
int cf::CChainChance::checkChanceRoll(cf::CfObjectActor* objA,
                                      cf::CfObjectActor* objB) {
    if (mRollCount >= 15) {
        return 0;
    }
    u16 base = sTensionChances[objA->getTensionLevel()];
    u16 affinity = cf::CfGameManager::getAffinity(objA->mDataIndex, objB->mDataIndex);
    u16 capped = affinity;
    u16 bonus = objA->getSkillTable() != nullptr
                    ? objA->getSkillTable()->SumValues(cf::SKILL_CHAIN_CHANCE_UP)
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


// Reads the button of the prompt (CMenuZeal). Returns whether it was pressed; *out is the result.
int cf::CChainChance::readButton(u8* out){
    if (mWait.mFrames > 0) return 0;
    CMenuZeal* sel = CMenuZeal::getInstance();
    if (sel == nullptr) {
        *out = 0;
        return 1;
    }
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 bit = (cf::CfGameManager::isClassicController(-1))
                  ? (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1
                  : (pad->mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
    if (bit != 0) {
        int action = sel->getZealResult();
        switch (action) {
        default:
            mIsPerfect = 0;
            *out = 0;
            return 1;
        case CMenuZeal::RESULT_GOOD:
            chainStartEffect(0xca, nullptr);
            mIsPerfect = 0;
            *out = 1;
            return 1;
        case CMenuZeal::RESULT_BEST:
            chainStartEffect(0xc9, nullptr);
            mIsPerfect = 1;
            *out = 1;
            return 1;
        }
    }
    return 0;
}

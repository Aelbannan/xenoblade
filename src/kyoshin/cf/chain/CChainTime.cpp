// CChainTime - chain time management

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/chain/CChainTime.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/CVision.hpp"

cf::CChainTime::CChainTime() {
    mTimeScale = 1.0f;
    mShowEffect = 0;
    mIsPcChain = 1;
    mIsChanged = 1;
}

void cf::CChainTime::resetChainTime() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->refreshBattleActors(1.0f, 0x13);

    int effId = (mIsPcChain != 0) ? 0xB4 : 0xBB;
    mChainEffect.bindLink(0, effId, 0, 0, 0);

    mTimeScale = 1.0f;
    mShowEffect = 0;
    mIsPcChain = 1;
    mIsChanged = 1;
}

void startChainTimer(cf::CChainTime* chainTime, u8 val) {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->refreshBattleActors(1.0f, 0x13);

    int effId = (chainTime->mIsPcChain != 0) ? 0xB4 : 0xBB;
    chainTime->mChainEffect.bindLink(0, effId, 0, 0, 0);

    chainTime->mTimeScale = 1.0f;
    chainTime->mShowEffect = 0;
    chainTime->mIsChanged = 1;
    chainTime->mIsPcChain = val;
}

void tickChainTimer(cf::CChainTime* chainTime) {
    f32 timer = chainTime->mTimeScale;

    if (1.0f != timer) {
        if (chainTime->mShowEffect != 0) {
            f32 stopped = 0.0f;
            if (timer != stopped || chainTime->mChainEffect.mEffect != 0) {
                timer = chainTime->mTimeScale;
                if (timer <= 0.0f) {
                    chainUnbindMatchingObjects(0xB8, 0);
                    chainUnbindMatchingObjects(0xC1, 0);
                    chainUnbindMatchingObjects(0xC2, 0);
                    chainUnbindMatchingObjects(0xC9, 0);
                    chainUnbindMatchingObjects(0xCA, 0);
                }
                cf::CBattleManager* bm = cf::CBattleManager::getInstance();
                bm->refreshBattleActors(timer, 0x13);
            }
        } else {
            if (timer <= 0.0f) {
                chainUnbindMatchingObjects(0xB8, 0);
                chainUnbindMatchingObjects(0xC1, 0);
                chainUnbindMatchingObjects(0xC2, 0);
                chainUnbindMatchingObjects(0xC9, 0);
                chainUnbindMatchingObjects(0xCA, 0);
            }
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            bm->refreshBattleActors(timer, 0x13);
        }

        int effId = (chainTime->mIsPcChain != 0) ? 0xB4 : 0xBB;
        chainTime->mChainEffect.bindLink(chainTime->mShowEffect, effId, 0, 0, 0);
    } else {
        if (chainTime->mIsChanged != 0) {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            bm->refreshBattleActors(1.0f, 0x13);
        }

        int effId = (chainTime->mIsPcChain != 0) ? 0xB4 : 0xBB;
        chainTime->mChainEffect.bindLink(0, effId, 0, 0, 0);
    }

    chainTime->mIsChanged = 0;
}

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

void cf::CChainTime::reset() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_CHAIN);

    int effId = (mIsPcChain != 0) ? 0xB4 : 0xBB;
    mChainEffect.bindLink(0, effId, nullptr, nullptr, 0);

    mTimeScale = 1.0f;
    mShowEffect = 0;
    mIsPcChain = 1;
    mIsChanged = 1;
}

void cf::CChainTime::start(u8 val) {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_CHAIN);

    int effId = (mIsPcChain != 0) ? 0xB4 : 0xBB;
    mChainEffect.bindLink(0, effId, nullptr, nullptr, 0);

    mTimeScale = 1.0f;
    mShowEffect = 0;
    mIsChanged = 1;
    mIsPcChain = val;
}

void cf::CChainTime::tick() {
    f32 timer = mTimeScale;

    if (1.0f != timer) {
        if (mShowEffect != 0) {
            f32 stopped = 0.0f;
            if (timer != stopped || mChainEffect.mEffect != nullptr) {
                timer = mTimeScale;
                if (timer <= 0.0f) {
                    chainUnbindMatchingObjects(0xB8, 0);
                    chainUnbindMatchingObjects(0xC1, 0);
                    chainUnbindMatchingObjects(0xC2, 0);
                    chainUnbindMatchingObjects(0xC9, 0);
                    chainUnbindMatchingObjects(0xCA, 0);
                }
                cf::CBattleManager* bm = cf::CBattleManager::getInstance();
                bm->applyTimeScale(timer, cf::CBattleManager::TIME_SCALE_CHAIN);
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
            bm->applyTimeScale(timer, cf::CBattleManager::TIME_SCALE_CHAIN);
        }

        int effId = (mIsPcChain != 0) ? 0xB4 : 0xBB;
        mChainEffect.bindLink(mShowEffect, effId, nullptr, nullptr, 0);
    } else {
        if (mIsChanged != 0) {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            bm->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_CHAIN);
        }

        int effId = (mIsPcChain != 0) ? 0xB4 : 0xBB;
        mChainEffect.bindLink(0, effId, nullptr, nullptr, 0);
    }

    mIsChanged = 0;
}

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

// name-guess: the effects of the arts of the last turn.
static inline void removeTurnEffects() {
    removeChainEffects(0xB8, nullptr);
    removeChainEffects(0xC1, nullptr);
    removeChainEffects(0xC2, nullptr);
    removeChainEffects(0xC9, nullptr);
    removeChainEffects(0xCA, nullptr);
}

// Starts or ends the screen effect of the chain. name-guess
inline void cf::CChainTime::linkScreenEffect(int on) {
    int effId = (mIsPcChain != 0) ? 0xB4 : 0xBB;
    mChainEffect.bindLink(on, effId, nullptr, nullptr, 0);
}

void cf::CChainTime::reset() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_CHAIN);

    linkScreenEffect(0);

    mTimeScale = 1.0f;
    mShowEffect = 0;
    mIsPcChain = 1;
    mIsChanged = 1;
}

void cf::CChainTime::start(u8 isPcChain) {
    reset();
    mIsPcChain = isPcChain;
}

void cf::CChainTime::tick() {
    f32 timer = mTimeScale;

    if (1.0f != timer) {
        if (mShowEffect != 0) {
            f32 stopped = 0.0f;
            if (timer != stopped || mChainEffect.mEffect != nullptr) {
                timer = mTimeScale;
                if (timer <= 0.0f) {
                    removeTurnEffects();
                }
                cf::CBattleManager* bm = cf::CBattleManager::getInstance();
                bm->applyTimeScale(timer, cf::CBattleManager::TIME_SCALE_CHAIN);
            }
        } else {
            if (timer <= 0.0f) {
                removeTurnEffects();
            }
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            bm->applyTimeScale(timer, cf::CBattleManager::TIME_SCALE_CHAIN);
        }

        linkScreenEffect(mShowEffect);
    } else {
        if (mIsChanged != 0) {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            bm->applyTimeScale(1.0f, cf::CBattleManager::TIME_SCALE_CHAIN);
        }

        linkScreenEffect(0);
    }

    mIsChanged = 0;
}

// CChainTime - chain time management

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/chain/CChainTime.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/CVision.hpp"

cf::CChainTime::CChainTime() {
    mTimer = 1.0f;
    mEnabled = 0;
    mLoop = 1;
    mPaused = 1;
}

void cf::CChainTime::resetChainTime() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->refreshBattleActors(1.0f, 0x13);

    int effId = (mLoop != 0) ? 0xB4 : 0xBB;
    mChainEffect.bindLink(0, effId, 0, 0, 0);

    mTimer = 1.0f;
    mEnabled = 0;
    mLoop = 1;
    mPaused = 1;
}

void startChainTimer(cf::CChainTime* chainTime, u8 val) {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    bm->refreshBattleActors(1.0f, 0x13);

    int effId = (chainTime->mLoop != 0) ? 0xB4 : 0xBB;
    chainTime->mChainEffect.bindLink(0, effId, 0, 0, 0);

    chainTime->mTimer = 1.0f;
    chainTime->mEnabled = 0;
    chainTime->mPaused = 1;
    chainTime->mLoop = val;
}

void tickChainTimer(cf::CChainTime* chainTime) {
    f32 timer = chainTime->mTimer;

    if (1.0f != timer) {
        if (chainTime->mEnabled != 0) {
            f32 stopped = 0.0f;
            if (timer != stopped || chainTime->mChainEffect.unk4 != 0) {
                timer = chainTime->mTimer;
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

        int effId = (chainTime->mLoop != 0) ? 0xB4 : 0xBB;
        chainTime->mChainEffect.bindLink(chainTime->mEnabled, effId, 0, 0, 0);
    } else {
        if (chainTime->mPaused != 0) {
            cf::CBattleManager* bm = cf::CBattleManager::getInstance();
            bm->refreshBattleActors(1.0f, 0x13);
        }

        int effId = (chainTime->mLoop != 0) ? 0xB4 : 0xBB;
        chainTime->mChainEffect.bindLink(0, effId, 0, 0, 0);
    }

    chainTime->mPaused = 0;
}

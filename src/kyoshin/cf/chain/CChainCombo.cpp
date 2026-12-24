#include "kyoshin/cf/chain/CChainCombo.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include <monolib/math/Random.hpp>
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/menu/CMenuBattleChain.hpp"
#include "kyoshin/CUIWindowManager.hpp"

// name-guess: three-entry second-gauge payout table named from payoutChainCombo.
static int sChainComboPayoutValues[3] = {0x708, 0x4b0, 0x258};

namespace cf{
    CChainCombo::CChainCombo(){
        mArtsType = 0;
        mComboCount = 0;
        mPending = false;
        mGauge.reset();
        requestCancelChain();
    }

    void CChainCombo::func1(){
        mArtsType = 0;
        mComboCount = 0;
        mPending = false;
        mGauge.reset();
        requestCancelChain();
    }
}

void cf::CChainCombo::update(CfObjectActor* actor) {
    // Call vtable[0x2a4] on actor, get a pointer to a sub-object.
    int newArtsType = actor->CActorParam_getMoveRecord()->unk50->unk3E;
    int oldArtsType = mArtsType;

    // Reset combo count if arts type changed (but not to/from 8).
    bool changed;
    if (newArtsType == 8) {
        changed = false;
    } else if (oldArtsType == 8) {
        changed = false;
    } else {
        changed = newArtsType != oldArtsType;
    }
    if (changed) {
        mComboCount = 0;
    }

    mArtsType = newArtsType;
    CUIWindowManager::createBattleChain(newArtsType);

    if (mComboCount < 5) {
        mComboCount++;
        mGauge.set((float)mComboCount);
    }
}

void cf::CChainCombo::payout(CfObjectActor* actor) {
    if (mPending) {
        // The actor's self object id resolves back to its owning actor, which
        // receives the payout on its second gauge.
        cf::CfObjectActor* vobj = MapFx_ResolveOwner(findObjectById(
            actor->CObjectParam_getSelfObjectId()));
        if (vobj == nullptr) {
            return;
        }

        // Random selection from a 3-entry table based on probability thresholds.
        int rand = ml::math::mtRand(100);
        int value;
        if (rand < 5) {
            value = sChainComboPayoutValues[0];
        } else if (rand < 25) {
            value = sChainComboPayoutValues[1];
        } else {
            value = sChainComboPayoutValues[2];
        }

        vobj->CActorParam_addSecondGauge(value);
        chainResolveMemberPtr(0xbf, vobj);
    }
    mPending = false;
}

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/cf/chain/CChainActor.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// Starts effect `cls` on the actor.
cf::CfObjectEff* chainStartEffect(u32 cls, cf::CfObjectActor* actor) {
    return CTaskGameEff::bindIndexedEffect(cls, static_cast<cf::CfObjectMove*>(actor));
}

cf::CfObjectEff* chainStartActorEffect(u32 cls, cf::CChainActor* src) {
    return CTaskGameEff::bindIndexedEffect(cls, static_cast<cf::CfObjectMove*>(src->mObj));
}

// Removes one effect with data index `id` that belongs to `actor` (any actor when 0).
// False when there is none. name-guess
static inline bool removeChainEffect(s32 id, cf::CfObjectActor* actor) {
    reslist<cf::CfObject*>* list = getEffectObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEff* item =
            getObjectEff(*it);
        if (item != nullptr && id == item->mDataIndex &&
            (actor == nullptr || actor == static_cast<cf::CfObjectActor*>(item->mCaster))) {
            getInstance()->removeObject(item);
            return true;
        }
    }
    return false;
}

// Removes all effects with data index `id` that belong to `actor` (any actor when
// 0). Returns whether there was one.
int removeChainEffects(s32 id, cf::CfObjectActor* actor) {
    int found = 0;
    while (removeChainEffect(id, actor)) {
        found = 1;
    }
    return found;
}

cf::CChainEffect::CChainEffect() : mEffect(nullptr), mNext(nullptr) {}

// Forgets the effect without ending it.
void cf::CChainEffect::clearLink() {
    mEffect = nullptr;
    mNext = nullptr;
}

void cf::CChainEffect::teardownLink() {
    bindLink(0, 0, nullptr, nullptr, 0);
    mEffect = nullptr;
    mNext = nullptr;
}

// Starts effect `effectId` on `from`, pointing at `to`, with sound `soundId`, or ends the running one (on == 0).
void cf::CChainEffect::bindLink(int on, int effectId, CChainActor* from, CChainActor* to, int soundId) {
    if (on != 0) {
        if (mNext != to) {
            bindLink(0, 0, nullptr, nullptr, 0);
        }
        if (mEffect != nullptr) {
            return;
        }
        cf::CfObjectActor* owner = (from != nullptr) ? from->mObj : nullptr;
        cf::CfObjectEff* obj = CTaskGameEff::bindIndexedEffect(effectId, static_cast<cf::CfObjectMove*>(owner));
        mEffect = obj;
        if (obj != nullptr) {
            obj->mListener = this;
        }
        if (to != nullptr) {
            mEffect->setTargetObject(static_cast<cf::CfObjectMove*>(to->mObj));
        }
        mNext = to;
        if (soundId != 0) {
            cf::CfSoundMan::playActorSound(0, (u32)soundId, 0, 0, 0.6f);
        }
        return;
    }

    if (mEffect != nullptr) {
        mEffect->mListener = nullptr;
        if (mEffect->mResData != nullptr) {
            mEffect->setTargetObject(nullptr);
            mEffect->setSignal(1);
        } else {
            getInstance()->removeObject(mEffect);
        }
        mEffect = nullptr;
        mNext = nullptr;
    }
}

void cf::CChainEffect::endLinkTo(cf::CfObjectActor* obj) {
    if (mEffect == nullptr) {
        return;
    }
    if (mNext == nullptr) {
        return;
    }
    if (mNext->mObj != obj) {
        return;
    }
    bindLink(0, 0, nullptr, nullptr, 0);
}

// The effect is gone.
void cf::CChainEffect::releaseEffect(CfObjectEff* eff) {
    if (eff != mEffect) {
        return;
    }
    mEffect = nullptr;
    mNext = nullptr;
}

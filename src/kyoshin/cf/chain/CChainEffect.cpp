#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/UnkClass_805764CC.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/cf/chain/CChainActor.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"

// Starts effect `cls` on the actor.
void* chainResolveMemberPtr(u32 cls, cf::CfObjectActor* actor) {
    return bindIndexedEffect(cls, static_cast<cf::CfObjectMove*>(actor));
}

void* chainResolveMemberFromSrc(u32 cls, cf::CChainActor* src) {
    return bindIndexedEffect(cls, static_cast<cf::CfObjectMove*>(src->mObj));
}

// Removes one effect with data index `id` that belongs to `actor` (any actor when 0).
// False when there is none. name-guess
static inline bool unbindMatchingObject(s32 id, u32 actor) {
    reslist<cf::CfObject*>* list = getEffectObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEff* item =
            static_cast<cf::CfObjectEff*>(CollObjHasFlag64Bit5(*it));
        if (item != 0 && id == item->mDataIndex &&
            (actor == 0 || actor == (u32)static_cast<cf::CfObjectActor*>(item->mCaster))) {
            getInstance()->removeObject(item);
            return true;
        }
    }
    return false;
}

// Removes all effects with data index `id` that belong to `actor` (any actor when
// 0). Returns whether there was one.
int chainUnbindMatchingObjects(s32 id, u32 actor) {
    int found = 0;
    while (unbindMatchingObject(id, actor)) {
        found = 1;
    }
    return found;
}

cf::CChainEffect::CChainEffect() : mEffect(0), mNext(0) {}
// ~CChainEffect is inline (CChainEffect.hpp); the link-winning weak copy
// is CBattleManager.o's.

// Forgets the effect without ending it.
void cf::CChainEffect::clearLink() {
    mEffect = 0;
    mNext = 0;
}

void cf::CChainEffect::teardownLink() {
    bindLink(0, 0, 0, 0, 0);
    mEffect = 0;
    mNext = 0;
}

// Starts effect `effectId` on `from`, pointing at `to`, with sound `soundId`, or ends the running one (on == 0).
void cf::CChainEffect::bindLink(int on, int effectId, CChainActor* from, CChainActor* to, int soundId) {
    if (on != 0) {
        if (mNext != to) {
            bindLink(0, 0, 0, 0, 0);
        }
        if (mEffect != 0) {
            return;
        }
        cf::CfObjectActor* owner = (from != 0) ? from->mObj : NULL;
        cf::CfObjectEff* obj = static_cast<cf::CfObjectEff*>(
            bindIndexedEffect(effectId, static_cast<cf::CfObjectMove*>(owner)));
        mEffect = obj;
        if (obj != 0) {
            obj->mListener = this;
        }
        if (to != 0) {
            mEffect->setTargetObject(static_cast<cf::CfObjectMove*>(to->mObj));
        }
        mNext = to;
        if (soundId != 0) {
            cf::CfSoundMan::playActorSound(0, (u32)soundId, 0, 0, 0.6f);
        }
        return;
    }

    if (mEffect != 0) {
        mEffect->mListener = 0;
        if (mEffect->mResData != 0) {
            mEffect->setTargetObject(NULL);
            mEffect->setSignal(1);
        } else {
            getInstance()->removeObject(mEffect);
        }
        mEffect = 0;
        mNext = 0;
    }
}

void cf::CChainEffect::unlinkOnOwnerMatch(u32 obj) {
    if (mEffect == 0) {
        return;
    }
    if (mNext == 0) {
        return;
    }
    if ((u32)mNext->mObj != obj) {
        return;
    }
    bindLink(0, 0, 0, 0, 0);
}

// The effect is gone.
void cf::CChainEffect::releaseEffect(CfObjectEff* eff) {
    if (eff != mEffect) {
        return;
    }
    mEffect = 0;
    mNext = 0;
}

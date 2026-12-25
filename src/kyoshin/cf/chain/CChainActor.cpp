#include "kyoshin/action/CActParamAnim.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

void cf::CChainActor::attach(cf::CfObjectActor* obj) {
    mObj = obj;
    mFlags = 0;
}

// In a chain: clears the statuses that would keep the actor from acting. With the move lock: keeps it in place.
void cf::CChainActor::update() {
    if (mFlags & 1) {
        if (mObj->isStatusActive(0x6) != 0)
            mObj->clearStatusId(0x6);
        if (mObj->isStatusActive(0x9) != 0)
            mObj->clearStatusId(0x9);
        if (mObj->isStatusActive(0xa) != 0)
            mObj->clearStatusId(0xa);
        if (mObj->isStatusActive(0xb) != 0)
            mObj->clearStatusId(0xb);
        if (mObj->isStatusActive(0xc) != 0)
            mObj->clearStatusId(0xc);
        if (mObj->isStatusActive(0xf) != 0)
            mObj->clearStatusId(0xf);
        if (mObj->isStatusActive(0x10) != 0)
            mObj->clearStatusId(0x10);
        if (mObj->isStatusActive(0xcb) != 0)
            mObj->clearStatusId(0xcb);
        if (mObj->mOrderTargetId != 0)
            mObj->mOrderTargetId = 0;
    }
    if (mFlags & 2) {
        if (!mObj->ring.testFlag(2)) {
            mObj->ring.unk4 |= 2;
        }
        cf::CfObjectActor* battleObj = mObj;
        if (battleObj->hasActorStatus(0x4000) == 0) {
            mObj->dispatchItemLoad(0x4000);
        }
    }
    if (mFlags & 1) {
        cf::CAIAction& ai = *mObj;
        if (!ai.ring.testFlag(4)) {
            ai.rebootAction();
        }
    }
    if (mFlags & 2) {
        if (!mObj->ring.testFlag(2))
            mObj->ring.unk4 |= 2;
    }
}
// Leaves the chain and frees the actor.
void cf::CChainActor::detach() {
    CfObjectActor* p = mObj;
    if (p != NULL) {
        // The static_cast de-bias (+0x3E9C) re-tests p, giving retail's
        // duplicated null branch.
        if (isLiveObject(static_cast<CfObjectMove*>(p)) != 0) {
            setChainMode(0);
            setMoveLock(0);
        }
    }
    mObj = 0;
    mFlags = 0;
}
// In a chain every art is ready; the recast times are put back when the chain ends.
void cf::CChainActor::setChainMode(u32 param) {
    if (param != (mFlags & 1)) {
        if (param != 0) {
            mChainTemp.saveRecasts(mObj);
            mObj->enterStatusId(0x2e);
            if (mObj->isStatusActive(0x11) != 0) {
                mObj->clearStatusId(0x11);
            }
            mObj->rebootAction();
            mObj->clearRecasts();
        } else {
            mChainTemp.restoreRecasts(mObj);
            mObj->ringCompact();
            mObj->clearRingBits0006();
            mObj->clearStatusId(0x2e);
        }
        if (param != 0) {
            mFlags |= 1;
        } else {
            mFlags &= ~1;
        }
    }
}
// Holds the actor in place while a chain is running.
void cf::CChainActor::setMoveLock(u32 param) {
    if (param != ((mFlags >> 1) & 1)) {
        if (param != 0) {
            mObj->ring.unk4 |= 2;
            mObj->dispatchItemLoad(0x4000);
        } else {
            mObj->clearRingBits0006();
            mObj->mObjectState->clearStateFlags8(0x4000);
        }
        if (param != 0) {
            mFlags |= 2;
        } else {
            mFlags &= ~2;
        }
    }
}

// Whether the target stands within the chain distance (longer in chain mode).
inline int cf::CChainActor::isInRange(int target) {
    if (target == 0) return 0;
    cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(target));
    if (obj == 0) return 0;
    ml::CVec3 diff = *mObj->getPosVector() - *obj->getPosVector();
    if ((mFlags & 1) == 0) {
        if (1225.0f <= nw4r::math::VEC3Dot(diff, diff)) return 0;
    } else {
        if (1600.0f <= nw4r::math::VEC3Dot(diff, diff)) return 0;
    }
    return 1;
}

// checkArtsFull on arts slot 0..7, or on the talent art for slot 8.
inline int cf::CChainActor::checkArts(int slot, int options) {
    if (slot < 8) {
        cf::CfObjectActor* obj = mObj;
        return checkArtsFull(getArtsParamAtCnt(obj->getArtsSet(), slot), obj, options);
    }
    if (slot == 8) {
        cf::CArtsParam* arts = mObj->getArtsSet()->getArtsParamRC(2, 0);
        return checkArtsFull(arts, mObj, options);
    }
    return 0;
}

// Usable art that has to be used from behind the target.
inline int cf::CChainActor::isReverseArts(int slot) {
    if (0 > slot || 8 <= slot) return 0;
    cf::CArtsParam* arts = getArtsParamAtCnt(mObj->getArtsSet(), slot);
    if (checkArtsFull(arts, mObj, ~1) != 0) return 0;
    return arts->mRangeType == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE;
}

inline int cf::CChainActor::isTalentReady(int slot) {
    if (isEnabled() == 0) return 0;
    if (getCharaId() != 7) return 0;
    if (slot != 8) return 0;
    return hasAnyActiveSlot() == 0;
}

// Whether this actor can join a chain against the target.
int cf::CChainActor::checkReady(int target) {
    bool gated = !getGameFlag(FLAG_TUTORIAL_CHAIN);
    if (gated) return 0;
    if (isBusy() != 0) return 0;
    if (mObj->hasActorStatus(0x1A)) return 0;
    if (mObj->isStatusActive(0x9) != 0) return 0;
    if (mObj->isStatusActive(0xA) != 0) return 0;
    if (mObj->isStatusActive(0xB) != 0) return 0;
    if (mObj->isStatusActive(0xC) != 0) return 0;
    if (mObj->isStatusActive(0xF) != 0) return 0;
    if (mObj->isStatusActive(0x10) != 0) return 0;
    if (mObj->isStatusActive(0xCB) != 0) return 0;
    if (isInRange(target) == 0) return 0;

    if (mObj->isAnimFlag8000Clear() != 0) return 0;
    return mObj->checkStateFlags(0x200) == 0;
}

int cf::CChainActor::isBusy() {
    return mObj->isDead();
}

// Whether any art can be chosen: options 0 behind the arts menu, 0x20 without it,
// and all but 0x20 outside chain mode.
int cf::CChainActor::checkArtsUsable(int menuGated) {
    if ((mFlags & 1) != 0) {
        if (menuGated != 0) {
            CMenuArtsSelect* menu = CMenuArtsSelect_getInstance();
            if (menu == 0) return 1;
            for (int i = 0; i <= 8; i++) {
                if ((isEnabled() == 0 || menu->checkSlotUsable(i) == 0) && checkArts(i, 0) == 0) return 1;
            }
        } else {
            for (int i = 0; i < 9; i++) {
                if (checkArts(i, 0x20) == 0) return 1;
            }
        }
    } else {
        for (int i = 0; i < 9; i++) {
            if (checkArts(i, ~0x20) == 0) return 1;
        }
    }
    return 0;
}

// Whether the actor faces its target and no art is blocked by its own state alone.
int cf::CChainActor::checkFacing() {
    cf::CfObjectActor* target = MapFx_ResolveOwner(findObjectById(getTargetId()));
    if (target != 0) {
        f32 heading = mObj->getRotY();
        ml::CVec3 diff = *target->getPosVector() - *mObj->getPosVector();
        f32 angle = nw4r::math::Atan2Rad(diff.x, diff.z);
        while (angle < heading - ml::pi) angle += ml::tau;
        while (heading + ml::pi < angle) angle -= ml::tau;
        if (35.0f * ml::deg2rad < ml::math::abs(heading - angle)) return 0;
    }
    for (int i = 0; i <= 8; i++) {
        if (isReverseArts(i) != 0) continue;
        if (isTalentReady(i) != 0) continue;
        if (checkArts(i, ~1) == 0 && checkArts(i, ~0x20) != 0) return 0;
    }
    return 1;
}

// Whether the actor stands still and is free to act.
int cf::CChainActor::checkVoice() const {
    if (0.0f < mObj->getController()->mMoveRate) return 0;
    if (mObj->hasActorStatus(0x1000)) return 0;
    CfObjectActor* actor = mObj;
    if (actor->mTarget[0] != 0 && actor->mTarget[0]->getCurrentActionId() == 0x31) return 0;
    if (!mObj->hasActorStatus(6)) return 0;
    return 1;
}

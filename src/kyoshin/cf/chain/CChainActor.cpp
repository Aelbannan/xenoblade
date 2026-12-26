#include "kyoshin/action/CActParamAnim.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"

void cf::CChainActor::attach(cf::CfObjectActor* obj) {
    mObj = obj;
    mFlags = 0;
}

// In a chain: clears the statuses that would keep the actor from acting. With the move lock: keeps it in place.
void cf::CChainActor::update() {
    if (mFlags & CHAIN_ACTOR_IN_CHAIN) {
        if (mObj->isStatusActive(cf::BATTLE_STATUS_BIND))
            mObj->clearStatusId(cf::BATTLE_STATUS_BIND);
        if (mObj->isStatusActive(cf::BATTLE_STATUS_SLEEP))
            mObj->clearStatusId(cf::BATTLE_STATUS_SLEEP);
        if (mObj->isStatusActive(0xa))
            mObj->clearStatusId(0xa);
        if (mObj->isStatusActive(cf::BATTLE_STATUS_SWAY))
            mObj->clearStatusId(cf::BATTLE_STATUS_SWAY);
        if (mObj->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL))
            mObj->clearStatusId(cf::BATTLE_STATUS_ARTS_SEAL);
        if (mObj->isStatusActive(cf::BATTLE_STATUS_FAINT))
            mObj->clearStatusId(cf::BATTLE_STATUS_FAINT);
        if (mObj->isStatusActive(cf::BATTLE_STATUS_DOWN))
            mObj->clearStatusId(cf::BATTLE_STATUS_DOWN);
        if (mObj->isStatusActive(cf::BATTLE_STATUS_NO_ARTS))
            mObj->clearStatusId(cf::BATTLE_STATUS_NO_ARTS);
        if (mObj->mOrderTargetId != 0)
            mObj->mOrderTargetId = 0;
    }
    if (mFlags & CHAIN_ACTOR_HELD) {
        if (!mObj->ring.testFlag(cf::CAIActionRing::RING_STOPPED)) {
            mObj->ring.mFlags |= cf::CAIActionRing::RING_STOPPED;
        }
        if (!mObj->hasActorStatus(cf::ACTOR_STATE_HELD)) {
            mObj->setActorStatus(cf::ACTOR_STATE_HELD);
        }
    }
    if (mFlags & CHAIN_ACTOR_IN_CHAIN) {
        cf::CAIAction& ai = *mObj;
        if (!ai.ring.testFlag(cf::CAIActionRing::RING_NO_NEW_ACTIONS)) {
            ai.rebootAction();
        }
    }
    if (mFlags & CHAIN_ACTOR_HELD) {
        if (!mObj->ring.testFlag(cf::CAIActionRing::RING_STOPPED))
            mObj->ring.mFlags |= cf::CAIActionRing::RING_STOPPED;
    }
}
// Leaves the chain and frees the actor.
void cf::CChainActor::detach() {
    if (mObj != nullptr) {
        if (isLiveObject(static_cast<CfObjectMove*>(mObj))) {
            setChainMode(0);
            setMoveLock(0);
        }
    }
    mObj = nullptr;
    mFlags = 0;
}
// In a chain every art is ready; the recast times are put back when the chain ends.
void cf::CChainActor::setChainMode(u32 enable) {
    if (enable != (mFlags & CHAIN_ACTOR_IN_CHAIN)) {
        if (enable != 0) {
            mChainTemp.saveRecasts(mObj);
            mObj->enterStatusId(cf::BATTLE_STATUS_NO_CAST_TIME);
            if (mObj->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
                mObj->clearStatusId(cf::BATTLE_STATUS_TARGET_LOCK);
            }
            mObj->rebootAction();
            mObj->clearRecasts();
        } else {
            mChainTemp.restoreRecasts(mObj);
            mObj->removeFrontActions();
            mObj->clearHoldFlags();
            mObj->clearStatusId(cf::BATTLE_STATUS_NO_CAST_TIME);
        }
        if (enable != 0) {
            mFlags |= CHAIN_ACTOR_IN_CHAIN;
        } else {
            mFlags &= ~CHAIN_ACTOR_IN_CHAIN;
        }
    }
}
// Holds the actor in place while a chain is running.
void cf::CChainActor::setMoveLock(u32 enable) {
    if (enable != ((mFlags >> 1) & 1)) { // CHAIN_ACTOR_IN_CHAIN
        if (enable != 0) {
            mObj->ring.mFlags |= cf::CAIActionRing::RING_STOPPED;
            mObj->setActorStatus(cf::ACTOR_STATE_HELD);
        } else {
            mObj->clearHoldFlags();
            mObj->mObjectState->clearObjState(cf::ACTOR_STATE_HELD);
        }
        if (enable != 0) {
            mFlags |= CHAIN_ACTOR_HELD;
        } else {
            mFlags &= ~CHAIN_ACTOR_HELD;
        }
    }
}

// Whether the target stands within the chain distance (longer in chain mode).
inline bool cf::CChainActor::isInRange(int target) {
    if (target == 0) return false;
    cf::CfObjectActor* obj = getObjectActor(findObjectById(target));
    if (obj == nullptr) return false;
    ml::CVec3 diff = *mObj->getPosVector() - *obj->getPosVector();
    if ((mFlags & CHAIN_ACTOR_IN_CHAIN) == 0) {
        if (1225.0f <= nw4r::math::VEC3Dot(diff, diff)) return false;
    } else {
        if (1600.0f <= nw4r::math::VEC3Dot(diff, diff)) return false;
    }
    return true;
}

// CAttackParam::checkUse on arts slot 0..7, or on the talent art for slot 8.
inline int cf::CChainActor::checkArts(int slot, int options) {
    if (slot < 8) {
        return mObj->getArtsSet()->getParamAt(slot)->checkUse(mObj, options);
    }
    if (slot == 8) {
        cf::CArtsParam* arts = mObj->getArtsSet()->getArtsParamRC(2, 0);
        return arts->checkUse(mObj, options);
    }
    return 0;
}

// Usable art that has to be used from behind the target.
inline bool cf::CChainActor::isReverseArts(int slot) {
    if (0 > slot || 8 <= slot) return false;
    cf::CArtsParam* arts = mObj->getArtsSet()->getParamAt(slot);
    if (arts->checkUse(mObj, ~cf::CAttackParam::USE_NO_ARTS) != 0) return false;
    return arts->mRangeType == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE;
}

inline bool cf::CChainActor::isTalentReady(int slot) {
    if (!isEnabled()) return false;
    if (getCharaId() != cf::CHARA_MELIA) return false;
    if (slot != 8) return false;
    return !CPcEffect07::hasEffect();
}

// Whether this actor can join a chain against the target.
int cf::CChainActor::checkReady(int target) {
    bool gated = !getGameFlag(FLAG_TUTORIAL_CHAIN);
    if (gated) return 0;
    if (isDead()) return 0;
    if (mObj->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY)) return 0;
    if (mObj->isStatusActive(cf::BATTLE_STATUS_SLEEP)) return 0;
    if (mObj->isStatusActive(0xA)) return 0;
    if (mObj->isStatusActive(cf::BATTLE_STATUS_SWAY)) return 0;
    if (mObj->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL)) return 0;
    if (mObj->isStatusActive(cf::BATTLE_STATUS_FAINT)) return 0;
    if (mObj->isStatusActive(cf::BATTLE_STATUS_DOWN)) return 0;
    if (mObj->isStatusActive(cf::BATTLE_STATUS_NO_ARTS)) return 0;
    if (!isInRange(target)) return 0;

    if (mObj->isOffGround()) return 0;
    return mObj->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END) == 0;
}

bool cf::CChainActor::isDead() {
    return mObj->isDead();
}

// Whether any art can be chosen. In a chain everything has to be right for it, or, without the menu, everything but the
// target; outside a chain only the target counts.
int cf::CChainActor::checkArtsUsable(int menuGated) {
    if ((mFlags & CHAIN_ACTOR_IN_CHAIN) != 0) {
        if (menuGated != 0) {
            CMenuArtsSelect* menu = CMenuArtsSelect::getInstance();
            if (menu == nullptr) return 1;
            for (int i = 0; i <= 8; i++) {
                if ((!isEnabled() || menu->checkSlotBlocked(i) == 0) && checkArts(i, 0) == 0) return 1;
            }
        } else {
            for (int i = 0; i < 9; i++) {
                if (checkArts(i, cf::CAttackParam::USE_NO_TARGET) == 0) return 1;
            }
        }
    } else {
        for (int i = 0; i < 9; i++) {
            if (checkArts(i, ~cf::CAttackParam::USE_NO_TARGET) == 0) return 1;
        }
    }
    return 0;
}

// Whether the actor faces its target and no art is blocked by its own state alone.
bool cf::CChainActor::isReadyToAct() {
    cf::CfObjectActor* target = getObjectActor(findObjectById(getTargetId()));
    if (target != nullptr) {
        f32 heading = mObj->getRotY();
        ml::CVec3 diff = *target->getPosVector() - *mObj->getPosVector();
        f32 angle = nw4r::math::Atan2Rad(diff.x, diff.z);
        while (angle < heading - ml::pi) angle += ml::tau;
        while (heading + ml::pi < angle) angle -= ml::tau;
        if (35.0f * ml::deg2rad < ml::math::abs(heading - angle)) return false;
    }
    for (int i = 0; i <= 8; i++) {
        if (isReverseArts(i)) continue;
        if (isTalentReady(i)) continue;
        if (checkArts(i, ~cf::CAttackParam::USE_NO_ARTS) == 0 && checkArts(i, ~cf::CAttackParam::USE_NO_TARGET) != 0) return false;
    }
    return true;
}

// Whether the actor stands still and is free to act.
int cf::CChainActor::isIdle() const {
    if (0.0f < mObj->getController()->mMoveRate) return 0;
    if (mObj->hasActorStatus(cf::ACTOR_STATE_TURNS)) return 0;
    CfObjectActor* actor = mObj;
    if (actor->mTarget[0] != nullptr && actor->mTarget[0]->getCurrentActionId() == cf::ACTION_BREAK_OFF) return 0;
    if (!mObj->hasActorStatus(cf::ACTOR_STATE_BATTLE)) return 0;
    return 1;
}

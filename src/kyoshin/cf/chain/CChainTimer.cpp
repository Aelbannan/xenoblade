// CChainTimer - chain timer / battle-chain state management.
//
// cf::CChainState is the battle manager's chain state (CBattleManager::mChainState):
// start/gate/usability checks, the per-frame update (dead-object cleanup and
// the chain wave) and the chain state machine.

#include "kyoshin/cf/chain/CChainTimer.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"

#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp" // cf::CfGameManager::isSceneStopped
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include <math.h>
#include "kyoshin/cf/chain/CChainImports.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "monolib/math/CCol3.hpp"


cf::CChainState::CChainState() {
    mState = STATE_IDLE;
    reset();
}

// Ends the turn at once.
void cf::CChainState::reset() {
    if (mState != STATE_IDLE) {
        gCfTPlayClockFlags &= (u8)~PLAY_CLOCK_PAUSED;
        mChainTime.reset();
        mWave.clear();
    }
    mState = STATE_IDLE;
    mCaller = nullptr;
    mActor = nullptr;
    mTargetId = 0;
}

// Per-frame update. The turn ends when the caller, the called member or their target is gone.
void cf::CChainState::update() {
    if (cf::CfGameManager::isSceneStopped() != 0) return;
    if (mState == STATE_IDLE) return;

    int changed = 0;
    if (!isLiveObject(static_cast<cf::CfObjectMove*>(mCaller))) {
        mCaller = nullptr;
        changed = 1;
    }
    if (!isLiveObject(static_cast<cf::CfObjectMove*>(mActor))) {
        mActor = nullptr;
        changed = 1;
        mWave.clear();
    }
    if (findObjectById((int)mTargetId) == nullptr) {
        mTargetId = 0;
        changed = 1;
    }

    if (changed) {
        setActive(0);
        if (mState != STATE_IDLE) {
            gCfTPlayClockFlags &= (u8)~PLAY_CLOCK_PAUSED;
            mChainTime.reset();
            mWave.clear();
        }
        mState = STATE_IDLE;
        mCaller = nullptr;
        mActor = nullptr;
        mTargetId = 0;
    }
    if (!changed) {
        if (mChainTimer.mFrames > 0) mChainTimer.mFrames--;
        advance();

        mWave.update();
        mChainTime.tick();
        if (mCaller != nullptr) mCaller->setActSpeed(1.0f);
        if (mActor != nullptr) mActor->setActSpeed(1.0f);
    }
}

// Raises the damage of an action started during a chain by the status rates that count for it.
void cf::CChainState::raiseDamage(cf::CfObjectActor* obj) {
    if ((obj->trailer.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_BY_CHAIN) == 0) return;

    cf::CActorMove* action = obj->getMove();
    bool artsUnusable = (!isArtsUsable(action->mArts->mStType, 1));
    if (artsUnusable) {
        f32 sum = action->mDamage + action->mAddedDamage;
        int count;
        if (sum < 0.0f) {
            count = 0;
        } else if ((action->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED) != 0) {
            count = 0;
        } else {
            f64 bias = (sum > 0.0f) ? 0.5 : -0.5;
            count = (int)(sum + bias);
        }
        f32 rate;
        if (obj->getStatusTable() != nullptr) {
            rate = 0.01f * (f32)obj->getStatusTable()->SumValues(0x4c);
        } else {
            rate = 0.0f;
        }
        f32 delta = (f32)count * rate;
        action->mDamage += delta;

        f32 rate2;
        if (obj->getStatusTable() != nullptr) {
            rate2 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x4c);
        } else {
            rate2 = 0.0f;
        }
        action->mDamageRate += rate2;

        if (CtrlObjectParamWork::getSlots()->ids.arr1[0] == 1) {
            f32 sum2 = action->mDamage + action->mAddedDamage;
            int count2;
            if (sum2 < 0.0f) {
                count2 = 0;
            } else if ((action->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED) != 0) {
                count2 = 0;
            } else {
                f64 bias2 = (sum2 > 0.0f) ? 0.5 : -0.5;
                count2 = (int)(sum2 + bias2);
            }
            f32 rate3;
            if (obj->getStatusTable() != nullptr) {
                rate3 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x4d);
            } else {
                rate3 = 0.0f;
            }
            f32 delta2 = (f32)count2 * rate3;
            action->mDamage += delta2;

            f32 rate4;
            if (obj->getStatusTable() != nullptr) {
                rate4 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x4d);
            } else {
                rate4 = 0.0f;
            }
            action->mDamageRate += rate4;
        }
    } else {
        f32 sum3 = action->mDamage + action->mAddedDamage;
        int count3;
        if (sum3 < 0.0f) {
            count3 = 0;
        } else if ((action->mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED) != 0) {
            count3 = 0;
        } else {
            f64 bias3 = (sum3 > 0.0f) ? 0.5 : -0.5;
            count3 = (int)(sum3 + bias3);
        }
        f32 rate5;
        if (obj->getStatusTable() != nullptr) {
            rate5 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x41);
        } else {
            rate5 = 0.0f;
        }
        f32 delta3 = (f32)count3 * rate5;
        action->mDamage += delta3;

        f32 rate6;
        if (obj->getStatusTable() != nullptr) {
            rate6 = 0.01f * (f32)obj->getStatusTable()->SumValues(0x41);
        } else {
            rate6 = 0.0f;
        }
        action->mDamageRate += rate6;
    }
}

static inline cf::CfObjectActor* getActor(u32 id) {
    return getObjectActor(findObjectById((int)id));
}

void cf::CChainState::advance() {
    int st = 0;
    cf::CfObjectActor* voice =
        getActor(this->mTargetId);
    if (voice == nullptr) st = 1;
    else if (voice->isDead() != 0) st = 1;
    else if (this->mCaller->isDead() != 0) st = 1;
    else if (this->mActor->isDead() != 0) st = 1;
    else if (this->isUsable(this->mActor) == false) st = 1;
    else st = (!this->hasUsableArts(this->mActor, 0));
    if (st != 0) this->mState = STATE_END;

    cf::CfGameManager::resetCameraTarget();

    cf::CfObjectActor* caller = this->mCaller;
    if (caller->hasActorStatus(cf::ACTOR_STATE_HELD) == 0)
        this->mCaller->setActorStatus(cf::ACTOR_STATE_HELD);
    cf::CfObjectActor* actor = this->mActor;
    if (actor->hasActorStatus(cf::ACTOR_STATE_HELD) == 0)
        this->mActor->setActorStatus(cf::ACTOR_STATE_HELD);

    if (this->mCaller->mTarget[0] != nullptr)
        this->mCaller->mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_SET_DOWN;
    if (this->mActor->mTarget[0] != nullptr)
        this->mActor->mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_SET_DOWN;

    switch (this->mState) {
    case STATE_START:
        this->mState++;
        break;
    case STATE_CHOOSE_ARTS: {
        CArtsSelectState* state = CMenuArtsSelect::getSelectState();
        if (state == nullptr) break;
        if (state->mIndex == -1) break;
        chainUnbindMatchingObjects(0x7a, (int)(u32)this->mActor);
        if (state->mKind == 0 && state->mIndex == 5) {
            int chk;
            if (this->mActor->mDataIndex != cf::CHARA_SHULK) {
                chk = 0;
            } else {
                if ((this->mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) == 0 &&
                    (this->mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) == 0) {
                    chk = 0;
                } else {
                    chk = 1;
                }
            }
            if (chk != 0) break;
        }
        this->mState++;
        break;
    }
    case STATE_END:
        this->setActive(0);
        gCfTPlayClockFlags &= (u8)~PLAY_CLOCK_PAUSED;
        this->mChainTime.mTimeScale = 1.0f;
        this->mChainTime.mShowEffect = 0;
        this->mChainTime.mIsChanged = 1;
        this->mState = STATE_IDLE;
        break;
    }
}

// Holds the caller and the called member, or lets them go, and opens or closes the arts menu of the turn.
void cf::CChainState::setActive(int val) {
    if (this->mCaller != nullptr) {
        if (val != 0) {
            this->mCaller->setActorStatus(cf::ACTOR_STATE_HELD);
            this->mCaller->rebootAction();
            if (this->mCaller->mTarget[0] != nullptr)
                this->mCaller->mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_SET_DOWN;
        } else {
            this->mCaller->clearHoldFlags();
            this->mCaller->mObjectState->clearObjState(cf::ACTOR_STATE_HELD);
        }
    }
    if (this->mActor != nullptr) {
        if (val != 0) {
            this->mChainTemp.saveRecasts(this->mActor);
            mWave.set(this->mActor);
            this->mActor->clearRecasts();
            this->mActor->setActorSubStatus(cf::ACTOR_STATE_ORDER_NONE);
            this->mActor->setActorStatus(cf::ACTOR_STATE_HELD);
            this->mActor->clearStatusId(cf::BATTLE_STATUS_GUARD_STANCE);
            this->mActor->rebootAction();

            // Only when the actor that started the chain is within 50 of it.
            u32 id = this->mTargetId;
            cf::CfObjectActor* actor = this->mActor;
            cf::CfObjectActor* owner = getActor(id);
            f32 distSq;
            if (owner == nullptr) {
                distSq = 99999.0f;
            } else {
                ml::CVec3 diff = *owner->getPosVector() - *actor->getPosVector();
                distSq = diff.lenSq();
            }
            if (distSq < 2500.0f)
                this->mActor->setTargetId(this->mTargetId);
            if (this->mActor->mDataIndex != cf::CHARA_SHARLA)
                this->mActor->fillTp();
            else
                this->mActor->setTp(0.0f);
            if (this->mActor->mTarget[0] != nullptr)
                this->mActor->mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_SET_DOWN;
        } else {
            this->mActor->clearHoldFlags();
            this->mActor->mObjectState->clearObjState(cf::ACTOR_STATE_HELD);
            if (mWave.mObject != nullptr)
                mWave.mObject->setAmbientColor(&ml::CCol3::white.r);
            mWave.clear();
            this->mChainTemp.restoreRecasts(this->mActor);
        }
    }
    if (val != 0) {
        cf::CfGameManager::swapLeader(static_cast<cf::CfObjectMove*>(this->mActor));
        CMenuArtsSelect::setDisabled();
        CMenuArtsSelect::resetSlotAnims();
    } else {
        cf::CfGameManager::reorderPlayers();
        CMenuArtsSelect::setDisabled();
    }
}

// Gives the order of `caller` to `actor`, who may use one art against object `targetId`.
int cf::CChainState::start(cf::CfObjectActor* caller, cf::CfObjectActor* actor, u32 targetId) {
    int ok;
    if (mState != STATE_IDLE) {
        ok = 0;
    } else {
        // Not during a chain. Written `1 <= v`: with `v >= 1` the two tests become one range test.
        u8 v = cf::CBattleManager::getInstance()->mChain.mHead.mState;
        // Not in the phases 1 to 0x18. Written `1 <= v` as above.
        int inRange = 0;
        if (cf::CHAIN_STATE_START <= v) {
            if (v <= cf::CHAIN_STATE_END_VOICES)
                inRange = 1;
        }
        if (inRange != 0) {
            ok = 0;
        } else {
            int commu = cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive();
            ok = (commu == 0);
        }
    }
    if (ok == 0) return 0;

    mState = STATE_START;
    mCaller = caller;
    mActor = actor;
    mTargetId = targetId;
    gCfTPlayClockFlags |= PLAY_CLOCK_PAUSED;
    mChainTime.start((caller->mKindFlags >> 1) & 1);
    mChainTime.mTimeScale = 0.0f;
    mChainTime.mShowEffect = 1;
    mChainTime.mIsChanged = 1;
    setActive(1);
    return 1;
}

// Whether the arts in one of the eight normal slots are of the reverse-cone range type
// and pass the usage check.
static inline bool isConeReverseArts(cf::CfObjectActor* obj, int slot) {
    if (0 > slot || slot >= 8) return false;
    cf::CAttackParam* arts = obj->getArtsSet()->getParamAt(slot);
    if (arts->checkUse(obj, ~cf::CAttackParam::USE_NO_ARTS) != 0) return false;
    return arts->mRangeType == cf::CAttackParam::ARTS_RANGE_TYPE_CONE_REVERSE;
}

// Sharla has no talent art here (slot 8).
static inline bool isMissingSlot(cf::CfObjectActor* obj, int slot) {
    return obj->mDataIndex == cf::CHARA_SHARLA && slot == 8;
}

// Usage check of an arts slot; slot 8 is the talent arts.
static inline int checkSlotArts(cf::CfObjectActor* obj, int slot, int flags) {
    if (slot < 8) {
        return obj->getArtsSet()->getParamAt(slot)->checkUse(obj, flags);
    }
    if (slot == 8) {
        return obj->getArtsSet()->getArtsParamRC(2, 0)->checkUse(obj, flags);
    }
    return 0;
}

// Whether the turn blocks the art in slot `cnt`: every art until the menu is open (state 2), and without `flag`
// those that have to be used from behind.
bool cf::CChainState::isArtsBlocked(cf::CfObjectActor* obj, int flag, int cnt) const {
    if (mState != STATE_IDLE) {
        if (flag == 0) {
            if (isConeReverseArts(obj, cnt)) return true;
        }
        if (mState != STATE_CHOOSE_ARTS) return true;
    }
    return false;
}

bool cf::CChainState::canStart(cf::CfObjectActor* obj) {
    if (isUsable(obj) == false) return false;
    return hasUsableArts(obj, 1);
}

bool cf::CChainState::isUsable(cf::CfObjectActor* obj) {
    if (obj->isDead() != 0) return false;
    if (obj->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0) return false;
    if (obj->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY) != 0) return false;
    if (obj->mDataIndex == cf::CHARA_SHARLA) {
        if (obj->isStatusActive(0xf0)) return false;
        if (obj->isStatusActive(0xf1)) return false;
        if (obj->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS) != 0) return false;
        f32 a = obj->getTp();
        if (obj->getMaxTp() <= a) return false;
    }
    return true;
}

// Whether one of the arts can be used. Arts that have to be used from behind do not count.
bool cf::CChainState::hasUsableArts(cf::CfObjectActor* obj, int flag) {
    int flags = cf::CAttackParam::USE_RECAST | cf::CAttackParam::USE_NO_TARGET;
    if (flag) flags |= cf::CAttackParam::USE_NO_TP;

    if (this->mState == STATE_CHOOSE_ARTS) {
        CMenuArtsSelect* menu = CMenuArtsSelect::getInstance();
        if (menu == nullptr) return true;
        for (int i = 0; i <= 8; i++) {
            if (menu->checkSlotUsable(i) != 0) continue;
            if (isMissingSlot(obj, i)) continue;
            if (isConeReverseArts(obj, i)) continue;
            if (checkSlotArts(obj, i, flags) == 0) return true;
        }
    } else {
        for (int i = 0; i <= 8; i++) {
            if (isMissingSlot(obj, i)) continue;
            if (isConeReverseArts(obj, i)) continue;
            if (checkSlotArts(obj, i, flags) == 0) return true;
        }
    }
    return false;
}

// cf::CVisionTell (CBattleManager::mVisionTell): during a vision the player warns a party member, who then gets one turn
// while time stands still.

#include "kyoshin/cf/chain/CVisionTell.hpp"
#include "kyoshin/cf/CfTime.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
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
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/chain/CChainActorInline.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "monolib/math/CCol3.hpp"


cf::CVisionTell::CVisionTell() {
    mState = STATE_IDLE;
    reset();
}

// Ends the turn at once.
void cf::CVisionTell::reset() {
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
void cf::CVisionTell::update() {
    if (cf::CfGameManager::isSceneStopped()) return;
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
        reset();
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

// Raises the damage of the art that was chosen in such a turn by the skills that count for it.
void cf::CVisionTell::raiseDamage(cf::CfObjectActor* obj) {
    if ((obj->mCurrentAction.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_VISION_TELL) == 0) return;

    cf::CActorMove* action = obj->getMove();
    bool isAttackArt = !isHealingStatus(action->mArts->mStType, 1);
    if (isAttackArt) {
        addDamageRate(action, obj, cf::SKILL_VISION_DAMAGE_UP);
        if (CtrlObjectParamWork::getSlots()->ids.battle[0] == cf::CHARA_SHULK) {
            addDamageRate(action, obj, cf::SKILL_VISION_DAMAGE_UP_FOR_SHULK);
        }
    } else {
        addDamageRate(action, obj, cf::SKILL_VISION_HEAL_UP);
    }
}

static inline cf::CfObjectActor* getActor(u32 id) {
    return getObjectActor(findObjectById((int)id));
}

void cf::CVisionTell::advance() {
    int isOver = 0;
    cf::CfObjectActor* target =
        getActor(this->mTargetId);
    if (target == nullptr) isOver = 1;
    else if (target->isDead()) isOver = 1;
    else if (this->mCaller->isDead()) isOver = 1;
    else if (this->mActor->isDead()) isOver = 1;
    else if (this->isUsable(this->mActor) == false) isOver = 1;
    else isOver = (!this->hasUsableArts(this->mActor, 0));
    if (isOver != 0) this->mState = STATE_END;

    cf::CfGameManager::resetCameraTarget();

    cf::CfObjectActor* caller = this->mCaller;
    if (!caller->hasActorStatus(cf::ACTOR_STATE_HELD))
        this->mCaller->setActorStatus(cf::ACTOR_STATE_HELD);
    cf::CfObjectActor* actor = this->mActor;
    if (!actor->hasActorStatus(cf::ACTOR_STATE_HELD))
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
        removeChainEffects(0x7a, this->mActor);
        if (state->mKind == CArtsSelectState::KIND_COMMAND && state->mIndex == CArtsSelectState::COMMAND_TALENT_ART) {
            int isMonadoOpen;
            if (this->mActor->mDataIndex != cf::CHARA_SHULK) {
                isMonadoOpen = 0;
            } else {
                if ((this->mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR) == 0 &&
                    (this->mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) == 0) {
                    isMonadoOpen = 0;
                } else {
                    isMonadoOpen = 1;
                }
            }
            if (isMonadoOpen != 0) break;
        }
        this->mState++;
        break;
    }
    case STATE_END:
        this->setActive(0);
        gCfTPlayClockFlags &= (u8)~PLAY_CLOCK_PAUSED;
        mChainTime.setTime(1.0f, 0);
        this->mState = STATE_IDLE;
        break;
    }
}

// Holds the caller and the called member, or lets them go, and opens or closes the arts menu of the turn.
void cf::CVisionTell::setActive(int active) {
    if (this->mCaller != nullptr) {
        if (active != 0) {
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
        if (active != 0) {
            this->mChainTemp.saveRecasts(this->mActor);
            mWave.set(this->mActor);
            this->mActor->clearRecasts();
            this->mActor->setActorSubStatus(cf::ACTOR_STATE_ORDER_NONE);
            this->mActor->setActorStatus(cf::ACTOR_STATE_HELD);
            this->mActor->clearStatusId(cf::BATTLE_STATUS_GUARD_STANCE);
            this->mActor->rebootAction();

            // Only when the enemy of the vision is within 50 metres.
            u32 id = this->mTargetId;
            cf::CfObjectActor* actor = this->mActor;
            cf::CfObjectActor* target = getActor(id);
            f32 distSq;
            if (target == nullptr) {
                distSq = 99999.0f;
            } else {
                ml::CVec3 diff = *target->getPosVector() - *actor->getPosVector();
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
    if (active != 0) {
        cf::CfGameManager::swapLeader(static_cast<cf::CfObjectMove*>(this->mActor));
        CMenuArtsSelect::setDisabled();
        CMenuArtsSelect::playGlow();
    } else {
        cf::CfGameManager::reorderPlayers();
        CMenuArtsSelect::setDisabled();
    }
}

// Gives the order of `caller` to `actor`, who may use one art against object `targetId`.
int cf::CVisionTell::start(cf::CfObjectActor* caller, cf::CfObjectActor* actor, u32 targetId) {
    int ok;
    if (mState != STATE_IDLE) {
        ok = 0;
    } else {
        if (cf::CBattleManager::getInstance()->mChain.isRunning()) {
            ok = 0;
        } else {
            int isCommuActive = cf::CBattleManager::getInstance()->mSuddenCommu.isActive();
            ok = (isCommuActive == 0);
        }
    }
    if (ok == 0) return 0;

    mState = STATE_START;
    mCaller = caller;
    mActor = actor;
    mTargetId = targetId;
    gCfTPlayClockFlags |= PLAY_CLOCK_PAUSED;
    mChainTime.start((caller->mKindFlags & cf::CfObject::KIND_PC) != 0);
    mChainTime.setTime(0.0f, 1);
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

// Whether the turn blocks the art in the slot: every art until the menu is open (STATE_CHOOSE_ARTS), and except for the
// talent art those that have to be used from behind.
bool cf::CVisionTell::isArtsBlocked(cf::CfObjectActor* obj, int isTalent, int slot) const {
    if (mState != STATE_IDLE) {
        if (isTalent == 0) {
            if (isConeReverseArts(obj, slot)) return true;
        }
        if (mState != STATE_CHOOSE_ARTS) return true;
    }
    return false;
}

bool cf::CVisionTell::canStart(cf::CfObjectActor* obj) {
    if (isUsable(obj) == false) return false;
    return hasUsableArts(obj, 1);
}

bool cf::CVisionTell::isUsable(cf::CfObjectActor* obj) {
    if (obj->isDead()) return false;
    if (!obj->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) return false;
    if (obj->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY)) return false;
    if (obj->mDataIndex == cf::CHARA_SHARLA) {
        if (obj->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE)) return false;
        if (obj->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS)) return false;
        if (obj->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS)) return false;
        f32 a = obj->getTp();
        if (obj->getMaxTp() <= a) return false;
    }
    return true;
}

// Whether one of the arts can be used. Arts that have to be used from behind do not count.
bool cf::CVisionTell::hasUsableArts(cf::CfObjectActor* obj, int needTp) {
    int flags = cf::CAttackParam::USE_RECAST | cf::CAttackParam::USE_NO_TARGET;
    if (needTp) flags |= cf::CAttackParam::USE_NO_TP;

    if (this->mState == STATE_CHOOSE_ARTS) {
        CMenuArtsSelect* menu = CMenuArtsSelect::getInstance();
        if (menu == nullptr) return true;
        for (int i = 0; i <= 8; i++) {
            if (menu->checkSlotBlocked(i) != 0) continue;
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

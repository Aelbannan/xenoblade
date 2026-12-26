#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

#include "kyoshin/cf/CtrlEnemy.hpp"
#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"

namespace cf {
class CBattleManager;
class CActorParam;
}

cf::CtrlEnemy::CtrlEnemy(CfObjectMove* parent) : CtrlAct(parent), mMove(this) {
    mEnemy = getObjectActor(parent);
}

cf::CtrlEnemy::~CtrlEnemy() {
    mMove.giveBackWalker();
}

void cf::CtrlEnemy::updateInput() {
    this->mInputFlags = 0;
    if (this->mEnemy->getActSpeed() > 0.0f) {
        this->decideAction();
        this->runNextAction();
    }
}

// Decides what the enemy does in this frame: keeps still while a status stops it, leaves the battle when its target is
// gone, chooses a target and an action, and checks the distance.
void cf::CtrlEnemy::decideAction() {
    // It does nothing during a talk event, while it talks or gets up, and under these statuses.
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT)
            || this->mEnemy->hasActorStatus(cf::ACTOR_STATE_TALK)
            || this->mEnemy->hasActorStatus(cf::ACTOR_STATE_BATTLE_END)
            || this->mEnemy->hasActorStatus(cf::ACTOR_STATE_GET_UP)
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_FAINT)
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_DOWN)
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_SLEEP)
            || (this->mEnemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_NOT_LISTED)) {
        this->mMove.updateBattleMove();
        this->mMoveRate = 0.0f;
        return;
    }

    if (static_cast<cf::CfObjectEne*>(this->mEnemy)->mSpawnFlags & (cf::CfObjectEne::SPAWN_APPEARS |
        cf::CfObjectEne::SPAWN_ACT_1)) {
        this->mMoveRate = 0.0f;
    }
    if (this->mEnemy->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END) != 0) {
        if (this->mEnemy->mTarget[0] == nullptr) {
            if (this->mEnemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) {
                cf::CBattleManager::getInstance()->unregisterBattleActor(this->mEnemy);
            }
            this->mEnemy->setTargetId(0);
            this->mEnemy->clearObjFlags(cf::ACTOR_WANTS_BATTLE_END);
            this->mEnemy->mActorFlags &= ~cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE;
            if (!this->mEnemy->isDead()) {
                this->mEnemy->setActorStatus(cf::ACTOR_STATE_IDLE);
            }
        } else {
            this->mInputFlags |= INPUT_BATTLE_END;
        }
    } else if (this->mEnemy->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) != 0) {
        if (this->mEnemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) {
            this->mEnemy->clearObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        } else if (!this->mEnemy->isDead()) {
            this->mInputFlags |= INPUT_BATTLE_START;
        }
    }

    if (this->updateMoveAct() != 0) {
        if (!this->mEnemy->hasActorStatus(cf::ACTOR_STATE_IDLE)) {
            this->mMove.UpdateBattleAI();
        }
        return;
    }

    if (this->mEnemy->hasActorStatus(cf::ACTOR_STATE_IDLE)) {
        // Out of battle it looks for someone to attack; without a target it goes on with its movement.
        int hasTarget = 0;
        int targetId;
        if (this->mMove.takeCalledTarget() != 0) {
            targetId = this->mMove.mCallTargetId;
            hasTarget = 1;
        } else if (!(this->mMove.mStateFlags & (cf::CtrlMoveEne::STATE_RETURNING | cf::CtrlMoveEne::STATE_CALLING))) {
            targetId = this->mEnemy->getTargetId();
            if (targetId == 0) {
                targetId = this->pickNoticedMember();
                if (targetId == 0) {
                    targetId = this->mEnemy->findMostHated();
                }
                if (targetId == 0) {
                    targetId = this->pickFamilyTarget();
                }
            }
            if (targetId != 0 && this->mMove.tryStartCall(targetId) != 0) {
                hasTarget = 1;
            }
        }
        if (gmGameFlags & GAME_FLAG_PC_CTRL_OFF) {
            if (!cf::CfGameManager::isFadeInDone()) {
                hasTarget = 0;
            }
        }
        if (hasTarget != 0) {
            this->mEnemy->setTargetId(targetId);
            if (this->mEnemy->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) == 0) {
                this->mEnemy->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
                cf::CfObjectActor* obj = getObjectActor(findObjectById(targetId));
                this->mEnemy->addHate(obj, 10.0f, 0.0f, 0.0f);
            }
        } else {
            this->mMove.dispatchMoveHook();
        }
    } else {
        if (this->mEnemy->hasActorStatus(cf::ACTOR_STATE_LOST_TARGET)) {
            this->mMoveRate = 0.0f;
        } else if (this->mEnemy->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK)) {
            this->mMoveRate = 4.0f;
        } else if (!this->mEnemy->hasActorStatus(cf::ACTOR_STATE_ANY_HURT)) {
            this->approachActionTarget();
        }
        this->mMove.UpdateBattleAI();
    }

    if (this->mEnemy->hasActorStatus(cf::ACTOR_STATE_HELD)
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_BIND)
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_NO_MOVE)) {
        this->mMoveRate = 0.0f;
    }

    if (this->mEnemy->hasActorStatus(cf::ACTOR_STATE_IDLE)
            || this->mEnemy->hasActorStatus(cf::ACTOR_STATE_BATTLE)
            || this->mEnemy->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) {
        if (this->mEnemy->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0) {
            if (!this->mEnemy->getMoveSpeedRate()) {
                this->mEnemy->clearObjFlags(cf::ACTOR_WANTS_TURN);
            } else {
                this->mMoveRate = 0.0f;
                this->mEnemy->setRotY(this->mMoveAngle);
                this->mEnemy->startAct(cf::ACTION_TURN, 0, -0x1, 0x1);
                this->mEnemy->clearObjFlags(cf::ACTOR_WANTS_TURN);
            }
        }
    }
}

float cf::CfObjectMove::getMoveSpeedRate() {
    return mSpeedRate;
}

// Picks a party member to attack: lists the candidates for the enemy's way
// of noticing (cone of view, hearing, arts use, low health) and returns the id
// of the first one that is alive, close enough in level and not hidden by a
// range-reducing status.
int cf::CtrlEnemy::pickNoticedMember() {
    if (*this->mEnemy->getDetects() == cf::CActorParam::DETECT_NONE ||
        getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_NO_DETECTION) {
        return 0;
    }
    if (cf::CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_NO_ENEMY_SEARCH) != 0) {
        return 0;
    }

    // Eye position: the head sample, else one unit above the actor.
    ml::CMat34* head = this->mEnemy->getEffectPointMatrix(0x64);
    ml::CVec3 eye;
    eye.set(head != nullptr ? head->getTranslation()
                      : *this->mEnemy->getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f));

    CfEnumListHolder holder;
    switch (*this->mEnemy->getDetects()) {
    case cf::CActorParam::DETECT_SIGHT: {
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_SKIP_E5 |
                cf::CfObjEnumList::ENUM_OPT_ALIVE);
        ml::CVec3* pos = this->mEnemy->getPosVector();
        holder.filterInCone(pos, 0, *this->mEnemy->getSearchRange(),
                                     *this->mEnemy->getSearchAngle(),
                                     this->mEnemy->getRotY());
        holder.get()->filterLineOfSight(&eye, 0);
        break;
    }
    case cf::CActorParam::DETECT_SOUND: {
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_SKIP_E6 |
                cf::CfObjEnumList::ENUM_OPT_ALIVE);
        ml::CVec3* pos = this->mEnemy->getPosVector();
        holder.filterInRange(pos, 0, *this->mEnemy->getSearchRange());
        holder.get()->filterLineOfSight(&eye, 0);
        break;
    }
    case cf::CActorParam::DETECT_ARTS: {
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
        ml::CVec3* pos = this->mEnemy->getPosVector();
        holder.filterInRange(pos, 0, *this->mEnemy->getSearchRange());
        holder.get()->filterArtsKind(0);
        holder.get()->filterLineOfSight(&eye, 0);
        break;
    }
    case cf::CActorParam::DETECT_LOW_HP: {
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
        ml::CVec3* pos = this->mEnemy->getPosVector();
        holder.filterInRange(pos, 0, *this->mEnemy->getSearchRange());
        holder.get()->filterHpRatioBelow(0, 0.15f);
        break;
    }
    }

    int id;
    for (int i = 0; i < holder.get()->mObjList.mCount; i++) {
        id = holder.get()->getObjectIdAt(i);
        cf::CfObjectActor* obj = getObjectActor(findObjectById(id));
        if (obj->mTarget[0] != nullptr && (obj->mTarget[0]->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE)) {
            continue;
        }
        if (obj != cf::CfGameManager::getPlayer(0) && obj->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) {
            continue;
        }
        // Enemies without a name ignore anyone six or more levels above them.
        cf::CfObjectActor* actor = this->mEnemy;
        if (actor->mNamed == 0
            && (int)(obj->getLevel() - actor->getLevel()) >= 6) {
            continue;
        }

        f32 distSq = (*obj->getPosVector() - *this->mEnemy->getPosVector()).lenSq();
        // The status against this enemy's way of noticing shortens its range.
        if (this->mEnemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_SWIMS) {
            if (obj->isStatusActive(cf::BATTLE_STATUS_NOTICED_LESS_IN_WATER)) {
                cf::CBattleStateEntry* entry = obj->findStatusEntry(cf::BATTLE_STATUS_NOTICED_LESS_IN_WATER);
                f32 range = (100 - entry->mValue) * *this->mEnemy->getSearchRange() / 100.0f;
                if (range * range < distSq) {
                    continue;
                }
            }
        } else if (this->mEnemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) {
            if (obj->isStatusActive(cf::BATTLE_STATUS_NOTICED_LESS_IN_AIR)) {
                cf::CBattleStateEntry* entry = obj->findStatusEntry(cf::BATTLE_STATUS_NOTICED_LESS_IN_AIR);
                f32 range = (100 - entry->mValue) * *this->mEnemy->getSearchRange() / 100.0f;
                if (range * range < distSq) {
                    continue;
                }
            }
        } else {
            if (obj->isStatusActive(cf::BATTLE_STATUS_NOTICED_LESS_ON_GROUND)) {
                cf::CBattleStateEntry* entry = obj->findStatusEntry(cf::BATTLE_STATUS_NOTICED_LESS_ON_GROUND);
                f32 range = (100 - entry->mValue) * *this->mEnemy->getSearchRange() / 100.0f;
                if (range * range < distSq) {
                    continue;
                }
            }
        }
        if (!obj->isDead()) {
            return id;
        }
    }
    return 0;
}

// For an enemy that assists its kind: the most hated target of another enemy of the same family in reach, 0 for none.
int cf::CtrlEnemy::pickFamilyTarget() {
    if (!this->mEnemy->isAssist()) return 0;
    if (cf::CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_NO_ENEMY_SEARCH) !=
        0) {
        return 0;
    }
    CfEnumListHolder holder;
    this->mEnemy->getDetects();
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, 0);
    ml::CVec3* pos = this->mEnemy->getPosVector();
    f32 range = *this->mEnemy->getSearchRange();
    holder.get()->filterInRange(pos, 0, range);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* obj = getObjectActor(
            findObjectById(holder.get()->getObjectIdAt(i)));
        if (obj == nullptr) continue;
        int family = obj->getFamily();
        int ownFamily = this->mEnemy->getFamily();
        if (ownFamily != family) continue;
        return obj->findMostHated();
    }
    return 0;
}

// Direction to `goal` into `out`. With `straight` it does not look at the walk map; otherwise `outStraight` tells
// whether the way is straight. Returns 0 when there is no way.
int cf::CtrlEnemy::computeAimVec(ml::CVec3* out, u8* outStraight, const ml::CVec3* goal, int lerp, int straight) {
    if (straight != 0) {
        *outStraight = 0;
        this->mMove.aimMove(out, goal, lerp);
        return 1;
    }
    return this->mMove.seekTo(out, outStraight, goal, lerp);
}

int cf::CtrlEnemy::findPlaceAway(ml::CVec3* out, const ml::CVec3* target) {
    return mMove.findPlaceAwayFrom(out, target, 30.0f);
}

int cf::CtrlEnemy::calcSwayDir(ml::CVec3* out) {
    return mMove.swayMove(out);
}

bool cf::CtrlEnemy::canWalkTo(ml::CVec3* goal, int straight) {
    return mMove.canWalkTo(goal, straight);
}

bool cf::CtrlEnemy::canUseRoutes() {
    return mMove.isOnWalkGraph();
}



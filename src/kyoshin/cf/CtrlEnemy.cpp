#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CtrlEnemy.hpp"
#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"

namespace cf {
class CtrlBase;
class CBattleManager;
class CActorParam;
}

cf::CtrlEnemy::CtrlEnemy(CfObjectMove* parent) : CtrlAct(parent), mMove(this) {
    mEnemy = getObjectActor(parent);
}

cf::CtrlEnemy::~CtrlEnemy() {
    mMove.releaseMoveNode();
}

void cf::CtrlEnemy::updateInput() {
    this->mInputFlags = 0;
    if (this->mEnemy->getActSpeed() > 0.0f) {
        this->decideAction();
        this->parseActEntry();
    }
}

// Decides what the enemy does in this frame: keeps still while a status stops it, leaves the battle when its target is
// gone, chooses a target and an action, and checks the distance.
void cf::CtrlEnemy::decideAction() {
    // Early-exit gates: global camera flag, actor status, battle-cmd status.
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT) != 0
            || this->mEnemy->hasActorStatus(cf::ACTOR_STATE_TALK)
            || this->mEnemy->hasActorStatus(cf::ACTOR_STATE_BATTLE_END)
            || this->mEnemy->hasActorStatus(cf::ACTOR_STATE_GET_UP)
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_FAINT) != 0
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_DOWN) != 0
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_SLEEP) != 0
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
            if (this->mEnemy->isDead() == 0) {
                this->mEnemy->setActorStatus(cf::ACTOR_STATE_IDLE);
            }
        } else {
            this->mInputFlags |= INPUT_BATTLE_END;
        }
    } else if (this->mEnemy->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) != 0) {
        if (this->mEnemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) {
            this->mEnemy->clearObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        } else if (this->mEnemy->isDead() == 0) {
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
        // Action re-selection: keep the current target while a new one resolves.
        int kept = 0;
        int enemy;
        if (this->mMove.takeCalledTarget() != 0) {
            enemy = this->mMove.mCallTargetId;
            kept = 1;
        } else if (!(this->mMove.mStateFlags & (cf::CtrlMoveEne::STATE_RETURNING | cf::CtrlMoveEne::STATE_CALLING))) {
            enemy = this->mEnemy->getTargetId();
            if (enemy == 0) {
                enemy = this->pickNearestEnemy();
                if (enemy == 0) {
                    enemy = this->mEnemy->findMostHated();
                }
                if (enemy == 0) {
                    enemy = this->pickSameTypeEnemy();
                }
            }
            if (enemy != 0 && this->mMove.tryStartCall(enemy) != 0) {
                kept = 1;
            }
        }
        if (gmGameFlags & GAME_FLAG_PC_CTRL_OFF) {
            if (cf::CfGameManager::isFadeInDone() == 0) {
                kept = 0;
            }
        }
        if (kept != 0) {
            this->mEnemy->setTargetId(enemy);
            if (this->mEnemy->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) == 0) {
                this->mEnemy->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
                cf::CfObjectActor* obj = getObjectActor(findObjectById(enemy));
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
        } else if (!this->mEnemy->hasActorStatus(0x800)) {
            this->approachActionTarget();
        }
        this->mMove.UpdateBattleAI();
    }

    if (this->mEnemy->hasActorStatus(cf::ACTOR_STATE_HELD)
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_BIND) != 0
            || this->mEnemy->isStatusActive(cf::BATTLE_STATUS_NO_MOVE) != 0) {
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

// Picks an enemy to attack on sight: lists the candidates for the actor's way
// of noticing (cone of view, hearing, arts use, low health) and returns the id
// of the first one that is alive, close enough in level and not hidden by a
// range-reducing status.
int cf::CtrlEnemy::pickNearestEnemy() {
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
        holder.rebuildByDistanceCone(pos, 0, *this->mEnemy->getSearchRange(),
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
        holder.get()->filterValueBelow(0, 0.15f);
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
            if (obj->isStatusActive(0xba)) {
                cf::CBattleStateEntry* entry = obj->findStatusEntry(0xba);
                f32 range = (100 - entry->mValue) * *this->mEnemy->getSearchRange() / 100.0f;
                if (range * range < distSq) {
                    continue;
                }
            }
        } else if (this->mEnemy->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) {
            if (obj->isStatusActive(0xbb)) {
                cf::CBattleStateEntry* entry = obj->findStatusEntry(0xbb);
                f32 range = (100 - entry->mValue) * *this->mEnemy->getSearchRange() / 100.0f;
                if (range * range < distSq) {
                    continue;
                }
            }
        } else {
            if (obj->isStatusActive(0xb9)) {
                cf::CBattleStateEntry* entry = obj->findStatusEntry(0xb9);
                f32 range = (100 - entry->mValue) * *this->mEnemy->getSearchRange() / 100.0f;
                if (range * range < distSq) {
                    continue;
                }
            }
        }
        if (obj->isDead() == 0) {
            return id;
        }
    }
    return 0;
}

// For an enemy that assists its kind: the most hated target of another enemy of the same family in reach, 0 for none.
int cf::CtrlEnemy::pickSameTypeEnemy() {
    if (this->mEnemy->isAssist() == 0) return 0;
    if (cf::CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_NO_ENEMY_SEARCH) !=
        0) {
        return 0;
    }
    CfEnumListHolder holder;
    this->mEnemy->getDetects();
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, 0);
    ml::CVec3* pos = this->mEnemy->getPosVector();
    f32 gauge = *this->mEnemy->getSearchRange();
    holder.get()->filterInRange(pos, 0, gauge);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* obj = getObjectActor(
            findObjectById(holder.get()->getObjectIdAt(i)));
        if (obj == nullptr) continue;
        int objId = obj->getFamily();
        int battleId = this->mEnemy->getFamily();
        if (battleId != objId) continue;
        return obj->findMostHated();
    }
    return 0;
}

// Direction to the target into `out`. With `gate` straight ahead, otherwise along the route. Returns 0 when there is no
// way.
int cf::CtrlEnemy::computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* src, int flag, int gate) {
    if (gate != 0) {
        *outFlag = 0;
        this->mMove.aimMove(out, src, flag);
        return 1;
    }
    return this->mMove.seekTo(out, outFlag, src, flag);
}

int cf::CtrlEnemy::findRoute(ml::CVec3* out, const ml::CVec3* pos) {
    return mMove.requestCachedRoute(out, pos, 30.0f);
}

int cf::CtrlEnemy::calcSwayDir(ml::CVec3* out) {
    return mMove.swayMove(out);
}

int cf::CtrlEnemy::canWalkTo(ml::CVec3* out, int flag) {
    return mMove.followRoute(out, flag);
}

int cf::CtrlEnemy::canUseRoutes() {
    return mMove.isOnWalkGraph();
}



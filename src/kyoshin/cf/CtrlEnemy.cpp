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

// Build the CtrlAct base, construct the +0x84 enemy
// move controller (owned by this controller), then cache the battle actor
// resolved from the parent object.
cf::CtrlEnemy::CtrlEnemy(CfObjectMove* parent) : CtrlAct(parent), mMove(this) {
    mEnemy = MapFx_ResolveOwner(parent);
}

cf::CtrlEnemy::~CtrlEnemy() {
    // Release the +0x84 move controller's pooled move node.
    mMove.releaseMoveNode();
}

// Retail CtrlEnemy_UnkFunc_8008772C: reset the +0x04 flag word,
// then, while the battle actor's embedded move sub-object reports a positive
// +0x8C gauge, run the self vtable slots 0x8C then 0x58.
void cf::CtrlEnemy::updateInput() {
    this->mInputFlags = 0;
    if (this->mEnemy->getActSpeed() > 0.0f) {
        this->decideAction();
        this->parseActEntry();
    }
}

// Retail CtrlEnemy_UnkFunc_800877A8: the enemy's main tick.
// Early-exit gates (global flag / battle-cmd bits / arts slots) reset the
// +0x14 counter via CtrlMoveEne_UpdateBattleMove; otherwise the battle actor's embedded
// move sub-object and battle-cmd flags drive the follow-up work: swapping
// the drive target, re-selecting an action (sub slot 0x4C / the UnkFunc
// helpers / v2E8), then the final arts-category + distance wall checks.
void cf::CtrlEnemy::decideAction() {
    // Early-exit gates: global camera flag, actor status, battle-cmd status.
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) != 0
            || this->mEnemy->hasActorStatus(0x1)
            || this->mEnemy->hasActorStatus(0x8)
            || this->mEnemy->hasActorStatus(0x18)
            || this->mEnemy->isStatusActive(0xf) != 0
            || this->mEnemy->isStatusActive(0x10) != 0
            || this->mEnemy->isStatusActive(0x9) != 0
            || (this->mEnemy->mActorFlags & 0x2000)) {
        this->mMove.updateBattleMove();
        this->mMoveRate = 0.0f;
        return;
    }

    // Attack-gauge reset when the actor's flag word shows it; then drive the
    // embedded move sub-object by battle-cmd state.
    if (static_cast<cf::CfObjectEne*>(this->mEnemy)->mSpawnFlags & 0x6) {
        this->mMoveRate = 0.0f;
    }
    if (this->mEnemy->checkStateFlags(0x200) != 0) {
        if (this->mEnemy->mTarget[0] == 0) {
            if (this->mEnemy->mActorFlags & 0x08000000) {
                cf::CBattleManager::getInstance()->unregisterBattleActor(this->mEnemy);
            }
            this->mEnemy->CObjectParam_setTargetId(0);
            this->mEnemy->setStateBitFlag(0x200);
            this->mEnemy->mActorFlags &= ~0x08000000;
            if (this->mEnemy->isDead() == 0) {
                this->mEnemy->dispatchItemLoad(0x3);
            }
        } else {
            this->mInputFlags |= 0x8;
        }
    } else if (this->mEnemy->checkStateFlags(0x100) != 0) {
        if (this->mEnemy->mActorFlags & 0x08000000) {
            this->mEnemy->setStateBitFlag(0x100);
        } else if (this->mEnemy->isDead() == 0) {
            this->mInputFlags |= 0x4;
        }
    }

    if (this->updateMoveAct() != 0) {
        if (!this->mEnemy->hasActorStatus(0x3)) {
            this->mMove.UpdateBattleAI();
        }
        return;
    }

    if (this->mEnemy->hasActorStatus(0x3)) {
        // Action re-selection: keep the current target while a new one resolves.
        int kept = 0;
        int enemy;
        if (this->mMove.takeCalledTarget() != 0) {
            enemy = this->mMove.mCallTargetId;
            kept = 1;
        } else if (!(this->mMove.mStateFlags & 0x9000)) {
            enemy = this->mEnemy->CObjectParam_getTargetId();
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
        if (gmGameFlags & 0x2000) {
            if (cf::CfGameManager::isSceneReadyForInput() == 0) {
                kept = 0;
            }
        }
        if (kept != 0) {
            this->mEnemy->CObjectParam_setTargetId(enemy);
            if (this->mEnemy->checkStateFlags(0x100) == 0) {
                this->mEnemy->setStateBitMask(0x100);
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(enemy));
                this->mEnemy->addHate(obj, 10.0f, 0.0f, 0.0f);
            }
        } else {
            this->mMove.dispatchMoveHook();
        }
    } else {
        if (this->mEnemy->hasActorStatus(0x5)) {
            this->mMoveRate = 0.0f;
        } else if (this->mEnemy->hasActorStatus(0x19)) {
            this->mMoveRate = 4.0f;
        } else if (!this->mEnemy->hasActorStatus(0x800)) {
            this->approachActionTarget();
        }
        this->mMove.UpdateBattleAI();
    }

    if (this->mEnemy->hasActorStatus(0x4000)
            || this->mEnemy->isStatusActive(0x6) != 0
            || this->mEnemy->isStatusActive(0xcd) != 0) {
        this->mMoveRate = 0.0f;
    }

    if (this->mEnemy->hasActorStatus(0x3)
            || this->mEnemy->hasActorStatus(0x6)
            || this->mEnemy->hasActorStatus(0x806)) {
        if (this->mEnemy->checkStateFlags(0x4) != 0) {
            if (!this->mEnemy->getMoveSpeedRate()) {
                this->mEnemy->setStateBitFlag(0x4);
            } else {
                this->mMoveRate = 0.0f;
                this->mEnemy->setRotY(this->mMoveAngle);
                this->mEnemy->startAct(0x3, 0, -0x1, 0x1);
                this->mEnemy->setStateBitFlag(0x4);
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
    if (*this->mEnemy->getDetects() == 0 || getGimmickGlobal()->mFlags & 0x20000) {
        return 0;
    }
    if (cf::CBattleManager::getInstance()->CheckUnk84Flag(0x1000) != 0) {
        return 0;
    }

    // Eye position: the head sample, else one unit above the actor.
    ml::CMat34* head = this->mEnemy->getEffectPointMatrix(0x64);
    ml::CVec3 eye;
    eye.set(head != 0 ? head->getTranslation()
                      : *this->mEnemy->getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f));

    CfEnumListHolder holder;
    switch (*this->mEnemy->getDetects()) {
    case 1: {
        holder.get()->startEnumObjects(0x20, 0x900);
        ml::CVec3* pos = this->mEnemy->getPosVector();
        holder.rebuildByDistanceCone(pos, 0, *this->mEnemy->getSearchRange(),
                                     *this->mEnemy->getSearchAngle(),
                                     this->mEnemy->getRotY());
        holder.get()->filterLineOfSight(&eye, 0);
        break;
    }
    case 2: {
        holder.get()->startEnumObjects(0x20, 0xa00);
        ml::CVec3* pos = this->mEnemy->getPosVector();
        holder.filterInRange(pos, 0, *this->mEnemy->getSearchRange());
        holder.get()->filterLineOfSight(&eye, 0);
        break;
    }
    case 3: {
        holder.get()->startEnumObjects(0x20, 0x800);
        ml::CVec3* pos = this->mEnemy->getPosVector();
        holder.filterInRange(pos, 0, *this->mEnemy->getSearchRange());
        holder.get()->filterArtsKind(0);
        holder.get()->filterLineOfSight(&eye, 0);
        break;
    }
    case 4: {
        holder.get()->startEnumObjects(0x20, 0x800);
        ml::CVec3* pos = this->mEnemy->getPosVector();
        holder.filterInRange(pos, 0, *this->mEnemy->getSearchRange());
        holder.get()->filterValueBelow(0, 0.15f);
        break;
    }
    }

    int id;
    for (int i = 0; i < holder.get()->mObjList.mCount; i++) {
        id = holder.get()->getObjectIdAt(i);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(id));
        if (obj->mTarget[0] != 0 && (obj->mTarget[0]->mClimbFlags & 1)) {
            continue;
        }
        if (obj != cf::CfGameManager::getPlayer(0) && obj->hasActorStatus(0x802)) {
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
        if (this->mEnemy->mActorFlags & 0x10000) {
            if (obj->isStatusActive(0xba)) {
                cf::CBattleStateEntry* entry = obj->findStatusEntry(0xba);
                f32 range = (100 - entry->mValue) * *this->mEnemy->getSearchRange() / 100.0f;
                if (range * range < distSq) {
                    continue;
                }
            }
        } else if (this->mEnemy->mActorFlags & 0x100) {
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

// Retail CtrlEnemy_UnkFunc_80088620: hunt the battle enum list
// for an enemy whose vtable-0xE0 id matches the battle actor's, and return
// the enemy's vtable-0x2E8 action object if found. Gate: the battle actor
// must report a nonzero +0x260 state and the battle manager must be idle
// (slot 0x28 with 0x1000). The list is filtered to 0x80000000 entries and
// the sub-object slot-0xAC position feeds filterInRange first.
int cf::CtrlEnemy::pickSameTypeEnemy() {
    if (this->mEnemy->isAssist() == 0) return 0;
    if (cf::CBattleManager::getInstance()->CheckUnk84Flag(0x1000) !=
        0) {
        return 0;
    }
    CfEnumListHolder holder;
    this->mEnemy->getDetects();
    holder.get()->startEnumObjects(0x80000000, 0);
    ml::CVec3* pos = this->mEnemy->getPosVector();
    f32 gauge = *this->mEnemy->getSearchRange();
    holder.get()->filterInRange(pos, 0, gauge);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* obj = MapFx_ResolveOwner(
            findObjectById(holder.get()->getObjectIdAt(i)));
        if (obj == 0) continue;
        int objId = obj->getFamily();
        int battleId = this->mEnemy->getFamily();
        if (battleId != objId) continue;
        // Reuse objId's (now-dead) register web for the v2E8 result so it
        // keeps the same saved register across the dtor call (retail puts
        // both values in r31).
        objId = obj->findMostHated();
        return objId;
    }
    return 0;
}

// Retail CtrlEnemy_UnkFunc_80088800: the gate arg (r8) routes
// to the +0x84 move-controller helpers. With a nonzero gate the out-flag
// byte is zeroed, the horizontal direction is computed via aimMoveTarget
// (which receives the flag arg) and 1 is returned; otherwise moveBaseSeekTo
// fills the out vector and returns its status.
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
    return mMove.dispatchScnCmd();
}



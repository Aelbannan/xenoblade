// Auto-scaffolded catalog TU for kyoshin/cf/CtrlEnemy
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CtrlEnemy.hpp"
#include "kyoshin/cf/CtrlMoveEne.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"

namespace cf {
class CtrlBase;
class CBattleManager;
class CActorParam;
}

// Retail 0x80087F80: build the CtrlAct base, construct the +0x84 enemy
// move controller (owned by this controller), then cache the battle actor
// resolved from the parent object.
cf::CtrlEnemy::CtrlEnemy(void* parent) : CtrlAct(parent), mMove(this) {
    field_0x80 = (cf::CfObjectActor*)MapFx_ResolveOwner(parent);
}

cf::CtrlEnemy::~CtrlEnemy() {
    // Release the +0x84 move controller's pooled move node.
    mMove.releaseMoveNode();
}

// Retail CtrlEnemy_UnkFunc_8008772C (0x80088104): reset the +0x04 flag word,
// then, while the battle actor's embedded move sub-object reports a positive
// +0x8C gauge, run the self vtable slots 0x8C then 0x58.
void cf::CtrlEnemy::updateInput() {
    this->mField4 = 0;
    if (this->field_0x80->CfObject_getMoveSpeedRate() > 0.0f) {
        this->decideAction();
        this->parseActEntry();
    }
}

// Retail CtrlEnemy_UnkFunc_800877A8 (0x80088180): the enemy's main tick.
// Early-exit gates (global flag / battle-cmd bits / arts slots) reset the
// +0x14 counter via CtrlMoveEne_UpdateBattleMove; otherwise the battle actor's embedded
// move sub-object and battle-cmd flags drive the follow-up work: swapping
// the drive target, re-selecting an action (sub slot 0x4C / the UnkFunc
// helpers / v2E8), then the final arts-category + distance wall checks.
void cf::CtrlEnemy::decideAction() {
    // Early-exit gates: global camera flag, actor status, battle-cmd status.
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) != 0
            || this->field_0x80->hasActorStatus(0x1)
            || this->field_0x80->hasActorStatus(0x8)
            || this->field_0x80->hasActorStatus(0x18)
            || this->field_0x80->CBattleState_isStatusActive(0xf) != 0
            || this->field_0x80->CBattleState_isStatusActive(0x10) != 0
            || this->field_0x80->CBattleState_isStatusActive(0x9) != 0
            || (this->field_0x80->unk3374 & 0x2000)) {
        this->mMove.updateBattleMove();
        this->mField14 = 0.0f;
        return;
    }

    // Attack-gauge reset when the actor's flag word shows it; then drive the
    // embedded move sub-object by battle-cmd state.
    if (static_cast<cf::CfObjectEne*>(this->field_0x80)->field_0x45ca & 0x6) {
        this->mField14 = 0.0f;
    }
    if (this->field_0x80->checkStateFlags(0x200) != 0) {
        if (this->field_0x80->mTarget[0] == 0) {
            if (this->field_0x80->unk3374 & 0x08000000) {
                cf::CBattleManager::getInstance()->unregisterBattleActor(this->field_0x80);
            }
            this->field_0x80->CObjectParam_signalActionEnd(0);
            this->field_0x80->setStateBitFlag(0x200);
            this->field_0x80->unk3374 &= ~0x08000000;
            if (this->field_0x80->CActorParam_isBattleLocked() == 0) {
                dispatchItemLoad(this->field_0x80, 0x3);
            }
        } else {
            this->mField4 |= 0x8;
        }
    } else if (this->field_0x80->checkStateFlags(0x100) != 0) {
        if (this->field_0x80->unk3374 & 0x08000000) {
            this->field_0x80->setStateBitFlag(0x100);
        } else if (this->field_0x80->CActorParam_isBattleLocked() == 0) {
            this->mField4 |= 0x4;
        }
    }

    if (this->handleActKind() != 0) {
        if (!this->field_0x80->hasActorStatus(0x3)) {
            this->mMove.UpdateBattleAI();
        }
        return;
    }

    if (this->field_0x80->hasActorStatus(0x3)) {
        // Action re-selection: keep the current target while a new one resolves.
        int kept = 0;
        int enemy;
        if (this->mMove.consumeTargetResolve() != 0) {
            enemy = this->mMove.mLatchedActorId;
            kept = 1;
        } else if (!(this->mMove.mStateFlags & 0x9000)) {
            enemy = this->field_0x80->CObjectParam_getSelfObjectId();
            if (enemy == 0) {
                enemy = this->pickNearestEnemy();
                if (enemy == 0) {
                    enemy = (int)this->field_0x80->CActorParam_findMaxGaugeEntry();
                }
                if (enemy == 0) {
                    enemy = this->pickSameTypeEnemy();
                }
            }
            if (enemy != 0 && this->mMove.tryLatchTargetActor(enemy) != 0) {
                kept = 1;
            }
        }
        if (gmGameFlags & 0x2000) {
            if (cf::CfGameManager::isSceneReadyForInput() == 0) {
                kept = 0;
            }
        }
        if (kept != 0) {
            this->field_0x80->CObjectParam_signalActionEnd(enemy);
            if (this->field_0x80->checkStateFlags(0x100) == 0) {
                this->field_0x80->setStateBitMask(0x100);
                void* obj = MapFx_ResolveOwner(findObjectById(enemy));
                this->field_0x80->CActorParam_addHate(obj, 10.0f, 0.0f, 0.0f);
            }
        } else {
            this->mMove.dispatchMoveHook();
        }
    } else {
        if (this->field_0x80->hasActorStatus(0x5)) {
            this->mField14 = 0.0f;
        } else if (this->field_0x80->hasActorStatus(0x19)) {
            this->mField14 = 4.0f;
        } else if (!this->field_0x80->hasActorStatus(0x800)) {
            this->updateActMain();
        }
        this->mMove.UpdateBattleAI();
    }

    if (this->field_0x80->hasActorStatus(0x4000)
            || this->field_0x80->CBattleState_isStatusActive(0x6) != 0
            || this->field_0x80->CBattleState_isStatusActive(0xcd) != 0) {
        this->mField14 = 0.0f;
    }

    if (this->field_0x80->hasActorStatus(0x3)
            || this->field_0x80->hasActorStatus(0x6)
            || this->field_0x80->hasActorStatus(0x806)) {
        if (this->field_0x80->checkStateFlags(0x4) != 0) {
            if (!this->field_0x80->CfObject_getMoveFactor()) {
                this->field_0x80->setStateBitFlag(0x4);
            } else {
                this->mField14 = 0.0f;
                this->field_0x80->CfObject_setMoveHeadAngle(this->mFieldC);
                this->field_0x80->setAnimModeArgs(0x3, 0, -0x1, 0x1);
                this->field_0x80->setStateBitFlag(0x4);
            }
        }
    }
}

float cf::CfObjectMove::CfObject_getMoveFactor() {
    return mField6EC;
}

// Retail CtrlEnemy_UnkFunc_80087EEC (0x80087EEC): pick an enemy action
// target. Gates on the battle state word (vtable 0x258), the global gimmick
// flags and the battle manager, builds a state-filtered candidate list, then
// scans it for the nearest eligible enemy (distance / arts-power wall) and
// returns its id.
int cf::CtrlEnemy::pickNearestEnemy() {
    // Anchor-position buffers. Declaration order mirrors the retail frame
    // (MWCC allocates locals downward): u32 cmdWord @0x08, holder @0x10,
    // diff @0x18, sumTmp @0x24, distSqTmp @0x30, lifted @0x3c, upVec @0x48,
    // probePos @0x54, anchor @0x60, powTmp @0x70.
    u32 cmdWord;
    f32 diff[3];
    f32 sumTmp[3];
    f32 distSqTmp[3];
    f32 lifted[3];
    f32 upVec[3];
    f32 probePos[3];
    ml::CVec3 anchor;
    f64 powTmp;
    int i;
    int id;
    cf::CfObjectActor* obj;
    ml::CVec3* pos;
    void* sub;
    cf::CfObjectActor* actor;

    if (*this->field_0x80->CActorParam_UnkVirtualFunc113() == 0 ||
        getUnk80664658()->mFlags & 0x20000) {
        return 0;
    }
    if (cf::CBattleManager::getInstance()->CheckUnk84Flag(
            0x1000) != 0) {
        return 0;
    }
    {
        // Anchor position: slot 0x12C probe (arg 0x64) yields a ready
        // position block; otherwise lift the slot-0xAC position by (0,1,0).
        f32* src;
        nw4r::math::MTX34* probe = this->field_0x80->CfObject_getPosSample(0x64);
        if (probe != 0) {
            probePos[0] = probe->_03;
            probePos[1] = probe->_13;
            probePos[2] = probe->_23;
            src = &probePos[0];
        } else {
            upVec[0] = 0.0f;
            upVec[1] = 1.0f;
            upVec[2] = 0.0f;
            cf::CtrlEnemyPos4* base =
                (cf::CtrlEnemyPos4*)this->field_0x80->CfObject_getPosVector();
            sumTmp[0] = base->e0 + upVec[0];
            sumTmp[1] = base->e1 + upVec[1];
            sumTmp[2] = base->e2 + upVec[2];
            lifted[0] = sumTmp[0];
            lifted[1] = sumTmp[1];
            lifted[2] = sumTmp[2];
            src = &lifted[0];
        }
        anchor.x = src[0];
        anchor.y = src[1];
        anchor.z = src[2];
    }
    CfEnumListHolder holder;
    switch (*this->field_0x80->CActorParam_UnkVirtualFunc113()) {
    case 1:
        holder.get()->startEnumObjects(0x20, 0x900);
        pos = this->field_0x80->CfObject_getPosVector();
        powTmp = this->field_0x80->CfObject_getMoveHeadAngle();
        {
            f32 f270 = *this->field_0x80->CActorParam_UnkVirtualFunc119();
            f32 f268 = *this->field_0x80->CActorParam_UnkVirtualFunc117();
            holder.get()->rebuildByDistanceCone(pos, 0, f268, f270, (f32)powTmp);
        }
        holder.get()->filterLineOfSight(&anchor, 0);
        break;
    case 2:
        holder.get()->startEnumObjects(0x20, 0xa00);
        pos = this->field_0x80->CfObject_getPosVector();
        {
            f32 f268 = *this->field_0x80->CActorParam_UnkVirtualFunc117();
            holder.get()->filterInRange(pos, 0, f268);
        }
        holder.get()->filterLineOfSight(&anchor, 0);
        break;
    case 3:
        holder.get()->startEnumObjects(0x20, 0x800);
        pos = this->field_0x80->CfObject_getPosVector();
        {
            f32 f268 = *this->field_0x80->CActorParam_UnkVirtualFunc117();
            holder.get()->filterInRange(pos, 0, f268);
        }
        holder.get()->filterArtsKind(0);
        holder.get()->filterLineOfSight(&anchor, 0);
        break;
    case 4:
        holder.get()->startEnumObjects(0x20, 0x800);
        pos = this->field_0x80->CfObject_getPosVector();
        {
            f32 f268 = *this->field_0x80->CActorParam_UnkVirtualFunc117();
            holder.get()->filterInRange(pos, 0, f268);
        }
        holder.get()->filterValueBelow(0, 0.15f);
        break;
    }
    // Scan candidates: nearest eligible enemy wins.
    for (i = 0; i < (int)holder.get()->mObjList.mCount; i++) {
        id = holder.get()->getObjectIdAt(i);
        obj = (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById(id));
        if (obj->mTarget[0] != 0 &&
            (((cf::CtrlEnemySubFlag*)obj->mTarget[0])->field_530 & 1) != 0) {
            continue;
        }
        sub = static_cast<cf::CfObjectMove*>(obj);
        if (sub != cf::CfGameManager::getPlayer(0)) {
            cmdWord = *reinterpret_cast<cf::CObjectState*>(obj->CActorState::unk4)->getStateData();
            if (testActorStatus(obj, &cmdWord, 0x802) != 0) {
                continue;
            }
        }
        actor = this->field_0x80;
        if (actor->unk15F0 == 0 && (int)(obj->CActorParam_getActorLevel() - actor->CActorParam_getActorLevel()) >= 6) {
            continue;
        }
        // Squared distance from the anchor to the candidate.
        {
            cf::CtrlEnemyPos4* pa = (cf::CtrlEnemyPos4*)actor->CfObject_getPosVector();
            cf::CtrlEnemyPos4* pb = (cf::CtrlEnemyPos4*)obj->CfObject_getPosVector();
            diff[0] = pb->e0 - pa->e0;
            diff[1] = pb->e1 - pa->e1;
            diff[2] = pb->e2 - pa->e2;
        }
        {
            u32 flags = actor->unk3374;
            // Arts-category probe picked from the actor's flags.
            int artId;
            if (flags & 0x10000) {
                artId = 0xba;
            } else if (flags & 0x100) {
                artId = 0xbb;
            } else {
                artId = 0xb9;
            }
            distSqTmp[0] = diff[0];
            distSqTmp[1] = diff[1];
            f32 distSq = diff[2];
            distSq = distSqTmp[0] * distSqTmp[0] + distSqTmp[1] * distSqTmp[1] +
                     distSq * distSq;
            if (obj->CBattleState_isStatusActive(artId) != 0) {
                cf::CBattleStateEntry* info =
                    (cf::CBattleStateEntry*)obj->CBattleState_findStatusEntry(artId);
                // Remaining-power ratio, squared, as a distance wall.
                f32 scale = *actor->CActorParam_UnkVirtualFunc117();
                f32 reach = (f32)(0x64 - info->unk10) * scale / 100.0f;
                if (reach * reach < distSq) {
                    continue;
                }
            }
        }
        if (obj->CActorParam_isBattleLocked() != 0) {
            continue;
        }
        return id;
    }
    return 0;
}

// Retail CtrlEnemy_UnkFunc_80088620 (0x80088FF8): hunt the battle enum list
// for an enemy whose vtable-0xE0 id matches the battle actor's, and return
// the enemy's vtable-0x2E8 action object if found. Gate: the battle actor
// must report a nonzero +0x260 state and the battle manager must be idle
// (slot 0x28 with 0x1000). The list is filtered to 0x80000000 entries and
// the sub-object slot-0xAC position feeds filterInRange first.
int cf::CtrlEnemy::pickSameTypeEnemy() {
    if (this->field_0x80->CActorParam_UnkVirtualFunc115() == 0) return 0;
    if (cf::CBattleManager::getInstance()->CheckUnk84Flag(0x1000) !=
        0) {
        return 0;
    }
    CfEnumListHolder holder;
    this->field_0x80->CActorParam_UnkVirtualFunc113();
    holder.get()->startEnumObjects(0x80000000, 0);
    ml::CVec3* pos = this->field_0x80->CfObject_getPosVector();
    f32 gauge = *this->field_0x80->CActorParam_UnkVirtualFunc117();
    holder.get()->filterInRange(pos, 0, gauge);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* obj = (cf::CfObjectActor*)MapFx_ResolveOwner(
            findObjectById(holder.get()->getObjectIdAt(i)));
        if (obj == 0) continue;
        int objId = obj->CActorParam_getActorType();
        int battleId = this->field_0x80->CActorParam_getActorType();
        if (battleId != objId) continue;
        // Reuse objId's (now-dead) register web for the v2E8 result so it
        // keeps the same saved register across the dtor call (retail puts
        // both values in r31).
        objId = (int)obj->CActorParam_findMaxGaugeEntry();
        return objId;
    }
    return 0;
}

// Retail CtrlEnemy_UnkFunc_80088800 (0x800891D8): the gate arg (r8) routes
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

int cf::CtrlEnemy::aimAtTarget(ml::CVec3* out, const CVoicePos* pos) {
    return mMove.requestCachedRoute(out, pos, 30.0f);
}

int cf::CtrlEnemy::faceTargetVec(ml::CVec3* out) {
    return mMove.swayMove(out);
}

int cf::CtrlEnemy::probeTargetReset(ml::CVec3* out, int flag) {
    return mMove.followRoute(out, flag);
}

int cf::CtrlEnemy::checkBlockedProbe(ml::CVec3* out) {
    return mMove.dispatchScnCmd();
}



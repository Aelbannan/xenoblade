// Auto-scaffolded catalog TU for kyoshin/cf/CtrlEnemy
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CfObjectMoveApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CtrlEnemy.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/CfEnumListHolder.hpp"

namespace cf {
class CtrlBase;
class CBattleManager;
class CActorParam;
}

// Forward decls: the UnkFunc helpers call each other (kept in cpp - unit-local
// retail symbols, symbol map links them).
void* CtrlEnemy_UnkFunc_80088620(cf::CtrlEnemy* ctrlEnemy);
void* CtrlEnemy_UnkFunc_80087EEC(cf::CtrlEnemy* self);

// Retail 0x80087F80: build the CtrlAct base, construct the +0x84 enemy
// move controller (owned by this controller), then cache the battle actor
// resolved from the parent object.
cf::CtrlEnemy::CtrlEnemy(void* parent) : CtrlAct(parent) {
    __ct__Q22cf11CtrlMoveEneFPQ22cf9CtrlEnemy(&mSub84, this);
    field_0x80 = (cf::CfObjectActor*)MapFx_ResolveOwner(parent);
}

cf::CtrlEnemy::~CtrlEnemy() {
    // Destroy the +0x84 enemy move-controller sub-object (retail
    // CtrlMoveEne_ForwardBaseRefresh, the base unlink trampoline).
    CtrlMoveEne_ForwardBaseRefresh(&mSub84);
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
    // One distinct slot per testActorStatus probe, declared in retail first-use
    // order (they land at +0x34, +0x30, ... , +0x08).
    u32 w34;
    u32 w30;
    u32 w2C;
    u32 w28;
    u32 w24;
    u32 w20;
    u32 w1C;
    u32 w18;
    u32 w14;
    u32 w10;
    u32 w0C;
    u32 w08;
    cf::CfObjectActor* actor;
    void* enemy;
    int kept;

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) != 0) goto fail;
    actor = this->field_0x80;
    w34 = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w34, 0x1) != 0) goto fail;
    actor = this->field_0x80;
    w30 = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w30, 0x8) != 0) goto fail;
    actor = this->field_0x80;
    w2C = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w2C, 0x18) != 0) goto fail;
    if (this->field_0x80->CBattleState_isStatusActive(0xf) != 0) goto fail;
    if (this->field_0x80->CBattleState_isStatusActive(0x10) != 0) goto fail;
    if (this->field_0x80->CBattleState_isStatusActive(0x9) != 0) goto fail;
    actor = this->field_0x80;
    if (actor->unk3374 & 0x2000) goto fail;
fail:
    CtrlMoveEne_UpdateBattleMove(&this->mSub84);
    this->mField14 = 0.0f;
    goto end;
gateOk:
    // Attack-gauge reset when the actor's flag word shows it; then drive the
    // embedded move sub-object by battle-cmd state. (actor survives the fail
    // block in r3 - retail reuses the pre-fail load for the +0x45CA read.)
    if (((cf::CfObjectMoveAD86View*)actor)->field_45CA & 0x6) this->mField14 = 0.0f;
    if (this->field_0x80->checkStateFlags(0x200) == 0) goto L_8839C;
    if (this->field_0x80->mTarget[0] == 0) {
        if (this->field_0x80->unk3374 & 0x08000000) {
            unregisterBattleActor(cf::CBattleManager::getInstance(),
                          this->field_0x80);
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
    goto L_88408;
L_8839C:
    if (this->field_0x80->checkStateFlags(0x100) != 0) {
        if (this->field_0x80->unk3374 & 0x08000000) {
            this->field_0x80->setStateBitFlag(0x100);
        } else if (this->field_0x80->CActorParam_isBattleLocked() == 0) {
            this->mField4 |= 0x4;
        }
    }
L_88408:
    if (this->handleActKind() == 0) goto L_88468;
    actor = this->field_0x80;
    w28 = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w28, 0x3) != 0) goto end;
    CtrlMoveEne_UpdateBattleAI(&this->mSub84);
    goto end;
L_88468:
    actor = this->field_0x80;
    w24 = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w24, 0x3) == 0) goto L_88600;
    // Action re-selection: keep the current target while a new one resolves.
    kept = 0;
    if (CtrlMoveEne_ConsumeTargetResolve(&this->mSub84) != 0) {
        enemy = this->field_0x1E0;
        kept = 1;
        goto L_8854C;
    }
    if (this->field_0x200 & 0x9000) goto L_8854C;
    enemy = (void*)this->field_0x80->CObjectParam_getSelfObjectId();
    if (enemy != 0) goto L_8852C;
    enemy = CtrlEnemy_UnkFunc_80087EEC(this);
    if (enemy != 0) goto L_88518;
    enemy = this->field_0x80->CActorParam_findMaxGaugeEntry();
L_88518:
    if (enemy != 0) goto L_8852C;
    enemy = CtrlEnemy_UnkFunc_80088620(this);
L_8852C:
    if (enemy == 0) goto L_8854C;
    if (CtrlMoveEne_TryLatchTargetActor(&this->mSub84, enemy) != 0) kept = 1;
L_8854C:
        if (gmGameFlags & 0x2000) {
            if (cf::CfGameManager::isSceneReadyForInput() == 0) kept = 0;
        }
        if (kept != 0) {
            this->field_0x80->CObjectParam_signalActionEnd((int)enemy);
            if (this->field_0x80->checkStateFlags(0x100) == 0) {
                this->field_0x80->setStateBitMask(0x100);
                void* obj = MapFx_ResolveOwner(findObjectById((int)enemy));
                this->field_0x80->CActorParam_addHate(obj, 10.0f, 0.0f,
                                       0.0f);
            }
            goto L_886DC;
        }
        CtrlMoveEne_DispatchMoveHook(&this->mSub84);
        goto L_886DC;
L_88600:
    actor = this->field_0x80;
    w20 = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w20, 0x5) != 0) {
        this->mField14 = 0.0f;
        goto L_886D4;
    }
    actor = this->field_0x80;
    w1C = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w1C, 0x19) != 0) {
        this->mField14 = 4.0f;
        goto L_886D4;
    }
    actor = this->field_0x80;
    w18 = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w18, 0x800) != 0) goto L_886D4;
    this->updateActMain();
L_886D4:
    CtrlMoveEne_UpdateBattleAI(&this->mSub84);
L_886DC:
    actor = this->field_0x80;
    w14 = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w14, 0x4000) != 0) goto L_88744;
    if (this->field_0x80->CBattleState_isStatusActive(0x6) != 0) goto L_88744;
    if (this->field_0x80->CBattleState_isStatusActive(0xcd) == 0) goto L_8874C;
L_88744:
    this->mField14 = 0.0f;
L_8874C:
    actor = this->field_0x80;
    w10 = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w10, 0x3) != 0) goto L_887F4;
    actor = this->field_0x80;
    w0C = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w0C, 0x6) != 0) goto L_887F4;
    actor = this->field_0x80;
    w08 = *(u32*)reinterpret_cast<cf::CObjectState*>(actor->CActorState::unk4)->getStateData();
    if (testActorStatus(actor, &w08, 0x806) == 0) goto end;
L_887F4:
    if (this->field_0x80->checkStateFlags(0x4) == 0) goto end;
    if (this->field_0x80->CfObject_getMoveFactor() == 0.0f) {
        this->field_0x80->setStateBitFlag(0x4);
        goto end;
    }
    this->mField14 = 0.0f;
    this->field_0x80->CfObject_setMoveHeadAngle(this->mFieldC);
    CfObjectMove_setAnimModeArgs((u8*)static_cast<cf::CfObjectMove*>(this->field_0x80), 0x3, 0, -0x1, 0x1);
    this->field_0x80->setStateBitFlag(0x4);
end:
    return;
}

float cf::CfObjectMove::CfObject_getMoveFactor() {
    return mField6EC;
}

// Retail CtrlEnemy_UnkFunc_80087EEC (0x80087EEC): pick an enemy action
// target. Gates on the battle state word (vtable 0x258), the global gimmick
// flags and the battle manager, builds a state-filtered candidate list, then
// scans it for the nearest eligible enemy (distance / arts-power wall) and
// returns its id.
void* CtrlEnemy_UnkFunc_80087EEC(cf::CtrlEnemy* self) {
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
    f32 anchor[3];
    f64 powTmp;
    int i;
    int id;
    cf::CfObjectActor* obj;
    void* sub;
    cf::CfObjectActor* actor;

    if (*self->field_0x80->CActorParam_UnkVirtualFunc113() == 0 ||
        getUnk80664658()->mFlags & 0x20000) {
        return 0;
    }
    if (((cf::CBattleManager*)cf::CBattleManager::getInstance())->CheckUnk84Flag(
            0x1000) != 0) {
        return 0;
    }
    {
        // Anchor position: slot 0x12C probe (arg 0x64) yields a ready
        // position block; otherwise lift the slot-0xAC position by (0,1,0).
        f32* src;
        void* probe = self->field_0x80->CfObject_getPosSample(0x64);
        if (probe != 0) {
            cf::CtrlEnemyPos* pos = (cf::CtrlEnemyPos*)probe;
            probePos[0] = pos->x;
            probePos[1] = pos->y;
            probePos[2] = pos->z;
            src = &probePos[0];
        } else {
            upVec[0] = 0.0f;
            upVec[1] = 1.0f;
            upVec[2] = 0.0f;
            cf::CtrlEnemyPos4* base =
                (cf::CtrlEnemyPos4*)self->field_0x80->CfObject_getPosVector();
            sumTmp[0] = base->e0 + upVec[0];
            sumTmp[1] = base->e1 + upVec[1];
            sumTmp[2] = base->e2 + upVec[2];
            lifted[0] = sumTmp[0];
            lifted[1] = sumTmp[1];
            lifted[2] = sumTmp[2];
            src = &lifted[0];
        }
        anchor[0] = src[0];
        anchor[1] = src[1];
        anchor[2] = src[2];
    }
    CfEnumListHolder holder;
    switch (*self->field_0x80->CActorParam_UnkVirtualFunc113()) {
    case 1:
        startEnumObjects(holder.get(), 0x20, 0x900);
        sub = self->field_0x80->CfObject_getPosVector();
        powTmp = self->field_0x80->CfObject_getMoveHeadAngle();
        {
            f32 f270 = *self->field_0x80->CActorParam_UnkVirtualFunc119();
            f32 f268 = *self->field_0x80->CActorParam_UnkVirtualFunc117();
            rebuildByDistanceCone(holder.get(), (ml::CVec3*)sub, 0, f268, f270,
                          (f32)powTmp);
        }
        __ct__800FAE3C(holder.get(), anchor, 0);
        break;
    case 2:
        startEnumObjects(holder.get(), 0x20, 0xa00);
        sub = self->field_0x80->CfObject_getPosVector();
        {
            f32 f268 = *self->field_0x80->CActorParam_UnkVirtualFunc117();
            __ct__800FB044(holder.get(), f268, sub, 0);
        }
        __ct__800FAE3C(holder.get(), anchor, 0);
        break;
    case 3:
        startEnumObjects(holder.get(), 0x20, 0x800);
        sub = self->field_0x80->CfObject_getPosVector();
        {
            f32 f268 = *self->field_0x80->CActorParam_UnkVirtualFunc117();
            __ct__800FB044(holder.get(), f268, sub, 0);
        }
        __ct__800FD0B4(holder.get(), 0);
        __ct__800FAE3C(holder.get(), anchor, 0);
        break;
    case 4:
        startEnumObjects(holder.get(), 0x20, 0x800);
        sub = self->field_0x80->CfObject_getPosVector();
        {
            f32 f268 = *self->field_0x80->CActorParam_UnkVirtualFunc117();
            __ct__800FB044(holder.get(), f268, sub, 0);
        }
        __ct__800FC4FC(holder.get(), 0.15f, 0);
        break;
    }
    // Scan candidates: nearest eligible enemy wins.
    for (i = 0; i < (int)((cf::CVisionEnumList*)holder.get())->count; i++) {
        id = (int)getObjectIdAt(holder.get(), i);
        obj = (cf::CfObjectActor*)MapFx_ResolveOwner(findObjectById(id));
        if (obj->mTarget[0] != 0 &&
            (((cf::CtrlEnemySubFlag*)obj->mTarget[0])->field_530 & 1) != 0) {
            continue;
        }
        sub = static_cast<cf::CfObjectMove*>(obj);
        if (sub != cf::CfGameManager::getPlayer(0)) {
            cmdWord = *(u32*)reinterpret_cast<cf::CObjectState*>(obj->CActorState::unk4)->getStateData();
            if (testActorStatus(obj, &cmdWord, 0x802) != 0) {
                continue;
            }
        }
        actor = self->field_0x80;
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
                // Remaining-power ratio, squared, as a double wall.
                f32 scale = *actor->CActorParam_UnkVirtualFunc117();
                powTmp = (f64)(0x64 - info->unk10);
                powTmp = powTmp * scale / 100.0f;
                powTmp = powTmp * powTmp;
                if (powTmp < (f64)distSq) {
                    continue;
                }
            }
        }
        if (obj->CActorParam_isBattleLocked() != 0) {
            continue;
        }
        return (void*)id;
    }
    return 0;
}

// Retail CtrlEnemy_UnkFunc_80088620 (0x80088FF8): hunt the battle enum list
// for an enemy whose vtable-0xE0 id matches the battle actor's, and return
// the enemy's vtable-0x2E8 action object if found. Gate: the battle actor
// must report a nonzero +0x260 state and the battle manager must be idle
// (slot 0x28 with 0x1000). The list is filtered to 0x80000000 entries and
// the sub-object slot-0xAC position feeds the 800FB044 target ctor first.
void* CtrlEnemy_UnkFunc_80088620(cf::CtrlEnemy* ctrlEnemy) {
    if (ctrlEnemy->field_0x80->CActorParam_UnkVirtualFunc115() == 0) return 0;
    if (((cf::CBattleManager*)cf::CBattleManager::getInstance())->CheckUnk84Flag(0x1000) !=
        0) {
        return 0;
    }
    CfEnumListHolder holder;
    ctrlEnemy->field_0x80->CActorParam_UnkVirtualFunc113();
    startEnumObjects(holder.get(), 0x80000000, 0);
    ml::CVec3* pos = ctrlEnemy->field_0x80->CfObject_getPosVector();
    f32 gauge = *ctrlEnemy->field_0x80->CActorParam_UnkVirtualFunc117();
    __ct__800FB044(holder.get(), gauge, pos, 0);
    for (u32 i = 0; i < ((cf::CVisionEnumList*)holder.get())->count; i++) {
        cf::CfObjectActor* obj = (cf::CfObjectActor*)MapFx_ResolveOwner(
            findObjectById((int)getObjectIdAt(holder.get(), i)));
        if (obj == 0) continue;
        int objId = obj->CActorParam_getActorType();
        int battleId = ctrlEnemy->field_0x80->CActorParam_getActorType();
        if (battleId != objId) continue;
        // Reuse objId's (now-dead) register web for the v2E8 result so it
        // keeps the same saved register across the dtor call (retail puts
        // both values in r31).
        objId = (int)obj->CActorParam_findMaxGaugeEntry();
        return (void*)objId;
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
        aimMoveTarget((cf::CtrlMoveBase*)&this->mSub84, out, src, flag);
        return 1;
    }
    return moveBaseSeekTo((cf::CtrlMoveBase*)&this->mSub84, out, outFlag, src, flag);
}

int cf::CtrlEnemy::aimAtTarget(ml::CVec3* out, const CVoicePos* pos) {
    return cachedMoveReq((cf::CtrlMoveBase*)mSub84, out, (void*)pos, 30.0f);
}

int cf::CtrlEnemy::faceTargetVec(ml::CVec3* out) {
    return moveBaseSway((cf::CtrlMoveBase*)mSub84, out);
}

int cf::CtrlEnemy::probeTargetReset(ml::CVec3* out, int flag) {
    return moveBaseRoute((cf::CtrlMoveBase*)mSub84, out, flag);
}

int cf::CtrlEnemy::checkBlockedProbe(ml::CVec3* out) {
    return moveBaseScnCmd((cf::CtrlMoveBase*)mSub84);
}

int CBattleManager_CheckUnk84Flag(cf::CBattleManager* mgr, u32 mask) {
    return (mgr->unk84 & mask) != 0;
}



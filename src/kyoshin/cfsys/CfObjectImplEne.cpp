// cf::CfObjectImplEne: enemy move impl (CfObjectImplMove + private CScheduleChild).

#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cfsys/CfObjectImplEne.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CPartsChange.hpp"  // CPartsChange_GetSlotEntryAt (real owner)
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::isGlobalCamFlagSet (static member)
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/CfEnumListHolder.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"

// The retail .sdata pointer owns this string; define it here so the emitted
// small-data address matches the object that strstr reads in the original.
// name-guess: sole .sdata pointer defined in this TU, read only by the token-name strstr.
const char* sEneTokenName = "en0153";

// Runs the base initFields, binds the char effect and the voice to the driver,
// and sets object mask 0x400 when the driver's resource token names the
// token-name model.
void cf::CfObjectImplEne::initFields() {
    CfObjectImplMove::initFields();
    CharEffInit(getCharEffect(), mDriver, mActor);
    attachOwner(&mVoice, mDriver);

    if (mDriver != 0) {
        ml::FixStr<64> buf(true);
        if (Tok_FormatStr(buf, mDriver->mTarget70, 0, 0) != 0) {
            if (strstr(buf.mString, sEneTokenName) != 0) {
                toggleObjectMask8(0x400, true);
            }
        }
    }
}

cf::CCharEffect* cf::CfObjectImplEne::getCharEffect() { return &mEffect; }

// Releases the effect token at +0x36C (if set) and clears it, then forwards
// to CfObjectImplMove::resetFull.
void cf::CfObjectImplEne::resetFull() {
    CSchedule* v = mArrowEffect;
    if (v != 0) {
        schedClearFlag15Update(v);
        mArrowEffect = 0;
    }
    CfObjectImplMove::resetFull();
}

// Per-frame AI update: checks the battle-actor flag at +0x45CA (bit 1), then
// walks a 4-step guard chain (actor id / enemy state / sub-object / battle
// flag) into a "sync" flag passed to syncEffectState. Manages the effect token
// at +0x36C, mirrors the enemy angle into field_C4->+0x50C, dispatches the
// getCharEffect/hasAnyFlags, and finally runs the shared syncTargetArrow
// update with the player-controlled flag set.
void cf::CfObjectImplEne::updateState() {
    CfObjectImplMove::updateState();
    if (mDriver == 0) return;

    cf::CfObjectActor* battleObj;
    bool syncOk = false;
    int subOk = 0;
    int stateOk = 0;
    int actorOk = 0;
    cf::CfObjectImplEneFlag* flags = (cf::CfObjectImplEneFlag*)getEffOwner____FPv(mDriver);
    if ((flags->field_45CA & 2) == 0) {
        battleObj = mActor;
        int id = *battleObj->CActorState::unk4->getStateData();
        if (testActorStatus(battleObj, &id, 0x803) == 0) actorOk = 1;
    }
    if (actorOk != 0) {
        cf::CfObjectActor* battleObj = mActor;
        if (battleObj->CActorParam_isBattleLocked() == 0) stateOk = 1;
    }
    if (stateOk != 0) {
        cf::CfObjectActor* battleObj = mActor;
        if (battleObj->CObjectParam_getSelfObjectId() == 0) subOk = 1;
    }
    if (subOk != 0) {
        cf::CfObjectActor* battleObj = mActor;
        if (!(battleObj->unk3374 & 0x08000000)) syncOk = true;
    }

    syncEffectState(syncOk);
    if (syncOk != 0 || mDriver->mTarget[0] == 0) {
        if (mArrowEffect != 0) {
            schedClearFlag15Update(mArrowEffect);
            mArrowEffect = 0;
        }
    }
    if (mDriver->mTarget[0] != 0) {
        cf::CfObjectActor* battleObj = mActor;
        mDriver->mTarget[0]->field50C = battleObj->CActorParam_UnkVirtualFunc17();
    }
    getCharEffect()->CharEffUpdateAll();
    updatePosition(&mVoice);
    if (mDriver->field_0x90 != 0) {
        if (hasAnyFlags(0x400)) {
            ((CfMoveEventObj*)mDriver->mSubObj98)->setTalkLevel(0.02f);
        }
    }
    syncTargetArrow(1);
}

// Battle-actor per-frame logic: reacts to the actor's own state id (vtable
// 0x30 of the +0x4 sub-object) via testActorStatus flag queries, issues battle-
// cmd removals (dispatchItemLoad) and action triggers, and performs the 0x968
// death handling by iterating the enum list and refreshing every unit.
void cf::CfObjectImplEne::onBattleChange() {
    CfObjectImplMove::onBattleChange();

    int doReset = 0;
    int resetOk = 0;
    if (!(mActor->unk3374 & 0x100) && mActor->mTarget[0] != 0) resetOk = 1;
    if (resetOk != 0 && (mActor->mTarget[0]->field4EC & 0x80)) doReset = 1;
    if (doReset != 0) {
        mActor->CActorParam_setHp(0.0f);
    }
    if (mActor->CActorParam_getDamageScale() == 0.0f) return;

    // Address-taken id slots (testActorStatus out values); order matters for
    // the retail stack layout (0x30 down to 0x10).
    int idA;
    int idB;
    int idC;
    int idD;
    int idE;
    int idF;
    int idG;
    int idH;
    int idI;
    if (testActorStatus(mActor, &idA, 0x1e) != 0) {
        if (*mActor->CActorParam_UnkVirtualFunc104() > 0.0f) {
            mActor->setMoveSpeed(20.0f);
        }
        f32 f31 = mActor->CfObject_getProgressLow();
        if (cf::CfGameManager::isGlobalCamFlagSet(0x04000000) == 0 && f31 == 1.0f &&
            mActor->CfObjectMove_isEffectSlotUsed(2) == 0) {
            mActor->mFlags68 |= 0x40;
        }
        return;
    }

    if (testActorStatus(mActor, &idB, 0x1c) != 0) {
        // Player: drive the actor by its battle-cmd flags.
        if (cf::CfGameManager::isGlobalCamFlagSet(0x04000000) != 0) return;
        if (*mActor->CActorParam_UnkVirtualFunc104() > 1.0f) {
            if (testActorStatus(mActor, &idC, 0x20000000) == 0) {
                if (mActor->CActorParam_UnkVirtualFunc172() != 0) {
                    UIWin_CreateItemMulti(mActor->CActorParam_UnkVirtualFunc172(), 0, 0, 0, 0, 1, 0, 1, 0);
                }
                dispatchItemLoad(mActor, 0x20000000);
            }
        }
        if (*mActor->CActorParam_UnkVirtualFunc104() > 0.0f) {
            if (testActorStatus(mActor, &idD, 0x40000000) == 0) {
                UIWin_BuildFlagBufRec(1, mActor->unk8C_3, 0);
                dispatchItemLoad(mActor, 0x40000000);
            }
        }
        if (mActor->checkStateFlags(0x400) == 0) {
            cf::CActParamAnimGame* f = mActor->mTarget[0];
            if (f != 0) {
                if (f->calcAnimBlendWeight(0) != 0) {
                    mActor->CActorParam_refreshBattleAction();
                    mActor->setStateBitMask(0x400);
                    if (testActorStatus(mActor, &idE, 0x20000000) == 0) {
                        if (mActor->CActorParam_UnkVirtualFunc172() != 0) {
                            UIWin_CreateItemMulti(mActor->CActorParam_UnkVirtualFunc172(), 0, 0, 0, 0, 1, 0, 1, 0);
                        }
                        dispatchItemLoad(mActor, 0x20000000);
                    }
                }
            }
            return;
        }

        // Waiting: interrupt the current command when the timer is up.
        f32 f31 = *mActor->CActorParam_UnkVirtualFunc104();
        if (mActor->CActorParam_getActorType() == 1) {
            if (f31 > 0.0f) dispatchItemLoad(mActor, 0x1e);
        } else if (mActor->CActorParam_getActorType() == 2) {
            if (f31 > 0.0f) dispatchItemLoad(mActor, 0x1e);
        } else {
            if (f31 > 0.0f) dispatchItemLoad(mActor, 0x1e);
        }
        return;
    }

    // Enemy: nothing is in progress - resolve the 0x968 death sequence.
    if (mActor->CActorParam_getHp() > 0.0f) return;
    if (testActorStatus(mActor, &idF, 0x1c) != 0) return;
    if (testActorStatus(mActor, &idG, 0x1a) != 0) return;
    if (testActorStatus(mActor, &idH, 0x19) != 0) return;
    if (testActorStatus(mActor, &idI, 0x04000000) != 0) {
        mActor->setAnimModeArgs(5, 0, -1, 1);
        if (mActor->mTarget[0] == 0) dispatchItemLoad(mActor, 0x1c);
        return;
    }
    dispatchItemLoad(mActor, 0x04000000);
    mActor->setAnimModeArgs(5, 0, -1, 1);
    if (mActor->mTarget[0] == 0) dispatchItemLoad(mActor, 0x1c);

    // If a live vision target matches, run the removal sequence.
    cf::CfImplEneTarget* tgt =
        (cf::CfImplEneTarget*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (!(cf::CfGameManager::isGlobalCamFlagSet(0x04000000) != 0 && tgt != 0 &&
          (tgt->field_04 == mActor->field_0x74 || tgt->field_00 == mActor->field_0x74))) {
        CfObjectMove_setRegionAttached(&static_cast<cf::CfObjectMove&>(*mActor), 0);
        scanTimelineCount();
        cf::CBattleManager::getInstance()->bumpUnk94Key(mActor->unk8C_3);
        cf::CBattleManager::getInstance()->spreadChainArtsHits(mActor, 0, 0);
        cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
        CPartsChange_ResetBattleEntry(mActor, doReset, ((mActor->unk3374 >> 5) & 1) ^ 1);
    }

    // Death id 0x968: refresh every tracked unit in the enum list.
    if (mActor->unk8C_3 == 0x968) {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x80000000, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* obj = MapFx_ResolveOwner(holder.get()->getObjectAt(i));
            if (obj != 0) {
                obj->CActorParam_setHp(0.0f);
            }
        }
    }
}

void cf::CfObjectImplEne::runEffectVirtuals(u32 arg) { syncTargetArrow(0); }

// Plays a sound based on `kind` when the battle object's +0x3F60 id matches.
void cf::CfObjectImplEne::driveTransition(void* src, u32 kind, u32 arg2, u32 chainId, u32 extra) {
    if (src != mActor->mTarget[0]) return;
    CfObjectImplMove::driveTransition(src, kind, arg2, chainId, extra);
    switch (kind) {
    case 7:
    case 0xb:
    case 5:
    case 0x31:
    case 2:
        CfSoundMan_StopSlotByMode(0, 0x1bb, 0);
        break;
    case 0x11:
        cf::CfSoundMan::playActorSound(0, 0x1bb, 0, 0, 1.0f);
        break;
    }
}

void cf::CfObjectImplEne::sweepReposition() { CfObjectImplMove::sweepReposition(); }

void cf::CfObjectImplEne::syncBattleRoster(u32 id) { CfObjectImplMove::syncBattleRoster(id); }

// Scans the battle actor's up-to-16 timeline entries; for each entry not
// already tracked by the battle manager, applies the shared action from
// vtable[0x4C] of the own sub-object and counts it.
int cf::CfObjectImplEne::scanTimelineCount() {
    void* obj = getEffOwner____FPv(static_cast<cf::CfObjectMove*>(mActor));

    cf::CfObjectImplEneActor* actor = (cf::CfObjectImplEneActor*)lookupCA0By45C0(obj);
    int count = 0;
    if (actor != 0 && (actor->field_A0 & 1) != 0) {
        BOOL v = mActor->CObjectParam_getSelfObjectId();
        void* src = MapFx_ResolveOwner(findObjectById((int)v));
        for (int i = 0; i < 0x10; i++) {
            cf::CfObjectActor* p = (cf::CfObjectActor*)getEffOwner____FPv((void*)findObjectById((int)CPartsChange_GetSlotEntryAt(actor, i)));
            if (p == 0) continue;
            if (p == mActor) continue;
            if (cf::CBattleManager::getInstance()->listHasValue((unsigned int)(void*)p) != 0) continue;
            if (p->mSubObj98 == 0) continue;
            if (p->mTarget[0] == 0) continue;
            cf::CBattleManager::getInstance()->registerBattleActor(p);
            p->CActorParam_addHate(src, 1.0f, 0.0f, 0.0f);
            count++;
        }
    }
    return count;
}

// Shared battle-object update driven by updateState: guards on the battle
// manager state and the enemy sub-object, builds a horizontal direction
// toward the current target, and spawns/updates an arrow effect token at
// +0x36C. Returns 1 while engaged, 0 when the guard chain fails.
int cf::CfObjectImplEne::syncTargetArrow(int flag) {
    if (gmScene->getFrameDelta() == 0.0f) return 0;

    if (mActor->CActorParam_isBattleLocked() != 0) goto fail;
    if (mActor->unk3374 & 0x800) goto fail;
    if (cf::CBattleManager::getInstance()->listHasValue((unsigned int)(void*)mActor) == 0) goto fail;

    cf::CfObjectActor* enemy = MapFx_ResolveOwner(
        findObjectById((int)mActor->CObjectParam_getSelfObjectId()));
    if (enemy == 0) goto fail;
    if (enemy->mSubObj98 == 0) goto fail;
    if (mDriver->mSubObj98 == 0) goto fail;

    cf::CfImplEnePos* t1 = (cf::CfImplEnePos*)enemy->CfObject_getSubPosWord();
    cf::CfImplEnePos* t2 = (cf::CfImplEnePos*)mDriver->CfObject_getSubPosWord();
    if (t1 == 0 || t2 == 0) goto fail;

    // Positions of both targets, then the horizontal direction t2 -> t1.
    ml::CVec3 t1pos(t1->field_0C, t1->field_1C, t1->field_2C);
    ml::CVec3 t2pos(t2->field_0C, t2->field_1C, t2->field_2C);
    ml::CVec3 diff(t1pos.x - t2pos.x, t1pos.y - t2pos.y, t1pos.z - t2pos.z);
    ml::CVec3 dir(diff.x, 0.0f, diff.z);

    // isZero-style guard on the horizontal offset (epsilon from sdata2).
    bool temp = false;
    if (ml::math::abs(dir.x) <= ml::epsilon && ml::math::abs(dir.y) <= ml::epsilon) {
        temp = true;
    }
    bool result = false;
    if (temp && ml::math::abs(dir.z) <= ml::epsilon) result = true;
    if (result) {
        dir.set(0.0f, 0.0f, 1.0f);
    } else {
        if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z == 0.0f) {
            dir = ml::CVec3::zero;
        } else {
            PSVECNormalize(dir, dir);
        }
    }

    dir.x *= 0.52f;
    dir.y *= 0.52f;
    dir.z *= 0.52f;

    ml::CVec3 v8(t1pos.x - dir.x, t1pos.y - dir.y, t1pos.z - dir.z);
    f32 rot[3] = {v8.x, v8.y, v8.z};
    f32 angle = 0.024543693f * nw4r::math::Atan2FIdx(dir.x, dir.z);

    // Create the direction-arrow effect once per engagement.
    if (mArrowEffect == 0 && flag != 0 && mDriver->mTarget[0] != 0) {
        CSchedule* effect = (CSchedule*)EffRoot_AddSchedReq(gEffectSystem,
                                     CfRes_findEntryById(CfRes_getInstPtr224(), 0x70100000),
                                     gmScene, 0xa5, 0, 0);
        mArrowEffect = effect;
        if (effect != 0) {
            schedAttachChildSlot(effect, static_cast<CScheduleChild*>(this));
        }
    }

    // While engaged, keep the arrow's rotation and mode in sync.
    if (mArrowEffect != 0 && flag == 0) {
        CEffectInst* effect = (CEffectInst*)mArrowEffect;
        f32 rotScaled[3] = {0.0f, angle, 0.0f};
        effect->mMode =
            (s32)((mActor->mSubObj98->flags7A4 >> 27) & 1);
        effect->mRot[0] = *(s32*)&rot[0];
        effect->mRot[1] = *(s32*)&rot[1];
        effect->mRot[2] = *(s32*)&rot[2];
        effect->mRotScaled[0] = *(s32*)&rotScaled[0];
        effect->mRotScaled[1] = *(s32*)&rotScaled[1];
        effect->mRotScaled[2] = *(s32*)&rotScaled[2];
        f32 dt = simGetLeafDist7B0((CScnItemModel*)mActor->mSubObj98);
        ((CSchedule*)effect)->Update(dt);
        schedReleaseAllItems((CSchedule*)effect);
    }
    return 1;

fail:
    if (mArrowEffect != 0) {
        schedClearFlag15Update(mArrowEffect);
        mArrowEffect = 0;
    }
    return 0;
}

void cf::CfObjectImplEne::OnScheduleDelete(CSchedule* pSchedule) {
    if (mArrowEffect == pSchedule) {
        schedDetachChildSlot(mArrowEffect, static_cast<CScheduleChild*>(this));
        mArrowEffect = 0;
    }
}

cf::CfObjectImplEne::~CfObjectImplEne() {}

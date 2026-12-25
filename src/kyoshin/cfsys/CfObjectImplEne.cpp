// cf::CfObjectImplEne: enemy move impl (CfObjectImplMove + private CScheduleChild).

#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cfsys/CfObjectImplEne.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_800B06A4.hpp"  // findPartyInfoOf
#include "kyoshin/cf/CfPopManager.hpp"  // cf::CfPartyInfo (real owner)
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
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CFlagBuffer.hpp"

// The retail .sdata pointer owns this string; define it here so the emitted
// small-data address matches the object that strstr reads in the original.
// name-guess: sole .sdata pointer defined in this TU, read only by the token-name strstr.
const char* sEneTokenName = "en0153";

// Runs the base initFields, binds the char effect and the voice to the driver,
// and sets object mask 0x400 when the driver's resource token names the
// token-name model.
void cf::CfObjectImplEne::initFields() {
    CfObjectImplMove::initFields();
    getCharEffect()->init(mDriver, mActor);
    mVoice.attachOwner(mDriver);

    if (mDriver != 0) {
        ml::FixStr<64> buf(true);
        if (formatToken(buf, mDriver->mResToken, 0, 0) != 0) {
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
        v->Retire();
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
    cf::CfObjectEne* ene = getObjectEne(mDriver);
    if ((ene->mSpawnFlags & 2) == 0) {
        battleObj = mActor;
        if (battleObj->hasActorStatus(0x803) == 0) actorOk = 1;
    }
    if (actorOk != 0) {
        cf::CfObjectActor* battleObj = mActor;
        if (battleObj->isDead() == 0) stateOk = 1;
    }
    if (stateOk != 0) {
        cf::CfObjectActor* battleObj = mActor;
        if (battleObj->CObjectParam_getTargetId() == 0) subOk = 1;
    }
    if (subOk != 0) {
        cf::CfObjectActor* battleObj = mActor;
        if (!(battleObj->mActorFlags & 0x08000000)) syncOk = true;
    }

    syncEffectState(syncOk);
    if (syncOk != 0 || mDriver->mTarget[0] == 0) {
        if (mArrowEffect != 0) {
            mArrowEffect->Retire();
            mArrowEffect = 0;
        }
    }
    if (mDriver->mTarget[0] != 0) {
        cf::CfObjectActor* battleObj = mActor;
        mDriver->mTarget[0]->mSwimDepthOverride = battleObj->getChestHeight();
    }
    getCharEffect()->update();
    mVoice.updatePosition();
    if (mDriver->mModelData != 0) {
        if (hasAnyFlags(0x400)) {
            mDriver->mModel->setMouthScale(0.02f);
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

    bool killed = false;
    bool hasTarget = !(mActor->mActorFlags & 0x100) && mActor->mTarget[0] != 0;
    if (hasTarget && (mActor->mTarget[0]->mMoveFlags & 0x80)) {
        killed = true;
    }
    if (killed) {
        mActor->setHp(0.0f);
    }
    if (mActor->getMaxHp() == 0.0f) return;

    if (mActor->hasActorStatus(0x1e)) {
        if (*mActor->getAttackTimer() > 0.0f) {
            mActor->fadeOut(20.0f);
        }
        f32 progress = mActor->getTransparency();
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) == 0 && progress == 1.0f &&
            mActor->hasEffect(2) == 0) {
            mActor->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
        }
    } else if (mActor->hasActorStatus(0x1c)) {
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) return;

        if (*mActor->getAttackTimer() > 1.0f && !mActor->hasActorStatus(0x20000000)) {
            if (mActor->getDropVlb() != 0) {
                CUIWindowManager::createGetItemMulti(mActor->getDropVlb(), 0, 0, 0, 0, 1, 0, 1, 0);
            }
            mActor->dispatchItemLoad(0x20000000);
        }
        if (*mActor->getAttackTimer() > 0.0f && !mActor->hasActorStatus(0x40000000)) {
            CFlagBuffer::updateRecord(1, mActor->mDataIndex, 0);
            mActor->dispatchItemLoad(0x40000000);
        }

        if (mActor->checkStateFlags(0x400) == 0) {
            if (mActor->mTarget[0] != 0 && mActor->mTarget[0]->hasReachedEnd(0) != 0) {
                mActor->clearAttackTimer();
                mActor->setStateBitMask(0x400);
                if (!mActor->hasActorStatus(0x20000000)) {
                    if (mActor->getDropVlb() != 0) {
                        CUIWindowManager::createGetItemMulti(mActor->getDropVlb(), 0, 0, 0, 0, 1, 0, 1, 0);
                    }
                    mActor->dispatchItemLoad(0x20000000);
                }
            }
        } else {
            // Waiting: interrupt the current command when the timer is up.
            f32 timer = *mActor->getAttackTimer();
            if ((int)mActor->getFamily() == 1 || (int)mActor->getFamily() == 2) {
                if (timer > 0.0f) mActor->dispatchItemLoad(0x1e);
            } else {
                if (timer > 0.0f) mActor->dispatchItemLoad(0x1e);
            }
        }
    } else if (mActor->getHp() <= 0.0f && !mActor->hasActorStatus(0x1c) &&
               !mActor->hasActorStatus(0x1a) && !mActor->hasActorStatus(0x19)) {
        // Out of HP and not dying yet.
        if (mActor->hasActorStatus(0x04000000)) {
            mActor->startAct(5, 0, -1, 1);
            if (mActor->mTarget[0] == 0) mActor->dispatchItemLoad(0x1c);
        } else {
            mActor->dispatchItemLoad(0x04000000);
            mActor->startAct(5, 0, -1, 1);
            if (mActor->mTarget[0] == 0) mActor->dispatchItemLoad(0x1c);

            // An enemy shown in a vision stays registered.
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
            if (!(cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0 && vision != 0 &&
                  (vision->mTargetId == mActor->mObjectId || vision->mActorId == mActor->mObjectId))) {
                mActor->setColiEnabled(0);
                scanTimelineCount();
                cf::CBattleManager::getInstance()->bumpUnk94Key(mActor->mDataIndex);
                cf::CBattleManager::getInstance()->spreadChainArtsHits(mActor, 0, 0);
                cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
                CfPopManager::defeatEnemy(static_cast<cf::CfObjectEne*>(mActor), killed,
                                              ((mActor->mActorFlags >> 26) & 1) ^ 1);
            }

            // Enemy 0x968 takes every other enemy down with it.
            if (mActor->mDataIndex == 0x968) {
                CfEnumListHolder holder;
                holder.get()->startEnumObjects(0x80000000, 0);
                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* obj = getObjectActor(holder.get()->getObjectAt(i));
                    if (obj != 0) {
                        obj->setHp(0.0f);
                    }
                }
            }
        }
    }
}

void cf::CfObjectImplEne::execCallback(CScnItemModelNw4r* model) { syncTargetArrow(0); }

// Plays a sound based on `kind` when the battle object's +0x3F60 id matches.
void cf::CfObjectImplEne::driveTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 chainId, u32 extra) {
    if (src != mActor->mTarget[0]) return;
    CfObjectImplMove::driveTransition(src, kind, rec, chainId, extra);
    switch (kind) {
    case 7:
    case 0xb:
    case 5:
    case 0x31:
    case 2:
        CfSoundMan::stopSlotByMode(0, 0x1bb, 0);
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
    cf::CfObjectEne* obj = getObjectEne(mActor);

    cf::CfPartyInfo* actor = (cf::CfPartyInfo*)findPartyInfoOf(obj);
    int count = 0;
    if (actor != 0 && (actor->mFlags & cf::CfPartyInfo::FLAG_USED) != 0) {
        BOOL v = mActor->CObjectParam_getTargetId();
        cf::CfObjectActor* src = getObjectActor(findObjectById((int)v));
        for (int i = 0; i < 0x10; i++) {
            cf::CfObjectActor* p = getObjectEne(findObjectById((int)actor->getMemberId(i)));
            if (p == 0) continue;
            if (p == mActor) continue;
            if (cf::CBattleManager::getInstance()->listHasValue(p) != 0) continue;
            if (p->mModel == 0) continue;
            if (p->mTarget[0] == 0) continue;
            cf::CBattleManager::getInstance()->registerBattleActor(p);
            p->addHate(src, 1.0f, 0.0f, 0.0f);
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

    if (mActor->isDead() == 0 && !(mActor->mActorFlags & 0x800) &&
        cf::CBattleManager::getInstance()->listHasValue(mActor) != 0) {
        cf::CfObjectActor* enemy = getObjectActor(
            findObjectById((int)mActor->CObjectParam_getTargetId()));
        if (enemy != 0) {
            CScnItemModel* targetModel = enemy->mModel;
            CScnItemModel* ownModel = mDriver->mModel;
            if (targetModel != 0 && ownModel != 0) {
                ml::CMat34* targetMtx = enemy->getMoveNodeMatrix();
                ml::CMat34* ownMtx = mDriver->getMoveNodeMatrix();
                if (targetMtx != 0 && ownMtx != 0) {
                    // The arrow stands just in front of the target, on the side facing this enemy.
                    ml::CVec3 targetPos = targetMtx->getTranslation();
                    ml::CVec3 ownPos = ownMtx->getTranslation();
                    ml::CVec3 dir = targetPos - ownPos;
                    dir.y = 0.0f;
                    if (dir.isZero()) {
                        dir.set(0.0f, 0.0f, 1.0f);
                    } else {
                        dir.normalizeSub();
                    }
                    dir *= 0.52f;
                    ml::CVec3 pos = targetPos - dir;
                    f32 angle = dir.getYaw();

                    // Create the direction-arrow effect once per engagement.
                    if (mArrowEffect == 0 && flag != 0 && mDriver->mTarget[0] != 0) {
                        mArrowEffect = gEffectSystem.EffRoot_AddSchedReq(CfRes::tryGetEffectEntry()->findEntryById(0x70100000), gmScene,
                            0xa5, 0, 0);
                        if (mArrowEffect != 0) {
                            mArrowEffect->AttachChild(static_cast<CScheduleChild*>(this));
                        }
                    }

                    // While engaged, keep the arrow's position, rotation and mode in sync.
                    if (mArrowEffect != 0 && flag == 0) {
                        mArrowEffect->mColorChannel = mActor->mModel->mFlags.bit(4);
                        mArrowEffect->mPos = pos;
                        mArrowEffect->mRot = ml::CVec3(0.0f, angle, 0.0f);
                        mArrowEffect->Update(mActor->mModel->getAnimSpeed());
                        mArrowEffect->ReleaseAllItems();
                    }
                    return 1;
                }
            }
        }
    }

    // No target to point at: drop the arrow.
    if (mArrowEffect != 0) {
        mArrowEffect->Retire();
        mArrowEffect = 0;
    }
    return 0;
}

void cf::CfObjectImplEne::OnScheduleDelete(CSchedule* pSchedule) {
    if (mArrowEffect == pSchedule) {
        mArrowEffect->DetachChild(static_cast<CScheduleChild*>(this));
        mArrowEffect = 0;
    }
}

cf::CfObjectImplEne::~CfObjectImplEne() {}

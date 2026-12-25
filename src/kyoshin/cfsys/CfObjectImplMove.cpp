#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp" // canonical cf::CfObjectEff definition
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getInstance (owner)
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include <types.h>
#include <nw4r/math.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/quat.h>
#include <math.h>
#include <stdlib.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CQuat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp" // canonical nw4r warning-string decls
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/code_8028130C.hpp"   // gateAwardOwner
#include "kyoshin/menu/code_8018C5FC.hpp" // UnkClass_8018C5FC::setClamped
#include "kyoshin/cf/object/CfObjectModelInline.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

// name-guess: the neck joint of the character models.
const char* sMoveNeckJoint = "JUneck";
// name-guess: frames left until the move effects may start again.
s32 sMoveImplEffectCooldown;


void cf::CfObjectImplMove::initFields() {
    mNeckJoint = 0xFFFFFFFF;
    mLinkEff = 0;
    mSplashWait = 0.0f;
}

// Per-frame update: battle state, move effects, character effect and, for a player
// character, the position of its voice.
void cf::CfObjectImplMove::updateState() {
    if (mActor != nullptr) {
        onBattleChange();
        sweepMoveEffects();
        noopDC();
        repositionEffect();
    }
    u32 flags = mDriver->mKindFlags;
    if ((flags & 2) != 0 || (flags & 0x80) != 0) {
        getCharEffect()->update();
    }
    if (mDriver->mModelData != 0 && (mDriver->mKindFlags & cf::CfObject::KIND_PC) != 0) {
        mVoice.updatePosition();
    }
}

// name-guess: ends the effect that hangs on this object.
inline void cf::CfObjectImplMove::removeLinkEffect() {
    if (mLinkEff != nullptr) {
        mLinkEff->mListener = nullptr;
        mLinkEff->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
        mLinkEff = nullptr;
    }
}

// Detaches this object from the model and from its effects.
void cf::CfObjectImplMove::resetFull() {
    cf::CfObjectActor* actor = mActor;
    if (actor != 0 && actor->mModel != 0) {
        actor->mModel->removeCallback(this);
    }
    if (getCharEffect() != 0) {
        getCharEffect()->detachAllSlots();
    }
    mVoice.stopVoiceA();
    removeLinkEffect();
}

void cf::CfObjectImplMove::pushEventId() {
    CScnItemModelNw4r* model = mDriver->mModel;
    if (model == 0) {
        return;
    }
    model->addCallback(this);
}

void cf::CfObjectImplMove::onBattleChange() {}

inline ::CScnItemModel* cf::CfObjectImplMove::getAttachModel(int i) const {
    return mDriver->mWeaponModels[i];
}

// name-guess: ends a status of the actor.
inline void cf::CfObjectImplMove::endStatus(u32 id) {
    if (mActor->isStatusActive(id) != 0) {
        mActor->clearStatusId(id);
    }
}

// A status effect begins: plays its effect and sound, starts the action that goes with it
// and ends the statuses it replaces.
void cf::CfObjectImplMove::dispatchStart(const cf::CBattleStateEntry* param) {
    u32 id = param->mId;
    CfObjectImplMove::dispatch204(id);
    switch (id) {
    case 0x111:
        cf::CfSoundMan::playActorSound(0, 0x1c8, 0, 0, 1.0f);
        break;
    case 0x112:
        cf::CfSoundMan::playActorSound(0, 0x1c7, 0, 0, 1.0f);
        break;
    }
    switch (id) {
    case 0x10:
        endStatus(0xef);
        endStatus(0xf0);
        endStatus(0xf1);
        mActor->startAct(0xb, 0, -1, 1);
        break;
    case 0xf:
        if ((param->mFlags & 8) == 0)
            cf::CfSoundMan::playActorSound(0, 0x194, 0, 0, 1.0f);
        // Drop the queued actions and the order.
        mActor->ring.queue.clear();
        mActor->ringCompact();
        mActor->mOrderTargetId = 0;
        mActor->ring.mFlags &= ~0x10;
        if (mActor->hasActorStatus(0x805) == 0) {
            cf::CfObjectMove& move = *mActor;
            if (move.mTarget[0]->mMoveState != 5) {
                move.startAct(0xc, 0, -1, 1);
                cf::CfObjectMove& move2 = *mActor;
                if (move2.mTarget[0]->mMoveState != 5) {
                    move2.startAct(0x31, 0, -1, 1);
                }
            }
        } else {
            mActor->clearTrailer();
        }
        // Ends the statuses that do not outlast this one.
        endStatus(0xee);
        endStatus(0xf4);
        endStatus(0xef);
        endStatus(0xf0);
        endStatus(0xf1);
        endStatus(0x111);
        endStatus(0x112);
        mActor->clearHeldStatus();
        break;
    case 6:
        if (mActor->hasActorStatus(0x802) != 0)
            mActor->setStateBitMask(0x100);
        break;
    case 9:
    case 0xb:
        mActor->mOrderTargetId = 0;
        mActor->ring.mFlags &= ~0x10;
        mActor->clearTrailer();
        // fallthrough
    case 0xa:
    case 0xc:
    case 0xd:
    case 0xe:
        mActor->clearStateWord4();
        if (id == 0xc) {
            // Both kinds ask for the same status here.
            cf::CfObjectActor* ac = mActor;
            if ((ac->mKindFlags & cf::CfObject::KIND_PC) != 0) {
                if (ac->hasActorStatus(0xa) != 0)
                    mActor->startAct(0x31, 0, -1, 1);
            } else {
                if (ac->hasActorStatus(0xa) != 0)
                    mActor->startAct(0x31, 0, -1, 1);
            }
        } else {
            if (mActor->hasActorStatus(0x805) == 0)
                mActor->startAct(0x31, 0, -1, 1);
        }
        // Ends the statuses that do not outlast this one.
        endStatus(0xee);
        endStatus(0xf4);
        endStatus(0xef);
        endStatus(0xf0);
        endStatus(0xf1);
        endStatus(0xeb);
        endStatus(0xf8);
        break;
    }
    // The status takes the vision slot, unless it belongs to a group and does not ask for
    // that.
    if (param->mGroup == 0 || (param->mFlags & 2) != 0) {
        releaseVisionSlot(mActor, param);
    }
}

void cf::CfObjectImplMove::dispatch204(u32 id) {
    switch (id) {
    case 9:
        mActor->startEffect(0x1f, 0, -1, 0, 0);
        break;
    case 6:
        mActor->startEffect(0x28, 0, -1, 0, 0);
        break;
    case 12:
        mActor->startEffect(0x29, 0, -1, 0, 0);
        break;
    case 11:
        mActor->startEffect(0x2a, 0, -1, 0, 0);
        break;
    case 0xce:
        mActor->startEffect(0x1c, 0, -1, 0, 0);
        break;
    case 0xcf:
        mActor->startEffect(0x1e, 0, -1, 0, 0);
        break;
    case 0xd0:
        mActor->startEffect(0x1e, 0, -1, 0, 0);
        break;
    case 0xd1:
        mActor->startEffect(0x1d, 0, -1, 0, 0);
        break;
    case 15:
        mActor->startEffect(0x1, 0, -1, 0, 0);
        break;
    case 0x111:
        mActor->startEffect(0x20, 0, -1, 0, 0);
        break;
    case 0x112:
        mActor->startEffect(0x21, 0, -1, 0, 0);
        break;
    }
}

// name-guess: when this actor holds the vision, its arts goes to the front of the
// action queue again; a plain attack without one.
inline void cf::CfObjectImplMove::resumeVisionMove() {
    cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (vision == nullptr || mActor->mObjectId != vision->mActorId) {
        return;
    }
    cf::CAttackParam* arts = vision->getArts();
    cf::CAIActionSlot req;
    if (arts != nullptr) {
        u8 slot = arts->mIdx;
        req.entry.mType = cf::CAIActionEntry::AI_ACTION_TYPE_90;
        req.mArtsSlot = slot;
        req.mDelay = 0.0f;
        req.entry.flags = 0;
        req.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
    } else {
        req.entry.mType = cf::CAIActionEntry::AI_ACTION_RANDOM_ARTS;
        req.mArtsSlot = -1;
        req.mDelay = 0.0f;
        req.entry.flags = 0;
        req.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
    }
    mActor->ringPrepend(&req);
}

// A status effect ends: stops its effect, queues the action that was held back by it and
// starts the action that leads back.
void cf::CfObjectImplMove::dispatchEvent(const cf::CBattleStateEntry* param) {
    CfObjectImplMove::gateEventCmd(param->mId);
    switch (param->mId) {
    case 0xa:
        mActor->clearCasts();
        break;
    case 0xb:
        mActor->requestItemLoad(0x40);
        // fallthrough
    case 9:
    case 0xc:
        mActor->clearCasts();
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
            break;
        resumeVisionMove();
        break;
    case 0x10: {
        if (mActor->hasActorStatus(0x1a) != 0)
            break;
        if (mActor->hasActorStatus(0x19) != 0)
            break;
        if (mActor->isDead() != 0)
            break;
        cf::CfObjectMove& sub = *mActor;
        if ((sub.mKindFlags & cf::CfObject::KIND_PC) != 0) {
            if ((sub.mTarget[0]->mMoveFlags & 2) == 0) {
                sub.startAct(0x30, 0, -1, 1);
            }
        } else {
            sub.startAct(0x30, 0, -1, 1);
        }
        break;
    }
    case 0xf: {
        mActor->clearCasts();
        CfSoundMan::stopSlotByMode(0, 0x194, 0);
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000))
            break;
        resumeVisionMove();
        if (mActor->hasActorStatus(0x805) != 0)
            break;
        if (mActor->hasActorStatus(0x1a) != 0)
            break;
        if (mActor->hasActorStatus(0x19) != 0)
            break;
        if (mActor->isDead() != 0)
            break;
        cf::CfObjectMove& subF = *mActor;
        if ((subF.mKindFlags & cf::CfObject::KIND_PC) != 0)
            subF.startAct(0x31, 0, -1, 1);
        break;
    }
    case 0x33:
        for (int i = 0; i < 8; i++) {
            mActor->getMoveAt(i)->mFlags[0].flags &= ~0x8000;
        }
        break;
    case 0xf7:
        for (int i = 0; i < 8; i++) {
            mActor->getMoveAt(i)->mFlags[0].flags &= ~0x80;
        }
    }
    // The status takes the vision slot, unless it belongs to a group and does not ask for
    // that.
    if (param->mGroup == 0 || (param->mFlags & 2) != 0) {
        releaseVisionSlot(mActor, param);
    }
}

// Stops the effect of a status unless the status is still active.
void cf::CfObjectImplMove::gatePresent(u32 id) {
    if (mActor->isStatusActive(id) == 0) {
        gateEventCmd(id);
    }
}

void cf::CfObjectImplMove::gateEventCmd(u32 id) {
    // Stops the effect of a status.
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        return;
    }
    switch (id) {
    case 9:
        mActor->stopEffect(0x1f);
        break;
    case 6:
        mActor->stopEffect(0x28);
        break;
    case 12:
        mActor->stopEffect(0x29);
        break;
    case 11:
        mActor->stopEffect(0x2a);
        break;
    case 0xce:
        if (mActor->isStatusActive(0xce) == 0) {
            mActor->stopEffect(0x1c);
        }
        break;
    case 0xcf:
        mActor->stopEffect(0x1e);
        break;
    case 0xd0:
        mActor->stopEffect(0x1e);
        break;
    case 0xd1:
        mActor->stopEffect(0x1d);
        break;
    case 15:
        mActor->stopEffect(0x1);
        break;
    case 0x111:
        mActor->stopEffect(0x20);
        break;
    case 0x112:
        mActor->stopEffect(0x21);
        break;
    case 0x113:
    case 0x114:
    case 0x115:
    case 0x116:
        mActor->stopEffect(0x26);
        break;
    }
}

// Looks after the battle target: drops it when it is gone or dead. In states 6 and 0x806
// the nearest object found becomes the target.
void cf::CfObjectImplMove::sweepMoveEffects() {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) {
        return;
    }
    if (0.0f == gmScene->getFrameDelta()) {
        return;
    }
    if (mActor->CObjectParam_getTargetId() != 0) {
        cf::CfObjectActor* found = getObjectActor(
            findObjectById(mActor->CObjectParam_getTargetId()));
        if (found == nullptr || found->isDead() != 0 ||
            found->isStatusActive(0xf8) != 0) {
            rebindHandler(0);
            mActor->dispatchItemLoad(0x800000);
        }
    } else if (mActor->CObjectParam_getTargetId() == 0) {
        mActor->dispatchItemLoad(0x800000);
    }
    if ((mActor->hasActorStatus(6) != 0 || mActor->hasActorStatus(0x806) != 0) &&
        (mActor->hasActorStatus(0x400000) != 0 || mActor->hasActorStatus(0x800000) != 0)) {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(0x20, 0x800);
        ml::CVec3* pos = dispatchObjectFunc23();
        holder.get()->sortEntriesByDistance(pos);
        if (holder.get()->mObjList.mCount != 0) {
            rebindHandler(holder.get()->findFirstCleanObjectId());
            cf::CfObjectActor* arg =
                static_cast<cf::CfObjectActor*>(holder.get()->getObjectAt(0));
            mActor->addHate(arg, 0.0f, 0.0f, 0.0f);
            if (mActor->hasActorStatus(0x806) == 0) {
                mActor->clearTrailer();
            }
        } else if (mActor->hasActorStatus(0x806) != 0) {
            // Nobody left to attack.
            mActor->ring.queue.clear();
            mActor->clearTrailer();
            mActor->startAct(0x31, 0, -1, 1);
        } else {
            mActor->dispatchItemLoad(5);
            mActor->clearAttackTimer();
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                getObjectActor(holder.get()->getObjectAt(i));
            }
        }
    }
    if (mActor->hasActorStatus(5) != 0 && *mActor->getAttackTimer() > 0.0f) {
        mActor->setStateBitMask(0x200);
    }
}

void cf::CfObjectImplMove::noopDC() {}

inline ml::CMat34* cf::CfObjectImplMove::getJointMtx(const char* name) {
    CScnItemModelNw4r* model = mActor->mModel;
    if (model == nullptr) {
        return nullptr;
    }
    if (!model->mFlags.test(SCN_MODEL_MTX_READY)) {
        return nullptr;
    }
    if (mNeckJoint == 0xFFFFFFFF) {
        mNeckJoint = model->getNodeId(name);
    }
    if (mNeckJoint == 0xFFFFFFFF) {
        return nullptr;
    }
    return (ml::CMat34*)mActor->mModel->getNodeMtxAt(mNeckJoint);
}

// Never called; its constant is still in the pool.
f32 CfObjectImplMove_PoolFour() {
    return 4.0f;
}

// Keeps the surface effect above the neck joint while a player character stands in deep
// water, applies the damage of the ground, and counts down the effect timers.
void cf::CfObjectImplMove::repositionEffect() {
    cf::CActParamAnimGame* evt = mActor->mTarget[0];
    if (evt == nullptr) {
        return;
    }
    if (0.0f == gmScene->getFrameDelta()) {
        return;
    }
    bool release = true;
    f32 t = evt->mWaterDepth;
    if (t > 0.0f && evt->mFloorAttr != 8) {
        mActor->getChestHeight();
        cf::CfObjectMove& sub = *mActor;
        if ((sub.mKindFlags & cf::CfObject::KIND_PC) != 0 &&
            ((gmGameFlags & 0x2000000) | (gmGameFlags & 0x400)) == 0 && t > 0.6f) {
            t = evt->mWaterY;
            if (t - sub.getPosVector()->y < 2.0f) {
                ml::CVec3 pos = *dispatchObjectFunc23();
                ml::CMat34* mtx = getJointMtx(sMoveNeckJoint);
                if (mtx == nullptr) {
                    CScnItemModelNw4r* model = mDriver->mModel;
                    if (model != nullptr && model->mFlags.test(SCN_MODEL_MTX_READY)) {
                        mtx = model->mMoveNodeMtx;
                    }
                }
                if (mtx != nullptr) {
                    f32 z = mtx->m[2][3];
                    f32 y = mtx->m[1][3];
                    f32 x = mtx->m[0][3];
                    pos.x = x;
                    pos.y = y;
                    pos.z = z;
                }
                f32 height = evt->mWaterY;
                pos.y = 0.01f + height;
                if (mLinkEff == nullptr) {
                    mLinkEff = static_cast<CfObjectEff*>(cf::CfGameManager::createCommonEffect(0x16));
                    if (mLinkEff != nullptr) {
                        mLinkEff->mListener = this;
                    }
                }
                if (mLinkEff != nullptr) {
                    mLinkEff->setPos(&pos);
                    release = false;
                }
            }
        }
    }
    if (release) {
        removeLinkEffect();
    }
    if ((evt->mMoveFlags & 0x10000) != 0) {
        if (mActor->isDead() == 0) {
            s16 rate = evt->mFallDamage;
            f32 drain = mActor->getMaxHp();
            drain = drain * rate / 100.0f;
            bool clamped = false;
            if ((mActor->mKindFlags & cf::CfObject::KIND_PC) != 0) {
                if ((gmGameFlags & 0x200) != 0) {
                    drain = 0.0f;
                } else {
                    if (mActor->isStatusActive(0xe8) != 0 &&
                        evt->mFallDamage < 100) {
                        drain *= 1.0f - mActor->findStatusEntry(0xe8)->mValue / 100.0f;
                    }
                    if (mActor !=
                        cf::CfGameManager::getLeader()) {
                        if (mActor->getHp() - 1.0f <= drain) {
                            drain = mActor->getHp() - 1.0f;
                        }
                    } else if (mActor->getHp() <= drain) {
                        clamped = true;
                        drain = mActor->getHp();
                        if (cf::CfGameManager::getAwardCount(0x82) == 0) {
                            cf::CfGameManager::setAwardCount(0x82, 1);
                            cf::CfGameManager::queueAward(0x82);
                        }
                        if (cf::CBattleManager::getInstance() != nullptr) {
                            cf::CBattleManager::getInstance()->mPartyGauge.setClamped(0);
                        }
                    }
                }
            }
            if (drain) {
                if (clamped) {
                    mActor->setHp(0.0f);
                } else {
                    mActor->addHp(-drain);
                }
                if (mActor->isDead() != 0 || clamped) {
                    mActor->mActorFlags |= 0x2000000;
                    gateAwardOwner(mActor);
                }
            }
        } else if (evt->mFallDamage >= 100 &&
                   mActor ==
                       cf::CfGameManager::getLeader()) {
            mActor->mActorFlags |= 0x2000000;
            if (cf::CBattleManager::getInstance() != nullptr) {
                cf::CBattleManager::getInstance()->mPartyGauge.setClamped(0);
            }
        }
    }
    if (mSplashWait <= 0.0f && (evt->mMoveFlags & 0x400000) != 0 && evt->mVelocity.y < -0.01f &&
        ((gmGameFlags & 0x2000000) | (gmGameFlags & 0x400)) == 0 && evt->mFloorAttr != 8) {
        presentEffect();
    }
    if (mSplashWait > 0.0f) {
        mSplashWait = mSplashWait - gmScene->getFrameDelta();
        if (mSplashWait < 0.0f) {
            mSplashWait = 0.0f;
        }
    }
    if ((mDriver->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) != 0 && sMoveImplEffectCooldown > 0) {
        sMoveImplEffectCooldown--;
    }
}

// The action of the actor has reached its entry point: tell the battle manager.
void cf::CfObjectImplMove::onBattleEntry(CActParamAnim* src) {
    cf::CfObjectActor* actor = mActor;
    if (actor != 0 && src == actor->mTarget[0]) {
        dispatchObjectFunc48();
        cf::CBattleManager::getInstance()->evalBattleTarget(mActor);
    }
}

void cf::CfObjectImplMove::driveRequest(CActParamAnim* src, const CfMoveParam* param) {
    if (src != mDriver->mTarget[0]) {
        return;
    }
    CScnItemModelNw4r* evt = mDriver->mModel;
    if (evt != nullptr && evt->getTransparency() > 0.9f) {
        return;
    }
    u8 mode = param->mMode;
    u8 type7 = param->mTypeFlags & 0x7f;
    cf::CfObjectEff* obj = nullptr;
    u8 bit7 = (param->mTypeFlags >> 7) & 1;
    if (mode == 0) {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(param->mEffectId));
    } else if (mode == 2) {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(param->mEffectId, 0));
    } else if (mode == 1) {
        obj = mDriver->createEffect(param->mEffectId);
    }
    if (obj == nullptr) {
        return;
    }
    if (param->mMode == 0 && param->mEffectId >= 0x65 && param->mEffectId <= 0x66) {
        // The model's node wins over the object's own position.
        ml::CMat34* mtx = mDriver->getMoveNodeMatrix();
        ml::CVec3 pos = *mDriver->getPosVector();
        if (mtx != nullptr) {
            pos = mtx->getTranslation();
        }
        obj->setPos(&pos);
        return;
    }
    obj->setCaster(mDriver, NULL);
    obj->setScaleLocked(bit7);
    if (mDriver->mModel != 0) {
        obj->setScale(&mDriver->mModel->mScale);
    }
    bool keep = type7 == 1 || type7 == 4 || type7 == 5 || type7 == 6 || type7 == 0x85 || type7 == 0x86;
    if (keep) {
        obj->setTargetObject(static_cast<cf::CfObjectModel*>(findObjectById(mActor->getMove()->mTargetId)));
    }
    if (type7 == 2 || type7 == 5 || type7 == 0x85) {
        if (getAttachModel(0) != 0) {
            obj->setCaster(NULL, getAttachModel(0)->getEffectAct());
        }
    } else if (type7 == 3 || type7 == 6 || type7 == 0x86) {
        if (getAttachModel(1) != 0) {
            obj->setCaster(NULL, getAttachModel(1)->getEffectAct());
        }
    }
    if (param->mCount != 0 && obj != 0 && obj->mSchedule != 0) {
        obj->mSchedule->setSkip((f32)param->mCount, 1.0f);
    }
}

// Event of a running action: weapon effects, contact effects and requests to the actor.
// The mode of the record says which.
void cf::CfObjectImplMove::dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param) {
    if (src != mDriver->mTarget[0]) {
        return;
    }
    switch (param->mMode) {
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_GROUND_PROBE_A:
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_GROUND_PROBE_A_ALT:
        groundProbeA(param);
        break;
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_GROUND_PROBE_B:
        groundProbeB(param);
        break;
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_PLAY_JINGLE: {
        // Only the first player's own driver plays the jingle.
        if (mDriver != cf::CfGameManager::getPlayer(0)) {
            return;
        }
        int snd = param->getNumber(0xd0);
        if (sMoveImplEffectCooldown != 0) {
            return;
        }
        u32 handle = mDriver->mObjectId;
        CfSoundMan::playActorParam(0, snd, handle, 1.0f - gmScene->getFadeColor()->a, 30.0f);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_A: {
        int digit = param->getNumber(-1);
        if (getAttachModel(0) != 0 && mDriver->hasEffect(0xa) == 0) {
            mDriver->startEffect(0xa, 0, digit, 0, 0);
        }
        if (getAttachModel(1) != 0 && mDriver->hasEffect(0xb) == 0) {
            mDriver->startEffect(0xb, 0, digit, 0, 0);
        }
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_TRANSFER_SLOTS_A: {
        param->getNumber(-1);
        if (getAttachModel(0) != 0) {
            mDriver->stopEffect(0xa);
            mDriver->stopEffect(0xc);
            mDriver->stopEffect(0xe);
        }
        if (getAttachModel(1) != 0) {
            mDriver->stopEffect(0xb);
            mDriver->stopEffect(0xd);
            mDriver->stopEffect(0xf);
        }
        if (mActor->mDataIndex == 1) {
            mDriver->stopEffect(0x27);
        }
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_B: {
        int digit = param->getNumber(-1);
        if (getAttachModel(0) != 0) {
            mDriver->startEffect(0xc, 0, digit, 0, 0);
        }
        if (getAttachModel(1) != 0) {
            mDriver->startEffect(0xd, 0, digit, 0, 0);
        }
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_TRANSFER_SLOTS_B: {
        param->getNumber(-1);
        if (getAttachModel(0) != 0) {
            mDriver->stopEffect(0xc);
        }
        if (getAttachModel(1) != 0) {
            mDriver->stopEffect(0xd);
        }
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_C: {
        int digit = param->getNumber(-1);
        f32 val = param->field_C_f;
        if (getAttachModel(0) != 0) {
            if (val != 0.0f) {
                mDriver->startEffect(0xe, 0, digit, 0, 0);
            }
            if (val == 2.0f) {
                mDriver->stopEffect(0xa);
            }
        }
        if (getAttachModel(1) != 0) {
            if (val != 0.0f) {
                mDriver->startEffect(0xf, 0, digit, 0, 0);
            }
            if (val == 2.0f) {
                mDriver->stopEffect(0xb);
            }
        }
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_TRANSFER_AND_ATTACH: {
        f32 val = param->field_C_f;
        if (getAttachModel(0) != 0) {
            mDriver->stopEffect(0xe);
            if (val == 2.0f) {
                mDriver->startEffect(0xa, 0, -1, 0, 0);
            }
        }
        if (getAttachModel(1) != 0) {
            mDriver->stopEffect(0xf);
            if (val == 2.0f) {
                mDriver->startEffect(0xb, 0, -1, 0, 0);
            }
        }
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_15: {
        u32 aid = (u32)findObjectById(mActor->getMove()->mTargetId);
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x15, aid, digit, 0, param->field_B);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_16: {
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x16, 0, digit, 0, param->field_B);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_17: {
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x17, 0, digit, 0, param->field_B);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_18: {
        u32 aid = (u32)findObjectById(mActor->getMove()->mTargetId);
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x18, aid, digit, 0, param->field_B);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_19: {
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x19, 0, digit, 0, param->field_B);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_SET_EFFECT_BIT:
        mDriver->killEffect(0x19);
        break;
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_1A: {
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x1a, 0, digit, 0, param->field_B);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_1B: {
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x1b, 0, digit, 0, param->field_B);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_26: {
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x26, 0, digit, 0, param->field_B);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_27: {
        // Skipped while the battle chain timer runs.
        if (cf::CBattleManager::getInstance() != nullptr &&
            cf::CBattleManager::getInstance()->mChainState.mState != 0) {
            break;
        }
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x27, 0, digit, 0, param->field_B);
        break;
    }
    case CfMoveReqParam::CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_2B: {
        int digit = param->getNumber(-1);
        mDriver->startEffect(0x2b, 0, digit, 0, param->field_B);
        break;
    }
    }
}


// Plays the sound of an action event: at a named bone, at the actor, or handed on through
// the driver. The volume follows the screen fade.
void cf::CfObjectImplMove::driveMoveSounds(CActParamAnim* src, const CfMoveSndParam* param) {
    cf::CfObjectMove* drv = mDriver;
    if (src != drv->mTarget[0]) {
        return;
    }
    if (sMoveImplEffectCooldown != 0) {
        return;
    }
    f32 range = param->range;
    if (0.0f == range) {
        range = 30.0f;
    }
    ml::CMat34* bone = nullptr;
    if (param->boneName[0] != '\0' && drv->mModel != 0) {
        bone = (ml::CMat34*)drv->mModel->getNodeMtx(param->boneName);
    }
    if (param->mode == 2) {
        mDriver->playSound(param->soundId, param->relayId, 0,
            0.01f * param->volume * (1.0f - gmScene->getFadeColor()->a), range);
    } else if (param->mode == 0 || param->mode == 1) {
        u32 linked = param->mode == 1 ? 1 : 0;
        if (bone != nullptr) {
            ml::CVec3 pos = bone->getTranslation();
            CfSoundMan::playLinkedParam(linked, param->soundId, &pos,
                0.01f * param->volume * (1.0f - gmScene->getFadeColor()->a), range);
        } else {
            u32 handle = mDriver->mObjectId;
            CfSoundMan::playActorParam(linked, param->soundId, handle,
                0.01f * param->volume * (1.0f - gmScene->getFadeColor()->a), range);
        }
    }
}

// Shakes the camera for an action event, less with the distance from the camera and not
// at all beyond the threshold.
void cf::CfObjectImplMove::triggerCamShake(CActParamAnim* src, CfMoveCd460Arg* param) {
    CScnItemModelNw4r* evt = mActor->mModel;
    if (evt == nullptr) {
        return;
    }

    CScnItemCamera* pose = gmScene->findCamera(-1);

    f32 dist = ml::CVec3::difference(src->mPos, pose->mTransform.mPrevPos).length();

    f32 thresh = param->mRange;
    if (0.0f == thresh) {
        thresh = 4.0f * mActor->mModel->mBoundRadius;
    }
    if (dist > thresh) {
        return;
    }

    // Full shake next to the camera, none at the threshold.
    f32 scale = 1.0f;
    if (0.1f * thresh <= dist) {
        scale = 1.0f - (dist - 0.1f * thresh) / (0.9f * thresh);
    }

    FxParams shake;
    memcpy(&shake, &param->shake, sizeof(shake));
    shake.posWidth *= scale;
    shake.rotWidth *= scale;
    CfCamEventManager::forwardShake(&shake, 0);
}


void cf::CfObjectImplMove::matchIdSetRegion(CActParamAnim* src, u32 region) {
    cf::CfObjectMove* inner = mDriver;
    if (src == inner->mTarget[0]) {
        inner->setColiEnabled(region);
    }
}

// name-guess: the status that the first move was started with ends with it.
inline void cf::CfObjectImplMove::endMoveStatus() {
    if (mActor->getMoveAt(0)->mArts != nullptr) {
        if (mActor->getMoveAt(0)->mArts->mStType != 0) {
            CActorMove* move = mActor->getMoveAt(0);
            gatePresent(move->mArts->mStType);
        }
    }
    if ((mActor->getMoveAt(0)->mFlags[1].flags & 0x400) != 0) {
        if (mActor->getMoveIndex() == 0) {
            CActorMove* move = mActor->getMoveAt(0);
            CfObjectImplMove::gateEventCmd(move->mArts->mStType);
        }
    }
}

// The action of the actor has changed to `kind`: ends the move that ran before, reports
// the new state and starts the same action on the linked partner.
void cf::CfObjectImplMove::driveTransition(CActParamAnim* src, u32 kind, const CActParamRec*, u32 chainId, u32 extraParam) {
    cf::CfObjectActor* other;
    if (src != mDriver->mTarget[0]) {
        return;
    }
    if (mDriver->checkStateFlags8(0x1000) != 0 && kind != 3) {
        mDriver->clearStateFlags8(0x1000);
        if (mDriver->checkStateFlags(1) != 0) {
            mDriver->setStateBitFlag(1);
            mDriver->applyStateFlags(1);
        }
    }
    if (kind == 3) {
        mDriver->applyStateFlags(0x1000);
        mDriver->setStateBitFlag(4);
    }
    if (mActor == nullptr) {
        return;
    }
    if (chainId == 2) {
        endMoveStatus();
        mActor->setActSpeedScale(1.0f);
        if (kind != 2 && kind != 0x11) {
            if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
                if (kind == 0x2d) {
                    s32 prev = mActor->getSelectedMove()->mActionNo;
                    s32 staged = mActor->getMoveSnapshot()->mActionNo;
                    if (staged == prev) {
                        mActor->clearAllMoves();
                    }
                } else {
                    mActor->clearAllMoves();
                }
            }
        } else {
            if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
                mActor->resetMoveIndex();
            }
        }
    }
    if (kind == 0x31) {
        if (!cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
            if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() == nullptr ||
                (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj()->mFlags & 0x100000) == 0) {
                mActor->clearAllMoves();
            }
        }
    }
    switch (kind) {
    case 0x31:
        // Leaving the move: end the vision this actor holds, then settle as for 1.
        mActor->killEffect(0);
        if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() != nullptr) {
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
            if (vision->isOwner(mActor->mObjectId) &&
                mActor->isStatusActive(0xf) == 0 &&
                mActor->isStatusActive(9) == 0 &&
                mActor->isStatusActive(0xc) == 0 &&
                mActor->isStatusActive(0xb) == 0 &&
                (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj()->mFlags & 0x100000) == 0) {
                cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj()->reset();
            }
        }
        // fall through
    case 1: {
        cf::CfObjectActor* actor = mActor;
        if (actor->getMoveState() >= 0xb && actor->getMoveState() <= 0xf) {
            if (actor->getMoveState() == 0xf && 0x9c5 <= actor->mDataIndex && actor->mDataIndex <= 0x9c7) {
                actor->dispatchItemLoad(0x10);
                break;
            }
            if (cf::CBattleManager::getInstance()->listHasValue(actor) == 0) {
                cf::CfObjectActor* member = mActor;
                if ((member->mActorFlags & 0x08000000) == 0 &&
                    member->hasActorStatus(0x1d) == 0 &&
                    mActor->hasActorStatus(8) == 0 &&
                    mActor->checkStateFlags(0x200) == 0) {
                    cf::CBattleManager::getInstance()->registerBattleActor(mActor);
                }
            }
            mActor->setStateBitFlag(0x100);
            mActor->dispatchItemLoad(6);
        } else if (actor->getMoveState() == 4) {
            actor->dispatchItemLoad(0x17);
        } else if (actor->getMoveState() == 5) {
            actor->dispatchItemLoad(0x15);
        } else if (actor->getMoveState() == 1) {
            actor->dispatchItemLoad(0x11);
        } else if (actor->getMoveState() == 0xa) {
            actor->dispatchItemLoad(0x10);
        } else if (actor->hasActorStatus(1) == 0 && mActor->hasActorStatus(2) == 0) {
            mActor->setStateBitFlag(0x200);
            mActor->dispatchItemLoad(3);
        }
        break;
    }
    case 0x12:
        mActor->dispatchItemLoad(7);
        mActor->setStateBitFlag(0x100);
        mActor->setStateBitFlag(0x200);
        mActor->setStateBitMask(4);
        cf::CBattleManager::getInstance()->registerBattleActor(mActor);
        break;
    case 0x1b:
        mActor->dispatchItemLoad(0x1f);
        break;
    case 7:
        // Dead: drop effects, actions and target and leave the battle.
        mActor->killEffect(0);
        mActor->killEffect(2);
        mActor->dispatchItemLoad(8);
        mActor->setStateBitFlag(0x200);
        mActor->setStateBitFlag(0x100);
        mActor->ring.queue.clear();
        rebindHandler(0);
        cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
        CCharVoiceMan::flushPendingActorVoice(mActor);
        break;
    case 0x11:
        mActor->dispatchItemLoad(0x10);
        mActor->startEffect(0, 0, -1, 0, 0);
        break;
    case 0xb:
        mActor->clearStateWord4();
        mActor->killEffect(0);
        mActor->killEffect(2);
        mActor->dispatchItemLoad(0x16);
        break;
    case 0xc:
        mActor->clearStateWord4();
        mActor->dispatchItemLoad(0x15);
        break;
    case 0x30:
        mActor->dispatchItemLoad(0x18);
        break;
    case 0x1d:
        mActor->clearStateWord4();
        if ((mActor->mKindFlags & cf::CfObject::KIND_PC) == 0 || (mActor->mTarget[0]->mMoveFlags & 2) == 0) {
            mActor->mTarget[0]->setMoveState(0xb);
            mActor->dispatchItemLoad(0x19);
        }
        mActor->clearStatusId(0x10);
        mActor->clearStatusId(0xef);
        mActor->clearStatusId(0xf0);
        mActor->clearStatusId(0xf1);
        break;
    case 0x1e:
        mActor->clearStateWord4();
        if ((mActor->mKindFlags & cf::CfObject::KIND_PC) == 0 || (mActor->mTarget[0]->mMoveFlags & 2) == 0) {
            mActor->mTarget[0]->setMoveState(0xb);
            mActor->dispatchItemLoad(0x1a);
        }
        mActor->clearStatusId(0x10);
        mActor->clearStatusId(0xf);
        mActor->clearStatusId(0xef);
        mActor->clearStatusId(0xf0);
        mActor->clearStatusId(0xf1);
        break;
    case 5:
        mActor->mTarget[0]->setMoveState(0xb);
        mActor->killEffect(0);
        mActor->killEffect(1);
        mActor->killEffect(2);
        mActor->clearStateWord4();
        mActor->ring.queue.clear();
        mActor->dispatchItemLoad(0x1c);
        mActor->mOrderTargetId = 0;
        mActor->ring.mFlags &= ~0x10;
        break;
    case 0x2f:
        mActor->mObjectState->clearStateFlags8(0x02000000);
        mActor->mObjectState->clearStateFlags8(0x04000000);
        mActor->dispatchItemLoad(0x1d);
        break;
    case 2: {
        // The action speed follows the attack speed bonus percent.
        mActor->killEffect(0);
        cf::CBattleManager::getInstance()->initBattleActorState(mActor, extraParam);
        if ((s32)mActor->getMove()->mActionNo >= 0x10) {
            mActor->dispatchItemLoad(0xa);
        } else if ((s32)mActor->getMove()->mActionNo >= 7) {
            mActor->dispatchItemLoad(0xb);
        } else {
            mActor->dispatchItemLoad(9);
        }
        if (mActor->hasActorStatus(9) != 0) {
            f32 val = mActor->getRateBonus2()->attackSpeed;
            if (val > 0.0f) {
                mActor->setActSpeedScale(1.0f + val / 100.0f);
            } else {
                mActor->setActSpeedScale(1.0f / (1.0f + -val / 100.0f));
            }
            if (0.0f == mActor->getActSpeedScale()) {
                mActor->setActSpeedScale(1.0f);
            }
        }
        break;
    }
    case 4:
        if (mActor->hasActorStatus(0x802) != 0) {
            mActor->dispatchItemLoad(0xe);
            mActor->setStateBitMask(0x100);
        } else if (mActor->hasActorStatus(0x805) != 0) {
            mActor->dispatchItemLoad(0xf);
        } else {
            mActor->dispatchItemLoad(0xd);
        }
        break;
    case 0x2c:
        if (mActor->hasActorStatus(0x802) != 0) {
            mActor->setStateBitMask(0x100);
        }
        mActor->dispatchItemLoad(0x12);
        break;
    case 0x2e:
        if (mActor->hasActorStatus(0x802) != 0) {
            mActor->setStateBitMask(0x100);
        }
        mActor->dispatchItemLoad(0x13);
        break;
    case 0x2d:
        if (mActor->hasActorStatus(0x802) != 0) {
            mActor->setStateBitMask(0x100);
        }
        mActor->dispatchItemLoad(0x14);
        break;
    }

    // The partner plays the same action.
    if (mActor->mPartnerId != 0) {
        other = getObjectActor(findObjectById(mActor->mPartnerId));
        if (other != nullptr && other->mTarget[0] != nullptr) {
            u32 count = mActor->getController()->mActionNo;
            CActInput* input = other->getController();
            input->mActionNo = count;
            other->setActBranch(mActor->getActBranch());
            other->mTarget[0]->setMoveState(mActor->getMoveState());
            other->startAct(kind, 0, -1, 1);
            mActor->clearActBranch();
        } else {
            mActor->mPartnerId = 0;
        }
    }
}

// Takes the objects found nearby into the hate list and the first of them as target.
void cf::CfObjectImplMove::sweepReposition() {
    mActor->mObjectState->clearStateFlags8(0x400000);
    mActor->mObjectState->clearStateFlags8(0x800000);
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x20, 0);
    ml::CVec3* pos = dispatchObjectFunc23();
    holder.get()->sortEntriesByDistance(pos);
    if (holder.get()->mObjList.mCount != 0) {
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* entry =
                getObjectActor(holder.get()->getObjectAt(i));
            mActor->addHate(entry, 0.0f, 0.0f,
                0.0f);
        }
    }
    rebindHandler(holder.get()->findFirstCleanObjectId());
    resolveActorRef();
}

// Ends the running move and clears target, order and queued actions.
void cf::CfObjectImplMove::resetStateDriver() {
    endMoveStatus();
    mActor->clearStatusId(0xf);
    mActor->clearEntriesByMask(0x100);
    mActor->mObjectState->clearStateFlags8(0x00400000);
    mActor->mObjectState->clearStateFlags8(0x00800000);
    mActor->CObjectParam_setTargetId(0);
    mActor->dispatchItemLoad(0x08000000);
    mActor->dispatchItemLoad(0x10000000);
    mActor->mOrderTargetId = 0;
    mActor->ring.mFlags &= ~0x10;
    cf::CAIAction& mst = *mActor;
    mst.mRequestedSet = 1;
    mst.ring.mSet = 1;
    mst.clearTrailer();
    mActor->ring.queue.clear();
    mActor->clearAllMoves();
}

void cf::CfObjectImplMove::resolveActorRef() {
    getObjectActor(findObjectById(
        mActor->CObjectParam_getTargetId()));
}

// Changes the battle target to object `id`; 0 for none.
void cf::CfObjectImplMove::rebindHandler(u32 id) {
    cf::CfObjectActor* actor = mActor;
    if (actor->hasActorStatus(0xa) != 0) {
        return;
    }
    actor = mActor;
    if (actor->hasActorStatus(0xb) != 0) {
        return;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) {
        return;
    }
    u32 bound = mActor->CObjectParam_getTargetId();
    if (bound == id) {
        return;
    }
    CCharVoiceMan::enqueueRebindVoice(mActor, mActor->CObjectParam_getTargetId(), id);
    mActor->CObjectParam_setTargetId(id);
    if (id != 0) {
        mActor->setStateBitMask(4);
    }
    syncBattleRoster(id);
}

// When this actor holds the vision, its moves aim at the current target.
void cf::CfObjectImplMove::syncBattleRoster(u32) {
    mActor->mObjectState->clearStateFlags8(0x400000);
    mActor->mObjectState->clearStateFlags8(0x800000);
    if (findObjectById(mActor->CObjectParam_getTargetId()) == 0) {
        return;
    }
    cf::CVisionSub* bmRes = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (bmRes == nullptr) {
        return;
    }
    cf::CfObjectActor* found = getObjectActor(findObjectById(bmRes->mActorId));
    if (found != mActor) {
        return;
    }
    int count = 0; // hits of the arts
    cf::CAttackParam* state = found->getMove()->mArts;
    if (state == nullptr) {
        return;
    }
    int kind = state->mDmgType;
    if (kind == 1) {
        count = state->mDmgTime;
    }
    if (kind == 2) {
        count = 1;
    }
    for (int i = 0; i < count; i++) {
        cf::CActorMove* item = found->getMoveAt(i);
        item->mTargetId = mActor->CObjectParam_getTargetId();
    }
}

// Sets the object this driver works for, and the actor when the object is one.
void cf::CfObjectImplMove::bindDriver(CfObject* obj) {
    mObject = obj;
    cf::CfObjectMove* src = getMoveObject(obj);
    mDriver = src;
    if (src->isActor() != 0) {
        mActor = static_cast<cf::CfObjectActor*>(obj);
    } else {
        mActor = 0;
    }
}

// Sets object flag 0x100 and tells the model.
inline void cf::CfObjectImplMove::setObjectFlag100(bool param) {
    toggleObjectMask8(0x100, param);
    if (mDriver->mModel == 0) {
        return;
    }
    if (hasAnyFlags(0x200) != 0) {
        mDriver->mModel->setHideWhenCulled(1);
    } else {
        u32 state = hasAnyFlags(0x100);
        mDriver->mModel->setHideWhenCulled(state);
    }
}

// Enemies start with object flag 0x100 set, unless game flag 0x40000 is on.
void cf::CfObjectImplMove::startDispatch() {
    if ((mDriver->mKindFlags & cf::CfObject::KIND_ENE) != 0 && (gmGameFlags & 0x40000) == 0) {
        setObjectFlag100(true);
    } else {
        setObjectFlag100(false);
    }
}

void cf::CfObjectImplMove::syncEffectState(bool param) {
    setObjectFlag100(param);
}

void cf::CfObjectImplMove::execCallback(CScnItemModelNw4r* model) {
    if (mActor == 0)
        return;
    if (mActor->mModelData == 0)
        return;
    getCharEffect()->vfunc14();
}

// Splash of a character that drops into water: effect and sound at the surface, stronger
// for a fast fall into deep water.
void cf::CfObjectImplMove::presentEffect() {
    if (mDriver->mModel == nullptr) {
        return;
    }
    ml::CMat34* mtx = getJointMtx(sMoveNeckJoint);
    if (mtx == nullptr) {
        CScnItemModelNw4r* fb = mDriver->mModel;
        if (fb->mFlags.test(SCN_MODEL_MTX_READY)) {
            mtx = fb->mMoveNodeMtx;
        }
    }
    if (mtx == nullptr) {
        return;
    }
    ml::CVec3 vec = mtx->getTranslation();
    f32 floorY = mActor->mTarget[0]->mWaterY;
    vec.y = floorY + 0.01f;

    cf::CfObjectMove* sub = mDriver;
    cf::CActParamAnimGame* anim = sub->mTarget[0];
    bool silent = false;
    u32 effectId = 0x2e;
    u32 sndId = 0xd9;
    if (anim->mVelocity.y > -4.0f || anim->mWaterDepth < 0.9f) {
        // The small splash is silent while a large one is still sounding.
        effectId = 0x2d;
        sndId = 0xd8;
        if (sMoveImplEffectCooldown > 0) {
            silent = true;
        }
    } else if ((sub->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) != 0) {
        sMoveImplEffectCooldown = 0x3c;
    }
    cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(effectId));
    eff->setPos(&vec);
    ml::CCol4 color;
    mDriver->getAmbientColor(color);
    eff->setColor(&color);
    if (!silent) {
        CfSoundMan::playLinkedParam(0, sndId, &vec, 1.0f - gmScene->getFadeColor()->a, 30.0f);
    }
    mSplashWait = 14.0f;
}

// name-guess: contact sound at the actor, faded with the screen; silent while a
// splash is still sounding.
inline void cf::CfObjectImplMove::playContactSound(int sndId) {
    if (sMoveImplEffectCooldown != 0) {
        return;
    }
    u32 handle = mDriver->mObjectId;
    CfSoundMan::playActorParam(0, sndId, handle, 0.3f * (1.0f - gmScene->getFadeColor()->a), 30.0f);
}

// Footstep contact: finds the ground under the contact point, then plays the
// effect and sound that go with the ground attribute (mFloorAttr of the driver's
// anim params). Above water the splash takes over.
void cf::CfObjectImplMove::groundProbeA(const CfMoveReqParam* param) {
    cf::CfObjectMove* driver = mDriver;
    if (driver->mModel == nullptr) {
        return;
    }
    if (driver->mTarget[0] == nullptr) {
        return;
    }
    if (!driver->mTarget[0]->mFlags.test(2)) {
        return;
    }

    // The contact point is local to the named node, or to the model itself.
    ml::CMat34* mtx;
    if (param->mName[0] == '\0') {
        mtx = &driver->mModel->getTransform()->mLocalMat;
    } else {
        mtx = driver->findNodeMatrix(param->mName);
    }
    if (mtx == nullptr) {
        return;
    }
    ml::CVec3 pos;
    PSMTXMultVec(mtx->mtx, &param->mPos, pos);

    if (probeVertical(pos + ml::CVec3(0.0f, 0.3f, 0.0f), 0, 0, 0, -1.0f, 0.0f) == 0) {
        return;
    }
    ScnColi_CopyHitPos(&pos, 0);
    ml::CVec3 normal;
    ScnColi_CopyHitNormal(&normal, 0);

    if (mDriver->mTarget[0]->mWaterDepth > 0.0f) {
        // In water.
        if (mDriver->mTarget[0]->mFloorAttr == 8) {
            return;
        }
        if (param->mMode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_GROUND_PROBE_A_ALT && mDriver->mTarget[0]->mWaterDepth >= 0.1f) {
            presentEffect();
            return;
        }
        if (!(mDriver->mTarget[0]->mWaterDepth <= 0.6f)) {
            return;
        }
        f32 waterY = mDriver->mTarget[0]->mWaterY;
        pos.y = 0.01f + waterY;
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(0x15));
        eff->setPos(&pos);
        ml::CCol4 color;
        mDriver->getAmbientColor(color);
        eff->setColor(&color);
        playContactSound(0xce);
        return;
    }

    // Effect and sound by ground attribute; -1 = none.
    int effId = -1;
    int sndId = -1;
    s32 attr = mDriver->mTarget[0]->mFloorAttr;
    if (param->mMode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_GROUND_PROBE_A) {
        sndId = attr + 0xc9;
        if (attr == 4) {
            effId = 0x17;
        } else if (attr == 5) {
            sndId = 0xcf;
            effId = 0x18;
            if ((mDriver->mKindFlags & cf::CfObject::KIND_PC) != 0 && mDriver->mDataIndex == 6) {
                effId = 0x1a;
            }
        } else if (attr == 6) {
            effId = 0x19;
            sndId = 0xd1;
        } else if (attr == 7) {
            sndId = 0xd2;
        }
    } else if (param->mMode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_GROUND_PROBE_A_ALT) {
        sndId = attr + 0xd3;
        if (attr >= 0 && attr <= 3) {
            effId = 0x2b;
        } else if (attr == 4) {
            effId = 0x29;
        } else if (attr == 5) {
            effId = 0x32;
            sndId = 0xda;
        }
        if (mDriver->mTarget[0]->mFallSpeed < -6.0f) {
            effId += 1;
        }
        if (attr == 6) {
            effId = 0x19;
            sndId = 0xdb;
        } else if (attr == 7) {
            sndId = 0xd3;
        }
    }

    if (effId >= 0 && attr != 1 && attr != 2 && (mDriver->mTarget[0]->mMoveFlags & 0x01000000) == 0) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(effId));
        pos.y += 0.05f;
        if (attr == 5) {
            pos.y += 0.04f;
        }
        eff->setPos(&pos);

        // Turn to the driver's heading, then tilt onto the ground.
        ml::CQuat heading;
        heading.setAxisAngle(ml::CVec3::unitY, mDriver->mTarget[0]->mRotY);
        ml::CQuat quat;
        quat.setFromTo(ml::CVec3::unitY, normal);
        quat *= heading;
        ml::CVec3 rot;
        quat.getRotXYZ(&rot);
        eff->setRot(&rot);
        ml::CCol4 color;
        mDriver->getAmbientColor(color);
        eff->setColor(&color);
    }

    if (sndId >= 0) {
        playContactSound(sndId);
    }
}

// Landing contact of a large body: same ground search as groundProbeA with a
// longer ray; the sound (and the effect size of enemies) follows the model's
// bounding radius.
void cf::CfObjectImplMove::groundProbeB(const CfMoveReqParam* param) {
    cf::CfObjectMove* driver = mDriver;
    if (driver->mModel == nullptr) {
        return;
    }
    if (driver->mTarget[0] == nullptr) {
        return;
    }
    if (!driver->mTarget[0]->mFlags.test(2)) {
        return;
    }

    ml::CMat34* mtx;
    if (param->mName[0] == '\0') {
        mtx = &driver->mModel->getTransform()->mLocalMat;
    } else {
        mtx = driver->findNodeMatrix(param->mName);
    }
    if (mtx == nullptr) {
        return;
    }
    ml::CVec3 pos;
    PSMTXMultVec(mtx->mtx, &param->mPos, pos);

    if (probeVertical(pos + ml::CVec3(0.0f, 0.3f, 0.0f), 0, 0, 0, -3.0f, 0.0f) == 0) {
        return;
    }
    ScnColi_CopyHitPos(&pos, 0);
    ml::CVec3 normal;
    ScnColi_CopyHitNormal(&normal, 0);

    f32 radius = mDriver->mModel->mBoundRadius;
    if (mDriver->mTarget[0]->mWaterDepth > 0.0f) {
        // In water.
        if (!(mDriver->mTarget[0]->mWaterDepth <= 0.6f)) {
            return;
        }
        f32 waterY = mDriver->mTarget[0]->mWaterY;
        pos.y = 0.01f + waterY;
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(0x2d));
        eff->setPos(&pos);
        ml::CCol4 color;
        mDriver->getAmbientColor(color);
        eff->setColor(&color);
        if ((mDriver->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
            eff->setScale(&ml::CVec3(0.6f * radius, 0.6f * radius, 0.6f * radius));
        }
        int sndId = 0x19a;
        if (radius > 12.0f) {
            sndId = 0x19d;
        } else if (radius > 8.0f) {
            sndId = 0x19c;
        } else if (radius > 2.0f) {
            sndId = 0x19b;
        }
        playContactSound(sndId);
        return;
    }

    s32 attr = mDriver->mTarget[0]->getGroundAttr();
    int effId = 0x2b;
    if (attr == 4) {
        effId = 0x29;
    } else if (attr == 5) {
        effId = 0x32;
    }
    effId += 1;
    if (attr == 6) {
        effId = 0x19;
    }
    if (effId >= 0 && attr != 1 && (mDriver->mTarget[0]->mMoveFlags & 0x01000000) == 0) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(effId));
        pos.y += 0.05f;
        if (attr == 5) {
            pos.y += 0.04f;
        }
        eff->setPos(&pos);

        ml::CQuat heading;
        heading.setAxisAngle(ml::CVec3::unitY, mDriver->mTarget[0]->mRotY);
        ml::CQuat quat;
        quat.setFromTo(ml::CVec3::unitY, normal);
        quat *= heading;
        ml::CVec3 rot;
        quat.getRotXYZ(&rot);
        eff->setRot(&rot);
        ml::CCol4 color;
        mDriver->getAmbientColor(color);
        eff->setColor(&color);
        if ((mDriver->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
            eff->setScale(&ml::CVec3(0.6f * radius, 0.6f * radius, 0.6f * radius));
        }
    }

    int sndId = 0x196;
    if (radius > 12.0f) {
        sndId = 0x199;
    } else if (radius > 8.0f) {
        sndId = 0x198;
    } else if (radius > 2.0f) {
        sndId = 0x197;
    }
    playContactSound(sndId);
}

void cf::CfObjectImplMove::releaseEffect(CfObjectEff* eff) {
    if (eff == mLinkEff) {
        eff->mListener = 0;
        mLinkEff = 0;
    }
}

#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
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
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/Award.hpp"   // countEnemyFallDeath
#include "kyoshin/cf/CPartyGauge.hpp" // CPartyGauge::setClamped
#include "kyoshin/cf/object/CfObjectModelInline.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// name-guess: the neck joint of the character models.
const char* sMoveNeckJoint = "JUneck";
// name-guess: frames left until the move effects may start again.
s32 sMoveImplEffectCooldown;


void cf::CfObjectImplMove::init() {
    mNeckJoint = 0xFFFFFFFF;
    mLinkEff = nullptr;
    mSplashWait = 0.0f;
}

// Per-frame update: battle, target, contact with ground and water, character effects and, for
// a player character, the position of its voice.
void cf::CfObjectImplMove::update() {
    if (mActor != nullptr) {
        updateBattle();
        updateTarget();
        updateTalkWindow();
        updateGroundContact();
    }
    u32 flags = mMoveObject->mKindFlags;
    if ((flags & cf::CfObject::KIND_PC) != 0 || (flags & cf::CfObject::KIND_OBJ) != 0) {
        getCharEffect()->update();
    }
    if (mMoveObject->mModelData != nullptr && (mMoveObject->mKindFlags & cf::CfObject::KIND_PC) != 0) {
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
void cf::CfObjectImplMove::release() {
    cf::CfObjectActor* actor = mActor;
    if (actor != nullptr && actor->mModel != nullptr) {
        actor->mModel->removeCallback(this);
    }
    if (getCharEffect() != nullptr) {
        getCharEffect()->detachAll();
    }
    mVoice.release();
    removeLinkEffect();
}

void cf::CfObjectImplMove::addModelCallback() {
    CScnItemModelNw4r* model = mMoveObject->mModel;
    if (model == nullptr) {
        return;
    }
    model->addCallback(this);
}

void cf::CfObjectImplMove::updateBattle() {}

inline ::CScnItemModel* cf::CfObjectImplMove::getAttachModel(int i) const {
    return mMoveObject->mWeaponModels[i];
}

// name-guess: ends a status of the actor.
inline void cf::CfObjectImplMove::endStatus(u32 id) {
    if (mActor->isStatusActive(id)) {
        mActor->clearStatusId(id);
    }
}

// A status effect begins: plays its effect and sound, starts the action that goes with it
// and ends the statuses it replaces.
void cf::CfObjectImplMove::onStatusStart(const cf::CBattleStateEntry* entry) {
    u32 id = entry->mId;
    CfObjectImplMove::startStatusEffect(id);
    switch (id) {
    case cf::BATTLE_STATUS_LEVEL_UP:
        cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x1c8, 0, 0, 1.0f);
        break;
    case cf::BATTLE_STATUS_AIM_AT_ONE:
        cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x1c7, 0, 0, 1.0f);
        break;
    }
    switch (id) {
    case cf::BATTLE_STATUS_DOWN:
        endStatus(cf::BATTLE_STATUS_RECAST_STANCE);
        endStatus(cf::BATTLE_STATUS_REGENERATION_STANCE);
        endStatus(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS);
        mActor->startAct(cf::ACTION_FALL_DOWN, 0, -1, 1);
        break;
    case cf::BATTLE_STATUS_FAINT:
        if ((entry->mFlags & cf::CBattleStateEntry::FLAG_UPDATED) == 0)
            cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x194, 0, 0, 1.0f);
        // Drop the queued actions and the order.
        mActor->ring.queue.clear();
        mActor->removeFrontActions();
        mActor->mOrderTargetId = 0;
        mActor->ring.mFlags &= ~cf::CAIActionRing::RING_ORDER_GIVEN;
        if (!mActor->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN)) {
            cf::CfObjectMove& move = *mActor;
            if (move.mTarget[0]->mMoveState != CActParamAnim::MOVE_STATE_FAINT) {
                move.startAct(cf::ACTION_FAINT, 0, -1, 1);
                cf::CfObjectMove& move2 = *mActor;
                if (move2.mTarget[0]->mMoveState != CActParamAnim::MOVE_STATE_FAINT) {
                    move2.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                }
            }
        } else {
            mActor->clearCurrentAction();
        }
        // Ends the statuses that do not outlast this one.
        endStatus(cf::BATTLE_STATUS_DUEL);
        endStatus(cf::BATTLE_STATUS_DUEL_DOUBLE_ATTACK);
        endStatus(cf::BATTLE_STATUS_RECAST_STANCE);
        endStatus(cf::BATTLE_STATUS_REGENERATION_STANCE);
        endStatus(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS);
        endStatus(cf::BATTLE_STATUS_LEVEL_UP);
        endStatus(cf::BATTLE_STATUS_AIM_AT_ONE);
        mActor->clearHeldStatus();
        break;
    case cf::BATTLE_STATUS_BIND:
        if (mActor->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE))
            mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        break;
    case cf::BATTLE_STATUS_SLEEP:
    case cf::BATTLE_STATUS_SWAY:
        mActor->mOrderTargetId = 0;
        mActor->ring.mFlags &= ~cf::CAIActionRing::RING_ORDER_GIVEN;
        mActor->clearCurrentAction();
        // fallthrough
    case 0xa:
    case cf::BATTLE_STATUS_ARTS_SEAL:
    case 0xd:
    case 0xe:
        mActor->resetObjFlags();
        if (id == cf::BATTLE_STATUS_ARTS_SEAL) {
            // Both kinds ask for the same status here.
            cf::CfObjectActor* ac = mActor;
            if ((ac->mKindFlags & cf::CfObject::KIND_PC) != 0) {
                if (ac->hasActorStatus(cf::ACTOR_STATE_ARTS))
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
            } else {
                if (ac->hasActorStatus(cf::ACTOR_STATE_ARTS))
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
            }
        } else {
            if (!mActor->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN))
                mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
        }
        // Ends the statuses that do not outlast this one.
        endStatus(cf::BATTLE_STATUS_DUEL);
        endStatus(cf::BATTLE_STATUS_DUEL_DOUBLE_ATTACK);
        endStatus(cf::BATTLE_STATUS_RECAST_STANCE);
        endStatus(cf::BATTLE_STATUS_REGENERATION_STANCE);
        endStatus(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS);
        endStatus(cf::BATTLE_STATUS_GUARD_STANCE);
        endStatus(cf::BATTLE_STATUS_PLAY_DEAD);
        break;
    }
    // The vision may have to change, too. Of a group only the main status counts.
    if (entry->mGroup == 0 || (entry->mFlags & cf::CBattleStateEntry::FLAG_GROUP_MAIN) != 0) {
        updateVision(mActor, entry);
    }
}

void cf::CfObjectImplMove::startStatusEffect(u32 id) {
    switch (id) {
    case cf::BATTLE_STATUS_SLEEP:
        mActor->startEffect(cf::CCharEffect::SLOT_SLEEP, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_BIND:
        mActor->startEffect(cf::CCharEffect::SLOT_BIND, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_ARTS_SEAL:
        mActor->startEffect(cf::CCharEffect::SLOT_ARTS_SEAL, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_SWAY:
        mActor->startEffect(cf::CCharEffect::SLOT_SWAY, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_ARTS_GUARD:
        mActor->startEffect(cf::CCharEffect::SLOT_ARTS_GUARD, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_PIERCE_ARMOUR:
        mActor->startEffect(cf::CCharEffect::SLOT_PIERCE_ARMOUR, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR:
        mActor->startEffect(cf::CCharEffect::SLOT_PIERCE_ARMOUR, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_EVADE:
        mActor->startEffect(cf::CCharEffect::SLOT_EVADE, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_FAINT:
        mActor->startEffect(cf::CCharEffect::SLOT_FAINT, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_LEVEL_UP:
        mActor->startEffect(cf::CCharEffect::SLOT_LEVEL_UP, nullptr, -1, 0, 0);
        break;
    case cf::BATTLE_STATUS_AIM_AT_ONE:
        mActor->startEffect(cf::CCharEffect::SLOT_AIM_AT_ONE, nullptr, -1, 0, 0);
        break;
    }
}

// name-guess: when this actor holds the vision, its arts goes to the front of the
// action queue again; a plain attack without one.
inline void cf::CfObjectImplMove::resumeVisionMove() {
    cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
    if (vision == nullptr || mActor->mObjectId != vision->mActorId) {
        return;
    }
    cf::CAttackParam* arts = vision->getArts();
    cf::CAIActionSlot req;
    if (arts != nullptr) {
        u8 slot = arts->mIdx;
        req.entry.mType = cf::CAIActionEntry::AI_ACTION_OTHER_ATTACK_ARTS;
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
    mActor->pushActionFront(&req);
}

// A status effect ends: stops its effect, queues the action that was held back by it and
// starts the action that leads back.
void cf::CfObjectImplMove::onStatusEnd(const cf::CBattleStateEntry* entry) {
    CfObjectImplMove::stopStatusEffect(entry->mId);
    switch (entry->mId) {
    case 0xa:
        mActor->clearCasts();
        break;
    case cf::BATTLE_STATUS_SWAY:
        mActor->setActorSubStatus(cf::ACTOR_STATE_ORDER_NONE);
        // fallthrough
    case cf::BATTLE_STATUS_SLEEP:
    case cf::BATTLE_STATUS_ARTS_SEAL:
        mActor->clearCasts();
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT))
            break;
        resumeVisionMove();
        break;
    case cf::BATTLE_STATUS_DOWN: {
        if (mActor->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY))
            break;
        if (mActor->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK))
            break;
        if (mActor->isDead())
            break;
        cf::CfObjectMove& sub = *mActor;
        if ((sub.mKindFlags & cf::CfObject::KIND_PC) != 0) {
            if ((sub.mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) {
                sub.startAct(cf::ACTION_GET_UP, 0, -1, 1);
            }
        } else {
            sub.startAct(cf::ACTION_GET_UP, 0, -1, 1);
        }
        break;
    }
    case cf::BATTLE_STATUS_FAINT: {
        mActor->clearCasts();
        CfSoundMan::stopSound(CfSoundMan::RECORD_COMMON, 0x194, 0);
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT))
            break;
        resumeVisionMove();
        if (mActor->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN))
            break;
        if (mActor->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY))
            break;
        if (mActor->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK))
            break;
        if (mActor->isDead())
            break;
        cf::CfObjectMove& subF = *mActor;
        if ((subF.mKindFlags & cf::CfObject::KIND_PC) != 0)
            subF.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
        break;
    }
    case cf::BATTLE_STATUS_BARRIER:
        for (int i = 0; i < 8; i++) {
            mActor->getMoveAt(i)->mFlags[0].flags &= ~cf::CActorMove::RESULT_BARRIER;
        }
        break;
    case cf::BATTLE_STATUS_REFLECT:
        for (int i = 0; i < 8; i++) {
            mActor->getMoveAt(i)->mFlags[0].flags &= ~cf::CActorMove::RESULT_REFLECTED;
        }
    }
    // The vision may have to change, too. Of a group only the main status counts.
    if (entry->mGroup == 0 || (entry->mFlags & cf::CBattleStateEntry::FLAG_GROUP_MAIN) != 0) {
        updateVision(mActor, entry);
    }
}

// Stops the effect of a status unless the status is still active.
void cf::CfObjectImplMove::stopEndedStatusEffect(u32 id) {
    if (!mActor->isStatusActive(id)) {
        stopStatusEffect(id);
    }
}

void cf::CfObjectImplMove::stopStatusEffect(u32 id) {
    // Stops the effect of a status.
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }
    switch (id) {
    case cf::BATTLE_STATUS_SLEEP:
        mActor->stopEffect(cf::CCharEffect::SLOT_SLEEP);
        break;
    case cf::BATTLE_STATUS_BIND:
        mActor->stopEffect(cf::CCharEffect::SLOT_BIND);
        break;
    case cf::BATTLE_STATUS_ARTS_SEAL:
        mActor->stopEffect(cf::CCharEffect::SLOT_ARTS_SEAL);
        break;
    case cf::BATTLE_STATUS_SWAY:
        mActor->stopEffect(cf::CCharEffect::SLOT_SWAY);
        break;
    case cf::BATTLE_STATUS_ARTS_GUARD:
        if (!mActor->isStatusActive(cf::BATTLE_STATUS_ARTS_GUARD)) {
            mActor->stopEffect(cf::CCharEffect::SLOT_ARTS_GUARD);
        }
        break;
    case cf::BATTLE_STATUS_PIERCE_ARMOUR:
        mActor->stopEffect(cf::CCharEffect::SLOT_PIERCE_ARMOUR);
        break;
    case cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR:
        mActor->stopEffect(cf::CCharEffect::SLOT_PIERCE_ARMOUR);
        break;
    case cf::BATTLE_STATUS_EVADE:
        mActor->stopEffect(cf::CCharEffect::SLOT_EVADE);
        break;
    case cf::BATTLE_STATUS_FAINT:
        mActor->stopEffect(cf::CCharEffect::SLOT_FAINT);
        break;
    case cf::BATTLE_STATUS_LEVEL_UP:
        mActor->stopEffect(cf::CCharEffect::SLOT_LEVEL_UP);
        break;
    case cf::BATTLE_STATUS_AIM_AT_ONE:
        mActor->stopEffect(cf::CCharEffect::SLOT_AIM_AT_ONE);
        break;
    case cf::BATTLE_STATUS_ENEMY_REGENERATION:
    case cf::BATTLE_STATUS_ENEMY_EVASION:
    case 0x115:
    case cf::BATTLE_STATUS_EVADES_ALL:
        mActor->stopEffect(cf::CCharEffect::SLOT_ENEMY_AURA);
        break;
    }
}

// Looks after the battle target: drops it when it is gone or dead, and takes the nearest
// character of the party when there is none.
void cf::CfObjectImplMove::updateTarget() {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }
    if (0.0f == gmScene->getFrameDelta()) {
        return;
    }
    if (mActor->getTargetId() != 0) {
        cf::CfObjectActor* found = getObjectActor(
            findObjectById(mActor->getTargetId()));
        if (found == nullptr || found->isDead() ||
            found->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
            changeTarget(0);
            mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
        }
    } else if (mActor->getTargetId() == 0) {
        mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
    }
    if ((mActor->hasActorStatus(cf::ACTOR_STATE_BATTLE) || mActor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) &&
        (mActor->hasActorStatus(cf::ACTOR_STATE_TARGET_DEFEATED) ||
            mActor->hasActorStatus(cf::ACTOR_STATE_NO_TARGET))) {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
        ml::CVec3* pos = getPosVector();
        holder.get()->sortEntriesByDistance(pos);
        if (holder.get()->mObjList.mCount != 0) {
            changeTarget(holder.get()->findFirstUnmarkedId());
            cf::CfObjectActor* target =
                static_cast<cf::CfObjectActor*>(holder.get()->getObjectAt(0));
            mActor->addHate(target, 0.0f, 0.0f, 0.0f);
            if (!mActor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) {
                mActor->clearCurrentAction();
            }
        } else if (mActor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) {
            // Nobody left to attack.
            mActor->ring.queue.clear();
            mActor->clearCurrentAction();
            mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
        } else {
            mActor->setActorStatus(cf::ACTOR_STATE_LOST_TARGET);
            mActor->clearAttackTimer();
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                getObjectActor(holder.get()->getObjectAt(i));
            }
        }
    }
    if (mActor->hasActorStatus(cf::ACTOR_STATE_LOST_TARGET) && *mActor->getAttackTimer() > 0.0f) {
        mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
    }
}

void cf::CfObjectImplMove::updateTalkWindow() {}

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

// Contact with the ground and the water: keeps the ring on the surface while a player character
// stands in deep water, applies the damage of a fall and plays the splash of a jump into water.
void cf::CfObjectImplMove::updateGroundContact() {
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
            ((gmGameFlags & GAME_FLAG_REALTIME_EVENT) | (gmGameFlags & GAME_FLAG_EVENT_SEQUENCE)) == 0 && t > 0.6f) {
            t = evt->mWaterY;
            if (t - sub.getPosVector()->y < 2.0f) {
                ml::CVec3 pos = *getPosVector();
                ml::CMat34* mtx = getJointMtx(sMoveNeckJoint);
                if (mtx == nullptr) {
                    CScnItemModelNw4r* model = mMoveObject->mModel;
                    if (model != nullptr && model->mFlags.test(SCN_MODEL_MTX_READY)) {
                        mtx = model->mMoveNodeMtx;
                    }
                }
                if (mtx != nullptr) {
                    mtx->getTranslation(pos);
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
    if ((evt->mMoveFlags & cf::CActParamAnimGame::MOVE_LANDED_HARD) != 0) {
        if (!mActor->isDead()) {
            s16 rate = evt->mFallDamage;
            f32 drain = mActor->getMaxHp();
            drain = drain * rate / 100.0f;
            bool clamped = false;
            if ((mActor->mKindFlags & cf::CfObject::KIND_PC) != 0) {
                if ((gmGameFlags & GAME_FLAG_GAME_OVER) != 0) {
                    drain = 0.0f;
                } else {
                    if (mActor->isStatusActive(cf::BATTLE_STATUS_FALL_DAMAGE_CUT) &&
                        evt->mFallDamage < 100) {
                        drain *= 1.0f - mActor->findStatusEntry(cf::BATTLE_STATUS_FALL_DAMAGE_CUT)->mValue / 100.0f;
                    }
                    if (mActor !=
                        cf::CfGameManager::getLeader()) {
                        if (mActor->getHp() - 1.0f <= drain) {
                            drain = mActor->getHp() - 1.0f;
                        }
                    } else if (mActor->getHp() <= drain) {
                        clamped = true;
                        drain = mActor->getHp();
                        if (cf::CfGameManager::getAwardCount(AWARD_FALL_DEATH) == 0) {
                            cf::CfGameManager::setAwardCount(AWARD_FALL_DEATH, 1);
                            cf::CfGameManager::queueAward(AWARD_FALL_DEATH);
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
                if (mActor->isDead() || clamped) {
                    mActor->mActorFlags |= cf::CActorParam::ACTOR_FLAG_KILLED_BY_GROUND;
                    countEnemyFallDeath(mActor);
                }
            }
        } else if (evt->mFallDamage >= 100 &&
                   mActor ==
                       cf::CfGameManager::getLeader()) {
            mActor->mActorFlags |= cf::CActorParam::ACTOR_FLAG_KILLED_BY_GROUND;
            if (cf::CBattleManager::getInstance() != nullptr) {
                cf::CBattleManager::getInstance()->mPartyGauge.setClamped(0);
            }
        }
    }
    if (mSplashWait <= 0.0f && (evt->mMoveFlags & cf::CActParamAnimGame::MOVE_ENTERED_WATER) != 0 &&
        evt->mVelocity.y < -0.01f &&
        ((gmGameFlags & GAME_FLAG_REALTIME_EVENT) | (gmGameFlags & GAME_FLAG_EVENT_SEQUENCE)) == 0 &&
        evt->mFloorAttr != 8) {
        playSplash();
    }
    if (mSplashWait > 0.0f) {
        mSplashWait = mSplashWait - gmScene->getFrameDelta();
        if (mSplashWait < 0.0f) {
            mSplashWait = 0.0f;
        }
    }
    if ((mMoveObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) != 0 && sMoveImplEffectCooldown > 0) {
        sMoveImplEffectCooldown--;
    }
}

// The move of the actor hits its target.
void cf::CfObjectImplMove::onHit(CActParamAnim* src) {
    if (mActor != nullptr && src == mActor->mTarget[0]) {
        getController();
        cf::CBattleManager::getInstance()->hitTargets(mActor);
    }
}

void cf::CfObjectImplMove::onEffect(CActParamAnim* src, const ActParamEffectRec* rec) {
    if (src != mMoveObject->mTarget[0]) {
        return;
    }
    CScnItemModelNw4r* evt = mMoveObject->mModel;
    if (evt != nullptr && evt->getTransparency() > 0.9f) {
        return;
    }
    u8 mode = rec->mMode;
    u8 type7 = rec->mTypeFlags & 0x7f;
    cf::CfObjectEff* obj = nullptr;
    u8 isScaleLocked = (rec->mTypeFlags >> 7) & 1;
    if (mode == 0) {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(rec->mEffectId));
    } else if (mode == 2) {
        obj = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(rec->mEffectId, 0));
    } else if (mode == 1) {
        obj = mMoveObject->createEffect(rec->mEffectId);
    }
    if (obj == nullptr) {
        return;
    }
    if (rec->mMode == 0 && rec->mEffectId >= 0x65 && rec->mEffectId <= 0x66) {
        // The model's node wins over the object's own position.
        ml::CMat34* mtx = mMoveObject->getMoveNodeMatrix();
        ml::CVec3 pos = *mMoveObject->getPosVector();
        if (mtx != nullptr) {
            pos = mtx->getTranslation();
        }
        obj->setPos(&pos);
        return;
    }
    obj->setCaster(mMoveObject, nullptr);
    obj->setScaleLocked(isScaleLocked);
    if (mMoveObject->mModel != nullptr) {
        obj->setScale(&mMoveObject->mModel->mScale);
    }
    bool keep = type7 == 1 || type7 == 4 || type7 == 5 || type7 == 6 || type7 == 0x85 || type7 == 0x86;
    if (keep) {
        obj->setTargetObject(static_cast<cf::CfObjectModel*>(findObjectById(mActor->getMove()->mTargetId)));
    }
    if (type7 == 2 || type7 == 5 || type7 == 0x85) {
        if (getAttachModel(0) != nullptr) {
            obj->setCaster(nullptr, getAttachModel(0)->getEffectAct());
        }
    } else if (type7 == 3 || type7 == 6 || type7 == 0x86) {
        if (getAttachModel(1) != nullptr) {
            obj->setCaster(nullptr, getAttachModel(1)->getEffectAct());
        }
    }
    if (rec->mCount != 0 && obj != nullptr && obj->mSchedule != nullptr) {
        obj->mSchedule->setSkip((f32)rec->mCount, 1.0f);
    }
}

// Event of a running action: weapon effects, contact effects and requests to the actor.
// The mode of the record says which.
void cf::CfObjectImplMove::onRequest(CActParamAnim* src, const ActParamRequestRec* rec) {
    if (src != mMoveObject->mTarget[0]) {
        return;
    }
    switch (rec->mMode) {
    case ActParamRequestRec::REQUEST_FOOTSTEP:
    case ActParamRequestRec::REQUEST_LANDING:
        playFootContact(rec);
        break;
    case ActParamRequestRec::REQUEST_BODY_IMPACT:
        playBodyImpact(rec);
        break;
    case ActParamRequestRec::REQUEST_PLAYER_SOUND: {
        if (mMoveObject != cf::CfGameManager::getPlayer(0)) {
            return;
        }
        int snd = rec->getNumber(0xd0);
        if (sMoveImplEffectCooldown != 0) {
            return;
        }
        u32 handle = mMoveObject->mObjectId;
        CfSoundMan::playSoundAtObject(CfSoundMan::RECORD_COMMON, snd, handle, 1.0f - gmScene->getFadeColor()->a, 30.0f);
        break;
    }
    case ActParamRequestRec::REQUEST_WEAPON_EFFECT_START: {
        int digit = rec->getNumber(-1);
        if (getAttachModel(0) != nullptr && !mMoveObject->hasEffect(cf::CCharEffect::SLOT_WEAPON_A)) {
            mMoveObject->startEffect(cf::CCharEffect::SLOT_WEAPON_A, nullptr, digit, 0, 0);
        }
        if (getAttachModel(1) != nullptr && !mMoveObject->hasEffect(cf::CCharEffect::SLOT_WEAPON_B)) {
            mMoveObject->startEffect(cf::CCharEffect::SLOT_WEAPON_B, nullptr, digit, 0, 0);
        }
        break;
    }
    case ActParamRequestRec::REQUEST_WEAPON_EFFECT_STOP: {
        rec->getNumber(-1);
        if (getAttachModel(0) != nullptr) {
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_A);
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_A_2);
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_A_3);
        }
        if (getAttachModel(1) != nullptr) {
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_B);
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_B_2);
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_B_3);
        }
        if (mActor->mDataIndex == cf::CHARA_SHULK) {
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_MONADO_ARTS);
        }
        break;
    }
    case ActParamRequestRec::REQUEST_WEAPON_EFFECT_2_START: {
        int digit = rec->getNumber(-1);
        if (getAttachModel(0) != nullptr) {
            mMoveObject->startEffect(cf::CCharEffect::SLOT_WEAPON_A_2, nullptr, digit, 0, 0);
        }
        if (getAttachModel(1) != nullptr) {
            mMoveObject->startEffect(cf::CCharEffect::SLOT_WEAPON_B_2, nullptr, digit, 0, 0);
        }
        break;
    }
    case ActParamRequestRec::REQUEST_WEAPON_EFFECT_2_STOP: {
        rec->getNumber(-1);
        if (getAttachModel(0) != nullptr) {
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_A_2);
        }
        if (getAttachModel(1) != nullptr) {
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_B_2);
        }
        break;
    }
    case ActParamRequestRec::REQUEST_WEAPON_EFFECT_3_START: {
        int digit = rec->getNumber(-1);
        f32 val = rec->mValue;
        if (getAttachModel(0) != nullptr) {
            if (val != 0.0f) {
                mMoveObject->startEffect(cf::CCharEffect::SLOT_WEAPON_A_3, nullptr, digit, 0, 0);
            }
            if (val == 2.0f) {
                mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_A);
            }
        }
        if (getAttachModel(1) != nullptr) {
            if (val != 0.0f) {
                mMoveObject->startEffect(cf::CCharEffect::SLOT_WEAPON_B_3, nullptr, digit, 0, 0);
            }
            if (val == 2.0f) {
                mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_B);
            }
        }
        break;
    }
    case ActParamRequestRec::REQUEST_WEAPON_EFFECT_3_STOP: {
        f32 val = rec->mValue;
        if (getAttachModel(0) != nullptr) {
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_A_3);
            if (val == 2.0f) {
                mMoveObject->startEffect(cf::CCharEffect::SLOT_WEAPON_A, nullptr, -1, 0, 0);
            }
        }
        if (getAttachModel(1) != nullptr) {
            mMoveObject->stopEffect(cf::CCharEffect::SLOT_WEAPON_B_3);
            if (val == 2.0f) {
                mMoveObject->startEffect(cf::CCharEffect::SLOT_WEAPON_B, nullptr, -1, 0, 0);
            }
        }
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_DUEL: {
        cf::CfObjectModel* aid = static_cast<cf::CfObjectModel*>(findObjectById(mActor->getMove()->mTargetId));
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(cf::CCharEffect::SLOT_DUEL, aid, digit, 0, rec->mEffectFlags);
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_STATUS: {
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(cf::CCharEffect::SLOT_STATUS, nullptr, digit, 0, rec->mEffectFlags);
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_HIT_AND_EVADE_UP: {
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(cf::CCharEffect::SLOT_HIT_AND_EVADE_UP, nullptr, digit, 0, rec->mEffectFlags);
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_DUEL_DOUBLE_ATTACK: {
        cf::CfObjectModel* aid = static_cast<cf::CfObjectModel*>(findObjectById(mActor->getMove()->mTargetId));
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(cf::CCharEffect::SLOT_DUEL_DOUBLE_ATTACK, aid, digit, 0, rec->mEffectFlags);
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_STANCE: {
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(cf::CCharEffect::SLOT_STANCE, nullptr, digit, 0, rec->mEffectFlags);
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_STANCE_STOP:
        mMoveObject->killEffect(cf::CCharEffect::SLOT_STANCE);
        break;
    case ActParamRequestRec::REQUEST_EFFECT_STEAL_TP: {
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(cf::CCharEffect::SLOT_STEAL_TP, nullptr, digit, 0, rec->mEffectFlags);
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_REFLECT: {
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(cf::CCharEffect::SLOT_REFLECT, nullptr, digit, 0, rec->mEffectFlags);
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_ENEMY_AURA: {
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(cf::CCharEffect::SLOT_ENEMY_AURA, nullptr, digit, 0, rec->mEffectFlags);
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_MONADO_ARTS: {
        // Not while one member warns another of a vision.
        if (cf::CBattleManager::getInstance() != nullptr &&
            cf::CBattleManager::getInstance()->mVisionTell.mState != cf::CVisionTell::STATE_IDLE) {
            break;
        }
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(cf::CCharEffect::SLOT_MONADO_ARTS, nullptr, digit, 0, rec->mEffectFlags);
        break;
    }
    case ActParamRequestRec::REQUEST_EFFECT_2B: {
        int digit = rec->getNumber(-1);
        mMoveObject->startEffect(0x2b, nullptr, digit, 0, rec->mEffectFlags);
        break;
    }
    }
}


// Plays the sound of an action event: at a named bone, at the object, or as a sound of the
// object itself (mode 2). The volume follows the screen fade.
void cf::CfObjectImplMove::onSound(CActParamAnim* src, const ActParamSoundRec* rec) {
    cf::CfObjectMove* drv = mMoveObject;
    if (src != drv->mTarget[0]) {
        return;
    }
    if (sMoveImplEffectCooldown != 0) {
        return;
    }
    f32 range = rec->range;
    if (0.0f == range) {
        range = 30.0f;
    }
    ml::CMat34* bone = nullptr;
    if (rec->boneName[0] != '\0' && drv->mModel != nullptr) {
        bone = (ml::CMat34*)drv->mModel->getNodeMtx(rec->boneName);
    }
    if (rec->mode == 2) {
        mMoveObject->playSound(rec->soundId, rec->relayId, 0,
            0.01f * rec->volume * (1.0f - gmScene->getFadeColor()->a), range);
    } else if (rec->mode == 0 || rec->mode == 1) {
        u32 linked = rec->mode == 1 ? 1 : 0;
        if (bone != nullptr) {
            ml::CVec3 pos = bone->getTranslation();
            CfSoundMan::playSoundAt(linked, rec->soundId, &pos,
                0.01f * rec->volume * (1.0f - gmScene->getFadeColor()->a), range);
        } else {
            u32 handle = mMoveObject->mObjectId;
            CfSoundMan::playSoundAtObject(linked, rec->soundId, handle,
                0.01f * rec->volume * (1.0f - gmScene->getFadeColor()->a), range);
        }
    }
}

// Shakes the camera for an action event, less with the distance from the camera and not
// at all beyond the threshold.
void cf::CfObjectImplMove::onCamShake(CActParamAnim* src, ActParamCamShakeRec* rec) {
    if (mActor->mModel == nullptr) {
        return;
    }

    CScnItemCamera* pose = gmScene->findCamera(-1);

    f32 dist = ml::CVec3::difference(src->mPos, pose->mTransform.mPrevPos).length();

    f32 thresh = rec->mRange;
    if (0.0f == thresh) {
        thresh = 4.0f * mActor->mModel->mBound.mRadius;
    }
    if (dist > thresh) {
        return;
    }

    // Full shake next to the camera, none at the threshold.
    f32 scale = 1.0f;
    if (0.1f * thresh <= dist) {
        scale = 1.0f - (dist - 0.1f * thresh) / (0.9f * thresh);
    }

    CamShakeParams shake;
    memcpy(&shake, &rec->shake, sizeof(shake));
    shake.posWidth *= scale;
    shake.rotWidth *= scale;
    CfCamEventManager::startShake(&shake, 0);
}


void cf::CfObjectImplMove::onSetColi(CActParamAnim* src, u32 enabled) {
    if (src == mMoveObject->mTarget[0]) {
        mMoveObject->setColiEnabled(enabled);
    }
}

// name-guess: the status that the first move was started with ends with it.
inline void cf::CfObjectImplMove::endMoveStatus() {
    if (mActor->getMoveAt(0)->mArts != nullptr) {
        if (mActor->getMoveAt(0)->mArts->mStType != 0) {
            CActorMove* move = mActor->getMoveAt(0);
            stopEndedStatusEffect(move->mArts->mStType);
        }
    }
    if ((mActor->getMoveAt(0)->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) != 0) {
        if (mActor->getMoveIndex() == 0) {
            CActorMove* move = mActor->getMoveAt(0);
            CfObjectImplMove::stopStatusEffect(move->mArts->mStType);
        }
    }
}

// The action of the actor has changed to `kind`: ends the move that ran before, reports
// the new state and starts the same action on the linked partner.
void cf::CfObjectImplMove::onTransition(CActParamAnim* src, u32 kind, const CActParamRec*, u32 prevKind, u32 actionNo) {
    cf::CfObjectActor* other;
    if (src != mMoveObject->mTarget[0]) {
        return;
    }
    if (mMoveObject->checkObjState(cf::ACTOR_STATE_TURNS) != 0 && kind != cf::ACTION_TURN) {
        mMoveObject->clearObjState(cf::ACTOR_STATE_TURNS);
        if (mMoveObject->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0) {
            mMoveObject->clearObjFlags(cf::ACTOR_WANTS_TALK);
            mMoveObject->setObjState(cf::ACTOR_STATE_TALK);
        }
    }
    if (kind == cf::ACTION_TURN) {
        mMoveObject->setObjState(cf::ACTOR_STATE_TURNS);
        mMoveObject->clearObjFlags(cf::ACTOR_WANTS_TURN);
    }
    if (mActor == nullptr) {
        return;
    }
    if (prevKind == cf::ACTION_ATTACK) {
        endMoveStatus();
        mActor->setActSpeedScale(1.0f);
        if (kind != cf::ACTION_ATTACK && kind != cf::ACTION_CAST) {
            if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
                if (kind == cf::ACTION_REPELLED) {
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
            if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
                mActor->resetMoveIndex();
            }
        }
    }
    if (kind == cf::ACTION_BREAK_OFF) {
        if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
            if (cf::CBattleManager::getInstance()->getActiveVision() == nullptr ||
                (cf::CBattleManager::getInstance()->getActiveVision()->mFlags & cf::CVisionSub::VISION_CARRIED_OUT) == 0) {
                mActor->clearAllMoves();
            }
        }
    }
    switch (kind) {
    case cf::ACTION_BREAK_OFF:
        // Ends the vision this actor holds, then goes on as for ACTION_IDLE.
        mActor->killEffect(cf::CCharEffect::SLOT_CAST);
        if (cf::CBattleManager::getInstance()->getActiveVision() != nullptr) {
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
            if (vision->isOwner(mActor->mObjectId) &&
                !mActor->isStatusActive(cf::BATTLE_STATUS_FAINT) &&
                !mActor->isStatusActive(cf::BATTLE_STATUS_SLEEP) &&
                !mActor->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL) &&
                !mActor->isStatusActive(cf::BATTLE_STATUS_SWAY) &&
                (cf::CBattleManager::getInstance()->getActiveVision()->mFlags & cf::CVisionSub::VISION_CARRIED_OUT) == 0) {
                cf::CBattleManager::getInstance()->getActiveVision()->reset();
            }
        }
        // fall through
    case cf::ACTION_IDLE: {
        cf::CfObjectActor* actor = mActor;
        if (actor->getMoveState() >= CActParamAnim::MOVE_STATE_BATTLE && actor->getMoveState() <= 0xf) {
            if (actor->getMoveState() == 0xf && 0x9c5 <= actor->mDataIndex && actor->mDataIndex <= 0x9c7) {
                actor->setActorStatus(cf::ACTOR_STATE_CAST);
                break;
            }
            if (!cf::CBattleManager::getInstance()->isBattleMember(actor)) {
                cf::CfObjectActor* member = mActor;
                if ((member->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE) == 0 &&
                    !member->hasActorStatus(cf::ACTOR_STATE_REVIVE) &&
                    !mActor->hasActorStatus(cf::ACTOR_STATE_BATTLE_END) &&
                    mActor->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END) == 0) {
                    cf::CBattleManager::getInstance()->registerBattleActor(mActor);
                }
            }
            mActor->clearObjFlags(cf::ACTOR_WANTS_BATTLE_START);
            mActor->setActorStatus(cf::ACTOR_STATE_BATTLE);
        } else if (actor->getMoveState() == CActParamAnim::MOVE_STATE_DOWN) {
            actor->setActorStatus(cf::ACTOR_STATE_DOWN);
        } else if (actor->getMoveState() == CActParamAnim::MOVE_STATE_FAINT) {
            actor->setActorStatus(cf::ACTOR_STATE_FAINT);
        } else if (actor->getMoveState() == 1) {
            actor->setActorStatus(0x11);
        } else if (actor->getMoveState() == CActParamAnim::MOVE_STATE_CAST) {
            actor->setActorStatus(cf::ACTOR_STATE_CAST);
        } else if (!actor->hasActorStatus(cf::ACTOR_STATE_TALK) && !mActor->hasActorStatus(2)) {
            mActor->clearObjFlags(cf::ACTOR_WANTS_BATTLE_END);
            mActor->setActorStatus(cf::ACTOR_STATE_IDLE);
        }
        break;
    }
    case cf::ACTION_BATTLE_START:
        mActor->setActorStatus(cf::ACTOR_STATE_BATTLE_START);
        mActor->clearObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        mActor->clearObjFlags(cf::ACTOR_WANTS_BATTLE_END);
        mActor->setObjFlags(cf::ACTOR_WANTS_TURN);
        cf::CBattleManager::getInstance()->registerBattleActor(mActor);
        break;
    case cf::ACTION_COMMAND:
        mActor->setActorStatus(cf::ACTOR_STATE_COMMAND);
        break;
    case cf::ACTION_BATTLE_END:
        // Drop effects, actions and target and leave the battle.
        mActor->killEffect(cf::CCharEffect::SLOT_CAST);
        mActor->killEffect(2);
        mActor->setActorStatus(cf::ACTOR_STATE_BATTLE_END);
        mActor->clearObjFlags(cf::ACTOR_WANTS_BATTLE_END);
        mActor->clearObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        mActor->ring.queue.clear();
        changeTarget(0);
        cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
        CCharVoiceMan::enqueueEscapeVoice(mActor);
        break;
    case cf::ACTION_CAST:
        mActor->setActorStatus(cf::ACTOR_STATE_CAST);
        mActor->startEffect(cf::CCharEffect::SLOT_CAST, nullptr, -1, 0, 0);
        break;
    case cf::ACTION_FALL_DOWN:
        mActor->resetObjFlags();
        mActor->killEffect(cf::CCharEffect::SLOT_CAST);
        mActor->killEffect(2);
        mActor->setActorStatus(cf::ACTOR_STATE_FALL_DOWN);
        break;
    case cf::ACTION_FAINT:
        mActor->resetObjFlags();
        mActor->setActorStatus(cf::ACTOR_STATE_FAINT);
        break;
    case cf::ACTION_GET_UP:
        mActor->setActorStatus(cf::ACTOR_STATE_GET_UP);
        break;
    case cf::ACTION_KNOCK_BACK:
        mActor->resetObjFlags();
        if ((mActor->mKindFlags & cf::CfObject::KIND_PC) == 0 ||
            (mActor->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) {
            mActor->mTarget[0]->setMoveState(CActParamAnim::MOVE_STATE_BATTLE);
            mActor->setActorStatus(cf::ACTOR_STATE_KNOCK_BACK);
        }
        mActor->clearStatusId(cf::BATTLE_STATUS_DOWN);
        mActor->clearStatusId(cf::BATTLE_STATUS_RECAST_STANCE);
        mActor->clearStatusId(cf::BATTLE_STATUS_REGENERATION_STANCE);
        mActor->clearStatusId(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS);
        break;
    case cf::ACTION_BLOWN_AWAY:
        mActor->resetObjFlags();
        if ((mActor->mKindFlags & cf::CfObject::KIND_PC) == 0 ||
            (mActor->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) {
            mActor->mTarget[0]->setMoveState(CActParamAnim::MOVE_STATE_BATTLE);
            mActor->setActorStatus(cf::ACTOR_STATE_BLOWN_AWAY);
        }
        mActor->clearStatusId(cf::BATTLE_STATUS_DOWN);
        mActor->clearStatusId(cf::BATTLE_STATUS_FAINT);
        mActor->clearStatusId(cf::BATTLE_STATUS_RECAST_STANCE);
        mActor->clearStatusId(cf::BATTLE_STATUS_REGENERATION_STANCE);
        mActor->clearStatusId(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS);
        break;
    case cf::ACTION_DEFEATED:
        mActor->mTarget[0]->setMoveState(CActParamAnim::MOVE_STATE_BATTLE);
        mActor->killEffect(cf::CCharEffect::SLOT_CAST);
        mActor->killEffect(cf::CCharEffect::SLOT_FAINT);
        mActor->killEffect(2);
        mActor->resetObjFlags();
        mActor->ring.queue.clear();
        mActor->setActorStatus(cf::ACTOR_STATE_DEFEATED);
        mActor->mOrderTargetId = 0;
        mActor->ring.mFlags &= ~cf::CAIActionRing::RING_ORDER_GIVEN;
        break;
    case cf::ACTION_REVIVE:
        mActor->mObjectState->clearObjState(cf::ACTOR_STATE_DEFEAT_HANDLED);
        mActor->mObjectState->clearObjState(cf::ACTOR_STATE_HP_GONE);
        mActor->setActorStatus(cf::ACTOR_STATE_REVIVE);
        break;
    case cf::ACTION_ATTACK: {
        // The action speed follows the attack speed bonus percent.
        mActor->killEffect(cf::CCharEffect::SLOT_CAST);
        cf::CBattleManager::getInstance()->startMove(mActor, actionNo);
        if ((s32)mActor->getMove()->mActionNo >= 0x10) {
            mActor->setActorStatus(cf::ACTOR_STATE_ARTS);
        } else if ((s32)mActor->getMove()->mActionNo >= 7) {
            mActor->setActorStatus(cf::ACTOR_STATE_TALENT_ARTS);
        } else {
            mActor->setActorStatus(cf::ACTOR_STATE_ATTACK);
        }
        if (mActor->hasActorStatus(cf::ACTOR_STATE_ATTACK)) {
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
    case cf::ACTION_HURT:
        if (mActor->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) {
            mActor->setActorStatus(cf::ACTOR_STATE_HURT_OUT_OF_BATTLE);
            mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        } else if (mActor->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN)) {
            mActor->setActorStatus(cf::ACTOR_STATE_HURT_DOWN);
        } else {
            mActor->setActorStatus(cf::ACTOR_STATE_HURT);
        }
        break;
    case cf::ACTION_DODGE:
        if (mActor->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) {
            mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        }
        mActor->setActorStatus(cf::ACTOR_STATE_DODGE);
        break;
    case cf::ACTION_GUARD:
        if (mActor->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) {
            mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        }
        mActor->setActorStatus(cf::ACTOR_STATE_GUARD);
        break;
    case cf::ACTION_REPELLED:
        if (mActor->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) {
            mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        }
        mActor->setActorStatus(cf::ACTOR_STATE_REPELLED);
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

// Enters the party into the hate list and takes the nearest of them as target.
void cf::CfObjectImplMove::onJoinBattle() {
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_TARGET_DEFEATED);
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_NO_TARGET);
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
    ml::CVec3* pos = getPosVector();
    holder.get()->sortEntriesByDistance(pos);
    if (holder.get()->mObjList.mCount != 0) {
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* entry =
                getObjectActor(holder.get()->getObjectAt(i));
            mActor->addHate(entry, 0.0f, 0.0f,
                0.0f);
        }
    }
    changeTarget(holder.get()->findFirstUnmarkedId());
    findTarget();
}

// Ends the running move and clears target, order and waiting actions.
void cf::CfObjectImplMove::onLeaveBattle() {
    endMoveStatus();
    mActor->clearStatusId(cf::BATTLE_STATUS_FAINT);
    mActor->clearEntriesByMask(cf::CBattleStateEntry::FLAG_UNTIL_RESET);
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_TARGET_DEFEATED);
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_NO_TARGET);
    mActor->setTargetId(0);
    mActor->setActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET);
    mActor->setActorStatus(cf::ACTOR_STATE_NOT_HIT_YET);
    mActor->mOrderTargetId = 0;
    mActor->ring.mFlags &= ~cf::CAIActionRing::RING_ORDER_GIVEN;
    cf::CAIAction& mst = *mActor;
    mst.mRequestedSet = 1;
    mst.ring.mSet = 1;
    mst.clearCurrentAction();
    mActor->ring.queue.clear();
    mActor->clearAllMoves();
}

void cf::CfObjectImplMove::findTarget() {
    getObjectActor(findObjectById(
        mActor->getTargetId()));
}

// Changes the battle target to object `id`; 0 for none.
void cf::CfObjectImplMove::changeTarget(u32 id) {
    cf::CfObjectActor* actor = mActor;
    if (actor->hasActorStatus(cf::ACTOR_STATE_ARTS)) {
        return;
    }
    actor = mActor;
    if (actor->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS)) {
        return;
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }
    u32 bound = mActor->getTargetId();
    if (bound == id) {
        return;
    }
    CCharVoiceMan::enqueueTargetChangeVoice(mActor, mActor->getTargetId(), id);
    mActor->setTargetId(id);
    if (id != 0) {
        mActor->setObjFlags(cf::ACTOR_WANTS_TURN);
    }
    onTargetChanged(id);
}

// When this actor holds the vision, its moves aim at the current target.
void cf::CfObjectImplMove::onTargetChanged(u32) {
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_TARGET_DEFEATED);
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_NO_TARGET);
    if (findObjectById(mActor->getTargetId()) == nullptr) {
        return;
    }
    cf::CVisionSub* bmRes = cf::CBattleManager::getInstance()->getActiveVision();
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
        item->mTargetId = mActor->getTargetId();
    }
}

// Sets the object this belongs to, and the actor when the object is one.
void cf::CfObjectImplMove::setObject(CfObject* obj) {
    mObject = obj;
    cf::CfObjectMove* src = getMoveObject(obj);
    mMoveObject = src;
    if (src->isActor()) {
        mActor = static_cast<cf::CfObjectActor*>(obj);
    } else {
        mActor = nullptr;
    }
}

// Sets FLAG_HIDE_WHEN_CULLED and tells the model.
inline void cf::CfObjectImplMove::setHideWhenCulled(bool hide) {
    setFlags(cf::CfObjectImpl::FLAG_HIDE_WHEN_CULLED, hide);
    if (mMoveObject->mModel == nullptr) {
        return;
    }
    if (hasAnyFlags(cf::CfObjectImpl::FLAG_ALWAYS_HIDE_WHEN_CULLED)) {
        mMoveObject->mModel->setHideWhenCulled(1);
    } else {
        u32 state = hasAnyFlags(cf::CfObjectImpl::FLAG_HIDE_WHEN_CULLED);
        mMoveObject->mModel->setHideWhenCulled(state);
    }
}

// Enemies start with FLAG_HIDE_WHEN_CULLED set, unless GAME_FLAG_EVENT_STARTED is on.
void cf::CfObjectImplMove::onModelReady() {
    if ((mMoveObject->mKindFlags & cf::CfObject::KIND_ENE) != 0 && (gmGameFlags & GAME_FLAG_EVENT_STARTED) == 0) {
        setHideWhenCulled(true);
    } else {
        setHideWhenCulled(false);
    }
}

// setHideWhenCulled for the other classes. name-guess
void cf::CfObjectImplMove::applyHideWhenCulled(bool hide) {
    setHideWhenCulled(hide);
}

void cf::CfObjectImplMove::execCallback(CScnItemModelNw4r* model) {
    if (mActor == nullptr)
        return;
    if (mActor->mModelData == nullptr)
        return;
    getCharEffect()->vfunc14();
}

// Splash of a character that drops into water: effect and sound at the surface, stronger
// for a fast fall into deep water.
void cf::CfObjectImplMove::playSplash() {
    if (mMoveObject->mModel == nullptr) {
        return;
    }
    ml::CMat34* mtx = getJointMtx(sMoveNeckJoint);
    if (mtx == nullptr) {
        CScnItemModelNw4r* fb = mMoveObject->mModel;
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

    cf::CActParamAnimGame* anim = mMoveObject->mTarget[0];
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
    } else if ((mMoveObject->mLoadFlags & cf::CfObject::LOAD_BATTLE_MOTION) != 0) {
        sMoveImplEffectCooldown = 0x3c;
    }
    cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(effectId));
    eff->setPos(&vec);
    ml::CCol4 color;
    mMoveObject->getAmbientColor(color);
    eff->setColor(&color);
    if (!silent) {
        CfSoundMan::playSoundAt(CfSoundMan::RECORD_COMMON, sndId, &vec, 1.0f - gmScene->getFadeColor()->a, 30.0f);
    }
    mSplashWait = 14.0f;
}

// name-guess: contact sound at the actor, faded with the screen; silent while a
// splash is still sounding.
inline void cf::CfObjectImplMove::playContactSound(int sndId) {
    if (sMoveImplEffectCooldown != 0) {
        return;
    }
    u32 handle = mMoveObject->mObjectId;
    CfSoundMan::playSoundAtObject(CfSoundMan::RECORD_COMMON, sndId, handle, 0.3f * (1.0f - gmScene->getFadeColor()->a), 30.0f);
}

// Matrix of the node that the request names, or of the model itself.
static inline ml::CMat34* getContactMatrix(cf::CfObjectMove* object, const ActParamRequestRec* rec) { // name-guess
    if (rec->mName[0] == '\0') {
        return &object->mModel->getTransform()->mLocalMat;
    }
    return object->findNodeMatrix(rec->mName);
}

// Footstep contact: finds the ground under the contact point, then plays the
// effect and sound that go with the ground attribute (mFloorAttr of the
// object's animation). Above water the splash takes over.
void cf::CfObjectImplMove::playFootContact(const ActParamRequestRec* rec) {
    cf::CfObjectMove* object = mMoveObject;
    if (object->mModel == nullptr) {
        return;
    }
    if (object->mTarget[0] == nullptr) {
        return;
    }
    if (!object->mTarget[0]->mFlags.test(CActParamAnim::ANIM_ON_GROUND)) {
        return;
    }

    // The contact point is local to the named node, or to the model itself.
    ml::CMat34* mtx = getContactMatrix(object, rec);
    if (mtx == nullptr) {
        return;
    }
    ml::CVec3 pos;
    PSMTXMultVec(mtx->mtx, &rec->mPos, pos);

    if (probeVertical(pos + ml::CVec3(0.0f, 0.3f, 0.0f), 0, 0, 0, -1.0f, 0.0f) == 0) {
        return;
    }
    ScnColi_CopyHitPos(&pos, 0);
    ml::CVec3 normal;
    ScnColi_CopyHitNormal(&normal, 0);

    if (mMoveObject->mTarget[0]->mWaterDepth > 0.0f) {
        // In water.
        if (mMoveObject->mTarget[0]->mFloorAttr == 8) {
            return;
        }
        if (rec->mMode == ActParamRequestRec::REQUEST_LANDING && mMoveObject->mTarget[0]->mWaterDepth >= 0.1f) {
            playSplash();
            return;
        }
        if (!(mMoveObject->mTarget[0]->mWaterDepth <= 0.6f)) {
            return;
        }
        f32 waterY = mMoveObject->mTarget[0]->mWaterY;
        pos.y = 0.01f + waterY;
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(0x15));
        eff->setPos(&pos);
        ml::CCol4 color;
        mMoveObject->getAmbientColor(color);
        eff->setColor(&color);
        playContactSound(0xce);
        return;
    }

    // Effect and sound by ground attribute; -1 = none.
    int effId = -1;
    int sndId = -1;
    s32 attr = mMoveObject->mTarget[0]->mFloorAttr;
    if (rec->mMode == ActParamRequestRec::REQUEST_FOOTSTEP) {
        sndId = attr + 0xc9;
        if (attr == 4) {
            effId = 0x17;
        } else if (attr == 5) {
            sndId = 0xcf;
            effId = 0x18;
            if ((mMoveObject->mKindFlags & cf::CfObject::KIND_PC) != 0 && mMoveObject->mDataIndex == cf::CHARA_RIKI) {
                effId = 0x1a;
            }
        } else if (attr == 6) {
            effId = 0x19;
            sndId = 0xd1;
        } else if (attr == 7) {
            sndId = 0xd2;
        }
    } else if (rec->mMode == ActParamRequestRec::REQUEST_LANDING) {
        sndId = attr + 0xd3;
        if (attr >= 0 && attr <= 3) {
            effId = 0x2b;
        } else if (attr == 4) {
            effId = 0x29;
        } else if (attr == 5) {
            effId = 0x32;
            sndId = 0xda;
        }
        if (mMoveObject->mTarget[0]->mFallSpeed < -6.0f) {
            effId += 1;
        }
        if (attr == 6) {
            effId = 0x19;
            sndId = 0xdb;
        } else if (attr == 7) {
            sndId = 0xd3;
        }
    }

    if (effId >= 0 && attr != 1 && attr != 2 &&
        (mMoveObject->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_ON_VOLUME) == 0) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(effId));
        pos.y += 0.05f;
        if (attr == 5) {
            pos.y += 0.04f;
        }
        eff->setPos(&pos);

        // Turn to the heading of the object, then tilt onto the ground.
        ml::CQuat heading;
        heading.setAxisAngle(ml::CVec3::unitY, mMoveObject->mTarget[0]->mRotY);
        ml::CQuat quat;
        quat.setFromTo(ml::CVec3::unitY, normal);
        quat *= heading;
        ml::CVec3 rot;
        quat.getRotXYZ(&rot);
        eff->setRot(&rot);
        ml::CCol4 color;
        mMoveObject->getAmbientColor(color);
        eff->setColor(&color);
    }

    if (sndId >= 0) {
        playContactSound(sndId);
    }
}

// A large body hits the ground: same ground search as playFootContact with a
// longer ray; the sound (and the effect size of enemies) follows the model's
// bounding radius.
void cf::CfObjectImplMove::playBodyImpact(const ActParamRequestRec* rec) {
    cf::CfObjectMove* object = mMoveObject;
    if (object->mModel == nullptr) {
        return;
    }
    if (object->mTarget[0] == nullptr) {
        return;
    }
    if (!object->mTarget[0]->mFlags.test(CActParamAnim::ANIM_ON_GROUND)) {
        return;
    }

    ml::CMat34* mtx = getContactMatrix(object, rec);
    if (mtx == nullptr) {
        return;
    }
    ml::CVec3 pos;
    PSMTXMultVec(mtx->mtx, &rec->mPos, pos);

    if (probeVertical(pos + ml::CVec3(0.0f, 0.3f, 0.0f), 0, 0, 0, -3.0f, 0.0f) == 0) {
        return;
    }
    ScnColi_CopyHitPos(&pos, 0);
    ml::CVec3 normal;
    ScnColi_CopyHitNormal(&normal, 0);

    f32 radius = mMoveObject->mModel->mBound.mRadius;
    if (mMoveObject->mTarget[0]->mWaterDepth > 0.0f) {
        // In water.
        if (!(mMoveObject->mTarget[0]->mWaterDepth <= 0.6f)) {
            return;
        }
        f32 waterY = mMoveObject->mTarget[0]->mWaterY;
        pos.y = 0.01f + waterY;
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(0x2d));
        eff->setPos(&pos);
        ml::CCol4 color;
        mMoveObject->getAmbientColor(color);
        eff->setColor(&color);
        if ((mMoveObject->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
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

    s32 attr = mMoveObject->mTarget[0]->getGroundAttr();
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
    if (effId >= 0 && attr != 1 && (mMoveObject->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_ON_VOLUME) == 0) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(effId));
        pos.y += 0.05f;
        if (attr == 5) {
            pos.y += 0.04f;
        }
        eff->setPos(&pos);

        ml::CQuat heading;
        heading.setAxisAngle(ml::CVec3::unitY, mMoveObject->mTarget[0]->mRotY);
        ml::CQuat quat;
        quat.setFromTo(ml::CVec3::unitY, normal);
        quat *= heading;
        ml::CVec3 rot;
        quat.getRotXYZ(&rot);
        eff->setRot(&rot);
        ml::CCol4 color;
        mMoveObject->getAmbientColor(color);
        eff->setColor(&color);
        if ((mMoveObject->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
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
        eff->mListener = nullptr;
        mLinkEff = nullptr;
    }
}

// cf::CfObjectImplEne: enemy move impl (CfObjectImplMove + private CScheduleChild).

#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cfsys/CfObjectImplEne.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"  // findPartyInfoOf
#include "kyoshin/cf/CfPopManager.hpp"  // cf::CfPartyInfo (real owner)
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::testGameFlags (static member)
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/CfEnumListHolder.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CFlagBuffer.hpp"

// name-guess: part of the file name of an enemy that is treated differently.
const char* sEneTokenName = "en0153";

// Runs the base initFields, binds the char effect and the voice to the driver,
// and sets FLAG_OWN_MOUTH_SCALE when the driver's resource token names the
// token-name model.
void cf::CfObjectImplEne::initFields() {
    CfObjectImplMove::initFields();
    getCharEffect()->init(mDriver, mActor);
    mVoice.attachOwner(mDriver);

    if (mDriver != nullptr) {
        ml::FixStr<64> buf(true);
        if (formatToken(buf, mDriver->mResToken, 0, 0) != 0) {
            if (strstr(buf.mString, sEneTokenName) != nullptr) {
                setObjectFlags(cf::CfObjectImpl::FLAG_OWN_MOUTH_SCALE, true);
            }
        }
    }
}

cf::CCharEffect* cf::CfObjectImplEne::getCharEffect() { return &mEffect; }

// Also ends the arrow effect.
void cf::CfObjectImplEne::resetFull() {
    if (mArrowEffect != nullptr) {
        mArrowEffect->Retire();
        mArrowEffect = nullptr;
    }
    CfObjectImplMove::resetFull();
}

// Every frame: runs the AI and the arrow over the enemy. It shows only while the enemy can fight and no scene hides it.
void cf::CfObjectImplEne::updateState() {
    CfObjectImplMove::updateState();
    if (mDriver == nullptr) return;

    cf::CfObjectActor* battleObj;
    bool syncOk = false;
    int subOk = 0;
    int stateOk = 0;
    int actorOk = 0;
    cf::CfObjectEne* ene = getObjectEne(mDriver);
    if ((ene->mSpawnFlags & cf::CfObjectEne::SPAWN_APPEARS) == 0) {
        battleObj = mActor;
        if (battleObj->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0) actorOk = 1;
    }
    if (actorOk != 0) {
        if (mActor->isDead() == 0) stateOk = 1;
    }
    if (stateOk != 0) {
        if (mActor->getTargetId() == 0) subOk = 1;
    }
    if (subOk != 0) {
        if (!(mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE)) syncOk = true;
    }

    applyHideWhenCulled(syncOk);
    if (syncOk != 0 || mDriver->mTarget[0] == nullptr) {
        if (mArrowEffect != nullptr) {
            mArrowEffect->Retire();
            mArrowEffect = nullptr;
        }
    }
    if (mDriver->mTarget[0] != nullptr) {
        mDriver->mTarget[0]->mSwimDepthOverride = mActor->getChestHeight();
    }
    getCharEffect()->update();
    mVoice.updatePosition();
    if (mDriver->mModelData != nullptr) {
        if (hasAnyFlags(cf::CfObjectImpl::FLAG_OWN_MOUTH_SCALE)) {
            mDriver->mModel->setMouthScale(0.02f);
        }
    }
    syncTargetArrow(1);
}

// Reacts to a change of the battle state: death, falling, waking up and the end of the battle.
void cf::CfObjectImplEne::onBattleChange() {
    CfObjectImplMove::onBattleChange();

    bool killed = false;
    bool hasTarget = !(mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) && mActor->mTarget[0] != nullptr;
    if (hasTarget && (mActor->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_FATAL)) {
        killed = true;
    }
    if (killed) {
        mActor->setHp(0.0f);
    }
    if (mActor->getMaxHp() == 0.0f) return;

    if (mActor->hasActorStatus(cf::ACTOR_STATE_GONE)) {
        if (*mActor->getAttackTimer() > 0.0f) {
            mActor->fadeOut(20.0f);
        }
        f32 progress = mActor->getTransparency();
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0 && progress == 1.0f &&
            mActor->hasEffect(2) == 0) {
            mActor->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
        }
    } else if (mActor->hasActorStatus(cf::ACTOR_STATE_DEFEATED)) {
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) return;

        if (*mActor->getAttackTimer() > 1.0f && !mActor->hasActorStatus(cf::ACTOR_STATE_ITEM_GIVEN)) {
            if (mActor->getDropVlb() != 0) {
                CUIWindowManager::createGetItemMulti(mActor->getDropVlb(), 0, 0, 0, 0, 1, 0, 1, 0);
            }
            mActor->setActorStatus(cf::ACTOR_STATE_ITEM_GIVEN);
        }
        if (*mActor->getAttackTimer() > 0.0f && !mActor->hasActorStatus(cf::ACTOR_STATE_DEFEAT_COUNTED)) {
            CFlagBuffer::updateRecord(QUEST_GOAL_DEFEAT, mActor->mDataIndex, 0);
            mActor->setActorStatus(cf::ACTOR_STATE_DEFEAT_COUNTED);
        }

        if (mActor->checkObjFlags(cf::ACTOR_DEFEAT_SHOWN) == 0) {
            if (mActor->mTarget[0] != nullptr && mActor->mTarget[0]->hasReachedEnd(0) != 0) {
                mActor->clearAttackTimer();
                mActor->setObjFlags(cf::ACTOR_DEFEAT_SHOWN);
                if (!mActor->hasActorStatus(cf::ACTOR_STATE_ITEM_GIVEN)) {
                    if (mActor->getDropVlb() != 0) {
                        CUIWindowManager::createGetItemMulti(mActor->getDropVlb(), 0, 0, 0, 0, 1, 0, 1, 0);
                    }
                    mActor->setActorStatus(cf::ACTOR_STATE_ITEM_GIVEN);
                }
            }
        } else {
            // Waiting: interrupt the current command when the timer is up.
            f32 timer = *mActor->getAttackTimer();
            if ((int)mActor->getFamily() == cf::CActorParam::FAMILY_ARMOURED || (int)mActor->getFamily() == cf::CActorParam::FAMILY_FULLY_ARMOURED) {
                if (timer > 0.0f) mActor->setActorStatus(cf::ACTOR_STATE_GONE);
            } else {
                if (timer > 0.0f) mActor->setActorStatus(cf::ACTOR_STATE_GONE);
            }
        }
    } else if (mActor->getHp() <= 0.0f && !mActor->hasActorStatus(cf::ACTOR_STATE_DEFEATED) &&
               !mActor->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY) && !mActor->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK)) {
        // Out of HP and not dying yet.
        if (mActor->hasActorStatus(cf::ACTOR_STATE_HP_GONE)) {
            mActor->startAct(cf::ACTION_DEFEATED, 0, -1, 1);
            if (mActor->mTarget[0] == nullptr) mActor->setActorStatus(cf::ACTOR_STATE_DEFEATED);
        } else {
            mActor->setActorStatus(cf::ACTOR_STATE_HP_GONE);
            mActor->startAct(cf::ACTION_DEFEATED, 0, -1, 1);
            if (mActor->mTarget[0] == nullptr) mActor->setActorStatus(cf::ACTOR_STATE_DEFEATED);

            // An enemy shown in a vision stays registered.
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
            if (!(cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0 && vision != nullptr &&
                  (vision->mTargetId == mActor->mObjectId || vision->mActorId == mActor->mObjectId))) {
                mActor->setColiEnabled(0);
                scanTimelineCount();
                cf::CBattleManager::getInstance()->countDefeat(mActor->mDataIndex);
                cf::CBattleManager::getInstance()->spreadChainArtsHits(mActor, nullptr, nullptr);
                cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
                CfPopManager::defeatEnemy(static_cast<cf::CfObjectEne*>(mActor), killed,
                                              ((mActor->mActorFlags >> 26) & 1) ^ 1);
            }

            // Enemy 0x968 takes every other enemy down with it.
            if (mActor->mDataIndex == 0x968) {
                CfEnumListHolder holder;
                holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, 0);
                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* obj = getObjectActor(holder.get()->getObjectAt(i));
                    if (obj != nullptr) {
                        obj->setHp(0.0f);
                    }
                }
            }
        }
    }
}

void cf::CfObjectImplEne::execCallback(CScnItemModelNw4r* model) { syncTargetArrow(0); }

// The sound 0x1BB plays during action 0x11 and ends with the next movement.
void cf::CfObjectImplEne::driveTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 chainId, u32 extra) {
    if (src != mActor->mTarget[0]) return;
    CfObjectImplMove::driveTransition(src, kind, rec, chainId, extra);
    switch (kind) {
    case cf::ACTION_BATTLE_END:
    case cf::ACTION_FALL_DOWN:
    case cf::ACTION_DEFEATED:
    case cf::ACTION_BREAK_OFF:
    case cf::ACTION_ATTACK:
        CfSoundMan::stopSlotByMode(0, 0x1bb, 0);
        break;
    case cf::ACTION_CAST:
        cf::CfSoundMan::playActorSound(0, 0x1bb, 0, 0, 1.0f);
        break;
    }
}

void cf::CfObjectImplEne::sweepReposition() { CfObjectImplMove::sweepReposition(); }

void cf::CfObjectImplEne::syncBattleRoster(u32 id) { CfObjectImplMove::syncBattleRoster(id); }

// Lets the other members of the enemy's group join the battle; returns how many did.
int cf::CfObjectImplEne::scanTimelineCount() {
    cf::CfObjectEne* obj = getObjectEne(mActor);

    cf::CfPartyInfo* actor = findPartyInfoOf(obj);
    int count = 0;
    if (actor != nullptr && (actor->mFlags & cf::CfPartyInfo::FLAG_USED) != 0) {
        BOOL v = mActor->getTargetId();
        cf::CfObjectActor* src = getObjectActor(findObjectById((int)v));
        for (int i = 0; i < 0x10; i++) {
            cf::CfObjectActor* p = getObjectEne(findObjectById((int)actor->getMemberId(i)));
            if (p == nullptr) continue;
            if (p == mActor) continue;
            if (cf::CBattleManager::getInstance()->isBattleMember(p) != 0) continue;
            if (p->mModel == nullptr) continue;
            if (p->mTarget[0] == nullptr) continue;
            cf::CBattleManager::getInstance()->registerBattleActor(p);
            p->addHate(src, 1.0f, 0.0f, 0.0f);
            count++;
        }
    }
    return count;
}

// The arrow that shows the target of the enemy: creates it or moves it. Returns 1 while the enemy is in a battle.
int cf::CfObjectImplEne::syncTargetArrow(int flag) {
    if (gmScene->getFrameDelta() == 0.0f) return 0;

    if (mActor->isDead() == 0 && !(mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_FIXED) &&
        cf::CBattleManager::getInstance()->isBattleMember(mActor) != 0) {
        cf::CfObjectActor* enemy = getObjectActor(
            findObjectById((int)mActor->getTargetId()));
        if (enemy != nullptr) {
            CScnItemModel* targetModel = enemy->mModel;
            CScnItemModel* ownModel = mDriver->mModel;
            if (targetModel != nullptr && ownModel != nullptr) {
                ml::CMat34* targetMtx = enemy->getMoveNodeMatrix();
                ml::CMat34* ownMtx = mDriver->getMoveNodeMatrix();
                if (targetMtx != nullptr && ownMtx != nullptr) {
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
                    if (mArrowEffect == nullptr && flag != 0 && mDriver->mTarget[0] != nullptr) {
                        mArrowEffect = gEffectSystem.addSchedReq(static_cast<SchedResData*>(CfRes::tryGetEffectEntry()->findEntryById(0x70100000)), gmScene,
                            0xa5, 0, 0);
                        if (mArrowEffect != nullptr) {
                            mArrowEffect->AttachChild(this);
                        }
                    }

                    // While engaged, keep the arrow's position, rotation and mode in sync.
                    if (mArrowEffect != nullptr && flag == 0) {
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
    if (mArrowEffect != nullptr) {
        mArrowEffect->Retire();
        mArrowEffect = nullptr;
    }
    return 0;
}

void cf::CfObjectImplEne::OnScheduleDelete(CSchedule* pSchedule) {
    if (mArrowEffect == pSchedule) {
        mArrowEffect->DetachChild(this);
        mArrowEffect = nullptr;
    }
}

cf::CfObjectImplEne::~CfObjectImplEne() {}

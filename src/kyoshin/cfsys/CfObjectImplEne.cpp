// cf::CfObjectImplEne: enemy move impl (CfObjectImplMove + private CScheduleChild).

#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"  // findPartyInfoOf
#include "kyoshin/cf/CfPopManager.hpp"  // cf::CfPartyInfo (real owner)
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::testGameFlags (static member)
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/CfEnumListHolder.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/CQuestData.hpp"

// name-guess: part of the file name of an enemy that is treated differently.
const char* sEneTokenName = "en0153";

// FLAG_OWN_MOUTH_SCALE is set for the enemy sEneTokenName.
void cf::CfObjectImplEne::init() {
    CfObjectImplMove::init();
    getCharEffect()->init(mMoveObject, mActor);
    mVoice.attachOwner(mMoveObject);

    if (mMoveObject != nullptr) {
        ml::FixStr<64> buf(true);
        if (formatToken(buf, mMoveObject->mResToken, 0, 0) != 0) {
            if (strstr(buf.mString, sEneTokenName) != nullptr) {
                setFlags(cf::CfObjectImpl::FLAG_OWN_MOUTH_SCALE, true);
            }
        }
    }
}

cf::CCharEffect* cf::CfObjectImplEne::getCharEffect() { return &mEffect; }

// Also ends the arrow effect.
void cf::CfObjectImplEne::release() {
    if (mArrowEffect != nullptr) {
        mArrowEffect->Retire();
        mArrowEffect = nullptr;
    }
    CfObjectImplMove::release();
}

// Per-frame update. An enemy that is out of battle is hidden when it is culled, and has no arrow.
void cf::CfObjectImplEne::update() {
    CfObjectImplMove::update();
    if (mMoveObject == nullptr) return;

    cf::CfObjectActor* actor;
    bool isResting = false;
    int hasNoTarget = 0;
    int isAlive = 0;
    int isOutOfBattle = 0;
    cf::CfObjectEne* ene = getObjectEne(mMoveObject);
    if ((ene->mSpawnFlags & cf::CfObjectEne::SPAWN_APPEARS) == 0) {
        actor = mActor;
        if (!actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) isOutOfBattle = 1;
    }
    if (isOutOfBattle != 0) {
        if (!mActor->isDead()) isAlive = 1;
    }
    if (isAlive != 0) {
        if (mActor->getTargetId() == 0) hasNoTarget = 1;
    }
    if (hasNoTarget != 0) {
        if (!(mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_OUT_OF_BATTLE)) isResting = true;
    }

    applyHideWhenCulled(isResting);
    if (isResting != 0 || mMoveObject->mTarget[0] == nullptr) {
        if (mArrowEffect != nullptr) {
            mArrowEffect->Retire();
            mArrowEffect = nullptr;
        }
    }
    if (mMoveObject->mTarget[0] != nullptr) {
        mMoveObject->mTarget[0]->mSwimDepthOverride = mActor->getChestHeight();
    }
    getCharEffect()->update();
    mVoice.updatePosition();
    if (mMoveObject->mModelData != nullptr) {
        if (hasAnyFlags(cf::CfObjectImpl::FLAG_OWN_MOUTH_SCALE)) {
            mMoveObject->mModel->setMouthScale(0.02f);
        }
    }
    syncTargetArrow(1);
}

// Every frame: the defeat of the enemy, from the loss of its HP to the drop and the fading out.
void cf::CfObjectImplEne::updateBattle() {
    CfObjectImplMove::updateBattle();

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
        if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) && progress == 1.0f &&
            !mActor->hasEffect(2)) {
            mActor->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
        }
    } else if (mActor->hasActorStatus(cf::ACTOR_STATE_DEFEATED)) {
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return;

        if (*mActor->getAttackTimer() > 1.0f && !mActor->hasActorStatus(cf::ACTOR_STATE_ITEM_GIVEN)) {
            if (mActor->getDropVlb() != 0) {
                CUIWindowManager::createGetItemMulti(mActor->getDropVlb(), 0, 0, 0, 0, 1, 0, 1, 0);
            }
            mActor->setActorStatus(cf::ACTOR_STATE_ITEM_GIVEN);
        }
        if (*mActor->getAttackTimer() > 0.0f && !mActor->hasActorStatus(cf::ACTOR_STATE_DEFEAT_COUNTED)) {
            CQuestData::reportToQuests(QUEST_GOAL_DEFEAT, mActor->mDataIndex, 0);
            mActor->setActorStatus(cf::ACTOR_STATE_DEFEAT_COUNTED);
        }

        if (mActor->checkObjFlags(cf::ACTOR_DEFEAT_SHOWN) == 0) {
            if (mActor->mTarget[0] != nullptr && mActor->mTarget[0]->hasReachedEnd(0)) {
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
            if (!(cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) && vision != nullptr &&
                  (vision->mTargetId == mActor->mObjectId || vision->mActorId == mActor->mObjectId))) {
                mActor->setColiEnabled(0);
                callGroupToBattle();
                cf::CBattleManager::getInstance()->countDefeat(mActor->mDataIndex);
                cf::CBattleManager::getInstance()->onActorDefeated(mActor, nullptr, nullptr);
                cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
                CfPopManager::defeatEnemy(static_cast<cf::CfObjectEne*>(mActor), killed,
                                              (mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_NO_REWARDS) == 0);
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

// The sound 0x1BB plays while the enemy casts.
void cf::CfObjectImplEne::onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo) {
    if (src != mActor->mTarget[0]) return;
    CfObjectImplMove::onTransition(src, kind, rec, prevKind, actionNo);
    switch (kind) {
    case cf::ACTION_BATTLE_END:
    case cf::ACTION_FALL_DOWN:
    case cf::ACTION_DEFEATED:
    case cf::ACTION_BREAK_OFF:
    case cf::ACTION_ATTACK:
        CfSoundMan::stopSound(CfSoundMan::RECORD_COMMON, 0x1bb, 0);
        break;
    case cf::ACTION_CAST:
        cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x1bb, 0, 0, 1.0f);
        break;
    }
}

void cf::CfObjectImplEne::onJoinBattle() { CfObjectImplMove::onJoinBattle(); }

void cf::CfObjectImplEne::onTargetChanged(u32 id) { CfObjectImplMove::onTargetChanged(id); }

// Lets the other members of the enemy's group join the battle; returns how many did.
int cf::CfObjectImplEne::callGroupToBattle() {
    cf::CfObjectEne* obj = getObjectEne(mActor);

    cf::CfPartyInfo* party = findPartyInfoOf(obj);
    int count = 0;
    if (party != nullptr && (party->mFlags & cf::CfPartyInfo::FLAG_USED) != 0) {
        BOOL targetId = mActor->getTargetId();
        cf::CfObjectActor* target = getObjectActor(findObjectById((int)targetId));
        for (int i = 0; i < 0x10; i++) {
            cf::CfObjectActor* member = getObjectEne(findObjectById((int)party->getMemberId(i)));
            if (member == nullptr) continue;
            if (member == mActor) continue;
            if (cf::CBattleManager::getInstance()->isBattleMember(member)) continue;
            if (member->mModel == nullptr) continue;
            if (member->mTarget[0] == nullptr) continue;
            cf::CBattleManager::getInstance()->registerBattleActor(member);
            member->addHate(target, 1.0f, 0.0f, 0.0f);
            count++;
        }
    }
    return count;
}

// The arrow that shows the target of the enemy: creates it or moves it. Returns 1 while the enemy is in a battle.
int cf::CfObjectImplEne::syncTargetArrow(int create) {
    if (gmScene->getFrameDelta() == 0.0f) return 0;

    if (!mActor->isDead() && !(mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_FIXED) &&
        cf::CBattleManager::getInstance()->isBattleMember(mActor)) {
        cf::CfObjectActor* enemy = getObjectActor(
            findObjectById((int)mActor->getTargetId()));
        if (enemy != nullptr) {
            CScnItemModel* targetModel = enemy->mModel;
            CScnItemModel* ownModel = mMoveObject->mModel;
            if (targetModel != nullptr && ownModel != nullptr) {
                ml::CMat34* targetMtx = enemy->getMoveNodeMatrix();
                ml::CMat34* ownMtx = mMoveObject->getMoveNodeMatrix();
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

                    if (mArrowEffect == nullptr && create != 0 && mMoveObject->mTarget[0] != nullptr) {
                        mArrowEffect = gEffectSystem.addSchedReq(static_cast<SchedResData*>(CfRes::tryGetEffectEntry()->findEntryById(0x70100000)), gmScene,
                            0xa5, 0, 0);
                        if (mArrowEffect != nullptr) {
                            mArrowEffect->AttachChild(this);
                        }
                    }

                    if (mArrowEffect != nullptr && create == 0) {
                        mArrowEffect->mColorChannel = mActor->mModel->mFlags.bit(4);
                        mArrowEffect->mPos = pos;
                        mArrowEffect->mRot = ml::CVec3(0.0f, angle, 0.0f);
                        mArrowEffect->Update(mActor->mModel->getAnimSpeed());
                        mArrowEffect->UpdateNodes();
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

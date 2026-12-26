#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/menu/CArtsSelectState.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/Award.hpp"

#include "monolib/util/MemManager.hpp"
#include <string.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene (CScn*)
#include "monolib/scn/CScn.hpp"        // CScn::getFrameDelta
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfRes.hpp"

// Sets up the effects and the voice of the character; Melia gets a manager for its effects (CPcEffect07).
void cf::CfObjectImplPc::init()
{
    CfObjectImplMove::init();
    getCharEffect()->init(mMoveObject, mActor);
    mVoice.attachOwner(mActor);
    u32 kind;
    u32 charaId;
    u32 variant;
    u32 part;
    unpackToken(mMoveObject->mResToken, &kind, &charaId, &variant, &part);
    if (charaId == cf::CHARA_MELIA) {
        mPcEffect = new (CfRes::getHeapHandle())
            cf::CPcEffect07(static_cast<cf::CfObjectActor*>(mMoveObject));
    }
    if (mActor->mDataIndex == cf::CHARA_SHULK) {
        cf::CArtsSet* p = mActor->getArtsSet();
        p->mActiveRow = 0;
        mActor->stopEffect(cf::CCharEffect::SLOT_MONADO_ARTS);
    }
}

void cf::CfObjectImplPc::release()
{
    if (mPcEffect != nullptr) {
        delete mPcEffect;
        mPcEffect = nullptr;
    }
    CfObjectImplMove::release();
}

// Every frame: what the statuses of the character depend on, its defeat and getting up again, and the count of the
// enemies that attack it.
void cf::CfObjectImplPc::updateBattle()
{
    CfObjectImplMove::updateBattle();
    // Statuses that depend on the talent gauge or on the enemies.
    u16 id = mActor->mDataIndex;
    if (id == cf::CHARA_SHULK) {
        if (mActor->isStatusActive(cf::BATTLE_STATUS_MONADO_ARTS)) {
            if (mActor->getTpRatio() < 1.0f) {
                mActor->clearStatusId(cf::BATTLE_STATUS_MONADO_ARTS);
            }
        }
    } else if (id == cf::CHARA_REYN) {
        if ((int)cf::CBattleManager::getInstance()->mPartyActors.size() == 1 &&
            (int)cf::CBattleManager::getInstance()->mEnemyActors.size() == 0) {
            if (mActor->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) {
                mActor->clearStatusId(cf::BATTLE_STATUS_GUARD_STANCE);
            }
        }
    } else if (id == cf::CHARA_SHARLA) {
        if (mActor->getTpRatio() >= 1.0f &&
            !mActor->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS) && mActor->hasActorStatus(cf::ACTOR_STATE_BATTLE)) {
            cf::CAIActionSlot slot;
            slot.setAction(cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_1, 0, 0);
            mActor->pushActionFront(&slot);
        }
        if ((int)cf::CBattleManager::getInstance()->mPartyActors.size() == 1 &&
            (int)cf::CBattleManager::getInstance()->mEnemyActors.size() == 0) {
            if (mActor->isStatusActive(cf::BATTLE_STATUS_RECAST_STANCE)) {
                mActor->clearStatusId(cf::BATTLE_STATUS_RECAST_STANCE);
            }
        }
    } else if (id == cf::CHARA_MELIA) {
        if (mActor->getTpRatio() >= 1.0f && mActor->hasActorStatus(cf::ACTOR_STATE_BATTLE) &&
            !mActor->isStatusActive(cf::BATTLE_STATUS_FULL_TP)) {
            mActor->clearHeldStatus();
            cf::CBattleManager::getInstance()->giveEndlessStatus(mActor, cf::BATTLE_STATUS_FULL_TP);
        } else if (mActor->getTpRatio() < 1.0f) {
            if (mActor->isStatusActive(cf::BATTLE_STATUS_FULL_TP)) {
                cf::CBattleManager::getInstance()->clearActorStatus(mActor, cf::BATTLE_STATUS_FULL_TP);
            }
        }
        // Clears the statuses of the elements that none of the three effects shows any more.
        int counts[6] = {0, 0, 0, 0, 0, 0};
        u32 statusIds[6] = {cf::BATTLE_STATUS_ELEMENT_AURA_ELECTRIC, cf::BATTLE_STATUS_ELEMENT_AURA_FIRE,
            cf::BATTLE_STATUS_ELEMENT_AURA_ICE, cf::BATTLE_STATUS_ELEMENT_AURA_WIND, cf::BATTLE_STATUS_ELEMENT_AURA_EARTH,
            cf::BATTLE_STATUS_ELEMENT_AURA_WATER};
        for (int i = 0; i < 3; i++) {
            switch (CPcEffect07::getElement(i)) {
            case cf::ELEMENT_ELECTRIC:
                counts[0]++;
                break;
            case cf::ELEMENT_FIRE:
                counts[1]++;
                break;
            case cf::ELEMENT_ICE:
                counts[2]++;
                break;
            case cf::ELEMENT_WIND:
                counts[3]++;
                break;
            case cf::ELEMENT_EARTH:
                counts[4]++;
                break;
            case cf::ELEMENT_WATER:
                counts[5]++;
                break;
            }
        }
        for (int i = 0; i < 6; i++) {
            if (counts[i] == 0 && mActor->isStatusActive(statusIds[i])) {
                cf::CBattleManager::getInstance()->clearActorStatus(mActor, statusIds[i]);
            }
        }
    }
    if (mActor->getMaxHp() != 0.0f) {
        if (mActor->hasActorStatus(cf::ACTOR_STATE_DEFEATED)) {
            mActor->getAttackTimer();
            if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) &&
                findEneByDataId(0x9c5)) {
                CfEnumListHolder members;
                members.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                if (members.get()->mObjList.mCount == 0) {
                    // Nobody is alive any more: game over, and all characters fall.
                    cf::CfGameManager::beginGameOver(0);
                    for (int i = 0; i < 3; i++) {
                        cf::CfObjectActor* pl = getObjectActor(cf::CfGameManager::getPlayer(i));
                        if (pl != nullptr && !pl->hasActorStatus(cf::ACTOR_STATE_DEFEATED)) {
                            pl->startAct(cf::ACTION_DEFEATED, 0, -1, 1);
                        }
                    }
                    // No revive after a game over: this jump skips the part below.
                    goto L_recount;
                }
            }
            // Gets up again after the battle, together with the first player.
            if (cf::CBattleManager::getInstance()->mEnemyActors.size() == 0 &&
                mActor != cf::CfGameManager::getPlayer(0) &&
                mActor->mTarget[0] != nullptr && mActor->mTarget[0]->hasReachedEnd(0)) {
                if ((getObjectActor(cf::CfGameManager::getPlayer(0))->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE) ||
                     getObjectActor(cf::CfGameManager::getPlayer(0))->hasActorStatus(cf::ACTOR_STATE_REVIVE)) &&
                    !cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT) &&
                    !cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_GAME_OVER)) {
                    CfEnumListHolder members;
                    members.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                    if (members.get()->mObjList.mCount != 0) {
                        mActor->addHp(1.0f);
                        mActor->initTension();
                        mActor->startAct(cf::ACTION_REVIVE, 1, -1, 1);
                        mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
                    }
                }
            }
        } else if (mActor->getHp() <= 0.0f && !mActor->hasActorStatus(cf::ACTOR_STATE_DEFEATED) &&
                   !mActor->hasActorStatus(cf::ACTOR_STATE_REVIVE) && !mActor->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY) &&
                   !mActor->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK)) {
            // Out of HP and not defeated yet.
            if (mActor->hasActorStatus(cf::ACTOR_STATE_HP_GONE)) {
                mActor->startAct(cf::ACTION_DEFEATED, 0, -1, 1);
                if (mActor->mTarget[0] == nullptr) {
                    mActor->setActorStatus(cf::ACTOR_STATE_DEFEATED);
                }
                return;
            }
            mActor->setActorStatus(cf::ACTOR_STATE_HP_GONE);
            if (mActor->getSkillTable() != nullptr) {
                if (mActor->getSkillTable()->TestBit(cf::SKILL_KEEPS_TENSION) == 0) {
                    mActor->setTensionLevel(TENSION_LOWEST);
                }
            }
            // Everybody else with the highest tension drops to a low one.
            CfEnumListHolder all;
            all.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
            for (u32 i = 0; i < all.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* other = getObjectActor(all.get()->getObjectAt(i));
                if (other != mActor && other->getTensionLevel() == TENSION_HIGHEST) {
                    other->setTensionLevel(TENSION_LOW);
                    s32 length = other->getTensionGauge()->getStageLength();
                    other->setTensionValue(length / 2);
                }
            }
            mActor->startAct(cf::ACTION_DEFEATED, 0, -1, 1);
            // The two actors of a running vision keep their gauges and stay
            // registered with the battle.
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->getActiveVision();
            if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) || vision == nullptr ||
                (vision->mTargetId != mActor->mObjectId && vision->mActorId != mActor->mObjectId)) {
                mActor->resetBattleValues();
                mActor->clearAttackTimer();
                mActor->clearDownGauge();
                mActor->clearFaintGauge();
                cf::CBattleManager::getInstance()->onActorDefeated(mActor, nullptr, nullptr);
                cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
                CfEnumListHolder party;
                party.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                s32 value;
                f32 rate;
                if (mActor->getSkillTable() != nullptr) {
                    if (mActor->getSkillTable()->GetSum(cf::SKILL_FALL_HEALS_PARTY, &value)) {
                        for (u32 i = 0; i < party.get()->mObjList.mCount; i++) {
                            cf::CfObjectActor* other = getObjectActor(party.get()->getObjectAt(i));
                            s32 percent = value * cf::CBattleManager::getInstance()->getHealRate(nullptr, other, nullptr);
                            other->addHpRatio(0.01f * percent);
                        }
                    }
                }
                for (u32 i = 0; i < party.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* other = getObjectActor(party.get()->getObjectAt(i));
                    if (other->getSkillTable() == nullptr) {
                        continue;
                    }
                    cf::CBattleStateEntry eff;
                    if (other->getSkillTable()->QuerySumFloat(cf::SKILL_STR_UP_ON_ALLY_FALL, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.mValue = value;
                        eff.mTimeLeft = rate;
                        eff.mId = cf::BATTLE_STATUS_STR_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff, cf::SKILL_STR_UP_ON_ALLY_FALL);
                    }
                    if (other->getSkillTable()->QuerySumFloat(cf::SKILL_STR_ARM_PHY_UP_ON_ALLY_FALL, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.mValue = value;
                        eff.mTimeLeft = rate;
                        eff.mId = cf::BATTLE_STATUS_STR_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff, 0);
                        eff.mId = cf::BATTLE_STATUS_ARM_PHY_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff,
                            cf::SKILL_STR_ARM_PHY_UP_ON_ALLY_FALL);
                    }
                    if (other->getSkillTable()->QuerySumFloat(cf::SKILL_EVASION_UP_ON_ALLY_FALL, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.mValue = value;
                        eff.mTimeLeft = rate;
                        eff.mId = cf::BATTLE_STATUS_EVASION_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff,
                            cf::SKILL_EVASION_UP_ON_ALLY_FALL);
                    }
                    if (other->getSkillTable()->QuerySumFloat(cf::SKILL_AGI_UP_ON_ALLY_FALL, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.mValue = value;
                        eff.mTimeLeft = rate;
                        eff.mId = cf::BATTLE_STATUS_AGI_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff, cf::SKILL_AGI_UP_ON_ALLY_FALL);
                    }
                    if (other->getSkillTable()->GetSum(cf::SKILL_LAST_MEMBER_GAUGE, &value)) {
                        if (party.get()->mObjList.mCount == 1) {
                            cf::CBattleManager::getInstance()->mPartyGauge.addClamped(value);
                        }
                    }
                }
            }
        }
    }
L_recount:
    countAttackers();
    if (mPcEffect != nullptr) {
        mPcEffect->tick();
    }
}

// Looks after the battle target: takes the one of the player or the next in the list, and drops it when the character
// can not fight.
void cf::CfObjectImplPc::updateTarget()
{
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }
    if (gmScene->getFrameDelta() == 0.0f) {
        return;
    }
    // mActor is read again at every use, a local changes the code.
    if (mActor->getTargetId() != 0) {
        // Drops a target that is gone or dead. A character of the party may be dead.
        cf::CfObjectActor* obj = getObjectActor(findObjectById(mActor->getTargetId()));
        if (obj == nullptr || !obj->isVisible() ||
            (obj->isDead() && (obj->mKindFlags & cf::CfObject::KIND_PC) == 0)) {
            changeTarget(0);
            mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
        }
    } else if (mActor->getTargetId() == 0) {
        mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
    }

    if (!mActor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
        return;
    }
    if (!mActor->hasActorStatus(cf::ACTOR_STATE_TARGET_DEFEATED) &&
        !mActor->hasActorStatus(cf::ACTOR_STATE_NO_TARGET)) {
        return;
    }

    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE_2, 0);
    ml::CVec3* startPos = getPosVector();
    holder.get()->sortEntriesByDistance(startPos);
    if (holder.get()->mObjList.mCount != 0) {
        changeTarget(holder.get()->findFirstUnmarkedId());
        cf::CfObjectActor* target =
            static_cast<cf::CfObjectActor*>(holder.get()->getObjectAt(0));
        mActor->addHate(target, 0.0f, 0.0f,
                              0.0f);
    } else {
        // No enemy in reach: takes the target of the first player.
        cf::CfObjectPc* player = getCfObjectPc(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* tgt = getObjectActor(findObjectById(player->getTargetId()));
        if (tgt != nullptr && !tgt->isDead() &&
            tgt->hasActorStatus(cf::ACTOR_STATE_FIGHTS)) {
            changeTarget(player->getTargetId());
            if (!mActor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) {
                mActor->clearCurrentAction();
            }
        } else {
            // Nobody left to attack: breaks off a cast, or leaves the battle.
            if (mActor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) {
                mActor->ring.queue.clear();
                mActor->clearCurrentAction();
                mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
            } else if (mActor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
                mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
            }
        }
    }
}

void cf::CfObjectImplPc::execCallback(CScnItemModelNw4r* model)
{
    if (mPcEffect != nullptr && mActor->mModelData != nullptr) {
        mPcEffect->update();
    }
    CfObjectImplMove::execCallback(model);
}

// Moves a weapon to its place in (`kind` 0) or out of a battle (1).
void cf::CfObjectImplPc::onItemMount(CActParamAnim* parent, int kind, int index)
{
    if (parent != nullptr && parent != mActor->mTarget[0]) {
        return;
    }
    const char* name = nullptr;
    int slot = 0;
    cf::CfObjectPc* pc = getCfObjectPc(mActor);
    switch (kind) {
    case 0:
        switch (index) {
        case 0:
            slot = 0;
            name = pc->getBatMountName(0);
            break;
        case 1:
            slot = 1;
            name = pc->getBatMountName(1);
            break;
        }
        if (strcmp(name, "") == 0) {
            name = nullptr;
        }
        if (name != nullptr) {
            pc->setWeaponMount(name, slot);
            pc->mWeaponDrawn = 1;
        }
        break;
    case 1:
        switch (index) {
        case 0:
            slot = 0;
            name = pc->getDefMountName(0);
            break;
        case 1:
            slot = 1;
            name = pc->getDefMountName(1);
            break;
        }
        if (strcmp(name, "") == 0) {
            name = nullptr;
        }
        if (name != nullptr) {
            pc->setWeaponMount(name, slot);
            pc->mWeaponDrawn = 0;
        }
        break;
    }
}

// Starts the effect a motion asks for: a free one (mode 0), a battle one
// (mode 2) or one loaded from the actor's resources (mode 1), and ties it to
// the hand model the motion or the effect type names. Mode 1 also aims the
// effect at the target of the running move.
void cf::CfObjectImplPc::onEffect(CActParamAnim* src, const ActParamEffectRec* rec)
{
    IEffectAct* partner = nullptr;
    cf::CfObjectActor* actor = mActor;
    u8 type = rec->mTypeFlags & 0x7F;    // effect type
    u8 lock = (rec->mTypeFlags >> 7) & 1; // passed to setScaleLocked

    bool left = type == 2 || type == 5 || type == 0x85;
    bool right = type == 3 || type == 6 || type == 0x86;
    CScnItemModel* model = nullptr;
    if (src == actor->mTarget[1] || left) {
        model = actor->mWeaponModels[0];
    } else if (src == actor->mTarget[2] || right) {
        model = actor->mWeaponModels[1];
    }
    if (model != nullptr) {
        partner = model->getEffectAct();
    }

    if (rec->mMode == 0) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(rec->mEffectId));
        if (eff != nullptr) {
            eff->setCaster(actor, partner);
            eff->setScaleLocked(lock);
            if (mMoveObject->mModel != nullptr) {
                eff->setScale(&mMoveObject->mModel->mScale);
            }
        }
    } else if (rec->mMode == 2) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(rec->mEffectId, 0));
        if (eff != nullptr) {
            eff->setCaster(actor, partner);
            eff->setScaleLocked(lock);
            if (mMoveObject->mModel != nullptr) {
                eff->setScale(&mMoveObject->mModel->mScale);
            }
        }
    } else if (rec->mMode == 1) {
        cf::CfObjectEff* eff = nullptr;
        if (type == 1) {
            cf::CActorMove* stats = mActor->getMoveAt(mActor->getMoveIndex());
            if ((stats != nullptr && ((stats->mFlags[0].flags & cf::CActorMove::RESULT_HIT) || (stats->mFlags[1].flags & cf::CActorMove::MOVE_EVENT))) ||
                (stats == nullptr && actor->mDataIndex == cf::CHARA_RIKI && rec->mEffectId == 0x6B)) {
                eff = actor->createEffect(rec->mEffectId);
                if (eff != nullptr) {
                    eff->setCaster(actor, partner);
                    eff->setScaleLocked(lock);
                    if (mMoveObject->mModel != nullptr) {
                        eff->setScale(&mMoveObject->mModel->mScale);
                    }
                }
            }
        } else {
            eff = actor->createEffect(rec->mEffectId);
            if (eff != nullptr) {
                eff->setCaster(actor, partner);
                eff->setScaleLocked(lock);
                if (mMoveObject->mModel != nullptr) {
                    eff->setScale(&mMoveObject->mModel->mScale);
                }
            }
        }
        if (eff != nullptr) {
            cf::CActorMove* stats = mActor->getMove();
            cf::CfObjectActor* target = nullptr;
            if (stats->isMainTargetListed()) {
                target = getObjectActor(findObjectById((int)mActor->getMove()->mTargetId));
            } else {
                for (int i = 0; i < 16; i++) {
                    if (stats->mTargetIds[i] != 0) {
                        target = getObjectActor(findObjectById((int)stats->mTargetIds[i]));
                        break;
                    }
                }
            }
            // Only these effect types follow the target.
            if (!((type >= 4 && type <= 6) || (type >= 0x85 && type <= 0x86) || type == 1)) {
                target = nullptr;
            }
            if (target != nullptr) {
                eff->setTargetObject(target);
                if (target->mModel != nullptr) {
                    eff->setScale(&target->mModel->mScale);
                }
            }
            eff->setScaleLocked(lock);
        }
    }
}

// The battle commands of the action data. The name of the command is a text in the record; each one has its own
// function.
void cf::CfObjectImplPc::onRequest(CActParamAnim* src, const ActParamRequestRec* rec)
{
    cf::CActorMove* res;
    cf::CAttackParam* sub;
    CfObjectImplMove::onRequest(src, rec);
    if (src != mMoveObject->mTarget[0]) {
        return;
    }
    if (rec->mMode == ActParamRequestRec::REQUEST_PC_COMMAND) {
        do {
            // Every command drops what the character was asked for before.
            cf::CfObjectActor* actor = mActor;
            actor->clearObjFlags(~cf::ACTOR_WANTS_BATTLE_END);

            if (strcmp(rec->mName, "INPUT") == 0) {
                if (mActor == cf::CfGameManager::getPlayer(0)) {
                    break;
                }
                // Only talent arts.
                res = mActor->getMove();
                if (mActor->getActionNo() < 7) {
                    break;
                }
                if (mActor->getActionNo() > 9) {
                    break;
                }
                if ((res->mFlags[0].flags & 0x62) != 0) {
                    break;
                }
                static_cast<cf::CtrlPc*>(mActor->getController())->queueCommand(CArtsSelectState::COMMAND_TALENT_ART);
                break;
            }

            if (strcmp(rec->mName, "ENCO") == 0) {
                cf::CfObjectActor* res = getObjectActor(findObjectById((int)actor->mCurrentAction.mTargetId));
                if (res == nullptr) {
                    return;
                }
                if ((res->mKindFlags & cf::CfObject::KIND_PC) == 0) {
                    return;
                }
                if (res->getTensionLevel() >= TENSION_NORMAL) {
                    break;
                }
                if (res->getTensionLevel() == TENSION_LOWEST) {
                    res->initTension();
                } else {
                    res->setTensionLevel(TENSION_NORMAL);
                    s32 length = res->getTensionGauge()->getStageLength();
                    res->setTensionValue(length / 2);
                }
                cf::CBattleManager::getInstance()->applyTensionEvent(mActor, res, cf::CBattleManager::TENSION_EVENT_ENCOURAGED, 0);
                cf::CfGameManager::addAffinity(mActor->mDataIndex,
                                                       res->mDataIndex, 0x14);
                if (res->hasActorStatus(cf::ACTOR_STATE_BATTLE) || res->hasActorStatus(cf::ACTOR_STATE_ATTACK)) {
                    res->startAct(cf::ACTION_COMMAND, 0, cf::COMMAND_BRANCH_CHEER, 1);
                }
                if (mActor->getSkillTable() == nullptr) {
                    break;
                }
                s32 value;
                // Encouragement by Shulk can also raise the attributes. The label and the group are those of the other
                // skill that does it.
                if (mActor->mDataIndex == cf::CHARA_SHULK && res->getSkillTable() != nullptr) {
                    f32 effF;
                    if (res->getSkillTable()->QuerySumFloat(cf::SKILL_ATTRIBUTES_UP_BY_SHULK, &value, &effF)) {
                        cf::CBattleStateEntry eff;
                        memset(&eff, 0, sizeof(eff));
                        eff.mId = cf::BATTLE_STATUS_MAX_HP_UP;
                        eff.mValue = value;
                        eff.mTimeLeft = effF;
                        eff.mGroup = cf::SKILL_ATTRIBUTES_UP_VS_STRONGER;
                        cf::CBattleManager::getInstance()->applySelfEvent(res, &eff,
                            cf::SKILL_ATTRIBUTES_UP_VS_STRONGER);
                        eff.mId = cf::BATTLE_STATUS_STR_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(res, &eff, 0);
                        eff.mId = cf::BATTLE_STATUS_AGI_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(res, &eff, 0);
                        eff.mId = cf::BATTLE_STATUS_ETH_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(res, &eff, 0);
                    }
                }
                if (mActor->mDataIndex == 0xb) {
                    res->setTp(100.0f);
                }
                if (mActor->getSkillTable()->GetSum(cf::SKILL_ENCOURAGE_HEALS, &value)) {
                    if (!res->isDead()) {
                        // Heals a percentage of the maximum.
                        s32 amount = value * (res->getMaxHp() / 100.0f);
                        amount *= cf::CBattleManager::getInstance()->getHealRate(nullptr, res, nullptr);
                        res->addHp(amount);
                    }
                }
                if (mActor->getSkillTable()->GetSum(cf::SKILL_ENCOURAGE_AFFINITY, &value)) {
                    cf::CfGameManager::addAffinity(mActor->mDataIndex, res->mDataIndex, value);
                }
                break;
            }

            if (strcmp(rec->mName, "AWAKE") == 0) {
                cf::CfObjectActor* res = getObjectActor(findObjectById((int)actor->mCurrentAction.mTargetId));
                if (res == nullptr) {
                    return;
                }
                if ((res->mKindFlags & cf::CfObject::KIND_PC) == 0) {
                    return;
                }
                res->clearStatusPair();
                res->clearStatusId(cf::BATTLE_STATUS_SLEEP);
                res->clearStatusId(cf::BATTLE_STATUS_SWAY);
                if (res->getTensionLevel() == TENSION_LOWEST) {
                    res->initTension();
                } else {
                    cf::CBattleManager::getInstance()->applyTensionEvent(mActor, res, cf::CBattleManager::TENSION_EVENT_HELPED, 0);
                }
                cf::CfGameManager::addAffinity(mActor->mDataIndex,
                                                       res->mDataIndex, 0x14);
                break;
            }

            if (strcmp(rec->mName, "HELP") == 0) {
                cf::CfObjectActor* res = getObjectActor(findObjectById((int)actor->mCurrentAction.mTargetId));
                if (res == nullptr) {
                    return;
                }
                if ((res->mKindFlags & cf::CfObject::KIND_PC) == 0) {
                    return;
                }
                res->flushStatusPair();
                if (res->getTensionLevel() == TENSION_LOWEST) {
                    res->initTension();
                } else {
                    cf::CBattleManager::getInstance()->applyTensionEvent(mActor, res, cf::CBattleManager::TENSION_EVENT_HELPED, 0);
                }
                cf::CfGameManager::addAffinity(mActor->mDataIndex,
                                                       res->mDataIndex, 0x14);
                break;
            }

            if (strcmp(rec->mName, "REVIVE") == 0) {
                // Costs one bar (100) of the party gauge, less with SKILL_REVIVE_COST_DOWN.
                if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
                    return;
                }
                cf::CfObjectActor* res = getObjectActor(findObjectById((int)actor->mCurrentAction.mTargetId));
                if (res == nullptr) {
                    return;
                }
                if ((res->mKindFlags & cf::CfObject::KIND_PC) == 0) {
                    return;
                }
                if (!res->hasActorStatus(cf::ACTOR_STATE_DEFEATED)) {
                    return;
                }
                res->startAct(cf::ACTION_REVIVE, 1, -1, 1);
                s32 cost = 100;
                if (mActor->getSkillTable() != nullptr) {
                    s32 costCut;
                    if (mActor->getSkillTable()->GetSum(cf::SKILL_REVIVE_COST_DOWN, &costCut)) {
                        cost = 100 - costCut;
                    }
                }
                cf::CBattleManager::getInstance()->mPartyGauge.addClamped(-cost);
                cf::CfGameManager::addAffinity(mActor->mDataIndex,
                                                       res->mDataIndex, 0x14);
                CCharVoiceMan::enqueueReviveVoice(mActor, res);
                countRevival();
                break;
            }

            if (strcmp(rec->mName, "REVIVE_ME") == 0) {
                break;
            }

            if (strcmp(rec->mName, "REVIVE_END") == 0) {
                // Gets up with 15 % of the HP, more by REVIVE_HP_UP, a status of its own and a skill of the party.
                if ((mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_KILLED_BY_GROUND) != 0) {
                    return;
                }
                if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
                    return;
                }
                f32 total = 0.15f;
                if (mActor->isStatusActive(cf::BATTLE_STATUS_REVIVE_HP_UP)) {
                    cf::CBattleStateEntry* p = mActor->findStatusEntry(cf::BATTLE_STATUS_REVIVE_HP_UP);
                    total = 0.01f * (f32)p->mValue + total;
                }
                if (mActor->getSkillTable() != nullptr) {
                    for (s32 i = 0; i < 3; i++) {
                        cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(i));
                        if (player != nullptr) {
                            s32 percent;
                            if (player->getSkillTable()->GetSum(cf::SKILL_REVIVE_HP_UP, &percent)) {
                                total += percent / 100.0f;
                            }
                        }
                    }
                }
                mActor->addHp(total * mActor->getMaxHp());
                break;
            }

            if (strcmp(rec->mName, "FISHING") == 0) {
                // Pulls in the enemy the character has picked: it loses 1 HP and joins the battle.
                cf::CfObjectImplPc* dc = dynamic_cast<cf::CfObjectImplPc*>(
                    mActor->mImpl);
                if (dc == nullptr) {
                    return;
                }
                cf::CfObjectActor* obj = getObjectActor(findObjectById(dc->getActTargetId()));
                if (obj == nullptr) {
                    break;
                }
                if (!obj->isStatusActive(cf::BATTLE_STATUS_EVADES_ALL)) {
                    obj->addHp(-1.0f);
                }
                if (mActor->mObjectId == 0) {
                    obj->setTargetId(mActor->mObjectId);
                    obj->addHate(mActor, 10.0f,
                               0.0f, 0.0f);
                }
                if (!cf::CBattleManager::getInstance()->isBattleMember(obj)) {
                    obj->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
                }
                u32 tbl[9] = {0, 0x3D, 0x3D, 0x3D, 0x3D, 0x3D, 0x3D, 0x49, 0x43};
                if (mActor->mDataIndex > 8) {
                    break;
                }
                CTaskGameEff::createCasterEffect(tbl[mActor->mDataIndex], obj);
                break;
            }
        } while (0);
    }
    // The timing press for the talent arts of Dunban, when the first player holds him.
    if (mActor != cf::CfGameManager::getPlayer(0)) {
        return;
    }
    if (rec->mMode != ActParamRequestRec::REQUEST_PC_COMMAND) {
        return;
    }
    if (strcmp(rec->mName, "INPUT") != 0) {
        return;
    }
    if (mActor->mDataIndex != cf::CHARA_DUNBAN) {
        return;
    }
    res = mActor->getMove();
    sub = res->mArts;
    cf::CtrlObjectParamItemStats* info = CtrlObjectParamWork::getCharEntry(mActor->mDataIndex)->equip.getStats(cf::CtrlObjectParamEquipStats::SLOT_WEAPON);
    if (info->wpnType != 0) {
        return;
    }
    if ((res->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) == 0) {
        return;
    }
    if ((s32)sub->mActIdx >= 3) {
        return;
    }
    if ((res->mFlags[0].flags & 0x62) != 0) {
        return;
    }
    CUICfManager::createZealMenu(CMenuZeal::KIND_TALENT_ARTS, 1.0f);
}

// The action of the character has changed to `kind`. The weapons follow the body. After
// ACTION_REVIVE a request that nothing makes any more (0x200000) starts ACTION_COMMAND instead.
void cf::CfObjectImplPc::onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo)
{
    cf::CfObjectMove& move = *mActor;
    if (src != move.mTarget[0]) {
        return;
    }
    if (prevKind == cf::ACTION_REVIVE) {
        if (move.checkObjFlags(0x200000) != 0) {
            mActor->clearObjFlags(0x200000);
            mActor->startAct(cf::ACTION_COMMAND, 0, cf::COMMAND_BRANCH_CHEER, 1);
            return;
        }
    }

    // Read before CfObjectImplMove changes it, for ACTION_BLOWN_AWAY below.
    bool wasBlownAway = mActor->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY);

    // The weapons play the same action as the body, in the same move state.
    if (mActor->mTarget[1] != nullptr) {
        mActor->mTarget[1]->mActionNo = mActor->mTarget[0]->getActionNo();
        mActor->mTarget[1]->startAnimSlot(kind, 0, mActor->mTarget[0]->mStartBranch, 0);
        if (mActor->mTarget[1]->mMoveState != mActor->mTarget[0]->mMoveState) {
            mActor->mTarget[1]->setMoveState(mActor->mTarget[0]->mMoveState);
            mActor->mTarget[1]->mActionNo = mActor->mTarget[0]->getActionNo();
            mActor->mTarget[1]->startAnimSlot(kind, 0, mActor->mTarget[0]->mStartBranch, 0);
        }
    }
    if (mActor->mTarget[2] != nullptr) {
        mActor->mTarget[2]->mActionNo = mActor->mTarget[0]->getActionNo();
        mActor->mTarget[2]->startAnimSlot(kind, 0, mActor->mTarget[0]->mStartBranch, 0);
        if (mActor->mTarget[2]->mMoveState != mActor->mTarget[0]->mMoveState) {
            mActor->mTarget[2]->setMoveState(mActor->mTarget[0]->mMoveState);
            mActor->mTarget[2]->mActionNo = mActor->mTarget[0]->getActionNo();
            mActor->mTarget[2]->startAnimSlot(kind, 0, mActor->mTarget[0]->mStartBranch, 0);
        }
    }

    CfObjectImplMove::onTransition(src, kind, rec, prevKind, actionNo);
    switch (kind) {
    case cf::ACTION_IDLE:
        // The stances of Reyn and Sharla last as long as their status.
        if (mActor->getMoveState() == CActParamAnim::MOVE_STATE_STANCE) {
            switch (mActor->mDataIndex) {
            case cf::CHARA_REYN:
                if (!mActor->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) {
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                }
                break;
            case cf::CHARA_SHARLA:
                if (!mActor->isStatusActive(cf::BATTLE_STATUS_RECAST_STANCE)) {
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                }
                break;
            }
        } else if (mActor->getMoveState() == CActParamAnim::MOVE_STATE_REGENERATION) {
            switch (mActor->mDataIndex) {
            case cf::CHARA_SHARLA:
                if (!mActor->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE)) {
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                }
                break;
            }
        } else if (mActor->getMoveState() == CActParamAnim::MOVE_STATE_REGENERATION_NO_ARTS) {
            switch (mActor->mDataIndex) {
            case cf::CHARA_SHARLA:
                if (!mActor->isStatusActive(cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS)) {
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                }
                break;
            }
        }
        break;
    case cf::ACTION_COMMAND:
        mPartyCommand.reset();
        break;
    case cf::ACTION_ATTACK:
    case cf::ACTION_DEFEATED:
    case cf::ACTION_BATTLE_END:
    case cf::ACTION_FALL_DOWN:
    case cf::ACTION_BREAK_OFF:
        CfSoundMan::stopSound(CfSoundMan::RECORD_COMMON, 0x1bb, 0);
        break;
    case cf::ACTION_CAST:
        cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x1bb, 0, 0, 1.0f);
        break;
    case cf::ACTION_JUMP:
        if (mActor->mTarget[0] != nullptr && (mActor->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) {
            mActor->setActorStatus(cf::ACTOR_STATE_JUMP);
            CCharVoiceMan::enqueueJumpVoice(getObjectActor(mMoveObject));
        }
        break;
    case cf::ACTION_KNOCK_BACK:
        cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, cf::CBattleManager::TENSION_EVENT_KNOCKED_BACK, 0);
        break;
    case cf::ACTION_BLOWN_AWAY:
        // The highest tension falls to the middle of the next stage, a low one to the
        // lowest. Not when the character was in the air already.
        if (wasBlownAway == 0) {
            if (mActor->getTensionLevel() == TENSION_HIGHEST) {
                mActor->setTensionLevel(TENSION_HIGH);
                s32 length = mActor->getTensionGauge()->getStageLength();
                mActor->setTensionValue(length / 2);
            } else if (mActor->getTensionLevel() == TENSION_LOW) {
                mActor->setTensionLevel(TENSION_LOWEST);
            } else {
                cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, cf::CBattleManager::TENSION_EVENT_BLOWN_AWAY, 0);
            }
        }
        break;
    }
}

// Enters all enemies in reach into the hate table and, when the character has no target, gives it the first free one or
// that of the leader.
void cf::CfObjectImplPc::onJoinBattle()
{
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_TARGET_DEFEATED);
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_NO_TARGET);
    u32 listId;
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE_2, 0);
        ml::CVec3* startPos = getPosVector();
        holder.get()->sortEntriesByDistance(startPos);
        u32 i = 0;
        while (i < holder.get()->mObjList.mCount) {
            cf::CfObjectActor* obj = getObjectActor(
                holder.get()->getObjectAt(i));
            mActor->addHate(obj, 0.0f, 0.0f, 0.0f);
            i++;
        }
        listId = holder.get()->findFirstUnmarkedId();
    }
    if (mActor->getTargetId() == 0) {
        mActor->setTargetId(listId);
        if (mActor->getTargetId() == 0) {
            cf::CfObjectActor* pobj = getObjectActor(
                findObjectById(getCfObjectPc(cf::CfGameManager::getPlayer(0))->getTargetId()));
            if (pobj == nullptr || !pobj->hasActorStatus(cf::ACTOR_STATE_FIGHTS)) {
                return;
            }
            mActor->setTargetId(pobj->mObjectId);
            mActor->addHate(pobj, 0.0f, 0.0f, 0.0f);
        }
    }
    applyBattleStartSkills();
    findTarget();
}

// Statuses the character starts a battle with, once per battle (ACTOR_STATE_START_EFFECTS_DONE). The statuses START_x
// of its gems come first, then its skills: the AT_START ones roll their chance, the VS_STRONGER ones are certain but
// need a target three or more levels above it.
void cf::CfObjectImplPc::applyBattleStartSkills()
{
    if (mActor->hasActorStatus(cf::ACTOR_STATE_START_EFFECTS_DONE)) {
        return;
    }
    mActor->setActorStatus(cf::ACTOR_STATE_START_EFFECTS_DONE);

    // The current target, or else the selector's pick.
    cf::CfObjectActor* target = getObjectActor(findObjectById(mActor->getTargetId()));
    if (target == nullptr) {
        target = getObjectActor(findObjectById(CfObjectSelectorData::getInstance()->mPrimary.mResult));
    }
    if (target == nullptr) {
        return;
    }

    if (mActor->isStatusActive(cf::BATTLE_STATUS_START_TENSION)) {
        cf::CBattleStateEntry* entry = mActor->findStatusEntry(cf::BATTLE_STATUS_START_TENSION);
        mActor->addTension(entry->mValue);
    }
    cf::CBattleStateEntry eff;
    if (mActor->isStatusActive(cf::BATTLE_STATUS_START_PHYS_RESIST)) {
        cf::CBattleStateEntry* entry = mActor->findStatusEntry(cf::BATTLE_STATUS_START_PHYS_RESIST);
        memset(&eff, 0, sizeof(eff));
        cf::CfObjectActor* player = mActor;
        eff.mGiverId = player->mObjectId;
        eff.mId = cf::BATTLE_STATUS_PHYS_RESIST_UP;
        eff.mValue = entry->mValue;
        eff.mTimeLeft = 30.0f;
        eff.mSource = cf::CBattleStateEntry::SOURCE_STATUS;
        cf::CBattleManager::getInstance()->applyBattleEvent(player, player, &eff, nullptr);
    }
    if (mActor->isStatusActive(cf::BATTLE_STATUS_START_ETHER_RESIST)) {
        cf::CBattleStateEntry* entry = mActor->findStatusEntry(cf::BATTLE_STATUS_START_ETHER_RESIST);
        memset(&eff, 0, sizeof(eff));
        cf::CfObjectActor* player = mActor;
        eff.mGiverId = player->mObjectId;
        eff.mId = cf::BATTLE_STATUS_ETHER_RESIST_UP;
        eff.mValue = entry->mValue;
        eff.mTimeLeft = 30.0f;
        eff.mSource = cf::CBattleStateEntry::SOURCE_STATUS;
        cf::CBattleManager::getInstance()->applyBattleEvent(player, player, &eff, nullptr);
    }
    if (mActor->getSkillTable() == nullptr) {
        return;
    }

    if (mActor->getSkillTable()->TestBit(cf::SKILL_STR_UP_AT_START)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_STR_UP_AT_START);
        if (value) {
            s32 chance = mActor->getSkillTable()->MaxVal2(cf::SKILL_STR_UP_AT_START);
            if (chance) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_STR_UP_AT_START);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_STR_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_STR_UP_AT_START);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(cf::SKILL_ARM_PHY_UP_AT_START)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_ARM_PHY_UP_AT_START);
        if (value) {
            s32 chance = mActor->getSkillTable()->MaxVal2(cf::SKILL_ARM_PHY_UP_AT_START);
            if (chance) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_ARM_PHY_UP_AT_START);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_ARM_PHY_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_ARM_PHY_UP_AT_START);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(cf::SKILL_ETH_UP_AT_START)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_ETH_UP_AT_START);
        if (value) {
            s32 chance = mActor->getSkillTable()->MaxVal2(cf::SKILL_ETH_UP_AT_START);
            if (chance) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_ETH_UP_AT_START);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_ETH_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_ETH_UP_AT_START);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(cf::SKILL_EVASION_UP_AT_START)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_EVASION_UP_AT_START);
        if (value) {
            s32 chance = mActor->getSkillTable()->MaxVal2(cf::SKILL_EVASION_UP_AT_START);
            if (chance) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_EVASION_UP_AT_START);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_EVASION_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_EVASION_UP_AT_START);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(0x1c)) {
        s32 value = mActor->getSkillTable()->SumValues(0x1c);
        if (value) {
            s32 chance = mActor->getSkillTable()->MaxVal2(0x1c);
            if (chance) {
                f32 time = mActor->getSkillTable()->MaxTime(0x1c);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = 0x5e;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0x1c);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(cf::SKILL_MAX_HP_UP_AT_START)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_MAX_HP_UP_AT_START);
        if (value) {
            s32 chance = mActor->getSkillTable()->MaxVal2(cf::SKILL_MAX_HP_UP_AT_START);
            if (chance) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_MAX_HP_UP_AT_START);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_MAX_HP_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_MAX_HP_UP_AT_START);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(cf::SKILL_ATTACK_SPEED_UP_AT_START)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_ATTACK_SPEED_UP_AT_START);
        if (value) {
            s32 chance = mActor->getSkillTable()->MaxVal2(cf::SKILL_ATTACK_SPEED_UP_AT_START);
            if (chance) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_ATTACK_SPEED_UP_AT_START);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_ATTACK_SPEED_UP_AT_START);
                }
            }
        }
    }

    if (mActor->isSameSide(target)) {
        return;
    }
    s32 targetLevel = target->getLevel();
    s32 level = mActor->getLevel();
    if (targetLevel - level < 3) {
        return;
    }

    if (mActor->getSkillTable()->TestBit(cf::SKILL_STR_UP_VS_STRONGER)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_STR_UP_VS_STRONGER);
        if (value) {
            if (mActor->getSkillTable()->MaxVal2(cf::SKILL_STR_UP_VS_STRONGER)) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_STR_UP_VS_STRONGER);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_STR_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_STR_UP_VS_STRONGER);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(cf::SKILL_ARM_PHY_UP_VS_STRONGER)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_ARM_PHY_UP_VS_STRONGER);
        if (value) {
            if (mActor->getSkillTable()->MaxVal2(cf::SKILL_ARM_PHY_UP_VS_STRONGER)) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_ARM_PHY_UP_VS_STRONGER);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_ARM_PHY_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_ARM_PHY_UP_VS_STRONGER);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(cf::SKILL_EVASION_UP_VS_STRONGER)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_EVASION_UP_VS_STRONGER);
        if (value) {
            if (mActor->getSkillTable()->MaxVal2(cf::SKILL_EVASION_UP_VS_STRONGER)) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_EVASION_UP_VS_STRONGER);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_EVASION_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_EVASION_UP_VS_STRONGER);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(cf::SKILL_AGI_UP_VS_STRONGER)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_AGI_UP_VS_STRONGER);
        if (value) {
            if (mActor->getSkillTable()->MaxVal2(cf::SKILL_AGI_UP_VS_STRONGER)) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_AGI_UP_VS_STRONGER);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_AGI_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, cf::SKILL_AGI_UP_VS_STRONGER);
                }
            }
        }
    }
    if (mActor->getSkillTable()->TestBit(cf::SKILL_ATTRIBUTES_UP_VS_STRONGER)) {
        s32 value = mActor->getSkillTable()->SumValues(cf::SKILL_ATTRIBUTES_UP_VS_STRONGER);
        if (value) {
            if (mActor->getSkillTable()->MaxVal2(cf::SKILL_ATTRIBUTES_UP_VS_STRONGER)) {
                f32 time = mActor->getSkillTable()->MaxTime(cf::SKILL_ATTRIBUTES_UP_VS_STRONGER);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_MAX_HP_UP;
                    eff.mGroup = cf::SKILL_ATTRIBUTES_UP_VS_STRONGER;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff,
                        cf::SKILL_ATTRIBUTES_UP_VS_STRONGER);
                    eff.mId = cf::BATTLE_STATUS_STR_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0);
                    eff.mId = cf::BATTLE_STATUS_AGI_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0);
                    eff.mId = cf::BATTLE_STATUS_ETH_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0);
                }
            }
        }
    }
}

// Ends the statuses MONADO_ARTS, FAINT and that of the current arts, and clears what belongs to the battle.
void cf::CfObjectImplPc::onLeaveBattle()
{
    if (mActor->isStatusActive(cf::BATTLE_STATUS_MONADO_ARTS)) {
        mActor->clearStatusId(cf::BATTLE_STATUS_MONADO_ARTS);
    }
    if ((mActor->getMoveAt(0))->mArts != nullptr) {
        if ((mActor->getMoveAt(0))->mArts->mStType != 0) {
            // The local is needed, passing the result on directly changes the code.
            cf::CActorMove* res = mActor->getMoveAt(0);
            stopEndedStatusEffect(res->mArts->mStType);
        }
    }
    if (((mActor->getMoveAt(0))->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) != 0) {
        if (mActor->getMoveIndex() == 0) {
            cf::CActorMove* res = mActor->getMoveAt(0);
            CfObjectImplMove::stopStatusEffect(res->mArts->mStType);
        }
    }
    mActor->clearStatusId(cf::BATTLE_STATUS_FAINT);
    mActor->clearEntriesByMask(cf::CBattleStateEntry::FLAG_UNTIL_RESET);
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_TARGET_DEFEATED);
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_NO_TARGET);
    mActor->setTargetId(0);

    s32 enable = 1;
    mActor->mOrderTargetId = 0;
    mActor->ring.mFlags &= ~cf::CAIActionRing::RING_ORDER_GIVEN;
    cf::CAIAction* blk = &static_cast<cf::CAIAction&>(*mActor);
    blk->mRequestedSet = enable;
    blk->ring.mSet = enable;
    blk->clearCurrentAction();
    // One reference for both calls, two reads of mActor change the code.
    cf::CAIAction& blk2 = *mActor;
    blk2.ring.queue.mSize = 0;
    blk2.ring.queue.mFront = 0;
    mActor->clearAllMoves();
    if (mActor->mDataIndex == cf::CHARA_MELIA) {
        CPcEffect07::dropPending(nullptr);
    }
    if (!mActor->isDead()) {
        if (mActor->getTensionLevel() == TENSION_HIGHEST) {
            mActor->setTensionLevel(TENSION_HIGH);
            mActor->setTensionValue(mActor->getTensionGauge()->getStageLength());
        } else if (mActor->getTensionLevel() == TENSION_LOWEST) {
            mActor->setTensionLevel(TENSION_LOW);
            mActor->setTensionValue(mActor->getTensionGauge()->getStageLength());
        }
    }
}

// A status of the character begins. mActor and the entry are read again at every use, locals change the code.
void cf::CfObjectImplPc::onStatusStart(const cf::CBattleStateEntry* entry)
{
    if (isDebuffExceptDown(entry->mId) && (entry->mGroup == 0 ||
        (entry->mFlags & cf::CBattleStateEntry::FLAG_GROUP_MAIN) != 0)) {
            cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, cf::CBattleManager::TENSION_EVENT_DEBUFF, 0);
    }
    switch (entry->mId) {
    case cf::BATTLE_STATUS_FULL_TP:
        mActor->startEffect(cf::CCharEffect::SLOT_STEAL_TP, nullptr, 0x61, 0, 0);
        break;
    }
    switch (entry->mId) {
    case cf::BATTLE_STATUS_MONADO_ARTS:
        mActor->playSound(0x66, 0, 0, 1.0f, 30.0f);
        break;
    case cf::BATTLE_STATUS_REGENERATION_STANCE:
        mActor->playSound(0x66, 0, 0, 1.0f, 30.0f);
        break;
    case cf::BATTLE_STATUS_FULL_TP:
        mActor->playSound(0x66, 0, 0, 1.0f, 30.0f);
        break;
    }
    if (!cf::CBattleManager::getInstance()->mChain.isMember(mActor)) {
        switch (entry->mId) {
        case cf::BATTLE_STATUS_SLEEP:
        case cf::BATTLE_STATUS_SWAY:
        case cf::BATTLE_STATUS_FAINT:
        case cf::BATTLE_STATUS_DOWN:
            if (mActor->getTensionLevel() == TENSION_HIGHEST) {
                mActor->setTensionLevel(TENSION_HIGH);
                s32 length = mActor->getTensionGauge()->getStageLength();
                mActor->setTensionValue(length / 2);
            } else if (mActor->getTensionLevel() == TENSION_LOW) {
                mActor->setTensionLevel(TENSION_LOWEST);
            } else {
                cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, cf::CBattleManager::TENSION_EVENT_DOWN, 0);
            }
            break;
        }
    }
    // Counted for actors that are already in the chain, too.
    s32 gauge;
    if (mActor->getSkillTable() != nullptr && mActor->getSkillTable()->GetSum(cf::SKILL_HELD_STATUS_GAUGE, &gauge) &&
        isHeldStatus(entry->mId)) {
        cf::CBattleManager::getInstance()->mPartyGauge.addClamped(gauge);
    }
    CfObjectImplMove::onStatusStart(entry);
}

// A status of the character has ended: stops its effect and sound and leaves the stance that belongs to it.
void cf::CfObjectImplPc::onStatusEnd(const cf::CBattleStateEntry* entry)
{
    if (mActor->mTarget[0] == nullptr) {
        return;
    }
    stopStatusEffect(entry->mId);
    switch (entry->mId) {
    case cf::BATTLE_STATUS_MONADO_ARTS:
        if (mActor->mDataIndex == cf::CHARA_SHULK) {
            cf::CArtsSet* set = mActor->getArtsSet();
            set->mActiveRow = 0;
        }
        break;
    case cf::BATTLE_STATUS_GUARD_STANCE: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.mDataIndex == cf::CHARA_REYN && sub.mTarget[0]->mMoveState != CActParamAnim::MOVE_STATE_BATTLE) {
            sub.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
        }
        break;
    }
    case cf::BATTLE_STATUS_RECAST_STANCE: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.mDataIndex == cf::CHARA_SHARLA) {
            s32 state = sub.mTarget[0]->mMoveState;
            if (state != CActParamAnim::MOVE_STATE_BATTLE) {
                if (state == CActParamAnim::MOVE_STATE_STANCE) {
                    sub.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                } else {
                    sub.mTarget[0]->setMoveState(CActParamAnim::MOVE_STATE_BATTLE);
                }
            }
        }
        break;
    }
    case cf::BATTLE_STATUS_REGENERATION_STANCE: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.mDataIndex == cf::CHARA_SHARLA && sub.mTarget[0]->mMoveState != CActParamAnim::MOVE_STATE_BATTLE) {
            sub.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
            CCharVoiceMan::enqueueCoolOffVoice(mActor);
        }
        break;
    }
    case cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.mDataIndex == cf::CHARA_SHARLA && sub.mTarget[0]->mMoveState != CActParamAnim::MOVE_STATE_BATTLE) {
            sub.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
        }
        break;
    }
    case cf::BATTLE_STATUS_PLAY_DEAD:
        if (!mActor->isDead()) {
            mActor->startAct(cf::ACTION_REVIVE, 0, -1, 1);
            // Physical arts are stronger for 15 seconds.
            cf::CBattleStateEntry copy = *entry;
            copy.mId = cf::BATTLE_STATUS_PHYS_ARTS_UP;
            copy.mTimeLeft = 15.0f;
            cf::CBattleManager::getInstance()->runBattleEvent(mActor, &copy, nullptr);
            // Nobody is left to fight.
            if (cf::CBattleManager::getInstance()->mEnemyActors.size() == 0) {
                if (cf::CfGameManager::getPlayer(0) == mActor) {
                    mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
                }
            }
        }
        break;
    case cf::BATTLE_STATUS_FULL_TP:
        mActor->addTp(-10.0f);
        break;
    }
    switch (entry->mId) {
    case cf::BATTLE_STATUS_MONADO_ARTS:
        mActor->stopSound(0x66, 0);
        break;
    case cf::BATTLE_STATUS_REGENERATION_STANCE:
        mActor->stopSound(0x66, 0);
        break;
    case cf::BATTLE_STATUS_FULL_TP:
        mActor->stopSound(0x66, 0);
        break;
    }
    CfObjectImplMove::onStatusEnd(entry);
}

// Stops the effect of the status `statusId` unless the character still has it. PIERCE_ARMOUR counts as
// PIERCE_ALL_ARMOUR while the character has ACTOR_FLAG_PIERCE_ALL_ARMOUR.
void cf::CfObjectImplPc::stopEndedStatusEffect(u32 statusId)
{
    if (statusId == cf::BATTLE_STATUS_PIERCE_ARMOUR &&
        (mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) != 0) {
        statusId = cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR;
    }
    if (!mActor->isStatusActive((int)statusId)) {
        stopStatusEffect(statusId);
    }
}

// Stops the effect that belongs to a status.
void cf::CfObjectImplPc::stopStatusEffect(u32 statusId)
{
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }
    switch (statusId) {
    case cf::BATTLE_STATUS_DUEL:
        mActor->stopEffect(cf::CCharEffect::SLOT_DUEL);
        break;
    case cf::BATTLE_STATUS_HATE_AROUND:
    case cf::BATTLE_STATUS_VANISH:
    case cf::BATTLE_STATUS_PARTY_STR_UP:
    case cf::BATTLE_STATUS_RANDOM_BUFF:
    case cf::BATTLE_STATUS_CURE_AND_REGENERATE:
    case cf::BATTLE_STATUS_BERSERK:
    case cf::BATTLE_STATUS_SURVIVE:
    case cf::BATTLE_STATUS_SPIKE_STANCE:
    case cf::BATTLE_STATUS_HATE_STANCE:
    case cf::BATTLE_STATUS_SURVIVE_2:
    case cf::BATTLE_STATUS_MIN_HATE:
    case cf::BATTLE_STATUS_HASTE_AND_CURE:
    case cf::BATTLE_STATUS_COUNTER_DAMAGE:
    case cf::BATTLE_STATUS_DUEL_CRITICAL:
    case 0x10c:
        mActor->stopEffect(cf::CCharEffect::SLOT_STATUS);
        break;
    case cf::BATTLE_STATUS_DUEL_DOUBLE_ATTACK:
        mActor->stopEffect(cf::CCharEffect::SLOT_DUEL_DOUBLE_ATTACK);
        break;
    case cf::BATTLE_STATUS_HIT_AND_EVADE_UP:
        mActor->stopEffect(cf::CCharEffect::SLOT_HIT_AND_EVADE_UP);
        break;
    case cf::BATTLE_STATUS_RECAST_STANCE:
    case cf::BATTLE_STATUS_REGENERATION_STANCE:
    case cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS:
        mActor->stopEffect(cf::CCharEffect::SLOT_STANCE);
        break;
    case cf::BATTLE_STATUS_STEAL_TP:
    case cf::BATTLE_STATUS_ELEMENT_AURA_WIDE:
    case cf::BATTLE_STATUS_FULL_TP:
        mActor->stopEffect(cf::CCharEffect::SLOT_STEAL_TP);
        break;
    case cf::BATTLE_STATUS_REFLECT:
        mActor->stopEffect(cf::CCharEffect::SLOT_REFLECT);
        break;
    case cf::BATTLE_STATUS_PLAY_DEAD:
        mActor->stopEffect(cf::CCharEffect::SLOT_STATUS);
        break;
    case cf::BATTLE_STATUS_MONADO_ARTS:
        mActor->stopEffect(cf::CCharEffect::SLOT_MONADO_ARTS);
        break;
    }
    CfObjectImplMove::stopStatusEffect(statusId);
}

void cf::CfObjectImplPc::onTargetChanged(u32 id)
{
    if (mActor->mOrderTargetId != 0 && id != 0) {
        mActor->mOrderTargetId = id;
    }
    CfObjectImplMove::onTargetChanged(id);
}

// Counts the enemies that aim at the character. Returns 1 when there are more than before, and plays a sound for the
// first one.
int cf::CfObjectImplPc::countAttackers()
{
    u32 targetId;
    u32 v = 0;
    u32 prev = mAttackerCount;
    mAttackerCount = 0;
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, cf::CfObjEnumList::ENUM_OPT_ALIVE);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* obj = getObjectActor(
            holder.get()->getObjectAt(i));
        targetId = mActor->mObjectId;
        u32 res = obj->getTargetId();
        if (res == targetId) {
            mAttackerCount++;
        }
    }
    if (mAttackerCount > prev) {
        v = mActor->hasEffect(cf::CCharEffect::SLOT_AIMED_AT);
        mActor->killEffect(cf::CCharEffect::SLOT_AIMED_AT);
        mActor->startEffect(cf::CCharEffect::SLOT_AIMED_AT, nullptr, -1, 0, 0);
        if (v == 0) {
            cf::CfSoundMan::playSound(cf::CfSoundMan::RECORD_COMMON, 0x5c, 0, 0, 1.0f);
        }
        return 1;
    }
    if (mAttackerCount == 0) {
        mActor->killEffect(cf::CCharEffect::SLOT_AIMED_AT);
    }
    return 0;
}

void cf::CfObjectImplPc::createPcEffect(int slot, CfObjectModel* target, int effectId, u16 interval, u8 flags)
{
    if (mPcEffect != nullptr) {
        mPcEffect->createEffect(slot, effectId, interval, flags);
    }
}

// From scenario 0x167 on, character 8 shows no node "core".
void cf::CfObjectImplPc::onModelReady()
{
    CfObjectImplMove::onModelReady();
    mActor->mTarget[0]->mFlags.set(CActParamAnim::ANIM_JUMP_ALONG_SLOPE);
    if (mMoveObject->mDataIndex == cf::CHARA_FIORA_MECHON) {
        if (cf::CfGameManager::getStoryProgress() >= 0x167) {
            mMoveObject->mModel->setNodeVisible("core", 0);
        }
    }
}

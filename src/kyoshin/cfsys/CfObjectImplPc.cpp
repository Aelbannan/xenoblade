#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cfsys/CfObjectImplPc.hpp"
#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/Award.hpp"

#include "monolib/util/MemManager.hpp"
#include <string.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene (CScn*)
#include "monolib/scn/CScn.hpp"        // CScn::getFrameDelta
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CfRes.hpp"

// Sets up the effects and the voice of the character; character 7 gets a manager for its effects (CPcEffect07).
void cf::CfObjectImplPc::initFields()
{
    CfObjectImplMove::initFields();
    getCharEffect()->init(mDriver, mActor);
    mVoice.attachOwner(mActor);
    u32 out14;
    u32 out10;
    u32 outC;
    u32 out8;
    unpackToken(mDriver->mResToken, &out14, &out10, &outC, &out8);
    if (out10 == 7) {
        mPcEffect = new (CfRes::getHeapHandle())
            cf::CPcEffect07(static_cast<cf::CfObjectActor*>(mDriver));
    }
    if (mActor->mDataIndex == cf::CHARA_SHULK) {
        cf::CArtsSet* p = mActor->getArtsSet();
        p->mActiveRow = 0;
        mActor->stopEffect(0x27);
    }
}

void cf::CfObjectImplPc::resetFull()
{
    if (mPcEffect != nullptr) {
        delete mPcEffect;
        mPcEffect = nullptr;
    }
    CfObjectImplMove::resetFull();
}

// Reacts to a change of the battle state: starts the effects of the character that are still missing, handles falling,
// getting up and death, and counts the enemies again.
void cf::CfObjectImplPc::onBattleChange()
{
    CfObjectImplMove::onBattleChange();
    // Characters whose arts depend on the battle state.
    u16 id = mActor->mDataIndex;
    if (id == 1) {
        if (mActor->isStatusActive(0xea)) {
            if (mActor->getTpRatio() < 1.0f) {
                mActor->clearStatusId(0xea);
            }
        }
    } else if (id == 2) {
        // Alone on the party side with nobody in list 3.
        if ((int)cf::CBattleManager::getInstance()->mActorList2.size() == 1 &&
            (int)cf::CBattleManager::getInstance()->mActorList3.size() == 0) {
            if (mActor->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) {
                mActor->clearStatusId(cf::BATTLE_STATUS_GUARD_STANCE);
            }
        }
    } else if (id == 5) {
        if (mActor->getTpRatio() >= 1.0f &&
            !mActor->isStatusActive(0xf1) && mActor->hasActorStatus(cf::ACTOR_STATE_BATTLE)) {
            cf::CAIActionSlot slot;
            slot.entry.mType = cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_1;
            slot.mArtsSlot = 0;
            slot.mDelay = 0.0f;
            slot.entry.flags = 0;
            slot.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
            mActor->ringPrepend(&slot);
        }
        if ((int)cf::CBattleManager::getInstance()->mActorList2.size() == 1 &&
            (int)cf::CBattleManager::getInstance()->mActorList3.size() == 0) {
            if (mActor->isStatusActive(cf::BATTLE_STATUS_RECAST_STANCE)) {
                mActor->clearStatusId(cf::BATTLE_STATUS_RECAST_STANCE);
            }
        }
    } else if (id == 7) {
        if (mActor->getTpRatio() >= 1.0f && mActor->hasActorStatus(cf::ACTOR_STATE_BATTLE) &&
            !mActor->isStatusActive(cf::BATTLE_STATUS_FULL_TP)) {
            mActor->clearHeldStatus();
            cf::CBattleManager::getInstance()->clearEventNotify(mActor, cf::BATTLE_STATUS_FULL_TP);
        } else if (mActor->getTpRatio() < 1.0f) {
            if (mActor->isStatusActive(cf::BATTLE_STATUS_FULL_TP)) {
                cf::CBattleManager::getInstance()->clearActorStatus(mActor, cf::BATTLE_STATUS_FULL_TP);
            }
        }
        // Count how many of the three player slots requested each slot effect,
        // and clear the statuses of those nobody requested.
        int counts[6] = {0, 0, 0, 0, 0, 0};
        u32 statusIds[6] = {cf::BATTLE_STATUS_ELEMENT_AURA_ELECTRIC, cf::BATTLE_STATUS_ELEMENT_AURA_FIRE,
            cf::BATTLE_STATUS_ELEMENT_AURA_ICE, cf::BATTLE_STATUS_ELEMENT_AURA_WIND, cf::BATTLE_STATUS_ELEMENT_AURA_EARTH,
            cf::BATTLE_STATUS_ELEMENT_AURA_WATER};
        for (int i = 0; i < 3; i++) {
            switch (CPcEffect07::getType(i)) {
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
            if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0 &&
                findEneByDataId(0x9c5)) {
                CfEnumListHolder members;
                members.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                if (members.get()->mObjList.mCount == 0) {
                    // No other actors queued: drop every player into the
                    // battle-start state.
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
            // Revive gates: no queued actors, the actor is not player 0,
            // its paired object reports a live target, and player 0 is in
            // out of battle or being revived with neither scene flag set.
            if (cf::CBattleManager::getInstance()->mActorList3.size() == 0 &&
                mActor != cf::CfGameManager::getPlayer(0) &&
                mActor->mTarget[0] != nullptr && mActor->mTarget[0]->hasReachedEnd(0) != 0) {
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
            // Out of HP and not down yet.
            if (mActor->hasActorStatus(cf::ACTOR_STATE_HP_GONE)) {
                mActor->startAct(cf::ACTION_DEFEATED, 0, -1, 1);
                if (mActor->mTarget[0] == nullptr) {
                    mActor->setActorStatus(cf::ACTOR_STATE_DEFEATED);
                }
                return;
            }
            mActor->setActorStatus(cf::ACTOR_STATE_HP_GONE);
            if (mActor->getStatusTable() != nullptr) {
                if (mActor->getStatusTable()->TestBit(0x65) == 0) {
                    mActor->setTensionLevel(TENSION_LOWEST);
                }
            }
            // Everybody else in tension state 4 loses it, down to half a stage.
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
                cf::CBattleManager::getInstance()->spreadChainArtsHits(mActor, nullptr, nullptr);
                cf::CBattleManager::getInstance()->unregisterBattleActor(mActor);
                CfEnumListHolder party;
                party.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                s32 value;
                f32 rate;
                if (mActor->getStatusTable() != nullptr) {
                    if (mActor->getStatusTable()->GetSum(0x48, &value)) {
                        for (u32 i = 0; i < party.get()->mObjList.mCount; i++) {
                            cf::CfObjectActor* other = getObjectActor(party.get()->getObjectAt(i));
                            s32 percent = value * cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, other, nullptr);
                            other->addHpRatio(0.01f * percent);
                        }
                    }
                }
                for (u32 i = 0; i < party.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* other = getObjectActor(party.get()->getObjectAt(i));
                    if (other->getStatusTable() == nullptr) {
                        continue;
                    }
                    cf::CBattleStateEntry eff;
                    if (other->getStatusTable()->QuerySumFloat(5, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.mValue = value;
                        eff.mTimeLeft = rate;
                        eff.mId = cf::BATTLE_STATUS_STR_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff, 5);
                    }
                    if (other->getStatusTable()->QuerySumFloat(8, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.mValue = value;
                        eff.mTimeLeft = rate;
                        eff.mId = cf::BATTLE_STATUS_STR_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff, 0);
                        eff.mId = cf::BATTLE_STATUS_ARM_PHY_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff, 8);
                    }
                    if (other->getStatusTable()->QuerySumFloat(0x18, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.mValue = value;
                        eff.mTimeLeft = rate;
                        eff.mId = cf::BATTLE_STATUS_EVASION_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff, 0x18);
                    }
                    if (other->getStatusTable()->QuerySumFloat(0x9a, &value, &rate)) {
                        memset(&eff, 0, sizeof(eff));
                        eff.mValue = value;
                        eff.mTimeLeft = rate;
                        eff.mId = cf::BATTLE_STATUS_AGI_UP;
                        cf::CBattleManager::getInstance()->applySelfEvent(other, &eff, 0x9a);
                    }
                    if (other->getStatusTable()->GetSum(0x62, &value)) {
                        if (party.get()->mObjList.mCount == 1) {
                            cf::CBattleManager::getInstance()->mPartyGauge.addClamped(value);
                        }
                    }
                }
            }
        }
    }
L_recount:
    battleActorRecount();
    if (mPcEffect != nullptr) {
        mPcEffect->tick();
    }
}

// Looks after the battle target: takes the one of the player or the next in the list, and drops it when the character
// can not fight.
void cf::CfObjectImplPc::sweepMoveEffects()
{
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }
    if (gmScene->getFrameDelta() == 0.0f) {
        return;
    }
    // mActor is read again at every use, a local changes the code.
    if (mActor->getTargetId() != 0) {
        // The target is gone: only an object that is still there and not dead is kept.
        cf::CfObjectActor* obj = getObjectActor(findObjectById(mActor->getTargetId()));
        if (obj == nullptr || obj->isVisible() == 0 ||
            (obj->isDead() != 0 && (obj->mKindFlags & cf::CfObject::KIND_PC) == 0)) {
            changeTarget(0);
            mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
        }
    } else if (mActor->getTargetId() == 0) {
        mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
    }

    if (mActor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0) {
        return;
    }
    if (mActor->hasActorStatus(cf::ACTOR_STATE_TARGET_DEFEATED) == 0 &&
        mActor->hasActorStatus(cf::ACTOR_STATE_NO_TARGET) == 0) {
        return;
    }

    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE_2, 0);
    ml::CVec3* startPos = getPosVector();
    holder.get()->sortEntriesByDistance(startPos);
    if (holder.get()->mObjList.mCount != 0) {
        changeTarget(holder.get()->findFirstCleanObjectId());
        // Back up from the embedded CfObjectMove entry to the owning actor.
        cf::CfObjectActor* target =
            static_cast<cf::CfObjectActor*>(holder.get()->getObjectAt(0));
        mActor->addHate(target, 0.0f, 0.0f,
                              0.0f);
    } else {
        // Empty list: chase the player's current target instead.
        cf::CfObjectPc* player = getCfObjectPc(cf::CfGameManager::getPlayer(0));
        cf::CfObjectActor* tgt = getObjectActor(findObjectById(player->getTargetId()));
        if (tgt != nullptr && tgt->isDead() == 0 &&
            tgt->hasActorStatus(cf::ACTOR_STATE_FIGHTS) != 0) {
            changeTarget(player->getTargetId());
            if (mActor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) == 0) {
                mActor->clearTrailer();
            }
        } else {
            // Shared tail: a cast picks a full state reset + target bounce,
            // otherwise being in battle replays the landing dispatch.
            if (mActor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) != 0) {
                mActor->ring.queue.clear();
                mActor->clearTrailer();
                mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
            } else if (mActor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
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
void cf::CfObjectImplPc::driveRequest(CActParamAnim* src, const CfMoveParam* moveParam)
{
    IEffectAct* partner = nullptr;
    cf::CfObjectActor* actor = mActor;
    u8 type = moveParam->mTypeFlags & 0x7F;    // effect type
    u8 lock = (moveParam->mTypeFlags >> 7) & 1; // passed to setScaleLocked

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

    if (moveParam->mMode == 0) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createCommonEffect(moveParam->mEffectId));
        if (eff != nullptr) {
            eff->setCaster(actor, partner);
            eff->setScaleLocked(lock);
            if (mDriver->mModel != nullptr) {
                eff->setScale(&mDriver->mModel->mScale);
            }
        }
    } else if (moveParam->mMode == 2) {
        cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(moveParam->mEffectId, 0));
        if (eff != nullptr) {
            eff->setCaster(actor, partner);
            eff->setScaleLocked(lock);
            if (mDriver->mModel != nullptr) {
                eff->setScale(&mDriver->mModel->mScale);
            }
        }
    } else if (moveParam->mMode == 1) {
        cf::CfObjectEff* eff = nullptr;
        if (type == 1) {
            cf::CActorMove* stats = mActor->getMoveAt(mActor->getMoveIndex());
            if ((stats != nullptr && ((stats->mFlags[0].flags & cf::CActorMove::RESULT_HIT) || (stats->mFlags[1].flags & cf::CActorMove::MOVE_EVENT))) ||
                (stats == nullptr && actor->mDataIndex == cf::CHARA_RIKI && moveParam->mEffectId == 0x6B)) {
                eff = actor->createEffect(moveParam->mEffectId);
                if (eff != nullptr) {
                    eff->setCaster(actor, partner);
                    eff->setScaleLocked(lock);
                    if (mDriver->mModel != nullptr) {
                        eff->setScale(&mDriver->mModel->mScale);
                    }
                }
            }
        } else {
            eff = actor->createEffect(moveParam->mEffectId);
            if (eff != nullptr) {
                eff->setCaster(actor, partner);
                eff->setScaleLocked(lock);
                if (mDriver->mModel != nullptr) {
                    eff->setScale(&mDriver->mModel->mScale);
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
// function. All ways out share the sound of the landing.
void cf::CfObjectImplPc::dispatchRequest(CActParamAnim* src, const CfMoveReqParam* reqParam)
{
    cf::CActorMove* res;
    cf::CAttackParam* sub;
    CfObjectImplMove::dispatchRequest(src, reqParam);
    if (src != mDriver->mTarget[0]) {
        return;
    }
    if (reqParam->mMode == CfMoveReqParam::CF_MOVE_REQUEST_MODE_PC_DISPATCH_COMMAND) {
        do {
            // Fired for every mode-0x12 event regardless of which command matches.
            cf::CfObjectActor* actor = mActor;
            actor->clearObjFlags(~cf::ACTOR_WANTS_BATTLE_END);

            if (strcmp(reqParam->mName, "INPUT") == 0) {
                if (mActor == cf::CfGameManager::getPlayer(0)) {
                    break;
                }
                // State machine must sit in states 7..9 and no cancel flags set.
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
                static_cast<cf::CtrlPc*>(mActor->getController())->dispatchPadAction(5);
                break;
            }

            if (strcmp(reqParam->mName, "ENCO") == 0) {
                cf::CfObjectActor* res = getObjectActor(findObjectById((int)actor->trailer.mTargetId));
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
                cf::CBattleManager::getInstance()->applyTensionEvent(mActor, res, 6, 0);
                cf::CfGameManager::addAffinity(mActor->mDataIndex,
                                                       res->mDataIndex, 0x14);
                if (res->hasActorStatus(cf::ACTOR_STATE_BATTLE) || res->hasActorStatus(cf::ACTOR_STATE_ATTACK)) {
                    res->startAct(cf::ACTION_COMMAND, 0, 6, 1);
                }
                if (mActor->getStatusTable() == nullptr) {
                    break;
                }
                s32 value;
                // Character 1 also hands the target statuses 0x5f and 0x58-0x5a.
                if (mActor->mDataIndex == cf::CHARA_SHULK && res->getStatusTable() != nullptr) {
                    f32 effF;
                    if (res->getStatusTable()->QuerySumFloat(0x2f, &value, &effF)) {
                        cf::CBattleStateEntry eff;
                        memset(&eff, 0, sizeof(eff));
                        eff.mId = cf::BATTLE_STATUS_MAX_HP_UP;
                        eff.mValue = value;
                        eff.mTimeLeft = effF;
                        eff.mGroup = 0x2e;
                        cf::CBattleManager::getInstance()->applySelfEvent(res, &eff, 0x2e);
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
                if (mActor->getStatusTable()->GetSum(0x43, &value)) {
                    if (res->isDead() == 0) {
                        // Heal by a percentage of the maximum, scaled by the battle rate.
                        s32 amount = value * (res->getMaxHp() / 100.0f);
                        amount *= cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, res, nullptr);
                        res->addHp(amount);
                    }
                }
                if (mActor->getStatusTable()->GetSum(0x60, &value)) {
                    cf::CfGameManager::addAffinity(mActor->mDataIndex, res->mDataIndex, value);
                }
                break;
            }

            if (strcmp(reqParam->mName, "AWAKE") == 0) {
                // Like +7 but drives the arts container with ids 9 / 0xb and
                // notifies with kind 7 (no duplicated call, no query ladder).
                cf::CfObjectActor* res = getObjectActor(findObjectById((int)actor->trailer.mTargetId));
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
                    cf::CBattleManager::getInstance()->applyTensionEvent(mActor, res, 7, 0);
                }
                cf::CfGameManager::addAffinity(mActor->mDataIndex,
                                                       res->mDataIndex, 0x14);
                break;
            }

            if (strcmp(reqParam->mName, "HELP") == 0) {
                cf::CfObjectActor* res = getObjectActor(findObjectById((int)actor->trailer.mTargetId));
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
                    cf::CBattleManager::getInstance()->applyTensionEvent(mActor, res, 7, 0);
                }
                cf::CfGameManager::addAffinity(mActor->mDataIndex,
                                                       res->mDataIndex, 0x14);
                break;
            }

            if (strcmp(reqParam->mName, "REVIVE") == 0) {
                // Damage of 100 HP, less with skill 0x7A; it goes into the party gauge.
                if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
                    return;
                }
                cf::CfObjectActor* res = getObjectActor(findObjectById((int)actor->trailer.mTargetId));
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
                s32 dmg = 100;
                if (mActor->getStatusTable() != nullptr) {
                    s32 damageCut;
                    if (mActor->getStatusTable()->GetSum(0x7a, &damageCut)) {
                        dmg = 100 - damageCut;
                    }
                }
                cf::CBattleManager::getInstance()->mPartyGauge.addClamped(-dmg);
                cf::CfGameManager::addAffinity(mActor->mDataIndex,
                                                       res->mDataIndex, 0x14);
                CCharVoiceMan::enqueueGaugeResultVoice(mActor, res);
                tickAwardCounter23();
                break;
            }

            if (strcmp(reqParam->mName, "REVIVE_ME") == 0) {
                break;
            }

            if (strcmp(reqParam->mName, "REVIVE_END") == 0) {
                // Chain-gauge accumulation over all three players.
                if ((mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_KILLED_BY_GROUND) != 0) {
                    return;
                }
                if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
                    return;
                }
                f32 total = 0.15f;
                if (mActor->isStatusActive(0xc4)) {
                    cf::CBattleStateEntry* p = mActor->findStatusEntry(0xc4);
                    total = 0.01f * (f32)p->mValue + total;
                }
                if (mActor->getStatusTable() != nullptr) {
                    for (s32 i = 0; i < 3; i++) {
                        cf::CfObjectActor* player = getObjectActor(cf::CfGameManager::getPlayer(i));
                        if (player != nullptr) {
                            s32 percent;
                            if (player->getStatusTable()->GetSum(0x49, &percent)) {
                                total += percent / 100.0f;
                            }
                        }
                    }
                }
                mActor->addHp(total * mActor->getMaxHp());
                break;
            }

            if (strcmp(reqParam->mName, "FISHING") == 0) {
                // Summon command: resolve the summonable via RTTI, refresh its
                // gauge display, then pick a handler from the copied entry table
                // indexed by the current battle id.
                cf::CfObjectImplPc* dc = dynamic_cast<cf::CfObjectImplPc*>(
                    mActor->mImpl);
                if (dc == nullptr) {
                    return;
                }
                cf::CfObjectActor* obj = getObjectActor(findObjectById(dc->getActTargetId()));
                if (obj == nullptr) {
                    break;
                }
                if (obj->isStatusActive(0x116) == 0) {
                    obj->addHp(-1.0f);
                }
                if (mActor->mObjectId == 0) {
                    obj->setTargetId(mActor->mObjectId);
                    obj->addHate(mActor, 10.0f,
                               0.0f, 0.0f);
                }
                if (cf::CBattleManager::getInstance()->isBattleMember(obj) == 0) {
                    obj->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
                }
                u32 tbl[9] = {0, 0x3D, 0x3D, 0x3D, 0x3D, 0x3D, 0x3D, 0x49, 0x43};
                if (mActor->mDataIndex > 8) {
                    break;
                }
                CTaskGameEff::bindIndexedEffect(tbl[mActor->mDataIndex], obj);
                break;
            }
        } while (0);
    }
    // Shared tail: when the event targets the player's own battle object in
    // mode 0x12 with command +1 while battle state is 4, replay the landing
    // sound through the resolved actor info record.
    if (mActor != cf::CfGameManager::getPlayer(0)) {
        return;
    }
    if (reqParam->mMode != CfMoveReqParam::CF_MOVE_REQUEST_MODE_PC_DISPATCH_COMMAND) {
        return;
    }
    if (strcmp(reqParam->mName, "INPUT") != 0) {
        return;
    }
    if (mActor->mDataIndex != cf::CHARA_DUNBAN) {
        return;
    }
    res = mActor->getMove();
    sub = res->mArts;
    cf::CtrlObjectParamArtsBlock* info = CtrlObjectParamWork::getCharEntry(mActor->mDataIndex)->equip.getStats(5);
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
    CUICfManager::queueZealMenu(4, 1.0f);
}

// Player side of the move-state transition: queues state 0x1B instead when a
// chain-0x2F transition finds the 0x200000 bit set, keeps the two attached
// parts in step with the body, runs the shared driver, then does the
// player-only work of the new state.
void cf::CfObjectImplPc::driveTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 chainId, u32 extraParam)
{
    cf::CfObjectMove& move = *mActor;
    if (src != move.mTarget[0]) {
        return;
    }
    if (chainId == 0x2f) {
        if (move.checkObjFlags(0x200000) != 0) {
            mActor->clearObjFlags(0x200000);
            mActor->startAct(cf::ACTION_COMMAND, 0, 6, 1);
            return;
        }
    }

    // Read before the shared driver can change it; gates state 0x1E below.
    int flagged = mActor->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY);

    // Attached parts: same anim chain and slot as the body; a part in another
    // move state is moved over first.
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

    CfObjectImplMove::driveTransition(src, kind, rec, chainId, extraParam);
    switch (kind) {
    case cf::ACTION_IDLE:
        // States 0xC-0xE of characters 2 and 5 last as long as their status.
        if (mActor->getMoveState() == 0xc) {
            switch (mActor->mDataIndex) {
            case cf::CHARA_REYN:
                if (mActor->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE) == 0) {
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                }
                break;
            case cf::CHARA_SHARLA:
                if (mActor->isStatusActive(cf::BATTLE_STATUS_RECAST_STANCE) == 0) {
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                }
                break;
            }
        } else if (mActor->getMoveState() == 0xd) {
            switch (mActor->mDataIndex) {
            case cf::CHARA_SHARLA:
                if (mActor->isStatusActive(0xf0) == 0) {
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                }
                break;
            }
        } else if (mActor->getMoveState() == 0xe) {
            switch (mActor->mDataIndex) {
            case cf::CHARA_SHARLA:
                if (mActor->isStatusActive(0xf1) == 0) {
                    mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                }
                break;
            }
        }
        break;
    case cf::ACTION_COMMAND:
        mChainPick.reset();
        break;
    case cf::ACTION_ATTACK:
    case cf::ACTION_DEFEATED:
    case cf::ACTION_BATTLE_END:
    case cf::ACTION_FALL_DOWN:
    case cf::ACTION_BREAK_OFF:
        CfSoundMan::stopSlotByMode(0, 0x1bb, 0);
        break;
    case cf::ACTION_CAST:
        cf::CfSoundMan::playActorSound(0, 0x1bb, 0, 0, 1.0f);
        break;
    case cf::ACTION_JUMP:
        if (mActor->mTarget[0] != nullptr && (mActor->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) {
            mActor->setActorStatus(cf::ACTOR_STATE_JUMP);
            CCharVoiceMan::enqueuePcActionVoice(getObjectActor(mDriver));
        }
        break;
    case cf::ACTION_KNOCK_BACK:
        cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, 0x14, 0);
        break;
    case cf::ACTION_BLOWN_AWAY:
        // Unless status 0x1A was set: tension stage 4 falls to the middle of
        // stage 3, stage 1 to 0; any other stage notifies 0x13.
        if (flagged == 0) {
            if (mActor->getTensionLevel() == TENSION_HIGHEST) {
                mActor->setTensionLevel(TENSION_HIGH);
                s32 length = mActor->getTensionGauge()->getStageLength();
                mActor->setTensionValue(length / 2);
            } else if (mActor->getTensionLevel() == TENSION_LOW) {
                mActor->setTensionLevel(TENSION_LOWEST);
            } else {
                cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, 0x13, 0);
            }
        }
        break;
    }
}

// Enters all enemies in reach into the hate table and, when the character has no target, gives it the first free one or
// that of the leader.
void cf::CfObjectImplPc::sweepReposition()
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
        listId = holder.get()->findFirstCleanObjectId();
    }
    if (mActor->getTargetId() == 0) {
        mActor->setTargetId(listId);
        if (mActor->getTargetId() == 0) {
            cf::CfObjectActor* pobj = getObjectActor(
                findObjectById(getCfObjectPc(cf::CfGameManager::getPlayer(0))->getTargetId()));
            if (pobj == nullptr || pobj->hasActorStatus(cf::ACTOR_STATE_FIGHTS) == 0) {
                return;
            }
            mActor->setTargetId(pobj->mObjectId);
            mActor->addHate(pobj, 0.0f, 0.0f, 0.0f);
        }
    }
    battleStartEffects();
    findTarget();
}

// Statuses the player starts a battle with, once per battle (status 0x80000000
// marks it done). Arts 0xae-0xb0 come first, then the equipment effects of the
// status table: one group rolls its chance against mtRand(100), the other is
// certain but needs a target three or more levels above the player.
void cf::CfObjectImplPc::battleStartEffects()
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

    if (mActor->isStatusActive(0xae)) {
        cf::CBattleStateEntry* entry = mActor->findStatusEntry(0xae);
        mActor->addTension(entry->mValue);
    }
    cf::CBattleStateEntry eff;
    if (mActor->isStatusActive(0xaf)) {
        cf::CBattleStateEntry* entry = mActor->findStatusEntry(0xaf);
        memset(&eff, 0, sizeof(eff));
        cf::CfObjectActor* player = mActor;
        eff.mGiverId = player->mObjectId;
        eff.mId = cf::BATTLE_STATUS_PHYS_RESIST_UP;
        eff.mValue = entry->mValue;
        eff.mTimeLeft = 30.0f;
        eff.mSource = cf::CBattleStateEntry::SOURCE_STATUS;
        cf::CBattleManager::getInstance()->applyBattleEvent(player, player, &eff, nullptr);
    }
    if (mActor->isStatusActive(0xb0)) {
        cf::CBattleStateEntry* entry = mActor->findStatusEntry(0xb0);
        memset(&eff, 0, sizeof(eff));
        cf::CfObjectActor* player = mActor;
        eff.mGiverId = player->mObjectId;
        eff.mId = cf::BATTLE_STATUS_ETHER_RESIST_UP;
        eff.mValue = entry->mValue;
        eff.mTimeLeft = 30.0f;
        eff.mSource = cf::CBattleStateEntry::SOURCE_STATUS;
        cf::CBattleManager::getInstance()->applyBattleEvent(player, player, &eff, nullptr);
    }
    if (mActor->getStatusTable() == nullptr) {
        return;
    }

    if (mActor->getStatusTable()->TestBit(6)) {
        s32 value = mActor->getStatusTable()->SumValues(6);
        if (value) {
            s32 chance = mActor->getStatusTable()->MaxVal2(6);
            if (chance) {
                f32 time = mActor->getStatusTable()->MaxTime(6);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_STR_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 6);
                }
            }
        }
    }
    if (mActor->getStatusTable()->TestBit(0xe)) {
        s32 value = mActor->getStatusTable()->SumValues(0xe);
        if (value) {
            s32 chance = mActor->getStatusTable()->MaxVal2(0xe);
            if (chance) {
                f32 time = mActor->getStatusTable()->MaxTime(0xe);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_ARM_PHY_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0xe);
                }
            }
        }
    }
    if (mActor->getStatusTable()->TestBit(0x12)) {
        s32 value = mActor->getStatusTable()->SumValues(0x12);
        if (value) {
            s32 chance = mActor->getStatusTable()->MaxVal2(0x12);
            if (chance) {
                f32 time = mActor->getStatusTable()->MaxTime(0x12);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_ETH_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0x12);
                }
            }
        }
    }
    if (mActor->getStatusTable()->TestBit(0x17)) {
        s32 value = mActor->getStatusTable()->SumValues(0x17);
        if (value) {
            s32 chance = mActor->getStatusTable()->MaxVal2(0x17);
            if (chance) {
                f32 time = mActor->getStatusTable()->MaxTime(0x17);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_EVASION_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0x17);
                }
            }
        }
    }
    if (mActor->getStatusTable()->TestBit(0x1c)) {
        s32 value = mActor->getStatusTable()->SumValues(0x1c);
        if (value) {
            s32 chance = mActor->getStatusTable()->MaxVal2(0x1c);
            if (chance) {
                f32 time = mActor->getStatusTable()->MaxTime(0x1c);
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
    if (mActor->getStatusTable()->TestBit(0x26)) {
        s32 value = mActor->getStatusTable()->SumValues(0x26);
        if (value) {
            s32 chance = mActor->getStatusTable()->MaxVal2(0x26);
            if (chance) {
                f32 time = mActor->getStatusTable()->MaxTime(0x26);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_MAX_HP_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0x26);
                }
            }
        }
    }
    if (mActor->getStatusTable()->TestBit(0x31)) {
        s32 value = mActor->getStatusTable()->SumValues(0x31);
        if (value) {
            s32 chance = mActor->getStatusTable()->MaxVal2(0x31);
            if (chance) {
                f32 time = mActor->getStatusTable()->MaxTime(0x31);
                if (time && ml::math::mtRand(100) < chance) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0x31);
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

    if (mActor->getStatusTable()->TestBit(7)) {
        s32 value = mActor->getStatusTable()->SumValues(7);
        if (value) {
            if (mActor->getStatusTable()->MaxVal2(7)) {
                f32 time = mActor->getStatusTable()->MaxTime(7);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_STR_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 7);
                }
            }
        }
    }
    if (mActor->getStatusTable()->TestBit(0xf)) {
        s32 value = mActor->getStatusTable()->SumValues(0xf);
        if (value) {
            if (mActor->getStatusTable()->MaxVal2(0xf)) {
                f32 time = mActor->getStatusTable()->MaxTime(0xf);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_ARM_PHY_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0xf);
                }
            }
        }
    }
    if (mActor->getStatusTable()->TestBit(0x19)) {
        s32 value = mActor->getStatusTable()->SumValues(0x19);
        if (value) {
            if (mActor->getStatusTable()->MaxVal2(0x19)) {
                f32 time = mActor->getStatusTable()->MaxTime(0x19);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_EVASION_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0x19);
                }
            }
        }
    }
    if (mActor->getStatusTable()->TestBit(0x9b)) {
        s32 value = mActor->getStatusTable()->SumValues(0x9b);
        if (value) {
            if (mActor->getStatusTable()->MaxVal2(0x9b)) {
                f32 time = mActor->getStatusTable()->MaxTime(0x9b);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_AGI_UP;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0x9b);
                }
            }
        }
    }
    if (mActor->getStatusTable()->TestBit(0x2e)) {
        s32 value = mActor->getStatusTable()->SumValues(0x2e);
        if (value) {
            if (mActor->getStatusTable()->MaxVal2(0x2e)) {
                f32 time = mActor->getStatusTable()->MaxTime(0x2e);
                if (time) {
                    memset(&eff, 0, sizeof(eff));
                    eff.mValue = value;
                    eff.mTimeLeft = time;
                    eff.mId = cf::BATTLE_STATUS_MAX_HP_UP;
                    eff.mGroup = 0x2e;
                    cf::CBattleManager::getInstance()->applySelfEvent(mActor, &eff, 0x2e);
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

// Ends the statuses 0xEA, 0xF and that of the current art, and clears what belongs to the battle.
void cf::CfObjectImplPc::resetStateDriver()
{
    if (mActor->isStatusActive(0xea) != 0) {
        mActor->clearStatusId(0xea);
    }
    if ((mActor->getMoveAt(0))->mArts != nullptr) {
        if ((mActor->getMoveAt(0))->mArts->mStType != 0) {
            // The local is needed, passing the result on directly changes the code.
            cf::CActorMove* res = mActor->getMoveAt(0);
            stopEndedStatusEffect(res->mArts->mStType);
        }
    }
    if (((mActor->getMoveAt(0))->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) != 0) {
        // Target vanished while the retry flag is set: re-dispatch its id.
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
    blk->clearTrailer();
    // One reference for both calls, two reads of mActor change the code.
    cf::CAIAction& blk2 = *mActor;
    blk2.ring.queue.mSize = 0;
    blk2.ring.queue.mFront = 0;
    mActor->clearAllMoves();
    if (mActor->mDataIndex == cf::CHARA_MELIA) {
        CPcEffect07::dropPending(nullptr);
    }
    if (mActor->isDead() == 0) {
        if (mActor->getTensionLevel() == TENSION_HIGHEST) {
            mActor->setTensionLevel(TENSION_HIGH);
            mActor->setTensionValue(mActor->getTensionGauge()->getStageLength());
        } else if (mActor->getTensionLevel() == TENSION_LOWEST) {
            mActor->setTensionLevel(TENSION_LOW);
            mActor->setTensionValue(mActor->getTensionGauge()->getStageLength());
        }
    }
}

// Starts what belongs to a new status. mActor and the entry are read again at every use, locals change the code.
void cf::CfObjectImplPc::dispatchStart(const cf::CBattleStateEntry* entry)
{
    if (isBattleEventKind1(entry->mId) != 0 && (entry->mGroup == 0 ||
        (entry->mFlags & cf::CBattleStateEntry::FLAG_GROUP_MAIN) != 0)) {
            cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, 0x15, 0);
    }
    switch (entry->mId) {
    case cf::BATTLE_STATUS_FULL_TP:
        mActor->startEffect(0x1a, nullptr, 0x61, 0, 0);
        break;
    }
    switch (entry->mId) {
    case 0xea:
        mActor->playSound(0x66, 0, 0, 1.0f, 30.0f);
        break;
    case 0xf0:
        mActor->playSound(0x66, 0, 0, 1.0f, 30.0f);
        break;
    case cf::BATTLE_STATUS_FULL_TP:
        mActor->playSound(0x66, 0, 0, 1.0f, 30.0f);
        break;
    }
    if (cf::CBattleManager::getInstance()->mChain.HasMemberEntry(mActor) == 0) {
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
                cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, 0x11, 0);
            }
            break;
        }
    }
    // Counted for actors that are already in the chain, too.
    s32 gauge;
    if (mActor->getStatusTable() != nullptr && mActor->getStatusTable()->GetSum(0x63, &gauge) != 0 &&
        isBattleStatusKind3(entry->mId)) {
        cf::CBattleManager::getInstance()->mPartyGauge.addClamped(gauge);
    }
    CfObjectImplMove::dispatchStart(entry);
}

// A status takes hold of the character.
void cf::CfObjectImplPc::dispatchEvent(const cf::CBattleStateEntry* entry)
{
    if (mActor->mTarget[0] == nullptr) {
        return;
    }
    stopStatusEffect(entry->mId);
    switch (entry->mId) {
    case 0xea:
        if (mActor->mDataIndex == cf::CHARA_SHULK) {
            cf::CArtsSet* set = mActor->getArtsSet();
            set->mActiveRow = 0;
        }
        break;
    case cf::BATTLE_STATUS_GUARD_STANCE: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.mDataIndex == cf::CHARA_REYN && sub.mTarget[0]->mMoveState != 0xb) {
            sub.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
        }
        break;
    }
    case cf::BATTLE_STATUS_RECAST_STANCE: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.mDataIndex == cf::CHARA_SHARLA) {
            s32 state = sub.mTarget[0]->mMoveState;
            if (state != 0xb) {
                if (state == 0xc) {
                    sub.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
                } else {
                    sub.mTarget[0]->setMoveState(0xb);
                }
            }
        }
        break;
    }
    case 0xf0: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.mDataIndex == cf::CHARA_SHARLA && sub.mTarget[0]->mMoveState != 0xb) {
            sub.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
            CCharVoiceMan::enqueuePcStateVoice(mActor);
        }
        break;
    }
    case 0xf1: {
        cf::CfObjectMove& sub = *mActor;
        if (sub.mDataIndex == cf::CHARA_SHARLA && sub.mTarget[0]->mMoveState != 0xb) {
            sub.startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
        }
        break;
    }
    case cf::BATTLE_STATUS_PLAY_DEAD:
        if (mActor->isDead() == 0) {
            mActor->startAct(cf::ACTION_REVIVE, 0, -1, 1);
            // Re-dispatch a synthetic 0x93 event (float payload swapped)
            // into the battle manager.
            cf::CBattleStateEntry copy = *entry;
            copy.mId = cf::BATTLE_STATUS_PHYS_ARTS_UP;
            copy.mTimeLeft = 15.0f;
            cf::CBattleManager::getInstance()->runBattleEvent(mActor, &copy, nullptr);
            // Skip when any actor holds a chain entry.
            if (cf::CBattleManager::getInstance()->mActorList3.size() == 0) {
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
    case 0xea:
        mActor->stopSound(0x66, 0);
        break;
    case 0xf0:
        mActor->stopSound(0x66, 0);
        break;
    case cf::BATTLE_STATUS_FULL_TP:
        mActor->stopSound(0x66, 0);
        break;
    }
    CfObjectImplMove::dispatchEvent(entry);
}

// Stops the effect of the status `statusId` unless the character still has it. 0xCF counts as 0xD0 while flag 0x8000 is
// set.
void cf::CfObjectImplPc::stopEndedStatusEffect(u32 statusId)
{
    if (statusId == cf::BATTLE_STATUS_PIERCE_ARMOUR &&
        (mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR) != 0) {
        statusId = cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR;
    }
    if (mActor->isStatusActive((int)statusId) == 0) {
        stopStatusEffect(statusId);
    }
}

// Stops the effect that belongs to a status.
void cf::CfObjectImplPc::stopStatusEffect(u32 statusId)
{
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) {
        return;
    }
    switch (statusId) {
    case 0xee:
        mActor->stopEffect(0x15);
        break;
    case cf::BATTLE_STATUS_HATE_AROUND:
    case 0xf2:
    case 0xf3:
    case 0xf9:
    case 0xfa:
    case 0xfb:
    case cf::BATTLE_STATUS_SURVIVE:
    case 0xfd:
    case 0xfe:
    case cf::BATTLE_STATUS_SURVIVE_2:
    case cf::BATTLE_STATUS_MIN_HATE:
    case 0x102:
    case cf::BATTLE_STATUS_COUNTER_DAMAGE:
    case 0x10b:
    case 0x10c:
        mActor->stopEffect(0x16);
        break;
    case 0xf4:
        mActor->stopEffect(0x18);
        break;
    case 0xf5:
        mActor->stopEffect(0x17);
        break;
    case cf::BATTLE_STATUS_RECAST_STANCE:
    case 0xf0:
    case 0xf1:
        mActor->stopEffect(0x19);
        break;
    case 0xf6:
    case cf::BATTLE_STATUS_ELEMENT_AURA_WIDE:
    case cf::BATTLE_STATUS_FULL_TP:
        mActor->stopEffect(0x1a);
        break;
    case cf::BATTLE_STATUS_REFLECT:
        mActor->stopEffect(0x1b);
        break;
    case cf::BATTLE_STATUS_PLAY_DEAD:
        mActor->stopEffect(0x16);
        break;
    case 0xea:
        mActor->stopEffect(0x27);
        break;
    }
    CfObjectImplMove::stopStatusEffect(statusId);
}

void cf::CfObjectImplPc::syncBattleRoster(u32 id)
{
    if (mActor->mOrderTargetId != 0 && id != 0) {
        mActor->mOrderTargetId = id;
    }
    CfObjectImplMove::syncBattleRoster(id);
}

// Counts the enemies that aim at the character. Returns 1 when there are more than before, and plays a sound for the
// first one.
int cf::CfObjectImplPc::battleActorRecount()
{
    u32 targetId;
    u32 v = 0;
    u32 prev = mBattleActorCount;
    mBattleActorCount = 0;
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE, cf::CfObjEnumList::ENUM_OPT_ALIVE);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* obj = getObjectActor(
            holder.get()->getObjectAt(i));
        targetId = mActor->mObjectId;
        u32 res = obj->getTargetId();
        if (res == targetId) {
            mBattleActorCount++;
        }
    }
    if (mBattleActorCount > prev) {
        v = mActor->hasEffect(0x11);
        mActor->killEffect(0x11);
        mActor->startEffect(0x11, nullptr, -1, 0, 0);
        if (v == 0) {
            cf::CfSoundMan::playActorSound(0, 0x5c, 0, 0, 1.0f);
        }
        return 1;
    }
    if (mBattleActorCount == 0) {
        mActor->killEffect(0x11);
    }
    return 0;
}

void cf::CfObjectImplPc::createPcEffect(int a, CfObjectModel* b, int c, u16 d, u8 e)
{
    if (mPcEffect != nullptr) {
        mPcEffect->createEffect(a, c, d, e);
    }
}

// From scenario 0x167 on, character 8 has no node "core".
void cf::CfObjectImplPc::startDispatch()
{
    CfObjectImplMove::startDispatch();
    mActor->mTarget[0]->mFlags.set(CActParamAnim::ANIM_JUMP_ALONG_SLOPE);
    if (mDriver->mDataIndex == cf::CHARA_FIORA_MECHON) {
        if (cf::CfGameManager::getStoryProgress() >= 0x167) {
            mDriver->mModel->setNodeVisible("core", 0);
        }
    }
}

#include "monolib/core/CView.hpp"

#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/object/CfObjectTbox.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

#include "kyoshin/cfsys/CfObjectImplWalker.hpp"
#include "kyoshin/cf/CtrlBase.hpp"
#include "kyoshin/cf/CtrlNpc.hpp"
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include <monolib/device/CDeviceVI.hpp>
#include <string.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::getCamera (owner)
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/CQuestWindowApi.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CSysWinBuff.hpp"
#include "kyoshin/menu/CMenuKizunagram.hpp"
#include "kyoshin/menu/CMenuQstCnt.hpp"
#include "kyoshin/menu/CMenuQuestLog.hpp"
#include "kyoshin/menu/CMenuTutorialList.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include "kyoshin/menu/CMenuBattleDamage.hpp"
#include "kyoshin/menu/CMenuItemExchange.hpp"
#include "kyoshin/menu/CMenuUpdate.hpp"
#include "kyoshin/CTalkWindow.hpp"

// name-guess: player priority of the talk start and end sounds, inlined at its three call sites. Evidence: its 80.0f
// opens the pool.
u32 getTalkSoundPriority() {
    f32 value = 80.0f;
    return (u32)value;
}

// Resets the walker's battle hook state: notifies the battle manager that
// the owning actor joins a battle, runs the PC-side init, then clears the
// walker's own status fields (six u32s, a byte and a float).
void cf::CfObjectImplWalker::initFields() {
    cf::CBattleManager::getInstance()->setFlag(cf::CBattleManager::BATTLE_FLAG_NO_ATTACK_YET, 1);
    CfObjectImplPc::initFields();
    mTalkId = 0;
    mTalkStep = PARTY_TALK_STEP_0;
    mTalkRow = 0;
    mIsHighReply = 0;
    mTalkPartnerId = 0;
    mHasPresetPartner = 0;
    mIsOpeningTbox = 0;
    mDownTimer = 0.0f;
}

// Per-frame battle-object sync
// through the battle hooks, then walks the presentation/event flags to arm
// the battle-start/stop notifications, syncs the walker state hooks and
// dispatches the battle/talk notifications before the per-frame area update.
void cf::CfObjectImplWalker::updateState() {
    if (mActor != nullptr &&
        *mActor->getRunSpeed() != 0.0f) {
        mActor->setRunSpeed(*mActor->getRunSpeed());
        mActor->setWalkSpeed(
            *mActor->getRunSpeed() * 0.5f);
    }
    if (static_cast<cf::CfObjectMove*>(mObject)->isReady() != 0) {
        if (mActor != nullptr) {
            updateTalkWindow();
            if (gmGameFlags & GAME_FLAG_BIT_23) {
                if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT) == 0) {
                    mActor->lookAtNode(nullptr, "JUhead");
                    mActor->setActorStatus(cf::ACTOR_STATE_IDLE);
                    gmGameFlags &= ~GAME_FLAG_BIT_23;
                }
            }
            if (gmGameFlags & GAME_FLAG_PARTY_TALK) {
                if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT) == 0) {
                    mActor->lookAtNode(nullptr, "JUhead");
                    mActor->setActorStatus(cf::ACTOR_STATE_IDLE);
                    gmGameFlags &= ~GAME_FLAG_PARTY_TALK;
                    CFlagBuffer::updateRecord(QUEST_GOAL_ITEM, 0, 0);
                }
            }
            onBattleChange();
            dispatchBattleSub();
            sweepMoveEffects();
            cf::CtrlBase* cast = dynamic_cast<cf::CtrlBase*>(mActor->getController());
            if (cast != nullptr) {
                if (cast->isTalkRequested() != 0) onTalkRequested();
                if (cast->isBattleRequested() != 0) tryStartBattle();
                if (cast->isTboxRequested() != 0) startTboxOpening();
                if (gmGameFlags & GAME_FLAG_TBOX_OPENING) updateTboxOpening();
            }
            CfObjectImplMove::repositionEffect();
        }
        if (mDriver->mModelData != nullptr) {
            getCharEffect()->update();
            mVoice.updatePosition();
        }
    }
}

cf::CCharEffect* cf::CfObjectImplPc::getCharEffect() { return &mEffect; }

// Per-frame defeat watcher: ends the game when the bound battle object asks
// for it, and while the walker is down either revives it or, once time or the
// party gauge has run out, starts the game over.
void cf::CfObjectImplWalker::onBattleChange() {
    CfObjectImplPc::onBattleChange();
    if (gmPauseFlags & PAUSE_FLAG_BIT_19) return;

    if (mActor->mTarget[0] != nullptr && cf::CfGameManager::testDebugFlag(0x800) == 0 &&
        (mActor->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_FATAL)) {
        // The player's first time here counts as an award.
        cf::CfObjectActor* playerObj = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
        if (mActor == playerObj) {
            if (cf::CfGameManager::getAwardCount(0x82) == 0) {
                cf::CfGameManager::setAwardCount(0x82, 1);
                cf::CfGameManager::queueAward(0x82);
            }
        }
        if (cf::CBattleManager::getInstance() != nullptr) {
            cf::CBattleManager::getInstance()->mPartyGauge.setClamped(0);
        }
        cf::CfGameManager::beginGameOver(1);
    }
    if (mActor->getMaxHp() == 0.0f) return;

    if (mActor->hasActorStatus(cf::ACTOR_STATE_DEFEATED) != 0) {
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0) {
            // Game over after 60 seconds.
            mDownTimer = mDownTimer + gmScene->getFrameDelta();
            f32 frames = (f32)(CDeviceVI::getTargetFramerate() * 0x3c);
            if (mDownTimer >= frames) {
                cf::CfGameManager::beginGameOver(0);
                mDownTimer = 0.0f;
            }
        }
        // Nothing happens to the two actors of a running vision.
        cf::CVisionSub* rec = cf::CBattleManager::getInstance()->getActiveVision();
        if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0 || rec == nullptr ||
            (rec->mTargetId != mActor->mObjectId && rec->mActorId != mActor->mObjectId)) {
            f32 dist = *mActor->getAttackTimer();
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);

            // Out of battle with a party member left: stand up again.
            if (mActor->mTarget[0] != nullptr && mActor->mTarget[0]->hasReachedEnd(0) != 0 &&
                !(mActor->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR) &&
                    !(mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_KILLED_BY_GROUND) &&
                cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_GAME_OVER) == 0 &&
                cf::CBattleManager::getInstance()->mActorList3.size() == 0 &&
                holder.get()->mObjList.mCount != 0) {
                mActor->addHp(1.0f);
                mActor->initTension();
                mActor->startAct(cf::ACTION_REVIVE, 1, -1, 1);
                mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
                cf::CfGameManager::cancelGameOver();
                return;
            }
            if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0) {
                holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_NOT_FALLEN);
                if (dist > 5.0f) {
                    // Nobody can revive the walker: the party gauge is not
                    // full, no helper is left or the battle is over.
                    if (cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue < 0x64 ||
                        holder.get()->mObjList.mCount == 0 ||
                        cf::CBattleManager::getInstance()->mActorList2.size() == 0 ||
                        (mActor->mActorFlags & cf::CActorParam::ACTOR_FLAG_KILLED_BY_GROUND)) {
                        cf::CfGameManager::beginGameOver(0);
                    }
                    if (mActor->mTarget[0] != nullptr &&
                        (mActor->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR)) {
                        cf::CfGameManager::beginGameOver(0);
                    }
                }
            }
        }
    }
    // Back on its feet: the timer starts anew.
    if (mActor->hasActorStatus(cf::ACTOR_STATE_DEFEATED) == 0) {
        mDownTimer = 0.0f;
    }
}

// Looks after the target of the player: drops it when it is gone, takes the nearest one when there is none, and follows
// the target selection.
void cf::CfObjectImplWalker::sweepMoveEffects() {
    if (gmGameFlags & (GAME_FLAG_TALK_EVENT | GAME_FLAG_VISION_EVENT)) return;
    if (gmScene->getFrameDelta() == 0.0f) return;
    u32 targetId = CfObjectSelectorData::getInstance()->getTargetId();
    cf::CfObjectMove* actor =
        static_cast<cf::CfObjectMove*>(findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId()));
    if (targetId != 0) {
        if (actor == nullptr || actor->isVisible() == 0 ||
            ((actor->mKindFlags & cf::CfObject::KIND_NPC) && actor->getTransparency() != 0.0f)) {
            changeTarget(0);
            mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
        } else {
            cf::CfObjectMove* src = getMoveObject(actor);
            if (src != nullptr && src->isModelShown() == 0) {
                changeTarget(0);
                mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
            }
        }
    } else if ((int)targetId == 0) {
        mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
    }

    // Target-query gates: with no query hit the target is attackable and a
    // fresh battle can start; the middle block runs only when the walker's
    // own 0x802 query misses.
    if (mActor->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE) == 0 &&
        ((mActor->hasActorStatus(cf::ACTOR_STATE_TARGET_DEFEATED) != 0 && actor == nullptr) ||
        mActor->hasActorStatus(cf::ACTOR_STATE_NO_TARGET) != 0 ||
         (actor != nullptr && !(actor->mKindFlags & cf::CfObject::KIND_ENE) && !(actor->mKindFlags & cf::CfObject::KIND_PC)))) {
        // New-battle path: enumerate fight-capable actors, feed the walker's
        // selector, then route the first hit to the battle-entry hook.
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE_2, 0);
        holder.get()->sortEntriesByDistance(getPosVector());
        if (holder.get()->mObjList.mCount != 0) {
            if (CfObjectSelectorData::getInstance()->issueRequest(cf::CfObjEnumList::ENUM_TARGET_ENE, 0,
                holder.get()->getObjectIdAt(0)) != 0) {
                changeTarget(CfObjectSelectorData::getInstance()->getTargetId());
            } else {
                mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
            }
        } else if (mActor->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) != 0) {
            mActor->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
        } else if (mActor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
            mActor->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
        }
    }
    // The character follows the selection, or the selection the character.
    if (CfObjectSelectorData::getInstance()->getTargetId() != 0) {
        if (CfObjectSelectorData::getInstance()->getTargetId() != mActor->getTargetId() &&
            mActor->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK) == 0) {
            // During a chain attack the walker needs a move target first.
            if (mActor->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL) == 0 ||
                (cf::CBattleManager::getInstance()->isChainActive() &&
                 mActor->getMove()->mTargetId != 0) ||
                (cf::CBattleManager::getInstance()->mChainState.mState != cf::CChainState::STATE_IDLE &&
                 mActor->getMove()->mTargetId != 0)) {
                changeTarget(CfObjectSelectorData::getInstance()->getTargetId());
            }
        }
    } else if (mActor->getTargetId() != 0 && !(gmGameFlags & GAME_FLAG_TALK_EVENT)) {
        if (CfObjectSelectorData::getInstance()->issueRequest(cf::CfObjEnumList::ENUM_TARGET_ENE, 0,
            mActor->getTargetId()) != 0) {
            if (cf::CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_NO_ATTACK_YET) != 0) {
                findTarget();
            }
        } else {
            changeTarget(0);
            mActor->setActorStatus(cf::ACTOR_STATE_NO_TARGET);
        }
    }
}

// Passes a change of the battle state on to the target selection and to the character.
void cf::CfObjectImplWalker::dispatchBattleSub() {
    cf::CtrlBase* cast = dynamic_cast<cf::CtrlBase*>(mActor->getController());
    if (gmScene->getFrameDelta() != 0.0f && cast != nullptr) {
        if (cast->isNextTargetRequested() != 0) {
            CfObjectSelectorData::getInstance()->requestNextTarget();
        }
        if (cast->isPrevTargetRequested() != 0) {
            CfObjectSelectorData::getInstance()->requestPrevTarget();
        }
        if (cast->isTargetCancelled() != 0) {
            CfObjectSelectorData::getInstance()->fetchResult();
            changeTarget(0);
        }
        if (cast->isTargetRequested() != 0) {
            CfObjectSelectorData::getInstance()->reissueRequest();
        }
        if (cast->isRetargetRequested() != 0) {
            CfObjectSelectorData::getInstance()->reissueRequest();
        }
        cast->vfunc30();
        cast->vfunc34();
        cast->vfunc38();
        cast->vfunc3C();
        cast->vfunc40();
    }
}

// name-guess: the flag buffer is fulfilled and waits for the report.
static inline bool isFlagBufDone(int state) {
    bool done = true;
    if (state != QUEST_STATE_FULFILLED_A && state != QUEST_STATE_FULFILLED_B) done = false;
    return done;
}

void cf::CfObjectImplWalker::updateTalkWindow() {
    {
        // Pick the one talkable NPC in the middle of the screen and show its
        // talk window; close the windows of the others.
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_NPC, 0);
        ml::CVec3* pos = mActor->getPosVector();
        holder.get()->filterInRange(pos, 1, 15.0f);
        holder.get()->filterOnScreen(gmScene, 1);
        ml::CRect16 rect = gmScene->getView(-1)->getScreenClientRect();
        s32 found = 0;
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* item = holder.get()->getEntryAt(i);
            cf::CfObjectMove* src = getMoveObject(item->object);
            if ((gmGameFlags & GAME_FLAG_TALK_EVENT) || (item->mMarks & cf::CfObjEnumList::MARK_REJECTED) ||
                item->mScreenPos.x < (f32)(rect.mSize.x / 4) || item->mScreenPos.x > (f32)(rect.mSize.x / 4 * 3) ||
                found != 0 || src->getTransparency() != 0.0f || src->getAppearAlpha() != 1.0f ||
                src->isVisible() == 0 || src->mTarget[0] == nullptr || src->isModelShown() == 0 ||
                src->mModel == nullptr || gmScene->isFadeInDone() == 0 ||
                (mActor->hasActorStatus(cf::ACTOR_STATE_IDLE) == 0 && mActor->hasActorStatus(cf::ACTOR_STATE_JUMP) == 0)) {
                if (src->checkObjFlags(cf::ACTOR_WANTS_MUTTER) != 0) {
                    CUIWindowManager::closeTalkWhenDone(src->mObjectId);
                    src->clearObjFlags(cf::ACTOR_WANTS_MUTTER);
                }
            } else if (CTalkWindow::isActive() == 0) {
                src->setObjFlags(cf::ACTOR_WANTS_MUTTER);
                found = 1;
            }
        }
    }

    if (!(gmGameFlags & GAME_FLAG_TALK_EVENT)) return;

    if (!(mActor->mTarget[0]->mFlags.test(CActParamAnim::ANIM_ON_GROUND)) &&
        !(mActor->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER)) {
        // The player left the talk pose: end the talk.
        CUIWindowManager::closeAll(1, 0);
        mActor->lookAtNode(nullptr, "JUhead");
        mActor->setActorStatus(cf::ACTOR_STATE_IDLE);
        gmGameFlags &= ~GAME_FLAG_TALK_EVENT;
        cf::CfObject* actor = findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId());
        if (actor != nullptr) {
            actor->clearObjFlags(cf::ACTOR_WANTS_TALK);
            actor->setObjState(cf::ACTOR_STATE_IDLE);
            actor->setTargetId(0);
            if (actor->mKindFlags & cf::CfObject::KIND_NPC) {
                static_cast<cf::CfObjectModel*>(actor)->lookAtNode(nullptr, "JUhead");
            }
        }
        return;
    }

    int busy = 0;
    if (CUIWindowManager::isBlocking(1) == 0) {
        if (hasAnyFlags(cf::CfObjectImpl::FLAG_PARTY_TALK) != 0) {
            if (stepPartyTalk(mTalkId, 0) != 0) return;
        } else if (hasAnyFlags(cf::CfObjectImpl::FLAG_PARTNER_TALK) != 0) {
            if (advanceBattleStep(0, 0) != 0) return;
        }
    }
    if (getQuestWindow() != 0) return;

    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC | cf::CfObjEnumList::ENUM_NPC |
            cf::CfObjEnumList::ENUM_POINT, 0);
    cf::CfObject* src;
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        src = findObjectById(holder.get()->getObjectIdAt(i));
        if (mActor != src &&
            (src->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0 || src->checkObjFlags(cf::ACTOR_KEEPS_TALK) != 0 || src->checkObjState(cf::ACTOR_STATE_TALK) != 0)) {
            busy = 1;
            break;
        }
    }
    if (busy == 0 && CUIWindowManager::isBlocking(1) == 0) {
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectMove* src = getMoveObject(findObjectById(holder.get()->getObjectIdAt(i)));
            if (src->mObjectFlags & cf::CfObject::OBJ_VISIBLE) {
                src->fadeIn(20.0f);
            }
        }
        cf::CfObject* actor = findObjectById((int)mActor->getTargetId());
        if (actor != nullptr) {
            if (hasAnyFlags(cf::CfObjectImpl::FLAG_QUEST_REPORTED) == 0 && !(gmGameFlags & GAME_FLAG_PARTY_TALK)) {
                CFlagBuffer* buf = CFlagBuffer::buildBySlot(actor->mDataIndex);
                if (buf != nullptr) {
                    if (isFlagBufDone(buf->mFlagMemoryState)) {
                        buf->commit();
                        setObjectFlags(cf::CfObjectImpl::FLAG_QUEST_REPORTED, true);
                        return;
                    }
                    if ((int)buf->mFlagMemoryState == 2) {
                        if (CUIWindowManager::getSelectNum() == 0) {
                            buf->commit();
                        } else {
                            buf->resetThunk();
                        }
                    }
                } else {
                    CFlagBuffer* buf2 = CFlagBuffer::buildCanShow(actor->mDataIndex);
                    if (buf2 != nullptr) {
                        if ((int)CUIWindowManager::getSelectNum() == 1) {
                            buf2->reset();
                        } else {
                            CUIWindowManager::getSelectNum();
                        }
                    }
                }
            } else {
                clearObjectFlags(cf::CfObjectImpl::FLAG_QUEST_REPORTED);
            }
            if (actor->mKindFlags & cf::CfObject::KIND_NPC) {
                cf::CfObjectNpc* npc = static_cast<cf::CfObjectNpc*>(
                    static_cast<cf::CfObjectMove*>(actor)->getNpc());
                if (npc->getRltMeet() != 0) {
                    setGameFlag(npc->getRltMeet() + FLAG_NPC_MEET, 1);
                    awardQuestFlags();
                }
                if (!(gmGameFlags & GAME_FLAG_PARTY_TALK)) {
                    int memberId = mActor->mDataIndex;
                    if (memberId == 8) memberId = 3;
                    CFlagBuffer::updateRecord(QUEST_GOAL_TALK, actor->mDataIndex, memberId);
                }
                CtrlObjectParamWork::setLastTalkNpc(npc->mDataIndex);
            } else if ((actor->mKindFlags & cf::CfObject::KIND_POINT) || (actor->mKindFlags & cf::CfObject::KIND_ATTR)) {
                CFlagBuffer::updateRecord(QUEST_GOAL_TALK_ENEMY, actor->mDataIndex, 0);
            }
        }
        mActor->lookAtNode(nullptr, "JUhead");
        mActor->setActorStatus(cf::ACTOR_STATE_IDLE);
        gmGameFlags &= ~GAME_FLAG_TALK_EVENT;
    }
}

// On a battle-id match on the own battle object, forwards to the walker's
// battle-entry hook and hands the battle object to the manager helper.
void cf::CfObjectImplWalker::onBattleEntry(CActParamAnim* src) {
    if (src == mActor->mTarget[0]) {
        getController();
        cf::CBattleManager::getInstance()->evalBattleTarget(mActor);
    }
}

// The action `kind` of the player starts.
void cf::CfObjectImplWalker::driveTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 chainId,
    u32 extraParam) {
    if (src != mActor->mTarget[0]) return;
    CfObjectImplPc::driveTransition(src, kind, rec, chainId, extraParam);
    switch (kind) {
        case cf::ACTION_BATTLE_START:
            mActor->clearObjFlags(cf::ACTOR_WANTS_TURN);
            CfObjectSelectorData::getInstance()->setRequestParams(cf::CfObjEnumList::ENUM_TARGET_ENE, 0, 0);
            break;
        case cf::ACTION_BATTLE_END:
            mActor->clearObjFlags(cf::ACTOR_DEFEAT_SHOWN);
            mActor->mObjectFlags &= ~cf::CfObject::OBJ_FADE_OUT;
            CfObjectSelectorData::getInstance()->setRequestParams(cf::CfObjEnumList::ENUM_TARGET_ANY,
                    cf::CfObjEnumList::ENUM_OPT_VISIBLE | cf::CfObjEnumList::ENUM_OPT_IN_CONE, 0);
            break;
        case cf::ACTION_ATTACK:
            if (mActor->hasActorStatus(cf::ACTOR_STATE_IDLE) != 0) {
                cf::CBattleManager::getInstance()->registerBattleActor(mActor);
            }
            break;
        case 0x4:
            // Either target query hitting arms the battle-exit notification.
            if (mActor->hasActorStatus(cf::ACTOR_STATE_TALK) != 0 || mActor->hasActorStatus(2) != 0) {
                mActor->setActorStatus(0xE);
                CUIWindowManager::closeAll(1, 0);
            }
            mActor->clearObjFlags(cf::ACTOR_WANTS_BATTLE_START);
            break;
    }
}


// Points the camera at the target and calls the party to the battle.
void cf::CfObjectImplWalker::sweepReposition() {
    if (CfObjectSelectorData::getInstance()->getTargetId() != 0) {
        findTarget();
    }
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_TARGET_DEFEATED);
    mActor->mObjectState->clearObjState(cf::ACTOR_STATE_NO_TARGET);
    cf::CfCam* gm = cf::CfGameManager::getInstance()->getCamera();
    if (gm != nullptr) {
        gm->setFlag(cf::CfCam::CAM_AIM, 1);
        if (CfObjectSelectorData::getInstance() != nullptr) {
            cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(
                findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId()));
            if (obj != nullptr) {
                gm->setLookatSrc(obj->getPosVector());
            }
        }
    }
    // Sweep the party list, pushing each member into the move's fight state.
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_NOT_READY);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObject* obj = findObjectById(holder.get()->getObjectIdAt(i));
        if (obj != cf::CfGameManager::getPlayer(0)) {
            (getObjectActor(obj))->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        }
    }
    // With no battle running, arm the walker's battle-exit notification.
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mActorList3.size() == 0) {
        if (!(mActor->getSelectedMove()->mFlags[1].flags & (cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_TALENT_ARTS))) {
            {
                bool off = getGameFlag(FLAG_TUTORIAL_SUDDEN_COMMU) == 0;
                if (!off) {
                    CUICfManager::queueZealMenu(1, 1.0f);
                    CTaskGameEff::bindIndexedEffect(0xC3, nullptr);
                }
            }
        }
    }
    CfObjectImplPc::sweepReposition();
}

void cf::CfObjectImplWalker::resetStateDriver() {
    mActor->createController(0);
    CfObjectImplPc::resetStateDriver();
}

// Fades out the NPCs around the one that is the target.
void cf::CfObjectImplWalker::hideOtherNpcs() {
    cf::CfObject* v = findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId());
    if (v == nullptr) {
        v = findObjectById((int)mActor->getTargetId());
    }
    if (v == nullptr) return;
    cf::CfObjectMove* mgr = static_cast<cf::CfObjectMove*>(v)->getNpc();
    if (mgr == nullptr) return;

    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC, 0);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectMove* src = getMoveObject(
            findObjectById(holder.get()->getObjectIdAt(i)));
        if (src == mgr) continue;
        if (src->mKindFlags & cf::CfObject::KIND_EVENT) continue;
        if (src->isVisible() == 0) continue;
        src->fadeOut(20.0f);
    }
}

// Puts the character back to its previous position.
static inline void moveToPrevPos(cf::CfObjectMove& move) {
    move.setPos(&move.mTarget[0]->mPrevPos);
}

// The player asks to talk: outside of a battle and of the minutes around 6:00 and 18:00, starts the talk with the
// selected NPC, or touches the selected point. During a talk it goes on to the next line.
void cf::CfObjectImplWalker::onTalkRequested() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mActorList1.size() != 0) return;
    if (gmGameFlags & GAME_FLAG_TALK_EVENT) {
        hideOtherNpcs();
        return;
    }
    u16 h = cf::CfGameManager::getClockHour();
    u16 m = cf::CfGameManager::getClockMinute();
    u32 t = (u32)m + (u32)h * 60;
    if ((0x167 <= t && t <= 0x169) || (0x437 <= t && t <= 0x439)) return;
    if (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_TOUCH_WAIT) return;
    cf::CfObject* actor = findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId());
    if (actor == nullptr) {
        actor = findObjectById((int)mActor->getTargetId());
    }
    if (actor == nullptr) return;
    if (CMenuQstCnt::isCreated() != 0) return;
    cf::CActParamAnimGame* bf = mActor->mTarget[0];
    if (bf != nullptr) {
        if (bf->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) return;
        // Either flag arming lets the battle start.
        if (!(bf->mMoveFlags & cf::CActParamAnimGame::MOVE_ON_GROUND) &&
            !(bf->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER)) return;
    }
    // Talk-source gate: bit 3 of the actor flags selects the talk path.
    u32 kindFlags = actor->mKindFlags;
    bool isNpc = kindFlags & cf::CfObject::KIND_NPC;
    if (isNpc) {
        cf::CfObjectNpc* mgr = static_cast<cf::CfObjectNpc*>(static_cast<cf::CfObjectMove*>(actor)->getNpc());
        if (mgr->getIconType() == 9) return;
        if (mgr->getAppearAlpha() < 1.0f) return;
        if (!(mgr->mObjectFlags & cf::CfObject::OBJ_VISIBLE) || (mgr->mObjectFlags & (cf::CfObject::OBJ_APPEAR | cf::CfObject::OBJ_DISAPPEAR))) return;
        if (gmScene->isFadeInDone() == 0) return;
        if (cf::CfGameManager::isEventActive() != 0) return;
        if (static_cast<cf::CtrlNpc*>(mgr->getController())->isActive() != 0) return;
        if (CMenuQuestLog::isCreated() != 0 ||
            CMenuKizunagram::isCreated() != 0 ||
            CMenuTutorialList::isCreated() != 0 ||
            CSysWinBuff::getInstance() != nullptr) return;
        cf::CfObjectMove& move = *mActor;
        cf::CActParamAnimGame* bsub = move.mTarget[0];
        if (!(bsub->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER)) {
            // Ground-probe from just above the walker's position.
            int blocked = 1;
            ml::CVec3 pos = *move.getPosVector() + ml::CVec3(0.0f, 0.8f, 0.0f);
            if (ScnColi_QueryVertical(&pos, -6.0f, 0.0f, 0x4a05, 0, 0) != 0) {
                if (ScnColi_GetHitNormal(0)->y > 0.0f) {
                    blocked = 0;
                }
            }
            if (blocked != 0) return;
        }
        if (mActor->checkObjFlags(cf::ACTOR_WANTS_TALK) == 0) {
            CUIWindowManager::closeAll(1, 1);
        }
        CMenuUpdate::requestRemove();
        mgr->setObjFlags(cf::ACTOR_WANTS_TALK);
        mgr->setTargetId(mActor->mObjectId);
        cf::CActParamAnimGame* sub = mgr->mTarget[0];
        if (sub != nullptr) {
            if (!sub->mData.mMain.mFlags.test(ACT_FLAG_NO_TALK_VOICE)) {
                if (mgr->mKindFlags & cf::CfObject::KIND_HUMAN_NPC) {
                    mgr->requestVoice(
                        0x1195, -1, 1.0f, 30.0f);
                } else {
                    mgr->playSound(0x65, 0,
                                  getTalkSoundPriority(),
                                  1.0f, 30.0f);
                }
            }
        }
        if (mActor->mTarget[0] != nullptr) {
            mActor->mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_SET_DOWN;
            moveToPrevPos(*mActor);
        }
        gmGameFlags |= GAME_FLAG_TALK_EVENT;
        if (static_cast<cf::CfObjectMove*>(actor)->mTarget[0] != nullptr) {
            mActor->lookAtNode(actor, "JUhead");
        }
        // Clamp the sight-line of every other talk source in the area.
        {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectMove* src = getMoveObject(
                    findObjectById(holder.get()->getObjectIdAt(i)));
                if (src != mgr) {
                    if (src->isVisible() != 0) {
                        src->fadeOut(20.0f);
                    }
                }
            }
            awardCountTalk();
        }
    } else if ((kindFlags & cf::CfObject::KIND_POINT) || (kindFlags & cf::CfObject::KIND_ATTR)) {
        cf::CfObjectPoint* point =
            dynamic_cast<cf::CfObjectPoint*>(actor);
        if (point->getKind() == 0xc) return;
        if (point->mIsGimmick != 0) {
            getGimmickGlobal()->mTouchedObject = actor;
            return;
        }
        if (CMenuQuestLog::isCreated() != 0 ||
            CMenuKizunagram::isCreated() != 0 ||
            CMenuTutorialList::isCreated() != 0 ||
            CSysWinBuff::getInstance() != nullptr) return;
        CMenuUpdate::requestRemove();
        point->setObjFlags(cf::ACTOR_WANTS_TALK);
        gmGameFlags |= GAME_FLAG_TALK_EVENT;
        {
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC, 0);
            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjectMove* talk =
                    getMoveObject(findObjectById(
                        holder.get()->getObjectIdAt(i)));
                if (talk->isVisible() != 0) {
                    talk->fadeOut(20.0f);
                }
            }
        }
    } else if (kindFlags & cf::CfObject::KIND_TBOX) {
        return;
    }
    CUIWindowManager::clearSelectNum();
    mActor->clearObjFlags(cf::ACTOR_WANTS_TALK);
    mActor->setActorStatus(cf::ACTOR_STATE_TALK);
    mActor->clearAttackTimer();
}

// Party talk in three steps: the walker opens it, a party member answers (well or
// badly, depending on their relation) and after a good answer the walker replies.
// The lines come from the pctalk tables. Returns 1 when a line was started, 0
// when the talk is over.
int cf::CfObjectImplWalker::stepPartyTalk(int battleId, int slot) {
    const char* tbl[3] = {"pctalk_01", "pctalk_02", "pctalk_02"};
    CBdat* bdat = CBdat::getInstance();
    if (battleId != 0 && mTalkStep != PARTY_TALK_STEP_3) {
        if (hasAnyFlags(cf::CfObjectImpl::FLAG_PARTY_TALK) == 0) {
            setObjectFlags(cf::CfObjectImpl::FLAG_PARTY_TALK, true);
            mTalkStep = PARTY_TALK_STEP_0;
            mTalkId = battleId;
        }
        BdatHeader* fp = CBdat::getInstance()->getFP(tbl[mTalkStep]);
        if (fp != nullptr && bdat != nullptr) {
            int rowCount = CBdat::getMaxRow(fp);
            switch (mTalkStep) {
            case PARTY_TALK_STEP_0: {
                mHasPresetPartner = slot;
                cf::CfObject* obj = findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId());
                if (obj != nullptr) {
                    obj->setObjState(cf::ACTOR_STATE_TALK);
                }
                for (int i = 0; i < rowCount; i++) {
                    int idx = i + 1;
                    BdatValue cKind = getBdatStringColumnValue(fp, "type", idx);
                    if (cKind.b == battleId) {
                        BdatValue cType = getBdatStringColumnValue(fp, "server", idx);
                        int speakerId;
                        int memberId = mActor->mDataIndex;
                        speakerId = cType.b;
                        if (memberId == 8) memberId = 3;
                        if (memberId == speakerId) {
                            char* col3 =
                                getBdatStringColumnValue(fp, "message", idx).str;
                            CUIWindowManager::createTalk(mActor->mObjectId, col3, 1);
                            mTalkStep++;
                            return 1;
                        }
                    }
                }
                break;
            }
            case PARTY_TALK_STEP_1: {
                if (mHasPresetPartner == 0) {
                    // 86 times out of 100 only one of two groups is asked, picked at
                    // random, otherwise anybody.
                    u32 mask;
                    if (rand() % 100 < 0x56) {
                        mask = (rand() & 1) ? 0x100000 : 0x200000;
                    } else {
                        mask = 0;
                    }
                    CfEnumListHolder holder;
                    holder.get()->startEnumObjects(mask, 0);
                    mTalkPartnerId = holder.get()->findFirstCleanObjectId();
                }
                cf::CfObjectMove* talk =
                    getMoveObject(findObjectById((int)mTalkPartnerId));
                if (talk == nullptr) break;
                int talkIndex = talk->mDataIndex;
                if (talkIndex == 8) talkIndex = 3;
                for (int row = 0; row < rowCount; row++) {
                    int idx = row + 1;
                    BdatValue cKind = getBdatStringColumnValue(fp, "type", idx);
                    if (cKind.b == battleId) {
                        BdatValue cType = getBdatStringColumnValue(fp, "server", idx);
                        int speakerId;
                        int memberId = mActor->mDataIndex;
                        speakerId = cType.b;
                        if (memberId == 8) memberId = 3;
                        if (memberId == speakerId) {
                            BdatValue cFight = getBdatStringColumnValue(fp, "receiver", idx);
                            if (cFight.b == talkIndex) {
                                char* pTime =
                                    getBdatStringColumnValue(fp, "low_receiver", idx).str;
                                // The label ends in the relation number, one or two digits before a colon.
                                s32 digit = (s8)pTime[9] - '0';
                                if ((u8)pTime[0xb] == ':') {
                                    digit = digit * 10 + ((s8)pTime[0xa] - '0');
                                }
                                int hit = getGameFlag(
                                    getFlagInRange(FLAG_RANGE_PC_RELATE, digit + 1));
                                mIsHighReply = 0;
                                if (rand() % 100 < hit * 0.02f * 0.6f + 20.0f) {
                                    mIsHighReply = 1;
                                }
                                char* col5 = getBdatStringColumnValue(
                                    fp, mIsHighReply ? "high_receiver"
                                                        : "low_receiver",
                                    idx).str;
                                CUIWindowManager::createTalk(talk->mObjectId, col5, 1);
                                mTalkRow = idx;
                                mTalkStep++;
                                talk->lookAtNode(mActor, "JUhead");
                                talk->setObjState(cf::ACTOR_STATE_TALK);
                                awardCountReply();
                                return 1;
                            }
                        }
                    }
                }
                break;
            }
            case PARTY_TALK_STEP_2: {
                if (mIsHighReply == 0) break;
                char* col = getBdatStringColumnValue(
                    fp, "high_server", mTalkRow).str;
                CUIWindowManager::createTalk(mActor->mObjectId, col, 1);
                cf::CfObjectMove* talk =
                    getMoveObject(findObjectById((int)mTalkPartnerId));
                if (talk != nullptr) {
                    mActor->lookAtNode(talk, "JUhead");
                }
                mTalkStep++;
                return 1;
            }
            }
        }
    }

    // The talk is over or could not go on: everyone looks away again.
    cf::CfObjectMove* talk =
        getMoveObject(findObjectById((int)mTalkPartnerId));
    if (talk != nullptr) {
        talk->lookAtNode(nullptr, "JUhead");
        talk->setObjState(cf::ACTOR_STATE_IDLE);
    }
    cf::CfObjectMove* talk2 =
        getMoveObject(
            findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId()));
    if (talk2 != nullptr) {
        mActor->lookAtNode(talk2, "JUhead");
    }
    mTalkId = 0;
    mTalkStep = PARTY_TALK_STEP_0;
    mTalkRow = 0;
    mIsHighReply = 0;
    mHasPresetPartner = 0;
    clearObjectFlags(cf::CfObjectImpl::FLAG_PARTY_TALK);
    return 0;
}

// Battle-state gate for the walker: refuses while any battle/event is
// registered or the target is in a flagged time window, then walks the
// talk-source state checks before starting a new battle (notifies the
// source, arms the walker hooks, sweeps the party for sight-line clamps,
// syncs the battle object and resets the walker's state word).
void cf::CfObjectImplWalker::tryStartBattle() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mActorList1.size() != 0) return;
    if (gmGameFlags & (GAME_MASK_EVENT_SCENE | GAME_FLAG_TALK_EVENT | GAME_FLAG_PARTY_TALK)) return;
    cf::CfObject* actor = findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId());
    if (actor == nullptr) return;
    if (CMenuQstCnt::isCreated() != 0) return;
    u16 h = cf::CfGameManager::getClockHour();
    u16 m = cf::CfGameManager::getClockMinute();
    u32 t = (u32)m + (u32)h * 60;
    if ((0x167 <= t && t <= 0x169) || (0x437 <= t && t <= 0x439)) return;

    if (actor->mKindFlags & cf::CfObject::KIND_NPC) {
        cf::CfObjectNpc* mgr = static_cast<cf::CfObjectNpc*>(static_cast<cf::CfObjectMove*>(actor)->getNpc());
        if ((s32)mgr->getIconType() != 2) return;
        if (mgr->getAppearAlpha() < 1.0f) return;
        if (!(mgr->mObjectFlags & cf::CfObject::OBJ_VISIBLE) || (mgr->mObjectFlags & (cf::CfObject::OBJ_APPEAR | cf::CfObject::OBJ_DISAPPEAR))) return;
        if (mgr->checkObjState(cf::ACTOR_STATE_TURNS) != 0) return;
        CUIWindowManager::closeAll(1, 1);
        if (CMenuQuestLog::isCreated() != 0 ||
            CMenuKizunagram::isCreated() != 0 ||
            CMenuTutorialList::isCreated() != 0 ||
            CSysWinBuff::getInstance() != nullptr) return;
        CMenuUpdate::requestRemove();
        mgr->setObjFlags(cf::ACTOR_WANTS_TALK);
        mgr->setTargetId(mActor->mObjectId);
        setObjectFlags(cf::CfObjectImpl::FLAG_PARTNER_TALK, true);
        gmGameFlags |= GAME_FLAG_TALK_EVENT | GAME_FLAG_PARTY_TALK;
        mActor->lookAtNode(actor, "JUhead");

        // Sweep the party list; clamp the sight-line of every talk source
        // except the one we are starting the battle with.
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_ENE | cf::CfObjEnumList::ENUM_NPC, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectMove* src = getMoveObject(
                findObjectById(holder.get()->getObjectIdAt(i)));
            if (src == mgr) continue;
            if (src->isVisible() == 0) continue;
            src->fadeOut(20.0f);
        }
        mActor->setActorStatus(cf::ACTOR_STATE_TALK);
        mActor->clearAttackTimer();
        if (mActor->mTarget[0] != nullptr) {
            mActor->mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_SET_DOWN;
            moveToPrevPos(*mActor);
        }
        // Scan the 9 party members (battle then reserve) for status 0x8F.
        int found = 0;
        int* base = CtrlObjectParamWork::getSlots()->ids.all;
        for (int j = 0; j < 9; j++) {
            if (base[j] != 0 &&
                CtrlObjectParamWork::getCharEntry((u16)base[j])->mStatusTable.TestBit(0x8f) != 0) {
                found = 1;
            }
        }
        if (found != 0) {
            CMenuBattleDamage::filterNotifyDamage(mActor->mObjectId, 0x8f, 9);
        }
    }
    mTalkStep = PARTY_TALK_STEP_0;
}

// Enemy-side battle arts state machine: scans the fight-capable actor list
// for a free talk source, then advances the bdat-driven battle step counter
// (field_388) through its six states. Returns 1 when a step was taken.
int cf::CfObjectImplWalker::advanceBattleStep(int a, int b) {
    // Resolve the global actor and its talk-source manager.
    BdatHeader* npcTable;
    cf::CfObjectMove* mgr =
        static_cast<cf::CfObjectMove*>(findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId()))->getNpc();
    npcTable = ::cf::CfBdat::spFldNpcListFileData;

    int found = 0;
    {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC | cf::CfObjEnumList::ENUM_NPC, 0);
        for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjectMove* talk =
                getMoveObject(
                    findObjectById(holder.get()->getObjectIdAt(i)));
            if (mActor == talk) {
                continue;
            }
            if (talk->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0 || talk->checkObjState(cf::ACTOR_STATE_TALK) != 0) {
                found = 1;
                break;
            }
        }

        if (found == 0 || mgr == nullptr) {
            // Nobody talks any more.
            mActor->lookAtNode(nullptr, "JUhead");
            mActor->setActorStatus(cf::ACTOR_STATE_IDLE);
            gmGameFlags &= ~GAME_FLAG_TALK_EVENT;
            mTalkStep = PARTY_TALK_STEP_5;
        }
    }

    switch (mTalkStep) {
    case PARTY_TALK_STEP_0:
        if (mgr->checkObjState(cf::ACTOR_STATE_TALK) != 0) {
            // First contact: pick the intro line for the actor kind.
            BdatValue talkId = getBdatStringColumnValue(npcTable, "exc_talk_id", mgr->mDataIndex);
            int kind = talkId.b;
            BdatValue col = getBdatStringColumnValue(
                ::cf::CfBdat::spCurExTalkListFileData, "exc_talk1", kind);
            CUIWindowManager::closeAll(1, 1);
            mTalkPartnerId = mgr->mObjectId;
            mTalkRow = kind;
            CUIWindowManager::createTalk(mTalkPartnerId, col.str, 1);
            mgr->playSound(0x65, 0,
                          getTalkSoundPriority(),
                          1.0f, 30.0f);
            mTalkStep++;
        }
        break;
    case PARTY_TALK_STEP_1: {
        CUIWindowManager::createTalk(mTalkPartnerId, "<ex>", 1);
        mTalkStep++;
        mgr->stopSound(0x65, 0);
        break;
    }
    case PARTY_TALK_STEP_2:
        if (CMenuItemExchange::getTabMode() != 0) {
            CUIWindowManager::createTalk(mTalkPartnerId,
                          getBdatStringColumnValue(
                              ::cf::CfBdat::spCurExTalkListFileData, "exc_talk2",
                              mTalkRow).str,
                          1);
            mgr->playSound(0x66, 0,
                          getTalkSoundPriority(),
                          1.0f, 30.0f);
            mTalkStep++;
        } else {
            CUIWindowManager::createTalk(mTalkPartnerId,
                          getBdatStringColumnValue(
                              ::cf::CfBdat::spCurExTalkListFileData, "exc_talk3",
                              mTalkRow).str,
                          1);
            mTalkStep = PARTY_TALK_STEP_5;
        }
        break;
    case PARTY_TALK_STEP_3: {
        // Queue the follow-up event with fixed flags (last arg on stack).
        BdatValue ev = getBdatStringColumnValue(
            npcTable, "present", (int)mgr->mDataIndex);
        CUIWindowManager::createGetItemMulti(ev.h, 0, 0, 0, 0, 1, 0, 1, 0);
        mTalkStep++;
        break;
    }
    case PARTY_TALK_STEP_4:
        CUIWindowManager::createTalk(mTalkPartnerId,
                      getBdatStringColumnValue(
                          ::cf::CfBdat::spCurExTalkListFileData, "exc_talk3",
                          mTalkRow).str,
                      1);
        mTalkStep++;
        break;
    case PARTY_TALK_STEP_5:
        // Reset every battle-step field and drop the local flag bit.
        mTalkId = 0;
        mTalkStep = PARTY_TALK_STEP_0;
        mTalkRow = 0;
        mIsHighReply = 0;
        mTalkPartnerId = 0;
        mHasPresetPartner = 0;
        clearObjectFlags(cf::CfObjectImpl::FLAG_PARTNER_TALK);
        break;
    }
    return 1;
}

// Changes the target of the player.

void cf::CfObjectImplWalker::changeTarget(u32 id) {
    u32 bound = mActor->getTargetId();
    if (bound != id) {
        mActor->setTargetId(id);
        u32 g = CfObjectSelectorData::getInstance()->getTargetId();
        bound = mActor->getTargetId();
        if (bound != g) {
            cf::CfObjectMove& sub = *mActor;
            u32 own = sub.mObjectId;
            bound = sub.getTargetId();
            if (bound != own) {
                mActor->setObjFlags(cf::ACTOR_WANTS_TURN);
            }
        }
        if (id == 0) {
            mActor->clearObjFlags(cf::ACTOR_WANTS_TALK);
        }
        syncBattleRoster(id);
    } else {
        if (id != 0) {
            mActor->mObjectState->clearObjState(cf::ACTOR_STATE_NO_TARGET);
        }
    }
}

// Opens the targeted chest, if there is no battle, no event and no window.
void cf::CfObjectImplWalker::startTboxOpening() {
    cf::CBattleManager* bm = cf::CBattleManager::getInstance();
    if (bm->mActorList1.size() != 0) return;
    if (gmGameFlags & (GAME_MASK_EVENT_SCENE | GAME_FLAG_MAP_JUMP | GAME_FLAG_GIMMICK_JUMP | GAME_FLAG_TBOX_OPENING |
                       GAME_FLAG_TALK_EVENT | GAME_FLAG_VISION_EVENT | GAME_FLAG_PARTY_TALK)) return;
    if (CUIWindowManager::isBlocking(1) != 0) return;
    cf::CfObjectActor* rec = getObjectActor(
        cf::CfGameManager::getPlayer(0));
    if (rec != nullptr) {
        if (rec->mTarget[0] != nullptr &&
            rec->mTarget[0]->mMoveFlags & (cf::CActParamAnimGame::MOVE_FALLING |
                cf::CActParamAnimGame::MOVE_FALLING_DEEP)) {
            return;
        }
        if (rec->isDead() != 0) return;
        if (gmGameFlags & GAME_FLAG_EVENT) return;
    }
    cf::CfObject* found = findObjectById((int)CfObjectSelectorData::getInstance()->getTargetId());
    if (found == nullptr) return;
    if ((found->mKindFlags & cf::CfObject::KIND_TBOX) == 0) return;
    cf::CfObjectTbox* actor = static_cast<cf::CfObjectTbox*>(found);
    CScnItemModel* sub = actor->mModel;
    if (sub != nullptr) {
        sub->setHideWhenCulled(0);
    }
    actor->startAct(0x21, 0, -1, 1);
    actor->syncChildState(1);
    CUIWindowManager::closeAll(1, 0);
    gmGameFlags |= GAME_FLAG_TBOX_OPENING;
    cf::CfGameManager::getInstance()->mOpenTboxId = actor->mObjectId;
    mIsOpeningTbox = 1;
}

// name-guess: whether the player may open the chest (out of battle, input ready).
static inline bool canOpenTbox(cf::CfObjectTbox* obj) {
    bool ok = true;
    cf::CfObjectActor* rec = getObjectActor(cf::CfGameManager::getPlayer(0));
    if (rec == nullptr || rec->isDead() != 0) ok = false;
    else if (obj == nullptr) ok = false;
    else if (gmTestGameFlags(GAME_FLAG_EVENT)) ok = false;
    else if (gmTestGameFlags(GAME_FLAG_MAP_JUMP)) ok = false;
    else if (cf::CfGameManager::isFadeInDone() == 0) ok = false;
    return ok;
}

// While a chest opens: gives up when the player can no longer open it; at the end of the motion shows
// what was in it and counts it for the awards.
void cf::CfObjectImplWalker::updateTboxOpening() {
    if ((gmGameFlags & (GAME_MASK_EVENT_SCENE | GAME_FLAG_TALK_EVENT | GAME_FLAG_VISION_EVENT | GAME_FLAG_PARTY_TALK)) ||
        CUIWindowManager::isBlocking(1) != 0 || mIsOpeningTbox == 0) return;
    if ((gmGameFlags & GAME_FLAG_TBOX_OPENING) == 0) return;
    cf::CfObject* found = findObjectById((int)cf::CfGameManager::getInstance()->mOpenTboxId);
    if (found == nullptr) return;
    if (!(found->mKindFlags & cf::CfObject::KIND_TBOX)) return;
    cf::CfObjectTbox* obj = static_cast<cf::CfObjectTbox*>(found);
    if (!canOpenTbox(obj)) {
        // Give up.
        mIsOpeningTbox = 0;
        if (obj != nullptr && obj->mModel != nullptr)
            obj->mModel->releaseChrAnim(nullptr);
        gmGameFlags &= ~GAME_FLAG_TBOX_OPENING;
        cf::CfGameManager::getInstance()->mOpenTboxId = 0;
    } else {
        cf::CActParamAnimGame* sub = obj->mTarget[0];
        if (sub != nullptr) {
            if (sub->getAttachedAnimTime() == sub->getAttachedAnimLength() - 1.0f) {
                CItemFour::openAreaEventBox(obj->mTbox.mTag, obj->mTbox.mRow);
                CUIWindowManager::createGetItemMulti(&sItemFourBlock, 0);
                gmGameFlags &= ~GAME_FLAG_TBOX_OPENING;
                mIsOpeningTbox = 0;
                // Awards for the number of chests opened.
                if (obj->mTbox.mTag == 2) {
                    u32 c = cf::CfGameManager::getAwardCount(0x6B) + 1;
                    cf::CfGameManager::setAwardCount(0x6B, c);
                    if (c == 10) {
                        cf::CfGameManager::queueAward(0x6B);
                    } else if (c == 0x32) {
                        cf::CfGameManager::queueAward(0x6C);
                    }
                }
                if (obj->mTbox.mTag == 3) {
                    u32 c = cf::CfGameManager::getAwardCount(0x6D) + 1;
                    cf::CfGameManager::setAwardCount(0x6D, c);
                    if (c == 1) {
                        cf::CfGameManager::queueAward(0x6D);
                    } else if (c == 10) {
                        cf::CfGameManager::queueAward(0x6E);
                    } else if (c == 0x32) {
                        cf::CfGameManager::queueAward(0x6F);
                    }
                }
                if (obj->mTbox.mTag >= 2) {
                    u32 c = cf::CfGameManager::getAwardCount(0xBA) + 1;
                    cf::CfGameManager::setAwardCount(0xBA, c);
                    if (c == 0x3E8) {
                        cf::CfGameManager::queueAward(0xBA);
                    }
                }
            }
        }
    }
}

// Start of a battle: raises a low tension of the party, and the skills 0x20, 0x21 and 0x33 may give it a status.
void cf::CfObjectImplWalker::onZealSuccess(u32 flag) {
    // Reset pass over the party records.
    {
        CfEnumListHolder holderA;
        holderA.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
        for (u32 i = 0; i < holderA.get()->mObjList.mCount; i++) {
            cf::CfObjectActor* rec = getObjectActor(
                holderA.get()->getObjectAt((int)i));
            if (rec->getTensionLevel() == TENSION_LOWEST) {
                rec->setTensionLevel(TENSION_LOW);
            }
        }
    }

    // Notify the battle manager of the battle start (variant depends on the
    // caller's flag), then sync the battle object.
    if (flag != 0) {
        cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, 0, 0);
    } else {
        cf::CBattleManager::getInstance()->applyTensionEvent(mActor, nullptr, 1, 0);
    }
    CCharVoiceMan::enqueueBattleBeginVoice(mActor);

    // Effect roll pass.
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        cf::CfObjectActor* rec = getObjectActor(
            holder.get()->getObjectAt((int)i));
        if (rec->getStatusTable() == nullptr) continue;

        s32 effectValue;
        s32 chance;
        f32 effectTime;
        cf::CBattleStateEntry spawn;
        // getStatusTable() is called again for every query.
        cf::CActorParamStatusTable* sub = rec->getStatusTable();
        // Three gated effect broadcasts: two random-chance (0x20/0x21) and
        // one unconditional-query (0x33), then a forced command (0x36).
        // Each broadcast re-sweeps the whole party list (query id passed as
        // the broadcast id, not the effect id in the record).
        if (sub->QuerySumMaxFloat(0x20, &effectValue, &chance, &effectTime) !=
                0 &&
            (s32)ml::math::mtRand(100) < chance) {
            memset(&spawn, 0, sizeof(cf::CBattleStateEntry));
            spawn.mId = cf::BATTLE_STATUS_PHYS_RESIST_UP;
            spawn.mValue = effectValue;
            spawn.mTimeLeft = effectTime;
            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                cf::CfObjectActor* item = getObjectActor(
                    holder.get()->getObjectAt((int)j));
                cf::CBattleManager::getInstance()->applySelfEvent(item, &spawn, 0x20);
            }
        }
        sub = rec->getStatusTable();
        if (sub->QuerySumMaxFloat(0x21, &effectValue, &chance, &effectTime) !=
                0 &&
            (s32)ml::math::mtRand(100) < chance) {
            memset(&spawn, 0, sizeof(cf::CBattleStateEntry));
            spawn.mId = cf::BATTLE_STATUS_ETHER_RESIST_UP;
            spawn.mValue = effectValue;
            spawn.mTimeLeft = effectTime;
            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                cf::CfObjectActor* item = getObjectActor(
                    holder.get()->getObjectAt((int)j));
                cf::CBattleManager::getInstance()->applySelfEvent(item, &spawn, 0x21);
            }
        }
        sub = rec->getStatusTable();
        if (sub->QuerySumFloat(0x33, &effectValue, &effectTime) != 0) {
            memset(&spawn, 0, sizeof(cf::CBattleStateEntry));
            spawn.mId = cf::BATTLE_STATUS_ATTACK_SPEED_UP;
            spawn.mValue = effectValue;
            spawn.mTimeLeft = effectTime;
            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                cf::CfObjectActor* item = getObjectActor(
                    holder.get()->getObjectAt((int)j));
                cf::CBattleManager::getInstance()->applySelfEvent(item, &spawn, 0x33);
            }
        }
        sub = rec->getStatusTable();
        if (sub->GetSum(0x36, &effectValue) != 0) {
            for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                cf::CfObjectActor* item = getObjectActor(
                    holder.get()->getObjectAt((int)j));
                item->addTension(effectValue);
            }
        }
    }
}

void cf::CfObjectImplWalker::onZealFail() {}

cf::CfObjectImplWalker::~CfObjectImplWalker() {}

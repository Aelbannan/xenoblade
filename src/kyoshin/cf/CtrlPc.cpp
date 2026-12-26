// kyoshin/cf/CtrlPc: cf::CtrlPc (CtrlPc.hpp), the pad controller of a party
// member. Its subclasses have their own files, CtrlPad.cpp and CtrlRemote.cpp.
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"

#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp" // getCfObjectPc
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CArtsParam.hpp" // artsFlatIndex
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/CUIBattleManager.hpp" // getObjectActor
#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

cf::CtrlPc::CtrlPc(CfObjectMove* owner, int controllerKind)
    : CtrlAct(owner), mMovePc(this, owner), mPad(nullptr), mControllerKind(controllerKind) {
    mPad = CfGameManager::getCurrentPad();
    if (owner != nullptr) {
        mStartPos = *owner->getPosVector();
    } else {
        mStartPos = ml::CVec3::zero;
    }
}

cf::CtrlPc::~CtrlPc() {
    mMovePc.releaseWalkers();
}

// Update of a party member the player does not steer: runs its actions in battle, follows the
// leader otherwise.
void cf::CtrlPc::updateInput() {
    mInputFlags = 0;
    cf::CfObjectPc* obj = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    if (((gmGameFlags & GAME_FLAG_REALTIME_EVENT) | (gmGameFlags & GAME_FLAG_EVENT_SEQUENCE)) != 0) {
        return;
    }
    int dispatched = 0;
    if (player() != nullptr && (player()->hasActorStatus(cf::ACTOR_STATE_IDLE) | player()->hasActorStatus(cf::ACTOR_STATE_JUMP)) &&
        !player()->hasActorStatus(cf::ACTOR_STATE_HELD) &&
        !player()->isStatusActive(cf::BATTLE_STATUS_BIND) &&
        !player()->isStatusActive(cf::BATTLE_STATUS_NO_MOVE) &&
        obj->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) && !obj->hasActorStatus(cf::ACTOR_STATE_NO_TARGET) &&
        cf::CBattleManager::getInstance()->isBattleMember(obj)) {
        player()->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
    }

    if (player()->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) != 0 && obj->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) &&
        !obj->hasActorStatus(cf::ACTOR_STATE_COMMAND) && !player()->isDead()) {
        mInputFlags |= INPUT_BATTLE_START;
    }

    if (player()->mTarget[0] != nullptr) {
        if (player()->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY)) {
            // A member that is blown away keeps the height it has now.
            cf::CActParamAnimGame* t = player()->mTarget[0];
            if ((t->getMoveFlags() & cf::CActParamAnimGame::MOVE_FIXED_LEVEL) == 0) {
                t->mMoveFlags |= cf::CActParamAnimGame::MOVE_FIXED_LEVEL;
                f32 y = player()->getPosVector()->y;
                player()->mTarget[0]->mFixedLevelY = y;
            }
        } else if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
            // Let go of the fixed height again.
            if (player()->mTarget[0]->mMoveFlags.test(cf::CActParamAnimGame::MOVE_FIXED_LEVEL) &&
                (player()->mTarget[0]->mFlags.test(CActParamAnim::ANIM_ON_GROUND) ||
                    player()->mTarget[0]->mMoveFlags.test(cf::CActParamAnimGame::MOVE_IN_WATER))) {
                player()->mTarget[0]->mMoveFlags.clear(cf::CActParamAnimGame::MOVE_FIXED_LEVEL);
            }
        }
    }

    if (player() != nullptr && player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
        decideAction();
        runNextAction();
        handleMenuSelect();
        interactTarget();
        dispatched = 1;
    } else {
        mMovePc.update();
        mFaceAngle = mMoveAngle;
        if (player()->isStatusActive(cf::BATTLE_STATUS_BIND) ||
            cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
            mMoveRate = 0.0f;
        }
    }
    updateBattleState();
    emptyHook();
    if (dispatched != 0) {
        mMovePc.updateBattle();
    }
}

// Decides what to do in battle: runs the current movement action, or walks to the target.
void cf::CtrlPc::decideAction() {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT) ||
        player()->hasActorStatus(cf::ACTOR_STATE_TALK) || player()->hasActorStatus(cf::ACTOR_STATE_BATTLE_END) ||
        player()->hasActorStatus(cf::ACTOR_STATE_HELD) || player()->hasActorStatus(cf::ACTOR_STATE_REVIVE) ||
        player()->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
        player()->isStatusActive(cf::BATTLE_STATUS_SLEEP)) {
        mMoveRate = 0.0f;
        return;
    }

    cf::CfObjectPc* obj = getCfObjectPc(cf::CfGameManager::getPlayer(0));
    if (player()->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END) != 0) {
        mInputFlags |= INPUT_BATTLE_END;
    } else if (player()->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) != 0 &&
               !player()->isDead()) {
        mInputFlags |= INPUT_BATTLE_START;
    }
    if (player()->getTargetId() == 0) {
        u32 src = findNearEnemyId();
        if (src != 0) {
            player()->setTargetId(src);
        }
    }
    if (updateMoveAct() != 0) {
        return;
    }
    if (player()->hasActorStatus(cf::ACTOR_STATE_LOST_TARGET)) {
        mMoveRate = 0.0f;
    } else if (!player()->hasActorStatus(cf::ACTOR_STATE_ANY_HURT)) {
        if (obj->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) {
            player()->setObjFlags(cf::ACTOR_WANTS_BATTLE_END);
            return;
        }
        approachActionTarget();
    }
    if (player()->hasActorStatus(cf::ACTOR_STATE_HELD) ||
        player()->isStatusActive(cf::BATTLE_STATUS_BIND) ||
        player()->isStatusActive(cf::BATTLE_STATUS_NO_MOVE)) {
        mMoveRate = 0.0f;
    }
    // Turns on the spot.
    if ((player()->hasActorStatus(cf::ACTOR_STATE_IDLE) || player()->hasActorStatus(cf::ACTOR_STATE_BATTLE) ||
         player()->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) &&
        player()->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0) {
        mMoveRate = 0.0f;
        player()->setRotY(mMoveAngle);
        player()->startAct(cf::ACTION_TURN, 0, -1, 1);
        player()->clearObjFlags(cf::ACTOR_WANTS_TURN);
    }
}

// Queues the arts the player picked in the battle menu for this member.
void cf::CtrlPc::handleMenuSelect() {
    if (!canTakeOrders()) {
        return;
    }
    CMenuZeal* h = CMenuZeal::getInstance();
    if (h != nullptr && h->mKind == CMenuZeal::KIND_TALENT_ARTS) {
        if ((getPad()->mPressedButtonFlags & getPadConfigEntry(BUTTON_PROMPT)) == 0) {
            return;
        }
        switch (h->getZealResult()) {
        case CMenuZeal::RESULT_BEST: {
            player()->addTension(0x19);
            queueCommand(CArtsSelectState::COMMAND_TALENT_ART);
            cf::CfObjectEff* hand = player()->createEffect(0x5f);
            if (hand != nullptr) {
                cf::CfObjectMove* tgt = player();
                hand->setCaster(tgt, nullptr);
            }
            break;
        }
        case CMenuZeal::RESULT_GOOD: {
            queueCommand(CArtsSelectState::COMMAND_TALENT_ART);
            cf::CfObjectEff* hand = player()->createEffect(0x5f);
            if (hand != nullptr) {
                cf::CfObjectMove* tgt = player();
                hand->setCaster(tgt, nullptr);
            }
            break;
        }
        }
        return;
    }
    CArtsSelectState* sel = CMenuArtsSelect::getSelectState();
    if (sel == nullptr) {
        return;
    }
    if (sel->mIndex == -1) {
        return;
    }
    s8 selKind = sel->mKind;
    if (selKind == CArtsSelectState::KIND_ARTS) {
        queueArts(sel->mIndex, sel->mTarget);
        return;
    }
    if (selKind != CArtsSelectState::KIND_COMMAND) {
        return;
    }
    // Not between the parts of Dunban's talent art.
    if (player()->mDataIndex == cf::CHARA_DUNBAN) {
        if (player()->getActionNo() != 0) {
            if (player()->getActionNo() >= 7) {
                if (player()->getActionNo() <= 0xA) {
                    return;
                }
            }
        }
    }
    queueCommand(sel->mIndex);
}

// No drifting during a chain attack or while a vision gives a turn; keeps out of deep water in battle.
void cf::CtrlPc::updateBattleState() {
    if (player()->mTarget[0] != nullptr) {
        if (cf::CBattleManager::getInstance()->mChain.isRunning() ||
            cf::CBattleManager::getInstance()->mVisionTell.isRunning()) {
            player()->mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_NO_DRIFT;
        } else {
            player()->mTarget[0]->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_NO_DRIFT;
        }

        if (player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) && player()->mTarget[0]->mFlags.test(CActParamAnim::ANIM_ON_GROUND) &&
            !player()->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK) && !player()->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY)) {
            player()->mTarget[0]->mMoveFlags |= cf::CActParamAnimGame::MOVE_AVOID_DEEP_WATER;
        } else {
            player()->mTarget[0]->mMoveFlags &= ~cf::CActParamAnimGame::MOVE_AVOID_DEEP_WATER;
        }
    }
}

void cf::CtrlPc::emptyHook() {}

// Whether the palette works: this is the leader and nothing keeps it from acting.
bool cf::CtrlPc::canTakeOrders() {
    u32 chainState = cf::CBattleManager::getInstance()->mChain.mHead.mState;
    int inChain = 0;
    if (chainState >= cf::CHAIN_STATE_START && cf::CHAIN_STATE_END_VOICES >= chainState) {
        inChain = 1;
    }
    u32 tellRunning = cf::CBattleManager::getInstance()->mVisionTell.isRunning();
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return false;
    }
    // The conversion is a statement of its own.
    cf::CfObjectMove* owner = reinterpret_cast<cf::CfObjectMove*>(player());
    if (player() != nullptr) {
        owner = &static_cast<cf::CfObjectMove&>(*player());
    }
    if (owner != cf::CfGameManager::getPlayer(0)) {
        return false;
    }
    if (CMainMenu::getInstance() != nullptr) {
        return false;
    }
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA) && inChain == 0 &&
        tellRunning == 0) {
        return false;
    }
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT)) {
        return false;
    }

    if (!player()->hasActorStatus(cf::ACTOR_STATE_IDLE) && !player()->hasActorStatus(cf::ACTOR_STATE_ARTS) &&
        !player()->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS) && !player()->hasActorStatus(cf::ACTOR_STATE_ATTACK) &&
        !player()->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !player()->hasActorStatus(cf::ACTOR_STATE_REPELLED) &&
        !player()->hasActorStatus(cf::ACTOR_STATE_COMMAND) && !player()->hasActorStatus(cf::ACTOR_STATE_DODGE)) {
        return false;
    }
    if (player()->isStatusActive(cf::BATTLE_STATUS_FAINT)) {
        return false;
    }
    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK)) {
        return false;
    }
    return !player()->hasActorStatus(2);
}

// Queues an arts of the arts palette. `target` picks the target: 0 the member itself, 1 or 2 the
// first object of a list, -1 the one the arts chooses.
void cf::CtrlPc::queueArts(char index, char target) {
    cf::CAIActionSlot slot;

    u16 artsBase = this->player()->getArtsSet()->mActiveRow;
    int artsIdx = artsFlatIndex(artsBase, index) + cf::CAIActionEntry::AI_ACTION_ARTS_0;
    u16 mask = cf::CBattleManager::getInstance()->mVisionTell.isRunning() ?
        cf::CAIActionEntry::AI_ACTION_FLAG_SLOT_GIVEN |
        cf::CAIActionEntry::AI_ACTION_FLAG_VISION_TELL : cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY |
        cf::CAIActionEntry::AI_ACTION_FLAG_SLOT_GIVEN;

    if (target != -1) {
        CfEnumListHolder holder;
        cf::CfObjEnumList* list = holder.get();
        list->mObjList.mCount = 0;
        list->mObjInfo.mCount = 0;
        if (target == 0) {
            holder.get()->appendObjectById(this->player()->mObjectId);
        } else if (target == 1) {
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_MEMBER_2, 0);
        } else if (target == 2) {
            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_MEMBER_3, 0);
        }
        slot.setActionOn(holder.get()->findFirstUnmarkedId(), artsIdx, 0, mask, 0.0f);
    } else {
        slot.setAction(artsIdx, 0, mask);
    }

    cf::CfObjectActor* oldTarget = getObjectActor(findObjectById((int)this->player()->getTargetId()));
    if (oldTarget == this->player() || this->player()->isSameSide(oldTarget)) {
        this->player()->setTargetId(0);
    }
    this->player()->pushActionFront(&slot);
}

// Does what the talent slot of the arts menu stands for (CArtsSelectState::Command).
void cf::CtrlPc::queueCommand(s8 command) {
    if (command == CArtsSelectState::COMMAND_TALENT_ART) {
        cf::CAIActionSlot slot;
        u16 mask = cf::CBattleManager::getInstance()->mVisionTell.isRunning() ?
            cf::CAIActionEntry::AI_ACTION_FLAG_VISION_TELL : cf::CAIActionEntry::AI_ACTION_FLAG_ONE_TRY;
        if (this->player()->mDataIndex == cf::CHARA_DUNBAN) {
            if (this->player()->getActionNo() >= 7 &&
                this->player()->getActionNo() <= 9) {
                s32 actionNo = this->player()->getActionNo();
                if (this->player()->mTarget[0] != nullptr) {
                    this->player()->mTarget[0]->clearLatchedAction();
                }
                slot.setAction(actionNo - 1, 0, mask);
                this->player()->pushActionFront(&slot);
            } else {
                slot.setAction(cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0, 0, mask);
                this->player()->pushActionFront(&slot);
            }
        } else if (this->player()->mDataIndex == cf::CHARA_MELIA) {
            cf::CActorMove* move = this->player()->getMove();
            move->unk7C = 0;
            slot.setAction(cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0, 0, mask);
            this->player()->pushActionFront(&slot);
        } else {
            slot.setAction(cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0, 0, mask);
            this->player()->pushActionFront(&slot);
        }
    } else if (command == CArtsSelectState::COMMAND_CHAIN) {
        cf::CBattleManager::getInstance()->mChain.tryActivate(nullptr);
    } else if (command == CArtsSelectState::COMMAND_LURE) {
        cf::CfObjectImplPc* pc = dynamic_cast<cf::CfObjectImplPc*>(this->player()->mImpl);
        if (pc != nullptr) {
            pc->setActTargetId(this->player()->getTargetId());
            this->player()->startAct(cf::ACTION_COMMAND, 0, cf::COMMAND_BRANCH_LURE, 1);
        }
    }
}

// It belongs to CfObjectImplPc but stands here.
void cf::CfObjectImplPc::setActTargetId(u32 value) {
    mActTargetId = value;
}

// First living enemy within 10 metres, or 0.
u32 cf::CtrlPc::findNearEnemyId() {
    f32 radius = 10.0f;
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_BATTLE_ENE_2, 0);
    holder.get()->filterInRange(this->player()->getPosVector(), 0, radius);
    u32 id;
    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
        id = holder.get()->getObjectIdAt(i);
        if (!getObjectActor(findObjectById(id))->isDead()) {
            return id;
        }
    }
    return 0;
}

int cf::CtrlPc::computeAimVec(ml::CVec3* out, u8* outStraight, const ml::CVec3* goal,
                              int lerp, int straight) {
    if (straight != 0) {
        *outStraight = 0;
        mMovePc.aimMove(out, goal, lerp);
        return 1;
    }
    return mMovePc.seekTo(out, outStraight, goal, lerp);
}

int cf::CtrlPc::findPlaceAway(ml::CVec3* out, const ml::CVec3* target) {
    return mMovePc.findPlaceAwayFrom(out, target, 30.0f);
}
int cf::CtrlPc::calcSwayDir(ml::CVec3* out) {
    return mMovePc.swayMove(out);
}
bool cf::CtrlPc::canWalkTo(ml::CVec3* goal, int straight) {
    return mMovePc.canWalkTo(goal, straight);
}
bool cf::CtrlPc::canUseRoutes() {
    return mMovePc.isOnWalkGraph();
}

// Melia: an art marked MOVE_TALENT_ARTS becomes the talent art of the active element. Returns 0
// when no element is active.
int cf::CtrlPc::selectElementArts() {
    if (player()->mDataIndex == cf::CHARA_MELIA) {
        cf::CActorMove* rec = player()->getSelectedMove();
        cf::CAttackParam* arts = rec->mArts;
        if (rec->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) {
            if (!CPcEffect07::hasEffect()) {
                return 0;
            }
            int element = CPcEffect07::getWaitingElement(-1);
            if (element == -1) {
                return 0;
            }
            for (int i = 1; i < 8; i++) {
                if (element == player()->getArtsSet()->getArtsParamRC2(2, i)->mElem) {
                    rec->mArts = player()->getArtsSet()->getArtsParamRC2(2, i);
                    mActionNo = rec->mArts->mActIdx + 7;
                    rec->mActionNo = mActionNo;
                    int found = 0;
                    cf::CAttackParam* cur;
                    for (int row = 0; row <= 1; row++) {
                        for (int col = 0; col < 8; col++) {
                            cf::CArtsParam* p = player()->getArtsSet()->getArtsParamRC2(row, col);
                            if ((int)p->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA) {
                                cur = rec->mArts;
                                if ((int)cur->mElem == (int)p->mElem) {
                                    cur->setArtsLevel(p->getArtsLevel());
                                    found = 1;
                                    break;
                                }
                            }
                        }
                        if (found != 0) {
                            break;
                        }
                    }
                    return 1;
                }
            }
            return 0;
        } else {
            if ((rec->mFlags[1].flags & cf::CActorMove::MOVE_ARTS) != 0 && (int)arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_AURA &&
                arts->mElem != 0 && CPcEffect07::findFreeSlot() == -1) {
                return 0;
            }
        }
    }
    return 1;
}

void cf::CAttackParam::setArtsLevel(int val) { mLevel = val; }
int cf::CAttackParam::getArtsLevel() { return mLevel; }

// Branch of the action for Reyn and Sharla: 1 or -1 by the held status or the target.
void cf::CtrlPc::setArtsBranch() {
    cf::CActorMove* rec = player()->getSelectedMove();
    cf::CAttackParam* arts = rec->mArts;
    if (player()->mDataIndex == cf::CHARA_REYN) {
        mActBranch = -1;
        if ((rec->mFlags[1].flags & cf::CActorMove::MOVE_TALENT_ARTS) && (int)arts->mIdx == 0x10 && player()->mHeldStatusId != 0) {
            rec->mActBranch = mActBranch = 1;
        }
    } else if (player()->mDataIndex == cf::CHARA_SHARLA) {
        u32 flags = rec->mFlags[1].flags;
        if (!(flags & cf::CActorMove::MOVE_TALENT_ARTS) && (flags & cf::CActorMove::MOVE_ARTS)) {
            int type = arts->mIdx;
            if (type == 0 || type == 2 || type == 3) {
                if (rec->mTargetId == player()->mObjectId) {
                    rec->mActBranch = mActBranch = 1;
                } else {
                    rec->mActBranch = mActBranch = -1;
                }
            }
        }
    }
}

// The dummy pad while the member can't be steered.
CPad* cf::CtrlPc::getActivePad() const {
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL)) {
        return CPadManager::getDummyPad();
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) {
        return CPadManager::getDummyPad();
    }
    return mPad;
}

CPad* cf::CtrlPc::getPad() { return mPad; }

bool cf::CtrlPc::isMoveAngleAbsolute() { return true; }

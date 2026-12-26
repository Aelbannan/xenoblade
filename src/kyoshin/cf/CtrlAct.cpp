#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "monolib/coli/ColiShape.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "monolib/scn/CScn.hpp"

#include "kyoshin/cf/CtrlAct.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"

// Angle of each CtrlActFlags::MoveDir from the way to mCentre. (name-guess)
f32 gCtrlActMoveDirAngles[4] = {
    ml::math::degToRad(90.0f), ml::math::degToRad(-90.0f), 0.0f, ml::math::degToRad(180.0f),
};

// Angles from the target's back that count as "behind", left and right. (name-guess)
f32 gCtrlActBehindAngles[2] = {
    ml::math::degToRad(170.0f),
    ml::math::degToRad(-170.0f),
};

cf::CtrlAct::CtrlAct(CfObjectMove* owner) : CtrlBase(owner) {
    memset(&mCentre, 0, 0x2c);
    mPlayer = getObjectActor(owner);
    mWallCheckTimer = 0;
    mNoGroundFrames = 0;
    mStateFlags = 0;
    mNearTimer = 0;
    mFollowFrames = 0;
    mStuckFrames = 0;
    mSmoothRate = 1.0f;
}

// name-guess: moves along `dir`, facing that way.
inline void cf::CtrlAct::turnTowards(const ml::CVec3& dir) {
    this->mMoveAngle = nw4r::math::Atan2Rad(dir.x, dir.z);
    this->mPlayer->setRotY(this->mMoveAngle);
}
// Walks the actor to its target, or to player 0 while it has the order to follow, and stops near enough for the
// shortest range among the queued actions.
void cf::CtrlAct::approachActionTarget() {
    cf::CfObjectActor* target;
    if (!cf::CBattleManager::getInstance()->isChainActive() && 0.0f == this->mPlayer->getActSpeed()) {
        this->mMoveRate = 0.0f;
        return;
    }
    // It walks to player 0 for up to 30 updates after the order to follow, otherwise to its target.
    int aimsAtTarget = 1;
    if (this->mStateFlags & STATE_FOLLOW_LEADER) {
        this->mFollowFrames += 1;
        if (this->mPlayer->ring.testFlag(cf::CAIActionRing::RING_ORDER_GIVEN) && this->mFollowFrames <= 30) {
            target = static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            aimsAtTarget = 0;
        } else {
            target = getObjectActor(findObjectById(this->mPlayer->getTargetId()));
            this->mStateFlags &= ~STATE_FOLLOW_LEADER;
            this->mFollowFrames = 0;
        }
    } else {
        target = getObjectActor(findObjectById(this->mPlayer->getTargetId()));
    }
    if (target == nullptr) {
        return;
    }
    int cannotMove = 0;
    if (this->mPlayer->hasActorStatus(cf::ACTOR_STATE_HELD) || this->mPlayer->hasActorStatus(cf::ACTOR_STATE_ARTS) ||
        this->mPlayer->isStatusActive(cf::BATTLE_STATUS_BIND) || this->mPlayer->isStatusActive(cf::BATTLE_STATUS_NO_MOVE)) {
        cannotMove = 1;
    }
    if (!this->mPlayer->isDead() && this->mPlayer->getMoveSpeedRate()) {
        // How near to get: the shortest range among the queued actions.
        f32 radius;
        f32 range = 999.0f;
        radius = target->mColi.mBodySize.x;
        if (aimsAtTarget != 0) {
            if (this->mPlayer->ring.queue.mSize != 0) {
                for (int i = 0; i < (int)this->mPlayer->ring.queue.mSize; i++) {
                    cf::CAIActionSlot& e = this->mPlayer->ring.queue[i];
                    if (e.mArts != nullptr) {
                        if (e.entry.mType == cf::CAIActionEntry::AI_ACTION_ATTACK_2) {
                            float* h = this->mPlayer->getHitRangeNear();
                            if (range > h[0]) {
                                range = this->mPlayer->getHitRangeNear()[0];
                            }
                        } else {
                            f32 h = e.mArts->mRange;
                            if (range > h) {
                                range = h;
                            }
                        }
                    } else {
                        u8 kind = e.entry.mType;
                        if (kind == cf::CAIActionEntry::AI_ACTION_REVIVE || kind == cf::CAIActionEntry::AI_ACTION_WAKE ||
                            kind == cf::CAIActionEntry::AI_ACTION_HELP_UP || kind == cf::CAIActionEntry::AI_ACTION_ENCOURAGE) {
                            f32 h = getPartyCommandRange();
                            if (range > h) {
                                range = getPartyCommandRange();
                            }
                        }
                    }
                }
            } else {
                float* v = this->mPlayer->getHitRangeFar();
                if (v[0]) {
                    range = this->mPlayer->getHitRangeFar()[0];
                } else {
                    range = this->mPlayer->getHitRangeNear()[0];
                }
            }
            if (range == 999.0f) {
                float* v = this->mPlayer->getHitRangeFar();
                if (v[0]) {
                    range = this->mPlayer->getHitRangeFar()[0];
                } else {
                    range = this->mPlayer->getHitRangeNear()[0];
                }
            }
            if (range < 0.0f) {
                range = this->mPlayer->getHitRangeNear()[0];
            }
        } else {
            if (static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(1)) == this->mPlayer) {
                range = 2.0f;
            } else {
                range = 3.5f;
            }
        }
        // The player's head (or position), lowered halfway to its feet.
        ml::CMat34* head = this->mPlayer->getEffectPointMatrix(0x64);
        ml::CVec3 pos = head != nullptr ? head->getTranslation() : *this->mPlayer->getPosVector();
        pos.y -= (pos.y - this->mPlayer->getPosVector()->y) / 2.0f;
        f32 dy = pos.y - this->mPlayer->getPosVector()->y;
        if (dy) {
            range = nw4r::math::FSqrt(dy * dy + range * range);
        }
        ml::CVec3 d = *target->getPosVector() - pos;
        f32 distance = PSVECMag(d);
        f32 margin;
        f32 reach = range + radius;
        bool restart = true;
        if (this->mStateFlags & STATE_NEAR) {
            margin = distance - 0.7f * reach;
            if (this->mNearTimer-- <= 0) {
                this->mStateFlags &= ~STATE_NEAR;
                this->mNearTimer = 0;
            }
            restart = false;
        } else {
            margin = distance - 0.9f * reach;
        }
        if (cf::CBattleManager::getInstance()->isChainActive() && 3.0f < distance) {
            if (cf::CBattleManager::isOutOfChain(this->mPlayer)) {
                margin = 9999.0f;
            } else {
                margin = 0.0f;
            }
        }
        if (margin > 0.0f) {
            if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_TURNS)) {
                CColiNode* coli = target->getColi();
                if (coli->isPointInside(*this->mPlayer->getPosVector(), 0, 1)) {
                    this->mMoveRate = 0.0f;
                } else {
                    if (margin < 0.1f) {
                        margin = 0.1f;
                    } else if (margin > 1.0f) {
                        margin = 1.0f;
                    }
                    if (this->mPlayer->isKind(cf::CfObject::KIND_PC)) {
                        this->mMoveRate = 0.81f * margin;
                    } else if (this->mAct.mHasHeading) {
                        f32 ratio;
                        if (this->mAct.mIsMovingSideways) {
                            ratio = 12.0f / *this->mPlayer->getRunSpeed() * this->mPlayer->getScale();
                        } else {
                            ratio = 18.0f / *this->mPlayer->getRunSpeed() * this->mPlayer->getScale();
                        }
                        if (ratio < 0.1) {
                            ratio = 0.1f;
                        }
                        this->mMoveRate = ratio;
                        this->mSmoothRate = ratio;
                    } else {
                        // Slow walkers speed up gradually while still far away.
                        if (*this->mPlayer->getRunSpeed() * this->mPlayer->getScale() < 34.0f &&
                            distance >= 10.0f + range + radius) {
                            f32 ratio = 34.0f / *this->mPlayer->getRunSpeed() * this->mPlayer->getScale();
                            if (ratio < 0.1) {
                                ratio = 0.1f;
                            }
                            this->mSmoothRate += 0.1f * (ratio - this->mSmoothRate);
                            margin = this->mSmoothRate;
                        }
                        this->mSmoothRate = margin;
                        this->mMoveRate = margin;
                    }
                    if (restart) {
                        this->mStateFlags |= STATE_NEAR;
                        this->mNearTimer = 30;
                    }
                }
            } else {
                this->mMoveRate = 0.0f;
            }
        } else {
            this->mStateFlags &= ~STATE_NEAR;
            this->mNearTimer = 30;
            this->mMoveRate = 0.0f;
        }
        if (this->mStateFlags & STATE_NEVER_MOVES) {
            this->mMoveRate = 0.0f;
        }
        if ((this->mPlayer->mActorFlags & cf::CActorParam::ACTOR_FLAG_FIXED) == 0) {
            if (this->mPlayer->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0 || this->mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) ||
                getMoveRate() == 0.0f) {
                if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_COMMAND) && this->mPlayer->checkObjFlags(cf::ACTOR_WANTS_COMMAND) == 0) {
                    turnTowards(*target->getPosVector() - *this->mPlayer->getPosVector());
                }
            } else if (this->mPlayer->mKindFlags & cf::CfObject::KIND_PC) {
                walkToTarget(target->getPosVector(), target, cannotMove);
            } else {
                walkToTargetEne(target->getPosVector());
            }
        }
    }
    this->mMoveRate = getMoveRate() * this->mPlayer->getSpeedRate();
    if (cannotMove != 0) {
        this->mMoveRate = 0.0f;
    } else if (this->mMoveRate && (this->mPlayer->mKindFlags & cf::CfObject::KIND_ENE)) {
        isMoveBlocked();
    }
}

// ACTOR_WANTS_TALK: looks at the head of the target, turns to it and starts ACTION_TURN, unless one
// of the actions 0x21-0x2A is playing.
void cf::CtrlAct::interactTarget() {
    if (this->mPlayer->checkObjFlags(cf::ACTOR_WANTS_TALK) == 0) {
        return;
    }
    if (this->mPlayer->hasActorStatus(cf::ACTOR_STATE_TURNS)) {
        return;
    }
    cf::CfObjectMove* target = static_cast<cf::CfObjectMove*>(findObjectById(this->mPlayer->getTargetId()));
    if (target != nullptr) {
        this->mPlayer->lookAtNode(static_cast<cf::CfObjectActor*>(target), "JUhead");
        if (this->mPlayer->mTarget[0] != nullptr) {
            int actionId = this->mPlayer->mTarget[0]->getCurrentActionId();
            if (actionId < 0x21 || 0x2a < actionId) {
                ml::CVec3 d = *target->getPosVector() - *this->mPlayer->getPosVector();
                this->mPlayer->setRotY(nw4r::math::Atan2Rad(d.x, d.z));
                this->mPlayer->startAct(cf::ACTION_TURN, 0, -1, 1);
            }
        }
    }
    if (this->mPlayer->hasActorStatus(cf::ACTOR_STATE_TURNS)) {
        return;
    }
    this->mPlayer->clearObjFlags(cf::ACTOR_WANTS_TALK);
    this->mPlayer->setActorStatus(cf::ACTOR_STATE_TALK);
}

// Runs the actor's next AI action. While no status locks the actor, its arts gauges advance first.
// An entry with a cast time (AI_ACTION_FLAG_CASTING) starts the cast, any other one runs by its type.
// Without an entry the pending action is cancelled, restarted or handed to the new target.
void cf::CtrlAct::parseActEntry() {
    if (mPlayer->isDead()) {
        return;
    }
    if (mPlayer->mActorFlags & cf::CActorParam::ACTOR_FLAG_NOT_LISTED) {
        return;
    }

    if (!mPlayer->isStatusActive(cf::BATTLE_STATUS_FAINT) && !mPlayer->isStatusActive(cf::BATTLE_STATUS_SLEEP) &&
        !mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN) && mPlayer->getActSpeed() != 0.0f &&
        gmScene->getFrameDelta() != 0.0f) {
        f32 delta = gmScene->getFrameDelta();
        f32 rate = mPlayer->getActSpeed();
        mPlayer->updateDelays(rate * delta / 30.0f);
    }

    if (!mPlayer->hasActorStatus(cf::ACTOR_STATE_ATTACK) && !mPlayer->hasActorStatus(cf::ACTOR_STATE_ARTS) &&
        !mPlayer->hasActorStatus(cf::ACTOR_STATE_TALENT_ARTS) &&
        !mPlayer->hasActorStatus(cf::ACTOR_STATE_BATTLE) && !mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) &&
        !mPlayer->hasActorStatus(cf::ACTOR_STATE_REPELLED) &&
        !mPlayer->hasActorStatus(cf::ACTOR_STATE_COMMAND) && mPlayer->ring.queue.mSize == 0) {
        return;
    }

    cf::CAIActionSlot entry;
    // A second entry that is never used.
    cf::CAIActionEntry unusedEntry;

    if (mPlayer->fetchAction(&entry) != 0) {
        if (entry.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_CASTING) {
            if (entry.mReason == cf::CAIActionSlot::REASON_CASTING) {
                return;
            }
            cf::CActorMove* move = mPlayer->getSelectedMove();
            move->init();
            move->mTargetId = entry.mTargetId;
            move->mArts = entry.mArts;
            if ((mPlayer->mKindFlags & cf::CfObject::KIND_PC) && cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0 <= entry.entry.mType &&
                entry.entry.mType <= cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_7) {
                move->mActionNo = move->mArts->mActIdx + 7;
                move->mFlags[1].flags |= cf::CActorMove::MOVE_TALENT_ARTS | cf::CActorMove::MOVE_SET;
            } else {
                move->mActionNo = move->mArts->mActIdx + 0x10;
                if ((mPlayer->mKindFlags & cf::CfObject::KIND_ENE) && move->mArts->getArtsType() == 1) {
                    move->mFlags[1].flags |= cf::CActorMove::MOVE_TALENT_ARTS | cf::CActorMove::MOVE_SET;
                } else {
                    move->mFlags[1].flags |= cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_SET;
                }
            }
            if (move->mArts->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION) {
                mPlayer->setActBranch(1);
            }
            if (!mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) {
                mPlayer->startAct(cf::ACTION_CAST, 0, -1, 1);
                entry.mArts->mCastLeft = entry.mArts->mCast;
                cf::CBattleManager::getInstance()->tryEngageVision(mPlayer, move);
            }
            return;
        }

        switch (entry.entry.mType) {
        case cf::CAIActionEntry::AI_ACTION_ATTACK:
        case cf::CAIActionEntry::AI_ACTION_ATTACK_2:
        case cf::CAIActionEntry::AI_ACTION_COUNTER:
        case cf::CAIActionEntry::AI_ACTION_DOUBLE_ATTACK:
            runAttack(&entry);
            break;
        case cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_0:
        case cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_1:
        case cf::CAIActionEntry::AI_ACTION_ATTACK_SLOT_2:
            runAttack(&entry);
            break;
        case cf::CAIActionEntry::AI_ACTION_RANDOM_ARTS:
        case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0:
        case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_1:
        case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_2:
        case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_3:
        case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_4:
        case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_5:
        case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_6:
        case cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_7:
        case cf::CAIActionEntry::AI_ACTION_RANDOM_ATTACK_ARTS:
        case cf::CAIActionEntry::AI_ACTION_RANDOM_READY_ATTACK_ARTS:
            runArtsAttack(&entry);
            break;
        case cf::CAIActionEntry::AI_ACTION_ARTS_0:
        case cf::CAIActionEntry::AI_ACTION_ARTS_1:
        case cf::CAIActionEntry::AI_ACTION_ARTS_2:
        case cf::CAIActionEntry::AI_ACTION_ARTS_3:
        case cf::CAIActionEntry::AI_ACTION_ARTS_4:
        case cf::CAIActionEntry::AI_ACTION_ARTS_5:
        case cf::CAIActionEntry::AI_ACTION_ARTS_6:
        case cf::CAIActionEntry::AI_ACTION_ARTS_7:
        case cf::CAIActionEntry::AI_ACTION_ARTS_8:
        case cf::CAIActionEntry::AI_ACTION_ARTS_9:
        case cf::CAIActionEntry::AI_ACTION_ARTS_10:
        case cf::CAIActionEntry::AI_ACTION_ARTS_11:
        case cf::CAIActionEntry::AI_ACTION_ARTS_12:
        case cf::CAIActionEntry::AI_ACTION_ARTS_13:
        case cf::CAIActionEntry::AI_ACTION_ARTS_14:
        case cf::CAIActionEntry::AI_ACTION_ARTS_15:
            runArtsAttack(&entry);
            break;
        case cf::CAIActionEntry::AI_ACTION_REVIVE:
            getObjectActor(findObjectById(entry.mTargetId));
            mPlayer->startAct(cf::ACTION_COMMAND, 0, cf::COMMAND_BRANCH_REVIVE, 1);
            break;
        case cf::CAIActionEntry::AI_ACTION_WAKE: {
            cf::CfObjectActor* target = getObjectActor(findObjectById(entry.mTargetId));
            mPlayer->startAct(cf::ACTION_COMMAND, 0, cf::COMMAND_BRANCH_WAKE, 1);
            CCharVoiceMan::enqueueWakeVoice(mPlayer, target);
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_HELP_UP: {
            cf::CfObjectActor* target = getObjectActor(findObjectById(entry.mTargetId));
            mPlayer->startAct(cf::ACTION_COMMAND, 0, cf::COMMAND_BRANCH_HELP_UP, 1);
            CCharVoiceMan::enqueueHelpUpVoice(mPlayer, target);
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_ENCOURAGE: {
            cf::CfObjectActor* target = getObjectActor(findObjectById(entry.mTargetId));
            mPlayer->startAct(cf::ACTION_COMMAND, 0, cf::COMMAND_BRANCH_ENCOURAGE, 1);
            CCharVoiceMan::enqueueEncourageVoice(mPlayer, target);
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_CIRCLE:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_CIRCLE);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_CIRCLE, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_5:
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_10:
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_15:
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_20:
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_25:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_BACK_OFF);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_BACK_OFF, entry.entry.mType);
            break;
        case cf::CAIActionEntry::AI_ACTION_APPROACH_0:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_APPROACH_0);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_APPROACH, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_APPROACH_5:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_APPROACH_5);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_APPROACH, 5);
            break;
        case cf::CAIActionEntry::AI_ACTION_APPROACH_10:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_APPROACH_10);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_APPROACH, 0xa);
            break;
        case cf::CAIActionEntry::AI_ACTION_PURSUE:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_PURSUE);
            if (mPlayer->isStatusActive(cf::BATTLE_STATUS_SWAY)) {
                startMoveAct(CtrlActFlags::CTRL_ACT_KIND_SWAY, 0);
            } else {
                startMoveAct(CtrlActFlags::CTRL_ACT_KIND_PURSUE, 0);
            }
            break;
        case cf::CAIActionEntry::AI_ACTION_GO_BESIDE:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_GO_BESIDE);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_GO_BESIDE, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_GO_BEHIND:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_GO_BEHIND);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_GO_BEHIND, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_WARP_BEHIND:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_WARP_BEHIND);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_WARP_BEHIND, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_STOP:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_STOP);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_STOP, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_FOLLOW_LEADER:
            mPlayer->setActorStatus(cf::ACTOR_STATE_ORDER_FOLLOW_LEADER);
            startMoveAct(CtrlActFlags::CTRL_ACT_KIND_FOLLOW_LEADER, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_VISION_TELL: {
            cf::CfObjectActor* target = getObjectActor(findObjectById(entry.mTargetId));
            if (target != nullptr) {
                target->ring.mFlags |= cf::CAIActionRing::RING_MARKED;
            }
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_LEVEL_UP: {
            cf::CBattleStateEntry req;
            memset(&req, 0, sizeof(req));
            req.mGiverId = 0;
            req.mSourceKey = 0;
            req.mId = cf::BATTLE_STATUS_LEVEL_UP;
            req.mTimeLeft = 60.0f;
            cf::CBattleManager::getInstance()->runBattleEvent(mPlayer, &req, nullptr);
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_AIM_AT_ONE: {
            cf::CBattleStateEntry req;
            memset(&req, 0, sizeof(req));
            req.mGiverId = 0;
            req.mSourceKey = 0;
            req.mId = cf::BATTLE_STATUS_AIM_AT_ONE;
            req.mTimeLeft = 60.0f;
            cf::CBattleManager::getInstance()->runBattleEvent(mPlayer, &req, nullptr);
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_0:
        case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_1:
        case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_2:
        case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_3:
        case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_4:
        case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_5:
        case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_6:
        case cf::CAIActionEntry::AI_ACTION_RESTART_RECAST_7: {
            cf::CAttackParam* arts = mPlayer->getArtsSet()->getArtsParamByIdx(entry.mArtsSlot);
            arts->mRecastLeft = arts->getRecast();
            break;
        }
        case cf::CAIActionEntry::AI_ACTION_SEND_STOCK:
            if (mPlayer->mKindFlags & cf::CfObject::KIND_ENE) {
                cf::CfObjectEne* enemy = getObjectEne(mPlayer);
                cf::CfPartyInfo* info = CfPopManager::getInstance()->findParty(enemy->mPopSerial);
                if (info != nullptr) {
                    info->mFlags |= cf::CfPartyInfo::FLAG_STOCK;
                }
            }
            break;
        case cf::CAIActionEntry::AI_ACTION_START_CHAIN:
            if (mPlayer->mKindFlags & cf::CfObject::KIND_ENE) {
                cf::CBattleManager* manager = cf::CBattleManager::getInstance();
                manager->mChain.tryActivate(mPlayer);
            }
            break;
        }
    } else if (entry.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_CASTING) {
        switch (entry.mReason) {
        case cf::CAIActionSlot::REASON_TOO_FAR:
        case cf::CAIActionSlot::REASON_NOT_IN_LINE:
        case cf::CAIActionSlot::REASON_NO_TARGET:
        case cf::CAIActionSlot::REASON_STATUS:
            mPlayer->mCurrentAction.entry.flags &= ~cf::CAIActionEntry::AI_ACTION_FLAG_CASTING;
            entry.mArts->mCastLeft = 0.0f;
            mPlayer->startAct(cf::ACTION_BREAK_OFF, 0, -1, 1);
            mPlayer->clearCurrentAction();
            break;
        case cf::CAIActionSlot::REASON_CASTING:
            if (!mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) &&
                !mPlayer->isStatusActive(cf::BATTLE_STATUS_DOWN) &&
                !mPlayer->hasActorStatus(cf::ACTOR_STATE_GET_UP)) {
                mPlayer->startAct(cf::ACTION_CAST, 0, -1, 1);
            }
            break;
        }
    } else {
        u32 id = entry.mTargetId;
        u32 selfTarget = mPlayer->getTargetId();
        if (selfTarget != id && (entry.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_TAKES_TARGET)) {
            mPlayer->mImpl->changeTarget(id);
        }
    }
}

// Recast time: grows shorter by mGrow[4] percent for each arts level above the first.
float cf::CAttackParam::getRecast() {
    int prod = mGrow[4] * (getArtsLevel() - 1);
    float fprod = (float)prod;
    return mRecast * (1.0f - (fprod / 100.0f));
}

// Starts a normal attack: fills the actor's selected move from the queued entry. Returns 0
// when the actor or its target can't take part.
int cf::CtrlAct::runAttack(cf::CAIActionSlot* entry) {
    cf::CActorMove* sub = this->mPlayer->getSelectedMove();
    sub->mTargetId = entry->mTargetId;
    int kind = 0;
    u8 type = entry->entry.mType;
    s16 attackIndex = entry->mArtsSlot;
    if (type == cf::CAIActionEntry::AI_ACTION_ATTACK ||
        type == cf::CAIActionEntry::AI_ACTION_ATTACK_2 || type == cf::CAIActionEntry::AI_ACTION_COUNTER ||
        type == cf::CAIActionEntry::AI_ACTION_DOUBLE_ATTACK) {
        kind = type;
    }
    int ok = 1;
    {
        cf::CfObjectActor* p = this->mPlayer;
        if (!p->hasActorStatus(cf::ACTOR_STATE_ATTACK)) {
            p = this->mPlayer;
            if (!p->hasActorStatus(cf::ACTOR_STATE_BATTLE)) {
                p = this->mPlayer;
                if (!p->hasActorStatus(cf::ACTOR_STATE_FLINCH)) {
                    return 0;
                }
            }
        }
    }
    cf::CfObjectActor* target =
        getObjectActor(findObjectById((int)entry->mTargetId));
    if (target == nullptr) {
        return 0;
    }
    if (target->isDead()) {
        return 0;
    }
    if (!target->hasActorStatus(cf::ACTOR_STATE_FIGHTS)) {
        return 0;
    }
    if (target == this->mPlayer) {
        this->mPlayer->setTargetId(0);
        return 0;
    }
    if (attackIndex >= 0) {
        this->mInputFlags |= INPUT_ACTION;
        cf::CAttackSet* base = this->mPlayer->getAttackSet();
        cf::CAttackParam* atk = base->getAtkParam(attackIndex);
        cf::CActorMove* state = this->mPlayer->getSelectedMove();
        state->init();
        state->mArts = entry->mArts;
        state->mTargetId = entry->mTargetId;
        int atkCount = atk->mActIdx + 1;
        this->mActionNo = atkCount;
        state->mActionNo = atkCount;
        state->mFlags[1].flags |= cf::CActorMove::MOVE_ATTACK | cf::CActorMove::MOVE_SET;
        if (kind == cf::CAIActionEntry::AI_ACTION_COUNTER) {
            state->mFlags[1].flags |= cf::CActorMove::MOVE_COUNTER | cf::CActorMove::MOVE_SET;
        } else if (kind == cf::CAIActionEntry::AI_ACTION_DOUBLE_ATTACK) {
            state->mFlags[1].flags |= cf::CActorMove::MOVE_DOUBLE_ATTACK | cf::CActorMove::MOVE_SET;
        }
    } else {
        ok = 0;
    }
    return ok == 1;
}

// Starts an arts: fills the actor's selected move from the queued entry. An arts that would
// only end the status the actor holds clears that status instead.
int cf::CtrlAct::runArtsAttack(cf::CAIActionSlot* entry) {
    s16 artsIndex = entry->mArtsSlot;
    cf::CfObjectActor* target = getObjectActor(findObjectById((int)entry->mTargetId));
    int arts = this->mPlayer->getArtsSet()->getSlotByFlatIdx(artsIndex);
    cf::CAttackParam* atk = this->mPlayer->getArtsSet()->getArtsParamByIdx(artsIndex);
    if (arts == 0) {
        return 0;
    }
    if (target == nullptr) {
        return 0;
    }
    if (!target->hasActorStatus(cf::ACTOR_STATE_FIGHTS)) {
        return 0;
    }
    if (cf::CBattleManager::getInstance()->getActiveVision() != nullptr) {
        if ((cf::CBattleManager::getInstance()->getActiveVision()->mFlags & cf::CVisionSub::VISION_CARRIED_OUT) == 0
            && cf::CBattleManager::getInstance()->mVision.tryCarryOut(this->mPlayer) != 0) {
            return 0;
        }
    }
    cf::CActorMove* sub = this->mPlayer->getSelectedMove();
    cf::CVisionSub* vs = cf::CBattleManager::getInstance()->getActiveVision();
    if (vs != nullptr && vs->mActorId == this->mPlayer->mObjectId) {
        // The actor of the vision keeps its move.
    } else if ((sub->mFlags[1].flags & cf::CActorMove::MOVE_PRECALCULATED) == 0) {
        sub->init();
    }
    sub->mArts = entry->mArts;
    sub->mTargetId = entry->mTargetId;
    if ((this->mPlayer->mKindFlags & cf::CfObject::KIND_PC) &&
        cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_0 <= entry->entry.mType &&
        entry->entry.mType <= cf::CAIActionEntry::AI_ACTION_TALENT_ARTS_7) {
        int count = atk->mActIdx + 7;
        this->mActionNo = count;
        sub->mActionNo = count;
        sub->mFlags[1].flags |= cf::CActorMove::MOVE_TALENT_ARTS | cf::CActorMove::MOVE_SET;
    } else {
        int count = atk->mActIdx + 0x10;
        this->mActionNo = count;
        sub->mActionNo = count;
        if ((this->mPlayer->mKindFlags & cf::CfObject::KIND_ENE) && atk->getArtsType() == 1) {
            sub->mFlags[1].flags |= cf::CActorMove::MOVE_TALENT_ARTS | cf::CActorMove::MOVE_SET;
        } else {
            sub->mFlags[1].flags |= cf::CActorMove::MOVE_ARTS | cf::CActorMove::MOVE_SET;
        }
    }
    // Clearing a status may change the selected move, so it is put back below.
    cf::CActorMove snapshot(*sub);
    if (this->mPlayer->isStatusActive(cf::BATTLE_STATUS_GUARD_STANCE)) {
        this->mPlayer->clearStatusId(cf::BATTLE_STATUS_GUARD_STANCE);
        return 1;
    }
    if (isHeldStatus(atk->mStType)) {
        if (this->mPlayer->mHeldStatusId != 0) {
            u8 v = cf::CBattleManager::getInstance()->mChain.mHead.mState;
            bool chaining = cf::CHAIN_STATE_START <= v && v <= cf::CHAIN_STATE_END_VOICES;
            if (!chaining &&
                (this->mPlayer->mCurrentAction.entry.flags & cf::CAIActionEntry::AI_ACTION_FLAG_VISION_TELL) == 0) {
                if (this->mPlayer->mHeldStatusId == atk->mStType) {
                    this->mPlayer->clearStatusId(this->mPlayer->mHeldStatusId);
                    return 1;
                }
            } else {
                cf::CBattleState& state = *this->mPlayer;
                if (this->mPlayer->mHeldStatusId == cf::BATTLE_STATUS_MONADO_ARTS &&
                    (s32)atk->mStType == cf::BATTLE_STATUS_MONADO_ARTS) {
                    state.clearStatusId(this->mPlayer->mHeldStatusId);
                    return 1;
                }
            }
            this->mPlayer->clearStatusId(this->mPlayer->mHeldStatusId);
        }
    }
    *sub = snapshot;
    if (this->selectElementArts() == 0) {
        return 0;
    }
    this->setArtsBranch();
    this->mInputFlags |= INPUT_ACTION;
    return 1;
}

// Stands still and ends the movement action.
inline void cf::CtrlAct::haltAct() { // name-guess
    mMoveRate = 0.0f;
    stopAct();
}

// Party members move at half the rate of the others.
inline void cf::CtrlAct::setRateByKind(f32 pcRate, f32 otherRate) { // name-guess
    if (mPlayer->isKind(cf::CfObject::KIND_PC)) {
        mMoveRate = pcRate;
    } else {
        mMoveRate = otherRate;
    }
}

int cf::CtrlAct::updateMoveAct() {
    if (this->mAct.mKind != CtrlActFlags::CTRL_ACT_KIND_NONE) {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        this->mMoveRate = 0.0f;
        return 1;
    }
    if (this->mPlayer->getActSpeed()
        == 0.0f) {
        this->mMoveRate = 0.0f;
        return 1;
    }
    if (this->mPlayer->hasActorStatus(cf::ACTOR_STATE_TURNS)) {
        return 0;
    }
    if (this->mPlayer->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0) {
        return 0;
    }
    this->mStateFlags &= ~(STATE_ON_DETOUR | STATE_DETOUR_FIRST | STATE_DETOUR_SECOND | STATE_SEEK_SECOND |
        STATE_WAITING);
    if (this->mStateFlags & STATE_NEVER_MOVES) {
        haltAct();
        return 0;
    }
    switch (this->mAct.mKind) {
    case CtrlActFlags::CTRL_ACT_KIND_CIRCLE:
        circleTarget();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_BACK_OFF:
        backOff();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_APPROACH:
        approachTarget();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_PURSUE:
        pursueTarget();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_SWAY:
        swayAround();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_GO_BESIDE:
        goBeside();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_GO_BEHIND:
        goBehind();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_WARP_BEHIND:
        warpBehind();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_STOP:
        stopAct();
        break;
    case CtrlActFlags::CTRL_ACT_KIND_FOLLOW_LEADER: {
        if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER)) {
            stopAct();
        } else {
            this->mStateFlags |= STATE_FOLLOW_LEADER;
            this->mFollowFrames = 0;
            f32 dt = gmScene->getFrameDelta();
            this->mActTimer = this->mActTimer + (1.0f / 30.0f) * dt;
            if (this->mActTimer >= 2.0f) {
                stopAct();
            }
        }
        return 0;
    }
    default:
        break;
    }
    // Give up when the actor no longer moves.
    bool stuck = isStuck();
    this->mLastPos = *this->mPlayer->getPosVector();
    if (stuck) {
        stopAct();
        return 0;
    }
    // Party members look for ground ahead, everyone else only for water.
    u32 flags = this->mPlayer->mKindFlags;
    if (flags & cf::CfObject::KIND_PC) {
        if (checkGroundAhead(0) != 0) {
            haltAct();
        }
    } else {
        if (isMoveBlocked()) {
            stopAct();
        }
    }
    {
        if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_HELD)
            && !this->mPlayer->isStatusActive(cf::BATTLE_STATUS_BIND)
            && !this->mPlayer->isStatusActive(cf::BATTLE_STATUS_NO_MOVE)) {
        } else {
            this->mMoveRate = 0.0f;
        }
    }
    return 1;
}
return 0;
}


// name-guess: heading from mCentre to the actor.
inline f32 cf::CtrlAct::getHeadingFromCentre() {
    ml::CVec3 d = *this->mPlayer->getPosVector() - this->mCentre;
    return nw4r::math::Atan2Rad(d.x, d.z);
}
// name-guess: starts a move of `timer` seconds around `target`, turning at most `range`.
inline void cf::CtrlAct::startAround(cf::CfObjectActor* target, f32 timer, f32 range) {
    this->mCentre = *target->getPosVector();
    this->mCentreRotY = target->getRotY();
    this->mActTimer = timer;
    this->mTurnRange = range;
    ml::CVec3 d = *this->mPlayer->getPosVector() - this->mCentre;
    this->mStartHeading = nw4r::math::Atan2Rad(d.x, d.z);
}
// name-guess: the owner's run speed, or 0 without a move object.
inline f32 cf::CtrlAct::getOwnerMoveRate() {
    if (this->mMoveObj != nullptr) {
        return *this->mMoveObj->getRunSpeed();
    }
    return 0.0f;
}
// name-guess: the share of the run speed this action moves at.
inline f32 cf::CtrlAct::getMoveRatio() {
    return this->mMoveRate;
}
// name-guess: whether the actor stands within `half` of the angle `offset` from the target's facing.
inline bool cf::CtrlAct::isNearHeading(f32 offset, f32 half) {
    ml::CVec3 d = *this->mPlayer->getPosVector() - this->mCentre;
    f32 heading = nw4r::math::Atan2Rad(d.x, d.z);
    f32 facing = this->mCentreRotY + offset;
    while (ml::pi <= facing) facing -= ml::tau;
    while (facing < -ml::pi) facing += ml::tau;
    f32 delta = heading - facing;
    while (ml::pi <= delta) delta -= ml::tau;
    while (delta < -ml::pi) delta += ml::tau;
    if ((-half <= delta && delta <= 0.0f) || (0.0f <= delta && delta <= half)) {
        return true;
    }
    return false;
}
// name-guess: the target of the actor, nullptr when it is gone.
inline cf::CfObjectActor* cf::CtrlAct::getTargetActor() {
    cf::CfObjectActor* target = getObjectActor(findObjectById(this->mPlayer->getTargetId()));
    if (target != nullptr) {
        return target;
    }
    return nullptr;
}
// name-guess: whether a unit step along `dir` leads off the ground.
inline bool cf::CtrlAct::isStepUnsafe(const ml::CVec3& dir) {
    ml::CVec3 step = dir * 1.0f;
    ml::CVec3 pos = *this->mPlayer->getPosVector() + step;
    if (!this->canWalkTo(&pos, 1)) {
        ml::CVec3 probe = pos + ml::CVec3(0.0f, 1.0f, 0.0f);
        bool missing = true;
        if (ScnColi_QueryVertical(&probe, -3.0f, ScnColi_slopeCos45, SCN_COLI_SKIP_PC, 0, 0) != 0) {
            if (ScnColi_GetHitNormal(0)->y > 0.0f) {
                missing = false;
            }
        }
        if (missing) {
            return true;
        }
    }
    return false;
}
// name-guess: whether the player can't be put at `pos`.
inline bool cf::CtrlAct::isSpotUnsafe(ml::CVec3& pos) {
    if (this->canUseRoutes()) {
        ml::CVec3 probe = pos + ml::CVec3(0.0f, 1.0f, 0.0f);
        bool missing = true;
        if (ScnColi_QueryVertical(&probe, -3.0f, ScnColi_slopeCos45, SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0) != 0) {
            if (ScnColi_GetHitNormal(0)->y > 0.0f) {
                missing = false;
            }
        }
        if (missing) {
            return true;
        }
        if (this->canWalkTo(&pos, 1)) {
            return false;
        }
        return true;
    }
    return false;
}
// name-guess: whether the owner has hardly moved since the last update.
inline bool cf::CtrlAct::isStuck() {
    bool stuck = false;
    ml::CVec3 d = *this->mPlayer->getPosVector() - this->mLastPos;
    f32 moved = d.lenSq();
    f32 limit = 0.009259259f * getOwnerMoveRate() * getMoveRatio();
    limit *= 0.5f;
    limit *= limit;
    u32 kind = this->mAct.mKind;
    if (kind != CtrlActFlags::CTRL_ACT_KIND_PURSUE &&
        kind != CtrlActFlags::CTRL_ACT_KIND_SWAY && moved < limit) {
        stuck = true;
    }
    return stuck;
}
void cf::CtrlAct::circleTarget() {
    if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER)) {
        stopAct();
        return;
    }
    cf::CfObjectActor* target = getTargetActor();
    if (target == nullptr) {
        stopAct();
        return;
    }
    switch (this->mAct.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP: {
        setRateByKind(0.5f, 1.0f);
        // 2/3 to 4/3 seconds, 50 to 100 degrees.
        f32 range;
        f32 t = (f32)(int)ml::math::mtRand(0x65) / 100.0f;
        f32 timer = 20.0f * (1.0f + t) / 30.0f;
        f32 percent = (f32)(int)ml::math::mtRand(0x65);
        range = (50.0f + 50.0f * percent / 100.0f) * ml::deg2rad;
        startAround(target, timer, range);
        pickCircleDir();
        this->mAct.mPhase = this->mAct.mPhase + 1;
    }
    // fallthrough
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE:
        this->mActTimer -= (1.0f / 30.0f) * gmScene->getFrameDelta();
        if (this->mActTimer <= 0.0f) {
            haltAct();
        } else {
            moveAroundCentre(target);
            f32 delta = getHeadingFromCentre() - this->mStartHeading;
            if (delta < 0.0f) {
                delta *= -1.0f;
            }
            if (delta > this->mTurnRange) {
                haltAct();
            }
        }
        break;
    }
}

// Backs off from the target by mParam metres.
void cf::CtrlAct::backOff() {
    if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER)) {
        stopAct();
        return;
    }
    cf::CfObjectActor* target = getTargetActor();
    if (target == nullptr) {
        stopAct();
        return;
    }
    switch (this->mAct.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP: {
        setRateByKind(0.25f, 0.5f);
        f32 speed = 0.2777778f * getOwnerMoveRate() * getMoveRatio();
        f32 timer = (f32)(u32)this->mAct.mParam / speed;
        startAround(target, timer, 0.0f);
        this->mAct.mMoveDir = CtrlActFlags::MOVE_DIR_BACK;
        this->mAct.mPhase = this->mAct.mPhase + 1;
    }
    // fallthrough
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE:
        this->mActTimer -= (1.0f / 30.0f) * gmScene->getFrameDelta();
        if (this->mActTimer <= 0.0f) {
            haltAct();
        } else {
            moveAroundCentre(target);
        }
        break;
    }
}

// Approaches the target to mParam metres. The goal is set once; without a distance the
// actor stops as soon as it has reached the target.
void cf::CtrlAct::approachTarget() {
    if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER)) {
        stopAct();
        return;
    }
    cf::CfObjectActor* target = getTargetActor();
    if (target == nullptr) {
        stopAct();
        return;
    }
    switch (this->mAct.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP: {
        // Goal: mParam metres from the target towards the actor, turned by up
        // to 10 degrees either way.
        ml::CVec3 dir = *this->mPlayer->getPosVector() - *target->getPosVector();
        dir.normalizeSub();
        nw4r::math::VEC3Scale(dir, dir, this->mAct.mParam);
        f32 rnd = (f32)((int)ml::math::mtRand(0xc9) - 0x64);
        f32 angle = 10.0f * rnd / 100.0f * ml::deg2rad;
        ml::CMat33 rot;
        rot.setRotY(angle);
        dir = rot * dir;
        this->mCentre = *target->getPosVector() + dir;
        ml::CVec3 move = this->mCentre - *this->mPlayer->getPosVector();
        f32 distance = PSVECMag(move);
        setRateByKind(0.5f, 1.0f);
        f32 speed = 0.2777778f * getOwnerMoveRate() * getMoveRatio();
        this->mActTimer = distance / speed;
        f32 heading = nw4r::math::Atan2Rad(move.x, move.z);
        this->mAct.mPhase = this->mAct.mPhase + 1;
        this->mMoveAngle = heading;
        this->mFaceAngle = heading;
    }
    // fallthrough
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE: {
        if (this->mAct.mParam == 0) {
            // Stop once the actor has reached the target.
            ml::CVec3 toTarget = *target->getPosVector() - *this->mPlayer->getPosVector();
            f32 distance = PSVECMag(toTarget);
            ml::CVec3 moved = *target->getPosVector() - this->mLastPos;
            if (distance < PSVECMag(moved)) {
                f32* extent = this->mPlayer->getHitRangeNear();
                f32 reach = extent[0] + target->mColi.mBodySize.x;
                if (distance < 0.9f * reach) {
                    haltAct();
                    return;
                }
            }
        }
        ml::CVec3 dir = this->mCentre - *this->mPlayer->getPosVector();
        dir.normalizeSub();
        this->mActTimer -= (1.0f / 30.0f) * gmScene->getFrameDelta();
        if (this->mActTimer <= 0.0f) {
            haltAct();
            return;
        }
        if (isStepUnsafe(dir)) {
            haltAct();
            return;
        }
        f32 heading = nw4r::math::Atan2Rad(dir.x, dir.z);
        this->mMoveAngle = heading;
        this->mFaceAngle = heading;
        break;
    }
    }
}

// Runs after the target along the route for two seconds.
void cf::CtrlAct::pursueTarget() {
    ml::CVec3 routePos;
    ml::CVec3 aimVec;
    cf::CfObjectActor* player = this->mPlayer;
    {
        if (!player->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER)) {
            stopAct();
            return;
        }
    }
    cf::CfObjectActor* t = getObjectActor(findObjectById(this->mPlayer->getTargetId()));
    cf::CfObjectActor* other;
    if (t != nullptr) {
        other = t;
    } else {
        other = nullptr;
    }
    if (other == nullptr) {
        stopAct();
        return;
    }
    f32 dt = gmScene->getFrameDelta();
    this->mActTimer -= (1.0f / 30.0f) * dt;
    if (this->mActTimer > 0.0f) {
        ml::CVec3* targetPos = other->getPosVector();
        if (this->findRoute(&routePos, targetPos) != 0) {
            u8 x8;
            this->computeAimVec(&aimVec, &x8, &routePos, 1, 0);
            f32 az = aimVec.z;
            f32 ax = aimVec.x;
            f32 heading = nw4r::math::Atan2Rad(ax, az);
            this->mMoveRate = 0.5f;
            this->mMoveAngle = heading;
            this->mFaceAngle = heading;
            return;
        }
    }
    haltAct();
}



int cf::CtrlAct::findRoute(ml::CVec3* out, const ml::CVec3* pos) { return 0; }

int cf::CtrlAct::computeAimVec(ml::CVec3* out, u8* outFlag, const ml::CVec3* goal, int lerp, int straight) { return 0; }

// Circles the target until the actor stands beside it: within a band around either side.
void cf::CtrlAct::goBeside() {
    if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER)) {
        stopAct();
        return;
    }
    cf::CfObjectActor* target = getTargetActor();
    if (target == nullptr) {
        stopAct();
        return;
    }
    switch (this->mAct.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP:
        // At most ten seconds around the place where the target is now, the shorter way.
        {
            setRateByKind(0.5f, 1.0f);
            startAround(target, 10.0f, 0.0f);
            pickNearerDir();
            this->mAct.mPhase = this->mAct.mPhase + 1;
            // fallthrough
        }
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE: {
        f32 dt = gmScene->getFrameDelta();
        this->mActTimer -= (1.0f / 30.0f) * dt;
        if (this->mActTimer <= 0.0f) {
            haltAct();
            break;
        }
        if (isNearHeading(90.0f * ml::deg2rad, 20.0f * ml::deg2rad)) {
            haltAct();
            break;
        }
        if (isNearHeading(-90.0f * ml::deg2rad, 20.0f * ml::deg2rad)) {
            haltAct();
            break;
        }
        moveAroundCentre(target);
        break;
    }
    default:
        break;
    }
}

void cf::CtrlAct::goBehind() {
    if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER)) {
        stopAct();
        return;
    }
    cf::CfObjectActor* target = getTargetActor();
    if (target == nullptr) {
        stopAct();
        return;
    }
    switch (this->mAct.mPhase) {
    case CtrlActFlags::CTRL_ACT_PHASE_SETUP:
        // At most ten seconds around the place where the target is now, the shorter way.
        {
            setRateByKind(0.5f, 1.0f);
            startAround(target, 10.0f, 0.0f);
            pickNearerDir();
            this->mAct.mPhase = this->mAct.mPhase + 1;
            // fallthrough
        }
    case CtrlActFlags::CTRL_ACT_PHASE_UPDATE: {
        f32 dt = gmScene->getFrameDelta();
        this->mActTimer -= (1.0f / 30.0f) * dt;
        if (this->mActTimer <= 0.0f) {
            haltAct();
            break;
        }
        if (isNearHeading(180.0f * ml::deg2rad, 30.0f * ml::deg2rad)) {
            haltAct();
        } else {
            moveAroundCentre(target);
        }
        break;
    }
    default:
        break;
    }
}

void cf::CtrlAct::warpBehind() {
    if (!this->mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER)) {
        stopAct();
        return;
    }
    cf::CfObjectActor* target = getTargetActor();
    if (target == nullptr) {
        stopAct();
        return;
    }
    // The spot right behind the target, clear of both bodies.
    f32 angle = target->getRotY();
    ml::CVec3 offset(0.0f, 0.0f, -1.0f);
    ml::CMat33 rot;
    rot.setRotY(angle);
    offset = rot * offset;
    f32* extent = this->mPlayer->getHitRangeNear();
    f32 reach = 0.9f * (extent[0] + target->mColi.mBodySize.x);
    nw4r::math::VEC3Scale(offset, offset, reach);
    ml::CVec3 pos = *target->getPosVector() + offset;
    if (isSpotUnsafe(pos)) {
        stopAct();
        return;
    }
    this->mPlayer->setPos(&pos);
    this->mPlayer->snapRotY(angle);
    stopAct();
}

// Sways to and fro for two seconds while it has an order.
void cf::CtrlAct::swayAround() {
    cf::CfObjectActor* player = this->mPlayer;
    if (!player->hasActorStatus(cf::ACTOR_STATE_ANY_ORDER)) {
        stopAct();
    } else {
        this->mActTimer -= (1.0f / 30.0f) * gmScene->getFrameDelta();
        if (this->mActTimer > 0.0f) {
            ml::CVec3 vec;
            if (this->calcSwayDir(&vec) != 0) {
                f32 az = vec.z;
                f32 ax = vec.x;
                f32 heading = nw4r::math::Atan2Rad(ax, az);
                this->mMoveRate = 0.5f;
                this->mMoveAngle = heading;
                this->mFaceAngle = heading;
            } else {
                this->mMoveRate = 0.0f;
            }
        } else {
            stopAct();
            this->mMoveRate = 0.0f;
        }
    }
}

int cf::CtrlAct::calcSwayDir(ml::CVec3* out) { return 0; }

void cf::CtrlAct::stopAct() {
    memset(&mCentre, 0, 0x2C);
    mPlayer->setActorSubStatus(cf::ACTOR_STATE_ORDER_NONE);
}

bool cf::CtrlAct::isTurnAllowed() {
    return !mAct.mIsActive;
}

// Starts a movement action. `param` is the distance for CTRL_ACT_KIND_APPROACH and the AI action
// (AI_ACTION_BACK_OFF_5 to _25) for CTRL_ACT_KIND_BACK_OFF.
void cf::CtrlAct::startMoveAct(u32 kind, int param) {
    memset(&this->mCentre, 0, 0x2c);
    this->mAct.mKind = kind;
    this->mAct.mIsActive = 1;
    this->mLastPos.x = this->mPlayer->getPosVector()->x;
    this->mLastPos.y = this->mPlayer->getPosVector()->y - 999.0f;
    this->mLastPos.z = this->mPlayer->getPosVector()->z;
    switch (this->mAct.mKind) {
    case CtrlActFlags::CTRL_ACT_KIND_APPROACH:
        this->mAct.mParam = param;
        break;
    case CtrlActFlags::CTRL_ACT_KIND_PURSUE:
    case CtrlActFlags::CTRL_ACT_KIND_SWAY:
        this->mActTimer = 2.0f;
        break;
    case CtrlActFlags::CTRL_ACT_KIND_BACK_OFF:
        switch (param) {
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_5:
            this->mAct.mParam = 5;
            break;
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_10:
            this->mAct.mParam = 10;
            break;
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_15:
            this->mAct.mParam = 15;
            break;
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_20:
            this->mAct.mParam = 20;
            break;
        case cf::CAIActionEntry::AI_ACTION_BACK_OFF_25:
            this->mAct.mParam = 25;
            break;
        default:
            this->mAct.mParam = 5;
            break;
        }
        break;
    default:
        break;
    }
}

void cf::CtrlAct::resetApproach() {
    f32 v = 1.0f;
    mWallCheckTimer = 0;
    mStuckFrames = 0;
    mSmoothRate = v;
    mFollowFrames = 0;
    mNoGroundFrames = 0;
    mNearTimer = 0;
    mStateFlags = mStateFlags & STATE_NEVER_MOVES;
}

// Picks the side to circle to. A party member goes to the side of the nearest of up to two
// other party members that is away from it; everyone else picks at random.
void cf::CtrlAct::pickCircleDir() {
    if (this->mPlayer->isKind(cf::CfObject::KIND_PC)) {
        cf::CfObjectActor* others[2] = {nullptr, nullptr};
        f32 distances[2] = {0.0f, 0.0f};
        ml::CVec3 offsets[2];
        u32 members[3] = {CfObjEnumList::ENUM_LEADER, CfObjEnumList::ENUM_MEMBER_2, CfObjEnumList::ENUM_MEMBER_3};
        u8 count = 0;
        for (int i = 0; i < 3; i++) {
            cf::CfObjectActor* member = nullptr;
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(members[i], 0);
            int id = holder.get()->findFirstUnmarkedId();
            if (id != 0) {
                member = static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(findObjectById(id)));
            }
            if (member != nullptr && member != this->mPlayer) {
                others[count] = member;
                offsets[count] = *member->getPosVector() - *this->mPlayer->getPosVector();
                distances[count] = PSVECMag(offsets[count]);
                count++;
            }
        }
        if (count == 0) {
            if (ml::math::mtRand(2) != 0) {
                this->mAct.mMoveDir = CtrlActFlags::MOVE_DIR_LEFT;
            } else {
                this->mAct.mMoveDir = CtrlActFlags::MOVE_DIR_RIGHT;
            }
            return;
        }
        int nearest = 0;
        if (count == 2 && distances[0] > distances[1]) {
            nearest = 1;
        }
        ml::CVec3 d = this->mCentre - *this->mPlayer->getPosVector();
        f32 heading = nw4r::math::Atan2Rad(d.x, d.z);
        f32 delta = heading - nw4r::math::Atan2Rad(offsets[nearest].x, offsets[nearest].z);
        while (ml::pi <= delta) delta -= ml::tau;
        while (delta < -ml::pi) delta += ml::tau;
        if (delta >= 0.0f) {
            this->mAct.mMoveDir = CtrlActFlags::MOVE_DIR_LEFT;
        } else {
            this->mAct.mMoveDir = CtrlActFlags::MOVE_DIR_RIGHT;
        }
    } else if (ml::math::mtRand(2) != 0) {
        this->mAct.mMoveDir = CtrlActFlags::MOVE_DIR_LEFT;
    } else {
        this->mAct.mMoveDir = CtrlActFlags::MOVE_DIR_RIGHT;
    }
}

// Picks the side that leads to the nearer of the two goal angles (beside or behind the target).
void cf::CtrlAct::pickNearerDir() {
    ml::CVec3 d = *this->mPlayer->getPosVector() - this->mCentre;
    f32 heading = nw4r::math::Atan2Rad(d.x, d.z);
    u32 kind = this->mAct.mKind;
    f32 a, b; // retail leaves them unset for any other kind
    if (kind == CtrlActFlags::CTRL_ACT_KIND_GO_BEHIND) {
        a = this->mCentreRotY + gCtrlActBehindAngles[0];
        b = this->mCentreRotY + gCtrlActBehindAngles[1];
    } else if (kind == CtrlActFlags::CTRL_ACT_KIND_GO_BESIDE) {
        a = this->mCentreRotY + gCtrlActMoveDirAngles[0];
        b = this->mCentreRotY + gCtrlActMoveDirAngles[1];
    }
    while (ml::pi <= a) a -= ml::tau;
    while (a < -ml::pi) a += ml::tau;
    while (ml::pi <= b) b -= ml::tau;
    while (b < -ml::pi) b += ml::tau;
    a = heading - a;
    while (ml::pi <= a) a -= ml::tau;
    while (a < -ml::pi) a += ml::tau;
    b = heading - b;
    while (ml::pi <= b) b -= ml::tau;
    while (b < -ml::pi) b += ml::tau;
    f32 absA = a;
    if (absA < 0.0f) {
        absA *= -1.0f;
    }
    f32 absB = b;
    if (absB < 0.0f) {
        absB *= -1.0f;
    }
    if ((absA < absB ? a : b) >= 0.0f) {
        this->mAct.mMoveDir = CtrlActFlags::MOVE_DIR_LEFT;
    } else {
        this->mAct.mMoveDir = CtrlActFlags::MOVE_DIR_RIGHT;
    }
}

int cf::CtrlAct::moveAroundCentre(cf::CfObjectActor* target) {
    // Moves in the direction mMoveDir relative to mCentre while facing `target`, and sets the
    // matching stick bits. Returns 0 and ends the action when the next step leaves the ground.
    f32 dirAngle = gCtrlActMoveDirAngles[this->mAct.mMoveDir];
    ml::CVec3 toTarget = *target->getPosVector() - *this->mPlayer->getPosVector();
    this->mFaceAngle = nw4r::math::Atan2Rad(toTarget.x, toTarget.z);
    ml::CVec3 toGoal = this->mCentre - *this->mPlayer->getPosVector();
    f32 centreHeading = nw4r::math::Atan2Rad(toGoal.x, toGoal.z);
    f32 moveHeading = centreHeading + dirAngle;
    while (ml::pi <= moveHeading) moveHeading -= ml::tau;
    while (moveHeading < -ml::pi) moveHeading += ml::tau;
    this->mMoveAngle = moveHeading;
    bool behind, ahead, right;
    f32 degrees = dirAngle * ml::rad2deg;
    bool left = false;
    if (degrees > 35.0f && degrees < 140.0f) left = true;
    right = false;
    if (degrees < -35.0f && degrees > -140.0f) right = true;
    ahead = false;
    if (degrees >= -35.0f && degrees <= 35.0f) ahead = true;
    behind = false;
    if (degrees >= 140.0f || degrees <= -140.0f) behind = true;
    if (left) {
        this->mInputFlags |= INPUT_LEFT;
    } else {
        this->mInputFlags &= ~INPUT_LEFT;
    }
    if (right) {
        this->mInputFlags |= INPUT_RIGHT;
    } else {
        this->mInputFlags &= ~INPUT_RIGHT;
    }
    if (ahead) {
        this->mInputFlags |= INPUT_FORWARD;
    } else {
        this->mInputFlags &= ~INPUT_FORWARD;
    }
    if (behind) {
        this->mInputFlags |= INPUT_BACK;
    } else {
        this->mInputFlags &= ~INPUT_BACK;
    }
    if (left || right) {
        this->mAct.mIsMovingSideways = 1;
    } else {
        this->mAct.mIsMovingSideways = 0;
    }
    f32 facing = this->mMoveAngle;
    this->mAct.mHasHeading = 1;
    ml::CVec3 dir(0.0f, 0.0f, 1.0f);
    ml::CMat33 rot;
    rot.setRotY(facing);
    dir = rot * dir;
    if (isStepUnsafe(dir)) {
        haltAct();
        return 0;
    }
    return 1;
}

bool cf::CtrlAct::canUseRoutes() { return false; }

bool cf::CtrlAct::canWalkTo(ml::CVec3* out, int flag) { return false; }

// Keeps a swimmer in the water: stops it and returns nonzero when there is no water deeper
// than 0.1 one metre ahead.
bool cf::CtrlAct::isMoveBlocked() {
    if ((this->mPlayer->mActorFlags & cf::CActorParam::ACTOR_FLAG_SWIMS) != 0) {
        cf::CActParamAnimGame* target = this->mPlayer->mTarget[0];
        if (target != nullptr && target->mWaterDepth > 0.0f) {
            f32 cos = nw4r::math::CosRad(this->mMoveAngle);
            f32 sin = nw4r::math::SinRad(this->mMoveAngle);
            ml::CVec3 pos = *this->mPlayer->getPosVector() + ml::CVec3(sin, 0.0f, cos);
            if (ScnColi_QueryVertical(&pos, 4.0f, ScnColi_slopeCos45, SCN_COLI_SKIP_ENE, 0, 1) != 0) {
                // Highest walkable entry under the next step.
                int best = -1;
                f32 bestY = -1e+06f;
                for (u32 i = 0; i < (u32)ScnColi_GetHitCount(); i++) {
                    if (ScnColi_GetHitNormal(i)->y >= 0.0f &&
                        bestY < ScnColi_GetHitPos(i)->y) {
                        bestY = ScnColi_GetHitPos(i)->y;
                        best = i;
                    }
                }
                if (best >= 0 && ScnColi_HitHasFlag(SCN_COLI_WATER, best)) {
                    // Next entry below it: a drop of more than 0.1 doesn't block.
                    f32 low = bestY - 100.0f;
                    for (int i = 0; i < ScnColi_GetHitCount(); i++) {
                        if (best != i && bestY > ScnColi_GetHitPos(i)->y &&
                            low < ScnColi_GetHitPos(i)->y) {
                            low = ScnColi_GetHitPos(i)->y;
                        }
                    }
                    if (bestY - low > 0.1f) {
                        return false;
                    }
                }
            }
        }
    } else {
        return false;
    }
    this->mMoveRate = 0.0f;
    return true;
}

// Looks at the ground 0.8 metres ahead and sets the STATE_GROUND_ bits of mStateFlags. Returns nonzero when there is
// none, or when it hurts or is too deep.
int cf::CtrlAct::checkGroundAhead(int unused) {
    this->mStateFlags &= ~STATE_GROUND_ALL;
    cf::CActParamAnimGame* anim = this->mPlayer->mTarget[0];
    if (anim != nullptr) {
        f32 cos = nw4r::math::CosRad(this->mMoveAngle);
        f32 y;
        f32 z = this->mPlayer->getPosVector()->z + 0.8f * cos;
        y = this->mPlayer->getPosVector()->y + 2.0f;
        f32 sin = nw4r::math::SinRad(this->mMoveAngle);
        ml::CVec3 local(this->mPlayer->getPosVector()->x + 0.8f * sin, y, z);
        if (ScnColi_QueryVertical(&local, -13.0f, ScnColi_slopeCos45, SCN_COLI_SKIP_PC, 0, 1) != 0) {
            f32 bestY = -1e+06f;
            int best = -1;
            for (u32 i = 0; i < (u32)ScnColi_GetHitCount(); i++) {
                if (bestY < ScnColi_GetHitPos(i)->y) {
                    bestY = ScnColi_GetHitPos(i)->y;
                    best = i;
                }
            }
            if (best >= 0) {
                if (ScnColi_GetHitNormal(best)->y < 0.0f) {
                    f32 py = this->mPlayer->getPosVector()->y;
                    if (bestY <= py) {
                        return 1;
                    }
                }
                this->mStateFlags |= STATE_GROUND_AHEAD;
                if (ScnColi_HitHasFlag(SCN_COLI_WATER, best)) {
                    f32 low = bestY - 100.0f;
                    for (int i = 0; i < ScnColi_GetHitCount(); i++) {
                        if (best != i && bestY > ScnColi_GetHitPos(i)->y
                            && low < ScnColi_GetHitPos(i)->y) {
                            low = ScnColi_GetHitPos(i)->y;
                        }
                    }
                    if (bestY - low > anim->mSwimDepth) {
                        this->mStateFlags |= STATE_GROUND_TOO_DEEP;
                        return 1;
                    }
                }
            }
            if (ScnColi_HitHasFlag(SCN_COLI_DAMAGE, best)) {
                if ((anim->mMoveFlags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR) == 0) {
                    this->mStateFlags |= STATE_GROUND_HURTS;
                    return 1;
                }
            }
        } else {
            return 1;
        }
    }
    return 0;
}

// Walks a party member to `pos`. When something is in the way for 30 updates it goes back
// three metres, then to one side, and only then on to the target. `cannotMove` drops the detour.
void cf::CtrlAct::walkToTarget(ml::CVec3* pos, cf::CfObjectActor* targetActor, int cannotMove) {
    u16 level;
    u16 aheadLevel;
    ml::CVec3* target = pos;
    if (cannotMove != 0) {
        this->mStateFlags &= ~(STATE_ON_DETOUR | STATE_DETOUR_FIRST | STATE_DETOUR_SECOND | STATE_SEEK_SECOND |
            STATE_LONG_PROBE);
        this->mStuckFrames = 0;
    } else if (this->mStateFlags & STATE_ON_DETOUR) {
        // Heading for a detour point.
        target = &this->mDetourPos;
        if (this->mStateFlags & (STATE_DETOUR_FIRST | STATE_DETOUR_SECOND)) {
            this->mStuckFrames++;
            if (this->mStuckFrames >= 30 && (this->mStuckFrames & 0xf) == 15) {
                if (sColiManager->isPointInside(this->mPlayer->getColi(), this->mDetourPos + ml::CVec3(0.0f, 0.5f, 0.0f), 0, 0)) {
                    this->mStuckFrames = 120;
                }
            }
            if (this->mStuckFrames >= 120) {
                this->mStateFlags &= ~STATE_DETOUR_ALL;
                this->mStuckFrames = 0;
            } else {
                ml::CVec3 d;
                d.sub(*this->mPlayer->getPosVector(), this->mDetourPos);
                if (this->mStateFlags & STATE_DETOUR_FIRST) {
                    if (d.x * d.x + d.z * d.z <= 2.25f) {
                        this->mStuckFrames = 0;
                        this->mStateFlags |= STATE_SEEK_SECOND;
                        this->mStateFlags &= ~STATE_DETOUR_FIRST;
                    }
                } else {
                    if (d.x * d.x + d.z * d.z <= 2.25f) {
                        this->mStuckFrames = 0;
                        this->mStateFlags &= ~STATE_DETOUR_ALL;
                    }
                }
            }
        }
        if (this->mStateFlags & STATE_SEEK_SECOND) {
            // Try a second point to either side of the first.
            level = targetActor->mColi.mLevel;
            targetActor->mColi.mLevel = 1;
            bool missed = true;
            for (int i = 0; i < 2; i++) {
                f32 side = (i & 1) ? 1.0f : -1.0f;
                f32 angle = side * (0.5f * ml::quarterpi * (this->mStuckFrames & 1) + ml::quarterpi) + this->mBlockedRotY;
                ml::CVec3 dir(nw4r::math::SinRad(angle), 0.0f, nw4r::math::CosRad(angle));
                ml::CVec3 from(this->mPlayer->getPosVector()->x, 1.0f + this->mPlayer->getPosVector()->y,
                               this->mPlayer->getPosVector()->z);
                ml::CVec3 to = from + dir * 5.0f;
                if (!sColiManager->hitSegment(&this->mPlayer->mColi, from, to, 0, 0, nullptr) &&
                    this->canWalkTo(&to, 1)) {
                    this->mStateFlags &= ~STATE_SEEK_SECOND;
                    this->mStateFlags |= STATE_DETOUR_SECOND;
                    this->mStuckFrames = 0;
                    this->mDetourPos = to;
                    missed = false;
                    break;
                }
            }
            targetActor->mColi.mLevel = level;
            if (missed) {
                this->mStuckFrames++;
                if (this->mStuckFrames >= 2) {
                    this->mStuckFrames = 0;
                    this->mStateFlags &= ~STATE_DETOUR_ALL;
                }
                ml::CVec3 d;
                d.sub(*this->mPlayer->getPosVector(), this->mDetourPos);
                if (d.x * d.x + d.z * d.z <= 0.25f) {
                    target = pos;
                }
            }
        }
    } else {
        // Not on a detour: look ahead for something in the way.
        aheadLevel = targetActor->mColi.mLevel;
        targetActor->mColi.mLevel = 1;
        ml::CVec3 dir(nw4r::math::SinRad(this->mPlayer->getRotY()), 0.0f,
                      nw4r::math::CosRad(this->mPlayer->getRotY()));
        ml::CVec3 from(this->mPlayer->getPosVector()->x, 1.0f + this->mPlayer->getPosVector()->y,
                       this->mPlayer->getPosVector()->z);
        bool blocked = false;
        if (sColiManager->hitSegment(&this->mPlayer->mColi, from, from + dir * 2.0f, 0, 0, nullptr)) {
            blocked = true;
        } else {
            f32 length = (this->mStateFlags & STATE_LONG_PROBE) ? 1.2f : 1.6f;
            from.y += 0.5f;
            if (sColiManager->hitSphere(&this->mPlayer->mColi, from + dir * length, 0, 0, nullptr, 0.5f)) {
                blocked = true;
            } else if (this->mStateFlags & STATE_LONG_PROBE) {
                this->mStateFlags &= ~STATE_LONG_PROBE;
            } else {
                this->mStateFlags |= STATE_LONG_PROBE;
            }
        }
        if (blocked) {
            if (this->mStuckFrames++ >= 30) {
                this->mStuckFrames = 0;
                this->mBlockedRotY = this->mPlayer->getRotY();
                f32 angle = this->mBlockedRotY + ml::pi;
                ml::CVec3 back(nw4r::math::SinRad(angle), 0.0f, nw4r::math::CosRad(angle));
                this->mDetourPos = *this->mPlayer->getPosVector() + back * 3.0f;
                if (this->canWalkTo(&this->mDetourPos, 1)) {
                    this->mStateFlags |= STATE_ON_DETOUR | STATE_DETOUR_FIRST;
                    target = &this->mDetourPos;
                }
            }
        } else {
            this->mStuckFrames = 0;
        }
        targetActor->mColi.mLevel = aheadLevel;
    }
    if (this->mStateFlags & STATE_WAITING) {
        // Waiting next to the target.
        this->mMoveRate = 0.0f;
        if ((int)this->mAct.mWait - 1 <= 0) {
            this->mStateFlags &= ~STATE_WAITING;
        } else {
            this->mAct.mWait--;
        }
        return;
    }
    ml::CVec3 aim;
    u8 near;
    if (this->computeAimVec(&aim, &near, target, 1, 0) != 0) {
        f32 heading = nw4r::math::Atan2Rad(aim.x, aim.z);
        this->mMoveAngle = heading;
        if (checkGroundAhead(0) != 0) {
            if (this->mStateFlags & STATE_GROUND_TOO_DEEP) {
                this->mMoveAngle = heading;
                this->mMoveRate = 0.0f;
                this->mNoGroundFrames = 0;
            } else if (!(this->mStateFlags & STATE_GROUND_AHEAD)) {
                if ((s8)this->mNoGroundFrames++ >= 40) {
                    this->mNoGroundFrames = 45;
                    this->mMoveAngle = heading;
                    this->mMoveRate = 0.0f;
                }
            }
        } else {
            this->mNoGroundFrames = 0;
        }
        if (near != 0) {
            if (this->mMoveRate) {
                f32 dx = pos->x - this->mPlayer->getPosVector()->x;
                f32 dz = pos->z - this->mPlayer->getPosVector()->z;
                f32 reach = 2.0f * this->mPlayer->getColiRadius();
                if (dx * dx + dz * dz <= reach) {
                    this->mAct.mWait = 60;
                    this->mStateFlags |= STATE_WAITING;
                    this->mMoveRate = 0.0f;
                }
            }
        }
        this->mFaceAngle = this->mMoveAngle;
    } else {
        this->mNoGroundFrames = 0;
        f32 heading = nw4r::math::Atan2Rad(aim.x, aim.z);
        this->mMoveAngle = heading;
        if (checkGroundAhead(0) != 0) {
            this->mMoveAngle = heading;
            this->mMoveRate = 0.0f;
        }
        if (this->mMoveRate) {
            f32 dx = pos->x - this->mPlayer->getPosVector()->x;
            f32 dz = pos->z - this->mPlayer->getPosVector()->z;
            f32 reach = 2.0f * this->mPlayer->getColiRadius();
            if (dx * dx + dz * dz <= reach) {
                this->mStateFlags |= STATE_WAITING;
                this->mAct.mWait = 60;
                this->mMoveRate = 0.0f;
            }
        }
        this->mFaceAngle = this->mMoveAngle;
    }
}

void cf::CtrlAct::walkToTargetEne(ml::CVec3* pos) {
    bool probing = false;
    ml::CVec3 aim;
    u8 aimFlag;
    if ((this->mPlayer->mActorFlags & cf::CActorParam::ACTOR_FLAG_FLIES) != 0) {
        // Every 120 updates, look for a wall between the player and the target.
        probing = true;
        if ((s8)this->mWallCheckTimer-- <= 0) {
            this->mWallCheckTimer = 120;
            if (probeSegment(*this->mPlayer->getPosVector() + ml::CVec3(0.0f, 1.5f, 0.0f),
                                 *pos + ml::CVec3(0.0f, 1.5f, 0.0f), SCN_COLI_SKIP_ENE | SCN_COLI_WATER) != 0) {
                this->mStateFlags &= ~STATE_CLEAR_LINE;
            } else {
                this->mStateFlags |= STATE_CLEAR_LINE;
            }
        }
    }
    if (this->mStateFlags & STATE_CLEAR_LINE) {
        this->mStateFlags &= ~STATE_NO_ROUTE;
        this->computeAimVec(&aim, &aimFlag, pos, 1, 1);
    } else if (this->computeAimVec(&aim, &aimFlag, pos, 1, 0) == 0) {
        this->mStateFlags |= STATE_NO_ROUTE;
        if (!probing) {
            f32 cos = nw4r::math::CosRad(this->mMoveAngle);
            f32 y;
            f32 z = this->mPlayer->getPosVector()->z + 0.5f * cos;
            y = this->mPlayer->getPosVector()->y + 2.0f;
            f32 sin = nw4r::math::SinRad(this->mMoveAngle);
            ml::CVec3 ahead(this->mPlayer->getPosVector()->x + 0.5f * sin, y, z);
            if (ScnColi_QueryVertical(&ahead, -13.0f, ScnColi_slopeCos45, SCN_COLI_SKIP_ENE, 0, 0) == 0) {
                this->mMoveRate = 0.0f;
            } else if (this->mStateFlags & STATE_STUCK) {
                this->mMoveRate = 0.0f;
                if (this->mPlayer->mTarget[0] != nullptr &&
                    !(this->mPlayer->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_PUSHED)) {
                    this->mStuckFrames += 1;
                } else {
                    this->mStuckFrames += 2;
                }
                if (this->mStuckFrames >= 60) {
                    this->mStuckFrames = 0;
                    this->mStateFlags &= ~STATE_STUCK;
                }
            } else {
                if (this->mPlayer->mTarget[0] != nullptr &&
                    (this->mPlayer->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_PUSHED)) {
                    this->mStuckFrames += 1;
                    if (this->mStuckFrames >= 15) {
                        this->mStuckFrames = 0;
                        this->mStateFlags |= STATE_STUCK;
                    }
                } else {
                    this->mStuckFrames = 0;
                }
            }
        }
        f32 dx = pos->x - this->mPlayer->getPosVector()->x;
        f32 dz = pos->z - this->mPlayer->getPosVector()->z;
        if (dx * dx + dz * dz <= this->mPlayer->mColi.mBodySize.x * this->mPlayer->mColi.mBodySize.x) {
            this->mMoveRate = 0.0f;
        }
    } else {
        this->mStateFlags &= ~(STATE_NO_ROUTE | STATE_STUCK);
        this->mStuckFrames = 0;
    }
    turnTowards(aim);
}



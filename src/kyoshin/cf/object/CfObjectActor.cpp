#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "monolib/math/Utility.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/OrderConfigVoice.hpp"  // findObjectById imports
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::testGameFlags (static member)
#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/cf/CfMapItemManager.hpp"  // setActorStatus / testActorStatus
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/menu/CMenuBattleDamage.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// name-guess. Dead-stripped from retail. Evidence: a 0.0f stands in the pool in front of the first literal of
// notifyEntryUpdated.
f32 CfObjectActor_PoolAnchor(f32 value) {
    return value < 0.0f ? 0.0f : value;
}

namespace cf {

CfObjectActor::CfObjectActor() : CActorParam(static_cast<CfObjectMove*>(this), nullptr) {
    setActorStatus(cf::ACTOR_STATE_IDLE);
    setOwner(this);
    mPartnerId = 0;
    mActBranch = -1;
}

// Both bases carry a name slot (CBattleState via CActorParam, and
// CObjectParam via CfObjectMove); the override picks the object's name.
const char* CfObjectActor::getObjectName() {
    return CfObjectMove::getObjectName();
}

} // namespace cf

// The vision keeps a copy of every battle actor (CVision::mSlots): the first
// function saves the actor when the vision opens, the second restores it when
// the vision ends. Called from CVision.cpp.
void cf::CfObjectActor::saveToVision(cf::CVisionSlot* dst) {
    dst->mState = *this;
    dst->mBattleState = *this;
    dst->mAttackTimer = *getAttackTimer();
    dst->mDownGauge = getDownGauge();
    dst->mFaintGauge = getFaintGauge();
    dst->mTableStats = *getTableStats();
    dst->mCurrentStats = *getCurrentStats();
    dst->mStatusEntries = *getEntryArray();
    dst->mHateTable = *getHateTable();
    dst->mTargetId = getTargetId();
    dst->mLastTargetId = getLastTargetId();
    dst->mArtsSet = *getArtsSet2();
    dst->mAttackSet = *getAttackSet2();
    dst->mPos = *getPosVector();
    dst->mHeadAngle = getRotY();
    dst->mAnimPos = mTarget[0]->mVelocity;
    saveQueue(&dst->mCurrentAction, &dst->mActionQueue);
    dst->mMoveState = mTarget[0]->mMoveState;
    dst->mActionId = mTarget[0]->mData.mMain.mActionId;
    dst->mAnimTime = mTarget[0]->getAttachedAnimTime();
    dst->mActBranch = getMoveSnapshot()->mActBranch;
    if (mTarget[0]->mFlags.test(CActParamAnim::ANIM_MET_WALL)) {
        dst->mWallDir = mTarget[0]->mWallDir;
    } else {
        dst->mWallDir.set(0.0f, 0.0f, 0.0f);
    }
    dst->mFallStartY = mTarget[0]->mFallStartY;
    for (int i = 0; i < 2; i++) {
        cf::CActParamAnimGame* anim = getSubAnimTarget(i);
        if (anim != nullptr) {
            dst->mPartActionIds[i] = anim->mData.mMain.mActionId;
            dst->mPartAnimTimes[i] = anim->getAttachedAnimTime();
            dst->mPartMoveStates[i] = anim->mMoveState;
        }
    }
    dst->mMoveSnapshot = *getMoveSnapshot();
    memcpy(dst->mMoves, mMoves, sizeof(dst->mMoves));
    dst->mMoveIndex = mMoveIndex;
    dst->mActionNo = getController()->mActionNo;
    dst->mDamageVariant = getController()->mDamageVariant;
    dst->mTension = *getTensionGauge();
}

void cf::CfObjectActor::restoreFromVision(cf::CVisionSlot* src) {
    static_cast<cf::CObjectState&>(*this) = src->mState;
    static_cast<cf::CBattleState&>(*this) = src->mBattleState;
    for (int i = 0; i < 0x68; i++) {
        cf::CBattleStateEntry* entry = &mStatus.entries[i];
        if (entry->mId != 0) {
            mImpl->startStatusEffect(entry->mId);
        }
    }
    setAttackTimer(src->mAttackTimer);
    setDownGauge(src->mDownGauge);
    setFaintGauge(src->mFaintGauge);
    mTableStats = src->mTableStats;
    mCurrentStats = src->mCurrentStats;
    copyStatusEntries(&src->mStatusEntries);
    setHateTable(&src->mHateTable);
    setTargetId(src->mTargetId);
    setLastTargetId(src->mLastTargetId);
    setArtsSet(&src->mArtsSet);
    setAttackSet(&src->mAttackSet);
    trailer = src->mCurrentAction;
    restoreQueue(&src->mCurrentAction, &src->mActionQueue);
    *getMoveSnapshot() = src->mMoveSnapshot;
    memcpy(mMoves, src->mMoves, sizeof(src->mMoves));
    mMoveIndex = src->mMoveIndex;
    getController()->mActionNo = src->mActionNo;
    getController()->mDamageVariant = src->mDamageVariant;
    mTension = src->mTension;
    mTarget[0]->setMoveState(src->mMoveState);
    if (src->mActionId == 6) {
        mTarget[0]->setKnockedAway(1);
    }
    setPos(&src->mPos);
    mTarget[0]->mFallStartY = src->mFallStartY;
    if (mTarget[0]->mLatchedActionNo != 0) {
        mTarget[0]->clearLatchedAction();
        *getSelectedMove() = src->mMoveSnapshot;
    }
    if (src->mActionId == 0x1B) {
        startAct(cf::ACTION_IDLE, 1, -1, 1);
    } else if (src->mActionId == 2) {
        if (mKindFlags & cf::CfObject::KIND_PC) {
            if (mDataIndex == cf::CHARA_REYN) {
                if (mTarget[0]->mMoveState == 12) {
                    mTarget[0]->setMoveState(11);
                }
            } else if (mDataIndex == cf::CHARA_SHARLA) {
                if (12 <= mTarget[0]->mMoveState && mTarget[0]->mMoveState <= 14) {
                    mTarget[0]->setMoveState(11);
                }
            }
        }
        startAct(src->mActionId, 1, src->mActBranch, 1);
    } else {
        startAct(src->mActionId, 1, -1, 1);
    }
    mTarget[0]->setAttachedAnimFrame(src->mAnimTime);
    mTarget[0]->setAnimVelocity(&src->mAnimPos);
    if (src->mActionId == 6) {
        if (src->mWallDir.x || src->mWallDir.y || src->mWallDir.z) {
            mTarget[0]->mFlags.set(CActParamAnim::ANIM_MET_WALL);
            mTarget[0]->mWallDir = src->mWallDir;
        }
    }
    for (int i = 0; i < 2; i++) {
        cf::CActParamAnimGame* anim = getSubAnimTarget(i);
        if (anim != nullptr) {
            anim->setAttachedAnimFrame(src->mPartAnimTimes[i]);
        }
    }
    if (src->mMoveState == 0) {
        mImpl->onItemMount(nullptr, 1, 0);
        mImpl->onItemMount(nullptr, 1, 1);
    }
    setPos(&src->mPos);
    snapRotY(src->mHeadAngle);
    setTransparency(0.0f);
    stopFade();
}

namespace cf {

void CfObjectActor::addHate(CfObjectActor* target, float a, float b, float c) {
    if (target == nullptr) return;
    if (mObjectId == target->mObjectId) return;
    this->cf::CActorParam::addHate(target, a, b, c);
}

void CfObjectActor::notifyEntryUpdated(CBattleStateEntry* entry) {
    CActorParam::notifyEntryUpdated(entry);
    switch (entry->mId) {
    case 0xE5:
        setTransparency(0.5f);
        break;
    case 0x10: {
        if ((mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES) != 0 && mSpikeElem != 0) {
            cf::CBattleStateEntry buf;
            std::memset(&buf, 0, 0x34);
            buf.mGiverId = mObjectId;
            buf.mSourceKey = 0;
            buf.mId = (u16)mSpikeElem;
            buf.mValue = mSpikeDmg;
            buf.mValue2 = (u16)mSpikeRange;
            buf.mValue3 = (u16)mSpikeState;
            buf.mMaxValue = (u16)mSpikeStateVal;
            buf.mTimeLeft = 0.0f;
            buf.mFlags = cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT | cf::CBattleStateEntry::FLAG_SHORT_INTERVAL;
            enterStatusEntry(&buf);
        }
        break;
    }
    default:
        break;
    }
    mImpl->dispatchStart(entry);
}

void CfObjectActor::notifyEntryRemoved(CBattleStateEntry* entry) {
    CActorParam::notifyEntryRemoved(entry);
    int v = entry->mId;
    switch (v) {
    case 0xE5:
        setTransparency(0.0f);
        break;
    case cf::BATTLE_STATUS_DOWN: {
        if ((mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES) != 0 && mSpikeElem != 0) {
            clearStatusId((int)mSpikeElem);
        }
        break;
    }
    default:
        break;
    }
    mImpl->dispatchEvent(entry);
}

void CfObjectActor::clearStatusPair() {
    this->clearStatusId(cf::BATTLE_STATUS_FAINT);
    this->clearStatusId(cf::BATTLE_STATUS_DOWN);
}

void CfObjectActor::flushStatusPair() {
    this->clearStatusId(cf::BATTLE_STATUS_FAINT);
    this->clearStatusId(cf::BATTLE_STATUS_DOWN);
}

void CfObjectActor::setHp(float val) {
    float f = (float)(int)val;
    if ((gmGameFlags & GAME_FLAG_VOICE_EVENT) == 0 && (gmPauseFlags & PAUSE_FLAG_GAME_OVER) == 0) {
        if (f < 1.0f) {
            if ((*(&cf::CBattleManager::getInstance()->mChain)).ProbeActorReady(this) != 0) {
                f = 1.0f;
            }
        }
        mCurrentStats.hp = f;
        releaseVisionSlot(this, nullptr);
    }
}

void CfObjectActor::applyDamage(float value, DamageType type, int dir, int flags) {
    float f = (float)(int)value;
    if ((gmGameFlags & GAME_FLAG_VOICE_EVENT) != 0) return;
    if ((gmPauseFlags & PAUSE_FLAG_GAME_OVER) != 0) return;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0 &&
        cf::CBattleManager::isVisionState(&cf::CVision::openPairEngage)) {
        return;
    }

    flags &= 0x3FFFFFFF;
    if (f > 0.0f) {
        CMenuBattleDamage::setSelectAnim2Flag((flags & (cf::CActorMove::RESULT_SET |
            cf::CActorMove::RESULT_TENSION_BONUS)) != 0);
        CMenuBattleDamage::setShowEfctPic(0);
        CMenuBattleDamage::setAsteriskNum(0);
    } else {
        CMenuBattleDamage::setSelectAnim2Flag((flags & (cf::CActorMove::RESULT_SET |
            cf::CActorMove::RESULT_CRITICAL)) != 0);
        CMenuBattleDamage::setShowEfctPic((flags & (cf::CActorMove::RESULT_SET |
            cf::CActorMove::RESULT_CONDITION_MET)) != 0);
        if ((flags & (cf::CActorMove::RESULT_PHYS_RESIST_LOW | cf::CActorMove::RESULT_ETHER_RESIST_LOW |
            cf::CActorMove::RESULT_SET)) != 0) {
            CMenuBattleDamage::setAsteriskNum(1);
        } else if ((flags & (cf::CActorMove::RESULT_PHYS_RESIST_HIGH | cf::CActorMove::RESULT_ETHER_RESIST_HIGH |
            cf::CActorMove::RESULT_SET)) != 0) {
            CMenuBattleDamage::setAsteriskNum(2);
        } else {
            CMenuBattleDamage::setAsteriskNum(0);
        }
    }
    if (f < 0.0f && this->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE) != 0) {
        f = 0.0f;
    }
    // Status 0x33. One pointer serves all statuses below.
    cf::CBattleStateEntry* ep = nullptr;
    if (this->isStatusActive(cf::BATTLE_STATUS_BARRIER) != 0) {
        if ((flags & (cf::CActorMove::RESULT_INSTANT_DEATH | cf::CActorMove::RESULT_SET)) == 0) {
            ep = this->findStatusEntry(cf::BATTLE_STATUS_BARRIER);
            if (ep != nullptr) {
                if ((flags & (cf::CActorMove::RESULT_SET | cf::CActorMove::RESULT_BARRIER)) != 0) {
                    CMenuBattleDamage::filterNotifyDamage(mObjectId, 3, 0x10);
                    if (f > 0.0f) {
                        ep->mValue2 = (s16)(s32)f;
                        releaseVisionSlot(this, nullptr);
                        return;
                    }
                    removeStatusEntry(ep);
                    if (0.0f == f) return;
                } else {
                    if (f <= 0.0f) {
                        ep->mValue2 -= -f;
                        CMenuBattleDamage::filterNotifyDamage(mObjectId, 3, 0x10);
                        if (ep->mValue2 <= 0) {
                            f = (float)ep->mValue2;
                            removeStatusEntry(ep);
                            if (0.0f == f) return;
                        } else {
                            releaseVisionSlot(this, nullptr);
                            return;
                        }
                    }
                }
            }
        }
    }
    if (f > 0.0f && this->isStatusActive(cf::BATTLE_STATUS_NO_HEAL) != 0) return;
    // Round the gauge to the nearest int (half away from zero), then clamp.
    mCurrentStats.hp += f;
    mCurrentStats.hp = ml::math::round(mCurrentStats.hp);
    if (mCurrentStats.hp < 1.0f) {
        mCurrentStats.hp = 0.0f;
    }
    float v = mCurrentStats.hp;
    float mx = mCurrentStats.maxHp;
    if (v < 0.0f) {
        mCurrentStats.hp = 0.0f;
    } else if (v > mx) {
        mCurrentStats.hp = mx;
    }
    CMenuBattleDamage::setDamageType(type);
    CMenuBattleDamage::setDamageDir(dir);
    if (f <= 0.0f) {
        CMenuBattleDamage::notifyDamage(mObjectId, (u32)(s32)-f);
        (*(&cf::CBattleManager::getInstance()->mChain)).addDamage(this, -f);
    } else {
        CMenuBattleDamage::notifyDamage(mObjectId, (u32)(s32)f);
    }
    if (f <= 0.0f) {
        // Status 0xC3: scale a ratio from the entry value.
        if (this->isStatusActive(0xC3) != 0) {
            ep = this->findStatusEntry(0xC3);
            if (ep != nullptr) {
                f = 1.0f;
                if (ep->mValue != 0) {
                    f = (float)ep->mValue * (this->getMaxHp() / 100.0f);
                }
                if (this->getHp() < f) {
                    this->setHp(f);
                }
            }
        }
        // Status 0x92: party-list length gated proc.
        if (this->isStatusActive(cf::BATTLE_STATUS_SURVIVE_CHANCE) != 0) {
            if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) {
                int statusValue = 0;
                if (this->isStatusActive(cf::BATTLE_STATUS_GEM_CHANCE_UP) != 0) {
                    statusValue = this->findStatusEntry(cf::BATTLE_STATUS_GEM_CHANCE_UP)->mValue;
                }
                ep = this->findStatusEntry(cf::BATTLE_STATUS_SURVIVE_CHANCE);
                if (ep != nullptr) {
                    if (this->getHp() < 1.0f) {
                        s32 val = ep->mValue;
                        if (ep->mSource == cf::CBattleStateEntry::SOURCE_GEM) val += statusValue;
                        if ((flags & (cf::CActorMove::RESULT_SURVIVED | cf::CActorMove::RESULT_SET)) != 0) {
                            this->setHp(1.0f);
                        } else if (rand() % 100 < val) {
                            this->setHp(1.0f);
                        }
                    }
                }
            }
        }
        // Status 0xFC: gauge drain block.
        if (this->isStatusActive(cf::BATTLE_STATUS_SURVIVE) != 0) {
            ep = this->findStatusEntry(cf::BATTLE_STATUS_SURVIVE);
            if (ep != nullptr) {
                if (this->getHp() < 1.0f) {
                    float g = this->getMaxHp();
                    f = 0.01f * ((float)ep->mValue * g);
                    f *= cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, this, nullptr);
                    this->addHp(f);
                    clearStatusId(cf::BATTLE_STATUS_SURVIVE);
                    cf::CBattleManager::getInstance()->mPartyGauge.addClamped(0x32);
                }
            }
        }
        // Status 0x100: same drain block plus a decay add and flag.
        if (this->isStatusActive(cf::BATTLE_STATUS_SURVIVE_2) != 0) {
            ep = this->findStatusEntry(cf::BATTLE_STATUS_SURVIVE_2);
            if (ep != nullptr) {
                if (this->getHp() < 1.0f) {
                    float g = this->getMaxHp();
                    f = 0.01f * ((float)ep->mValue * g);
                    f *= cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, this, nullptr);
                    this->addHp(f);
                    clearStatusId(cf::BATTLE_STATUS_SURVIVE_2);
                    this->addTp(50.0f);
                    cf::CBattleManager::getInstance()->clearEventNotify(this, (u16)0x93);
                }
            }
        }
        if (this->getHp() < 1.0f) {
            if ((*(&cf::CBattleManager::getInstance()->mChain)).ProbeActorReady(this) != 0) {
                this->setHp(1.0f);
            }
        }
    }
    releaseVisionSlot(this, nullptr);
}

void CfObjectActor::addHp(float value) {
    if (value <= 0.0f) {
        this->applyDamage(value, DAMAGE_TYPE_HIT, 0, 0);
    } else {
        this->applyDamage(value, DAMAGE_TYPE_RECOVERY, 0, 0);
    }
}

void CfObjectActor::takeDamageValue(float value, int flags) {
    if (value <= 0.0f) {
        this->applyDamage(value, DAMAGE_TYPE_HIT, 0, flags);
    } else {
        this->applyDamage(value, DAMAGE_TYPE_RECOVERY, 0, flags);
    }
}

void CfObjectActor::addDownGauge(int delta) {
    s16 max = mDownGaugeMax;
    // The parameter is cut to s16 here.
    mDownGauge += (s16)delta;
    if (mDownGauge < 0) {
        mDownGauge = 0;
    } else if (mDownGauge > max) {
        mDownGauge = (u16)max;
    }
    if (hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE) != 0) {
        // The right side is called first.
        if (this->getDownGauge() == this->getDownGaugeMax()) {
            int mx = this->getDownGaugeMax();
            this->setDownGauge(mx - 1);
        }
    }
}

void CfObjectActor::addFaintGauge(int delta) {
    s16 max = mFaintGaugeMax;
    // The parameter is cut to s16 here.
    mFaintGauge += (s16)delta;
    if (mFaintGauge < 0) {
        mFaintGauge = 0;
    } else if (mFaintGauge > max) {
        mFaintGauge = (u16)max;
    }
    if (hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE) != 0) {
        s16 max2 = mFaintGaugeMax;
        mFaintGauge += (s16)delta;
        if (mFaintGauge < 0) {
            mFaintGauge = 0;
        } else if (mFaintGauge > max2) {
            mFaintGauge = (u16)max2;
        }
        // The right side is called first.
        if (this->getFaintGauge() == this->getFaintGaugeMax()) {
            int mx = this->getFaintGaugeMax();
            this->setFaintGauge(mx - 1);
        }
    }
}

void CfObjectActor::revive(int val) {
    this->cf::CActorParam::revive(val);
    if (hasActorStatus(cf::ACTOR_STATE_DEFEATED) != 0) {
        startAct(cf::ACTION_REVIVE, 1, -1, 1);
    }
}

void CfObjectActor::setScale(float v) {
    mScale = v;
    setObjScale(v);
}

float CfObjectActor::getScale() {
    return getObjScale();
}

float CfObjectActor::getRotY() {
    return mRot.y;
}

float CfObjectActor::getAdjustedFacing() {
    // Own direction plus the offset that the motion gives.
    CActParamAnim* p = mTarget[0];
    if (p != nullptr) {
        float base = mRot.y;
        return base + (float)(s16)p->mData.getFaceOffset(0);
    }
    return mRot.y;
}

float CfObjectActor::readActionScale() {
    cf::CAttackParam* p = trailer.mArts;
    if (p == nullptr) return -1.0f;
    return p->mCastLeft;
}

int CfObjectActor::isSameSide(cf::CfObjectActor* other) {
    if (other == nullptr) return 0;
    if (other == this) return 0;
    if ((mKindFlags & KIND_PC) != 0 && (other->mKindFlags & KIND_PC) != 0) return 1;
    if ((mKindFlags & KIND_ENE) != 0 && (other->mKindFlags & KIND_ENE) != 0) return 1;
    return 0;
}

void CfObjectActor::setActSpeed(float value) {
    CfObjectMove::setActSpeed(value);
    if (mPartnerId != 0) {
        cf::CfObjectMove* src = static_cast<cf::CfObjectMove*>(findObjectById(mPartnerId));
        // One condition for both.
        cf::CfObjectActor* actor;
        if (src != nullptr &&
            ((src->mKindFlags & KIND_PC) != 0 ||
             (src->mKindFlags & KIND_ENE) != 0)) {
            actor = static_cast<cf::CfObjectActor*>(src);
        } else {
            actor = nullptr;
        }
        if (actor != nullptr) {
            actor->setActSpeed(value);
        }
    }
}

void CfObjectActor::setActBranch(u32 id) {
    if (mTarget[0] != nullptr) {
        mTarget[0]->mActBranch = id;
    }
    mActBranch = id;
}

} // namespace cf

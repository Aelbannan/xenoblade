#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"  // CCharVoiceMan::enqueueGaugePairVoice
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "monolib/math.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/chain/CChainActorListImports.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/Award.hpp"  // scenario-log helpers (owning header)
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "kyoshin/Award.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"



// Rate of a new entry.
const float cf::CActorHate::sDefaultRate = 1.0f;

// The functions from here on belong to this file: their constants are in its pool.
CTensionGauge::CTensionGauge() {
    mValue = 0;
    mLevel = TENSION_NORMAL;
    memset(mThresholds, 0, sizeof(mThresholds));
    mTimer = 0.0f;
    mScale = 1.0f;
}

// Every second moves the tension towards the middle of its level: a high one falls, a low one rises and a
// normal one goes to its half.
void CTensionGauge::advance(f32 delta) {
    mTimer += delta / 30.0f;
    if (mTimer < 1.0f) return;
    mTimer = mTimer - 1.0f;
    switch (mLevel) {
    case TENSION_HIGH:
        add(-2);
        break;
    case TENSION_LOW:
        add(4);
        break;
    case TENSION_NORMAL:
        if (mValue > (int)(mScale * (f32)(u32)mThresholds[mLevel]) / 2) {
            add(-2);
            if (mValue < getStageLength() / 2) {
                mValue = getStageLength() / 2;
            }
        } else {
            if (mValue < (int)(mScale * (f32)(u32)mThresholds[mLevel]) / 2) {
                add(4);
                if (mValue > getStageLength() / 2) {
                    mValue = getStageLength() / 2;
                }
            }
        }
        break;
    }
}

s16 CTensionGauge::add(int delta) {
    if (delta > 0) {
        switch (mLevel) {
        case TENSION_LOW:
        case TENSION_NORMAL: {
            // Fill; overshoot carries into the next stage.
            mValue += delta;
            int rem = mValue - (int)(mScale * (f32)(u32)mThresholds[mLevel]);
            if (rem > 0) {
                setLevel(mLevel + 1);
                mValue = 0;
                add(rem);
            }
            break;
        }
        case TENSION_HIGH: {
            // The high level clamps at full instead of carrying; the threshold
            // byte is loaded once and used in both range comparisons.
            mValue += delta;
            u8 b = mThresholds[mLevel];
            if (mValue - (int)(mScale * (f32)(u32)b) > 0) {
                mValue = (int)(mScale * (f32)(u32)b);
            }
            break;
        }
        }
    } else {
        s16 level = mLevel;
        switch (level) {
        case TENSION_NORMAL:
        case TENSION_HIGH: {
            // Drain; going below zero drops a stage.
            mValue += delta;
            if (mValue < 0) {
                int rem = mValue;
                setLevel(level - 1);
                mValue = getStageLength();
                add(rem);
            }
            break;
        }
        case TENSION_LOW: {
            mValue += delta;
            if (mValue < 0) {
                mValue = 0;
            }
            break;
        }
        }
    }
    return mValue;
}

// Back to the normal level, half full.
void CTensionGauge::resetToMid() {
    mLevel = TENSION_NORMAL;
    f32 v = mScale * (f32)mThresholds[mLevel];
    mValue = (s16)((s32)v / 2);
}

void CTensionGauge::setThresholds(u8 level1, u8 level2, u8 level3) {
    mThresholds[1] = level1;
    mThresholds[2] = level2;
    mThresholds[3] = level3;
}

// Changes the scale and keeps the filled share. Dead-stripped from retail, only inlined into resetArtsStatus. Evidence:
// the constant of a signed int to float conversion stands here in the pool, in front of the literals of the CActorParam
// constructor.
void CTensionGauge::setScale(f32 scale) {
    if (mScale != scale) {
        mValue = scale * (mValue / mScale);
        mScale = scale;
    }
}

// Sets the state `id`. A state replaces the one before and, other than BATTLE, GUARD and 0xD, takes the order back;
// an order replaces the order before; a flag is added.
void cf::CActorState::setActorStatus(u32 id) {
    if (id < 0x3f) {
        mObjectState->clearObjState(0x3f);
        if (id != cf::ACTOR_STATE_BATTLE && id != cf::ACTOR_STATE_GUARD && id != 0xd) {
            mObjectState->clearObjState(0x7c0);
            mObjectState->setObjState(cf::ACTOR_STATE_ORDER_NONE);
        }
    } else if (id < 0x7c0) {
        mObjectState->clearObjState(0x7c0);
    }
    mObjectState->setObjState(id);
}

// Sets only the order.
void cf::CActorState::setActorSubStatus(u32 id) {
    // Two early returns: one combined condition changes the code.
    if (id <= 0x3f) return;
    if (id >= 0x7c0) return;
    mObjectState->clearObjState(0x7c0);
    mObjectState->setObjState(id);
}

// Whether the state, the order, one state of a group (0x800 to 0x807) or a flag is `id`.
bool testActorStatus(cf::CActorState* obj, u32* flags, u32 id) {
    if (id < 0x3f) {
        return id == (*flags & 0x3f);
    } else if (id < 0x7c0) {
        return id == (*flags & 0x7c0);
    } else if (id < 0xfff) {
        switch (id) {
        case 0x800:
            return testActorStatus(obj, flags, 0xd)
               || testActorStatus(obj, flags, 0xe)
               || testActorStatus(obj, flags, 0xf);
        case cf::ACTOR_STATE_ANY_ACTION:
            return testActorStatus(obj, flags, cf::ACTOR_STATE_ATTACK)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ARTS)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_TALENT_ARTS);
        case cf::ACTOR_STATE_OUT_OF_BATTLE:
            return testActorStatus(obj, flags, cf::ACTOR_STATE_IDLE)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_JUMP)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_BATTLE_END)
               || testActorStatus(obj, flags, 0xe)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_LOST_TARGET);
        case cf::ACTOR_STATE_IN_BATTLE:
            return testActorStatus(obj, flags, cf::ACTOR_STATE_BATTLE)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_BATTLE_START)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_PURSUE)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ANY_ACTION)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_GUARD)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_FLINCH)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_REPELLED)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ANY_DOWN)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_FAINT)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_GET_UP)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_KNOCK_BACK)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_BLOWN_AWAY)
               || testActorStatus(obj, flags, 0x1b)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_CAST)
               || testActorStatus(obj, flags, 0xd)
               || testActorStatus(obj, flags, 0xf)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_COMMAND);
        case cf::ACTOR_STATE_ANY_CAST:
            return testActorStatus(obj, flags, cf::ACTOR_STATE_CAST)
               || testActorStatus(obj, flags, 0x11);
        case cf::ACTOR_STATE_ANY_TALK:
            return testActorStatus(obj, flags, cf::ACTOR_STATE_TALK)
               || testActorStatus(obj, flags, 0x2);
        case cf::ACTOR_STATE_ANY_DOWN:
            return testActorStatus(obj, flags, cf::ACTOR_STATE_FALL_DOWN)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_DOWN)
               || testActorStatus(obj, flags, 0xf);
        case cf::ACTOR_STATE_ANY_ORDER:
            return testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_CIRCLE)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_BACK_OFF)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_APPROACH_0)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_APPROACH_5)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_APPROACH_10)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_PURSUE)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_GO_BESIDE)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_GO_BEHIND)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_WARP_BEHIND)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_STOP)
               || testActorStatus(obj, flags, cf::ACTOR_STATE_ORDER_FOLLOW_LEADER);
        }
    }
    return (*flags & id) != 0;
}

cf::CActorStats::CActorStats() {
    std::memset(this, 0, sizeof(*this));

    speedRate = 1.0f;
    critRate = 5;
    critRateEth = 5;
}

namespace cf {
    CActorParam::CActorParam(CObjectParam* objParam, CActorParamStatusTable* statusTable) : CActorState(objParam),
    mObjectParam(objParam), mStatusTable(statusTable), mFaintGuard(0), mDownGuard(0), mElemTolDir(0) {
        mActorFlags = 0;
        mAttackTimer = 0.0f;
        mSize = 2;
        mScale = 1.0f;
        mFamily = 0;
        mNamed = 0;
        mUsedExp = 0;
        mExp = 0;
        mAp = 0;
        mDownGauge = mDownGaugeMax = mDownTime = 0.0f;
        mFaintGauge = mFaintGaugeMax = mFaintTime = 0.0f;
        mTableStats.hitRangeNear = 2.0f;
        mTableStats.attackAngle = 2.0f * (ml::pi / 3.0f);
        mDetects = 0;
        mSearchRange = 40.0f;
        mSearchAngle = 2.0f * (ml::pi / 3.0f);
        mAssist = 0;
        mFrontAngle = 10.0f * (ml::pi / 18.0f);

        mLastTargetId = 0;
        unk336C = 0;

        mTpAtk = 0;
        mTpArts = 0;
        mTpAtkDmg = 0;
        mTpArtsDmg = 0;
        mSpikeElem = 0;
        mSpikeRange = 0;
        mSpikeDmg = 0;
        mSpikeState = 0;
        mSpikeStateVal = 0;

        mDropVlb = 0;
        
        mSelectedMove.init();
        std::memset(mMoves, 0, sizeof(mMoves)); //lol sure, go ahead and wipe everything
        mMoveSnapshot.init();

        mMoveIndex = 0;
        mMoveSpeedAdd = 0.0f;

        for(u32 i = 0; i < ARRAY_SIZE(mHateTable.mEntries); i++){
            mHateTable.mEntries[i].init();
        }
    }
}

// name-guess: the assignment operator. src is not const because getObjectName is not.
cf::CActorParam& cf::CActorParam::operator=(cf::CActorParam& src) {
    const char* name = src.getObjectName();
    mObjectParam->setObjectName(name);
    mSize = src.mSize;
    mScale = src.mScale;
    mFamily = src.mFamily;
    mIconType = src.mIconType;
    mChestHeight = src.mChestHeight;
    mAttackTimer = src.mAttackTimer;
    mUsedExp = src.mUsedExp;
    mExp = src.mExp;
    mAp = src.mAp;
    mDownGauge = src.mDownGauge;
    mDownGaugeMax = src.mDownGaugeMax;
    mDownTime = src.mDownTime;
    mFaintGauge = src.mFaintGauge;
    mFaintGaugeMax = src.mFaintGaugeMax;
    mFaintTime = src.mFaintTime;
    mDetects = src.mDetects;
    mSearchRange = src.mSearchRange;
    mSearchAngle = src.mSearchAngle;
    mAssist = src.mAssist;
    mTpAtk = src.mTpAtk;
    mTpArts = src.mTpArts;
    mTpAtkDmg = src.mTpAtkDmg;
    mTpArtsDmg = src.mTpArtsDmg;
    mFaintGuard = src.mFaintGuard;
    mDownGuard = src.mDownGuard;
    mElemTolDir = src.mElemTolDir;
    mTableStats = src.mTableStats;
    const cf::CActorStats& block = src.mCurrentStats;
    mCurrentStats = block;
    mHateTable = src.mHateTable;
    mArtsSet = src.mArtsSet;
    mAttackSet = src.mAttackSet;
    mLastTargetId = src.mLastTargetId;
    mSelectedMove = src.mSelectedMove;
    std::memcpy(mMoves, src.mMoves, sizeof(mMoves));
    mMoveSnapshot = src.mMoveSnapshot;
    mMoveIndex = src.mMoveIndex;
    mTension = src.mTension;
    unk336C = src.unk336C;
    mActorFlags = src.mActorFlags;
    // The CBattleState base is copied by its implicit operator=.
    static_cast<cf::CBattleState&>(*this) = static_cast<const cf::CBattleState&>(src);
    return *this;
}

const char* cf::CActorParam::getObjectName() {
    return mObjectParam->getObjectName();
}
void cf::CActorParam::updateTick(int saveState, float frames) {
    float seconds = frames / 30.0f;
    this->mAttackTimer += seconds;
    u32 targetId = this->mObjectParam->getTargetId();
    if (targetId != this->mLastTargetId) {
        this->mLastTargetId = this->mObjectParam->getTargetId();
    }
    if (testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_OUT_OF_BATTLE) &&
        !testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_BATTLE_END)) {
        this->mTension.advance(frames);
    }
    this->updateStatusEntries(seconds);
    if (saveState != 0) {
        this->mObjectState->savePrevObjState();
    }
    this->updateStats(nullptr);
    if (testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_TALK) ||
        testActorStatus(this, this->mObjectState->getObjState(), 2)) {
        return;
    }
    this->updateHateEntries(frames);
    if (this->isDead() == 0) {
        if (this->getDownGaugeMax() != 0 &&
            this->getDownTime() &&
            !this->isStatusActive(cf::BATTLE_STATUS_DOWN) &&
            this->getDownGauge() == this->getDownGaugeMax()) {
            cf::CBattleStateEntry st;
            std::memset(&st, 0, sizeof(st));
            st.mGiverId = 0;
            st.mSourceKey = 0;
            st.mId = cf::BATTLE_STATUS_DOWN;
            st.mValue = this->getDownGaugeMax();
            st.mTimeLeft = this->getDownTime();
            st.mInterval = 0.0f;
            cf::CBattleManager::getInstance()->runBattleEvent(this->getOwner(), &st, nullptr);
            if (!this->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                this->clearDownGauge();
            }
        }
        if (this->getFaintGaugeMax() != 0 &&
            this->getFaintTime() &&
            !this->isStatusActive(cf::BATTLE_STATUS_FAINT)) {
            if (testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_BATTLE) ||
                testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_FLINCH) ||
                testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_ANY_ACTION)) {
                if (this->getFaintGauge() == this->getFaintGaugeMax()) {
                    cf::CBattleStateEntry st;
                    std::memset(&st, 0, sizeof(st));
                    st.mGiverId = 0;
                    st.mSourceKey = 0;
                    st.mId = cf::BATTLE_STATUS_FAINT;
                    st.mValue = this->getFaintGaugeMax();
                    st.mTimeLeft = this->getFaintTime();
                    st.mInterval = 0.0f;
                    st.mFlags |= cf::CBattleStateEntry::FLAG_NO_FAINT_CHECKS;
                    cf::CBattleManager::getInstance()->runBattleEvent(this->getOwner(), &st, nullptr);
                    if (!this->isStatusActive(cf::BATTLE_STATUS_DOWN)) {
                        this->clearFaintGauge();
                    }
                }
            }
        }
    }
    this->updateRecasts(seconds);
}

cf::CfObjectActor* cf::CActorParam::getOwner() { return nullptr; }

void cf::CActorParam::updateStatusEntries(float dt) {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return;
    if (cf::CBattleManager::getInstance()->checkFlag(cf::CBattleManager::BATTLE_FLAG_VOICE_EVENT)) return;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VOICE_EVENT)) return;

    bool flag = true;
    if (cf::CBattleManager::getInstance()->mChainState.mState == cf::CChainState::STATE_IDLE && !cf::CBattleManager::getInstance()->isChainActive()) {
        flag = false;
    }
    latchAwardOneShot(this);

    cf::CBattleStateEntry* e = static_cast<cf::CBattleState&>(*this).mStatus.entries;
    for (int i = 0; i < 0x68; i++, e++) {
        if (e->mId == 0) continue;
        if (flag && !isBattleStatusValid(e->mId)) continue;

        if (!(e->mFlags & cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT)) {
            if (!flag) {
                if (e->mTimeLeft > 0.0f) {
                    if (e->mId != cf::BATTLE_STATUS_DOWN ||
                        (!testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_FALL_DOWN) &&
                         !this->isStatusActive(cf::BATTLE_STATUS_FAINT) && !this->isStatusActive(cf::BATTLE_STATUS_SLEEP))) {
                        e->mTimeLeft -= dt;
                        if (e->mTimeLeft < 0.0f) e->mTimeLeft = 0.0f;
                    }
                }
            }
        }
        if (e->mIntervalLeft > 0.0f) {
            if (e->mId != cf::BATTLE_STATUS_DOWN ||
                (!testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_FALL_DOWN) &&
                 !this->isStatusActive(cf::BATTLE_STATUS_FAINT) && !this->isStatusActive(cf::BATTLE_STATUS_SLEEP))) {
                e->mIntervalLeft -= dt;
            }
        }
        if (e->mIntervalLeft <= 0.0f && e->mInterval > 0.0f) {
            e->mIntervalLeft += e->mInterval;
            switch (e->mId) {
            case cf::BATTLE_STATUS_NATURAL_RECOVERY: {
                if (this->isDead()) break;
                if (this->getHp() == this->getMaxHp()) break;
                int a = (int)(0.05f * this->getMaxHp());
                int b = (int)((float)e->mValue2 / 100.0f * this->getMaxHp());
                if (this->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY_ADD)) {
                    cf::CBattleStateEntry* d = this->findStatusEntry(cf::BATTLE_STATUS_NATURAL_RECOVERY_ADD);
                    a += (float)d->mValue / 100.0f * this->getMaxHp();
                }
                a += b;
                int cl = this->countStatusEntries(cf::BATTLE_STATUS_DOT_D);
                if (cl < 0) cl = 0;
                else if (cl > 3) cl = 3;
                a -= a * (0.15 * cl);
                if (this->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY_UP)) {
                    cf::CBattleStateEntry* d = this->findStatusEntry(cf::BATTLE_STATUS_NATURAL_RECOVERY_UP);
                    a *= d->mValue / 100 + 1;
                } else if (this->isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY_DOWN)) {
                    cf::CBattleStateEntry* d = this->findStatusEntry(cf::BATTLE_STATUS_NATURAL_RECOVERY_DOWN);
                    a *= 1 - d->mValue / 100;
                }
                this->setHp((float)a + this->getHp());
                break;
            }
            case cf::BATTLE_STATUS_REGENERATION: {
                if (this->isDead()) break;
                if (this->getHp() == this->getMaxHp()) break;
                int a = e->mValue;
                a += (int)((float)e->mValue2 / 100.0f * this->getMaxHp());
                int cl = this->countStatusEntries(cf::BATTLE_STATUS_DOT_D);
                if (cl < 0) cl = 0;
                else if (cl > 3) cl = 3;
                a -= a * (0.15 * cl);
                a *= cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, this->getOwner(), nullptr);
                if (a > 0) this->addHp((float)a);
                break;
            }
            case cf::BATTLE_STATUS_DOT: {
                if (this->isDead()) break;
                float amount = (float)e->mValue;
                if (amount < 1.0f) amount = 1.0f;
                if (this->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) amount = 0.0f;
                this->applyDamage(-(int)amount, amount < 0.0f ? cf::DAMAGE_TYPE_RECOVERY : cf::DAMAGE_TYPE_DOT, 0, 0);
                gateAwardDevice(this);
                break;
            }
            case cf::BATTLE_STATUS_DOT_A: case cf::BATTLE_STATUS_DOT_B: case cf::BATTLE_STATUS_DOT_C: case cf::BATTLE_STATUS_DOT_D: {
                if (this->isDead()) break;
                float amount = (float)e->mValue;
                int id = e->mId;
                if (amount < 1.0f) amount = 1.0f;
                switch (id) {
                case cf::BATTLE_STATUS_DOT_A:
                    if (this->isStatusActive(cf::BATTLE_STATUS_DOT_A_CUT)) {
                        cf::CBattleStateEntry* d = this->findStatusEntry(cf::BATTLE_STATUS_DOT_A_CUT);
                        amount = amount / 100.0f * (float)(100 - d->mValue);
                    }
                    break;
                case cf::BATTLE_STATUS_DOT_B:
                    if (this->isStatusActive(cf::BATTLE_STATUS_DOT_B_CUT)) {
                        cf::CBattleStateEntry* d = this->findStatusEntry(cf::BATTLE_STATUS_DOT_B_CUT);
                        amount = amount / 100.0f * (float)(100 - d->mValue);
                    }
                    break;
                case cf::BATTLE_STATUS_DOT_C:
                    if (this->isStatusActive(cf::BATTLE_STATUS_DOT_C_CUT)) {
                        cf::CBattleStateEntry* d = this->findStatusEntry(cf::BATTLE_STATUS_DOT_C_CUT);
                        amount = amount / 100.0f * (float)(100 - d->mValue);
                    }
                    break;
                case cf::BATTLE_STATUS_DOT_D:
                    if (this->isStatusActive(cf::BATTLE_STATUS_DOT_D_CUT)) {
                        cf::CBattleStateEntry* d = this->findStatusEntry(cf::BATTLE_STATUS_DOT_D_CUT);
                        amount = amount / 100.0f * (float)(100 - d->mValue);
                    }
                    break;
                default: break;
                }
                if (amount <= 0.0f) break;
                if (this->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) amount = 0.0f;
                if (!this->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                    int type = getBuffElement(e->mId);
                    if (resistTest(this->getCurrentStats(), 2, type, 200)) {
                        amount *= -1.0f;
                    } else {
                        type = getBuffElement(e->mId);
                        if (resistTest(this->getCurrentStats(), 0, type, 100)) {
                            amount *= 0.5f;
                            if (amount < 1.0f) amount = 1.0f;
                        }
                    }
                }
                this->applyDamage(-(int)amount, amount < 0.0f ? cf::DAMAGE_TYPE_RECOVERY : cf::DAMAGE_TYPE_DOT, 0, 0);
                gateAwardDevice(this);
                if (this->isStatusActive(cf::BATTLE_STATUS_SLEEP)) this->clearStatusId(cf::BATTLE_STATUS_SLEEP);
                break;
            }
            case cf::BATTLE_STATUS_AURA_DAMAGE_A: case cf::BATTLE_STATUS_AURA_DAMAGE_B: case cf::BATTLE_STATUS_AURA_DAMAGE_C:
            case cf::BATTLE_STATUS_AURA_DAMAGE_D: {
                if (this->isDead()) break;
                int a = e->mValue;
                float rate = 1.0f;
                if (this->isStatusActive(cf::BATTLE_STATUS_SPIKE_CUT)) {
                    cf::CBattleStateEntry* d = this->findStatusEntry(cf::BATTLE_STATUS_SPIKE_CUT);
                    rate -= 0.01f * d->mValue;
                }
                if (this->getStatusTable()) {
                    s32 sv;
                    if (this->getStatusTable()->GetSum(0x57, &sv)) {
                        rate -= 0.01f * sv;
                    }
                }
                if (rate < 0.0f) rate = 0.0f;
                a *= rate;
                if (a < 1) a = 0;
                int type = getBuffElement(e->mId);
                if (resistTest(this->getCurrentStats(), 2, type, 200)) {
                    a -= a * 2;
                } else {
                    // This rate is clamped and never used.
                    float ratio = this->getCurrentStats()->elemEth / 100.0f;
                    if (ratio < -1.0f) ratio = -1.0f;
                    else if (ratio > 0.9f) ratio = 0.9f;
                    if (!this->isStatusActive(cf::BATTLE_STATUS_NO_DEFENCE)) {
                        type = getBuffElement(e->mId);
                        if (resistTest(this->getCurrentStats(), 0, type, 100)) {
                            a *= 0.5f;
                            if (a < 1) a = 1;
                        }
                    }
                }
                if (a <= 0) break;
                if (this->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) a = 0;
                this->applyDamage(-a, a < 0 ? cf::DAMAGE_TYPE_RECOVERY : cf::DAMAGE_TYPE_SPIKE, 0, 0);
                gateAwardDevice(this);
                CTaskGameEff::bindIndexedEffect(effectClass(getBuffElement(e->mId)),
                    static_cast<cf::CfObjectMove*>(this->getOwner()));
                if (this->isStatusActive(cf::BATTLE_STATUS_SLEEP)) this->clearStatusId(cf::BATTLE_STATUS_SLEEP);
                break;
            }
            case cf::BATTLE_STATUS_ADDED_DAMAGE: {
                if (this->isDead()) break;
                float amount = (float)e->mValue;
                if (amount < 1.0f) amount = 1.0f;
                if (this->isStatusActive(cf::BATTLE_STATUS_NO_DAMAGE)) amount = 0.0f;
                this->applyDamage((float)(-(int)amount), cf::DAMAGE_TYPE_ADD, 0, 0);
                scanAwardDeviceOwners(this);
                if (this->isStatusActive(cf::BATTLE_STATUS_SLEEP)) this->clearStatusId(cf::BATTLE_STATUS_SLEEP);
                break;
            }
            case cf::BATTLE_STATUS_TP_REGENERATION: {
                this->addTp((float)e->mValue2 / 10.0f * (float)e->mValue3 + (float)e->mValue / 10.0f);
                break;
            }
            case cf::BATTLE_STATUS_TP_LOSS: {
                this->addTp((float)(-e->mValue));
                if (this->getTp() <= 0.0f) {
                    e->mFlags &= ~cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
                    this->clearStatusId(e->mValue2);
                }
                break;
            }
            case cf::BATTLE_STATUS_HATE_FROM_ALL: {
                cf::CfObjectActor* owner = this->getOwner();
                cf::CBattleManager::getInstance()->broadcastHate(owner, e->mValue, e->mValue2, e->mValue3, 0, 0);
                break;
            }
            case cf::BATTLE_STATUS_HATE_FROM_TARGET: {
                if (!this->getOwner()) break;
                cf::CfObjectActor* actor = getObjectActor(findObjectById(this->getOwner()->getTargetId()));
                if (actor != nullptr && !actor->isDead()) {
                    actor->addHate(this->getOwner(), (float)e->mValue, (float)e->mValue2, (float)e->mValue3);
                }
                break;
            }
            default: break;
            }
        } else {
            switch (e->mId) {
            case cf::BATTLE_STATUS_TARGET_LOCK: {
                if (e->mValue == -1) break;
                cf::CfObjectActor* actor = getObjectActor(findObjectById(e->mValue));
                if (actor == nullptr || actor->isDead()) {
                    this->clearStatusId(cf::BATTLE_STATUS_TARGET_LOCK);
                }
                break;
            }
            case cf::BATTLE_STATUS_AIM_AT_ONE: {
                cf::CfObjectActor* actor = getObjectActor(findObjectById(e->mValue));
                if (actor == nullptr || actor->isDead()) {
                    CfEnumListHolder holder;
                    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                    if (holder.get()->mObjList.mCount != 0) {
                        u32 idx = rand() % holder.get()->mObjList.mCount;
                        e->mValue = holder.get()->getObjectAt(idx)->mObjectId;
                    }
                }
                break;
            }
            case cf::BATTLE_STATUS_DOWN: {
                if (!this->getOwner()) break;
                if (this->getOwner()->mTarget[0] == nullptr) break;
                if (!(this->getOwner()->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER)) break;
                if (!(this->getOwner()->mKindFlags & cf::CfObject::KIND_PC)) break;
                this->removeStatusEntry(e);
                break;
            }
            case cf::BATTLE_STATUS_AURA_A: case cf::BATTLE_STATUS_AURA_B: case cf::BATTLE_STATUS_AURA_C: case cf::BATTLE_STATUS_AURA_D:
            case 0x77: case cf::BATTLE_STATUS_SPIKE_AURA_A: case cf::BATTLE_STATUS_SPIKE_AURA_B: case cf::BATTLE_STATUS_SPIKE_AURA_C:
            case cf::BATTLE_STATUS_SPIKE_AURA_D: case cf::BATTLE_STATUS_SPIKE_AURA_STATUS: {
                if (this->isStatusActive(cf::BATTLE_STATUS_AURA_SEAL)) break;
                if (!this->getOwner()) break;
                if ((this->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES) &&
                    testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_FALL_DOWN)) break;
                {
                    CfEnumListHolder holder;
                    if (this->getOwner()->mKindFlags & cf::CfObject::KIND_PC) {
                        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_FIGHTER,
                                cf::CfObjEnumList::ENUM_OPT_ALIVE);
                        ml::CVec3* pos = this->getOwner()->getPosVector();
                        holder.get()->filterInRange(pos, 0, (float)e->mValue2);
                    } else {
                        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                        ml::CVec3* pos = this->getOwner()->getPosVector();
                        holder.get()->filterInRange(pos, 0, (float)e->mValue2);
                    }
                    cf::CBattleStateEntry st;
                    std::memset(&st, 0, sizeof(st));
                    st.mGiverId = this->getOwner()->mObjectId;
                    st.mSourceKey = 0;
                    switch (e->mId) {
                    case cf::BATTLE_STATUS_AURA_A: case cf::BATTLE_STATUS_AURA_B: case cf::BATTLE_STATUS_AURA_C: case cf::BATTLE_STATUS_AURA_D:
                        st.mId = e->mId - 9;
                        st.mValue = e->mValue;
                        st.mIntervalLeft = 0.1f;
                        if (e->mFlags & cf::CBattleStateEntry::FLAG_SHORT_INTERVAL) {
                            st.mInterval = 2.0f;
                        } else {
                            st.mInterval = 5.0f;
                        }
                        st.mTimeLeft = st.mInterval;
                        break;
                    case cf::BATTLE_STATUS_SPIKE_AURA_A: case cf::BATTLE_STATUS_SPIKE_AURA_B: case cf::BATTLE_STATUS_SPIKE_AURA_C:
                    case cf::BATTLE_STATUS_SPIKE_AURA_D:
                        st.mId = e->mId - 0xE;
                        st.mValue = e->mValue;
                        st.mIntervalLeft = 0.1f;
                        if (e->mFlags & cf::CBattleStateEntry::FLAG_SHORT_INTERVAL) {
                            st.mInterval = 2.0f;
                        } else {
                            st.mInterval = 5.0f;
                        }
                        st.mTimeLeft = st.mInterval;
                        break;
                    }
                    if (e->mId == cf::BATTLE_STATUS_AURA_B || e->mId == cf::BATTLE_STATUS_SPIKE_AURA_B) {
                        s32 sv;
                        if (this->getStatusTable() && this->getStatusTable()->GetSum(0x5B, &sv)) {
                            st.mValue *= 1.0f + sv / 100.0f;
                        }
                    }
                    for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(j));
                        if (this->getOwner() != actor && !actor->isStatusActive(st.mId)) {
                            cf::CBattleManager::getInstance()->runBattleEvent(actor, &st, nullptr);
                        }
                    }
                }
                break;
            }
            case cf::BATTLE_STATUS_ELEMENT_AURA_ELECTRIC: case cf::BATTLE_STATUS_ELEMENT_AURA_FIRE:
            case cf::BATTLE_STATUS_ELEMENT_AURA_ICE: case cf::BATTLE_STATUS_ELEMENT_AURA_WIND:
            case cf::BATTLE_STATUS_ELEMENT_AURA_EARTH: case cf::BATTLE_STATUS_ELEMENT_AURA_WATER: {
                if (!this->getOwner()) break;
                float range = (float)e->mValue2;
                if (this->isStatusActive(cf::BATTLE_STATUS_ELEMENT_AURA_WIDE)) range *= 2.5f;
                {
                    CfEnumListHolder holder;
                    if (this->getOwner()->mKindFlags & cf::CfObject::KIND_PC) {
                        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_ALIVE);
                        ml::CVec3* pos = this->getOwner()->getPosVector();
                        holder.get()->filterInRange(pos, 0, range);
                    } else {
                        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_FIGHTER,
                                cf::CfObjEnumList::ENUM_OPT_ALIVE);
                        ml::CVec3* pos = this->getOwner()->getPosVector();
                        holder.get()->filterInRange(pos, 0, range);
                    }
                    cf::CBattleStateEntry st;
                    std::memset(&st, 0, sizeof(st));
                    st.mGiverId = this->getOwner()->mObjectId;
                    st.mTimeLeft = 1.0f;
                    int slotId = 0;
                    cf::CBattleStateEntry* found;
                    switch (e->mId) {
                    case cf::BATTLE_STATUS_ELEMENT_AURA_ELECTRIC: st.mId = cf::BATTLE_STATUS_ETH_UP; slotId = 6; st.mValue = e->mValue; break;
                    case cf::BATTLE_STATUS_ELEMENT_AURA_FIRE: st.mId = cf::BATTLE_STATUS_STR_UP; slotId = 4; st.mValue = e->mValue; break;
                    case cf::BATTLE_STATUS_ELEMENT_AURA_ICE: st.mId = cf::BATTLE_STATUS_ETHER_RESIST_UP; slotId = 7; st.mValue = e->mValue; break;
                    case cf::BATTLE_STATUS_ELEMENT_AURA_WIND: st.mId = cf::BATTLE_STATUS_AGI_UP; slotId = 8; st.mValue = e->mValue; break;
                    case cf::BATTLE_STATUS_ELEMENT_AURA_EARTH: st.mId = cf::BATTLE_STATUS_PHYS_RESIST_UP; slotId = 9; st.mValue = e->mValue; break;
                    case cf::BATTLE_STATUS_ELEMENT_AURA_WATER: st.mId = cf::BATTLE_STATUS_REGENERATION; slotId = 5; st.mValue = e->mValue; st.mInterval = 4.0f; st.mTimeLeft = 4.0f; break;
                    default: break;
                    }
                    st.mSourceKey = ((u32)e->mId << 16) | st.mId;
                    for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(j));
                        found = actor->matchStatusEntry(st.mId, st.mGiverId, st.mSourceKey, 0);
                        if (found != nullptr) {
                            int amount = st.mValue * CPcEffect07::countWaitingOf(slotId);
                            found->mTimeLeft = st.mTimeLeft;
                            if (amount != found->mValue) {
                                found->mValue = amount;
                                if (amount == 0) this->removeStatusEntry(found);
                                releaseVisionSlot(actor, nullptr);
                            }
                        } else if (CPcEffect07::countWaitingOf(slotId)) {
                            cf::CBattleManager::getInstance()->runBattleEvent(actor, &st, nullptr);
                        }
                    }
                }
                break;
            }
            default: break;
            }
        }
        if (!(e->mFlags & cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT) && e->mTimeLeft <= 0.0f) {
            this->removeStatusAt(i);
        }
    }
}




void cf::CActorParam::applyDamage(
    float value, DamageType, int, int) {
    this->addHp(value);
}

// Dead-stripped from retail, only inlined. Evidence: 0.5 and -0.5 stand in the pool between the last literal of
// updateStatusEntries and the 0.7f of resetArtsStatus.
int roundToInt(float x) {
    return (int)(x + (x > 0.0f ? 0.5 : -0.5));
}

void cf::CActorParam::updateStats(cf::CtrlObjectParamEntry* arts) {
    bool hasOwner = false;
    if (arts != nullptr && findPcByDataId(arts->mCharaId)) hasOwner = true;
    if (getOwner()) hasOwner = true;
    if (getStatusTable() != nullptr) {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_NOT_READY);
        if (getStatusTable()->TestBit(31)) {
            int sum = getStatusTable()->SumValues(31);
            if (sum != 0) {
                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                    actor->getAddedStats()->elemPhx += (s16)sum;
                    actor->getAddedStats()->elemEth += (s16)sum;
                }
            }
        }
        if (getStatusTable()->TestBit(150)) {
            int sum = getStatusTable()->SumValues(150);
            if (sum != 0 && hasOwner) {
                for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                    cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                    actor->getRateBonus1()->armPhy += (s16)sum;
                    actor->getRateBonus1()->armEth += (s16)sum;
                }
            }
        }
    }

    // The gauges carry over; everything else restarts from the base values.
    CActorStats* current = &this->mCurrentStats;
    float hp = current->hp;
    float hpMax = current->maxHp;
    float gauge08 = current->field_08;
    float tp = current->tp;
    float tensionScale = 1.0f;
    *current = this->mTableStats;
    this->addEquipStats(arts);
    if (getStatusTable() != nullptr) {
        float hpRate = hp / hpMax;
        float inBattle = 0.0f;
        int slot = cf::CfGameManager::getTimeOfDay();
        bool lowHp = hpRate <= 0.5f;
        u32 state = *mObjectState->getObjState();
        if (testActorStatus(this, &state, cf::ACTOR_STATE_IN_BATTLE)) inBattle = 1.0f;
        if (getStatusTable()->TestBit(37)) {
            int sum = getStatusTable()->SumValues(37);
            if (sum != 0) this->mRateBonus1.maxHp += (s16)sum;
        }
        if (getStatusTable()->TestBit(1)) {
            int sum = getStatusTable()->SumValues(1);
            if (sum != 0) this->mAddedStats.str += (s16)sum;
        }
        if (getStatusTable()->TestBit(16)) {
            int sum = getStatusTable()->SumValues(16);
            if (sum != 0) this->mAddedStats.eth += (s16)sum;
        }
        if (getStatusTable()->TestBit(20)) {
            int sum = getStatusTable()->SumValues(20);
            if (sum != 0) this->mAddedStats.agi += (s16)sum;
        }
        if (getStatusTable()->TestBit(152)) {
            int sum = getStatusTable()->SumValues(152);
            if (sum != 0 && lowHp && inBattle) this->mRateBonus1.agi += (s16)sum;
        }
        if (getStatusTable()->TestBit(34)) {
            int sum = getStatusTable()->SumValues(34);
            if (sum != 0) this->mAddedStats.armPhy += (s16)sum;
        }
        if (getStatusTable()->TestBit(35)) {
            int sum = getStatusTable()->SumValues(35);
            if (sum != 0) this->mAddedStats.armEth += (s16)sum;
        }
        if (getStatusTable()->TestBit(44)) {
            int sum = getStatusTable()->SumValues(44);
            if (sum != 0) current->critRate += (s16)sum;
        }
        if (getStatusTable()->TestBit(2)) {
            int sum = getStatusTable()->SumValues(2);
            if (sum != 0 && slot != 4) this->mRateBonus1.str += (s16)sum;
        }
        if (getStatusTable()->TestBit(3)) {
            int sum = getStatusTable()->SumValues(3);
            if (sum != 0 && slot == 4) this->mRateBonus1.str += (s16)sum;
        }
        if (getStatusTable()->TestBit(4)) {
            int sum = getStatusTable()->SumValues(4);
            if (sum != 0 && hpRate >= 1.0f && inBattle) this->mRateBonus1.str += (s16)sum;
        }
        if (getStatusTable()->TestBit(9)) {
            int sum = getStatusTable()->SumValues(9);
            if (sum != 0) this->mRateBonus1.armPhy += (s16)sum;
        }
        if (getStatusTable()->TestBit(10)) {
            int sum = getStatusTable()->SumValues(10);
            if (sum != 0 && lowHp && inBattle) this->mRateBonus1.armPhy += (s16)sum;
        }
        if (getStatusTable()->TestBit(149)) {
            int sum = getStatusTable()->SumValues(149);
            if (sum != 0) {
                this->mRateBonus1.armPhy += (s16)sum;
                this->mRateBonus1.armEth += (s16)sum;
            }
        }
        if (getStatusTable()->TestBit(17)) {
            int sum = getStatusTable()->SumValues(17);
            if (sum != 0 && lowHp && inBattle) this->mRateBonus1.eth += (s16)sum;
        }
        if (getStatusTable()->TestBit(21)) {
            int sum = getStatusTable()->SumValues(21);
            if (sum != 0) this->mAddedStats.evasion += (s16)sum;
        }
        if (getStatusTable()->TestBit(22)) {
            int sum = getStatusTable()->SumValues(22);
            if (sum != 0 && lowHp && inBattle) this->mAddedStats.evasion += (s16)sum;
        }
        if (getStatusTable()->TestBit(27)) {
            int sum = getStatusTable()->SumValues(27);
            if (sum != 0) this->mAddedStats.field_34 += (s16)sum;
        }
        if (getStatusTable()->TestBit(30)) {
            int sum = getStatusTable()->SumValues(30);
            if (sum != 0) {
                this->mAddedStats.elemPhx += (s16)sum;
                this->mAddedStats.elemEth += (s16)sum;
            }
        }
        if (getStatusTable()->TestBit(39)) {
            int sum = getStatusTable()->SumValues(39);
            if (sum != 0) this->mAddedStats.guardRate += (u8)sum;
        }
        if (getStatusTable()->TestBit(40)) {
            int sum = getStatusTable()->SumValues(40);
            if (sum != 0 && lowHp && inBattle) this->mAddedStats.guardRate += (u8)sum;
        }
        if (getStatusTable()->TestBit(41)) {
            int sum = getStatusTable()->SumValues(41);
            if (sum != 0) this->mAddedStats.doubleAttack += (u8)sum;
        }
        if (getStatusTable()->TestBit(42)) {
            int sum = getStatusTable()->SumValues(42);
            if (sum != 0) this->mAddedStats.counter += (u8)sum;
        }
        if (getStatusTable()->TestBit(43)) {
            int sum = getStatusTable()->SumValues(43);
            if (sum != 0 && lowHp && inBattle) this->mAddedStats.counter += (u8)sum;
        }
        if (getStatusTable()->TestBit(114)) {
            int sum = getStatusTable()->SumValues(114);
            if (sum != 0) this->mRateBonus1.moveSpeed += (s16)sum;
        }
        if (getStatusTable()->TestBit(45)) {
            int sum = getStatusTable()->SumValues(45);
            if (sum != 0) {
                current->dmgLow *= 1.0f + sum / 100.0f;
                current->dmgHi *= 1.0f + sum / 100.0f;
                if (current->dmgLow > current->dmgHi) current->dmgLow = current->dmgHi;
            }
        }
    }

    this->mTotalStats = *current;
    this->mTotalStats.add(this->mAddedStats);
    this->mRateBonusSum.str = this->mRateBonus1.str;
    this->mRateBonusSum.agi = this->mRateBonus1.agi;
    this->mRateBonusSum.eth = this->mRateBonus1.eth;
    this->mRateBonusSum.armPhy = this->mRateBonus1.armPhy;
    this->mRateBonusSum.armEth = this->mRateBonus1.armEth;
    this->mRateBonusSum.maxHp = this->mRateBonus1.maxHp;
    this->mTotalStats.keepMinimum(this->mTableStats);
    this->mTotalStats.critRate += (s16)this->mTotalStats.getAttLev();

    if (getStatusTable() != nullptr && getStatusTable()->TestBit(48)) {
        int sum = getStatusTable()->SumValues(48);
        if (sum != 0 && this->getGemTable()->isEmpty()) {
            this->mRateBonus1.str += (s16)sum;
            this->mRateBonus1.eth += (s16)sum;
            this->mRateBonus1.agi += (s16)sum;
            this->mRateBonus1.maxHp += (s16)sum;
        }
    }

    cf::CBattleStateEntry* entry = this->mStatus.entries;
    for (int i = 0; i < 104; i++, entry++) {
        switch (entry->mId) {
        case cf::BATTLE_STATUS_ACT_FAIL:
            current->actFailRate = entry->mValue;
            break;
        case cf::BATTLE_STATUS_DOUBLE_ATTACK_UP:
            current->doubleAttack += (u8)entry->mValue;
            break;
        case cf::BATTLE_STATUS_COUNTER_UP:
            current->counter += (u8)entry->mValue;
            break;
        case cf::BATTLE_STATUS_CRIT_RATE_UP:
            current->critRate += (s16)entry->mValue;
            current->critRateEth += (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_ATTACK_SPEED_DOWN:
            this->mRateBonus1.attackSpeed -= (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_ATTACK_SPEED_UP:
            this->mRateBonus1.attackSpeed += (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_MOVE_SPEED_DOWN:
            this->mRateBonus1.moveSpeed -= (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_MOVE_SPEED_UP:
            this->mRateBonus1.moveSpeed += (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_PHYS_RESIST_DOWN:
            current->elemPhx -= (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_PHYS_RESIST_UP:
            current->elemPhx += (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_ETHER_RESIST_DOWN:
            current->elemEth -= (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_ETHER_RESIST_UP:
            current->elemEth += (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_STR_DOWN:
            this->mRateBonus1.str -= (s16)entry->mValue;
            this->mAddedStats.str -= entry->mValue2;
            break;
        case cf::BATTLE_STATUS_STR_UP:
            this->mRateBonus1.str += (s16)entry->mValue;
            this->mAddedStats.str += entry->mValue2;
            break;
        case cf::BATTLE_STATUS_AGI_DOWN:
            this->mRateBonus1.agi -= (s16)entry->mValue;
            this->mAddedStats.agi -= entry->mValue2;
            break;
        case cf::BATTLE_STATUS_AGI_UP:
            this->mRateBonus1.agi += (s16)entry->mValue;
            this->mAddedStats.agi += entry->mValue2;
            break;
        case cf::BATTLE_STATUS_ETH_DOWN:
            this->mRateBonus1.eth -= (s16)entry->mValue;
            this->mAddedStats.eth -= entry->mValue2;
            break;
        case cf::BATTLE_STATUS_ETH_UP:
            this->mRateBonus1.eth += (s16)entry->mValue;
            this->mAddedStats.eth += entry->mValue2;
            break;
        case cf::BATTLE_STATUS_ARM_PHY_DOWN:
            this->mRateBonus1.armPhy -= (s16)entry->mValue;
            this->mAddedStats.armPhy -= entry->mValue2;
            break;
        case cf::BATTLE_STATUS_ARM_PHY_UP:
            this->mRateBonus1.armPhy += (s16)entry->mValue;
            this->mAddedStats.armPhy += entry->mValue2;
            break;
        case cf::BATTLE_STATUS_ARM_ETH_DOWN:
            this->mRateBonus1.armEth -= (s16)entry->mValue;
            this->mAddedStats.armEth -= entry->mValue2;
            break;
        case cf::BATTLE_STATUS_ARM_ETH_UP:
            this->mRateBonus1.armEth += (s16)entry->mValue;
            this->mAddedStats.armEth += entry->mValue2;
            break;
        case cf::BATTLE_STATUS_MAX_HP_DOWN:
            this->mRateBonus1.maxHp -= (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_MAX_HP_UP:
            this->mRateBonus1.maxHp += (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_EVASION_UP:
            this->mAddedStats.evasion += (s16)entry->mValue;
            break;
        case 94:
            this->mAddedStats.field_34 += (s16)entry->mValue;
            break;
        case cf::BATTLE_STATUS_LEVEL_UP:
            this->mAddedStats.level += entry->mValue;
            this->mAddedStats.str += entry->mValue2;
            this->mAddedStats.agi += entry->mValue3;
            this->mAddedStats.eth += entry->mMaxValue;
            break;
        }
    }

    current->add(this->mAddedStats);
    current->str = current->str * ((this->mRateBonus1.str + 100) / 100.0f) + 0.001f;
    current->agi = current->agi * ((this->mRateBonus1.agi + 100) / 100.0f) + 0.001f;
    current->eth = current->eth * ((this->mRateBonus1.eth + 100) / 100.0f) + 0.001f;
    current->armPhy = current->armPhy * ((this->mRateBonus1.armPhy + 100) / 100.0f) + 0.001f;
    current->armEth = current->armEth * ((this->mRateBonus1.armEth + 100) / 100.0f) + 0.001f;
    current->maxHp = current->maxHp * ((this->mRateBonus1.maxHp + 100) / 100.0f) + 0.001f;
    current->keepMinimum(this->mTableStats);

    if (this->mRateBonus1.moveSpeed < -50) this->mRateBonus1.moveSpeed = -50;
    else if (this->mRateBonus1.moveSpeed > 100) this->mRateBonus1.moveSpeed = 100;
    this->mRateBonus1.moveSpeed += this->mMoveSpeedAdd;
    current->speedRate *= (this->mRateBonus1.moveSpeed + 100) / 100.0f;

    if (this->mRateBonus1.attackSpeed < -50) this->mRateBonus1.attackSpeed = -50;
    else if (this->mRateBonus1.attackSpeed > 100) this->mRateBonus1.attackSpeed = 100;
    if (this->mRateBonus1.attackSpeed > 0) {
        current->delay /= (this->mRateBonus1.attackSpeed + 100) / 100.0f;
    } else {
        current->delay *= (100 - this->mRateBonus1.attackSpeed) / 100.0f;
    }

    if (getOwner() != nullptr && (getOwner()->mKindFlags & cf::CfObject::KIND_PC)) {
        float limit = 40.0f / *getOwner()->getRunSpeed();
        if (current->speedRate < 0.0f) current->speedRate = 0.0f;
        else if (current->speedRate > limit) current->speedRate = limit;
    }

    current->atkPhy = current->str;
    current->atkEth = current->eth;
    onStatsUpdate();
    current->critRate += (s16)current->getAttLev();

    if (getOwner() != nullptr && (getOwner()->mKindFlags & cf::CfObject::KIND_PC)) {
        if (current->maxHp < 0.0f) current->maxHp = 0.0f;
        else if (current->maxHp > 9999.0f) current->maxHp = 9999.0f;
    }
    current->maxHp = roundToInt(current->maxHp);
    if (hp > current->maxHp) hp = current->maxHp;
    if (gauge08 > current->field_14) gauge08 = current->field_14;
    if (tp > current->maxTp) tp = current->maxTp;
    current->hp = hp;
    current->field_08 = gauge08;
    current->tp = tp;

    if (this->isStatusActive(100)) {
        current->dmgHi *= 1.0f + this->findStatusEntry(100)->mValue / 100.0f;
    }
    if (this->isStatusActive(99)) {
        current->dmgLow *= 1.0f + this->findStatusEntry(99)->mValue / 100.0f;
        if (current->dmgLow > current->dmgHi) current->dmgLow = current->dmgHi;
    }
    if (this->isStatusActive(188)) {
        this->mTension.setScale((100 - this->findStatusEntry(188)->mValue) / 100.0f);
    } else {
        this->mTension.setScale(tensionScale);
    }

    std::memset(&this->mAddedStats, 0, sizeof(this->mAddedStats));
    this->mAddedStats.speedRate = 1.0f;
    this->mRateBonus2 = this->mRateBonus1;
    std::memset(&this->mRateBonus1, 0, sizeof(this->mRateBonus1));

    if (getOwner() != nullptr && (getOwner()->mKindFlags & cf::CfObject::KIND_PC)) {
        cf::CtrlObjectParamEntry* entry = CtrlObjectParamWork::getCharEntry(getOwner()->mDataIndex);
        if (entry != nullptr) {
            // Mirror the result into the character record's own param.
            *entry->mParam.getCurrentStats() = *current;
            entry->mParam.mTotalStats = this->mTotalStats;
            entry->mParam.mRateBonusSum = this->mRateBonusSum;
            entry->mParam.mRateBonus1 = this->mRateBonus1;
            entry->mParam.mRateBonus2 = this->mRateBonus2;
        }
    }
    this->mMoveSpeedAdd = 0.0f;
}
// Adds the values of the six worn pieces to the current values. Without an entry it takes that of the character itself.
void cf::CActorParam::addEquipStats(cf::CtrlObjectParamEntry* entry) {
    if (entry == nullptr) {
        if (this->getOwner() == nullptr) return;
        if (!(this->getOwner()->mKindFlags & cf::CfObject::KIND_PC)) return;
        entry = CtrlObjectParamWork::getCharEntry(this->getOwner()->mDataIndex);
    }
    this->mEquipEvasion = 0;
    bool unarmored = true;
    for (int i = 0; i <= 5; i++) {
        cf::CtrlObjectParamArtsBlock* row = entry->equip.getStats(i);
        this->mCurrentStats.hitRangeNear += row->hitRangeNear;
        this->mCurrentStats.hitRangeFar += row->hitRangeFar;
        this->mCurrentStats.dmgLow += row->dmgLow;
        this->mCurrentStats.dmgHi += row->dmgHi;
        this->mCurrentStats.attLev += (u8)row->attLev;
        this->mCurrentStats.delay += row->speed;
        this->mEquipEvasion += row->evaRate;
        this->mCurrentStats.guardRate += (u8)row->grdRate;
        this->mCurrentStats.armPhy += row->armPhy;
        this->mCurrentStats.armEth += row->armEth;
        this->mActorFlags &= ~(cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR | cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR);
        if (row->flag & 1) this->mActorFlags |= cf::CActorParam::ACTOR_FLAG_PIERCE_ARMOUR;
        if (row->flag & 2) this->mActorFlags |= cf::CActorParam::ACTOR_FLAG_PIERCE_ALL_ARMOUR;
        if (this->getStatusTable() != nullptr && i != 5) {
            s32 sum;
            if (row->armType == ARM_TYPE_HEAVY) {
                if (this->getStatusTable()->GetSum(0xD, &sum)) {
                    this->mCurrentStats.armPhy += (u16)row->armPhy * (sum / 100.0f);
                    this->mCurrentStats.armEth += (u16)row->armEth * (sum / 100.0f);
                }
                if (this->getStatusTable()->GetSum(0x24, &sum)) {
                    this->mCurrentStats.armEth += (s16)sum;
                }
            } else if (row->armType == ARM_TYPE_MEDIUM) {
                if (this->getStatusTable()->GetSum(0xC, &sum)) {
                    this->mCurrentStats.armPhy += (u16)row->armPhy * (sum / 100.0f);
                    this->mCurrentStats.armEth += (u16)row->armEth * (sum / 100.0f);
                }
            } else if (row->armType == ARM_TYPE_LIGHT) {
                if (this->getStatusTable()->GetSum(0xB, &sum)) {
                    this->mCurrentStats.armPhy += (u16)row->armPhy * (sum / 100.0f);
                    this->mCurrentStats.armEth += (u16)row->armEth * (sum / 100.0f);
                }
            }
            if (row->armType != 0) unarmored = false;
        }
    }
    this->mActorFlags &= ~cf::CActorParam::ACTOR_FLAG_UNARMOURED;
    if (this->getStatusTable() != nullptr) {
        s32 sum;
        if (unarmored) {
            if (this->getStatusTable()->GetSum(0x1A, &sum)) {
                this->mCurrentStats.evasion += (s16)sum;
            }
            if (this->getStatusTable()->GetSum(0x99, &sum)) {
                this->mRateBonus1.agi += (s16)sum;
            }
            this->mActorFlags |= cf::CActorParam::ACTOR_FLAG_UNARMOURED;
        }
        if (this->getStatusTable()->GetSum(0x97, &sum)) {
            this->mEquipEvasion -= (s16)sum;
            if (this->mEquipEvasion < 0) {
                this->mEquipEvasion = 0;
            } else if (this->mEquipEvasion > 100) {
                this->mEquipEvasion = 100;
            }
        }
        this->mCurrentStats.evasion += this->mEquipEvasion;
    }
    cf::CtrlObjectParamArtsBlock* weapon = entry->equip.getStats(5);
    for (int i = 0; i < 6; i++) {
        if (this->getAttackSet()->getArtsId(i) == 0) continue;
        cf::CAttackParam* atk = this->getAttackSet()->getAtkParam(i);
        int level = weapon->elem;
        atk->mElem = level;
        atk->mAtkType = getArtsTier(level);
        atk->mRange = this->mCurrentStats.hitRangeFar ? this->mCurrentStats.hitRangeFar : this->mCurrentStats.hitRangeNear;
    }
}
// Entries of actors that are gone, dead or in status 0xF8 are cleared; the timed parts of the others shrink by their
// loss per second, clamped to [1, 30000].
void cf::CActorParam::updateHateEntries(float dt) {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return;
    for (int i = 0; i < 8; i++) {
        cf::CActorHate* e = &this->mHateTable.mEntries[i];
        if (e->mActorId == 0) continue;
        cf::CfObjectActor* actor = getObjectActor(findObjectById((int)e->mActorId));
        if (actor == nullptr || actor->isDead() != 0 ||
            actor->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD) != 0) {
            e->mActorId = 0;
            float def = 0.0f;
            e->mTimed2 = def;
            e->mTimed1 = def;
            e->mLoss2 = def;
            e->mLoss1 = def;
            e->mFixed = def;
            continue;
        }
        float v = e->mTimed1;
        if (v > 0.0f) {
            float nv = v - dt * e->mLoss1;
            e->mTimed1 = nv;
            if (nv < 1.0f) {
                e->mTimed1 = 1.0f;
            } else if (e->mTimed1 > 30000.0f) {
                e->mTimed1 = 30000.0f;
            }
        }
        float timed2 = e->mTimed2;
        if (timed2 > 0.0f) {
            float newTimed2 = timed2 - dt * e->mLoss2;
            e->mTimed2 = newTimed2;
            if (newTimed2 < 1.0f) {
                e->mTimed2 = 1.0f;
            } else if (e->mTimed2 > 30000.0f) {
                e->mTimed2 = 30000.0f;
            }
        }
    }
}
// Lets the cast and recast times of all arts run down. Statuses 0x2A to 0x2D change the two speeds by up to 50 and 100
// percent, the status table changes them further. The times stand still during a chain attack.
void cf::CActorParam::updateRecasts(float step) {
    if (cf::CBattleManager::getInstance()->isChainActive()) return;
    int castSlow = 0;
    int recastSlow = 0;
    for (int i = 0; i < 0x68; i++) {
        cf::CBattleStateEntry& e = mStatus.entries[i];
        switch (e.mId) {
        case cf::BATTLE_STATUS_CAST_SLOW: castSlow += e.mValue; break;
        case cf::BATTLE_STATUS_CAST_FAST: castSlow -= e.mValue; break;
        case cf::BATTLE_STATUS_RECAST_SLOW: recastSlow += e.mValue; break;
        case cf::BATTLE_STATUS_RECAST_FAST: recastSlow -= e.mValue; break;
        }
    }
    if (castSlow < -0x32) castSlow = -0x32;
    else if (castSlow > 0x32) castSlow = 0x32;
    if (recastSlow < -0x64) recastSlow = -0x64;
    else if (recastSlow > 0x64) recastSlow = 0x64;
    float castRate = step / ((float)(castSlow + 100) / 100.0f);
    float recastRate = step / ((float)(recastSlow + 100) / 100.0f);
    float healCastRate = castRate;
    float healRecastRate = recastRate;
    if (this->getStatusTable() != nullptr) {
        s32 sv;
        if (this->getStatusTable()->GetSum(0x5C, &sv)) {
            castRate /= (float)(100 - sv) / 100.0f;
        }
        healCastRate = castRate;
        if (this->getStatusTable()->GetSum(0x5D, &sv)) {
            healCastRate = castRate / ((float)(100 - sv) / 100.0f);
        }
        if (this->getStatusTable()->GetSum(0x9D, &sv)) {
            healRecastRate = recastRate / ((float)(100 - sv) / 100.0f);
        }
        if (this->getStatusTable()->GetSum(0x5E, &sv) &&
            (int)cf::CfGameManager::getTimeOfDay() != 4) {
            recastRate /= (float)(100 - sv) / 100.0f;
            step /= (float)(100 - sv) / 100.0f;
        }
        if (this->getStatusTable()->GetSum(0x5F, &sv) &&
            (int)cf::CfGameManager::getTimeOfDay() == 4) {
            recastRate /= (float)(100 - sv) / 100.0f;
            step /= (float)(100 - sv) / 100.0f;
        }
    }
    float minVal = 0.0f;
    for (int artsRow = 0; artsRow < 3; artsRow++) {
        for (int artsCol = 0; artsCol < 8; artsCol++) {
            cf::CArtsSet* arts = this->getArtsSet();
            if (!arts->getArtsSlotRC(artsRow, artsCol)) continue;
            cf::CArtsSet* arts2 = this->getArtsSet();
            cf::CAttackParam* p = arts2->getArtsParamRC2(artsRow, artsCol);
            if (!testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_ANY_DOWN)) {
                if (!testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_GET_UP) &&
                    !this->isStatusActive(cf::BATTLE_STATUS_FAINT)) {
                    switch (p->mStType) {
                    case cf::BATTLE_STATUS_HEAL: case cf::BATTLE_STATUS_HEAL_ON_HIT_RATE: case cf::BATTLE_STATUS_HEAL_BY_DEBUFFS: case 0xFA:
                        if (p->mCastLeft > minVal) {
                            p->mCastLeft -= healCastRate;
                            if (p->mCastLeft < minVal) p->mCastLeft = minVal;
                        }
                        break;
                    default:
                        if (p->mCastLeft > minVal) {
                            p->mCastLeft -= castRate;
                            if (p->mCastLeft < minVal) p->mCastLeft = minVal;
                        }
                        break;
                    }
                }
            }
            if (!this->isStatusActive(cf::BATTLE_STATUS_FAINT) && !this->isStatusActive(cf::BATTLE_STATUS_ARTS_SEAL) &&
                !this->isStatusActive(0xF6)) {
                switch (p->mStType) {
                case cf::BATTLE_STATUS_HEAL: case cf::BATTLE_STATUS_HEAL_ON_HIT_RATE: case cf::BATTLE_STATUS_HEAL_BY_DEBUFFS: case 0xFA:
                    if (p->mRecastLeft > minVal) {
                        p->mRecastLeft -= healRecastRate;
                        if (p->mRecastLeft < minVal) p->mRecastLeft = minVal;
                    }
                    break;
                case cf::BATTLE_STATUS_RECAST_STANCE:
                    if (p->mRecastLeft > minVal) {
                        p->mRecastLeft -= step;
                        if (p->mRecastLeft < minVal) p->mRecastLeft = minVal;
                    }
                    break;
                default:
                    if (p->mRecastLeft > minVal) {
                        p->mRecastLeft -= recastRate;
                        if (p->mRecastLeft < minVal) p->mRecastLeft = minVal;
                    }
                    break;
                }
            }
        }
    }
}
// Tension points (TP) for an attack of this actor: mTpArts for an art, mTpAtk for a normal attack, changed by the
// statuses 0x98, 0xC8 and 0xC9.
void cf::CActorParam::addTpForAttack(const CActorMove* move) {
    CAttackParam* arts = move->mArts;
    if (arts == nullptr) return;
    if (!move->testFlag(cf::CActorMove::RESULT_HIT)) return;
    int kind = arts->mDmgTime;
    if (kind != 1) {
        if (this->getMoveIndex()) return;
    }
    float rate = 1.0f, bonus = 0.0f;
    if (this->isStatusActive(cf::BATTLE_STATUS_TP_GAIN_UP) != 0) {
        rate = 1.0f + (float)this->findStatusEntry(cf::BATTLE_STATUS_TP_GAIN_UP)->mValue / 100.0f;
        bonus += (float)this->findStatusEntry(cf::BATTLE_STATUS_TP_GAIN_UP)->mValue2;
    }
    if (arts->mFlags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) {
        if ((this->getOwner()->mKindFlags & cf::CfObject::KIND_PC) && this->getOwner()->mDataIndex == cf::CHARA_SHARLA) {
            if (this->isStatusActive(cf::BATTLE_STATUS_TP_GAIN_DOWN) != 0) {
                rate *= (1.0f - (float)this->findStatusEntry(cf::BATTLE_STATUS_TP_GAIN_DOWN)->mValue / 100.0f);
            }
        }
        if (!(arts->mFlags & cf::CAttackParam::ARTS_FLAG_MONADO)) {
            this->addTp((float)this->mTpArts * rate + bonus);
        }
        if (arts->mFlags & cf::CAttackParam::ARTS_FLAG_GIVES_LEVEL_TP) {
            this->addTp((float)arts->getArtsLevel());
        }
    } else {
        this->addTp((float)this->mTpAtk * rate + bonus);
        if (this->isStatusActive(cf::BATTLE_STATUS_TP_ATTACK) != 0) {
            CBattleStateEntry* entry = this->findStatusEntry(cf::BATTLE_STATUS_TP_ATTACK);
            this->addTp((float)entry->mValue);
        }
    }
}
// Effect 0x45 of the status table: a critical hit gives back a percentage of the full HP.
void cf::CActorParam::applyStatusHeal(const CActorMove* move) {
    if (this->getStatusTable() == nullptr) return;
    if (this->isDead() != 0) return;
    if (!move->testFlag(cf::CActorMove::RESULT_CRITICAL)) return;
    s32 val;
    if (this->getStatusTable()->GetSum(0x45, &val) == 0) return;
    float a = cf::CBattleManager::getInstance()->calcBattleDamage(this->getOwner(), this->getOwner(), nullptr);
    float b = this->getMaxHp();
    float v = a * (0.01f * ((float)val * b));
    int iv = (int)v;
    this->addHp((float)iv);
}
// An attack on this actor: adds its TP, ends the statuses 6 (one time in four), 9 and 0xF8 when another move set them,
// and applies the statuses that heal on a hit (0x36, 0x37, 0x11E) and the table effects 0x37 (tension), 0x38 (TP) and
// 0x46 (heals below 30% HP while character 1 is there).
void cf::CActorParam::addTpForDamage(const CActorMove* move) {
    u32 flags = move->mArts->mFlags;
    if (flags & cf::CAttackParam::ARTS_FLAG_IS_ARTS) {
        if (!(flags & cf::CAttackParam::ARTS_FLAG_MONADO)) {
            this->addTp((float)this->mTpArtsDmg);
        }
    } else {
        this->addTp((float)this->mTpAtkDmg);
    }

    if (this->isStatusActive(cf::BATTLE_STATUS_TP_ON_HIT)) {
        cf::CBattleStateEntry* e = this->findStatusEntry(cf::BATTLE_STATUS_TP_ON_HIT);
        this->addTp((float)e->mValue);
    }

    if (this->isStatusActive(cf::BATTLE_STATUS_BIND)) {
        if (rand() % 100 < 0x19) {
            cf::CBattleStateEntry* e = this->findStatusEntry(cf::BATTLE_STATUS_BIND);
            if (e->mMoveSerial != move->mSerial) {
                this->clearStatusId(cf::BATTLE_STATUS_BIND);
            }
        }
    }

    if (this->isStatusActive(cf::BATTLE_STATUS_SLEEP)) {
        cf::CBattleStateEntry* e = this->findStatusEntry(cf::BATTLE_STATUS_SLEEP);
        if (e->mMoveSerial != move->mSerial) {
            this->clearStatusId(cf::BATTLE_STATUS_SLEEP);
        }
    }

    if (this->isStatusActive(cf::BATTLE_STATUS_PLAY_DEAD)) {
        if (this->isDead() == 0) {
            cf::CBattleStateEntry* e = this->findStatusEntry(cf::BATTLE_STATUS_PLAY_DEAD);
            if (e->mMoveSerial != move->mSerial) {
                this->clearStatusId(cf::BATTLE_STATUS_PLAY_DEAD);
            }
        }
    }

    if (this->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT)) {
        cf::CBattleStateEntry* e = this->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT);
        if (e != nullptr) {
            if (this->isDead() == 0) {
                if (this->getHp() != this->getMaxHp()) {
                    int v = e->mValue;
                    v *= cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, this->getOwner(), nullptr);
                    cf::CBattleManager::getInstance()->broadcastHate(this->getOwner(), (int)(1.5f * v), 0, 0, 1, this->getOwner()->mObjectId);
                    this->addHp(v);
                    if (e->mValue2 > 0) {
                        e->mValue2--;
                        if (e->mValue2 == 0) {
                            this->clearStatusId(cf::BATTLE_STATUS_HEAL_ON_HIT);
                        }
                    }
                }
            }
        }
    }

    if (this->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT_CHANCE)) {
        u32 dmgBonus = 0;
        if (this->isStatusActive(cf::BATTLE_STATUS_GEM_CHANCE_UP)) {
            cf::CBattleStateEntry* ea = this->findStatusEntry(cf::BATTLE_STATUS_GEM_CHANCE_UP);
            dmgBonus = ea->mValue;
        }
        cf::CBattleStateEntry* healOnHit = this->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT_CHANCE);
        if (healOnHit != nullptr) {
            if (this->isDead() == 0) {
                if (this->getHp() != this->getMaxHp()) {
                    u32 source = healOnHit->mSource;
                    int rate = healOnHit->mRate;
                    if (source == cf::CBattleStateEntry::SOURCE_GEM) {
                        rate += dmgBonus;
                    }
                    if ((int)move->mRolls[9] % 100 < rate) {
                        int v = healOnHit->mValue;
                        v *= cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, this->getOwner(), nullptr);
                        this->addHp(v);
                    }
                }
            }
        }
    }

    if (this->isStatusActive(cf::BATTLE_STATUS_HEAL_ON_HIT_RATE)) {
        cf::CBattleStateEntry* e = this->findStatusEntry(cf::BATTLE_STATUS_HEAL_ON_HIT_RATE);
        if (e != nullptr) {
            if (this->isDead() == 0) {
                if (this->getHp() != this->getMaxHp()) {
                    int v = (int)((float)e->mValue2 * this->getMaxHp() / 100.0f);
                    v *= cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, this->getOwner(), nullptr);
                    cf::CBattleManager::getInstance()->broadcastHate(this->getOwner(), (int)(1.5f * v), 0, 0, 1, this->getOwner()->mObjectId);
                    this->addHp(v);
                    if (e->mValue > 0) {
                        e->mValue--;
                        if (e->mValue == 0) {
                            this->clearStatusId(cf::BATTLE_STATUS_HEAL_ON_HIT_RATE);
                        }
                    }
                }
            }
        }
    }

    if (this->getStatusTable() != nullptr) {
        if (this->getOwner()->mKindFlags & cf::CfObject::KIND_PC) {
            if (this->isDead() == 0) {
                s32 v;
                if (this->getStatusTable()->GetSum(0x37, &v)) {
                    this->addTension(v);
                }
                if (this->getStatusTable()->GetSum(0x38, &v)) {
                    this->addTp((float)v);
                }
                s32 chance;
                if (this->getStatusTable()->GetSumMax(0x46, &v, &chance)) {
                    if (ml::math::mtRand(100) < chance) {
                        if (this->getHpRatio() < 0.3f) {
                            CfEnumListHolder holder;
                            holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC,
                                    cf::CfObjEnumList::ENUM_OPT_ALIVE);
                            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                                cf::CfObjectActor* actor =getObjectActor(holder.get()->getObjectAt(i));
                                if (actor->mDataIndex == cf::CHARA_SHULK) {
                                    int heal = (int)((float)v *
                                                   (this->getMaxHp() / 100.0f));
                                    heal *= cf::CBattleManager::getInstance()->calcBattleDamage(nullptr, this->getOwner(), nullptr);
                                    this->addHp(heal);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
void cf::CActorParam::resetBattleValues() {
    clearDownGauge();
    clearFaintGauge();
    clearAttackTimer();
    clearTimedStatuses();
}
// Down (0x10) and faint (0xF) statuses fill their gauges.
void cf::CActorParam::notifyEntryUpdated(CBattleStateEntry* entry) {
    switch (entry->mId) {
    case cf::BATTLE_STATUS_DOWN: {
        int v = getDownGaugeMax();
        addDownGauge(v);
        break;
    }
    case cf::BATTLE_STATUS_FAINT: {
        int v = getFaintGaugeMax();
        addFaintGauge(v);
        break;
    }
    default:
        break;
    }
}
void cf::CActorParam::addDownGauge(int delta) {
    s16 cur = this->mDownGauge;
    s16 max = this->mDownGaugeMax;
    // The parameter is cut to s16 here, not in the caller.
    int sum = cur + (s16)delta;
    this->mDownGauge = sum;
    if ((s16)sum < 0) {
        this->mDownGauge = 0;
    } else if ((s16)sum > max) {
        this->mDownGauge = max;
    }
}

void cf::CActorParam::addFaintGauge(int delta) {
    s16 cur = this->mFaintGauge;
    s16 max = this->mFaintGaugeMax;
    int sum = cur + (s16)delta;
    this->mFaintGauge = sum;
    if ((s16)sum < 0) {
        this->mFaintGauge = 0;
    } else if ((s16)sum > max) {
        this->mFaintGauge = max;
    }
}

void cf::CActorParam::notifyEntryRemoved(CBattleStateEntry* entry) {
    if (cf::CBattleManager::getInstance() != nullptr) {
        cf::CBattleManager::getInstance();
    }
    if (isBattleStatusKind3(entry->mId) != 0) {
        if (this->isStatusActive(cf::BATTLE_STATUS_HELD_REGENERATION) != 0) {
            cf::CBattleStateEntry* r = this->matchStatusEntry(cf::BATTLE_STATUS_REGENERATION,
                getOwner()->mObjectId, 0x90, 0);
            if (r != nullptr) {
                removeStatusEntry(r);
            }
        }
    }
    switch ((int)entry->mId) {
    case cf::BATTLE_STATUS_DOWN:
        clearDownGauge();
        break;
    case cf::BATTLE_STATUS_FAINT:
        clearFaintGauge();
        break;
    case cf::BATTLE_STATUS_TARGET_LOCK:
        if (entry->mValue != 0) {
            if (entry->mValue2 == 0) {
                cf::CActorParam* actor = getObjectActor(findObjectById((int)entry->mValue));
                if (actor != nullptr) {
                    actor->clearStatusId(cf::BATTLE_STATUS_TARGET_LOCK);
                }
            }
        }
        break;
    default:
        break;
    }
}
void cf::CActorParam::fillHpAndValue08(int flag) {
    if (flag != 0) {
        this->setHp(this->mCurrentStats.maxHp);
        this->setValue08(this->mCurrentStats.field_14);
    } else {
        this->addHp(this->mCurrentStats.maxHp);
        this->addValue08(this->mCurrentStats.field_14);
    }
}
void cf::CActorParam::revive(int val) {
    this->mActorFlags &= ~cf::CActorParam::ACTOR_FLAG_KILLED_BY_GROUND;
    if (val == 0) {
        this->fillHpAndValue08(1);
    } else {
        this->addHp((float)val);
    }
}
// Removes the held status and all others that have a time left or do not come from one of the sources 0x7000. Character
// 5 also loses its TP.
void cf::CActorParam::clearTimedStatuses() {
    u32 cue = static_cast<cf::CBattleState&>(*this).mHeldStatusId;
    if (cue != 0) {
        this->clearStatusId(cue);
    }
    // Each call goes through the function again: a cached entry changes the code.
    for (int i = 0; i < 0x20; i++) {
        cf::CBattleStateEntry* e = this->getDebuffEntry(i);
        if (e->mId != 0) {
            cf::CBattleStateEntry* status = this->getDebuffEntry(i);
            if (!(status->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM |
                cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) || this->getDebuffEntry(i)->mTimeLeft) {
                this->removeStatusEntry(this->getDebuffEntry(i));
            }
        }
    }
    for (int i = 0; i < 0x20; i++) {
        cf::CBattleStateEntry* e = this->getBuffEntry(i);
        if (e->mId != 0) {
            cf::CBattleStateEntry* status = this->getBuffEntry(i);
            if (!(status->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM |
                cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) || this->getBuffEntry(i)->mTimeLeft) {
                this->removeStatusEntry(this->getBuffEntry(i));
            }
        }
    }
    for (int i = 0; i < 0x20; i++) {
        cf::CBattleStateEntry* e = this->getOtherEntry(i);
        if (e->mId != 0) {
            cf::CBattleStateEntry* status = this->getOtherEntry(i);
            if (!(status->mSource & (cf::CBattleStateEntry::SOURCE_SELF_EVENT | cf::CBattleStateEntry::SOURCE_GEM |
                cf::CBattleStateEntry::SOURCE_GEM_ATTACK)) || this->getOtherEntry(i)->mTimeLeft) {
                this->removeStatusEntry(this->getOtherEntry(i));
            }
        }
    }
    if (this->getOwner() != nullptr) {
        cf::CfObjectActor* owner = this->getOwner();
        if (owner->mKindFlags & cf::CfObject::KIND_PC) {
            cf::CfObjectActor* owner = this->getOwner();
            if (owner->mDataIndex == cf::CHARA_SHARLA) {
                this->setTp(0.0f);
            }
        }
    }
}
void cf::CActorParam::fillHp() {
    addHp(mCurrentStats.maxHp);
}

void cf::CActorParam::fillValue08() {
    addValue08(mCurrentStats.field_14);
}

void cf::CActorParam::fillTp() {
    addTp(mCurrentStats.maxTp);
}

// name-guess: a function the linker stripped. Only its "" is left, in front of
// getLevelExp's "level_exp" in the string pool; the rest of it is unknown.
const char* getDefaultText() {
    return "";
}

void cf::CActorParam::addTp(float delta) {
    float b;
    float a = this->getTp();
    float cur = this->mCurrentStats.tp + delta;
    float max = this->mCurrentStats.maxTp;
    this->mCurrentStats.tp = cur;
    if (cur < 0.0f) {
        this->mCurrentStats.tp = 0.0f;
    } else if (cur > max) {
        this->mCurrentStats.tp = max;
    }
    b = this->getTp();
    CCharVoiceMan::enqueueGaugePairVoice(this->getOwner(), b, a);
}
void cf::CActorParam::clearDownGauge() {
    mDownGauge = 0;
}

void cf::CActorParam::clearFaintGauge() {
    mFaintGauge = 0;
}
// Lets the down status run out.
void cf::CActorParam::endDown() {
    cf::CBattleStateEntry* e = this->findStatusEntry(cf::BATTLE_STATUS_DOWN);
    if (e != nullptr) {
        e->mTimeLeft = 0.0f;
    }
}
// Lets the faint status run out.
void cf::CActorParam::endFaint() {
    cf::CBattleStateEntry* e = this->findStatusEntry(cf::BATTLE_STATUS_FAINT);
    if (e != nullptr) {
        e->mTimeLeft = 0.0f;
    }
}
// Clears the recast time left of every art.
void cf::CActorParam::clearRecasts() {
    float def = 0.0f;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            cf::CArtsSet* arts = this->getArtsSet();
            if (arts->getArtsSlotRC(i, j) != 0) {
                cf::CAttackParam* p = this->getArtsSet()->getArtsParamRC2(i, j);
                p->mRecastLeft = def;
            }
        }
    }
}

// Clears the cast time left of every art.
void cf::CActorParam::clearCasts() {
    float def = 0.0f;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            cf::CArtsSet* arts = this->getArtsSet();
            if (arts->getArtsSlotRC(i, j) != 0) {
                cf::CAttackParam* p = this->getArtsSet()->getArtsParamRC2(i, j);
                p->mCastLeft = def;
            }
        }
    }
}
// Whether it has no HP left or is in state 0x1C or 0x1E.
bool cf::CActorParam::isDead() {
    // Written with an if: `return a || b || c` changes the code.
    if ((this->getHp() <= 0.0f)
        || (testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_DEFEATED))
        || (testActorStatus(this, this->mObjectState->getObjState(), cf::ACTOR_STATE_GONE))) {
        return true;
    }
    return false;
}
// Adds to the hate for an actor: fixed part and the two timed parts, each clamped to [1, 30000]. An actor that is not
// in the table gets a free entry, if there is one.
void cf::CActorParam::addHate(cf::CfObjectActor* target, float fixed, float timed1, float timed2) {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) return;
    if (target == nullptr) return;
    u32 actorId = target->mObjectId;
    int firstFree = -1;
    if (this->isStatusActive(cf::BATTLE_STATUS_FAINT)) return;
    if (target->isStatusActive(cf::BATTLE_STATUS_NO_HATE)) return;
    if (target->isStatusActive(cf::BATTLE_STATUS_MIN_HATE)) {
        if (fixed) fixed = 1.0f;
        if (timed1) timed1 = 1.0f;
        if (timed2) timed2 = 1.0f;
    }
    for (int i = 0; i < 8; i++) {
        cf::CActorHate* e = &this->mHateTable.mEntries[i];
        if (firstFree == -1 && e->mActorId == 0) {
            firstFree = i;
        }
        if (e->mActorId == actorId) {
            e->mFixed = e->mFixed + fixed;
            if (e->mFixed < 1.0f) {
                e->mFixed = 1.0f;
            } else if (e->mFixed > 30000.0f) {
                e->mFixed = 30000.0f;
            }
            if (timed1) {
                e->mTimed1 = e->mTimed1 + timed1;
                e->mLoss1 = 2.0f;
                if (e->mTimed1 < 1.0f) {
                    e->mTimed1 = 1.0f;
                } else if (e->mTimed1 > 30000.0f) {
                    e->mTimed1 = 30000.0f;
                }
                if (e->mLoss1 < 1.0f) {
                    e->mLoss1 = 1.0f;
                } else if (e->mLoss1 > 30000.0f) {
                    e->mLoss1 = 30000.0f;
                }
            }
            if (timed2) {
                e->mTimed2 = e->mTimed2 + timed2;
                e->mLoss2 = (timed2 / 30.0f) / 30.0f;
                if (e->mTimed2 < 1.0f) {
                    e->mTimed2 = 1.0f;
                } else if (e->mTimed2 > 30000.0f) {
                    e->mTimed2 = 30000.0f;
                }
                if (e->mLoss2 < 1.0f) {
                    e->mLoss2 = 1.0f;
                } else if (e->mLoss2 > 30000.0f) {
                    e->mLoss2 = 30000.0f;
                }
            }
            return;
        }
    }
    if (firstFree == -1) return;
    cf::CActorHate* e = &this->mHateTable.mEntries[firstFree];
    e->mActorId = actorId;
    e->mTimed1 = timed1;
    e->mTimed2 = timed2;
    e->mFixed = fixed;
    e->mLoss1 = 3.0f;
    e->mLoss2 = 3.0f;
    if (e->mFixed < 1.0f) {
        e->mFixed = 1.0f;
    } else if (e->mFixed > 30000.0f) {
        e->mFixed = 30000.0f;
    }
    if (e->mTimed1 < 1.0f) {
        e->mTimed1 = 1.0f;
    } else if (e->mTimed1 > 30000.0f) {
        e->mTimed1 = 30000.0f;
    }
    if (e->mTimed2 < 1.0f) {
        e->mTimed2 = 1.0f;
    } else if (e->mTimed2 > 30000.0f) {
        e->mTimed2 = 30000.0f;
    }
    if (e->mLoss1 < 1.0f) {
        e->mLoss1 = 1.0f;
    } else if (e->mLoss1 > 30000.0f) {
        e->mLoss1 = 30000.0f;
    }
    if (e->mLoss2 < 1.0f) {
        e->mLoss2 = 1.0f;
    } else if (e->mLoss2 > 30000.0f) {
        e->mLoss2 = 30000.0f;
    }
}
void cf::CActorParam::clearHate(u32 id) {
    for (int i = 0; i < 8; i++) {
        cf::CActorHate* e = &this->mHateTable.mEntries[i];
        if (e->mActorId == id) {
            e->reset();
            return;
        }
    }
}
void cf::CActorParam::clearAllHate() {
    for (int i = 0; i < 8; i++) {
        this->mHateTable.mEntries[i].reset();
    }
}
// Like clearHate, but the entry becomes free.
void cf::CActorParam::removeHateEntry(u32 id) {
    for (int i = 0; i < 8; i++) {
        cf::CActorHate* e = &this->mHateTable.mEntries[i];
        if (e->mActorId == id) {
            e->mActorId = 0;
            float v = 0.0f;
            e->mTimed2 = v;
            e->mTimed1 = v;
            e->mLoss2 = v;
            e->mLoss1 = v;
            e->mFixed = v;
            return;
        }
    }
}
// The hate entry of the actor with this object id, or NULL.
cf::CActorHate* cf::CActorParam::findHateEntry(unsigned int id) {
    for (int i = 0; i < 8; i++) {
        cf::CActorHate* e = &this->mHateTable.mEntries[i];
        if (e->mActorId == id) {
            return e;
        }
    }
    return nullptr;
}
// Object id of the actor hated most (the first one on a tie), 0 when there is none.
u32 cf::CActorParam::findMostHated() {
    u32 best = 0;
    int bestVal = 0;
    for (int i = 0; i < 8; i++) {
        cf::CActorHate* e = &this->mHateTable.mEntries[i];
        if (e->mActorId != 0) {
            int v = ml::math::round(e->mTimed2 + (e->mFixed + e->mTimed1));
            if (bestVal < v) {
                best = e->mActorId;
                bestVal = v;
            }
        }
    }
    return best;
}
// Object id of the actor hated least (the last one on a tie), 0 when there is none.
u32 cf::CActorParam::findLeastHated() {
    u32 best = 0;
    int bestVal = 30000;
    for (int i = 0; i < 8; i++) {
        cf::CActorHate* e = &this->mHateTable.mEntries[i];
        if (e->mActorId != 0) {
            int v = ml::math::round(e->mTimed2 + (e->mFixed + e->mTimed1));
            if (bestVal >= v) {
                best = e->mActorId;
                bestVal = v;
            }
        }
    }
    return best;
}
void cf::CActorParam::addTension(int amount) {
    if (amount < 0) {
        if (this->getOwner() != nullptr) {
            cf::CActorParam* obj2 = this->getOwner();
            if (obj2->isStatusActive(0xBF) != 0) {
                return;
            }
        }
    }
    s16 orig = mTension.mLevel;
    mTension.add(amount);
    if (mTension.mLevel <= 0) {
        if (this->getStatusTable() != nullptr) {
            cf::CfObjectActor* obj = this->getOwner();
            if (obj->mKindFlags & cf::CfObject::KIND_PC) {
                if (this->getStatusTable()->TestBit(0x73) != 0) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                        if (actor->mDataIndex == cf::CHARA_SHULK) {
                            mTension.setLevel(1);
                            mTension.mValue = 0;
                            return;
                        }
                    }
                }
            }
        }
    }
    s16 clamped = mTension.mLevel;
    cf::CfObjectActor* obj = this->getOwner();
    if (obj != nullptr) {
        CCharVoiceMan::enqueueGaugeClampVoice(obj, clamped, orig);
    }
}
// Status 0xBF keeps the value from falling.
void cf::CActorParam::setTensionValue(int val) {
    if (val < (s16)this->mTension.mValue) {
        if (this->getOwner() != nullptr) {
            cf::CActorParam* obj2 = this->getOwner();
            if (obj2->isStatusActive(0xBF) != 0) {
                return;
            }
        }
    }
    this->mTension.mValue = (s16)val;
}
s16 cf::CActorParam::getTensionValue() { return (s16)this->mTension.mValue; }
void cf::CActorParam::setTensionLevel(int level) {
    s16 orig = this->mTension.mLevel;
    if (level < orig) {
        if (this->getOwner() != nullptr) {
            cf::CActorParam* obj2 = this->getOwner();
            if (obj2->isStatusActive(0xBF) != 0) {
                return;
            }
        }
    }
    if (level <= 0) {
        if (this->getStatusTable() != nullptr) {
            cf::CfObjectActor* obj = this->getOwner();
            if (obj->mKindFlags & cf::CfObject::KIND_PC) {
                if (this->getStatusTable()->TestBit(0x73) != 0) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                        if (actor->mDataIndex == cf::CHARA_SHULK) {
                            return;
                        }
                    }
                }
            }
        }
    }
    s16 s = (s16)level;
    this->mTension.mLevel = (u16)level;
    if (s < 0) {
        this->mTension.mLevel = 0;
    } else if (s > 4) {
        this->mTension.mLevel = 4;
    }
    tickAwardCounter2C(level);
    this->mTension.mValue = 0;
    s16 clamped = this->mTension.mLevel;
    cf::CfObjectActor* obj = this->getOwner();
    if (obj != nullptr) {
        CCharVoiceMan::enqueueGaugeClampVoice(obj, clamped, orig);
    }
}
int cf::CActorParam::getTensionLevel() { return this->mTension.mLevel; }
void cf::CActorParam::addTensionLevel(int delta) {
    s16 cur = this->mTension.mLevel;
    s16 orig = this->mTension.getLevel();
    s16 sum = (s16)(cur + (s16)delta);
    this->mTension.mLevel = (u16)sum;
    if (sum < 0) {
        this->mTension.mLevel = 0;
    } else if (sum > 4) {
        this->mTension.mLevel = 4;
    }
    tickAwardCounter2C(delta);
    this->mTension.mValue = 0;
    s16 clamped = this->mTension.mLevel;
    cf::CfObjectActor* obj = this->getOwner();
    if (obj != nullptr) {
        CCharVoiceMan::enqueueGaugeClampVoice(obj, clamped, orig);
    }
}
// Takes stages away; the value of the new stage starts at its threshold. Not with status 0xBF. With effect 0x73 a
// character stays at stage 1 while character 1 is there.
void cf::CActorParam::subTensionLevel(int levels) {
    s16 clamped;
    if (this->getOwner() != nullptr) {
        cf::CActorParam* obj2 = this->getOwner();
        if (obj2->isStatusActive(0xBF) != 0) {
            return;
        }
    }
    s16 cur = this->mTension.mLevel;
    s16 orig = this->mTension.getLevel();
    int raw = cur - (s16)levels;
    s16 sum = (s16)raw;
    this->mTension.mLevel = (u16)raw;
    if (sum < 0) {
        this->mTension.mLevel = 0;
    } else if (sum > 4) {
        this->mTension.mLevel = 4;
    }
    tickAwardCounter2C(levels);
    s16 idx = this->mTension.getLevel();
    this->mTension.mValue = (u16)(int)(this->mTension.mScale * (float)this->mTension.mThresholds[idx]);
    if (this->mTension.mLevel <= 0) {
        if (this->getStatusTable() != nullptr) {
            cf::CfObjectActor* o = this->getOwner();
            if (o->mKindFlags & cf::CfObject::KIND_PC) {
                if (this->getStatusTable()->TestBit(0x73) != 0) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                        if (actor->mDataIndex == cf::CHARA_SHULK) {
                            mTension.setLevel(1);
                            mTension.mValue = 0;
                            return;
                        }
                    }
                }
            }
        }
    }
    clamped = this->mTension.mLevel;
    cf::CfObjectActor* o = this->getOwner();
    if (o != nullptr) {
        CCharVoiceMan::enqueueGaugeClampVoice(o, clamped, orig);
    }
}
void cf::CActorParam::initTension() {
    this->mTension.mLevel = 2;
    this->mTension.mValue = (int)(this->mTension.mScale * this->mTension.mThresholds[this->mTension.mLevel]) / 2;
}
int cf::CActorParam::getExpToNextLevel() {
    return this->getLevelExp() - this->getExp();
}
// Experience for the next level, 1 at the highest one.
s32 cf::CActorParam::getLevelExp() {
    BdatHeader* bdat = ::cf::CfBdat::spBtlGrowListFileData;
    u32 row = this->getBaseLevel() + 1;
    if (row > 0x63) {
        return 1;
    }
    return getBdatStringColumnValue(bdat, "level_exp", row).w;
}
// Clears the selected move and the whole stack.
void cf::CActorParam::clearAllMoves() {
    cf::CActorMove* s = this->getSelectedMove();
    s->unk0 = 0;
    s->mTargetId = 0;
    s->mActionNo = 0;
    s->mActBranch = -1;
    s->mArts = nullptr;
    s->mBaseDamage = 0.0f;
    s->mDamageRate = 0.0f;
    s->mDamage = 0.0f;
    s->mAddedDamage = 0.0f;
    s->mFullDamage = 0.0f;
    s->unk7C = 0;
    s->mSerial = 0;
    s->mParent = nullptr;
    s->mTargetHp = 0.0f;
    s->mAttackerHp = 0.0f;
    s->mHitsLeft = 0;
    s->mAbsorbLeft = 0;
    std::memset(s->mTargetIds, 0, sizeof(s->mTargetIds));
    std::memset(s->mRolls, 0, sizeof(s->mRolls));
    s->mFlags[0].flags = 0;
    s->mFlags[1].flags = 0;
    this->mMoveIndex = 0;
    this->clearMoves();
}
// Clears the move stack.
void cf::CActorParam::clearMoves() {
    cf::CActorMove* s = this->mMoves;
    for (int i = 0; i < 10; i++, s++) {
        this->mMoves[i].unk0 = 0;
        this->mMoves[i].mTargetId = 0;
        this->mMoves[i].mActionNo = 0;
        this->mMoves[i].mActBranch = -1;
        this->mMoves[i].mArts = nullptr;
        this->mMoves[i].mBaseDamage = 0.0f;
        this->mMoves[i].mDamageRate = 0.0f;
        this->mMoves[i].mDamage = 0.0f;
        this->mMoves[i].mAddedDamage = 0.0f;
        this->mMoves[i].mFullDamage = 0.0f;
        this->mMoves[i].unk7C = 0;
        this->mMoves[i].mSerial = 0;
        this->mMoves[i].mParent = nullptr;
        this->mMoves[i].mTargetHp = 0.0f;
        this->mMoves[i].mAttackerHp = 0.0f;
        this->mMoves[i].mHitsLeft = 0;
        this->mMoves[i].mAbsorbLeft = 0;
        std::memset(s->mTargetIds, 0, sizeof(s->mTargetIds));
        std::memset(s->mRolls, 0, sizeof(s->mRolls));
        this->mMoves[i].mFlags[0].flags = 0;
        this->mMoves[i].mFlags[1].flags = 0;
    }
}
// Puts a new move on the stack. An entry without a target gets a copy of the previous one with some flags cleared; an
// entry in use only takes over the targets, the hits and absorption left and, unless flag 0x10 is set, both HP values.
// A bug of the original: index 9 passes the check, and the new entry is then mMoves[10], which is mMoveSnapshot.
void cf::CActorParam::pushMove() {
    u8 idx = this->mMoveIndex;
    if (idx >= 10) return;
    u8 n = (u8)(idx + 1);
    this->mMoveIndex = n;
    if (this->mMoves[n].mTargetId == 0) {
        this->mMoves[n] = this->mMoves[n - 1];
        // One statement for each flag, as each is cleared on its own.
        this->mMoves[this->mMoveIndex].mFlags[1].flags &= ~cf::CActorMove::MOVE_WORKED_OUT;
        this->mMoves[this->mMoveIndex].mFlags[1].flags &= ~cf::CActorMove::MOVE_PRECALCULATED;
        this->mMoves[this->mMoveIndex].mFlags[1].flags &= ~cf::CActorMove::MOVE_ROLLED;
        this->mMoves[this->mMoveIndex].mFlags[0].flags &= 0xC0000000;
    } else {
        this->mMoves[n].mTargetId = this->mMoves[n - 1].mTargetId;
        std::memcpy(this->mMoves[this->mMoveIndex].mTargetIds, this->mMoves[this->mMoveIndex - 1].mTargetIds, 0x40);
        this->mMoves[this->mMoveIndex].mHitsLeft = this->mMoves[this->mMoveIndex - 1].mHitsLeft;
        this->mMoves[this->mMoveIndex].mAbsorbLeft = this->mMoves[this->mMoveIndex - 1].mAbsorbLeft;
        if (!(this->mMoves[this->mMoveIndex].mFlags[1].flags & cf::CActorMove::MOVE_WORKED_OUT)) {
            this->mMoves[this->mMoveIndex].mTargetHp = this->mMoves[this->mMoveIndex - 1].mTargetHp;
            this->mMoves[this->mMoveIndex].mAttackerHp = this->mMoves[this->mMoveIndex - 1].mAttackerHp;
            cf::CActorMove* d = &this->mMoves[this->mMoveIndex];
            // MOVE_SET is kept and then set anyway; leaving it out of the mask changes the code.
            u32 bits = (this->mMoves[this->mMoveIndex - 1].mFlags[1].flags & (0x40000000 | 0x0000F000)) | 0x40000000;
            if (bits & 0x80000000) {
                d->mFlags[0].flags |= bits;
            } else {
                d->mFlags[1].flags |= bits;
            }
        }
    }
}


float cf::CActorParam::getScale() { return this->mScale; }
void cf::CActorParam::setScale(float val) { this->mScale = val; }

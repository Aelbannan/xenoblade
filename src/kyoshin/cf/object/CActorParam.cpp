#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_8025FB10.hpp"  // owner->TestBit()
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"  // CCharVoiceMan::enqueueGaugePairVoice
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"  // CtrlObjectParamWork::getCharEntry (owner)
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
#include "kyoshin/cf/CVision.hpp"  // TU imports formerly reached via the fat CBattleManager/chain headers
#include "kyoshin/cf/chain/CChainActorListImports.hpp"  // TU imports formerly reached via the fat CBattleManager/chain headers
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_8028130C.hpp"  // scenario-log helpers (owning header)
#include "kyoshin/cf/CfMapItemManager.hpp"

int classifyBattleCommand(int);
bool isBattleStatusValid(unsigned int);

#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"


int getArtsTier(int x);




// Rate of a new entry. Defined in front of all functions, so CActorHate::reset() of the header loads it instead of a
// literal.
const float cf::CActorHate::sDefaultRate = 1.0f;

// The functions from here on belong to this file: their constants are in its pool.
CTensionGauge::CTensionGauge() {
    mValue = 0;
    mLevel = 2;
    memset(mThresholds, 0, sizeof(mThresholds));
    mTimer = 0.0f;
    mScale = 1.0f;
}

// advance - tick the gauge timer; each whole second moves the fill one step
// toward the middle of the current stage (stage 3 drains, stage 1 fills,
// stage 2 settles on half its length).
//
// Stage 2 re-evaluates the half-length threshold at each use; the threshold
// byte uses the (f32)(u32) idiom.
void CTensionGauge::advance(f32 delta) {
    f32 next = mTimer + delta / 30.0f;
    mTimer = next;
    if (next < 1.0f) return;
    mTimer = next - 1.0f;
    switch (mLevel) {
    case 3:
        add(-2);
        break;
    case 1:
        add(4);
        break;
    case 2:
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

// The stage is read again in each branch and the threshold is compared as double.
s16 CTensionGauge::add(int delta) {
    if (delta > 0) {
        s16 level = mLevel;
        switch (level) {
        case 1:
        case 2: {
            // Stages 1..2: fill; overshoot carries into the next stage.
            mValue += delta;
            int rem = mValue - (int)(mScale * (f32)(u32)mThresholds[level]);
            if (rem > 0) {
                setLevel(level + 1);
                mValue = 0;
                add(rem);
            }
            break;
        }
        case 3: {
            // Stage 3 clamps at full instead of carrying; the threshold
            // byte is loaded once and used in both range comparisons.
            mValue += delta;
            u8 b = mThresholds[level];
            if (mValue - (int)(mScale * (f32)(u32)b) > 0) {
                mValue = (int)(mScale * (f32)(u32)b);
            }
            break;
        }
        }
    } else {
        s16 level = mLevel;
        switch (level) {
        case 2:
        case 3: {
            // Stages 2..3: drain; going below zero drops a stage.
            mValue += delta;
            if (mValue < 0) {
                int rem = mValue;
                setLevel(level - 1);
                mValue = getStageLength();
                add(rem);
            }
            break;
        }
        case 1: {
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

// Back to stage 2, half full.
void CTensionGauge::resetToMid() {
    mLevel = 2;
    f32 v = mScale * (f32)mThresholds[mLevel];
    mValue = (s16)((s32)v / 2);
}

void CTensionGauge::setThresholds(u8 lv1, u8 lv2, u8 lv3) {
    mThresholds[1] = lv1;
    mThresholds[2] = lv2;
    mThresholds[3] = lv3;
}

// Changes the scale and keeps the filled share. Inlined into resetArtsStatus, the copy here is stripped. Evidence: the
// constant of a signed int to float conversion stands here in the pool, in front of the literals of the CActorParam
// constructor.
void CTensionGauge::setScale(f32 scale) {
    if (mScale != scale) {
        mValue = scale * (mValue / mScale);
        mScale = scale;
    }
}

// Item-status dispatch: ids below 0x3f first open the 0x3f range (and, other
// than ids 6/0x13/0xd, also reset the 0x7c0 range with id 0x40); ids below
// 0x7c0 open the 0x7c0 range. Every id is then loaded.
void cf::CActorState::dispatchItemLoad(u32 id) {
    if (id < 0x3f) {
        mObjectState->clearStateFlags8(0x3f);
        if (id != 6 && id != 0x13 && id != 0xd) {
            mObjectState->clearStateFlags8(0x7c0);
            mObjectState->applyStateFlags(0x40);
        }
    } else if (id < 0x7c0) {
        mObjectState->clearStateFlags8(0x7c0);
    }
    mObjectState->applyStateFlags(id);
}

// Open the 0x7c0 item range on the actor's object state and load `id`.
void cf::CActorState::requestItemLoad(u32 id) {
    // Two early returns: one combined condition changes the code.
    if (id <= 0x3f) return;
    if (id >= 0x7c0) return;
    mObjectState->clearStateFlags8(0x7c0);
    mObjectState->applyStateFlags(id);
}

// Ids below 0x3f compare the flag word's low field, ids below 0x7c0 its middle
// field; 0x800..0x807 name groups of ids and any other id is a bit mask.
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
        case 0x801:
            return testActorStatus(obj, flags, 0x9)
               || testActorStatus(obj, flags, 0xa)
               || testActorStatus(obj, flags, 0xb);
        case 0x802:
            return testActorStatus(obj, flags, 0x3)
               || testActorStatus(obj, flags, 0x4)
               || testActorStatus(obj, flags, 0x8)
               || testActorStatus(obj, flags, 0xe)
               || testActorStatus(obj, flags, 0x5);
        case 0x803:
            return testActorStatus(obj, flags, 0x6)
               || testActorStatus(obj, flags, 0x7)
               || testActorStatus(obj, flags, 0x1c0)
               || testActorStatus(obj, flags, 0x801)
               || testActorStatus(obj, flags, 0x13)
               || testActorStatus(obj, flags, 0x12)
               || testActorStatus(obj, flags, 0x14)
               || testActorStatus(obj, flags, 0x805)
               || testActorStatus(obj, flags, 0x15)
               || testActorStatus(obj, flags, 0x18)
               || testActorStatus(obj, flags, 0x19)
               || testActorStatus(obj, flags, 0x1a)
               || testActorStatus(obj, flags, 0x1b)
               || testActorStatus(obj, flags, 0x10)
               || testActorStatus(obj, flags, 0xd)
               || testActorStatus(obj, flags, 0xf)
               || testActorStatus(obj, flags, 0x1f);
        case 0x806:
            return testActorStatus(obj, flags, 0x10)
               || testActorStatus(obj, flags, 0x11);
        case 0x804:
            return testActorStatus(obj, flags, 0x1)
               || testActorStatus(obj, flags, 0x2);
        case 0x805:
            return testActorStatus(obj, flags, 0x16)
               || testActorStatus(obj, flags, 0x17)
               || testActorStatus(obj, flags, 0xf);
        case 0x807:
            return testActorStatus(obj, flags, 0x80)
               || testActorStatus(obj, flags, 0xc0)
               || testActorStatus(obj, flags, 0x100)
               || testActorStatus(obj, flags, 0x140)
               || testActorStatus(obj, flags, 0x180)
               || testActorStatus(obj, flags, 0x1c0)
               || testActorStatus(obj, flags, 0x200)
               || testActorStatus(obj, flags, 0x240)
               || testActorStatus(obj, flags, 0x280)
               || testActorStatus(obj, flags, 0x2c0)
               || testActorStatus(obj, flags, 0x300);
        }
    }
    return (*flags & id) != 0;
}

// The +0x70 byte records and the +0x74 flag word have their own ctors, so they
// are cleared before the whole-record memset.
cf::CActorStats::CActorStats() {
    std::memset(this, 0, sizeof(*this));

    speedRate = 1.0f;
    critRate = 5;
    unk3A = 5;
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

cf::CActorParam* CActorParam_copyAll(cf::CActorParam* dst, cf::CActorParam* src) {
    const char* arg = src->CObjectParam_getObjectName();
    dst->mObjectParam->CObjectParam_setObjectName(arg);
    dst->mSize = src->mSize;
    dst->mScale = src->mScale;
    dst->mFamily = src->mFamily;
    dst->mIconType = src->mIconType;
    dst->mChestHeight = src->mChestHeight;
    dst->mAttackTimer = src->mAttackTimer;
    dst->mUsedExp = src->mUsedExp;
    dst->mExp = src->mExp;
    dst->mAp = src->mAp;
    dst->mDownGauge = src->mDownGauge;
    dst->mDownGaugeMax = src->mDownGaugeMax;
    dst->mDownTime = src->mDownTime;
    dst->mFaintGauge = src->mFaintGauge;
    dst->mFaintGaugeMax = src->mFaintGaugeMax;
    dst->mFaintTime = src->mFaintTime;
    dst->mDetects = src->mDetects;
    dst->mSearchRange = src->mSearchRange;
    dst->mSearchAngle = src->mSearchAngle;
    dst->mAssist = src->mAssist;
    dst->mTpAtk = src->mTpAtk;
    dst->mTpArts = src->mTpArts;
    dst->mTpAtkDmg = src->mTpAtkDmg;
    dst->mTpArtsDmg = src->mTpArtsDmg;
    dst->mFaintGuard = src->mFaintGuard;
    dst->mDownGuard = src->mDownGuard;
    dst->mElemTolDir = src->mElemTolDir;
    dst->mTableStats = src->mTableStats;
    const cf::CActorStats& block = src->mCurrentStats;
    dst->mCurrentStats = block;
    dst->mHateTable = src->mHateTable;
    dst->mArtsSet = src->mArtsSet;
    dst->mAttackSet = src->mAttackSet;
    dst->mLastTargetId = src->mLastTargetId;
    dst->mSelectedMove = src->mSelectedMove;
    std::memcpy(dst->mMoves, src->mMoves, sizeof(dst->mMoves));
    dst->mMoveSnapshot = src->mMoveSnapshot;
    dst->mMoveIndex = src->mMoveIndex;
    dst->mTension = src->mTension;
    dst->unk336C = src->unk336C;
    dst->mActorFlags = src->mActorFlags;
    // The CBattleState base is copied by its implicit operator=.
    static_cast<cf::CBattleState&>(*dst) = static_cast<const cf::CBattleState&>(*src);
    return dst;
}

const char* cf::CActorParam::CObjectParam_getObjectName() {
    return mObjectParam->CObjectParam_getObjectName();
}
void cf::CActorParam::updateTick(int arg, float frames) {
    float seconds = frames / 30.0f;
    this->mAttackTimer += seconds;
    u32 targetId = this->mObjectParam->CObjectParam_getTargetId();
    if (targetId != this->mLastTargetId) {
        this->mLastTargetId = this->mObjectParam->CObjectParam_getTargetId();
    }
    if (testActorStatus(this, this->mObjectState->getStateData(), 0x802) &&
        !testActorStatus(this, this->mObjectState->getStateData(), 8)) {
        this->mTension.advance(frames);
    }
    this->updateStatusEntries(seconds);
    if (arg != 0) {
        this->mObjectState->setStateBitMask3();
    }
    this->updateStats(0);
    if (testActorStatus(this, this->mObjectState->getStateData(), 1) ||
        testActorStatus(this, this->mObjectState->getStateData(), 2)) {
        return;
    }
    this->updateHateEntries(frames);
    if (this->isDead() == 0) {
        if (this->getDownGaugeMax() != 0 &&
            this->getDownTime() &&
            !this->isStatusActive(0x10) &&
            this->getDownGauge() == this->getDownGaugeMax()) {
            cf::CBattleStateEntry st;
            std::memset(&st, 0, sizeof(st));
            st.mGiverId = 0;
            st.mSourceKey = 0;
            st.mId = 0x10;
            st.mValue = this->getDownGaugeMax();
            st.mTimeLeft = this->getDownTime();
            st.mInterval = 0.0f;
            cf::CBattleManager::getInstance()->runBattleEvent(this->getOwner(), &st, 0);
            if (!this->isStatusActive(0x10)) {
                this->clearDownGauge();
            }
        }
        if (this->getFaintGaugeMax() != 0 &&
            this->getFaintTime() &&
            !this->isStatusActive(0xF)) {
            if (testActorStatus(this, this->mObjectState->getStateData(), 6) ||
                testActorStatus(this, this->mObjectState->getStateData(), 0x12) ||
                testActorStatus(this, this->mObjectState->getStateData(), 0x801)) {
                if (this->getFaintGauge() == this->getFaintGaugeMax()) {
                    cf::CBattleStateEntry st;
                    std::memset(&st, 0, sizeof(st));
                    st.mGiverId = 0;
                    st.mSourceKey = 0;
                    st.mId = 0xF;
                    st.mValue = this->getFaintGaugeMax();
                    st.mTimeLeft = this->getFaintTime();
                    st.mInterval = 0.0f;
                    st.mFlags |= 0x80;
                    cf::CBattleManager::getInstance()->runBattleEvent(this->getOwner(), &st, 0);
                    if (!this->isStatusActive(0x10)) {
                        this->clearFaintGauge();
                    }
                }
            }
        }
    }
    this->updateRecasts(seconds);
}

cf::CfObjectActor* cf::CActorParam::getOwner() { return 0; }

void cf::CActorParam::updateStatusEntries(float dt) {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) return;
    if (cf::CBattleManager::getInstance()->CheckUnk84Flag(0x10)) return;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x10000000)) return;

    bool flag = true;
    if (cf::CBattleManager::getInstance()->mChainState.mState == 0 && !cf::CBattleManager::getInstance()->isChainActive()) {
        flag = false;
    }
    latchAwardOneShot(this);

    cf::CBattleStateEntry* e = static_cast<cf::CBattleState&>(*this).mStatus.entries;
    for (int i = 0; i < 0x68; i++, e++) {
        if (e->mId == 0) continue;
        if (flag && !isBattleStatusValid(e->mId)) continue;

        if (!(e->mFlags & 1)) {
            if (!flag) {
                if (e->mTimeLeft > 0.0f) {
                    if (e->mId != 0x10 ||
                        (!testActorStatus(this, this->mObjectState->getStateData(), 0x16) &&
                         !this->isStatusActive(0xF) && !this->isStatusActive(9))) {
                        e->mTimeLeft -= dt;
                        if (e->mTimeLeft < 0.0f) e->mTimeLeft = 0.0f;
                    }
                }
            }
        }
        if (e->mIntervalLeft > 0.0f) {
            if (e->mId != 0x10 ||
                (!testActorStatus(this, this->mObjectState->getStateData(), 0x16) &&
                 !this->isStatusActive(0xF) && !this->isStatusActive(9))) {
                e->mIntervalLeft -= dt;
            }
        }
        if (e->mIntervalLeft <= 0.0f && e->mInterval > 0.0f) {
            e->mIntervalLeft += e->mInterval;
            switch (e->mId) {
            case 0x35: {
                if (this->isDead()) break;
                if (this->getHp() == this->getMaxHp()) break;
                int a = (int)(0.05f * this->getMaxHp());
                int b = (int)((float)e->mValue2 / 100.0f * this->getMaxHp());
                if (this->isStatusActive(0xE7)) {
                    cf::CBattleStateEntry* d = this->findStatusEntry(0xE7);
                    a += (float)d->mValue / 100.0f * this->getMaxHp();
                }
                a += b;
                int cl = this->countStatusEntries(0x69);
                if (cl < 0) cl = 0;
                else if (cl > 3) cl = 3;
                a -= a * (0.15 * cl);
                if (this->isStatusActive(0x8F)) {
                    cf::CBattleStateEntry* d = this->findStatusEntry(0x8F);
                    a *= d->mValue / 100 + 1;
                } else if (this->isStatusActive(0x8E)) {
                    cf::CBattleStateEntry* d = this->findStatusEntry(0x8E);
                    a *= 1 - d->mValue / 100;
                }
                this->setHp((float)a + this->getHp());
                break;
            }
            case 0x34: {
                if (this->isDead()) break;
                if (this->getHp() == this->getMaxHp()) break;
                int a = e->mValue;
                a += (int)((float)e->mValue2 / 100.0f * this->getMaxHp());
                int cl = this->countStatusEntries(0x69);
                if (cl < 0) cl = 0;
                else if (cl > 3) cl = 3;
                a -= a * (0.15 * cl);
                a *= cf::CBattleManager::getInstance()->calcBattleDamage(0, this->getOwner(), 0);
                if (a > 0) this->addHp((float)a);
                break;
            }
            case 0x65: {
                if (this->isDead()) break;
                float amount = (float)e->mValue;
                if (amount < 1.0f) amount = 1.0f;
                if (this->isStatusActive(1)) amount = 0.0f;
                this->applyDamage(-(int)amount, amount < 0.0f ? cf::DAMAGE_TYPE_RECOVERY : cf::DAMAGE_TYPE_DOT, 0, 0);
                gateAwardDevice(this);
                break;
            }
            case 0x66: case 0x67: case 0x68: case 0x69: {
                if (this->isDead()) break;
                float amount = (float)e->mValue;
                int id = e->mId;
                if (amount < 1.0f) amount = 1.0f;
                switch (id) {
                case 0x66:
                    if (this->isStatusActive(0x86)) {
                        cf::CBattleStateEntry* d = this->findStatusEntry(0x86);
                        amount = amount / 100.0f * (float)(100 - d->mValue);
                    }
                    break;
                case 0x67:
                    if (this->isStatusActive(0x88)) {
                        cf::CBattleStateEntry* d = this->findStatusEntry(0x88);
                        amount = amount / 100.0f * (float)(100 - d->mValue);
                    }
                    break;
                case 0x68:
                    if (this->isStatusActive(0x8A)) {
                        cf::CBattleStateEntry* d = this->findStatusEntry(0x8A);
                        amount = amount / 100.0f * (float)(100 - d->mValue);
                    }
                    break;
                case 0x69:
                    if (this->isStatusActive(0x8C)) {
                        cf::CBattleStateEntry* d = this->findStatusEntry(0x8C);
                        amount = amount / 100.0f * (float)(100 - d->mValue);
                    }
                    break;
                default: break;
                }
                if (amount <= 0.0f) break;
                if (this->isStatusActive(1)) amount = 0.0f;
                if (!this->isStatusActive(0x13)) {
                    int type = classifyBattleCommand(e->mId);
                    if (resistTest(this->getCurrentStats(), 2, type, 200)) {
                        amount *= -1.0f;
                    } else {
                        type = classifyBattleCommand(e->mId);
                        if (resistTest(this->getCurrentStats(), 0, type, 100)) {
                            amount *= 0.5f;
                            if (amount < 1.0f) amount = 1.0f;
                        }
                    }
                }
                this->applyDamage(-(int)amount, amount < 0.0f ? cf::DAMAGE_TYPE_RECOVERY : cf::DAMAGE_TYPE_DOT, 0, 0);
                gateAwardDevice(this);
                if (this->isStatusActive(9)) this->clearStatusId(9);
                break;
            }
            case 0x6A: case 0x6B: case 0x6C: case 0x6D: {
                if (this->isDead()) break;
                int a = e->mValue;
                float rate = 1.0f;
                if (this->isStatusActive(0x8D)) {
                    cf::CBattleStateEntry* d = this->findStatusEntry(0x8D);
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
                int type = classifyBattleCommand(e->mId);
                if (resistTest(this->getCurrentStats(), 2, type, 200)) {
                    a -= a * 2;
                } else {
                    // This rate is clamped and never used.
                    float ratio = this->getCurrentStats()->elemEth / 100.0f;
                    if (ratio < -1.0f) ratio = -1.0f;
                    else if (ratio > 0.9f) ratio = 0.9f;
                    if (!this->isStatusActive(0x13)) {
                        type = classifyBattleCommand(e->mId);
                        if (resistTest(this->getCurrentStats(), 0, type, 100)) {
                            a *= 0.5f;
                            if (a < 1) a = 1;
                        }
                    }
                }
                if (a <= 0) break;
                if (this->isStatusActive(1)) a = 0;
                this->applyDamage(-a, a < 0 ? cf::DAMAGE_TYPE_RECOVERY : cf::DAMAGE_TYPE_SPIKE, 0, 0);
                gateAwardDevice(this);
                CTaskGameEff::bindIndexedEffect(effectClass(classifyBattleCommand(e->mId)),
                    static_cast<cf::CfObjectMove*>(this->getOwner()));
                if (this->isStatusActive(9)) this->clearStatusId(9);
                break;
            }
            case 0x7D: {
                if (this->isDead()) break;
                float amount = (float)e->mValue;
                if (amount < 1.0f) amount = 1.0f;
                if (this->isStatusActive(1)) amount = 0.0f;
                this->applyDamage((float)(-(int)amount), cf::DAMAGE_TYPE_ADD, 0, 0);
                scanAwardDeviceOwners(this);
                if (this->isStatusActive(9)) this->clearStatusId(9);
                break;
            }
            case 0x97: {
                this->addTp((float)e->mValue2 / 10.0f * (float)e->mValue3 + (float)e->mValue / 10.0f);
                break;
            }
            case 0x94: {
                this->addTp((float)(-e->mValue));
                if (this->getTp() <= 0.0f) {
                    e->mFlags &= ~1;
                    this->clearStatusId(e->mValue2);
                }
                break;
            }
            case 0xC6: {
                cf::CfObjectActor* owner = this->getOwner();
                cf::CBattleManager::getInstance()->broadcastBattleDamage(owner, e->mValue, e->mValue2, e->mValue3, 0, 0);
                break;
            }
            case 0xC5: {
                if (!this->getOwner()) break;
                cf::CfObjectActor* actor = getObjectActor(findObjectById(this->getOwner()->CObjectParam_getTargetId()));
                if (actor != NULL && !actor->isDead()) {
                    actor->addHate(this->getOwner(), (float)e->mValue, (float)e->mValue2, (float)e->mValue3);
                }
                break;
            }
            default: break;
            }
        } else {
            switch (e->mId) {
            case 0x11: {
                if (e->mValue == -1) break;
                cf::CfObjectActor* actor = getObjectActor(findObjectById(e->mValue));
                if (actor == NULL || actor->isDead()) {
                    this->clearStatusId(0x11);
                }
                break;
            }
            case 0x112: {
                cf::CfObjectActor* actor = getObjectActor(findObjectById(e->mValue));
                if (actor == NULL || actor->isDead()) {
                    CfEnumListHolder holder;
                    holder.get()->startEnumObjects(0x20, 0x800);
                    if (holder.get()->mObjList.mCount != 0) {
                        u32 idx = rand() % holder.get()->mObjList.mCount;
                        e->mValue = holder.get()->getObjectAt(idx)->mObjectId;
                    }
                }
                break;
            }
            case 0x10: {
                if (!this->getOwner()) break;
                if (this->getOwner()->mTarget[0] == 0) break;
                if (!(this->getOwner()->mTarget[0]->mMoveFlags & 2)) break;
                if (!(this->getOwner()->mKindFlags & cf::CfObject::KIND_PC)) break;
                this->removeStatusEntry(e);
                break;
            }
            case 0x73: case 0x74: case 0x75: case 0x76:
            case 0x77: case 0x78: case 0x79: case 0x7A:
            case 0x7B: case 0x7C: {
                if (this->isStatusActive(0x117)) break;
                if (!this->getOwner()) break;
                if ((this->mActorFlags & 0x40000) && testActorStatus(this, this->mObjectState->getStateData(), 0x16)) break;
                {
                    CfEnumListHolder holder;
                    if (this->getOwner()->mKindFlags & cf::CfObject::KIND_PC) {
                        holder.get()->startEnumObjects(0x4000, 0x800);
                        ml::CVec3* pos = this->getOwner()->getPosVector();
                        holder.get()->filterInRange(pos, 0, (float)e->mValue2);
                    } else {
                        holder.get()->startEnumObjects(0x20, 0x800);
                        ml::CVec3* pos = this->getOwner()->getPosVector();
                        holder.get()->filterInRange(pos, 0, (float)e->mValue2);
                    }
                    cf::CBattleStateEntry st;
                    std::memset(&st, 0, sizeof(st));
                    st.mGiverId = this->getOwner()->mObjectId;
                    st.mSourceKey = 0;
                    switch (e->mId) {
                    case 0x73: case 0x74: case 0x75: case 0x76:
                        st.mId = e->mId - 9;
                        st.mValue = e->mValue;
                        st.mIntervalLeft = 0.1f;
                        if (e->mFlags & 0x10000) {
                            st.mInterval = 2.0f;
                        } else {
                            st.mInterval = 5.0f;
                        }
                        st.mTimeLeft = st.mInterval;
                        break;
                    case 0x78: case 0x79: case 0x7A: case 0x7B:
                        st.mId = e->mId - 0xE;
                        st.mValue = e->mValue;
                        st.mIntervalLeft = 0.1f;
                        if (e->mFlags & 0x10000) {
                            st.mInterval = 2.0f;
                        } else {
                            st.mInterval = 5.0f;
                        }
                        st.mTimeLeft = st.mInterval;
                        break;
                    }
                    if (e->mId == 0x74 || e->mId == 0x79) {
                        s32 sv;
                        if (this->getStatusTable() && this->getStatusTable()->GetSum(0x5B, &sv)) {
                            st.mValue *= 1.0f + sv / 100.0f;
                        }
                    }
                    for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(j));
                        if (this->getOwner() != actor && !actor->isStatusActive(st.mId)) {
                            cf::CBattleManager::getInstance()->runBattleEvent(actor, &st, 0);
                        }
                    }
                }
                break;
            }
            case 0x125: case 0x126: case 0x127: case 0x128: case 0x129: case 0x12A: {
                if (!this->getOwner()) break;
                float range = (float)e->mValue2;
                if (this->isStatusActive(0x109)) range *= 2.5f;
                {
                    CfEnumListHolder holder;
                    if (this->getOwner()->mKindFlags & cf::CfObject::KIND_PC) {
                        holder.get()->startEnumObjects(0x20, 0x800);
                        ml::CVec3* pos = this->getOwner()->getPosVector();
                        holder.get()->filterInRange(pos, 0, range);
                    } else {
                        holder.get()->startEnumObjects(0x4000, 0x800);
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
                    case 0x125: st.mId = 0x5A; slotId = 6; st.mValue = e->mValue; break;
                    case 0x126: st.mId = 0x58; slotId = 4; st.mValue = e->mValue; break;
                    case 0x127: st.mId = 0x45; slotId = 7; st.mValue = e->mValue; break;
                    case 0x128: st.mId = 0x59; slotId = 8; st.mValue = e->mValue; break;
                    case 0x129: st.mId = 0x44; slotId = 9; st.mValue = e->mValue; break;
                    case 0x12A: st.mId = 0x34; slotId = 5; st.mValue = e->mValue; st.mInterval = 4.0f; st.mTimeLeft = 4.0f; break;
                    default: break;
                    }
                    st.mSourceKey = ((u32)e->mId << 16) | st.mId;
                    for (u32 j = 0; j < holder.get()->mObjList.mCount; j++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(j));
                        found = actor->matchStatusEntry(st.mId, st.mGiverId, st.mSourceKey, 0);
                        if (found != NULL) {
                            int amount = st.mValue * CPcEffect07::countWaitingOf(slotId);
                            found->mTimeLeft = st.mTimeLeft;
                            if (amount != found->mValue) {
                                found->mValue = amount;
                                if (amount == 0) this->removeStatusEntry(found);
                                releaseVisionSlot(actor, 0);
                            }
                        } else if (CPcEffect07::countWaitingOf(slotId)) {
                            cf::CBattleManager::getInstance()->runBattleEvent(actor, &st, 0);
                        }
                    }
                }
                break;
            }
            default: break;
            }
        }
        if (!(e->mFlags & 1) && e->mTimeLeft <= 0.0f) {
            this->removeStatusAt(i);
        }
    }
}




void cf::CActorParam::applyDamage(
    float value, DamageType, int, int) {
    this->addHp(value);
}

// Inlined below, the copy here is stripped. Evidence: 0.5 and -0.5 stand in the pool between the last literal of
// updateStatusEntries and the 0.7f of resetArtsStatus.
int roundToInt(float x) {
    return (int)(x + (x > 0.0f ? 0.5 : -0.5));
}

void cf::CActorParam::updateStats(cf::CtrlObjectParamEntry* arts) {
    bool hasOwner = false;
    if (arts != NULL && findPcByDataId(arts->mCharaId)) hasOwner = true;
    if (getOwner()) hasOwner = true;
    if (getStatusTable() != NULL) {
        CfEnumListHolder holder;
        holder.get()->startEnumObjects(32, 1);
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
    float hp = this->mCurrentStats.hp;
    float hpMax = this->mCurrentStats.maxHp;
    float gauge08 = this->mCurrentStats.field_08;
    float gauge0C = this->mCurrentStats.tp;
    float tensionScale = 1.0f;
    this->mCurrentStats = this->mTableStats;
    this->addEquipStats(arts);
    if (getStatusTable() != NULL) {
        float hpRate = hp / hpMax;
        float inBattle = 0.0f;
        int slot = cf::CfGameManager::getTimeOfDay();
        bool lowHp = hpRate <= 0.5f;
        u32 state = *mObjectState->getStateData();
        if (testActorStatus(this, &state, 0x803)) inBattle = 1.0f;
        if (getStatusTable()->TestBit(37)) {
            int sum = getStatusTable()->SumValues(37);
            if (sum != 0) this->mRateBonus1.hp += (s16)sum;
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
            if (sum != 0) this->mCurrentStats.critRate += (s16)sum;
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
                this->mCurrentStats.dmgLow *= 1.0f + sum / 100.0f;
                this->mCurrentStats.dmgHi *= 1.0f + sum / 100.0f;
                if (this->mCurrentStats.dmgLow > this->mCurrentStats.dmgHi) this->mCurrentStats.dmgLow = this->mCurrentStats.dmgHi;
            }
        }
    }

    this->mTotalStats = this->mCurrentStats;
    this->mTotalStats.add(this->mAddedStats);
    this->mRateBonusSum.str = this->mRateBonus1.str;
    this->mRateBonusSum.agi = this->mRateBonus1.agi;
    this->mRateBonusSum.eth = this->mRateBonus1.eth;
    this->mRateBonusSum.armPhy = this->mRateBonus1.armPhy;
    this->mRateBonusSum.armEth = this->mRateBonus1.armEth;
    this->mRateBonusSum.hp = this->mRateBonus1.hp;
    this->mTotalStats.keepMinimum(this->mTableStats);
    this->mTotalStats.critRate += (s16)this->mTotalStats.getAttLev();

    if (getStatusTable() != NULL && getStatusTable()->TestBit(48)) {
        int sum = getStatusTable()->SumValues(48);
        if (sum != 0 && this->getGemTable()->isEmpty()) {
            this->mRateBonus1.str += (s16)sum;
            this->mRateBonus1.eth += (s16)sum;
            this->mRateBonus1.agi += (s16)sum;
            this->mRateBonus1.hp += (s16)sum;
        }
    }

    cf::CBattleStateEntry* entry = this->mStatus.entries;
    for (int i = 0; i < 104; i++, entry++) {
        switch (entry->mId) {
        case 7:
            this->mCurrentStats.field_58 = entry->mValue;
            break;
        case 96:
            this->mCurrentStats.doubleAttack += (u8)entry->mValue;
            break;
        case 97:
            this->mCurrentStats.counter += (u8)entry->mValue;
            break;
        case 98:
            this->mCurrentStats.critRate += (s16)entry->mValue;
            this->mCurrentStats.unk3A += (s16)entry->mValue;
            break;
        case 4:
            this->mRateBonus1.attackSpeed -= (s16)entry->mValue;
            break;
        case 2:
            this->mRateBonus1.attackSpeed += (s16)entry->mValue;
            break;
        case 5:
            this->mRateBonus1.moveSpeed -= (s16)entry->mValue;
            break;
        case 3:
            this->mRateBonus1.moveSpeed += (s16)entry->mValue;
            break;
        case 60:
            this->mCurrentStats.elemPhx -= (s16)entry->mValue;
            break;
        case 68:
            this->mCurrentStats.elemPhx += (s16)entry->mValue;
            break;
        case 61:
            this->mCurrentStats.elemEth -= (s16)entry->mValue;
            break;
        case 69:
            this->mCurrentStats.elemEth += (s16)entry->mValue;
            break;
        case 82:
            this->mRateBonus1.str -= (s16)entry->mValue;
            this->mAddedStats.str -= entry->mValue2;
            break;
        case 88:
            this->mRateBonus1.str += (s16)entry->mValue;
            this->mAddedStats.str += entry->mValue2;
            break;
        case 83:
            this->mRateBonus1.agi -= (s16)entry->mValue;
            this->mAddedStats.agi -= entry->mValue2;
            break;
        case 89:
            this->mRateBonus1.agi += (s16)entry->mValue;
            this->mAddedStats.agi += entry->mValue2;
            break;
        case 84:
            this->mRateBonus1.eth -= (s16)entry->mValue;
            this->mAddedStats.eth -= entry->mValue2;
            break;
        case 90:
            this->mRateBonus1.eth += (s16)entry->mValue;
            this->mAddedStats.eth += entry->mValue2;
            break;
        case 85:
            this->mRateBonus1.armPhy -= (s16)entry->mValue;
            this->mAddedStats.armPhy -= entry->mValue2;
            break;
        case 91:
            this->mRateBonus1.armPhy += (s16)entry->mValue;
            this->mAddedStats.armPhy += entry->mValue2;
            break;
        case 86:
            this->mRateBonus1.armEth -= (s16)entry->mValue;
            this->mAddedStats.armEth -= entry->mValue2;
            break;
        case 92:
            this->mRateBonus1.armEth += (s16)entry->mValue;
            this->mAddedStats.armEth += entry->mValue2;
            break;
        case 87:
            this->mRateBonus1.hp -= (s16)entry->mValue;
            break;
        case 95:
            this->mRateBonus1.hp += (s16)entry->mValue;
            break;
        case 93:
            this->mAddedStats.evasion += (s16)entry->mValue;
            break;
        case 94:
            this->mAddedStats.field_34 += (s16)entry->mValue;
            break;
        case 273:
            this->mAddedStats.level += entry->mValue;
            this->mAddedStats.str += entry->mValue2;
            this->mAddedStats.agi += entry->mValue3;
            this->mAddedStats.eth += entry->mMaxValue;
            break;
        }
    }

    this->mCurrentStats.add(this->mAddedStats);
    this->mCurrentStats.str = this->mCurrentStats.str * ((this->mRateBonus1.str + 100) / 100.0f) + 0.001f;
    this->mCurrentStats.agi = this->mCurrentStats.agi * ((this->mRateBonus1.agi + 100) / 100.0f) + 0.001f;
    this->mCurrentStats.eth = this->mCurrentStats.eth * ((this->mRateBonus1.eth + 100) / 100.0f) + 0.001f;
    this->mCurrentStats.armPhy = this->mCurrentStats.armPhy * ((this->mRateBonus1.armPhy + 100) / 100.0f) + 0.001f;
    this->mCurrentStats.armEth = this->mCurrentStats.armEth * ((this->mRateBonus1.armEth + 100) / 100.0f) + 0.001f;
    this->mCurrentStats.maxHp = this->mCurrentStats.maxHp * ((this->mRateBonus1.hp + 100) / 100.0f) + 0.001f;
    this->mCurrentStats.keepMinimum(this->mTableStats);

    if (this->mRateBonus1.moveSpeed < -50) this->mRateBonus1.moveSpeed = -50;
    else if (this->mRateBonus1.moveSpeed > 100) this->mRateBonus1.moveSpeed = 100;
    this->mRateBonus1.moveSpeed += this->mMoveSpeedAdd;
    this->mCurrentStats.speedRate *= (this->mRateBonus1.moveSpeed + 100) / 100.0f;

    if (this->mRateBonus1.attackSpeed < -50) this->mRateBonus1.attackSpeed = -50;
    else if (this->mRateBonus1.attackSpeed > 100) this->mRateBonus1.attackSpeed = 100;
    if (this->mRateBonus1.attackSpeed > 0) {
        this->mCurrentStats.delay /= (this->mRateBonus1.attackSpeed + 100) / 100.0f;
    } else {
        this->mCurrentStats.delay *= (100 - this->mRateBonus1.attackSpeed) / 100.0f;
    }

    if (getOwner() != NULL && (getOwner()->mKindFlags & cf::CfObject::KIND_PC)) {
        float limit = 40.0f / *getOwner()->getRunSpeed();
        if (this->mCurrentStats.speedRate < 0.0f) this->mCurrentStats.speedRate = 0.0f;
        else if (this->mCurrentStats.speedRate > limit) this->mCurrentStats.speedRate = limit;
    }

    this->mCurrentStats.atkPhy = this->mCurrentStats.str;
    this->mCurrentStats.atkEth = this->mCurrentStats.eth;
    UnkVirtualFunc173();
    this->mCurrentStats.critRate += (s16)this->mCurrentStats.getAttLev();

    if (getOwner() != NULL && (getOwner()->mKindFlags & cf::CfObject::KIND_PC)) {
        if (this->mCurrentStats.maxHp < 0.0f) this->mCurrentStats.maxHp = 0.0f;
        else if (this->mCurrentStats.maxHp > 9999.0f) this->mCurrentStats.maxHp = 9999.0f;
    }
    this->mCurrentStats.maxHp = roundToInt(this->mCurrentStats.maxHp);
    if (hp > this->mCurrentStats.maxHp) hp = this->mCurrentStats.maxHp;
    if (gauge08 > this->mCurrentStats.field_14) gauge08 = this->mCurrentStats.field_14;
    if (gauge0C > this->mCurrentStats.maxTp) gauge0C = this->mCurrentStats.maxTp;
    this->mCurrentStats.hp = hp;
    this->mCurrentStats.field_08 = gauge08;
    this->mCurrentStats.tp = gauge0C;

    if (this->isStatusActive(100)) {
        this->mCurrentStats.dmgHi *= 1.0f + this->findStatusEntry(100)->mValue / 100.0f;
    }
    if (this->isStatusActive(99)) {
        this->mCurrentStats.dmgLow *= 1.0f + this->findStatusEntry(99)->mValue / 100.0f;
        if (this->mCurrentStats.dmgLow > this->mCurrentStats.dmgHi) this->mCurrentStats.dmgLow = this->mCurrentStats.dmgHi;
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

    if (getOwner() != NULL && (getOwner()->mKindFlags & cf::CfObject::KIND_PC)) {
        cf::CtrlObjectParamEntry* entry = CtrlObjectParamWork::getCharEntry(getOwner()->mDataIndex);
        if (entry != NULL) {
            // Mirror the result into the character record's own param.
            *entry->mParam.getCurrentStats() = this->mCurrentStats;
            entry->mParam.mTotalStats = this->mTotalStats;
            entry->mParam.mRateBonusSum = this->mRateBonusSum;
            entry->mParam.mRateBonus1 = this->mRateBonus1;
            entry->mParam.mRateBonus2 = this->mRateBonus2;
        }
    }
    this->mMoveSpeedAdd = 0.0f;
}
// Adds the values of the six worn pieces to the current values. Without an entry it takes that of the character itself.
void cf::CActorParam::addEquipStats(cf::CtrlObjectParamEntry* arg) {
    if (arg == NULL) {
        if (this->getOwner() == NULL) return;
        if (!(this->getOwner()->mKindFlags & cf::CfObject::KIND_PC)) return;
        arg = CtrlObjectParamWork::getCharEntry(this->getOwner()->mDataIndex);
    }
    this->mEquipEvasion = 0;
    bool unarmored = true;
    for (int i = 0; i <= 5; i++) {
        cf::CtrlObjectParamArtsBlock* row = arg->equip.getStats(i);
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
        this->mActorFlags &= ~0xC000;
        if (row->flag & 1) this->mActorFlags |= 0x4000;
        if (row->flag & 2) this->mActorFlags |= 0x8000;
        if (this->getStatusTable() != NULL && i != 5) {
            s32 sum;
            if (row->armType == 3) {
                if (this->getStatusTable()->GetSum(0xD, &sum)) {
                    this->mCurrentStats.armPhy += (u16)row->armPhy * (sum / 100.0f);
                    this->mCurrentStats.armEth += (u16)row->armEth * (sum / 100.0f);
                }
                if (this->getStatusTable()->GetSum(0x24, &sum)) {
                    this->mCurrentStats.armEth += (s16)sum;
                }
            } else if (row->armType == 2) {
                if (this->getStatusTable()->GetSum(0xC, &sum)) {
                    this->mCurrentStats.armPhy += (u16)row->armPhy * (sum / 100.0f);
                    this->mCurrentStats.armEth += (u16)row->armEth * (sum / 100.0f);
                }
            } else if (row->armType == 1) {
                if (this->getStatusTable()->GetSum(0xB, &sum)) {
                    this->mCurrentStats.armPhy += (u16)row->armPhy * (sum / 100.0f);
                    this->mCurrentStats.armEth += (u16)row->armEth * (sum / 100.0f);
                }
            }
            if (row->armType != 0) unarmored = false;
        }
    }
    this->mActorFlags &= ~0x00200000;
    if (this->getStatusTable() != NULL) {
        s32 sum;
        if (unarmored) {
            if (this->getStatusTable()->GetSum(0x1A, &sum)) {
                this->mCurrentStats.evasion += (s16)sum;
            }
            if (this->getStatusTable()->GetSum(0x99, &sum)) {
                this->mRateBonus1.agi += (s16)sum;
            }
            this->mActorFlags |= 0x00200000;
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
    cf::CtrlObjectParamArtsBlock* weapon = arg->equip.getStats(5);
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
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) return;
    for (int i = 0; i < 8; i++) {
        cf::CActorHate* e = &this->mHateTable.mEntries[i];
        if (e->mActorId == 0) continue;
        cf::CfObjectActor* actor = getObjectActor(findObjectById((int)e->mActorId));
        if (actor == NULL || actor->isDead() != 0 ||
            ((cf::CActorParam*)actor)->isStatusActive(0xF8) != 0) {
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
        float v2 = e->mTimed2;
        if (v2 > 0.0f) {
            float nv2 = v2 - dt * e->mLoss2;
            e->mTimed2 = nv2;
            if (nv2 < 1.0f) {
                e->mTimed2 = 1.0f;
            } else if (e->mTimed2 > 30000.0f) {
                e->mTimed2 = 30000.0f;
            }
        }
    }
}
// Lets the cast and recast times of all arts run down. Statuses 0x2A to 0x2D change the two speeds by up to 50 and 100
// percent, the status table changes them further. The times stand still during a chain attack.
void cf::CActorParam::updateRecasts(float f1) {
    if (cf::CBattleManager::getInstance()->isChainActive()) return;
    int sum4 = 0;
    int sum5 = 0;
    for (int i = 0; i < 0x68; i++) {
        cf::CBattleStateEntry& e = mStatus.entries[i];
        switch (e.mId) {
        case 0x2A: sum4 += e.mValue; break;
        case 0x2C: sum4 -= e.mValue; break;
        case 0x2B: sum5 += e.mValue; break;
        case 0x2D: sum5 -= e.mValue; break;
        }
    }
    if (sum4 < -0x32) sum4 = -0x32;
    else if (sum4 > 0x32) sum4 = 0x32;
    if (sum5 < -0x64) sum5 = -0x64;
    else if (sum5 > 0x64) sum5 = 0x64;
    float rateA = f1 / ((float)(sum4 + 100) / 100.0f);
    float rateB = f1 / ((float)(sum5 + 100) / 100.0f);
    float rateA2 = rateA;
    float rateB2 = rateB;
    if (this->getStatusTable() != NULL) {
        s32 sv;
        if (this->getStatusTable()->GetSum(0x5C, &sv)) {
            rateA /= (float)(100 - sv) / 100.0f;
        }
        rateA2 = rateA;
        if (this->getStatusTable()->GetSum(0x5D, &sv)) {
            rateA2 = rateA / ((float)(100 - sv) / 100.0f);
        }
        if (this->getStatusTable()->GetSum(0x9D, &sv)) {
            rateB2 = rateB / ((float)(100 - sv) / 100.0f);
        }
        if (this->getStatusTable()->GetSum(0x5E, &sv) &&
            (int)cf::CfGameManager::getTimeOfDay() != 4) {
            rateB /= (float)(100 - sv) / 100.0f;
            f1 /= (float)(100 - sv) / 100.0f;
        }
        if (this->getStatusTable()->GetSum(0x5F, &sv) &&
            (int)cf::CfGameManager::getTimeOfDay() == 4) {
            rateB /= (float)(100 - sv) / 100.0f;
            f1 /= (float)(100 - sv) / 100.0f;
        }
    }
    float minVal = 0.0f;
    for (int artsRow = 0; artsRow < 3; artsRow++) {
        for (int artsCol = 0; artsCol < 8; artsCol++) {
            cf::CArtsSet* arts = this->getArtsSet();
            if (!arts->getArtsSlotRC(artsRow, artsCol)) continue;
            cf::CArtsSet* arts2 = this->getArtsSet();
            cf::CAttackParam* p = arts2->getArtsParamRC2(artsRow, artsCol);
            if (!testActorStatus(this, this->mObjectState->getStateData(), 0x805)) {
                if (!testActorStatus(this, this->mObjectState->getStateData(), 0x18) &&
                    !this->isStatusActive(0xF)) {
                    switch (p->mStType) {
                    case 0xD5: case 0x11E: case 0x107: case 0xFA:
                        if (p->mCastLeft > minVal) {
                            p->mCastLeft -= rateA2;
                            if (p->mCastLeft < minVal) p->mCastLeft = minVal;
                        }
                        break;
                    default:
                        if (p->mCastLeft > minVal) {
                            p->mCastLeft -= rateA;
                            if (p->mCastLeft < minVal) p->mCastLeft = minVal;
                        }
                        break;
                    }
                }
            }
            if (!this->isStatusActive(0xF) && !this->isStatusActive(0xC) &&
                !this->isStatusActive(0xF6)) {
                switch (p->mStType) {
                case 0xD5: case 0x11E: case 0x107: case 0xFA:
                    if (p->mRecastLeft > minVal) {
                        p->mRecastLeft -= rateB2;
                        if (p->mRecastLeft < minVal) p->mRecastLeft = minVal;
                    }
                    break;
                case 0xEF:
                    if (p->mRecastLeft > minVal) {
                        p->mRecastLeft -= f1;
                        if (p->mRecastLeft < minVal) p->mRecastLeft = minVal;
                    }
                    break;
                default:
                    if (p->mRecastLeft > minVal) {
                        p->mRecastLeft -= rateB;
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
    if (arts == NULL) return;
    if (!move->testFlag(1)) return;
    int kind = arts->mDmgTime;
    if (kind != 1) {
        if (this->getMoveIndex()) return;
    }
    float rate = 1.0f, bonus = 0.0f;
    if (this->isStatusActive(0x98) != 0) {
        rate = 1.0f + (float)this->findStatusEntry(0x98)->mValue / 100.0f;
        bonus += (float)this->findStatusEntry(0x98)->mValue2;
    }
    if (arts->mFlags & 0x40000000) {
        if ((this->getOwner()->mKindFlags & cf::CfObject::KIND_PC) && this->getOwner()->mDataIndex == 5) {
            if (this->isStatusActive(0xC9) != 0) {
                rate *= (1.0f - (float)this->findStatusEntry(0xC9)->mValue / 100.0f);
            }
        }
        if (!(arts->mFlags & 0x4000)) {
            this->addTp((float)this->mTpArts * rate + bonus);
        }
        if (arts->mFlags & 0x20) {
            this->addTp((float)arts->getArtsLevel());
        }
    } else {
        this->addTp((float)this->mTpAtk * rate + bonus);
        if (this->isStatusActive(0xC8) != 0) {
            CBattleStateEntry* entry = this->findStatusEntry(0xC8);
            this->addTp((float)entry->mValue);
        }
    }
}
// Effect 0x45 of the status table: a hit with flag 0x100 gives back a percentage of the full HP.
void cf::CActorParam::applyStatusHeal(const CActorMove* move) {
    if (this->getStatusTable() == NULL) return;
    if (this->isDead() != 0) return;
    if (!move->testFlag(0x100)) return;
    s32 val;
    if (this->getStatusTable()->GetSum(0x45, &val) == 0) return;
    float a = cf::CBattleManager::getInstance()->calcBattleDamage(this->getOwner(), this->getOwner(), NULL);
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
    if (flags & 0x40000000) {
        if (!(flags & 0x4000)) {
            this->addTp((float)this->mTpArtsDmg);
        }
    } else {
        this->addTp((float)this->mTpAtkDmg);
    }

    if (this->isStatusActive(0x121)) {
        cf::CBattleStateEntry* e = this->findStatusEntry(0x121);
        this->addTp((float)e->mValue);
    }

    if (this->isStatusActive(0x6)) {
        if (rand() % 100 < 0x19) {
            cf::CBattleStateEntry* e = this->findStatusEntry(0x6);
            if (e->mMoveSerial != move->mSerial) {
                this->clearStatusId(0x6);
            }
        }
    }

    if (this->isStatusActive(0x9)) {
        cf::CBattleStateEntry* e = this->findStatusEntry(0x9);
        if (e->mMoveSerial != move->mSerial) {
            this->clearStatusId(0x9);
        }
    }

    if (this->isStatusActive(0xf8)) {
        if (this->isDead() == 0) {
            cf::CBattleStateEntry* e = this->findStatusEntry(0xf8);
            if (e->mMoveSerial != move->mSerial) {
                this->clearStatusId(0xf8);
            }
        }
    }

    if (this->isStatusActive(0x36)) {
        cf::CBattleStateEntry* e = this->findStatusEntry(0x36);
        if (e != NULL) {
            if (this->isDead() == 0) {
                if (this->getHp() != this->getMaxHp()) {
                    int v = e->mValue;
                    v *= cf::CBattleManager::getInstance()->calcBattleDamage(0, this->getOwner(), 0);
                    cf::CBattleManager::getInstance()->broadcastBattleDamage(this->getOwner(), (int)(1.5f * v), 0, 0, 1, this->getOwner()->mObjectId);
                    this->addHp(v);
                    if (e->mValue2 > 0) {
                        e->mValue2--;
                        if (e->mValue2 == 0) {
                            this->clearStatusId(0x36);
                        }
                    }
                }
            }
        }
    }

    if (this->isStatusActive(0x37)) {
        u32 dmgBonus = 0;
        if (this->isStatusActive(0xa1)) {
            cf::CBattleStateEntry* ea = this->findStatusEntry(0xa1);
            dmgBonus = ea->mValue;
        }
        cf::CBattleStateEntry* e37 = this->findStatusEntry(0x37);
        if (e37 != NULL) {
            if (this->isDead() == 0) {
                if (this->getHp() != this->getMaxHp()) {
                    u32 unk8 = e37->mSource;
                    int unk1A = e37->mRate;
                    if (unk8 == 0x2000) {
                        unk1A += dmgBonus;
                    }
                    if ((int)move->mRolls[9] % 100 < unk1A) {
                        int v = e37->mValue;
                        v *= cf::CBattleManager::getInstance()->calcBattleDamage(0, this->getOwner(), 0);
                        this->addHp(v);
                    }
                }
            }
        }
    }

    if (this->isStatusActive(0x11e)) {
        cf::CBattleStateEntry* e = this->findStatusEntry(0x11e);
        if (e != NULL) {
            if (this->isDead() == 0) {
                if (this->getHp() != this->getMaxHp()) {
                    int v = (int)((float)e->mValue2 * this->getMaxHp() / 100.0f);
                    v *= cf::CBattleManager::getInstance()->calcBattleDamage(0, this->getOwner(), 0);
                    cf::CBattleManager::getInstance()->broadcastBattleDamage(this->getOwner(), (int)(1.5f * v), 0, 0, 1, this->getOwner()->mObjectId);
                    this->addHp(v);
                    if (e->mValue > 0) {
                        e->mValue--;
                        if (e->mValue == 0) {
                            this->clearStatusId(0x11e);
                        }
                    }
                }
            }
        }
    }

    if (this->getStatusTable() != NULL) {
        if (this->getOwner()->mKindFlags & cf::CfObject::KIND_PC) {
            if (this->isDead() == 0) {
                s32 v;
                if (this->getStatusTable()->GetSum(0x37, &v)) {
                    this->addTension(v);
                }
                if (this->getStatusTable()->GetSum(0x38, &v)) {
                    this->addTp((float)v);
                }
                s32 v2;
                if (this->getStatusTable()->GetSumMax(0x46, &v, &v2)) {
                    if (ml::math::mtRand(100) < v2) {
                        if (this->getHpRatio() < 0.3f) {
                            CfEnumListHolder holder;
                            holder.get()->startEnumObjects(0x20, 0x800);
                            for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                                cf::CfObjectActor* actor =getObjectActor(holder.get()->getObjectAt(i));
                                if (actor->mDataIndex == 1) {
                                    int heal = (int)((float)v *
                                                   (this->getMaxHp() / 100.0f));
                                    heal *= cf::CBattleManager::getInstance()->calcBattleDamage(0, this->getOwner(), 0);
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
    case 0x10: {
        int v = getDownGaugeMax();
        addDownGauge(v);
        break;
    }
    case 0xF: {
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
    if (cf::CBattleManager::getInstance() != NULL) {
        cf::CBattleManager::getInstance();
    }
    if (isBattleEventKind3(entry->mId) != 0) {
        if (this->isStatusActive(0x90) != 0) {
            cf::CBattleStateEntry* r = this->matchStatusEntry(0x34,
                getOwner()->mObjectId, 0x90, 0);
            if (r != NULL) {
                removeStatusEntry(r);
            }
        }
    }
    switch ((int)entry->mId) {
    case 0x10:
        clearDownGauge();
        break;
    case 0xF:
        clearFaintGauge();
        break;
    case 0x11:
        if (entry->mValue != 0) {
            if (entry->mValue2 == 0) {
                cf::CActorParam* actor = static_cast<cf::CActorParam*>(getObjectActor(findObjectById((int)entry->mValue)));
                if (actor != NULL) {
                    actor->clearStatusId(0x11);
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
    this->mActorFlags &= ~0x02000000;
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
            cf::CBattleStateEntry* e2 = this->getDebuffEntry(i);
            if (!(e2->mSource & 0x7000) || this->getDebuffEntry(i)->mTimeLeft) {
                this->removeStatusEntry(this->getDebuffEntry(i));
            }
        }
    }
    for (int i = 0; i < 0x20; i++) {
        cf::CBattleStateEntry* e = this->getBuffEntry(i);
        if (e->mId != 0) {
            cf::CBattleStateEntry* e2 = this->getBuffEntry(i);
            if (!(e2->mSource & 0x7000) || this->getBuffEntry(i)->mTimeLeft) {
                this->removeStatusEntry(this->getBuffEntry(i));
            }
        }
    }
    for (int i = 0; i < 0x20; i++) {
        cf::CBattleStateEntry* e = this->getOtherEntry(i);
        if (e->mId != 0) {
            cf::CBattleStateEntry* e2 = this->getOtherEntry(i);
            if (!(e2->mSource & 0x7000) || this->getOtherEntry(i)->mTimeLeft) {
                this->removeStatusEntry(this->getOtherEntry(i));
            }
        }
    }
    if (this->getOwner() != NULL) {
        cf::CfObjectActor* o1 = this->getOwner();
        if (o1->mKindFlags & cf::CfObject::KIND_PC) {
            cf::CfObjectActor* o2 = this->getOwner();
            if (o2->mDataIndex == 5) {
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
    cf::CBattleStateEntry* e = this->findStatusEntry(0x10);
    if (e != NULL) {
        e->mTimeLeft = 0.0f;
    }
}
// Lets the faint status run out.
void cf::CActorParam::endFaint() {
    cf::CBattleStateEntry* e = this->findStatusEntry(0xF);
    if (e != NULL) {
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
        || (testActorStatus(this, this->mObjectState->getStateData(), 0x1C))
        || (testActorStatus(this, this->mObjectState->getStateData(), 0x1E))) {
        return true;
    }
    return false;
}
// Adds to the hate for an actor: fixed part and the two timed parts, each clamped to [1, 30000]. An actor that is not
// in the table gets a free entry, if there is one.
void cf::CActorParam::addHate(cf::CfObjectActor* arg, float f1, float f2, float f3) {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000)) return;
    if (arg == NULL) return;
    u32 actorId = arg->mObjectId;
    int firstFree = -1;
    if (this->isStatusActive(0xF)) return;
    if (arg->isStatusActive(0xC7)) return;
    if (arg->isStatusActive(0x101)) {
        if (f1) f1 = 1.0f;
        if (f2) f2 = 1.0f;
        if (f3) f3 = 1.0f;
    }
    for (int i = 0; i < 8; i++) {
        cf::CActorHate* e = &this->mHateTable.mEntries[i];
        if (firstFree == -1 && e->mActorId == 0) {
            firstFree = i;
        }
        if (e->mActorId == actorId) {
            e->mFixed = e->mFixed + f1;
            if (e->mFixed < 1.0f) {
                e->mFixed = 1.0f;
            } else if (e->mFixed > 30000.0f) {
                e->mFixed = 30000.0f;
            }
            if (f2) {
                e->mTimed1 = e->mTimed1 + f2;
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
            if (f3) {
                e->mTimed2 = e->mTimed2 + f3;
                e->mLoss2 = (f3 / 30.0f) / 30.0f;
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
    e->mTimed1 = f2;
    e->mTimed2 = f3;
    e->mFixed = f1;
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
    return NULL;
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
void cf::CActorParam::addTension(int arg) {
    if (arg < 0) {
        cf::CActorParam* obj = static_cast<cf::CActorParam*>(this->getOwner());
        if (obj != NULL) {
            cf::CActorParam* obj2 = (cf::CActorParam*)this->getOwner();
            if (obj2->isStatusActive(0xBF) != 0) {
                return;
            }
        }
    }
    s16 orig = mTension.mLevel;
    mTension.add(arg);
    if (mTension.mLevel <= 0) {
        if (this->getStatusTable() != NULL) {
            cf::CfObjectActor* obj = this->getOwner();
            if (obj->mKindFlags & cf::CfObject::KIND_PC) {
                if (this->getStatusTable()->TestBit(0x73) != 0) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(0x20, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                        if (actor->mDataIndex == 1) {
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
    if (obj != NULL) {
        CCharVoiceMan::enqueueGaugeClampVoice(obj, clamped, orig);
    }
}
// Status 0xBF keeps the value from falling.
void cf::CActorParam::setTensionValue(int val) {
    if (val < (s16)this->mTension.mValue) {
        cf::CActorParam* obj = static_cast<cf::CActorParam*>(this->getOwner());
        if (obj != NULL) {
            cf::CActorParam* obj2 = (cf::CActorParam*)this->getOwner();
            if (obj2->isStatusActive(0xBF) != 0) {
                return;
            }
        }
    }
    this->mTension.mValue = (s16)val;
}
s16 cf::CActorParam::getTensionValue() { return (s16)this->mTension.mValue; }
void cf::CActorParam::setTensionLevel(int arg) {
    s16 orig = this->mTension.mLevel;
    if (arg < orig) {
        cf::CActorParam* obj = static_cast<cf::CActorParam*>(this->getOwner());
        if (obj != NULL) {
            cf::CActorParam* obj2 = (cf::CActorParam*)this->getOwner();
            if (obj2->isStatusActive(0xBF) != 0) {
                return;
            }
        }
    }
    if (arg <= 0) {
        if (this->getStatusTable() != NULL) {
            cf::CfObjectActor* obj = this->getOwner();
            if (obj->mKindFlags & cf::CfObject::KIND_PC) {
                if (this->getStatusTable()->TestBit(0x73) != 0) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(0x20, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                        if (actor->mDataIndex == 1) {
                            return;
                        }
                    }
                }
            }
        }
    }
    s16 s = (s16)arg;
    this->mTension.mLevel = (u16)arg;
    if (s < 0) {
        this->mTension.mLevel = 0;
    } else if (s > 4) {
        this->mTension.mLevel = 4;
    }
    tickAwardCounter2C(arg);
    this->mTension.mValue = 0;
    s16 clamped = this->mTension.mLevel;
    cf::CfObjectActor* obj = this->getOwner();
    if (obj != NULL) {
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
    if (obj != NULL) {
        CCharVoiceMan::enqueueGaugeClampVoice(obj, clamped, orig);
    }
}
// Takes stages away; the value of the new stage starts at its threshold. Not with status 0xBF. With effect 0x73 a
// character stays at stage 1 while character 1 is there.
void cf::CActorParam::subTensionLevel(int arg) {
    s16 clamped;
    cf::CActorParam* obj = static_cast<cf::CActorParam*>(this->getOwner());
    if (obj != NULL) {
        cf::CActorParam* obj2 = (cf::CActorParam*)this->getOwner();
        if (obj2->isStatusActive(0xBF) != 0) {
            return;
        }
    }
    s16 cur = this->mTension.mLevel;
    s16 orig = this->mTension.getLevel();
    int raw = cur - (s16)arg;
    s16 sum = (s16)raw;
    this->mTension.mLevel = (u16)raw;
    if (sum < 0) {
        this->mTension.mLevel = 0;
    } else if (sum > 4) {
        this->mTension.mLevel = 4;
    }
    tickAwardCounter2C(arg);
    s16 idx = this->mTension.getLevel();
    this->mTension.mValue = (u16)(int)(this->mTension.mScale * (float)this->mTension.mThresholds[idx]);
    if (this->mTension.mLevel <= 0) {
        if (this->getStatusTable() != NULL) {
            cf::CfObjectActor* o = this->getOwner();
            if (o->mKindFlags & cf::CfObject::KIND_PC) {
                if (this->getStatusTable()->TestBit(0x73) != 0) {
                    CfEnumListHolder holder;
                    cf::CfObjEnumList* list = holder.get();
                    list->startEnumObjects(0x20, 0);
                    for (u32 i = 0; i < holder.get()->mObjList.mCount; i++) {
                        cf::CfObjectActor* actor = getObjectActor(holder.get()->getObjectAt(i));
                        if (actor->mDataIndex == 1) {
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
    if (o != NULL) {
        CCharVoiceMan::enqueueGaugeClampVoice(o, clamped, orig);
    }
}
// Returns (vtable slot 0x1F0) - (vtable slot 0x1E8): getLevelExp
// minus getExp (per the header's vtable offset map).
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
    s->mArts = 0;
    s->mBaseDamage = 0.0f;
    s->mDamageRate = 0.0f;
    s->mDamage = 0.0f;
    s->mAddedDamage = 0.0f;
    s->unk64 = 0.0f;
    s->unk7C = 0;
    s->mSerial = 0;
    s->mParent = 0;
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
        this->mMoves[i].mArts = 0;
        this->mMoves[i].mBaseDamage = 0.0f;
        this->mMoves[i].mDamageRate = 0.0f;
        this->mMoves[i].mDamage = 0.0f;
        this->mMoves[i].mAddedDamage = 0.0f;
        this->mMoves[i].unk64 = 0.0f;
        this->mMoves[i].unk7C = 0;
        this->mMoves[i].mSerial = 0;
        this->mMoves[i].mParent = 0;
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
// A bug of retail: index 9 passes the check, and the new entry is then mMoves[10], which is mMoveSnapshot.
void cf::CActorParam::pushMove() {
    u8 idx = this->mMoveIndex;
    if (idx >= 10) return;
    u8 n = (u8)(idx + 1);
    this->mMoveIndex = n;
    if (this->mMoves[n].mTargetId == 0) {
        this->mMoves[n] = this->mMoves[n - 1];
        // One statement for each flag, as each is cleared on its own.
        this->mMoves[this->mMoveIndex].mFlags[1].flags &= ~cf::CActorMove::FLAG_BIT_4;
        this->mMoves[this->mMoveIndex].mFlags[1].flags &= ~cf::CActorMove::FLAG_BIT_27;
        this->mMoves[this->mMoveIndex].mFlags[1].flags &= ~cf::CActorMove::FLAG_BIT_6;
        this->mMoves[this->mMoveIndex].mFlags[0].flags &= 0xC0000000;
    } else {
        this->mMoves[n].mTargetId = this->mMoves[n - 1].mTargetId;
        std::memcpy(this->mMoves[this->mMoveIndex].mTargetIds, this->mMoves[this->mMoveIndex - 1].mTargetIds, 0x40);
        this->mMoves[this->mMoveIndex].mHitsLeft = this->mMoves[this->mMoveIndex - 1].mHitsLeft;
        this->mMoves[this->mMoveIndex].mAbsorbLeft = this->mMoves[this->mMoveIndex - 1].mAbsorbLeft;
        if (!(this->mMoves[this->mMoveIndex].mFlags[1].flags & 0x10)) {
            this->mMoves[this->mMoveIndex].mTargetHp = this->mMoves[this->mMoveIndex - 1].mTargetHp;
            this->mMoves[this->mMoveIndex].mAttackerHp = this->mMoves[this->mMoveIndex - 1].mAttackerHp;
            cf::CActorMove* d = &this->mMoves[this->mMoveIndex];
            // Bit 0x40000000 is kept and then set anyway; leaving it out of the mask changes the code.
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

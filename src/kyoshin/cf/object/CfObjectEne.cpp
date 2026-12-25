#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include <types.h>
#include "monolib/scn/CScn.hpp"
#include <cstring>
#include "monolib/util/MemManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"

#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"





// The enemy that the object is, null for all others.
cf::CfObjectEne* getObjectEne(cf::CfObject* obj) {
    if (obj != nullptr && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        return static_cast<cf::CfObjectEne*>(obj);
    }
    return nullptr;
}

namespace cf {

CfObjectEne::CfObjectEne()
    : mPopSerial(0), mGroupSlot(0), mNamedFlag(0), mSpawnFlags(0), mDamageTimer(0.0f) {
    mRes = new (CfRes::getAllocHandle()) cf::CfResReloadImpl(static_cast<CfObjectMove*>(this));
}


// The getter is called twice.
CfObjectEne::~CfObjectEne() {
    if (getGimmickGlobal() != nullptr) {
        getGimmickGlobal()->unbindEnemyActor(this);
    }
    release();
}

} // namespace cf


int cf::CfObjectEne::initialize(CfObjectImpl* impl) {
    CfObjectModel::initialize(impl);
    setVisible(1);
    setShadowVisible(1);
    setActorStatus(cf::ACTOR_STATE_FIGHTS);
    setActorStatus(cf::ACTOR_STATE_NOT_ATTACKED_YET);
    setActorStatus(cf::ACTOR_STATE_NOT_HIT_YET);
    setColiEnabled(1);
    CColiNode* coli = &mColi;
    coli->setBodyColumn(0, 0.6f, 1.8f);
    coli->mLevel = 0xC8;
    return 1;
}

// Columns of the level table: loadRow writes the digit at [3] of both.

// Outside a battle the enemy is in the status 0x35, in one the ground can hurt it. During a vision it stands still.
void cf::CfObjectEne::update() {
    if (hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0 &&
        hasActorStatus(0xE) == 0) {
        if (isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY) == 0) {
            enterStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
        }
    } else {
        applyDamageFloor();
        if (isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY) != 0) {
            clearStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
        }
    }
    // Loaded in front of the call of getMoveSpeedRate.
    ::CScn* sceneTimeSrc = gmScene;
    f32 sub = this->getActSpeed();
    f32 t = sceneTimeSrc->getFrameDelta();
    f32 f = t * sub;
    updateTick(1, f);
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT) != 0 &&
        hasActorStatus(cf::ACTOR_STATE_TALK) == 0) {
        CScnItemModelNw4r* p = this->mModel;
        if (p != nullptr)
            p->mFlags.set(SCN_MODEL_STOP_ONE_FRAME);
        this->updateResource();
        this->updateFade();
    } else {
        CfObjectMove::update();
    }
}



// Loads the values of the enemy from its tables. mDataIndex is read again for every column.
void cf::CfObjectEne::loadRow() {
    static char* sLvCol = "ene1Lv";
    static char* sScaleCol = "ene1Scale";
    BdatHeader* bdatArts = ::cf::CfBdat::getBtlEneList();
    BdatHeader* bdat = CBdat::getFP(this->mObjectName);
    // +0x3E9C CfObjectMove: slot +0x3C = setObjectName.
    setObjectName(
        getBdatStringColumnValue(bdatArts, "name", this->mDataIndex).str);
    this->setSize(getBdatStringColumnValue(bdat, "size", this->mDataIndex).b);
    this->setScale(getBdatStringColumnValue(bdat, "scale", this->mDataIndex).b / 10.0f);
    this->setFamily(getBdatStringColumnValue(bdat, "family", this->mDataIndex).b);
    this->mNamed = getBdatStringColumnValue(bdat, "named", this->mDataIndex).b;
    u32 flags = this->mActorFlags | getBdatStringColumnValue(bdat, "flag", this->mDataIndex).w;
    this->mActorFlags = flags;
    if (!(flags & cf::CActorParam::ACTOR_FLAG_FIXED)) {
        int moveSpeed = getBdatStringColumnValue(bdat, "move_speed", this->mDataIndex).b;
        setWalkSpeed(moveSpeed);
        int runSpeed = getBdatStringColumnValue(bdat, "run_speed", this->mDataIndex).b;
        setRunSpeed(runSpeed);
        setMoveSpeedRate(1.0f);
        if (moveSpeed == 0 || runSpeed == 0) this->mActorFlags |= cf::CActorParam::ACTOR_FLAG_IMMOBILE;
    }
    this->setDetects(getBdatStringColumnValue(bdat, "detects", this->mDataIndex).b);
    this->setAssist(getBdatStringColumnValue(bdat, "assist", this->mDataIndex).b != 0);
    this->setSearchRange(getBdatStringColumnValue(bdat, "search_range", this->mDataIndex).h);
    f32 searchAngle = getBdatStringColumnValue(bdat, "search_angle", this->mDataIndex).h;
    this->setSearchAngle(searchAngle * ml::deg2rad);
    this->setDownGaugeMax(1);
    this->setFaintGaugeMax(1);
    this->setDownTime(4.0f);
    this->setFaintTime(4.0f);
    this->setAttackAngle(2.0f * (ml::pi / 3.0f));
    this->mFaintGuard |= getBdatStringColumnValue(bdat, "faint_grd", this->mDataIndex).b;
    this->mDownGuard |= getBdatStringColumnValue(bdat, "down_grd", this->mDataIndex).b;
    this->mElemTolDir |= getBdatStringColumnValue(bdat, "elem_tol_dir", this->mDataIndex).h;
    addAntiState(getBdatStringColumnValue(bdat, "anti_state", this->mDataIndex).h);
    addResiState(getBdatStringColumnValue(bdat, "resi_state", this->mDataIndex).h);
    if (getBdatStringColumnValue(bdat, "front_angle", this->mDataIndex).b != 0) {
        this->setFrontAngle((ml::pi / 180.0f) * getBdatStringColumnValue(bdat, "front_angle", this->mDataIndex).b);
    }
    cf::CActorStats* g = this->getTableStats();
    g->level = getBdatStringColumnValue(bdat, "lv", this->mDataIndex).b;
    f32 w = (f32)(s32)(getBdatStringColumnValue(bdat, "hp", this->mDataIndex).h * 100);
    g->maxHp = w;
    g->hp = w;
    g->tp = 0.0f;
    g->maxTp = 100.0f;
    g->str = getBdatStringColumnValue(bdat, "str", this->mDataIndex).s;
    g->agi = getBdatStringColumnValue(bdat, "agi", this->mDataIndex).s;
    g->eth = getBdatStringColumnValue(bdat, "eth", this->mDataIndex).s;
    g->delay = getBdatStringColumnValue(bdat, "delay", this->mDataIndex).b / 10.0f;
    g->hitRangeNear = getBdatStringColumnValue(bdat, "hit_range_near", this->mDataIndex).h / 100.0f;
    g->hitRangeFar = getBdatStringColumnValue(bdat, "hit_range_far", this->mDataIndex).h / 100.0f;
    g->doubleAttack = getBdatStringColumnValue(bdat, "dbl_atk", this->mDataIndex).b;
    g->counter = getBdatStringColumnValue(bdat, "cnt_atk", this->mDataIndex).b;
    g->elemPhx = getBdatStringColumnValue(bdat, "elem_phx", this->mDataIndex).b;
    g->elemEth = getBdatStringColumnValue(bdat, "elem_eth", this->mDataIndex).b;
    // The three reads below are in the original; their results are not used.
    g->elemTol.mEntries[3].mBits = (u8)(getBdatStringColumnValue(bdat, "elem_tol", this->mDataIndex).w & 0xF);
    getBdatStringColumnValue(bdat, "elem_tol", this->mDataIndex);
    g->elemTol.mEntries[0].mBits = 0;
    getBdatStringColumnValue(bdat, "elem_tol", this->mDataIndex);
    g->elemTol.mEntries[2].mBits = 0;
    this->mTpAtk = 0;
    this->mTpArts = 0;
    this->mTpAtkDmg = 3;
    this->mTpArtsDmg = 7;
    u16 level, grade;
    getGroupId(level, grade);
    if (level != 0) {
        // Both column names end in the grade digit.
        sLvCol[3] = grade + '0';
        sScaleCol[3] = grade + '0';
        BdatHeader* levelTable = ::cf::CfBdat::getFetchCache();
        int levelUp = getBdatStringColumnValue(levelTable, sLvCol, level).asS8();
        int scaleUp = getBdatStringColumnValue(levelTable, sScaleCol, level).asS8();
        u8 baseScale = getBdatStringColumnValue(bdat, "scale", this->mDataIndex).b;
        int hpUp = getBdatStringColumnValue(bdat, "Lv_up_hp", this->mDataIndex).h;
        int strUp = getBdatStringColumnValue(bdat, "Lv_up_str", this->mDataIndex).h;
        int agiUp = getBdatStringColumnValue(bdat, "Lv_up_agi", this->mDataIndex).h;
        int ethUp = getBdatStringColumnValue(bdat, "Lv_up_eth", this->mDataIndex).h;
        int scale = baseScale + scaleUp;
        // Unique monsters (ene_type bit 0x20) take the scale unreduced.
        if (getBdatStringColumnValue(levelTable, "ene_type", level).b & 0x20) {
            setScale(scale);
        } else {
            setScale(0.1f * scale);
        }
        g->level += levelUp;
        g->hp += (f32)levelUp * (f32)hpUp;
        g->str += (f32)levelUp * (f32)strUp;
        g->agi += (f32)levelUp * (f32)agiUp;
        g->eth += (f32)levelUp * (f32)ethUp;
        if (g->level < 1) g->level = 1;
        if (g->hp < 1.0f) g->hp = 1.0f;
        if (g->str < 1) g->str = 1;
        if (g->agi < 1) g->agi = 1;
        if (g->eth < 1) g->eth = 1;
        g->maxHp = g->hp;
    } else {
        this->setScale(0.1f * (f32)(s32)getBdatStringColumnValue(bdat, "scale", this->mDataIndex).b);
        this->mKindFlags |= KIND_PARTY_LEADER;
    }
    u32 growRow = g->level;
    if (growRow > 99) growRow = 99;
    BdatHeader* growTable = ::cf::CfBdat::spBtlGrowListFileData;
    u32 baseExp = getBdatStringColumnValue(growTable, "en_exp", growRow).h;
    u32 baseAp = getBdatStringColumnValue(growTable, "en_ap", growRow).h;
    int expRate = getBdatStringColumnValue(bdat, "exp", this->mDataIndex).s + 10;
    baseExp = baseExp * expRate / 10;
    baseAp = baseAp * expRate / 10;
    this->mExp = baseExp;
    this->mAp = baseAp;
    this->mSpikeElem = getBdatStringColumnValue(bdat, "spike_elem", this->mDataIndex).b;
    if (this->mSpikeElem != 0) {
        int kind = getBdatStringColumnValue(bdat, "spike_type", this->mDataIndex).b;
        this->mSpikeRange = getBdatStringColumnValue(bdat, "spike_range", this->mDataIndex).b;
        this->mSpikeDmg = getBdatStringColumnValue(bdat, "spike_dmg", this->mDataIndex).b * 10;
        this->mSpikeState = getBdatStringColumnValue(bdat, "spike_state", this->mDataIndex).b;
        this->mSpikeStateVal = getBdatStringColumnValue(bdat, "spike_state_val", this->mDataIndex).b;
        if (kind == 2) this->mSpikeElem = this->mSpikeElem + 5;
        if (kind == 3) this->mSpikeElem = this->mSpikeElem + 10;
        if (!(this->mActorFlags & cf::CActorParam::ACTOR_FLAG_SPIKES)) {
            cf::CBattleStateEntry spike;
            std::memset(&spike, 0, sizeof(spike));
            spike.mGiverId = this->mObjectId;
            spike.mSourceKey = 0;
            spike.mId = mSpikeElem;
            spike.mValue = this->mSpikeDmg;
            spike.mValue2 = mSpikeRange;
            spike.mValue3 = mSpikeState;
            spike.mMaxValue = mSpikeStateVal;
            spike.mTimeLeft = 0.0f;
            spike.mSource = cf::CBattleStateEntry::SOURCE_GEM;
            spike.mFlags = cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
            enterStatusEntry(&spike);
        }
    }
    int limit = getBdatStringColumnValue(bdat, "limit", this->mDataIndex).b;
    if (limit != 0) {
        cf::CBattleStateEntry timeLimit;
        std::memset(&timeLimit, 0, sizeof(timeLimit));
        timeLimit.mGiverId = this->mObjectId;
        timeLimit.mSourceKey = 0;
        timeLimit.mId = 0xC3;
        timeLimit.mValue = limit;
        timeLimit.mTimeLeft = 0.0f;
        enterStatusEntry(&timeLimit);
    }
    this->mDropVlb = getBdatStringColumnValue(bdat, "drop_vlb", this->mDataIndex).h;
    this->setCurrentStats(this->getTableStats());
    loadAttackSet();
    loadArtsSet();
    this->initEnemyBdatParams();
    if (this->mActorFlags & cf::CActorParam::ACTOR_FLAG_DISTANCE_TO_BODY) {
        this->mObjectFlags |= cf::CfObject::OBJ_DISTANCE_TO_BODY;
    }
    // The getter is called twice.
    if (getGimmickGlobal() != nullptr) {
        getGimmickGlobal()->bindEnemyActor(this);
    }
}



void cf::CActorParam::setSize(u32 val) { this->mSize = val; }



void cf::CActorParam::setFamily(u32 val) { this->mFamily = val; }



void cf::CfObjectMove::setMoveSpeedRate(float val) { this->mSpeedRate = val; }



void cf::CActorParam::setDetects(u32 val) { this->mDetects = val; }



void cf::CActorParam::setAssist(u8 val) {
    this->mAssist = val;
}



void cf::CActorParam::setSearchAngle(float val) { this->mSearchAngle = val; }



void cf::CActorParam::setFrontAngle(float val) { this->mFrontAngle = val; }



void cf::CActorParam::setCurrentStats(const cf::CActorStats* src) {
    this->mCurrentStats = *src;
}



// Values of the enemy from its table: height of the chest and the AI.
void cf::CfObjectEne::initEnemyBdatParams() {
    BdatValue col = getBdatStringColumnValue(CBdat::getInstance()->getFP(this->mObjectName),
                                     "chest_height",
                                     this->mDataIndex);
    f32 base = this->getScale();
    f32 scaled = 0.01f * (f32)col.h;
    this->setChestHeight(scaled * base);
    for (int i = 0; i < 6; i++)
        this->getAttackSet();
    resetEntries();
    installArts(0, 0);
}



// Loads the eight arts of the enemy from its table row and the arts table into the arts set.
void cf::CfObjectEne::loadArtsSet() {
    BdatHeader* bdat = CBdat::getInstance()->getFP(mObjectName);
    BdatValue arts1 = getBdatStringColumnValue(bdat, "arts1", mDataIndex);
    getArtsSet()->setArtsSlotByIdx(arts1.h, 0);
    BdatValue arts2 = getBdatStringColumnValue(bdat, "arts2", mDataIndex);
    getArtsSet()->setArtsSlotByIdx(arts2.h, 1);
    BdatValue arts3 = getBdatStringColumnValue(bdat, "arts3", mDataIndex);
    getArtsSet()->setArtsSlotByIdx(arts3.h, 2);
    BdatValue arts4 = getBdatStringColumnValue(bdat, "arts4", mDataIndex);
    getArtsSet()->setArtsSlotByIdx(arts4.h, 3);
    BdatValue arts5 = getBdatStringColumnValue(bdat, "arts5", mDataIndex);
    getArtsSet()->setArtsSlotByIdx(arts5.h, 4);
    BdatValue arts6 = getBdatStringColumnValue(bdat, "arts6", mDataIndex);
    getArtsSet()->setArtsSlotByIdx(arts6.h, 5);
    BdatValue arts7 = getBdatStringColumnValue(bdat, "arts7", mDataIndex);
    getArtsSet()->setArtsSlotByIdx(arts7.h, 6);
    BdatValue arts8 = getBdatStringColumnValue(bdat, "arts8", mDataIndex);
    getArtsSet()->setArtsSlotByIdx(arts8.h, 7);

    BdatHeader* bdat2 = CBdat::getInstance()->getFP("ene_arts");
    for (int i = 0; i < 8; i++) {
        int slot = getArtsSet()->getSlotByFlatIdx((s16)i);
        if (slot == 0) continue;
        cf::CArtsParam* arts = getArtsSet()->getArtsParamByIdx(i);
        arts->mName = getBdatStringColumnValue(bdat2, "name", slot).str;
        arts->mFlags = getBdatStringColumnValue(bdat2, "flag", slot).w;
        arts->mCast = (f32)getBdatStringColumnValue(bdat2, "cast", slot).b / 10.0f;
        u8 recast = getBdatStringColumnValue(bdat2, "recast", slot).b;
        if (recast == 0xFF) {
            arts->mRecast = 10000.0f;
        } else {
            recast = getBdatStringColumnValue(bdat2, "recast", slot).b;
            arts->mRecast = (f32)recast;
        }
        arts->mTp = (s8)getBdatStringColumnValue(bdat2, "tp", slot).b;
        arts->mDex = (s8)getBdatStringColumnValue(bdat2, "dex", slot).b;
        arts->mRate[0] = getBdatStringColumnValue(bdat2, "rate1", slot).s;
        arts->mRate[1] = getBdatStringColumnValue(bdat2, "rate2", slot).s;
        arts->mArtsType = getBdatStringColumnValue(bdat2, "arts_type", slot).b;
        u8 level = getBdatStringColumnValue(bdat2, "lv", slot).b;
        if (level != 0)
            arts->mLevel = getBdatStringColumnValue(bdat2, "lv", slot).b;
        arts->mAtkType = getBdatStringColumnValue(bdat2, "atk_type", slot).b;
        arts->mElem = getBdatStringColumnValue(bdat2, "elem", slot).b;
        arts->mDmgType = getBdatStringColumnValue(bdat2, "dmg_type", slot).b;
        arts->mDmgTime = getBdatStringColumnValue(bdat2, "dmg_time", slot).b;
        arts->mHate = 0;
        // Plain attacks are not used by the AI.
        if ((arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_1 || arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_2) && arts->mDmgTime == 0) {
            arts->clearArtsRecord();
            continue;
        }
        arts->mKbType = getBdatStringColumnValue(bdat2, "kb_type", slot).b;
        arts->mKbLevel = getBdatStringColumnValue(bdat2, "kb_lv", slot).b;
        arts->mTargetType = getBdatStringColumnValue(bdat2, "tgt", slot).b;
        arts->mRangeType = getBdatStringColumnValue(bdat2, "range_type", slot).b;
        arts->mRange = getBdatStringColumnValue(bdat2, "range", slot).h / 100.0f +
                      getTableStats()->hitRangeNear;
        arts->mRangeVal = getBdatStringColumnValue(bdat2, "range_val", slot).h;
        arts->mActIdx = getBdatStringColumnValue(bdat2, "act_idx", slot).b;
        arts->mIdx = getBdatStringColumnValue(bdat2, "idx", slot).b;
        arts->mStType = getBdatStringColumnValue(bdat2, "st_type", slot).h;
        arts->mStVal = getBdatStringColumnValue(bdat2, "st_val", slot).b;
        arts->mStVal2 = getBdatStringColumnValue(bdat2, "st_val2", slot).b;
        arts->mStTime = (f32)getBdatStringColumnValue(bdat2, "st_time", slot).h / 10.0f;
        arts->mStInterval = (f32)getBdatStringColumnValue(bdat2, "st_itv", slot).b / 10.0f;
        arts->mSpCond = getBdatStringColumnValue(bdat2, "sp_cnd", slot).b;
        arts->mSpProc = getBdatStringColumnValue(bdat2, "sp_proc", slot).b;
        arts->mSpVal1 = getBdatStringColumnValue(bdat2, "sp_val1", slot).s;
        arts->mSpVal2 = getBdatStringColumnValue(bdat2, "sp_val2", slot).s;
        arts->mFlags |= cf::CAttackParam::ARTS_FLAG_IS_ARTS;
        if (arts->mArtsType == 1)
            arts->mFlags |= cf::CAttackParam::ARTS_FLAG_TALENT;
        if (arts->mFlags & cf::CAttackParam::ARTS_FLAG_FATAL_VISION)
            arts->mCast *= 100.0f;
    }
}


// Loads the three attacks of the enemy from its table row and the attack table into the attack set. Three more slots
// stay empty.
void cf::CfObjectEne::loadAttackSet() {
    BdatHeader* bdat = CBdat::getInstance()->getFP(this->mObjectName);
    BdatValue atk1 = getBdatStringColumnValue(bdat, "atk1", this->mDataIndex);
    getAttackSet()->setArtsId(0, atk1.h);
    BdatValue atk2 = getBdatStringColumnValue(bdat, "atk2", this->mDataIndex);
    getAttackSet()->setArtsId(1, atk2.h);
    BdatValue atk3 = getBdatStringColumnValue(bdat, "atk3", this->mDataIndex);
    getAttackSet()->setArtsId(2, atk3.h);
    getAttackSet()->setArtsId(3, 0);
    getAttackSet()->setArtsId(4, 0);
    getAttackSet()->setArtsId(5, 0);

    BdatHeader* atkTable = CBdat::getInstance()->getFP("ene_atk");
    for (int i = 0; i < 6; i++) {
        int atkId = getAttackSet()->getArtsId(i);
        if (atkId == 0) continue;
        cf::CAttackParam* atk = getAttackSet()->getAtkParam(i);
        atk->mName = getBdatStringColumnValue(atkTable, "name", atkId).asStr();
        atk->mFlags = getBdatStringColumnValue(atkTable, "flag", atkId).h;
        atk->mCast = 0.0f;
        atk->mRecast = 0.0f;
        atk->mDex = (s8)getBdatStringColumnValue(atkTable, "dex", atkId).b;
        atk->mRate[0] = getBdatStringColumnValue(atkTable, "rate", atkId).b;
        atk->mRate[1] = 0;
        atk->mArtsType = 0;
        atk->mAtkType = getBdatStringColumnValue(atkTable, "atk_type", atkId).b;
        atk->mElem = getBdatStringColumnValue(atkTable, "elem", atkId).b;
        atk->mDmgType = 1;
        atk->mDmgTime = 1;
        atk->mHate = 0;
        atk->mKbType = 0;
        atk->mKbLevel = 0;
        atk->mTargetType = cf::CAttackParam::ARTS_TARGET_ENEMY;
        atk->mRangeType = cf::CAttackParam::ARTS_RANGE_TYPE_NORMAL;
        atk->mRange = getTableStats()->hitRangeFar
                         ? getTableStats()->hitRangeFar
                         : getTableStats()->hitRangeNear;
        f32 angle = *getAttackAngle();
        atk->mRangeVal = (s16)(angle * ml::rad2deg);
        atk->mActIdx = getBdatStringColumnValue(atkTable, "act_idx", atkId).b;
        atk->mIdx = getBdatStringColumnValue(atkTable, "idx", atkId).b;
    }
}



// Value of a column in the "pop" sheet row of the enemy. Returned as a union, callers take the part that fits the
// column.
BdatValue cf::CfObjectEne::getEneBdatColumn(const char* column) {
    BdatValue value = getBdatStringColumnValue(cf::CfGameManager::getPopSheet(), column,
                                       mGroupId >> 4);
    return value;
}



// Bdat lookup helper (`this` is unused; the table is the
// getCurRouteList result).
BdatValue cf::CfObjectEne::getEneBdatByIndex(const char* col, u32 index) {
    return getBdatStringColumnValue(cf::CfGameManager::getCurRouteList(), col, index);
}



// Damage floor: at intervals the enemy loses a share of its HP on such ground (table spFldDmObjListFileData, by map
// and ground material). See CfObjectPc::applyDamageFloor.
void cf::CfObjectEne::applyDamageFloor() {
    CScn* scene;
    BdatHeader* bdat;
    if ((mActorFlags & cf::CActorParam::ACTOR_FLAG_DAMAGE_FLOOR_SAFE) != 0) return;
    if ((gmGameFlags & GAME_MASK_BUSY) != 0) return;
    if (mTarget[0] == nullptr) return;
    if ((mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR) == 0) return;
    if (isDead() != 0) return;
    if (cf::CBattleManager::getInstance()->mChain.isActive() != 0) return;
    if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() != 0) return;
    cf::CBattleManager* battle = cf::CBattleManager::getInstance();
    if (battle->mChainState.mState != cf::CChainState::STATE_IDLE) return;
    s32 key = mTarget[0]->mDamageFloorAttr;
    int channel = gmMapId * 100 + gmAreaId;
    CBdat::getInstance();
    bdat = ::cf::CfBdat::spFldDmObjListFileData;
    int first = (int)CBdat::getRowBase(bdat);
    int endRow = first + (int)CBdat::getMaxRow(bdat);
    for (int row = first; row < endRow; row++) {
        u8 material = getBdatStringColumnValue(bdat, "mat_no", row).b;
        if (material != key) continue;
        if (channel != getBdatStringColumnValue(bdat, "map", row).h) continue;
        u8 interval = getBdatStringColumnValue(bdat, "interval", row).b;
        scene = gmScene;
        mDamageTimer += scene->getFrameDelta() * getActSpeed();
        if (mDamageTimer >= (f32)(interval * 30)) {
            f32 damage = getBdatStringColumnValue(bdat, "dmg", row).b;
            f32 amount = 0.01f * (damage * getMaxHp());
            if (amount) {
                amount = (f32)(s32)amount;
                if (amount == 0.0f) amount = 1.0f;
                addHp(-amount);
            }
            mDamageTimer = 0.0f;
        }
        return;
    }
}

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
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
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

// Outside a battle the enemy is in BATTLE_STATUS_NATURAL_RECOVERY, in one the ground can hurt it. During a vision it
// stands still.
void cf::CfObjectEne::update() {
    if (!hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) &&
        !hasActorStatus(cf::ACTOR_STATE_HURT_OUT_OF_BATTLE)) {
        if (!isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY)) {
            enterStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
        }
    } else {
        applyDamageFloor();
        if (isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY)) {
            clearStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
        }
    }
    // Loaded in front of the call of getMoveSpeedRate.
    ::CScn* sceneTimeSrc = gmScene;
    f32 sub = this->getActSpeed();
    f32 t = sceneTimeSrc->getFrameDelta();
    f32 f = t * sub;
    updateTick(1, f);
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT) &&
        !hasActorStatus(cf::ACTOR_STATE_TALK)) {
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
    // Columns of the pop list, the digit is the slot of the enemy in its group.
    static char* sLvCol = "ene1Lv";
    static char* sScaleCol = "ene1Scale";
    BdatHeader* eneList = ::cf::CfBdat::getBtlEneList();
    BdatHeader* bdat = CBdat::getFP(this->mObjectName);
    setObjectName(
        getBdatStringColumnValue(eneList, "name", this->mDataIndex).str);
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
    cf::CActorStats* stats = this->getTableStats();
    stats->level = getBdatStringColumnValue(bdat, "lv", this->mDataIndex).b;
    f32 maxHp = (f32)(s32)(getBdatStringColumnValue(bdat, "hp", this->mDataIndex).h * 100);
    stats->maxHp = maxHp;
    stats->hp = maxHp;
    stats->tp = 0.0f;
    stats->maxTp = 100.0f;
    stats->str = getBdatStringColumnValue(bdat, "str", this->mDataIndex).s;
    stats->agi = getBdatStringColumnValue(bdat, "agi", this->mDataIndex).s;
    stats->eth = getBdatStringColumnValue(bdat, "eth", this->mDataIndex).s;
    stats->delay = getBdatStringColumnValue(bdat, "delay", this->mDataIndex).b / 10.0f;
    stats->hitRangeNear = getBdatStringColumnValue(bdat, "hit_range_near", this->mDataIndex).h / 100.0f;
    stats->hitRangeFar = getBdatStringColumnValue(bdat, "hit_range_far", this->mDataIndex).h / 100.0f;
    stats->doubleAttack = getBdatStringColumnValue(bdat, "dbl_atk", this->mDataIndex).b;
    stats->counter = getBdatStringColumnValue(bdat, "cnt_atk", this->mDataIndex).b;
    stats->elemPhx = getBdatStringColumnValue(bdat, "elem_phx", this->mDataIndex).b;
    stats->elemEth = getBdatStringColumnValue(bdat, "elem_eth", this->mDataIndex).b;
    // Only the lowest digit of elem_tol is used; the results of the two reads after it are not.
    stats->elemTol.mEntries[3].mBits = (u8)(getBdatStringColumnValue(bdat, "elem_tol", this->mDataIndex).w & 0xF);
    getBdatStringColumnValue(bdat, "elem_tol", this->mDataIndex);
    stats->elemTol.mEntries[0].mBits = 0;
    getBdatStringColumnValue(bdat, "elem_tol", this->mDataIndex);
    stats->elemTol.mEntries[2].mBits = 0;
    this->mTpAtk = 0;
    this->mTpArts = 0;
    this->mTpAtkDmg = 3;
    this->mTpArtsDmg = 7;
    u16 popRow, slot;
    getGroupId(popRow, slot);
    if (popRow != 0) {
        sLvCol[3] = slot + '0';
        sScaleCol[3] = slot + '0';
        BdatHeader* popList = ::cf::CfBdat::getCurPopList();
        int levelUp = getBdatStringColumnValue(popList, sLvCol, popRow).asS8();
        int scaleUp = getBdatStringColumnValue(popList, sScaleCol, popRow).asS8();
        u8 baseScale = getBdatStringColumnValue(bdat, "scale", this->mDataIndex).b;
        int hpUp = getBdatStringColumnValue(bdat, "Lv_up_hp", this->mDataIndex).h;
        int strUp = getBdatStringColumnValue(bdat, "Lv_up_str", this->mDataIndex).h;
        int agiUp = getBdatStringColumnValue(bdat, "Lv_up_agi", this->mDataIndex).h;
        int ethUp = getBdatStringColumnValue(bdat, "Lv_up_eth", this->mDataIndex).h;
        int scale = baseScale + scaleUp;
        // With bit 0x20 of ene_type the scale counts in units, not in tenths.
        if (getBdatStringColumnValue(popList, "ene_type", popRow).b & 0x20) {
            setScale(scale);
        } else {
            setScale(0.1f * scale);
        }
        stats->level += levelUp;
        stats->hp += (f32)levelUp * (f32)hpUp;
        stats->str += (f32)levelUp * (f32)strUp;
        stats->agi += (f32)levelUp * (f32)agiUp;
        stats->eth += (f32)levelUp * (f32)ethUp;
        if (stats->level < 1) stats->level = 1;
        if (stats->hp < 1.0f) stats->hp = 1.0f;
        if (stats->str < 1) stats->str = 1;
        if (stats->agi < 1) stats->agi = 1;
        if (stats->eth < 1) stats->eth = 1;
        stats->maxHp = stats->hp;
    } else {
        this->setScale(0.1f * (f32)(s32)getBdatStringColumnValue(bdat, "scale", this->mDataIndex).b);
        this->mKindFlags |= KIND_PARTY_LEADER;
    }
    u32 growRow = stats->level;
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
        cf::CBattleStateEntry hpLimit;
        std::memset(&hpLimit, 0, sizeof(hpLimit));
        hpLimit.mGiverId = this->mObjectId;
        hpLimit.mSourceKey = 0;
        hpLimit.mId = cf::BATTLE_STATUS_MIN_HP;
        hpLimit.mValue = limit;
        hpLimit.mTimeLeft = 0.0f;
        enterStatusEntry(&hpLimit);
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
    installTable(0, 0);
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

    BdatHeader* artsTable = CBdat::getInstance()->getFP("ene_arts");
    for (int i = 0; i < 8; i++) {
        int artsId = getArtsSet()->getSlotByFlatIdx((s16)i);
        if (artsId == 0) continue;
        cf::CArtsParam* arts = getArtsSet()->getArtsParamByIdx(i);
        arts->mName = getBdatStringColumnValue(artsTable, "name", artsId).str;
        arts->mFlags = getBdatStringColumnValue(artsTable, "flag", artsId).w;
        arts->mCast = (f32)getBdatStringColumnValue(artsTable, "cast", artsId).b / 10.0f;
        u8 recast = getBdatStringColumnValue(artsTable, "recast", artsId).b;
        if (recast == 0xFF) {
            arts->mRecast = 10000.0f;
        } else {
            recast = getBdatStringColumnValue(artsTable, "recast", artsId).b;
            arts->mRecast = (f32)recast;
        }
        arts->mTp = (s8)getBdatStringColumnValue(artsTable, "tp", artsId).b;
        arts->mDex = (s8)getBdatStringColumnValue(artsTable, "dex", artsId).b;
        arts->mRate[0] = getBdatStringColumnValue(artsTable, "rate1", artsId).s;
        arts->mRate[1] = getBdatStringColumnValue(artsTable, "rate2", artsId).s;
        arts->mArtsType = getBdatStringColumnValue(artsTable, "arts_type", artsId).b;
        u8 level = getBdatStringColumnValue(artsTable, "lv", artsId).b;
        if (level != 0)
            arts->mLevel = getBdatStringColumnValue(artsTable, "lv", artsId).b;
        arts->mAtkType = getBdatStringColumnValue(artsTable, "atk_type", artsId).b;
        arts->mElem = getBdatStringColumnValue(artsTable, "elem", artsId).b;
        arts->mDmgType = getBdatStringColumnValue(artsTable, "dmg_type", artsId).b;
        arts->mDmgTime = getBdatStringColumnValue(artsTable, "dmg_time", artsId).b;
        arts->mHate = 0;
        // Arts that do damage, but have no hits, are left out.
        if ((arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL || arts->mAtkType == cf::CAttackParam::ARTS_ATK_TYPE_ETHER) && arts->mDmgTime == 0) {
            arts->clearArtsRecord();
            continue;
        }
        arts->mKbType = getBdatStringColumnValue(artsTable, "kb_type", artsId).b;
        arts->mKbLevel = getBdatStringColumnValue(artsTable, "kb_lv", artsId).b;
        arts->mTargetType = getBdatStringColumnValue(artsTable, "tgt", artsId).b;
        arts->mRangeType = getBdatStringColumnValue(artsTable, "range_type", artsId).b;
        arts->mRange = getBdatStringColumnValue(artsTable, "range", artsId).h / 100.0f +
                      getTableStats()->hitRangeNear;
        arts->mRangeVal = getBdatStringColumnValue(artsTable, "range_val", artsId).h;
        arts->mActIdx = getBdatStringColumnValue(artsTable, "act_idx", artsId).b;
        arts->mIdx = getBdatStringColumnValue(artsTable, "idx", artsId).b;
        arts->mStType = getBdatStringColumnValue(artsTable, "st_type", artsId).h;
        arts->mStVal = getBdatStringColumnValue(artsTable, "st_val", artsId).b;
        arts->mStVal2 = getBdatStringColumnValue(artsTable, "st_val2", artsId).b;
        arts->mStTime = (f32)getBdatStringColumnValue(artsTable, "st_time", artsId).h / 10.0f;
        arts->mStInterval = (f32)getBdatStringColumnValue(artsTable, "st_itv", artsId).b / 10.0f;
        arts->mSpCond = getBdatStringColumnValue(artsTable, "sp_cnd", artsId).b;
        arts->mSpProc = getBdatStringColumnValue(artsTable, "sp_proc", artsId).b;
        arts->mSpVal1 = getBdatStringColumnValue(artsTable, "sp_val1", artsId).s;
        arts->mSpVal2 = getBdatStringColumnValue(artsTable, "sp_val2", artsId).s;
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
BdatValue cf::CfObjectEne::getPopColumn(const char* column) {
    BdatValue value = getBdatStringColumnValue(cf::CfGameManager::getPopSheet(), column,
                                       mGroupId >> 4);
    return value;
}


// One value of a row of the route list of the map.
BdatValue cf::CfObjectEne::getRouteColumn(const char* column, u32 row) {
    return getBdatStringColumnValue(cf::CfGameManager::getCurRouteList(), column, row);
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
    if (isDead()) return;
    if (cf::CBattleManager::getInstance()->mChain.isRunning()) return;
    if (cf::CBattleManager::getInstance()->mSuddenCommu.isActive()) return;
    cf::CBattleManager* battle = cf::CBattleManager::getInstance();
    if (battle->mVisionTell.mState != cf::CVisionTell::STATE_IDLE) return;
    s32 floorAttr = mTarget[0]->mDamageFloorAttr;
    int mapNo = gmMapId * 100 + gmAreaId;
    CBdat::getInstance();
    bdat = ::cf::CfBdat::spFldDmObjListFileData;
    int first = (int)CBdat::getRowBase(bdat);
    int endRow = first + (int)CBdat::getMaxRow(bdat);
    for (int row = first; row < endRow; row++) {
        u8 material = getBdatStringColumnValue(bdat, "mat_no", row).b;
        if (material != floorAttr) continue;
        if (mapNo != getBdatStringColumnValue(bdat, "map", row).h) continue;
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

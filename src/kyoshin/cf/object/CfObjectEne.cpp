#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include <types.h>
#include "kyoshin/code_8025FB10.hpp"
#include "monolib/scn/CScn.hpp"
#include <cstring>
#include "monolib/util/MemManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
// dispatchItemLoad / testActorStatus: single unified decls on the owner header.
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"

#include "kyoshin/code_801F3BE0.hpp"  // getUnk80664658, GimBind/UnbindEnemyActor (owner)
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"





// Enemy downcast: bit 4 of the +0x64 flag word marks an enemy object. The
// static_cast walks back over CfObjectEne's CfObjectMove base (+0x3E9C) and
// carries its own null guard (the retail `beqlr cr1`).
cf::CfObjectEne* getEffOwner__(cf::CfObject* obj) {
    if (obj != 0 && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
        return static_cast<cf::CfObjectEne*>(obj);
    }
    return 0;
}

namespace cf {

// The CfResReloadImpl child is handed the CfObjectMove
// subobject (the upcast carries the retail null guard).
CfObjectEne::CfObjectEne()
    : field_0x45c0(0), field_0x45c6(0), field_0x45c8(0), field_0x45ca(0), field_0x45cc(0.0f) {
    mRes = new (CfRes_getAllocHandle()) cf::CfResReloadImpl(static_cast<CfObjectMove*>(this));
}


// Releases the enemy-gimmick binding (retail calls the getter
// twice) and the move targets; the base destructors follow inline.
CfObjectEne::~CfObjectEne() {
    if (getUnk80664658() != 0) {
        getUnk80664658()->unbindEnemyActor(this);
    }
    release();
}

} // namespace cf


// Slot 0x58 (initialise). Runs the CfObjectModel step, enables
// the point, raises three actor flags and seeds the +0x44A8 collision region.
int cf::CfObjectEne::initialize(CfObjectImpl* impl) {
    CfObjectModel::initialize(impl);
    setVisible(1);
    setShadowVisible(1);
    dispatchItemLoad(0x100000);
    dispatchItemLoad(0x08000000);
    dispatchItemLoad(0x10000000);
    setColiEnabled(1);
    CColiNode* coli = &mColi;
    coli->SetMoveVec2(0, 0.6f, 1.8f);
    coli->mLevel = 0xC8;
    return 1;
}

// Level-table column names; CObjectParam_loadRow patches the digit at
// [3] of both with the enemy's level-set letter before the lookups.

// CfObjectEne::updateEnemyBattleState. Probes
// the +0x4 sub-object's actor id (vtable +0x30 first word) against
// testActorStatus masks 0x803/0xE; on the clean path runs the +0x8 CBattleState
// subobject slot +0x14 when isBattleStatusActive(&+0x8, 0x35) is clear, else runs
// applyEnemyReward and slot +0x20. Then accumulates `scene time * sub8C` into
// updateTick, and when the game-manager bit 0x100 is set applies the
// +0x3F34 target's bit-0x80000000 flag + subobject slots +0x80/+0x64, else
// runs the CfObjectMove subobject's update (+0x60).
void cf::CfObjectEne::update() {
    // CActorState::mObjectState = the CfObjectMove state sub-object (this+0x3E9C).
    u32 wordA = *mObjectState->getStateData();
    u32 wordB;
    if (testActorStatus(this, &wordA, 0x803) == 0 &&
        ((wordB = *mObjectState->getStateData()),
         testActorStatus(this, &wordB, 0xE)) == 0) {
        if (isStatusActive(0x35) == 0) {
            enterStatusId(0x35);
        }
    } else {
        applyEnemyReward();
        if (isStatusActive(0x35) != 0) {
            clearStatusId(0x35);
        }
    }
    // the scene-time source is loaded before the getMoveSpeedRate call (retail r31)
    ::CScn* sceneTimeSrc = gmScene;
    f32 sub = this->getActSpeed();
    // retail multiplies as time * sub
    f32 t = sceneTimeSrc->getFrameDelta();
    f32 f = t * sub;
    updateTick(1, f);
    u32 wordC;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) != 0 &&
        ((wordC = *mObjectState->getStateData()),
         testActorStatus(this, &wordC, 0x1)) == 0) {
        CScnItemModelNw4r* p = this->mModel;
        if (p != 0)
            p->flags7A4.set(0x80000000);
        this->updateResource();
        this->updateFade();
    } else {
        // retail: direct bl to the concrete implementation (not a vdispatch)
        CfObjectMove::update();
    }
}



// CfObjectEne::loadEnemyParams. Full
// enemy-parameter setup from two bdat tables. The row id (+0x3F28) is
// RE-LOADED before every column read (the bdat calls may modify it - retail
// emits one lhz per call), so it is never cached in a local.
void cf::CfObjectEne::CObjectParam_loadRow() {
    static char* sLvCol = "ene1Lv";
    static char* sScaleCol = "ene1Scale";
    BdatHeader* bdatArts = ::cf::CfBdat::getBtlEneList();
    BdatHeader* bdat = getFP(this->mObjectName);
    // +0x3E9C CfObjectMove: slot +0x3C = CObjectParam_setObjectName.
    CObjectParam_setObjectName(
        getBdatStringColumnValue(bdatArts, "name", this->mDataIndex).str);
    this->setSize(getBdatStringColumnValue(bdat, "size", this->mDataIndex).b);
    this->setScale(getBdatStringColumnValue(bdat, "scale", this->mDataIndex).b / 10.0f);
    this->setFamily(getBdatStringColumnValue(bdat, "family", this->mDataIndex).b);
    this->mNamed = getBdatStringColumnValue(bdat, "named", this->mDataIndex).b;
    u32 flags = this->mActorFlags | getBdatStringColumnValue(bdat, "flag", this->mDataIndex).w;
    this->mActorFlags = flags;
    if (!(flags & 0x800)) {
        int moveSpeed;
        int runSpeed;
        moveSpeed = getBdatStringColumnValue(bdat, "move_speed", this->mDataIndex).b;
        setWalkSpeed(moveSpeed);
        runSpeed = getBdatStringColumnValue(bdat, "run_speed", this->mDataIndex).b;
        setRunSpeed(runSpeed);
        setMoveSpeedRate(1.0f);
        if (moveSpeed == 0 || runSpeed == 0) this->mActorFlags |= 0x1000;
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
    // +0x8 CBattleState: slots +0x7C/+0x84.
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
    // three redundant column reads follow; the first feeds the +0x73 byte from
    // the raw return (clrlwi 28), the next two are dead with constant stores
    g->elemTol.mEntries[3].mBits = (u8)(getBdatStringColumnValue(bdat, "elem_tol", this->mDataIndex).w & 0xF);
    getBdatStringColumnValue(bdat, "elem_tol", this->mDataIndex);
    g->elemTol.mEntries[0].mBits = 0;
    getBdatStringColumnValue(bdat, "elem_tol", this->mDataIndex);
    g->elemTol.mEntries[2].mBits = 0;
    this->mTpAtk = 0;
    this->mTpArts = 0;
    this->mTpAtkDmg = 3;
    this->mTpArtsDmg = 7;
    int level = mGroupId >> 4;
    int grade = mGroupId & 0xF;
    if (level != 0) {
        // Both column names end in the grade digit.
        sLvCol[3] = grade + '0';
        sScaleCol[3] = grade + '0';
        BdatHeader* levelTable = ::cf::CfBdat::getFetchCache();
        int levelUp = getBdatStringColumnValue(levelTable, sLvCol, (u16)level).asS8();
        int scaleUp = getBdatStringColumnValue(levelTable, sScaleCol, (u16)level).asS8();
        u8 baseScale = getBdatStringColumnValue(bdat, "scale", this->mDataIndex).b;
        int hpUp = getBdatStringColumnValue(bdat, "Lv_up_hp", this->mDataIndex).h;
        int strUp = getBdatStringColumnValue(bdat, "Lv_up_str", this->mDataIndex).h;
        int agiUp = getBdatStringColumnValue(bdat, "Lv_up_agi", this->mDataIndex).h;
        int ethUp = getBdatStringColumnValue(bdat, "Lv_up_eth", this->mDataIndex).h;
        int scale = baseScale + scaleUp;
        // Unique monsters (ene_type bit 0x20) take the scale unreduced.
        if (getBdatStringColumnValue(levelTable, "ene_type", (u16)level).b & 0x20) {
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
        this->mKindFlags |= 0x04000000;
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
        if (!(this->mActorFlags & 0x40000)) {
            cf::CfEneSetupBuf bufa;
            std::memset(&bufa, 0, 0x34);
            bufa.field_0x0 = this->mObjectId;
            bufa.field_0x4 = 0;
            bufa.field_0xC = (u16)this->mSpikeElem;
            bufa.field_0x10 = this->mSpikeDmg;
            bufa.field_0x14 = (u16)this->mSpikeRange;
            bufa.field_0x16 = (u16)this->mSpikeState;
            bufa.field_0x18 = (u16)this->mSpikeStateVal;
            bufa.field_0x20 = 0.0f;
            bufa.field_0x8 = 0x2000;
            bufa.field_0x30 = 1;
            enterStatusEntry(
                (cf::CBattleStateEntry*)&bufa);
        }
    }
    int limit = getBdatStringColumnValue(bdat, "limit", this->mDataIndex).b;
    if (limit != 0) {
        cf::CfEneSetupBuf bufb;
        std::memset(&bufb, 0, 0x34);
        bufb.field_0x0 = this->mObjectId;
        bufb.field_0x4 = 0;
        bufb.field_0xC = 0xC3;
        bufb.field_0x10 = limit;
        bufb.field_0x20 = 0.0f;
        enterStatusEntry(
            (cf::CBattleStateEntry*)&bufb);
    }
    this->mDropVlb = getBdatStringColumnValue(bdat, "drop_vlb", this->mDataIndex).h;
    this->setCurrentStats(this->getTableStats());
    loadAttackSet();
    loadArtsSet();
    this->initEnemyBdatParams();
    if (this->mActorFlags & 0x80000) {
        this->mFlags68 |= 0x20000000;
    }
    // retail calls the getter twice (test + argument)
    if (getUnk80664658() != 0) {
        getUnk80664658()->bindEnemyActor(this);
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



// CfObjectEne::initEnemyBdatParams. Resets
// the bdat manager, reads the enemy bdat column value (getFP on the
// +0x3F14 name, row id at +0x3F28), multiplies it by the vtable +0xF0
// result and the 0x806669B0 scale, feeds the vtable +0xD4 slot, runs the
// primary vtable +0x288 slot six times and resets the +0x3380 CAIAction
// subobject (aiResetTables / aiInstallArts).
void cf::CfObjectEne::initEnemyBdatParams() {
    Bdat_GetTable_AA34();
    BdatValue col = getBdatStringColumnValue(getFP(this->mObjectName),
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



// CfObjectEne::loadArtsSet (retail Fv; this
// in r3). Arts-set loader: reloads the bdat manager, reads the enemy bdat
// information table, writes the eight arts-slot ids (columns 0x1A7..0x1D1,
// step 6) through the primary vtable slot +0x27C arts-set, then for each
// non-zero slot loads the CArtsParam record (getArtsParamByIdx), copies the
// name, fills the typed fields from the bdat columns, dispatches the +0x84
// record vtable slot 2 (+0x8) for slots with (u16)(unk3C - 1) <= 1 and
// unk44 == 0, accumulates the +0x78 flag bits (0x40000000 always,
// 0x80000000 for unk42 == 1) and scales the +0x2C gauge by the 0x8000 bit.
void cf::CfObjectEne::loadArtsSet() {
    Bdat_GetTable_AA34();
    BdatHeader* bdat = getFP(mObjectName);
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

    Bdat_GetTable_AA34();
    BdatHeader* bdat2 = getFP("ene_arts");
    for (int i = 0; i < 8; i++) {
        int slot = getArtsSlotByFlatIdx(getArtsSet(), (s16)i);
        if (slot == 0) continue;
        cf::CArtsParam* arts = getArtsSet()->getArtsParamByIdx(i);
        arts->mName = getBdatStringColumnValue(bdat2, "name", slot).str;
        arts->unk78 = getBdatStringColumnValue(bdat2, "flag", slot).w;
        arts->unk2C = (f32)getBdatStringColumnValue(bdat2, "cast", slot).b / 10.0f;
        u8 e5 = getBdatStringColumnValue(bdat2, "recast", slot).b;
        if (e5 == 0xFF) {
            arts->unk30 = 10000.0f;
        } else {
            e5 = getBdatStringColumnValue(bdat2, "recast", slot).b;
            arts->unk30 = (f32)e5;
        }
        arts->unk34 = (s8)getBdatStringColumnValue(bdat2, "tp", slot).b;
        arts->unk36 = (s8)getBdatStringColumnValue(bdat2, "dex", slot).b;
        arts->unk38[0] = getBdatStringColumnValue(bdat2, "rate1", slot).s;
        arts->unk38[1] = getBdatStringColumnValue(bdat2, "rate2", slot).s;
        arts->unk42 = getBdatStringColumnValue(bdat2, "arts_type", slot).b;
        u8 a2b = getBdatStringColumnValue(bdat2, "lv", slot).b;
        if (a2b != 0)
            arts->unk2A = getBdatStringColumnValue(bdat2, "lv", slot).b;
        arts->unk3C = getBdatStringColumnValue(bdat2, "atk_type", slot).b;
        arts->unk40 = getBdatStringColumnValue(bdat2, "elem", slot).b;
        arts->unk43 = getBdatStringColumnValue(bdat2, "dmg_type", slot).b;
        arts->unk44 = getBdatStringColumnValue(bdat2, "dmg_time", slot).b;
        arts->unk46 = 0;
        // simple attack classes (field_0x3C in {0,1}) without the 0x44 flag are
        // initialized through the record vtable and skipped
        if ((arts->unk3C == cf::CAttackParam::ARTS_ATK_TYPE_1 || arts->unk3C == cf::CAttackParam::ARTS_ATK_TYPE_2) && arts->unk44 == 0) {
            arts->clearArtsRecord();
            continue;
        }
        arts->unk58 = getBdatStringColumnValue(bdat2, "kb_type", slot).b;
        arts->unk5A = getBdatStringColumnValue(bdat2, "kb_lv", slot).b;
        arts->unk5C = getBdatStringColumnValue(bdat2, "tgt", slot).b;
        arts->unk5E = getBdatStringColumnValue(bdat2, "range_type", slot).b;
        arts->unk60 = getBdatStringColumnValue(bdat2, "range", slot).h / 100.0f +
                      getTableStats()->hitRangeNear;
        arts->unk64 = getBdatStringColumnValue(bdat2, "range_val", slot).h;
        arts->unk76 = getBdatStringColumnValue(bdat2, "act_idx", slot).b;
        arts->unk77 = getBdatStringColumnValue(bdat2, "idx", slot).b;
        arts->unk48 = getBdatStringColumnValue(bdat2, "st_type", slot).h;
        arts->unk4A = getBdatStringColumnValue(bdat2, "st_val", slot).b;
        arts->unk4C = getBdatStringColumnValue(bdat2, "st_val2", slot).b;
        arts->unk50 = (f32)getBdatStringColumnValue(bdat2, "st_time", slot).h / 10.0f;
        arts->unk54 = (f32)getBdatStringColumnValue(bdat2, "st_itv", slot).b / 10.0f;
        arts->unk66 = getBdatStringColumnValue(bdat2, "sp_cnd", slot).b;
        arts->unk67 = getBdatStringColumnValue(bdat2, "sp_proc", slot).b;
        arts->unk68 = getBdatStringColumnValue(bdat2, "sp_val1", slot).s;
        arts->unk6A = getBdatStringColumnValue(bdat2, "sp_val2", slot).s;
        arts->unk78 |= 0x40000000;
        if (arts->unk42 == 1)
            arts->unk78 |= 0x80000000;
        if (arts->unk78 & 0x8000)
            arts->unk2C *= 100.0f;
    }
}


// CfObjectEne::loadAttackSet (retail Fv; this
// in r3). Attack-set loader: reloads the bdat manager, reads the enemy bdat
// table (getFP on +0x3F14 / row +0x3F28), writes the six attack-slot ids
// (columns 0x2A7/0x2AC/0x2B1, the last three zeroed) through the primary
// vtable slot +0x288 u16 array, then for each non-zero slot loads the
// CAttackParam record (getAtkParam), copies the name, fills the typed
// fields from the bdat columns, picks the +0x60 gauge from the +0x20C rate
// (+0x48, or +0x44 when the +0x48 is 0.0f) and scales the +0x64 attack
// count by the +0x1C4 rate * ml::rad2deg.
void cf::CfObjectEne::loadAttackSet() {
    Bdat_GetTable_AA34();
    BdatHeader* bdat = getFP(this->mObjectName);
    BdatValue atk1 = getBdatStringColumnValue(bdat, "atk1", this->mDataIndex);
    getAttackSet()->setArtsId(0, atk1.h);
    BdatValue atk2 = getBdatStringColumnValue(bdat, "atk2", this->mDataIndex);
    getAttackSet()->setArtsId(1, atk2.h);
    BdatValue atk3 = getBdatStringColumnValue(bdat, "atk3", this->mDataIndex);
    getAttackSet()->setArtsId(2, atk3.h);
    getAttackSet()->setArtsId(3, 0);
    getAttackSet()->setArtsId(4, 0);
    getAttackSet()->setArtsId(5, 0);

    Bdat_GetTable_AA34();
    BdatHeader* atkTable = getFP("ene_atk");
    for (int i = 0; i < 6; i++) {
        int atkId = getAttackSet()->getArtsId(i);
        if (atkId == 0) continue;
        cf::CAttackParam* atk = getAttackSet()->getAtkParam(i);
        atk->mName = getBdatStringColumnValue(atkTable, "name", atkId).asStr();
        atk->unk78 = getBdatStringColumnValue(atkTable, "flag", atkId).h;
        atk->unk2C = 0.0f;
        atk->unk30 = 0.0f;
        atk->unk36 = (s8)getBdatStringColumnValue(atkTable, "dex", atkId).b;
        atk->unk38[0] = getBdatStringColumnValue(atkTable, "rate", atkId).b;
        atk->unk38[1] = 0;
        atk->unk42 = 0;
        atk->unk3C = getBdatStringColumnValue(atkTable, "atk_type", atkId).b;
        atk->unk40 = getBdatStringColumnValue(atkTable, "elem", atkId).b;
        atk->unk43 = 1;
        atk->unk44 = 1;
        atk->unk46 = 0;
        atk->unk58 = 0;
        atk->unk5A = 0;
        atk->unk5C = 1;
        atk->unk5E = cf::CAttackParam::ARTS_RANGE_TYPE_NORMAL;
        atk->unk60 = getTableStats()->hitRangeFar
                         ? getTableStats()->hitRangeFar
                         : getTableStats()->hitRangeNear;
        f32 angle = *getAttackAngle();
        atk->unk64 = (s16)(angle * ml::rad2deg);
        atk->unk76 = getBdatStringColumnValue(atkTable, "act_idx", atkId).b;
        atk->unk77 = getBdatStringColumnValue(atkTable, "idx", atkId).b;
    }
}



// Bdat lookup helper. Reads the u16 row id at self+0x456C
// (shifted right 4) and looks up the column value in the BDAT table returned
// by getGlobalPtr6409C. The cell is returned as a union by value: callers store
// r3 to an expression temporary and read the narrow column from it.
BdatValue cf::CfObjectEne::getEneBdatColumn(const char* column) {
    BdatValue value = getBdatStringColumnValue(cf::CfGameManager::getGlobalPtr6409C(), column,
                                       mGroupId >> 4);
    return value;
}



// Bdat lookup helper (`this` is unused; the table is the
// getGlobalWord640A4 result).
BdatValue cf::CfObjectEne::getEneBdatByIndex(const char* col, u32 index) {
    return getBdatStringColumnValue((u8*)cf::CfGameManager::getGlobalWord640A4(), col, index);
}



// Enemy drop/reward application. Guard chain (flag bit
// 0x100000, shared gmGameFlags bits 0xAFA40000, +0x3F60 target bit 8,
// primary vtable +0x2BC, CBattleManager party-count range and mode words)
// then scans the enemy bdat rows [Bdat_GetRowBase_B41C, +Bdat_GetMaxRow_B1EC) for the
// model id and channel, accumulates `scene time * sub8C + field_0x45CC`
// against the reward threshold (`reward * 30`) and applies the scaled count
// through the primary vtable +0x11C slot before clearing field_0x45CC and
// returning on the first hit.
void cf::CfObjectEne::applyEnemyReward() {
    CScn* scene;
    BdatHeader* bdat;
    if ((mActorFlags & 0x100000) != 0) return;
    if ((gmGameFlags & 0xAFA40000) != 0) return;
    if (mTarget[0] == NULL) return;
    // retail reloads the +0x3F60 (CfObjectMove::mTargetC4) target for the flag test (short-lived r4)
    if ((mTarget[0]->field4EC & 0x100) == 0) return;
    if (isDead() != 0) return;
    if (cf::CBattleManager::getInstance()->mChain.isBattleType() != 0) return;
    if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() != 0) return;
    cf::CBattleManager* bm3 = cf::CBattleManager::getInstance();
    s16 idx = bm3->unk20C8.field_0;
    if (idx != 0) return;
    s32 key = mTarget[0]->field4B0;
    int channel = gmGlobalFlag42 * 100 + gmGlobalFlag44;
    Bdat_GetTable_AA34();
    bdat = ::cf::CfBdat::spFldDmObjListFileData;
    int first = (int)Bdat_GetRowBase_B41C(bdat);
    int endRow = first + (int)Bdat_GetMaxRow_B1EC(bdat);
    for (int row = first; row < endRow; row++) {
        u8 material = getBdatStringColumnValue(bdat, "mat_no", row).b;
        if (material != key) continue;
        if (channel != getBdatStringColumnValue(bdat, "map", row).h) continue;
        u8 interval = getBdatStringColumnValue(bdat, "interval", row).b;
        scene = gmScene;
        field_0x45cc += scene->getFrameDelta() * getActSpeed();
        if (field_0x45cc >= (f32)(interval * 30)) {
            f32 damage = getBdatStringColumnValue(bdat, "dmg", row).b;
            f32 amount = 0.01f * (damage * getMaxHp());
            if (amount) {
                amount = (f32)(s32)amount;
                if (amount == 0.0f) amount = 1.0f;
                addHp(-amount);
            }
            field_0x45cc = 0.0f;
        }
        return;
    }
}

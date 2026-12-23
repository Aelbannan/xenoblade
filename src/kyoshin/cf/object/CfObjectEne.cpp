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
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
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
    if (obj != 0 && (obj->unk64 & 0x4) != 0) {
        return static_cast<cf::CfObjectEne*>(obj);
    }
    return 0;
}

namespace cf {

// us-800ae154. The CfResReloadImpl child is handed the CfObjectMove
// subobject (the upcast carries the retail null guard).
CfObjectEne::CfObjectEne()
    : field_0x45c0(0), field_0x45c6(0), field_0x45c8(0), field_0x45ca(0), field_0x45cc(0.0f) {
    mSubObjB0 = new (CfRes_getAllocHandle()) cf::CfResReloadImpl(static_cast<CfObjectMove*>(this));
}


// us-800ae320: releases the enemy-gimmick binding (retail calls the getter
// twice) and the move targets; the base destructors follow inline.
CfObjectEne::~CfObjectEne() {
    if (getUnk80664658() != 0) {
        getUnk80664658()->unbindEnemyActor(this);
    }
    CfObject_releaseMoveTargets();
}

} // namespace cf


// us-800ae3f8: slot 0x58 (initialise). Runs the CfObjectModel step, enables
// the point, raises three actor flags and seeds the +0x44A8 collision region.
int cf::CfObjectEne::CfObject_initialize(CfObjectImpl* impl) {
    CfObjectModel::CfObject_initialize(impl);
    setPointEnabled(1);
    setModelDisplayFlag(1);
    dispatchItemLoad(0x100000);
    dispatchItemLoad(0x08000000);
    dispatchItemLoad(0x10000000);
    CfObjectMove_setRegionAttached(&static_cast<CfObjectMove&>(*this), 1);
    CColiNode* coli = &mColi;
    coli->SetMoveVec2(0, 0.6f, 1.8f);
    coli->mLevel = 0xC8;
    return 1;
}

// Level-table column names; CObjectParam_UnkVirtualFunc4 patches the digit at
// [3] of both with the enemy's level-set letter before the lookups.

// us-800ae4a0: CfObjectEne::updateEnemyBattleState (retail Fv; this in r3). Probes
// the +0x4 sub-object's actor id (vtable +0x30 first word) against
// testActorStatus masks 0x803/0xE; on the clean path runs the +0x8 CBattleState
// subobject slot +0x14 when isBattleStatusActive(&+0x8, 0x35) is clear, else runs
// applyEnemyReward and slot +0x20. Then accumulates `scene time * sub8C` into
// CActorParam_updateTick, and when the game-manager bit 0x100 is set applies the
// +0x3F34 target's bit-0x80000000 flag + subobject slots +0x80/+0x64, else
// runs the CfObjectMove subobject's CfObject_runMoveUpdate (UVF4 / +0x60).
void cf::CfObjectEne::CfObject_UnkVirtualFunc4() {
    // CActorState::unk4 = the CfObjectMove state sub-object (this+0x3E9C).
    u32 wordA = *CActorState::unk4->getStateData();
    u32 wordB;
    if (testActorStatus(this, &wordA, 0x803) == 0 &&
        ((wordB = *CActorState::unk4->getStateData()),
         testActorStatus(this, &wordB, 0xE)) == 0) {
        if (CBattleState_isStatusActive(0x35) == 0) {
            CBattleState_setBattleParam(0x35);
        }
    } else {
        applyEnemyReward();
        if (CBattleState_isStatusActive(0x35) != 0) {
            CBattleState_clearStatusId(0x35);
        }
    }
    // the scene-time source is loaded before the UVF15 call (retail r31)
    ::CScn* sceneTimeSrc = gmScene;
    f32 sub = this->CfObject_getMoveSpeedRate();
    // retail multiplies as time * sub
    f32 t = sceneTimeSrc->getFrameDelta();
    f32 f = t * sub;
    CActorParam_updateTick(1, f);
    u32 wordC;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) != 0 &&
        ((wordC = *CActorState::unk4->getStateData()),
         testActorStatus(this, &wordC, 0x1)) == 0) {
        CScnItemModelNw4r* p = this->mSubObj98;
        if (p != 0)
            p->flags7A4.set(0x80000000);
        this->CfObject_refreshSubB0();
        this->CfObject_updateMoveRate();
    } else {
        // retail: direct bl to the concrete implementation (not a vdispatch)
        CfObjectMove::CfObject_UnkVirtualFunc4();
    }
}



// us-800ae674: CfObjectEne::loadEnemyParams (retail Fv; this in r3). Full
// enemy-parameter setup from two bdat tables. The row id (+0x3F28) is
// RE-LOADED before every column read (the bdat calls may modify it - retail
// emits one lhz per call), so it is never cached in a local.
void cf::CfObjectEne::CObjectParam_UnkVirtualFunc4() {
    static char* sLvCol = "ene1Lv";
    static char* sScaleCol = "ene1Scale";
    BdatHeader* bdatArts = ::cf::CfBdat::spBtlEneListFileData;
    BdatHeader* levelTable;
    BdatHeader* bdat = getFP(this->mObjectName);
    // +0x3E9C CfObjectMove: slot +0x3C = CObjectParam_setObjectName.
    CObjectParam_setObjectName(
        getBdatStringColumnValue(bdatArts, "name", this->unk8C_3).str);
    this->CActorParam_setEnemyType(getBdatStringColumnValue(bdat, "size", this->unk8C_3).b);
    this->CActorParam_propagateScale(getBdatStringColumnValue(bdat, "scale", this->unk8C_3).b / 10.0f);
    this->CActorParam_setActorType(getBdatStringColumnValue(bdat, "family", this->unk8C_3).b);
    this->unk15F0 = getBdatStringColumnValue(bdat, "named", this->unk8C_3).b;
    u32 flags = this->unk3374 | getBdatStringColumnValue(bdat, "flag", this->unk8C_3).w;
    this->unk3374 = flags;
    if (!(flags & 0x800)) {
        int moveSpeed;
        int runSpeed;
        moveSpeed = getBdatStringColumnValue(bdat, "move_speed", this->unk8C_3).b;
        CfObjectMove_recordMoveValue(moveSpeed);
        runSpeed = getBdatStringColumnValue(bdat, "run_speed", this->unk8C_3).b;
        CfObject_setMoveValue(runSpeed);
        CfObject_setMoveScale(1.0f);
        if (moveSpeed == 0 || runSpeed == 0) this->unk3374 |= 0x1000;
    }
    this->CActorParam_setParam161C(getBdatStringColumnValue(bdat, "detects", this->unk8C_3).b);
    this->CActorParam_setFlag1628(getBdatStringColumnValue(bdat, "assist", this->unk8C_3).b != 0);
    this->CActorParam_setGaugeFloat(getBdatStringColumnValue(bdat, "search_range", this->unk8C_3).h);
    f32 searchAngle = getBdatStringColumnValue(bdat, "search_angle", this->unk8C_3).h;
    this->CActorParam_setGauge1624(searchAngle * ml::deg2rad);
    this->CActorParam_setGaugeFlagA(1);
    this->CActorParam_setGaugeFlagB(1);
    this->CActorParam_setGaugeRateA(4.0f);
    this->CActorParam_setGaugeRateB(4.0f);
    this->CActorParam_setMoveRate(2.0f * (ml::pi / 3.0f));
    this->unk1648 |= getBdatStringColumnValue(bdat, "faint_grd", this->unk8C_3).b;
    this->unk164A |= getBdatStringColumnValue(bdat, "down_grd", this->unk8C_3).b;
    this->unk164C |= getBdatStringColumnValue(bdat, "elem_tol_dir", this->unk8C_3).h;
    // +0x8 CBattleState: slots +0x7C/+0x84 = UnkVirtualFunc30/32.
    CBattleState_addStatusBits4(getBdatStringColumnValue(bdat, "anti_state", this->unk8C_3).h);
    CBattleState_addStatusBits6(getBdatStringColumnValue(bdat, "resi_state", this->unk8C_3).h);
    if (getBdatStringColumnValue(bdat, "front_angle", this->unk8C_3).b != 0) {
        this->CActorParam_setHitRange((ml::pi / 180.0f) * getBdatStringColumnValue(bdat, "front_angle", this->unk8C_3).b);
    }
    cf::CActorParam_UnkStruct3* g = this->CActorParam_getArtsDataBlock();
    g->field_00 = getBdatStringColumnValue(bdat, "lv", this->unk8C_3).b;
    f32 w = (f32)(s32)(getBdatStringColumnValue(bdat, "hp", this->unk8C_3).h * 100);
    g->field_10 = w;
    g->field_04 = w;
    g->field_0C = 0.0f;
    g->field_18 = 100.0f;
    g->field_1C = getBdatStringColumnValue(bdat, "str", this->unk8C_3).s;
    g->field_1E = getBdatStringColumnValue(bdat, "agi", this->unk8C_3).s;
    g->field_20 = getBdatStringColumnValue(bdat, "eth", this->unk8C_3).s;
    g->field_40 = getBdatStringColumnValue(bdat, "delay", this->unk8C_3).b / 10.0f;
    g->field_44 = getBdatStringColumnValue(bdat, "hit_range_near", this->unk8C_3).h / 100.0f;
    g->field_48 = getBdatStringColumnValue(bdat, "hit_range_far", this->unk8C_3).h / 100.0f;
    g->field_56 = getBdatStringColumnValue(bdat, "dbl_atk", this->unk8C_3).b;
    g->field_57 = getBdatStringColumnValue(bdat, "cnt_atk", this->unk8C_3).b;
    g->field_60 = getBdatStringColumnValue(bdat, "elem_phx", this->unk8C_3).b;
    g->field_62 = getBdatStringColumnValue(bdat, "elem_eth", this->unk8C_3).b;
    // three redundant column reads follow; the first feeds the +0x73 byte from
    // the raw return (clrlwi 28), the next two are dead with constant stores
    g->unk70[3].unk0 = (u8)(getBdatStringColumnValue(bdat, "elem_tol", this->unk8C_3).w & 0xF);
    getBdatStringColumnValue(bdat, "elem_tol", this->unk8C_3);
    g->unk70[0].unk0 = 0;
    getBdatStringColumnValue(bdat, "elem_tol", this->unk8C_3);
    g->unk70[2].unk0 = 0;
    this->unk1629 = 0;
    this->unk162A = 0;
    this->unk162B = 3;
    this->unk162C = 7;
    int level = mGroupId >> 4;
    int grade = mGroupId & 0xF;
    if (level != 0) {
        // Both column names end in the grade digit.
        sLvCol[3] = grade + '0';
        sScaleCol[3] = grade + '0';
        levelTable = static_cast<BdatHeader*>(gpBdatFetchCache);
        s8 levelUp = (s8)getBdatStringColumnValue(levelTable, sLvCol, (u16)level).b;
        s8 scaleUp = getBdatStringColumnValue(levelTable, sScaleCol, (u16)level).b;
        u8 baseScale = getBdatStringColumnValue(bdat, "scale", this->unk8C_3).b;
        int hpUp = getBdatStringColumnValue(bdat, "Lv_up_hp", this->unk8C_3).h;
        int strUp = getBdatStringColumnValue(bdat, "Lv_up_str", this->unk8C_3).h;
        int agiUp = getBdatStringColumnValue(bdat, "Lv_up_agi", this->unk8C_3).h;
        int ethUp = getBdatStringColumnValue(bdat, "Lv_up_eth", this->unk8C_3).h;
        int scale = baseScale + scaleUp;
        // Unique monsters (ene_type bit 0x20) take the scale unreduced.
        if (getBdatStringColumnValue(levelTable, "ene_type", (u16)level).b & 0x20) {
            CActorParam_propagateScale(scale);
        } else {
            CActorParam_propagateScale(0.1f * scale);
        }
        g->field_00 += levelUp;
        g->field_04 += (f32)levelUp * (f32)hpUp;
        g->field_1C += (f32)levelUp * (f32)strUp;
        g->field_1E += (f32)levelUp * (f32)agiUp;
        g->field_20 += (f32)levelUp * (f32)ethUp;
        if (g->field_00 < 1) g->field_00 = 1;
        if (g->field_04 < 1.0f) g->field_04 = 1.0f;
        if (g->field_1C < 1) g->field_1C = 1;
        if (g->field_1E < 1) g->field_1E = 1;
        if (g->field_20 < 1) g->field_20 = 1;
        g->field_10 = g->field_04;
    } else {
        this->CActorParam_propagateScale(0.1f * (f32)(s32)getBdatStringColumnValue(bdat, "scale", this->unk8C_3).b);
        this->unk64 |= 0x04000000;
    }
    u32 growRow = g->field_00;
    if (growRow > 99) growRow = 99;
    BdatHeader* growTable = ::cf::CfBdat::spBtlGrowListFileData;
    u32 baseExp = getBdatStringColumnValue(growTable, "en_exp", growRow).h;
    u32 baseAp = getBdatStringColumnValue(growTable, "en_ap", growRow).h;
    int expRate = getBdatStringColumnValue(bdat, "exp", this->unk8C_3).s + 10;
    baseExp = baseExp * expRate / 10;
    baseAp = baseAp * expRate / 10;
    this->unk1604 = baseExp;
    this->unk1608 = baseAp;
    this->unk1634 = getBdatStringColumnValue(bdat, "spike_elem", this->unk8C_3).b;
    if (this->unk1634 != 0) {
        int kind = getBdatStringColumnValue(bdat, "spike_type", this->unk8C_3).b;
        this->unk1638 = getBdatStringColumnValue(bdat, "spike_range", this->unk8C_3).b;
        this->unk163C = getBdatStringColumnValue(bdat, "spike_dmg", this->unk8C_3).b * 10;
        this->unk1640 = getBdatStringColumnValue(bdat, "spike_state", this->unk8C_3).b;
        this->unk1644 = getBdatStringColumnValue(bdat, "spike_state_val", this->unk8C_3).b;
        if (kind == 2) this->unk1634 = this->unk1634 + 5;
        if (kind == 3) this->unk1634 = this->unk1634 + 10;
        if (!(this->unk3374 & 0x40000)) {
            cf::CfEneSetupBuf bufa;
            std::memset(&bufa, 0, 0x34);
            bufa.field_0x0 = this->field_0x74;
            bufa.field_0x4 = 0;
            bufa.field_0xC = (u16)this->unk1634;
            bufa.field_0x10 = this->unk163C;
            bufa.field_0x14 = (u16)this->unk1638;
            bufa.field_0x16 = (u16)this->unk1640;
            bufa.field_0x18 = (u16)this->unk1644;
            bufa.field_0x20 = 0.0f;
            bufa.field_0x8 = 0x2000;
            bufa.field_0x30 = 1;
            CBattleState_enterStatusEntry(
                (cf::CBattleStateEntry*)&bufa);
        }
    }
    int limit = getBdatStringColumnValue(bdat, "limit", this->unk8C_3).b;
    if (limit != 0) {
        cf::CfEneSetupBuf bufb;
        std::memset(&bufb, 0, 0x34);
        bufb.field_0x0 = this->field_0x74;
        bufb.field_0x4 = 0;
        bufb.field_0xC = 0xC3;
        bufb.field_0x10 = limit;
        bufb.field_0x20 = 0.0f;
        CBattleState_enterStatusEntry(
            (cf::CBattleStateEntry*)&bufb);
    }
    this->unk3370 = getBdatStringColumnValue(bdat, "drop_vlb", this->unk8C_3).h;
    this->CActorParam_copyArtsBlock17E4(this->CActorParam_getArtsDataBlock());
    CActorParam_UnkVirtualFunc167();
    CActorParam_UnkVirtualFunc166();
    this->initEnemyBdatParams();
    if (this->unk3374 & 0x80000) {
        this->mFlags68 |= 0x20000000;
    }
    // retail calls the getter twice (test + argument)
    if (getUnk80664658() != 0) {
        getUnk80664658()->bindEnemyActor(this);
    }
}



// Wave-62: CActorParam_setEnemyType (+0xE4) / setActorType (+0xDC) base
// impls. Free-function Fv forms keep the Unk linker names that hand-built
// tables / CREvtModel reference.
void cf::CActorParam::CActorParam_setEnemyType(u32 val) { this->unk15E4 = val; }



void cf::CActorParam::CActorParam_setActorType(u32 val) { this->unk15EC = val; }



void cf::CfObjectMove::CfObject_setMoveScale(float val) { this->mField6EC = val; }



// Wave-62: CActorParam_setParam161C / setFlag1628 / setGauge1624 / setHitRange
// base impls. Free-function Fv forms keep the Unk linker names.
void cf::CActorParam::CActorParam_setParam161C(u32 val) { this->unk161C = val; }



void cf::CActorParam::CActorParam_setFlag1628(u8 val) {
    this->unk1628 = val;
}



void cf::CActorParam::CActorParam_setGauge1624(float val) { this->unk1624 = val; }



void cf::CActorParam::CActorParam_setHitRange(float val) { this->unk1630 = val; }



void cf::CActorParam::CActorParam_UnkVirtualFunc98(const cf::CActorParam_UnkStruct3* src) {
    this->unk17E4 = *src;
}



// us-800af534: CfObjectEne::initEnemyBdatParams (retail Fv; this in r3). Resets
// the bdat manager, reads the enemy bdat column value (getFP on the
// +0x3F14 name, row id at +0x3F28), multiplies it by the vtable +0xF0
// result and the 0x806669B0 scale, feeds the vtable +0xD4 slot, runs the
// primary vtable +0x288 slot six times and resets the +0x3380 CAIAction
// subobject (aiResetTables / aiInstallArts).
void cf::CfObjectEne::initEnemyBdatParams() {
    Bdat_GetTable_AA34();
    BdatValue col = getBdatStringColumnValue(getFP(this->mObjectName),
                                     "chest_height",
                                     this->unk8C_3);
    f32 base = this->CActorParam_getSubScale();
    f32 scaled = 0.01f * (f32)col.h;
    this->CActorParam_setStatScale(scaled * base);
    for (int i = 0; i < 6; i++)
        this->CActorParam_getArtsSlotIds();
    resetEntries();
    installArts(0, 0);
}



// us-800af614: CfObjectEne::CActorParam_UnkVirtualFunc166 (retail Fv; this
// in r3). Arts-set loader: reloads the bdat manager, reads the enemy bdat
// information table, writes the eight arts-slot ids (columns 0x1A7..0x1D1,
// step 6) through the primary vtable slot +0x27C arts-set, then for each
// non-zero slot loads the CArtsParam record (getArtsParamByIdx), copies the
// name, fills the typed fields from the bdat columns, dispatches the +0x84
// record vtable slot 2 (+0x8) for slots with (u16)(unk3C - 1) <= 1 and
// unk44 == 0, accumulates the +0x78 flag bits (0x40000000 always,
// 0x80000000 for unk42 == 1) and scales the +0x2C gauge by the 0x8000 bit.
void cf::CfObjectEne::CActorParam_UnkVirtualFunc166() {
    Bdat_GetTable_AA34();
    BdatHeader* bdat = getFP(mObjectName);
    BdatValue arts1 = getBdatStringColumnValue(bdat, "arts1", unk8C_3);
    CActorParam_getArtsSet()->setArtsSlotByIdx(arts1.h, 0);
    BdatValue arts2 = getBdatStringColumnValue(bdat, "arts2", unk8C_3);
    CActorParam_getArtsSet()->setArtsSlotByIdx(arts2.h, 1);
    BdatValue arts3 = getBdatStringColumnValue(bdat, "arts3", unk8C_3);
    CActorParam_getArtsSet()->setArtsSlotByIdx(arts3.h, 2);
    BdatValue arts4 = getBdatStringColumnValue(bdat, "arts4", unk8C_3);
    CActorParam_getArtsSet()->setArtsSlotByIdx(arts4.h, 3);
    BdatValue arts5 = getBdatStringColumnValue(bdat, "arts5", unk8C_3);
    CActorParam_getArtsSet()->setArtsSlotByIdx(arts5.h, 4);
    BdatValue arts6 = getBdatStringColumnValue(bdat, "arts6", unk8C_3);
    CActorParam_getArtsSet()->setArtsSlotByIdx(arts6.h, 5);
    BdatValue arts7 = getBdatStringColumnValue(bdat, "arts7", unk8C_3);
    CActorParam_getArtsSet()->setArtsSlotByIdx(arts7.h, 6);
    BdatValue arts8 = getBdatStringColumnValue(bdat, "arts8", unk8C_3);
    CActorParam_getArtsSet()->setArtsSlotByIdx(arts8.h, 7);

    Bdat_GetTable_AA34();
    BdatHeader* bdat2 = getFP("ene_arts");
    for (int i = 0; i < 8; i++) {
        int slot = getArtsSlotByFlatIdx(CActorParam_getArtsSet(), (s16)i);
        if (slot == 0) continue;
        cf::CArtsParam* arts = CActorParam_getArtsSet()->getArtsParamByIdx(i);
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
        u16 w246 = getBdatStringColumnValue(bdat2, "range", slot).h;
        f32 rateBonus = CActorParam_getArtsDataBlock()->field_44;
        arts->unk60 = (f32)w246 / 100.0f + rateBonus;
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


// us-800afd5c: CfObjectEne::CActorParam_UnkVirtualFunc167 (retail Fv; this
// in r3). Attack-set loader: reloads the bdat manager, reads the enemy bdat
// table (getFP on +0x3F14 / row +0x3F28), writes the six attack-slot ids
// (columns 0x2A7/0x2AC/0x2B1, the last three zeroed) through the primary
// vtable slot +0x288 u16 array, then for each non-zero slot loads the
// CAttackParam record (getAtkParam), copies the name, fills the typed
// fields from the bdat columns, picks the +0x60 gauge from the +0x20C rate
// (+0x48, or +0x44 when the +0x48 is 0.0f) and scales the +0x64 attack
// count by the +0x1C4 rate * ml::rad2deg.
void cf::CfObjectEne::CActorParam_UnkVirtualFunc167() {
    Bdat_GetTable_AA34();
    BdatHeader* levelTable;
    BdatHeader* bdat = getFP(this->mObjectName);
    BdatValue atk1 = getBdatStringColumnValue(bdat, "atk1", this->unk8C_3);
    CActorParam_getArtsSlotIds()->setArtsId(0, atk1.h);
    BdatValue atk2 = getBdatStringColumnValue(bdat, "atk2", this->unk8C_3);
    CActorParam_getArtsSlotIds()->setArtsId(1, atk2.h);
    BdatValue atk3 = getBdatStringColumnValue(bdat, "atk3", this->unk8C_3);
    CActorParam_getArtsSlotIds()->setArtsId(2, atk3.h);
    CActorParam_getArtsSlotIds()->setArtsId(3, 0);
    CActorParam_getArtsSlotIds()->setArtsId(4, 0);
    CActorParam_getArtsSlotIds()->setArtsId(5, 0);

    Bdat_GetTable_AA34();
    BdatHeader* atkTable = getFP("ene_atk");
    for (int i = 0; i < 6; i++) {
        u16 atkId = CActorParam_getArtsSlotIds()->getArtsId(i);
        if (atkId == 0) continue;
        cf::CAttackParam* atk = CActorParam_getArtsSlotIds()->getAtkParam(i);
        char* name = getBdatStringColumnValue(atkTable, "name", atkId).str;
        atk->mName = name;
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
        atk->unk60 = CActorParam_getArtsDataBlock()->field_48
                         ? CActorParam_getArtsDataBlock()->field_48
                         : CActorParam_getArtsDataBlock()->field_44;
        f32 angle = *CActorParam_getMoveRate();
        atk->unk64 = (s16)(angle * ml::rad2deg);
        atk->unk76 = getBdatStringColumnValue(atkTable, "act_idx", atkId).b;
        atk->unk77 = getBdatStringColumnValue(atkTable, "idx", atkId).b;
    }
}



// us-800b00b0: bdat lookup helper. Reads the u16 row id at self+0x456C
// (shifted right 4) and looks up the column value in the BDAT table returned
// by getGlobalPtr6409C. The cell is returned as a union by value: callers store
// r3 to an expression temporary and read the narrow column from it.
BdatValue cf::CfObjectEne::getEneBdatColumn(const char* column) {
    BdatValue value = getBdatStringColumnValue(cf::CfGameManager::getGlobalPtr6409C(), column,
                                       mGroupId >> 4);
    return value;
}



// us-800b00f8: bdat lookup helper (`this` is unused; the table is the
// getGlobalWord640A4 result).
BdatValue cf::CfObjectEne::getEneBdatByIndex(const char* col, u32 index) {
    return getBdatStringColumnValue((u8*)cf::CfGameManager::getGlobalWord640A4(), col, index);
}



// us-800b013c: enemy drop/reward application. Guard chain (flag bit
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
    if ((unk3374 & 0x100000) != 0) return;
    if ((gmGameFlags & 0xAFA40000) != 0) return;
    if (mTarget[0] == NULL) return;
    // retail reloads the +0x3F60 (CfObjectMove::mTargetC4) target for the flag test (short-lived r4)
    if ((mTarget[0]->field4EC & 0x100) == 0) return;
    if (CActorParam_isBattleLocked() != 0) return;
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
        field_0x45cc += scene->getFrameDelta() * CfObject_getMoveSpeedRate();
        if (field_0x45cc >= (f32)(interval * 30)) {
            f32 damage = getBdatStringColumnValue(bdat, "dmg", row).b;
            f32 amount = 0.01f * (damage * CActorParam_getDamageScale());
            if (amount) {
                amount = (f32)(s32)amount;
                if (amount == 0.0f) amount = 1.0f;
                CActorParam_addHp(-amount);
            }
            field_0x45cc = 0.0f;
        }
        return;
    }
}















void* cf::CBattleState::CBattleState_getStagingRecord(unsigned long index) {
    return &this->unk152C.entries[index];
}



cf::CBattleStateArtsTable* cf::CBattleState::CBattleState_getStatusBlock() { return &this->unk152C; }



cf::CBattleStateEntryList* cf::CBattleState::CBattleState_getEntryArray() { return &this->mStatus; }







// us-800b0404: retail copies 0x1520 bytes (0x2a4 * 8) from src to this->mStatus.entries
// (offset 0x8) with a counted lwzu/stwu loop - full struct assignment of the
// 0x1520-byte block at CBattleState+0x8.
void cf::CBattleState::CBattleState_copyStatusEntries(const cf::CBattleStateEntryList* src) {
    mStatus = *src;
}



cf::CBattleStateEntry* cf::CBattleState::CBattleState_getStatusEntry(int index) {
    return this->CBattleState_readStatusSlot(index);
}



cf::CBattleStateEntry* cf::CBattleState::CBattleState_getEventEntry(int index) {
    return this->CBattleState_getEventSlot(index);
}



cf::CBattleStateEntry* cf::CBattleState::CBattleState_fetchStatusEntry(int index) {
    return this->CBattleState_fetchStatusSlot(index);
}



// UVF13 is Fi; keep r4 live into the callee (0x10-byte bctr).
cf::CBattleStateEntry* cf::CBattleState::CBattleState_getEntryByIndex(int index) {
    return this->CBattleState_getStatusSlot(index);
}



void cf::CActorParam::CActorParam_UnkVirtualFunc181(u32 val) { this->unk2A80 = val; }



int cf::CActorParam::CActorParam_UnkVirtualFunc178() { return 0; }



void cf::CActorParam::CActorParam_UnkVirtualFunc173() {}



u32 cf::CActorParam::CActorParam_UnkVirtualFunc172() { return this->unk3370; }



float cf::CActorParam::CActorParam_UnkVirtualFunc171() { return this->unk1630; }



float cf::CActorParam::CActorParam_UnkVirtualFunc170() {
    // ml::pi declared (const form) in CfObjectEne.hpp / CChain.hpp
    return ml::pi - this->unk1630;
}



float cf::CActorParam::CActorParam_UnkVirtualFunc169() { return this->unk1630; }



u16* cf::CActorParam::CActorParam_getActorModeFlags() { return &this->unk164A; }



u16* cf::CActorParam::CActorParam_UnkVirtualFunc163() { return &this->unk1648; }



u32 cf::CActorParam::CActorParam_UnkVirtualFunc162() { return this->unk336C; }



void cf::CActorParam::CActorParam_UnkVirtualFunc161(u32 val) { this->unk336C = val; }



const CTensionGauge* cf::CActorParam::CActorParam_getTensionGauge() const { return &this->mTension; }



// us-800b04d0: zeroes the 8-entry CActorParam_UnkStruct5 array at 0x1928.
// Retail is fully unrolled (48 straight stores: the u32 slot then the five
// floats, in the init() order unk14/unk4/unk0/unkC/unk8/unk10 per entry), so
// the 8 explicit init() calls are kept instead of a counted loop.
// Wave-62: override of CActorParam_resetGaugeEntries (+0x2E4). Free-function
// Fv form keeps the Unk linker name that hand-built tables / CREvtModel
// reference; the renamed member decl serves call-site codegen.
void cf::CActorParam::CActorParam_resetGaugeEntries() {
    this->unk1928.mEntries[0].init();
    this->unk1928.mEntries[1].init();
    this->unk1928.mEntries[2].init();
    this->unk1928.mEntries[3].init();
    this->unk1928.mEntries[4].init();
    this->unk1928.mEntries[5].init();
    this->unk1928.mEntries[6].init();
    this->unk1928.mEntries[7].init();
}



// us-800b059c: block-copies a whole 8-entry hate table into unk1928
// (retail counted lwzu/stwu loop, 0xC0 bytes from table+0).
void cf::CActorParam::CActorParam_UnkVirtualFunc146(const cf::CActorParamHateTable* table) {
    this->unk1928 = *table;
}



void* cf::CActorParam::CActorParam_UnkVirtualFunc145(unsigned long idx) {
    return &this->unk1928.mEntries[idx];
}



cf::CActorParamHateTable* cf::CActorParam::CActorParam_UnkVirtualFunc147() { return &this->unk1928; }



u32 cf::CActorParam::CActorParam_UnkVirtualFunc139() { return this->unk2A80; }



// Wave-62: override of CActorParam_resetStatsSlot (+0x2AC). Free-function
// Fv form keeps the Unk linker name that hand-built tables / CREvtModel
// reference; the renamed member decl serves call-site codegen.
void cf::CActorParam::CActorParam_resetStatsSlot() {
    this->unk3354 = 0;
}

int cf::CActorParam::CActorParam_getStatsSlot() {
    return this->unk3354;
}



cf::CActorParam_UnkStruct1* cf::CActorParam::CActorParam_getStagingStats() { return &this->unk31DC; }

cf::CActorParam_UnkStruct1* cf::CActorParam::CActorParam_getStatsEntry(int index) { return &this->unk2A84[index]; }



cf::CActorParamStatusTable* cf::CActorParam::CActorParam_UnkVirtualFunc128() { return this->unk15E0; }



cf::CAttackSet* cf::CActorParam::CActorParam_getAtkSetBlock() { return &this->mAttackSet; }



 // getAtkSetBlock +0x284

// us-800b0620: CActorParam::copyAtkSetBlock (virtual +0x280): the implicit
// CAttackSet::operator= (header block, then each CAttackParam memberwise:
// FixStr name, typed fields, vptr skipped).
void cf::CActorParam::CActorParam_copyAtkSetBlock(const cf::CAttackSet* src) {
    this->mAttackSet = *src;
}



cf::CArtsSet* cf::CActorParam::CActorParam_getArtsSetBlock() { return &this->mArtsSet; }



 // getArtsSetBlock +0x278

// us-800b07e8: CActorParam::copyArtsSetBlock (virtual +0x274): the implicit
// CArtsSet::operator= (_sArtsSet header, then the 24 CArtsParam records).
void cf::CActorParam::CActorParam_copyArtsSetBlock(const cf::CArtsSet* src) {
    this->mArtsSet = *src;
}



int cf::CActorParam::CActorParam_UnkVirtualFunc111() {
    return this->unk17E4.field_58;
}



u32 cf::CActorParam::CActorParam_UnkVirtualFunc110() {
    return this->unk17E4.field_57;
}



u32 cf::CActorParam::CActorParam_UnkVirtualFunc109() {
    return this->unk17E4.field_56;
}



void cf::CActorParam::CActorParam_UnkVirtualFunc108(u8 val) {
    this->unk17E4.field_57 = val;
}



void cf::CActorParam::CActorParam_UnkVirtualFunc107(u8 val) {
    this->unk17E4.field_56 = val;
}



void cf::CActorParam::CActorParam_UnkVirtualFunc105(float val) { this->unk15FC = val; }



float* cf::CActorParam::CActorParam_UnkVirtualFunc104() { return &this->unk15FC; }




// Wave-62: override of CActorParam_refreshBattleAction (+0x230). Free-function
// Fv form keeps the Unk linker name that hand-built tables / CREvtModel
// reference; the renamed member decl serves call-site codegen.
void cf::CActorParam::CActorParam_refreshBattleAction() {
    this->unk15FC = 0.0f;
}



cf::CActorParam_UnkStruct4* cf::CActorParam::CActorParam_getBonusStats() { return &this->unk18D4; }



cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_getBaseStats() { return &this->unk185C; }




cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_UnkVirtualFunc99() { return &this->unk17E4; }



cf::CActorParam_UnkStruct4* cf::CActorParam::CActorParam_UnkVirtualFunc97() { return &this->unk1792; }



cf::CActorParam_UnkStruct4* cf::CActorParam::CActorParam_getArtsSyncBlock() { return &this->unk1740; }



cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_getStatusSyncBlock() { return &this->unk16C8; }



cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_UnkVirtualFunc93() { return &this->unk1650; }



void cf::CActorParam::CActorParam_UnkVirtualFunc92(const cf::CActorParam_UnkStruct3* src) {
    this->unk1650 = *src;
}



// us-800b0be0: retail symbol is Fv; the real ABI passes (self, val, argA, argB).
// Forwards to Unk82(val) / Unk90(argA), then the +0x15E0 sub-object to
// CActorParamStatusTable::AddRowSp when present (flag = argB).
void cf::CActorParam::CActorParam_UnkVirtualFunc88(u32 val, u32 argA, u32 argB) {
    this->CActorParam_addSpentCurrency(val);
    this->CActorParam_addSecondCurrency(argA);
    cf::CActorParamStatusTable* table = this->unk15E0;
    if (table != NULL) {
        table->AddRowSp(table->field_0x89C, argB);
    }
}



u32 cf::CActorParam::CActorParam_getTotalCurrency() { return this->unk1600 + this->unk1604; }



float* cf::CActorParam::CActorParam_UnkVirtualFunc80() { return &this->unk17E4.field_50; }



float* cf::CActorParam::CActorParam_UnkVirtualFunc79() { return &this->unk17E4.field_48; }



void cf::CActorParam::CActorParam_UnkVirtualFunc78(float val) { this->unk17E4.field_50 = val; }



void cf::CActorParam::CActorParam_UnkVirtualFunc77(float val) { this->unk17E4.field_48 = val; }



f32* cf::CActorParam::CActorParam_UnkVirtualFunc75() { return &this->unk17E4.field_44; }



void cf::CActorParam::CActorParam_UnkVirtualFunc73(float val) { this->unk17E4.field_44 = val; }



float cf::CActorParam::CActorParam_UnkVirtualFunc72() { return this->unk17E4.field_40; }



void cf::CActorParam::CActorParam_UnkVirtualFunc71(float val) { this->unk17E4.field_40 = val; }



float cf::CActorParam::CActorParam_UnkVirtualFunc69() { return this->unk1618; }



float cf::CActorParam::CActorParam_UnkVirtualFunc66() { return this->unk1610; }



int cf::CActorParam::CActorParam_getSecondGaugeMax() { return this->unk1616; }



int cf::CActorParam::CActorParam_getSecondGauge() { return this->unk1614; }



void cf::CActorParam::CActorParam_UnkVirtualFunc59(int val) { this->unk1614 = val; }



int cf::CActorParam::CActorParam_getGaugeMax() { return this->unk160E; }



int cf::CActorParam::CActorParam_getGauge() { return this->unk160C; }



void cf::CActorParam::CActorParam_UnkVirtualFunc53(int val) { this->unk160C = val; }



float cf::CActorParam::CActorParam_UnkVirtualFunc51() { return this->unk17E4.field_0C / this->unk17E4.field_18; }



float cf::CActorParam::CActorParam_UnkVirtualFunc50() { return this->unk17E4.field_18; }



float cf::CActorParam::CActorParam_getArtsGauge() { return this->unk17E4.field_0C; }



void cf::CActorParam::CActorParam_setTensionPoints(float val) { this->unk17E4.field_0C = val; }



float cf::CActorParam::CActorParam_UnkVirtualFunc45() { return this->unk17E4.field_08 / this->unk17E4.field_14; }



float cf::CActorParam::CActorParam_UnkVirtualFunc44() { return this->unk17E4.field_14; }



float cf::CActorParam::CActorParam_UnkVirtualFunc43() { return this->unk17E4.field_08; }



// us-800b0d38: add amount to the 0x17EC gauge and clamp into
// [0.0f, field_0x17F8]. Same arg-reuse pattern as Func31
// (lfs f2,cur; lfs f0,min; fadds f1,f2,f1; lfs f2,max; stfs f1); the upper
// compare is against the max local (fcmpo f1,f2; blelr stores max when the
// value exceeds it or is unordered).
void cf::CActorParam::CActorParam_UnkVirtualFunc42(float amount) {
    float min = 0.0f;
    float cur = this->unk17E4.field_08;
    float sum = cur + amount;
    float max = this->unk17E4.field_14;
    this->unk17E4.field_08 = sum;
    if (sum < min)
        this->unk17E4.field_08 = min;
    else if (sum > max)
        this->unk17E4.field_08 = max;
}



void cf::CActorParam::CActorParam_UnkVirtualFunc41(float val) { this->unk17E4.field_08 = val; }



float cf::CActorParam::CActorParam_UnkVirtualFunc39() { return this->unk17E4.field_04 / this->unk17E4.field_10; }



// us-800b0d84: retail symbol is Fv; the real ABI passes (self, val). Scales
// val by the gauge field at 0x17F4 and tail-dispatches vtable slot +0x11C
// (CActorParam_addHp).
void cf::CActorParam::CActorParam_UnkVirtualFunc36(float val) {
    this->CActorParam_addHp(this->unk17E4.field_10 * val);
}



// us-800b0d9c: virtual slot +0x11C. Adds amount to the 0x17E8 gauge, stores
// it, rounds to the nearest int (half away from zero: (s32)(v +/- 0.5) via the
// fctiwz + s32->f32 magic pair), floors sub-1.0 results back to 0.0f, then
// clamps into [0.0f, 0x17F4].
// Same rounding tail as CActorParam_applyDamage (CfObjectActor.cpp).
void cf::CActorParam::CActorParam_addHp(float amount) {
    float v = this->unk17E4.field_04 + amount;
    this->unk17E4.field_04 = v;
    double round;
    if (v > 0.0f) {
        round = 0.5;
    } else {
        round = -0.5;
    }
    v = (float)(s32)((double)v + round);
    this->unk17E4.field_04 = v;
    if (v < 1.0f) {
        this->unk17E4.field_04 = 0.0f;
    }
    v = this->unk17E4.field_04;
    float max = this->unk17E4.field_10;
    if (v < 0.0f) {
        this->unk17E4.field_04 = 0.0f;
    } else if (v > max) {
        this->unk17E4.field_04 = max;
    }
}



float cf::CActorParam::CActorParam_UnkVirtualFunc32() { return this->unk1650.field_10; }



// us-800b0e40: add amount to the 0x1660 gauge and clamp at the 0.0f floor
// Retail emits lfs f2,cur; lfs f0,lbl(0.0f);
// fadds f1,f2,f1; stfs f1 - the floor stays in f0 and the accumulated value
// reuses the arg register. The else-if is the retail dev's always-false
// `amount > amount` guard: fcmpo cr0,f1,f1 / blelr over a redundant store
// (bclr 4,1 = branch when NOT GT keeps the tail-return shape).
void cf::CActorParam::CActorParam_UnkVirtualFunc31(float amount) {
    float min = 0.0f;
    float cur = this->unk1650.field_10;
    amount = cur + amount;
    this->unk1650.field_10 = amount;
    if (amount < min)
        this->unk1650.field_10 = min;
    else if (amount > amount)
        this->unk1650.field_10 = amount;
}



void cf::CActorParam::CActorParam_UnkVirtualFunc30(float val) { this->unk1650.field_10 = val; }



void cf::CActorParam::CActorParam_UnkVirtualFunc28(u32 val) { this->unk17E4.field_00 += val; }



void cf::CActorParam::CActorParam_UnkVirtualFunc27(u32 val) { this->unk17E4.field_00 = val; }



void cf::CActorParam::CActorParam_UnkVirtualFunc25(u32 val) { this->unk1650.field_00 += val; }



void cf::CActorParam::CActorParam_UnkVirtualFunc24(u32 val) { this->unk1650.field_00 = val; }



float cf::CActorParam::CActorParam_UnkVirtualFunc17() { return this->unk15F8; }



u8 cf::CActorParam::CActorParam_UnkVirtualFunc15() {
    return this->unk15F4[0];
}



u32 cf::CfObjectModel::CfObjectModel_getModelVisible() { return (this->mFlags68 >> 21) & 0x1u; }



u32 cf::CfObjectModel::CfObjectModel_getBindSource() { return (u32)this->field_B4; }



float cf::CfObjectModel::CfObjectModel_getModelRate() { return this->mMoveRates.z; }



float cf::CfObjectModel::CfObjectModel_getModelFloatA8() { return this->mMoveRates.y; }



u8* cf::CfObjectMove::CfObjectModel_getAnimFlags() { return this->mField704; }


u8* cf::CfObjectMove::CfObjectModel_getAnimState() { return this->mField708; }







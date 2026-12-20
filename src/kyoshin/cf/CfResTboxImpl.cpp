// Translation unit for kyoshin/cf/CfResTboxImpl
// Resource textbox implementation.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfRes.hpp"  // CfRes_getInstPtr*/getPcGridEntry (ResInfoEntry slots)
#include "kyoshin/cf/CfResTboxImpl.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"

using namespace cf;

// us-801faaf0 - constructor: base CfResObjImpl ctor, then the compiler
// stores the CfResTboxImpl vtable at +0x10.
CfResTboxImpl::CfResTboxImpl(CfObjectMove* parent) : CfResObjImpl(parent) {}

int CfResTboxImpl::ResObj_DefaultParam_C880() { return 256; }

// us-801fab34 - open test: dispatch the +0x14 vtable slot and negate the
// bool result (retail ends at the raw neg; an int return keeps the setnz
// off).
int CfResTboxImpl::ResObj_PollActive_C950() const {
    return -(int)!ResObj_IsInUse_C860();
}

// us-801fab6c - open/activate the textbox resource. Runs the parent's
// 0x17C/0x178 init slots, gates on CfGameManager state / global flags, then
// builds the textbox resources through the parent's +0x90/+0x94/+0x9C slots
// (selected by parent flag bits 0x20/0x10), clears flag bits 0x4/0x20000000,
// dispatches the +0x168 anim setter and finally runs the +0x38/+0x98
// sub-objects.
void CfResTboxImpl::ResTbox_OpenResource() {
    u32 outC;
    u32 out8;
    u8 buf64[0x44];

    field_00->CfObjectModel_releaseModelList();
    field_00->CfObjectModel_releaseModelSub();
    field_00->field_0x90 = 0;
    cf::CfObjectMove* parent = field_00;
    parent->field_0x94 = 0;
    if (cf::CfGameManager::getEffectFlagState() == 0) return;
    if (gmGameFlags & 0x100000) return;
    if (cf::CfGameManager::isSceneActive() != 0) return;
    ResInfoEntry* entry = CfRes_getInstPtr29C();
    int ok = 1;
    if (entry->field_0x2C->isInUse(entry) == 0) ok = 0;
    if (!ok) return;
    field_08 = field_08 + 1;
    mtl::MemManager::setMemInitFlag(false);
    if ((field_00->field_0x6C & 0x20) && field_00->mSubObj98 == 0) {
        u32 handle1 = ResObj_GetWork_CCBC(1);
        field_00->field_0x90 = CfRes_findEntryById(entry, handle1);
        field_00->field_0x90 =
            (u8*)CfRes_lookupStrTable((char*)field_00->field_0x90, 0, (void**)&outC);
        float anim = field_00->CfObject_getObjScale();
        CScnItemModelNw4r* obj = scnImN4BuildByIdx(gmScene, (nw4r::g3d::ResFileData*)field_00->field_0x90, 6, 1, 0, 0x70);
        field_00->installSub(obj);
        field_00->CfObject_setObjScale(anim);
    }
    if (field_00->field_0x6C & 0x10) {
        ((ml::FixStr<64>*)buf64)->mString[0] = 0;
        ((ml::FixStr<64>*)buf64)->mLength = 0;
        if (field_00->field_0x9C == 0) {
            u32 handle0 = ResObj_GetWork_CCBC(0);
            Tok_FormatStr(*(ml::FixStr<64>*)buf64, handle0, 0, 0);
            u32 handle1 = ResObj_GetWork_CCBC(1);
            field_00->field_0x94 = (s32)CfRes_findEntryById(entry, handle1);
            field_00->field_0x94 =
                (s32)CfRes_lookupStrTable((char*)field_00->field_0x94, 1, (void**)&out8);
            field_00->field_0x9C = initMcaFile(
                CfRes_getScene(), (u8*)field_00->field_0x94, (const char*)buf64);
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    if (field_00->field_0x6C & 0x20000000) {
        f32 anim = 1.0f;
        field_00->field_0x6C =
            *(volatile u32*)&field_00->field_0x6C & ~0x20000000;
        field_00->CfObject_syncModelRate(anim);
        field_00->setMoveSpeedGated(20.0f);
    }
    field_00->initAnimTarget();
    if (field_00->mSubObj38 != 0) {
        field_00->mSubObj38->pushEventId();
    }
    if (field_00->mSubObj98 != 0) {
        ((CScnItemModel*)field_00->mSubObj98)->vfunc88(1);
    }
}

void CfResTboxImpl::ResTbox_EmptyStub91B0() {}

void CfResTboxImpl::ResObj_DispatchState_CCE0() {
    static void (cf::CfResTboxImpl::*table[3])() = {
        0,
        &cf::CfResTboxImpl::ResTbox_OpenResource,
        &cf::CfResTboxImpl::ResTbox_EmptyStub91B0,
    };
    u16 idx = field_08;
    if (idx < 3) {
        (this->*table[idx])();
    }
}

cf::CfResTboxImpl::~CfResTboxImpl() {}

bool ResTbox_IsCellBitSet(cf::CtrlObjectParamArtsRow* rows, int row, int art) {
    return rows[row].arts[art].mLevel != 0;
}

void ResTbox_SetCellBit80(cf::CtrlObjectParamArtsRow* rows, int row, int page, int art) {
    cf::CtrlObjectParamArtsState* p = &rows[row].arts[page * 8] + art;
    p->mFlags |= 0x80;
}

void ResTbox_SetCellBit40(cf::CtrlObjectParamArtsRow* rows, int row, int page, int art) {
    cf::CtrlObjectParamArtsState* p = &rows[row].arts[page * 8] + art;
    p->mFlags |= 0x40;
}

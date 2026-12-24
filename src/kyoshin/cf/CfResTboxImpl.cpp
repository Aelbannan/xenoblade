// Translation unit for kyoshin/cf/CfResTboxImpl
// Treasure box resources.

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

int CfResTboxImpl::getObjectTypeMask() { return 256; }

// Treasure boxes play from record 0.
int CfResTboxImpl::getSoundRecord() const {
    return -(int)!isReady();
}

// State 1: once the shared treasure box archive is in memory, build the model
// (flag 0x20) and the motion file (flag 0x10) from its string table.
void CfResTboxImpl::load() {
    u32 outC;
    u32 out8;
    u8 buf64[0x44];

    mObject->CfObjectModel_releaseModelList();
    mObject->CfObjectModel_releaseModelSub();
    mObject->field_0x90 = 0;
    cf::CfObjectMove* parent = mObject;
    parent->mMcaRes94 = 0;
    if (cf::CfGameManager::getEffectFlagState() == 0) return;
    if (gmGameFlags & 0x100000) return;
    if (cf::CfGameManager::isSceneActive() != 0) return;
    ResInfoEntry* entry = CfRes_getInstPtr29C();
    int ok = 1;
    if (entry->field_0x2C->isInUse(entry) == 0) ok = 0;
    if (!ok) return;
    mState = mState + 1;
    mtl::MemManager::setMemInitFlag(false);
    if ((mObject->field_0x6C & 0x20) && mObject->mSubObj98 == 0) {
        u32 handle1 = getResId(1);
        mObject->field_0x90 = CfRes_findEntryById(entry, handle1);
        mObject->field_0x90 =
            (u8*)CfRes_lookupStrTable((char*)mObject->field_0x90, 0, (void**)&outC);
        float anim = mObject->CfObject_getObjScale();
        CScnItemModelNw4r* obj = scnImN4BuildByIdx(gmScene, (nw4r::g3d::ResFileData*)mObject->field_0x90, 6, 1, 0, 0x70);
        mObject->installSub(obj);
        mObject->CfObject_setObjScale(anim);
    }
    if (mObject->field_0x6C & 0x10) {
        ((ml::FixStr<64>*)buf64)->mString[0] = 0;
        ((ml::FixStr<64>*)buf64)->mLength = 0;
        if (mObject->field_0x9C == 0) {
            u32 handle0 = getResId(0);
            Tok_FormatStr(*(ml::FixStr<64>*)buf64, handle0, 0, 0);
            u32 handle1 = getResId(1);
            mObject->mMcaRes94 = CfRes_findEntryById(entry, handle1);
            mObject->mMcaRes94 =
                (u8*)CfRes_lookupStrTable((char*)mObject->mMcaRes94, 1, (void**)&out8);
            mObject->field_0x9C = initMcaFile(
                CfRes_getScene(), mObject->mMcaRes94, (const char*)buf64);
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    if (mObject->testFlags6C(0x20000000)) {
        f32 anim = 1.0f;
        mObject->field_0x6C &= ~0x20000000;
        mObject->CfObject_syncModelRate(anim);
        mObject->setMoveSpeedGated(20.0f);
    }
    mObject->initAnimTarget();
    if (mObject->mSubObj38 != 0) {
        mObject->mSubObj38->pushEventId();
    }
    if (mObject->mSubObj98 != 0) {
        ((CScnItemModel*)mObject->mSubObj98)->vfunc88(1);
    }
}

void CfResTboxImpl::idle() {}

void CfResTboxImpl::update() {
    static void (cf::CfResTboxImpl::*table[3])() = {
        0,
        &cf::CfResTboxImpl::load,
        &cf::CfResTboxImpl::idle,
    };
    u16 idx = mState;
    if (idx < 3) {
        (this->*table[idx])();
    }
}

cf::CfResTboxImpl::~CfResTboxImpl() {}

bool cf::CtrlObjectParamArtsTable::isLearned(int row, int art) {
    return rows[row].arts[art].mLevel != 0;
}

void cf::CtrlObjectParamArtsTable::setFlag80(int row, int page, int art) {
    cf::CtrlObjectParamArtsState* p = &rows[row].arts[page * 8] + art;
    p->mFlags |= 0x80;
}

void cf::CtrlObjectParamArtsTable::setFlag40(int row, int page, int art) {
    cf::CtrlObjectParamArtsState* p = &rows[row].arts[page * 8] + art;
    p->mFlags |= 0x40;
}

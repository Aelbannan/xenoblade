// Translation unit for kyoshin/cf/CfResTboxImpl
// Treasure box resources.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfRes.hpp"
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

int CfResTboxImpl::getObjectTypeMask() { return cf::CfObject::KIND_TBOX; }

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

    mObject->releaseMotion();
    mObject->releaseModel();
    mObject->mModelData = 0;
    cf::CfObjectMove* parent = mObject;
    parent->mMotionData = 0;
    if (cf::CfGameManager::isMapReady() == 0) return;
    if (gmGameFlags & 0x100000) return;
    if (cf::CfGameManager::isSceneActive() != 0) return;
    ResInfoEntry* entry = CfRes_getTboxEntry();
    int ok = 1;
    if (entry->field_0x2C->isInUse(entry) == 0) ok = 0;
    if (!ok) return;
    mState = mState + 1;
    mtl::MemManager::setMemInitFlag(false);
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) && mObject->mModel == 0) {
        u32 handle1 = getResId(1);
        mObject->mModelData = CfRes_findEntryById(entry, handle1);
        mObject->mModelData =
            (u8*)CfRes_lookupStrTable((char*)mObject->mModelData, 0, (void**)&outC);
        float anim = mObject->getObjScale();
        CScnItemModelNw4r* obj = scnImN4BuildByIdx(gmScene, (nw4r::g3d::ResFileData*)mObject->mModelData, 6, 1, 0, 0x70);
        mObject->setModel(obj);
        mObject->setObjScale(anim);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        ((ml::FixStr<64>*)buf64)->mString[0] = 0;
        ((ml::FixStr<64>*)buf64)->mLength = 0;
        if (mObject->mMotion == 0) {
            u32 handle0 = getResId(0);
            Tok_FormatStr(*(ml::FixStr<64>*)buf64, handle0, 0, 0);
            u32 handle1 = getResId(1);
            mObject->mMotionData = CfRes_findEntryById(entry, handle1);
            mObject->mMotionData =
                (u8*)CfRes_lookupStrTable((char*)mObject->mMotionData, 1, (void**)&out8);
            mObject->mMotion = initMcaFile(
                CfRes_getScene(), mObject->mMotionData, (const char*)buf64);
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    if (mObject->testFlags6C(0x20000000)) {
        f32 anim = 1.0f;
        mObject->mLoadFlags &= ~0x20000000;
        mObject->setTransparency(anim);
        mObject->fadeIn(20.0f);
    }
    mObject->setupModel();
    if (mObject->mImpl != 0) {
        mObject->mImpl->pushEventId();
    }
    if (mObject->mModel != 0) {
        ((CScnItemModel*)mObject->mModel)->vfunc88(1);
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

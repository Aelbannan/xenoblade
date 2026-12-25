#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfResTboxImpl.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"

using namespace cf;

CfResTboxImpl::CfResTboxImpl(CfObjectMove* parent) : CfResObjImpl(parent) {}

int CfResTboxImpl::getObjectTypeMask() { return cf::CfObject::KIND_TBOX; }

// Sound record 0, -1 until the box is ready.
int CfResTboxImpl::getSoundRecord() const {
    return -(int)!isReady();
}

// State 1: the archive of the treasure boxes has been read; make model and motions.
void CfResTboxImpl::load() {
    mObject->releaseMotion();
    mObject->releaseModel();
    mObject->mModelData = nullptr;
    mObject->mMotionData = nullptr;
    if (cf::CfGameManager::isMapReady() == 0) return;
    if (gmGameFlags & GAME_FLAG_RESTORE_SAVE) return;
    if (cf::CfGameManager::isFadeOutDone() != 0) return;
    ResInfoEntry* entry = cf::CfRes::tryGetTboxEntry();
    int ok = 1;
    if (entry->mInfo->isLoaded(entry) == 0) ok = 0;
    if (!ok) return;
    mState++;
    mtl::MemManager::setMemInitFlag(false);
    if ((mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) && mObject->mModel == nullptr) {
        mObject->mModelData = static_cast<nw4r::g3d::ResFileData*>(entry->findEntryById(getResId(1)));
        u32 kind;
        mObject->mModelData = static_cast<nw4r::g3d::ResFileData*>(lookupStrTable(mObject->mModelData, 0, &kind));
        float scale = mObject->getObjScale();
        CScnItemModelNw4r* model = createScnItemModelNw4r(gmScene, mObject->mModelData, 6, 1, 0, 0x70);
        mObject->setModel(model);
        mObject->setObjScale(scale);
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        ml::FixStr<64> name;
        if (mObject->mMotion == nullptr) {
            formatToken(name, getResId(0), 0, 0);
            mObject->mMotionData = static_cast<ActParamStream*>(entry->findEntryById(getResId(1)));
            u32 kind;
            mObject->mMotionData = static_cast<ActParamStream*>(lookupStrTable(mObject->mMotionData, 1, &kind));
            mObject->mMotion = initMcaFile(
                cf::CfRes::getScene(), mObject->mMotionData, name.c_str());
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    if (mObject->getLoadFlags(cf::CfObject::LOAD_SHOW_WHEN_LOADED)) {
        mObject->mLoadFlags &= ~cf::CfObject::LOAD_SHOW_WHEN_LOADED;
        mObject->setTransparency(1.0f);
        mObject->fadeIn(20.0f);
    }
    mObject->setupModel();
    if (mObject->mImpl != nullptr) {
        mObject->mImpl->addModelCallback();
    }
    if (mObject->mModel != nullptr) {
        mObject->mModel->setHideWhenCulled(1);
    }
}

void CfResTboxImpl::idle() {}

void CfResTboxImpl::update() {
    static void (cf::CfResTboxImpl::*table[3])() = {
        nullptr,
        &cf::CfResTboxImpl::load,
        &cf::CfResTboxImpl::idle,
    };
    if (mState < STATE_COUNT) {
        (this->*table[mState])();
    }
}

cf::CfResTboxImpl::~CfResTboxImpl() {}

bool cf::CtrlObjectParamArtsTable::isLearned(int row, int art) {
    return rows[row].arts[art].mLevel != 0;
}

void cf::CtrlObjectParamArtsTable::unlockLevel7(int row, int page, int art) {
    cf::CtrlObjectParamArtsState* p = &rows[row].arts[page * 8] + art;
    p->mFlags |= cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_7;
}

void cf::CtrlObjectParamArtsTable::unlockLevel10(int row, int page, int art) {
    cf::CtrlObjectParamArtsState* p = &rows[row].arts[page * 8] + art;
    p->mFlags |= cf::CtrlObjectParamArtsState::UNLOCK_LEVEL_10;
}

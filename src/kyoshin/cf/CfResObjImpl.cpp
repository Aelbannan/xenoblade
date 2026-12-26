// CfResObjImpl - resource implementation base of the kyoshin cf resource
// family (siblings: CfResTboxImpl / CfResPcImpl / CfResReloadImpl).

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include <string.h>

#include "kyoshin/cf/CfResObjImpl.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"

namespace cf {}
using namespace cf;

CfResObjImpl::CfResObjImpl(CfObjectMove* parent) : CfResImpl(parent) {
    mState = STATE_LOAD;
    memset(mResIds, 0, sizeof(mResIds));
}

// State 2 is reached when the models are built.
bool CfResObjImpl::isReady() const {
    return (u32)mState >= STATE_READY;
}

int CfResObjImpl::getObjectTypeMask() { return cf::CfObject::KIND_OBJ; }

// Play a sound of the object's record and give it the priority when one is
// given. relayId is never read.
void CfResObjImpl::playSound(int soundId, int relayId, int priority, f32 volume, f32 maxVolume) {
    if (isReady()) {
        int id = getSoundRecord();
        cf::CfSoundSlot* slot =
            cf::CfSoundMan::getSlotById((u16)cf::CfSoundMan::playSoundAtObject(id, soundId, mObject->mObjectId, volume, maxVolume));
        if (slot != nullptr && priority != 0 && slot->mHandle.IsAttachedSound()) {
            slot->mHandle.detail_GetAttachedSound()->SetPlayerPriority(priority);
        }
    }
}

// Map objects play from record 1.
int CfResObjImpl::getSoundRecord() const {
    if (isReady()) {
        return 1;
    }
    return -1;
}

// State 1: once the object archive is in memory, build the model (flag 0x20) and
// the motion file (flag 0x10), attach the collision and show the object.
void cf::CfResObjImpl::load() {
    this->mObject->releaseMotion();
    this->mObject->releaseModel();
    this->mObject->mModelData = nullptr;
    cf::CfObjectMove* parent = this->mObject;
    parent->mMotionData = nullptr;
    if (!cf::CfGameManager::isMapReady()) return;
    ResInfoEntry* entry = CfRes::tryGetMapObjEntry();
    int ok = 1;
    if (!entry->mInfo->isLoaded(entry)) ok = 0;
    if (!ok) return;
    this->mState = this->mState + 1;
    mtl::MemManager::setMemInitFlag(false);
    if ((this->mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) && this->mObject->mModel == nullptr) {
        u32 handle1 = this->getResId(1);
        this->mObject->mModelData = static_cast<nw4r::g3d::ResFileData*>(entry->findEntryById(handle1));
        f32 anim = this->mObject->getObjScale();
        CScnItemModelNw4r* obj = createScnItemModelNw4r(gmScene, this->mObject->mModelData, 6, 1, 0, 0x70);
        this->mObject->setModel(obj);
        if (this->mObject->mModel != nullptr &&
            this->mObject->mModel->mFlags.test(SCN_MODEL_BIND_FAILED) &&
            cf::CfGameManager::getMap() != nullptr &&
            cf::CfGameManager::getMap()->mModel != nullptr) {
            this->mObject->mModel->bindResource(cf::CfGameManager::getMap()->mModel);
        }
        this->mObject->setObjScale(anim);
    }
    if (this->mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        ml::FixStr<64> name;
        if (this->mObject->mMotion == nullptr) {
            u32 handle0 = this->getResId(0);
            formatToken(name, handle0, 0, 0);
            u32 handle1 = this->getResId(0);
            this->mObject->mMotionData = static_cast<ActParamStream*>(entry->findEntryById(handle1));
            this->mObject->mMotion = initMcaFile(
                CfRes::getScene(), this->mObject->mMotionData, name.c_str());
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    this->mObject->setupModel();
    u32 handle = this->getResId(1);
    CColiProcTarget* spec = static_cast<CColiProcTarget*>(entry->findEntryById((handle & 0x07FFFFFF) | 0xF0000000));
    if (spec != nullptr) {
        this->mObject->mColi.setSpec(spec);
        this->mObject->setColiEnabled(1);
        this->mObject->mColi.mFilter = 2;
        this->mObject->mColi.mFlags |= COLI_NODE_ALWAYS_UPDATE;
    }
    if (this->mObject->mImpl != nullptr) {
        this->mObject->mImpl->addModelCallback();
    }
    if (this->mObject->mModel != nullptr) {
        this->mObject->mModel->setHideWhenCulled((this->mObject->mLoadFlags & cf::CfObject::LOAD_HIDE_CULLED) != 0);
    }
}

u32 CfResObjImpl::getResId(int index) {
    if (index < 2) {
        return mResIds[index];
    }
    return 0;
}

void cf::CfResObjImpl::idle() {}

// Run the handler of the current state; state 0 has none.
void CfResObjImpl::update() {
    static void (cf::CfResObjImpl::*table[3])() = {
        nullptr,
        &cf::CfResObjImpl::load,
        &cf::CfResObjImpl::idle,
    };
    if (mState < STATE_COUNT) {
        (this->*table[mState])();
    }
}

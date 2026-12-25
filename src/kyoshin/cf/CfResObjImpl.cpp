// CfResObjImpl - resource implementation base of the kyoshin cf resource
// family (siblings: CfResTboxImpl / CfResPcImpl / CfResReloadImpl).

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include <string.h>

#include "kyoshin/cf/CfResObjImpl.hpp"
#include "kyoshin/cf/IResInfo.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"

namespace cf {}
using namespace cf;

// The CfResImpl base ctor seeds the parent ref, the 0.0f float and the state
// halfwords (its +0x08 zero and its vptr store are dead, overwritten below),
// then the CfResObjImpl vptr goes to +0x10 and the 2-word work area at +0x14
// is zeroed.
CfResObjImpl::CfResObjImpl(CfObjectMove* parent) : CfResImpl(parent) {
    mState = 1;
    memset(mResIds, 0, sizeof(mResIds));
}

// State 2 is reached when the models are built.
int CfResObjImpl::isReady() const {
    return (u32)mState >= 2;
}

int CfResObjImpl::getObjectTypeMask() { return cf::CfObject::KIND_OBJ; }

// Play a sound of the object's record and give it the priority when one is
// given. arg3 is never read.
void CfResObjImpl::playSound(int soundId, int arg3, int priority, f32 volume, f32 maxVolume) {
    if (isReady() != 0) {
        int id = getSoundRecord();
        cf::CfSoundSlot* slot =
            CfSoundMan_TouchSlotById((u16)CfSoundMan_PlayActorParam(id, soundId, mObject->mObjectId, volume, maxVolume));
        if (slot != 0 && priority != 0 && slot->mHandle.IsAttachedSound()) {
            slot->mHandle.detail_GetAttachedSound()->SetPlayerPriority(priority);
        }
    }
}

// Map objects play from record 1.
int CfResObjImpl::getSoundRecord() const {
    if (isReady() != 0) {
        return 1;
    }
    return -1;
}

// State 1: once the object archive is in memory, build the model (flag 0x20) and
// the motion file (flag 0x10), attach the collision and show the object.
void cf::CfResObjImpl::load() {
    u8 buf64[0x44];    // sp+0x8 (FixStr<64> name buffer)

    this->mObject->releaseMotion();
    this->mObject->releaseModel();
    this->mObject->mModelData = 0;
    cf::CfObjectMove* parent = this->mObject;
    parent->mMotionData = 0;
    if (cf::CfGameManager::isMapReady() == 0) return;
    ResInfoEntry* entry = CfRes_getMapObjEntry();
    int ok = 1;
    if (entry->mInfo->isInUse(entry) == 0) ok = 0;
    if (!ok) return;
    this->mState = this->mState + 1;
    mtl::MemManager::setMemInitFlag(false);
    if ((this->mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) && this->mObject->mModel == 0) {
        u32 handle1 = this->getResId(1);
        this->mObject->mModelData = CfRes_findEntryById(entry, handle1);
        f32 anim = this->mObject->getObjScale();
        CScnItemModelNw4r* obj = createScnItemModelNw4r(gmScene, (nw4r::g3d::ResFileData*)this->mObject->mModelData, 6, 1, 0, 0x70);
        this->mObject->setModel(obj);
        if (this->mObject->mModel != 0 &&
            this->mObject->mModel->mFlags.test(SCN_MODEL_BIND_FAILED) &&
            cf::CfGameManager::getMap() != 0 &&
            cf::CfGameManager::getMap()->mModel != 0) {
            ((CScnItemModel*)this->mObject->mModel)->bindResource(cf::CfGameManager::getMap()->mModel);
        }
        this->mObject->setObjScale(anim);
    }
    if (this->mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        // Direct buffer derefs so the address is recomputed at each use
        // (retail emits stb/stw against sp and `addi r3, sp, 8` before the
        // formatter call, rather than keeping &buf64 in a saved register).
        ((ml::FixStr<64>*)buf64)->mString[0] = 0;   // retail stb/stw init (no bl ctor)
        ((ml::FixStr<64>*)buf64)->mLength = 0;
        if (this->mObject->mMotion == 0) {
            u32 handle0 = this->getResId(0);
            Tok_FormatStr(*(ml::FixStr<64>*)buf64, handle0, 0, 0);
            u32 handle1 = this->getResId(0);
            this->mObject->mMotionData = CfRes_findEntryById(entry, handle1);
            this->mObject->mMotion = initMcaFile(
                CfRes_getScene(), this->mObject->mMotionData, (const char*)buf64);
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    this->mObject->setupModel();
    u32 handle = this->getResId(1);
    u8* obj = CfRes_findEntryById(entry, (handle & 0x07FFFFFF) | 0xF0000000);
    if (obj != 0) {
        this->mObject->mColi.setSpec((CColiProcTarget*)obj);
        this->mObject->setColiEnabled(1);
        this->mObject->mColi.mFilter = 2;
        this->mObject->mColi.mFlags |= 0x800;
    }
    if (this->mObject->mImpl != 0) {
        this->mObject->mImpl->pushEventId();
    }
    if (this->mObject->mModel != 0) {
        ((CScnItemModel*)this->mObject->mModel)->setHideWhenCulled((this->mObject->mLoadFlags >> 28) & 1);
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
        0,
        &cf::CfResObjImpl::load,
        &cf::CfResObjImpl::idle,
    };
    u16 idx = mState;
    if (idx < 3) {
        (this->*table[idx])();
    }
}

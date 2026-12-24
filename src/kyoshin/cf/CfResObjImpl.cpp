// CfResObjImpl - resource implementation base of the kyoshin cf resource
// family (siblings: CfResTboxImpl / CfResPcImpl / CfResReloadImpl).

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfRes.hpp"  // CfRes_getInstPtr*/getPcGridEntry (ResInfoEntry slots)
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

int CfResObjImpl::getObjectTypeMask() { return 128; }

// Play a sound of the object's record and give it the priority when one is
// given. arg3 is never read.
void CfResObjImpl::playSound(int soundId, int arg3, int priority, f32 volume, f32 maxVolume) {
    if (isReady() != 0) {
        int id = getSoundRecord();
        cf::CfSoundSlot* slot =
            CfSoundMan_TouchSlotById((u16)CfSoundMan_PlayActorParam(id, soundId, mObject->field_0x74, volume, maxVolume));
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

    this->mObject->CfObjectModel_releaseModelList();
    this->mObject->CfObjectModel_releaseModelSub();
    this->mObject->field_0x90 = 0;
    cf::CfObjectMove* parent = this->mObject;
    parent->mMcaRes94 = 0;
    if (cf::CfGameManager::getEffectFlagState() == 0) return;
    ResInfoEntry* entry = CfRes_getInstPtr170();
    int ok = 1;
    if (entry->field_0x2C->isInUse(entry) == 0) ok = 0;
    if (!ok) return;
    this->mState = this->mState + 1;
    mtl::MemManager::setMemInitFlag(false);
    if ((this->mObject->field_0x6C & 0x20) && this->mObject->mSubObj98 == 0) {
        u32 handle1 = this->getResId(1);
        this->mObject->field_0x90 = CfRes_findEntryById(entry, handle1);
        f32 anim = this->mObject->CfObject_getObjScale();
        CScnItemModelNw4r* obj = scnImN4BuildByIdx(gmScene, (nw4r::g3d::ResFileData*)this->mObject->field_0x90, 6, 1, 0, 0x70);
        this->mObject->installSub(obj);
        if (this->mObject->mSubObj98 != 0 &&
            this->mObject->mSubObj98->flags7A4.test(0x800000) &&
            cf::CfGameManager::getGameSubManager() != 0 &&
            cf::CfGameManager::getGameSubManager()->mSubObj98 != 0) {
            ((CScnItemModel*)this->mObject->mSubObj98)->vfunc78(cf::CfGameManager::getGameSubManager()->mSubObj98);
        }
        this->mObject->CfObject_setObjScale(anim);
    }
    if (this->mObject->field_0x6C & 0x10) {
        // Direct buffer derefs so the address is recomputed at each use
        // (retail emits stb/stw against sp and `addi r3, sp, 8` before the
        // formatter call, rather than keeping &buf64 in a saved register).
        ((ml::FixStr<64>*)buf64)->mString[0] = 0;   // retail stb/stw init (no bl ctor)
        ((ml::FixStr<64>*)buf64)->mLength = 0;
        if (this->mObject->field_0x9C == 0) {
            u32 handle0 = this->getResId(0);
            Tok_FormatStr(*(ml::FixStr<64>*)buf64, handle0, 0, 0);
            u32 handle1 = this->getResId(0);
            this->mObject->mMcaRes94 = CfRes_findEntryById(entry, handle1);
            this->mObject->field_0x9C = initMcaFile(
                CfRes_getScene(), this->mObject->mMcaRes94, (const char*)buf64);
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    this->mObject->initAnimTarget();
    u32 handle = this->getResId(1);
    u8* obj = CfRes_findEntryById(entry, (handle & 0x07FFFFFF) | 0xF0000000);
    if (obj != 0) {
        this->mObject->mColi.SetTarget((CColiProcTarget*)obj);
        CfObjectMove_setRegionAttached(this->mObject, 1);
        this->mObject->mColi.mFilter = 2;
        this->mObject->mColi.mFlags |= 0x800;
    }
    if (this->mObject->mSubObj38 != 0) {
        this->mObject->mSubObj38->pushEventId();
    }
    if (this->mObject->mSubObj98 != 0) {
        ((CScnItemModel*)this->mObject->mSubObj98)->vfunc88((this->mObject->field_0x6C >> 28) & 1);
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

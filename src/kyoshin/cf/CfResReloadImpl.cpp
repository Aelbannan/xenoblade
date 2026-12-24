// Resources of enemies and NPCs, one archive each from the shared table.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfResTag.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"  // CfObjectMove_setAnimModeArgs (owner decl)
#include "kyoshin/cf/object/CfObjectActor.hpp"  // CActorParam_getScale on the owning actor
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // parent+0x98 model (vfunc64/vfunc88)
#include "kyoshin/cf/CActParamAnimGame.hpp"  // parent+0xC4 anim target flags
#include "kyoshin/cfsys/CfObjectImpl.hpp"  // parent+0x38 driver impl  // parent+0xC4 anim target flags
#include "kyoshin/cf/IResInfo.hpp"
// Canonical Tok_FormatStr declaration comes from IResInfo.hpp (ml::FixStr).
// The work buffer is the same 0x40-byte lexical token buffer.
//
//

#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)

#include <string.h>


// Retail ctor symbol __ct__cf_CfResReloadImpl uses the legacy flattened
// mangling, which a real member ctor cannot reproduce (MWCC would emit
// __ct__Q22cf15CfResReloadImplF...); names starting with "__" are emitted
// verbatim, so the literal name is used (same as the CREvtObj precedent).
CfResReloadImplPMF sCfResReloadImplStepTable[4] = {
    &cf::CfResReloadImpl::runReloadDrive,
    &cf::CfResReloadImpl::advanceReload,
    &cf::CfResReloadImpl::tickReloadState,
    &cf::CfResReloadImpl::resetReloadIfFlagged,
};

cf::CfResReloadImpl::CfResReloadImpl(cf::CfObjectMove* parent) : CfResImpl(parent), mReloadDelay(3), mHoldTime(0), mSizeUnits(0) {
    mState = 0;
    memset(&mResIds, 0, sizeof(mResIds));
}

int cf::CfResReloadImpl::isReady() const {
    return mState >= 3;
}

// An enemy that only waits for mLoadDelay counts as loaded when its archive is
// in memory.
int cf::CfResReloadImpl::isModelLoaded() const {
    // Retail hoists the parent load above the LR spill, keeps it in one
    // register for both flag-word tests, then reloads it only after the
    // lookup call.
    cf::CfObjectMove* p = mObject;
    if ((p->unk64 & 0x4) && mLoadDelay > 0.0f &&
        mState == 1 && (p->field_0x6C & 0x20)) {
        ResInfoEntry* e = CfRes_getEntryPtrCol0((s16)mEntryIndex);
        cf::CfObjectMove* q = mObject;
        if (e->field_0x04 == q->mTarget70) {
            if (e->field_0x2C->isInUse(e) != 0) {
                return 1;
            }
        }
    }
    return 3 <= mState;
}

// Enemies (4) and NPCs (8).
int cf::CfResReloadImpl::getObjectTypeMask() { return 12; }

// Archive size in units of 0xBD000 bytes, rounded up and at least 1.
int cf::CfResReloadImpl::getSizeUnits() {
    int v = getResId(1);
    if (mSizeUnits == 0 && v != 0) {
        unsigned int h = CfRes_getResFileSize(v);
        if (h != 0) {
            mSizeUnits = (u8)((h + 0xBCFFFu) / 774144u);
        }
    }
    u8 f = mSizeUnits;
    if (f == 0) {
        return 1;
    }
    return f;
}

u32 cf::CfResReloadImpl::getResId(int index) {
    if (index < 2) {
        return mResIds[index];
    }
    return 0;
}

inline int cf::CfResReloadImpl::resolveReloadAttrId() const {
    s16 v = mEntryIndex;
    int r = -1;
    if (v < 0) {
        return -1;
    } else {
        ResInfoEntry* e = CfRes_getEntryPtrCol0(v);
        if (e->field_0x00 & 0x800) {
            r = e->field_0x32 + 5;
        }
    }
    return r;
}

// Play a sound of the archive's record and give it the priority when one is
// given. arg3 is never read.
void cf::CfResReloadImpl::playSound(int soundId, int arg3, int priority, f32 volume, f32 maxVolume) {
    int id = resolveReloadAttrId();
    if (id != -1) {
        cf::CfSoundSlot* s =
            CfSoundMan_TouchSlotById((u16)CfSoundMan_PlayActorParam(id, soundId, mObject->field_0x74, volume, maxVolume));
        if (s != 0 && priority != 0 && s->mHandle.IsAttachedSound()) {
            s->mHandle.detail_GetAttachedSound()->SetPlayerPriority(priority);
        }
    }
}

void cf::CfResReloadImpl::stopSound(int soundId, int fade) {
    int r = resolveReloadAttrId();
    if (r != -1) {
        CfSoundMan_StopSlotByMode(r, soundId, fade);
    }
}

void cf::CfResReloadImpl::pauseSound(int soundId, bool pause, int fade) {
    int r = resolveReloadAttrId();
    if (r != -1) {
        CfSoundMan_PauseSlotByMode(r, soundId, pause, fade);
    }
}

int cf::CfResReloadImpl::getSoundRecord() const {
    int r = resolveReloadAttrId();
    if (r != -1) {
        return r;
    }
    return -1;
}

// Count the object in the table entries of its archives; the second counter
// holds only the users that want them loaded.
void cf::CfResReloadImpl::countEntryUsers() {
    ResInfoTable* inst = CfRes_getInstanceField();
    if (inst == 0) {
        return;
    }
    for (int i = 0; i < 2; i++) {
        int v = getResId(i);
        if (v != 0) {
            ResInfoEntry* e = inst->findIdInRange((u32)v, 0x59, 0x61);
            if (e != 0) {
                e->field_0x38++;
                if (mObject->field_0x6C & 1) {
                    e->field_0x3A++;
                }
            }
        }
    }
}

// Request an archive for model and motion.
int cf::CfResReloadImpl::requestModel(u32 id) {
    s16 v = mEntryIndex;
    int p = 5;
    if (gmPauseFlags & 0x20) {
        p = 3;
    } else if (mObject->mFlags68 & 0x04000000) {
        p = 3;
    } else if (mObject->unk64 & 0x10000) {
        p = 4;
    }
    int ret = CfRes_tryResolveType0(v, id, p);
    int ok = ret != 0;
    if (ok) {
        mObject->field_0x6C |= 0x30;
    }
    return ok;
}

// Request an archive for the motion only.
int cf::CfResReloadImpl::requestMotion(int id) {
    s16 v = mEntryIndex;
    int p = 5;
    if (mObject->mFlags68 & 0x04000000) {
        p = 3;
    }
    int ret = CfRes_tryResolveType0(v, id, p);
    int ok = ret != 0;
    if (ok) {
        mObject->field_0x6C |= 0x10;
    }
    return ok;
}

// State 0: drop the old models, wait mReloadDelay frames, then look the archive
// up in the table and queue it when it is missing.
void cf::CfResReloadImpl::runReloadDrive() {
    mObject->CfObjectModel_releaseModelList();
    CfModel_ReattachTrg(mObject);
    mObject->CfObjectModel_releaseModelSub();
    mObject->field_0x90 = 0;
    mObject->mMcaRes94 = 0;
    if (cf::CfGameManager::getEffectFlagState() == 0) {
        return;
    }
    if (!(mObject->mFlags68 & 0x00100000)) {
        return;
    }
    // Const view: retail reloads field_0x6C for the store instead of reusing
    // the tested copy (a const load is never CSE'd with a plain one).
    const u32& f6c = mObject->field_0x6C;
    if (f6c & 0x2) {
        mObject->field_0x6C &= ~0x3;
        return;
    }
    if (!(f6c & 0x1)) {
        return;
    }
    if (mReloadDelay > 0) {
        mReloadDelay--;
        return;
    }
    int v = getResId(1);
    ResInfoTable* inst = CfRes_getInstanceField();
    if (inst == 0) {
        return;
    }
    int altLoad = (mObject->unk64 & 0x10000) != 0;
    if (altLoad == 0) {
        if (gmTestGameFlags(0x02000400) || gmTestGameFlags(0x00040000)) {
            return;
        }
    }
    int p = 5;
    if (gmPauseFlags & 0x20) {
        p = 3;
    } else if (mObject->mFlags68 & 0x04000000) {
        p = 3;
    } else if (altLoad != 0) {
        p = 4;
    }
    int ret;
    if (altLoad != 0) {
        // retail hardcodes 4 here (li r4,0x4), overriding p
        ret = CfRes_tryDelegateLoad1(v, 4);
    } else {
        // retail passes p in r4 (no reload before the call)
        ret = CfRes_tryDelegateLoad0(v, p);
    }
    ResInfoEntry* found = 0;
    if (ret != 0) {
        u32 spC;
        u32 sp8;
        if (mObject->unk64 & 0x10000) {
            found = inst->findResEntry(v, &spC, &sp8);
        } else {
            found = inst->findLowEntryOrMark(v, &spC, &sp8);
        }
        if (found != 0) {
            mEntrySerial = (u16)spC;
            mEntryIndex = (u16)sp8;
            mObject->field_0x6C |= 0x30;
            mState = 1;
            countEntryUsers();
            found->field_0x0C = 0;
        }
    }
    if (found == 0) {
        if (cf::CfGameManager::isSceneLoading() == 0) {
            if (gmPauseFlags & 0x10) {
                if (mObject->unk64 & 0x4) {
                    CfRes_getResFileSize((s32)v);
                    gmPauseFlags |= 0x40;
                }
            }
        }
    }
    if (evtTypeSlot7E(mObject) != 0) {
        if (found == 0) {
            maybeNullThenFlag(1);
        }
    }
}

// State 1: when the archive is in memory and mLoadDelay has passed, build the
// model and the motion file, bind the effect archive and show the object.
void cf::CfResReloadImpl::advanceReload() {
    // retail signs the index (lha) when passing it straight through
    ResInfoEntry* entry = CfRes_getEntryPtrCol0((s16)mEntryIndex);
    int ok = 1;
    u32 f6c = mObject->field_0x6C;
    if ((f6c & 0x2) != 0) {
        release();
        return;
    }
    if (entry->field_0x04 != mObject->mTarget70) {
        release();
        CfRes_stub_63990();
        cf::CfObjectEff::notifyDetach_(mObject);
        return;
    }
    if ((f6c & 0x2) != 0) {  // redundant re-test, kept for byte-identity (cr1)
        release();
        return;
    }
    if (f6c & 0x20) {
        if (entry->field_0x2C->isInUse(entry) == 0) {
            ok = 0;
        }
    }
    cf::CfObjectMove* parent = mObject;
    u32 f64 = parent->unk64;
    if (!(f64 & 0x10000)) {
        if (gmGameFlags & 0x09800000) {
            return;
        }
    }
    if (ok == 0) {
        return;
    }
    if (f64 & 0x4) {
        ok = 0;
        if (gmPauseFlags & 0x10) {
            if (evtTypeSlot7E(mObject) == 0) {
                ok = 1;
            }
        }
        if (ok == 0 && mLoadDelay > 0.0f) {
            if (cf::CfGameManager::isSceneReadyForInput() == 0) {
                return;
            }
            if (mLoadDelay > 0.0f) {
                mLoadDelay -= CfT_PlayRateGet();
                return;
            }
        }
        mLoadDelay = 0.0f;
    }
    mState++;
    mtl::MemManager::setMemInitFlag(false);
    if (mObject->field_0x6C & 0x20) {
        if (mObject->mSubObj98 == 0) {
            u8* slot18 = entry->field_0x2C->lookupNameSlot0(entry);
            mObject->field_0x90 = slot18;
            CScnItemModelNw4r* h = scnImN4BuildByIdx(gmScene, (nw4r::g3d::ResFileData*)mObject->field_0x90, -1, 1, 0, 0x76);
            mObject->installSub(h);
        }
    }
    if (mObject->field_0x6C & 0x10) {
        if (mObject->field_0x9C == 0) {
            ml::FixStr<64> name;
            Tok_FormatStr(name, entry->field_0x04, 1, 0);
            u8* slot1C = entry->field_0x2C->lookupNameSlot1(entry);
            mObject->mMcaRes94 = slot1C;
            // three-arg call: getD80Flag result lands in r3 like retail
            mObject->field_0x9C =
                initMcaFile(CfRes_getScene(), mObject->mMcaRes94, name.c_str());
        }
    }
    if (entry->field_0x2C->lookupNameSlot2cached(entry) != 0) {
        mObject->mField6DC = entry;
        cf::CfObjectMove* par = mObject;
        if (par->unk64 & 0x8) {
            par->mField6E0 = (entry->field_0x04 & 0x07FFFFFF) | 0x88000000;
        } else {
            par->mField6E0 = (entry->field_0x04 & 0x07FFFFFF) | 0x80000000;
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    int ok2 = (mObject->mFlags68 >> 20) & 1;
    if (ok2 != 0) {
        mObject->syncVisFlag(0);
mObject->CfObject_syncModelRate(1.0f);
    }
    mObject->initAnimTarget();
    // Both stores and the parent read pin retail's order:
    // stb 1e / lwz parent / sth 1c
    mHoldTime = 0;
    cf::CfObjectMove* pv = mObject;
    mReloadDelay = 0;
    if (!(pv->unk64 & 0x08000000)) {
        mHoldTime = 1;
    }
    if (gmGameFlags & 0x40000) {
        CfObjectMove_setRegionAttached(mObject, 0);
    } else if (mObject->mTarget[0] != 0) {
        u8* slot30 = entry->field_0x2C->lookupNameSlot3(entry);
        if (slot30 != 0) {
            mObject->mColi.SetTarget((CColiProcTarget*)slot30);
        }
    }
    if (ok2 != 0) {
        mObject->mFlags68 |= 0x00100000;
    }
    if (mObject->unk64 & 0x8) {
        mObject->setAnimModeArgs(mObject->mField6C4, 0, -1, 1);
    }
    // x & -3 lowers to the retail wrap-mask rlwinm(0,31,29)
    mObject->field_0x6C &= -3;
    if (mObject->mSubObj98 != 0) {
        mObject->mSubObj98->vfunc64(0);
    }
    if (mObject->unk64 & 0x4) {
        cf::CfObjectMove* p = mObject;
        cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(p);
        if (ene->field_0x45ca & 0x6) {
            // retail performs no null check on field_98 here
            p->mSubObj98->vfunc88(0);
            // fresh parent load: retail does not keep the pointer live
            // across the virtual call above
            mObject->setMoveSpeedGated(2.0f);
        }
    }
    setupModel();
}

// State 2: hold an enemy until mHoldTime has passed, then let it move.
void cf::CfResReloadImpl::tickReloadState() {
    if (mObject->field_0x6C & 0x2) {
        release();
    }
    if (mState == 0) {
        return;
    }
    cf::CfObjectEne* obj = getEffOwner__(mObject);
    if (obj != 0 && (obj->field_0x45ca & 0x2)) {
        if (mObject->CfObject_checkTargetState() != 0) {
            mReloadDelay = 0;
        } else {
            return;
        }
    }
    // r5: parent +0x64 bit 27, forced to 1 when the +0xC4 sub-object's +0x0C
    // has bit 16 or bit 6 set.
    int skipReload = (mObject->unk64 >> 27) & 1;
    if (mObject->mTarget[0] != 0) {
        if (mObject->mTarget[0]->field0C.test(0x10000) || mObject->mTarget[0]->field0C.test(0x40)) {
            skipReload = 1;
        }
    }
    if (obj != 0) {
        if (mObject->mFlags68 & 0x100000) {
            if (skipReload == 0) {
                // Const accessor read: retail re-loads 45CA for the clear below
                // (the const-path load is not CSE-merged with the RMW).
                if (!obj->testFlags45CA(0x6)) {
                    obj->field_0x45ca &= 0xFFFE;    // Set flag bit 0 unless the +0xC4 sub-object (+0x0C bit 1) or the object's
                    // own +0x3374 bit 15 suppresses it.
                    if (!(mObject->mTarget[0] != 0 &&
                          (mObject->mTarget[0]->field0C.test(0x2)))) {
                        if (!(obj->unk3374 & 0x10000)) {
                            obj->field_0x45ca |= 0x1;
                        }
                    }
                    // The +0xC4 sub-object's +0x4EC bit 1 clears the bit again.
                    if (mObject->mTarget[0] != 0 && (mObject->mTarget[0]->field4EC & 0x2)) {
                        obj->field_0x45ca &= 0xFFFE;
                    }
                    if (!(obj->field_0x45ca & 0x1)) {
                        u8 v = mHoldTime;
                        mHoldTime = (u8)(v - 1);
                        if ((s8)v <= 0) {
                            goto efe8;
                        }
                    }
                    mObject->resetMoveSpeed();
                    mObject->CfObject_syncModelRate(0.999f);
                    return;
                efe8:
                    mHoldTime = 0;
                    obj->field_0x45ca &= 0xFFFE;
                }
            }
        }
    }
    if (obj != 0) {
        obj->field_0x45ca &= 0xFFF9;
    }
    mObject->setMoveSpeedGated(20.0f);
    mState++;
}

void cf::CfResReloadImpl::setupModel() {
    if (!mObject->CObjectParam_hasObjectName()) {
        mObject->CObjectParam_setObjectName(mObject->CfObjectModel_getModelName());
    }
    if (mObject->mSubObj38) {
        mObject->mSubObj38->pushEventId();
    }
    if (mObject->mSubObj98) {
        float v;
        if (mObject->CfObjectMove_hasActorScale()) {
            v = static_cast<cf::CfObjectActor*>(mObject)->CActorParam_getScale();
        } else {
            v = mObject->CfObject_getObjScale();
        }
        CScnItemModelNw4r* model = mObject->mSubObj98;
        model->mScale.x = v;
        model->mScale.y = v;
        model->mScale.z = v;
    }
}

// Drop the models and start over from state 0.
void cf::CfResReloadImpl::release() {
    CfModel_ReleaseAll(mObject);
    mObject->field_0x6C &= 0xFFD88C0C;  // clears 0x002773F3 flag bits
    mReloadDelay = 3;
    mState = 0;
    cf::CfObjectEff::notifyDetach_(mObject);
    if (mEntrySerial != 0) {
        mEntrySerial = 0;
        mEntryIndex = -1;
    }
}

// Invalidate the table entry first, so that the archive is read again (used
// when the voice language changes).
void cf::CfResReloadImpl::forceReload() {
    s16 v = mEntryIndex;
    if (v >= 0) {
        CfRes_tryReregisterSlot(v, mObject->mTarget70);
    }
    release();
}

void cf::CfResReloadImpl::resetReloadIfFlagged() {
    if (!(mObject->field_0x6C & 0x2)) {
        return;
    }
    release();
}

// Run the handler of the current state.
void cf::CfResReloadImpl::update() {
    u16 idx = mState;
    if (idx < 4) {
        (this->*sCfResReloadImplStepTable[idx])();
    }
}

int cf::CfResReloadImpl::vfunc64() { return 1; }

void cf::CfResReloadImpl::setResId(int index, u32 value) {
    if (index < 2) {
        mResIds[index] = value;
    }
}

cf::CfResReloadImpl::~CfResReloadImpl() {}

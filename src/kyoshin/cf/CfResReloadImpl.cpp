// Resources of enemies and NPCs, one archive each from the shared table.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfResTag.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"  // getScale on the owning actor
#include "kyoshin/cf/object/CfObjectEne.hpp"
#include "kyoshin/cf/CfResReloadImpl.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/IResInfo.hpp"

#include "monolib/math/Random.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "monolib/math/FloatUtils.hpp"

#include <string.h>


CfResReloadImplPMF sCfResReloadImplStepTable[4] = {
    &cf::CfResReloadImpl::runReloadDrive,
    &cf::CfResReloadImpl::advanceReload,
    &cf::CfResReloadImpl::tickReloadState,
    &cf::CfResReloadImpl::resetReloadIfFlagged,
};

cf::CfResReloadImpl::CfResReloadImpl(cf::CfObjectMove* parent) : CfResImpl(parent), mReloadDelay(3), mHoldTime(0), mSizeUnits(0) {
    mState = STATE_REQUEST;
    memset(&mResIds, 0, sizeof(mResIds));
}

bool cf::CfResReloadImpl::isReady() const {
    return mState >= STATE_READY;
}

// An enemy that only waits for mLoadDelay counts as loaded when its archive is
// in memory.
bool cf::CfResReloadImpl::isModelLoaded() const {
    // One local for both tests; mObject is read again after the call.
    if ((mObject->mKindFlags & cf::CfObject::KIND_ENE) && mLoadDelay > 0.0f &&
        mState == STATE_LOAD_MODEL && (mObject->mLoadFlags & cf::CfObject::LOAD_MODEL)) {
        ResInfoEntry* e = CfRes::tryGetEneNpcEntry((s16)mEntryIndex);
        if (e->mResId == mObject->mResToken) {
            if (e->mInfo->isLoaded(e)) {
                return true;
            }
        }
    }
    return STATE_READY <= mState;
}

// Enemies (4) and NPCs (8).
int cf::CfResReloadImpl::getObjectTypeMask() { return cf::CfObject::KIND_ENE | cf::CfObject::KIND_NPC; }

// Archive size in units of 0xBD000 bytes, rounded up and at least 1.
int cf::CfResReloadImpl::getSizeUnits() {
    int v = getResId(1);
    if (mSizeUnits == 0 && v != 0) {
        unsigned int h = CfRes::getResFileSize(v);
        if (h != 0) {
            mSizeUnits = (u8)((h + 0xBCFFFu) / 774144u);
        }
    }
    if (mSizeUnits == 0) {
        return 1;
    }
    return mSizeUnits;
}

u32 cf::CfResReloadImpl::getResId(int index) {
    if (index < 2) {
        return mResIds[index];
    }
    return 0;
}

inline int cf::CfResReloadImpl::resolveReloadAttrId() const {
    int r = -1;
    if (mEntryIndex < 0) {
        return -1;
    } else {
        ResInfoEntry* e = CfRes::tryGetEneNpcEntry(mEntryIndex);
        if (e->mFlags & ResInfoEntry::RES_SOUND_BOUND) {
            r = e->mSubtype + 5;
        }
    }
    return r;
}

// Play a sound of the archive's record and give it the priority when one is
// given. relayId is never read.
void cf::CfResReloadImpl::playSound(int soundId, int relayId, int priority, f32 volume, f32 maxVolume) {
    int id = resolveReloadAttrId();
    if (id != -1) {
        cf::CfSoundSlot* s =
            CfSoundMan::touchSlotById((u16)CfSoundMan::playActorParam(id, soundId, mObject->mObjectId, volume, maxVolume));
        if (s != nullptr && priority != 0 && s->mHandle.IsAttachedSound()) {
            s->mHandle.detail_GetAttachedSound()->SetPlayerPriority(priority);
        }
    }
}

void cf::CfResReloadImpl::stopSound(int soundId, int fade) {
    int r = resolveReloadAttrId();
    if (r != -1) {
        CfSoundMan::stopSlotByMode(r, soundId, fade);
    }
}

void cf::CfResReloadImpl::pauseSound(int soundId, bool pause, int fade) {
    int r = resolveReloadAttrId();
    if (r != -1) {
        CfSoundMan::pauseSlotByMode(r, soundId, pause, fade);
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
    ResInfoTable* inst = CfRes::getTable();
    if (inst == nullptr) {
        return;
    }
    for (int i = 0; i < 2; i++) {
        int v = getResId(i);
        if (v != 0) {
            ResInfoEntry* e = inst->findIdInRange((u32)v, 0x59, 0x61);
            if (e != nullptr) {
                e->mUseCount++;
                if (mObject->mLoadFlags & cf::CfObject::LOAD_REQUEST) {
                    e->mPlacedCount++;
                }
            }
        }
    }
}

// Request an archive for model and motion.
int cf::CfResReloadImpl::requestModel(u32 id) {
    s16 v = mEntryIndex;
    int p = 5;
    if (gmPauseFlags & PAUSE_FLAG_WAIT_NEAR_POP) {
        p = 3;
    } else if (mObject->mObjectFlags & cf::CfObject::OBJ_LOAD_FIRST) {
        p = 3;
    } else if (mObject->mKindFlags & cf::CfObject::KIND_EVENT) {
        p = 4;
    }
    int ret = CfRes::tryResolveType0(v, id, p);
    int ok = ret != 0;
    if (ok) {
        mObject->mLoadFlags |= cf::CfObject::LOAD_MOTION | cf::CfObject::LOAD_MODEL;
    }
    return ok;
}

// Request an archive for the motion only.
int cf::CfResReloadImpl::requestMotion(int id) {
    s16 v = mEntryIndex;
    int p = 5;
    if (mObject->mObjectFlags & cf::CfObject::OBJ_LOAD_FIRST) {
        p = 3;
    }
    int ret = CfRes::tryResolveType0(v, id, p);
    int ok = ret != 0;
    if (ok) {
        mObject->mLoadFlags |= cf::CfObject::LOAD_MOTION;
    }
    return ok;
}

// State 0: drop the old models, wait mReloadDelay frames, then look the archive
// up in the table and queue it when it is missing.
void cf::CfResReloadImpl::runReloadDrive() {
    mObject->releaseMotion();
    mObject->detachEffects();
    mObject->releaseModel();
    mObject->mModelData = nullptr;
    mObject->mMotionData = nullptr;
    if (!cf::CfGameManager::isMapReady()) {
        return;
    }
    if (!(mObject->mObjectFlags & cf::CfObject::OBJ_VISIBLE)) {
        return;
    }
    // A const reference: the flags are read again for the change.
    const u32& loadFlags = mObject->mLoadFlags;
    if (loadFlags & cf::CfObject::LOAD_UNLOAD) {
        mObject->mLoadFlags &= ~(cf::CfObject::LOAD_REQUEST | cf::CfObject::LOAD_UNLOAD);
        return;
    }
    if (!(loadFlags & cf::CfObject::LOAD_REQUEST)) {
        return;
    }
    if (mReloadDelay > 0) {
        mReloadDelay--;
        return;
    }
    int v = getResId(1);
    ResInfoTable* inst = CfRes::getTable();
    if (inst == nullptr) {
        return;
    }
    int altLoad = (mObject->mKindFlags & cf::CfObject::KIND_EVENT) != 0;
    if (altLoad == 0) {
        if (gmTestGameFlags(GAME_MASK_REALTIME_EVENT) || gmTestGameFlags(GAME_FLAG_EVENT_STARTED)) {
            return;
        }
    }
    int p = 5;
    if (gmPauseFlags & PAUSE_FLAG_WAIT_NEAR_POP) {
        p = 3;
    } else if (mObject->mObjectFlags & cf::CfObject::OBJ_LOAD_FIRST) {
        p = 3;
    } else if (altLoad != 0) {
        p = 4;
    }
    int ret;
    if (altLoad != 0) {
        // Always 4 here, not p.
        ret = CfRes::tryDelegateLoad1(v, 4);
    } else {
        ret = CfRes::tryDelegateLoad0(v, p);
    }
    ResInfoEntry* found = nullptr;
    if (ret != 0) {
        u32 foundSerial;
        u32 foundIndex;
        if (mObject->mKindFlags & cf::CfObject::KIND_EVENT) {
            found = inst->findResEntry(v, &foundSerial, &foundIndex);
        } else {
            found = inst->findLowEntryOrMark(v, &foundSerial, &foundIndex);
        }
        if (found != nullptr) {
            mEntrySerial = (u16)foundSerial;
            mEntryIndex = (u16)foundIndex;
            mObject->mLoadFlags |= cf::CfObject::LOAD_MOTION | cf::CfObject::LOAD_MODEL;
            mState = STATE_LOAD_MODEL;
            countEntryUsers();
            found->mFadingData = nullptr;
        }
    }
    if (found == nullptr) {
        if (!cf::CfGameManager::isSceneStopped()) {
            if (gmPauseFlags & PAUSE_FLAG_WAIT_POP) {
                if (mObject->mKindFlags & cf::CfObject::KIND_ENE) {
                    CfRes::getResFileSize((s32)v);
                    gmPauseFlags |= PAUSE_FLAG_LOW_MEMORY;
                }
            }
        }
    }
    if (isNamedEneObject(mObject)) {
        if (found == nullptr) {
            setOnlyNamedShown(1);
        }
    }
}

// State 1: when the archive is in memory and mLoadDelay has passed, build the
// model and the motion file, bind the effect archive and show the object.
void cf::CfResReloadImpl::advanceReload() {
    // The index is passed on signed.
    ResInfoEntry* entry = CfRes::tryGetEneNpcEntry((s16)mEntryIndex);
    int ok = 1;
    u32 loadFlags = mObject->mLoadFlags;
    if ((loadFlags & cf::CfObject::LOAD_UNLOAD) != 0) {
        release();
        return;
    }
    if (entry->mResId != mObject->mResToken) {
        release();
        CfRes_stub_63990();
        cf::CfObjectEff::detachFromAll(mObject);
        return;
    }
    if ((loadFlags & cf::CfObject::LOAD_UNLOAD) != 0) {  // tested above already, the original has it twice
        release();
        return;
    }
    if (loadFlags & cf::CfObject::LOAD_MODEL) {
        if (!entry->mInfo->isLoaded(entry)) {
            ok = 0;
        }
    }
    u32 kindFlags = mObject->mKindFlags;
    if (!(kindFlags & cf::CfObject::KIND_EVENT)) {
        if (gmGameFlags & GAME_MASK_TALK) {
            return;
        }
    }
    if (ok == 0) {
        return;
    }
    if (kindFlags & cf::CfObject::KIND_ENE) {
        ok = 0;
        if (gmPauseFlags & PAUSE_FLAG_WAIT_POP) {
            if (!isNamedEneObject(mObject)) {
                ok = 1;
            }
        }
        if (ok == 0 && mLoadDelay > 0.0f) {
            if (!cf::CfGameManager::isFadeInDone()) {
                return;
            }
            if (mLoadDelay > 0.0f) {
                mLoadDelay -= getPlayClockRate();
                return;
            }
        }
        mLoadDelay = 0.0f;
    }
    mState++;
    mtl::MemManager::setMemInitFlag(false);
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MODEL) {
        if (mObject->mModel == nullptr) {
            nw4r::g3d::ResFileData* modelData = entry->mInfo->getModelData(entry);
            mObject->mModelData = modelData;
            CScnItemModelNw4r* h = createScnItemModelNw4r(gmScene, mObject->mModelData, -1, 1, 0, 0x76);
            mObject->setModel(h);
        }
    }
    if (mObject->mLoadFlags & cf::CfObject::LOAD_MOTION) {
        if (mObject->mMotion == nullptr) {
            ml::FixStr<64> name;
            formatToken(name, entry->mResId, 1, 0);
            ActParamStream* motionData = entry->mInfo->getMotionData(entry);
            mObject->mMotionData = motionData;
            mObject->mMotion =
                initMcaFile(CfRes::getScene(), mObject->mMotionData, name.c_str());
        }
    }
    if (entry->mInfo->getEffectData(entry) != nullptr) {
        mObject->mEffectResEntry = entry;
        cf::CfObjectMove* par = mObject;
        if (par->mKindFlags & cf::CfObject::KIND_NPC) {
            par->mEffectResToken = (entry->mResId & 0x07FFFFFF) | ((u32)RES_KIND_EFFECT_NPC << 27);
        } else {
            par->mEffectResToken = (entry->mResId & 0x07FFFFFF) | 0x80000000;
        }
    }
    mtl::MemManager::setMemInitFlag(true);
    int isVisible = (mObject->mObjectFlags >> 20) & 1;
    if (isVisible != 0) {
        mObject->showModel(0);
mObject->setTransparency(1.0f);
    }
    mObject->setupModel();
    mHoldTime = 0;
    mReloadDelay = 0;
    if (!(mObject->mKindFlags & cf::CfObject::KIND_AIRBORNE)) {
        mHoldTime = 1;
    }
    if (gmGameFlags & GAME_FLAG_EVENT_STARTED) {
        mObject->setColiEnabled(0);
    } else if (mObject->mTarget[0] != nullptr) {
        CColiProcTarget* collision = entry->mInfo->getCollisionData(entry);
        if (collision != nullptr) {
            mObject->mColi.setSpec(collision);
        }
    }
    if (isVisible != 0) {
        mObject->mObjectFlags |= cf::CfObject::OBJ_VISIBLE;
    }
    if (mObject->mKindFlags & cf::CfObject::KIND_NPC) {
        mObject->startAct(mObject->mActId, 0, -1, 1);
    }
    mObject->mLoadFlags &= -3;
    if (mObject->mModel != nullptr) {
        mObject->mModel->setEyeState(0);
    }
    if (mObject->mKindFlags & cf::CfObject::KIND_ENE) {
        cf::CfObjectEne* ene = static_cast<cf::CfObjectEne*>(mObject);
        if (ene->mSpawnFlags & (cf::CfObjectEne::SPAWN_APPEARS | cf::CfObjectEne::SPAWN_ACT_1)) {
            // mModel is not tested for null.
            mObject->mModel->setHideWhenCulled(0);
            mObject->fadeIn(2.0f);
        }
    }
    setupModel();
}

// State 2: hold an enemy until mHoldTime has passed, then let it move.
void cf::CfResReloadImpl::tickReloadState() {
    if (mObject->mLoadFlags & cf::CfObject::LOAD_UNLOAD) {
        release();
    }
    if (mState == STATE_REQUEST) {
        return;
    }
    cf::CfObjectEne* obj = getObjectEne(mObject);
    if (obj != nullptr && (obj->mSpawnFlags & cf::CfObjectEne::SPAWN_APPEARS)) {
        if (mObject->isMoveAllowed()) {
            mReloadDelay = 0;
        } else {
            return;
        }
    }
    int skipReload = (mObject->mKindFlags >> 27) & 1;
    if (mObject->mTarget[0] != nullptr) {
        if (mObject->mTarget[0]->mFlags.test(CActParamAnim::ANIM_HOVER) || mObject->mTarget[0]->mFlags.test(CActParamAnim::ANIM_NO_GRAVITY)) {
            skipReload = 1;
        }
    }
    if (obj != nullptr) {
        if (mObject->mObjectFlags & cf::CfObject::OBJ_VISIBLE) {
            if (skipReload == 0) {
                // A const function: the flags are read again for the change.
                if (!obj->testSpawnFlags(cf::CfObjectEne::SPAWN_APPEARS | cf::CfObjectEne::SPAWN_ACT_1)) {
                    obj->mSpawnFlags &= ~cf::CfObjectEne::SPAWN_HELD;
                    // Held until it stands on the ground, unless it swims.
                    if (!(mObject->mTarget[0] != nullptr &&
                          (mObject->mTarget[0]->mFlags.test(CActParamAnim::ANIM_ON_GROUND)))) {
                        if (!(obj->mActorFlags & cf::CActorParam::ACTOR_FLAG_SWIMS)) {
                            obj->mSpawnFlags |= cf::CfObjectEne::SPAWN_HELD;
                        }
                    }
                    // Not in the water either.
                    if (mObject->mTarget[0] != nullptr &&
                        (mObject->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER)) {
                        obj->mSpawnFlags &= ~cf::CfObjectEne::SPAWN_HELD;
                    }
                    if ((obj->mSpawnFlags & cf::CfObjectEne::SPAWN_HELD) || (s8)mHoldTime-- > 0) {
                        mObject->stopFade();
                        mObject->setTransparency(0.999f);
                        return;
                    }
                    mHoldTime = 0;
                    obj->mSpawnFlags &= ~cf::CfObjectEne::SPAWN_HELD;
                }
            }
        }
    }
    if (obj != nullptr) {
        obj->mSpawnFlags &= ~(cf::CfObjectEne::SPAWN_APPEARS | cf::CfObjectEne::SPAWN_ACT_1);
    }
    mObject->fadeIn(20.0f);
    mState++;
}

void cf::CfResReloadImpl::setupModel() {
    if (!mObject->hasObjectName()) {
        mObject->setObjectName(mObject->getModelName());
    }
    if (mObject->mImpl) {
        mObject->mImpl->addModelCallback();
    }
    if (mObject->mModel) {
        float v;
        if (mObject->isActor()) {
            v = static_cast<cf::CfObjectActor*>(mObject)->getScale();
        } else {
            v = mObject->getObjScale();
        }
        CScnItemModelNw4r* model = mObject->mModel;
        model->mScale.x = v;
        model->mScale.y = v;
        model->mScale.z = v;
    }
}

// Drop the models and start over from state 0.
void cf::CfResReloadImpl::release() {
    mObject->releaseModelAndMotion();
    mObject->mLoadFlags &= 0xFFD88C0C;  // clears 0x002773F3 flag bits
    mReloadDelay = 3;
    mState = STATE_REQUEST;
    cf::CfObjectEff::detachFromAll(mObject);
    if (mEntrySerial != 0) {
        mEntrySerial = 0;
        mEntryIndex = -1;
    }
}

// Invalidate the table entry first, so that the archive is read again (used
// when the voice language changes).
void cf::CfResReloadImpl::forceReload() {
    if (mEntryIndex >= 0) {
        CfRes::tryReregisterSlot(mEntryIndex, mObject->mResToken);
    }
    release();
}

void cf::CfResReloadImpl::resetReloadIfFlagged() {
    if (!(mObject->mLoadFlags & cf::CfObject::LOAD_UNLOAD)) {
        return;
    }
    release();
}

// Run the handler of the current state.
void cf::CfResReloadImpl::update() {
    if (mState < STATE_COUNT) {
        (this->*sCfResReloadImplStepTable[mState])();
    }
}

int cf::CfResReloadImpl::vfunc64() { return 1; }

void cf::CfResReloadImpl::setResId(int index, u32 value) {
    if (index < 2) {
        mResIds[index] = value;
    }
}

cf::CfResReloadImpl::~CfResReloadImpl() {}

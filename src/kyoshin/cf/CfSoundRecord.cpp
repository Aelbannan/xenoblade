#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/util/MemManager.hpp"
#include <math.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/menu/CMenuPause.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"

using namespace cf;

// Array iteration in the style of BOOST_FOREACH. The cursor and the end are
// iterator objects, and the inner loop runs once per element to bind the
// element reference. The flag is false while the body runs, so a `break` in
// the body leaves it false and ends the outer loop as well.
template <typename T>
class ForeachIterator {
public:
    ForeachIterator(T* item) : mItem(item) {}
    T*& base() { return mItem; }
    void next() { ++base(); }
    T& operator*() const { return *mItem; }
    bool operator!=(const ForeachIterator& other) const { return mItem != other.mItem; }

private:
    T* mItem;
};

template <typename T, int N>
inline ForeachIterator<T> foreachBegin(T (&array)[N]) {
    return ForeachIterator<T>(array);
}

template <typename T, int N>
inline ForeachIterator<T> foreachEnd(T (&array)[N]) {
    return ForeachIterator<T>(array + N);
}

// Advances the cursor unless the body left the loop.
template <typename T>
inline void foreachNext(const bool& doContinue, ForeachIterator<T>& cursor) {
    if (doContinue) {
        cursor.next();
    }
}

#define FOREACH(TYPE, VAR, ARRAY)                                              \
    ForeachIterator<TYPE> cursor_ = foreachBegin(ARRAY);                       \
    ForeachIterator<TYPE> end_ = foreachEnd(ARRAY);                            \
    for (bool continue_ = true; continue_ && cursor_ != end_;                  \
         foreachNext(continue_, cursor_))                                      \
        if (continue_ = false) {                                               \
        } else                                                                 \
            for (TYPE& VAR = *cursor_; !continue_; continue_ = true)

// name-guess: gives the slot free.
inline void CfSoundSlot::release() {
    mId = 0xFFFF;
    mFlags = 0;
    mRecordIndex = -1;
}

CfSoundSlot::CfSoundSlot() {
    mId = 0xFFFF;
    mObjectId = 0;
    mRange = 30.0f;
    mVolume = 1.0f;
    mFlags = 0;
    mPointId = 0;
    mRecordIndex = -1;
}

// The position of the sound: a point of its object when mPointId names one,
// else the centre of the object's model, else the object's position. 0 when the
// object is gone. Sounds without an object keep the position they started with.
s32 CfSoundSlot::readSlotPosition(ml::CVec3* out) {
    s32 result = 1;
    if (mPointId != 0 && mObjectId != 0) {
        mFlags |= SLOT_AT_POINT;
        CfObject* obj = findObjectById(mObjectId);
        if (obj != nullptr) {
            ml::CMat34* mtx = obj->getEffectPointMatrix(mPointId);
            if (mtx != nullptr) {
                ml::CVec3 pos = mtx->getTranslation();
                *out = pos;
                return 1;
            }
        }
        result = 0;
    } else if (mObjectId != 0) {
        mFlags |= SLOT_AT_OBJECT;
        CfObjectModel* obj = static_cast<CfObjectModel*>(findObjectById(mObjectId));
        if (obj != nullptr) {
            if (obj != nullptr && obj->mModel != nullptr) {
                *out = ml::CVec3(obj->mModel->mBound.mCenter);
            } else {
                *out = *obj->getPosVector();
            }
            return 1;
        }
        result = 0;
    } else {
        mFlags |= SLOT_FIXED;
    }
    *out = mPos;
    return result;
}

// Follow the object and set volume and pan by the distance from the camera.
// Out of range the sound falls silent or ends.
void CfSoundSlot::updateSlot() {
    bool isPositioned = mFlags & SLOT_POSITIONED;
    if (isPositioned) {
        cf::CfCam* camMan = cf::CfGameManager::getCamera();
        if (camMan != nullptr) {
            readSlotPosition(&mPos);
            CScnItemCamera* cam = camMan->mCamera;
            ml::CVec3 diff = mPos - cam->mTransform.mPrevPos;
            f32 distSq = diff.x * diff.x + diff.z * diff.z;
            f32 len = nw4r::math::FSqrt(distSq);
            if (len >= mRange ||
                ml::math::abs(diff.y) >= mRange) {
                // Out of range: a sound with an object only falls silent and a
                // looping one keeps its slot.
                if ((mFlags & (CfSoundSlot::SLOT_AT_OBJECT | CfSoundSlot::SLOT_AT_POINT)) != 0) {
                    mHandle.SetVolume(0.0f, 0);
                } else if ((mFlags & SLOT_LOOPS) != 0) {
                    mHandle.Stop(0);
                } else {
                    mHandle.Stop(0);
                    release();
                }
            } else {
                if (gSoundIsPositionalOff != 0) {
                    mHandle.SetVolume(0.0f, 15);
                } else {
                    CScn* scn = cf::CfRes::getScene();
                    CScnItemCamera* camera = scn->findCamera(-1);
                    f32 pan;
                    f32 vol;
                    CamMan_ComputeViewFalloff(&pan, &vol, camera,
                                  &mPos,
                                  5.0f,
                                  5.0f + mRange);
                    // A looping sound starts again when it comes back into range.
                    if ((mFlags & SLOT_LOOPS) != 0 && !mHandle.IsAttachedSound()) {
                        mRecord->startSlotSound(mSoundIndex, vol * mVolume, 0, this);
                    }
                    if (scn != nullptr) {
                        ml::CCol4* fade = scn->getFadeColor();
                        vol = vol * (1.0f - fade->a);
                    }
                    mHandle.SetVolume(vol * mVolume, 0);
                    mHandle.SetPan(pan);
                }
            }
        }
    }
}

// Stops the sounds with one of the flags in `mask`.
void cf::CfSoundMan::stopSlotsByMask(u32 mask, int fadeFrames) {
    u16 mask16 = (u16)mask;
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mHandle.IsAttachedSound() && (p->mFlags & mask16) != 0) {
            p->mHandle.Stop(fadeFrames);
        }
    }
}

// The slot with an id, or null.
CfSoundSlot* cf::CfSoundMan::findSlotById(u32 id) {
    if (id != 0xFFFF) {
        for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
            if (id == p->mId) {
                return p;
            }
        }
    }
    return nullptr;
}

// Updates the slots in use and frees those whose sound has ended.
void cf::CfSoundMan::sweepIdleSlots() {
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mHandle.IsAttachedSound() ||
            (p->mId != 0xFFFF && (p->mFlags & CfSoundSlot::SLOT_LOOPS) != 0)) {
            p->updateSlot();
        } else {
            p->release();
        }
    }
}

// Stops all sounds and frees their slots.
void cf::CfSoundMan::resetAllSlots(s32 fadeFrames) {
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        p->mHandle.Stop(fadeFrames);
        p->release();
    }
}

// Stops all sounds of an object and frees their slots.
void cf::CfSoundMan::stopSlotsOfObject(u32 objectId, s32 fadeFrames) {
    if (objectId == 0) {
        return;
    }
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mHandle.IsAttachedSound() && p->mObjectId == objectId) {
            p->mHandle.Stop(fadeFrames);
            p->release();
        }
    }
}

CfSoundRecord::CfSoundRecord()
    : mFlag(0), mPlayerMemSize(0), mFreeBuffer(nullptr), mFreeSize(0),
      mMemRegion(-1) {}

// name-guess: closes the archive and gives the memory of the player back.
inline void CfSoundRecord::shutdown() {
    if ((mFlag & FLAG_READY) != 0) {
        mArchivePlayer.Shutdown();
        mArchive.Shutdown();
    }
    if (mMemRegion != 0xFFFFFFFF && mPlayerMem != nullptr) {
        mtl::MemManager::deallocate(mPlayerMem);
        mPlayerMem = nullptr;
    }
    mMemRegion = -1;
    mPlayerMem = nullptr;
    mWorkSize = 0;
    mFlag = 0;
}

void CfSoundRecord::releaseRecord() {
    shutdown();
}

bool CfSoundRecord::loadRecordBuffer(u8* data, u32 size, u32 bufSize) {
    shutdown();
    mData = data;
    mDataSize = (size + 0x1F) & ~0x1F;
    mBufferSize = bufSize;
    mFreeBuffer = data + mDataSize;
    mFreeSize = bufSize - mDataSize;
    bool ok = mArchive.Setup(data);
    mPlayerMemSize =
        (mArchivePlayer.GetRequiredMemSize(&mArchive) + 0x1F) & ~0x1F;
    return ok;
}

bool CfSoundRecord::commitRecordSetup(void* work, u32 workSize, u32 playableCount) {
    mPlayerMem = work;
    mWorkSize = workSize;
    if (work == nullptr || workSize == 0) {
        // Take the work memory from the rest of the data buffer.
        mPlayerMem = mFreeBuffer;
        mFreeBuffer = mFreeBuffer + mPlayerMemSize;
        mFreeSize = mFreeSize - mPlayerMemSize;
    }
    u32 i;
    bool ok = mArchivePlayer.Setup(&mArchive, mPlayerMem,
                                        mPlayerMemSize, nullptr, 0);
    if (ok) {
        mFlag |= FLAG_READY;
    }
    if (playableCount != 0 && (mFlag & FLAG_READY) != 0) {
        for (i = 0; i < mArchive.GetPlayerCount(); i++) {
            mArchivePlayer.GetSoundPlayer(i).SetPlayableSoundCount(playableCount);
        }
    }
    return ok;
}

void CfSoundRecord::setRecordFxSend(nw4r::snd::AuxBus bus, float volume) {
    if ((mFlag & FLAG_READY) == 0) {
        return;
    }
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).SetFxSend(bus, volume);
    }
}

void CfSoundRecord::tickRecordPlayer() {
    if ((mFlag & FLAG_READY) == 0) {
        return;
    }
    mArchivePlayer.Update();
}

// Binary search for the sound with a user parameter; -1 when there is none.
int CfSoundRecord::lookupSoundByParam(s32 target) {
    if ((mFlag & FLAG_READY) != 0 && target != -1) {
        int lo;
        int hi = mArchive.GetSoundCount();
        lo = 0;
        while (lo <= hi) {
            int mid = (lo + hi) >> 1;
            int userParam = (int)mArchive.GetSoundUserParam(mid);
            int diff = target - userParam;
            if (diff == 0) {
                return mid;
            }
            if (diff > 0) {
                lo = mid + 1;
            } else {
                hi = mid - 1;
            }
        }
    }
    return -1;
}

void cf::CfSoundMan::playFailHook() {}

static inline CfSoundSlot* findFreeSlot() {
    CfSoundSlot* p = gCfSoundSlots.mSlots;
    for (; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mId == 0xFFFF) {
            return p;
        }
    }
    return nullptr;
}

// Starts sound `id` in a slot: the given one, or a free one, which gets a new
// slot id. Returns the slot id, 0xFFFF on failure.
u32 CfSoundRecord::startSlotSound(s32 id, float volume,
                             u32 fadeFrames, CfSoundSlot* slotParam) {
    bool idValid = (id != -1);
    u32 slotId = 0xFFFF;
    if ((mFlag & FLAG_READY) == 0) {
        return slotId;
    }
    CfSoundSlot* slot = slotParam;
    if (slot == nullptr) {
        slot = findFreeSlot();
    }
    if (idValid && slot != nullptr) {
        nw4r::snd::SoundStartable::StartResult startResult =
            mArchivePlayer.detail_StartSound(&slot->mHandle,
                                                  (u32)id, nullptr);
        if (startResult == nw4r::snd::SoundStartable::START_SUCCESS) {
            if (slotParam != nullptr) {
                slotId = slotParam->mId;
            } else {
                gSoundSlotIdCounter++;
                if (gSoundSlotIdCounter == 0xFFFF) {
                    gSoundSlotIdCounter++;
                }
                slotId = gSoundSlotIdCounter;
                slot->mFlags = 0;
                slot->mRange = 30.0f;
                slot->mPointId = 0;
                slot->mObjectId = 0;
                slot->mRecordIndex = -1;
                slot->mId = slotId;
                slot->mRecord = this;
                slot->mSoundIndex = id;
                slot->mRecordIndex = (this != nullptr) ? mIndex : -1;
            }
            if (fadeFrames != 0) {
                slot->mHandle.SetVolume(0.0f, 0);
            }
            slot->mHandle.SetVolume(volume, (int)fadeFrames);
        } else {
            cf::CfSoundMan::playFailHook();
        }
    }
    return slotId;
}

// Starts the sound with a user parameter in a free slot. Returns the slot id,
// 0xFFFF on failure.
static inline u32 startSoundByParam(CfSoundRecord* rec, s32 userParam,
                                    float volume, u32 fadeFrames) {
    int soundId = rec->lookupSoundByParam(userParam);
    if (soundId == -1) {
        return 0xFFFF;
    }
    return rec->startSlotSound(soundId, volume, fadeFrames, nullptr);
}

u32 CfSoundRecord::startRecordSound(s32 sound, float volume, u32 fadeFrames) {
    return startSoundByParam(this, sound, volume, fadeFrames);
}

static inline CfSoundSlot* findSlotById(u16 id) {
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        if (id == p->mId) {
            return p;
        }
    }
    return nullptr;
}

// Starts a sound at a fixed position, silent until the first slot update.
u32 CfSoundRecord::startSoundAt(u32 sound, const ml::CVec3* pos,
                             float volume, float range) {
    u32 slotId = startSoundByParam(this, sound, 0.0f, 0);
    if ((u16)slotId != 0xFFFF) {
        CfSoundSlot* slot = findSlotById(slotId);
        slot->mFlags |= CfSoundSlot::SLOT_POSITIONED;
        slot->mPos = *pos;
        slot->mRange = range;
        slot->mVolume = volume;
    }
    return slotId;
}

// Starts a sound that follows an object.
u32 CfSoundRecord::startSoundAtObject(s32 sound, u32 objectId,
                             float volume, float range) {
    CfObject* obj = findObjectById(objectId);
    if (obj == nullptr) {
        return 0xFFFF;
    }
    u32 slotId = startSoundByParam(this, sound, 0.0f, 0);
    if ((u16)slotId != 0xFFFF) {
        CfSoundSlot* slot = findSlotById(slotId);
        slot->mFlags |= CfSoundSlot::SLOT_POSITIONED;
        slot->mObjectId = objectId;
        slot->mPos = *obj->getPosVector();
        slot->mRange = range;
        slot->mVolume = volume;
        slot->updateSlot();
    }
    return slotId;
}

void CfSoundRecord::pauseRecordVoices(bool pause, int fade) {
    if ((mFlag & FLAG_READY) == 0) {
        return;
    }
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).PauseAllSound(pause, fade);
    }
}

void CfSoundRecord::stopRecordVoices(s32 fadeFrames) {
    if ((mFlag & FLAG_READY) == 0) {
        return;
    }
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).StopAllSound(fadeFrames);
    }
}

void CfSoundRecord::setSoundVolume(u32 slotId, u32 fadeFrames,
                              float volume) {
    if ((mFlag & FLAG_READY) == 0) {
        return;
    }
    FOREACH(CfSoundSlot, slot, gCfSoundSlots.mSlots) {
        if (slotId == slot.mId) {
            slot.mHandle.SetVolume(volume, (int)fadeFrames);
        }
    }
}

// Stops a playing sound when the request is for it.
struct CfSoundStopFunc {
    CfSoundStopFunc(cf::CfSoundPauseParam* param) : mParam(param) {}
    void operator()(nw4r::snd::SoundHandle& handle) {
        u32 id = handle.GetId();
        if (id == mParam->mSoundId || mParam->mSoundId == -1) {
            handle.Stop(mParam->mFadeFrames);
        }
    }
    cf::CfSoundPauseParam* mParam;
};

void CfSoundRecord::stopRecordSounds(s32 sound, u32 fadeFrames) {
    int id = lookupSoundByParam(sound);
    if (!(mFlag & FLAG_READY)) {
        return;
    }
    gCfSoundPauseParam.mSoundId = id;
    gCfSoundPauseParam.mFadeFrames = fadeFrames;
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).ForEachSound(CfSoundStopFunc(&gCfSoundPauseParam), false);
    }
}

void CfSoundRecord::stopSlot(u32 slotId, s32 fadeFrames) {
    if ((mFlag & FLAG_READY) == 0) {
        return;
    }
    FOREACH(CfSoundSlot, slot, gCfSoundSlots.mSlots) {
        if (slotId == slot.mId) {
            slot.mHandle.Stop(fadeFrames);
            slot.release();
        }
    }
}

// Pauses or resumes a playing sound when the request is for it.
void cf::CfSoundMan::pauseMatchingSlot(nw4r::snd::SoundHandle& handle) {
    CfSoundPauseParam* param = &gCfSoundPauseParam;
    u32 soundId = handle.GetId();
    s32 target = param->mSoundId;
    if (soundId == target || target == -1) {
        handle.Pause(param->mPause != 0, param->mFadeFrames);
    }
}

void CfSoundRecord::pauseRecordSounds(s32 sound, u32 pauseFlag,
                              u32 fadeFrames) {
    int id = lookupSoundByParam(sound);
    if (!(mFlag & FLAG_READY)) {
        return;
    }
    gCfSoundPauseParam.mSoundId = id;
    gCfSoundPauseParam.mFadeFrames = fadeFrames;
    gCfSoundPauseParam.mPause = pauseFlag;
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).ForEachSound(cf::CfSoundMan::pauseMatchingSlot, false);
    }
}

void CfSoundRecord::setSoundPan(u32 slotId, float pan) {
    if ((mFlag & FLAG_READY) == 0) {
        return;
    }
    FOREACH(CfSoundSlot, slot, gCfSoundSlots.mSlots) {
        if (slotId == slot.mId) {
            slot.mHandle.SetPan(pan);
        }
    }
}

// Sets flags of a slot.
void CfSoundRecord::setSlotFlags(u32 slotId, u32 flags) {
    if ((mFlag & FLAG_READY) == 0) {
        return;
    }
    FOREACH(CfSoundSlot, slot, gCfSoundSlots.mSlots) {
        if (slotId == slot.mId) {
            slot.mFlags |= (u16)flags;
            return;
        }
    }
}

CfSoundSlotTable gCfSoundSlots;

// The current stop or pause request.
CfSoundPauseParam gCfSoundPauseParam;

// Last slot id that startSlotSound has given out.
u16 gSoundSlotIdCounter;

// Nonzero = the sounds with a position are silent. name-guess
u8 gSoundIsPositionalOff;

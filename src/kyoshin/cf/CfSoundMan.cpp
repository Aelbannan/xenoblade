#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/core/code_804E36DC.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/util/MemManager.hpp"
#include <math.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/menu/CMenuPause.hpp"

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

CfSoundSlot::CfSoundSlot() {
    mId = 0xFFFF;
    mSoundId = 0;
    field_0x18 = 30.0f;
    field_0x1C = 1.0f;
    field_0x2A = 0;
    field_0x2C = 0;
    field_0x2E = -1;
}

// The position of the sound: a point of its object when field_0x2C names one,
// else the centre of the object's model, else the object's position. 0 when the
// object is gone. Sounds without an object keep the position they started with.
s32 CfSoundSlot::readSlotPosition(ml::CVec3* out) {
    s32 result = 1;
    if (field_0x2C != 0 && mSoundId != 0) {
        field_0x2A |= 4;
        CfObject* obj = findObjectById(mSoundId);
        if (obj != 0) {
            ml::CMat34* mtx = obj->CfObject_getPosSample(field_0x2C);
            if (mtx != 0) {
                ml::CVec3 pos = mtx->getTranslation();
                *out = pos;
                return 1;
            }
        }
        result = 0;
    } else if (mSoundId != 0) {
        field_0x2A |= 2;
        CfObjectModel* obj = static_cast<CfObjectModel*>(findObjectById(mSoundId));
        if (obj != 0) {
            if (obj != 0 && obj->mSubObj98 != 0) {
                *out = ml::CVec3(obj->mSubObj98->mBoundCenter);
            } else {
                *out = *obj->CfObject_getPosVector();
            }
            return 1;
        }
        result = 0;
    } else {
        field_0x2A |= 8;
    }
    *out = mPos;
    return result;
}

// Follow the object and set volume and pan by the distance from the camera.
// Out of range the sound falls silent or ends.
void CfSoundSlot::updateSlot() {
    bool active = field_0x2A & 1;
    if (active) {
        cf::CfCam* mgr = cf::CfGameManager::getCameraDataBlock();
        if (mgr != NULL) {
            readSlotPosition(&mPos);
            CScnItemCamera* cam = mgr->mCamera;
            ml::CVec3 diff = mPos - cam->mTransform.mPrevPos;
            f32 distSq = diff.x * diff.x + diff.z * diff.z;
            f32 len = nw4r::math::FSqrt(distSq);
            if (len >= field_0x18 ||
                ml::math::abs(diff.y) >= field_0x18) {
                // Out of range: fade out, stop, or tear down depending on
                // the slot mode bits (6 = fade, 0x10 = hard stop).
                u16 flags = field_0x2A;
                if ((flags & 6) != 0) {
                    mHandle.SetVolume(0.0f, 0);
                } else if ((flags & 0x10) != 0) {
                    mHandle.Stop(0);
                } else {
                    mHandle.Stop(0);
                    mId = 0xFFFF;
                    field_0x2A = 0;
                    field_0x2E = -1;
                }
            } else {
                if (gSoundSystemInitFlag != 0) {
                    // Mono output: fixed reference volume.
                    mHandle.SetVolume(0.0f, 15);
                } else {
                    CScn* scn = CfRes_getScene();
                    CScnItemCamera* camera = scn->findCamera(-1);
                    f32 pan;
                    f32 vol;
                    CamMan_ComputeViewFalloff(&pan, &vol, camera,
                                  &mPos,
                                  5.0f,
                                  5.0f + field_0x18);
                    // Restart a stopped looping slot with the computed gain.
                    if ((field_0x2A & 0x10) != 0 && !mHandle.IsAttachedSound()) {
                        field_0x20->startSlotSound(field_0x24, vol * field_0x1C, 0, this);
                    }
                    if (scn != NULL) {
                        ml::CCol4* fade = scn->getFadeColor();
                        vol = vol * (1.0f - fade->a);
                    }
                    mHandle.SetVolume(vol * field_0x1C, 0);
                    mHandle.SetPan(pan);
                }
            }
        }
    }
}

// Stops the sounds with one of the flags in `mask`.
void CfSoundMan_StopSlotsByMask(u32 mask, int stopFlag) {
    u16 mask16 = (u16)mask;
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mHandle.IsAttachedSound() && (p->field_0x2A & mask16) != 0) {
            p->mHandle.Stop(stopFlag);
        }
    }
}

// The slot with an id, or null.
CfSoundSlot* CfSoundMan_FindSlotById(u32 id) {
    if (id != 0xFFFF) {
        for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
            if (id == p->mId) {
                return p;
            }
        }
    }
    return 0;
}

// Updates the slots in use and frees those whose sound has ended.
void CfSoundMan_SweepIdleSlots() {
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mHandle.IsAttachedSound() ||
            (p->mId != 0xFFFF && (p->field_0x2A & 0x10) != 0)) {
            p->updateSlot();
        } else {
            p->mId = 0xFFFF;
            p->field_0x2A = 0;
            p->field_0x2E = -1;
        }
    }
}

// Stops all sounds and frees their slots.
void CfSoundMan_ResetAllSlots(s32 stopFlag) {
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        p->mHandle.Stop(stopFlag);
        p->mId = 0xFFFF;
        p->field_0x2A = 0;
        p->field_0x2E = -1;
    }
}

// Stops all sounds of an object and frees their slots.
void CfSoundMan_StopSlotsOfSound(u32 soundId, s32 stopFlag) {
    if (soundId == 0) {
        return;
    }
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mHandle.IsAttachedSound() && p->mSoundId == soundId) {
            p->mHandle.Stop(stopFlag);
            p->mId = 0xFFFF;
            p->field_0x2A = 0;
            p->field_0x2E = -1;
        }
    }
}


CfSoundRecord::CfSoundRecord()
    : mFlag(0), field_0x10(0), field_0x20(0), field_0x24(0),
      field_0x28(-1) {}

void CfSoundRecord::releaseRecord() {
    if ((mFlag & 1) != 0) {
        mArchivePlayer.Shutdown();
        mArchive.Shutdown();
    }
    if (field_0x28 != 0xFFFFFFFF && field_0x14 != 0) {
        mtl::MemManager::deallocate(field_0x14);
        field_0x14 = 0;
    }
    field_0x28 = -1;
    field_0x14 = 0;
    field_0x18 = 0;
    mFlag = 0;
}

bool CfSoundRecord::loadRecordBuffer(u8* data, u32 size, u32 bufSize) {
    if (mFlag & 1) {
        mArchivePlayer.Shutdown();
        mArchive.Shutdown();
    }
    if (field_0x28 != 0xFFFFFFFF && field_0x14 != 0) {
        mtl::MemManager::deallocate(field_0x14);
        field_0x14 = 0;
    }
    field_0x28 = -1;
    field_0x14 = 0;
    field_0x18 = 0;
    mFlag = 0;
    field_0x04 = data;
    field_0x08 = (size + 0x1F) & ~0x1F;
    field_0x0C = bufSize;
    field_0x20 = data + field_0x08;
    field_0x24 = bufSize - field_0x08;
    bool ok = mArchive.Setup(data);
    field_0x10 =
        (mArchivePlayer.GetRequiredMemSize(&mArchive) + 0x1F) & ~0x1F;
    return ok;
}

bool CfSoundRecord::commitRecordSetup(void* work, u32 workSize, u32 playableCount) {
    field_0x14 = work;
    field_0x18 = workSize;
    if (work == 0 || workSize == 0) {
        // Take the work memory from the rest of the data buffer.
        field_0x14 = field_0x20;
        field_0x20 = field_0x20 + field_0x10;
        field_0x24 = field_0x24 - field_0x10;
    }
    u32 i;
    bool ok = mArchivePlayer.Setup(&mArchive, field_0x14,
                                        field_0x10, NULL, 0);
    if (ok) {
        mFlag |= 1;
    }
    if (playableCount != 0 && (mFlag & 1) != 0) {
        for (i = 0; i < mArchive.GetPlayerCount(); i++) {
            mArchivePlayer.GetSoundPlayer(i).SetPlayableSoundCount(playableCount);
        }
    }
    return ok;
}

void CfSoundRecord::setRecordFxSend(nw4r::snd::AuxBus bus, float volume) {
    if ((mFlag & 1) == 0) {
        return;
    }
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).SetFxSend(bus, volume);
    }
}

void CfSoundRecord::tickRecordPlayer() {
    if ((mFlag & 1) == 0) {
        return;
    }
    mArchivePlayer.Update();
}

// Binary search for the sound with a user parameter; -1 when there is none.
int CfSoundRecord::lookupSoundByParam(s32 target) {
    if ((mFlag & 1) != 0 && target != -1) {
        int lo;
        int hi = mArchive.GetSoundCount();
        lo = 0;
        while (lo <= hi) {
            int mid = (lo + hi) >> 1;
            int param = (int)mArchive.GetSoundUserParam(mid);
            int diff = target - param;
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

void CfSoundMan_PlayFailHook() {}

static inline CfSoundSlot* findFreeSlot() {
    CfSoundSlot* p = gCfSoundSlots.mSlots;
    for (; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mId == 0xFFFF) {
            return p;
        }
    }
    return 0;
}

// Starts sound `id` in a slot: the given one, or a free one, which gets a new
// slot id. Returns the slot id, 0xFFFF on failure.
u32 CfSoundRecord::startSlotSound(s32 id, float volume,
                             u32 fadeFrames, CfSoundSlot* slotParam) {
    bool idValid = (id != -1);
    u32 slotId = 0xFFFF;
    if ((mFlag & 1) == 0) {
        return slotId;
    }
    CfSoundSlot* slot = slotParam;
    if (slot == 0) {
        slot = findFreeSlot();
    }
    if (idValid && slot != 0) {
        nw4r::snd::SoundStartable::StartResult startResult =
            mArchivePlayer.detail_StartSound(&slot->mHandle,
                                                  (u32)id, NULL);
        if (startResult == nw4r::snd::SoundStartable::START_SUCCESS) {
            if (slotParam != 0) {
                slotId = slotParam->mId;
            } else {
                gSoundSlotIdCounter++;
                if (gSoundSlotIdCounter == 0xFFFF) {
                    gSoundSlotIdCounter++;
                }
                slotId = gSoundSlotIdCounter;
                slot->field_0x2A = 0;
                slot->field_0x18 = 30.0f;
                slot->field_0x2C = 0;
                slot->mSoundId = 0;
                slot->field_0x2E = -1;
                slot->mId = slotId;
                slot->field_0x20 = this;
                slot->field_0x24 = id;
                slot->field_0x2E = (this != 0) ? field_0x1C : -1;
            }
            if (fadeFrames != 0) {
                slot->mHandle.SetVolume(0.0f, 0);
            }
            slot->mHandle.SetVolume(volume, (int)fadeFrames);
        } else {
            CfSoundMan_PlayFailHook();
        }
    }
    return slotId;
}

// Resolves a sound id by user param and starts it on a free slot. Returns the
// slot's 16-bit id, or 0xFFFF when the param is unknown or the start fails.
static inline u32 startSoundByParam(CfSoundRecord* rec, s32 userParam,
                                    float volume, u32 fadeFrames) {
    int soundId = rec->lookupSoundByParam(userParam);
    if (soundId == -1) {
        return 0xFFFF;
    }
    return rec->startSlotSound(soundId, volume, fadeFrames, 0);
}

u32 CfSoundRecord::startRecordSound(s32 userParam, float f1, u32 b) {
    return startSoundByParam(this, userParam, f1, b);
}

// Scans the 64-entry sound-slot table for the slot with the given id.
static inline CfSoundSlot* findSlotById(u16 id) {
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        if (id == p->mId) {
            return p;
        }
    }
    return 0;
}

// Starts a sound at a fixed position, silent until the first slot update.
u32 CfSoundRecord::startTableSound(u32 a, const ml::CVec3* pos,
                             float gain1, float gain2) {
    u32 slotId = startSoundByParam(this, a, 0.0f, 0);
    if ((u16)slotId != 0xFFFF) {
        CfSoundSlot* slot = findSlotById(slotId);
        slot->field_0x2A |= 1;
        slot->mPos = *pos;
        slot->field_0x18 = gain2;
        slot->field_0x1C = gain1;
    }
    return slotId;
}

// Starts a sound that follows the object with id `soundId`.
u32 CfSoundRecord::playSoundSimple(s32 param, u32 soundId,
                             float gainArg1, float gainArg2) {
    CfObject* src = findObjectById(soundId);
    if (src == 0) {
        return 0xFFFF;
    }
    u32 slotId = startSoundByParam(this, param, 0.0f, 0);
    if ((u16)slotId != 0xFFFF) {
        CfSoundSlot* slot = findSlotById(slotId);
        slot->field_0x2A |= 1;
        slot->mSoundId = soundId;
        slot->mPos = *src->CfObject_getPosVector();
        slot->field_0x18 = gainArg2;
        slot->field_0x1C = gainArg1;
        slot->updateSlot();
    }
    return slotId;
}

void CfSoundRecord::pauseRecordVoices(bool pause, int fade) {
    if ((mFlag & 1) == 0) {
        return;
    }
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).PauseAllSound(pause, fade);
    }
}

void CfSoundRecord::stopRecordVoices(s32 mode) {
    if ((mFlag & 1) == 0) {
        return;
    }
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).StopAllSound(mode);
    }
}

void CfSoundRecord::setSoundVolume(u32 soundId, u32 fadeFrames,
                              float volume) {
    if ((mFlag & 1) == 0) {
        return;
    }
    FOREACH(CfSoundSlot, slot, gCfSoundSlots.mSlots) {
        if (soundId == slot.mId) {
            slot.mHandle.SetVolume(volume, (int)fadeFrames);
        }
    }
}

// Stops a playing sound when the request is for it.
struct CfSoundStopFunc {
    CfSoundStopFunc(cf::CfSoundPauseParam* param) : mParam(param) {}
    void operator()(nw4r::snd::SoundHandle& handle) {
        u32 id = handle.GetId();
        if (id == mParam->field_0x00 || mParam->field_0x00 == -1) {
            handle.Stop(mParam->field_0x04);
        }
    }
    cf::CfSoundPauseParam* mParam;
};

void CfSoundRecord::stopRecordSounds(s32 mode, u32 fadeFrames) {
    int id = lookupSoundByParam(mode);
    if (!(mFlag & 1)) {
        return;
    }
    gCfSoundPauseParam.field_0x00 = id;
    gCfSoundPauseParam.field_0x04 = fadeFrames;
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).ForEachSound(CfSoundStopFunc(&gCfSoundPauseParam), false);
    }
}

void CfSoundRecord::stopSound(u32 soundId, s32 stopFlag) {
    if ((mFlag & 1) == 0) {
        return;
    }
    FOREACH(CfSoundSlot, slot, gCfSoundSlots.mSlots) {
        if (soundId == slot.mId) {
            slot.mHandle.Stop(stopFlag);
            slot.mId = 0xFFFF;
            slot.field_0x2A = 0;
            slot.field_0x2E = -1;
        }
    }
}

// Pauses or resumes a playing sound when the request is for it.
void CfSoundMan_PauseMatchingSlot(nw4r::snd::SoundHandle& handle) {
    CfSoundPauseParam* g = &gCfSoundPauseParam;
    u32 soundId = handle.GetId();
    s32 target = g->field_0x00;
    if (soundId == target || target == -1) {
        handle.Pause(g->field_0x08 != 0, g->field_0x04);
    }
}

void CfSoundRecord::pauseRecordSounds(s32 targetId, u32 pauseFlag,
                              u32 fadeFrames) {
    int id = lookupSoundByParam(targetId);
    if (!(mFlag & 1)) {
        return;
    }
    gCfSoundPauseParam.field_0x00 = id;
    gCfSoundPauseParam.field_0x04 = fadeFrames;
    gCfSoundPauseParam.field_0x08 = pauseFlag;
    for (u32 i = 0; i < mArchive.GetPlayerCount(); i++) {
        mArchivePlayer.GetSoundPlayer(i).ForEachSound(CfSoundMan_PauseMatchingSlot, false);
    }
}

void CfSoundRecord::setSoundPan(u32 soundId, float pan) {
    if ((mFlag & 1) == 0) {
        return;
    }
    FOREACH(CfSoundSlot, slot, gCfSoundSlots.mSlots) {
        if (soundId == slot.mId) {
            slot.mHandle.SetPan(pan);
        }
    }
}

// Sets flags of a slot.
void CfSoundRecord::applySlotGain(u32 a, u32 b) {
    if ((mFlag & 1) == 0) {
        return;
    }
    FOREACH(CfSoundSlot, slot, gCfSoundSlots.mSlots) {
        if (a == slot.mId) {
            slot.field_0x2A |= (u16)b;
            return;
        }
    }
}

CfSoundSlotTable gCfSoundSlots;

// Request block shared by the per-player stop and pause walks.
CfSoundPauseParam gCfSoundPauseParam;

// Last slot id handed out by startSlotSound (0xFFFF is skipped).
u16 gSoundSlotIdCounter;

// Nonzero while the slot update plays every positional sound at the fixed
// mono volume; the manager constructor clears it.
u8 gSoundSystemInitFlag;

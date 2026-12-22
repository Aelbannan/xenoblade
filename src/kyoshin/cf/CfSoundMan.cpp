#include "monolib/scn/CScnItemCamera.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/CfSoundMan.hpp"
#include "monolib/core/code_804E36DC.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/util/MemManager.hpp"
#include <math.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfGameManager.hpp"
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

// Initializes a sound-slot record: clears the playing sound, marks the id
// invalid, and applies the default volume/gain constants.
CfSoundSlot::CfSoundSlot() {
    mId = 0xFFFF;
    mSoundId = 0;
    field_0x18 = 30.0f;
    field_0x1C = 1.0f;
    field_0x2A = 0;
    field_0x2C = 0;
    field_0x2E = -1;
}

// Writes the sound slot's current position into out (3 words) and reports
// success. When the slot has an active voice handle (field_0x2C != 0 and a
// sound-id buffer), the position comes from the voice source's vf73 query;
// otherwise it comes from the source's sub-position object (field_0x98) or
// its vf41 position block, or finally the slot's own position fields.
// The nested `obj != 0 && obj->field_0x98 != 0` re-check reproduces the
// retail double-beq on the same compare (the second beq is dead) - same
// artifact as CfSoundMan_StopSlotsByMask's outer-&&-plus-inner-recheck.
s32 CfSoundSlot::readSlotPosition(CfSoundActorPos* out) {
    CfSoundSlot* slot = this;
    s32 result = 1;
    if (slot->field_0x2C != 0 && slot->mSoundId != 0) {
        slot->field_0x2A |= 4;
        CfSoundActorSrc* obj =
            (CfSoundActorSrc*)findObjectById((int)slot->mSoundId);
        if (obj != 0) {
            CfSoundActorPos3* res =
                (CfSoundActorPos3*)obj->vf73(slot->field_0x2C);
            if (res != 0) {
                // Load z/y/x into named temps (f0/f1/f2 birth order) then
                // store x/y/z so frame slots stay 20/24/28. Direct t.x-first
                // was 98.0% (load order); t.z-first was 94.1% (store swap).
                CfSoundPos3f t;
                f32 z = res->field_0x2C;
                f32 y = res->field_0x1C;
                f32 x = res->field_0x0C;
                t.x = x;
                t.y = y;
                t.z = z;
                out->field_0x00 = *(u32*)&t.x;
                out->field_0x04 = *(u32*)&t.y;
                out->field_0x08 = *(u32*)&t.z;
                return 1;
            }
        }
        result = 0;
    } else if (slot->mSoundId != 0) {
        slot->field_0x2A |= 2;
        CfSoundActorSrc* obj =
            (CfSoundActorSrc*)findObjectById((int)slot->mSoundId);
        if (obj != 0) {
            if (obj != 0 && obj->field_0x98 != 0) {
                CfSoundActorSub98* sub = (CfSoundActorSub98*)obj->field_0x98;
                CfSoundPos3f t;
                t.x = sub->field_0x2DC;
                t.y = sub->field_0x2E0;
                t.z = sub->field_0x2E4;
                out->field_0x00 = *(u32*)&t.x;
                out->field_0x04 = *(u32*)&t.y;
                out->field_0x08 = *(u32*)&t.z;
            } else {
                CfSoundActorPos* pos = obj->getPosition();
                u32 v0 = pos->field_0x00;
                u32 v1 = pos->field_0x04;
                out->field_0x04 = v1;
                out->field_0x00 = v0;
                out->field_0x08 = pos->field_0x08;
            }
            return 1;
        }
        result = 0;
    } else {
        slot->field_0x2A |= 8;
    }
    // Both slot words are hoisted before the stores (retail loads r4/r0
    // back-to-back, then writes 4 then 0).
    u32 lo = slot->field_0x08;
    u32 hi = slot->field_0x0C;
    out->field_0x04 = hi;
    out->field_0x00 = lo;
    out->field_0x08 = slot->field_0x10;
    return result;
}

// Retail calls this out of line from CfSoundMan_SweepIdleSlots;
// the full teardown body is a separate target.
// Per-slot update (retail CfSoundMan_UpdateSlot): refreshes the slot's position from
// its voice source, computes the camera-relative distance, and either fades /
// stops / tears down the slot (out-of-range paths) or restarts and re-gains
// it with distance-based volume and pan.
void CfSoundSlot::updateSlot() {
    CfSoundSlot* slot = this;
    bool active = slot->field_0x2A & 1;
    if (active) {
        cf::CfCam* mgr = cf::CfGameManager::getCameraDataBlock();
        if (mgr != NULL) {
            // Refresh the slot's stored position in place (out = slot + 8).
            slot->readSlotPosition((CfSoundActorPos*)&slot->field_0x08);
            CScnItemCamera* cam = mgr->mCamera;
            // Horizontal distance and height are range-checked separately.
            ml::CVec3 diff = *(ml::CVec3*)&slot->field_0x08 - cam->mTransform.mPrevPos;
            f32 distSq = diff.x * diff.x + diff.z * diff.z;
            f32 len = nw4r::math::FSqrt(distSq);
            if (len >= slot->field_0x18 ||
                ml::math::abs(diff.y) >= slot->field_0x18) {
                // Out of range: fade out, stop, or tear down depending on
                // the slot mode bits (6 = fade, 0x10 = hard stop).
                u16 flags = slot->field_0x2A;
                if ((flags & 6) != 0) {
                    slot->mHandle.SetVolume(0.0f, 0);
                } else if ((flags & 0x10) != 0) {
                    slot->mHandle.Stop(0);
                } else {
                    slot->mHandle.Stop(0);
                    slot->mId = 0xFFFF;
                    slot->field_0x2A = 0;
                    slot->field_0x2E = -1;
                }
            } else {
                if (gSoundSystemInitFlag != 0) {
                    // Mono output: fixed reference volume.
                    slot->mHandle.SetVolume(0.0f, 15);
                } else {
                    CScn* scn = CfRes_getScene();
                    CfSndPoseBlock* pose = (CfSndPoseBlock*)scn->findCamera(-1);
                    f32 pan;
                    f32 vol;
                    CamMan_ComputeViewFalloff(&pan, &vol, pose,
                                  (CfSoundPos3*)&slot->field_0x08,
                                  5.0f,
                                  5.0f + slot->field_0x18);
                    // Restart a stopped looping slot with the computed gain.
                    if ((slot->field_0x2A & 0x10) != 0 && !slot->mHandle.IsAttachedSound()) {
                        ((CfSoundRecord*)slot->field_0x20)->startSlotSound(slot->field_0x24, vol * slot->field_0x1C, 0, slot);
                    }
                    if (scn != NULL) {
                        ml::CCol4* fade = scn->getFadeColor();
                        vol = vol * (1.0f - fade->a);
                    }
                    slot->mHandle.SetVolume(vol * slot->field_0x1C, 0);
                    slot->mHandle.SetPan(pan);
                }
            }
        }
    }
}

// Stops every sound slot whose flag word has any bit set in `mask`. The
// double null-check (outer && guard plus inner re-check) reuses one CR1
// compare - MWCC keeps the first compare in CR1 because the mask test
// clobbers CR0 in between (retail byte identity).
void CfSoundMan_StopSlotsByMask(u32 mask, int stopFlag) {
    u16 mask16 = (u16)mask;
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mHandle.IsAttachedSound() && (p->field_0x2A & mask16) != 0) {
            p->mHandle.Stop(stopFlag);
        }
    }
}

// Look up a sound-slot record by its 16-bit id in the 64-entry table.
// Returns the matching record or null (kept out-of-line for the tail call
// from CfSoundMan_TouchSlotById).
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

// Sweeps the 64-entry sound-slot table, tearing down (CfSoundMan_UpdateSlot) every
// slot that is in use - either a live sound or a valid id with the in-use
// flag (bit 4 of field_0x2A) set - and resetting idle slots to the unused
// state (id 0xFFFF, cleared flags). Kept out-of-line so the retail call
// from CfSoundMan_UpdateAllRecords survives.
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

// Sweeps the 64-entry sound-slot table: stops any playing sound with the
// given fade frames, then resets each slot's id/flag state to idle.
// Retail calls this out of line from CfSoundMan_StopAllModes.
void CfSoundMan_ResetAllSlots(s32 stopFlag) {
    for (CfSoundSlot* p = gCfSoundSlots.mSlots; p != gCfSoundSlots.mSlots + 64; p++) {
        p->mHandle.Stop(stopFlag);
        p->mId = 0xFFFF;
        p->field_0x2A = 0;
        p->field_0x2E = -1;
    }
}

// Stops the sound whose id matches `soundId` (if any slot is playing it),
// then resets the slot's id/flag state to idle. The double null-check (outer
// && guard plus inner re-check) reuses one CR1 compare - MWCC keeps the first
// compare in CR1 because the mSoundId test clobbers CR0 in between.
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

// Shuts down an active record: stops its archive player and archive, frees
// any sound-data buffer, then resets the record's id/flag state.
void CfSoundRecord::releaseRecord() {
    CfSoundRecord* rec = this;
    if ((rec->mFlag & 1) != 0) {
        rec->mArchivePlayer.Shutdown();
        rec->mArchive.Shutdown();
    }
    // Unsigned -1 compare: MWCC expands (u32)x != 0xFFFFFFFF into the
    // addis +1 / cmplwi 0xFFFF idiom (retail byte identity).
    if ((u32)rec->field_0x28 != 0xFFFFFFFF && rec->field_0x14 != 0) {
        mtl::MemManager::deallocate(rec->field_0x14);
        rec->field_0x14 = 0;
    }
    rec->field_0x28 = -1;
    rec->field_0x14 = 0;
    rec->field_0x18 = 0;
    rec->mFlag = 0;
}

bool CfSoundRecord::loadRecordBuffer(u8* data, u32 size, u32 bufSize) {
    CfSoundRecord* rec = this;
    // Shut down the embedded player/archive while the record is active.
    if (rec->mFlag & 1) {
        rec->mArchivePlayer.Shutdown();
        rec->mArchive.Shutdown();
    }
    // Free the previous sound-data buffer once the record id is invalidated.
    if ((u32)rec->field_0x28 != 0xFFFFFFFF && rec->field_0x14 != 0) {
        mtl::MemManager::deallocate(rec->field_0x14);
        rec->field_0x14 = 0;
    }
    // Re-arm the record with the caller buffer: store the buffer base,
    // 32-byte-aligned data size, and work-buffer size; the tail window
    // [data+aligned, bufSize) is recorded for the player's work area.
    rec->field_0x28 = -1;
    rec->field_0x14 = 0;
    rec->field_0x18 = 0;
    rec->mFlag = 0;
    rec->field_0x04 = (u32)data;
    rec->field_0x08 = (size + 0x1F) & ~0x1F;
    rec->field_0x0C = bufSize;
    rec->field_0x20 = (u32)(data + rec->field_0x08);
    rec->field_0x24 = bufSize - rec->field_0x08;
    bool ok = rec->mArchive.Setup(data);
    rec->field_0x10 =
        (rec->mArchivePlayer.GetRequiredMemSize(&rec->mArchive) + 0x1F) & ~0x1F;
    return ok;
}

bool CfSoundRecord::commitRecordSetup(u32 a, u32 b, u32 c) {
    CfSoundRecord* rec = this;
    rec->field_0x14 = (void*)a;
    rec->field_0x18 = b;
    if (a == 0 || b == 0) {
        // Re-arm from the existing buffer: the current end becomes the new
        // base, and the used size (field_0x10) is consumed from the tail.
        rec->field_0x14 = (void*)rec->field_0x20;
        rec->field_0x20 = rec->field_0x20 + rec->field_0x10;
        rec->field_0x24 = rec->field_0x24 - rec->field_0x10;
    }
    u32 i;
    bool ok = rec->mArchivePlayer.Setup(&rec->mArchive, rec->field_0x14,
                                        rec->field_0x10, NULL, 0);
    if (ok) {
        rec->mFlag |= 1;
    }
    if (c != 0 && (rec->mFlag & 1) != 0) {
        for (i = 0; i < rec->mArchive.GetPlayerCount(); i++) {
            rec->mArchivePlayer.GetSoundPlayer(i).SetPlayableSoundCount((int)c);
        }
    }
    return ok;
}

// Applies the FX-send volume `volume` to every player of an active record.
// The player count is re-queried every iteration (retail keeps the
// GetPlayerCount call in the loop test). Kept out-of-line so the retail call
// from CfSoundMan_ApplyFxSendAll survives.
void CfSoundRecord::setRecordFxSend(nw4r::snd::AuxBus bus, float volume) {
    CfSoundRecord* rec = this;
    if ((rec->mFlag & 1) == 0) {
        return;
    }
    for (u32 i = 0; i < rec->mArchive.GetPlayerCount(); i++) {
        rec->mArchivePlayer.GetSoundPlayer(i).SetFxSend(bus, volume);
    }
}

// If the sound slot is active (mFlag bit 0), advance its embedded
// SoundArchivePlayer. Tail-called into nw4r Update. Kept out-of-line so
// the retail call from CfSoundMan_UpdateAllRecords survives.
void CfSoundRecord::tickRecordPlayer() {
    CfSoundRecord* rec = this;
    if ((rec->mFlag & 1) == 0) {
        return;
    }
    rec->mArchivePlayer.Update();
}

// Binary search over the record's sound archive by user parameter: returns
// the sound id whose user param equals `target`, or -1. Guarded on the record
// being active (mFlag bit 0) and a non-sentinel target.
int CfSoundRecord::lookupSoundByParam(s32 target) {
    CfSoundRecord* rec = this;
    if ((rec->mFlag & 1) != 0 && target != -1) {
        // lo declared first (allocates r31) but assigned after the count call
        // so MWCC emits li r31,0 after it (retail scheduling/alloc).
        int lo;
        int hi = rec->mArchive.GetSoundCount();
        lo = 0;
        while (lo <= hi) {
            int mid = (lo + hi) >> 1;
            int param = (int)rec->mArchive.GetSoundUserParam(mid);
            // Single target - param evaluation feeds all three tests (retail
            // keeps the subf result in r0 and reuses its sign for the
            // lo/hi updates).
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

// No-op: called when nw4r sound playback starts successfully.
// Retained as an empty hook in the retail binary (single blr). Retail
// calls it from CfSoundMan_StartSlotSound's failure path, out of line.
void CfSoundMan_PlayFailHook() {}

// Scan the 64-entry sound-slot table for a free slot (mId == 0xFFFF).
// Kept as a static helper so MWCC inlines it (same rationale as
// findSlotById): for-form so the first iteration branches to the bottom
// condition test, matching the retail layout.
static inline CfSoundSlot* findFreeSlot() {
    CfSoundSlot* p = gCfSoundSlots.mSlots;
    for (; p != gCfSoundSlots.mSlots + 64; p++) {
        if (p->mId == 0xFFFF) {
            return p;
        }
    }
    return 0;
}

// Starts playback on the record's player using a sound slot: resolves the
// slot (a caller-provided one, or a free table slot scanned for by id),
// calls detail_StartSound through the player's SoundStartable, and on
// success fills in the slot record (fresh id from the counter, volume
// defaults, caller id) and applies the volume/fade. Returns the slot's
// 16-bit id, or 0xFFFF on any failure. The id != -1 test is materialized as
// a boolean early (the subfic/or/srwi idiom) because the retail keeps it in
// r5 across the free-slot scan.
u32 CfSoundRecord::startSlotSound(s32 id, float volume,
                             u32 fadeFrames, CfSoundSlot* slotParam) {
    CfSoundRecord* rec = this;
    bool idValid = (id != -1);
    u32 slotId = (1 << 16) - 1;
    if ((rec->mFlag & 1) == 0) {
        return slotId;
    }
    CfSoundSlot* slot = slotParam;
    if (slot == 0) {
        slot = findFreeSlot();
    }
    if (idValid && slot != 0) {
        nw4r::snd::SoundStartable::StartResult startResult =
            rec->mArchivePlayer.detail_StartSound((nw4r::snd::SoundHandle*)slot,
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
                slot->field_0x20 = (u32)rec;
                slot->field_0x24 = (u32)id;
                slot->field_0x2E = (rec != 0) ? rec->field_0x1C : -1;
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

// Starts the sound with the given user param (see startSoundByParam). Retail
// calls this out of line from CfSoundMan_PlayRequest.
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

// Starts a sound at volume 0 and places its slot at a fixed position: copies
// the caller's position block and the gain/range pair into the slot and marks
// it for the per-slot update. The slot lookup result is not checked (retail
// dereferences it unconditionally).
u32 CfSoundRecord::startTableSound(u32 a, const CfSoundSlotParam* param,
                             float gain1, float gain2) {
    u32 slotId = startSoundByParam(this, a, 0.0f, 0);
    if ((u16)slotId != 0xFFFF) {
        CfSoundSlot* slot = findSlotById(slotId);
        slot->field_0x2A |= 1;
        slot->field_0x08 = param->field_0x00;
        slot->field_0x0C = param->field_0x04;
        slot->field_0x10 = param->field_0x08;
        slot->field_0x18 = gain2;
        slot->field_0x1C = gain1;
    }
    return slotId;
}

// Actor-linked variant of startTableSound: resolves the voice source first
// (0xFFFF when it is gone), then links the slot to it, takes the position from
// the source and updates the slot right away.
u32 CfSoundRecord::playSoundSimple(s32 param, u32 soundId,
                             float gainArg1, float gainArg2) {
    CfSoundActorSrc* src = (CfSoundActorSrc*)findObjectById((int)soundId);
    if (src == 0) {
        return 0xFFFF;
    }
    u32 slotId = startSoundByParam(this, param, 0.0f, 0);
    if ((u16)slotId != 0xFFFF) {
        CfSoundSlot* slot = findSlotById(slotId);
        slot->field_0x2A |= 1;
        slot->mSoundId = soundId;
        CfSoundActorPos* pos = src->getPosition();
        *(ml::CVec3*)&slot->field_0x08 = *(const ml::CVec3*)pos;
        slot->field_0x18 = gainArg2;
        slot->field_0x1C = gainArg1;
        slot->updateSlot();
    }
    return slotId;
}

// Pauses or resumes every player of an active record. The player count is
// re-queried every iteration (retail keeps GetPlayerCount in the loop test).
void CfSoundRecord::pauseRecordVoices(bool pause, int fade) {
    CfSoundRecord* rec = this;
    if ((rec->mFlag & 1) == 0) {
        return;
    }
    for (u32 i = 0; i < rec->mArchive.GetPlayerCount(); i++) {
        rec->mArchivePlayer.GetSoundPlayer(i).PauseAllSound(pause, fade);
    }
}

// Stops every player in the record's SoundArchivePlayer with the given fade
// frames. The player count is re-queried every iteration (retail keeps the
// GetPlayerCount call in the loop test).
void CfSoundRecord::stopRecordVoices(s32 mode) {
    CfSoundRecord* rec = this;
    if ((rec->mFlag & 1) == 0) {
        return;
    }
    for (u32 i = 0; i < rec->mArchive.GetPlayerCount(); i++) {
        rec->mArchivePlayer.GetSoundPlayer(i).StopAllSound(mode);
    }
}

// Sets the volume of the sound slot whose 16-bit id matches `soundId` (only
// while the record is active, mFlag bit 0).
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

// Stop request for every sound playing through the record: resolves the
// target sound id by user param (CfSoundMan_LookupSoundByParam), publishes the request block
// read back by the sweep below, then walks each player's BasicSound list and
// stops every playing sound whose id matches the block's target word (or
// when the target is the "all" sentinel -1) via a temp handle.
// The ForEachSound callback reads the block through its param pointer.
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
    CfSoundRecord* rec = this;
    int id = rec->lookupSoundByParam(mode);
    if (!(rec->mFlag & 1)) {
        return;
    }
    gCfSoundPauseParam.field_0x00 = id;
    gCfSoundPauseParam.field_0x04 = fadeFrames;
    for (u32 i = 0; i < rec->mArchive.GetPlayerCount(); i++) {
        rec->mArchivePlayer.GetSoundPlayer(i).ForEachSound(CfSoundStopFunc(&gCfSoundPauseParam), false);
    }
}

// Stops the sound slot whose 16-bit id matches `soundId` and resets its
// id/flag state to idle.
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

// Pause request: pause the slot's sound when its id matches the global
// pause target (or the target is the "all sounds" sentinel -1), using the
// recorded fade frames.
void CfSoundMan_PauseMatchingSlot(nw4r::snd::SoundHandle& handle) {
    CfSoundPauseParam* g = &gCfSoundPauseParam;
    u32 soundId = handle.GetId();
    s32 target = g->field_0x00;
    if (soundId == target || target == -1) {
        handle.Pause(g->field_0x08 != 0, g->field_0x04);
    }
}

// Stop request for every sound playing through the record: resolves the
// target sound id by user param (CfSoundMan_LookupSoundByParam), publishes the pause/fade
// request block read back by CfSoundMan_PauseMatchingSlot, then walks each player's
// BasicSound list and pauses every playing sound via a temp handle.
void CfSoundRecord::pauseRecordSounds(s32 targetId, u32 pauseFlag,
                              u32 fadeFrames) {
    CfSoundRecord* rec = this;
    int id = rec->lookupSoundByParam(targetId);
    if (!(rec->mFlag & 1)) {
        return;
    }
    gCfSoundPauseParam.field_0x00 = id;
    gCfSoundPauseParam.field_0x04 = fadeFrames;
    gCfSoundPauseParam.field_0x08 = pauseFlag;
    for (u32 i = 0; i < rec->mArchive.GetPlayerCount(); i++) {
        rec->mArchivePlayer.GetSoundPlayer(i).ForEachSound(CfSoundMan_PauseMatchingSlot, false);
    }
}

// Sets the pan of the sound slot whose 16-bit id matches `soundId` (only while
// the record is active, mFlag bit 0).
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

// ORs `b` into the flag word of the first sound slot whose 16-bit id matches
// `a` (only while the record is active, mFlag bit 0).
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

// 64-entry sound-slot table. Retail registers the table object itself with a
// deleting dtor (__destroy_arr over the slots), so the global is a class
// wrapping the array, not a bare array (which would get an __arraydtor).
CfSoundSlotTable gCfSoundSlots;

// Request block shared by the per-player stop and pause walks.
CfSoundPauseParam gCfSoundPauseParam;

// Last slot id handed out by startSlotSound (0xFFFF is skipped).
u16 gSoundSlotIdCounter;

// Nonzero while the slot update plays every positional sound at the fixed
// mono volume; the manager constructor clears it.
u8 gSoundSystemInitFlag;

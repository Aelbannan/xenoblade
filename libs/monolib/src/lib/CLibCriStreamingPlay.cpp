// CLibCriStreamingPlay - CRI streaming audio playback manager

#include "monolib/lib/CLibCriStreamingPlay.hpp"
#include "monolib/core/CException.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkControl.hpp"
#include <cstring>

extern "C" {
    // ADXT streaming functions
    void* ADXT_Create(int channels, void* buffer, u32 bufSize);
    void ADXT_Destroy(void* adxt);
    void ADXT_StartFnameRange(void* adxt, const char* filename);
    void ADXT_StartAfs(void* adxt, int fileId, int subfileId);
    void ADXT_Pause(void* adxt, int pause);
    int ADXT_GetStat(void* adxt);
    int ADXT_GetTimeReal(void* adxt);
    void ADXT_SetOutVol(void* adxt, int vol);
    void ADXT_SetOutPan(void* adxt, int ch, int pan);
    void ADXT_SetSvrFreq(void* adxt, int freq);
    void ADXT_AttachAhx(void* adxt, void* data, u32 size);
    void ADXT_DetachAhx(void* adxt);
    void ADXM_ExecMain(void);
    
    // Distance pan/volume of a position relative to a camera item (CScnCameraMan.cpp).
    void CamMan_ComputeViewFalloff(f32* outDirX, f32* outFall, struct CScnCameraItem* item, ml::CVec3* pos,
                                   f32 fMin, f32 fMax);
    
    // CRT/OS
    void VIWaitForRetrace(void);
    u32 __cvt_fp2unsigned(double);
    
    // Global state
    // name-guess: ADX output-volume lookup table used by the volume helpers
    extern const int sVolumeDbTable[20];

    // Shared ".ahx" literal (monolibdata2 .sdata2 pool)
    extern const char lbl_eu_8066A500[];
}

// name-guess: singleton set by the ctor, cleared by the dtor, read by every stream API
extern CLibCriStreamingPlay* spStreamingPlay;
// name-guess: MEM2 block allocated by the ctor and freed by the dtor
extern void* spStreamBuffer;
// name-guess: ".ahx" extension pointer used by startStream
extern const char* sAhxExtension;
// name-guess: 48 kHz sample-rate constant used by the buffer-size calculation
extern u32 sStreamSampleRate;

// A stream is paused while one of its own pause bits is set, the global pause
// counter is non-zero, or a flow is active.
static int isEntryPaused(const StreamEntry* entry) {
    u32 flags = entry->flags;
    int paused = CWorkControl::hasFlow();
    int held = (spStreamingPlay->mPauseCount != 0) | (flags & 1);
    paused |= held | ((flags >> 1) & 1);
    return paused;
}

// True while a finished fade keeps the stream paused.
static bool isFadePaused(const StreamEntry* entry) {
    return entry->flags & 2;
}

static void updatePause(StreamEntry* entry) {
    ADXT_Pause(entry->adxt, isEntryPaused(entry));
}

// Converts a volume in percent to the ADX output volume (0.1 dB units) by
// interpolating between the steps of the volume table.
static int lookupVolume(int percent) {
    for (const int* table = sVolumeDbTable; table[0] >= 0; table += 2) {
        if (percent >= table[0]) return table[1];
        if (percent > table[2]) {
            return table[3] + (int)((float)(table[1] - table[3]) * (float)(percent - table[2]) /
                                    (float)(table[0] - table[2]));
        }
    }
    return -960;
}

// Output volume = level * pan volume * scale, silent during a flow.
static void updateVolume(StreamEntry* entry) {
    float vol = entry->volumeScale * (entry->currentVolume * entry->panVolume);
    if (CWorkControl::hasFlow()) {
        vol = 0.0f;
    }
    int percent = (int)(100.0f * vol);
    ADXT_SetOutVol(entry->adxt, lookupVolume(percent));
}

// Finds the stream with the given id; NULL if there is none.
static StreamEntry* findStream(u32 id) {
    StreamEntry* entry = spStreamingPlay->mEntries;
    for (u32 i = 0; i < 5; i++) {
        if (entry->id == id) return entry;
        entry++;
    }
    return NULL;
}

// Release one stream slot: destroy the ADXT handle, free the buffer, mark unused.
static void releaseSlot(StreamEntry* entry) {
    if (entry != NULL) {
        if (entry->adxt != NULL) {
            if (entry->flags & 0x04) ADXT_DetachAhx(entry->adxt);
            ADXT_Destroy(entry->adxt);
            entry->adxt = NULL;
        }
        if (entry->buffer != NULL) {
            mtl::MemManager::deallocate(entry->buffer);
            entry->buffer = NULL;
        }
        entry->id = -1;
        entry->flags = 0;
    }
}

// Find a free (unused) stream slot; NULL if all five are in use.
static StreamEntry* findFreeSlot() {
    StreamEntry* entry = spStreamingPlay->mEntries;
    for (int i = 0; i < 5; i++) {
        if ((u32)entry->id + 0x10000 == 0xFFFF) {
            return entry;
        }
        entry++;
    }
    return NULL;
}

CLibCriStreamingPlay::CLibCriStreamingPlay(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0), mStreamCounter(0), mPauseCount(0) {
    spStreamingPlay = this;
    mType = CWorkThread::THREAD_CLIBCRISTREAMINGPLAY;

    // Clear every slot, then give each its index and mark it unused (-1).
    memset(mEntries, 0, sizeof(mEntries));
    mEntries[0].slotId = 0; mEntries[0].id = -1;
    mEntries[1].slotId = 1; mEntries[1].id = -1;
    mEntries[2].slotId = 2; mEntries[2].id = -1;
    mEntries[3].slotId = 3; mEntries[3].id = -1;
    mEntries[4].slotId = 4; mEntries[4].id = -1;

    // MEM2 decode buffer shared by the streams (40 KB).
    spStreamBuffer = mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0xA000, 4);

    CException::AddToGlobalArray(this);
}

CLibCriStreamingPlay::~CLibCriStreamingPlay() {
    CException::RemoveFromGlobalArray(this);

    if (spStreamBuffer) {
        mtl::MemManager::deallocate(spStreamBuffer);
        spStreamBuffer = nullptr;
    }

    spStreamingPlay = nullptr;
}

// func_8045B5AC - Start streaming playback.
// Retail has no `this`: r3 = filename, r4 = alloc handle, r5 = loop flag,
// r6 = AFS file id, r7 = AFS subfile id, r8 = force-AHX flag.
// Returns the stream id, or -1 on failure.
int CLibCriStreamingPlay::startStream(const char* filename, int allocHandle, int loopFlag,
                  int afsId, int afsSubId, bool forceAhx) {
    if (CDeviceFile::getFileSize(filename, 0) < 0) {
        return -1;
    }

    StreamEntry* slot = findFreeSlot();
    if (slot == NULL) {
        return -1;
    }

    slot->flags = 0;
    if (CDeviceSC::isSoundModeMono()) {
        slot->flags |= 0x40;
    } else {
        slot->flags &= ~0x40;
    }

    strncpy(slot->name, filename, 0x40);

    // .ahx extension or forced AHX mode selects the AHX decoder.
    int found = 0;
    if (strstr(filename, sAhxExtension) != NULL || forceAhx) {
        found = 1;
    }
    if (found != 0) {
        slot->flags |= 0x04;
    } else {
        slot->flags &= ~0x04;
    }

    slot->allocHandle = (u32)allocHandle;

    slot->bufSize = calcStreamBufferSize(slot->flags & 0x04);

    slot->buffer = static_cast<u8*>(mtl::MemManager::allocate_tail(
        (u32)allocHandle, slot->bufSize, 0x20));
    if (slot->buffer == NULL) {
        releaseSlot(slot);
        return -1;
    }

    // Generate a unique stream id: (slotIdx+1 & 0xFF) | (counter & 0xFF) << 8.
    slot->id = (spStreamingPlay->mStreamCounter++ << 8) | ((slot->slotId + 1) & 0xFF);

    // Initialise playback state.
    slot->field_0x5C = 0;
    slot->field_0x60 = 0;
    slot->currentVolume = 1.0f;
    slot->volumeScale = 1.0f;
    slot->targetVolume = 1.0f;
    slot->fadeStartVolume = 1.0f;
    slot->fadeTime = 0.0f;
    slot->fadeElapsed = 0.0f;
    slot->fadeEndAction = 0;
    slot->playbackPosition = 0;
    slot->panVolume = 1.0f;

    if (loopFlag) {
        slot->flags |= 0x20;
    } else {
        slot->flags &= ~0x20;
    }

    slot->afsFileId = (u32)afsId;
    slot->afsSubfileId = (u32)afsSubId;

    // Create the ADX decoder unless this is a preload-only request (0x10).
    if (!(slot->flags & 0x10)) {
        slot->adxt = reinterpret_cast<u8*>(ADXT_Create((slot->flags & 0x04) ? 1 : 2, slot->buffer, slot->bufSize));

        if (slot->flags & 0x04) {
            u32 idx = slot->slotId << 13;
            ADXT_AttachAhx(slot->adxt, reinterpret_cast<u8*>(spStreamBuffer) + idx, 0x2000);
            ADXT_SetSvrFreq(slot->adxt, 0x1e);
        }

        if (afsId >= 0) {
            ADXT_StartAfs(slot->adxt, afsId, afsSubId);
        } else {
            ADXT_StartFnameRange(slot->adxt, filename);
        }

        // Mono streams get a centered pan.
        if ((slot->flags & 0x40) && !(slot->flags & 0x04)) {
            ADXT_SetOutPan(slot->adxt, 1, 0);
            ADXT_SetOutPan(slot->adxt, 0, 0);
        }

        // Block until playback actually starts when requested.
        if (loopFlag) {
            int waitCount = 100;
            while (ADXT_GetStat(slot->adxt) != 3) {
                ADXM_ExecMain();
                VIWaitForRetrace();
                if (--waitCount <= 0) {
                    break;
                }
            }
        }
    }

    return slot->id;
}

// isStreamActive - Check if stream ID is active.
// Unrolled-by-MWCC 5-slot scan: id == -1 (id+0x10000 wraps to 0xFFFF)
// matches any slot that is itself not unused (-1).
bool CLibCriStreamingPlay::isStreamActive(u32 id) {
    StreamEntry* entries = spStreamingPlay->mEntries;

    for (int i = 0; i < 5; i++) {
        u32 v = (u32)entries[i].id;
        if (v == id && v + 0x10000 != 0xFFFF) return true;
        if (v + 0x10000 != 0xFFFF && id + 0x10000 == 0xFFFF) return true;
    }

    return false;
}

void CLibCriStreamingPlay::stopStream(int id) {
    StreamEntry* entry = findStream(id);

    if (entry != NULL) {
        releaseSlot(entry);
    }
}

// stopAllStreams - Stop all streams
void CLibCriStreamingPlay::stopAllStreams() {
    StreamEntry* entry = spStreamingPlay->mEntries;

    for (u32 i = 0; i < 5; i++, entry++) {
        releaseSlot(entry);
    }
}

// setStreamPause - Update stream pause/volume state.
void CLibCriStreamingPlay::setStreamPause(int id, int pause) {
    StreamEntry* entry = findStream(id);

    if (entry != NULL) {
        if (pause) {
            entry->flags |= 1;
        } else {
            entry->flags &= ~1u;
        }

        updatePause(entry);
        updateVolume(entry);
    }
}

// getStreamPosition - Get playback position.
// Retail entry takes the stream id directly in r3 (see func_8045B5AC).
int CLibCriStreamingPlay::getStreamPosition(int id) {
    StreamEntry* entry = findStream(id);

    return entry != NULL ? (int)entry->playbackPosition : 0;
}

// wkUpdate - Main update loop for all streams
void CLibCriStreamingPlay::wkUpdate() {
    StreamEntry* entry = mEntries;

    for (u32 i = 0; i < 5; i++, entry++) {
        if (entry->adxt == nullptr) continue;

        // Fade processing runs only while a fade is pending, nothing is globally
        // paused, and the stream is not individually paused.
        if (!(entry->fadeTime == 0.0f ||
              this->mPauseCount != 0 || (entry->flags & 1))) {
            entry->fadeElapsed += (1.0f / 30.0f);

            if (entry->fadeTime <= entry->fadeElapsed) {
                // Fade finished: latch the end volume and reset the fade time.
                entry->currentVolume = entry->targetVolume;
                entry->fadeTime = 0.0f;
                if (entry->targetVolume == 0.0f) {
                    // Faded back to neutral: apply the fade-end action.
                    int action = entry->fadeEndAction;
                    if (action == 1) {
                        // Pause in place at fade end.
                        entry->flags |= 2;
                        updatePause(entry);
                    } else if (action == 2) {
                        // Stop and release the stream.
                        releaseSlot(entry);
                        continue;
                    }
                } else if (isFadePaused(entry)) {
                    // Resume a stream parked by a previous fade-end pause.
                    entry->flags &= ~2u;
                    updatePause(entry);
                }
            } else {
                // Interpolate the current volume toward the fade target.
                entry->currentVolume =
                    (entry->targetVolume - entry->fadeStartVolume) *
                    (entry->fadeElapsed / entry->fadeTime) + entry->fadeStartVolume;

                // Un-pause a fading-in stream once its volume moved off the mute point.
                if (entry->fadeEndAction == 1 && isFadePaused(entry) &&
                    entry->currentVolume != 0.0f) {
                    entry->flags &= ~2u;
                    updatePause(entry);
                }
            }

            updateVolume(entry);
        }

        // Playback status handling.
        int stat = ADXT_GetStat(entry->adxt);
        if (stat == 5 || stat == 6) {
            // Stream finished: release it.
            releaseSlot(entry);
            continue;
        }

        {
            // Status name; retail builds it and never reads it.
            ml::FixStr<0x40> status(true);

            switch (stat) {
            case 0:
                status = "停止中";
                break;
            case 1:
                status = "ADX のヘッダ情報取得中";
                break;
            case 2:
                status = "再生準備中";
                break;
            case 3:
                status = "デコード＆再生中";
                break;
            case 4:
                status = "デコード終了";
                break;
            case 5:
                status = "再生終了";
                break;
            case 6:
                status = "エラー発生";
                break;
            }

            // Track playback position from the decoded time (ms -> position units).
            int time = ADXT_GetTimeReal(entry->adxt);
            entry->playbackPosition = (u32)((f32)time / 100.0f / (1.0f / 30.0f));
        }
    }
}

// wkStandbyLogin - Just calls base class (tail call)
bool CLibCriStreamingPlay::wkStandbyLogin() {
    return CWorkThread::wkStandbyLogin();
}

// wkStandbyLogout - Cleanup all streams on logout
bool CLibCriStreamingPlay::wkStandbyLogout() {
    // Work queue must be empty (self-referencing list head) before logout.
    if (mChildren.mStartNodePtr->mNext == mChildren.mStartNodePtr) {
        stopAllStreams();
        return CWorkThread::wkStandbyLogout();
    }
    return false;
}

// OnPauseTrigger - Handle pause/unpause.
// Bumps the global pause counter, then refreshes every active slot's pause
// state and output volume. The pause counter is read back through the global
// singleton inside the loop, and the dB-volume table lookup is inlined here.
void CLibCriStreamingPlay::OnPauseTrigger(bool paused) {

    if (paused) {
        mPauseCount++;
    } else {
        // Clamp at zero so unmatched unpause requests can't go negative.
        mPauseCount--;
        if (mPauseCount < 0) mPauseCount = 0;
    }

    StreamEntry* entry = mEntries;
    for (u32 i = 0; i < 5; i++, entry++) {
        if ((u32)entry->id == 0xFFFFFFFF) continue; // unused slot

        updatePause(entry);
        updateVolume(entry);
    }
}

float CLibCriStreamingPlay::getStreamVolume(int id) {
    StreamEntry* entry = findStream(id);

    return entry == NULL ? 0.0f : entry->currentVolume;
}

void CLibCriStreamingPlay::setStreamVolume(int id, float volume) {
    StreamEntry* entry = findStream(id);

    if (entry != NULL) {
        entry->currentVolume = volume;
        entry->targetVolume = volume;
        entry->fadeStartVolume = entry->currentVolume;
        entry->fadeTime = 0.0f;
        entry->fadeElapsed = 0.0f;
        updateVolume(entry);
    }
}

void CLibCriStreamingPlay::setStreamVolumeScale(int id, float volume) {
    StreamEntry* entry = findStream(id);

    if (entry != NULL) {
        entry->volumeScale = volume;
        updateVolume(entry);
    }
}

// fadeStreamVolume - Start a volume fade.
// Retail has no `this`: r3 = stream id, r4 = fade-end action, f1 = volume,
// f2 = fade time (see the CLibCri forwarding trampoline fadeStreamVolume).
void CLibCriStreamingPlay::fadeStreamVolume(int id, float volume, float fadeTime, int action) {
    if (fadeTime <= 0.0f) {
        setStreamVolume(id, volume);
    }

    // Always (re)set the fade parameters on the target entry.
    StreamEntry* entry = findStream(id);

    if (entry != NULL) {
        entry->targetVolume = volume;
        entry->fadeStartVolume = entry->currentVolume;
        entry->fadeTime = fadeTime;
        entry->fadeElapsed = 0.0f;
        // Latch the fade-end action only for a mute-to-zero fade.
        if (volume == 0.0f) {
            entry->fadeEndAction = action;
        }
        if (entry->fadeTime <= 0.0f) {
            entry->fadeTime = 0.0f;
        }
    }
}

// setStreamPanVolume - Set pan/volume from a 3D position pair.
// Retail has no `this`: r3 = stream id, r4/r5 = position pointers,
// f1/f2/f3 = the pan/volume parameters (see CamMan_ComputeViewFalloff).
void CLibCriStreamingPlay::setStreamPanVolume(int id, const u8* in2, const u8* in1,
                   float a, float b, float c) {
    StreamEntry* slot = findStream(id);

    if (slot != NULL) {
        // Compute base volume/pan from the two 3D positions.
        float pan, vol;
        CamMan_ComputeViewFalloff(&pan, &vol, (CScnCameraItem*)in1, (ml::CVec3*)in2, a, b);

        // Clamp the volume to the caller's minimum level.
        if (vol < c) {
            vol = c;
        }
        slot->panVolume = vol;

        updateVolume(slot);

        // Set pan unless the stream is mono (flag 0x40).
        u32 flags = slot->flags;
        if (!(flags & 0x40)) {
            int panVal = (int)(15.0f * pan);
            if (panVal < -15) {
                panVal = -15;
            } else if (panVal > 15) {
                panVal = 15;
            }
            if (!(flags & 0x04)) {
                ADXT_SetOutPan(slot->adxt, 1, panVal);
            }
            ADXT_SetOutPan(slot->adxt, 0, panVal);
        }
    }
}

// IException hook: stop every stream before the fatal-error screen.
void CLibCriStreamingPlay::onException() {
    stopAllStreams();
}

// calcStreamBufferSize - Calculate buffer size for stream.
// Retail entry takes the channel flag directly in r3 (see also func_8045B5AC).
int CLibCriStreamingPlay::calcStreamBufferSize(int ch) {
    return (((ch ? 1 : 2) * 25000 * (sStreamSampleRate / 1000) / 44 * 6 + 0x800) & ~0x7FF) + 100 +
           (ch ? 1 : 2) * 24768;
}

bool CLibCriStreamingPlay::isStreamPaused(u32 id) {
    CLibCriStreamingPlay* inst = spStreamingPlay;
    if (inst == NULL) return false;

    StreamEntry* entry = inst->mEntries;

    entry =
        (u32)entry->id == id ? entry :
        (u32)(++entry)->id == id ? entry :
        (u32)(++entry)->id == id ? entry :
        (u32)(++entry)->id == id ? entry :
        (u32)(++entry)->id == id ? entry :
        (entry = NULL);

    if (entry == NULL) return false;
    if (entry->adxt == NULL) return false;

    // Paused when: stream pause bits set, global pause counter non-zero,
    // or the flow is active.
    u32 bit0 = entry->flags & 1;
    u32 bit1 = (entry->flags >> 1) & 1;
    int flow = CWorkControl::hasFlow();
    s32 pauseCount = inst->mPauseCount;
    u32 paused = (u32)(pauseCount != 0);
    u32 bits = paused | bit0;
    return (flow | (bits | bit1)) != 0;
}

// --- Unit data ---
// The vtable, RTTI and status strings are compiler-emitted; what is left are the
// tables and singletons the code reads.

// dB volume lookup table (.rodata 0x80523050, read by lookupVolume)
extern "C" const int sVolumeDbTable[20] = {
    100, 0,
    70, -30,
    50, -60,
    40, -90,
    30, -120,
    20, -160,
    10, -200,
    5, -300,
    0, -960,
    -1, -1,
};


// Sample-rate constant, 48000 Hz (.sdata 0x806637A0)
extern "C" u32 sStreamSampleRate = 48000;

// ".ahx" extension selector pointer (.sdata 0x806637A4)
extern "C" const char* sAhxExtension = (const char*)lbl_eu_8066A500;

// Streaming singletons (.sbss 0x806656E8)
CLibCriStreamingPlay* spStreamingPlay;
void* spStreamBuffer;

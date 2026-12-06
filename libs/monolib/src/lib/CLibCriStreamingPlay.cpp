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
    
    // Pan calculation: (float a, float b, float* out1, float* out2, in1, in2)
    void CamMan_ComputeViewFalloff(float a, float b, float* out1, float* out2, const u8* in1, const u8* in2);
    
    // CRT/OS
    void VIWaitForRetrace(void);
    u32 __cvt_fp2unsigned(double);
    
    // Global state
    // name-guess: ADX output-volume lookup table used by the volume helpers
    extern const u32 sVolumeDbTable[20];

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

// Re-evaluate a stream's ADX pause state: paused while its own pause bits are
// set, the global pause counter is non-zero, or a flow is active.
// Inlined by MWCC at each call site.
static inline void applyPause(StreamEntry* entry) {
    u32 flags = entry->flags;
    ADXT_Pause(entry->adxt, CWorkControl::hasFlow() |
                            ((spStreamingPlay->mPauseCount != 0) |
                             (flags & 1) | ((flags >> 1) & 1)));
}

// Volume lookup helper - searches table for volume dB value.
// Inlined by MWCC into every caller (retail inlines the loop).
static int lookupVolume(int volDb) {
    const int* table = reinterpret_cast<const int*>(sVolumeDbTable);
    int lo;
    int hi;
    while ((hi = table[0]) >= 0) {
        if (volDb >= hi) return table[1];
        lo = table[2];
        if (volDb > lo) {
            return table[3] + (int)((float)(table[1] - table[3]) * (float)(volDb - lo) / (float)(hi - lo));
        }
        table += 2;
    }
    return -960;
}

// Find a stream slot by id (inlined by MWCC; returns the slot pointer or NULL).
static StreamEntry* findStreamSlot(u32 id) {
    StreamEntry* entry = spStreamingPlay->mEntries;
    for (int i = 0; i < 5; i++) {
        if ((u32)entry->id == id) {
            return entry;
        }
        entry++;
    }
    return NULL;
}

static void releaseSlot(StreamEntry* entry);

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
// The shadow locals are declared in retail's colouring order (first-declared
// gets the highest callee-saved register): slot=r31 .. forceAhx=r24.
extern "C" int startStream__20CLibCriStreamingPlayFv(const char* filename, int param2, int loopFlag,
                  int afsId, int afsSubId, bool forceAhx) {
    StreamEntry* slot;
    int subId = afsSubId;
    int fileId = afsId;
    int loop = loopFlag;
    int handle = param2;
    const char* file = filename;
    int found;
    bool ahx = forceAhx;

    if (CDeviceFile::getFileSize(file, 0) < 0) {
        return -1;
    }

    slot = findFreeSlot();
    if (slot == NULL) {
        return -1;
    }

    slot->flags = 0;
    if (CDeviceSC::isSoundModeMono()) {
        slot->flags |= 0x40;
    } else {
        slot->flags &= ~0x40;
    }

    strncpy(slot->name, file, 0x40);

    // .ahx extension or forced AHX mode selects the AHX decoder.
    found = 0;
    if (strstr(file, sAhxExtension) != NULL || ahx) {
        found = 1;
    }
    if (found != 0) {
        slot->flags |= 0x04;
    } else {
        slot->flags &= ~0x04;
    }

    slot->field_0x0C = (u32)handle;

    // Streaming buffer size (ch = 2 for stereo, 1 for mono-AHX):
    //   (rate/10000 >> 6) * ch*25000 * 0xBA2F8BA3 >> 32 >> 5 * 6,
    // rounded up to 0x800, plus ch*24768 + 100.
    u32 rate = sStreamSampleRate;
    int bit = (int)((slot->flags >> 2) & 1);
    int ch1 = 2 - bit;
    u32 a = (rate / 10000) >> 6;
    u32 b = a * (u32)(ch1 * 25000);
    int negb = -bit;
    int signb = (negb | bit) >> 31;
    u32 c = (u32)(((u64)b * 0xBA2F8BA3u) >> 32);
    u32 d = (c >> 5) * 6;
    slot->bufSize = ((d + 0x800) & ~0x7FF) + (u32)((signb + 2) * 24768) + 100;

    slot->buffer = static_cast<u8*>(mtl::MemManager::allocate_tail(
        (u32)handle, slot->bufSize, 0x20));
    if (slot->buffer == NULL) {
        if (slot->adxt != NULL) {
            if (slot->flags & 0x04) {
                ADXT_DetachAhx(slot->adxt);
            }
            ADXT_Destroy(slot->adxt);
            slot->adxt = NULL;
        }
        if (slot->buffer != NULL) {
            mtl::MemManager::deallocate(slot->buffer);
            slot->buffer = NULL;
        }
        slot->id = -1;
        slot->flags = 0;
        return -1;
    }

    // Generate a unique stream id: (slotIdx+1 & 0xFF) | (counter & 0xFF) << 8.
    CLibCriStreamingPlay* play = spStreamingPlay;
    u32 counter = play->mStreamCounter;
    slot->id = ((slot->slotId + 1) & 0xFF) | ((counter & 0xFF) << 8);
    play->mStreamCounter = counter + 1;

    // Initialise playback state.
    slot->field_0x5C = 0;
    slot->field_0x60 = 0;
    slot->field_0x64 = 1.0f;
    slot->field_0x7C = 1.0f;
    slot->field_0x68 = 1.0f;
    slot->field_0x6C = 1.0f;
    slot->field_0x70 = 0.0f;
    slot->field_0x74 = 0.0f;
    slot->field_0x80 = 0;
    slot->field_0x84 = 0;
    slot->field_0x78 = 1.0f;

    if (loop) {
        slot->flags |= 0x20;
    } else {
        slot->flags &= ~0x20;
    }

    slot->field_0x88 = (u32)fileId;
    slot->field_0x8C = (u32)subId;

    // Create the ADX decoder unless this is a preload-only request (0x10).
    if (!(slot->flags & 0x10)) {
        int ch2 = 2 - (int)((slot->flags >> 2) & 1);
        slot->adxt = reinterpret_cast<u8*>(ADXT_Create(ch2, slot->buffer, slot->bufSize));

        if (slot->flags & 0x04) {
            u32 idx = slot->slotId << 13;
            ADXT_AttachAhx(slot->adxt, reinterpret_cast<u8*>(spStreamBuffer) + idx, 0x2000);
            ADXT_SetSvrFreq(slot->adxt, 0x1e);
        }

        if (fileId >= 0) {
            ADXT_StartAfs(slot->adxt, fileId, subId);
        } else {
            ADXT_StartFnameRange(slot->adxt, file);
        }

        // Mono streams get a centered pan.
        if ((slot->flags & 0x40) && !(slot->flags & 0x04)) {
            ADXT_SetOutPan(slot->adxt, 1, 0);
            ADXT_SetOutPan(slot->adxt, 0, 0);
        }

        // Block until playback actually starts when requested.
        if (loop) {
            int waitCount = 100;
            while (true) {
                if (ADXT_GetStat(slot->adxt) == 3) {
                    break;
                }
                if (--waitCount <= 0) {
                    break;
                }
                ADXM_ExecMain();
                VIWaitForRetrace();
            }
        }
    }

    return slot->id;
}

// isStreamActive - Check if stream ID is active.
// Unrolled-by-MWCC 5-slot scan: id == -1 (id+0x10000 wraps to 0xFFFF)
// matches any slot that is itself not unused (-1).
extern "C" bool isStreamActive__20CLibCriStreamingPlayFv(u32 id) {
    StreamEntry* entries = spStreamingPlay->mEntries;

    for (int i = 0; i < 5; i++) {
        u32 v = (u32)entries[i].id;
        if (v == id && v + 0x10000 != 0xFFFF) return true;
        if (v + 0x10000 != 0xFFFF && id + 0x10000 == 0xFFFF) return true;
    }

    return false;
}

// stopStream - Stop a specific stream.
// Unrolled match chain (same shape as getStreamPosition): reproduces retail's
// per-stage "bne next / b done" pairs and chained pointer advance.
extern "C" void stopStream__20CLibCriStreamingPlayFv(int id) {
    StreamEntry* entry = spStreamingPlay->mEntries;

    entry =
        (u32)entry->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (entry = NULL);

    // Retail emits a doubled null-guard branch pair here.
    if (entry != NULL) {
        if (entry != NULL) {
            releaseSlot(entry);
        }
    }
}

// stopAllStreams - Stop all streams
void CLibCriStreamingPlay::stopAllStreams() {
    StreamEntry* entry = spStreamingPlay->mEntries;

    for (u32 i = 0; i < 5; i++, entry++) {
        // Defensive per-entry null guard (retail keeps the check in-loop).
        if (entry == NULL) continue;

        // Destroy ADXT handle
        if (entry->adxt != NULL) {
            if (entry->flags & 0x04) ADXT_DetachAhx(entry->adxt);
            ADXT_Destroy(entry->adxt);
            entry->adxt = NULL;
        }

        // Free buffer
        if (entry->buffer != NULL) {
            mtl::MemManager::deallocate(entry->buffer);
            entry->buffer = NULL;
        }

        // Mark unused
        entry->id = -1;
        entry->flags = 0;
    }
}

// setStreamPause - Update stream pause/volume state.
// Retail has no `this`: r3 = stream id, r4 = pause flag.
// Unrolled match chain (same shape as getStreamPosition): reproduces retail's
// per-stage "bne next / b done" pairs and chained pointer advance.
extern "C" void setStreamPause__20CLibCriStreamingPlayFv(int id, bool pause) {
    StreamEntry* entry = spStreamingPlay->mEntries;

    entry =
        (u32)entry->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (entry = NULL);

    if (entry != NULL) {
        if (pause) {
            entry->flags |= 1;
        } else {
            entry->flags &= ~1u;
        }

        // Paused when: stream pause bits set, global pause counter non-zero,
        // or a flow is active.
        u32 flags = entry->flags;
        int flow = CWorkControl::hasFlow();
        int pauseArg = (flags & 1) |
                       (spStreamingPlay->mPauseCount != 0) |
                       ((flags >> 1) & 1) | flow;
        ADXT_Pause(entry->adxt, pauseArg);

        // Output volume = level * mult1 * mult2, forced to 1.0 during a flow.
        float vol = entry->field_0x7C * (entry->field_0x64 * entry->field_0x78);
        if (CWorkControl::hasFlow()) {
            vol = 0.0f;
        }
        int volDb = (int)(100.0f * vol);
        ADXT_SetOutVol(entry->adxt, lookupVolume(volDb));
    }
}

// getStreamPosition - Get playback position.
// Retail entry takes the stream id directly in r3 (see func_8045B5AC).
// The search must stay a conditional-expression chain: if/else and loop forms
// fuse the match exit into a single branch, while this shape reproduces
// retail's per-stage "bne next / b done" pair and chained pointer advance.
extern "C" int getStreamPosition__20CLibCriStreamingPlayFv(int id) {
    StreamEntry* entry = spStreamingPlay->mEntries;

    entry =
        (u32)entry->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (entry = NULL);

    return entry != NULL ? (int)entry->field_0x84 : 0;
}

// Volume lookup helper used by wkUpdate: retail performs the interpolation
// with double arithmetic (dbl(hi-lo) * dbl(volDb-lo) / dbl(tbl1-tbl3)).
static int lookupVolumeDb(int volDb) {
    const int* table = reinterpret_cast<const int*>(sVolumeDbTable);
    int hi;
    while ((hi = table[0]) >= 0) {
        if (volDb >= hi) {
            return table[1];
        }
        int lo = table[2];
        if (volDb > lo) {
            return table[3] + (int)((double)(hi - lo) * (double)(volDb - lo) /
                                    (double)(table[1] - table[3]));
        }
        table += 2;
    }
    return -960;
}

// Release one stream slot: destroy the ADXT handle, free the buffer, mark unused.
// Inlined by MWCC at each call site.
static void releaseSlot(StreamEntry* entry) {
    if (entry->adxt != nullptr) {
        if (entry->flags & 4) ADXT_DetachAhx(entry->adxt);
        ADXT_Destroy(entry->adxt);
        entry->adxt = nullptr;
    }
    if (entry->buffer != nullptr) {
        mtl::MemManager::deallocate(entry->buffer);
        entry->buffer = nullptr;
    }
    entry->id = -1;
    entry->flags = 0;
}

// wkUpdate - Main update loop for all streams
void CLibCriStreamingPlay::wkUpdate() {
    StreamEntry* entry = mEntries;

    for (u32 i = 0; i < 5; i++, entry++) {
        if (entry->adxt == nullptr) continue;

        // Fade processing runs only while a fade is pending, nothing is globally
        // paused, and the stream is not individually paused.
        if (!(entry->field_0x70 == 0.0f ||
              this->mPauseCount != 0 || (entry->flags & 1))) {
            entry->field_0x74 += (1.0f / 30.0f);

            if (entry->field_0x70 <= entry->field_0x74) {
                // Fade finished: latch the end volume and reset the fade time.
                entry->field_0x64 = entry->field_0x68;
                entry->field_0x70 = 0.0f;
                if (entry->field_0x68 == 0.0f) {
                    // Faded back to neutral: apply the fade-end action.
                    int action = entry->field_0x80;
                    if (action == 1) {
                        // Pause in place at fade end.
                        entry->flags |= 2;
                        applyPause(entry);
                    } else if (action == 2) {
                        // Stop and release the stream.
                        if (entry != nullptr) {
                            releaseSlot(entry);
                        }
                        continue;
                    }
                } else if (entry->flags & 2) {
                    // Resume a stream parked by a previous fade-end pause.
                    entry->flags &= ~2u;
                    applyPause(entry);
                }
            } else {
                // Interpolate the current volume toward the fade target.
                entry->field_0x64 =
                    (entry->field_0x68 - entry->field_0x6C) *
                    (entry->field_0x74 / entry->field_0x70) + entry->field_0x6C;

                // Un-pause a fading-in stream once its volume moved off the mute point.
                if (entry->field_0x80 == 1 && (entry->flags & 2) &&
                    entry->field_0x64 != 0.0f) {
                    entry->flags &= ~2u;
                    applyPause(entry);
                }
            }
        }    volumeSection:
        // Output volume = level * mult1 * mult2, forced to 1.0 while a flow is active.
        float vol = entry->field_0x7C * (entry->field_0x64 * entry->field_0x78);
        if (CWorkControl::hasFlow()) {
            vol = 0.0f;
        }
        int volDb = (int)(100.0f * vol);
        ADXT_SetOutVol(entry->adxt, lookupVolume(volDb));

        // Playback status handling.
        int stat = ADXT_GetStat(entry->adxt);
        if (stat == 5 || stat == 6) {
            // Stream finished: release it.
            if (entry != nullptr) {
                releaseSlot(entry);
            }
            continue;
        }

        {
            // Status-name scratch (result unused; retail discards it too).
            struct StatusName {
                char name[0x40];
                u32 len;
            } sn;
            sn.name[0] = '\0';
            sn.len = 0;

            if (stat == 0) {
                const char* msg = "停止中";
                sn.len = strlen(msg);
                strcpy(sn.name, msg);
            } else if (stat == 1) {
                const char* msg = "ADX のヘッダ情報取得中";
                sn.len = strlen(msg);
                strcpy(sn.name, msg);
            } else if (stat == 2) {
                const char* msg = "再生準備中";
                sn.len = strlen(msg);
                strcpy(sn.name, msg);
            } else if (stat == 3) {
                const char* msg = "デコード＆再生中";
                sn.len = strlen(msg);
                strcpy(sn.name, msg);
            } else if (stat == 4) {
                const char* msg = "デコード終了";
                sn.len = strlen(msg);
                strcpy(sn.name, msg);
            } else if (stat == 5) {
                const char* msg = "再生終了";
                sn.len = strlen(msg);
                strcpy(sn.name, msg);
            } else if (stat == 6) {
                const char* msg = "エラー発生";
                sn.len = strlen(msg);
                strcpy(sn.name, msg);
            }

            // Track playback position from the decoded time (ms -> position units).
            int time = ADXT_GetTimeReal(entry->adxt);
            entry->field_0x84 = (u32)((f32)time / 100.0f / (1.0f / 30.0f));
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
        u32 i = 0;
        StreamEntry* entry = spStreamingPlay->mEntries;

        for (; i < 5; i++, entry++) {
            // Defensive per-entry null guard (retail keeps the check in-loop).
            if (entry == NULL) continue;

            // Destroy ADXT handle
            if (entry->adxt != NULL) {
                if (entry->flags & 0x04) ADXT_DetachAhx(entry->adxt);
                ADXT_Destroy(entry->adxt);
                entry->adxt = NULL;
            }

            // Free buffer
            if (entry->buffer != NULL) {
                mtl::MemManager::deallocate(entry->buffer);
                entry->buffer = NULL;
            }

            // Mark unused
            entry->id = -1;
            entry->flags = 0;
        }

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
        if ((u32)(entry->id + 0x10000) == 0xFFFF) continue; // unused slot

        // Paused when: stream pause bits set, global pause counter non-zero,
        // or a flow is active (checked twice, matching retail).
        u32 flags = entry->flags;
        int flow = CWorkControl::hasFlow();
        int bit0 = (int)(flags & 1);
        s32 count = spStreamingPlay->mPauseCount;
        int bit1 = (int)((flags >> 1) & 1);
        int pauseArg = (bit0 | (count != 0)) | bit1 | flow;
        ADXT_Pause(entry->adxt, pauseArg);

        // Output volume = level * mult1 * mult2, forced to 1.0 during a flow.
        float vol = entry->field_0x64 * entry->field_0x78 * entry->field_0x7C;
        if (CWorkControl::hasFlow()) {
            vol = 0.0f;
        }
        int volDb = (int)(100.0f * vol);
        int outVol = lookupVolume(volDb);
        ADXT_SetOutVol(entry->adxt, outVol);
    }
}

// getStreamVolume - Get current volume for stream.
// Unrolled match chain (same shape as getStreamPosition): reproduces retail's
// per-stage "bne next / b done" pairs and chained pointer advance.
extern "C" float getStreamVolume__20CLibCriStreamingPlayFv(int id) {
    StreamEntry* entry = spStreamingPlay->mEntries;

    entry =
        (u32)entry->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (entry = NULL);

    return entry == NULL ? 0.0f : entry->field_0x64;
}

// setStreamVolume - Set volume immediately.
// Unrolled match chain (same shape as getStreamPosition): reproduces retail's
// per-stage "bne next / b done" pairs and chained pointer advance.
extern "C" void setStreamVolume__20CLibCriStreamingPlayFv(int id, float volume) {
    StreamEntry* entry = spStreamingPlay->mEntries;

    entry =
        (u32)entry->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (entry = NULL);

    if (entry != NULL) {
        // Set volume and fade parameters
        entry->field_0x64 = volume;
        double dv = volume;
        entry->field_0x68 = volume;
        float vol = (float)dv;
        entry->field_0x6C = vol;
        entry->field_0x70 = 0.0f;
        entry->field_0x74 = 0.0f;

        // Calculate and set output volume
        float totalVol = entry->field_0x7C * (vol * entry->field_0x78);
        if (CWorkControl::hasFlow()) {
            totalVol = 0.0f;
        }
        int volDb = (int)(100.0f * totalVol);
        ADXT_SetOutVol(entry->adxt, lookupVolume(volDb));
    }
}

// setStreamVolumeScale - Set volume multiplier.
// Unrolled match chain (same shape as getStreamPosition): reproduces retail's
// per-stage "bne next / b done" pairs and chained pointer advance.
extern "C" void setStreamVolumeScale__20CLibCriStreamingPlayFv(int id, float volume) {
    StreamEntry* entry = spStreamingPlay->mEntries;

    entry =
        (u32)entry->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (entry = NULL);

    if (entry != NULL) {
        // Set volume multiplier, then recompute the output volume:
        // multiplier * (level * mult1), forced to 1.0 during a flow.
        entry->field_0x7C = volume;
        float level = entry->field_0x64 * entry->field_0x78;
        double dv = volume;
        float totalVol = (float)dv * level;
        if (CWorkControl::hasFlow()) {
            totalVol = 0.0f;
        }
        int volDb = (int)(100.0f * totalVol);
        ADXT_SetOutVol(entry->adxt, lookupVolume(volDb));
    }
}

// Unrolled-by-MWCC 5-slot scan by id; MWCC inlines this at each use site.
static StreamEntry* findSlotById(u32 id) {
    StreamEntry* entry = spStreamingPlay->mEntries;

    return
        (u32)entry->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (u32)(++entry)->id == (u32)id ? entry :
        (entry = NULL);
}

// fadeStreamVolume - Start a volume fade.
// Retail has no `this`: r3 = stream id, r4 = fade-end action, f1 = volume,
// f2 = fade time (see the CLibCri forwarding trampoline fadeStreamVolume).
extern "C" void fadeStreamVolume__20CLibCriStreamingPlayFv(int id, int action, float volume, float fadeTime) {
    // Immediate volume change when the fade time is <= 0.
    if (fadeTime <= 0.0f) {
        StreamEntry* entry = findSlotById((u32)id);

        if (entry != NULL) {
            // Set volume and reset the fade state.
            entry->field_0x64 = volume;
            double dv = volume;
            entry->field_0x68 = volume;
            float level = (float)dv;
            entry->field_0x6C = level;
            entry->field_0x70 = 0.0f;
            entry->field_0x74 = 0.0f;

            // Total output volume: multiplier * (level * mult1), 0 during a flow.
            float totalVol = entry->field_0x7C * (level * entry->field_0x78);
            if (CWorkControl::hasFlow()) {
                totalVol = 0.0f;
            }
            int volDb = (int)(100.0f * totalVol);
            ADXT_SetOutVol(entry->adxt, lookupVolume(volDb));
        }
    }

    // Always (re)set the fade parameters on the target entry.
    StreamEntry* entry = findSlotById((u32)id);

    if (entry != NULL) {
        entry->field_0x68 = volume;
        entry->field_0x6C = entry->field_0x64;
        // Latch the fade-end action only for a mute-to-zero fade.
        if (volume == 0.0f) {
            entry->field_0x80 = action;
        }
        entry->field_0x70 = fadeTime;
        entry->field_0x74 = 0.0f;
        if (entry->field_0x70 <= 0.0f) {
            entry->field_0x70 = 0.0f;
        }
    }
}

// setStreamPanVolume - Set pan/volume from a 3D position pair.
// Retail has no `this`: r3 = stream id, r4/r5 = position pointers,
// f1/f2/f3 = the pan/volume parameters (see CamMan_ComputeViewFalloff).
extern "C" void setStreamPanVolume__20CLibCriStreamingPlayFv(int id, const u8* in2, const u8* in1,
                   float a, float b, float c) {
    // Unrolled match chain (same shape as getStreamPosition): reproduces retail's
    // per-stage "bne next / b done" pairs and chained pointer advance.
    StreamEntry* slot = spStreamingPlay->mEntries;

    slot =
        (u32)slot->id == (u32)id ? slot :
        (u32)(++slot)->id == (u32)id ? slot :
        (u32)(++slot)->id == (u32)id ? slot :
        (u32)(++slot)->id == (u32)id ? slot :
        (u32)(++slot)->id == (u32)id ? slot :
        (slot = NULL);

    if (slot != NULL) {
        // Compute base volume/pan from the two 3D positions.
        float pan, vol;
        CamMan_ComputeViewFalloff(a, b, &pan, &vol, in1, in2);

        // Clamp the volume to the caller's minimum level.
        if (vol < c) {
            vol = c;
        }
        slot->field_0x78 = vol;

        // Total output volume: multiplier * (current * level), 0 during a flow.
        float totalVol = slot->field_0x64 * vol * slot->field_0x7C;
        if (CWorkControl::hasFlow()) {
            totalVol = 0.0f;
        }

        // Convert to ADX output-volume units via the 100.0 percent scale, then
        // look up (with linear interpolation) the ADX volume from the dB table.
        int volDb = (int)(100.0f * totalVol);
        int outVol = lookupVolume(volDb);
        ADXT_SetOutVol(slot->adxt, outVol);

        // Set pan unless the stream is mono (flag 0x40).
        u32 flags = slot->flags;
        if (!(flags & 0x40)) {
            int panVal = (int)(15.0f * pan);
            if (panVal < -15) {
                panVal = -15;
            }
            if (panVal > 15) {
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
    u32 i = 0;
    StreamEntry* entry = spStreamingPlay->mEntries;

    for (; i < 5; i++, entry++) {
        // Defensive per-entry null guard (retail keeps the check in-loop).
        if (entry == NULL) continue;

        // Destroy ADXT handle
        if (entry->adxt != NULL) {
            if (entry->flags & 0x04) ADXT_DetachAhx(entry->adxt);
            ADXT_Destroy(entry->adxt);
            entry->adxt = NULL;
        }

        // Free buffer
        if (entry->buffer != NULL) {
            mtl::MemManager::deallocate(entry->buffer);
            entry->buffer = NULL;
        }

        // Mark unused
        entry->id = -1;
        entry->flags = 0;
    }
}

// calcStreamBufferSize - Calculate buffer size for stream.
// Retail entry takes the channel flag directly in r3 (see also func_8045B5AC).
extern "C" int calcStreamBufferSize__20CLibCriStreamingPlayFv(int ch) {
    // Channel count: 1 when ch is non-zero (AHX/mono flag), else 2.
    int neg = -ch;
    ch = neg | ch;
    u32 t = ((ch >> 31) + 2) * 25000;
    u32 b = t * (sStreamSampleRate / 1000);
    u32 c = b / 44;
    u32 d = c * 6;
    u32 e = (d + 0x800) & ~0x7FFu;
    return (int)(e + (u32)(((ch >> 31) + 2) * 24768) + 100);
}

// isStreamPaused - Check if stream is playing/paused.
// Unrolled match chain (same shape as getStreamPosition): reproduces retail's
// per-stage "bne next / b done" pairs and chained pointer advance.
extern "C" bool isStreamPaused__20CLibCriStreamingPlayFv(CLibCriStreamingPlay* self) {
    CLibCriStreamingPlay* inst = spStreamingPlay;
    if (inst == NULL) return false;

    StreamEntry* entry = inst->mEntries;

    entry =
        (u32)entry->id == (u32)self ? entry :
        (u32)(++entry)->id == (u32)self ? entry :
        (u32)(++entry)->id == (u32)self ? entry :
        (u32)(++entry)->id == (u32)self ? entry :
        (u32)(++entry)->id == (u32)self ? entry :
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
extern "C" __attribute__((aligned(8))) const u32 sVolumeDbTable[20] = {
    0x00000064, 0x00000000, 0x00000046, 0xFFFFFFE2,
    0x00000032, 0xFFFFFFC4, 0x00000028, 0xFFFFFFA6,
    0x0000001E, 0xFFFFFF88, 0x00000014, 0xFFFFFF60,
    0x0000000A, 0xFFFFFF38, 0x00000005, 0xFFFFFED4,
    0x00000000, 0xFFFFFC40, 0xFFFFFFFF, 0xFFFFFFFF
};


// Sample-rate constant, 48000 Hz (.sdata 0x806637A0)
extern "C" __attribute__((aligned(8))) u32 sStreamSampleRate = 48000;

// ".ahx" extension selector pointer (.sdata 0x806637A4)
extern "C" const char* sAhxExtension = (const char*)lbl_eu_8066A500;

// Streaming singletons (.sbss 0x806656E8)
CLibCriStreamingPlay* spStreamingPlay __attribute__((aligned(8)));
void* spStreamBuffer;

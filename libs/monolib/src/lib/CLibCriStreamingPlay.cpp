// CLibCriStreamingPlay - CRI streaming audio playback manager

#include "monolib/lib/CLibCriStreamingPlay.hpp"
#include "monolib/core/CException.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/scn/CamMan.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkControl.hpp"
#include <revolution/VI.h>
#include <cstring>

// name-guess: 48 kHz sample-rate constant used by the buffer-size calculation
u32 sStreamSampleRate = 48000;
// name-guess: ".ahx" extension pointer used by startStream
const char* sAhxExtension = ".ahx";

// name-guess: volume in percent and ADX output volume (0.1 dB units), ends with -1.
const int sVolumeDbTable[20] = {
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

// A stream is paused while one of its own pause bits is set, the global pause
// counter is non-zero, or a flow is active.
static int isEntryPaused(const StreamEntry* entry) {
    u32 flags = entry->flags;
    int paused = CWorkControl::hasFlow();
    int held = (CLibCriStreamingPlay::spInstance->mPauseCount != 0) | (flags & StreamEntry::FLAG_PAUSED);
    paused |= held | ((flags >> 1) & 1);
    return paused;
}

// True while a finished fade keeps the stream paused.
static bool isFadePaused(const StreamEntry* entry) {
    return entry->flags & StreamEntry::FLAG_FADE_PAUSED;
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
    StreamEntry* entry = CLibCriStreamingPlay::spInstance->mEntries;
    for (u32 i = 0; i < 5; i++) {
        if (entry->id == id) return entry;
        entry++;
    }
    return nullptr;
}

// Release one stream slot: destroy the ADXT handle, free the buffer, mark unused.
static void releaseSlot(StreamEntry* entry) {
    if (entry != nullptr) {
        if (entry->adxt != nullptr) {
            if (entry->flags & StreamEntry::FLAG_AHX) ADXT_DetachAhx(entry->adxt);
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
}

// Find a free (unused) stream slot; NULL if all five are in use.
static StreamEntry* findFreeSlot() {
    StreamEntry* entry = CLibCriStreamingPlay::spInstance->mEntries;
    for (int i = 0; i < 5; i++) {
        if ((u32)entry->id + 0x10000 == 0xFFFF) {
            return entry;
        }
        entry++;
    }
    return nullptr;
}

CLibCriStreamingPlay::CLibCriStreamingPlay(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 0), mStreamCounter(0), mPauseCount(0) {
    spInstance = this;
    mType = CWorkThread::THREAD_CLIBCRISTREAMINGPLAY;

    // Clear every slot, then give each its index and mark it unused (-1).
    memset(mEntries, 0, sizeof(mEntries));
    mEntries[0].slotId = 0; mEntries[0].id = -1;
    mEntries[1].slotId = 1; mEntries[1].id = -1;
    mEntries[2].slotId = 2; mEntries[2].id = -1;
    mEntries[3].slotId = 3; mEntries[3].id = -1;
    mEntries[4].slotId = 4; mEntries[4].id = -1;

    // Work memory of the AHX decoders, 0x2000 bytes for each stream.
    spAhxBuffer = static_cast<u8*>(
        mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), 0xA000, 4));

    CException::AddToGlobalArray(this);
}

CLibCriStreamingPlay::~CLibCriStreamingPlay() {
    CException::RemoveFromGlobalArray(this);

    if (spAhxBuffer) {
        mtl::MemManager::deallocate(spAhxBuffer);
        spAhxBuffer = nullptr;
    }

    spInstance = nullptr;
}

// Start streaming playback.
// loopFlag repeats the file, afsId and afsSubId select one inside an archive, forceAhx sets the codec.
// Returns the stream id, or -1 on failure.
int CLibCriStreamingPlay::startStream(const char* filename, int allocHandle, int loopFlag,
                  int afsId, int afsSubId, bool forceAhx) {
    if (CDeviceFile::getFileSize(filename, 0) < 0) {
        return -1;
    }

    StreamEntry* slot = findFreeSlot();
    if (slot == nullptr) {
        return -1;
    }

    slot->flags = 0;
    if (CDeviceSC::isSoundModeMono()) {
        slot->flags |= StreamEntry::FLAG_MONO;
    } else {
        slot->flags &= ~StreamEntry::FLAG_MONO;
    }

    strncpy(slot->name, filename, 0x40);

    // .ahx extension or forced AHX mode selects the AHX decoder.
    int found = 0;
    if (strstr(filename, sAhxExtension) != nullptr || forceAhx) {
        found = 1;
    }
    if (found != 0) {
        slot->flags |= StreamEntry::FLAG_AHX;
    } else {
        slot->flags &= ~StreamEntry::FLAG_AHX;
    }

    slot->allocHandle = (u32)allocHandle;

    slot->bufSize = calcStreamBufferSize(slot->flags & StreamEntry::FLAG_AHX);

    slot->buffer = static_cast<u8*>(mtl::MemManager::allocate_tail(
        (u32)allocHandle, slot->bufSize, 0x20));
    if (slot->buffer == nullptr) {
        releaseSlot(slot);
        return -1;
    }

    // Generate a unique stream id: (slotIdx+1 & 0xFF) | (counter & 0xFF) << 8.
    slot->id = (spInstance->mStreamCounter++ << 8) | ((slot->slotId + 1) & 0xFF);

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
        slot->flags |= StreamEntry::FLAG_LOOP;
    } else {
        slot->flags &= ~StreamEntry::FLAG_LOOP;
    }

    slot->afsFileId = (u32)afsId;
    slot->afsSubfileId = (u32)afsSubId;

    // Create the ADX decoder unless this is a preload-only request.
    if (!(slot->flags & StreamEntry::FLAG_NO_DECODER)) {
        slot->adxt = ADXT_Create((slot->flags & StreamEntry::FLAG_AHX) ? 1 : 2, slot->buffer, slot->bufSize);

        if (slot->flags & StreamEntry::FLAG_AHX) {
            u32 idx = slot->slotId << 13;
            ADXT_AttachAhx(slot->adxt, spAhxBuffer + idx, 0x2000);
            ADXT_SetSvrFreq(slot->adxt, 0x1e);
        }

        if (afsId >= 0) {
            ADXT_StartAfs(slot->adxt, afsId, afsSubId);
        } else {
            ADXT_StartFnameRange(slot->adxt, filename);
        }

        // Mono streams get a centered pan.
        if ((slot->flags & StreamEntry::FLAG_MONO) && !(slot->flags & StreamEntry::FLAG_AHX)) {
            ADXT_SetOutPan(slot->adxt, 1, 0);
            ADXT_SetOutPan(slot->adxt, 0, 0);
        }

        // Block until playback actually starts when requested.
        if (loopFlag) {
            int waitCount = 100;
            while (ADXT_GetStat(slot->adxt) != ADXT_STAT_PLAYING) {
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
bool CLibCriStreamingPlay::isStreamActive(u32 id) {
    StreamEntry* entries = spInstance->mEntries;

    for (int i = 0; i < 5; i++) {
        u32 v = (u32)entries[i].id;
        if (v == id && v + 0x10000 != 0xFFFF) return true;
        if (v + 0x10000 != 0xFFFF && id + 0x10000 == 0xFFFF) return true;
    }

    return false;
}

void CLibCriStreamingPlay::stopStream(int id) {
    StreamEntry* entry = findStream(id);

    if (entry != nullptr) {
        releaseSlot(entry);
    }
}

// stopAllStreams - Stop all streams
void CLibCriStreamingPlay::stopAllStreams() {
    StreamEntry* entry = spInstance->mEntries;

    for (u32 i = 0; i < 5; i++, entry++) {
        releaseSlot(entry);
    }
}

// setStreamPause - Update stream pause/volume state.
void CLibCriStreamingPlay::setStreamPause(int id, int pause) {
    StreamEntry* entry = findStream(id);

    if (entry != nullptr) {
        if (pause) {
            entry->flags |= StreamEntry::FLAG_PAUSED;
        } else {
            entry->flags &= ~StreamEntry::FLAG_PAUSED;
        }

        updatePause(entry);
        updateVolume(entry);
    }
}

// getStreamPosition - Get playback position.
int CLibCriStreamingPlay::getStreamPosition(int id) {
    StreamEntry* entry = findStream(id);

    return entry != nullptr ? (int)entry->playbackPosition : 0;
}

// wkUpdate - Main update loop for all streams
void CLibCriStreamingPlay::wkUpdate() {
    StreamEntry* entry = mEntries;

    for (u32 i = 0; i < 5; i++, entry++) {
        if (entry->adxt == nullptr) continue;

        // Fade processing runs only while a fade is pending, nothing is globally
        // paused, and the stream is not individually paused.
        if (!(entry->fadeTime == 0.0f ||
              this->mPauseCount != 0 || (entry->flags & StreamEntry::FLAG_PAUSED))) {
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
                        entry->flags |= StreamEntry::FLAG_FADE_PAUSED;
                        updatePause(entry);
                    } else if (action == 2) {
                        // Stop and release the stream.
                        releaseSlot(entry);
                        continue;
                    }
                } else if (isFadePaused(entry)) {
                    // Resume a stream parked by a previous fade-end pause.
                    entry->flags &= ~StreamEntry::FLAG_FADE_PAUSED;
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
                    entry->flags &= ~StreamEntry::FLAG_FADE_PAUSED;
                    updatePause(entry);
                }
            }

            updateVolume(entry);
        }

        // Playback status handling.
        int stat = ADXT_GetStat(entry->adxt);
        if (stat == ADXT_STAT_PLAYEND || stat == ADXT_STAT_ERROR) {
            // Stream finished: release it.
            releaseSlot(entry);
            continue;
        }

        {
            // Status name; retail builds it and never reads it.
            ml::FixStr<0x40> status(true);

            switch (stat) {
            case ADXT_STAT_STOP:
                status = "停止中";
                break;
            case ADXT_STAT_DECINFO:
                status = "ADX のヘッダ情報取得中";
                break;
            case ADXT_STAT_PREP:
                status = "再生準備中";
                break;
            case ADXT_STAT_PLAYING:
                status = "デコード＆再生中";
                break;
            case ADXT_STAT_DECEND:
                status = "デコード終了";
                break;
            case ADXT_STAT_PLAYEND:
                status = "再生終了";
                break;
            case ADXT_STAT_ERROR:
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
    if (mChildren.empty()) {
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

    return entry == nullptr ? 0.0f : entry->currentVolume;
}

void CLibCriStreamingPlay::setStreamVolume(int id, float volume) {
    StreamEntry* entry = findStream(id);

    if (entry != nullptr) {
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

    if (entry != nullptr) {
        entry->volumeScale = volume;
        updateVolume(entry);
    }
}

// fadeStreamVolume - Start a volume fade.
// `action` is what happens to the stream when the fade ends.
void CLibCriStreamingPlay::fadeStreamVolume(int id, float volume, float fadeTime, int action) {
    if (fadeTime <= 0.0f) {
        setStreamVolume(id, volume);
    }

    // Always (re)set the fade parameters on the target entry.
    StreamEntry* entry = findStream(id);

    if (entry != nullptr) {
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

// Sets the pan and the volume of a stream from a 3D position as heard from the camera.
// The volume never falls below minVolume.
void CLibCriStreamingPlay::setStreamPanVolume(int id, const ml::CVec3* pos, const CScnItemCamera* camera,
                                              float minDist, float maxDist, float minVolume) {
    StreamEntry* slot = findStream(id);

    if (slot != nullptr) {
        float pan, vol;
        CamMan_ComputeViewFalloff(&pan, &vol, camera, pos, minDist, maxDist);

        if (vol < minVolume) {
            vol = minVolume;
        }
        slot->panVolume = vol;

        updateVolume(slot);

        // Set pan unless the stream is mono.
        u32 flags = slot->flags;
        if (!(flags & StreamEntry::FLAG_MONO)) {
            int panVal = (int)(15.0f * pan);
            if (panVal < -15) {
                panVal = -15;
            } else if (panVal > 15) {
                panVal = 15;
            }
            if (!(flags & StreamEntry::FLAG_AHX)) {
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
int CLibCriStreamingPlay::calcStreamBufferSize(int ch) {
    return (((ch ? 1 : 2) * 25000 * (sStreamSampleRate / 1000) / 44 * 6 + 0x800) & ~0x7FF) + 100 +
           (ch ? 1 : 2) * 24768;
}

bool CLibCriStreamingPlay::isStreamPaused(u32 id) {
    CLibCriStreamingPlay* inst = spInstance;
    if (inst == nullptr) return false;

    StreamEntry* entry = inst->mEntries;

    entry =
        (u32)entry->id == id ? entry :
        (u32)(++entry)->id == id ? entry :
        (u32)(++entry)->id == id ? entry :
        (u32)(++entry)->id == id ? entry :
        (u32)(++entry)->id == id ? entry :
        (entry = nullptr);

    if (entry == nullptr) return false;
    if (entry->adxt == nullptr) return false;

    // Paused when: stream pause bits set, global pause counter non-zero,
    // or the flow is active.
    u32 bit0 = entry->flags & StreamEntry::FLAG_PAUSED;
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

// Streaming singletons
CLibCriStreamingPlay* CLibCriStreamingPlay::spInstance;
u8* CLibCriStreamingPlay::spAhxBuffer;

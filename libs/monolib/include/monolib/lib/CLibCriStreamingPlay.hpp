#pragma once

#include <criware/cri_adxt.h>
#include "monolib/work/CWorkThread.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/core/CException.hpp"

class CScnItemCamera;
namespace ml {
struct CVec3;
}

// 0x94-byte streaming slot; five of them live at +0x1C8.
struct StreamEntry {
    // name-guess
    enum Flag {
        FLAG_PAUSED = 0x1,
        FLAG_FADE_PAUSED = 0x2, // paused by the end of a fade
        FLAG_AHX = 0x4,         // AHX codec, else ADX
        FLAG_NO_DECODER = 0x10, // no decoder is made; only read
        FLAG_WAIT_START = 0x20, // startStream waited for the start; nothing reads it
        FLAG_MONO = 0x40
    };

    // name-guess: what happens when a fade reaches zero
    enum FadeAction {
        FADE_ACTION_NONE = 0,
        FADE_ACTION_PAUSE = 1,
        FADE_ACTION_STOP = 2
    };

    // Clears only the flags; the owner then clears the whole array.
    StreamEntry() : flags(0) {}

    u32 slotId;          // 0x00 (0..4)
    s32 id;              // 0x04 (-1 = unused)
    ADXT* adxt;          // 0x08
    u32 allocHandle;     // 0x0C (startStream alloc handle, MemManager heap)
    u32 pad_10;          // 0x10
    u32 bufSize;         // 0x14
    u8* buffer;          // 0x18
    char name[0x40];     // 0x1C (64-char filename)
    u32 field_0x5C;      // 0x5C
    u32 field_0x60;      // 0x60
    f32 currentVolume;   // 0x64 (getStreamVolume; interpolated during a fade)
    f32 targetVolume;    // 0x68 (fade target volume)
    f32 fadeStartVolume; // 0x6C (volume at fade start)
    f32 fadeTime;        // 0x70 (fade duration; 0 = no fade)
    f32 fadeElapsed;     // 0x74 (fade timer, advanced 1/30 per update)
    f32 panVolume;       // 0x78 (volume from 3D position, setStreamPanVolume)
    f32 volumeScale;     // 0x7C (setStreamVolumeScale multiplier)
    s32 fadeEndAction;   // 0x80 FadeAction
    u32 playbackPosition; // 0x84 (getStreamPosition), in 1/30 s
    u32 afsPartitionId;  // 0x88 (ADXT_StartAfs partition)
    u32 afsFileId;       // 0x8C (ADXT_StartAfs file in it)
    u32 flags;       // 0x90
}; // 0x94

// CRI streaming-audio manager. The IException interface is a private base, so
// the RTTI base list names only IWorkEvent and CWorkThread (as in retail).
// The stream API (startStream, stopStream, the volume helpers) works on the
// one instance.
// size: 0x4B8
class CLibCriStreamingPlay : public CWorkThread, IException {
public:
    CLibCriStreamingPlay(const char* pName, CWorkThread* pParent);
    virtual ~CLibCriStreamingPlay();

    DECL_WORKTHREAD_CREATE(CLibCriStreamingPlay);

    virtual void OnPauseTrigger(bool paused);
    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    // IException: stops every stream before the fatal-error screen.
    virtual void onException();

    static int startStream(const char* filename, int allocHandle, int waitStart,
                           int afsPartitionId, int afsFileId, bool forceAhx);
    static bool isStreamActive(u32 id);
    static void stopStream(int id);
    static void stopAllStreams();
    static void setStreamPause(int id, int pause);
    static void fadeStreamVolume(int id, float volume, float fadeTime, int action);
    static float getStreamVolume(int id);
    static void setStreamVolume(int id, float volume);
    static void setStreamVolumeScale(int id, float volume);
    static int getStreamPosition(int id);
    static void setStreamPanVolume(int id, const ml::CVec3* pos, const CScnItemCamera* camera,
                                   float minDist, float maxDist, float minVolume);
    static int calcStreamBufferSize(int ahx);
    static bool isStreamPaused(u32 id);

    StreamEntry mEntries[5]; //0x1C8
    u32 mStreamCounter;      //0x4AC
    s32 mPauseCount;         //0x4B0
    u32 pad_4B4;             //0x4B4

    static CLibCriStreamingPlay* spInstance;
    static u8* spAhxBuffer; // name-guess: work memory of the AHX decoders, 0x2000 bytes for each stream
};

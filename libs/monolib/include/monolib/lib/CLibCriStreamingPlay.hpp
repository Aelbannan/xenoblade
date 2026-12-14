#pragma once

#include "monolib/work/CWorkThread.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/core/CException.hpp"

// 0x94-byte streaming slot; five of them live at +0x1C8.
struct StreamEntry {
    // The ctor clears only the flags word (retail's array-ctor loop stores
    // +0x90 per slot); the owner then memsets the whole array.
    StreamEntry() : flags(0) {}

    u32 slotId;      // 0x00 (0..4)
    s32  id;         // 0x04 (-1 = unused)
    u8*  adxt;       // 0x08
    u32 field_0x0C;
    u32 field_0x10;
    u32 bufSize;     // 0x14
    u8*  buffer;     // 0x18
    char name[0x40]; // 0x1C (64-char filename)
    u32 field_0x5C;
    u32 field_0x60;
    f32 field_0x64;  // current volume
    f32 field_0x68;  // target volume
    f32 field_0x6C;  // fade start volume
    f32 field_0x70;  // fade target
    f32 field_0x74;  // fade timer
    f32 field_0x78;  // volume multiplier
    f32 field_0x7C;  // volume multiplier 2
    s32 field_0x80;  // fade-end action
    u32 field_0x84;  // playback position
    u32 field_0x88;  // AFS file id
    u32 field_0x8C;  // AFS subfile id
    u32 flags;       // 0x90
}; // 0x94

// CRI streaming-audio manager. The IException interface is a private base, so
// the RTTI base list names only IWorkEvent and CWorkThread (as in retail).
// The stream API (startStream, stopStream, the volume helpers) works on the
// spStreamingPlay singleton and is still declared with its retail C-linkage
// names in CLibCriStreamingPlay.cpp.
//size: 0x4B8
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

    static int startStream(const char* filename, int allocHandle, int loopFlag,
                           int afsId, int afsSubId, bool forceAhx);
    static bool isStreamActive(u32 id);
    static void stopStream(int id);
    static void stopAllStreams();
    static void setStreamPause(int id, int pause);
    static void fadeStreamVolume(int id, float volume, float fadeTime, int action);
    static float getStreamVolume(int id);
    static void setStreamVolume(int id, float volume);
    static void setStreamVolumeScale(int id, float volume);
    static int getStreamPosition(int id);
    static void setStreamPanVolume(int id, const u8* in2, const u8* in1,
                                   float a, float b, float c);
    static int calcStreamBufferSize(int ch);
    static bool isStreamPaused(u32 id);

    StreamEntry mEntries[5]; //0x1C8
    u32 mStreamCounter;      //0x4AC
    s32 mPauseCount;         //0x4B0
    u32 unk4B4;              //0x4B4
};

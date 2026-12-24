#pragma once

#include <types.h>
#include <revolution/GX.h>
#include <criware/cri_mwply.h>
#include "monolib/work/CWorkThread.hpp"
#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/work/CWorkUtil.hpp"

namespace ml {
struct CRect16;
}

// Singleton instance pointer (retail .sbss: spCLibCriMoviePlayInstance).
// Declared at global scope so MWCC emits the unmangled retail name.
class CLibCriMoviePlay;
extern CLibCriMoviePlay* spCLibCriMoviePlayInstance;

// Movie playback entry (0x124 bytes)
struct MovieEntry {
    // The ctor clears only the filename (retail's array-ctor loop stores
    // +0x5C/+0x9C per slot); the owner then memsets the whole array.
    MovieEntry() {
        mFilename[0] = '\0';
        mFilenameLen = 0;
    }

    u32 mFlags;              // 0x00
    MWSFDPLY* mPlyHandle;    // 0x04 - CRI movie player
    MwsfdCrePrm mCrePrm;     // 0x08 - what the player is created with; owns the work buffer
    u32 mAllocHandle;        // 0x54 - CRI alloc handle
    u32 mAllocHandle2;       // 0x58 - secondary allocation handle
    char mFilename[0x40];    // 0x5C - filename buffer
    u32 mFilenameLen;        // 0x9C - strlen of mFilename
    bool mActive;            // 0xA0 - entry active flag
    u8* mTexBufY;            // 0xA4 - Y texture buffer
    u32 mTexBufYSize;        // 0xA8 - Y texture buffer size
    u8* mTexBufCbCr;         // 0xAC - CbCr texture buffer
    u32 mTexBufCbCrSize;     // 0xB0 - CbCr texture buffer size
    GXTexObj mTexObjY;       // 0xB4 - GX texture object for Y plane
    GXTexObj mTexObjCbCr;    // 0xD4 - GX texture object for CbCr plane
    u16 mTexWidth;           // 0xF4 - texture width
    u16 mTexHeight;          // 0xF6 - texture height
    s32 mAction;             // 0xF8 - movie action/state machine (signed: retail cmpi)
    u32 mPlayerId;           // 0xFC - player identifier / packed ID
    u32 mTexBufYFixedAddr; // 0x100 - pre-set fixed address for the Y texture buffer (name-guess: read in viBeforeDrawDone's fixed-address branch, zeroed in startMovie)
    float mColor[4];         // 0x104 - RGBA overlay color
    s32 mPlaybackState;      // 0x114 - playback state from mwPlyGetStat (signed: retail cmpi switch)
    bool mGlobalPause;       // 0x118 - global pause flag
    bool mPauseOverride;     // 0x119 - pause override flag
    u8* mSavedTexBufY;       // 0x11C - saved Y buffer ptr (for cleanup)
    u8* mSavedTexBufCbCr;    // 0x120 - saved CbCr buffer ptr (for cleanup)
};

// Size check: 0x124 = 292 bytes
// static_assert(sizeof(MovieEntry) == 0x124, "MovieEntry must be 0x124 bytes");

class CLibCriMoviePlay : public CWorkThread, public CDeviceVICb {
public:
    CLibCriMoviePlay(const char* pName, CWorkThread* pParent);
    virtual ~CLibCriMoviePlay();

    DECL_WORKTHREAD_CREATE(CLibCriMoviePlay);

    // CWorkThread virtual overrides
    virtual void wkUpdate();
    virtual bool wkStandbyLogin();
    virtual bool wkStandbyLogout();

    // IWorkEvent virtual override
    virtual void OnPauseTrigger(bool pause);

    // CDeviceVICb virtual overrides (secondary vtable at object +0x1C4)
    virtual void viBeforeDrawDone();
    virtual void viAfterDrawDone();

    // Movie player methods (defined in CLibCriMoviePlay.cpp).
    static void setupMovieGfx(unsigned int texMapStage1, unsigned int texMapStage02);
    static MovieEntry* findFreeMovieEntry();
    static MovieEntry* findMovieEntry(u32 id);
    static bool hasActiveMovie();
    static int startMovie(const char* filename, u32 allocHandle, u32 allocHandle2,
                          bool globalPause, bool waitFinish);
    static void stopMovie(int id);
    static void releaseMovieEntry(MovieEntry* entry, int flags);
    static bool isMoviePlaying(u32 id);
    static void clearMovieGlobalPause(int id);
    static bool isMovieGlobalPaused(int id);
    static void setMoviePause(bool pause, u32 id);
    static void updatePause(MovieEntry* entry);
    static bool renderMovie(int id, const ml::CRect16& rect);
    static int getMovieWorkSize();

    static CLibCriMoviePlay* getInstance() { return spCLibCriMoviePlayInstance; }

    // Fields kept public (retail-verified offsets); the retail-name wrappers
    // below are free functions and need direct access.
    MovieEntry mEntries[4];                // 0x1C8 - four movie playback slots
    u32 mStreamIdCounter;                  // 0x658 - stream ID counter
    bool mPlaybackState;                   // 0x65C - has active playback
    u32 mPauseCounter;                     // 0x660 - pause reference counter
    u32 unk664;                            // 0x664 - never touched
};
// Total size: 0x668 bytes (CWorkThread 0x1C4 + CDeviceVICb 0x4 + 4*0x124 + 0x10)

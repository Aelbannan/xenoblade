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

// Movie playback entry (0x124 bytes)
struct MovieEntry {
    // name-guess: where the texture buffers lie
    enum TexBufMode {
        TEXBUF_TAIL = 0,
        TEXBUF_FIXED = 2, // at mTexBufYFixedAddr
        TEXBUF_BEST_FIT = 3
    };

    // The owner clears the rest.
    MovieEntry() {
        mFilename[0] = '\0';
        mFilenameLen = 0;
    }

    u32 mSlot;               // 0x00 - index in mEntries
    MWSFDPLY* mPlyHandle;    // 0x04 - CRI movie player
    MwsfdCrePrm mCrePrm;     // 0x08 - what the player is created with; owns the work buffer
    u32 mAllocHandle;        // 0x54 - region of the work buffer
    u32 mAllocHandle2;       // 0x58 - region of the texture buffers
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
    s32 mTexBufMode;         // 0xF8 - TexBufMode
    u32 mPlayerId;           // 0xFC - player identifier / packed ID
    u32 mTexBufYFixedAddr; // 0x100 - pre-set fixed address for the Y texture buffer (name-guess: read in viBeforeDrawDone's fixed-address branch, zeroed in startMovie)
    float mColor[4];         // 0x104 - RGBA overlay color
    s32 mPlaybackState;      // 0x114 - MWSFD_STAT_, from mwPlyGetStat
    bool mStartPaused;       // 0x118 - paused from the start until releaseMovieStart
    bool mPaused;            // 0x119 - paused by setMoviePause
    u8* mSavedTexBufY;       // 0x11C - saved Y buffer ptr (for cleanup)
    u8* mSavedTexBufCbCr;    // 0x120 - saved CbCr buffer ptr (for cleanup)
};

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

    virtual void viBeforeDrawDone();
    virtual void viAfterDrawDone();

    // Movie player methods (defined in CLibCriMoviePlay.cpp).
    static void setupMovieGfx(unsigned int texMapStage1, unsigned int texMapStage02);
    static MovieEntry* findFreeMovieEntry();
    static MovieEntry* findMovieEntry(u32 id);
    static bool hasActiveMovie();
    static int startMovie(const char* filename, u32 allocHandle, u32 allocHandle2,
                          bool startPaused, bool waitPrepared);
    static void stopMovie(int id);
    static void releaseMovieEntry(MovieEntry* entry, int flags);
    static bool isMoviePlaying(u32 id);
    static void releaseMovieStart(int id);
    static bool isMovieStartPaused(int id);
    static void setMoviePause(bool pause, u32 id);
    static void updatePause(MovieEntry* entry);
    static bool renderMovie(int id, const ml::CRect16& rect);
    static int getMovieWorkSize();

    static CLibCriMoviePlay* getInstance() { return spInstance; }

    MovieEntry mEntries[4];                // 0x1C8 - four movie playback slots
    u32 mStreamIdCounter;                  // 0x658 - stream ID counter
    bool mPreparing;                       // 0x65C - a movie is still being prepared
    u32 mPauseCounter;                     // 0x660 - pause reference counter
    u32 pad_664;                           // 0x664 - never touched

private:
    static CLibCriMoviePlay* spInstance;
};
// Total size: 0x668 bytes (CWorkThread 0x1C4 + CDeviceVICb 0x4 + 4*0x124 + 0x10)

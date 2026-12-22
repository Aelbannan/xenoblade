#pragma once

#include <types.h>
#include <revolution/GX.h>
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

// Forward declarations for CRI movie player API
struct MovieEntry;
struct MwPly; // opaque CRI Sofdec player handle
extern "C" {
    u32 mwPlyCalcWorkCprmSfd(u32* cprm);
    void mwPlyStartFname(MwPly* ply, const char* filename);
    int mwPlyGetStat(MwPly* ply);
    void mwPlyStop(MwPly* ply);
    void mwPlyPause(MwPly* ply, int pause);
    int mwPlyGetOutVol(MwPly* ply);
    void mwPlySetOutVol(MwPly* ply, int vol);
    void mwPlyInitSfdFx(u32* fxprm);
    void mwPlyGetCurFrm(MwPly* ply, u32* frm);
    void mwPlyRelCurFrm(MwPly* ply);
    void mwPlyFxSetOutBufPitchHeight(MwPly* ply, u16 pitch, u16 height);
    void mwPlyFxCnvFrmY84C44(MwPly* ply, u32* frm, u8* yBuf, u8* cbcrBuf);
    MwPly* criware_8039FF34(u32* cprm);
    void criware_803A09B4(MwPly* ply);
    void ADXM_ExecMain(void);
    void VIWaitForRetrace(void);

    // Entry-release helper is a real static member of CLibCriMoviePlay,
    // defined in CLibCriMoviePlay.cpp and kept outlined (large body)
    // so callers reference the symbol directly.
    //
}

// Movie playback entry (0x124 bytes)
struct MovieEntry {
    // The ctor clears only the filename (retail's array-ctor loop stores
    // +0x5C/+0x9C per slot); the owner then memsets the whole array.
    MovieEntry() {
        mFilename[0] = '\0';
        mFilenameLen = 0;
    }

    u32 mFlags;              // 0x00
    MwPly* mPlyHandle;       // 0x04 - CRI movie player handle (opaque)
    // CRI cprm block (passed to mwPlyCalcWorkCprmSfd at 0x08); the work
    // buffer pointer/size slots at 0x20/0x24 overlap the cprm tail.
    u32 mCprmMode;           // 0x08 - cprm[0] = 1
    u32 mCprmFormat;         // 0x0C - cprm[1] = 0x5B8D80
    u32 mCprmWidth;          // 0x10 - cprm[2] = 0x280 (640)
    u32 mCprmHeight;         // 0x14 - cprm[3] = 0x1C8 (456)
    u32 mCprmType;           // 0x18 - cprm[4] = 2
    u32 mCprmFlags;          // 0x1C - cprm[5] = 1
    u8* mWorkBuf;            // 0x20 - CRI work buffer (allocated in startMovie)
    u32 mWorkSize;           // 0x24 - calculated work buffer size (inside cprm)
    u32 mCprmReserved8;    // 0x28 - cprm[8], zeroed before playback starts (name-guess: cprm tail word, cf. cprm[8] = 0 in getMovieWorkSize)
    u8 field_0x2C[0x28];     // 0x2C - unused cprm tail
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

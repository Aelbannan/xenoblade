// CLibCri - CRI middleware manager for monolib
// Decompiled high-level C++ from retail assembly

#include "monolib/lib/CLibCri.hpp"
#include "monolib/lib/CLibCriMoviePlay.hpp"
#include "monolib/lib/CLibCriStreamingPlay.hpp"
#include "monolib/device/CDevice.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/util/CPathUtil.hpp"
#include "monolib/work/CWorkUtil.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/work/CWorkSystem.hpp"
#include "monolib/lib/CLib.hpp"
#include <revolution/ax/AX.h>
#include <revolution/ax/AXOut.h>
#include <revolution/ai/ai.h>
#include <cstring>

// CRI middleware extern declarations
extern "C" {
    // Retail exports these ctors under aliased short names (the defining
    // units emit the full mangled symbols); declared here per the approved
    // reloc-name fix so the bl targets carry the retail reloc names.
    CLibCriMoviePlay* __ct__CLibCriMoviePlay(CLibCriMoviePlay* mem, const char* name, CWorkThread* parent);
    CLibCriStreamingPlay* __ct__CLibCriStreamingPlay(CLibCriStreamingPlay* mem, const char* name, CWorkThread* parent);
    void MIXUpdateSettings(void);
    void MIXInit(void);
    void MIXQuit(void);
    void ADXM_SetCbErr(void (*func)(), void* arg);
    void ADXWII_SetupDvdFs(int mode);
    void ADXM_SetupFramework(int maxSounds, int reserved);
    void ADXT_SetDefSvrFreq(int freq);
    void ADXT_Init(void);
    void ADXT_Finish(void);
    void ADXM_ShutdownFramework(void);
    void ADXM_ExecMain(void);
    void AXQuit(void);
}

// CWorkSystemPack stubs
extern "C" {
    bool func_804DDD54(const char* ext, const char* filename,
                       int* out1, int* out2, int* out3, int* out4);
}

// Defined in monolib/src/work/CWorkSystemPack.cpp with C++ linkage.
int hasPackFile(const char* ext);

// [.sbss] 0x806656D8-0x806656E0: the singleton, then the AX callback that
// was registered before CLibCri's (name-guess: unnamed in the JP map).
CLibCri* CLibCri::spInstance;
extern "C" void (*sOldAXCallback)(void);
void (*sOldAXCallback)(void);

// Forwarding stubs to CLibCriStreamingPlay.
// Retail CLibCri.o still relocates these callers to the pre-recovery
// func_* linker names; keep those spellings on the call reloc.
extern "C" {
    bool isStreamActive__20CLibCriStreamingPlayFv(u32 id);
    void stopStream__20CLibCriStreamingPlayFv(int id);
    void stopAllStreams__20CLibCriStreamingPlayFv();
    void setStreamPause__20CLibCriStreamingPlayFv();
    void fadeStreamVolume__20CLibCriStreamingPlayFv();
    float getStreamVolume__20CLibCriStreamingPlayFv(int id);
    void setStreamVolume__20CLibCriStreamingPlayFv(int id, float volume);
    void setStreamVolumeScale__20CLibCriStreamingPlayFv(int id, float volume);
    int getStreamPosition__20CLibCriStreamingPlayFv(int id);
    void setStreamPanVolume__20CLibCriStreamingPlayFv();
    int calcStreamBufferSize__20CLibCriStreamingPlayFv(int ch);
    void isStreamPaused__20CLibCriStreamingPlayFv();
}

// Forwarding stubs to CLibCriMoviePlay
extern "C" {
    void startMovie__16CLibCriMoviePlayFv();
    void stopMovie__16CLibCriMoviePlayFv();
    void setMoviePause__16CLibCriMoviePlayFv(int, int);
    void clearMovieGlobalPause__16CLibCriMoviePlayFv();
    void isMovieGlobalPaused__16CLibCriMoviePlayFv();
    void isMoviePlaying__16CLibCriMoviePlayFv();
    void renderMovie__16CLibCriMoviePlayFv();
    void getMovieWorkSize__16CLibCriMoviePlayFv();
}

// Empty error callback (free function)
void handleCriError() {}

// ============================================================================
// CLibCri AX callback handler
// ============================================================================
void CLibCri::handleAxCallback() {
    MIXUpdateSettings();
    if (sOldAXCallback != nullptr) {
        sOldAXCallback();
    }
}

// ============================================================================
// CLibCri constructor
// ============================================================================
CLibCri::CLibCri(const char* pName, CWorkThread* pParent)
    : CWorkThread(pName, pParent, 2) {
    spInstance = this;
    mType = CWorkThread::THREAD_CLIBCRI;
    CErrorWii::addCallback(this);
}

CLibCri::~CLibCri() {
    CErrorWii::removeCallback(this);
    spInstance = nullptr;
}

// ============================================================================
// File playback dispatch function
// ============================================================================
int CLibCri::dispatchFilePlayback(const char* filename, u32 allocHandle, int fileHandle) {
    if (allocHandle == (u32)-1) {
        allocHandle = mtl::MemManager::getHandleMEM2();
    }

    const char* ext = ml::CPathUtil::getFileExtPtr(filename);
    if (ext == nullptr) {
        return -1;
    }

    if (hasPackFile(ext) != 0) {
        int out1, out2, out3, out4;
        if (func_804DDD54(ext, filename, &out1, &out2, &out3, &out4) != 0) {
            bool hasPrefix = (strstr(filename, ".ahx") != nullptr);
            return startStream__20CLibCriStreamingPlayFv((const char*)out1, allocHandle, fileHandle, out2, out3, hasPrefix);
        }
    }

    return startStream__20CLibCriStreamingPlayFv(filename, allocHandle, fileHandle, -1, -1, false);
}

// ============================================================================
// Forwarding stubs to CLibCriStreamingPlay
// ============================================================================
bool CLibCri::isStreamActive(int id) { return isStreamActive__20CLibCriStreamingPlayFv(id); }
void CLibCri::stopStream(int id) { stopStream__20CLibCriStreamingPlayFv(id); }
void CLibCri::stopAllStreams() { stopAllStreams__20CLibCriStreamingPlayFv(); }
void CLibCri::setStreamPause() { setStreamPause__20CLibCriStreamingPlayFv(); }
void CLibCri::fadeStreamVolume() { fadeStreamVolume__20CLibCriStreamingPlayFv(); }
float CLibCri::getStreamVolume(int id) { return getStreamVolume__20CLibCriStreamingPlayFv(id); }
void CLibCri::setStreamVolume(int id, float volume) { setStreamVolume__20CLibCriStreamingPlayFv(id, volume); }
void CLibCri::setStreamVolumeScale(int id, float scale) { setStreamVolumeScale__20CLibCriStreamingPlayFv(id, scale); }
int CLibCri::getStreamPosition(int id) { return getStreamPosition__20CLibCriStreamingPlayFv(id); }
void CLibCri::setStreamPanVolume() { setStreamPanVolume__20CLibCriStreamingPlayFv(); }
int CLibCri::calcStreamBufferSize(int ch) { return calcStreamBufferSize__20CLibCriStreamingPlayFv(ch); }
void CLibCri::isStreamPaused() { isStreamPaused__20CLibCriStreamingPlayFv(); }

// ============================================================================
// Forwarding stubs to CLibCriMoviePlay
// ============================================================================
void CLibCri::startMovie() { startMovie__16CLibCriMoviePlayFv(); }
void CLibCri::stopMovie() { stopMovie__16CLibCriMoviePlayFv(); }
void CLibCri::clearMoviePause() { clearMovieGlobalPause__16CLibCriMoviePlayFv(); }
void CLibCri::isMovieGlobalPaused() { isMovieGlobalPaused__16CLibCriMoviePlayFv(); }
void CLibCri::isMoviePlaying() { isMoviePlaying__16CLibCriMoviePlayFv(); }
void CLibCri::renderMovie() { renderMovie__16CLibCriMoviePlayFv(); }
void CLibCri::getMovieWorkSize() { getMovieWorkSize__16CLibCriMoviePlayFv(); }

// Parameter swap adapter (free-function form: the retail body swaps the two
// incoming register args before tail-calling, which a no-arg member cannot
// spell). Incoming r3=a, r4=b are forwarded as f(b, a).
extern "C" void setMoviePause__7CLibCriFv(int a, int b) {
    setMoviePause__16CLibCriMoviePlayFv(b, a);
}

// Empty virtual override
void CLibCri::wkUpdate() {}

// CRI main execution; the CDeviceVICb slot holds the this-adjusting thunk to
// this body.
void CLibCri::viBeforeDrawDone() {
    ADXM_ExecMain();
}

// Returns singleton instance
CLibCri* CLibCri::getInstance() {
    return spInstance;
}

// ============================================================================
// Login initialization sequence
// ============================================================================
bool CLibCri::wkStandbyLogin() {
    // Retail shape: branch FORWARD over the whole init body when the device
    // is not cold-start ready, falling into a shared `li r3, 0` exit.
    bool result;
    if (CDevice::isColdStartReady()) {
        ADXM_SetCbErr((void (*)())handleCriError, (void*)this);
        ADXWII_SetupDvdFs(0);
        ADXM_SetupFramework(2, 0);
        ADXT_SetDefSvrFreq(30);
        AIInit(nullptr);
        AXInit();
        MIXInit();
        sOldAXCallback = AXRegisterCallback((void (*)(void))&CLibCri::handleAxCallback);
        ADXT_Init();

        // Create CLibCriMoviePlay (0x668 bytes)
        const char* movieName = "CLibCriMoviePlay";
        u32 workMem = CWorkThreadSystem::getWorkMem();
        CLibCriMoviePlay* movie = (CLibCriMoviePlay*)mtl::MemManager::allocate(0x668, workMem);
        if (movie != nullptr) {
            movie = __ct__CLibCriMoviePlay(movie, movieName, this);
        }
        CWorkUtil::entryWork(movie, this, false);

        // Create CLibCriStreamingPlay (0x4B8 bytes)
        const char* streamName = "CLibCriStreamingPlay";
        workMem = CWorkThreadSystem::getWorkMem();
        CLibCriStreamingPlay* stream = (CLibCriStreamingPlay*)mtl::MemManager::allocate(0x4B8, workMem);
        if (stream != nullptr) {
            stream = __ct__CLibCriStreamingPlay(stream, streamName, this);
        }
        CWorkUtil::entryWork(stream, this, false);

        result = CWorkThread::wkStandbyLogin();
    } else {
        result = false;
    }
    return result;
}

// ============================================================================
// Logout cleanup sequence
// ============================================================================
bool CLibCri::wkStandbyLogout() {
    if (mChildren.begin() != mChildren.end()) goto return_false;
    if (CWorkSystem::getInstance() != nullptr) goto return_false;
    if (CLib::getInstance() != nullptr) goto return_false;

    ADXT_Finish();
    ADXM_ShutdownFramework();

    void (*cb)() = sOldAXCallback;
    if (cb != nullptr) {
        AXRegisterCallback(cb);
    }

    MIXQuit();
    AXQuit();

    return CWorkThread::wkStandbyLogout();

return_false:
    return false;
}

// ============================================================================
// IErrorWii virtual override
// ============================================================================
void CLibCri::errorWiiCB() {
    stopAllStreams__20CLibCriStreamingPlayFv();
}

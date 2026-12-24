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

void handleCriError();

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
            return CLibCriStreamingPlay::startStream((const char*)out1, allocHandle, fileHandle, out2, out3, hasPrefix);
        }
    }

    return CLibCriStreamingPlay::startStream(filename, allocHandle, fileHandle, -1, -1, false);
}

// ============================================================================
// Forwarding stubs to CLibCriStreamingPlay
// ============================================================================
bool CLibCri::isStreamActive(int id) { return CLibCriStreamingPlay::isStreamActive(id); }
void CLibCri::stopStream(int id) { CLibCriStreamingPlay::stopStream(id); }
void CLibCri::stopAllStreams() { CLibCriStreamingPlay::stopAllStreams(); }
void CLibCri::setStreamPause(int id, int pause) { CLibCriStreamingPlay::setStreamPause(id, pause); }
void CLibCri::fadeStreamVolume(int id, float volume, float fadeTime, int action) {
    CLibCriStreamingPlay::fadeStreamVolume(id, volume, fadeTime, action);
}
float CLibCri::getStreamVolume(int id) { return CLibCriStreamingPlay::getStreamVolume(id); }
void CLibCri::setStreamVolume(int id, float volume) { CLibCriStreamingPlay::setStreamVolume(id, volume); }
void CLibCri::setStreamVolumeScale(int id, float scale) { CLibCriStreamingPlay::setStreamVolumeScale(id, scale); }
int CLibCri::getStreamPosition(int id) { return CLibCriStreamingPlay::getStreamPosition(id); }
void CLibCri::setStreamPanVolume(int id, const u8* in2, const u8* in1, float a, float b, float c) {
    CLibCriStreamingPlay::setStreamPanVolume(id, in2, in1, a, b, c);
}
int CLibCri::calcStreamBufferSize(int ch) { return CLibCriStreamingPlay::calcStreamBufferSize(ch); }
bool CLibCri::isStreamPaused(u32 id) { return CLibCriStreamingPlay::isStreamPaused(id); }

// ============================================================================
// Forwarding stubs to CLibCriMoviePlay
// ============================================================================
int CLibCri::startMovie(const char* filename, u32 allocHandle, u32 allocHandle2,
                        bool globalPause, bool waitFinish) {
    return CLibCriMoviePlay::startMovie(filename, allocHandle, allocHandle2, globalPause, waitFinish);
}
void CLibCri::stopMovie(int id) { CLibCriMoviePlay::stopMovie(id); }
void CLibCri::setMoviePause(u32 id, bool pause) {
    CLibCriMoviePlay::setMoviePause(pause, id);
}
void CLibCri::clearMoviePause(int id) { CLibCriMoviePlay::clearMovieGlobalPause(id); }
bool CLibCri::isMovieGlobalPaused(int id) { return CLibCriMoviePlay::isMovieGlobalPaused(id); }
bool CLibCri::isMoviePlaying(u32 id) { return CLibCriMoviePlay::isMoviePlaying(id); }
bool CLibCri::renderMovie(int id, const ml::CRect16& rect) { return CLibCriMoviePlay::renderMovie(id, rect); }
int CLibCri::getMovieWorkSize() { return CLibCriMoviePlay::getMovieWorkSize(); }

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
        sOldAXCallback = AXRegisterCallback((&CLibCri::handleAxCallback));
        ADXT_Init();

        CREATE_WORKTHREAD(CLibCriMoviePlay, this);
        CREATE_WORKTHREAD(CLibCriStreamingPlay, this);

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
    if (mChildren.begin() == mChildren.end()) {
        if (CWorkSystem::getInstance() == nullptr) {
            if (CLib::getInstance() == nullptr) {
                ADXT_Finish();
                ADXM_ShutdownFramework();

                void (*cb)() = sOldAXCallback;
                if (cb != nullptr) {
                    AXRegisterCallback(cb);
                }

                MIXQuit();
                AXQuit();

                return CWorkThread::wkStandbyLogout();
            }
        }
    }
    return false;
}

// Empty error callback (free function)
void handleCriError() {}

// ============================================================================
// IErrorWii virtual override
// ============================================================================
void CLibCri::errorWiiCB() {
    CLibCriStreamingPlay::stopAllStreams();
}

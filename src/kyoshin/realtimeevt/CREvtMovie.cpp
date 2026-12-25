// TU: kyoshin/realtimeevt/CREvtMovie
// Class: CREvtMovie (inherits from cf::CREvtObj)
// Own vtable at 0x80538AA0
// Size: 0x1A

#include <types.h>
#include <cstring>
#include "kyoshin/realtimeevt/CREvtMovie.hpp"
#include "kyoshin/cf/EvtSeqApi.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"

namespace cf {

// Constructor: base CREvtObj(4) (movie kind), then the movie fields.
CREvtMovie::CREvtMovie(CREvtMovieScript* scriptData) : CREvtObj(4) {
    mScriptData = scriptData;
    mFlag18 = 0;
    mStartedPaused = 0;
}

// Destructor (vtable slot 0): stop any running playback; the CREvtObj base
// dtor and the class operator delete (CREvtMem arena) follow implicitly.
CREvtMovie::~CREvtMovie() {
    CTaskREvent::stopMovie();
}

// releasePrevAnim: if scriptData->counter == currentTick + 1, stop playback.
void CREvtMovie::releasePrevAnim() {
    if (mScriptData->mCounter == CTaskREvtSequence::getStepIndex() + 1) {
        CTaskREvent::stopMovie();
    }
}

} // namespace cf

// CREvtMovie::startPlayback: Build SFD path and start playback
// If scriptData->counter == currentTick and not already playing,
// builds "/ev/realtime/" + scriptName + ".sfd" and starts playback
void cf::CREvtMovie::startPlayback() {
    if (this->mScriptData->mCounter != CTaskREvtSequence::getStepIndex()) return;

    // Check if already playing or finished
    if (CTaskREvent::hasMoviePlayer() != 0) return;

    // Build file path on stack: "/ev/realtime/" + scriptName + ".sfd"
    // Suffix local assigned up front keeps the base pointer in a
    // callee-saved register across the strlen/strcpy/strcat calls.
    const char* name;
    const char* dir = "/ev/realtime/";
    CREvtMoviePathBuf buf;
    buf.mLength = std::strlen(dir);
    std::strcpy(buf.mPath, dir);

    name = this->mScriptData->mScriptName;
    u32 sLen = std::strlen(name);
    std::strcat(buf.mPath, name);
    buf.mLength += sLen;

    name = ".sfd";
    u32 eLen = std::strlen(name);
    std::strcat(buf.mPath, name);
    buf.mLength += eLen;

    CTaskREvent::startMovie(buf.mPath, 1, CTaskREvtSequence::moviesUseMem2());
    this->mStartedPaused = 0;
}

// CREvtMovie::updateFrame: Build SFD path and start playback (with timing checks)
// Checks counter (currentTick + 1), timing, and memory availability
void cf::CREvtMovie::updateFrame() {
    if (this->mScriptData->mCounter != CTaskREvtSequence::getStepIndex() + 1) return;

    // Check if already playing or finished
    if (CTaskREvent::hasMoviePlayer() != 0) return;

    // Check timing: elapsed time since last event. The
    // delta is signed (retail compares it with cmpwi).
    int elapsed = CTaskREvtSequence::getStepLength() - CTaskREvtSequence::getStepFrame();
    if (elapsed >= 25) return;  // too early

    // Check memory availability
    u32 criSize = (u32)CLibCri::getMovieWorkSize();
    if (mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM2()) + 0x200 <= criSize)
        return;

    // Double-check not playing
    if (CTaskREvent::hasMoviePlayer() != 0) return;

    // Build file path on stack: "/ev/realtime/" + scriptName + ".sfd"
    const char* name;
    const char* dir = "/ev/realtime/";
    CREvtMoviePathBuf buf;
    buf.mLength = std::strlen(dir);
    std::strcpy(buf.mPath, dir);

    name = this->mScriptData->mScriptName;
    u32 sLen = std::strlen(name);
    std::strcat(buf.mPath, name);
    buf.mLength += sLen;

    name = ".sfd";
    u32 eLen = std::strlen(name);
    std::strcat(buf.mPath, name);
    buf.mLength += eLen;

    CTaskREvent::startMovie(buf.mPath, 1, CTaskREvtSequence::moviesUseMem2());
    this->mStartedPaused = 0;
}

// CREvtMovie::togglePlayback: Build SFD path and start/stop playback
// If playing, stops. Otherwise, starts with flag 0.
void cf::CREvtMovie::togglePlayback() {
    if (this->mScriptData->mCounter != CTaskREvtSequence::getStepIndex()) return;

    // If currently playing, stop
    if (CTaskREvent::isMoviePaused() != 0) {
        CTaskREvent::clearMoviePause();
    }
    // Otherwise if not finished, start playback
    else if (CTaskREvent::hasMoviePlayer() == 0) {
        // Build file path on stack: "/ev/realtime/" + scriptName + ".sfd"
        const char* name;
        const char* dir = "/ev/realtime/";
        CREvtMoviePathBuf buf;
        buf.mLength = std::strlen(dir);
        std::strcpy(buf.mPath, dir);

        name = this->mScriptData->mScriptName;
        u32 sLen = std::strlen(name);
        std::strcat(buf.mPath, name);
        buf.mLength += sLen;

        name = ".sfd";
        u32 eLen = std::strlen(name);
        std::strcat(buf.mPath, name);
        buf.mLength += eLen;

        CTaskREvent::startMovie(buf.mPath, 0, CTaskREvtSequence::moviesUseMem2());
        this->mStartedPaused = 1;
    }
    this->mStartedPaused = 1;
}

// CREvtMovie::start: empty override (blr)
void cf::CREvtMovie::start() {}

// Retail data owned by this TU. The vtable and its RTTI record /
// "cf::CREvtMovie" name string are compiler-emitted for the class above.


// A movie in a realtime event.

#include <types.h>
#include <cstring>
#include "monolib/util/FixStr.hpp"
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
    mPlaying = 0;
}

CREvtMovie::~CREvtMovie() {
    CTaskREvent::stopMovie();
}

// Stops a movie that still runs in the step before that of this one (mCounter).
void CREvtMovie::releasePrevAnim() {
    if (mScriptData->mCounter == CTaskREvtSequence::getStepIndex() + 1) {
        CTaskREvent::stopMovie();
    }
}

} // namespace cf

// Starts "/ev/realtime/<name>.sfd", or only loads it when it begins paused.
void cf::CREvtMovie::playMovie(bool paused) {
    ml::FixStr<32> path = "/ev/realtime/";
    path += mScriptData->mScriptName;
    path += ".sfd";
    CTaskREvent::startMovie(path, paused, CTaskREvtSequence::moviesUseMem2());
}

// CREvtMovie::startPlayback: Build SFD path and start playback
// If mCounter is the current step and no movie is there yet,
// builds "/ev/realtime/" + scriptName + ".sfd" and starts playback
void cf::CREvtMovie::startPlayback() {
    if (this->mScriptData->mCounter != CTaskREvtSequence::getStepIndex()) return;

    // Check if already playing or finished
    if (CTaskREvent::hasMoviePlayer() != 0) return;

    playMovie(true);
    this->mPlaying = 0;
}

// CREvtMovie::updateFrame: Build SFD path and start playback (with timing checks)
// In the step before that of the movie, less than 25 frames from its end, when the memory is enough
void cf::CREvtMovie::updateFrame() {
    if (this->mScriptData->mCounter != CTaskREvtSequence::getStepIndex() + 1) return;

    // Check if already playing or finished
    if (CTaskREvent::hasMoviePlayer() != 0) return;

    // Time since the last event, signed.
    int elapsed = CTaskREvtSequence::getStepLength() - CTaskREvtSequence::getStepFrame();
    if (elapsed >= 25) return;  // too early

    // Check memory availability
    u32 criSize = (u32)CLibCri::getMovieWorkSize();
    if (mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM2()) + 0x200 <= criSize)
        return;

    // Double-check not playing
    if (CTaskREvent::hasMoviePlayer() != 0) return;

    playMovie(true);
    this->mPlaying = 0;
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
        playMovie(false);
        this->mPlaying = 1;
    }
    this->mPlaying = 1;
}

void cf::CREvtMovie::start() {}

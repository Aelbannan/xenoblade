// A movie in a realtime event.

#include <types.h>
#include <cstring>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/realtimeevt/CREvtMovie.hpp"
#include "kyoshin/cf/CTaskREvent.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CTaskREvtSequence.hpp"

namespace cf {

CREvtMovie::CREvtMovie(CREvtMovieScript* script) : CREvtObj(TYPE_MOVIE) {
    mScript = script;
    mFlag18 = 0;
    mPlaying = 0;
}

CREvtMovie::~CREvtMovie() {
    CTaskREvent::stopMovie();
}

// Makes room: stops a movie that still runs in the step before that of this one.
void CREvtMovie::releasePrevAnim() {
    if (mScript->mStep == CTaskREvtSequence::getStepIndex() + 1) {
        CTaskREvent::stopMovie();
    }
}

} // namespace cf

// Starts "/ev/realtime/<name>.sfd", or only loads it when it begins paused.
void cf::CREvtMovie::playMovie(bool paused) {
    ml::FixStr<32> path = "/ev/realtime/";
    path += mScript->mScriptName;
    path += ".sfd";
    CTaskREvent::startMovie(path, paused, CTaskREvtSequence::moviesUseMem2());
}

// For a movie in the first step.
void cf::CREvtMovie::preload() {
    if (this->mScript->mStep != CTaskREvtSequence::getStepIndex()) return;

    if (CTaskREvent::hasMoviePlayer()) return;

    playMovie(true);
    this->mPlaying = 0;
}

// Loads the movie when the step before its own has less than 25 frames left and there is memory for it.
void cf::CREvtMovie::updateFrame() {
    if (this->mScript->mStep != CTaskREvtSequence::getStepIndex() + 1) return;

    if (CTaskREvent::hasMoviePlayer()) return;

    int framesLeft = CTaskREvtSequence::getStepLength() - CTaskREvtSequence::getStepFrame();
    if (framesLeft >= 25) return;

    u32 criSize = (u32)CLibCri::getMovieWorkSize();
    if (mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM2()) + 0x200 <= criSize)
        return;

    if (CTaskREvent::hasMoviePlayer()) return;

    playMovie(true);
    this->mPlaying = 0;
}

// Its step has begun: lets the loaded movie run, or starts it when it is not loaded.
void cf::CREvtMovie::play() {
    if (this->mScript->mStep != CTaskREvtSequence::getStepIndex()) return;

    if (CTaskREvent::isMoviePaused()) {
        CTaskREvent::clearMoviePause();
    }
    else if (!CTaskREvent::hasMoviePlayer()) {
        playMovie(false);
        this->mPlaying = 1;
    }
    this->mPlaying = 1;
}

void cf::CREvtMovie::start() {}

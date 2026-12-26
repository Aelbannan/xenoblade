#pragma once

#include "monolib/lib/CLibCri.hpp"

#include <types.h>
#include "kyoshin/realtimeevt/CREvtRecord.hpp"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/cf/EvtSeq.hpp"

// Movie record.
struct CREvtMovieScript : CREvtRecord {
    /* 0x08 */ u32 mStep;               // step in which the movie plays
    /* 0x0C */ char mScriptName[1];        // name of the .sfd file, without the extension
};

namespace cf {

// A movie in a realtime event.
class CREvtMovie : public CREvtObj {
public:
    CREvtMovie(CREvtMovieScript* script);
    virtual ~CREvtMovie();
    virtual void start();  // empty override
    virtual void releasePrevAnim();  // ends the movie of the step before
    virtual void updateFrame();  // loads the movie near the end of the step before

    void playMovie(bool paused);  // name-guess
    void preload();   // loads it for the current step, paused
    void play();  // its step begins: the loaded movie runs

    /* 0x14 */ CREvtMovieScript* mScript;
    /* 0x18 */ u8 mFlag18;         // only cleared
    /* 0x19 */ u8 mPlaying;  // name-guess: runs, not only loaded and paused
};

} // namespace cf

using cf::CREvtMovie;


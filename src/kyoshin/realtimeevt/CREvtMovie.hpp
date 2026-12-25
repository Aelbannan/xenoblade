#pragma once

#include "monolib/lib/CLibCri.hpp"

#include <types.h>
#include "kyoshin/realtimeevt/CREvtRecord.hpp"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/cf/EvtSeqApi.hpp"

// Script data structure referenced by CREvtMovie::mScriptData.
// Layout: [0x08] = event counter, [0x0C] = SFD script name (no extension).
struct CREvtMovieScript : CREvtRecord {
    /* 0x08 */ u32 mCounter;               // trigger/iteration counter
    /* 0x0C */ char mScriptName[1];        // script name (flexible array)
};

// Path-building buffer used by CREvtMovie playback functions.
// Holds the concatenated SFD path in mPath and tracks its length in mLength;
// the struct is passed to opaque playback routines, so mLength stores are kept.
struct CREvtMoviePathBuf {
    /* 0x00 */ char mPath[0x20];
    /* 0x20 */ u32 mLength;
};

namespace cf {

// A movie in a realtime event.
class CREvtMovie : public CREvtObj {
public:
    CREvtMovie(CREvtMovieScript* scriptData);
    virtual ~CREvtMovie();
    virtual void start();  // empty override
    virtual void releasePrevAnim();  // stop playback one tick before the trigger
    virtual void updateFrame();  // preload the SFD ahead of its trigger tick

    void startPlayback();   // start the SFD on its trigger tick
    void togglePlayback();  // resume a paused SFD, else start it

    /* 0x14 */ CREvtMovieScript* mScriptData;
    /* 0x18 */ u8 mFlag18;         // only cleared
    /* 0x19 */ u8 mStartedPaused;  // name-guess
};

} // namespace cf

using cf::CREvtMovie;



#pragma once

#include <types.h>

class CScn;

// Frame time of a scene.
struct CScnFrame {
    CScnFrame(CScn* scene);
    virtual ~CScnFrame();
    void update();

    CScn* mScene;
    f32 mElapsed;         // frames since the last update
    f32 mStep;            // the same without mUseRetraceCount
    u8 mUseRetraceCount;  // follow the retraces of the television; never set
};

#pragma once

#include <types.h>

class CScn;

// Frame time of a scene.
struct CScnFrame {
    CScnFrame(CScn* scene);
    virtual ~CScnFrame();
    void update();

    CScn* mScene;
    f32 mElapsed;
    f32 mStep;
    u8 mFlag;
};

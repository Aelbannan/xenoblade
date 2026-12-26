
#include <types.h>
#include "libs/monolib/src/scn/CScnFrame.hpp"
#include "monolib/device/CDeviceVI.hpp"


CScnFrame::CScnFrame(CScn* scene) {
    mScene = scene;
    mElapsed = 1.0f;
    mStep = 1.0f;
    mUseRetraceCount = 0;
}

CScnFrame::~CScnFrame() {
}

void CScnFrame::update() {
    if (mUseRetraceCount) {
        u32 tick = CDeviceVI::getFrameRetraces();
        f32 factor = 0.5f * (f32)tick;
        mElapsed = mStep * factor;
    } else {
        mElapsed = mStep;
    }
}

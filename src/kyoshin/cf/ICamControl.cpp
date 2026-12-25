// Buttons that control the camera on the Remote, GameCube and Classic pads, and the function that gives out one
// instance for each kind.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/ICamControl.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "monolib/core/CPadManager.hpp"


// Tail-call alias for CfGameManager::getCurrentPad().
CPad* cf::ICamControl::fetchPad() {
    return cf::CfGameManager::getCurrentPad();
}

u32 cf::ICamControl::isZoomInHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    if (cam->isModeOff() != 0) {
        u32 flags = st->mHeldButtonFlags;
        if ((flags >> PAD_INPUT_CORE_A) & 1) {
            if ((flags & PAD_INPUT_FLAG_CORE_B) != 0) {
                return 0;
            }
        }
        return (flags >> PAD_INPUT_CORE_A) & 1;
    }
    return 0;
}

u32 cf::ICamControl::isZoomOutHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    if (cam->isModeOff() != 0) {
        u32 flags = st->mHeldButtonFlags;
        if ((flags & PAD_INPUT_FLAG_CORE_A) != 0 && (flags & PAD_INPUT_FLAG_CORE_B) != 0) {
            return false;
        }
        return (flags & PAD_INPUT_FLAG_CORE_B) != 0;
    }
    return false;
}

u32 cf::ICamControl::isShortPress11() {
    CPad* st = this->fetchPad();
    return ((st->mShortPressButtonFlags & PAD_INPUT_FLAG_FS_C) & ~st->mLongHoldButtonFlags) != 0;
}

u32 cf::ICamControl::isTurnPressed(CfCam* cam) {
    CPad* st = this->fetchPad();
    if (cam->isModeOff() != 0 && (st->mPressedButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0) {
        return true;
    }
    return false;
}

u32 cf::ICamControlRemote::isUpHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return ((st->mHeldButtonFlags >> PAD_INPUT_UP) & 1) != 0;
}

u32 cf::ICamControlRemote::isDownHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return ((st->mHeldButtonFlags >> PAD_INPUT_DOWN) & 1) != 0;
}

u32 cf::ICamControlRemote::isLeftHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_LEFT) != 0;
}

u32 cf::ICamControlRemote::isRightHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return ((st->mHeldButtonFlags >> PAD_INPUT_RIGHT) & 1) != 0;
}

u32 cf::ICamControl::isLookHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return ((st->mLongHoldButtonFlags >> PAD_INPUT_FS_C) & 1) != 0;
}

namespace cf {

u32 ICamControlGc::isUpHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags >> PAD_INPUT_RSTICK_UP) & 1;
}

u32 ICamControlGc::isDownHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags >> PAD_INPUT_RSTICK_DOWN) & 1;
}

u32 ICamControlGc::isLeftHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags >> PAD_INPUT_RSTICK_LEFT) & 1;
}

u32 ICamControlGc::isRightHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags >> PAD_INPUT_RSTICK_RIGHT) & 1;
}

} // namespace cf

CPad* cf::ICamControlClassic::fetchPad() {
    return cf::CfGameManager::getPad(0);
}

u32 cf::ICamControlClassic::isShortPress11() {
    return (this->fetchPad()->mPressedButtonFlags >> PAD_INPUT_CLASSIC_ZL) & 1;
}

u32 cf::ICamControlClassic::isTurnPressed(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZL) && (st->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_Y);
}

u32 cf::ICamControlClassic::isZoomInHeld(CfCam* cam) {
    u32 v = this->fetchPad()->mHeldButtonFlags;
    u32 aHeld = (v >> PAD_INPUT_CLASSIC_A) & 1;
    if (aHeld && (v & PAD_INPUT_FLAG_CLASSIC_B)) return 0;
    return (v & PAD_INPUT_FLAG_CLASSIC_ZL) && aHeld;
}

u32 cf::ICamControlClassic::isZoomOutHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    u32 v = st->mHeldButtonFlags;
    if ((v & PAD_INPUT_FLAG_CLASSIC_A) && (v & PAD_INPUT_FLAG_CLASSIC_B)) return 0;
    return (v & PAD_INPUT_FLAG_CLASSIC_ZL) && (v & PAD_INPUT_FLAG_CLASSIC_B);
}

u32 cf::ICamControlClassic::isUpHeld(CfCam* cam) {
    return (this->fetchPad()->mHeldButtonFlags >> PAD_INPUT_RSTICK_UP) & 1;
}

u32 cf::ICamControlClassic::isDownHeld(CfCam* cam) {
    return (this->fetchPad()->mHeldButtonFlags >> PAD_INPUT_RSTICK_DOWN) & 1;
}

u32 cf::ICamControlClassic::isLeftHeld(CfCam* cam) {
    return (this->fetchPad()->mHeldButtonFlags >> PAD_INPUT_RSTICK_LEFT) & 1;
}

u32 cf::ICamControlClassic::isRightHeld(CfCam* cam) {
    return (this->fetchPad()->mHeldButtonFlags >> PAD_INPUT_RSTICK_RIGHT) & 1;
}

u32 cf::ICamControlClassic::isLookHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    int a = 1;
    int b = 1;
    int c = 1;
    u32 v = st->mHeldButtonFlags;
    if ((v & PAD_INPUT_FLAG_RSTICK_UP) == 0 && (v & PAD_INPUT_FLAG_RSTICK_DOWN) == 0) c = 0;
    if (c == 0 && (v & PAD_INPUT_FLAG_RSTICK_LEFT) == 0) b = 0;
    if (b == 0 && (v & PAD_INPUT_FLAG_RSTICK_RIGHT) == 0) a = 0;
    return a;
}

// The buttons for the kind of pad that is in use.
cf::ICamControl* initCamControlInstances() {
    static cf::ICamControlRemote sDefault;
    static cf::ICamControlClassic sClassic;
    static cf::ICamControlGc sGc;
    static cf::ICamControl* sTable[4] = {&sDefault, &sClassic, &sGc, nullptr};

    // Classic controller -> slot 1, GC pad -> slot 2, otherwise default.
    int index = 0;
    int padType = cf::CfGameManager::getCurrentPad()->mPadType;
    if (padType == PAD_TYPE_CLASSIC) {
        index = 1;
    } else if (padType == PAD_TYPE_GC) {
        index = 2;
    }

    return sTable[index];
}

int camPadIsTurnPressed(cf::CfCam* cam) { return initCamControlInstances()->isTurnPressed(cam); }
int camPadIsZoomInHeld(cf::CfCam* cam) { return initCamControlInstances()->isZoomInHeld(cam); }
int camPadIsZoomOutHeld(cf::CfCam* cam) { return initCamControlInstances()->isZoomOutHeld(cam); }
int camPadIsUpHeld(cf::CfCam* cam) { return initCamControlInstances()->isUpHeld(cam); }
int camPadIsDownHeld(cf::CfCam* cam) { return initCamControlInstances()->isDownHeld(cam); }
int camPadIsLeftHeld(cf::CfCam* cam) { return initCamControlInstances()->isLeftHeld(cam); }
int camPadIsRightHeld(cf::CfCam* cam) { return initCamControlInstances()->isRightHeld(cam); }
int camPadIsLookHeld(cf::CfCam* cam) { return initCamControlInstances()->isLookHeld(cam); }

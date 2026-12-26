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

bool cf::ICamControl::isZoomInHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    if (cam->isModeOff() != 0) {
        u32 flags = st->mHeldButtonFlags;
        bool aHeld = (flags & PAD_INPUT_FLAG_CORE_A) != 0;
        if (aHeld && (flags & PAD_INPUT_FLAG_CORE_B) != 0) {
            return false;
        }
        return aHeld;
    }
    return false;
}

bool cf::ICamControl::isZoomOutHeld(CfCam* cam) {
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

bool cf::ICamControl::isShortPress11() {
    CPad* st = this->fetchPad();
    return ((st->mShortPressButtonFlags & PAD_INPUT_FLAG_FS_C) & ~st->mLongHoldButtonFlags) != 0;
}

bool cf::ICamControl::isTurnPressed(CfCam* cam) {
    CPad* st = this->fetchPad();
    if (cam->isModeOff() != 0 && (st->mPressedButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0) {
        return true;
    }
    return false;
}

bool cf::ICamControlRemote::isUpHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_UP) != 0;
}

bool cf::ICamControlRemote::isDownHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_DOWN) != 0;
}

bool cf::ICamControlRemote::isLeftHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_LEFT) != 0;
}

bool cf::ICamControlRemote::isRightHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_RIGHT) != 0;
}

bool cf::ICamControl::isLookHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mLongHoldButtonFlags & PAD_INPUT_FLAG_FS_C) != 0;
}

namespace cf {

bool ICamControlGc::isUpHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_UP) != 0;
}

bool ICamControlGc::isDownHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_DOWN) != 0;
}

bool ICamControlGc::isLeftHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_LEFT) != 0;
}

bool ICamControlGc::isRightHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_RIGHT) != 0;
}

} // namespace cf

CPad* cf::ICamControlClassic::fetchPad() {
    return cf::CfGameManager::getPad(0);
}

bool cf::ICamControlClassic::isShortPress11() {
    return (this->fetchPad()->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZL) != 0;
}

bool cf::ICamControlClassic::isTurnPressed(CfCam* cam) {
    CPad* st = this->fetchPad();
    return (st->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZL) && (st->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_Y);
}

bool cf::ICamControlClassic::isZoomInHeld(CfCam* cam) {
    u32 v = this->fetchPad()->mHeldButtonFlags;
    bool aHeld = (v & PAD_INPUT_FLAG_CLASSIC_A) != 0;
    if (aHeld && (v & PAD_INPUT_FLAG_CLASSIC_B)) return false;
    return (v & PAD_INPUT_FLAG_CLASSIC_ZL) && aHeld;
}

bool cf::ICamControlClassic::isZoomOutHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    u32 v = st->mHeldButtonFlags;
    if ((v & PAD_INPUT_FLAG_CLASSIC_A) && (v & PAD_INPUT_FLAG_CLASSIC_B)) return false;
    return (v & PAD_INPUT_FLAG_CLASSIC_ZL) && (v & PAD_INPUT_FLAG_CLASSIC_B);
}

bool cf::ICamControlClassic::isUpHeld(CfCam* cam) {
    return (this->fetchPad()->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_UP) != 0;
}

bool cf::ICamControlClassic::isDownHeld(CfCam* cam) {
    return (this->fetchPad()->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_DOWN) != 0;
}

bool cf::ICamControlClassic::isLeftHeld(CfCam* cam) {
    return (this->fetchPad()->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_LEFT) != 0;
}

bool cf::ICamControlClassic::isRightHeld(CfCam* cam) {
    return (this->fetchPad()->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_RIGHT) != 0;
}

bool cf::ICamControlClassic::isLookHeld(CfCam* cam) {
    CPad* st = this->fetchPad();
    bool a = true;
    int b = 1;
    int c = 1;
    u32 v = st->mHeldButtonFlags;
    if ((v & PAD_INPUT_FLAG_RSTICK_UP) == 0 && (v & PAD_INPUT_FLAG_RSTICK_DOWN) == 0) c = 0;
    if (c == 0 && (v & PAD_INPUT_FLAG_RSTICK_LEFT) == 0) b = 0;
    if (b == 0 && (v & PAD_INPUT_FLAG_RSTICK_RIGHT) == 0) a = false;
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

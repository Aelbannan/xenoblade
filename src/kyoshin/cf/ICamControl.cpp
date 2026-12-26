// Buttons that control the camera on the Remote, GameCube and Classic pads, and the function that gives out one
// instance for each kind.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/ICamControl.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "monolib/core/CPadManager.hpp"


CPad* cf::ICamControl::fetchPad() {
    return cf::CfGameManager::getCurrentPad();
}

bool cf::ICamControl::isZoomInHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    if (cam->isPadFree()) {
        u32 held = pad->mHeldButtonFlags;
        bool aHeld = (held & PAD_INPUT_FLAG_CORE_A) != 0;
        if (aHeld && (held & PAD_INPUT_FLAG_CORE_B) != 0) {
            return false;
        }
        return aHeld;
    }
    return false;
}

bool cf::ICamControl::isZoomOutHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    if (cam->isPadFree()) {
        u32 held = pad->mHeldButtonFlags;
        if ((held & PAD_INPUT_FLAG_CORE_A) != 0 && (held & PAD_INPUT_FLAG_CORE_B) != 0) {
            return false;
        }
        return (held & PAD_INPUT_FLAG_CORE_B) != 0;
    }
    return false;
}

bool cf::ICamControl::isModifierPressed() {
    CPad* pad = fetchPad();
    return ((pad->mShortPressButtonFlags & PAD_INPUT_FLAG_FS_C) & ~pad->mLongHoldButtonFlags) != 0;
}

bool cf::ICamControl::isTurnPressed(CfCam* cam) {
    CPad* pad = fetchPad();
    if (cam->isPadFree() && (pad->mPressedButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0) {
        return true;
    }
    return false;
}

bool cf::ICamControlRemote::isUpHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_UP) != 0;
}

bool cf::ICamControlRemote::isDownHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_DOWN) != 0;
}

bool cf::ICamControlRemote::isLeftHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_LEFT) != 0;
}

bool cf::ICamControlRemote::isRightHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_RIGHT) != 0;
}

bool cf::ICamControl::isLookHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mLongHoldButtonFlags & PAD_INPUT_FLAG_FS_C) != 0;
}

namespace cf {

bool ICamControlGc::isUpHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_UP) != 0;
}

bool ICamControlGc::isDownHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_DOWN) != 0;
}

bool ICamControlGc::isLeftHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_LEFT) != 0;
}

bool ICamControlGc::isRightHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_RIGHT) != 0;
}

} // namespace cf

CPad* cf::ICamControlClassic::fetchPad() {
    return cf::CfGameManager::getPad(0);
}

bool cf::ICamControlClassic::isModifierPressed() {
    return (fetchPad()->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZL) != 0;
}

bool cf::ICamControlClassic::isTurnPressed(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZL) && (pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_Y);
}

bool cf::ICamControlClassic::isZoomInHeld(CfCam* cam) {
    u32 held = fetchPad()->mHeldButtonFlags;
    bool aHeld = (held & PAD_INPUT_FLAG_CLASSIC_A) != 0;
    if (aHeld && (held & PAD_INPUT_FLAG_CLASSIC_B)) return false;
    return (held & PAD_INPUT_FLAG_CLASSIC_ZL) && aHeld;
}

bool cf::ICamControlClassic::isZoomOutHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    u32 held = pad->mHeldButtonFlags;
    if ((held & PAD_INPUT_FLAG_CLASSIC_A) && (held & PAD_INPUT_FLAG_CLASSIC_B)) return false;
    return (held & PAD_INPUT_FLAG_CLASSIC_ZL) && (held & PAD_INPUT_FLAG_CLASSIC_B);
}

bool cf::ICamControlClassic::isUpHeld(CfCam* cam) {
    return (fetchPad()->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_UP) != 0;
}

bool cf::ICamControlClassic::isDownHeld(CfCam* cam) {
    return (fetchPad()->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_DOWN) != 0;
}

bool cf::ICamControlClassic::isLeftHeld(CfCam* cam) {
    return (fetchPad()->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_LEFT) != 0;
}

bool cf::ICamControlClassic::isRightHeld(CfCam* cam) {
    return (fetchPad()->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_RIGHT) != 0;
}

bool cf::ICamControlClassic::isLookHeld(CfCam* cam) {
    CPad* pad = fetchPad();
    return (pad->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_UP) ||
           (pad->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_DOWN) ||
           (pad->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_LEFT) ||
           (pad->mHeldButtonFlags & PAD_INPUT_FLAG_RSTICK_RIGHT);
}

// The buttons for the kind of pad that is in use.
cf::ICamControl* getCamControl() {
    static cf::ICamControlRemote sDefault;
    static cf::ICamControlClassic sClassic;
    static cf::ICamControlGc sGc;
    static cf::ICamControl* sTable[4] = {&sDefault, &sClassic, &sGc, nullptr};

    int index = 0;
    int padType = cf::CfGameManager::getCurrentPad()->mPadType;
    if (padType == PAD_TYPE_CLASSIC) {
        index = 1;
    } else if (padType == PAD_TYPE_GC) {
        index = 2;
    }

    return sTable[index];
}

bool camPadIsTurnPressed(cf::CfCam* cam) { return getCamControl()->isTurnPressed(cam); }
bool camPadIsZoomInHeld(cf::CfCam* cam) { return getCamControl()->isZoomInHeld(cam); }
bool camPadIsZoomOutHeld(cf::CfCam* cam) { return getCamControl()->isZoomOutHeld(cam); }
bool camPadIsUpHeld(cf::CfCam* cam) { return getCamControl()->isUpHeld(cam); }
bool camPadIsDownHeld(cf::CfCam* cam) { return getCamControl()->isDownHeld(cam); }
bool camPadIsLeftHeld(cf::CfCam* cam) { return getCamControl()->isLeftHeld(cam); }
bool camPadIsRightHeld(cf::CfCam* cam) { return getCamControl()->isRightHeld(cam); }
bool camPadIsLookHeld(cf::CfCam* cam) { return getCamControl()->isLookHeld(cam); }

#pragma once

// Buttons that control the camera, one class for each kind of pad: Remote and Classic derive from ICamControl, Gc from
// Remote. name-guess: the functions, after what CfCamFollow does with them.

#include <types.h>

struct CPad;

namespace cf {

class CfCam;

class __declspec(novtable) ICamControl {
public:
    virtual CPad* fetchPad();
    virtual bool isModifierPressed(); // never called: C let go at once, or ZL pressed
    virtual bool isTurnPressed(CfCam* cam);
    virtual bool isZoomInHeld(CfCam* cam);
    virtual bool isZoomOutHeld(CfCam* cam);
    virtual bool isUpHeld(CfCam* cam) = 0;
    virtual bool isDownHeld(CfCam* cam) = 0;
    virtual bool isLeftHeld(CfCam* cam) = 0;
    virtual bool isRightHeld(CfCam* cam) = 0;
    virtual bool isLookHeld(CfCam* cam);
};

class ICamControlRemote : public ICamControl {
public:
    virtual bool isUpHeld(CfCam* cam);
    virtual bool isDownHeld(CfCam* cam);
    virtual bool isLeftHeld(CfCam* cam);
    virtual bool isRightHeld(CfCam* cam);
};

class ICamControlGc : public ICamControlRemote {
public:
    virtual bool isUpHeld(CfCam* cam);
    virtual bool isDownHeld(CfCam* cam);
    virtual bool isLeftHeld(CfCam* cam);
    virtual bool isRightHeld(CfCam* cam);
};

class ICamControlClassic : public ICamControl {
public:
    virtual CPad* fetchPad();
    virtual bool isModifierPressed();
    virtual bool isTurnPressed(CfCam* cam);
    virtual bool isZoomInHeld(CfCam* cam);
    virtual bool isZoomOutHeld(CfCam* cam);
    virtual bool isUpHeld(CfCam* cam);
    virtual bool isDownHeld(CfCam* cam);
    virtual bool isLeftHeld(CfCam* cam);
    virtual bool isRightHeld(CfCam* cam);
    virtual bool isLookHeld(CfCam* cam);
};

} // namespace cf

// The camera buttons of the kind of pad that is in use.
cf::ICamControl* getCamControl();
bool camPadIsTurnPressed(cf::CfCam* cam);
bool camPadIsZoomInHeld(cf::CfCam* cam);
bool camPadIsZoomOutHeld(cf::CfCam* cam);
bool camPadIsUpHeld(cf::CfCam* cam);
bool camPadIsDownHeld(cf::CfCam* cam);
bool camPadIsLeftHeld(cf::CfCam* cam);
bool camPadIsRightHeld(cf::CfCam* cam);
bool camPadIsLookHeld(cf::CfCam* cam);

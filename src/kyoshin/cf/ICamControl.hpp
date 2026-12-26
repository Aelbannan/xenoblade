#pragma once

// Buttons that control the camera, one class for each kind of pad: Remote and Classic derive from ICamControl, Gc from
// Remote. name-guess: the functions, after what CfCamFollow does with them.

#include <types.h>

struct CPad;

namespace cf {

class CfCam;

class __declspec(novtable) ICamControl {
public:
    virtual CPad* fetchPad(); // vtable +0x08 - pad-status provider
    virtual bool isShortPress11(); // vtable +0x0C, never called
    virtual bool isTurnPressed(CfCam* cam); // vtable +0x10
    virtual bool isZoomInHeld(CfCam* cam); // vtable +0x14
    virtual bool isZoomOutHeld(CfCam* cam); // vtable +0x18
    virtual bool isUpHeld(CfCam* cam) = 0; // vtable +0x1C - per-leaf
    virtual bool isDownHeld(CfCam* cam) = 0; // vtable +0x20 - per-leaf
    virtual bool isLeftHeld(CfCam* cam) = 0; // vtable +0x24 - per-leaf
    virtual bool isRightHeld(CfCam* cam) = 0; // vtable +0x28 - per-leaf
    virtual bool isLookHeld(CfCam* cam); // vtable +0x2C
};

class ICamControlRemote : public ICamControl {
public:
    virtual bool isUpHeld(CfCam* cam); // vtable +0x1C override
    virtual bool isDownHeld(CfCam* cam); // vtable +0x20 override
    virtual bool isLeftHeld(CfCam* cam); // vtable +0x24 override
    virtual bool isRightHeld(CfCam* cam); // vtable +0x28 override
};

class ICamControlGc : public ICamControlRemote {
public:
    virtual bool isUpHeld(CfCam* cam); // vtable +0x1C override
    virtual bool isDownHeld(CfCam* cam); // vtable +0x20 override
    virtual bool isLeftHeld(CfCam* cam); // vtable +0x24 override
    virtual bool isRightHeld(CfCam* cam); // vtable +0x28 override
};

class ICamControlClassic : public ICamControl {
public:
    virtual CPad* fetchPad(); // vtable +0x08 override
    virtual bool isShortPress11(); // vtable +0x0C override
    virtual bool isTurnPressed(CfCam* cam); // +0x10
    virtual bool isZoomInHeld(CfCam* cam); // +0x14
    virtual bool isZoomOutHeld(CfCam* cam); // +0x18
    virtual bool isUpHeld(CfCam* cam); // vtable +0x1C override
    virtual bool isDownHeld(CfCam* cam); // vtable +0x20 override
    virtual bool isLeftHeld(CfCam* cam); // vtable +0x24 override
    virtual bool isRightHeld(CfCam* cam); // vtable +0x28 override
    virtual bool isLookHeld(CfCam* cam); // vtable +0x2C override
};

} // namespace cf

// Pad-type dispatcher (kyoshin/cf/ICamControl.cpp): the active controller's
// camera-control instance, and helpers forwarding the querying camera
// (the querying camera) through its virtual slots.
cf::ICamControl* initCamControlInstances();
int camPadIsTurnPressed(cf::CfCam* cam);
int camPadIsZoomInHeld(cf::CfCam* cam);
int camPadIsZoomOutHeld(cf::CfCam* cam);
int camPadIsUpHeld(cf::CfCam* cam);
int camPadIsDownHeld(cf::CfCam* cam);
int camPadIsLeftHeld(cf::CfCam* cam);
int camPadIsRightHeld(cf::CfCam* cam);
int camPadIsLookHeld(cf::CfCam* cam);

#pragma once

// Buttons that control the camera, one class for each kind of pad. ICamControl has ten virtuals and no vtable of its
// own (novtable). Remote and Classic derive from it, Gc from Remote: that is what the base lists in their RTTI say. The
// functions are named after the buttons of the Remote, which is the default pad.

#include <types.h>

struct CPad;

namespace cf {

class CfCam;

class __declspec(novtable) ICamControl {
public:
    virtual CPad* fetchPad(); // vtable +0x08 - pad-status provider
    virtual u32 isShortPress11(); // vtable +0x0C
    virtual u32 isPressed12(CfCam* cam); // vtable +0x10
    virtual u32 isPadBit4(CfCam* cam); // vtable +0x14
    virtual u32 isPadBit5(CfCam* cam); // vtable +0x18
    virtual u32 isHeld2(CfCam* cam) = 0; // vtable +0x1C - per-leaf
    virtual u32 isHeld3(CfCam* cam) = 0; // vtable +0x20 - per-leaf
    virtual u32 isHeld0(CfCam* cam) = 0; // vtable +0x24 - per-leaf
    virtual u32 isHeld1(CfCam* cam) = 0; // vtable +0x28 - per-leaf
    virtual u32 isLongHold11(CfCam* cam); // vtable +0x2C
};

class ICamControlRemote : public ICamControl {
public:
    virtual u32 isHeld2(CfCam* cam); // vtable +0x1C override
    virtual u32 isHeld3(CfCam* cam); // vtable +0x20 override
    virtual u32 isHeld0(CfCam* cam); // vtable +0x24 override
    virtual u32 isHeld1(CfCam* cam); // vtable +0x28 override
};

class ICamControlGc : public ICamControlRemote {
public:
    virtual u32 isHeld2(CfCam* cam); // vtable +0x1C override
    virtual u32 isHeld3(CfCam* cam); // vtable +0x20 override
    virtual u32 isHeld0(CfCam* cam); // vtable +0x24 override
    virtual u32 isHeld1(CfCam* cam); // vtable +0x28 override
};

class ICamControlClassic : public ICamControl {
public:
    virtual CPad* fetchPad(); // vtable +0x08 override
    virtual u32 isShortPress11(); // vtable +0x0C override
    virtual u32 isPressed12(CfCam* cam); // +0x10
    virtual u32 isPadBit4(CfCam* cam); // +0x14
    virtual u32 isPadBit5(CfCam* cam); // +0x18
    virtual u32 isHeld2(CfCam* cam); // vtable +0x1C override
    virtual u32 isHeld3(CfCam* cam); // vtable +0x20 override
    virtual u32 isHeld0(CfCam* cam); // vtable +0x24 override
    virtual u32 isHeld1(CfCam* cam); // vtable +0x28 override
    virtual u32 isLongHold11(CfCam* cam); // vtable +0x2C override
};

} // namespace cf

// Pad-type dispatcher (kyoshin/cf/ICamControl.cpp): the active controller's
// camera-control instance, and helpers forwarding the querying camera
// (the querying camera) through its virtual slots.
cf::ICamControl* initCamControlInstances();
int camPadPress12(cf::CfCam* cam);
int camPadBit4Reg(cf::CfCam* cam);
int camPadBit5Reg(cf::CfCam* cam);
int camPadIsHeld2(cf::CfCam* cam);
int camPadIsHeld3(cf::CfCam* cam);
int camPadIsHeld0(cf::CfCam* cam);
int camPadIsHeld1(cf::CfCam* cam);
int camPadLngHld11(cf::CfCam* cam);

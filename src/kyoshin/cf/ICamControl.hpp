#pragma once

/**
 * Real class tree for the camera-control pad interfaces.
 *
 * Retail vtable dump (US .data, from build/us/asm/kyoshin/cf/ICamControlRemote.s;
 * RTTI typestrs in .rodata 0x8050EBF0..0x8050EC48):
 *
 *   lbl_eu_80537F58, size 0x30 (RTTI lbl_eu_80662A00 "cf::ICamControlRemote",
 *     parent lbl_eu_80537F88 -> lbl_eu_80662A08 "cf::ICamControl"):
 *     +0x08 fetchPad  +0x0C isShortPress11  +0x10 isPressed12
 *     +0x14 isPadBit4  +0x18 isPadBit5  +0x1C isHeld2
 *     +0x20 isHeld3  +0x24 isHeld0  +0x28 isHeld1
 *     +0x2C isLongHold11
 *   lbl_eu_80537F10, size 0x30 (RTTI lbl_eu_806629F8 "cf::ICamControlGc",
 *     parent lbl_eu_80537F40 -> "cf::ICamControl"):
 *     +0x08 fetchPad  +0x0C isShortPress11  +0x10 isPressed12
 *     +0x14 isPadBit4  +0x18 isPadBit5  +0x1C CamGc_HeldBit19_DD8
 *     +0x20 CamGc_HeldBit20_E0C  +0x24 CamGc_HeldBit17_E40  +0x28 CamGc_HeldBit18_E74
 *     +0x2C isLongHold11
 *   lbl_eu_80537ED0, size 0x30 (RTTI lbl_eu_806629F0 "cf::ICamControlClassic",
 *     parent lbl_eu_80537F00 -> "cf::ICamControl"):
 *     +0x08 camClassicGetMainPad  +0x0C camClassicPressedBit4  +0x10 camClassicHeldPressedCombo
 *     +0x14 camClassicTriStateA  +0x18 camClassicTriStateB  +0x1C camClassicHeldBit12
 *     +0x20 camClassicHeldBit11  +0x24 camClassicHeldBit14  +0x28 camClassicHeldBit13
 *     +0x2C camClassicChainedOrBits
 *
 * Every table is RTTI + 0 + ten virtuals, and every leaf RTTI names
 * cf::ICamControl as its direct parent, so the tree is a flat 10-slot base
 * with three direct leaves. Slots 0-4 and 9 share bodies between Remote and
 * Gc, so they are the base implementations (defined once, in
 * ICamControlRemote.cpp); slots 5-8 differ per leaf, so they are pure on the
 * base and overridden in each leaf TU. The per-slot name below is the Remote
 * table's word (Remote is the default pad, index 0 in initCamControlInstances);
 * Gc/Classic bodies keep their logic under that name as true overrides.
 *
 * Retail base lists: Remote and Classic derive from cf::ICamControl, Gc from
 * cf::ICamControlRemote (its list names both). The abstract base has no
 * retail vtable (novtable); the leaves' vtables are emitted by
 * kyoshin/cf/ICamControl.cpp, whose dispatcher owns the three instances as
 * function-local statics.
 */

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
    virtual u32 isHeld2(CfCam* cam); // vtable +0x1C override (retail DD8 body)
    virtual u32 isHeld3(CfCam* cam); // vtable +0x20 override (retail E0C body)
    virtual u32 isHeld0(CfCam* cam); // vtable +0x24 override (retail E40 body)
    virtual u32 isHeld1(CfCam* cam); // vtable +0x28 override (retail E74 body)
};

class ICamControlClassic : public ICamControl {
public:
    virtual CPad* fetchPad(); // vtable +0x08 override (retail EA8 body)
    virtual u32 isShortPress11(); // vtable +0x0C override (retail EB0 body)
    virtual u32 isPressed12(CfCam* cam); // +0x10 (retail EE4 body)
    virtual u32 isPadBit4(CfCam* cam); // +0x14 (retail F34 body)
    virtual u32 isPadBit5(CfCam* cam); // +0x18 (retail F94 body)
    virtual u32 isHeld2(CfCam* cam); // vtable +0x1C override (retail FF4 body)
    virtual u32 isHeld3(CfCam* cam); // vtable +0x20 override (retail 5028 body)
    virtual u32 isHeld0(CfCam* cam); // vtable +0x24 override (retail 505C body)
    virtual u32 isHeld1(CfCam* cam); // vtable +0x28 override (retail 5090 body)
    virtual u32 isLongHold11(CfCam* cam); // vtable +0x2C override (retail 50C4 body)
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

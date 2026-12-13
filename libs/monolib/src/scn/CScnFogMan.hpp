#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"

struct CScnEnvLgtCtrlResList;  // env-controller list owner (CScnEnvLgtCtrl.hpp)

// Scene-view object behind CScnFogMan+0x04: getScnRootSlot10 resolves the owning
// nw4r::g3d::ScnRoot from it, and +0x7C holds the fog-controller pointer
// consumed by fog mode 2.
struct SFogRootView {
    u8 pad_0x00[0x7c];
    CScnEnvLgtCtrlResList* field_0x7c;
};

class CScnFogMan {
public:
    CScnFogMan(u32 param);
    virtual ~CScnFogMan();
    // Retail vtable word 3 (+0x0C) is null: a pure virtual that nothing calls
    // (CScn::Term deletes through the dtor slot). Name and signature are guesses.
    virtual void release(int flag) = 0;

    union {                           // 0x4 scene-view object
        u32 field_0x04;               // raw view (ctor param)
        SFogRootView* rootView;       // typed view
    };
    s32 value08;      // 0x8  (fog mode)
    ml::CCol4 mColor; // 0xc  current fog colour (FogManCopyFogWords)
    f32 field_0x1c;   // 0x1c
    f32 field_0x20;   // 0x20
    u32 field_0x24;   // 0x24
    u8 field_0x28;    // 0x28
    u32 field_0x2c;   // 0x2c
    f32 field_0x30;   // 0x30
    f32 field_0x34;   // 0x34
    f32 field_0x38;   // 0x38
    f32 field_0x3c;   // 0x3c
    f32 field_0x40;   // 0x40
    f32 field_0x44;   // 0x44
    f32 field_0x48;   // 0x48
    f32 field_0x4c;   // 0x4c
    u32 field_0x50;   // 0x50
    f32 field_0x54;   // 0x54
    f32 field_0x58;   // 0x58
    f32 field_0x5c;   // 0x5c
    f32 field_0x60;   // 0x60
    ml::CCol4 mBaseColor; // 0x64 fog colour from the scene fog (FogManCopyFogParams)
    bool ApplyFog();
};

// Cross-TU import (definition in CScnEnvLgtCtrl.cpp): set +0x00 bit 0x20 /
// clear bit 0x10 on the env-controller list owner, then walk its
// light-object ring applying the fog-manager state. Retail keeps the bare
// C-linkage name.
extern "C" void scnLgtApplyFogByte(CScnEnvLgtCtrlResList* self);

// Push a scene fog's type, colour and near/far parameters (CScnItemModelNw4r).
extern "C" void FogManCopyFogParams(CScnFogMan* fogMan, u32 value, const ml::CCol4* color,
                                    f32 p0, f32 p1, f32 p2, f32 p3);

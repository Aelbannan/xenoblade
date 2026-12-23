#pragma once

#include <types.h>
#include "monolib/math/CCol4.hpp"

struct CScnEnvLgtCtrlResList;  // env-controller list owner (CScnEnvLgtCtrl.hpp)

class CScn;

class CScnFogMan {
public:
    CScnFogMan(CScn* scene);
    // The only virtual: retail __vt__10CScnFogMan is RTTI, offset, dtor; its
    // 4th word is padding before the 16-aligned sScnFogManFileName string.
    virtual ~CScnFogMan();

    CScn* mScene;     // 0x4  owning scene (fog root + env-light controller)
    s32 value08;      // 0x8  (fog mode)
    ml::CCol4 mColor; // 0xc  current fog colour (FogManCopyFogWords)
    f32 field_0x1c;   // 0x1c
    f32 field_0x20;   // 0x20
    u32 mActiveFog;   // 0x24 env fog selection (CScnEnvLgtCtrl); trails fade on change
    u8 field_0x28;    // 0x28
    u32 field_0x2c;   // 0x2c
    f32 field_0x30;   // 0x30
    f32 field_0x34;   // 0x34
    f32 field_0x38;   // 0x38
    f32 field_0x3c;   // 0x3c
    ml::CCol4 mMode1Color; // 0x40
    u32 field_0x50;   // 0x50
    f32 field_0x54;   // 0x54
    f32 field_0x58;   // 0x58
    f32 field_0x5c;   // 0x5c
    f32 field_0x60;   // 0x60
    ml::CCol4 mBaseColor; // 0x64 fog colour from the scene fog (FogManCopyFogParams)
    const ml::CCol4& getBaseColor() const { return mBaseColor; }
    f32 getNear() const { return field_0x54; }
    f32 getFar() const { return field_0x58; }
    bool ApplyFog();
    void setValue08(u32 val);
};

// Cross-TU import (definition in CScnEnvLgtCtrl.cpp): set +0x00 bit 0x20 /
// clear bit 0x10 on the env-controller list owner, then walk its
// light-object ring applying the fog-manager state. Retail keeps the bare
// C-linkage name.

// Push a scene fog's type, colour and near/far parameters (CScnItemModelNw4r).
extern "C" void FogManCopyFogParams(CScnFogMan* fogMan, GXFogType type, const ml::CCol4& color,
                                    f32 p0, f32 p1, f32 p2, f32 p3);

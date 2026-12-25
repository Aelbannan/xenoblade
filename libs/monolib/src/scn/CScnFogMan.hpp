#pragma once

#include <types.h>
#include <revolution/GX.h>
#include "monolib/math/CCol4.hpp"

class CScn;

// The fog of a scene: slot 0 of the scene root.
class CScnFogMan {
public:
    // name-guess
    enum Mode {
        MODE_SCENE = 0, // mColor from mStart to mEnd, set by the game
        MODE_FIXED = 1,
        MODE_LIGHT = 2, // from the light files (CScnEnvLgtCtrlResList)
        MODE_NONE = 3,
        MODE_KEEP = 4   // leaves the scene root alone
    };

    CScnFogMan(CScn* scene);
    virtual ~CScnFogMan();

    const ml::CCol4& getBaseColor() const { return mBaseColor; }
    f32 getBaseStart() const { return mBaseStart; }
    f32 getBaseEnd() const { return mBaseEnd; }

    void setMode(u32 mode);
    // Gives the fog to the scene root. Returns false for MODE_KEEP.
    bool apply();
    // Fog of the scene file; the scene starts with it.
    void setBaseFog(GXFogType type, const ml::CCol4& color, f32 start, f32 end, f32 nearZ, f32 farZ);
    void setColor(const ml::CCol4* color);
    void setRange(f32 start, f32 end);

    CScn* mScene;          // 0x4
    s32 mMode;             // 0x8
    ml::CCol4 mColor;      // 0xc
    f32 mEnd;              // 0x1c
    f32 mStart;            // 0x20
    u32 mActiveFog;        // 0x24 fog slot for models without one of their own; effect trails fade when it changes
    u8 mMonochrome;        // 0x28
    u32 mFixedType;        // 0x2c fog of MODE_FIXED
    f32 mFixedStart;       // 0x30
    f32 mFixedEnd;         // 0x34
    f32 mFixedNear;        // 0x38
    f32 mFixedFar;         // 0x3c
    ml::CCol4 mFixedColor; // 0x40
    u32 mBaseType;         // 0x50 fog of the scene file
    f32 mBaseStart;        // 0x54
    f32 mBaseEnd;          // 0x58
    f32 mBaseNear;         // 0x5c
    f32 mBaseFar;          // 0x60
    ml::CCol4 mBaseColor;  // 0x64
};

bool applyFog(CScnFogMan* fogMan);

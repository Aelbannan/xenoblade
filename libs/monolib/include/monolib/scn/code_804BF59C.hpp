#pragma once

#include <types.h>
#include "monolib/scn/CLight.hpp"
#include <nw4r/g3d/g3d_light.h>

// Light environment data container class.
//
// This class manages the lighting state for the scene environment, containing:
//   - 8 CLight objects at offset 0x000 (0x40 bytes each = 0x200 total)
//   - 8 nw4r::g3d::LightObj objects at offset 0x200 (0x44 bytes each = 0x220 total)
//   - 0x420-0x428: vec3 (directional color base, defaults to 0)
//   - 0x42C-0x434: vec3 (directional color mul, defaults to 1)
//   - 0x438-0x440: vec3 (ambient base color)
//   - 0x444-0x44C: vec3 (ambient multiplier)
//   - 0x450-0x458: vec3 (computed ambient output)
//   - 0x45C-0x464: vec3 (directional base color)
//   - 0x468: float (lerp factor t)
//   - 0x46C: float (lerp speed)
//   - 0x470-0x478: vec3 (directional output color, defaults to 1)
//   - 0x47C: float (directional output alpha, defaults to 1)
//   - 0x480: s32 mActiveLightCount
//   - 0x484: u32 mFlags (bitfield)
//
// Total class size: 0x488 bytes.
//
// Used as a base or member by CScnEnvLgtCtrl and CVirtualLightObj.
class CScnEnvLgtData {
public:
    CScnEnvLgtData();
    ~CScnEnvLgtData();

    // 8 CLight objects (0x40 bytes each).
    CLight mLights[8];
    // 8 nw4r::g3d::LightObj objects (0x44 bytes each).
    nw4r::g3d::LightObj mLightObjs[8];
    // Directional color base (vec3 at 0x420, defaults to 0).
    ml::CVec3 mDirColorBase2; // 0x420
    // Directional color multiplier (vec3 at 0x42C, defaults to 1).
    ml::CVec3 mDirColorMul; // 0x42C
    // Ambient color base (vec3 at 0x438).
    f32 mAmbColorBase[3]; // 0x438
    // Ambient multiplier (vec3 at 0x444).
    ml::CVec3 mAmbMul; // 0x444
    // Computed ambient color (vec3 at 0x450).
    ml::CVec3 mAmbColor; // 0x450
    // Directional base color (vec3 at 0x45C).
    f32 mDirColorBase[3]; // 0x45C
    // Lerp factor in [0,1] (0x468).
    f32 mLerpT; // 0x468
    // Lerp speed (0x46C).
    f32 mLerpSpeed; // 0x46C
    // Directional output color (vec3 at 0x470, defaults to 1).
    f32 mDirColor[3]; // 0x470
    // Directional output alpha (0x47C, defaults to 1).
    f32 mDirColorA; // 0x47C
    // Number of active lights.
    s32 mActiveLightCount; // 0x480
    // Bitfield of control flags (bit 0x80 = ?, bit 0x100 = ?).
    u32 mFlags; // 0x484

    // Const: retail reloads mFlags for every update after a test, which MWCC
    // does only when the test reads through a const object.
    bool isFlag(u32 flag) const { return (mFlags & flag) != 0; }
    void setFlag(u32 flag, int enable) {
        if (enable) {
            mFlags |= flag;
        } else {
            mFlags &= ~flag;
        }
    }

    CScnEnvLgtData& operator=(const CScnEnvLgtData& rhs);
    void initLights();  // name-guess: inlined into the constructor
    void ClearLights();
    void onUpdate();  // name-guess: post light-update hook (empty in retail)
    void applyLightRig();
    void applyFalloff();
    void updateShape(const ml::CVec3* pos, int mode, int reset, f32 height);
    void updateColor();
    void enableFlag80(int enable);
    void enableFlag100(int enable);
};

// CScnEnvLgtData() constructs the 8 CLight and 8 LightObj sub-objects,
// sets the float defaults, disables every LightObj and wires each CLight to
// its LightObj. ~CScnEnvLgtData() destroys the two arrays. Both are defined
// in code_804BF59C.cpp; CScnItemModel embeds one at +0x31C.

// ---------------------------------------------------------------------------
// No-op constructor for trivial sub-object initialization via __construct_array.
// Used by sinit_804BF540 to construct an array of 32 objects (0x24 bytes each)
// at sColiHitList. Since BSS zero-init suffices, the constructor body is empty.
// ---------------------------------------------------------------------------
extern "C" void ScnEnvLgt_noopF59C(void);

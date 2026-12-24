#pragma once

#include <types.h>
#include <nw4r/g3d/g3d_fog.h>

// Trail light attachment (CETrailLight.cpp): owns one CLight slot of the
// parent resource's CScnVirtualLight pool for the lifetime of a trail effect.
struct CResHolder;
class CLight;
class CScn;

struct CETrailLightParam {
    f32 m_r;         // 0x0
    f32 m_g;         // 0x4
    f32 m_b;         // 0x8
    f32 m_intensity; // 0xC
};

struct CETrailLight {
    CResHolder* m_parent; // 0x0
    CLight* m_light;      // 0x4
    ~CETrailLight();
    void Drive(void* arg, s32 mode, const CETrailLightParam* p, f32 refDist, f32 refBright);
    CETrailLight* Init(CResHolder* parent);
};

// Scene fog fade state (CETrailLight.cpp): Trail_SnapFog / Trail_RestoreFog
// write it, resolveEffectFog / pushEffectFog (code_804D854C.cpp) read it.
extern nw4r::g3d::FogData sTrailFogBackup; // fog at the start of a fade
extern nw4r::g3d::FogData sTrailFogCur;    // fog pushed to GX
extern s32 sTrailFogIndex;                 // scene fog index being tracked (-1: none)
extern CScn* sActiveSceneRoot;             // scene whose fog is being tracked
extern s32 sFogFadeFrames;                 // frames left in the fade
extern GXColor sFogOverrideColor ALIGN(4); // color used when one side's fog is off; word-aligned like the GXColors in code_804CC2B8.cpp
extern bool sSceneIsActiveRoot;            // fog follows the active scene root

// Copy a scene fog's type, ranges and color (the adjustment table is left alone).
inline void copyFogParams(nw4r::g3d::FogData& dst, nw4r::g3d::Fog fog) {
    const nw4r::g3d::FogData& src = fog.ref();
    dst.type = src.type;
    dst.startz = src.startz;
    dst.endz = src.endz;
    dst.nearz = src.nearz;
    dst.farz = src.farz;
    dst.color = src.color;
}

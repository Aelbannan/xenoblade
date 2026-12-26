#pragma once

#include <types.h>
#include <nw4r/g3d/g3d_fog.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"

// Trail light attachment (CETrailLight.cpp): owns one CLight slot of the
// scene's CScnVirtualLight pool for the lifetime of a trail effect.
class CLight;
class CScn;

struct CETrailLight {
    CScn* m_scene;        // 0x0
    CLight* m_light;      // 0x4
    CETrailLight(CScn* scene);
    ~CETrailLight();
    void Drive(const ml::CVec3* pos, s32 distAttnFn, const ml::CCol4* color, f32 refDist, f32 refBright);
};

// State of the effect fog (names are guesses): startEffectFog / updateEffectFog (CETrailLight.cpp)
// write it, resolveEffectFog / pushEffectFog (EffectFog.cpp) read it.
extern nw4r::g3d::FogData sFogFadeStart; // fog at the start of a fade
extern nw4r::g3d::FogData sEffectFog;    // fog pushed to GX
extern s32 sEffectFogIndex;                 // scene fog index being tracked (-1: none)
extern CScn* sEffectFogScene;             // scene whose fog is being tracked
extern s32 sFogFadeFrames;                 // frames left in the fade
extern GXColor sFogOverrideColor ALIGN(4); // color used when one side's fog is off; word-aligned like the GXColors in EffectNode.cpp
extern bool sDrawsFogScene;            // the frame draws sEffectFogScene; other scenes have no fog

// Starts to follow the fog of a new scene.
void startEffectFog(CScn* scene);
// Per frame: counts a fade down and starts one when the scene changes its fog.
void updateEffectFog();
// Works out the fog of this frame, sEffectFog (EffectFog.cpp).
void resolveEffectFog();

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

// Effect fog: the scene fog tracked for effects, its fade, and pushing it to GX.

#include <harness_catalog.h>
#include <revolution/gx.h>
#include <monolib/math.hpp>
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnMem.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/effect/code_804CC2B8.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"

// Blend two colors.
static inline ml::CCol4 lerpColor(const ml::CCol4& a, const ml::CCol4& b, f32 t) {
    f32 s = 1.0f - t;
    ml::CCol4 out;
    out.r = a.r * s + b.r * t;
    out.g = a.g * s + b.g * t;
    out.b = a.b * s + b.b * t;
    out.a = a.a * s + b.a * t;
    return out;
}

static inline ml::CCol4 toCCol4(const GXColor& c) {
    ml::CCol4 out;
    out.r = c.r / 255.0f;
    out.g = c.g / 255.0f;
    out.b = c.b / 255.0f;
    out.a = c.a / 255.0f;
    return out;
}

static inline GXColor toGXColor(const ml::CCol4& c) {
    GXColor color;
    color.r = (u8)(255.0f * c.r);
    color.g = (u8)(255.0f * c.g);
    color.b = (u8)(255.0f * c.b);
    color.a = (u8)(255.0f * c.a);
    return color;
}

// Blend the ranges and color of two fogs; the type switches halfway.
static inline void lerpFog(nw4r::g3d::FogData& dst, const nw4r::g3d::FogData& from, const nw4r::g3d::FogData& to, f32 t) {
    ml::CCol4 fromColor = toCCol4(from.color);
    ml::CCol4 toColor = toCCol4(to.color);

    dst.type = t < 0.5f ? from.type : to.type;
    dst.startz = from.startz + t * (to.startz - from.startz);
    dst.endz = from.endz + t * (to.endz - from.endz);
    dst.nearz = from.nearz + t * (to.nearz - from.nearz);
    dst.farz = from.farz + t * (to.farz - from.farz);

    ml::CCol4 color;
    color = lerpColor(fromColor, toColor, t);
    color.a = 1.0f;
    dst.color = toGXColor(color);
}

// Blend from fog a to fog b. A side whose fog is off borrows the other side's ranges
// and the override color.
static inline void blendFog(nw4r::g3d::FogData& dst, const nw4r::g3d::FogData& a, const nw4r::g3d::FogData& b, f32 t) {
    nw4r::g3d::FogData from = a;
    nw4r::g3d::FogData to = b;

    if (to.type == GX_FOG_NONE) {
        to = a;
        to.color = sFogOverrideColor;
    }
    if (from.type == GX_FOG_NONE) {
        from = b;
        from.color = sFogOverrideColor;
    }

    lerpFog(dst, from, to, t);
}

// resolveEffectFog: resolve the active fog into sTrailFogCur. While a fade is
// running (sFogFadeFrames > 0) the saved fog (sTrailFogBackup) is blended
// toward the scene fog by the remaining-frame ratio.
void resolveEffectFog() {
    if (sFogFadeFrames <= 0) {
        s32 idx = sTrailFogIndex;
        copyFogParams(sTrailFogCur, getScnG3dRoot(sActiveSceneRoot)->GetFog(idx));
        return;
    }

    nw4r::g3d::FogData sceneFog;
    s32 idx = sTrailFogIndex;
    copyFogParams(sceneFog, getScnG3dRoot(sActiveSceneRoot)->GetFog(idx));

    blendFog(sTrailFogCur, sTrailFogBackup, sceneFog, 1.0f - sFogFadeFrames / 30.0f);
}

// pushEffectFog: push the tracked fog to GX, or turn fog off.
void pushEffectFog(int enable) {
    if (sSceneIsActiveRoot && enable) {
        GXSetFog(sTrailFogCur.type, sTrailFogCur.color, sTrailFogCur.startz, sTrailFogCur.endz,
                 sTrailFogCur.nearz, sTrailFogCur.farz);
    } else {
        GXColor black = {0, 0, 0, 0};
        GXSetFog(GX_FOG_NONE, black, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

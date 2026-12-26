// drawViewStreaks: the view, stretched outwards from a point.
#include <types.h>
#include "monolib/core/CEffectPool.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <math.h>
#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/EffectDrawCtx.hpp"
#include "monolib/effect/CERand.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/core/TexMtxSrc.hpp"
#include "monolib/core/CLytBind.hpp"
#include "libs/monolib/src/scn/IEffectAct.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceGX.hpp"

namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }

// First point of the fan, which also closes it: screen position, then texture coordinates.
f32 sFanStartX; // name-guess
f32 sFanStartY; // name-guess
f32 sFanStartU; // name-guess
f32 sFanStartV; // name-guess

void drawViewStreaksFan(s32 texMap, f32 reach, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 density, IRandomizer* randomizer, s32 texMap2, TexMtxSrc* mtxSrc); // name-guess
void addViewStreaksEdge(CScn* scene, f32 reach, const ml::CVec3* from, const ml::CVec3* to,
                     const ml::CVec3* center, s32 count, const u8* color,
                     IRandomizer* randomizer, s32 textured, bool saveFirst); // name-guess

void drawViewStreaks(CScn* scene, f32 reach, const ml::CVec3* pos, const ml::CCol4* color, s32 density,
                     s32 halfRes, TexMtxSrc* mtxSrc, IRandomizer* randomizer) {
    if (color->a <= 0.0f) return;
    if (reach <= 0.0f) return;
    if (randomizer == nullptr) randomizer = &ceRandomizer;

    snapTexCursor(scene);
    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, scene, halfRes) != 0) {
        if (mtxSrc == nullptr || mtxSrc->mTex == nullptr || mtxSrc->mIndex < 0) {
            blitEffectViewRect(&draw, GX_TEXMAP0, nullptr);
            drawViewStreaksFan(0, reach, &draw, pos, color, density, randomizer, -1, nullptr);
        } else {
            blitEffectViewRect(&draw, GX_TEXMAP0, nullptr);
            mtxSrc->loadTexture(GX_TEXMAP1);
            drawViewStreaksFan(0, reach, &draw, pos, color, density, randomizer, 1, mtxSrc);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(scene);
}

static inline f32 angleTo(const ml::CVec3& from, const ml::CVec3& to) {
    f32 x = to.x - from.x;
    f32 y = to.y - from.y;
    return atan2(y, x);
}

// Number of points between two angles, out of density for a whole turn. The shorter
// way round counts.
static inline s16 countPoints(f32 from, f32 to, s32 density) {
    while (to <= from - 3.14f) to += 6.28f;
    while (from + 3.14f < to) to -= 6.28f;
    s16 count = (s16)((f32)density * ml::math::abs(to - from) / 6.24f);
    if (count <= 0) count = 1;
    return count;
}

static inline void putTexCoord(const f32& u, const f32& v) {
    GXTexCoord2f32(u, v);
}

static inline void putVertex(const f32& x, const f32& y, const f32& u, const f32& v, u8 r, u8 g, u8 b, u8 a) {
    GXPosition3f32(x, y, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(u, v);
}

// Draws draw's texture as a fan around pos, tinted by color. The rim follows the
// edges of the screen, about density points in all, each pushed outwards by up to
// reach. With texMap2 >= 0 every vertex carries a second texture coordinate,
// transformed by mtxSrc.
void drawViewStreaksFan(s32 texMap, f32 reach, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 density, IRandomizer* randomizer, s32 texMap2, TexMtxSrc* mtxSrc) {
    f32 width = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    f32 height = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    GXColor col = *color;

    pushProjMtx(1, (f32)CDeviceVI::getRenderModeObj()->fbWidth,
                (f32)CDeviceVI::getRenderModeObj()->efbHeight);

    loadIdentityMtx();
    loadViewTexture(draw, texMap);

    if (!isTexMapSet(texMap2)) {
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        setTexGen1(1, nullptr);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        setVertexFormat1(GX_DIRECT);
    } else {
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        setTexGen2(1, nullptr, mtxSrc);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        setTevStage2(texMap2);

        setVertexFormat2(GX_DIRECT);
    }

    // Corners of the unit square, in strip order.
    static ml::CVec3 corners[4] = {
        ml::CVec3(0.0f, 0.0f, 0.0f),
        ml::CVec3(1.0f, 0.0f, 0.0f),
        ml::CVec3(1.0f, 1.0f, 0.0f),
        ml::CVec3(0.0f, 1.0f, 0.0f),
    };

    // The centre, as texture coordinates.
    bool textured = isTexMapSet(texMap2);
    ml::CVec3 v(pos->x / width, pos->y / height, 0.0f);
    if (v.x < 0.0f) v.x = 0.0f;
    if (1.0f < v.x) v.x = 1.0f;
    if (v.y < 0.0f) v.y = 0.0f;
    if (1.0f < v.y) v.y = 1.0f;

    // Each edge gets points for the angle it spans as seen from the centre.
    f32 angles[4];
    angles[0] = angleTo(v, corners[0]);
    angles[1] = angleTo(v, corners[1]);
    angles[2] = angleTo(v, corners[2]);
    angles[3] = angleTo(v, corners[3]);
    s16 count0 = countPoints(angles[0], angles[1], density);
    s16 count1 = countPoints(angles[1], angles[2], density);
    s16 count2 = countPoints(angles[2], angles[3], density);
    s16 count3 = countPoints(angles[3], angles[0], density);

    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, count0 + count1 + count2 + count3 + 2);

    f32 screenW = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    f32 screenH = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    f32 x = v.x * screenW;
    f32 y = v.y * screenH;
    f32 texV = v.y;
    f32 texU = v.x;
    putVertex(x, y, texU, texV, col.r, col.g, col.b, 0);
    if (textured) {
        putTexCoord(v.x, v.y);
    }

    addViewStreaksEdge(draw->mScene, reach, &corners[0], &corners[1], &v, count0, &col.r, randomizer, textured, true);
    addViewStreaksEdge(draw->mScene, reach, &corners[1], &corners[2], &v, count1, &col.r, randomizer, textured, false);
    addViewStreaksEdge(draw->mScene, reach, &corners[2], &corners[3], &v, count2, &col.r, randomizer, textured, false);
    addViewStreaksEdge(draw->mScene, reach, &corners[3], &corners[0], &v, count3, &col.r, randomizer, textured, false);

    // Close the fan on the first rim point.
    texU = sFanStartU;
    texV = sFanStartV;
    putVertex(sFanStartX, sFanStartY, texU, texV, col.r, col.g, col.b, col.a);
    if (textured) {
        putTexCoord(sFanStartU, sFanStartV);
    }
}

// Walks from `from` to `to` in `count` steps. Each point is pushed away from
// `center`, by a random amount up to `reach`, and becomes a vertex of the fan.
void addViewStreaksEdge(CScn* scene, f32 reach, const ml::CVec3* from, const ml::CVec3* to,
                     const ml::CVec3* center, s32 count, const u8* color,
                     IRandomizer* randomizer, s32 textured, bool saveFirst) {
    f32 scrX = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    f32 scrY = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    ml::CVec3 step = (*to - *from) * (1.0f / (f32)count);
    ml::CVec3 cur = *from;

    for (s16 i = 0; i < count; i++) {
        ml::CVec3 offset;
        offset = cur - *center;
        f32 mag = PSVECMag(offset);
        if (0.5f < mag) {
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, reach * randomizer->randF());
        } else {
            // Near the centre the offset itself, doubled, sets the distance.
            nw4r::math::VEC3Scale(offset, offset, 2.0f * reach * randomizer->randF());
        }

        f32 px = cur.x * scrX + offset.x;
        f32 py = cur.y * scrY + offset.y;
        GXPosition3f32(px, py, 0.0f);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(cur.x, cur.y);
        if (textured != 0) {
            GXTexCoord2f32(cur.x, cur.y);
        }
        if (saveFirst && i == 0) {
            sFanStartX = px;
            sFanStartY = py;
            sFanStartU = cur.x;
            sFanStartV = cur.y;
        }
        cur += step;
    }
}

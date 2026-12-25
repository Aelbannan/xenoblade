// Marker trail.
#include <harness_catalog.h>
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

// Last emitted trail point: screen position, then texcoord (written by recordMarkerPos).
f32 sMarkerTailX;
f32 sMarkerTailY;
f32 sMarkerTrailX;
f32 sMarkerTrailY;

void drawMarkerTrail(s32 texMap, f32 alpha, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 density, IRandomizer* randomizer, s32 boundFlag, TexMtxSrc* mtxSrc);
void recordMarkerPos(CScn* scene, f32 scale, const ml::CVec3* origin, const ml::CVec3* extent,
                     const ml::CVec3* center, s32 count, const u8* color,
                     IRandomizer* randomizer, s32 textured, bool saveFirst);

// Marker/overlay draw entry point: copies the view and draws it as a trail around pos.
void drawMarkerEntry(CScn* desktop, f32 alpha, const ml::CVec3* pos, const ml::CCol4* color, s32 density,
                     s32 halfRes, TexMtxSrc* mtxSrc, IRandomizer* randomizer) {
    if (color->a <= 0.0f) return;
    if (alpha <= 0.0f) return;
    if (randomizer == nullptr) randomizer = &ceRandomizer;

    snapTexCursor(desktop);
    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, desktop, halfRes) != 0) {
        if (mtxSrc == nullptr || mtxSrc->mTex == nullptr || mtxSrc->mIndex < 0) {
            blitEffectViewRect(&draw, GX_TEXMAP0, nullptr);
            drawMarkerTrail(0, alpha, &draw, pos, color, density, randomizer, -1, nullptr);
        } else {
            blitEffectViewRect(&draw, GX_TEXMAP0, nullptr);
            mtxSrc->loadTexture(GX_TEXMAP1);
            drawMarkerTrail(0, alpha, &draw, pos, color, density, randomizer, 1, mtxSrc);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

static inline f32 angleTo(const ml::CVec3& from, const ml::CVec3& to) {
    f32 x = to.x - from.x;
    f32 y = to.y - from.y;
    return atan2(y, x);
}

// Number of trail points between two angles, out of density for a whole turn. The shorter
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
// alpha. With boundFlag >= 0 every vertex carries a second texture coordinate,
// transformed by mtxSrc.
void drawMarkerTrail(s32 texMap, f32 alpha, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 density, IRandomizer* randomizer, s32 boundFlag, TexMtxSrc* mtxSrc) {
    f32 width = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    f32 height = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    GXColor col = *color;

    pushProjMtx(1, (f32)CDeviceVI::getRenderModeObj()->fbWidth,
                (f32)CDeviceVI::getRenderModeObj()->efbHeight);

    Mtx mtxId;
    PSMTXIdentity(mtxId);
    GXLoadPosMtxImm(mtxId, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXInitTexObjFilter(&draw->mTexBuf->mTexObj, GX_LINEAR, GX_LINEAR);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXLoadTexObj(&draw->mTexBuf->mTexObj, (GXTexMapID)texMap);

    if (!isTexMapSet(boundFlag)) {
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        GXLoadTexMtxImm(getTexMtx(1, nullptr)->mtx, GX_TEXMTX0, GX_MTX_2x4);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
    } else {
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        setTexGen2(1, nullptr, mtxSrc);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        setTevStage2(boundFlag);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    }

    // Corners of the unit square, in strip order.
    static ml::CVec3 corners[4] = {
        ml::CVec3(0.0f, 0.0f, 0.0f),
        ml::CVec3(1.0f, 0.0f, 0.0f),
        ml::CVec3(1.0f, 1.0f, 0.0f),
        ml::CVec3(0.0f, 1.0f, 0.0f),
    };

    // The centre, as texture coordinates.
    bool textured = isTexMapSet(boundFlag);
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

    recordMarkerPos(draw->mScene, alpha, &corners[0], &corners[1], &v, count0, &col.r, randomizer, textured, true);
    recordMarkerPos(draw->mScene, alpha, &corners[1], &corners[2], &v, count1, &col.r, randomizer, textured, false);
    recordMarkerPos(draw->mScene, alpha, &corners[2], &corners[3], &v, count2, &col.r, randomizer, textured, false);
    recordMarkerPos(draw->mScene, alpha, &corners[3], &corners[0], &v, count3, &col.r, randomizer, textured, false);

    // Close the fan on the first rim point.
    texU = sMarkerTrailX;
    texV = sMarkerTrailY;
    putVertex(sMarkerTailX, sMarkerTailY, texU, texV, col.r, col.g, col.b, col.a);
    if (textured) {
        putTexCoord(sMarkerTrailX, sMarkerTrailY);
    }
}

// Walks from `origin` to `extent` in `count` steps. Each point is pushed away from
// `center`, by a random amount up to `scale`, and streamed as a strip vertex.
void recordMarkerPos(CScn* scene, f32 scale, const ml::CVec3* origin, const ml::CVec3* extent,
                     const ml::CVec3* center, s32 count, const u8* color,
                     IRandomizer* randomizer, s32 textured, bool saveFirst) {
    f32 scrX = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    f32 scrY = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    ml::CVec3 step = (*extent - *origin) * (1.0f / (f32)count);
    ml::CVec3 cur = *origin;

    for (s16 i = 0; i < count; i++) {
        ml::CVec3 offset;
        offset = cur - *center;
        f32 mag = PSVECMag(offset);
        if (0.5f < mag) {
            offset.normalizeSub();
            nw4r::math::VEC3Scale(offset, offset, scale * randomizer->randF());
        } else {
            // Near the centre the offset itself, doubled, sets the distance.
            nw4r::math::VEC3Scale(offset, offset, 2.0f * scale * randomizer->randF());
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
            sMarkerTailX = px;
            sMarkerTailY = py;
            sMarkerTrailX = cur.x;
            sMarkerTrailY = cur.y;
        }
        cur += step;
    }
}

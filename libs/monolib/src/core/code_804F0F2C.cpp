// Marker trail.
#include <harness_catalog.h>
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <math.h>
#include "monolib/effect/code_804CC2B8.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/effect/CERand.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/core/code_804F0258.hpp"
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

class CMarkerUser;
void drawMarkerTrail(s32 texMap, f32 alpha, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 density, IRandomizer* randomizer, s32 boundFlag, TexMtxSrc* mtxSrc);
void recordMarkerPos(CMarkerUser* user, f32 scale, ml::CVec3* origin, ml::CVec3* extent,
                   ml::CVec3* step, s32 count, u8* colorBytes,
                   IRandomizer* randomizer, s32 farFlag, bool saveFirst);

// Marker/overlay draw entry point: copies the view and draws it as a trail around pos.
void drawMarkerEntry(CScn* desktop, f32 alpha, const ml::CVec3* pos, const ml::CCol4* color, s32 density,
                     s32 halfRes, TexMtxSrc* mtxSrc, IRandomizer* randomizer) {
    if (color->a <= 0.0f || alpha <= 0.0f) return;
    if (randomizer == NULL) randomizer = &ceRandomizer;

    snapTexCursor(desktop);
    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, desktop, halfRes) != 0) {
        if (mtxSrc == NULL || !mtxSrc->hasTexture()) {
            blitEffectViewRect(&draw, GX_TEXMAP0, NULL);
            drawMarkerTrail(0, alpha, &draw, pos, color, density, randomizer, -1, NULL);
        } else {
            blitEffectViewRect(&draw, GX_TEXMAP0, NULL);
            mtxSrc->loadTexture(GX_TEXMAP1);
            drawMarkerTrail(0, alpha, &draw, pos, color, density, randomizer, 1, mtxSrc);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

// Pack the four scaled size floats into the marker tint color bytes.
struct ColorBytes {
    u8 c[4];
};

// Marker trail renderer: refreshes the ortho projection, configures the GX
// pipeline for a screen-space marker (flat when boundFlag<0, textured when
// >=0), normalizes the marker position against the framebuffer, then walks
// the four gradient-table segments emitting trail dots through
// recordMarkerPos. The triangle strip is bookended by two FIFO vertices: the
// scaled marker position up front and the first emitted trail point (saved
// in the saved marker coordinates via recordMarkerPos's saveFirst) at the end.
void drawMarkerTrail(s32 texMap, f32 alpha, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                     s32 density, IRandomizer* randomizer, s32 boundFlag, TexMtxSrc* mtxSrc) {
    f32 scrH = (f32)CDeviceVI::getRenderModeObj()->efbHeight;

    // Scale the four size floats and pack them to bytes (marker tint color).
    GXRenderModeObj* rm = CDeviceVI::getRenderModeObj();
    f32 s0 = 255.0f * color->r;
    f32 s1 = 255.0f * color->g;
    f32 s2 = 255.0f * color->b;
    f32 s3 = 255.0f * color->a;
    u16 rawW = rm->fbWidth;
    ColorBytes col;
    col.c[0] = (u8)(s32)s0;
    col.c[1] = (u8)(s32)s1;
    col.c[2] = (u8)(s32)s2;
    col.c[3] = (u8)(s32)s3;
    ColorBytes colOut = col;
    f32 scrW1 = (f32)rawW;

    f32 scrW2 = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    f32 scrH2 = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    pushProjMtx(1, scrH2, scrW2);

    Mtx mtxId;
    PSMTXIdentity(mtxId);
    GXLoadPosMtxImm(mtxId, 0);
    GXSetCurrentMtx(0);
    GXTexObj* tex = &draw->mTexBuf->mTexObj;
    GXInitTexObjFilter(tex, GX_LINEAR, GX_LINEAR);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, (GXBlendFactor)4, (GXBlendFactor)5, GX_LO_CLEAR);
    GXLoadTexObj(tex, (GXTexMapID)texMap);

    if (boundFlag < 0) {
        // Flat marker: single texgen fed by the shared texture matrix.
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        ml::CMat34* tm = getTexMtx(1, 0);
        GXLoadTexMtxImm(tm->m, 0x1e, GX_MTX_2x4);
        GXSetTexCoordGen2(GX_TEXCOORD0, (GXTexGenType)1, (GXTexGenSrc)4, 0x1e,
                          GX_FALSE, 0x7d);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, (GXColorSrc)0, (GXColorSrc)1,
                      GX_LIGHT_NULL, GX_DF_NONE, (GXAttnFn)2);
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap,
                      GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, (GXTevMode)0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)9, (GXCompCnt)1, (GXCompType)4, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xb, (GXCompCnt)1, (GXCompType)5, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xd, (GXCompCnt)1, (GXCompType)4, 0);
        GXSetVtxDesc((GXAttr)9, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xb, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xd, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xe, GX_NONE);
    } else {
        // Textured marker: second texcoord uses the shared matrix or one
        // rebuilt in place from the caller's source floats.
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        GXSetNumTexGens(2);
        GXSetNumTevStages(2);
        ml::CMat34* tm = getTexMtx(1, 0);
        GXLoadTexMtxImm(tm->m, 0x1e, GX_MTX_2x4);
        GXSetTexCoordGen2(GX_TEXCOORD0, (GXTexGenType)1, (GXTexGenSrc)4, 0x1e,
                          GX_FALSE, 0x7d);
        if (mtxSrc == 0) {
            GXSetTexCoordGen2(GX_TEXCOORD1, (GXTexGenType)1, (GXTexGenSrc)5,
                              0x3c, GX_FALSE, 0x7d);
        } else {
            const f32 zc = 0.0f;
            mtxSrc->mMtx[0][0] = mtxSrc->mScale.x;
            mtxSrc->mMtx[0][1] = zc;
            mtxSrc->mMtx[0][2] = zc;
            mtxSrc->mMtx[1][0] = zc;
            mtxSrc->mMtx[1][1] = mtxSrc->mScale.y;
            mtxSrc->mMtx[1][2] = zc;
            mtxSrc->mMtx[2][0] = zc;
            mtxSrc->mMtx[2][1] = zc;
            mtxSrc->mMtx[2][2] = mtxSrc->mScale.z;
            mtxSrc->mMtx[0][3] = zc + mtxSrc->mTrans.x;
            mtxSrc->mMtx[1][3] = zc + mtxSrc->mTrans.y;
            mtxSrc->mMtx[2][3] = zc + mtxSrc->mTrans.z;
            GXLoadTexMtxImm(mtxSrc->mMtx, 0x21, GX_MTX_2x4);
            GXSetTexCoordGen2(GX_TEXCOORD1, (GXTexGenType)1, (GXTexGenSrc)5,
                              0x21, GX_FALSE, 0x7d);
        }
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, (GXColorSrc)0, (GXColorSrc)1,
                      GX_LIGHT_NULL, GX_DF_NONE, (GXAttnFn)2);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap,
                      GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, (GXTevMode)0);
        // Second stage: texcoord 1 sampled from the bound map; color output
        // zeroed, alpha passes the rasterized alpha through.
        GXSetTevOrder((GXTevStageID)1, (GXTexCoordID)1, (GXTexMapID)boundFlag,
                      (GXChannelID)0xff);
        GXSetTevColorIn((GXTevStageID)1, (GXTevColorArg)0xf, (GXTevColorArg)0xf,
                        (GXTevColorArg)0xf, (GXTevColorArg)0x0);
        GXSetTevColorOp((GXTevStageID)1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_FALSE, GX_TEVPREV);
        GXSetTevAlphaIn((GXTevStageID)1, (GXTevAlphaArg)0x7, (GXTevAlphaArg)0x0,
                        (GXTevAlphaArg)0x4, (GXTevAlphaArg)0x7);
        GXSetTevAlphaOp((GXTevStageID)1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
                        GX_TRUE, GX_TEVPREV);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)9, (GXCompCnt)1, (GXCompType)4, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xb, (GXCompCnt)1, (GXCompType)5, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xd, (GXCompCnt)1, (GXCompType)4, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, (GXAttr)0xe, (GXCompCnt)1, (GXCompType)4, 0);
        GXSetVtxDesc((GXAttr)9, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xb, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xd, GX_DIRECT);
        GXSetVtxDesc((GXAttr)0xe, GX_DIRECT);
    }

    // Corners of the unit square, in strip order.
    static ml::CVec3 corners[4] = {
        ml::CVec3(0.0f, 0.0f, 0.0f),
        ml::CVec3(1.0f, 0.0f, 0.0f),
        ml::CVec3(1.0f, 1.0f, 0.0f),
        ml::CVec3(0.0f, 1.0f, 0.0f),
    };

    // Normalize the marker position against the framebuffer and clamp to the
    // unit square; textured markers carry a second texcoord pair per vertex.
    bool textured = boundFlag >= 0;
    f32 v[3];
    v[2] = 0.0f;
    v[0] = pos->x / scrH;
    v[1] = pos->y / scrW1;
    if (v[0] < 0.0f) v[0] = 0.0f;
    if (1.0f < v[0]) v[0] = 1.0f;
    if (v[1] < 0.0f) v[1] = 0.0f;
    if (1.0f < v[1]) v[1] = 1.0f;

    // Angle from the normalized position to each ramp corner, wrapped into
    // [corner-PI, corner+PI]; each segment's dot count scales with the
    // wrapped angle magnitude relative to density/TAU.
    f32 ang[4];
    ang[0] = (f32)atan2(corners[0].y - v[1], corners[0].x - v[0]);
    ang[1] = (f32)atan2(corners[1].y - v[1], corners[1].x - v[0]);
    ang[2] = (f32)atan2(corners[2].y - v[1], corners[2].x - v[0]);
    ang[3] = (f32)atan2(corners[3].y - v[1], corners[3].x - v[0]);

    f32 a0 = ang[0];
    f32 lo0 = ang[0] - 3.14f;
    f32 hi0 = 3.14f + ang[0];
    while (a0 <= lo0) a0 += 6.28f;
    while (hi0 < a0) a0 -= 6.28f;
    s32 n0 = (s32)((f32)density * fabsf(a0 - ang[0]) /
                   6.24f);
    if (n0 <= 0) n0 = 1;

    f32 a1 = ang[1];
    f32 lo1 = ang[1] - 3.14f;
    f32 hi1 = 3.14f + ang[1];
    while (a1 <= lo1) a1 += 6.28f;
    while (hi1 < a1) a1 -= 6.28f;
    s32 n1 = (s32)((f32)density * fabsf(a1 - ang[1]) /
                   6.24f);
    if (n1 <= 0) n1 = 1;

    f32 a2 = ang[2];
    f32 lo2 = ang[2] - 3.14f;
    f32 hi2 = 3.14f + ang[2];
    while (a2 <= lo2) a2 += 6.28f;
    while (hi2 < a2) a2 -= 6.28f;
    s32 n2 = (s32)((f32)density * fabsf(a2 - ang[2]) /
                   6.24f);
    if (n2 <= 0) n2 = 1;

    f32 a3 = ang[3];
    f32 lo3 = ang[3] - 3.14f;
    f32 hi3 = 3.14f + ang[3];
    while (a3 <= lo3) a3 += 6.28f;
    while (hi3 < a3) a3 -= 6.28f;
    s32 n3 = (s32)((f32)density * fabsf(a3 - ang[3]) /
                   6.24f);
    if (n3 <= 0) n3 = 1;

    // One triangle strip: two bookend vertices plus one dot per step.
    GXBegin((GXPrimitive)0xa0, GX_VTXFMT0, (u16)((n3 + n2) + (n1 + n0) + 2));

    // Leading strip vertex: scaled marker position with transparent tint.
    f32 hh = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    f32 ww = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    WGPIPE.f = v[0] * hh;
    WGPIPE.f = v[1] * ww;
    WGPIPE.f = 0.0f;
    WGPIPE.c = colOut.c[0];
    WGPIPE.c = colOut.c[1];
    WGPIPE.c = colOut.c[2];
    WGPIPE.c = 0;
    WGPIPE.f = v[0];
    WGPIPE.f = v[1];
    if (textured) {
        WGPIPE.f = v[0];
        WGPIPE.f = v[1];
    }

    // Emit the four trail segments; only the first call remembers its first
    // emitted point (reused as the trailing strip vertex below).
    ml::CVec3* t = corners;
    bool save = true;
    recordMarkerPos(reinterpret_cast<CMarkerUser*>(draw->mScene), alpha, t,
                  t + 1, reinterpret_cast<ml::CVec3*>(v), n0, colOut.c, randomizer,
                  textured, save);
    save = false;
    recordMarkerPos(reinterpret_cast<CMarkerUser*>(draw->mScene), alpha, t + 1,
                  t + 2, reinterpret_cast<ml::CVec3*>(v), n1, colOut.c, randomizer,
                  textured, save);
    save = false;
    recordMarkerPos(reinterpret_cast<CMarkerUser*>(draw->mScene), alpha, t + 2,
                  t + 3, reinterpret_cast<ml::CVec3*>(v), n2, colOut.c, randomizer,
                  textured, save);
    save = false;
    recordMarkerPos(reinterpret_cast<CMarkerUser*>(draw->mScene), alpha, t + 3,
                  t, reinterpret_cast<ml::CVec3*>(v), n3, colOut.c, randomizer,
                  textured, save);

    // Trailing strip vertex: first trail point saved by recordMarkerPos.
    WGPIPE.f = sMarkerTailX;
    WGPIPE.f = sMarkerTailY;
    WGPIPE.f = 0.0f;
    WGPIPE.c = colOut.c[0];
    WGPIPE.c = colOut.c[1];
    WGPIPE.c = colOut.c[2];
    WGPIPE.c = colOut.c[3];
    WGPIPE.f = sMarkerTrailX;
    WGPIPE.f = sMarkerTrailY;
    if (textured) {
        WGPIPE.f = sMarkerTrailX;
        WGPIPE.f = sMarkerTrailY;
    }
}

// Screen-space marker trail: walks from `origin` toward `extent` in `count`
// steps, normalizes each step offset against `step` and streams position /
// color / texcoord data straight into the alternate GX FIFO window.
// Leading `user` parameter is unused in the body but occupies r3 in retail.
void recordMarkerPos(CMarkerUser* user, f32 scale, ml::CVec3* origin, ml::CVec3* extent,
                   ml::CVec3* step, s32 count, u8* colorBytes,
                   IRandomizer* randomizer, s32 farFlag, bool saveFirst) {
    (void)user;
    // Screen-space basis: x is scaled against the framebuffer height and y
    // against the width (retail converts height first, then the loop count,
    // then reads/converts the width).
    f32 scrX = (f32)(CDeviceVI::getRenderModeObj()->efbHeight);
    // Width halfword is loaded before the vector setup but converted after it
    // (retail keeps the raw value live across the delta computation).
    u16 rawW = CDeviceVI::getRenderModeObj()->fbWidth;
    f32 fkCount = (f32)(count);

    ml::CVec3 delta;
    nw4r::math::VEC3Sub(reinterpret_cast<nw4r::math::VEC3*>(&delta),
                        reinterpret_cast<const nw4r::math::VEC3*>(extent),
                        reinterpret_cast<const nw4r::math::VEC3*>(origin));
    ml::CVec3 dir = delta;
    f32 w = (f32)(rawW);
    f32 k = 1.0f / fkCount;
    ml::CVec3 inc;
    nw4r::math::VEC3Scale(reinterpret_cast<nw4r::math::VEC3*>(&inc),
                          reinterpret_cast<const nw4r::math::VEC3*>(&dir), k);
    ml::CVec3 incStep = inc;
    ml::CVec3 cur = *origin;

    for (s16 i = 0; i < count; i++) {
        ml::CVec3 diff;
        nw4r::math::VEC3Sub(reinterpret_cast<nw4r::math::VEC3*>(&diff),
                            reinterpret_cast<const nw4r::math::VEC3*>(&cur),
                            reinterpret_cast<const nw4r::math::VEC3*>(step));
        ml::CVec3 nrm = diff;
        ml::CVec3 work = nrm;
        f32 mag = PSVECMag(work);
        if (0.5f >= mag) {
            // Far path: fixed falloff factor times the distance factor.
            nw4r::math::VEC3Scale(reinterpret_cast<nw4r::math::VEC3*>(&work),
                                  reinterpret_cast<const nw4r::math::VEC3*>(&work),
                                  2.0f * scale * randomizer->randF());
        } else {
            // Near path: normalize the offset (degenerate -> zero vector),
            // then scale by the distance factor alone.
            if (work.x * work.x + work.y * work.y + work.z * work.z == 0.0f) {
                work = ml::CVec3::zero;
            } else {
                PSVECNormalize(work, work);
            }
            nw4r::math::VEC3Scale(reinterpret_cast<nw4r::math::VEC3*>(&work),
                                  reinterpret_cast<const nw4r::math::VEC3*>(&work),
                                  scale * randomizer->randF());
        }

        f32 px = cur.x * scrX + work.x;
        f32 py = cur.y * w + work.y;
        WGPIPE.f = px;
        WGPIPE.f = py;
        WGPIPE.f = 0.0f;
        WGPIPE.c = colorBytes[0];
        WGPIPE.c = colorBytes[1];
        WGPIPE.c = colorBytes[2];
        WGPIPE.c = colorBytes[3];
        WGPIPE.f = cur.x;
        WGPIPE.f = cur.y;
        if (farFlag != 0) {
            // Far-flagged vertices carry a second texcoord pair.
            WGPIPE.f = cur.x;
            WGPIPE.f = cur.y;
        }
        if (saveFirst && i == 0) {
            // Remember the first emitted screen position for later reuse.
            sMarkerTailX = px;
            sMarkerTailY = py;
            sMarkerTrailX = cur.x;
            sMarkerTrailY = cur.y;
        }
        nw4r::math::VEC3Add(reinterpret_cast<nw4r::math::VEC3*>(&cur),
                            reinterpret_cast<const nw4r::math::VEC3*>(&cur),
                            reinterpret_cast<const nw4r::math::VEC3*>(&incStep));
    }
}

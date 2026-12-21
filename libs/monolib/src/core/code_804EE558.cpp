// Decompiled monolib/src/core/code_804EE558
//
// Screen-space "marker" drawing system: a bind/track object
// (CLytBind-like) that derives a world matrix and translation from a
// pane/source according to a type code, plus the GX triangle-fan
// renderer used to draw the marker shape (ring or unit quad fan) with
// screen clamping, gradient texcoord shift and per-vertex colors.

#include "monolib/scn/CScn.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include <harness_catalog.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <revolution/gx/GXVert.h>
#include <string.h>

#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/MathConstants.hpp"
#include "monolib/core/code_804F0258.hpp"
#include "monolib/core/CLytBind.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/effect/code_804DB938.hpp"

extern "C" {

// Shared read-only literals (monolibdata2 .sdata2).

// Gradient tables
struct CGradEntry {
    float base;
    float slope;
};
extern CGradEntry sGradSinTable[360]; // sin table
extern CGradEntry sCosTable[360]; // cos table

// External helpers (other monolib TUs).

extern void* cacheInstance__9CDeviceGX;
extern void CERotEulerZXY(void* dst, void* src);
extern void CERotYMatrix(void* dst, void* src, float f);
extern void CERotZMatrix(void* mtx, float angle);

} // extern "C"

// [.bss] 0x80661748-0x80661850 (0x108 = 264B).
// Marker-fan vertex texcoords (centre + ring), constructed by the TU's __sinit.
ml::CVec3 sMarkerFanVertexColors[10] = {
    ml::CVec3(0.5f, 0.5f, 0.0f),
    ml::CVec3(1.0f, 0.5f, 0.0f),
    ml::CVec3(1.0f, 1.0f, 0.0f),
    ml::CVec3(0.5f, 1.0f, 0.0f),
    ml::CVec3(0.0f, 1.0f, 0.0f),
    ml::CVec3(0.0f, 0.5f, 0.0f),
    ml::CVec3(0.0f, 0.0f, 0.0f),
    ml::CVec3(0.5f, 0.0f, 0.0f),
    ml::CVec3(1.0f, 0.0f, 0.0f),
    ml::CVec3(0.5f, 0.5f, 0.0f),
};
// [.bss] 0x806617C0-0x80661850 (0x90 = 144B): remaining zero-fill blocks
// (filled lazily by code_804F0258).
f32 sMarkerGradientRamp[12];
f32 sDefaultDrawQuad[4];
f32 sTexScaleParams[4];
f32 sTexScaleMatrix[12];
f32 sTexScaleOutput[4];

namespace {

// The retail SDK takes channel colors by pointer; this repo's header
// declares them by value, so call through the pointer signature.
inline void setChanAmbColor(GXChannelID chan, const GXColor* color) {
    reinterpret_cast<void (*)(GXChannelID, const GXColor*)>(GXSetChanAmbColor)(chan, color);
}
inline void setChanMatColor(GXChannelID chan, const GXColor* color) {
    reinterpret_cast<void (*)(GXChannelID, const GXColor*)>(GXSetChanMatColor)(chan, color);
}
// Retail passes a trailing scale/zero word to these TEV setters.
inline void setTevColorIn6(GXTevStageID stage, u32 a, u32 b, u32 c, u32 d, u32 e) {
    reinterpret_cast<void (*)(GXTevStageID, u32, u32, u32, u32, u32)>(GXSetTevColorIn)(stage, a,
                                                                                       b, c, d, e);
}
inline void setTevAlphaIn6(GXTevStageID stage, u32 a, u32 b, u32 c, u32 d, u32 e) {
    reinterpret_cast<void (*)(GXTevStageID, u32, u32, u32, u32, u32)>(GXSetTevAlphaIn)(stage, a,
                                                                                       b, c, d, e);
}

// Table interpolation over one of the 360-entry gradient tables.
inline float gradLookup(const CGradEntry* table, float deg) {
    int n = (int)deg;
    int idx = n % 360;
    if (idx < 0) {
        idx += 360;
    }
    float frac = deg - (float)n;
    return table[idx].base + frac * table[idx].slope;
}

// Optional texture-matrix source passed to the marker draw.
struct CMarkerMtxSrc {
    CTexLoader* mTex; // 0x00
    s8 mIndex;    // 0x04
    u8 mPad05[3];
    GXTexWrapMode mWrap; // 0x08
    float mField0C; // 0x0C
    float mField10; // 0x10
    float mField14; // 0x14
    float mScaleX;  // 0x18
    float mScaleY;  // 0x1C
    float mScaleZ;  // 0x20
    ml::CMat34 mTexMtx; // 0x24
};

// Per-vertex color used by the fan renderer (RGB triple).
struct CFanColor {
    float r, g, b;
};

} // namespace

// Forward declarations for the renderer helpers defined below (retail text order).
u32 drawScreenMarkerFan(u32 texMapId, CDrawCtx* draw, const ml::CVec3* pos,
                                    const float* color, const ml::CVec3* size, void* clampInfo,
                                    s16 flag, CMarkerMtxSrc* mtxSrc, float angleDeg, float alpha,
                                    float vertRot);
void buildMarkerFan(ml::CVec3* verts);
void placeMarkerFan(ml::CVec3* verts, const ml::CVec3* pos, const ml::CVec3& size,
                               float angle);
float clampMarkerFan(ml::CVec3* verts);
void clampMarkerFanAttrs(ml::CVec3* verts, ml::CVec3* tex, ml::CVec3* colors);

// Set up the bind for a schedule: type code, joint name (act-joint types).
void CLytBind::setup(CSchedule* sched, s32 type, const char* name, bool flag) {
    mType = type;
    mSchedule = sched;
    mFlag = flag;
    mMtx = ml::CMat34::identity;
    switch (type) {
    case 0x1A:
        mPlayer.bind(sched->field_0x14, name);
        break;
    case 0x1B:
        mPlayer.bind(sched->field_0x18, name);
        break;
    default:
        mPlayer.bind(NULL, NULL);
        break;
    }
}

// Re-attach the joint reference to the schedule's current effect act.
void CLytBind::refreshPlayer() {
    switch (mType) {
    case 0x1A:
        if (mSchedule->field_0x14 == NULL) {
            return;
        }
        mPlayer.attach(mSchedule->field_0x14);
        return;
    case 0x1B:
        if (mSchedule->field_0x18 == NULL) {
            return;
        }
        mPlayer.attach(mSchedule->field_0x18);
        return;
    default:
        return;
    }
}

// Rebuild the world matrix from the bound source,
// preserving the current translation.
void CLytBind::refreshMatrix(EffectScene* src) {
    ml::CVec3 translation(mMtx.m[0][3], mMtx.m[1][3], mMtx.m[2][3]);

    mMtx = ml::CMat34::identity;

    switch (mType) {
    case 0:
    case 16:
    case 17:
        mMtx = mSchedule->mMatrix;
        break;
    case 6:
        if (src != NULL) {
            mMtx = src->field_0x1dc;
        }
        break;
    case 11: {
        if (mFlag == 0) {
            CScnItemCamera* obj = mSchedule->field_0x10->findCamera(-1);
            CERotEulerZXY(&mMtx, (u8*)obj + 0x118);
        } else {
            CScnItemCamera* obj = mSchedule->field_0x10->findCamera(-1);
            CERotYMatrix(&mMtx, obj, *(float*)((u8*)obj + 0x11C));
        }
        break;
    }
    case 21: {
        IEffectAct* obj = mSchedule->field_0x14;
        if (obj == NULL) {
            break;
        }
        CERotEulerXYZ(&mMtx, *obj->EffectActNw4rGetPrevRot());
        break;
    }
    case 22: {
        IEffectAct* obj = mSchedule->field_0x18;
        if (obj == NULL) {
            break;
        }
        CERotEulerXYZ(&mMtx, *obj->EffectActNw4rGetPrevRot());
        break;
    }
    case 26:
        if (mSchedule->field_0x14 != NULL) {
            mPlayer.getRotMtx(mMtx);
        }
        break;
    case 27:
        if (mSchedule->field_0x18 != NULL) {
            mPlayer.getRotMtx(mMtx);
        }
        break;
    default:
        break;
    }

    mMtx.replaceTranslation(translation);
}

// Rebuild the translation from the bound source.
void CLytBind::refreshTrans(EffectScene* src) {
    ml::CVec3 pos(mMtx.m[0][3], mMtx.m[1][3], mMtx.m[2][3]);

    u32 mt = mType;
    switch (mt) {
    case 0:
    case 16:
    case 17: {
        const ml::CMat34* m = &mSchedule->mMatrix;
        pos.set(m->m[0][3], m->m[1][3], m->m[2][3]);
        break;
    }
    case 6:
        if (src != NULL) {
            const ml::CMat34* m = &src->field_0x1dc;
            pos.set(m->m[0][3], m->m[1][3], m->m[2][3]);
        }
        break;
    case 11: {
        CScnItemCamera* obj = mSchedule->field_0x10->findCamera(-1);
        const float* v = (const float*)((u8*)obj + 0x10C);
        pos.set(v[0], v[1], v[2]);
        break;
    }
    case 21: {
        IEffectAct* obj = mSchedule->field_0x14;
        if (obj != NULL) {
            const ml::CVec3* v = obj->EffectActNw4rGetPrevPos();
            pos.set(v->x, v->y, v->z);
        }
        break;
    }
    case 22: {
        IEffectAct* obj = mSchedule->field_0x18;
        if (obj != NULL) {
            const ml::CVec3* v = obj->EffectActNw4rGetPrevPos();
            pos.set(v->x, v->y, v->z);
        }
        break;
    }
    case 26:
        if (mSchedule->field_0x14 != NULL) {
            mPlayer.getPos(&pos);
        }
        break;
    case 27:
        if (mSchedule->field_0x18 != NULL) {
            mPlayer.getPos(&pos);
        }
        break;
    default:
        break;
    }

    mMtx.m[0][3] = pos.x;
    mMtx.m[1][3] = pos.y;
    mMtx.m[2][3] = pos.z;
}

// Whether the bind can resolve its target (act-joint types need the joint).
bool CLytBind::canResolveTarget() {
    switch (mType) {
    case 0x1A:
        if (mSchedule->field_0x14 != NULL && mPlayer.mMtx == NULL) {
            return false;
        }
        break;
    case 0x1B:
        if (mSchedule->field_0x18 != NULL && mPlayer.mMtx == NULL) {
            return false;
        }
        break;
    default:
        break;
    }
    return mSchedule != NULL;
}

// drawScreenMarker: high-level marker draw entry point.
extern "C" void drawScreenMarker(CScn* desktop, const ml::CVec3* pos, const float* color,
                              const ml::CVec3* size, void* clampInfo, void* material,
                              CMarkerMtxSrc* mtxSrc, float angleDeg, float alpha, float vertRot) {
    if (CDeviceGX::getCacheInstance()->getAdjustFlag() != 0) {
        return;
    }

    snapTexCursor(desktop);
    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, desktop, material) != 0) {
        if (mtxSrc == NULL || mtxSrc->mTex == NULL || mtxSrc->mIndex < 0) {
            blitEffectViewRect(&draw, GX_TEXMAP0, NULL);
            drawScreenMarkerFan(0, &draw, pos, color, size, clampInfo, -1, NULL, angleDeg, alpha,
                          vertRot);
        } else {
            blitEffectViewRect(&draw, GX_TEXMAP0, NULL);
            if (mtxSrc->mTex != NULL) {
                SchedTexLoadCached(mtxSrc->mTex, mtxSrc->mIndex, GX_TEXMAP1, mtxSrc->mWrap);
            }
            drawScreenMarkerFan(0, &draw, pos, color, size, clampInfo, 1, mtxSrc, angleDeg, alpha,
                          vertRot);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

// drawScreenMarkerFan: GX renderer for the marker fan.
u32 drawScreenMarkerFan(u32 texMapId, CDrawCtx* draw, const ml::CVec3* pos,
                             const float* color, const ml::CVec3* size, void* clampInfo,
                             s16 flag, CMarkerMtxSrc* mtxSrc, float angleDeg, float alpha,
                             float vertRot) {
    float fbW = (float)CDeviceVI::getRenderModeObj()->fbWidth;
    float fbH = (float)CDeviceVI::getRenderModeObj()->efbHeight;

    if (pos->x < 0.0f || fbW < pos->x) {
        return 0;
    }
    if (pos->y < 0.0f || fbH < pos->y) {
        return 0;
    }

    ml::CVec3 verts[10];
    if (flag < 0) {
        buildMarkerFan(verts);
    } else {
        verts[0] = ml::CVec3(0.0f, 0.0f, 0.0f);
        verts[1] = ml::CVec3(1.0f, 0.0f, 0.0f);
        verts[2] = ml::CVec3(1.0f, 1.0f, 0.0f);
        verts[3] = ml::CVec3(0.0f, 1.0f, 0.0f);
        verts[4] = ml::CVec3(-1.0f, 1.0f, 0.0f);
        verts[5] = ml::CVec3(-1.0f, 0.0f, 0.0f);
        verts[6] = ml::CVec3(-1.0f, -1.0f, 0.0f);
        verts[7] = ml::CVec3(0.0f, -1.0f, 0.0f);
        verts[8] = ml::CVec3(1.0f, -1.0f, 0.0f);
        verts[9] = ml::CVec3(1.0f, 0.0f, 0.0f);
    }

    ml::CVec3 scaledSize = *size * 0.5f;
    placeMarkerFan(verts, pos, scaledSize, vertRot);

    if (clampInfo != NULL) {
        alpha *= clampMarkerFan(verts);
    }

    ml::CVec3 tex[10];
    fbW = (float)CDeviceVI::getRenderModeObj()->fbWidth;
    fbH = (float)CDeviceVI::getRenderModeObj()->efbHeight;
    for (s16 i = 0; i < 10; i++) {
        if (i < 9) {
            tex[i].x = verts[i].x / fbW;
            tex[i].y = verts[i].y / fbH;
            tex[i].z = 0.0f;
        } else {
            tex[i] = tex[1];
        }
    }

    CFanColor colors[10];
    memcpy(colors, sMarkerFanVertexColors, 0x78);

    if (clampInfo == NULL) {
        clampMarkerFanAttrs(verts, tex, (ml::CVec3*)colors);
    }

    if (alpha > 0.0f) {
        float gfbW = (float)CDeviceVI::getRenderModeObj()->fbWidth;
        float rad = 0.017453292f * angleDeg;
        float deg = 57.29578f * rad;
        float gfbH = (float)CDeviceVI::getRenderModeObj()->efbHeight;
        float ax = alpha * (size->x / gfbW);
        float ay = alpha * (size->y / gfbH);
        tex[0].x = tex[0].x + size->x * (ax * gradLookup(sGradSinTable, deg)) / gfbW;
        tex[0].y = tex[0].y + size->y * (ay * gradLookup(sCosTable, deg)) / gfbH;
        if (tex[0].x < 0.0f) {
            tex[0].x = 0.0f;
        } else if (1.0f < tex[0].x) {
            tex[0].x = 1.0f;
        }
        if (tex[0].y < 0.0f) {
            tex[0].y = 0.0f;
        } else if (1.0f < tex[0].y) {
            tex[0].y = 1.0f;
        }
    }

    GXColor matColor;
    matColor.r = (u8)(255.0f * color[0]);
    matColor.g = (u8)(255.0f * color[1]);
    matColor.b = (u8)(255.0f * color[2]);
    matColor.a = (u8)(255.0f * color[3]);

    float h4628 = (float)CDeviceVI::getRenderModeObj()->efbHeight;
    float w4628 = (float)CDeviceVI::getRenderModeObj()->fbWidth;
    pushProjMtx(1, w4628, h4628);

    Mtx ident;
    PSMTXIdentity(ident);
    GXLoadPosMtxImm(ident, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXInitTexObjFilter(&draw->mTexBuf->mTexObj, GX_LINEAR, GX_LINEAR);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXLoadTexObj(&draw->mTexBuf->mTexObj, (GXTexMapID)texMapId);

    if (flag < 0) {
        GXSetNumTexGens(1);
        GXSetNumTevStages(1);
        ml::CMat34* texMtx = getTexMtx(1, NULL);
        GXLoadTexMtxImm(texMtx->m, GX_TEXMTX0, GX_MTX_2x4);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE,
                          0x7D);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                      GX_AF_NONE);
        GXColor amb = {0xFF, 0xFF, 0xFF, 0xFF};
        setChanAmbColor(GX_COLOR0A0, &amb);
        GXColor mat;
        *(u32*)&mat = *(u32*)&matColor;
        setChanMatColor(GX_COLOR0A0, &mat);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMapId, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_S, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_NONE);
        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 10);
        for (int i = 0; i < 10; i++) {
            GXPosition3f32(verts[i].x, verts[i].y, verts[i].z);
            GXTexCoord2f32(tex[i].x, tex[i].y);
        }
    } else {
        if (mtxSrc == NULL) {
            GXSetNumTexGens(2);
            GXSetNumTevStages(2);
            ml::CMat34* texMtx = getTexMtx(1, NULL);
            GXLoadTexMtxImm(texMtx->m, GX_TEXMTX0, GX_MTX_2x4);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE,
                              0x7D);
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY, GX_FALSE,
                              0x7D);
        } else {
            GXSetNumTexGens(2);
            GXSetNumTevStages(2);
            ml::CMat34* texMtx = getTexMtx(1, NULL);
            GXLoadTexMtxImm(texMtx->m, GX_TEXMTX0, GX_MTX_2x4);
            GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0, GX_FALSE,
                              0x7D);
            // setScale + replaceTranslation folded inline so every zero is the
            // shared extern 0.0f (retail keeps no .sdata2 pool in this TU).
            mtxSrc->mTexMtx.m[0][0] = mtxSrc->mScaleX;
            mtxSrc->mTexMtx.m[0][1] = 0.0f;
            mtxSrc->mTexMtx.m[0][2] = 0.0f;
            mtxSrc->mTexMtx.m[0][3] = mtxSrc->mField0C + 0.0f;
            mtxSrc->mTexMtx.m[1][0] = 0.0f;
            mtxSrc->mTexMtx.m[1][1] = mtxSrc->mScaleY;
            mtxSrc->mTexMtx.m[1][2] = 0.0f;
            mtxSrc->mTexMtx.m[1][3] = mtxSrc->mField10 + 0.0f;
            mtxSrc->mTexMtx.m[2][0] = 0.0f;
            mtxSrc->mTexMtx.m[2][1] = 0.0f;
            mtxSrc->mTexMtx.m[2][2] = mtxSrc->mScaleZ;
            mtxSrc->mTexMtx.m[2][3] = mtxSrc->mField14 + 0.0f;
            GXLoadTexMtxImm(mtxSrc->mTexMtx.mtx, GX_TEXMTX1, GX_MTX_2x4);
            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_TEXMTX1, GX_FALSE,
                              0x7D);
        }
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                      GX_AF_NONE);
        GXColor amb = {0xFF, 0xFF, 0xFF, 0xFF};
        setChanAmbColor(GX_COLOR0A0, &amb);
        GXColor mat;
        *(u32*)&mat = *(u32*)&matColor;
        setChanMatColor(GX_COLOR0A0, &mat);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMapId, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, (GXTexMapID)flag, GX_COLOR_NULL);
        setTevColorIn6(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, 0);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
        setTevAlphaIn6(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO, 0);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_S, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_S, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT1, 10);
        for (int i = 0; i < 10; i++) {
            GXPosition3f32(verts[i].x, verts[i].y, verts[i].z);
            GXTexCoord2f32(tex[i].x, tex[i].y);
            GXTexCoord2f32(colors[i].r, colors[i].g);
        }
    }

    return 1;
}

// buildMarkerFan: build the 10-vertex octagon fan (center + ring + close).
void buildMarkerFan(ml::CVec3* verts) {
    for (s16 i = 0; i < 10; i++) {
        if (i == 0) {
            verts[i].set(0.0f, 0.0f, 0.0f);
        } else if (i < 9) {
            float deg = (float)(i - 1) * 45.0f;
            float rad = 0.017453292f * deg;
            float angle = 57.29578f * rad;
            verts[i].x = gradLookup(sCosTable, angle);
            verts[i].y = gradLookup(sGradSinTable, angle);
            verts[i].z = 0.0f;
        } else {
            verts[i] = verts[1];
        }
    }
}

// placeMarkerFan: scale/rotate the fan vertices and offset them to pos.
// NOTE: size must be passed by reference - retail holds it as a single
// pointer register (r29) and loads components with lfs.
void placeMarkerFan(ml::CVec3* verts, const ml::CVec3* pos,
                              const ml::CVec3& size, float angle) {
    Mtx rotMtx;
    if (angle != 0.0f) {
        CERotZMatrix(rotMtx, angle);
    }

    for (s16 i = 0; i < 10; i++) {
        // Address of verts[i] is formed before the branch (retail keeps the
        // mulli/add on every path, even for i == 0).
        ml::CVec3& v = verts[i];
        if (i == 0) {
            // Inline nw4r helper lowers to bare ps_add pairs (no temp).
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&v, (const nw4r::math::VEC3*)&v,
                                (const nw4r::math::VEC3*)pos);
        } else if (i < 9) {
            v.x *= size.x;
            v.y *= size.y;
            v.z *= size.z;
            if (angle != 0.0f) {
                // Retail copies the rotated vector through two stack temps
                // before storing back into v.
                ml::CVec3 rotated;
                PSMTXMultVec((const float (*)[4])rotMtx, (const Vec*)&v, (Vec*)&rotated);
                ml::CVec3 shifted = rotated;
                v = shifted;
            }
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&v, (const nw4r::math::VEC3*)&v,
                                (const nw4r::math::VEC3*)pos);
        } else {
            v = verts[1];
        }
    }
}

// clampMarkerFan: clamp the fan to the screen; returns the scale factor.
float clampMarkerFan(ml::CVec3* verts) {
    float fbW = (float)CDeviceVI::getRenderModeObj()->fbWidth;
    float fbH = (float)CDeviceVI::getRenderModeObj()->efbHeight;

    float scale = 1.0f;
    for (s16 i = 1; i < 9; i++) {
        float t = 1.0f;
        float dx = ml::math::abs(verts[i].x - verts[0].x);
        if (dx != 0.0f) {
            if (verts[i].x < 0.0f) {
                t = verts[0].x / dx;
            } else if (fbW < verts[i].x) {
                t = (fbW - verts[0].x) / dx;
            }
        }
        float dy = ml::math::abs(verts[i].y - verts[0].y);
        if (dy != 0.0f) {
            if (verts[i].y < 0.0f) {
                t = verts[0].y / dy;
            } else if (fbH < verts[i].y) {
                t = (fbH - verts[0].y) / dy;
            }
        }
        if (t < scale) {
            scale = t;
        }
    }

    if (scale == 1.0f) {
        return 1.0f;
    }

    for (s16 i = 1; i < 10; i++) {
        if (i < 9) {
            verts[i] = verts[0] + (verts[i] - verts[0]) * scale;
        } else {
            verts[i] = verts[1];
        }
    }
    return scale;
}

// clampMarkerFanAttrs: clamp positions to the screen and drag texcoords/colors along.
void clampMarkerFanAttrs(ml::CVec3* verts, ml::CVec3* tex, ml::CVec3* colors) {
    float fbW = (float)CDeviceVI::getRenderModeObj()->fbWidth;
    float fbH = (float)CDeviceVI::getRenderModeObj()->efbHeight;

    // Loop-lifetime vector temps; retail keeps every slot's address in a
    // register for the whole loop, which drives the callee-save allocation.
    ml::CVec3 orig;
    ml::CVec3 d;
    ml::CVec3 tdiff;
    ml::CVec3 tscaled;
    ml::CVec3 cdiff;
    ml::CVec3 cscaled;

    for (s16 i = 1; i < 10; i++) {
        if (i < 9) {
            orig = verts[i];
            bool clamped = false;
            if (verts[i].x < 0.0f) {
                verts[i].x = 0.0f;
                clamped = true;
            } else if (fbW < verts[i].x) {
                verts[i].x = fbW;
                clamped = true;
            }
            if (verts[i].y < 0.0f) {
                verts[i].y = 0.0f;
                clamped = true;
            } else if (fbH < verts[i].y) {
                verts[i].y = fbH;
                clamped = true;
            }
            if (!clamped) {
                continue;
            }

            d = orig - verts[0];
            float rx;
            float ry;
            if (d.x == 0.0f) {
                rx = 1.0f;
            } else {
                rx = ml::math::abs((verts[i].x - verts[0].x) / d.x);
            }
            if (d.y == 0.0f) {
                ry = 1.0f;
            } else {
                ry = ml::math::abs((verts[i].y - verts[0].y) / d.y);
            }

            // Drag factor for the z components (0: tex/color z stays put).
            float zf = 0.0f;

            tdiff = tex[i] - tex[0];
            tscaled.set(tdiff.x * rx, tdiff.y * ry, tdiff.z * zf);
            tex[i] = tex[0] + tscaled;
            if (tex[i].x < 0.0f) {
                tex[i].x = 0.0f;
            } else if (1.0f < tex[i].x) {
                tex[i].x = 1.0f;
            }
            if (tex[i].y < 0.0f) {
                tex[i].y = 0.0f;
            } else if (1.0f < tex[i].y) {
                tex[i].y = 1.0f;
            }

            cdiff = colors[i] - colors[0];
            cscaled.set(cdiff.x * rx, cdiff.y * ry, cdiff.z * zf);
            colors[i] = colors[0] + cscaled;
            if (colors[i].x < 0.0f) {
                colors[i].x = 0.0f;
            } else if (1.0f < colors[i].x) {
                colors[i].x = 1.0f;
            }
            if (colors[i].y < 0.0f) {
                colors[i].y = 0.0f;
            } else if (1.0f < colors[i].y) {
                colors[i].y = 1.0f;
            }
        } else {
            verts[i] = verts[1];
            tex[i] = tex[1];
            colors[i] = colors[1];
        }
    }
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====


// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.data] 0x805702B8-0x80570328 (0x70 = 112B): lytBindRefreshTrans's switch

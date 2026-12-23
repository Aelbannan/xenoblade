// Decompiled monolib/src/core/code_804EE558
//
// CLytBind, which derives a world matrix and translation from a source
// chosen by a type code, and the screen marker: the view drawn over a fan
// (octagon or square) with screen clamping and a texture shift.

#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/scn/ExtendedTexObj.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include <harness_catalog.h>
#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <revolution/gx/GXVert.h>
#include <string.h>

#include "monolib/math/CMat34.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/MathConstants.hpp"
#include "monolib/core/code_804F0258.hpp"
#include "monolib/core/CLytBind.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/effect/EffectScene.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/effect/code_804D854C.hpp"
#include "monolib/effect/code_804DB938.hpp"
#include "monolib/effect/code_804DD754.hpp"

// [.bss] 0x80661748-0x806617C0.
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
namespace {

inline f32 degToRad(f32 deg) { return 0.017453292f * deg; }

// Component-wise product.
inline ml::CVec3 mulVec(const ml::CVec3& a, const ml::CVec3& b) {
    ml::CVec3 out;
    out.x = a.x * b.x;
    out.y = a.y * b.y;
    out.z = a.z * b.z;
    return out;
}

} // namespace

// Forward declarations for the renderer helpers defined below (retail text order).
void drawScreenMarkerFan(s32 texMap, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                         const ml::CVec3* size, s32 clamp, s32 boundFlag, TexMtxSrc* mtxSrc, float angleDeg,
                         float alpha, float vertRot);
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
            CERotEulerZXY(&mMtx, obj->mTransform.mPrevRot);
        } else {
            CScnItemCamera* obj = mSchedule->field_0x10->findCamera(-1);
            CERotYMatrix(mMtx.mtx, obj->mTransform.mPrevRot.y);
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
    ml::CVec3 pos = getTrans();

    u32 mt = mType;
    switch (mt) {
    case 0:
    case 16:
    case 17: {
        pos = mSchedule->mMatrix.getTranslation();
        break;
    }
    case 6:
        if (src != NULL) {
            pos = src->field_0x1dc.getTranslation();
        }
        break;
    case 11: {
        CScnItemCamera* obj = mSchedule->field_0x10->findCamera(-1);
        pos = obj->mTransform.mPrevPos;
        break;
    }
    case 21: {
        IEffectAct* obj = mSchedule->field_0x14;
        if (obj != NULL) {
            pos = *obj->EffectActNw4rGetPrevPos();
        }
        break;
    }
    case 22: {
        IEffectAct* obj = mSchedule->field_0x18;
        if (obj != NULL) {
            pos = *obj->EffectActNw4rGetPrevPos();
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

extern "C" void drawScreenMarker(CScn* desktop, const ml::CVec3* pos, const ml::CCol4* color,
                                 const ml::CVec3* size, s32 clamp, s32 halfRes, TexMtxSrc* mtxSrc,
                                 float angleDeg, float alpha, float vertRot) {
    if (CDeviceGX::getCacheInstance()->getAdjustFlag() != 0) {
        return;
    }

    snapTexCursor(desktop);
    CDrawCtx draw;
    initEffectDrawCtx(&draw);
    if (setupEffectDrawCtx(&draw, desktop, halfRes) != 0) {
        if (mtxSrc == NULL || mtxSrc->mTex == NULL || mtxSrc->mIndex < 0) {
            blitEffectViewRect(&draw, GX_TEXMAP0, NULL);
            drawScreenMarkerFan(0, &draw, pos, color, size, clamp, -1, NULL, angleDeg, alpha, vertRot);
        } else {
            blitEffectViewRect(&draw, GX_TEXMAP0, NULL);
            mtxSrc->loadTexture(GX_TEXMAP1);
            drawScreenMarkerFan(0, &draw, pos, color, size, clamp, 1, mtxSrc, angleDeg, alpha, vertRot);
        }
        releaseEffectDrawTex(&draw);
    }
    restoreTexCursor(desktop);
}

// Screen positions of the fan's vertices; false when the centre is off the screen. A
// textured fan is a square, the plain one an octagon.
static inline bool makeMarkerFan(ml::CVec3* verts, const ml::CVec3* pos, const ml::CVec3* size, float vertRot,
                                 bool textured) {
    float fbW = (float)CDeviceVI::getRenderModeObj()->fbWidth;
    float fbH = (float)CDeviceVI::getRenderModeObj()->efbHeight;
    if (pos->x < 0.0f || fbW < pos->x) return false;
    if (pos->y < 0.0f || fbH < pos->y) return false;

    if (!textured) {
        buildMarkerFan(verts);
    } else {
        verts[0].set(0.0f, 0.0f, 0.0f);
        verts[1].set(1.0f, 0.0f, 0.0f);
        verts[2].set(1.0f, 1.0f, 0.0f);
        verts[3].set(0.0f, 1.0f, 0.0f);
        verts[4].set(-1.0f, 1.0f, 0.0f);
        verts[5].set(-1.0f, 0.0f, 0.0f);
        verts[6].set(-1.0f, -1.0f, 0.0f);
        verts[7].set(0.0f, -1.0f, 0.0f);
        verts[8].set(1.0f, -1.0f, 0.0f);
        verts[9].set(1.0f, 0.0f, 0.0f);
    }

    ml::CVec3 half = *size * 0.5f;
    placeMarkerFan(verts, pos, half, vertRot);
    return true;
}

// View texture coordinates of the fan's vertices.
static inline void makeMarkerTexCoords(ml::CVec3* tex, const ml::CVec3* verts) {
    float fbW = (float)CDeviceVI::getRenderModeObj()->fbWidth;
    float fbH = (float)CDeviceVI::getRenderModeObj()->efbHeight;
    for (s16 i = 0; i < 10; i++) {
        if (i < 9) {
            tex[i].x = verts[i].x / fbW;
            tex[i].y = verts[i].y / fbH;
            tex[i].z = 0.0f;
        } else {
            tex[i] = tex[1];
        }
    }
}

// Moves the centre's texture coordinate by alpha along the given angle.
static inline void shiftMarkerCenter(ml::CVec3* tex, const ml::CVec3* size, float angleDeg, float alpha) {
    if (alpha <= 0.0f) return;
    float fbW = (float)CDeviceVI::getRenderModeObj()->fbWidth;
    float fbH = (float)CDeviceVI::getRenderModeObj()->efbHeight;
    ml::CVec3 shift(alpha * (size->x / fbW), alpha * (size->y / fbH), 0.0f);
    tex[0].x += size->x * (shift.x * sinTbl(degToRad(angleDeg))) / fbW;
    tex[0].y += size->y * (shift.y * cosTbl(degToRad(angleDeg))) / fbH;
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

// Draws draw's texture as a fan around pos, tinted by color. With boundFlag >= 0 every
// vertex carries a second texture coordinate, transformed by mtxSrc.
void drawScreenMarkerFan(s32 texMap, CDrawCtx* draw, const ml::CVec3* pos, const ml::CCol4* color,
                         const ml::CVec3* size, s32 clamp, s32 boundFlag, TexMtxSrc* mtxSrc, float angleDeg,
                         float alpha, float vertRot) {
    ml::CVec3 verts[10];
    if (!makeMarkerFan(verts, pos, size, vertRot, boundFlag >= 0)) return;
    if (clamp != 0) {
        alpha *= clampMarkerFan(verts);
    }

    ml::CVec3 tex[10];
    makeMarkerTexCoords(tex, verts);
    ml::CVec3 tex2[10];
    memcpy(tex2, sMarkerFanVertexColors, sizeof(tex2));
    if (clamp == 0) {
        clampMarkerFanAttrs(verts, tex, tex2);
    }
    shiftMarkerCenter(tex, size, angleDeg, alpha);

    GXColor col = *color;
    pushProjMtx(1, (float)CDeviceVI::getRenderModeObj()->fbWidth,
                (float)CDeviceVI::getRenderModeObj()->efbHeight);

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
        GXLoadTexMtxImm(getTexMtx(1, NULL)->mtx, GX_TEXMTX0, GX_MTX_2x4);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_NONE);

        const ml::CVec3* fan = verts;
        const ml::CVec3* uv = tex;
        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 10);
        for (s16 i = 0; i < 10; i++) {
            GXPosition3f32(fan[i].x, fan[i].y, fan[i].z);
            GXTexCoord2f32(uv[i].x, uv[i].y);
        }
    } else {
        GXColor amb = { 0xFF, 0xFF, 0xFF, 0xFF };
        setTexGen2(1, NULL, mtxSrc);
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanAmbColor(GX_COLOR0A0, amb);
        GXSetChanMatColor(GX_COLOR0A0, col);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, (GXTexMapID)texMap, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
        setTevStage2(boundFlag);

        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_NONE);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);

        const ml::CVec3* fan = verts;
        const ml::CVec3* uv = tex;
        const ml::CVec3* uv2 = tex2;
        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT1, 10);
        for (s16 i = 0; i < 10; i++) {
            GXPosition3f32(fan[i].x, fan[i].y, fan[i].z);
            GXTexCoord2f32(uv[i].x, uv[i].y);
            GXTexCoord2f32(uv2[i].x, uv2[i].y);
        }
    }
}

// buildMarkerFan: build the 10-vertex octagon fan (center + ring + close).
void buildMarkerFan(ml::CVec3* verts) {
    float step = 45.0f;
    for (s16 i = 0; i < 10; i++) {
        if (i == 0) {
            verts[i].set(0.0f, 0.0f, 0.0f);
        } else if (i < 9) {
            float deg = (i - 1) * step;
            verts[i].x = cosTbl(degToRad(deg));
            verts[i].y = sinTbl(degToRad(deg));
            verts[i].z = 0.0f;
        } else {
            verts[i] = verts[1];
        }
    }
}

// placeMarkerFan: scale/rotate the fan vertices and offset them to pos.
void placeMarkerFan(ml::CVec3* verts, const ml::CVec3* pos, const ml::CVec3& size, float angle) {
    ml::CMat34 rotMtx;
    if (angle) {
        CERotZMatrix(rotMtx.mtx, angle);
    }

    for (s16 i = 0; i < 10; i++) {
        if (i == 0) {
            verts[i] += *pos;
        } else if (i < 9) {
            verts[i].x *= size.x;
            verts[i].y *= size.y;
            verts[i].z *= size.z;
            if (angle) {
                verts[i] = rotMtx * verts[i];
            }
            verts[i] += *pos;
        } else {
            verts[i] = verts[1];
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
        if (dx) {
            if (verts[i].x < 0.0f) {
                t = verts[0].x / dx;
            } else if (fbW < verts[i].x) {
                t = (fbW - verts[0].x) / dx;
            }
        }
        float dy = ml::math::abs(verts[i].y - verts[0].y);
        if (dy) {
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
            ml::CVec3 diff;
            diff = verts[i] - verts[0];
            diff *= scale;
            verts[i] = diff + verts[0];
        } else {
            verts[i] = verts[1];
        }
    }
    return scale;
}

// Moves v onto the edge of the screen; false when it is already inside.
static inline bool clampToScreen(ml::CVec3& v, float width, float height) {
    bool clamped = false;
    if (v.x < 0.0f) {
        v.x = 0.0f;
        clamped = true;
    } else if (width < v.x) {
        v.x = width;
        clamped = true;
    }
    if (v.y < 0.0f) {
        v.y = 0.0f;
        clamped = true;
    } else if (height < v.y) {
        v.y = height;
        clamped = true;
    }
    return clamped;
}

// clampMarkerFanAttrs: clamp positions to the screen and drag texcoords/colors along.
void clampMarkerFanAttrs(ml::CVec3* verts, ml::CVec3* tex, ml::CVec3* colors) {
    float fbW = (float)CDeviceVI::getRenderModeObj()->fbWidth;
    float fbH = (float)CDeviceVI::getRenderModeObj()->efbHeight;

    for (s16 i = 1; i < 10; i++) {
        if (i < 9) {
            ml::CVec3 orig;
            orig = verts[i];
            if (!clampToScreen(verts[i], fbW, fbH)) continue;

            ml::CVec3 d;
            d = orig - verts[0];
            ml::CVec3 rate;
            if (d.x) {
                rate.x = ml::math::abs((verts[i].x - verts[0].x) / d.x);
            } else {
                rate.x = 1.0f;
            }
            if (d.y) {
                rate.y = ml::math::abs((verts[i].y - verts[0].y) / d.y);
            } else {
                rate.y = 1.0f;
            }
            rate.z = 0.0f;

            tex[i] = mulVec(tex[i] - tex[0], rate) + tex[0];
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

            colors[i] = mulVec(colors[i] - colors[0], rate) + colors[0];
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

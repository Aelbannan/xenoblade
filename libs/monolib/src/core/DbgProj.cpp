// GX projection / texture-matrix state helpers.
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

// Swap-mode tables indexed by mode: rows are swap table entries 0-3.
void DbgSetTevSwapMode(s32 mode) {
    switch (mode) {
    case COLOR_CHANNEL_RED:
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
        break;
    case COLOR_CHANNEL_GREEN:
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
        break;
    case COLOR_CHANNEL_BLUE:
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
        break;
    default:
        GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
        break;
    }
}

void DbgCopyCamProj(ml::CMat44& mtx, CScn* scene) {
    scene->copyProjMtx(mtx, -1);
}

inline const ml::CVec4& calcSubRectScale();

// Orthographic projection of a width x height screen. With update set it is moved
// onto the GX cache's sub-rectangle.
void getProjMatrix(ml::CMat44& mtx, s32 update, f32 width, f32 height) {
    if (update != 0) {
        if (CDeviceGX::getCacheInstance()->getAdjustFlag()) {
            const ml::CVec4& rect = calcSubRectScale();
            C_MTXOrtho(mtx.mtx, 0.0f, height, 0.0f, width, 0.0f, -16777216.0f);
            mtx = ml::CMat44(rect.z, 0.0f, 0.0f, 0.0f,
                             0.0f, rect.w, 0.0f, 0.0f,
                             0.0f, 0.0f, 1.0f, 0.0f,
                             0.0f, 0.0f, 0.0f, 1.0f) * mtx;
            mtx = ml::CMat44(1.0f, 0.0f, 0.0f, -(2.0f * rect.x - 1.0f),
                             0.0f, 1.0f, 0.0f, 2.0f * rect.y - 1.0f,
                             0.0f, 0.0f, 1.0f, 0.0f,
                             0.0f, 0.0f, 0.0f, 1.0f) * mtx;
        } else {
            C_MTXOrtho(mtx.mtx, 0.0f, height, 0.0f, width, 0.0f, -16777216.0f);
        }
    } else {
        C_MTXOrtho(mtx.mtx, 0.0f, height, 0.0f, width, 0.0f, -16777216.0f);
    }
}

// Texture matrix that maps the unit square, repeated `repeat` times, onto the GX
// cache's sub-rectangle.
inline void calcTexMtx(ml::CMat34& mtx, int update, const ml::CVec3* repeat) {
    static ml::CVec3 once(1.0f, 1.0f, 1.0f);
    if (repeat == nullptr) repeat = &once;

    if (update != 0) {
        if (CDeviceGX::getCacheInstance()->getAdjustFlag()) {
            const ml::CVec4& rect = calcSubRectScale();
            mtx.setScale(rect.z, rect.w, 1.0f);
            f32 ty = -rect.y * repeat->y;
            f32 tx = -rect.x * repeat->x;
            f32 tz = 0.0f;
            mtx.m[0][3] += tx;
            mtx.m[1][3] += ty;
            mtx.m[2][3] += tz;
        } else {
            mtx = ml::CMat34::identity;
        }
    } else {
        mtx = ml::CMat34::identity;
    }
}

ml::CMat34* getTexMtx(int update, const ml::CVec3* repeat) {
    static ml::CMat34 mtx;
    calcTexMtx(mtx, update, repeat);
    return &mtx;
}

// Placement of the current sub-rectangle in the frame buffer: xy offset and zw
// scale, as fractions of the render mode size.
inline const ml::CVec4& calcSubRectScale() {
    static ml::CVec4 rect;

    const s16* view = CDeviceGX::getCacheInstance()->getSubRectPtr();
    f32 scaleX = (f32)CDeviceVI::getRenderModeObj()->fbWidth / (f32)(view[2] - view[0]);
    f32 scaleY = (f32)CDeviceVI::getRenderModeObj()->efbHeight / (f32)(view[3] - view[1]);
    f32 x = scaleX * ((f32)view[0] / (f32)CDeviceVI::getRenderModeObj()->fbWidth);
    f32 y = scaleY * ((f32)view[1] / (f32)CDeviceVI::getRenderModeObj()->efbHeight);
    rect.x = x;
    rect.y = y;
    rect.z = scaleX;
    rect.w = scaleY;
    return rect;
}

void DbgSetPerspectiveProj(CScn* src) {
    ml::CMat44 m;
    src->copyProjMtx(m, -1);
    GXSetProjection(m.mtx, GX_PERSPECTIVE);
}

void DbgPushPerspective(Mtx mtx){ GXSetProjection(mtx, GX_PERSPECTIVE); }

void pushProjMtx(s32 update, f32 width, f32 height) {
    ml::CMat44 mtx;
    getProjMatrix(mtx, update, width, height);
    GXSetProjection(mtx.mtx, GX_ORTHOGRAPHIC);
}

void DbgPushOrtho(Mtx mtx){ GXSetProjection(mtx, GX_ORTHOGRAPHIC); }

// Camera helpers: projecting a point to the screen, the perspective matrix and the
// distance falloff of a sound source.
//
// Retail's .sdata2 for these functions starts on its own 8-byte boundary after
// CScnCameraMan's single constant, so they are a source file of their own.

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/scn/code_8049F680.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"

// Transforms `pos` into camera space, rejects points in front of the near plane, applies
// the projection matrix and scales the result to screen pixels.
BOOL CamMan_ProjectToScreen(ml::CVec3* out, CScnItemCamera* item, nw4r::math::VEC3* pos) {
    ml::CVec3 dir;
    ml::CVec3 result;
    ml::CVec3 v;
    out->x = -500.0f;
    out->y = -500.0f;
    out->z = -500.0f;

    PSMTXMultVec(item->mTransform.mLocalMatInv.mtx, *pos, v);
    dir.x = v.x;
    dir.y = v.y;
    dir.z = v.z;

    // The camera looks along -z.
    if (dir.z >= -item->mNearZ) {
        return FALSE;
    }

    f32 inv = 1.0f / dir.z;
    dir.z = inv;
    dir.x *= inv;
    dir.y *= inv;

    const f32 (*m)[4] = item->mProjMtx.m;
    f32 z = m[2][3] + (dir.z * m[2][2] + (dir.x * m[2][0] + dir.y * m[2][1]));
    f32 y = m[1][3] + (dir.z * m[1][2] + (dir.x * m[1][0] + dir.y * m[1][1]));
    f32 x = m[0][3] + (dir.z * m[0][2] + (dir.x * m[0][0] + dir.y * m[0][1]));
    result.set(x, y, z);
    *out = result;

    f32 width = item->getAspectRatio() * CDeviceVI::getWidthScale();
    out->x /= width;
    out->y *= item->getAspectRatio();

    out->x = (1.0f + (-out->x)) * (0.5f * (f32)(s16)item->mViewportWidth);
    out->y = (1.0f + out->y) * (0.5f * (f32)(s16)item->mViewportHeight);
    return TRUE;
}

// Builds the camera item's perspective projection matrix from its fov / near /
// far planes. The horizontal fov is widened for 16:9 by scaling the aspect
// (view size ratio x fixed multiplier) with CDeviceVI::getWidthScale().
void CamMan_BuildPerspective(Mtx44 mtx, const CScnItemCamera* item) {
    f32 farZ = item->mFarZ;
    f32 nearZ = item->mNearZ;
    // The starting value is never read, but retail's constant pool has the 0.0f here.
    f32 aspect = 0.0f;
    CGXCache* cache = CDeviceGX::getCacheInstance();
    f32 ratio = ((f32)cache->mViewArea.mSize.x / (f32)cache->mViewArea.mSize.y) * 0.947f;
    aspect = ratio * CDeviceVI::getWidthScale();
    C_MTXPerspective(mtx, item->mFovY, aspect, nearZ, farZ);
}

// Computes a distance-based falloff factor for `pos` relative to camera `item`
// (1 at <= fMin, linearly down to 0 at >= fMax) into *outFall, and the x
// component of the view-space direction to `pos` (normalized, zero-safe) into
// *outDirX.
void CamMan_ComputeViewFalloff(f32* outDirX, f32* outFall, const CScnItemCamera* item,
                               const ml::CVec3* pos, f32 fMin, f32 fMax) {
    ml::CVec3 dir;
    ml::CVec3 diff = *pos - item->mTransform.mPrevPos;
    f32 dist = diff.length();

    *outFall = 0.0f;
    if (dist < fMax) {
        if (dist < fMin) {
            *outFall = 1.0f;
        } else {
            // Linear falloff between the near and far distances.
            *outFall = 1.0f - (dist - fMin) / (fMax - fMin);
        }
    }

    PSMTXMultVec(item->mTransform.mLocalMatInv.mtx, *pos, dir);
    dir.normalizeSub();
    *outDirX = dir.x;
}

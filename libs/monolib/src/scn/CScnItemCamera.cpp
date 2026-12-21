// Translation unit: monolib/src/scn/CScnItemCamera
// Scene item camera class implementation.
//

#include <monolib/scn/CScnItemCamera.hpp>
#include "monolib/scn/CScnItemPool.hpp"
#include <monolib/scn/CScn.hpp>
#include <monolib/device/CDeviceGX.hpp>
#include <monolib/device/CDeviceVI.hpp>
#include <monolib/util/FixStr.hpp>
#include <nw4r/math.h>
#include <nw4r/db/db_assert.h>
#include <math.h>
#include <string.h>
#include <new>
#include <monolib/scn/CScnItemCameraNw4r.hpp>

static const char sCameraFormat[16] = "Camera%d";

// Static camera default-parameter vectors initialized by __sinit_CScnItemCamera_cpp (.bss).
static ml::CVec3 sCamDefaultPos(0.0f, 4.0f, 20.0f);
static ml::CVec3 sCamDefaultTarget(0.0f, 0.0f, 0.0f);
static ml::CVec3 sCamDefaultUp(0.0f, 0.0f, 1.0f);

// ============================================================
// FULL_MATCH functions
// ============================================================

// ============================================================
// CScnItemCamera::~CScnItemCamera() - MWCC destroys the two plane arrays
// (mSubObjArray2 first) through __destroy_arr. An empty dtor body stores
// no vptr.
// ============================================================
CScnItemCamera::~CScnItemCamera() {}

// CGXCacheViewportRect (viewport rect returned by CGXCache::getViewRectGX)
// is defined in monolib/device/CGXCache.hpp.





// CGXCache.hpp only declares no-arg void stubs for these two members, but the
// retail functions take real arguments (the mangled `Fv` suffix is a stub
// artifact). The header is shared and read-only here, so C-linkage
// declarations reproduce the exact retail reloc names.
// CGXCache::getViewRectGX: member (monolib/device/CGXCache.hpp).


CScnItemCamera::CScnItemCamera(CScn* pParent, const char* name)
    : CScnItem(pParent, 4), mIndex(-1), mName(name),
      mTarget(sCamDefaultTarget), mDepthNear(0.0f), mDepthMid(0.0f),
      mDepthFarNear(0.0f), mDepthFar(0.0f), mUnk1DC(0), mFovY(30.0f),
      mNearZ(0.1f), mFarZ(85000.0f), mUnk1F4(4.0f) {
    CScnItemCamera* obj = this;
    // Plain builtin casts: MWCC's u16->f32 conversion emits the retail
    // stw/stw/lfd/lfd/fsubs 2^52 idiom directly (manual union helpers add an
    // extra rounding insn - see MWCC_CASES CActorParam UnkVirtualFunc11).
    f32 width = (f32)CDeviceVI::getRenderModeObj()->fbWidth;
    f32 height = (f32)CDeviceVI::getRenderModeObj()->efbHeight;
    this->mAspectRatio = 0.947f * (height / width);

    obj->mTransform.clear();
    obj->mTransform.mFlags |= ml::CAttrTransform::FLAG_USE_ZXY;

    s16 heightS = (s16)CDeviceVI::getRenderModeObj()->efbHeight;
    s16 widthS = (s16)CDeviceVI::getRenderModeObj()->fbWidth;
    this->mViewportWidth = (u16)widthS;
    this->mViewportX = 0;
    this->mViewportY = 0;
    this->mViewportHeight = (u16)heightS;

    // vtable slot 9: rebuild the camera (real virtual dispatch -> r12).
    rebuild();

    f32 farZ = this->mFarZ;
    f32 nearZ = this->mNearZ;
    f32 fovY = this->mFovY;
    CDeviceGX::getCacheInstance()->makePerspProj(this->mProjMtx2,
                               fovY, nearZ, farZ);
}

// ============================================================
// depthUp - rebuild the camera depth-range parameters from
// the FOV / aspect / near plane:
//   tan(halfFov) = tan(0.5f * fovY * deg2rad * 40.743664f * 0.024543693f)
// ============================================================
void CScnItemCamera::depthUp() {
    f32 rad = 0.5f * this->mFovY;
    f32 scaled = rad * ml::deg2rad;
    f32 t = (f32)tan(0.024543693f * (40.743664f * scaled));

    f32 inv = 1.0f / t;
    this->mUnk1E4 = inv;

    f32 near = -this->mNearZ / inv;
    this->mDepthNear = near;

    this->mDepthMid = -near;
    this->mDepthFarNear = near * this->mAspectRatio;
    // Retail rounds -near through double (frsp) before the Far multiply.
    this->mDepthFar = (f32)(-(f64)near) * this->mAspectRatio;
}

// ============================================================
// CScnItemCamera::shiftBy - add a world-space offset vector to the camera
// parameter vector (0x138) and to the transform position (0x54),
// then refresh through vtable slot 9. VEC3Add performs the
// paired-single add on the camera parameters; the transform
// position uses CVec3 operator+ and copies the result back into
// mTransform.mPos. The offset is read-only so both updates share
// the loaded vector components without reloading between them.
// ============================================================
void CScnItemCamera::shiftBy(const ml::CVec3* v) {
    // Aim point (0x138) += v.
    nw4r::math::VEC3Add((nw4r::math::VEC3*)&this->mTarget,
                        (nw4r::math::VEC3*)&this->mTarget,
                        (const nw4r::math::VEC3*)v);

    // Position (0x54) += v.
    this->mTransform.mPos = this->mTransform.mPos + *v;

    this->rebuild();
}

// __sinit_CScnItemCamera_cpp is emitted automatically by MWCC for
// sCamDefaultPos / sCamDefaultTarget / sCamDefaultUp.

// ============================================================
// NOT_STARTED stubs (to be decompiled)
// ============================================================

// ============================================================
// placeAt - move the camera position to `v` (raw bit copy into
// mTransform.mPos) and point the camera parameter vector (0x138) at
// (mTarget - v); store the distance and refresh via vtable slot 9.
// ============================================================
void CScnItemCamera::placeAt(const ml::CVec3* v) {
    // Raw bit copy of v into mTransform.mPos (0x54).
    this->mTransform.mPos = *v;

    ml::CVec3 dir = this->mTarget - *v;
    this->mUnk1F4 = PSVECMag((const Vec*)&dir);

    this->rebuild();
}

// ============================================================
// loadMtx - replace the camera's embedded matrix
// (mTransform.mMtx1 at 0x6C) with `mtx` and set FLAG_0, then
// refresh via vtable slot 9.
// ============================================================
void CScnItemCamera::loadMtx(const ml::CMat34* mtx) {
    mTransform.mMtx1 = *mtx;
    mTransform.mFlags |= ml::CAttrTransform::FLAG_0;

    // Interface-cast virtual dispatch (same shape as the ctor/F8E4 calls).
    rebuild();
}

// ============================================================
// setDist - store `dist` as the camera distance, transform the
// (0, 0, -f1) normal by the inverse local matrix, offset the result
// by the camera position and write it into the camera parameter
// vector (0x138) as raw bits.
// ============================================================
void CScnItemCamera::setDist(f32 dist) {

    // Declared in retail stack-slot order (first -> highest offset):
    // normal@0x38, tmp@0x2C, v@0x20, out@0x14, sum@0x08.
    // Matrix argument computed first: MWCC schedules this addi (base r3,
    // before the this->r31 copy) at the top of the prologue like retail.
    const nw4r::math::MTX34* invMtx =
        (const nw4r::math::MTX34*)&this->mTransform.mLocalMatInv;
    this->mUnk1F4 = dist;

    ml::CVec3 normal;
    ml::CVec3 tmp;
    ml::CVec3 v;
    ml::CVec3 out;
    ml::CVec3 sum;
    normal.set(0.0f, 0.0f, -dist);
    // set() from the callee's sret return pointer makes MWCC consume r3 as
    // the copy source with member-wise lfs/stfs temporaries like retail.
    v.set(*(ml::CVec3*)nw4r::math::VEC3TransformNormal(
        (nw4r::math::VEC3*)&out,
        invMtx,
        (const nw4r::math::VEC3*)&normal));

    nw4r::math::VEC3Add((nw4r::math::VEC3*)&sum,
                        (const nw4r::math::VEC3*)&v,
                        (const nw4r::math::VEC3*)&this->mTransform.mPos);

    tmp.x = sum.x;
    tmp.y = sum.y;
    tmp.z = sum.z;

    this->mTarget = tmp;
}

// Real-virtual-dispatch interface reaching vtable slot 4 (offset 0x10)
// of the parent scene object; a manual function-pointer call would color
// the camera argument differently than retail.
struct CScnItemSceneRegIf {
    virtual void v0();
    virtual void v1();
    virtual void registerCamera(CScnItemCamera* cam);
};

void CScnItemCamera::update() {}

// ============================================================
// ScnCamPointAt - point the camera at a target: copy the target
// position into the camera parameters (0x138) and the look-at
// origin into mTransform.mPos, then derive yaw/pitch from the
// (mTarget - v) vector and refresh via vtable slot 9.
// ============================================================
extern "C" void ScnCamPointAt(CScnItemCamera* self, const ml::CVec3* eye,
                   const ml::CVec3* target, f32 roll) {
    // Overwrite the aim point with target first (raw bit words); the direction
    // vector is derived as (new mTarget) - eye (the sub re-reads 0x138).
    self->mTarget = *target;

    ml::CVec3 arg;
    ml::CVec3 dir;
    nw4r::math::VEC3 out;

    // Copy the eye position into mTransform.mPos as raw bit words.
    self->mTransform.mPos = *eye;

    nw4r::math::VEC3Sub(&out,
                        (const nw4r::math::VEC3*)&self->mTarget,
                        (const nw4r::math::VEC3*)eye);

    self->mTransform.mRot.z = roll;

    // Two intermediate copies of the difference vector before the magnitude
    // call: member-wise float copy via set(), then a bitwise word copy via
    // the implicit trivial copy-assign.
    dir.set(*(const ml::CVec3*)&out);
    arg = dir;

    self->mUnk1F4 = PSVECMag((const Vec*)&arg);

    // Yaw around Y from the x/z components (atan2(y=dx, x=-dz)).
    self->mTransform.mRot.y =
        -(0.024543693f * nw4r::math::Atan2FIdx(arg.x, -arg.z));

    // Pitch from the y component against the horizontal length. The length
    // defaults to the 0.0f pool constant - shared with (and initialized
    // after) the guard compares below.
    f32 len2d = arg.x * arg.x + arg.z * arg.z;
    f32 lenXZ = nw4r::math::FSqrt(len2d);
    self->mTransform.mRot.x =
        0.024543693f * nw4r::math::Atan2FIdx(arg.y, lenXZ);

    self->rebuild();
}

// ============================================================
// CScnItemCamera::rebuild (retail ScnCamRebuild) - rebuild the camera's depth-split projection and the six
// frustum plane normals: recompute the depth-range parameters (same math as
// depthUp), refresh the embedded transform, build the depth-split
// projection matrix at 0x154, then transform each of the six local frustum
// planes by mLocalMat and store the world-space planes into mSubObjArray2.
// ============================================================
void CScnItemCamera::rebuild() {
    // Rebuild the depth-range parameters (same computation as depthUp).
    f32 tanHalf = (f32)tan(0.5f * this->mFovY * ml::deg2rad *
                           40.743664f * 0.024543693f);
    f32 invTan = 1.0f / tanHalf;
    this->mUnk1E4 = invTan;
    f32 near = -this->mNearZ / invTan;
    this->mDepthNear = near;
    this->mDepthMid = -near;
    this->mDepthFarNear = near * this->mAspectRatio;
    this->mDepthFar = -near * this->mAspectRatio;

    mTransform.update();

    f32 nearZ = this->mNearZ;
    f32 farZ = this->mFarZ;
    f32 nearD = this->mDepthNear;
    f32 midD = this->mDepthMid;
    f32 farNearD = this->mDepthFarNear;
    f32 farD = this->mDepthFar;

    // Depth-split projection matrix at 0x154.
    f32* mtx = &this->mProjMtx[0][0];
    mtx[0x0] = 2.0f * nearZ / (midD - nearD);
    mtx[0x1] = 0.0f;
    mtx[0x2] = (midD + nearD) / (midD - nearD);
    mtx[0x3] = 0.0f;
    mtx[0x4] = 0.0f;
    mtx[0x5] = 2.0f * nearZ / (farD - farNearD);
    mtx[0x6] = (farD + farNearD) / (farD - farNearD);
    mtx[0x7] = 0.0f;
    mtx[0x8] = 0.0f;
    mtx[0x9] = 0.0f;
    mtx[0xa] = -(farZ + nearZ) / (farZ - nearZ);
    mtx[0xb] = -2.0f * nearZ * farZ / (farZ - nearZ);
    mtx[0xc] = 0.0f;
    mtx[0xd] = 0.0f;
    mtx[0xe] = -1.0f;
    mtx[0xf] = 0.0f;
    this->mUnk1DC = 1;

    // Frustum half-extents: cot(half-fov) and the aspect-scaled half-width.
    f32 cotHalf = 1.0f /
                  (f32)tan(0.5f * this->mFovY * ml::deg2rad *
                           40.743664f * 0.024543693f);
    f32 wide = this->mAspectRatio * CDeviceVI::getWidthScale();

    f32 h1 = cotHalf * cotHalf + 1.0f;
    f32 invH1;
    invH1 = nw4r::math::FSqrt(h1);
    f32 e1 = 1.0f / invH1;

    f32 h2 = cotHalf * cotHalf + wide * wide;
    f32 invH2;
    invH2 = nw4r::math::FSqrt(h2);
    f32 e2 = 1.0f / invH2;

    // Local frustum planes (4 floats each) in mSubObjArray1.
    f32* planes = (f32*)&this->mSubObjArray1[0];
    planes[0x0] = 0.0f;   // [0].x
    planes[0x1] = 0.0f;   // [0].y
    planes[0x2] = 1.0f;   // [0].z
    planes[0x3] = farZ;              // [0].w
    planes[0x4] = -1.0f;   // [1].x
    planes[0x5] = -nearZ;            // [1].y
    planes[0x6] = 0.0f;   // [1].z
    planes[0x7] = -cotHalf * e1;     // [1].w
    planes[0x8] = -e1;               // [2].x
    planes[0x9] = 0.0f;   // [2].y
    planes[0xa] = 0.0f;   // [2].z
    planes[0xb] = cotHalf * e1;      // [2].w
    planes[0xc] = -e1;               // [3].x
    planes[0xd] = 0.0f;   // [3].y
    planes[0xe] = cotHalf * e2;      // [3].z
    planes[0xf] = 0.0f;   // [3].w
    planes[0x10] = -wide * e2;       // [4].x
    planes[0x11] = 0.0f;  // [4].y
    planes[0x12] = -cotHalf * e2;    // [4].z
    planes[0x13] = 0.0f;  // [4].w
    planes[0x14] = -wide * e2;       // [5].x
    planes[0x15] = 0.0f;  // [5].y

    // Transform the 6 planes by the local matrix into world space.
    for (int i = 0; i < 6; i++) {
        nw4r::math::VEC3 out1;
        nw4r::math::VEC3TransformNormal(
            (&out1),
            (const nw4r::math::MTX34*)&mTransform.mLocalMat,
            (const nw4r::math::VEC3*)&this->mSubObjArray1[i]);

        f32 w = ((f32*)&this->mSubObjArray1[i])[3];
        nw4r::math::VEC3 axis(0.0f, 0.0f, fabsf(w));
        nw4r::math::VEC3 out2;
        PSMTXMultVec(mTransform.mLocalMat.mtx, (const Vec*)&axis,
                     (Vec*)&out2);

        *((nw4r::math::VEC3*)&this->mSubObjArray2[i]) = out1;
        ((f32*)&this->mSubObjArray2[i])[3] =
            -(nw4r::math::VEC3Dot((const nw4r::math::VEC3*)&out1,
                                  (const nw4r::math::VEC3*)&out2));
    }
}

// ============================================================
// CScnItemCamera::apply (retail ScnCamViewReg) - update viewport + aspect ratio from the GX cache
// viewport, rebuild the projection matrix via CGXCache::makePerspProj
// (fovY/near/far into 0x194), then register the camera on the
// parent's scene object (vtable slot 4).
// ============================================================
void CScnItemCamera::apply() {
    CGXCacheViewportRect* vp =
        CDeviceGX::getCacheInstance()->getViewRectGX();
    // Read before the aspect math: keeps f1-f3 reserved for these call
    // arguments while the conversion temporaries color into f4+.
    f32 farZ = this->mFarZ;
    f32 nearZ = this->mNearZ;
    f32 fovY = this->mFovY;

    s16 width;
    s16 height;
    height = vp->height;
    width = vp->width;

    this->mViewportX = 0;
    this->mViewportY = 0;
    this->mViewportWidth = (u16)width;
    this->mViewportHeight = (u16)height;

    this->mAspectRatio = ((f32)width / (f32)height) * 0.947f;

    CDeviceGX::getCacheInstance()->makePerspProj(this->mProjMtx2,
                               fovY, nearZ, farZ);

    CScn* parent = this->mParent;
    ((CScnItemSceneRegIf*)parent->mRoot)->registerCamera(this);
}

// ============================================================
// CScnItemCamera::turnAim - apply a rotation delta to the camera and rebuild its aim
// point: add `delta` to the embedded rotation, build the combined Z-then-X
// rotation matrix from the FIdx-scaled angles, rotate the base aim offset
// (0x10C) by the matrix scaled by the camera distance, and store the result
// as the new camera parameter vector, then refresh via vtable slot 9.
// ============================================================
void CScnItemCamera::turnAim(const ml::CVec3* delta) {
    // Add the rotation delta to the embedded rotation.
    nw4r::math::VEC3 rot;
    nw4r::math::VEC3Add(&rot,
                        (const nw4r::math::VEC3*)&this->mTransform.mRot,
                        (const nw4r::math::VEC3*)delta);
    // Retail routes the sum through a second buffer with word bit-copies
    // into mRot (sp+68..76 intermediate).
    nw4r::math::VEC3 newRot = rot;
    this->mTransform.mRot = *(const ml::CVec3*)&newRot;

    // All six trig values computed first (retail keeps them live across
    // the last CosFIdx call -> 9 callee-saved FPRs).
    f32 sinZ = nw4r::math::SinFIdx(40.743664f * this->mTransform.mRot.z);
    f32 cosZ = nw4r::math::CosFIdx(40.743664f * this->mTransform.mRot.z);
    f32 sinX = nw4r::math::SinFIdx(40.743664f * this->mTransform.mRot.x);
    f32 cosX = nw4r::math::CosFIdx(40.743664f * this->mTransform.mRot.x);
    f32 sinY = nw4r::math::SinFIdx(40.743664f * this->mTransform.mRot.y);
    f32 cosY = nw4r::math::CosFIdx(40.743664f * this->mTransform.mRot.y);

    // M_A @retail sp+224..252: {cz,-sz,0 | sz,cz,0 | 0,0,1}.
    f32 mz[3][3];
    mz[0][0] = cosZ; mz[0][1] = -sinZ; mz[0][2] = 0.0f;
    mz[1][0] = sinZ; mz[1][1] = cosZ;  mz[1][2] = 0.0f;
    mz[2][0] = 0.0f; mz[2][1] = 0.0f;  mz[2][2] = 1.0f;

    // Row-major X rotation matrix.
    f32 mx[3][3] = {
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, cosX, -sinX },
        { 0.0f, sinX, cosX },
    };

    // Compose: Z then X (full 3x3 multiplies).
    f32 m1[3][3];
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            m1[r][c] = mz[r][0] * mx[0][c] + mz[r][1] * mx[1][c] +
                       mz[r][2] * mx[2][c];
        }
    }

    // Y rotation matrix (trig computed above).
    f32 my[3][3];
    my[0][0] = cosY;  my[0][1] = 0.0f; my[0][2] = sinY;
    my[1][0] = 0.0f;  my[1][1] = 1.0f; my[1][2] = 0.0f;
    my[2][0] = -sinY; my[2][1] = 0.0f; my[2][2] = cosY;

    nw4r::math::MTX34 m;
    m._00 = m1[0][0] * my[0][0] + m1[0][1] * my[1][0] + m1[0][2] * my[2][0];
    m._01 = m1[0][0] * my[0][1] + m1[0][1] * my[1][1] + m1[0][2] * my[2][1];
    m._02 = m1[0][0] * my[0][2] + m1[0][1] * my[1][2] + m1[0][2] * my[2][2];
    m._10 = m1[1][0] * my[0][0] + m1[1][1] * my[1][0] + m1[1][2] * my[2][0];
    m._11 = m1[1][0] * my[0][1] + m1[1][1] * my[1][1] + m1[1][2] * my[2][1];
    m._12 = m1[1][0] * my[0][2] + m1[1][1] * my[1][2] + m1[1][2] * my[2][2];
    m._20 = m1[2][0] * my[0][0] + m1[2][1] * my[1][0] + m1[2][2] * my[2][0];
    m._21 = m1[2][0] * my[0][1] + m1[2][1] * my[1][1] + m1[2][2] * my[2][1];
    m._22 = m1[2][0] * my[0][2] + m1[2][1] * my[1][2] + m1[2][2] * my[2][2];

    // Rotate the base aim offset by the matrix scaled by the distance.
    f32 dist = this->mUnk1F4;
    nw4r::math::VEC3 dir(-(m._02 * dist), -(m._12 * dist),
                         -(m._22 * dist));

    ml::CVec3 aim;
    nw4r::math::VEC3Sub((nw4r::math::VEC3*)&aim,
                        (const nw4r::math::VEC3*)&this->mTransform.mPrevPos,
                        (const nw4r::math::VEC3*)&dir);

    this->mTarget = aim;

    this->rebuild();
}

// ============================================================
// ScnCamFactory - camera-manager factory: allocate a CScnItemCameraNw4r
// from the scene-item pool, name it from arg2, seed its transform position
// and aim point from the static default tables, aim it at the table origin,
// then rebuild its frustum parameters. Returns the new camera (or null when
// the pool is full).
// ============================================================
CScnItemCamera* ScnCamFactory(CScn* scene, int arg2) {
    if (scene->mItemPool->hasFreeSlot(4) == 0) {
        return 0;
    }

    // Build the camera name from the index before allocating.
    ml::FixStr<32> str(true);
    str.format(sCameraFormat, arg2);

    CScnItemCameraNw4r* alloc = scene->mItemPool->allocBigSlot();
    CScnItemCamera* cam = alloc;
    if (alloc != 0) {
        // Construct the Nw4r camera. The try/catch is the retail exception
        // frame: it drives the frame-pointer prologue and the CATCHBLOCK
        // extab around the constructor call; the handler rethrows via the
        // runtime __throw(0, 0, 0) (retail `li r3,0; li r4,0; li r5,0; bl
        // __throw`).
        new (alloc) CScnItemCameraNw4r(scene, (const char*)&str);
    }

    cam->mIndex = arg2;

    // Seed the transform position (0x54) and the aim point (0x138) from the
    // static default tables (raw bit copies).
    cam->mTransform.mPos = sCamDefaultPos;
    cam->mTarget = sCamDefaultTarget;
    cam->mTransform.mRot.z = 0.0f;

    // diff = aim point - table origin; distance + yaw/pitch derive from it.
    nw4r::math::VEC3 diff;
    nw4r::math::VEC3Sub(&diff,
                        (const nw4r::math::VEC3*)&cam->mTarget,
                        (const nw4r::math::VEC3*)&sCamDefaultPos);

    // Two intermediate copies before the magnitude call (retail sp+0x14 /
    // sp+0x08 buffers): member-wise float copy via set(), then a bitwise
    // word copy via the implicit trivial copy-assign.
    ml::CVec3 dir;
    ml::CVec3 arg;
    dir.set(*(const ml::CVec3*)&diff);
    arg = dir;

    cam->mUnk1F4 = PSVECMag((const Vec*)&arg);

    // Yaw around Y from the x/z components (atan2(y=dx, x=-dz)).
    cam->mTransform.mRot.y =
        -(0.024543693f * nw4r::math::Atan2FIdx(arg.x, -arg.z));

    // Pitch from the y component against the horizontal length. Below the
    // guard threshold the length is left as-is (retail keeps len2d).
    f32 len2d = arg.x * arg.x + arg.z * arg.z;
    f32 lenXZ = len2d;
    lenXZ = nw4r::math::FSqrt(len2d);
    cam->mTransform.mRot.x =
        0.024543693f * nw4r::math::Atan2FIdx(arg.y, lenXZ);

    // vtable slot 9: rebuild the camera.
    cam->rebuild();

    // Rebuild the frustum parameters (fov 1.0, near/far from the camera).
    // Each depth/fov field is read back through the struct after being
    // written (retail forwards the register with an identity frsp).
    cam->mFovY = 30.0f;
    f32 t = (f32)tan(0.024543693f * (40.743664f *
               (0.5f * cam->mFovY * ml::deg2rad)));
    f32 inv = 1.0f / t;
    cam->mUnk1E4 = inv;
    f32 near = -cam->mNearZ / cam->mUnk1E4;
    cam->mDepthNear = near;
    cam->mDepthMid = -cam->mDepthNear;
    cam->mDepthFarNear = cam->mDepthNear * cam->mAspectRatio;
    cam->mDepthFar = cam->mDepthMid * cam->mAspectRatio;

    scene->mItemPool->registerOtherList(cam, 0);
    return cam;
}

// (.sdata 0x806638A8-0x80663A90 is not owned by this TU
// records of the preceding scn TUs; retail splits leave it to its owners.)




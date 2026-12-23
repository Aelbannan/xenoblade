// Camera of a scene: position, view volume and projection.

#include <monolib/scn/CScnItemCamera.hpp>
#include "monolib/scn/CScnItemPool.hpp"
#include <monolib/scn/CScn.hpp>
#include <monolib/scn/CScnRoot.hpp>
#include <monolib/device/CDeviceGX.hpp>
#include <monolib/device/CDeviceVI.hpp>
#include <monolib/util/FixStr.hpp>
#include <nw4r/math.h>
#include <nw4r/db/db_assert.h>
#include <math.h>
#include <string.h>
#include <new>
#include <monolib/scn/CScnItemCameraNw4r.hpp>

// Static camera default-parameter vectors initialized by __sinit_CScnItemCamera_cpp (.bss).
static ml::CVec3 sCamDefaultPos(0.0f, 4.0f, 20.0f);
static ml::CVec3 sCamDefaultTarget(0.0f, 0.0f, 0.0f);
static ml::CVec3 sCamDefaultUp(0.0f, 0.0f, 1.0f);

CScnItemCamera::CScnItemCamera(CScn* pParent, const char* name)
    : CScnItem(pParent, 4), mIndex(-1), mName(name),
      mTarget(sCamDefaultTarget), mLeft(0.0f), mRight(0.0f),
      mBottom(0.0f), mTop(0.0f), mUnk1DC(0), mFovY(30.0f),
      mNearZ(0.1f), mFarZ(85000.0f), mUnk1F4(4.0f) {
    f32 width = CDeviceVI::getRenderModeObj()->fbWidth;
    f32 height = CDeviceVI::getRenderModeObj()->efbHeight;
    mAspectRatio = 0.947f * (height / width);

    mTransform.clear();
    mTransform.mFlags |= ml::CAttrTransform::FLAG_USE_ZXY;

    s16 viewHeight = CDeviceVI::getRenderModeObj()->efbHeight;
    s16 viewWidth = CDeviceVI::getRenderModeObj()->fbWidth;
    mViewportWidth = viewWidth;
    mViewportX = 0;
    mViewportY = 0;
    mViewportHeight = viewHeight;

    rebuild();

    f32 farZ = mFarZ;
    f32 nearZ = mNearZ;
    f32 fovY = mFovY;
    CDeviceGX::getCacheInstance()->makePerspProj(mProjMtx2, fovY, nearZ, farZ);
}

CScnItemCamera::~CScnItemCamera() {}

// View volume at the near plane, from the field of view and the aspect ratio.
void CScnItemCamera::depthUp() {
    f32 rad = 0.5f * this->mFovY;
    f32 scaled = rad * ml::deg2rad;
    f32 t = (f32)tan(0.024543693f * (40.743664f * scaled));

    mUnk1E4 = 1.0f / t;
    mLeft = -mNearZ / mUnk1E4;
    mRight = -mLeft;
    mBottom = mLeft * mAspectRatio;
    mTop = mRight * mAspectRatio;
}

// Off-centre perspective matrix for the view volume edges at the near plane.
static inline void setFrustum(Mtx44 m, f32 top, f32 bottom, f32 left, f32 right, f32 nearZ, f32 farZ) {
    m[0][0] = 2.0f * nearZ / (right - left);
    m[0][1] = 0.0f;
    m[0][2] = (right + left) / (right - left);
    m[0][3] = 0.0f;
    m[1][0] = 0.0f;
    m[1][1] = 2.0f * nearZ / (top - bottom);
    m[1][2] = (top + bottom) / (top - bottom);
    m[1][3] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = -(farZ + nearZ) / (farZ - nearZ);
    m[2][3] = -2.0f * nearZ * farZ / (farZ - nearZ);
    m[3][0] = 0.0f;
    m[3][1] = 0.0f;
    m[3][2] = -1.0f;
    m[3][3] = 0.0f;
}

// Rebuilds everything derived from the parameters: the view volume, the transform, the
// projection matrix and the six planes in camera and world space.
void CScnItemCamera::rebuild() {
    depthUp();
    mTransform.update();

    setFrustum(mProjMtx, mTop, mBottom, mLeft, mRight, mNearZ, mFarZ);
    mUnk1DC = 1;

    f32 fovY = mFovY;
    f32 cot = 1.0f / nw4r::math::TanRad(0.5f * (fovY * ml::deg2rad));
    f32 aspect = getAspectRatio() * CDeviceVI::getWidthScale();
    f32 scaleY = 1.0f / nw4r::math::FSqrt(cot * cot + 1.0f);
    f32 scaleX = 1.0f / nw4r::math::FSqrt(cot * cot + aspect * aspect);

    mLocalPlanes[0].set(0.0f, 0.0f, 1.0f, mFarZ);
    mLocalPlanes[1].set(0.0f, 0.0f, -1.0f, -mNearZ);
    mLocalPlanes[2].set(0.0f, -cot * scaleY, -scaleY, 0.0f);
    mLocalPlanes[3].set(0.0f, cot * scaleY, -scaleY, 0.0f);
    mLocalPlanes[4].set(cot * scaleX, 0.0f, -aspect * scaleX, 0.0f);
    mLocalPlanes[5].set(-cot * scaleX, 0.0f, -aspect * scaleX, 0.0f);

    for (u32 i = 0; i < 6; i++) {
        mPlanes[i].set(getLocalMtx() * ml::CVec3(0.0f, 0.0f, ml::math::abs(mLocalPlanes[i].mDist)),
                       getLocalMtx().rotate(mLocalPlanes[i].mNormal));
    }
}

// Places the camera at `eye` looking at `target`, with the given roll angle.
void ScnCamPointAt(CScnItemCamera* self, const ml::CVec3& eye,
                   const ml::CVec3& target, f32 roll) {
    self->mTransform.mPos = eye;
    self->mTarget = target;
    self->mTransform.mRot.z = roll;

    ml::CVec3 arg;
    arg = self->mTarget - eye;
    self->mUnk1F4 = arg.length();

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

// Moves the camera and its target.
void CScnItemCamera::shiftBy(const ml::CVec3* v) {
    nw4r::math::VEC3Add((nw4r::math::VEC3*)&this->mTarget,
                        (nw4r::math::VEC3*)&this->mTarget,
                        (const nw4r::math::VEC3*)v);

    this->mTransform.mPos = this->mTransform.mPos + *v;

    this->rebuild();
}

// Turns the camera about its position and moves the target along.
void CScnItemCamera::turnAim(const ml::CVec3* delta) {
    mTransform.mRot = mTransform.mRot + *delta;

    ml::CMat33 rot;
    rot.setRotZXY(mTransform.mRot);
    mTarget = mTransform.mPrevPos - rot.rotate(ml::CVec3(0.0f, 0.0f, getDist()));

    rebuild();
}

// Moves the camera; the target stays.
void CScnItemCamera::placeAt(const ml::CVec3* v) {
    this->mTransform.mPos = *v;

    ml::CVec3 dir = this->mTarget - *v;
    this->mUnk1F4 = PSVECMag((const Vec*)&dir);

    this->rebuild();
}

// Takes the position and rotation from a matrix.
void CScnItemCamera::loadMtx(const ml::CMat34* mtx) {
    mTransform.mMtx1 = *mtx;
    mTransform.mFlags |= ml::CAttrTransform::FLAG_0;

    rebuild();
}

// Moves the target to `dist` along the view direction.
void CScnItemCamera::setDist(f32 dist) {
    mUnk1F4 = dist;

    ml::CVec3 dir(0.0f, 0.0f, -dist);
    mTarget = getLocalMtxInv().rotate(dir) + mTransform.mPos;
}

// Takes the viewport from the GX cache, updates the projection matrix and registers the
// camera with the scene root.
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

    mParent->getRoot()->ApplyCamera(this);
}

void CScnItemCamera::update() {}

// Creates camera `index` in the scene pool; NULL when the pool is full.
CScnItemCamera* ScnCamFactory(CScn* scene, int index) {
    if (scene->mItemPool->hasFreeSlot(4) == 0) {
        return 0;
    }

    ml::FixStr<32> name(true);
    name.format("Camera%d", index);

    CScnItemCamera* camera = new (scene->mItemPool->allocBigSlot()) CScnItemCameraNw4r(scene, name.c_str());
    camera->mIndex = index;
    ScnCamPointAt(camera, sCamDefaultPos, sCamDefaultTarget, 0.0f);
    camera->setFovY(30.0f);

    scene->mItemPool->registerOtherList(camera, 0);
    return camera;
}

// Translation unit: monolib/src/scn/CScnItemCameraNw4r
// CScnItemCameraNw4r - scene item camera with an nw4r frustum. Its vtable
// makes this the first TU to emit the weak CScnItem::calcView/getResData and
// CScnItemCamera::getName copies.

#include <monolib/scn/CScnItemCameraNw4r.hpp>
#include <monolib/device/CDeviceVI.hpp>

CScnItemCameraNw4r::CScnItemCameraNw4r(CScn* pParent, const char* name)
    : CScnItemCamera(pParent, name) {}

CScnItemCameraNw4r::~CScnItemCameraNw4r() {}

// Rebuild the base camera, then the nw4r frustum from its projection.
void CScnItemCameraNw4r::rebuild() {
    CScnItemCamera::rebuild();
    f32 farZ = mFarZ;
    f32 nearZ = mNearZ;
    f32 aspect = mAspectRatio;
    f32 fovY = mFovY;
    mFrustum.Set(fovY, aspect * CDeviceVI::getWidthScale(), nearZ, farZ,
                 *mTransform.mLocalMatInv);
}

// Register the view in the base camera, then refresh the nw4r frustum.
void CScnItemCameraNw4r::apply() {
    CScnItemCamera::apply();
    f32 farZ = mFarZ;
    f32 nearZ = mNearZ;
    f32 aspect = mAspectRatio;
    f32 fovY = mFovY;
    mFrustum.Set(fovY, aspect * CDeviceVI::getWidthScale(), nearZ, farZ,
                 *mTransform.mLocalMatInv);
}

bool CScnItemCameraNw4r::testSphere(const void* sphere) {
    return mFrustum.IntersectSphere(static_cast<const nw4r::math::SPHERE*>(sphere));
}

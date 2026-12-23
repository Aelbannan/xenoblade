#pragma once

#include <types.h>
#include <monolib/math.hpp>
#include <monolib/scn/CScnItem.hpp>
#include <monolib/util/FixStr.hpp>

/**
 * Frustum-plane slot stored in the two camera arrays (0x10 bytes).
 * Its empty ctor and dtor are the inline functions MWCC hands to
 * __construct_array / __destroy_arr (emitted right after the camera ctor).
 */
struct CScnItemCameraSubObj {
    CScnItemCameraSubObj() {}
    ~CScnItemCameraSubObj() {}

    u8 data[0x10];
};

/**
 * CScnItemCamera - Scene item camera (size: 0x2B8)
 *
 * Camera item within the scene graph. Manages camera parameters,
 * viewport settings, and two arrays of frustum-plane slots.
 *
 * Vtable: __vt__14CScnItemCamera (emitted here; ~CScnItemCamera is the key function).
 * testSphere (0x20) is pure: retail leaves the slot 0.
 */
class CScnItemCamera;

// Projects world-space `pos` through `item` into screen space (x/y in pixels);
// FALSE (and out = -500) when the point is in front of the near plane.
// Defined in monolib/src/scn/CScnCameraMan.cpp.
BOOL CamMan_ProjectToScreen(ml::CVec3* out, CScnItemCamera* item, nw4r::math::VEC3* pos);

class CScnItemCamera : public CScnItem {
public:
    CScnItemCamera(CScn* pParent, const char* name);
    virtual ~CScnItemCamera();

    virtual void update();                          // 0x0C (empty)
    virtual void apply();                           // 0x14 (retail ScnCamViewReg)
    virtual const char* getName() { return mName.c_str(); } // 0x18
    virtual bool testSphere(const void* sphere) = 0; // 0x20
    virtual void rebuild();                         // 0x24 (retail ScnCamRebuild)

    void shiftBy(const ml::CVec3* v);
    void turnAim(const ml::CVec3* delta);
    void depthUp();
    void placeAt(const ml::CVec3* v);
    void loadMtx(const ml::CMat34* mtx);
    void setDist(f32 dist);

    f32 getFovY() const { return mFovY; }
    void setFovY(f32 fovY) {
        mFovY = fovY;
        depthUp();
    }
    ml::CMat34& getLocalMtx() { return mTransform.mLocalMat; }

    // CamMan_ProjectToScreen with this camera. Inlined in retail: the menus
    // take the point's address before the camera's.
    BOOL projectToScreen(ml::CVec3& out, ml::CVec3 pos) { return CamMan_ProjectToScreen(&out, this, pos); }

    s32 mIndex;                                  // 0x0C = -1
    ml::FixStr<64> mName;                        // 0x10 - name (length at 0x50)

    ml::CAttrTransform mTransform;               // 0x54 - embedded transform (0xE0 bytes)
    // mTransform.mFlags at 0x134: init 0, then ORed with FLAG_USE_ZXY (0x8)

    // Camera depth/range parameters (0x138-0x154)
    ml::CVec3 mTarget;                           // 0x138 - look-at target point
    f32 mDepthNear;                              // 0x144
    f32 mDepthMid;                               // 0x148
    f32 mDepthFarNear;                           // 0x14C
    f32 mDepthFar;                               // 0x150

    // Projection matrices written by CGXCache::makePerspProj (0x154-0x1D4)
    f32 mProjMtx[4][4];                          // 0x154 - depth-split projection matrix
    f32 mProjMtx2[4][4];                         // 0x194 - projection matrix (MTX44)

    // Viewport dimensions
    u16 mViewportX;                              // 0x1D4 = 0
    u16 mViewportY;                              // 0x1D6 = 0
    u16 mViewportWidth;                          // 0x1D8 - from getRenderModeObj
    u16 mViewportHeight;                         // 0x1DA - from getRenderModeObj
    u8 mUnk1DC;                                  // 0x1DC = 0

    u8 pad_1DD[3];                               // alignment

    f32 mFovY;                                   // 0x1E0 - vertical FOV
    f32 mUnk1E4;                                 // 0x1E4 - E / tan(half FOV)
    f32 mAspectRatio;                            // 0x1E8 - computed aspect ratio
    f32 mNearZ;                                  // 0x1EC
    f32 mFarZ;                                   // 0x1F0
    f32 mUnk1F4;                                 // 0x1F4

    CScnItemCameraSubObj mSubObjArray1[6];       // 0x1F8
    CScnItemCameraSubObj mSubObjArray2[6];       // 0x258
    // end: 0x2B8
};

// Places the camera at `eye` looking at `target`, with the given roll angle.
void ScnCamPointAt(CScnItemCamera* camera, const ml::CVec3& eye, const ml::CVec3& target, f32 roll);

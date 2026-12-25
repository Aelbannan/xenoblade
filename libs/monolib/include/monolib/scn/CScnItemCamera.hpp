#pragma once

#include <types.h>
#include <monolib/math.hpp>
#include <monolib/scn/CScnItem.hpp>
#include <monolib/scn/code_8049F680.hpp>
#include <monolib/util/FixStr.hpp>

/**
 * Plane of the view volume (0x10 bytes).
 * Its empty ctor and dtor are the inline functions MWCC hands to
 * __construct_array / __destroy_arr (emitted right after the camera ctor).
 */
struct CScnItemCameraSubObj : public ml::CPlane {
    CScnItemCameraSubObj() {}
    ~CScnItemCameraSubObj() {}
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
    f32 getAspectRatio() const { return mAspectRatio; }
    void setFovY(f32 fovY) {
        mFovY = fovY;
        depthUp();
    }
    void setNearFar(f32 nearZ, f32 farZ) {
        mNearZ = nearZ;
        mFarZ = farZ;
        depthUp();
    }
    f32 getDist() const { return mUnk1F4; }
    // Position of the last update.
    ml::CVec3* getPrevPos() { return mTransform.getPrevPos(); }
    ml::CMat34& getLocalMtx() { return mTransform.mLocalMat; }
    const ml::CMat34& getLocalMtxInv() const { return mTransform.mLocalMatInv; }

    // CamMan_ProjectToScreen with this camera. Inlined in retail: the menus
    // take the point's address before the camera's.
    BOOL projectToScreen(ml::CVec3& out, ml::CVec3 pos) { return CamMan_ProjectToScreen(&out, this, pos); }

    s32 mIndex;                                  // 0x0C = -1
    ml::FixStr<64> mName;                        // 0x10 - name (length at 0x50)

    ml::CAttrTransform mTransform;               // 0x54 - embedded transform (0xE0 bytes)
    // mTransform.mFlags at 0x134: init 0, then ORed with FLAG_USE_ZXY (0x8)

    // Camera depth/range parameters (0x138-0x154)
    ml::CVec3 mTarget;                           // 0x138 - look-at target point
    f32 mLeft;                              // 0x144
    f32 mRight;                               // 0x148
    f32 mBottom;                           // 0x14C
    f32 mTop;                               // 0x150

    // Projection matrices written by CGXCache::makePerspProj (0x154-0x1D4)
    ml::CMat44 mProjMtx;                         // 0x154 - depth-split projection matrix
    ml::CMat44 mProjMtx2;                        // 0x194 - projection matrix (MTX44)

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

    CScnItemCameraSubObj mLocalPlanes[6];        // 0x1F8 - view volume, camera space
    CScnItemCameraSubObj mPlanes[6];             // 0x258 - view volume, world space
    // end: 0x2B8
};

// Places the camera at `eye` looking at `target`, with the given roll angle.
void ScnCamPointAt(CScnItemCamera* camera, const ml::CVec3& eye, const ml::CVec3& target, f32 roll);

#pragma once

/**
 * @file CREvtCamera.hpp
 * CREvtCamera -- realtime event camera class.
 *
 * Class hierarchy (namespace cf):
 *   cf::CREvtObj  (vtable 0x80532320, size 0x14)
 *   +-- CREvtCamera  (vtable 0x80531CE8, size 0x448)
 *
 * A global singleton pointer is stored in CREvtCamera::sInstance.
 */

#include <types.h>
#include "kyoshin/realtimeevt/CREvtRecord.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"


namespace nw4r {
namespace g3d {
struct ChrAnmResult;
struct ResFileData;
}
} // namespace nw4r::g3d

namespace cf {

// Realtime event camera (RTTI name "cf::CREvtCamera").
// Derives from cf::CREvtObj (type 0); size 0x448.
class CREvtCamera : public CREvtObj {
public:
    CREvtCamera(CREvtCameraParam* param);
    virtual ~CREvtCamera();
    static CREvtCamera* sInstance;
    virtual void start();  // loads the camera model
    virtual void releasePrevAnim();
    virtual CScnItemModel* getModel();
    virtual void updateFrame();  // per-frame update from the scene model animation
    void setupEvent(nw4r::g3d::ResFileData* eventData, const EvtSeqCamBind* bind);

    bool isLodHidden(s16 lodId) {
        for (s32 j = 0; j < (s32)mHiddenLodCount; j++) {
            if (mHiddenLods[j] == lodId) {
                return true;
            }
        }
        return false;
    }

    static void hideLods(int hide);
    static void showLods();
    // State of the running event's camera (0 when no event runs).
    static u32 hasNoEnvLight();
    static u32 followsEvent();
    static u32 isMonochrome();
    static u32 hidesMpf();
    static u32 hidesMpfPaint();

    // The model has two nodes: "Cam" is the camera's matrix, the other one holds the near plane, the far
    // plane and the field of view in its translation. The animation also has integer curves; the members
    // that take them are named after the curves "Monochrome", "MonoRGB", "envLGT", "HideMPF", "HideLOD"
    // and "ShowLOD".
    /* 0x14 */ u32 mField14;                  // always 0
    /* 0x18 */ CREvtCameraParam* mParam;      // the camera's sequence record
    /* 0x1C */ CScnItemModel* mModel;
    /* 0x20 */ CScnItemAnim* mAnim;           // animation of the step
    /* 0x24 */ CScnItemAnim* mPrevAnim;       // the one of the step before, kept until releasePrevAnim
    /* 0x28 */ ml::CMat34 mCamAttr;
    /* 0x58 */ ml::CMat34 mCamMtx;
    /* 0x88 */ const EvtSeqCamBind* mBind;    // the step's bind entry
    /* 0x8C */ f32 mFov;
    /* 0x90 */ nw4r::math::MTX34* mCamAttrNode;
    /* 0x94 */ nw4r::math::MTX34* mCamNode;
    /* 0x98 */ s32 mMonochrome;
    /* 0x9C */ s32 mMonoRgb;
    /* 0xA0 */ s32 mEnvLight;
    /* 0xA4 */ u8 mHasMatrix;                 // the animation has set the matrices
    /* 0xA5 */ u8 mFollowsEvent;              // the bind entry's mFlags
    /* 0xA6 */ s16 mHideLods[128];            // LOD object ids
    /* 0x1A6 */ s16 mShowLods[128];
    /* 0x2A8 */ u32 mHideLodCount;
    /* 0x2AC */ u32 mShowLodCount;
    /* 0x2B0 */ s32 mHideMpf;                 // 1 or 2
    // The LOD objects CREvtCamera::hideLods has hidden, and whether each was visible before.
    /* 0x2B4 */ u8 mLodWasVisible[128];
    /* 0x334 */ s16 mHiddenLods[128];
    /* 0x434 */ u32 mHiddenLodCount;
    /* 0x438 */ u8 mLodsHidden;
    /* 0x43C */ s32 mAnimLength;
    /* 0x440 */ f32 mNearZ;
    /* 0x444 */ f32 mFarZ;
};

} // namespace cf


using cf::CREvtCamera;


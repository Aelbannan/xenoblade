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
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"

// Minimal view of cf::CTaskREvent (instance returned by evtGetManagerAddr) --
// only the 0x1B8 flag word is accessed from this TU.
struct CREvtCamTaskEvent {
    u8 pad[0x1B8];
    u32 field_1B8;
};

// Scene model object stored in CREvtCamera::mField1C (created by
// Scn_SetupAnim) is a CScnItemModel: slot 0x3C is vfunc3C (animation handle
// by name) and +0x7A8 is flags7A8. Call sites use CScnItemModel directly;
// no TU-local view is emitted.

// Camera object returned by CScn::findCamera (camera state block).
struct CREvtCamObj {
    u8 field_0x0[0x1E0];
    f32 field_0x1E0;
    u8 field_0x1E4[0x1EC - 0x1E4];
    f32 field_0x1EC;
    f32 field_0x1F0;
};

namespace nw4r {
namespace g3d {
struct ChrAnmResult;
struct ResFileData;
}
} // namespace nw4r::g3d

namespace cf {

// CREvtCamera - realtime event camera (RTTI name "cf::CREvtCamera").
// Derives from cf::CREvtObj (type 0); vtable at 0x80531CE8; size 0x448.
class CREvtCamera : public CREvtObj {
public:
    CREvtCamera(CREvtRecord* param);
    virtual ~CREvtCamera();
    static CREvtCamera* sInstance;
    virtual void vfunc_04();  // load the camera scene model ("Cam"/"Cam2" handles)
    virtual void vfunc_08();  // release the animation handle at +0x24
    virtual CScnItemModel* vfunc_0C();   // returns the scene model (mField1C)
    virtual void vfunc_1C();  // per-frame update from the scene model animation
    void setupEvent(nw4r::g3d::ResFileData* eventData, EvtSeqCamBind* bind);

    bool hasRegisteredTask(s16 taskID) const {
        for (s32 j = 0; j < (s32)mTaskCount434; j++) {
            if (mTaskArray334[j] == taskID) {
                return true;
            }
        }
        return false;
    }

    // +0x14: unknown (always 0)
    u32 mField14;
    // +0x18: the camera's sequence record (constructor parameter)
    CREvtRecord* mField18;
    // +0x1C: pointer to a scene/model object (loaded by REvtCam_SetupSceneModel)
    CScnItemModel* mField1C;
    // +0x20: pointer to something (freed in destructor)
    u32 mField20;
    // +0x24: pointer to something (freed in REvtCam_ClearAnimHandle)
    u32 mField24;

    // +0x28: first 3x4 matrix (MTX34)
    f32 mMatrix28[3][4];
    // +0x58: second 3x4 matrix (MTX34)
    f32 mMatrix58[3][4];

    // +0x88: the step's camera bind entry (set in setupEvent)
    EvtSeqCamBind* mField88;
    f32 mField8C;
    // +0x90: scene-item handle (set by REvtCam_SetupSceneModel)
    u32 mField90;
    // +0x94: scene-item handle (set by REvtCam_SetupSceneModel)
    u32 mField94;
    // +0x98: task-related counter/flag
    u32 mField98;
    // +0x9C: task-related counter/flag
    u32 mField9C;
    // +0xA0: task-related counter/flag
    u32 mFieldA0;
    // +0xA4: byte flag (set to 0/1)
    u8 mFieldA4;
    // +0xA5: byte flag (set in setupEvent)
    u8 mFieldA5;

    // +0xA6: array of short task IDs (count at mTaskCount2A8)
    s16 mTaskArrayA6[128];
    // +0x1A6: array of short task IDs (count at mTaskCount2AC)
    s16 mTaskArray1A6[128];

    // +0x2A8: count for mTaskArrayA6
    u32 mTaskCount2A8;
    // +0x2AC: count for mTaskArray1A6
    u32 mTaskCount2AC;
    // +0x2B0: some state/counter (checked against 1 and 2)
    u32 mField2B0;

    // +0x2B4: per-task flag byte array (indexed by mTaskCount434,
    //         associated with mTaskArray334)
    u8 mFlagArray2B4[128];
    // +0x334: array of short task IDs (count at mTaskCount434)
    s16 mTaskArray334[128];

    // +0x434: count for mTaskArray334 / mFlagArray2B4
    u32 mTaskCount434;
    // +0x438: byte flag (set to 0/1)
    u8 mField438;

    // +0x43C: some integer (initialized to -1)
    s32 mField43C;
    f32 mField440;
    f32 mField444;

};

} // namespace cf

using cf::CREvtCamera;


// Retail data symbols referenced by this TU (imports; global-scope externs are
// unmangled by MWCC, so no extern "C" is needed here).
// +0x00: "CamEvent" string pool (offsets used as sub-string names)
extern const char lbl_eu_805036D8[];
// Default floats (camera fov / player fields)
// Double constant used by the manual u32->f64 bit trick in REvtCam_UpdateFromAnim
// (0x4330000080000000).
extern f64 lbl_eu_806678B8;

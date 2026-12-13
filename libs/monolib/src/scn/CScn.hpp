#pragma once

#include <types.h>
#include "libs/monolib/src/scn/CScnFrame.hpp"

// Local helpers shared by CScn.cpp matching targets.
// NOTE: this header is included by explicit path ("libs/monolib/src/scn/CScn.hpp"),
// separate from the public monolib/scn/CScn.hpp.


// The canonical CScn class (and ScnRenderCB) lives in
// the public monolib/scn/CScn.hpp; this header only adds CScn-TU helpers.
#include "monolib/scn/CScn.hpp"

// View of the CScn+0x88 subobject's vtable slot 0 (the destructor entry),
// invoked as a plain virtual so the flag register matches retail (r4=1).
struct ScnSubDtor {
    virtual void dtorSlot(int flag);
};

// Generic subsystem handle released by CScn::Term(): first virtual slot
// (vt+8) called with flag=1.
struct ScnTermRelease {
    virtual void release(int flag);
};

class CView;

// CamMan_SyncCameraToView / CamMan_GetViewThread are CScnCameraMan members
// (libs/monolib/src/scn/CScnCameraMan.hpp), called through CScn::mCamWork.
extern "C" CScnItemModel* simFwdAnimSetup102(CScn* scene, nw4r::g3d::ResFileData* data, s32 param, u32 enable, int index);
extern "C" CScnItemModel* simFwdAnimReset(CScn* scene, nw4r::g3d::ResFileData* data, u32 param);
extern "C" CScnItemAnim* __ct__8049E710(CScn* scene, nw4r::g3d::ResFileData* data, const char* name);
// The former flat imports CamMan_SwapViewParam_AED4, CamMan_FindItemA_B158,
// CamMan_FindViewItemA and CamMan_FindViewItemB are real CScnCameraMan members
// (libs/monolib/src/scn/CScnCameraMan.hpp); the scene-API wrappers in CScn.cpp
// call the members through mCamWork directly.

// Camera-item payload block copied by Scn_CopyCamProjMatrix: the 64-byte projection
// matrix (MTX44) at item+0x194.
struct ScnCamParams {
    u32 w[16]; // 0x00..0x3C
};

// Minimal member-function surfaces for the scene subsystem managers whose
// full headers redefine CScn (so they cannot be included from this TU).
class CScnFilterMan {
public:
    void update();
};

// Scene item pool (fields live in CScnItemPool.cpp); CScn only drives its
// per-frame update hooks and forwards WorkEvent4 to its IWorkEvent base
// (primary, at +0x00).
class CScnItemPool : public IWorkEvent {
public:
    void update();
    void updateItemD0();
    void cleanupACPool();
    void vicbCleanupAC();
    void vicbDtorThunk();
};

struct CScnEnvLgtCtrlResList;
u32 scnLgtStepLightItems(CScnEnvLgtCtrlResList* self);

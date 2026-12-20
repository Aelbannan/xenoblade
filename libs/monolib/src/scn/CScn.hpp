#pragma once

#include <types.h>

// Local helpers shared by CScn.cpp matching targets.
// NOTE: this header is included by explicit path ("libs/monolib/src/scn/CScn.hpp"),
// separate from the public monolib/scn/CScn.hpp.

// The canonical CScn class (and ScnRenderCB) lives in
// the public monolib/scn/CScn.hpp; this header only adds CScn-TU helpers.
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/util/reslist.hpp"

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


struct CScnItemBig;
class CLight;
class CVirtualLightObj;
namespace nw4r { namespace g3d { class LightObj; } }

struct CScnFrame {
    CScnFrame(u32 param);
    virtual ~CScnFrame();
    virtual void release(int flag);
    void update();
    u32 mParam;
    f32 mElapsed;
    f32 mStep;
    u8 mFlag;
};

class CScnFogMan {
public:
    CScnFogMan(u32 param);
    virtual ~CScnFogMan();
    virtual void release(int flag);
    u32 field_0x04;
    s32 value08;
    ml::CCol4 mColor;
    f32 field_0x1c;
    f32 field_0x20;
    u32 field_0x24;
    u8 field_0x28;
    u32 field_0x2c;
    f32 field_0x30;
    f32 field_0x34;
    f32 field_0x38;
    f32 field_0x3c;
    ml::CCol4 mMode1Color;
    u32 field_0x50;
    f32 field_0x54;
    f32 field_0x58;
    f32 field_0x5c;
    f32 field_0x60;
    ml::CCol4 mBaseColor;
};

struct ScnInitParam {
    u32 field_0;
    u32 field_4;
    f32 field_8;
    u16 field_C;
    u16 field_E[11];
};

class CScnMem {
public:
    CScnMem();
    virtual ~CScnMem();
    u32 mRegionHandle;
    u32 mAllocId;
    u32 mAllocSize;
};
void allocScnMem(CScnMem* mem, u32 a, u32 b, u32 c);

class CScnTexWorkMan : public CDeviceVICb {
public:
    CScnTexWorkMan(u32 param1, u32 param2, u32 param3);
    virtual ~CScnTexWorkMan();
    virtual void viAfterDrawDone();
    u32 field_0x4;
};

// Scene item pool. CScn::initSubsystems constructs it by placement new; the
// out-of-line methods live in CScnItemPool.cpp.
class CScnItemPool : public IWorkEvent, public CDeviceVICb {
public:
    CScnItemPool(CScn* scene, u32 cnt0C, u32 cnt2C, u32 cnt4C, u32 cnt6C, u32 cnt8C);
    virtual ~CScnItemPool();
    virtual void viAfterDrawDone();
    void updateItemD0();
    void update();
    void cleanupACList();
    CScn* mScene;
    reslist<CScnItem*> mList0C;
    reslist<CScnItem*> mList2C;
    reslist<CScnItem*> mList4C;
    reslist<CScnItem*> mList6C;
    reslist<CScnItem*> mList8C;
    reslist<CScnItem*> mListAC;
    u8* mFlagsCC;
    CScnItem* mSlotsD0;
    u8* mFlagsD4;
    CScnItemBig* mSlotsD8;
    u16 mSubCountDC;
};

struct CScnVirtualLightNode {
    CScnVirtualLightNode* mNext;
    CScnVirtualLightNode* mPrev;
    CVirtualLightObj* mItem;
};

class CScnVirtualLightReslist {
public:
    void* mVtable;
    CScnVirtualLightNode* mStartNodePtr;
    CScnVirtualLightNode mStartNode;
    CScnVirtualLightNode* mList;
    s32 mCapacity;
    u8 field_0x1C;
};

class CScnVirtualLight {
public:
    virtual ~CScnVirtualLight();
    CScnVirtualLight(CScn* scene);
    CScn* mScene;
    u32 value08;
    CScnVirtualLightReslist res_0C;
    CScnVirtualLightReslist res_2C;
    CScnVirtualLightReslist res_4C;
    CScnVirtualLightReslist res_6C;
    f32 field_0x8C[4];
    f32 field_0x9C[4];
    f32 field_0xAC[4];
    f32 field_0xBC;
    CLight* mCLights;
    u32* mExtraAlloc;
    nw4r::g3d::LightObj* mLightObjs;
    u32 valueCC;
    u8 enabled;
    u8 _D1[3];
    f32 valueD4;
};

struct CScnFilter;
struct CScnFilterListNode {
    CScnFilterListNode* mNext;
    CScnFilterListNode* mPrev;
    CScnFilter* mItem;
};
struct CScnFilterReslist {
    u32* mVtable;
    CScnFilterListNode* mStartNodePtr;
    CScnFilterListNode mStartNode;
    CScnFilterListNode* mList;
    int mCapacity;
    bool field_0x1C;
};
struct CScnFilterIterNode;
struct CScnFilterIterator {
    CScnFilterIterNode* mNode;
    CScnFilterIterator() : mNode(0) {}
};
struct CScnFilterIterNode {
    CScnFilterIterNode* mNext;
    CScnFilterIterNode* mPrev;
    CScnFilterIterator mItem;
};
struct CScnFilterIteratorReslist {
    u32* mVtable;
    CScnFilterIterNode* mStartNodePtr;
    CScnFilterIterNode mStartNode;
    CScnFilterIterNode* mList;
    int mCapacity;
    bool field_0x1C;
    void IterList_destroy();
};
class CScnFilterMan : public IScnRender {
public:
    CScnFilterMan(CScn* scene);
    virtual ~CScnFilterMan();
    void update();
    virtual void cbRenderBefore(CScn* scene);
    CScn* mScene;
    CScnFilterReslist field_08;
    CScnFilterIteratorReslist field_28;
    u32 field_48;
};

CScnRoot* createScnRootNw4r(CScn* scn, u32 allocHandle, UNKTYPE* param);

struct CScnEnvLgtCtrlResList;
u32 scnLgtStepLightItems(CScnEnvLgtCtrlResList* self);

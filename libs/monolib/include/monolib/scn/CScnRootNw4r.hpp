#pragma once

#include <types.h>
#include <nw4r/g3d/g3d_scnroot.h>
#include <nw4r/g3d/g3d_init.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/db/db_assert.h>
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/scn/ICulling.hpp"
#include "monolib/scn/CScnRoot.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include <revolution/MEM.h>

class CScnFogMan;
class CScnLightMan;
class CScnBloomView;
class CScnItemModel;
class CScnItemModelNw4r;
class CScnItemCamera;

void applyLightMan(CScnLightMan* man);
bool applyFog(CScnFogMan* fogMan);
int MaruShadowSetupTexturePipe(CScn* scene);

// The scene in nw4r: its root, the memory it is built in and the order in which it is drawn.
class CScnRootNw4r : public CScnRoot, nw4r::g3d::IScnObjCallback {
public:
    struct GroupAlloc {
        u32 mHandle;                  // +0x0
        MEMAllocatorFuncs mFuncs;     // +0x4
    };

    CScnRootNw4r(CScn* scn, const ScnInitParam* param);
    virtual ~CScnRootNw4r();
    virtual void unqueueModel(CScnItemModel* model);
    virtual void ApplyCamera(CScnItemCamera* cam);
    virtual void UpdateFrame();
    virtual void DrawFrame();
    virtual void AttachQueued();
    virtual void AddPair(IScnRenderPair* cb, u32 frame);
    virtual void RemovePair(IScnRenderPair* cb, s32 frame);
    virtual u32 getGroupHandle();
    virtual u32 getBaseHandle() { return mGroup[0].mHandle; }
    virtual u32 getAllocHandle();
    virtual CScnBloomView* getBloom();
    virtual void ExecCallback_CALC_WORLD(nw4r::g3d::ScnObj::Timing timing,
                                         nw4r::g3d::ScnObj* obj, u32 param,
                                         void* info);

    nw4r::g3d::ScnRoot* getScnRoot() const { return mScnRoot; }
    s32 addModel(CScnItemModelNw4r* model);
    s32 removeModel(CScnItemModelNw4r* model);
    void DrawDispatch(int flag);
    MEMAllocator* getAlloc0();
    MEMAllocator* getAlloc1();
    MEMAllocator* selectAlloc2();
    MEMAllocator* selectAlloc3();
    MEMAllocator* getAlloc5();

    nw4r::g3d::ScnRoot* mScnRoot;     // +0x10
    CScnBloomView* mBloom;            // +0x14
    u8 mFrameDone;                    // +0x18
    u8 mInBloomPass;                  // +0x19
    u8 mRedrawReq;                    // +0x1A (bloom pass wanted)
    u32 mFrame;                       // +0x1C (groups calculated in this frame)
    IScnRenderPair* mRenderPairs[4];             // +0x20 (called when the group with that number is calculated)
    s32 mRenderPairFrames[4];                     // +0x30
    u32 mPairCount;                   // +0x40
    CScnItemModelNw4r* mQueuedModels[256];                    // +0x44 (not in a draw group yet)
    int mQueuedCount;                     // +0x444
    u8 mAllocTail;                    // +0x448 (allocate from the region tail)
    MEMAllocator mAlloc[6];           // +0x44C
    GroupAlloc mGroup[4];             // +0x4AC
    MEMAllocatorFuncs mFuncs[2];      // +0x4DC
};

// Allocator callbacks.
void* RootNw4r_AllocBuf(MEMAllocator* alloc, u32 size);
void RootNw4r_FreeBuf(MEMAllocator* alloc, void* block);

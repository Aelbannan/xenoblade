#pragma once

#include <types.h>
#include <nw4r/g3d/g3d_scnroot.h>
#include <nw4r/g3d/g3d_init.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/db/db_assert.h>
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/scn/ICulling.hpp"
#include "monolib/core/code_804E36DC.hpp"
#include "monolib/scn/CScnRoot.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include <revolution/MEM.h>

class CScnRootNw4r;  // fwd (imports below reference it)

// Opaque resource owned at CScnRootNw4r::field_0x14 (torn down by the
// CScnBloomView deleting dtor).
struct CScnRootNw4rRes;

/*
 * CScnRootNw4r - monolib nw4r scene-root wrapper.
 *
 * Layout recovered from retail:
 *  - primary vtable (lbl_eu_8056E768) = RTTI + offset-to-top + 12 virtual
 *    slots; slot vf9 (retail scnImN4GetWord4AC) sits at vtable offset 0x2C and
 *    is the callee of RootNw4r_GetAllocHandle. The virtuals below are declared but
 *    never defined here (no key function -> no vtable emitted), purely so
 *    that call site compiles to the retail lwz/lwz/mtctr/bctrl sequence.
 *  - The real object derives from CScnRoot (+0x00) and
 *    nw4r::g3d::IScnObjCallback (+0x0C); the flat field layout below
 *    reproduces the same byte offsets.
 */

// Manager classes owned by the scene (CScnRoot::mpScn)
// (defined in their own TUs under libs/monolib/src/scn/).
class CScnCameraMan;
class CScnLightMan;
class CScnFogMan;
struct CScnEnvLgtCtrlResList;
class CScnItemPool;
class CScnItemModelNw4r;
class CScnItemCamera;


// CGXCacheViewportRect (viewport rect returned by CGXCache::getViewRectGX)
// is defined in monolib/device/CGXCache.hpp.






// CGXCache::getViewRectGX (monolib/device/CGXCache.hpp) returns the current
// viewport rect.



// (CamMan_RefreshCurrentCamera is the CScnCameraMan member refreshCurrentCamera)
void LightManInvokeLightV3(CScnLightMan* man);
bool FogManIsFogEnabled(CScnFogMan* fogMan);



// Panic strings for the ScnGroup bounds check (same file/format as CScnMem).
extern char sCScnRootNw4rFilePath[];
extern char sNw4rAssertGroupChildIdxMsg[];

// Bloom post-effect owned at CScnRootNw4r::field_0x14.
class CScnBloomView;

// Scene-item model pool item drawn through the kind-1 draw list.
class CScnItemModel;

int MaruShadowSetupTexturePipe(CScn* scene);

// _reslist_node/_reslist_base view of the pool's kind-1 draw list
// (links at +0x0/+0x4, item pointer at +0x8; sentinel pointer at +0x4).
struct CScnDrawNode {
    CScnDrawNode* mNext;          // 0x00
    CScnDrawNode* mPrev;          // 0x04
    CScnItemModel* mItem;         // 0x08
};

struct CScnDrawList {
    u8 pad_0x0[4];                // 0x00 (vtable)
    CScnDrawNode* mStartNodePtr;  // 0x04 sentinel node
};

// CScnRootNw4r: the nw4r scene root (size 0x4EC). Bases: CScnRoot (+0x00)
// and nw4r::g3d::IScnObjCallback (+0x0C, the ScnGroup callback target).
// Its CALC_WORLD override gets the weak @12@ thunk in the secondary table and
// a real slot appended at the end of __vt__12CScnRootNw4r.
class CScnRootNw4r : public CScnRoot, nw4r::g3d::IScnObjCallback {
public:
    struct GroupAlloc {
        u32 mHandle;                  // +0x0
        MEMAllocatorFuncs mFuncs;     // +0x4
    };

    CScnRootNw4r(CScn* scn, void* param);
    virtual ~CScnRootNw4r();
    virtual void RemoveId(u32 id);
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

    s32 AttachCamOne(CScnItemModelNw4r* model);
    s32 DetachCamChild(CScnItemModelNw4r* model);
    void DrawDispatch(int flag);
    MEMAllocator* getAlloc0();
    MEMAllocator* getAlloc1();
    MEMAllocator* selectAlloc2();
    MEMAllocator* selectAlloc3();
    MEMAllocator* getAlloc5();

    nw4r::g3d::ScnRoot* mScnRoot;     // +0x10 (nw4r scene root)
    CScnBloomView* mBloom;            // +0x14 (bloom post-effect)
    u8 mFrameDone;                    // +0x18 (frame-updated flag)
    u8 mInBloomPass;                  // +0x19 (draw-in-progress flag)
    u8 mRedrawReq;                    // +0x1A (redraw-request latch)
    u32 mFrame;                       // +0x1C (frame counter / pair id)
    IScnRenderPair* mArrA[4];             // +0x20 (pair table: per-frame render callbacks)
    s32 mArrB[4];                     // +0x30 (pair table: ids)
    u32 mPairCount;                   // +0x40
    u32 mIds[256];                    // +0x44 (queued camera layouts)
    u32 mIdCount;                     // +0x444
    u8 mAllocTail;                    // +0x448 (allocate from the region tail)
    MEMAllocator mAlloc[6];           // +0x44C
    GroupAlloc mGroup[4];             // +0x4AC
    MEMAllocatorFuncs mFuncs[2];      // +0x4DC
};

// Constructor-parameter / region / allocator helpers used by CScnRootNw4r.cpp.
// ---------------------------------------------------------------------------
// Alloc-region object behind CScn::unk88.
struct CScnRootMgrRegion {
    u8 pad_0x0[0x8];
    u32 field_0x8;     // +0x8 alloc handle
    u32 field_0xC;     // +0xC region size (labs input)
};

// Optional constructor parameter blob (viewport overrides).
struct CScnRootNw4rParam {
    u8 pad_0x0[0x8];
    f32 field_0x8;      // +0x8 scale (default 20.0f)
    u16 field_0xC;      // +0xC scene-root maxScnObj
    u16 rect[10];       // +0xE scn-group capacities
};




// Custom allocator callbacks for the nw4r MEMAllocator instances (defined in
// CScnRootNw4r.cpp; plain global-scope names).
void* RootNw4r_AllocBuf(MEMAllocator* alloc, u32 size);
void RootNw4r_FreeBuf(MEMAllocator* alloc, void* block);

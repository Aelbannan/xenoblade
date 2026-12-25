#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CMat44.hpp"

class CScn;
struct CSchedule;

namespace ml {
struct CVec3;
}

// EffectRoot::mFlags.
struct EffRootFlags {
    u16 mEnabled : 1;  // 0x8000 EffSys_Startup ran
    u16 mReady : 1;    // 0x4000 projections built (render passes may push them)
    u16 mDirty : 1;    // 0x2000 a scene is bound (EffSys_InitScene)
    u16 mResBank : 1;  // 0x1000 resource bank bound to new schedule entries;
                       //        routes add-requests to the 0x54 list
    u16 mActive : 1;   // 0x0800 render passes enabled (CTaskGameEff::mActive)
    u16 mNoScene : 1;  // 0x0400 EffSys_InitScene arg == 0 (MEM1 allocator active)
    u16 mLow : 10;
};

// Effect-system singleton (gEffectSystem, 0x88 bytes): state word, the effect
// heap handle and the two projections the render passes push (perspective
// copied from the active camera, orthographic built from the render mode).
struct EffectRoot {
    union {
        u16 flags0;          // 0x00
        EffRootFlags mFlags;
    };
    u8 pad_0x02[2];
    u32 allocHandle;         // 0x04 mtl::ALLOC_HANDLE of the effect heap
    ml::CMat44 mProjMtx;     // 0x08: camera perspective (DbgCopyCamProj)
    ml::CMat44 mOrthoMtx;       // 0x48: screen orthographic (getProjMatrix)

    // Effect-system lifecycle on the singleton (code_804C8718.cpp), driven by
    // CTaskGameEff: startup/scene bind/teardown, the per-frame update and the
    // render passes.
    void EffSys_Startup(u32 memAlloc, u32 size);
    void EffSys_InitScene(CScn* scene, u32 noScene);
    void EffSys_DriveRandom(f32 time);
    void EffSys_StepSchedules();
    void EffSys_PrepareFrame(CScn* scene);
    void EffRender_PassFirst();
    void EffRender_PassFilteredA();
    void EffRender_PassSecond();
    void EffRender_PassFilteredB();
    void EffSys_Thunk8688();
    void EffSys_ResetAlpha();
    void EffSys_Teardown();
    void EffSys_Init4F9C();

    // Schedule-resource lookups and add-requests gated on the singleton flags.
    // The key is the effect resource blob (bdat / model data) the caller owns.
    s32 EffSched_LoadRes(void* key);
    s32 EffSched_ReleaseRes(void* key);
    CSchedule* EffRoot_AddSchedReq(void* key, CScn* scene, u32 index, u32 d, u32 e);
};                           // size 0x88

extern EffectRoot gEffectSystem;

// Nothing reads what it stores (code_804C8684.cpp).
void EffCtl_StoreFlagAndParams(u8 flag, const ml::CVec3* src);

// Effect constant-table base (code_804C8718.cpp).
u32 EffSys_GetConstBase();

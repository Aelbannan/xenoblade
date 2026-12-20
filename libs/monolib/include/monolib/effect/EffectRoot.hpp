#pragma once

#include <types.h>
#include <revolution/MTX.h>

// Effect-system state word at +0x00 (PPC bitfields allocate from the MSB).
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
    Mtx44 mProjMtx;          // 0x08: camera perspective (DbgCopyCamProj)
    Mtx44 mOrthoMtx;         // 0x48: screen orthographic (getProjMatrix)
};                           // size 0x88

extern EffectRoot gEffectSystem;

class CScn;
struct CSchedule;

// Effect-system lifecycle on the singleton (code_804C8718.cpp), driven by
// CTaskGameEff: startup/scene bind/teardown, the per-frame update and the
// render passes.
u32 EffSys_GetConstBase();
void EffSys_Startup(EffectRoot* root, u32 memAlloc, u32 size);
void EffSys_InitScene(EffectRoot* root, CScn* scene, u32 noScene);
void EffSys_DriveRandom(EffectRoot* root, f32 time);
void EffSys_StepSchedules(EffectRoot* root);
void EffSys_PrepareFrame(EffectRoot* root, CScn* scene);
void EffRender_PassFirst(EffectRoot* root);
void EffRender_PassFilteredA(EffectRoot* root);
void EffRender_PassSecond(EffectRoot* root);
void EffRender_PassFilteredB(EffectRoot* root);
void EffSys_Thunk8688(EffectRoot* root);
void EffSys_ResetAlpha(EffectRoot* root);
void EffSys_Teardown(EffectRoot* root);
void EffSys_Init4F9C(EffectRoot* root);

// Schedule-resource lookups and add-requests gated on the singleton flags.
// The key is the effect resource blob (bdat / model data) the caller owns.
s32 EffSched_LookupA(EffectRoot* root, void* key);
s32 EffSched_LookupB(EffectRoot* root, void* key);
CSchedule* EffRoot_AddSchedReq(EffectRoot* root, void* key, CScn* scene, u32 index, u32 d, u32 e);

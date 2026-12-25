#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CMat44.hpp"

class CScn;
struct CSchedule;
struct SchedResData;

namespace ml {
struct CVec3;
}

// EffectRoot::mFlags.
struct EffRootFlags {
    u16 mEnabled : 1;  // 0x8000 startup ran
    u16 mReady : 1;    // 0x4000 projections built (render passes may push them)
    u16 mHasScene : 1;    // 0x2000 a scene is bound (initScene)
    u16 mResBank : 1;  // 0x1000 resource bank bound to new schedule entries;
                       //        routes add-requests to the 0x54 list
    u16 mActive : 1;   // 0x0800 render passes enabled (CTaskGameEff::mActive)
    u16 mNoScene : 1;  // 0x0400 initScene arg == 0 (MEM1 allocator active)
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

    // Effect-system lifecycle on the singleton (CEffectObj.cpp), driven by
    // CTaskGameEff: startup/scene bind/teardown, the per-frame update and the
    // render passes.
    void startup(void* memAlloc, u32 size);
    void initScene(CScn* scene, u32 noScene);
    void driveRandom(f32 time);
    void stepSchedules();
    void prepareFrame(CScn* scene);
    void renderFirst();
    void renderFilteredA();
    void renderSecond();
    void renderFilteredB();
    void onRenderEnd();
    void resetAlpha();
    void teardown();
    void resetSchedules();

    // Schedule-resource lookups and add-requests gated on the singleton flags.
    // `res` is an effect file the caller owns.
    s32 loadRes(SchedResData* res);
    s32 releaseRes(SchedResData* res);
    CSchedule* addSchedReq(SchedResData* res, CScn* scene, u32 index, u32 autoDelete, u32 flag);
};                           // size 0x88

extern EffectRoot gEffectSystem;

// Hooks that do nothing in the release build (EffCtl.cpp): on binding a scene, once per
// frame (onRenderEnd), and on teardown. Nothing reads what the last one stores.
// name-guess: called there and empty.
void EffCtl_OnInitScene(CScn* scene);
void EffCtl_OnRenderEnd();
void EffCtl_OnTeardown();
void EffCtl_StoreFlagAndParams(u8 flag, const ml::CVec3* src);

// Effect constant-table base (CEffectObj.cpp).
u32 EffSys_GetPoolSize();

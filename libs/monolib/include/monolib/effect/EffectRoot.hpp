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
    u16 mAlternate : 1; // 0x1000 new effects and resources go to a second set of their own. Nothing sets it. (name-guess)
    u16 mActive : 1;   // 0x0800 render passes enabled (CTaskGameEff::mActive)
    u16 mOwnsRes : 1;  // 0x0400 a resource file is freed when it is released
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
    ml::CMat44 mProjMtx;     // 0x08: of the camera
    ml::CMat44 mOrthoMtx;    // 0x48: of the screen

    // Called by CTaskGameEff. Each frame: step and updateNodes, then prepareFrame, some of the four
    // render passes and endFrame, once for the scene and once for what is on top of it.
    void startup(void* memAlloc, u32 size);
    void initScene(CScn* scene, u32 callerOwnsRes);
    void step(f32 time);
    void updateNodes();
    void prepareFrame(CScn* scene);
    void renderBase();
    void renderInScene();
    void renderViewEffects();
    void renderOnTop();
    void onRenderEnd();
    void endFrame();
    void teardown();
    void resetSchedules();

    // `res` is an effect file. `mainList`: see ScheduleList.hpp.
    s32 loadRes(SchedResData* res);
    s32 releaseRes(SchedResData* res);
    CSchedule* addSchedReq(SchedResData* res, CScn* scene, u32 index, u32 autoDelete, u32 mainList);
};                           // size 0x88

extern EffectRoot gEffectSystem;

// Hooks that do nothing in the release build (EffCtl.cpp): on binding a scene, once per
// frame (onRenderEnd), and on teardown. Nothing reads what the last one stores.
// name-guess: called there and empty.
void EffCtl_OnInitScene(CScn* scene);
void EffCtl_OnRenderEnd();
void EffCtl_OnTeardown();
void EffCtl_StoreFlagAndParams(u8 flag, const ml::CVec3* src);

// Bytes that EffectRoot::startup needs for its pools.
u32 EffSys_GetPoolSize();

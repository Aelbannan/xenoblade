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
    u16 mBit11 : 1;    // 0x0800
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

// Translation unit: monolib/src/scn/code_8047D2AC
//
// Two related scene classes sharing an identical 0x28-byte state block:
//   UnkClass_8047D2AC -- route/path follower state machine ("walker")
//   UnkClass_8047E064 -- setup/init wrapper
//
// All methods call the global scene manager at sUnkSceneMgrBlock
// (UnkClass_8047E110) and the node-pool manager at sWalkTableLocator
// (UnkClass_8047D02C).
//
// Retail main.dol is stripped; symbols.txt annotates every method as Fv
// even though the real code passes register parameters.  Functions that
// take register parameters are therefore defined with extern "C" linkage
// using the exact retail mangled name (PLAN.md §17.6 relocation-name
// pattern).

#include <harness_catalog.h>
#include <types.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>
#include <monolib/scn/UnkClass_8047CD0C.hpp>

// ------------------------------------------------------------------
// Shared state layout (0x28 bytes)
// ------------------------------------------------------------------

struct UnkClass_8047D2AC {
    u16* mNodes;    // 0x00 - node index array
    f32 mSpeed;     // 0x04
    u16 mNodeIdx;   // 0x08
    u16 mSegIdx;    // 0x0A
    u16 mSegCount;  // 0x0C
    u16 mSegPos;    // 0x0E
    u16 mFlags;     // 0x10
    u16 mField12;   // 0x12
    u16 mField14;   // 0x14
    u16 mField16;   // 0x16
    u16 mField18;   // 0x18
    u16 mField1A;   // 0x1A
    u16 mField1C;   // 0x1C
    u16 mField1E;   // 0x1E
    u16 mStep;      // 0x20
    u16 mLimit;     // 0x22
    u16 mStuck;     // 0x24
};

struct UnkClass_8047E064 {
    void initScnDefaults();
    void resetScnState();

    u32 mField0;    // 0x00
    f32 mField4;    // 0x04
    u16 mField8;    // 0x08
    u16 mFieldA;    // 0x0A
    u16 mFieldC;    // 0x0C
    u16 mFieldE;    // 0x0E
    u16 mFlags;     // 0x10
    u16 mField12;   // 0x12
    u16 mField14;   // 0x14
    u16 mField16;   // 0x16
    u16 mField18;   // 0x18
    u16 mField1A;   // 0x1A
    u16 mField1C;   // 0x1C
    u16 mField1E;   // 0x1E
    u16 mField20;   // 0x20
    u16 mField22;   // 0x22
    u16 mField24;   // 0x24
};

#include "libs/monolib/src/scn/UnkClass_8047E110.hpp"

// ------------------------------------------------------------------
// Externals: global managers + constants (retail linker names, §17.6)
// ------------------------------------------------------------------

extern "C" {

extern u8 sUnkSceneMgrBlock[]; // UnkClass_8047E110 scene manager (bss 0xA8)

// In-TU walker methods (extern "C" -- retail Fv mangling, take registers)
// (solveWalkStep is defined below, before its first in-TU call.)

} // extern "C"

// ------------------------------------------------------------------
// UnkClass_8047E064 methods
// ------------------------------------------------------------------

// resetScnState -- clear/reset (0x10)
void UnkClass_8047E064::resetScnState() {
    mField0 = 0;
    mFlags = 0;
}

// initScnDefaults -- initialize defaults (0x48)
void UnkClass_8047E064::initScnDefaults() {
    mFlags |= 1;
    mField8 = 0;
    mFieldA = 0;
    mFieldC = 0;
    mFieldE = 0;
    mField20 = 1;
    mField12 = 0x50;
    mField4 = 0.0f;
    mField22 = 4;
    mField24 = 0;
}

// attachScnNode -- attach to node pool (0x54)
extern "C" void attachScnNode__17UnkClass_8047E064Fv(UnkClass_8047E064* self, u16 val) {
    self->mField0 = (u32)sWalkTableLocator.getNodeBlock(val);
    self->mFlags |= 2;
    self->mField1E = val;
}

// ------------------------------------------------------------------
// UnkClass_8047D2AC walker methods
// ------------------------------------------------------------------


// solveWalkStep -- advance one step using the E6C4/E62C segment solvers (0x110)
// Retail brackets the solver calls with GQR5 s16 writes (scale 3 after
// setWalkBox, restored to scale 0 before the return); no OSSetGQR5 helper
// exists in <revolution/os/OSFastCast.h> (only GQR6/GQR7), so those writes
// cannot be emitted from this TU yet. See docs/MWCC_PATTERNS.md "Route-scene
// GQR5 setup remains a compiler artifact".
extern "C" s32 solveWalkStep__17UnkClass_8047D2ACFv(UnkClass_8047D2AC* self, u32* arg1, void* arg2, f32 clearanceA, f32 clearanceB) {
    if ((self->mFlags & 1) && (self->mFlags & 2)) {
        UnkClass_8047E110* manager = (UnkClass_8047E110*)sUnkSceneMgrBlock;
        manager->setWalkBox(clearanceA, clearanceB, (const ScnVecWords*)arg2, self->mSpeed);

        s32 result = 0;
        u32 localA;
        if (self->mFlags & 4) {
            if (manager->resolveNodeAtPos(&localA, arg1,
                                          self->mField18, self->mField14,
                                          (const ml::CVec3*)arg2, 0.5f)) {
                result = 1;
                self->mField18 = (u16)localA;
                self->mField14 = (u16)*arg1;
            }
        }
        if (!result) {
            if (manager->findNode(&localA, arg1, (const ml::CVec3*)arg2, 1.0f)) {
                result = 1;
                self->mField18 = (u16)localA;
                self->mField14 = (u16)*arg1;
            }
        }
        return result;
    }
    return 0;
}

// dispatchScnCommand -- thin wrapper: run DF54 into a scratch word (0x28)
extern "C" s32 dispatchScnCommand__17UnkClass_8047D2ACFv(UnkClass_8047D2AC* self, void* arg, f32 clearanceA, f32 clearanceB) {
    u32 local;
    return solveWalkStep__17UnkClass_8047D2ACFv(self, &local, arg, clearanceA, clearanceB);
}

// solveWalkPair -- advance using E6C4/E62C, storing to field16/field1A (0x118)
extern "C" s32 solveWalkPair__17UnkClass_8047D2ACFv(UnkClass_8047D2AC* self, void* arg) {
    if (!(self->mFlags & 1)) return 0;
    if (!(self->mFlags & 2)) return 0;

    f32 ga, gb;
    ((UnkClass_8047E110*)sUnkSceneMgrBlock)->setWalkBox(ga, gb, (const ScnVecWords*)arg, self->mSpeed);

    s32 result = 0;
    u32 localB, localA;
    if (self->mFlags & 4) {
        if (((UnkClass_8047E110*)sUnkSceneMgrBlock)->resolveNodeAtPos(&localA, &localB,
                                                  self->mField18, self->mField14,
                                                  (const ml::CVec3*)arg, 0.5f)) {
            result = 1;
            self->mField1A = (u16)localA;
            self->mField16 = (u16)localB;
        }
    }
    if (!result) {
        if (((UnkClass_8047E110*)sUnkSceneMgrBlock)->findNode(&localA, &localB,
                                                  (const ml::CVec3*)arg, 1.0f)) {
            result = 1;
            self->mField1A = (u16)localA;
            self->mField16 = (u16)localB;
        }
    }
    return result;
}

// findWalkRoute -- solve + query scene manager, copy result vector (0xC0)
extern "C" s32 findWalkRoute__17UnkClass_8047D2ACFv(UnkClass_8047D2AC* self, ml::CVec3* out,
                                                     void* arg3, void* arg4,
                                                     f32 fx, f32 fy, f32 fz) {
    u32 local;
    if (solveWalkStep__17UnkClass_8047D2ACFv(self, &local, arg3, fy, fz)) {
        UnkClass_8047E110* manager = (UnkClass_8047E110*)sUnkSceneMgrBlock;
        manager->rebuildWalkBox((const ml::CVec3*)arg3, (const ml::CVec3*)arg4, fx);
        if (manager->searchWalkGraph(local)) {
            *out = manager->contactPos;
            return 1;
        }
    }
    return 0;
}

// updateWalker -- solve + branch on arg3 to 8169C/819C4 or 8163C/81790 (0xC8)
extern "C" s32 updateWalker__17UnkClass_8047D2ACFv(UnkClass_8047D2AC* self, void* arg1,
                                                     void* arg2, f32 clearanceA, f32 clearanceB,
                                                     u32 arg3) {
    u32 local;
    if (solveWalkStep__17UnkClass_8047D2ACFv(self, &local, arg1, clearanceA, clearanceB)) {
        UnkClass_8047E110* manager = (UnkClass_8047E110*)sUnkSceneMgrBlock;
        if (manager->isNodeBlocked(local)) {
            return 0;
        }
        if (arg3) {
            manager->setWalkBoxBounds((const ml::CVec3*)arg1, (const ml::CVec3*)arg2);
            return manager->stepWalker(local);
        }
        manager->setWalkBoxCenter((const ml::CVec3*)arg2);
        return manager->searchWalkGraph(local);
    }
    return 0;
}

// runWalkerTick -- full walker tick (0x9E0)
extern "C" s32 runWalkerTick__17UnkClass_8047D2ACFv(UnkClass_8047D2AC* self, void* outDir,
                                                     void* posA, void* posB) {
    u16 flags = self->mFlags;
    if ((flags & 1) == 0 || (flags & 2) == 0) {
        *(f32*)((u8*)outDir + 0) = 0.0f;
        *(f32*)((u8*)outDir + 4) = 0.0f;
        *(f32*)((u8*)outDir + 8) = 0.0f;
        return 2;
    }
    ((UnkClass_8047E110*)sUnkSceneMgrBlock)->setWalkBox((f32)0, (f32)0, (const ScnVecWords*)posA,
                                          self->mSpeed);
    if (self->mFlags & 4) {
        u32 localA;
        u32 localB;
        if (((UnkClass_8047E110*)sUnkSceneMgrBlock)->resolveNodeAtPos(&localA, &localB,
                                                  self->mField18, self->mField14,
                                                  (const ml::CVec3*)posA, 0.5f)) {
            self->mField18 = (u16)localA;
            self->mField14 = (u16)localB;
        }
    }
    return 0;
}

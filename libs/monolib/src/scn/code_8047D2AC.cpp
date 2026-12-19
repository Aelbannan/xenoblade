// Translation unit: monolib/src/scn/code_8047D2AC
//
// Two related scene classes sharing an identical 0x28-byte state block:
//   UnkClass_8047D2AC -- route/path follower state machine ("walker")
//   UnkClass_8047E064 -- setup/init wrapper
//
// All methods call the global scene manager at sUnkSceneMgrBlock
// (UnkClass_8047E110) and the node-pool manager at sWalkTableLocator
// (UnkClass_8047D02C).

#include <harness_catalog.h>
#include <types.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>
#include <monolib/scn/UnkClass_8047CD0C.hpp>

#include <monolib/scn/UnkClass_8047D2AC.hpp>
#include "libs/monolib/src/scn/UnkClass_8047E110.hpp"

// ------------------------------------------------------------------
// Externals: global managers + constants (retail linker names, §17.6)
// ------------------------------------------------------------------

extern u8 sUnkSceneMgrBlock[]; // UnkClass_8047E110 scene manager (bss 0xA8)

// ------------------------------------------------------------------
// UnkClass_8047E064 methods
// ------------------------------------------------------------------

// resetScnState -- clear/reset (0x10)
void UnkClass_8047E064::resetScnState() {
    mNodes = 0;
    mFlags = 0;
}

// initScnDefaults -- initialize defaults (0x48)
void UnkClass_8047E064::initScnDefaults() {
    mFlags |= 1;
    mNodeIdx = 0;
    mSegIdx = 0;
    mSegCount = 0;
    mSegPos = 0;
    mStep = 1;
    mField12 = 0x50;
    mSpeed = 0.0f;
    mLimit = 4;
    mStuck = 0;
}

// attachScnNode -- attach to node pool (0x54)
void UnkClass_8047E064::attachScnNode(u32 index) {
    mNodes = (u16*)sWalkTableLocator.getNodeBlock(index);
    mFlags |= 2;
    mField1E = index;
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
s32 UnkClass_8047D2AC::solveWalkStep(u32* arg1, const ml::CVec3* arg2, f32 clearanceA, f32 clearanceB) {
    if ((mFlags & 1) && (mFlags & 2)) {
        UnkClass_8047E110* manager = (UnkClass_8047E110*)sUnkSceneMgrBlock;
        manager->setWalkBox(clearanceA, clearanceB, (const ScnVecWords*)arg2, mSpeed);

        s32 result = 0;
        u32 localA;
        if (mFlags & 4) {
            if (manager->resolveNodeAtPos(&localA, arg1,
                                          mField18, mField14,
                                          (const ml::CVec3*)arg2, 0.5f)) {
                result = 1;
                mField18 = (u16)localA;
                mField14 = (u16)*arg1;
            }
        }
        if (!result) {
            if (manager->findNode(&localA, arg1, (const ml::CVec3*)arg2, 1.0f)) {
                result = 1;
                mField18 = (u16)localA;
                mField14 = (u16)*arg1;
            }
        }
        return result;
    }
    return 0;
}

// dispatchScnCommand -- thin wrapper: run DF54 into a scratch word (0x28)
s32 UnkClass_8047D2AC::dispatchScnCommand(const ml::CVec3* pos, f32 clearanceA, f32 clearanceB) {
    u32 local;
    return solveWalkStep(&local, pos, clearanceA, clearanceB);
}

// solveWalkPair -- advance using E6C4/E62C, storing to field16/field1A (0x118)
s32 UnkClass_8047D2AC::solveWalkPair(const ml::CVec3* arg, f32 ga, f32 gb) {
    if (!(mFlags & 1)) return 0;
    if (!(mFlags & 2)) return 0;

    ((UnkClass_8047E110*)sUnkSceneMgrBlock)->setWalkBox(ga, gb, (const ScnVecWords*)arg, mSpeed);

    s32 result = 0;
    u32 localB, localA;
    if (mFlags & 4) {
        if (((UnkClass_8047E110*)sUnkSceneMgrBlock)->resolveNodeAtPos(&localA, &localB,
                                                  mField18, mField14,
                                                  (const ml::CVec3*)arg, 0.5f)) {
            result = 1;
            mField1A = (u16)localA;
            mField16 = (u16)localB;
        }
    }
    if (!result) {
        if (((UnkClass_8047E110*)sUnkSceneMgrBlock)->findNode(&localA, &localB,
                                                  (const ml::CVec3*)arg, 1.0f)) {
            result = 1;
            mField1A = (u16)localA;
            mField16 = (u16)localB;
        }
    }
    return result;
}

// findWalkRoute -- solve + query scene manager, copy result vector (0xC0)
s32 UnkClass_8047D2AC::findWalkRoute(ml::CVec3* out, const ml::CVec3* arg3, const void* arg4,
                                      f32 fx, f32 fy, f32 fz) {
    u32 local;
    if (solveWalkStep(&local, arg3, fy, fz)) {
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
s32 UnkClass_8047D2AC::updateWalker(const ml::CVec3* arg1, const ml::CVec3* arg2, f32 clearanceA,
                                     f32 clearanceB, u32 arg3) {
    u32 local;
    if (solveWalkStep(&local, arg1, clearanceA, clearanceB)) {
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
s32 UnkClass_8047D2AC::runWalkerTick(ml::CVec3* outDir, const ml::CVec3* posA, f32 clearanceA,
                                      f32 clearanceB, const ml::CVec3* posB) {
    u16 flags = mFlags;
    if ((flags & 1) == 0 || (flags & 2) == 0) {
        *(f32*)((u8*)outDir + 0) = 0.0f;
        *(f32*)((u8*)outDir + 4) = 0.0f;
        *(f32*)((u8*)outDir + 8) = 0.0f;
        return 2;
    }
    ((UnkClass_8047E110*)sUnkSceneMgrBlock)->setWalkBox((f32)0, (f32)0, (const ScnVecWords*)posA,
                                          mSpeed);
    if (mFlags & 4) {
        u32 localA;
        u32 localB;
        if (((UnkClass_8047E110*)sUnkSceneMgrBlock)->resolveNodeAtPos(&localA, &localB,
                                                  mField18, mField14,
                                                  (const ml::CVec3*)posA, 0.5f)) {
            mField18 = (u16)localA;
            mField14 = (u16)localB;
        }
    }
    return 0;
}

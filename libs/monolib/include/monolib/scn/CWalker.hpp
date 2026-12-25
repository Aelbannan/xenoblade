#pragma once

#include <types.h>

namespace ml {
struct CVec3;
}

// Follows a route through the walk graph (sWalkGraph). (name-guess)
struct CWalker {
    // name-guess
    enum Flag {
        FLAG_READY = 0x1,     // initScnDefaults was called
        FLAG_HAS_NODES = 0x2,
        FLAG_PATH = 0x4,      // mNodes is a path
        FLAG_LONG_PATH = 0x8  // through several regions
    };

    s32 runWalkerTick(ml::CVec3* outDir, const ml::CVec3* pos, f32 clearanceA, f32 clearanceB,
                      const ml::CVec3* target);
    s32 findWalkRoute(ml::CVec3* out, const ml::CVec3* pos, const ml::CVec3* target, f32 range,
                      f32 clearanceA, f32 clearanceB);
    s32 updateWalker(const ml::CVec3* pos, const ml::CVec3* target, f32 clearanceA,
                     f32 clearanceB, u32 stepMode);
    s32 dispatchScnCommand(const ml::CVec3* pos, f32 clearanceA, f32 clearanceB);
    s32 solveWalkPair(const ml::CVec3* pos, f32 clearanceA, f32 clearanceB);
    s32 solveWalkStep(s32* outSeg, const ml::CVec3* pos, f32 clearanceA, f32 clearanceB);

    u16* mNodes;    // 0x00 - node index array
    f32 mSpeed;     // 0x04
    u16 mNodeIdx;   // 0x08
    u16 mSegIdx;    // 0x0A
    u16 mSegCount;  // 0x0C
    u16 mSegPos;    // 0x0E
    u16 mFlags;     // 0x10
    u16 mShortcutSlack; // 0x12 - name-guess: slack in percent when nodes of the path are skipped
    u16 mCurNode;   // 0x14 - node under the walker
    u16 mGoalNode;  // 0x16 - node under the target
    u16 mCurRegion; // 0x18
    u16 mGoalRegion; // 0x1A
    u16 mPathGoalNode; // 0x1C - goal node the path was searched for
    u16 mNodeBlock; // 0x1E - block of the pool that mNodes is
    u16 mStep;      // 0x20
    u16 mLimit;     // 0x22
    u16 mStuck;     // 0x24
};

// A walker of the pool; CWalkerSet hands them out. (name-guess)
struct CWalkerNode : public CWalker {
    void resetScnState();
    void initScnDefaults();
    void attachScnNode(u32 index);
};

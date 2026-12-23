#ifndef MONOLIB_SCN_UNKCLASS_8047D2AC_HPP
#define MONOLIB_SCN_UNKCLASS_8047D2AC_HPP

#include <types.h>

namespace ml {
struct CVec3;
}

// Route/path follower ("walker") state block, 0x28 bytes (code_8047D2AC.cpp).
// The walker methods run the global scene manager (UnkClass_8047E110 at
// sUnkSceneMgrBlock) against this node's segment state.
struct UnkClass_8047D2AC {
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

// Pool node (UnkClass_8047CD0C hands these out): the walker block plus its
// setup/reset entry points.
struct UnkClass_8047E064 : public UnkClass_8047D2AC {
    void resetScnState();
    void initScnDefaults();
    void attachScnNode(u32 index);
};

#endif

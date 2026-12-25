#pragma once

#include "monolib/util/flagword.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "monolib/coli/CColiNode.hpp"

namespace cf {

class CfObjectMove;

// Retail hierarchy: cf::CActParamAnimGame : CActParamAnim (base ctor/dtor are
// __ct__13CActParamAnimFv / __dt__13CActParamAnimFv). Object size 0x53C.
class CActParamAnimGame : public ::CActParamAnim {
public:
    CActParamAnimGame();
    // Target ctor used by setupWeaponActs (retail 0x8005AA64).
    CActParamAnimGame(CfObjectMove* owner);
    virtual ~CActParamAnimGame();
    // CActParamAnim virtual overrides (retail vtable slots +0xE0 / +0xE4).
    void initAnimState();
    void stepAnimFrame();
    bool startIfBattleStart(u32 type);
    bool startIfDeepWater(u32 type);
    bool startIfShallowWater(u32 type);
    bool startIfHardLanded(u32 type);
    bool startClimbOn(u32 type, u32 state);
    bool startClimbMove(u32 type, u32 state);
    bool isClimbUpAllowed() const { return !mClimbFlags.test(0x200); }
    bool isHardLanded() const { return mMoveFlags.test(0x80000); }
    bool isLandingDamage() const { return mMoveFlags.test(0x10000); }
    bool isFallingDeep() const { return mMoveFlags.test(0x100000); }
    bool isFatal() const { return mMoveFlags.test(0x80); }
    int getFallDamage() const { return static_cast<s16>(mFallDamage); }
    u32 getMoveFlags() const { return mMoveFlags; }
    bool isHeld() const { return mData.mMain.mPrevFlags.test(ACT_FLAG_FACE_AFTER) && !mData.mMain.mFlags.test(ACT_FLAG_NO_FACE_AFTER); }
    void endClimb() {
        if ((mMoveFlags & 0x10) && (mFlags.test(2) || (mMoveFlags & 2))) {
            mMoveFlags.clear(0x10);
        }
    }
    // Flag/float accessors emitted out of line in CfCam.cpp. name-guess: named by the bits.
    unsigned int isInWater() const { return (mMoveFlags.mBits >> 1) & 1; }
    int isPushedByObject() { return (mMoveFlags.mBits >> 13) & 1; }
    int getBit23_4EC() { return (mMoveFlags.mBits >> 23) & 1; }
    int isOnVolume() { return (mMoveFlags.mBits >> 24) & 1; }
    int hasHitWall() { return (mMoveFlags.mBits >> 25) & 1; }
    int isOnJumpGimmick() { return (mMoveFlags.mBits >> 26) & 1; }
    int hasMoveFlag(u32 mask) { return (mMoveFlags.mBits & mask) != 0; }
    f32 getWaterDepth() { return mWaterDepth; }
    f32 getWaterY() { return mWaterY; }
    f32 getSwimDepth() { return mSwimDepth; }
    int isClimbing() { return mClimbFlags.mBits & 1; }
    int isClimbingOn() { return (mClimbFlags.mBits & 0xC) != 0; }
    int isClimbingOff() { return (mClimbFlags.mBits & 0x30) != 0; }
    bool startClimbOff(u32 type, u32 state);
    bool startWallGrab(u32 type);
    bool startIfHpLow(u32 type);
    bool startIfWeaponDrawn(u32 type);
    void setJumpVelocity();
    int moveOnGround(ml::CVec3* pos, ml::CVec3* move);
    void aimAtActorPos();
    // name-guess: movement steps of a frame, and the probes for climbing on and off.
    void trackGroundAt();
    void updateSwim();
    void updateClimb();
    bool probeClimbOnBelow();
    bool probeClimbOnAbove();
    bool probeClimbOffTop();
    bool probeClimbOffBottom();
    bool probeClimbWall();
    void syncYawToLink();
    bool pushYawToLink();
    virtual int startFallAnim(u32 param);
    // Retail vtable +0xD0/+0xDC override the CActParamAnim base slots
    // startIfFalling/isAnimBlendActive (base decls in CActParamAnim.hpp).
    virtual bool startIfFalling(u32 type);
    virtual bool isAnimBlendActive();

    // Only the class's own tail lives here; all fields up to +0x4E7 are
    // declared in ::CActParamAnim. name-guess: named by use.
    CfObjectMove* mObj;               // +0x4E8 owning object (CfObjectMove sets it to itself)
    // 1 no TriTree test           2 in water                  0x10 fixed level (mFixedLevelY)
    // 0x40 no ground probe once   0x80 deadly ground or fall  0x100 ground that hurts
    // 0x2000 pushed by an object  0x4000 shadow by ray        0x8000 on the ground
    // 0x10000 landed hard         0x20000 grounded            0x40000 falling
    // 0x80000 landed              0x100000 falling deep       0x400000 has just entered water
    // 0x800000 collision flag 0x8000                          0x1000000 on a volume
    // 0x2000000 hit a wall        0x4000000 on a jump gimmick 0x80000000 pushed
    ml::CFlags<u32> mMoveFlags;       // +0x4EC
    ml::CFlags<u32> mPrevMoveFlags;   // +0x4F0 of the last frame
    CfObjectMove* mParentObj;         // +0x4F4 parent object of a sub anim target
    f32 mWaterDepth;                  // +0x4F8 from the surface to the floor
    f32 mWaterY;                      // +0x4FC surface
    f32 mSwimHeight;                  // +0x500 of the feet below the surface
    f32 mSwimHeightOverride;          // +0x504
    f32 mSwimDepth;                   // +0x508 deeper water is swum in
    f32 mSwimDepthOverride;           // +0x50C
    f32 mFixedLevelY;                 // +0x510
    ml::CVec3 mClimbPos;              // +0x514 where to climb on or off
    ml::CVec3 mFloorMove;             // +0x520 step of the ground below
    int mClimbDir;                    // +0x52C 1 up, 2 down, 3 and 4 to the sides
    // 1 climbing, 2 done, 4 on from below, 8 on from above, 0x10 off at the top, 0x20 off at the bottom,
    // 0x40 moving, 0x80 entering, 0x100 approaching, 0x200 waits until the stick is released,
    // 0x400 is the player, 0x800 on the wall
    ml::CFlags<u16> mClimbFlags;      // +0x530
    s16 mFallDamage;                  // +0x532 percent of the HP
    s16 mOffGroundFrames;             // +0x534
    s16 mOffGroundFramesMax;          // +0x536
    s16 mLandFrames;                  // +0x538
    void setStateFlags();
    // Retail tests it as a returned bool in all four callers.
    bool isInDeepWater() const { return mWaterDepth > mSwimDepth; }
    // name-guess: leaves the grounded state (0x20000, 0x80000) and falls (0x40000).
    void startFall() {
        mMoveFlags.clear(0xA0000);
        mMoveFlags.set(0x40000);
    }
};

} // namespace cf

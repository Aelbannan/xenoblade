#pragma once

#include "monolib/util/flagword.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "monolib/coli/CColiNode.hpp"

namespace cf {

class CfObjectMove;

// Motion of a game object. Size 0x53C.
class CActParamAnimGame : public ::CActParamAnim {
public:
    CActParamAnimGame();
    // name-guess: bits of mMoveFlags, named after their use.
    enum MoveFlag {
        MOVE_NO_TRI_TREE = 0x1, // no TriTree test
        MOVE_IN_WATER = 0x2,
        MOVE_NO_DRIFT = 0x4, // moving ground or water does not carry it
        MOVE_AVOID_DEEP_WATER = 0x8, // stops in front of water it would have to swim in
        MOVE_FIXED_LEVEL = 0x10, // stays on mFixedLevelY
        MOVE_STOP_AT_EDGE = 0x20, // does not walk over an edge while pushed
        MOVE_SKIP_GROUND_PROBE = 0x40, // once
        MOVE_FATAL = 0x80, // deadly ground or fall
        MOVE_DAMAGE_FLOOR = 0x100, // ground that hurts
        MOVE_HOLD_AT_EDGE = 0x200, // is held when it loses the ground
        MOVE_HELD_AT_EDGE = 0x400, // and was held
        MOVE_EDGE_GRACE = 0x800, // with HOLD_AT_EDGE: may fall after mOffGroundFramesMax updates
        MOVE_SET_DOWN = 0x1000, // counts as landed in the next step, once
        MOVE_PUSHED_BY_OBJECT = 0x2000,
        MOVE_SHADOW_RAY = 0x4000, // the shadow is placed by a ray
        MOVE_ON_GROUND = 0x8000,
        MOVE_LANDED_HARD = 0x10000, // fell 10 or more and landed in this update: mFallDamage is due
        MOVE_GROUNDED = 0x20000,
        MOVE_FALLING = 0x40000,
        MOVE_LANDED = 0x80000, // the same, until the landing action starts
        MOVE_FALLING_DEEP = 0x100000,
        MOVE_ENTERED_WATER = 0x400000, // first update in the water
        MOVE_OUTDOORS = 0x800000, // the floor counts as outdoors (SCN_COLI_OUTDOORS)
        MOVE_ON_VOLUME = 0x1000000,
        MOVE_HIT_WALL = 0x2000000,
        MOVE_ON_JUMP_GIMMICK = 0x4000000,
        MOVE_OVER_WATER = 0x8000000, // the ground right below is water
        MOVE_FLOOR_FACES_DOWN = 0x20000000,
        MOVE_SUBMERGED = 0x40000000, // two units below the surface
        MOVE_PUSHED = 0x80000000,
        MOVE_ALL_OF_FRAME = 0xEB51A582 // found out anew by every update
    };

    // name-guess: values of mClimbDir, as the actor sees them.
    enum ClimbDir {
        CLIMB_DIR_NONE = 0,
        CLIMB_DIR_UP = 1,
        CLIMB_DIR_DOWN = 2,
        CLIMB_DIR_LEFT = 3,
        CLIMB_DIR_RIGHT = 4
    };

    // name-guess: bits of mClimbFlags, named after their use.
    enum ClimbFlag {
        CLIMB_ACTIVE = 0x1,
        CLIMB_DONE = 0x2,
        CLIMB_ON_BELOW = 0x4, // starts at the bottom
        CLIMB_ON_ABOVE = 0x8, // starts at the top
        CLIMB_ON = 0xC,
        CLIMB_OFF_TOP = 0x10,
        CLIMB_OFF_BOTTOM = 0x20,
        CLIMB_OFF = 0x30,
        CLIMB_MOVING = 0x40,
        CLIMB_ENTERING = 0x80,
        CLIMB_APPROACHING = 0x100,
        CLIMB_WAIT_RELEASE = 0x200, // until the stick is released
        CLIMB_PLAYER = 0x400, // is the player
        CLIMB_ON_WALL = 0x800
    };

    // Target ctor used by setupWeaponActs.
    CActParamAnimGame(CfObjectMove* owner);
    virtual ~CActParamAnimGame();
    // Overrides of CActParamAnim, slots 0xE0 and 0xE4.
    void initAnimState();
    void stepAnimFrame();
    bool startIfBattleStart(u32 type);
    bool startIfDeepWater(u32 type);
    bool startIfShallowWater(u32 type);
    bool startIfHardLanded(u32 type);
    bool startClimbOn(u32 type, u32 state);
    bool startClimbMove(u32 type, u32 state);
    bool isClimbUpAllowed() const { return !mClimbFlags.test(CLIMB_WAIT_RELEASE); }
    bool isHardLanded() const { return mMoveFlags.test(MOVE_LANDED); }
    bool isLandingDamage() const { return mMoveFlags.test(MOVE_LANDED_HARD); }
    bool isFallingDeep() const { return mMoveFlags.test(MOVE_FALLING_DEEP); }
    bool isFatal() const { return mMoveFlags.test(MOVE_FATAL); }
    int getFallDamage() const { return static_cast<s16>(mFallDamage); }
    u32 getMoveFlags() const { return mMoveFlags; }
    bool isHeld() const { return mData.mMain.mPrevFlags.test(ACT_FLAG_FACE_AFTER) && !mData.mMain.mFlags.test(ACT_FLAG_NO_FACE_AFTER); }
    void endClimb() {
        if ((mMoveFlags & MOVE_FIXED_LEVEL) && (mFlags.test(ANIM_ON_GROUND) || (mMoveFlags & MOVE_IN_WATER))) {
            mMoveFlags.clear(MOVE_FIXED_LEVEL);
        }
    }
    // Flag/float accessors emitted out of line in CfCam.cpp. name-guess: named by the bits.
    bool isInWater() const { return (mMoveFlags.mBits & MOVE_IN_WATER) != 0; }
    bool isPushedByObject() { return (mMoveFlags.mBits & MOVE_PUSHED_BY_OBJECT) != 0; }
    bool isOutdoors() { return (mMoveFlags.mBits & MOVE_OUTDOORS) != 0; }
    bool isOnVolume() { return (mMoveFlags.mBits & MOVE_ON_VOLUME) != 0; }
    bool hasHitWall() { return (mMoveFlags.mBits & MOVE_HIT_WALL) != 0; }
    bool isOnJumpGimmick() { return (mMoveFlags.mBits & MOVE_ON_JUMP_GIMMICK) != 0; }
    bool hasMoveFlag(u32 mask) { return (mMoveFlags.mBits & mask) != 0; }
    f32 getWaterDepth() { return mWaterDepth; }
    f32 getWaterY() { return mWaterY; }
    f32 getSwimDepth() { return mSwimDepth; }
    bool isClimbing() { return (mClimbFlags.mBits & CLIMB_ACTIVE) != 0; }
    bool isClimbingOn() { return (mClimbFlags.mBits & CLIMB_ON) != 0; }
    bool isClimbingOff() { return (mClimbFlags.mBits & CLIMB_OFF) != 0; }
    bool startClimbOff(u32 type, u32 state);
    bool startWallGrab(u32 type);
    bool startIfHpLow(u32 type);
    bool startIfWeaponDrawn(u32 type);
    void setJumpVelocity();
    int moveOnGround(ml::CVec3* pos, ml::CVec3* move);
    void turnToTarget();
    // name-guess: movement steps of a frame, and the probes for climbing on and off.
    void trackGroundAt();
    void updateSwim();
    void updateClimb();
    bool probeClimbOnBelow();
    bool probeClimbOnAbove();
    bool probeClimbOffTop();
    bool probeClimbOffBottom();
    bool probeClimbWall();
    void passRotYToObject();
    bool isBlending();
    virtual int startFallAnim(u32 action);
    // Overrides of CActParamAnim, slots 0xD0 and 0xDC.
    virtual bool startIfFalling(u32 type);
    virtual bool isAnimBlendActive();

    // What the game adds to ::CActParamAnim. name-guess: named by use.
    CfObjectMove* mObj;               // +0x4E8 owning object (CfObjectMove sets it to itself)
    ml::CFlags<u32> mMoveFlags;       // +0x4EC MoveFlag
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
    int mClimbDir;                    // +0x52C ClimbDir
    ml::CFlags<u16> mClimbFlags;      // +0x530 ClimbFlag
    s16 mFallDamage;                  // +0x532 percent of the HP
    s16 mOffGroundFrames;             // +0x534
    s16 mOffGroundFramesMax;          // +0x536
    s16 mLandFrames;                  // +0x538
    void setStateFlags();
    // A bool: all four callers test it as one.
    bool isInDeepWater() const { return mWaterDepth > mSwimDepth; }
    // name-guess: leaves the grounded state and falls.
    void startFall() {
        mMoveFlags.clear(MOVE_GROUNDED | MOVE_LANDED);
        mMoveFlags.set(MOVE_FALLING);
    }
};

} // namespace cf

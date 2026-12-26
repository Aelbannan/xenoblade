#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

namespace LOD {

/**
 * One wandering point (name-guess).
 */
struct LODWanderPoint {
    ml::CVec3 mVel;     // 0x00
    ml::CVec3 mPos;     // 0x0C
    ml::CVec3 mDir;     // 0x18  random unit direction of the push
};

/**
 * One chain of three points: the first is fixed, the other two swing (name-guess).
 */
struct LODSwingChain {
    ml::CVec3 mPos[3];  // 0x00
    ml::CVec3 mVel[3];  // 0x24
    ml::CVec3 mDir;     // 0x48  random unit direction of the push
    ml::CMat34 mTipMtx;          // 0x54  orientation from point 0 to point 2
    ml::CMat34 mMidMtx;          // 0x84  orientation from point 0 to point 1
};

// Wandering points and swinging chains that the elements of a map follow. (name-guess)
class LODSwing {
public:
    LODSwing();
    ~LODSwing();
    void reset();
    void update(int flags, f32 frames);
    void setWind(int wind); // 0 none to 3 storm
    void advance(int flags, f32 frames);
    void updateWanderPoint(LODWanderPoint* e);
    void updateStandingChain(LODSwingChain* e, f32 rate);
    void updateHangingChain(LODSwingChain* e, f32 rate);
    void updateLyingChain(LODSwingChain* e, f32 rate);

    LODWanderPoint mWanderPoints[8]; // 0x000..0x11f
    LODSwingChain mChains[24]; // 0x120..0x11ff  three sets of eight: standing, hanging, lying

private:
    // name-guess, like the others here: strength of the wind, drawn again when mChangeTimer runs out.
    f32 mPowerRange;                // 0x1200
    f32 mPowerMin;                  // 0x1204
    f32 mPower;                     // 0x1208 mPowerMin plus a random part of mPowerRange

public:
    f32 mPlaySpeed;                 // 0x120C

private:
    f32 mStep;                      // 0x1210 frames of the current update
    f32 mChangeInterval;            // 0x1214 longest time between two changes
    f32 mChangeTimer;               // 0x1218
    u32 mWind;                 // 0x121C
};

} // namespace LOD

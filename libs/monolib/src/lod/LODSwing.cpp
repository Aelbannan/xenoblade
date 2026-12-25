// Swinging chains and wandering points that move grass, leaves and billboards of
// the map.

#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <revolution/MTX.h>
#include <revolution/mtx/vec.h>
#include "monolib/lod/LODSwing.hpp"  // LOD::LODSwing definition
#include "monolib/lod/LODManager.hpp"  // enclosing LOD manager
#include "monolib/lod/LODMemMan.hpp"   // provides full LOD::LODMemMan definition
#include "monolib/math/CQuat.hpp"
#include "monolib/math/CVec3.hpp"      // ml::CVec3 + nw4r math inlines (VEC3*, FrSqrt, Warning)

using LOD::LODSwingChain;
using LOD::LODWanderPoint;

LOD::LODSwing::LODSwing() {
    this->initLodState();
}

LOD::LODSwing::~LODSwing() {}

// Clears the walkers and chain velocities, gives every chain a
// random horizontal direction, and lays the chains out by batch: up from the
// origin, down from it, and along X.
void LOD::LODSwing::initLodState() {
    for (int i = 0; i < 8; i++) {
        mWalks[i].mVel.set(0.0f, 0.0f, 0.0f);
        mWalks[i].mPos.set(0.0f, 0.0f, 0.0f);
        mWalks[i].mDir.set(0.0f, 0.0f, 1.0f);
    }

    // Identity matrices and a random horizontal direction.
    for (int i = 0; i < 24; i++) {
        LODSwingChain* e = &mElems[i];
        e->mMtxA.setUnit();
        e->mMtxB.setUnit();
        e->mDir.set(0.01f * (rand() % 100) - 0.5f, 0.0f, 0.01f * (rand() % 100) - 0.5f);
        if (e->mDir.x || e->mDir.y || e->mDir.z) {
            e->mDir.normalizeSub();
        } else {
            e->mDir.set(0.0f, 0.0f, 1.0f);
        }
    }

    // Rest positions: up from the origin, down to the origin, and along X.
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 3; j++) {
            mElems[i].mPos[j].set(0.0f, j, 0.0f);
            mElems[i].mVel[j].setZero();
        }
    }
    for (int i = 8; i < 16; i++) {
        for (int j = 0; j < 3; j++) {
            mElems[i].mPos[j].set(0.0f, 2 - j, 0.0f);
            mElems[i].mVel[j].setZero();
        }
    }
    for (int i = 16; i < 24; i++) {
        for (int j = 0; j < 3; j++) {
            mElems[i].mPos[j].set(j, 0.0f, 0.0f);
            mElems[i].mVel[j].setZero();
        }
    }

    // Tail fields: blend limits, frame step and the 10-frame reset counter.
    mPowerRange = 0.3f;
    mPowerMin = 0.1f;
    mPower = 0.6f;
    mPlaySpeed = 1.0f;
    mStep = 1.0f;
    mChangeInterval = 10.0f;
    mChangeTimer = 10.0f;
    mVariation = 0xa;
}

void LOD::LODSwing::isLodActive(int flags, f32 scale) { advanceLodAnim(flags, scale); }

void LOD::LODSwing::setVariation(int type) {
    mVariation = type;
    if (type == 0) {
        mPowerRange = 0.0f;
        mPowerMin = 0.0f;
        mPower = 0.0f;
        return;
    }
    if (type == 1) {
        mPowerRange = 0.3f;
        mPowerMin = 0.1f;
        mPower = 0.3f;
        return;
    }
    if (type == 2) {
        mPowerRange = 0.5f;
        mPowerMin = 0.1f;
        mPower = 0.5f;
        return;
    }
    mPowerRange = 1.5f;
    mPowerMin = 0.5f;
    mPower = 1.5f;
}

// Advance the animation by `scale`; when the countdown runs
// out, pick a new countdown and blend factor, then step the walkers and the
// chain batches that `flags` selects.

void LOD::LODSwing::advanceLodAnim(int flags, f32 scale) {
    f32 step = mPlaySpeed * scale;
    mStep = step;
    f32 counter = mChangeTimer - step;
    mChangeTimer = counter;
    if (counter <= 0.0f) {
        mChangeTimer = mChangeInterval * ((rand() % 1000) / 1000.0f);
        mPower = mPowerRange * ((rand() % 20) / 20.0f) + mPowerMin;
    }
    if (flags & 0x8) {
        for (int i = 0; i < 8; i++) {
            updateLodWalk(&mWalks[i]);
        }
    }
    if (flags & 0x10) {
        for (int i = 0; i < 8; i++) {
            updateLodBatch0(&mElems[i], 0.4f);
        }
    }
    if (flags & 0x20) {
        for (int i = 0; i < 8; i++) {
            updateLodBatch1(&mElems[i + 8], 0.4f);
        }
    }
    if (flags & 0x40) {
        for (int i = 0; i < 8; i++) {
            updateLodBatch2(&mElems[i + 16], 0.4f);
        }
    }
}

// Each walker turns its direction at random, is pushed along it
// with a damped velocity, and is pulled back when it strays from the origin.
void LOD::LODSwing::updateLodWalk(LODWanderPoint* e) {
    ml::CVec3 t;
    ml::CVec3 delta;
    ml::CVec3 tmp;

    f32 push, turnY, turnZ;
    push = 0.11f * (mPower * (0.002f * (rand() % 500)));
    turnZ = mStep * (0.002f * (rand() % 500) - 0.5f);
    turnY = mStep * (0.002f * (rand() % 500) - 0.5f);
    f32 offset = mStep * (0.002f * (rand() % 500) - 0.5f);

    tmp.x = offset;
    tmp.y = turnY;
    tmp.z = turnZ;
    nw4r::math::VEC3Add(e->mDir, e->mDir, tmp);

    e->mDir.normalizeSub();

    // Push along the direction.
    t.y = e->mDir.y * push;
    t.x = e->mDir.x * push;
    t.z = e->mDir.z * push;
    nw4r::math::VEC3Scale(delta, t, 0.033333335f * mStep);
    nw4r::math::VEC3Add(e->mVel, e->mVel, delta);

    // Pull back when far from the origin.
    t.set(-e->mPos.x, -e->mPos.y, -e->mPos.z);
    f32 mag = PSVECMag(t);
    if (mag >= 0.0001f) {
        f32 s = 0.02f * mag;
        nw4r::math::VEC3Scale(delta, t, mStep * (1.0f / mag * s));
        nw4r::math::VEC3Add(e->mVel, e->mVel, delta);
    }

    // Move, then damp the velocity.
    nw4r::math::VEC3Scale(delta, e->mVel, mStep);
    nw4r::math::VEC3Add(e->mPos, e->mPos, delta);
    nw4r::math::VEC3Scale(e->mVel, e->mVel, 1.0f - 0.03f * mStep);
}

// Moves one three-point chain (elements 0-7) that stands on
// its fixed first point: a random push, two springs, a pull back to the rest
// positions, then the two orientation matrices against the Y axis.
void LOD::LODSwing::updateLodBatch0(LODSwingChain* e, f32 rate) {
    static f32 velocityScale = 0.005f;
    ml::CVec3 dir;
    ml::CVec3 rnd;
    ml::CVec3 diff;
    ml::CVec3 velDiff;
    ml::CVec3 force;
    ml::CQuat quat;
    ml::CVec3 axis;

    f32 step = mStep * rate;
    f32 push = mPower * (0.002f * (rand() % 500));
    rnd.set(mStep * (0.4f * (0.002f * (rand() % 500) - 0.5f)),
            0.0f,
            mStep * (0.4f * (0.002f * (rand() % 500) - 0.5f)));
    nw4r::math::VEC3Add(e->mDir, e->mDir, rnd);
    e->mDir.normalizeSub();
    dir.y = e->mDir.y * push;
    dir.x = e->mDir.x * push;
    dir.z = e->mDir.z * push;

    // Springs of rest length 1 between neighbouring points, damped along the spring.
    for (int i = 0; i < 2; i++) {
        // The operands are cast here like in CVec3's own members: retail passes them without
        // the call that the conversion operator would add.
        nw4r::math::VEC3Sub(diff, (const nw4r::math::VEC3*)&e->mPos[i], (const nw4r::math::VEC3*)&e->mPos[i + 1]);
        f32 len = PSVECMag(diff);
        f32 stretch = 0.4f * (len - 1.0f);
        nw4r::math::VEC3Sub(velDiff, (const nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i + 1]);
        f32 dot = ml::CVec3::dot(velDiff, diff);
        f32 inv;
        if (len >= 0.0001f) {
            inv = 1.0f / len;
        } else {
            inv = 10000.0f;
        }
        f32 drag = inv * (0.5f * dot);
        nw4r::math::VEC3Scale(force, diff, inv);
        nw4r::math::VEC3Scale(force, force, -(stretch + drag) * step);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i], force);
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&e->mVel[i + 1], (const nw4r::math::VEC3*)&e->mVel[i + 1], force);
    }

    // Pull the two moving points back to their rest positions.
    for (int i = 1; i < 3; i++) {
        diff.set(-e->mPos[i].x, i - e->mPos[i].y, -e->mPos[i].z);
        f32 len = PSVECMag(diff);
        if (len >= 0.0001f) {
            f32 pull = 0.13f * len;
            nw4r::math::VEC3Scale(force, diff, 1.0f / len);
            nw4r::math::VEC3Scale(force, force, pull * step);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i], force);
        }
    }

    // Push the end point along the random direction, and the middle one by a random part of it.
    nw4r::math::VEC3Scale(force, dir, 0.033333335f * step);
    nw4r::math::VEC3Add(e->mVel[2], e->mVel[2], force);
    force.x *= velocityScale * (rand() % 100 + 100);
    force.y *= velocityScale * (rand() % 100 + 100);
    force.z *= velocityScale * (rand() % 100 + 100);
    nw4r::math::VEC3Add(e->mVel[1], e->mVel[1], force);

    f32 damp = 1.0f - 0.02f * step;
    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale((nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i], damp);
        e->mVel[i].clamp(0.3f);
    }

    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(dir, (const nw4r::math::VEC3*)&e->mVel[i], step);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&e->mPos[i], (const nw4r::math::VEC3*)&e->mPos[i], dir);
    }

    // Orient both matrices along the lines from the fixed point.
    nw4r::math::VEC3Sub(axis, e->mPos[2], e->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitY, axis);
    e->mMtxA.setRotQuat(quat);

    nw4r::math::VEC3Sub(axis, e->mPos[1], e->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitY, axis);
    e->mMtxB.setRotQuat(quat);

    e->mVel[0].setZero();
}

// The same chain hanging down from its fixed first point
// (elements 8-15); the push is random in all three axes.
void LOD::LODSwing::updateLodBatch1(LODSwingChain* e, f32 rate) {
    static f32 velocityScale = 0.005f;
    ml::CVec3 dir;
    ml::CVec3 rnd;
    ml::CVec3 diff;
    ml::CVec3 velDiff;
    ml::CVec3 force;
    ml::CQuat quat;
    ml::CVec3 axis;

    f32 step = mStep * rate;
    f32 push = mPower * (0.002f * (rand() % 500));
    rnd.set(mStep * (0.4f * (0.002f * (rand() % 500) - 0.5f)),
            mStep * (0.4f * (0.002f * (rand() % 500) - 0.5f)),
            mStep * (0.4f * (0.002f * (rand() % 500) - 0.5f)));
    nw4r::math::VEC3Add(e->mDir, e->mDir, rnd);
    e->mDir.normalizeSub();
    dir.y = e->mDir.y * push;
    dir.x = e->mDir.x * push;
    dir.z = e->mDir.z * push;

    // Springs of rest length 1 between neighbouring points, damped along the spring.
    for (int i = 0; i < 2; i++) {
        // The operands are cast here like in CVec3's own members: retail passes them without
        // the call that the conversion operator would add.
        nw4r::math::VEC3Sub(diff, (const nw4r::math::VEC3*)&e->mPos[i], (const nw4r::math::VEC3*)&e->mPos[i + 1]);
        f32 len = PSVECMag(diff);
        f32 stretch = 0.4f * (len - 1.0f);
        nw4r::math::VEC3Sub(velDiff, (const nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i + 1]);
        f32 dot = ml::CVec3::dot(velDiff, diff);
        f32 inv;
        if (len >= 0.0001f) {
            inv = 1.0f / len;
        } else {
            inv = 10000.0f;
        }
        f32 drag = inv * (0.5f * dot);
        nw4r::math::VEC3Scale(force, diff, inv);
        nw4r::math::VEC3Scale(force, force, -(stretch + drag) * step);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i], force);
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&e->mVel[i + 1], (const nw4r::math::VEC3*)&e->mVel[i + 1], force);
    }

    // Pull the two moving points back to their rest positions.
    for (int i = 1; i < 3; i++) {
        diff.set(-e->mPos[i].x, (2 - i) - e->mPos[i].y, -e->mPos[i].z);
        f32 len = PSVECMag(diff);
        if (len >= 0.0001f) {
            f32 pull = 0.13f * len;
            nw4r::math::VEC3Scale(force, diff, 1.0f / len);
            nw4r::math::VEC3Scale(force, force, pull * step);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i], force);
        }
    }

    // Push the end point along the random direction, and the middle one by a random part of it.
    nw4r::math::VEC3Scale(force, dir, 0.033333335f * step);
    nw4r::math::VEC3Add(e->mVel[2], e->mVel[2], force);
    force.x *= velocityScale * (rand() % 100 + 100);
    force.y *= velocityScale * (rand() % 100 + 100);
    force.z *= velocityScale * (rand() % 100 + 100);
    nw4r::math::VEC3Add(e->mVel[1], e->mVel[1], force);

    f32 damp = 1.0f - 0.02f * step;
    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale((nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i], damp);
        e->mVel[i].clamp(0.3f);
    }

    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(dir, (const nw4r::math::VEC3*)&e->mVel[i], step);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&e->mPos[i], (const nw4r::math::VEC3*)&e->mPos[i], dir);
    }

    // Orient both matrices along the lines from the fixed point.
    nw4r::math::VEC3Sub(axis, e->mPos[2], e->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3(0.0f, -1.0f, 0.0f), axis);
    e->mMtxA.setRotQuat(quat);

    nw4r::math::VEC3Sub(axis, e->mPos[1], e->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3(0.0f, -1.0f, 0.0f), axis);
    e->mMtxB.setRotQuat(quat);

    e->mVel[0].setZero();
}

// The same chain lying along the X axis (elements 16-23).
void LOD::LODSwing::updateLodBatch2(LODSwingChain* e, f32 rate) {
    static f32 velocityScale = 0.005f;
    ml::CVec3 dir;
    ml::CVec3 rnd;
    ml::CVec3 diff;
    ml::CVec3 velDiff;
    ml::CVec3 force;
    ml::CQuat quat;
    ml::CVec3 axis;

    f32 step = mStep * rate;
    f32 push = mPower * (0.002f * (rand() % 500));
    rnd.set(0.0f,
            mStep * (0.4f * (0.002f * (rand() % 500) - 0.5f)),
            mStep * (0.4f * (0.002f * (rand() % 500) - 0.5f)));
    nw4r::math::VEC3Add(e->mDir, e->mDir, rnd);
    e->mDir.normalizeSub();
    dir.y = e->mDir.y * push;
    dir.x = e->mDir.x * push;
    dir.z = e->mDir.z * push;

    // Springs of rest length 1 between neighbouring points, damped along the spring.
    for (int i = 0; i < 2; i++) {
        // The operands are cast here like in CVec3's own members: retail passes them without
        // the call that the conversion operator would add.
        nw4r::math::VEC3Sub(diff, (const nw4r::math::VEC3*)&e->mPos[i], (const nw4r::math::VEC3*)&e->mPos[i + 1]);
        f32 len = PSVECMag(diff);
        f32 stretch = 0.4f * (len - 1.0f);
        nw4r::math::VEC3Sub(velDiff, (const nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i + 1]);
        f32 dot = ml::CVec3::dot(velDiff, diff);
        f32 inv;
        if (len >= 0.0001f) {
            inv = 1.0f / len;
        } else {
            inv = 10000.0f;
        }
        f32 drag = inv * (0.5f * dot);
        nw4r::math::VEC3Scale(force, diff, inv);
        nw4r::math::VEC3Scale(force, force, -(stretch + drag) * step);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i], force);
        nw4r::math::VEC3Sub((nw4r::math::VEC3*)&e->mVel[i + 1], (const nw4r::math::VEC3*)&e->mVel[i + 1], force);
    }

    // Pull the two moving points back to their rest positions.
    for (int i = 1; i < 3; i++) {
        diff.set(i - e->mPos[i].x, -e->mPos[i].y, -e->mPos[i].z);
        f32 len = PSVECMag(diff);
        if (len >= 0.0001f) {
            f32 pull = 0.13f * len;
            nw4r::math::VEC3Scale(force, diff, 1.0f / len);
            nw4r::math::VEC3Scale(force, force, pull * step);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i], force);
        }
    }

    // Push the end point along the random direction, and the middle one by a random part of it.
    nw4r::math::VEC3Scale(force, dir, 0.033333335f * step);
    nw4r::math::VEC3Add(e->mVel[2], e->mVel[2], force);
    force.x *= velocityScale * (rand() % 100 + 100);
    force.y *= velocityScale * (rand() % 100 + 100);
    force.z *= velocityScale * (rand() % 100 + 100);
    nw4r::math::VEC3Add(e->mVel[1], e->mVel[1], force);

    f32 damp = 1.0f - 0.02f * step;
    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale((nw4r::math::VEC3*)&e->mVel[i], (const nw4r::math::VEC3*)&e->mVel[i], damp);
        e->mVel[i].clamp(0.3f);
    }

    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(dir, (const nw4r::math::VEC3*)&e->mVel[i], step);
        nw4r::math::VEC3Add((nw4r::math::VEC3*)&e->mPos[i], (const nw4r::math::VEC3*)&e->mPos[i], dir);
    }

    // Orient both matrices along the lines from the fixed point.
    nw4r::math::VEC3Sub(axis, e->mPos[2], e->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitX, axis);
    e->mMtxA.setRotQuat(quat);

    nw4r::math::VEC3Sub(axis, e->mPos[1], e->mPos[0]);
    axis.normalizeSub();
    quat.setFromTo(ml::CVec3::unitX, axis);
    e->mMtxB.setRotQuat(quat);

    e->mVel[0].setZero();
}

// The frame was set from outside: updates the collision once, also of an element
// that is stopped.
void LODElem::checkLodFlagState() {
    u32 v = mFlags | 0x20000;
    mFlags = v;
    if (!(v & 0x40)) {
        return;
    }
    mFlags = (v & ~0x40) | 0x100;
}

void LOD::LODManager::initElementBuffers(u32 handle, u32 size) {
    mMemMan.initElementBuffers(handle, size);
}

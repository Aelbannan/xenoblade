// Translation unit for LOD::UnkClass_8046A530.
// Full layout information is in UnkClass_8046A530.hpp.

#include <harness_catalog.h>
#include <PowerPC_EABI_Support/MSL_C/MSL_Common/rand.h>
#include <revolution/MTX.h>
#include <revolution/mtx/vec.h>
#include "monolib/lod/UnkClass_8046A530.hpp"  // LOD::UnkClass_8046A530 definition
#include "monolib/lod/UnkClass_8046D144.hpp"  // enclosing LOD manager
#include "monolib/lod/LODMemMan.hpp"   // provides full LOD::LODMemMan definition
#include "monolib/core/code_804E36DC.hpp"  // declares operator delete(C ABI)
#include "monolib/math/CQuat.hpp"
#include "monolib/math/CVec3.hpp"      // ml::CVec3 + nw4r math inlines (VEC3*, FrSqrt, Warning)

// .sdata2 constants are written as source literals; MWCC emits the TU's own
// literal pool in first-use order, matching the retail 0x68-byte pool.

// .sdata constants (defined below in the data block).
extern f32 sLodBatch0VelocityScale;    // 0.005f
extern f32 sLodBatch1VelocityScale;    // 0.005f
extern f32 sLodBatch2VelocityScales[2]; // 0.005f (updateLodBatch2 velocity constant)

// Warning() file / format rodata strings (nw4r db assert).

using LOD::LODElement_8046A530;
using LOD::LODWalkElem_8046A530;

// name-guess: limits each component to [-limit, limit]; retail applies it to both moving points.
static inline void clampComponents(ml::CVec3& vec, f32 limit) {
    if (vec.x > limit) vec.x = limit;
    if (vec.y > limit) vec.y = limit;
    if (vec.z > limit) vec.z = limit;
    if (vec.x < -limit) vec.x = -limit;
    if (vec.y < -limit) vec.y = -limit;
    if (vec.z < -limit) vec.z = -limit;
}

// name-guess: shortest rotation taking `up` onto the unit vector `axis`; a half turn about Y when they
// are opposite. Both orientation matrices of all three batches use it (retail builds a new `up`
// temporary for each of updateLodBatch1's two uses).
static inline void setRotationBetween(ml::CQuat& quat, const ml::CVec3& up, const ml::CVec3& axis) {
    f32 dot = ml::CVec3::dot(up, axis);
    if (dot < -0.9999f) {
        quat.set(0.0f, 1.0f, 0.0f, 0.0f);
    } else {
        ml::CVec3 cross;
        PSVECCrossProduct(up, axis, cross);
        f32 w = nw4r::math::FSqrt(2.0f * (1.0f + dot));
        f32 inv = 1.0f / w;
        quat.x = cross.x * inv;
        quat.y = cross.y * inv;
        quat.z = cross.z * inv;
        quat.w = 0.5f * w;
    }
}

/**
 * Forwarder tail call into the embedded LODMemMan's buffer init (retail:
 * `addi r3, r3, 0xa44; b LODMemMan::initElementBuffers`).  Called from the
 * CTaskLOD factory with (handle, size); the LODMemMan is a member of the
 * enclosing manager, so this is a method of that class.
 */
void LOD::UnkClass_8046D144::initElementBuffers(u32 handle, u32 size) {
    mMemMan.initElementBuffers(handle, size);
}

// ---------------------------------------------------------------------------
// checkLodFlagState: OR 0x20000 into the flag word at 0x00 and store it.  If bit
// 0x40 was set in the result, stop; otherwise clear bit 0x40 and set bit
// 0x100.
// ---------------------------------------------------------------------------
void LODElem20::checkLodFlagState() {
    u32 v = field_0x0 | 0x20000;
    field_0x0 = v;
    if (!(v & 0x40)) {
        return;
    }
    field_0x0 = (v & ~0x40) | 0x100;
}

// ---------------------------------------------------------------------------
// Destructor (empty body): MWCC emits the deleting-dtor shape (operator
// delete when the pointer and the deletion flag are both non-zero) and the
// no-action extab record retail carries.
// ---------------------------------------------------------------------------
LOD::UnkClass_8046A530::~UnkClass_8046A530() {}

// ---------------------------------------------------------------------------
// Constructor (retail 8046E500, directly before the dtor).  MWCC's implicit
// member-array initialization of mElems[24] (whose elements hold ml::CVec3
// v[7] with an empty ctor) produces the retail range check at +0x1d4..+0x1200,
// followed by initLodState().
// ---------------------------------------------------------------------------
LOD::UnkClass_8046A530::UnkClass_8046A530() {
    this->initLodState();
}


// ---------------------------------------------------------------------------
// initLodState: clears the walkers and chain velocities, gives every chain a
// random horizontal direction, and lays the chains out by batch: up from the
// origin, down from it, and along X.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046A530::initLodState() {
    for (int i = 0; i < 8; i++) {
        mWalks[i].mVel.set(0.0f, 0.0f, 0.0f);
        mWalks[i].mPos.set(0.0f, 0.0f, 0.0f);
        mWalks[i].mDir.set(0.0f, 0.0f, 1.0f);
    }

    // Identity matrices and a random horizontal direction.
    for (int i = 0; i < 24; i++) {
        LODElement_8046A530* e = &mElems[i];
        PSMTXIdentity(e->mMtxA);
        PSMTXIdentity(e->mMtxB);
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
    field_0x1200 = 0.3f;
    field_0x1204 = 0.1f;
    field_0x1208 = 0.6f;
    field_0x120C = 1.0f;
    field_0x1210 = 1.0f;
    field_0x1214 = 10.0f;
    field_0x1218 = 10.0f;
    field_0x121C = 0xa;
}


void LOD::UnkClass_8046A530::isLodActive(int flags, f32 scale) { advanceLodAnim(flags, scale); }

// ---------------------------------------------------------------------------
// setVariation: record the type at 0x121c and set the 0x1200/0x1204/0x1208
// floats from per-type constants.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046A530::setVariation(int type) {
    field_0x121C = type;
    if (type == 0) {
        field_0x1200 = 0.0f;
        field_0x1204 = 0.0f;
        field_0x1208 = 0.0f;
        return;
    }
    if (type == 1) {
        field_0x1200 = 0.3f;
        field_0x1204 = 0.1f;
        field_0x1208 = 0.3f;
        return;
    }
    if (type == 2) {
        field_0x1200 = 0.5f;
        field_0x1204 = 0.1f;
        field_0x1208 = 0.5f;
        return;
    }
    field_0x1200 = 1.5f;
    field_0x1204 = 0.5f;
    field_0x1208 = 1.5f;
}

// ---------------------------------------------------------------------------
// advanceLodAnim: advance the animation by `scale`; when the countdown runs
// out, pick a new countdown and blend factor, then step the walkers and the
// chain batches that `flags` selects.
// ---------------------------------------------------------------------------

void LOD::UnkClass_8046A530::advanceLodAnim(int flags, f32 scale) {
    f32 step = field_0x120C * scale;
    field_0x1210 = step;
    f32 counter = field_0x1218 - step;
    field_0x1218 = counter;
    if (counter <= 0.0f) {
        // Randomize the countdown (0..999 / 1000 of the 0x1214 range) and the
        // 0x1208 element (blend 0x1200 / 0x1204 by a 0..19 / 20 factor).
        field_0x1218 = field_0x1214 * ((rand() % 1000) / 1000.0f);
        field_0x1208 = field_0x1200 * ((rand() % 20) / 20.0f) + field_0x1204;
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

// ---------------------------------------------------------------------------
// updateLodWalk: each walker turns its direction at random, is pushed along it
// with a damped velocity, and is pulled back when it strays from the origin.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046A530::updateLodWalk(LODWalkElem_8046A530* e) {
    ml::CVec3 t;
    ml::CVec3 tmp3;
    ml::CVec3 tmp;

    f32 push, turnY, turnZ;
    push = 0.11f * (field_0x1208 * (0.002f * (rand() % 500)));
    turnZ = field_0x1210 * (0.002f * (rand() % 500) - 0.5f);
    turnY = field_0x1210 * (0.002f * (rand() % 500) - 0.5f);
    f32 f0 = field_0x1210 * (0.002f * (rand() % 500) - 0.5f);

    tmp.x = f0;
    tmp.y = turnY;
    tmp.z = turnZ;
    nw4r::math::VEC3Add(e->mDir, e->mDir, tmp);

    e->mDir.normalizeSub();

    // Push along the direction.
    t.y = e->mDir.y * push;
    t.x = e->mDir.x * push;
    t.z = e->mDir.z * push;
    nw4r::math::VEC3Scale(tmp3, t, 0.033333335f * field_0x1210);
    nw4r::math::VEC3Add(e->mVel, e->mVel, tmp3);

    // Pull back when far from the origin.
    t.set(-e->mPos.x, -e->mPos.y, -e->mPos.z);
    f32 mag = PSVECMag(t);
    if (mag >= 0.0001f) {
        f32 s = 0.02f * mag;
        nw4r::math::VEC3Scale(tmp3, t, field_0x1210 * (1.0f / mag * s));
        nw4r::math::VEC3Add(e->mVel, e->mVel, tmp3);
    }

    // Move, then damp the velocity.
    nw4r::math::VEC3Scale(tmp3, e->mVel, field_0x1210);
    nw4r::math::VEC3Add(e->mPos, e->mPos, tmp3);
    nw4r::math::VEC3Scale(e->mVel, e->mVel, 1.0f - 0.03f * field_0x1210);
}

// ---------------------------------------------------------------------------
// updateLodBatch0: moves one three-point chain (elements 0-7) that stands on
// its fixed first point: a random push, two springs, a pull back to the rest
// positions, then the two orientation matrices against the Y axis.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046A530::updateLodBatch0(LODElement_8046A530* e, f32 rate) {
    ml::CVec3 dir;
    ml::CVec3 rnd;
    ml::CVec3 diff;
    ml::CVec3 velDiff;
    ml::CVec3 force;
    ml::CQuat quat;
    ml::CVec3 axis;

    f32 step = field_0x1210 * rate;
    f32 push = field_0x1208 * (0.002f * (rand() % 500));
    rnd.set(field_0x1210 * (0.4f * (0.002f * (rand() % 500) - 0.5f)),
            0.0f,
            field_0x1210 * (0.4f * (0.002f * (rand() % 500) - 0.5f)));
    nw4r::math::VEC3Add(e->mDir, e->mDir, rnd);
    e->mDir.normalizeSub();
    dir.y = e->mDir.y * push;
    dir.x = e->mDir.x * push;
    dir.z = e->mDir.z * push;

    // Springs of rest length 1 between neighbouring points, damped along the spring.
    for (int i = 0; i < 2; i++) {
        nw4r::math::VEC3Sub(diff, e->mPos[i], e->mPos[i + 1]);
        f32 len = PSVECMag(diff);
        f32 stretch = 0.4f * (len - 1.0f);
        nw4r::math::VEC3Sub(velDiff, e->mVel[i], e->mVel[i + 1]);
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
        nw4r::math::VEC3Add(e->mVel[i], e->mVel[i], force);
        nw4r::math::VEC3Sub(e->mVel[i + 1], e->mVel[i + 1], force);
    }

    // Pull the two moving points back to their rest positions.
    for (int i = 1; i < 3; i++) {
        diff.set(-e->mPos[i].x, i - e->mPos[i].y, -e->mPos[i].z);
        f32 len = PSVECMag(diff);
        if (len >= 0.0001f) {
            f32 pull = 0.13f * len;
            nw4r::math::VEC3Scale(force, diff, 1.0f / len);
            nw4r::math::VEC3Scale(force, force, pull * step);
            nw4r::math::VEC3Add(e->mVel[i], e->mVel[i], force);
        }
    }

    // Push the end point along the random direction, and the middle one by a random part of it.
    nw4r::math::VEC3Scale(force, dir, 0.033333335f * step);
    nw4r::math::VEC3Add(e->mVel[2], e->mVel[2], force);
    force.x *= sLodBatch0VelocityScale * (rand() % 100 + 100);
    force.y *= sLodBatch0VelocityScale * (rand() % 100 + 100);
    force.z *= sLodBatch0VelocityScale * (rand() % 100 + 100);
    nw4r::math::VEC3Add(e->mVel[1], e->mVel[1], force);

    f32 damp = 1.0f - 0.02f * step;
    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(e->mVel[i], e->mVel[i], damp);
        clampComponents(e->mVel[i], 0.3f);
    }

    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(dir, e->mVel[i], step);
        nw4r::math::VEC3Add(e->mPos[i], e->mPos[i], dir);
    }

    // Orient both matrices along the lines from the fixed point.
    nw4r::math::VEC3Sub(axis, e->mPos[2], e->mPos[0]);
    axis.normalizeSub();
    setRotationBetween(quat, ml::CVec3::unitY, axis);
    PSMTXQuat(e->mMtxA, quat);

    nw4r::math::VEC3Sub(axis, e->mPos[1], e->mPos[0]);
    axis.normalizeSub();
    setRotationBetween(quat, ml::CVec3::unitY, axis);
    PSMTXQuat(e->mMtxB, quat);

    e->mVel[0].setZero();
}

// ---------------------------------------------------------------------------
// updateLodBatch1: the same chain hanging down from its fixed first point
// (elements 8-15); the push is random in all three axes.
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046A530::updateLodBatch1(LODElement_8046A530* e, f32 rate) {
    ml::CVec3 dir;
    ml::CVec3 rnd;
    ml::CVec3 diff;
    ml::CVec3 velDiff;
    ml::CVec3 force;
    ml::CQuat quat;
    ml::CVec3 axis;

    f32 step = field_0x1210 * rate;
    f32 push = field_0x1208 * (0.002f * (rand() % 500));
    rnd.set(field_0x1210 * (0.4f * (0.002f * (rand() % 500) - 0.5f)),
            field_0x1210 * (0.4f * (0.002f * (rand() % 500) - 0.5f)),
            field_0x1210 * (0.4f * (0.002f * (rand() % 500) - 0.5f)));
    nw4r::math::VEC3Add(e->mDir, e->mDir, rnd);
    e->mDir.normalizeSub();
    dir.y = e->mDir.y * push;
    dir.x = e->mDir.x * push;
    dir.z = e->mDir.z * push;

    // Springs of rest length 1 between neighbouring points, damped along the spring.
    for (int i = 0; i < 2; i++) {
        nw4r::math::VEC3Sub(diff, e->mPos[i], e->mPos[i + 1]);
        f32 len = PSVECMag(diff);
        f32 stretch = 0.4f * (len - 1.0f);
        nw4r::math::VEC3Sub(velDiff, e->mVel[i], e->mVel[i + 1]);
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
        nw4r::math::VEC3Add(e->mVel[i], e->mVel[i], force);
        nw4r::math::VEC3Sub(e->mVel[i + 1], e->mVel[i + 1], force);
    }

    // Pull the two moving points back to their rest positions.
    for (int i = 1; i < 3; i++) {
        diff.set(-e->mPos[i].x, (2 - i) - e->mPos[i].y, -e->mPos[i].z);
        f32 len = PSVECMag(diff);
        if (len >= 0.0001f) {
            f32 pull = 0.13f * len;
            nw4r::math::VEC3Scale(force, diff, 1.0f / len);
            nw4r::math::VEC3Scale(force, force, pull * step);
            nw4r::math::VEC3Add(e->mVel[i], e->mVel[i], force);
        }
    }

    // Push the end point along the random direction, and the middle one by a random part of it.
    nw4r::math::VEC3Scale(force, dir, 0.033333335f * step);
    nw4r::math::VEC3Add(e->mVel[2], e->mVel[2], force);
    force.x *= sLodBatch1VelocityScale * (rand() % 100 + 100);
    force.y *= sLodBatch1VelocityScale * (rand() % 100 + 100);
    force.z *= sLodBatch1VelocityScale * (rand() % 100 + 100);
    nw4r::math::VEC3Add(e->mVel[1], e->mVel[1], force);

    f32 damp = 1.0f - 0.02f * step;
    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(e->mVel[i], e->mVel[i], damp);
        clampComponents(e->mVel[i], 0.3f);
    }

    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(dir, e->mVel[i], step);
        nw4r::math::VEC3Add(e->mPos[i], e->mPos[i], dir);
    }

    // Orient both matrices along the lines from the fixed point.
    nw4r::math::VEC3Sub(axis, e->mPos[2], e->mPos[0]);
    axis.normalizeSub();
    setRotationBetween(quat, ml::CVec3(0.0f, -1.0f, 0.0f), axis);
    PSMTXQuat(e->mMtxA, quat);

    nw4r::math::VEC3Sub(axis, e->mPos[1], e->mPos[0]);
    axis.normalizeSub();
    setRotationBetween(quat, ml::CVec3(0.0f, -1.0f, 0.0f), axis);
    PSMTXQuat(e->mMtxB, quat);

    e->mVel[0].setZero();
}

// ---------------------------------------------------------------------------
// updateLodBatch2: the same chain lying along the X axis (elements 16-23).
// ---------------------------------------------------------------------------
void LOD::UnkClass_8046A530::updateLodBatch2(LODElement_8046A530* e, f32 rate) {
    ml::CVec3 dir;
    ml::CVec3 rnd;
    ml::CVec3 diff;
    ml::CVec3 velDiff;
    ml::CVec3 force;
    ml::CQuat quat;
    ml::CVec3 axis;

    f32 step = field_0x1210 * rate;
    f32 push = field_0x1208 * (0.002f * (rand() % 500));
    rnd.set(0.0f,
            field_0x1210 * (0.4f * (0.002f * (rand() % 500) - 0.5f)),
            field_0x1210 * (0.4f * (0.002f * (rand() % 500) - 0.5f)));
    nw4r::math::VEC3Add(e->mDir, e->mDir, rnd);
    e->mDir.normalizeSub();
    dir.y = e->mDir.y * push;
    dir.x = e->mDir.x * push;
    dir.z = e->mDir.z * push;

    // Springs of rest length 1 between neighbouring points, damped along the spring.
    for (int i = 0; i < 2; i++) {
        nw4r::math::VEC3Sub(diff, e->mPos[i], e->mPos[i + 1]);
        f32 len = PSVECMag(diff);
        f32 stretch = 0.4f * (len - 1.0f);
        nw4r::math::VEC3Sub(velDiff, e->mVel[i], e->mVel[i + 1]);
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
        nw4r::math::VEC3Add(e->mVel[i], e->mVel[i], force);
        nw4r::math::VEC3Sub(e->mVel[i + 1], e->mVel[i + 1], force);
    }

    // Pull the two moving points back to their rest positions.
    for (int i = 1; i < 3; i++) {
        diff.set(i - e->mPos[i].x, -e->mPos[i].y, -e->mPos[i].z);
        f32 len = PSVECMag(diff);
        if (len >= 0.0001f) {
            f32 pull = 0.13f * len;
            nw4r::math::VEC3Scale(force, diff, 1.0f / len);
            nw4r::math::VEC3Scale(force, force, pull * step);
            nw4r::math::VEC3Add(e->mVel[i], e->mVel[i], force);
        }
    }

    // Push the end point along the random direction, and the middle one by a random part of it.
    nw4r::math::VEC3Scale(force, dir, 0.033333335f * step);
    nw4r::math::VEC3Add(e->mVel[2], e->mVel[2], force);
    force.x *= sLodBatch2VelocityScales[0] * (rand() % 100 + 100);
    force.y *= sLodBatch2VelocityScales[0] * (rand() % 100 + 100);
    force.z *= sLodBatch2VelocityScales[0] * (rand() % 100 + 100);
    nw4r::math::VEC3Add(e->mVel[1], e->mVel[1], force);

    f32 damp = 1.0f - 0.02f * step;
    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(e->mVel[i], e->mVel[i], damp);
        clampComponents(e->mVel[i], 0.3f);
    }

    for (int i = 1; i < 3; i++) {
        nw4r::math::VEC3Scale(dir, e->mVel[i], step);
        nw4r::math::VEC3Add(e->mPos[i], e->mPos[i], dir);
    }

    // Orient both matrices along the lines from the fixed point.
    nw4r::math::VEC3Sub(axis, e->mPos[2], e->mPos[0]);
    axis.normalizeSub();
    setRotationBetween(quat, ml::CVec3::unitX, axis);
    PSMTXQuat(e->mMtxA, quat);

    nw4r::math::VEC3Sub(axis, e->mPos[1], e->mPos[0]);
    axis.normalizeSub();
    setRotationBetween(quat, ml::CVec3::unitX, axis);
    PSMTXQuat(e->mMtxB, quat);

    e->mVel[0].setZero();
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.sdata] 0x80663818-0x80663828 (16B): three 0.005f velocity constants +
// trailing pad word (non-const so MWCC places them in .sdata, not .sdata2).
// name-guess: .sdata 0x80663818, read only by updateLodBatch0 as its random
// velocity scale.
f32 sLodBatch0VelocityScale = 0.005f;
// name-guess: .sdata 0x8066381C, read only by updateLodBatch1 as its random
// velocity scale.
f32 sLodBatch1VelocityScale = 0.005f;
// name-guess: .sdata 0x80663820 (2 words), read only by updateLodBatch2 for
// its random velocity scale; the trailing word is the retail slot tail.
f32 sLodBatch2VelocityScales[2] = { 0.005f, 0.0f };

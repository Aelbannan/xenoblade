// Translation unit for kyoshin/cf/CtrlMoveBase
// This file implements the CtrlMoveBase class - base for move-control objects.
// Two virtual stubs are FULL_MATCH (100% instruction match, semantically equivalent).
//
// The base move controller works against a "move data" block (mpDataPtr): its
// object at +0x28 exposes the entity position through vtable slot 0xAC. The
// per-object runtime instance at +0x30 is lazily created through the game
// manager's sub-object at +0x2F2C.

// updateBattleManager has a single shared decl on kyoshin/cf/CBattleManager.hpp;
// CfGameManager.hpp carries no local copy.
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include <nw4r/math.h>

using cf::CtrlMoveBase;

// Position source: data->mPosObj is a CfObject (vtable slot 0xAC is
// CfObject_getPosVector). Real owning class is CfObject, not a TU-local
// pad with _vNNN dummies. Call the real virtual directly.
static inline ml::CVec3* getPos(CtrlMoveBase* move) {
    cf::CCtrlMoveData* data = move->mpDataPtr;
    return data->mPosObj->CfObject_getPosVector();
}

// Normalize a vector; a zero-length vector is replaced by ml::CVec3::zero.
// `zero` is the caller's pre-loaded copy of 0.0f used for the
// component checks; the length test re-reads the global.
static inline void normalizeOrZeroZ(ml::CVec3* v, f32 zero) {
    if (v->x == zero && v->y == zero && v->z == zero) {
        return;
    }
    if (v->x * v->x + v->y * v->y + v->z * v->z == 0.0f) {
        *v = ml::CVec3::zero;
    } else {
        PSVECNormalize(*v, *v);
    }
}

static inline void normalizeOrZero(ml::CVec3* v) {
    normalizeOrZeroZ(v, 0.0f);
}

// Move the horizontal velocity toward a target direction with the +0x3C
// lerp factor, then export it back to the direction vector (moveBaseLerp
// shape: y is left untouched).
static inline void lerpVel(CtrlMoveBase* move, ml::CVec3* dir) {
    move->mVelocity.x = move->mFloatParam2 * (dir->x - move->mVelocity.x) + move->mVelocity.x;
    move->mVelocity.z = move->mFloatParam2 * (dir->z - move->mVelocity.z) + move->mVelocity.z;
    dir->x = move->mVelocity.x;
    dir->y = move->mVelocity.y;
    dir->z = move->mVelocity.z;
}

// Constructor (the compiler stores the vptr at +0x48).
CtrlMoveBase::CtrlMoveBase(void* dataPtr) {
    // Interleaving matters: retail loads param1 before the mpSomePtr store
    // and param2 after it.
    f32 param2;
    f32 param1;
    param1 = 4.0f;
    mpSomePtr = 0;
    param2 = 0.1f;
    mpDataPtr = (cf::CCtrlMoveData*)dataPtr;
    mFlagsU16_1 = 0;
    mPosition = ml::CVec3::zero;
    mVelocity = ml::CVec3::zero;
    mFlagsU16_2 = 0;
    mByte1 = 0;
    mByte2 = 0;
    mFloatParam1 = param1;
    mFloatParam2 = param2;
}

// ============================================================================
// moveBaseUpdate - main per-frame move update (0x734 bytes)
// ============================================================================
int CtrlMoveBase::updateMove(ml::CVec3* out, const ml::CVec3* src, int flagA, int flagB) {
    // Declared up front so MWCC assigns the lazy-init locals the low
    // callee-saved slots (retail reuses them for src/flagB after init).
    UnkClass_80083298* gm;
    UnkClass_8047CD0C* p;

    this->mFlagsU16_1 &= ~0x2;

    // Lazy-create the per-object move instance through the manager's
    // +0x2F2C sub-object.
    if (this->mpSomePtr == 0) {
        gm = cf::CfGameManager::getGameSubManager();
        if (gm != 0) {
            p = (UnkClass_8047CD0C*)((char*)gm + 0x2f2c);
            if (p != 0) {
                if (p->mData == 0) {
                    // Manager not ready: steer straight toward src.
                    *out = *src - *getPos(this);
                    if (out->x != 0.0f || out->y != 0.0f || out->z != 0.0f) {
                        if (0.0f == out->x * out->x + out->y * out->y
                                + out->z * out->z) {
                            *out = ml::CVec3::zero;
                        } else {
                            PSVECNormalize(*out, *out);
                        }
                    }
                    this->mVelocity = *out;
                    return 1;
                }
                this->mpSomePtr = p->allocFreeNode();
                this->mVelocity = ml::CVec3::zero;
            }
        }
        if (this->mpSomePtr == 0) {
            *out = ml::CVec3::zero;
            return 0;
        }
    }

    int result = 0;
    // Redundant re-test is in the retail binary (kept verbatim).
    if (this->mpSomePtr != 0) {
        if (this->mFlagsU16_2 != 0) {
            this->mFlagsU16_2--;
            *out = this->mVelocity;
            return 1;
        }

        int r = this->mpSomePtr->runWalkerTick(out, getPos(this),
            0.0f, this->mFloatParam1, src);
        if (r == 0) {
            result = 1;
            if (flagA != 0) {
                this->mVelocity.x = this->mFloatParam2 * (out->x - this->mVelocity.x) + this->mVelocity.x;
                this->mVelocity.z = this->mFloatParam2 * (out->z - this->mVelocity.z) + this->mVelocity.z;
                if (flagB != 0) {
                    // Walk direction: export the lerped velocity, then run the
                    // ground/water probes ahead of the entity.
                    ml::CVec3 dir;
                    dir.x = this->mVelocity.x;
                    dir.y = this->mVelocity.y;
                    dir.z = this->mVelocity.z;
                    if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f) {
                        if (0.0f == dir.x * dir.x + dir.y * dir.y + dir.z * dir.z) {
                            dir = ml::CVec3::zero;
                        } else {
                            PSVECNormalize(dir, dir);
                        }
                    }
                    f32 gz = dir.z + getPos(this)->z;
                    f32 gy = 1.0f + getPos(this)->y;
                    f32 gx = dir.x + getPos(this)->x;
                    ml::CVec3 goal;
                    goal.y = gy;
                    goal.z = gz;
                    goal.x = gx;
                    if (ScnRes_VertRayForward_E398(&goal, 0x4a05, 0, 0, -2.0f, 0.0f) == 0) {
                        this->mFlagsU16_1 |= 0x2;
                        this->mVelocity = *out;
                        return 1;
                    }
                    ml::CVec3 probeHi;
                    ScnRes_CopyEntryMid(&probeHi, 0);
                    if (probeHi.y > ScnRes_slopeCos45) {
                        *out = dir;
                    } else {
                        ml::CVec3 probeLo;
                        ScnRes_CopyEntryHead(&probeLo, 0);
                        if (probeLo.y >= getPos(this)->y) {
                            *out = dir;
                        } else {
                            this->mFlagsU16_1 |= 0x2;
                            this->mVelocity = *out;
                            return 1;
                        }
                    }
                }
            } else {
                *out = this->mVelocity;
                if (out->x != 0.0f || out->y != 0.0f || out->z != 0.0f) {
                    if (0.0f == out->x * out->x + out->y * out->y + out->z * out->z) {
                        *out = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(*out, *out);
                    }
                }
            }
        } else if (r == 1) {
            // Pathing cached a result: replay it for 30 frames (+0x42).
            this->mVelocity = *out;
            this->mFlagsU16_2 = 30;
            result = 1;
        } else {
            // Fallback: steer straight toward the source point.
            *out = *src - *getPos(this);
            if (out->x != 0.0f || out->y != 0.0f || out->z != 0.0f) {
                if (0.0f == out->x * out->x + out->y * out->y + out->z * out->z) {
                    *out = ml::CVec3::zero;
                } else {
                    PSVECNormalize(*out, *out);
                }
            }
            if (flagA != 0) {
                // flagB is intentionally unused on this path (retail never
                // tests r7 once r > 1).
                this->mVelocity.x = this->mFloatParam2 * (out->x - this->mVelocity.x) + this->mVelocity.x;
                this->mVelocity.z = this->mFloatParam2 * (out->z - this->mVelocity.z) + this->mVelocity.z;
                *out = this->mVelocity;
                if (out->x != 0.0f || out->y != 0.0f || out->z != 0.0f) {
                    if (0.0f == out->x * out->x + out->y * out->y + out->z * out->z) {
                        *out = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(*out, *out);
                    }
                }
            } else {
                this->mVelocity = *out;
            }
        }
    } else {
        *out = ml::CVec3::zero;
    }
    return result;
}

// ============================================================================
// moveBaseSeekTo - move-toward-target with instance setup + fallback (0x2F0)
// ============================================================================
int CtrlMoveBase::seekTo(ml::CVec3* out, u8* outFlag, const ml::CVec3* src, int flag) {
    // Lazy-init +0x30, written as an explicit branch lattice so MWCC keeps
    // one shared "ok = 1" site and two separate "ok = 0" blocks (retail
    // layout). Both the lazy-init failure AND the failed pathing call route
    // through the same ok variable into one shared test.
    int ok;
    UnkClass_80083298* gm;
    UnkClass_8047CD0C* p;

    if (this->mpSomePtr != 0)
        goto okTrue;
    gm = cf::CfGameManager::getGameSubManager();
    if (gm == 0)
        goto okTrue;
    p = (UnkClass_8047CD0C*)((char*)gm + 0x2F2C);
    if (p == 0)
        goto okTrue;
    if (p->mData == 0) {
        ok = 0;
        goto haveOk;
    }
    {
        UnkClass_8047E064* inst = p->allocFreeNode();
        this->mpSomePtr = inst;
        if (inst != 0)
            goto okTrue;
    }
    ok = 0;
    goto haveOk;
okTrue:
    ok = 1;
haveOk:
    if (ok == 0)
        goto fail;
    {
        ml::CVec3* pos = getPos(this);
        if (this->mpSomePtr->updateWalker(pos, src,
                                                 0.0f,
                                                 0.0f, 1) == 0)
            goto fail;
    }
    *outFlag = 1;
    {
        ml::CVec3* pos = getPos(this);
        *out = *src - *pos;
    }
    out->y = 0.0f;
    if (out->x == 0.0f && out->z == 0.0f)
        goto degen;
    // Normalize-or-snap WITHOUT the all-components-zero pre-guard (retail
    // only tests the squared length here).
    if (out->x * out->x + out->y * out->y + out->z * out->z
            == 0.0f) {
        *out = ml::CVec3::zero;
    } else {
        PSVECNormalize(*out, *out);
    }
    if (flag == 0) {
        this->mVelocity = *out;
        goto ret1;
    }
    // Lerp the horizontal velocity toward the normalized direction; when the
    // lerped horizontal velocity is exactly zero, leave *out as-is.
    this->mVelocity.y = 0.0f;
    this->mVelocity.x = this->mFloatParam2 * (out->x - this->mVelocity.x) + this->mVelocity.x;
    this->mVelocity.z = this->mFloatParam2 * (out->z - this->mVelocity.z) + this->mVelocity.z;
    if (this->mVelocity.x == 0.0f
            && this->mVelocity.z == 0.0f)
        goto ret1;
    if (this->mVelocity.x * this->mVelocity.x + this->mVelocity.y * this->mVelocity.y
            + this->mVelocity.z * this->mVelocity.z
            == 0.0f) {
        this->mVelocity = ml::CVec3::zero;
    } else {
        PSVECNormalize(this->mVelocity, this->mVelocity);
    }
    *out = this->mVelocity;
    goto ret1;
degen:
    // Degenerate horizontal direction: face +Z.
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 1.0f;
    this->mVelocity = *out;
ret1:
    return 1;
fail:
    *outFlag = 0;
    return this->updateMove(out, src, flag, 0);
}

// ============================================================================
// aimMoveTarget - horizontal direction toward a source point (0x210)
// ============================================================================
void CtrlMoveBase::aimMove(ml::CVec3* dst, const ml::CVec3* src, int flag) {
    ml::CVec3* pos = this->mpDataPtr->mPosObj->CfObject_getPosVector();
    ml::CVec3 diff = *src - *pos;
    *dst = diff;
    normalizeOrZero(dst);
    if (flag != 0) {
        this->mVelocity.x = this->mFloatParam2 * (dst->x - this->mVelocity.x) + this->mVelocity.x;
        this->mVelocity.z = this->mFloatParam2 * (dst->z - this->mVelocity.z) + this->mVelocity.z;
        *dst = this->mVelocity;
        normalizeOrZero(dst);
    } else {
        this->mVelocity = *dst;
    }
}

// Destination for the lazy position sync.
// The wrapper spans offset 0x48, so MWCC cannot prove the copy stores are
// disjoint from the secondary-vtable slot and keeps the iface load below
// them (retail scheduling).
struct SyncBlob {
    ml::CVec3 head;
    u8 tail[0x48];
};

static inline ml::CVec3* getSyncDst(CtrlMoveBase* move) {
    return &((SyncBlob*)move)->head;
}

// Lazily sync velocity from the entity position (once, guarded by flag bit 0),
// then notify through the +0x48 interface.
// (volatile member keeps the dispatch load below the copy stores)
void CtrlMoveBase::syncPosition() {
    u16 flags = this->mFlagsU16_1;
    if ((flags & 1) == 0) {
        this->mFlagsU16_1 = flags | 1;
        this->field_0x00 = *getPos(this);
        this->initMove();
    }
}

// (lazy-init logic is duplicated inline in moveBaseScnCmd / moveBaseQuery)

namespace cf {
void CtrlMoveBase::initMove() {}
}

// Dispatch the pending +0x30 slot through the manager's +0x2F2C sub-object,
// then clear it.
void CtrlMoveBase::releaseWalkNode() {
    if (this->mpSomePtr != 0) {
        UnkClass_80083298* gm = cf::CfGameManager::getGameSubManager();
        if (gm && (u8*)gm + 0x2F2C) {
            ((UnkClass_8047CD0C*)((u8*)gm + 0x2F2C))->releaseNode(this->mpSomePtr);
        }
        this->mpSomePtr = 0;
    }
}

void CtrlMoveBase::clearMoveFlags() {
    this->mFlagsU16_1 &= 1;
}

// Cache facing angle (atan2 of x/z scaled) and the passed-in scalar into the
// move data block. mpDataPtr is re-read per store, matching the two retail
// loads at +0x34.
void CtrlMoveBase::setFacing(const ml::CVec3* vec, f32 speed) {
    this->mpDataPtr->field_0x0C =
        nw4r::math::Atan2FIdx(vec->x, vec->z) * 0.024543693f;
    this->mpDataPtr->field_0x14 = speed;
}

// Move toward src: direction = normalized(src - entityPos), then lerp the
// horizontal velocity toward it and re-export/re-normalize.
// The shared normalize-or-zero tail reloads the 0.0f literal at each site,
// keeping the FPR live ranges identical to the other move controllers.
// The velocity blend stays between the two normalization steps.
void CtrlMoveBase::chaseTarget(ml::CVec3* dst, const ml::CVec3* src) {
    ml::CVec3* pos = getPos(this);
    *dst = *src - *pos;
    normalizeOrZero(dst);
    this->mVelocity.x += this->mFloatParam2 * (dst->x - this->mVelocity.x);
    this->mVelocity.z += this->mFloatParam2 * (dst->z - this->mVelocity.z);
    *dst = this->mVelocity;
    normalizeOrZero(dst);
}

// Lerp the horizontal velocity toward dir, copy the velocity back into dir
// (struct copy -> retail's integer bit-move stores), then normalize.
// The shared normalize-or-zero tail reloads the 0.0f literal at each site
// rather than caching it in a register, and keeps the guard branch lattice
// identical to the other move controllers.
void CtrlMoveBase::lerpVelocity(ml::CVec3* dir) {
    this->mVelocity.x += this->mFloatParam2 * (dir->x - this->mVelocity.x);
    this->mVelocity.z += this->mFloatParam2 * (dir->z - this->mVelocity.z);
    *dir = this->mVelocity;
    // The helper preserves the retail branch lattice (bne/bne/beqlr) and
    // its zero-value live range across the component comparisons.
    normalizeOrZero(dir);
}

// Clear the walk node's transient state bits (keeps 0x7C).
void CtrlMoveBase::clearNodeFlags() {
    UnkClass_8047E064* node = mpSomePtr;
    if (node != 0) {
        node->mFlags &= 0xff83;
    }
}

void CtrlMoveBase::setNodeSpeed(float speed) {
    UnkClass_8047E064* node = mpSomePtr;
    if (node) {
        node->mSpeed = speed;
    }
}

// Move request with a short cache: for up to 30 frames after a successful
// pathing update, replay the cached direction from field_0x24 instead of
// querying the path instance again.
int CtrlMoveBase::requestCachedRoute(ml::CVec3* out, const CVoicePos* voicePos, f32 val) {
    // Lazy-init +0x30, written as an explicit branch lattice so MWCC keeps
    // one shared "ok = 1" site and two separate "ok = 0" sites (retail
    // layout); both hard failures and the failed pathing call share the
    // single "return 0" block.
    int ok;
    UnkClass_80083298* gm;
    UnkClass_8047CD0C* p;

    if (this->mpSomePtr != 0)
        goto okTrue;
    gm = cf::CfGameManager::getGameSubManager();
    if (gm == 0)
        goto okTrue;
    p = (UnkClass_8047CD0C*)((char*)gm + 0x2F2C);
    if (p == 0)
        goto okTrue;
    if (p->mData == 0) {
        ok = 0;
        goto haveOk;
    }
    {
        UnkClass_8047E064* inst = p->allocFreeNode();
        this->mpSomePtr = inst;
        if (inst != 0)
            goto okTrue;
    }
    ok = 0;
    goto haveOk;
okTrue:
    ok = 1;
haveOk:
    if (ok == 0)
        goto ret0;

    // Short cache: once flag bit 2 is set (path cached), replay field_0x24
    // for up to 30 frames (counter at +0x44 bounds the window).
    if ((this->mFlagsU16_1 & 0x4) != 0) {
        u8 count = this->mByte1;
        this->mByte1 = count + 1;
        if (count <= 0x1e) {
            *out = this->field_0x24;
            return 1;
        }
    }
    {
        ml::CVec3* pos = getPos(this);
        if (this->mpSomePtr->findWalkRoute(&this->field_0x24, pos, voicePos, val,
                                                 0.0f,
                                                 0.0f) == 0)
            goto ret0;
        *out = this->field_0x24;
        this->mFlagsU16_1 |= 0x4;
        this->mByte1 = 0;
        return 1;
    }
ret0:
    return 0;
}

// ============================================================================
// moveBaseSway - wobbly move update: timer re-roll + angle jitter (0x364)
// ============================================================================
int CtrlMoveBase::swayMove(ml::CVec3* out) {
    // Declared up front so MWCC assigns it the low stack slot (retail
    // layout: up@0x14, goal@0x20, tmp@0x2c).
    ml::CVec3 up;
    // u8 local + signed cast at the test: MWCC computes the decrement on the
    // raw byte (subi) and sign-extends only the compared value.
    u8 timer = this->mByte2;
    this->mByte2 = timer - 1;
    if ((s8)timer <= 0) {
        int r = ml::math::mtRand(0x20);
        this->mByte2 = (u8)(r + 0x10);
        if ((r & 1) != 0) {
            this->mFlagsU16_1 &= ~0x8;
        } else {
            this->mFlagsU16_1 |= 0x8;
        }
    }

    // Two-step product-then-add per branch blocks MWCC's fp-contract
    // fusion, keeping retail's separate fmuls + fadds/fsubs.
    f32 angle = 0.024543693f * nw4r::math::Atan2FIdx(this->mVelocity.x, this->mVelocity.z);
    f32 wobble;
    if ((this->mFlagsU16_1 & 0x8) != 0) {
        f32 off = 40.0f * ml::deg2rad;
        wobble = angle + off;
    } else {
        f32 off = 40.0f * ml::deg2rad;
        wobble = angle - off;
    }
    ml::CVec3 tmp;
    tmp.x = nw4r::math::SinFIdx(40.743664f * wobble);
    tmp.z = nw4r::math::CosFIdx(40.743664f * wobble);

    this->mVelocity.x = 0.1f * (tmp.x - this->mVelocity.x) + this->mVelocity.x;
    this->mVelocity.y = 0.0f;
    this->mVelocity.z = 0.1f * (tmp.z - this->mVelocity.z) + this->mVelocity.z;
    // Whole-struct copy: retail moves the three words with lwz/stw pairs.
    tmp = this->mVelocity;
    if (!(tmp.x == 0.0f && tmp.y == 0.0f && tmp.z == 0.0f)) {
        if (tmp.x * tmp.x + tmp.y * tmp.y + tmp.z * tmp.z == 0.0f) {
            tmp = ml::CVec3::zero;
        } else {
            PSVECNormalize(tmp, tmp);
        }
    } else {
        tmp.x = 0.0f;
        tmp.y = 0.0f;
        tmp.z = 1.0f;
    }

    ml::CVec3* pos = getPos(this);
    ml::CVec3 goal = *pos + tmp;

    // Lazy-init +0x30 as a goto lattice so `ok` is set only in terminal
    // blocks and consumed immediately (retail keeps it in r0, never in a
    // callee-saved register).
    int ok;
    UnkClass_80083298* gm;
    UnkClass_8047CD0C* p;

    if (this->mpSomePtr != 0)
        goto okTrue;
    gm = cf::CfGameManager::getGameSubManager();
    if (gm == 0)
        goto okTrue;
    p = (UnkClass_8047CD0C*)((char*)gm + 0x2f2c);
    if (p == 0)
        goto okTrue;
    if (p->mData == 0) {
        ok = 0;
        goto haveOk;
    }
    {
        UnkClass_8047E064* inst = p->allocFreeNode();
        this->mpSomePtr = inst;
        if (inst != 0)
            goto okTrue;
    }
    ok = 0;
    goto haveOk;
okTrue:
    ok = 1;
haveOk:
    int ok2;
    if (ok != 0) {
        ml::CVec3* pos2 = getPos(this);
        ok2 = (this->mpSomePtr->updateWalker(pos2,
                                                    &goal, 0.0f,
                                                    0.0f, 1) != 0);
    } else {
        ok2 = 0;
    }
    if (ok2 != 0) {
        *out = tmp;
        return 1;
    }

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    nw4r::math::VEC3Add((nw4r::math::VEC3*)&goal, (nw4r::math::VEC3*)&goal,
                        (nw4r::math::VEC3*)&up);
    if (ScnRes_VertRayForward_E398(&goal, 0x4a05, 0, 0, -4.0f, 0.7071f) != 0) {
        *out = tmp;
        return 1;
    }
    return 0;
}

// Path-follow request through the lazily created instance; passes both extra
// arguments straight through to the pathing helper.
int CtrlMoveBase::followRoute(const ml::CVec3* src, int flag) {
    // Lazy-init +0x30, written as an explicit branch lattice so MWCC keeps
    // one shared "ok = 1" site and two separate "ok = 0" blocks (retail
    // layout). Only the two hard failures clear ok.
    int ok;
    UnkClass_80083298* gm;
    UnkClass_8047CD0C* p;

    if (this->mpSomePtr != 0)
        goto okTrue;
    gm = cf::CfGameManager::getGameSubManager();
    if (gm == 0)
        goto okTrue;
    p = (UnkClass_8047CD0C*)((char*)gm + 0x2F2C);
    if (p == 0)
        goto okTrue;
    if (p->mData == 0) {
        ok = 0;
        goto haveOk;
    }
    {
        UnkClass_8047E064* inst = p->allocFreeNode();
        this->mpSomePtr = inst;
        if (inst != 0)
            goto okTrue;
    }
    ok = 0;
    goto haveOk;
okTrue:
    ok = 1;
haveOk:
    // Both failure paths share one "return 0" block (retail routes the
    // ok-failure branch AND the failed-call branch into the same li r3,0
    // block); success falls through li r3,1 straight to the epilogue.
    if (ok == 0)
        goto ret0;
    {
        ml::CVec3* pos = getPos(this);
        if (this->mpSomePtr->updateWalker(pos, src,
                                                  0.0f,
                                                  0.0f, flag) != 0)
            return 1;
    }
ret0:
    return 0;
}

int CtrlMoveBase::dispatchScnCmd() {
    // Lazy-init +0x30, written as an explicit branch lattice so MWCC keeps
    // one shared "ok = 1" site and two separate "ok = 0" blocks (retail
    // layout). Only the two hard failures clear ok.
    int ok;
    UnkClass_80083298* gm;
    UnkClass_8047CD0C* p;

    if (this->mpSomePtr != 0)
        goto okTrue;
    gm = cf::CfGameManager::getGameSubManager();
    if (gm == 0)
        goto okTrue;
    p = (UnkClass_8047CD0C*)((char*)gm + 0x2F2C);
    if (p == 0)
        goto okTrue;
    if (p->mData == 0) {
        ok = 0;
        goto haveOk;
    }
    {
        UnkClass_8047E064* inst = p->allocFreeNode();
        this->mpSomePtr = inst;
        if (inst != 0)
            goto okTrue;
    }
    ok = 0;
    goto haveOk;
okTrue:
    ok = 1;
haveOk:
    if (ok != 0) {
        ml::CVec3* pos = getPos(this);
        return this->mpSomePtr->dispatchScnCommand(pos,
                                                     0.0f, 0.0f);
    }
    return 0;
}

int CtrlMoveBase::queryWalkPair(ml::CVec3* out) {
    // Lazy-init +0x30, written as an explicit branch lattice so MWCC keeps
    // one shared "ok = 1" site and two separate "ok = 0" blocks (retail
    // layout). Only the two hard failures clear ok.
    int ok;
    UnkClass_80083298* gm;
    UnkClass_8047CD0C* p;
    UnkClass_8047E064* inst;

    if (this->mpSomePtr != 0)
        goto okTrue;
    gm = cf::CfGameManager::getGameSubManager();
    if (gm == 0)
        goto okTrue;
    p = (UnkClass_8047CD0C*)((char*)gm + 0x2F2C);
    if (p == 0)
        goto okTrue;
    if (p->mData == 0) {
        ok = 0;
        goto haveOk;
    }
    inst = p->allocFreeNode();
    this->mpSomePtr = inst;
    if (inst != 0)
        goto okTrue;
    ok = 0;
    goto haveOk;
okTrue:
    ok = 1;
haveOk:
    if (ok != 0) {
        return this->mpSomePtr->solveWalkPair(out,
                                                     0.0f, 0.0f);
    }
    return 0;
}

void cf::CtrlEneAiCall::Update(u32) {}

cf::CtrlEneAiCall sEneColiProbeBuffer;

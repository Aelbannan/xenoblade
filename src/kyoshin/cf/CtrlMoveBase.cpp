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
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/object/CfObjectMap.hpp"

using cf::CtrlMoveBase;

// Position source: data->mField28 is a CfObject (vtable slot 0xAC is
// CfObject_getPosVector). Real owning class is CfObject, not a TU-local
// pad with _vNNN dummies. Call the real virtual directly.
static inline ml::CVec3* getPos(CtrlMoveBase* move) {
    cf::CtrlBase* data = move->mpDataPtr;
    return data->mField28->CfObject_getPosVector();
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

// Lazily take a walk node from the game manager's +0x2F2C pool. Only an
// unready pool or an exhausted one fails; a missing manager leaves the
// slot empty and still reports success (retail behaviour).
inline bool CtrlMoveBase::ensureWalkNode() {
    if (this->mpSomePtr == NULL) {
        cf::CfObjectMap* gm = cf::CfGameManager::getGameSubManager();
        if (gm != NULL) {
            UnkClass_8047CD0C* pool = &gm->field_0x2F2C;
            if (pool != NULL) {
                if (pool->mData == NULL) {
                    return false;
                }
                UnkClass_8047E064* node = pool->allocFreeNode();
                this->mpSomePtr = node;
                if (node == NULL) {
                    return false;
                }
            }
        }
    }
    return true;
}

// Step the walk node toward goal; false when no node could be taken or the
// walker rejected the step.
inline bool CtrlMoveBase::walkToward(const ml::CVec3* goal, int mode) {
    if (ensureWalkNode() && this->mpSomePtr->updateWalker(getPos(this), goal, 0.0f, 0.0f, mode) != 0) {
        return true;
    }
    return false;
}

// Constructor (the compiler stores the vptr at +0x48).
CtrlMoveBase::CtrlMoveBase(CtrlBase* dataPtr) {
    // Interleaving matters: retail loads param1 before the mpSomePtr store
    // and param2 after it.
    f32 param2;
    f32 param1;
    param1 = 4.0f;
    mpSomePtr = 0;
    param2 = 0.1f;
    mpDataPtr = dataPtr;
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
int CtrlMoveBase::updateMove(ml::CVec3* out, const ml::CVec3* src, int lerp, int probeGround) {
    mFlagsU16_1 &= ~0x2;

    if (mpSomePtr == 0) {
        cf::CfObjectMap* map = cf::CfGameManager::getGameSubManager();
        if (map != 0) {
            UnkClass_8047CD0C* pool = &map->field_0x2F2C;
            if (pool != 0) {
                if (pool->mData == 0) {
                    // No walk data yet: head straight for the goal.
                    *out = *src - *getPos(this);
                    if (out->x || out->y || out->z) {
                        out->normalizeSub();
                    }
                    mVelocity = *out;
                    return 1;
                }
                mpSomePtr = pool->allocFreeNode();
                mVelocity.set(0.0f, 0.0f, 0.0f);
            }
        }
        if (mpSomePtr == 0) {
            out->set(0.0f, 0.0f, 0.0f);
            return 0;
        }
    }

    int result = 0;
    if (mpSomePtr != 0) {
        // Keep the last detour for a while.
        if (mFlagsU16_2 != 0) {
            mFlagsU16_2--;
            *out = mVelocity;
            return 1;
        }

        int state = mpSomePtr->runWalkerTick(out, getPos(this), 0.0f, mFloatParam1, src);
        if (state == 0) {
            result = 1;
            if (lerp != 0) {
                mVelocity.x += mFloatParam2 * (out->x - mVelocity.x);
                mVelocity.z += mFloatParam2 * (out->z - mVelocity.z);
                if (probeGround != 0) {
                    // Test the ground one step ahead of the walker.
                    ml::CVec3 dir(mVelocity);
                    if (dir.x || dir.y || dir.z) {
                        dir.normalizeSub();
                        ml::CVec3 goal(dir.x + mpDataPtr->mField28->getPosX(), 1.0f + mpDataPtr->mField28->getPosY(), dir.z + mpDataPtr->mField28->getPosZ());
                        if (ScnRes_VertRayForward_E398(&goal, -2.0f, 0.0f, 0x44a05, 0, 0) == 0) {
                            mFlagsU16_1 |= 0x2;
                            mVelocity = *out;
                            return 1;
                        }
                        ml::CVec3 normal;
                        ScnRes_CopyEntryMid(&normal, 0);
                        if (normal.y <= ScnRes_slopeCos45) {
                            ml::CVec3 ground;
                            ScnRes_CopyEntryHead(&ground, 0);
                            if (ground.y < mpDataPtr->mField28->getPosY()) {
                                mVelocity = *out;
                                mFlagsU16_1 |= 0x2;
                                return 1;
                            }
                        }
                    }
                    *out = dir;
                } else {
                    *out = mVelocity;
                    if (out->x || out->y || out->z) {
                        out->normalizeSub();
                    }
                }
            } else {
                mVelocity = *out;
            }
        } else if (state == 1) {
            mVelocity = *out;
            mFlagsU16_2 = 30;
            result = 1;
        } else {
            *out = *src - *getPos(this);
            if (out->x || out->y || out->z) {
                out->normalizeSub();
            }
            if (lerp != 0) {
                mVelocity.x += mFloatParam2 * (out->x - mVelocity.x);
                mVelocity.z += mFloatParam2 * (out->z - mVelocity.z);
                *out = mVelocity;
                if (out->x || out->y || out->z) {
                    out->normalizeSub();
                }
            } else {
                mVelocity = *out;
            }
        }
    } else {
        out->set(0.0f, 0.0f, 0.0f);
    }
    return result;
}

// ============================================================================
// moveBaseSeekTo - move-toward-target with instance setup + fallback (0x2F0)
// ============================================================================
int CtrlMoveBase::seekTo(ml::CVec3* out, u8* outFlag, const ml::CVec3* src, int flag) {
    if (walkToward(src, 1)) {
        *outFlag = 1;
        *out = *src - *getPos(this);
        out->y = 0.0f;
        if (out->x || out->z) {
            // Normalize-or-snap WITHOUT the all-components-zero pre-guard
            // (retail only tests the squared length here).
            if (out->x * out->x + out->y * out->y + out->z * out->z == 0.0f) {
                *out = ml::CVec3::zero;
            } else {
                PSVECNormalize(*out, *out);
            }
            if (flag != 0) {
                // Lerp the horizontal velocity toward the normalized
                // direction; when the lerped horizontal velocity is exactly
                // zero, leave *out as-is.
                this->mVelocity.y = 0.0f;
                this->mVelocity.x = this->mFloatParam2 * (out->x - this->mVelocity.x) + this->mVelocity.x;
                this->mVelocity.z = this->mFloatParam2 * (out->z - this->mVelocity.z) + this->mVelocity.z;
                if (this->mVelocity.x || this->mVelocity.z) {
                    if (this->mVelocity.x * this->mVelocity.x + this->mVelocity.y * this->mVelocity.y
                            + this->mVelocity.z * this->mVelocity.z == 0.0f) {
                        this->mVelocity = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(this->mVelocity, this->mVelocity);
                    }
                    *out = this->mVelocity;
                }
            } else {
                this->mVelocity = *out;
            }
        } else {
            // Degenerate horizontal direction: face +Z.
            out->x = 0.0f;
            out->y = 0.0f;
            out->z = 1.0f;
            this->mVelocity = *out;
        }
        return 1;
    }
    *outFlag = 0;
    return this->updateMove(out, src, flag, 0);
}

// ============================================================================
// aimMoveTarget - horizontal direction toward a source point (0x210)
// ============================================================================
void CtrlMoveBase::aimMove(ml::CVec3* dst, const ml::CVec3* src, int flag) {
    ml::CVec3* pos = this->mpDataPtr->mField28->CfObject_getPosVector();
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
        cf::CfObjectMap* gm = cf::CfGameManager::getGameSubManager();
        if (gm && &gm->field_0x2F2C) {
            gm->field_0x2F2C.releaseNode(this->mpSomePtr);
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
    this->mpDataPtr->mFieldC =
        nw4r::math::Atan2FIdx(vec->x, vec->z) * 0.024543693f;
    this->mpDataPtr->mField14 = speed;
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
int CtrlMoveBase::requestCachedRoute(ml::CVec3* out, const ml::CVec3* target, f32 val) {
    if (ensureWalkNode()) {
        // Short cache: once flag bit 2 is set (path cached), replay
        // field_0x24 for up to 30 frames (counter at +0x44 bounds the window).
        if ((this->mFlagsU16_1 & 0x4) != 0) {
            u8 count = this->mByte1;
            this->mByte1 = count + 1;
            if (count <= 0x1e) {
                *out = this->field_0x24;
                return 1;
            }
        }
        if (this->mpSomePtr->findWalkRoute(&this->field_0x24, getPos(this), target, val, 0.0f,
                                           0.0f) != 0) {
            *out = this->field_0x24;
            this->mFlagsU16_1 |= 0x4;
            this->mByte1 = 0;
            return 1;
        }
    }
    return 0;
}

// ============================================================================
// moveBaseSway - wobbly move update: timer re-roll + angle jitter (0x364)
// ============================================================================
int CtrlMoveBase::swayMove(ml::CVec3* out) {
    if ((s8)mByte2-- <= 0) {
        int r = ml::math::mtRand(0x20);
        mByte2 = r + 0x10;
        if (r & 1) {
            mFlagsU16_1 &= ~0x8;
        } else {
            mFlagsU16_1 |= 0x8;
        }
    }

    // Head 40 degrees to one side of the current course.
    f32 yaw = mVelocity.getYaw();
    if (mFlagsU16_1 & 0x8) {
        f32 turn = 40.0f * ml::deg2rad;
        yaw += turn;
    } else {
        f32 turn = 40.0f * ml::deg2rad;
        yaw -= turn;
    }
    ml::CVec3 dir;
    dir.x = ml::math::sin(yaw);
    dir.z = ml::math::cos(yaw);

    mVelocity.x += (dir.x - mVelocity.x) * 0.1f;
    mVelocity.z += (dir.z - mVelocity.z) * 0.1f;
    mVelocity.y = 0.0f;
    dir = mVelocity;
    if (dir.x || dir.y || dir.z) {
        dir.normalizeSub();
    } else {
        dir.set(0.0f, 0.0f, 1.0f);
    }

    ml::CVec3 goal = *getPos(this) + dir;
    if (walkToward(&goal, 1)) {
        *out = dir;
        return 1;
    }

    goal += ml::CVec3(0.0f, 1.0f, 0.0f);
    if (ScnRes_VertRayForward_E398(&goal, -4.0f, 0.7071f, 0x4a05, 0, 0) != 0) {
        *out = dir;
        return 1;
    }
    return 0;
}

// Path-follow request through the lazily created instance; passes both extra
// arguments straight through to the pathing helper.
int CtrlMoveBase::followRoute(const ml::CVec3* src, int flag) {
    if (ensureWalkNode()
            && this->mpSomePtr->updateWalker(getPos(this), src, 0.0f, 0.0f, flag) != 0) {
        return 1;
    }
    return 0;
}

int CtrlMoveBase::dispatchScnCmd() {
    if (ensureWalkNode()) {
        ml::CVec3* pos = getPos(this);
        return this->mpSomePtr->dispatchScnCommand(pos, 0.0f, 0.0f);
    }
    return 0;
}

int CtrlMoveBase::queryWalkPair(ml::CVec3* out) {
    if (ensureWalkNode()) {
        return this->mpSomePtr->solveWalkPair(out, 0.0f, 0.0f);
    }
    return 0;
}

void cf::CtrlEneAiCall::Update(u32) {}

cf::CtrlEneAiCall sEneColiProbeBuffer;

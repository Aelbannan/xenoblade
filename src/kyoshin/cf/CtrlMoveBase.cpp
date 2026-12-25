// cf::CtrlMoveBase: steers an object along the walk map. The walk node is taken from the
// map's pool when it is first needed.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/object/CfObjectMap.hpp"

using cf::CtrlMoveBase;

// Position of the object the controller moves.
static inline ml::CVec3* getPos(CtrlMoveBase* move) {
    cf::CtrlBase* data = move->mCtrl;
    return data->mMoveObj->getPosVector();
}

// Normalizes a vector; one too short to normalize becomes zero.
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

// Turns the course towards `dir` by mTurnRate and returns it in `dir`.
static inline void lerpVel(CtrlMoveBase* move, ml::CVec3* dir) {
    move->mVelocity.x = move->mTurnRate * (dir->x - move->mVelocity.x) + move->mVelocity.x;
    move->mVelocity.z = move->mTurnRate * (dir->z - move->mVelocity.z) + move->mVelocity.z;
    dir->x = move->mVelocity.x;
    dir->y = move->mVelocity.y;
    dir->z = move->mVelocity.z;
}

// Takes a walk node from the map's pool. Fails when the pool is not ready or empty.
inline bool CtrlMoveBase::ensureWalkNode() {
    if (this->mWalker == NULL) {
        cf::CfObjectMap* gm = cf::CfGameManager::getMap();
        if (gm != NULL) {
            CWalkerSet* pool = &gm->mNodePool;
            if (pool != NULL) {
                if (pool->mData == NULL) {
                    return false;
                }
                CWalkerNode* node = pool->allocFreeNode();
                this->mWalker = node;
                if (node == NULL) {
                    return false;
                }
            }
        }
    }
    return true;
}

// Steps the walk node towards `goal`; false when there is no node or no way.
inline bool CtrlMoveBase::walkToward(const ml::CVec3* goal, int mode) {
    if (ensureWalkNode() && this->mWalker->updateWalker(getPos(this), goal, 0.0f, 0.0f, mode) != 0) {
        return true;
    }
    return false;
}

CtrlMoveBase::CtrlMoveBase(CtrlBase* dataPtr) {
    // The order of the loads follows the order of these statements.
    f32 param2;
    f32 param1;
    param1 = 4.0f;
    mWalker = 0;
    param2 = 0.1f;
    mCtrl = dataPtr;
    mBaseFlags = 0;
    mPosition = ml::CVec3::zero;
    mVelocity = ml::CVec3::zero;
    mDetourFrames = 0;
    mRouteCacheFrames = 0;
    mSwayFrames = 0;
    mClearance = param1;
    mTurnRate = param2;
}

// Finds the direction to walk in to reach `src`. `lerp` turns towards it gradually,
// `probeGround` keeps the old course when the ground ends or is too steep ahead (bit 2).
// Returns nonzero when there is a way.
int CtrlMoveBase::updateMove(ml::CVec3* out, const ml::CVec3* src, int lerp, int probeGround) {
    mBaseFlags &= ~0x2;

    if (mWalker == 0) {
        cf::CfObjectMap* map = cf::CfGameManager::getMap();
        if (map != 0) {
            CWalkerSet* pool = &map->mNodePool;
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
                mWalker = pool->allocFreeNode();
                mVelocity.set(0.0f, 0.0f, 0.0f);
            }
        }
        if (mWalker == 0) {
            out->set(0.0f, 0.0f, 0.0f);
            return 0;
        }
    }

    int result = 0;
    if (mWalker != 0) {
        // Keep the last detour for a while.
        if (mDetourFrames != 0) {
            mDetourFrames--;
            *out = mVelocity;
            return 1;
        }

        int state = mWalker->runWalkerTick(out, getPos(this), 0.0f, mClearance, src);
        if (state == 0) {
            result = 1;
            if (lerp != 0) {
                mVelocity.x += mTurnRate * (out->x - mVelocity.x);
                mVelocity.z += mTurnRate * (out->z - mVelocity.z);
                if (probeGround != 0) {
                    // Test the ground one step ahead of the walker.
                    ml::CVec3 dir(mVelocity);
                    if (dir.x || dir.y || dir.z) {
                        dir.normalizeSub();
                        ml::CVec3 goal(dir.x + mCtrl->mMoveObj->getPosX(), 1.0f + mCtrl->mMoveObj->getPosY(), dir.z + mCtrl->mMoveObj->getPosZ());
                        if (ScnColi_QueryVertical(&goal, -2.0f, 0.0f, 0x44a05, 0, 0) == 0) {
                            mBaseFlags |= 0x2;
                            mVelocity = *out;
                            return 1;
                        }
                        ml::CVec3 normal;
                        ScnColi_CopyHitNormal(&normal, 0);
                        if (normal.y <= ScnColi_slopeCos45) {
                            ml::CVec3 ground;
                            ScnColi_CopyHitPos(&ground, 0);
                            if (ground.y < mCtrl->mMoveObj->getPosY()) {
                                mVelocity = *out;
                                mBaseFlags |= 0x2;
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
            mDetourFrames = 30;
            result = 1;
        } else {
            *out = *src - *getPos(this);
            if (out->x || out->y || out->z) {
                out->normalizeSub();
            }
            if (lerp != 0) {
                mVelocity.x += mTurnRate * (out->x - mVelocity.x);
                mVelocity.z += mTurnRate * (out->z - mVelocity.z);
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

// Direction to `src`: straight to it when the walk node can go there, else by updateMove.
// `outFlag` tells which.
int CtrlMoveBase::seekTo(ml::CVec3* out, u8* outFlag, const ml::CVec3* src, int flag) {
    if (walkToward(src, 1)) {
        *outFlag = 1;
        *out = *src - *getPos(this);
        out->y = 0.0f;
        if (out->x || out->z) {
            if (out->x * out->x + out->y * out->y + out->z * out->z == 0.0f) {
                *out = ml::CVec3::zero;
            } else {
                PSVECNormalize(*out, *out);
            }
            if (flag != 0) {
                // Without any course left, `out` stays as it is.
                this->mVelocity.y = 0.0f;
                this->mVelocity.x = this->mTurnRate * (out->x - this->mVelocity.x) + this->mVelocity.x;
                this->mVelocity.z = this->mTurnRate * (out->z - this->mVelocity.z) + this->mVelocity.z;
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
            // Already there: face +Z.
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

// Straight direction to `src`, without looking at the walk map.
void CtrlMoveBase::aimMove(ml::CVec3* dst, const ml::CVec3* src, int flag) {
    ml::CVec3* pos = this->mCtrl->mMoveObj->getPosVector();
    ml::CVec3 diff = *src - *pos;
    *dst = diff;
    normalizeOrZero(dst);
    if (flag != 0) {
        this->mVelocity.x = this->mTurnRate * (dst->x - this->mVelocity.x) + this->mVelocity.x;
        this->mVelocity.z = this->mTurnRate * (dst->z - this->mVelocity.z) + this->mVelocity.z;
        *dst = this->mVelocity;
        normalizeOrZero(dst);
    } else {
        this->mVelocity = *dst;
    }
}

// Remembers where the object starts, once, and lets the class set up its movement.
void CtrlMoveBase::syncPosition() {
    u16 flags = this->mBaseFlags;
    if ((flags & 1) == 0) {
        this->mBaseFlags = flags | 1;
        this->mHomePos = *getPos(this);
        this->initMove();
    }
}

namespace cf {
void CtrlMoveBase::initMove() {}
}

// Gives the walk node back to the map's pool.
void CtrlMoveBase::releaseWalkNode() {
    if (this->mWalker != 0) {
        cf::CfObjectMap* gm = cf::CfGameManager::getMap();
        if (gm && &gm->mNodePool) {
            gm->mNodePool.releaseNode(this->mWalker);
        }
        this->mWalker = 0;
    }
}

void CtrlMoveBase::clearMoveFlags() {
    this->mBaseFlags &= 1;
}

// Tells the controller to move along `vec` at the given share of the run speed.
void CtrlMoveBase::setFacing(const ml::CVec3* vec, f32 speed) {
    this->mCtrl->mMoveAngle =
        nw4r::math::Atan2FIdx(vec->x, vec->z) * 0.024543693f;
    this->mCtrl->mMoveRate = speed;
}

// Turns the course towards `src` and returns it.
void CtrlMoveBase::chaseTarget(ml::CVec3* dst, const ml::CVec3* src) {
    ml::CVec3* pos = getPos(this);
    *dst = *src - *pos;
    normalizeOrZero(dst);
    this->mVelocity.x += this->mTurnRate * (dst->x - this->mVelocity.x);
    this->mVelocity.z += this->mTurnRate * (dst->z - this->mVelocity.z);
    *dst = this->mVelocity;
    normalizeOrZero(dst);
}

// Turns the course towards `dir` and returns it in `dir`.
void CtrlMoveBase::lerpVelocity(ml::CVec3* dir) {
    this->mVelocity.x += this->mTurnRate * (dir->x - this->mVelocity.x);
    this->mVelocity.z += this->mTurnRate * (dir->z - this->mVelocity.z);
    *dir = this->mVelocity;
    normalizeOrZero(dir);
}

// Clears the walk node's state bits; bits 0-1 and 7 stay.
void CtrlMoveBase::clearNodeFlags() {
    CWalkerNode* node = mWalker;
    if (node != 0) {
        node->mFlags &= 0xff83;
    }
}

void CtrlMoveBase::setNodeSpeed(float speed) {
    CWalkerNode* node = mWalker;
    if (node) {
        node->mSpeed = speed;
    }
}

// Direction of the route to `target`. A route found is used again for up to 30 updates.
int CtrlMoveBase::requestCachedRoute(ml::CVec3* out, const ml::CVec3* target, f32 val) {
    if (ensureWalkNode()) {
        if ((this->mBaseFlags & 0x4) != 0) {
            u8 count = this->mRouteCacheFrames;
            this->mRouteCacheFrames = count + 1;
            if (count <= 0x1e) {
                *out = this->mRouteDir;
                return 1;
            }
        }
        if (this->mWalker->findWalkRoute(&this->mRouteDir, getPos(this), target, val, 0.0f,
                                           0.0f) != 0) {
            *out = this->mRouteDir;
            this->mBaseFlags |= 0x4;
            this->mRouteCacheFrames = 0;
            return 1;
        }
    }
    return 0;
}

// Sways: walks 40 degrees to one side for 16 to 47 updates, then to a random side again.
int CtrlMoveBase::swayMove(ml::CVec3* out) {
    if ((s8)mSwayFrames-- <= 0) {
        int r = ml::math::mtRand(0x20);
        mSwayFrames = r + 0x10;
        if (r & 1) {
            mBaseFlags &= ~0x8;
        } else {
            mBaseFlags |= 0x8;
        }
    }

    // Head 40 degrees to one side of the current course.
    f32 yaw = mVelocity.getYaw();
    if (mBaseFlags & 0x8) {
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
    if (ScnColi_QueryVertical(&goal, -4.0f, 0.7071f, 0x4a05, 0, 0) != 0) {
        *out = dir;
        return 1;
    }
    return 0;
}

// Whether the walk node can walk to `src` (see CWalkerNode::updateWalker for `flag`).
int CtrlMoveBase::followRoute(const ml::CVec3* src, int flag) {
    if (ensureWalkNode()
            && this->mWalker->updateWalker(getPos(this), src, 0.0f, 0.0f, flag) != 0) {
        return 1;
    }
    return 0;
}

int CtrlMoveBase::dispatchScnCmd() {
    if (ensureWalkNode()) {
        ml::CVec3* pos = getPos(this);
        return this->mWalker->dispatchScnCommand(pos, 0.0f, 0.0f);
    }
    return 0;
}

int CtrlMoveBase::queryWalkPair(ml::CVec3* out) {
    if (ensureWalkNode()) {
        return this->mWalker->solveWalkPair(out, 0.0f, 0.0f);
    }
    return 0;
}

void cf::CtrlEneAiCall::Update(u32) {}

cf::CtrlEneAiCall sEneColiProbeBuffer;

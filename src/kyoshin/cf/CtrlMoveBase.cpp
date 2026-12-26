// cf::CtrlMoveBase: steers an object along the walk map. The walker is taken from the
// map's pool when it is first needed.

#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "monolib/math/Random.hpp"
#include <nw4r/math.h>
#include "kyoshin/cf/object/CfObjectMap.hpp"

using cf::CtrlMoveBase;

// Position of the object the controller moves.
inline ml::CVec3* CtrlMoveBase::getPos() {
    cf::CtrlBase* data = mCtrl;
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

// Takes a walker from the map's pool. Fails when the pool is not ready or empty.
inline bool CtrlMoveBase::ensureWalker() {
    if (this->mWalker == nullptr) {
        cf::CfObjectMap* gm = cf::CfGameManager::getMap();
        if (gm != nullptr) {
            CWalkerSet* pool = &gm->mNodePool;
            if (pool != nullptr) {
                if (pool->mData == nullptr) {
                    return false;
                }
                CWalker* walker = pool->allocWalker();
                this->mWalker = walker;
                if (walker == nullptr) {
                    return false;
                }
            }
        }
    }
    return true;
}

// Whether the walker can get to `goal` (see CWalker::canReach); false without a walker.
inline bool CtrlMoveBase::canReach(const ml::CVec3* goal, int straight) {
    if (ensureWalker() && this->mWalker->canReach(getPos(), goal, 0.0f, 0.0f, straight)) {
        return true;
    }
    return false;
}

CtrlMoveBase::CtrlMoveBase(CtrlBase* dataPtr) {
    // The order of the loads follows the order of these statements.
    f32 turnRate;
    f32 maxDrop = 4.0f;
    mWalker = nullptr;
    turnRate = 0.1f;
    mCtrl = dataPtr;
    mBaseFlags = 0;
    mWalkGoal = ml::CVec3::zero;
    mCourse = ml::CVec3::zero;
    mDetourFrames = 0;
    mAwayPosFrames = 0;
    mSwayFrames = 0;
    mMaxDrop = maxDrop;
    mTurnRate = turnRate;
}

// Finds the direction to walk in to reach `goal`. `lerp` turns towards it gradually,
// `probeGround` keeps the old course when the ground ends or is too steep ahead (BASE_NO_GROUND).
// Returns nonzero when there is a way.
int CtrlMoveBase::updateMove(ml::CVec3* out, const ml::CVec3* goal, int lerp, int probeGround) {
    mBaseFlags &= ~BASE_NO_GROUND;

    if (mWalker == nullptr) {
        cf::CfObjectMap* map = cf::CfGameManager::getMap();
        if (map != nullptr) {
            CWalkerSet* pool = &map->mNodePool;
            if (pool != nullptr) {
                if (pool->mData == nullptr) {
                    // No walk data yet: head straight for the goal.
                    *out = *goal - *getPos();
                    if (out->x || out->y || out->z) {
                        out->normalizeSub();
                    }
                    mCourse = *out;
                    return 1;
                }
                mWalker = pool->allocWalker();
                mCourse.set(0.0f, 0.0f, 0.0f);
            }
        }
        if (mWalker == nullptr) {
            out->set(0.0f, 0.0f, 0.0f);
            return 0;
        }
    }

    int result = 0;
    if (mWalker != nullptr) {
        // Keep the course down from a step for a while.
        if (mDetourFrames != 0) {
            mDetourFrames--;
            *out = mCourse;
            return 1;
        }

        int state = mWalker->updateRoute(out, getPos(), 0.0f, mMaxDrop, goal);
        if (state == 0) {
            result = 1;
            if (lerp != 0) {
                mCourse.x += mTurnRate * (out->x - mCourse.x);
                mCourse.z += mTurnRate * (out->z - mCourse.z);
                if (probeGround != 0) {
                    // Test the ground one step ahead of the walker.
                    ml::CVec3 dir(mCourse);
                    if (dir.x || dir.y || dir.z) {
                        dir.normalizeSub();
                        ml::CVec3 ahead(dir.x + mCtrl->mMoveObj->getPosX(), 1.0f + mCtrl->mMoveObj->getPosY(),
                            dir.z + mCtrl->mMoveObj->getPosZ());
                        if (ScnColi_QueryVertical(&ahead, -2.0f, 0.0f, SCN_COLI_SKIP_PC | SCN_COLI_WATER, 0, 0) == 0) {
                            mBaseFlags |= BASE_NO_GROUND;
                            mCourse = *out;
                            return 1;
                        }
                        ml::CVec3 normal;
                        ScnColi_CopyHitNormal(&normal, 0);
                        if (normal.y <= ScnColi_slopeCos45) {
                            ml::CVec3 ground;
                            ScnColi_CopyHitPos(&ground, 0);
                            if (ground.y < mCtrl->mMoveObj->getPosY()) {
                                mCourse = *out;
                                mBaseFlags |= BASE_NO_GROUND;
                                return 1;
                            }
                        }
                    }
                    *out = dir;
                } else {
                    *out = mCourse;
                    if (out->x || out->y || out->z) {
                        out->normalizeSub();
                    }
                }
            } else {
                mCourse = *out;
            }
        } else if (state == 1) {
            mCourse = *out;
            mDetourFrames = 30;
            result = 1;
        } else {
            *out = *goal - *getPos();
            if (out->x || out->y || out->z) {
                out->normalizeSub();
            }
            if (lerp != 0) {
                mCourse.x += mTurnRate * (out->x - mCourse.x);
                mCourse.z += mTurnRate * (out->z - mCourse.z);
                *out = mCourse;
                if (out->x || out->y || out->z) {
                    out->normalizeSub();
                }
            } else {
                mCourse = *out;
            }
        }
    } else {
        out->set(0.0f, 0.0f, 0.0f);
    }
    return result;
}

// Direction to `goal`: straight to it when the walker can go there, else by updateMove.
// `outStraight` tells which.
int CtrlMoveBase::seekTo(ml::CVec3* out, u8* outStraight, const ml::CVec3* goal, int lerp) {
    if (canReach(goal, 1)) {
        *outStraight = 1;
        *out = *goal - *getPos();
        out->y = 0.0f;
        if (out->x || out->z) {
            if (out->x * out->x + out->y * out->y + out->z * out->z == 0.0f) {
                *out = ml::CVec3::zero;
            } else {
                PSVECNormalize(*out, *out);
            }
            if (lerp != 0) {
                // Without any course left, `out` stays as it is.
                this->mCourse.y = 0.0f;
                this->mCourse.x = this->mTurnRate * (out->x - this->mCourse.x) + this->mCourse.x;
                this->mCourse.z = this->mTurnRate * (out->z - this->mCourse.z) + this->mCourse.z;
                if (this->mCourse.x || this->mCourse.z) {
                    if (this->mCourse.x * this->mCourse.x + this->mCourse.y * this->mCourse.y
                            + this->mCourse.z * this->mCourse.z == 0.0f) {
                        this->mCourse = ml::CVec3::zero;
                    } else {
                        PSVECNormalize(this->mCourse, this->mCourse);
                    }
                    *out = this->mCourse;
                }
            } else {
                this->mCourse = *out;
            }
        } else {
            // Already there: face +Z.
            out->set(0.0f, 0.0f, 1.0f);
            this->mCourse = *out;
        }
        return 1;
    }
    *outStraight = 0;
    return this->updateMove(out, goal, lerp, 0);
}

// Straight direction to `goal`, without looking at the walk map.
void CtrlMoveBase::aimMove(ml::CVec3* dst, const ml::CVec3* goal, int lerp) {
    ml::CVec3* pos = this->mCtrl->mMoveObj->getPosVector();
    ml::CVec3 diff = *goal - *pos;
    *dst = diff;
    normalizeOrZero(dst);
    if (lerp != 0) {
        this->mCourse.x = this->mTurnRate * (dst->x - this->mCourse.x) + this->mCourse.x;
        this->mCourse.z = this->mTurnRate * (dst->z - this->mCourse.z) + this->mCourse.z;
        *dst = this->mCourse;
        normalizeOrZero(dst);
    } else {
        this->mCourse = *dst;
    }
}

// Remembers where the object starts, once, and lets the class set up its movement.
void CtrlMoveBase::syncPosition() {
    u16 flags = this->mBaseFlags;
    if ((flags & BASE_HOME_SET) == 0) {
        this->mBaseFlags = flags | BASE_HOME_SET;
        this->mHomePos = *getPos();
        this->initMove();
    }
}

namespace cf {
void CtrlMoveBase::initMove() {}
}

// Gives the walker back to the map's pool.
void CtrlMoveBase::releaseWalker() {
    if (this->mWalker != nullptr) {
        cf::CfObjectMap* gm = cf::CfGameManager::getMap();
        if (gm && &gm->mNodePool) {
            gm->mNodePool.releaseWalker(this->mWalker);
        }
        this->mWalker = nullptr;
    }
}

void CtrlMoveBase::clearMoveFlags() {
    this->mBaseFlags &= BASE_HOME_SET;
}

// Tells the controller to move along `dir` at the given share of the run speed.
void CtrlMoveBase::moveAlong(const ml::CVec3* dir, f32 rate) {
    this->mCtrl->mMoveAngle = nw4r::math::Atan2Rad(dir->x, dir->z);
    this->mCtrl->mMoveRate = rate;
}

// Turns the course towards `goal` and returns it.
void CtrlMoveBase::turnCourseTo(ml::CVec3* dst, const ml::CVec3* goal) {
    ml::CVec3* pos = getPos();
    *dst = *goal - *pos;
    normalizeOrZero(dst);
    this->mCourse.x += this->mTurnRate * (dst->x - this->mCourse.x);
    this->mCourse.z += this->mTurnRate * (dst->z - this->mCourse.z);
    *dst = this->mCourse;
    normalizeOrZero(dst);
}

// Turns the course towards `dir` and returns it in `dir`.
void CtrlMoveBase::turnCourse(ml::CVec3* dir) {
    this->mCourse.x += this->mTurnRate * (dir->x - this->mCourse.x);
    this->mCourse.z += this->mTurnRate * (dir->z - this->mCourse.z);
    *dir = this->mCourse;
    normalizeOrZero(dir);
}

// Has the walker forget its route.
void CtrlMoveBase::clearWalkerRoute() {
    if (mWalker != nullptr) {
        mWalker->mFlags &= ~CWalker::FLAG_ROUTE_STATE;
    }
}

void CtrlMoveBase::setHeightMargin(float margin) {
    if (mWalker) {
        mWalker->mHeightMargin = margin;
    }
}

// A place that is `distance` away from `target`, on our side of it if possible. The place found is given again for up
// to 31 updates.
int CtrlMoveBase::findPlaceAwayFrom(ml::CVec3* out, const ml::CVec3* target, f32 distance) {
    if (ensureWalker()) {
        if ((this->mBaseFlags & BASE_AWAY_POS_SET) != 0) {
            u8 count = this->mAwayPosFrames;
            this->mAwayPosFrames = count + 1;
            if (count <= 0x1e) {
                *out = this->mAwayPos;
                return 1;
            }
        }
        if (this->mWalker->findPosAwayFrom(&this->mAwayPos, getPos(), target, distance, 0.0f,
                                           0.0f)) {
            *out = this->mAwayPos;
            this->mBaseFlags |= BASE_AWAY_POS_SET;
            this->mAwayPosFrames = 0;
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
            mBaseFlags &= ~BASE_SWAY_LEFT;
        } else {
            mBaseFlags |= BASE_SWAY_LEFT;
        }
    }

    // Head 40 degrees to one side of the current course.
    f32 yaw = mCourse.getYaw();
    if (mBaseFlags & BASE_SWAY_LEFT) {
        f32 turn = 40.0f * ml::deg2rad;
        yaw += turn;
    } else {
        f32 turn = 40.0f * ml::deg2rad;
        yaw -= turn;
    }
    ml::CVec3 dir;
    dir.x = ml::math::sin(yaw);
    dir.z = ml::math::cos(yaw);

    mCourse.x += (dir.x - mCourse.x) * 0.1f;
    mCourse.z += (dir.z - mCourse.z) * 0.1f;
    mCourse.y = 0.0f;
    dir = mCourse;
    if (dir.x || dir.y || dir.z) {
        dir.normalizeSub();
    } else {
        dir.set(0.0f, 0.0f, 1.0f);
    }

    ml::CVec3 ahead = *getPos() + dir;
    if (canReach(&ahead, 1)) {
        *out = dir;
        return 1;
    }

    ahead += ml::CVec3(0.0f, 1.0f, 0.0f);
    if (ScnColi_QueryVertical(&ahead, -4.0f, 0.7071f, SCN_COLI_SKIP_PC, 0, 0) != 0) {
        *out = dir;
        return 1;
    }
    return 0;
}

// Whether the walker can get to `goal`: on a straight line (`straight`), or on any way.
bool CtrlMoveBase::canWalkTo(const ml::CVec3* goal, int straight) {
    if (ensureWalker()
            && this->mWalker->canReach(getPos(), goal, 0.0f, 0.0f, straight)) {
        return true;
    }
    return false;
}

// Whether the walk graph has a node under the object. name-guess
bool CtrlMoveBase::isOnWalkGraph() {
    if (ensureWalker()) {
        ml::CVec3* pos = getPos();
        return this->mWalker->findNodeAt(pos, 0.0f, 0.0f);
    }
    return false;
}

// Whether the walk graph has a node under `pos`; the walker keeps it as its goal.
int CtrlMoveBase::findGoalNode(ml::CVec3* pos) {
    if (ensureWalker()) {
        return this->mWalker->findGoalNode(pos, 0.0f, 0.0f);
    }
    return 0;
}

void cf::CtrlEneAiCall::Update(u32) {}

cf::CtrlEneAiCall sEneColiProbeBuffer;

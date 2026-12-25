#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "monolib/scn/ScnColi.hpp"
#include "monolib/coli/ColiShape.hpp"
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/math/math_triangular.h>
#include <revolution/mtx/vec.h>
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScnColiHandle.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// Radii of the ground probes. They are writable data.
static f32 sStepContactRadius = 1.08f;  // name-guess: step-contact radius (probeClimbOnBelow)
static f32 sRefineHitNormScale = 0.92f; // name-guess: normal-refine scale (probeClimbOnAbove)
static f32 sWallPairRadius = 1.08f;     // name-guess: wall-pair landing radius (probeClimbWall)

cf::CActParamAnimGame::CActParamAnimGame(CfObjectMove* link) {
    initAnimState();
    mObj = link;
}

cf::CActParamAnimGame::CActParamAnimGame() {
    initAnimState();
}

cf::CActParamAnimGame::~CActParamAnimGame() {}

void cf::CActParamAnimGame::initAnimState() {
    CActParamAnim::initAnimState();
    this->mObj = nullptr;
    this->mParentObj = nullptr;
    this->mWaterDepth = 0.0f;
    this->mSwimHeight = 1.0f;
    this->mSwimDepth = 1.0f;
    this->mSwimDepthOverride = -1.0f;
    this->mClimbDir = 0;
    this->mSwimHeightOverride = -1.0f;
    this->mFallDamage = 0;
    this->mOffGroundFrames = 0;
    this->mOffGroundFramesMax = 2;
    this->mLandFrames = 0;
}

// Switches the movement off for actors that something else places: no gravity, no turning, no ground.
void cf::CActParamAnimGame::setStateFlags() {
    mFlags.set(ANIM_NO_TURN | ANIM_NO_GRAVITY | ANIM_PLACED_BY_OWNER);
    mMoveFlags.set(MOVE_NO_TRI_TREE);
}

// Per-frame ground update: probes straight down to follow the ground, scans the
// hits of a downward ray for the floor (lowerIdx) and for a step or wall top
// (upperIdx), then applies the surface attributes of the chosen hit (slide,
// death, water, push) to the actor.
void cf::CActParamAnimGame::trackGroundAt() {
    this->mFloorY = -10000.0f;
    this->mFlags.reset(ANIM_SLIPPERY);
    this->mFloorAttr = 0;
    this->mFloorMove = ml::CVec3::zero;

    if (this->mMoveFlags.test(MOVE_SKIP_GROUND_PROBE)) {
        this->mMoveFlags.clear(MOVE_SKIP_GROUND_PROBE);
    } else if (this->mData.mMain.mFlags.test(ACT_FLAG_AIR)) {
        // Ground contact already tracked: probe straight down, then commit.
        ml::CVec3 start = this->mPos + ml::CVec3(0.0f, 2.0f, 0.0f);
        if (ScnColi_GetGroundMotion(&start, &this->mFloorMove, nullptr, 0, 0, -8.0f, 0.0f)) {
            if (ScnColi_GetHitNormal(0)->y < 0.0f) {
                this->mMoveFlags.set(MOVE_FLOOR_FACES_DOWN);
            } else {
                setFallStartY(getFallStartY() + this->mFloorMove.y);
                moveTo(this->mPos + this->mFloorMove);
                if (this->mModel) static_cast<CScnItemModelNw4r*>(this->mModel)->moveDynamics(this->mFloorMove);
            }
        }
        if (!this->mFlags.test(ANIM_NO_FALL_DAMAGE)) {
            if (this->mFallStartY - this->mPos.y >= 5000.0f) {
                this->mMoveFlags.set(MOVE_FATAL);
            }
        }
    } else {
        // Standing still, the actor also turns with the ground it stands on.
        ml::CVec3 start = this->mPos + ml::CVec3(0.0f, 2.0f, 0.0f);
        f32 turn = 0.0f;
        if (this->mInputMove.x == 0.0f && this->mInputMove.z == 0.0f) {
            if (ScnColi_GetGroundMotion(&start, &this->mFloorMove, &turn, 0, 0, -8.0f, 0.0f)) {
                if (ScnColi_GetHitNormal(0)->y < 0.0f) {
                    this->mMoveFlags.set(MOVE_FLOOR_FACES_DOWN);
                } else {
                    setFallStartY(getFallStartY() + this->mFloorMove.y);
                    moveTo(this->mPos + this->mFloorMove);
                    if (turn) snapRotY(turn + this->mRotY);
                    if (this->mModel) static_cast<CScnItemModelNw4r*>(this->mModel)->moveDynamics(this->mFloorMove);
                }
            }
        } else {
            if (ScnColi_GetGroundMotion(&start, &this->mFloorMove, nullptr, 0, 0, -8.0f, 0.0f)) {
                if (ScnColi_GetHitNormal(0)->y < 0.0f) {
                    this->mMoveFlags.set(MOVE_FLOOR_FACES_DOWN);
                } else {
                    setFallStartY(getFallStartY() + this->mFloorMove.y);
                    moveTo(this->mPos + this->mFloorMove);
                    if (this->mModel) static_cast<CScnItemModelNw4r*>(this->mModel)->moveDynamics(this->mFloorMove);
                }
            }
        }
        this->mMoveFlags.clear(0x200000);
    }

    f32 damping = 0.8f;
    int needDefault = 1;
    this->mFloorPos = this->mPos + ml::CVec3(0.0f, -30.0f, 0.0f);
    if (probeVertical(this->mPos + ml::CVec3(0.0f, 13.0f, 0.0f), 0xa04, 0, 1, -30.0f, 0.0f)) {
        int count = ScnColi_GetHitCount();
        int lowerIdx = -1;
        int upperIdx = -1;
        int selIdx = -1;
        int refIdx = -1;
        int secIdx = -1;
        f32 footY = 0.3f + this->mPos.y;
        f32 stepTopY = 0.01f + this->mPos.y;
        f32 floorY = footY - 1000.0f;
        f32 ceilY = 10000.0f + footY;
        f32 stepFloorY = footY - 2.0f;
        f32 anyFloorY = floorY;
        for (int i = 0; i < count; i++) {
            ml::CVec3 hit;
            ScnColi_CopyHitPos(&hit, i);
            if (ScnColi_HitHasFlag(0x40000, i)) {
                if (hit.y >= stepTopY) {
                    if (ceilY > hit.y) {
                        ceilY = hit.y;
                        upperIdx = i;
                    }
                } else if (2.0f + this->mPos.y > hit.y) {
                    if (stepFloorY < hit.y) {
                        stepFloorY = hit.y;
                        refIdx = i;
                    }
                    if (anyFloorY < hit.y) {
                        anyFloorY = hit.y;
                        secIdx = i;
                    }
                }
            } else {
                if (ScnColi_GetHitNormal(i)->y > 0.0f) {
                    if (footY <= hit.y) continue;
                } else {
                    if (stepTopY <= hit.y) continue;
                }
                if (floorY < hit.y) {
                    floorY = hit.y;
                    lowerIdx = i;
                }
                if (anyFloorY < hit.y) {
                    anyFloorY = hit.y;
                    secIdx = -1;
                }
            }
        }
        if (lowerIdx != -1) {
            selIdx = lowerIdx;
            if (this->mVelocity.y <= 0.0f) {
                if (ml::math::abs(this->mPos.y - floorY) <= 0.01f) {
                    if (!this->mMoveFlags.test(MOVE_NO_DRIFT)) {
                        ml::CVec3 scroll;
                        if (ScnColi_GetHitScroll(&scroll.x, lowerIdx)) {
                            scroll *= CDeviceVI::getTargetFramerate();
                            this->mDrift = scroll;
                            needDefault = 0;
                        }
                    }
                }
            }
            this->mFloorY = floorY;
        }
        int pushed = 0;
        if (upperIdx != -1) {
            this->mWaterY = ceilY;
            if (lowerIdx != -1) this->mWaterDepth = ceilY - floorY;
            selIdx = upperIdx;
            if (!this->mMoveFlags.test(MOVE_NO_DRIFT)) {
                ml::CVec3 scroll;
                if (ScnColi_GetHitScroll(&scroll.x, upperIdx)) {
                    scroll *= CDeviceVI::getTargetFramerate();
                    this->mDrift = scroll;
                    needDefault = 0;
                }
            }
            if (isInDeepWater()) {
                // Too high to step on: slide along the lowest wall-like hit at chest height.
                int wallIdx = -1;
                f32 bandLow = 1.0f + this->mPos.y;
                f32 bandHigh = 1.3f + bandLow;
                for (int i = 0; i < count; i++) {
                    if (ScnColi_GetHitNormal(i)->y < 0.0f && ScnColi_GetHitNormal(i)->y >= -0.95f) {
                        f32 y = ScnColi_GetHitPos(i)->y;
                        if (bandLow < y && bandHigh > y) {
                            bandHigh = y;
                            wallIdx = i;
                        }
                    }
                }
                if (wallIdx != -1) {
                    ml::CVec3 normal;
                    ScnColi_CopyHitNormal(&normal, wallIdx);
                    if (normal.x * this->mInputMove.x + normal.z * this->mInputMove.z <= 0.0f) {
                        ml::CVec3 push(normal.x, 0.0f, normal.z);
                        push.normalizeSub();
                        ml::CVec3 along;
                        push.cross(along, ml::CVec3(0.0f, 1.0f, 0.0f));
                        along.normalizeSub();
                        f32 dot = along.x * this->mInputMove.x + along.z * this->mInputMove.z;
                        this->mInputMove = ml::CVec3(along.x * dot, 0.0f, along.z * dot);
                        this->mDrift = push;
                        pushed = 1;
                        needDefault = 0;
                    }
                }
            }
        }
        if (selIdx != -1) {
            this->mFloorPos = *ScnColi_GetHitPos(selIdx);
            this->mFloorNormal = *ScnColi_GetHitNormal(selIdx);
            if (this->mModel->mPolyShadow != nullptr) {
                this->mModel->mPolyShadow->setGroundPos(&ml::CVec3(this->mFloorPos));
            }
            if (this->mMoveFlags.test(MOVE_FLOOR_FACES_DOWN) && pushed == 0) {
                if (this->mFloorNormal.x * this->mInputMove.x + this->mFloorNormal.z * this->mInputMove.z <= 0.0f) {
                    ml::CVec3 push(this->mFloorNormal.x, 0.0f, this->mFloorNormal.z);
                    ml::CVec3 along;
                    push.cross(along, ml::CVec3(0.0f, 1.0f, 0.0f));
                    along.normalizeSub();
                    f32 dot = along.x * this->mInputMove.x + along.z * this->mInputMove.z;
                    this->mInputMove = ml::CVec3(along.x * dot, 0.0f, along.z * dot);
                }
            }
            u32 value = 0;
            if (lowerIdx != -1 && ScnColi_HitHasFlag(0x10000, lowerIdx)) {
                ScnColi_GetHitAttribute(&value, 0x10000, lowerIdx, 0);
            } else if (upperIdx != -1 && ScnColi_HitHasFlag(0x10000, upperIdx)) {
                ScnColi_GetHitAttribute(&value, 0x10000, upperIdx, 0);
            }
            this->mFloorAttr = value;
            if (ScnColi_IsHitOnVolume(selIdx)) {
                this->mMoveFlags.set(MOVE_ON_VOLUME);
            }
            if (ScnColi_HitHasFlag(0x4000, selIdx)) {
                if (ml::math::abs(this->mPos.y - floorY) <= 2.0f) {
                    this->mMoveFlags.set(MOVE_FATAL);
                }
            }
            if (refIdx != -1 && upperIdx == -1) {
                if (stepFloorY < floorY) refIdx = selIdx;
            } else {
                refIdx = selIdx;
            }
            if (ScnColi_HitHasFlag(0x20000, refIdx)) {
                if (this->mPos.y - ScnColi_GetHitPos(refIdx)->y <= 1.0f) {
                    this->mMoveFlags.set(MOVE_DAMAGE_FLOOR);
                    ScnColi_GetHitAttribute(&value, 0x20000, refIdx, 1);
                    this->mDamageFloorAttr = value;
                }
            }
            if (ScnColi_HitHasFlag(0x8000, selIdx)) {
                this->mMoveFlags.set(MOVE_FLAGGED_FLOOR);
            } else {
                this->mMoveFlags.clear(MOVE_FLAGGED_FLOOR);
            }
            if (ScnColi_HitHasFlag(0x400, selIdx) && this->mFlags.test(ANIM_ON_GROUND) &&
                !this->mData.mMain.mFlags.test(ACT_FLAG_AIR)) {
                // Slippery ground: carry the speed over and drift down the slope.
                ml::CVec3 normal;
                ScnColi_CopyHitNormal(&normal, selIdx);
                ml::CVec3 slide = this->mDrift;
                f32 frameScale = framesToSeconds(this->mFrameStep);
                ml::CVec3 move = this->mVelocity * frameScale;
                move += this->mInputMove;
                if (move.x || move.z) {
                    if (frameScale) frameScale = 1.0f / frameScale;
                    if (!this->mFlags.test(ANIM_WAS_SLIPPERY)) {
                        slide.add(slide, move * (0.5f * frameScale));
                    } else {
                        slide.add(slide, move * (0.04f * frameScale));
                    }
                    if (slide.x * slide.x + slide.z * slide.z >= 4225.0f) {
                        f32 inv = 1.0f / nw4r::math::FSqrt(slide.x * slide.x + slide.z * slide.z);
                        slide.x *= 48.0f * inv;
                        slide.z *= 48.0f * inv;
                    }
                    if (normal.y <= 0.98f) {
                        f32 inv = 1.0f / nw4r::math::FSqrt(move.x * move.x + move.z * move.z);
                        f32 moveX = move.x * inv;
                        f32 moveZ = move.z * inv;
                        f32 invN = 1.0f / nw4r::math::FSqrt(normal.x * normal.x + normal.z * normal.z);
                        f32 dot = moveX * (normal.x * invN) + moveZ * (normal.z * invN);
                        if (dot < 0.0f) dot *= -0.5f;
                        dot *= 1.5f;
                        nw4r::math::VEC3Add(slide, slide, ml::CVec3(normal.x * dot, 0.0f, normal.z * dot));
                    }
                    damping = 0.99f;
                } else {
                    damping = 0.98f;
                    if (normal.y <= damping) {
                        nw4r::math::VEC3Add(slide, slide, ml::CVec3(1.5f * normal.x, 0.0f, 1.5f * normal.z));
                    }
                }
                this->mDrift = slide;
                this->mFlags.set(ANIM_SLIPPERY | ANIM_WAS_SLIPPERY);
            } else {
                this->mFlags.reset(ANIM_WAS_SLIPPERY);
            }
            if (secIdx != -1) {
                this->mMoveFlags.set(0x8000000);
            }
        }
    } else {
        this->mFlags.reset(ANIM_WAS_SLIPPERY);
    }
    if (this->mClimbFlags.test(CLIMB_PLAYER) && this->mData.mMain.mFlags.test(ACT_FLAG_AIR)) {
        ml::CVec3 diff = this->mPos - this->mPrevPos;
        if (diff.lenSq() <= 64.0f) {
            if (isSegmentBlocked(this->mPos, this->mPrevPos, 0, 0x4000)) {
                this->mMoveFlags.set(MOVE_FATAL);
            }
        }
    }
    if (needDefault != 0) {
        this->mDrift = this->mDrift * damping;
    }
}

// Move of a frame in deep water: buoyancy towards the swimming height, friction, then the step.
void cf::CActParamAnimGame::updateSwim() {
    this->beginMove();
    this->mMoveScale = 0.75f;
    this->mAirMoveScale = 0.09375f;
    if (!this->mFlags.test(ANIM_PLACED_BY_OWNER)) {
        ml::CVec3 pos;
        pos.x = this->mPos.x;
        pos.y = this->mPos.y;
        pos.z = this->mPos.z;
        // First frame in the water.
        this->mMoveFlags.set(MOVE_ENTERED_WATER, !this->mPrevMoveFlags.test(MOVE_IN_WATER));
        // Fall-timer overshoot penalty: past the cap the penalty saturates.
        f32 drop = this->mWaterY - (this->mSwimHeight + this->mPos.y);
        if (drop > 0.0f) {
            f32 scale = 15.0f;
            if (drop < 0.4f) {
                scale = 2.5f * drop * scale;
            }
            this->addVelocityY(scale);
        }
        this->addVelocityY(-this->mGravity);
        this->scaleVelocityY(0.9f);
        this->applyFriction();
        // Advance velocity and move vec over the frame time; the accumulated
        // drift is (vel*dt + face dir) + move*dt.
        f32 speed = this->mFrameStep;
        f32 dt = speed * CDeviceVI::getSecPerFrame();
        ml::CVec3 delta = this->mVelocity * dt + this->mInputMove + this->mDrift * dt;
        if (this->mModel != nullptr) {
            nw4r::math::VEC3Add(delta, delta, this->mModel->mDeltaTrans);
        }
        // Ground clamp: pull y toward the ground height once past the bound.
        {
            f32 t = this->mWaterY - (delta.y + pos.y) - 5.0f;
            if (t > 0.0f) {
                pos.y += t;
            }
        }
        {
            if (this->mWaterY - (delta.y + pos.y) - 2.0f > 0.0f) {
                this->mMoveScale = 0.0f;
                this->mMoveFlags.set(MOVE_SUBMERGED);
            }
        }
        f32 distSq = delta.x * delta.x + delta.z * delta.z;
        f32 len = 0.0f;
        len = nw4r::math::FSqrt(distSq);
        this->mMoveLength = len;
        if (getScnHandle()->hasTriTree() != 0) {
            // Paused: only the landing is looked after.
            int ret = this->moveOnGround(&pos, &delta);
            if (!(this->mVelocity.y <= 0.0f) || ret == 0) {
                this->setOnGround(0);
            }
        } else {
            this->setOnGround(1);
            this->clearVelocityY();
            pos.x += delta.x;
            pos.z += delta.z;
        }
        setAnimSubPos(pos);
    }
    if (!this->mFlags.test(ANIM_NO_TURN)) {
        this->steerAnimHead();
    }
    this->endMove();
    this->mFlags.reset(ANIM_NO_FALL_DAMAGE);
}

void cf::CActParamAnimGame::updateClimb() {
    this->mMoveFlags.clear(MOVE_FALLING | MOVE_LANDED);
    this->mClimbFlags.clear(CLIMB_MOVING | CLIMB_ENTERING);
    this->mClimbDir = 0;
    this->mMoveScale = 1.0f;
    this->mAirMoveScale = 1.0f;
    this->mDrift = ml::CVec3::zero;
    setAnimVelocity(&ml::CVec3::zero);
    this->beginMove();

    if (!this->mFlags.test(ANIM_PLACED_BY_OWNER) && this->mModel != nullptr) {
        bool moved = true;
        this->mClimbFlags.set(CLIMB_ON_WALL);
        ml::CVec3 pos;
        pos.x = this->mPos.x;
        pos.y = this->mPos.y;
        pos.z = this->mPos.z;
        if (this->mClimbFlags.test(CLIMB_ON)) {
            // Climbing onto or off the wall.
            this->mClimbFlags.set(CLIMB_ENTERING);
            if (this->mClimbFlags.test(CLIMB_DONE)) {
                if (this->mClimbFlags.test(CLIMB_ON_BELOW)) pos.y += 0.5f;
                if (this->mClimbFlags.test(CLIMB_ON_ABOVE)) {
                    pos.y -= 2.0f;
                    pos.x = this->mClimbPos.x - 2.0f * nw4r::math::SinRad(this->mRotY);
                    pos.z = this->mClimbPos.z - 2.0f * nw4r::math::CosRad(this->mRotY);
                }
                this->mClimbFlags.clear(CLIMB_DONE | CLIMB_ON_BELOW | CLIMB_ON_ABOVE);
            } else {
                if (this->getAttachedAnimTime() +
                        this->getAttachedAnimSpeed() * (CDeviceVI::isTvFormatPal() ? 1.2f : 1.0f) >=
                    this->getAttachedAnimLength() - getFrameStep()) {
                    this->mClimbFlags.set(CLIMB_DONE);
                }
                moved = false;
                pos.x += 0.1f * (this->mClimbPos.x - pos.x);
                pos.z += 0.1f * (this->mClimbPos.z - pos.z);
                ml::CVec3 start;
                ml::CVec3 facing;
                facing.x = nw4r::math::SinRad(this->mRotY);
                facing.z = nw4r::math::CosRad(this->mRotY);
                facing.y = 0.0f;
                if (this->mClimbFlags.test(CLIMB_ON_BELOW)) {
                    start = this->mPos + ml::CVec3(0.0f, 1.0f, 0.0f);
                } else {
                    start = this->mPos + ml::CVec3(0.0f, -1.5f, 0.0f);
                }
                if (isSegmentBlocked(start, start + facing * 3.0f, this->mCollisionMask) != 0 &&
                    ScnColi_HitHasFlag(0x2000, 0) != 0) {
                    ml::CVec3 normal;
                    ScnColi_CopyHitNormal(&normal, 0);
                    if (normal.y <= ScnColi_slopeCos45) {
                        snapRotY(nw4r::math::Atan2Rad(-normal.x, -normal.z));
                    }
                }
                if (this->mObj != nullptr) this->mObj->mColi.setPos(&pos);
            }
            setAnimSubPos(pos);
        } else if (this->mClimbFlags.test(CLIMB_OFF)) {
            ml::CVec3 start = this->mPos + ml::CVec3(0.0f, 1.0f, 0.0f);
            ml::CVec3 facing;
            facing.x = nw4r::math::SinRad(this->mRotY);
            facing.z = nw4r::math::CosRad(this->mRotY);
            facing.y = 0.0f;
            if (isSegmentBlocked(start, start + facing * 2.0f, this->mCollisionMask) != 0 &&
                ScnColi_HitHasFlag(0x2000, 0) != 0) {
                ml::CVec3 normal;
                ScnColi_CopyHitNormal(&normal, 0);
                if (normal.y <= ScnColi_slopeCos45) {
                    snapRotY(nw4r::math::Atan2Rad(-normal.x, -normal.z));
                }
            }
            if (this->mClimbFlags.test(CLIMB_OFF_BOTTOM)) {
                pos.y += 0.1f * (this->mClimbPos.y - pos.y);
                setAnimSubPos(pos);
            }
            moved = false;
        } else if (this->mClimbFlags.test(CLIMB_APPROACHING)) {
            f32 dx = this->mClimbPos.x - pos.x;
            f32 dz = this->mClimbPos.z - pos.z;
            if (dx * dx + dz * dz < 0.0001f) {
                this->mClimbFlags.clear(CLIMB_APPROACHING);
            } else {
                pos.x += 0.3f * dx;
                pos.z += 0.3f * dz;
                setAnimSubPos(pos);
                moved = false;
            }
        }
        if (this->mClimbFlags.test(CLIMB_WAIT_RELEASE)) {
            if (this->mInput->isMoveAngleAbsolute() == 0 && this->isSpeedBelow() == 0) {
                static f32 yawUpper = 60.0f * ml::deg2rad;
                static f32 yawLower = -60.0f * ml::deg2rad;
                f32 yaw = this->mInput->getMoveAngle();
                if (!(yaw <= yawUpper && yaw > yawLower)) {
                    this->mClimbFlags.clear(CLIMB_WAIT_RELEASE);
                }
            } else {
                this->mClimbFlags.clear(CLIMB_WAIT_RELEASE);
            }
        }
        if (moved) {
            f32 speed = 0.0f;
            ml::CVec3 move(0.0f, 0.0f, 0.0f);
            if (!this->mClimbFlags.test(CLIMB_WAIT_RELEASE)) {
                f32 tilt = this->mInput->mMoveRate;
                if (tilt * this->mMaxSpeed >= getAnimMinSpeed()) {
                    speed = this->mInput->mMoveRate * getMoveSpeedScale();
                }
                f32 dist = speed * (1000.0f * this->getAnimWalkKmh() / 3600.0f) * framesToSeconds(this->mFrameStep);
                if (this->mClimbFlags.test(CLIMB_PLAYER)) {
                    // Camera-relative: up and down with the stick, sideways along the wall.
                    f32 angle = this->mInput->getMoveAngle();
                    f32 side = ml::math::abs(dist * nw4r::math::SinRad(angle));
                    move.y = dist * nw4r::math::CosRad(angle);
                    ml::CVec3 facing(nw4r::math::SinRad(this->mRotY), 0.0f, nw4r::math::CosRad(this->mRotY));
                    ml::CVec3 heading(nw4r::math::SinRad(this->mHeading), 0.0f, nw4r::math::CosRad(this->mHeading));
                    ml::CVec3 along;
                    facing.cross(along, ml::CVec3(0.0f, 1.0f, 0.0f));
                    along.normalizeSub();
                    if (ml::CVec3::dot(along, heading) <= 0.0f) side = -side;
                    move.x = along.x * side;
                    move.z = along.z * side;
                } else {
                    move.x = dist * nw4r::math::SinRad(this->mHeading);
                    move.z = dist * nw4r::math::CosRad(this->mHeading);
                    ml::CVec3 facing(nw4r::math::SinRad(this->mRotY), 0.0f, nw4r::math::CosRad(this->mRotY));
                    ml::CVec3 heading(nw4r::math::SinRad(this->mHeading), 0.0f, nw4r::math::CosRad(this->mHeading));
                    f32 dot = ml::CVec3::dot(facing, heading);
                    f32 scale = 1.0f - ml::math::abs(dot);
                    move.y = dist * dot;
                    move.x *= scale;
                    move.z *= scale;
                }
            }
            ml::CVec3 target;
            target.x = this->mPos.x;
            target.y = this->mPos.y;
            target.z = this->mPos.z;
            ml::CVec3 ahead;
            ahead.x = nw4r::math::SinRad(this->mRotY);
            ahead.z = nw4r::math::CosRad(this->mRotY);
            ahead.y = 0.0f;
            bool lost = true;
            bool hit;
            if (move.x || move.y || move.z) {
                ml::CVec3 from = target + move - ahead;
                hit = isSegmentBlocked(from, from + ahead * 3.0f, 0, 0x2000) != 0;
                if (!hit) {
                    hit = isSegmentBlocked(target, target + ahead * 2.0f, 0, 0x2000) != 0;
                }
            } else {
                hit = isSegmentBlocked(target, target + ahead * 2.0f, 0, 0x2000) != 0;
            }
            if (!hit) {
                nw4r::math::VEC3Add(target, target, ml::CVec3(0.01f, 0.01f, 0.01f));
                hit = isSegmentBlocked(target, target + ahead * 2.0f, 0, 0x2000) != 0;
            }
            if (hit) {
                ml::CVec3 normal;
                ScnColi_CopyHitNormal(&normal, 0);
                if (normal.y <= ScnColi_slopeCos45) {
                    // Turn a part of the way towards the wall.
                    f32 nx = -normal.x;
                    f32 nz = -normal.z;
                    f32 len = nw4r::math::FSqrt(nx * nx + nz * nz);
                    if (len > 0.001f) {
                        nx *= 1.0f / len;
                        nz *= 1.0f / len;
                        nx = 0.3f * (nx - ahead.x) + ahead.x;
                        nz = 0.3f * (nz - ahead.z) + ahead.z;
                        len = nw4r::math::FSqrt(nx * nx + nz * nz);
                        if (len) {
                            nx *= 1.0f / len;
                            nz *= 1.0f / len;
                        } else {
                            nx = -normal.x;
                            nz = -normal.z;
                        }
                    }
                    f32 yaw = nw4r::math::Atan2Rad(nx, nz);
                    snapRotY(yaw);
                    ahead.x = nw4r::math::SinRad(yaw);
                    ahead.z = nw4r::math::CosRad(yaw);
                    if (move.x || move.y || move.z) {
                        f32 side = -(move.x * nw4r::math::CosRad(yaw)) + move.z * nw4r::math::SinRad(yaw);
                        f32 moveYaw = nw4r::math::Atan2Rad(side, move.y);
                        static f32 quarterPi = ml::pi / 4.0f;
                        if (quarterPi >= moveYaw && moveYaw >= -quarterPi) {
                            this->mClimbDir = 1;
                        } else if (ml::pi - quarterPi <= moveYaw || moveYaw <= -(ml::pi - quarterPi)) {
                            this->mClimbDir = 2;
                        } else if (quarterPi < moveYaw && moveYaw < 3.0f * quarterPi) {
                            this->mClimbDir = 4;
                        } else if (-quarterPi > moveYaw && moveYaw > 3.0f * -quarterPi) {
                            this->mClimbDir = 3;
                        }
                    }
                    ml::CVec3 contact;
                    ScnColi_CopyHitPos(&contact, 0);
                    f32 dx = pos.x - contact.x;
                    f32 dz = pos.z - contact.z;
                    if (dx * dx + dz * dz < 0.0064f) {
                        pos.x = contact.x - 0.08f * nx;
                        pos.z = contact.z - 0.08f * nz;
                    }
                    if (this->mData.mMain.mFlags.test(ACT_FLAG_MAY_MOVE)) {
                        move *= 0.2f;
                        if (this->mObj != nullptr) {
                            ml::CVec3 resolved;
                            this->mObj->mColi.resolveAt(&resolved, contact + move);
                            move += resolved;
                        }
                        target = pos;
                        target.y += 0.1f;
                        if (move.x || move.y || move.z) {
                            if (move.x || move.z) {
                                ml::CVec3 step(move.x, 0.0f, move.z);
                                f32 mag = PSVECMag(step);
                                f32 inv = 1.0f / mag;
                                step *= inv * (0.4f + mag);
                                if (isSegmentBlocked(target, target + step, this->mCollisionMask) != 0) {
                                    ScnColi_CopyHitPos(&step, 0);
                                    move.x = step.x - target.x;
                                    move.z = step.z - target.z;
                                }
                            }
                            ScnColi_MoveOnGround(&target, &move, this->mCollisionMask, 0, this->mFlags.test(ANIM_FINE_STEPS), 0,
                                                       0.3f, 1.0f, 0.0f, ScnColi_slopeCos45, 0.0f);
                        }
                        target.y += 0.9f;
                        if (ScnColi_QueryVertical(&target, 1.4f, 0.0f, this->mCollisionMask, 0, 0) != 0) {
                            target.y -= 1.4f - (ScnColi_GetHitPos(0)->y - target.y);
                        }
                        // Still a wall ahead at the new place: stay on it.
                        hit = isSegmentBlocked(target - ahead, target + ahead * 2.0f, 0, 0x2000) != 0;
                        if (!hit) {
                            nw4r::math::VEC3Add(target, target, ml::CVec3(0.01f, 0.01f, 0.01f));
                            hit = isSegmentBlocked(target - ahead, target + ahead * 2.0f, 0, 0x2000) != 0;
                        }
                        if (hit && normal.y <= ScnColi_slopeCos45) {
                            ml::CVec3 wall;
                            ScnColi_CopyHitPos(&wall, 0);
                            pos.x = wall.x - 0.08f * nx;
                            pos.z = wall.z - 0.08f * nz;
                            pos.y = wall.y - 1.0f;
                            lost = false;
                        }
                    }
                    setAnimSubPos(pos);
                }
            }
            if (lost) {
                // No wall to hold on to: let go, a little away from it.
                this->mMoveFlags.set(MOVE_FALLING);
                this->mClimbFlags.clear(CLIMB_ON_WALL);
                startAnimSlot(6, 0, -1, 0);
                snapRotY(this->mRotY);
                setAnimVelocity(&ml::CVec3(0.0f, 0.0f, 0.0f));
                ahead.x = 0.2f * nw4r::math::SinRad(this->mRotY);
                ahead.z = 0.2f * nw4r::math::CosRad(this->mRotY);
                ahead.y = 0.0f;
                moveTo(pos - ahead);
            }
        }
    }
    this->mFloorY = this->mFallStartY = this->mPos.y;
    this->endMove();
}

void cf::CActParamAnimGame::stepAnimFrame() {
    // Keep the flags of the last frame and clear those that are found anew.
    this->mPrevMoveFlags = this->getMoveFlags();
    this->mWaterDepth = 0.0f;
    this->mWaterY = 0.0f;
    this->mMoveFlags &= ~MOVE_ALL_OF_FRAME;
    this->mClimbFlags.clear(CLIMB_ACTIVE);

    // Water depths of the action data, then those of the actor.
    f32 timerA = this->mData.getSwimHeight();
    if (timerA >= 0.0f) this->mSwimHeight = timerA;
    if (this->mSwimHeightOverride >= 0.0f) this->mSwimHeight = this->mSwimHeightOverride;
    f32 timerB = this->mData.getSwimDepth();
    if (timerB >= 0.0f) this->mSwimDepth = timerB;
    if (this->mSwimDepthOverride >= 0.0f) this->mSwimDepth = this->mSwimDepthOverride;

    if (getScnHandle()->hasTriTree() != 0 && !this->mMoveFlags.test(MOVE_NO_TRI_TREE)) {
        trackGroundAt();
    }

    if (this->mMoveState == 2) {
        // In-battle mode: mark ready and run the full movement/step logic.
        this->mClimbFlags.set(CLIMB_ACTIVE);
        this->mFlags.reset(ANIM_FALLEN_OFF);
        updateClimb();
    } else {
        if (isInDeepWater() && !this->mFlags.test(ANIM_HOVER)) {
            // Air timer exceeded the fall timer: switch to falling state.
            this->mMoveFlags.set(MOVE_IN_WATER);
            this->mFlags.reset(ANIM_FALLEN_OFF);
            updateSwim();
        } else {
            if (this->mClimbFlags.test(CLIMB_OFF)) {
                this->mClimbFlags.clear(CLIMB_OFF_TOP | CLIMB_OFF_BOTTOM | CLIMB_WAIT_RELEASE | CLIMB_ON_WALL);
                setAnimSubPos(this->mClimbPos);
            } else if (this->mClimbFlags.test(CLIMB_ON_WALL)) {
                // Climbing ended on the wall: step back from it.
                ml::CVec3 p;
                p.x = this->mPos.x;
                p.y = this->mPos.y;
                p.z = this->mPos.z;
                this->mClimbFlags.clear(CLIMB_ON_WALL);
                p.x -= 0.3f * nw4r::math::SinRad(this->mRotY);
                p.z -= 0.3f * nw4r::math::CosRad(this->mRotY);
                setAnimSubPos(p);
            }
            if (this->mWaterDepth > 0.0f) {
                // Airborne: pick the ground-following scale pair from the
                // height delta below the actor.
                f32 drop = this->mWaterY - this->mPos.y;
                if (this->mMoveFlags.test(MOVE_DAMAGE_FLOOR)) {
                    this->mMoveScale = 0.5f;
                    this->mAirMoveScale = 0.125f;
                } else if (drop < 0.1f) {
                    this->mMoveScale = 1.0f;
                    this->mAirMoveScale = 1.0f;
                } else if (drop < 0.7f) {
                    this->mMoveScale = 1.0f;
                    this->mAirMoveScale = 0.1875f;
                } else {
                    this->mMoveScale = 0.7f;
                    this->mAirMoveScale = 0.175f;
                }
            } else {
                this->mMoveScale = 1.0f;
                this->mAirMoveScale = 1.0f;
            }
            CActParamAnim::stepAnimFrame();
        }
    }

    // Small shadow on ordinary ground.
    CScnItemModel* obj = this->mModel;
    if (obj != nullptr) {
        IScnPolyShadow* sub = obj->mPolyShadow;
        s32 ac = this->mFloorAttr;
        if (sub != nullptr) {
            int fadeIn = 0;
            if (ac < 5 && this->mWaterDepth < 0.1f && !this->mMoveFlags.test(0x8000000)) {
                fadeIn = 1;
            }
            sub->setFadeIn(fadeIn);
        }
    }

    // Falling into the water clears the topple and faint gauges.
    if (this->mMoveFlags.test(MOVE_IN_WATER) && !this->mPrevMoveFlags.test(MOVE_IN_WATER)) {
        cf::CfObjectActor* actor = getObjectActor(this->mObj);
        if (actor != nullptr) {
            actor->clearFaintGauge();
            actor->clearDownGauge();
        }
    }
}

// The controller asks for the battle stance; not while a party member

// The controller asks for the battle stance; not while a party member swims.
bool cf::CActParamAnimGame::startIfBattleStart(u32 type) {
    CActInput* owner = this->mInput;
    if (owner == nullptr) return false;
    if (!(this->mCollisionMask == 0x44a05 && isInDeepWater()) &&
        (owner->mInputFlags & CActInput::INPUT_BATTLE_START) != 0) {
        startAnimDual(type);
        return true;
    }
    return false;
}

// The water is too deep to stand in.
bool cf::CActParamAnimGame::startIfDeepWater(u32 type) {
    bool cond = this->mWaterDepth > this->mSwimDepth;
    if (cond) {
        startAnimDual(type);
        return true;
    }
    return false;
}

// The water is shallow enough to stand in.
bool cf::CActParamAnimGame::startIfShallowWater(u32 type) {
    bool cond = !(this->mWaterDepth > this->mSwimDepth);
    if (cond) {
        startAnimDual(type);
        return true;
    }
    return false;
}

int cf::CActParamAnimGame::startFallAnim(u32 action) {
    if (mMoveFlags.test(MOVE_IN_WATER)) {
        return 0;
    }
    return CActParamAnim::startFallAnim(action);
}

// The actor just landed after a fall of 10 or more.
bool cf::CActParamAnimGame::startIfHardLanded(u32 type) {
    if (this->isHardLanded()) {
        this->mMoveFlags.clear(MOVE_LANDED);
        startAnimDual(type);
        return true;
    }
    return false;
}

// Starts to climb from below (0) or from above (1). From above, climbing up stays off until the stick is released.
bool cf::CActParamAnimGame::startClimbOn(u32 type, u32 state) {
    if (state == 0) {
        if (probeClimbOnBelow()) {
            mClimbFlags = (mClimbFlags | CLIMB_ON_BELOW) & 0xFEFF; // without CLIMB_APPROACHING
            startAnimDual(type);
            return true;
        }
    } else if (state == 1) {
        if (probeClimbOnAbove()) {
            mClimbFlags = (mClimbFlags | CLIMB_ON_ABOVE) & 0xFEFF; // without CLIMB_APPROACHING
            if (this->mInput->isMoveAngleAbsolute() == 0 && isSpeedBelow() == 0) {
                mClimbFlags.set(CLIMB_WAIT_RELEASE);
            }
            startAnimDual(type);
            return true;
        }
    }
    return false;
}

// Starts a climbing step: up (0), down (1) or sideways (2, 3).
bool cf::CActParamAnimGame::startClimbMove(u32 type, u32 state) {
    if (mClimbFlags.test(CLIMB_MOVING | CLIMB_ENTERING | CLIMB_APPROACHING)) return false;
    if (this->isSpeedAbove() != 0 || isSpeedInRange() != 0) {
        if (state == 0) {
            if (mClimbDir == 1 && isClimbUpAllowed()) {
                mClimbFlags.set(CLIMB_MOVING);
                startAnimDual(type);
                return true;
            }
        } else if (state == 1) {
            if (mClimbDir == 2) {
                mClimbFlags.set(CLIMB_MOVING);
                startAnimDual(type);
                return true;
            }
        } else if (state == 2) {
            if (mClimbDir == 4) {
                mClimbFlags.set(CLIMB_MOVING);
                startAnimDual(type);
                return true;
            }
        } else if (state == 3) {
            if (mClimbDir == 3) {
                mClimbFlags.set(CLIMB_MOVING);
                startAnimDual(type);
                return true;
            }
        }
    }
    return false;
}

// Leaves the wall at its top (0) or bottom (1).
bool cf::CActParamAnimGame::startClimbOff(u32 type, u32 state) {
    if (state == 1) {
        if (probeClimbOffBottom()) {
            u16 flags = this->mClimbFlags;
            flags |= CLIMB_OFF_BOTTOM;
            flags &= ~CLIMB_APPROACHING;
            this->mClimbFlags = flags;
            startAnimDual(type);
            return true;
        }
    } else if (state == 0) {
        if (probeClimbOffTop()) {
            u16 flags = this->mClimbFlags;
            flags |= CLIMB_OFF_TOP;
            flags &= ~CLIMB_APPROACHING;
            this->mClimbFlags = flags;
            startAnimDual(type);
            return true;
        }
    }
    return false;
}

// Grabs a climbing wall that the actor reaches in the air.
bool cf::CActParamAnimGame::startWallGrab(u32 type) {
    if (mData.mMain.mFlags.test(ACT_FLAG_AIR) && probeClimbWall()) {
        mClimbFlags.set(CLIMB_APPROACHING);
        mDrift = ml::CVec3::zero;
        setAnimVelocity(&ml::CVec3::zero);
        setMoveState(2);
        startAnimDual(type);
        return true;
    }
    return false;
}

bool cf::CActParamAnimGame::startIfFalling(u32 type) {
    if (this->mMoveFlags.test(MOVE_FALLING)) {
        startAnimDual(type);
        return true;
    }
    return false;
}

// A party member has 20% of its HP or less.
bool cf::CActParamAnimGame::startIfHpLow(u32 type) {
    if (mModel == nullptr || mModel->mParent != gmScene) return false;

    bool found = false;
    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getPcList()->begin();
         it != cf::CfGameManager::getPcList()->end(); it++) {
        cf::CfObjectActor* actor = getObjectActor(*it);
        f32 limit = actor->getHp();
        f32 value = actor->getMaxHp();
        if (!(0.2f * value < limit)) {
            found = true;
            break;
        }
    }
    if (found) {
        startAnimDual(type);
        return true;
    }
    return false;
}

float cf::CActorParam::getMaxHp() { return mCurrentStats.maxHp; }

// The object, or the one it is a part of, has its weapon drawn.
bool cf::CActParamAnimGame::startIfWeaponDrawn(u32 type) {
    CfObjectMove* link = mParentObj;
    if (link != nullptr && link->mWeaponDrawn != 0) {
        startAnimDual(type);
        return true;
    }
    if (link == nullptr) {
        link = mObj;
        if (link != nullptr && link->mWeaponDrawn != 0) {
            startAnimDual(type);
            return true;
        }
    }
    return false;
}

// Trivial leaf: always false.
bool cf::CActParamAnimGame::isAnimBlendActive() { return false; }

// A jump off a climbing wall pushes the actor away from it; other jumps are the base version.
void cf::CActParamAnimGame::setJumpVelocity() {
    if (this->mMoveState != 2) {
        CActParamAnim::setJumpVelocity();
        return;
    }
    // Step along the facing direction, then place the actor 0.2 behind it.
    ml::CVec3 step(0.0f, 0.0f, 0.8333333f);
    ml::CVec3 back;
    ml::CMat33 rot;
    rot.setRotY(this->mRotY);
    ml::CVec3 move = rot * step;
    setAnimVelocity(&move);
    setMoveState(0);
    back.x = 0.2f * nw4r::math::SinRad(this->mRotY);
    back.z = 0.2f * nw4r::math::CosRad(this->mRotY);
    back.y = 0.0f;
    ml::CVec3 target = this->mPos - back;
    setAnimSubPos(target);
    this->mMoveFlags.set(MOVE_FALLING);
    this->mFlags.reset(ANIM_NO_FALL_DAMAGE);
}

// Ground-hit record written by ScnColi_CopyHitNormal/ScnColi_CopyHitPos: contact x/z plus
// extra floats consumed by the facing-vector refinement in the step probes.
struct CActParamAnimGameHitRec {
    f32 x;   // +0x00
    f32 y;   // +0x04
    f32 z;   // +0x08
    f32 w;   // +0x0C
    u8 pad_10[4];
    f32 t;   // +0x14
};

// Looks for a climbing wall ahead while the actor moves towards it; turns the actor to the wall and keeps the point.
bool cf::CActParamAnimGame::probeClimbOnBelow() {
    ml::CVec3 pos = this->mPos + ml::CVec3(0.0f, 1.0f, 0.0f);
    ml::CVec3 facing;
    facing.x = nw4r::math::SinRad(this->mRotY);
    facing.z = nw4r::math::CosRad(this->mRotY);
    facing.y = 0.0f;
    ml::CVec3 dir(this->mInputMove);
    dir.normalizeSub();
    // The movement must point the way the actor faces.
    if (dir.x * facing.x + dir.z * facing.z >= 0.8f) {
        // Wall ahead of the actor (wall mask 0x2000, no region filter).
        if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, 0, 0x2000) != 0) {
            ml::CVec3 hit;
            ScnColi_CopyHitPos(&hit, 0);
            f32 dx = hit.x - pos.x;
            f32 dz = hit.z - pos.z;
            if (dx * dx + dz * dz < sStepContactRadius * sStepContactRadius) {
                ml::CVec3 norm;
                ScnColi_CopyHitNormal(&norm, 0);
                // The same ray with the region filter must meet the same point.
                if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, this->mCollisionMask) != 0) {
                    ml::CVec3 hit2;
                    ScnColi_CopyHitPos(&hit2, 0);
                    hit2 -= hit;
                    if (hit2.lenSq() <= 0.010000001f) {
                        // Stand off the wall along its normal and turn to face it.
                        pos.x = norm.x * sStepContactRadius + hit.x;
                        pos.z = norm.z * sStepContactRadius + hit.z;
                        pos.y = this->mPos.y + 0.5f;
                        snapRotY(nw4r::math::Atan2Rad(-norm.x, -norm.z));
                        if (ScnColi_QueryVertical(&pos, -2.0f, ScnColi_slopeCos45, this->mCollisionMask, 0, 0) != 0) {
                            ScnColi_CopyHitPos(&this->mClimbPos, 0);
                        } else {
                            this->mClimbPos = pos;
                        }
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// Looks for a climbing wall below the edge ahead; turns the actor to the wall and keeps the point.
bool cf::CActParamAnimGame::probeClimbOnAbove() {
    ml::CVec3 pos = this->mPos + ml::CVec3(0.0f, 1.0f, 0.0f);
    ml::CVec3 dest;
    ml::CVec3 dir(this->mInputMove);
    dir.normalizeSub();
    dest = dir * 1.3f + pos;
    if (ScnColi_QuerySegment(&pos, &dest, this->mCollisionMask, 0, 0) == 0) {
        u32 mask = this->mCollisionMask;
        if (ScnColi_QueryVertical(&dest, -2.0f, ScnColi_slopeCos45, mask, 0, 0) == 0) {
            // Look back at the ledge (wall mask 0x2000, no region filter).
            dest.y -= 2.0f;
            dir = dest - dir * 2.0f;
            if (ScnColi_QuerySegment(&dest, &dir, 0, 0x2000, 0) != 0) {
                ml::CVec3 land;
                ScnColi_CopyHitPos(&land, 0);
                f32 dx = land.x - this->mPos.x;
                f32 dz = land.z - this->mPos.z;
                if (dx * dx + dz * dz <= sRefineHitNormScale * sRefineHitNormScale) {
                    ml::CVec3 norm;
                    ScnColi_CopyHitNormal(&norm, 0);
                    // Stand off the ledge along its normal and turn to face it.
                    snapRotY(nw4r::math::Atan2Rad(-norm.x, -norm.z));
                    pos.x = -norm.x * sRefineHitNormScale + land.x;
                    pos.z = -norm.z * sRefineHitNormScale + land.z;
                    pos.y = this->mPos.y + 1.0f;
                    if (ScnColi_QueryVertical(&pos, -2.0f, 0.0f, this->mCollisionMask, 0, 0) != 0) {
                        ScnColi_CopyHitPos(&this->mClimbPos, 0);
                    } else {
                        this->mClimbPos.set(pos.x, this->mPos.y, pos.z);
                    }
                    return true;
                }
            }
        }
    }
    return false;
}

// Looks for ground to stand on above a climbing actor; lifts the actor to it and keeps the point.
bool cf::CActParamAnimGame::probeClimbOffTop() {
    if (this->mClimbDir == 1 || (u32)(this->mClimbDir - 3) <= 1) {
        ml::CVec3 pos(this->mPos);
        if (probeVertical(pos, mCollisionMask, 0, 0, 2.5f, 0.0f) == 0) {
            pos.y += 2.5f;
            ml::CVec3 ahead;
            ahead.x = nw4r::math::SinRad(this->mRotY);
            ahead.z = nw4r::math::CosRad(this->mRotY);
            ahead.y = 0.0f;
            ahead *= 1.0f;
            ahead += pos;
            if (ScnColi_QuerySegment(&pos, &ahead, this->mCollisionMask, 0, 0) == 0) {
                if (ScnColi_QueryVertical(&ahead, -2.0f, ScnColi_slopeCos45, this->mCollisionMask, 0, 0) != 0) {
                    ml::CVec3 ground;
                    ScnColi_CopyHitPos(&ground, 0);
                    if (ground.y - this->mPos.y <= 2.0f) {
                        ahead = this->mPos;
                        ahead.y = ground.y - 2.0f;
                        setAnimSubPos(ahead);
                        this->mClimbPos = ground;
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// Looks for ground close below a climbing actor; puts the actor on it and keeps the point one step from the wall.
bool cf::CActParamAnimGame::probeClimbOffBottom() {
    ml::CVec3 vec;
    if ((u32)(this->mClimbDir - 2) <= 2u) {
        vec.x = this->mPos.x;
        vec.y = this->mPos.y;
        vec.z = this->mPos.z;
        f32 sinv = nw4r::math::SinRad(this->mRotY);
        vec.x = vec.x + 0.1f * (-sinv);
        f32 cosv = nw4r::math::CosRad(this->mRotY);
        vec.z = vec.z + 0.1f * (-cosv);
        vec.y += 1.0f;
        if (ScnColi_QueryVertical(&vec, -1.0f, 0.0f, this->mCollisionMask, 0, 0) != 0) {
            ml::CVec3 g;
            ScnColi_CopyHitPos(&g, 0);
            if (this->mPos.y - g.y <= 0.5f) {
                f32 sinv2 = nw4r::math::SinRad(this->mRotY);
                this->mClimbPos.x = this->mPos.x - sinv2;
                f32 cosv2 = nw4r::math::CosRad(this->mRotY);
                this->mClimbPos.z = this->mPos.z - cosv2;
                this->mClimbPos.y = g.y;
                vec = this->mClimbPos;
                vec.y = 1.0f + this->mPos.y;
                if (ScnColi_QueryVertical(&vec, -1.5f, 0.0f, this->mCollisionMask, 0, 0) != 0) {
                    ScnColi_CopyHitPos(&g, 0);
                    this->mClimbPos.y = g.y;
                }
                vec = this->mPos;
                vec.y = this->mClimbPos.y;
                setAnimSubPos(vec);
                return true;
            }
        }
    }
    return false;
}

// Looks for a climbing wall in front of an actor in the air; turns the actor to the wall and keeps the point.
bool cf::CActParamAnimGame::probeClimbWall() {
    ml::CVec3 dir(this->mInputMove);
    if (dir.x || dir.z) {
        ml::CVec3 facing;
        facing.x = nw4r::math::SinRad(this->mRotY);
        facing.z = nw4r::math::CosRad(this->mRotY);
        facing.y = 0.0f;
        dir.normalizeSub();
        // The movement must point the way the actor faces.
        if (dir.x * facing.x + dir.z * facing.z >= 0.8f) {
            // Wall mask 0x2000 without region filter, at head height and then at knee height.
            ml::CVec3 pos = this->mPos + ml::CVec3(0.0f, 2.0f, 0.0f);
            if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, 0, 0x2000) != 0) {
                pos = this->mPos + ml::CVec3(0.0f, 0.5f, 0.0f);
                if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, 0, 0x2000) != 0) {
                    ml::CVec3 hit;
                    ScnColi_CopyHitPos(&hit, 0);
                    f32 dx = hit.x - pos.x;
                    f32 dz = hit.z - pos.z;
                    if (dx * dx + dz * dz < sWallPairRadius * sWallPairRadius) {
                        ml::CVec3 norm;
                        ScnColi_CopyHitNormal(&norm, 0);
                        // The same ray with the region filter must meet the same point.
                        if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, this->mCollisionMask) != 0) {
                            ml::CVec3 hit2;
                            ScnColi_CopyHitPos(&hit2, 0);
                            hit2 -= hit;
                            if (hit2.lenSq() <= 0.010000001f) {
                                // Stand off the wall along its normal and turn to face it.
                                snapRotY(nw4r::math::Atan2Rad(-norm.x, -norm.z));
                                this->mClimbPos.x = 0.08f * norm.x + hit.x;
                                this->mClimbPos.z = 0.08f * norm.z + hit.z;
                                this->mClimbPos.y = this->mPos.y;
                                return true;
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

// Moves the actor at `pos` by `move`: first against the other objects (the
// owner's collision node), then against the map. Tracks the fall height, the
// fall damage (mFallDamage) and the shadow. Returns whether the actor is on the
// ground.
int cf::CActParamAnimGame::moveOnGround(ml::CVec3* pos, ml::CVec3* move) {
    ml::CVec3 step(*move);
    ml::CVec3 resolved(0.0f, 0.0f, 0.0f);
    bool grounded = false;

    if (this->mObj != nullptr) {
        if (this->mMoveFlags.test(MOVE_FIXED_LEVEL) && (step.x || step.z)) {
            // Moving on a fixed level: slide along what blocks the actor there.
            ml::CVec3 from(*pos);
            ml::CVec3 flat(step);
            ml::CVec3 push(0.0f, 0.0f, 0.0f);
            from.y = this->mFixedLevelY;
            flat.y = 0.0f;
            u16 level = this->mObj->mColi.mLevel;
            this->mObj->mColi.mLevel = 500;
            this->mObj->mColi.resolveMove(&push, &from, &flat);
            this->mObj->mColi.mLevel = level;
            if (push.x || push.z) {
                from.x += push.x;
                from.z += push.z;
                from.x -= pos->x;
                from.z -= pos->z;
                f32 lenSq = from.x * from.x + from.z * from.z;
                if (lenSq) {
                    f32 stepLenSq = step.x * step.x + step.z * step.z;
                    if (stepLenSq) {
                        f32 inv = 1.0f / nw4r::math::FSqrt(lenSq);
                        f32 nx = from.x * inv;
                        f32 nz = from.z * inv;
                        inv = 1.0f / nw4r::math::FSqrt(stepLenSq);
                        f32 mx = step.x * inv;
                        f32 mz = step.z * inv;
                        f32 dot = nx * mx + nz * mz;
                        if (dot > 0.0f) {
                            step.x *= dot;
                            step.z *= dot;
                        } else {
                            step.x = step.z = 0.0f;
                        }
                    }
                }
            }
        }
        if (this->mObj->mColi.resolveMove(&resolved, pos, move)) {
            if (resolved.y > 0.01f) {
                // Standing on another object.
                this->mFloorY = pos->y + resolved.y;
                grounded = true;
            }
        } else if (resolved.y > 0.01f && this->mVelocity.y < 0.0f && this->mVelocity.y <= -15.0f) {
            setVelocityY(0.95f * this->mVelocity.y);
        }
        if (resolved.x || resolved.y || resolved.z) {
            this->mMoveFlags.set(MOVE_PUSHED_BY_OBJECT);
        }
        nw4r::math::VEC3Add(step, step, resolved);
    }

    if (this->mMoveFlags.test(MOVE_AVOID_DEEP_WATER | MOVE_STOP_AT_EDGE)) {
        // Look at the ground a step ahead: do not walk over an edge.
        if (probeFloor(*pos + step * 1.5f + ml::CVec3(0.0f, 2.5f, 0.0f), -5.0f, this->mCollisionMask & ~0x40000)) {
            if (this->mMoveFlags.test(MOVE_AVOID_DEEP_WATER)) {
                int best = -1;
                f32 bestY = -1e+06f;
                for (u32 i = 0; i < (u32)ScnColi_GetHitCount(); i++) {
                    if (ScnColi_GetHitNormal(i)->y >= 0.0f && bestY < ScnColi_GetHitPos(i)->y) {
                        bestY = ScnColi_GetHitPos(i)->y;
                        best = i;
                    }
                }
                if (best >= 0 && ScnColi_HitHasFlag(0x40000, best) != 0) {
                    f32 low = bestY - 100.0f;
                    for (int i = 0; i < ScnColi_GetHitCount(); i++) {
                        if (best != i && bestY > ScnColi_GetHitPos(i)->y && low < ScnColi_GetHitPos(i)->y) {
                            low = ScnColi_GetHitPos(i)->y;
                        }
                    }
                    if (bestY - low > this->mSwimDepth) {
                        step.set(0.0f, 0.0f, 0.0f);
                    }
                }
            }
        } else if (this->mMoveFlags.test(MOVE_STOP_AT_EDGE)) {
            if (resolved.x || resolved.z) {
                step = ml::CVec3::zero;
            }
        }
    }

    if (this->mMoveFlags.test(MOVE_FIXED_LEVEL)) {
        ml::CVec3 from(*pos);
        ml::CVec3 flat(step);
        from.y = this->mFixedLevelY;
        flat.y = 0.0f;
        ScnColi_MoveOnGround(&from, &flat, this->mCollisionMask, 0, this->mFlags.test(ANIM_FINE_STEPS), 1, getCollisionRadius(),
                                   getCollisionHeight(), -1.0f, ScnColi_slopeCos45, getCollisionOffset());
        this->mFixedLevelY = from.y;
        from.x -= pos->x;
        from.z -= pos->z;
        f32 lenSq = from.x * from.x + from.z * from.z;
        if (lenSq) {
            f32 stepLenSq = step.x * step.x + step.z * step.z;
            if (stepLenSq) {
                f32 inv = 1.0f / nw4r::math::FSqrt(lenSq);
                f32 nx = from.x * inv;
                f32 nz = from.z * inv;
                inv = 1.0f / nw4r::math::FSqrt(stepLenSq);
                f32 mx = step.x * inv;
                f32 mz = step.z * inv;
                f32 dot = nx * mx + nz * mz;
                if (dot > 0.0f) {
                    step.x *= dot;
                    step.z *= dot;
                } else {
                    step.x = step.z = 0.0f;
                }
            }
        } else {
            step.x = step.z = 0.0f;
        }
    }

    if (cf::CfGameManager::getStoryProgress() == 49) {
        if (this->mObj != nullptr) {
            bool limited = this->mObj->mKindFlags & cf::CfObject::KIND_ENE;
            if (limited && step.length() > 0.2f) {
                step.normalizeSub();
                step *= 0.2f;
            }
        }
    }

    if (this->mMoveFlags.test(MOVE_SET_DOWN)) {
        this->mFallStartY = pos->y;
        grounded = true;
        this->mMoveFlags.clear(MOVE_SET_DOWN);
        setAnimVelocity(&ml::CVec3(0.0f, 0.0f, 0.0f));
    } else if (this->mData.mMain.mFlags.test(ACT_FLAG_AIR)) {
        // Airborne.
        f32 targetY = pos->y + step.y;
        f32 drop;
        if (this->mFloorNormal.y >= 0.9f) {
            drop = -0.1f;
        } else if (this->mFloorNormal.y >= 0.8f) {
            drop = -0.15f;
        } else {
            drop = -0.25f;
        }
        if (resolved.y > 0.01f) drop = 0.0f;
        if (this->mMoveFlags.test(MOVE_FLOOR_FACES_DOWN)) {
            step.x = 0.0f;
            step.z = 0.0f;
        }
        if (this->mClimbFlags.test(CLIMB_PLAYER)) {
            ScnColi_SetEdgeBlocking(1);
            grounded |= ScnColi_MoveOnGround(pos, &step, this->mCollisionMask, 0, this->mFlags.test(ANIM_FINE_STEPS), 1,
                                                   getCollisionRadius(), getCollisionHeight(), drop, ScnColi_slopeCos45,
                                                   getCollisionOffset());
            ScnColi_SetEdgeBlocking(0);
        } else {
            grounded |= ScnColi_MoveOnGround(pos, &step, this->mCollisionMask, 0, this->mFlags.test(ANIM_FINE_STEPS), 1,
                                                   getCollisionRadius(), getCollisionHeight(), drop, ScnColi_slopeCos45,
                                                   getCollisionOffset());
        }
        if (ScnColi_HasHitWall()) {
            // Ran into a wall.
            this->mMoveFlags.set(MOVE_HIT_WALL);
            setAnimVelocity(&ml::CVec3(0.99f * this->mVelocity.x, this->mVelocity.y, 0.99f * this->mVelocity.z));
            if (0.98f + getStartHeight() < pos->y && 0.02f + targetY < pos->y) {
                if (move->x || move->z) {
                    ml::CVec3 dir(move->x, 0.0f, move->z);
                    dir.normalizeSub();
                    this->mFlags.set(ANIM_MET_WALL);
                    this->mWallDir = dir;
                }
            }
        }
        if (step.y < 0.0f && pos->y - targetY >= 0.1f && this->mVelocity.y <= -15.0f) {
            setVelocityY(0.95f * this->mVelocity.y);
        }
        if (pos->y - getStartHeight() <= 1.5f && this->mVelocity.y > 0.0f && !this->mMoveFlags.test(MOVE_ON_VOLUME)) {
            grounded = false;
        }
        this->mOffGroundFrames = 0;
        if (this->mMoveFlags.test(MOVE_IN_WATER)) grounded = true;
    } else {
        f32 targetY = pos->y + step.y;
        f32 drop;
        if (this->mMoveFlags.test(MOVE_IN_WATER)) {
            drop = 0.0f;
            grounded = true;
        } else if (this->mFlags.test(ANIM_HOVER)) {
            drop = 0.0f;
        } else {
            f32 lenSq = move->x * move->x + move->z * move->z;
            if (lenSq < 0.1024f) {
                drop = -0.3f;
            } else {
                drop = -nw4r::math::FSqrt(lenSq);
            }
            if (this->mFlags.test(ANIM_WAS_SLIPPERY)) drop *= 2.0f;
        }
        if (resolved.y > 0.01f) drop = 0.0f;
        ml::CVec3 before(*pos);
        if (this->mClimbFlags.test(CLIMB_PLAYER)) {
            ScnColi_SetEdgeBlocking(1);
            grounded |= ScnColi_MoveOnGround(pos, &step, this->mCollisionMask, 0, this->mFlags.test(ANIM_FINE_STEPS),
                                                   (this->mMoveFlags.test(MOVE_FLOOR_FACES_DOWN) |
                                                       !this->mFlags.test(ANIM_ON_GROUND)) != 0,
                                                   getCollisionRadius(), getCollisionHeight(), drop, ScnColi_slopeCos45,
                                                   getCollisionOffset());
            ScnColi_SetEdgeBlocking(0);
        } else {
            grounded |= ScnColi_MoveOnGround(pos, &step, this->mCollisionMask, 0, this->mFlags.test(ANIM_FINE_STEPS),
                                                   (this->mMoveFlags.test(MOVE_FLOOR_FACES_DOWN) |
                                                       !this->mFlags.test(ANIM_ON_GROUND)) != 0,
                                                   getCollisionRadius(), getCollisionHeight(), drop, ScnColi_slopeCos45,
                                                   getCollisionOffset());
        }
        this->mMoveFlags.set(MOVE_ON_GROUND, grounded);
        if (ScnColi_HasHitWall()) {
            this->mMoveFlags.set(MOVE_HIT_WALL);
        } else {
            this->mMoveFlags.clear(MOVE_HIT_WALL);
        }
        if (step.y < 0.0f && pos->y - targetY >= 0.1f && this->mVelocity.y <= -15.0f) {
            setVelocityY(0.95f * this->mVelocity.y);
        }
        if (!grounded && this->mMoveFlags.test(MOVE_GROUNDED)) {
            // Just lost the ground: hold the actor for up to mOffGroundFramesMax frames.
            if (this->mMoveFlags.test(MOVE_HOLD_AT_EDGE)) {
                if (!this->mMoveFlags.test(MOVE_EDGE_GRACE) || resolved.x || resolved.z) {
                    *pos = before;
                    this->mMoveFlags.set(MOVE_HELD_AT_EDGE);
                    this->mOffGroundFrames = 0;
                    grounded = true;
                } else if (before.y + step.y < pos->y) {
                    this->mOffGroundFrames = 0;
                    grounded = true;
                } else if (this->mOffGroundFrames++ <= this->mOffGroundFramesMax) {
                    grounded = true;
                } else {
                    this->mOffGroundFrames = this->mOffGroundFramesMax + 1;
                }
            } else if (this->mOffGroundFrames++ <= this->mOffGroundFramesMax) {
                grounded = true;
            } else {
                this->mOffGroundFrames = this->mOffGroundFramesMax + 1;
            }
        } else {
            this->mOffGroundFrames = 0;
        }
        if (this->mVelocity.y > 0.0f) grounded = false;
    }

    if (ScnColi_WasPushed()) {
        this->mMoveFlags.set(MOVE_PUSHED);
    } else {
        this->mMoveFlags.clear(MOVE_PUSHED);
    }
    if (!grounded && !this->mFlags.test(ANIM_HOVER)) {
        // Falling: mFallStartY is the height the fall started at.
        if (this->mMoveFlags.test(MOVE_GROUNDED)) {
            startFall();
        }
        if (this->mFallStartY < pos->y || this->mPrevPos.y - this->mPos.y > 5.0f) {
            this->mFallStartY = pos->y;
        } else if (this->mFallStartY - pos->y >= 10.0f && !this->mFlags.test(ANIM_NO_FALL_DAMAGE)) {
            this->mMoveFlags.set(MOVE_FALLING_DEEP);
            f32 fall = this->mFallStartY - pos->y;
            if (fall >= 10.0f) {
                int damage = (int)fall / 10 * 20;
                if (damage >= 100) damage = 100;
                this->mFallDamage = damage;
            }
        }
    } else {
        if (this->mMoveFlags.test(MOVE_FALLING)) {
            // Landed.
            if (!this->mFlags.test(ANIM_NO_FALL_DAMAGE)) {
                f32 fall = this->mFallStartY - pos->y;
                if (fall >= 10.0f) {
                    if (!this->mMoveFlags.test(MOVE_IN_WATER)) {
                        this->mMoveFlags.set(MOVE_LANDED_HARD | MOVE_LANDED);
                        this->mLandFrames = 0;
                        int damage = (int)fall / 10 * 20;
                        if (damage >= 100) damage = 100;
                        this->mFallDamage = damage;
                    } else if (this->mClimbFlags.test(CLIMB_PLAYER) && fall >= 200.0f) {
                        if (cf::CfGameManager::getAwardCount(131) == 0) {
                            cf::CfGameManager::setAwardCount(131, 1);
                            cf::CfGameManager::queueAward(131);
                        }
                    }
                }
            }
            this->mMoveFlags.clear(MOVE_FALLING);
        } else if (this->mMoveFlags.test(MOVE_LANDED)) {
            if (this->getAttachedAnimSpeed() > 0.0f && this->mLandFrames++ > 6) {
                this->mMoveFlags.clear(MOVE_LANDED);
            }
        }
        this->mFallStartY = pos->y;
        this->mMoveFlags.set(MOVE_GROUNDED);
        if (this->mFloorY <= pos->y) this->mFloorY = pos->y;
    }
    if (this->mMoveFlags.test(MOVE_IN_WATER)) {
        this->mMoveFlags.clear(MOVE_LANDED_HARD | MOVE_FALLING | MOVE_LANDED | MOVE_FALLING_DEEP);
    }
    if (this->mMoveFlags.test(MOVE_SHADOW_RAY) && this->mModel->mPolyShadow != nullptr) {
        // Drop the shadow onto the ground below.
        ml::CVec3 hit;
        ml::CVec3 normal;
        ml::CVec3 start = *pos + ml::CVec3(0.0f, 1.0f, 0.0f);
        ml::CVec3 end = *pos + ml::CVec3(0.0f, -3.0f, 0.0f);
        if (sColiManager->findShadowGround(&hit, &normal, &start, &end)) {
            if (hit.y > this->mFloorPos.y - 0.05f) {
                this->mModel->mPolyShadow->setGroundPos(&ml::CVec3(hit));
                this->mModel->mPolyShadow->setLevelGround(1);
            }
        }
    }
    return grounded;
}

// Turns the object towards its target.
void cf::CActParamAnimGame::aimAtActorPos() {
    // The link is read again for every call.
    if (this->mObj == nullptr) return;
    if (this->mObj->getTargetId() == 0) return;
    cf::CfObject* target = findObjectById((int)this->mObj->getTargetId());
    if (target == nullptr) return;
    ml::CVec3 d = *target->getPosVector() - this->mPos;
    if (d.isZero()) return;
    this->mFlags.set(ANIM_TURN_TO_HEADING);
    this->mObj->setRotY(nw4r::math::Atan2Rad(d.x, d.z));
}

// Hands the rotation to the object.
void cf::CActParamAnimGame::syncYawToLink() {
    cf::CfObject* region = mObj;
    if (region == nullptr) return;
    f32 value = mRotY;
    region->setRotY(value);
}

bool cf::CActParamAnimGame::isBlending() {
    return mData.mMain.mFlags.test(ACT_FLAG_BLENDING) || mData.mOverlay.mFlags.test(ACT_FLAG_BLENDING);
}

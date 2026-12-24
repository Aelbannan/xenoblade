// Auto-scaffolded catalog TU for kyoshin/cf/CActParamAnimGame
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/action/CActParamAnimForeign.hpp"
#include "monolib/coli/code_804B2FF0.hpp"
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/math/math_triangular.h>
#include <revolution/mtx/vec.h>
#include "monolib/math/CVec3.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cf/object/CfObject.hpp"  // real owner of the +0x4C/+0xAC/+0xC4 link slots
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
namespace nw4r { namespace math { f32 FrSqrt(f32 x); } }
#include "monolib/scn/code_804BC9EC.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
// CBattleState +0x10 (__vt__Q22cf12CBattleState / JP __vt__Q22cf12CBattleState word 3):
// retail symbol remains CBattleState_UnkVirtualFunc3. Owner TU is out of scope;
// no already-real same-slot alias exists (unlike getOwner for +0x08). Call sites
// below keep the real virtual; this is a placeholder name, not a pad/If.

// Ground-probe tuning radii (.sdata: mutable file statics in retail).
static f32 sStepContactRadius = 1.08f;  // name-guess: step-contact radius (probeGroundAt)
static f32 sRefineHitNormScale = 0.92f; // name-guess: normal-refine scale (refineHitNorm)
static f32 sWallPairRadius = 1.08f;     // name-guess: wall-pair landing radius (probeWallPair)

// Target constructor (retail 0x8005AA64): the +0xE0 virtual initAnimState
// (cf::CActParamAnimGame::initAnimState, the override) runs before the link
// argument is parked at +0x4E8.
cf::CActParamAnimGame::CActParamAnimGame(CfObjectMove* link) {
    initAnimState();
    field4E8 = link;
}

cf::CActParamAnimGame::CActParamAnimGame() {
    initAnimState();
}

cf::CActParamAnimGame::~CActParamAnimGame() {}

void cf::CActParamAnimGame::initAnimState() {
    CActParamAnim::initAnimState();
    // Retail-offset stores through the absolute view (the ::CActParamAnim base
    // compiles 0x36C larger, so class-member displacements shift; per-statement
    // view casts fold each retail offset into its store exactly like the raw
    // form did).
    this->field4E8 = 0;
    this->field4F4 = 0;
    this->field4F8 = 0.0f;
    this->field500 = 1.0f;
    this->field508 = 1.0f;
    this->field50C = -1.0f;
    this->field52C = 0;
    this->field504 = -1.0f;
    this->field532 = 0;
    this->field534 = 0;
    this->field536 = 2;
    this->field538 = 0;
}

// Marks the anim as game-driven: sets the +0x0C run bits and the +0x4EC
// active bit (called by the model-display and move owners).
void cf::CActParamAnimGame::setStateFlags() {
    field0C.set(0x160);
    field4EC.set(1);
}

f32 simGetTvFadeConst();

// Per-frame ground update: probes straight down to follow the ground, scans the
// hits of a downward ray for the floor (lowerIdx) and for a step or wall top
// (upperIdx), then applies the surface attributes of the chosen hit (slide,
// death, water, push) to the actor.
void cf::CActParamAnimGame::trackGroundAt() {
    this->field47C = -10000.0f;
    this->field0C.reset(0x100000);
    this->field4AC = 0;
    this->vec520 = ml::CVec3::zero;

    if (this->field4EC.test(0x40)) {
        this->field4EC.clear(0x40);
    } else if (this->mData.mSubA.mField00.test(0x20)) {
        // Ground contact already tracked: probe straight down, then commit.
        ml::CVec3 start = this->mVec3A8 + ml::CVec3(0.0f, 2.0f, 0.0f);
        if (ScnRes_Notify5Ptr_E470(&start, &this->vec520, 0, 0, 0, -8.0f, 0.0f)) {
            if (ScnRes_GetEntryHead2_E520(0)->y < 0.0f) {
                this->field4EC.set(0x20000000);
            } else {
                setGroundHeight(getGroundHeight() + this->vec520.y);
                moveTo(this->mVec3A8 + this->vec520);
                if (this->mModel) scnImN4DynStop(static_cast<CScnItemModelNw4r*>(this->mModel), this->vec520);
            }
        }
        if (!this->field0C.test(0x80)) {
            if (this->field488 - this->mVec3A8.y >= 5000.0f) {
                this->field4EC.set(0x80);
            }
        }
    } else {
        // Standing still, the actor also turns with the ground it stands on.
        ml::CVec3 start = this->mVec3A8 + ml::CVec3(0.0f, 2.0f, 0.0f);
        f32 turn = 0.0f;
        if (this->mAnimDir.x == 0.0f && this->mAnimDir.z == 0.0f) {
            if (ScnRes_Notify5Ptr_E470(&start, &this->vec520, &turn, 0, 0, -8.0f, 0.0f)) {
                if (ScnRes_GetEntryHead2_E520(0)->y < 0.0f) {
                    this->field4EC.set(0x20000000);
                } else {
                    setGroundHeight(getGroundHeight() + this->vec520.y);
                    moveTo(this->mVec3A8 + this->vec520);
                    if (turn) setTurnScale(this, turn + this->field444);
                    if (this->mModel) scnImN4DynStop(static_cast<CScnItemModelNw4r*>(this->mModel), this->vec520);
                }
            }
        } else {
            if (ScnRes_Notify5Ptr_E470(&start, &this->vec520, 0, 0, 0, -8.0f, 0.0f)) {
                if (ScnRes_GetEntryHead2_E520(0)->y < 0.0f) {
                    this->field4EC.set(0x20000000);
                } else {
                    setGroundHeight(getGroundHeight() + this->vec520.y);
                    moveTo(this->mVec3A8 + this->vec520);
                    if (this->mModel) scnImN4DynStop(static_cast<CScnItemModelNw4r*>(this->mModel), this->vec520);
                }
            }
        }
        this->field4EC.clear(0x200000);
    }

    f32 damping = 0.8f;
    int needDefault = 1;
    this->mVec3E4 = this->mVec3A8 + ml::CVec3(0.0f, -30.0f, 0.0f);
    if (probeVertical(this->mVec3A8 + ml::CVec3(0.0f, 13.0f, 0.0f), 0xa04, 0, 1, -30.0f, 0.0f)) {
        int count = ScnRes_GetEntryCount_E4AC();
        int lowerIdx = -1;
        int upperIdx = -1;
        int selIdx = -1;
        int refIdx = -1;
        int secIdx = -1;
        f32 footY = 0.3f + this->mVec3A8.y;
        f32 stepTopY = 0.01f + this->mVec3A8.y;
        f32 floorY = footY - 1000.0f;
        f32 ceilY = 10000.0f + footY;
        f32 stepFloorY = footY - 2.0f;
        f32 anyFloorY = floorY;
        for (int i = 0; i < count; i++) {
            ml::CVec3 hit;
            ScnRes_CopyEntryHead(&hit, i);
            if (ScnRes_EntryFlagThunk_E5A4(0x40000, i)) {
                if (hit.y >= stepTopY) {
                    if (ceilY > hit.y) {
                        ceilY = hit.y;
                        upperIdx = i;
                    }
                } else if (2.0f + this->mVec3A8.y > hit.y) {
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
                if (ScnRes_GetEntryHead2_E520(i)->y > 0.0f) {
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
            if (this->mVec3C0.y <= 0.0f) {
                if (ml::math::abs(this->mVec3A8.y - floorY) <= 0.01f) {
                    if (!this->field4EC.test(4)) {
                        ml::CVec3 scroll;
                        if (ScnRes_FetchScaleRow_E53C((f32*)&scroll, lowerIdx)) {
                            scroll *= CDeviceVI::getTargetFramerate();
                            this->mAnimOffset = scroll;
                            needDefault = 0;
                        }
                    }
                }
            }
            this->field47C = floorY;
        }
        int pushed = 0;
        if (upperIdx != -1) {
            this->field4FC = ceilY;
            if (lowerIdx != -1) this->field4F8 = ceilY - floorY;
            selIdx = upperIdx;
            if (!this->field4EC.test(4)) {
                ml::CVec3 scroll;
                if (ScnRes_FetchScaleRow_E53C((f32*)&scroll, upperIdx)) {
                    scroll *= CDeviceVI::getTargetFramerate();
                    this->mAnimOffset = scroll;
                    needDefault = 0;
                }
            }
            if (isOverStepHeight()) {
                // Too high to step on: slide along the lowest wall-like hit at chest height.
                int wallIdx = -1;
                f32 bandLow = 1.0f + this->mVec3A8.y;
                f32 bandHigh = 1.3f + bandLow;
                for (int i = 0; i < count; i++) {
                    if (ScnRes_GetEntryHead2_E520(i)->y < 0.0f && ScnRes_GetEntryHead2_E520(i)->y >= -0.95f) {
                        f32 y = ScnRes_GetEntryPtr_E50C(i)->y;
                        if (bandLow < y && bandHigh > y) {
                            bandHigh = y;
                            wallIdx = i;
                        }
                    }
                }
                if (wallIdx != -1) {
                    ml::CVec3 normal;
                    ScnRes_CopyEntryMid(&normal, wallIdx);
                    if (normal.x * this->mAnimDir.x + normal.z * this->mAnimDir.z <= 0.0f) {
                        ml::CVec3 push(normal.x, 0.0f, normal.z);
                        push.normalizeSub();
                        ml::CVec3 along;
                        push.cross(along, ml::CVec3(0.0f, 1.0f, 0.0f));
                        along.normalizeSub();
                        f32 dot = along.x * this->mAnimDir.x + along.z * this->mAnimDir.z;
                        this->mAnimDir = ml::CVec3(along.x * dot, 0.0f, along.z * dot);
                        this->mAnimOffset = push;
                        pushed = 1;
                        needDefault = 0;
                    }
                }
            }
        }
        if (selIdx != -1) {
            this->mVec3E4 = *ScnRes_GetEntryPtr_E50C(selIdx);
            this->mVec3D8 = *ScnRes_GetEntryHead2_E520(selIdx);
            if (this->mModel->mPolyShadow != 0) {
                this->mModel->mPolyShadow->setOffsetFrom(&ml::CVec3(this->mVec3E4));
            }
            if (this->field4EC.test(0x20000000) && pushed == 0) {
                if (this->mVec3D8.x * this->mAnimDir.x + this->mVec3D8.z * this->mAnimDir.z <= 0.0f) {
                    ml::CVec3 push(this->mVec3D8.x, 0.0f, this->mVec3D8.z);
                    ml::CVec3 along;
                    push.cross(along, ml::CVec3(0.0f, 1.0f, 0.0f));
                    along.normalizeSub();
                    f32 dot = along.x * this->mAnimDir.x + along.z * this->mAnimDir.z;
                    this->mAnimDir = ml::CVec3(along.x * dot, 0.0f, along.z * dot);
                }
            }
            u32 value = 0;
            if (lowerIdx != -1 && ScnRes_EntryFlagThunk_E5A4(0x10000, lowerIdx)) {
                ScnRes_TableByteThunk_E5A8(&value, 0x10000, lowerIdx, 0);
            } else if (upperIdx != -1 && ScnRes_EntryFlagThunk_E5A4(0x10000, upperIdx)) {
                ScnRes_TableByteThunk_E5A8(&value, 0x10000, upperIdx, 0);
            }
            this->field4AC = value;
            if (ScnRes_IsEntryValued_E604(selIdx)) {
                this->field4EC.set(0x1000000);
            }
            if (ScnRes_EntryFlagThunk_E5A4(0x4000, selIdx)) {
                if (ml::math::abs(this->mVec3A8.y - floorY) <= 2.0f) {
                    this->field4EC.set(0x80);
                }
            }
            if (refIdx != -1 && upperIdx == -1) {
                if (stepFloorY < floorY) refIdx = selIdx;
            } else {
                refIdx = selIdx;
            }
            if (ScnRes_EntryFlagThunk_E5A4(0x20000, refIdx)) {
                if (this->mVec3A8.y - ScnRes_GetEntryPtr_E50C(refIdx)->y <= 1.0f) {
                    this->field4EC.set(0x100);
                    ScnRes_TableByteThunk_E5A8(&value, 0x20000, refIdx, 1);
                    this->field4B0 = value;
                }
            }
            if (ScnRes_EntryFlagThunk_E5A4(0x8000, selIdx)) {
                this->field4EC.set(0x800000);
            } else {
                this->field4EC.clear(0x800000);
            }
            if (ScnRes_EntryFlagThunk_E5A4(0x400, selIdx) && this->field0C.test(2) &&
                !this->mData.mSubA.mField00.test(0x20)) {
                // Slippery ground: carry the speed over and drift down the slope.
                ml::CVec3 normal;
                ScnRes_CopyEntryMid(&normal, selIdx);
                ml::CVec3 slide = this->mAnimOffset;
                f32 frameScale = framesToSeconds(this->field390);
                ml::CVec3 move = this->mVec3C0 * frameScale;
                move += this->mAnimDir;
                if (move.x || move.z) {
                    if (frameScale) frameScale = 1.0f / frameScale;
                    if (!this->field0C.test(0x200000)) {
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
                this->mAnimOffset = slide;
                this->field0C.set(0x300000);
            } else {
                this->field0C.reset(0x200000);
            }
            if (secIdx != -1) {
                this->field4EC.set(0x8000000);
            }
        }
    } else {
        this->field0C.reset(0x200000);
    }
    if (this->field530.test(0x400) && this->mData.mSubA.mField00.test(0x20)) {
        ml::CVec3 diff = this->mVec3A8 - this->mVec3B4;
        if (diff.lenSq() <= 64.0f) {
            if (isSegmentBlocked(this->mVec3A8, this->mVec3B4, 0, 0x4000)) {
                this->field4EC.set(0x80);
            }
        }
    }
    if (needDefault != 0) {
        this->mAnimOffset = this->mAnimOffset * damping;
    }
}




// Sets flag bits on the actor object: 0x160 in the +0xC word and bit 0 in
// the +0x4EC word (retail: two independent read-modify-write pairs).
void cf::CActParamAnimGame::applyFallMove() {
    this->shiftAnimPos();
    this->field394 = 0.75f;
    this->field398 = 0.09375f;
    if (!this->field0C.test(0x100)) {
        ml::CVec3 pos;
        pos.x = this->mVec3A8.x;
        pos.y = this->mVec3A8.y;
        pos.z = this->mVec3A8.z;
        // Mirror (inverted) the air/fall bit from the snapshot flag word.
        this->field4EC.set(0x400000, !this->field4F0.test(2));
        // Fall-timer overshoot penalty: past the cap the penalty saturates.
        f32 drop = this->field4FC - (this->field500 + this->mVec3A8.y);
        if (drop > 0.0f) {
            f32 scale = 15.0f;
            if (drop < 0.4f) {
                scale = 2.5f * drop * scale;
            }
            this->addAnimHeight(scale);
        }
        this->addAnimHeight(-this->field380);
        this->mulAnimHeight(0.9f);
        this->clampAnimMove();
        // Advance velocity and move vec over the frame time; the accumulated
        // drift is (vel*dt + face dir) + move*dt.
        f32 speed = this->field390;
        f32 dt = speed * CDeviceVI::getSecPerFrame();
        ml::CVec3 delta = this->mVec3C0 * dt + this->mAnimDir + this->mAnimOffset * dt;
        // Fold in the +0x3A0 chain's airborne accumulator.
        if (this->mModel != 0) {
            nw4r::math::VEC3Add(delta, delta, this->mModel->mDeltaTrans);
        }
        // Ground clamp: pull y toward the ground height once past the bound.
        {
            f32 t = this->field4FC - (delta.y + pos.y) - 5.0f;
            if (t > 0.0f) {
                pos.y += t;
            }
        }
        {
            f32 t = this->field4FC - (delta.y + pos.y) - 2.0f;
            if (t > 0.0f) {
                this->field394 = 0.0f;
                this->field4EC.set(0x40000000);
            }
        }
        // Normalize the horizontal speed into +0x448.
        f32 sp2 = delta.x * delta.x + delta.z * delta.z;
        f32 len = 0.0f;
        len = nw4r::math::FSqrt(sp2);
        this->field448 = len;
        if (getScnHandle()->hasTriTree() != 0) {
            // Paused: probe the +0xE8 hook (initAnimBlendVectors) with the
            // position/delta pair; land only when the vertical speed is
            // positive or the hook reports failure.
            int ret = this->initAnimBlendVectors(&pos, &delta);
            if (!(this->mVec3C0.y <= 0.0f) || ret == 0) {
                this->setActiveBit(0);
            }
        } else {
            this->setActiveBit(1);
            this->clrAnimHeight();
            pos.x += delta.x;
            pos.z += delta.z;
        }
        setAnimSubPos(pos);
    }
    if (!this->field0C.test(0x20)) {
        this->steerAnimHead();
    }
    this->stopAnimMove();
    this->field0C.reset(0x80);
}

void cf::CActParamAnimGame::runBattleMove() {
    this->field4EC.clear(0xC0000);
    this->field530.clear(0xC0);
    this->field52C = 0;
    this->field394 = 1.0f;
    this->field398 = 1.0f;
    this->mAnimOffset = ml::CVec3::zero;
    setAnimPosVec(this, &ml::CVec3::zero);
    this->shiftAnimPos();

    if (!this->field0C.test(0x100) && this->mModel != 0) {
        bool moved = true;
        this->field530.set(0x800);
        ml::CVec3 pos;
        pos.x = this->mVec3A8.x;
        pos.y = this->mVec3A8.y;
        pos.z = this->mVec3A8.z;
        if (this->field530.test(0xC)) {
            // Climbing onto or off the wall.
            this->field530.set(0x80);
            if (this->field530.test(2)) {
                if (this->field530.test(4)) pos.y += 0.5f;
                if (this->field530.test(8)) {
                    pos.y -= 2.0f;
                    pos.x = this->vec514.x - 2.0f * nw4r::math::SinRad(this->field444);
                    pos.z = this->vec514.z - 2.0f * nw4r::math::CosRad(this->field444);
                }
                this->field530.clear(0xE);
            } else {
                if (this->getAttachedAnimTime() +
                        this->getAttachedAnimScale() * (CDeviceVI::isTvFormatPal() ? 1.2f : 1.0f) >=
                    this->getAttachedAnimRate() - simGetTvFadeConst()) {
                    this->field530.set(2);
                }
                moved = false;
                pos.x += 0.1f * (this->vec514.x - pos.x);
                pos.z += 0.1f * (this->vec514.z - pos.z);
                ml::CVec3 start;
                ml::CVec3 facing;
                facing.x = nw4r::math::SinRad(this->field444);
                facing.z = nw4r::math::CosRad(this->field444);
                facing.y = 0.0f;
                if (this->field530.test(4)) {
                    start = this->mVec3A8 + ml::CVec3(0.0f, 1.0f, 0.0f);
                } else {
                    start = this->mVec3A8 + ml::CVec3(0.0f, -1.5f, 0.0f);
                }
                if (isSegmentBlocked(start, start + facing * 3.0f, this->field4A8) != 0 &&
                    ScnRes_EntryFlagThunk_E5A4(0x2000, 0) != 0) {
                    ml::CVec3 normal;
                    ScnRes_CopyEntryMid(&normal, 0);
                    if (normal.y <= ScnRes_slopeCos45) {
                        setTurnScale(this, nw4r::math::Atan2Rad(-normal.x, -normal.z));
                    }
                }
                if (this->field4E8 != 0) this->field4E8->mColi.SetPos(&pos);
            }
            setAnimSubPos(pos);
        } else if (this->field530.test(0x30)) {
            ml::CVec3 start = this->mVec3A8 + ml::CVec3(0.0f, 1.0f, 0.0f);
            ml::CVec3 facing;
            facing.x = nw4r::math::SinRad(this->field444);
            facing.z = nw4r::math::CosRad(this->field444);
            facing.y = 0.0f;
            if (isSegmentBlocked(start, start + facing * 2.0f, this->field4A8) != 0 &&
                ScnRes_EntryFlagThunk_E5A4(0x2000, 0) != 0) {
                ml::CVec3 normal;
                ScnRes_CopyEntryMid(&normal, 0);
                if (normal.y <= ScnRes_slopeCos45) {
                    setTurnScale(this, nw4r::math::Atan2Rad(-normal.x, -normal.z));
                }
            }
            if (this->field530.test(0x20)) {
                pos.y += 0.1f * (this->vec514.y - pos.y);
                setAnimSubPos(pos);
            }
            moved = false;
        } else if (this->field530.test(0x100)) {
            f32 dx = this->vec514.x - pos.x;
            f32 dz = this->vec514.z - pos.z;
            if (dx * dx + dz * dz < 0.0001f) {
                this->field530.clear(0x100);
            } else {
                pos.x += 0.3f * dx;
                pos.z += 0.3f * dz;
                setAnimSubPos(pos);
                moved = false;
            }
        }
        if (this->field530.test(0x200)) {
            if (this->owner08->vfunc10() == 0 && this->isSpeedBelow() == 0) {
                static f32 yawUpper = 60.0f * ml::deg2rad;
                static f32 yawLower = -60.0f * ml::deg2rad;
                f32 yaw = this->owner08->getMoveAngle();
                if (!(yaw <= yawUpper && yaw > yawLower)) {
                    this->field530.clear(0x200);
                }
            } else {
                this->field530.clear(0x200);
            }
        }
        if (moved) {
            f32 speed = 0.0f;
            ml::CVec3 move(0.0f, 0.0f, 0.0f);
            if (!this->field530.test(0x200)) {
                f32 tilt = this->owner08->mField14;
                if (tilt * this->field430 >= getAnimMinSpeed()) {
                    speed = this->owner08->mField14 * getMoveSpeedScale();
                }
                f32 dist = speed * (1000.0f * this->getAnimWalkKmh() / 3600.0f) * framesToSeconds(this->field390);
                if (this->field530.test(0x400)) {
                    // Camera-relative: up and down with the stick, sideways along the wall.
                    f32 angle = this->owner08->getMoveAngle();
                    f32 side = ml::math::abs(dist * nw4r::math::SinRad(angle));
                    move.y = dist * nw4r::math::CosRad(angle);
                    ml::CVec3 facing(nw4r::math::SinRad(this->field444), 0.0f, nw4r::math::CosRad(this->field444));
                    ml::CVec3 heading(nw4r::math::SinRad(this->field440), 0.0f, nw4r::math::CosRad(this->field440));
                    ml::CVec3 along;
                    facing.cross(along, ml::CVec3(0.0f, 1.0f, 0.0f));
                    along.normalizeSub();
                    if (ml::CVec3::dot(along, heading) <= 0.0f) side = -side;
                    move.x = along.x * side;
                    move.z = along.z * side;
                } else {
                    move.x = dist * nw4r::math::SinRad(this->field440);
                    move.z = dist * nw4r::math::CosRad(this->field440);
                    ml::CVec3 facing(nw4r::math::SinRad(this->field444), 0.0f, nw4r::math::CosRad(this->field444));
                    ml::CVec3 heading(nw4r::math::SinRad(this->field440), 0.0f, nw4r::math::CosRad(this->field440));
                    f32 dot = ml::CVec3::dot(facing, heading);
                    f32 scale = 1.0f - ml::math::abs(dot);
                    move.y = dist * dot;
                    move.x *= scale;
                    move.z *= scale;
                }
            }
            ml::CVec3 target;
            target.x = this->mVec3A8.x;
            target.y = this->mVec3A8.y;
            target.z = this->mVec3A8.z;
            ml::CVec3 ahead;
            ahead.x = nw4r::math::SinRad(this->field444);
            ahead.z = nw4r::math::CosRad(this->field444);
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
                ScnRes_CopyEntryMid(&normal, 0);
                if (normal.y <= ScnRes_slopeCos45) {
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
                    setTurnScale(this, yaw);
                    ahead.x = nw4r::math::SinRad(yaw);
                    ahead.z = nw4r::math::CosRad(yaw);
                    if (move.x || move.y || move.z) {
                        f32 side = -(move.x * nw4r::math::CosRad(yaw)) + move.z * nw4r::math::SinRad(yaw);
                        f32 moveYaw = nw4r::math::Atan2Rad(side, move.y);
                        static f32 quarterPi = ml::pi / 4.0f;
                        if (quarterPi >= moveYaw && moveYaw >= -quarterPi) {
                            this->field52C = 1;
                        } else if (ml::pi - quarterPi <= moveYaw || moveYaw <= -(ml::pi - quarterPi)) {
                            this->field52C = 2;
                        } else if (quarterPi < moveYaw && moveYaw < 3.0f * quarterPi) {
                            this->field52C = 4;
                        } else if (-quarterPi > moveYaw && moveYaw > 3.0f * -quarterPi) {
                            this->field52C = 3;
                        }
                    }
                    ml::CVec3 contact;
                    ScnRes_CopyEntryHead(&contact, 0);
                    f32 dx = pos.x - contact.x;
                    f32 dz = pos.z - contact.z;
                    if (dx * dx + dz * dz < 0.0064f) {
                        pos.x = contact.x - 0.08f * nx;
                        pos.z = contact.z - 0.08f * nz;
                    }
                    if (this->mData.mSubA.mField00.test(0x100)) {
                        move *= 0.2f;
                        if (this->field4E8 != 0) {
                            ml::CVec3 resolved;
                            this->field4E8->mColi.resolveAt(&resolved, contact + move);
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
                                if (isSegmentBlocked(target, target + step, this->field4A8) != 0) {
                                    ScnRes_CopyEntryHead(&step, 0);
                                    move.x = step.x - target.x;
                                    move.z = step.z - target.z;
                                }
                            }
                            ScnRes_ResolveGroundHeight(&target, &move, this->field4A8, 0, this->field0C.test(0x800000), 0,
                                                       0.3f, 1.0f, 0.0f, ScnRes_slopeCos45, 0.0f);
                        }
                        target.y += 0.9f;
                        if (ScnRes_VertRayForward_E398(&target, 1.4f, 0.0f, this->field4A8, 0, 0) != 0) {
                            target.y -= 1.4f - (ScnRes_GetEntryPtr_E50C(0)->y - target.y);
                        }
                        // Still a wall ahead at the new place: stay on it.
                        hit = isSegmentBlocked(target - ahead, target + ahead * 2.0f, 0, 0x2000) != 0;
                        if (!hit) {
                            nw4r::math::VEC3Add(target, target, ml::CVec3(0.01f, 0.01f, 0.01f));
                            hit = isSegmentBlocked(target - ahead, target + ahead * 2.0f, 0, 0x2000) != 0;
                        }
                        if (hit && normal.y <= ScnRes_slopeCos45) {
                            ml::CVec3 wall;
                            ScnRes_CopyEntryHead(&wall, 0);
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
                this->field4EC.set(0x40000);
                this->field530.clear(0x800);
                startAnimSlot(this, 6, 0, -1, 0);
                setTurnScale(this, this->field444);
                setAnimPosVec(this, &ml::CVec3(0.0f, 0.0f, 0.0f));
                ahead.x = 0.2f * nw4r::math::SinRad(this->field444);
                ahead.z = 0.2f * nw4r::math::CosRad(this->field444);
                ahead.y = 0.0f;
                moveTo(pos - ahead);
            }
        }
    }
    this->field47C = this->field488 = this->mVec3A8.y;
    this->stopAnimMove();
}

void cf::CActParamAnimGame::stepAnimFrame() {
    // Snapshot the flag word, clear it to the run mask, and reset the
    // air/height state; the +0x530 flags lose their low bit. The first
    this->field4F0 = this->getFlags4EC();
    this->field4F8 = 0.0f;
    this->field4FC = 0.0f;
    this->field4EC &= 0x14AE5A7D;
    this->field530.clear(0x1);

    // Child-data timers: keep the current value only when it is non-negative.
    f32 timerA = this->mData.getParamFloat0C();
    if (timerA >= 0.0f) this->field500 = timerA;
    if (this->field504 >= 0.0f) this->field500 = this->field504;
    f32 timerB = this->mData.getParamFloat08();
    if (timerB >= 0.0f) this->field508 = timerB;
    if (this->field50C >= 0.0f) this->field508 = this->field50C;

    if (getScnHandle()->hasTriTree() != 0 && !this->field4EC.test(1)) {
        trackGroundAt();
    }

    if (this->field374 == 2) {
        // In-battle mode: mark ready and run the full movement/step logic.
        this->field530.set(1);
        this->field0C.reset(0x80000);
        runBattleMove();
    } else {
        if (isOverStepHeight() && !this->field0C.test(0x10000)) {
            // Air timer exceeded the fall timer: switch to falling state.
            this->field4EC.set(2);
            this->field0C.reset(0x80000);
            applyFallMove();
        } else {
            if (this->field530.test(0x30)) {
                this->field530.clear(0xA30);
                setAnimSubPos(this->vec514);
            } else if (this->field530.test(0x800)) {
                // Small lateral pull toward the facing direction. Build the
                // position member-wise, clear the flag between the position
                // setup and the trig calls (retail interleave), and phrase
                // each offset as const*trig so fmuls colors f0=const,f1=field444.
                ml::CVec3 p;
                p.x = this->mVec3A8.x;
                p.y = this->mVec3A8.y;
                p.z = this->mVec3A8.z;
                this->field530.clear(0x800);
                p.x -= 0.3f * nw4r::math::SinRad(this->field444);
                p.z -= 0.3f * nw4r::math::CosRad(this->field444);
                setAnimSubPos(p);
            }
            if (this->field4F8 > 0.0f) {
                // Airborne: pick the ground-following scale pair from the
                // height delta below the actor.
                f32 drop = this->field4FC - this->mVec3A8.y;
                if (this->field4EC.test(0x100)) {
                    this->field394 = 0.5f;
                    this->field398 = 0.125f;
                } else if (drop < 0.1f) {
                    this->field394 = 1.0f;
                    this->field398 = 1.0f;
                } else if (drop < 0.7f) {
                    this->field394 = 1.0f;
                    this->field398 = 0.1875f;
                } else {
                    this->field394 = 0.7f;
                    this->field398 = 0.175f;
                }
            } else {
                this->field394 = 1.0f;
                this->field398 = 1.0f;
            }
            CActParamAnim::stepAnimFrame();
        }
    }

    // Notify the +0x3A0 chain's +0x7EC sub-object when the fall state and
    // distance from ground allow it. The +0x4AC word is read before the
    // sub-object null test (retail interleave).
    CScnItemModel* obj = this->mModel;
    if (obj != 0) {
        IScnPolyShadow* sub = obj->mPolyShadow;
        s32 ac = this->field4AC;
        if (sub != 0) {
            int arg = 0;
            if (ac < 5 && this->field4F8 < 0.1f && !this->field4EC.test(0x8000000)) {
                arg = 1;
            }
            sub->pickScale(arg);
        }
    }

    // Link handoff: when the falling flag was newly set, detach the linked
    // region and reset its two virtual state slots.
    if (this->field4EC.test(2) && !this->field4F0.test(2)) {
        void* link = MapFx_ResolveOwner(this->field4E8);
        if (link != 0) {
            ((cf::CActorParam*)link)->CActorParam_clearSecondGauge();
            ((cf::CActorParam*)link)->CActorParam_clearGauge();
        }
    }
}

// Typed view for isActionReady: keeps the +0x8 link as a typed pointer.


// Action-readiness query: requires a +0x8 link object, the collision filter
// inside the [0x4,0x4A09] window, the move vec NOT past the fall vec (the
// dead mfcr/extrwi GT capture of the fcmpo), and bit 2 set in the link's
// +0x4 flags; then notifies the region via startAnimDual. The type arg is
// forwarded to startAnimDual untouched (retail leaves r4 as-is), so keeping
// it a live parameter pins r4 and colors the locals into retail's r5/r6.
bool cf::CActParamAnimGame::isActionReady(u32 type) {
    CActInput* owner = this->owner08;
    if (owner == 0) return false;
    // Filter gate: retail folds the compare against 0x44a05 (too big for a
    // cmpli immediate) into addis(-0x40000)+cmpli(0x4a05).
    if ((u32)(this->field4A8 - 0x40000) == 0x4a05) {
        if (isOverStepHeight()) goto fail;
    }
    if ((owner->mField4 & 4) != 0) {
        startAnimDual(type);
        return true;
    }
fail:
    return false;
}

// C-ABI sibling (retail unmangled name; defined in kyoshin/action/CActParamAnim.cpp)

// Returns true when the +0x4F8 float exceeds the +0x508 float; the linked
// region is then notified via startAnimDual. The explicit bool local keeps
// MWCC's dead mfcr/rlwinm capture of the fcmpo result (retail `extrwi.` shape).
bool cf::CActParamAnimGame::checkHeightThreshold(u32 type) {
    bool cond = this->field4F8 > this->field508;
    if (cond) {
        startAnimDual(type);
        return true;
    }
    return false;
}

// Mirror of checkHeightThreshold phrased with <= (retail `cntlzw`/`srwi.` shape).
// The negated comparison keeps MWCC's dead mfcr/cntlzw capture chain.
bool cf::CActParamAnimGame::checkHeightBelow(u32 type) {
    bool cond = !(this->field4F8 > this->field508);
    if (cond) {
        startAnimDual(type);
        return true;
    }
    return false;
}

int cf::CActParamAnimGame::stepAnimState(u32 param) {
    if (field4EC.test(2)) {
        return 0;
    }
    return CActParamAnim::stepAnimState(param);
}

// Clears the +0x4EC bit-12 (0x80000) flag and notifies the linked region.
bool cf::CActParamAnimGame::clearFlag80000(u32 type) {
    if (this->hasFlag80000()) {
        this->field4EC.clear(0x80000);
        startAnimDual(type);
        return true;
    }
    return false;
}

// State-0/1 movement start: state 1 additionally dispatches the +0x8 link's
// CBattleState_UnkVirtualFunc3 status; only when that status AND isSpeedBelow
// both clear is
// the 0x200 flag raised before notifying the region.
bool cf::CActParamAnimGame::startMoveGate(u32 type, u32 state) {
    if (state == 0) {
        if (probeGroundAt()) {
            field530 = (field530 | 4) & 0xFEFF;
            startAnimDual(type);
            return true;
        }
    } else if (state == 1) {
        if (refineHitNorm()) {
            field530 = (field530 | 8) & 0xFEFF;
            if (this->owner08->vfunc10() == 0 && (this)->isSpeedBelow() == 0) {
                field530.set(0x200);
            }
            startAnimDual(type);
            return true;
        }
    }
    return false;
}

// Sets the +0x530 0x40 flag and notifies the linked region (startAnimDual,
// forwarded the passed type) when the actor is actionable and the current
// +0x52C state matches the requested one. r4 = type forwarded to
// startAnimDual, r5 = requested state (0..3).
bool cf::CActParamAnimGame::fireStateGate(u32 type, u32 state) {
    if (field530.test(0x1C0)) return false;
    if (this->isSpeedAbove() != 0 || (this)->isSpeedInRange() != 0) {
        if (state == 0) {
            if (field52C == 1 && isFiringAllowed()) {
                field530.set(0x40);
                startAnimDual(type);
                return true;
            }
        } else if (state == 1) {
            if (field52C == 2) {
                field530.set(0x40);
                startAnimDual(type);
                return true;
            }
        } else if (state == 2) {
            if (field52C == 4) {
                field530.set(0x40);
                startAnimDual(type);
                return true;
            }
        } else if (state == 3) {
            if (field52C == 3) {
                field530.set(0x40);
                startAnimDual(type);
                return true;
            }
        }
    }
    return false;
}

// State-0/1 gate: state 1 uses the facing-offset ground probe
// (snapActorDown), state 0 the waiting probe (probeStandGnd); on success the
// matching 0x20/0x10 bit goes up and the 0x100 bit comes down.
bool cf::CActParamAnimGame::tryGroundStep(u32 type, u32 state) {
    if (state == 1) {
        if (snapActorDown()) {
            u16 flags = this->field530;
            flags |= 0x20;
            flags &= ~0x100;
            this->field530 = flags;
            startAnimDual(type);
            return true;
        }
    } else if (state == 0) {
        if (probeStandGnd()) {
            u16 flags = this->field530;
            flags |= 0x10;
            flags &= ~0x100;
            this->field530 = flags;
            startAnimDual(type);
            return true;
        }
    }
    return false;
}

// Dash-start gate: needs the base 0x40 flag and the action-source probe
// (probeWallPair), raises the 0x100 flag, zeroes the move vec, resets the
// move-vec accumulator, requests mode 2, then notifies the region.
bool cf::CActParamAnimGame::dashStartGate(u32 type) {
    if (mData.mSubA.mField00.test(0x20) && probeWallPair()) {
        field530.set(0x100);
        mAnimOffset = ml::CVec3::zero;
        setAnimPosVec(this, &ml::CVec3::zero);
        setAnimCount(2);
        startAnimDual(type);
        return true;
    }
    return false;
}

bool cf::CActParamAnimGame::isAnimChainActive(u32 type) {
    if (this->field4EC.test(0x00040000)) {
        startAnimDual(type);
        return true;
    }
    return false;
}

// Walks the game-manager linked list: for each node resolves its action
// source via MapFx_ResolveOwner and compares scale * CActorParam_getDamageScale
// against CActorParam_getHp; when
// any source passes, notifies the region via startAnimDual. The list head is
// re-fetched from the manager every iteration (retail reloads it at the loop
// bottom).
bool cf::CActParamAnimGame::scanActorList(u32 type) {
    CScnItemModel* obj = mModel;
    if (obj == 0 || obj->mParent != gmScene) return false;

    bool found = false;
    for (reslist<cf::CfObject*>::iterator it = cf::CfGameManager::getGimmickListHead()->begin();
         it != cf::CfGameManager::getGimmickListHead()->end(); it++) {
        cf::CfObjectActor* actor = MapFx_ResolveOwner(*it);
        f32 limit = actor->CActorParam_getHp();
        f32 value = actor->CActorParam_getDamageScale();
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

float cf::CActorParam::CActorParam_getDamageScale() { return unk17E4.field_10; }

// Returns true (and notifies the linked region) when the +0x4F4 link is
// active; otherwise falls back to the +0x4E8 link when +0x4F4 is null.
// startAnimDual takes (self, type) in retail; the type slot (r4) is a
// leftover register at these call sites. Declaring it as a (live) second
// parameter keeps r4 busy as a call-arg register so the CSE'd link pointer
// lands in r5 like retail (__wpadInfoCallback precedent).
bool cf::CActParamAnimGame::tryLinkActive(u32 type) {
    CfObjectMove* link = field4F4;
    if (link != 0 && link->_714 != 0) {
        startAnimDual(type);
        return true;
    }
    if (link == 0) {
        link = field4E8;
        if (link != 0 && link->_714 != 0) {
            startAnimDual(type);
            return true;
        }
    }
    return false;
}

// Trivial leaf: always false.
bool cf::CActParamAnimGame::isAnimBlendActive() { return false; }

// Rotation-matrix facing update (state 2 only): builds a 3x4 matrix from the
// cached yaw (sin/cos of 40.743663f * field_444), rotates the yaw basis
// through its first row, then walks the actor back along the new facing by
// 104 units and sets the +0x4EC 0x40000 flag / clears the +0x0C 0x80 flag.
// The yaw is snapshotted into a local for the first sin/cos pair (keeps two
// callee-saved FPRs live like retail); the second pair reads field_444
// directly so MWCC reloads it fresh each time.
void cf::CActParamAnimGame::solveHeadRate() {
    if (this->field374 != 2) {
        CActParamAnim::solveHeadRate();
        return;
    }
    // Step along the facing direction, then place the actor 0.2 behind it.
    ml::CVec3 step(0.0f, 0.0f, 0.8333333f);
    ml::CVec3 back;
    ml::CMat33 rot;
    rot.setRotY(this->field444);
    ml::CVec3 move = rot * step;
    setAnimPosVec(this, &move);
    setAnimCount(0);
    back.x = 0.2f * nw4r::math::SinRad(this->field444);
    back.z = 0.2f * nw4r::math::CosRad(this->field444);
    back.y = 0.0f;
    ml::CVec3 target = this->mVec3A8 - back;
    setAnimSubPos(target);
    this->field4EC.set(0x40000);
    this->field0C.reset(0x80);
}

// Ground-hit record written by ScnRes_CopyEntryMid/ScnRes_CopyEntryHead: contact x/z plus
// extra floats consumed by the facing-vector refinement in the step probes.
struct CActParamAnimGameHitRec {
    f32 x;   // +0x00
    f32 y;   // +0x04
    f32 z;   // +0x08
    f32 w;   // +0x0C
    u8 _10[4];
    f32 t;   // +0x14
};

// Facing-dir ground-step probe (variant of refineHitNorm used while moving):
// lifts pos by (0,1,0), requires the facing dir to point along the movement
// cone (dot >= 0.8f), probes ahead, refines the yaw against the hit
// normal, and records the ground point at +0x514.
bool cf::CActParamAnimGame::probeGroundAt() {
    ml::CVec3 pos = this->mVec3A8 + ml::CVec3(0.0f, 1.0f, 0.0f);
    ml::CVec3 facing;
    facing.x = nw4r::math::SinRad(this->field444);
    facing.z = nw4r::math::CosRad(this->field444);
    facing.y = 0.0f;
    ml::CVec3 dir(this->mAnimDir);
    dir.normalizeSub();
    // The movement must point the way the actor faces.
    if (dir.x * facing.x + dir.z * facing.z >= 0.8f) {
        // Wall ahead of the actor (wall mask 0x2000, no region filter).
        if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, 0, 0x2000) != 0) {
            ml::CVec3 hit;
            ScnRes_CopyEntryHead(&hit, 0);
            f32 dx = hit.x - pos.x;
            f32 dz = hit.z - pos.z;
            if (dx * dx + dz * dz < sStepContactRadius * sStepContactRadius) {
                ml::CVec3 norm;
                ScnRes_CopyEntryMid(&norm, 0);
                // The same ray with the region filter must meet the same point.
                if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, this->field4A8) != 0) {
                    ml::CVec3 hit2;
                    ScnRes_CopyEntryHead(&hit2, 0);
                    hit2 -= hit;
                    if (hit2.lenSq() <= 0.010000001f) {
                        // Stand off the wall along its normal and turn to face it.
                        pos.x = norm.x * sStepContactRadius + hit.x;
                        pos.z = norm.z * sStepContactRadius + hit.z;
                        pos.y = this->mVec3A8.y + 0.5f;
                        setTurnScale(this, nw4r::math::Atan2Rad(-norm.x, -norm.z));
                        if (ScnRes_VertRayForward_E398(&pos, -2.0f, ScnRes_slopeCos45, this->field4A8, 0, 0) != 0) {
                            ScnRes_CopyEntryHead(&this->vec514, 0);
                        } else {
                            this->vec514 = pos;
                        }
                        return true;
                    }
                }
            }
        }
    }
    return false;
}


// Ground-step probe: casts a ray from pos+(0,1,0) along the normalized
// facing dir, validates the landing point stays within radius of the actor,
// then refines the facing vector against the hit normal and records the new
// ground point at +0x514. Returns false when any probe misses.
bool cf::CActParamAnimGame::refineHitNorm() {
    ml::CVec3 pos = this->mVec3A8 + ml::CVec3(0.0f, 1.0f, 0.0f);
    ml::CVec3 dest;
    ml::CVec3 dir(this->mAnimDir);
    dir.normalizeSub();
    dest = dir * 1.3f + pos;
    if (ScnRes_SegQueryForward_E348(&pos, &dest, this->field4A8, 0, 0) == 0) {
        u32 mask = this->field4A8;
        if (ScnRes_VertRayForward_E398(&dest, -2.0f, ScnRes_slopeCos45, mask, 0, 0) == 0) {
            // Look back at the ledge (wall mask 0x2000, no region filter).
            dest.y -= 2.0f;
            dir = dest - dir * 2.0f;
            if (ScnRes_SegQueryForward_E348(&dest, &dir, 0, 0x2000, 0) != 0) {
                ml::CVec3 land;
                ScnRes_CopyEntryHead(&land, 0);
                f32 dx = land.x - this->mVec3A8.x;
                f32 dz = land.z - this->mVec3A8.z;
                if (dx * dx + dz * dz <= sRefineHitNormScale * sRefineHitNormScale) {
                    ml::CVec3 norm;
                    ScnRes_CopyEntryMid(&norm, 0);
                    // Stand off the ledge along its normal and turn to face it.
                    setTurnScale(this, nw4r::math::Atan2Rad(-norm.x, -norm.z));
                    pos.x = -norm.x * sRefineHitNormScale + land.x;
                    pos.z = -norm.z * sRefineHitNormScale + land.z;
                    pos.y = this->mVec3A8.y + 1.0f;
                    if (ScnRes_VertRayForward_E398(&pos, -2.0f, 0.0f, this->field4A8, 0, 0) != 0) {
                        ScnRes_CopyEntryHead(&this->vec514, 0);
                    } else {
                        this->vec514.set(pos.x, this->mVec3A8.y, pos.z);
                    }
                    return true;
                }
            }
        }
    }
    return false;
}

// Movement-grounding probe used by the "waiting" anim states (1/3/4): lifts
// the position by 2.5f, casts a probe along the facing dir (scaled/
// offset), and when a ground hit is found within 2.0f of the current
// height, snaps the actor to it and records the ground point.
bool cf::CActParamAnimGame::probeStandGnd() {
    if (this->field52C == 1 || (u32)(this->field52C - 3) <= 1) {
        ml::CVec3 pos(this->mVec3A8);
        if (probeVertical(pos, field4A8, 0, 0, 2.5f, 0.0f) == 0) {
            pos.y += 2.5f;
            ml::CVec3 ahead;
            ahead.x = nw4r::math::SinRad(this->field444);
            ahead.z = nw4r::math::CosRad(this->field444);
            ahead.y = 0.0f;
            ahead *= 1.0f;
            ahead += pos;
            if (ScnRes_SegQueryForward_E348(&pos, &ahead, this->field4A8, 0, 0) == 0) {
                if (ScnRes_VertRayForward_E398(&ahead, -2.0f, ScnRes_slopeCos45, this->field4A8, 0, 0) != 0) {
                    ml::CVec3 ground;
                    ScnRes_CopyEntryHead(&ground, 0);
                    if (ground.y - this->mVec3A8.y <= 2.0f) {
                        ahead = this->mVec3A8;
                        ahead.y = ground.y - 2.0f;
                        setAnimSubPos(ahead);
                        this->vec514 = ground;
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// Ground-probe variant for states 2-4: offsets the position along the facing
// direction, probes down, and when a ground hit is found, records the ground
// point, re-probes, and snaps the actor to it.
bool cf::CActParamAnimGame::snapActorDown() {
    ml::CVec3 vec;
    if ((u32)(this->field52C - 2) <= 2u) {
        vec.x = this->mVec3A8.x;
        vec.y = this->mVec3A8.y;
        vec.z = this->mVec3A8.z;
        f32 sinv = nw4r::math::SinRad(this->field444);
        vec.x = vec.x + 0.1f * (-sinv);
        f32 cosv = nw4r::math::CosRad(this->field444);
        vec.z = vec.z + 0.1f * (-cosv);
        vec.y += 1.0f;
        if (ScnRes_VertRayForward_E398(&vec, -1.0f, 0.0f, this->field4A8, 0, 0) != 0) {
            ml::CVec3 g;
            ScnRes_CopyEntryHead(&g, 0);
            if (this->mVec3A8.y - g.y <= 0.5f) {
                f32 sinv2 = nw4r::math::SinRad(this->field444);
                this->vec514.x = this->mVec3A8.x - sinv2;
                f32 cosv2 = nw4r::math::CosRad(this->field444);
                this->vec514.z = this->mVec3A8.z - cosv2;
                this->vec514.y = g.y;
                vec = this->vec514;
                vec.y = 1.0f + this->mVec3A8.y;
                if (ScnRes_VertRayForward_E398(&vec, -1.5f, 0.0f, this->field4A8, 0, 0) != 0) {
                    ScnRes_CopyEntryHead(&g, 0);
                    this->vec514.y = g.y;
                }
                vec = this->mVec3A8;
                vec.y = this->vec514.y;
                setAnimSubPos(vec);
                return true;
            }
        }
    }
    return false;
}

// Facing-dir step probe with movement-cone and landing-radius gates; on
// success re-aims the actor along the ground normal's yaw and writes the
// refined ground point to +0x514/+0x518/+0x51C. Three sweeps share the same
// ray shape (lifted anchor +/- facing dir): wall probes without the region
// filter first, then the filtered probe whose contact pair must agree.
bool cf::CActParamAnimGame::probeWallPair() {
    ml::CVec3 dir(this->mAnimDir);
    if (dir.x || dir.z) {
        ml::CVec3 facing;
        facing.x = nw4r::math::SinRad(this->field444);
        facing.z = nw4r::math::CosRad(this->field444);
        facing.y = 0.0f;
        dir.normalizeSub();
        // The movement must point the way the actor faces.
        if (dir.x * facing.x + dir.z * facing.z >= 0.8f) {
            // Wall mask 0x2000 without region filter, at head height and then at knee height.
            ml::CVec3 pos = this->mVec3A8 + ml::CVec3(0.0f, 2.0f, 0.0f);
            if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, 0, 0x2000) != 0) {
                pos = this->mVec3A8 + ml::CVec3(0.0f, 0.5f, 0.0f);
                if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, 0, 0x2000) != 0) {
                    ml::CVec3 hit;
                    ScnRes_CopyEntryHead(&hit, 0);
                    f32 dx = hit.x - pos.x;
                    f32 dz = hit.z - pos.z;
                    if (dx * dx + dz * dz < sWallPairRadius * sWallPairRadius) {
                        ml::CVec3 norm;
                        ScnRes_CopyEntryMid(&norm, 0);
                        // The same ray with the region filter must meet the same point.
                        if (isSegmentBlocked(pos - facing, pos + facing * 2.0f, this->field4A8) != 0) {
                            ml::CVec3 hit2;
                            ScnRes_CopyEntryHead(&hit2, 0);
                            hit2 -= hit;
                            if (hit2.lenSq() <= 0.010000001f) {
                                // Stand off the wall along its normal and turn to face it.
                                setTurnScale(this, nw4r::math::Atan2Rad(-norm.x, -norm.z));
                                this->vec514.x = 0.08f * norm.x + hit.x;
                                this->vec514.z = 0.08f * norm.z + hit.z;
                                this->vec514.y = this->mVec3A8.y;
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
// fall damage (field532) and the shadow. Returns whether the actor is on the
// ground.
int cf::CActParamAnimGame::initAnimBlendVectors(ml::CVec3* pos, ml::CVec3* move) {
    ml::CVec3 step(*move);
    ml::CVec3 resolved(0.0f, 0.0f, 0.0f);
    bool grounded = false;

    if (this->field4E8 != 0) {
        if (this->field4EC.test(0x10) && (step.x || step.z)) {
            // Moving on a fixed level: slide along what blocks the actor there.
            ml::CVec3 from(*pos);
            ml::CVec3 flat(step);
            ml::CVec3 push(0.0f, 0.0f, 0.0f);
            from.y = this->field510;
            flat.y = 0.0f;
            u16 level = this->field4E8->mColi.mLevel;
            this->field4E8->mColi.mLevel = 500;
            this->field4E8->mColi.ResolveMove(&push, &from, &flat);
            this->field4E8->mColi.mLevel = level;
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
        if (this->field4E8->mColi.ResolveMove(&resolved, pos, move)) {
            if (resolved.y > 0.01f) {
                // Standing on another object.
                this->field47C = pos->y + resolved.y;
                grounded = true;
            }
        } else if (resolved.y > 0.01f && this->mVec3C0.y < 0.0f && this->mVec3C0.y <= -15.0f) {
            setAnimHeight(0.95f * this->mVec3C0.y);
        }
        if (resolved.x || resolved.y || resolved.z) {
            this->field4EC.set(0x2000);
        }
        nw4r::math::VEC3Add(step, step, resolved);
    }

    if (this->field4EC.test(0x28)) {
        // Look at the ground a step ahead: do not walk over an edge.
        if (probeFloor(*pos + step * 1.5f + ml::CVec3(0.0f, 2.5f, 0.0f), -5.0f, this->field4A8 & ~0x40000)) {
            if (this->field4EC.test(8)) {
                int best = -1;
                f32 bestY = -1e+06f;
                for (u32 i = 0; i < (u32)ScnRes_GetEntryCount_E4AC(); i++) {
                    if (ScnRes_GetEntryHead2_E520(i)->y >= 0.0f && bestY < ScnRes_GetEntryPtr_E50C(i)->y) {
                        bestY = ScnRes_GetEntryPtr_E50C(i)->y;
                        best = i;
                    }
                }
                if (best >= 0 && ScnRes_EntryFlagThunk_E5A4(0x40000, best) != 0) {
                    f32 low = bestY - 100.0f;
                    for (int i = 0; i < ScnRes_GetEntryCount_E4AC(); i++) {
                        if (best != i && bestY > ScnRes_GetEntryPtr_E50C(i)->y && low < ScnRes_GetEntryPtr_E50C(i)->y) {
                            low = ScnRes_GetEntryPtr_E50C(i)->y;
                        }
                    }
                    if (bestY - low > this->field508) {
                        step.set(0.0f, 0.0f, 0.0f);
                    }
                }
            }
        } else if (this->field4EC.test(0x20)) {
            if (resolved.x || resolved.z) {
                step = ml::CVec3::zero;
            }
        }
    }

    if (this->field4EC.test(0x10)) {
        ml::CVec3 from(*pos);
        ml::CVec3 flat(step);
        from.y = this->field510;
        flat.y = 0.0f;
        ScnRes_ResolveGroundHeight(&from, &flat, this->field4A8, 0, this->field0C.test(0x800000), 1, getCollisionRadius(),
                                   getCollisionHeight(), -1.0f, ScnRes_slopeCos45, getCollisionOffset());
        this->field510 = from.y;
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

    if (cf::CfGameManager::getQueuedFileEventCount() == 49) {
        if (this->field4E8 != 0) {
            bool limited = this->field4E8->unk64 & 4;
            if (limited && step.length() > 0.2f) {
                step.normalizeSub();
                step *= 0.2f;
            }
        }
    }

    if (this->field4EC.test(0x1000)) {
        this->field488 = pos->y;
        grounded = true;
        this->field4EC.clear(0x1000);
        setAnimPosVec(this, &ml::CVec3(0.0f, 0.0f, 0.0f));
    } else if (this->mData.mSubA.mField00.test(0x20)) {
        // Airborne.
        f32 targetY = pos->y + step.y;
        f32 drop;
        if (this->mVec3D8.y >= 0.9f) {
            drop = -0.1f;
        } else if (this->mVec3D8.y >= 0.8f) {
            drop = -0.15f;
        } else {
            drop = -0.25f;
        }
        if (resolved.y > 0.01f) drop = 0.0f;
        if (this->field4EC.test(0x20000000)) {
            step.x = 0.0f;
            step.z = 0.0f;
        }
        if (this->field530.test(0x400)) {
            ScnRes_XCrossCbThunk_E628(1);
            grounded |= ScnRes_ResolveGroundHeight(pos, &step, this->field4A8, 0, this->field0C.test(0x800000), 1,
                                                   getCollisionRadius(), getCollisionHeight(), drop, ScnRes_slopeCos45,
                                                   getCollisionOffset());
            ScnRes_XCrossCbThunk_E628(0);
        } else {
            grounded |= ScnRes_ResolveGroundHeight(pos, &step, this->field4A8, 0, this->field0C.test(0x800000), 1,
                                                   getCollisionRadius(), getCollisionHeight(), drop, ScnRes_slopeCos45,
                                                   getCollisionOffset());
        }
        if (ScnRes_GetCrossFlagA_E5B8()) {
            // Ran into a wall.
            this->field4EC.set(0x2000000);
            setAnimPosVec(this, &ml::CVec3(0.99f * this->mVec3C0.x, this->mVec3C0.y, 0.99f * this->mVec3C0.z));
            if (0.98f + getStartHeight() < pos->y && 0.02f + targetY < pos->y) {
                if (move->x || move->z) {
                    ml::CVec3 dir(move->x, 0.0f, move->z);
                    dir.normalizeSub();
                    this->field0C.set(0x1000);
                    this->mGroundNormal = dir;
                }
            }
        }
        if (step.y < 0.0f && pos->y - targetY >= 0.1f && this->mVec3C0.y <= -15.0f) {
            setAnimHeight(0.95f * this->mVec3C0.y);
        }
        if (pos->y - getStartHeight() <= 1.5f && this->mVec3C0.y > 0.0f && !this->field4EC.test(0x1000000)) {
            grounded = false;
        }
        this->field534 = 0;
        if (this->field4EC.test(2)) grounded = true;
    } else {
        f32 targetY = pos->y + step.y;
        f32 drop;
        if (this->field4EC.test(2)) {
            drop = 0.0f;
            grounded = true;
        } else if (this->field0C.test(0x10000)) {
            drop = 0.0f;
        } else {
            f32 lenSq = move->x * move->x + move->z * move->z;
            if (lenSq < 0.1024f) {
                drop = -0.3f;
            } else {
                drop = -nw4r::math::FSqrt(lenSq);
            }
            if (this->field0C.test(0x200000)) drop *= 2.0f;
        }
        if (resolved.y > 0.01f) drop = 0.0f;
        ml::CVec3 before(*pos);
        if (this->field530.test(0x400)) {
            ScnRes_XCrossCbThunk_E628(1);
            grounded |= ScnRes_ResolveGroundHeight(pos, &step, this->field4A8, 0, this->field0C.test(0x800000),
                                                   (this->field4EC.test(0x20000000) | !this->field0C.test(2)) != 0,
                                                   getCollisionRadius(), getCollisionHeight(), drop, ScnRes_slopeCos45,
                                                   getCollisionOffset());
            ScnRes_XCrossCbThunk_E628(0);
        } else {
            grounded |= ScnRes_ResolveGroundHeight(pos, &step, this->field4A8, 0, this->field0C.test(0x800000),
                                                   (this->field4EC.test(0x20000000) | !this->field0C.test(2)) != 0,
                                                   getCollisionRadius(), getCollisionHeight(), drop, ScnRes_slopeCos45,
                                                   getCollisionOffset());
        }
        this->field4EC.set(0x8000, grounded);
        if (ScnRes_GetCrossFlagA_E5B8()) {
            this->field4EC.set(0x2000000);
        } else {
            this->field4EC.clear(0x2000000);
        }
        if (step.y < 0.0f && pos->y - targetY >= 0.1f && this->mVec3C0.y <= -15.0f) {
            setAnimHeight(0.95f * this->mVec3C0.y);
        }
        if (!grounded && this->field4EC.test(0x20000)) {
            // Just lost the ground: hold the actor for up to field536 frames.
            if (this->field4EC.test(0x200)) {
                if (!this->field4EC.test(0x800) || resolved.x || resolved.z) {
                    *pos = before;
                    this->field4EC.set(0x400);
                    this->field534 = 0;
                    grounded = true;
                } else if (before.y + step.y < pos->y) {
                    this->field534 = 0;
                    grounded = true;
                } else if (this->field534++ <= this->field536) {
                    grounded = true;
                } else {
                    this->field534 = this->field536 + 1;
                }
            } else if (this->field534++ <= this->field536) {
                grounded = true;
            } else {
                this->field534 = this->field536 + 1;
            }
        } else {
            this->field534 = 0;
        }
        if (this->mVec3C0.y > 0.0f) grounded = false;
    }

    if (ScnRes_GetCrossFlagB_E5C0()) {
        this->field4EC.set(0x80000000);
    } else {
        this->field4EC.clear(0x80000000);
    }
    if (!grounded && !this->field0C.test(0x10000)) {
        // Falling: field488 is the height the fall started at.
        if (this->field4EC.test(0x20000)) {
            startFall();
        }
        if (this->field488 < pos->y || this->mVec3B4.y - this->mVec3A8.y > 5.0f) {
            this->field488 = pos->y;
        } else if (this->field488 - pos->y >= 10.0f && !this->field0C.test(0x80)) {
            this->field4EC.set(0x100000);
            f32 fall = this->field488 - pos->y;
            if (fall >= 10.0f) {
                int damage = (int)fall / 10 * 20;
                if (damage >= 100) damage = 100;
                this->field532 = damage;
            }
        }
    } else {
        if (this->field4EC.test(0x40000)) {
            // Landed.
            if (!this->field0C.test(0x80)) {
                f32 fall = this->field488 - pos->y;
                if (fall >= 10.0f) {
                    if (!this->field4EC.test(2)) {
                        this->field4EC.set(0x90000);
                        this->field538 = 0;
                        int damage = (int)fall / 10 * 20;
                        if (damage >= 100) damage = 100;
                        this->field532 = damage;
                    } else if (this->field530.test(0x400) && fall >= 200.0f) {
                        if (cf::CfGameManager::getEventValue40(131) == 0) {
                            cf::CfGameManager::setEventManagerValue(131, 1);
                            cf::CfGameManager::queueEventId(131);
                        }
                    }
                }
            }
            this->field4EC.clear(0x40000);
        } else if (this->field4EC.test(0x80000)) {
            if (this->getAttachedAnimScale() > 0.0f && this->field538++ > 6) {
                this->field4EC.clear(0x80000);
            }
        }
        this->field488 = pos->y;
        this->field4EC.set(0x20000);
        if (this->field47C <= pos->y) this->field47C = pos->y;
    }
    if (this->field4EC.test(2)) {
        this->field4EC.clear(0x1D0000);
    }
    if (this->field4EC.test(0x4000) && this->mModel->mPolyShadow != 0) {
        // Drop the shadow onto the ground below.
        ml::CVec3 hit;
        ml::CVec3 normal;
        ml::CVec3 start = *pos + ml::CVec3(0.0f, 1.0f, 0.0f);
        ml::CVec3 end = *pos + ml::CVec3(0.0f, -3.0f, 0.0f);
        if (sEneColiProbe->walkReport(&hit, &normal, &start, &end)) {
            if (hit.y > this->mVec3E4.y - 0.05f) {
                this->mModel->mPolyShadow->setOffsetFrom(&ml::CVec3(hit));
                this->mModel->mPolyShadow->setFlag100(1);
            }
        }
    }
    return grounded;
}


// Actor-facing position/heading update: reads the +0x4E8 link's current
// position (CObjectParam_getSelfObjectId id gate, then findObjectById),
// diffs the action source's CfObject_getPosVector position vector against
// this object's position, and when the delta is non-trivial, orients the
// link toward the actor (CfObject_setMoveHeadAngle) with the heading from
// Atan2FIdx.
void cf::CActParamAnimGame::aimAtActorPos() {
    // The link is read again for every call.
    if (this->field4E8 == 0) return;
    if (this->field4E8->CObjectParam_getSelfObjectId() == 0) return;
    void* src = findObjectById((int)this->field4E8->CObjectParam_getSelfObjectId());
    if (src == 0) return;
    ml::CVec3 d = *((cf::CfObject*)src)->CfObject_getPosVector() - this->mVec3A8;
    if (d.isZero()) return;
    this->field0C.set(0x1000000);
    this->field4E8->CfObject_setMoveHeadAngle(nw4r::math::Atan2Rad(d.x, d.z));
}

// Forwards the +0x444 scalar to the +0xC4 virtual slot of the object at
// +0x4E8 (tail call; retail keeps no stack frame). Real virtual dispatch
// (CfObject_setMoveHeadAngle) so MWCC emits the r12 vtable load.
void cf::CActParamAnimGame::syncYawToLink() {
    cf::CfObject* region = field4E8;
    if (region == 0) return;
    f32 value = field444;
    region->CfObject_setMoveHeadAngle(value);
}

bool cf::CActParamAnimGame::pushYawToLink() {
    return mData.mSubA.mField00.test(0x800000) || mData.mSubB.mField00.test(0x800000);
}

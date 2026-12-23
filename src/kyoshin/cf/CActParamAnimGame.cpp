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
    field4EC = 0;
    field4F0 = 0;
    field530 = 0;
    initAnimState();
    field4E8 = link;
}

cf::CActParamAnimGame::CActParamAnimGame() {
    field4EC = 0;
    field4F0 = 0;
    field530 = 0;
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
    field0C |= 0x160;
    field4EC.set(1);
}

f32 simGetTvFadeConst();

// ScnRes_VertRayForward_E398's retail ABI passes two FP args (f1, f2) after the four GPR
// args; the header now owns the extern "C" decl (6 GPR+FP args), and the
// already-matched runBattleMove 4-arg call site casts to a 4-arg fn type.
// ScnRes_ResolveGroundHeight (11-arg; header-owned extern "C") cast helpers.
typedef u32 (*BD94CFn6)(void*, void*, u32, u32, u32, u32);

// Main per-frame actor update: resolves the ground/obstacle probes, runs the
// obstacle-scan loop (nearest/tallest hits), refreshes the facing vector, and
// feeds the move vec into the +0x3A0 chain. C-linkage retail symbol; called
// by func_8005D2C4. Goes through the absolute-offset view: the embedded base
// compiles 0x36C larger than retail, so direct member access shifts every
// displacement.
void cf::CActParamAnimGame::trackGroundAt() {
    this->field47C = -10000.0f;
    this->field0C &= ~0x800;
    this->field4AC = 0;
    this->vec520 = ml::CVec3::zero;

    if (this->field4EC.test(0x40)) {
        this->field4EC.clear(0x40);
    } else if (this->mData.mSubA.mField00 & 0x20) {
        // Ground contact already tracked: probe straight down, then commit.
        ml::CVec3 vecA(0.0f, 2.0f, 0.0f);
        ml::CVec3 vec220 = this->mVec3A8 + vecA;
        if (ScnRes_Notify5Ptr_E470(&vec220, &this->vec520, 0, 0, 0, -8.0f, 0.0f)) {
            ml::CVec3* obj = ScnRes_GetEntryHead2_E520(0);
            if (obj->y < 0.0f) {
                this->field4EC.set(0x20000000);
            } else {
                ml::CVec3 vec88 = this->mVec3A8 + this->vec520;
                this->field488 += this->vec520.y;
                setAnimSubPos(this, &vec88);
                if (this->mModel) scnImN4DynStop(static_cast<CScnItemModelNw4r*>(this->mModel), this->vec520);
            }
        }
        if ((this->field0C & 0x80) == 0) {
            if (this->field488 - this->mVec3A8.y > 5000.0f) {
                this->field4EC.set(0x80);
            }
        }
    } else {
        // Probe down; the f2-height path re-aims the actor when the probe
        // point lies beyond the facing half-plane.
        ml::CVec3 vecA(0.0f, 2.0f, 0.0f);
        ml::CVec3 vec214 = this->mVec3A8 + vecA;
        f32 localF = 0.0f;
        if (this->mAnimDir.x == 0.0f && this->mAnimDir.z == 0.0f) {
            if (ScnRes_Notify5Ptr_E470(&vec214, &this->vec520, &localF, 0, 0, -8.0f, 0.0f)) {
                ml::CVec3* obj = ScnRes_GetEntryHead2_E520(0);
                if (obj->y < 0.0f) {
                    this->field4EC.set(0x20000000);
                } else {
                    ml::CVec3 vec = this->mVec3A8 + this->vec520;
                    this->field488 += this->vec520.y;
                    setAnimSubPos(this, &vec);
                    if (localF != 0.0f) setTurnScale(this, localF + this->field444);
                    if (this->mModel) scnImN4DynStop(static_cast<CScnItemModelNw4r*>(this->mModel), this->vec520);
                }
            }
        } else {
            if (ScnRes_Notify5Ptr_E470(&vec214, &this->vec520, 0, 0, 0, -8.0f, 0.0f)) {
                ml::CVec3* obj = ScnRes_GetEntryHead2_E520(0);
                if (obj->y < 0.0f) {
                    this->field4EC.set(0x20000000);
                } else {
                    ml::CVec3 vec = this->mVec3A8 + this->vec520;
                    this->field488 += this->vec520.y;
                    setAnimSubPos(this, &vec);
                    if (this->mModel) scnImN4DynStop(static_cast<CScnItemModelNw4r*>(this->mModel), this->vec520);
                }
            }
        }
        this->field4EC.clear(0x40000);
    }

    {
        f32 f31v = 0.8f;
        ml::CVec3 vecA(0.0f, -30.0f, 0.0f);
        ml::CVec3 vec58 = this->mVec3A8 + vecA;
        this->mVec3E4 = vec58;
        ml::CVec3 vecB(0.0f, 13.0f, 0.0f);
        ml::CVec3 vec4C = this->mVec3A8 + vecB;
        ml::CVec3 vec124 = vec4C;
        int needDefault = 1;
        if (ScnRes_VertRayForward_E398(&vec124, -30.0f, 0.0f, 0xa04, 0, 1)) {
            int count = ScnRes_GetEntryCount_E4AC();
            f32 footY = 0.3f + this->mVec3A8.y;
            int lowerIdx = -1;
            f32 stepTopY = 0.01f + this->mVec3A8.y;
            int upperIdx = -1;
            f32 floorY = footY - 1000.0f;
            f32 stepHeight = 2.0f;
            int selIdx = -1;
            f32 ceilY = 10000.0f + footY;
            int refIdx = -1;
            f32 stepFloorY = footY - stepHeight;
            int secIdx = -1;
            f32 anyFloorY = floorY;
            int faceFlag;
            for (faceFlag = 0; faceFlag < count; faceFlag++) {
                ml::CVec3 vec208;
                ScnRes_CopyEntryHead(&vec208, faceFlag);
                if (ScnRes_EntryFlagThunk_E5A4(0x40000, faceFlag)) {
                    f32 y = vec208.y;
                    if (y >= stepTopY) {
                        if (ceilY > y) { ceilY = y; upperIdx = faceFlag; }
                    } else {
                        if (stepHeight + this->mVec3A8.y > y) {
                            if (stepFloorY < y) { stepFloorY = y; refIdx = faceFlag; }
                            if (anyFloorY < y) { anyFloorY = y; secIdx = faceFlag; }
                        }
                    }
                } else {
                    ml::CVec3* obj = ScnRes_GetEntryHead2_E520(faceFlag);
                    f32 y = vec208.y;
                    if (obj->y > 0.0f) {
                        if (footY > y) {
                            if (floorY < y) { floorY = y; lowerIdx = faceFlag; }
                            if (anyFloorY < y) { anyFloorY = y; secIdx = -1; }
                        }
                    } else {
                        if (stepTopY > y) {
                            if (floorY < y) { floorY = y; lowerIdx = faceFlag; }
                            if (anyFloorY < y) { anyFloorY = y; secIdx = -1; }
                        }
                    }
                }
            }
            if (lowerIdx != -1) {
                selIdx = lowerIdx;
                if (this->mVec3C0.y <= 0.0f) {
                    if (ml::math::abs(this->mVec3A8.y - floorY) <= 0.01f) {
                        if (!this->field4EC.test(4)) {
                            ml::CVec3 vec1fc;
                            if (ScnRes_FetchScaleRow_E53C((f32*)&vec1fc, (s32)lowerIdx)) {
                                f32 fr = (f32)CDeviceVI::getTargetFramerate();
                                vec1fc *= fr;
                                this->mAnimOffset = vec1fc;
                                needDefault = 0;
                            }
                        }
                    }
                }
                this->field47C = floorY;
            }
            if (upperIdx != -1) {
                faceFlag = 0;
                this->field4FC = ceilY;
                if (lowerIdx != -1) this->field4F8 = ceilY - floorY;
                selIdx = upperIdx;
                if (!this->field4EC.test(4)) {
                    ml::CVec3 vec1f0;
                    if (ScnRes_FetchScaleRow_E53C((f32*)&vec1f0, (s32)upperIdx)) {
                        f32 fr = (f32)CDeviceVI::getTargetFramerate();
                        vec1f0 *= fr;
                        this->mAnimOffset = vec1f0;
                        needDefault = 0;
                    }
                }
                if (this->field4F8 > this->field508) {
                    anyFloorY = 1.0f + this->mVec3A8.y;
                    int bandIdx = -1;
                    stepHeight = 1.3f + anyFloorY;
                    ceilY = -0.95f;
                    stepTopY = 0.0f;
                    int cand;
                    for (cand = 0; cand < count; cand++) {
                        if ((ScnRes_GetEntryHead2_E520(cand))->y < 0.0f
                            && (ScnRes_GetEntryHead2_E520(cand))->y >= ceilY) {
                            f32 g = (ScnRes_GetEntryPtr_E50C(cand))->y;
                            if (anyFloorY < g && stepHeight > g) { stepHeight = g; bandIdx = cand; }
                        }
                    }
                    if (bandIdx != -1) {
                        ml::CVec3 vec1e4;
                        ScnRes_CopyEntryMid(&vec1e4, bandIdx);
                        if (vec1e4.x * this->mAnimDir.x + vec1e4.z * this->mAnimDir.z <= 0.0f) {
                            ml::CVec3 vec1d8;
                            vec1d8.x = vec1e4.x;
                            vec1d8.y = 0.0f;
                            vec1d8.z = vec1e4.z;
                            f32 len2 = vec1d8.y * vec1d8.y + vec1d8.x * vec1d8.x + vec1d8.z * vec1d8.z;
                            if (len2 == 0.0f) {
                                vec1d8 = ml::CVec3::zero;
                            } else {
                                PSVECNormalize((const Vec*)&vec1d8, (Vec*)&vec1d8);
                            }
                            ml::CVec3 up(0.0f, 1.0f, 0.0f);
                            ml::CVec3 cross;
                            PSVECCrossProduct((const Vec*)&vec1d8, (const Vec*)&up, (Vec*)&cross);
                            f32 clen2 = cross.y * cross.y + cross.x * cross.x + cross.z * cross.z;
                            if (clen2 == 0.0f) {
                                cross = ml::CVec3::zero;
                            } else {
                                PSVECNormalize((const Vec*)&cross, (Vec*)&cross);
                            }
                            f32 dot = cross.x * this->mAnimDir.x + cross.z * this->mAnimDir.z;
                            f32 fz = 0.0f;
                            f32 fx = cross.x * dot;
                            f32 fz2 = cross.z * dot;
                            this->mAnimDir = ml::CVec3(fx, fz, fz2);
                            this->mAnimOffset = vec1d8;
                            faceFlag = 1;
                            needDefault = 0;
                        }
                    }
                }
            }
            if (selIdx != -1) {
                ml::CVec3* o = ScnRes_GetEntryPtr_E50C(selIdx);
                this->mVec3E4 = *o;
                ml::CVec3* o2 = ScnRes_GetEntryHead2_E520(selIdx);
                this->mVec3D8 = *o2;
                IScnPolyShadow* sub = this->mModel->mPolyShadow;
                if (sub != 0) {
                    ml::CVec3 vec;
                    vec.x = this->mVec3E4.x;
                    vec.y = this->mVec3E4.y;
                    vec.z = this->mVec3E4.z;
                    sub->setOffsetFrom(&vec);
                }
                if ((this->field4EC.test(0x20000000)) && faceFlag == 0) {
                    f32 dot = this->mVec3D8.x * this->mAnimDir.x + this->mVec3E4.z * this->mAnimDir.z;
                    if (dot <= 0.0f) {
                        ml::CVec3 v1c0(this->mVec3D8.x, 0.0f, this->mVec3E4.z);
                        ml::CVec3 up2(0.0f, 1.0f, 0.0f);
                        ml::CVec3 cross2;
                        PSVECCrossProduct((const Vec*)&v1c0, (const Vec*)&up2, (Vec*)&cross2);
                        f32 clen2b = cross2.y * cross2.y + cross2.x * cross2.x + cross2.z * cross2.z;
                        if (clen2b == 0.0f) {
                            cross2 = ml::CVec3::zero;
                        } else {
                            PSVECNormalize((const Vec*)&cross2, (Vec*)&cross2);
                        }
                        f32 dot2 = cross2.x * this->mAnimDir.x + cross2.z * this->mAnimDir.z;
                        f32 fz = 0.0f;
                        f32 fx = cross2.x * dot2;
                        f32 fz2 = cross2.z * dot2;
                        this->mAnimDir = ml::CVec3(fx, fz, fz2);
                    }
                }
                u32 local8 = 0;
                if (lowerIdx != -1) {
                    if (ScnRes_EntryFlagThunk_E5A4(0x10000, lowerIdx)) {
                        ScnRes_TableByteThunk_E5A8(&local8, 0x10000, lowerIdx, 0);
                    }
                } else if (upperIdx != -1) {
                    if (ScnRes_EntryFlagThunk_E5A4(0x10000, upperIdx)) {
                        ScnRes_TableByteThunk_E5A8(&local8, 0x10000, upperIdx, 0);
                    }
                }
                this->field4AC = local8;
                if (ScnRes_IsEntryValued_E604((int)selIdx)) {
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
                    f32 objY = (ScnRes_GetEntryPtr_E50C(refIdx))->y;
                    if (this->mVec3A8.y - objY <= 1.0f) {
                        this->field4EC.set(0x1000000);
                        ScnRes_TableByteThunk_E5A8(&local8, 0x20000, refIdx, 1);
                        this->field4B0 = local8;
                    }
                }
                if (ScnRes_EntryFlagThunk_E5A4(0x8000, selIdx)) {
                    this->field4EC.set(0x800000);
                } else {
                    this->field4EC.clear(0x800000);
                }
                if (ScnRes_EntryFlagThunk_E5A4(0x400, selIdx)) {
                    if ((this->field0C & 2) != 0 && (this->mData.mSubA.mField00 & 0x20) == 0) {
                        ml::CVec3 vec1a8;
                        ScnRes_CopyEntryMid(&vec1a8, selIdx);
                        ml::CVec3 vec19c = this->mAnimOffset;
                        f32 frameScale = this->field390 * CDeviceVI::getSecPerFrame();
                        ml::CVec3 tmp = this->mVec3C0 * frameScale;
                        ml::CVec3 vec190 = tmp;
                        vec190 += this->mAnimDir;
                        if (vec190.x || vec190.z) {
                            if (frameScale) frameScale = 1.0f / frameScale;
                            if (!(this->field0C & 0x200000)) {
                                vec19c += vec190 * (0.5f * frameScale);
                            } else {
                                vec19c += vec190 * (0.04f * frameScale);
                            }
                            f32 len2 = vec19c.x * vec19c.x + vec19c.z * vec19c.z;
                            if (len2 >= 4225.0f) {
                                f32 len = nw4r::math::FSqrt(len2);
                                f32 inv = 1.0f / len;
                                vec19c.x *= 48.0f * inv;
                                vec19c.z *= 48.0f * inv;
                            }
                            if (vec1a8.y <= 0.98f) {
                                f32 len2b = vec190.x * vec190.x + vec190.z * vec190.z;
                                f32 lenb = nw4r::math::FSqrt(len2b);
                                f32 invb = 1.0f / lenb;
                                f32 nvx = vec190.x * invb;
                                f32 nvz = vec190.z * invb;
                                f32 len2c = vec1a8.x * vec1a8.x + vec1a8.z * vec1a8.z;
                                f32 lenc = nw4r::math::FSqrt(len2c);
                                f32 invc = 1.0f / lenc;
                                f32 dot = nvz * (vec1a8.z * invc) + nvx * (vec1a8.x * invc);
                                if (dot < 0.0f) dot *= -0.5f;
                                dot *= 1.5f;
                                vec19c += ml::CVec3(vec1a8.x * dot, 0.0f, vec1a8.z * dot);
                            }
                            f31v = 0.99f;
                        } else {
                            f31v = 0.98f;
                            if (vec1a8.y <= f31v) {
                                vec19c.x += vec1a8.x * 1.5f;
                                vec19c.z += vec1a8.z * 1.5f;
                            }
                        }
                        this->mAnimOffset = vec19c;
                        this->field0C |= 0x30;
                    } else {
                        this->field0C &= ~0x40000;
                    }
                } else {
                    this->field0C &= ~0x40000;
                }
                if (secIdx != -1) {
                    this->field4EC.set(0x8000000);
                }
                if (this->field530.test(0x400)) {
                    if (this->mData.mSubA.mField00 & 0x20) {
                        ml::CVec3 diff = this->mVec3A8 - this->mVec3B4;
                        f32 len2 = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
                        if (len2 <= 64.0f) {
                            if (ScnRes_SegQueryForward_E348(&this->mVec3A8, &this->mVec3B4, 0, 0x4000, 0)) {
                                this->field4EC.set(0x80);
                            }
                        }
                    }
                }
                if (needDefault != 0) {
                    ml::CVec3 v = this->mAnimOffset * f31v;
                    this->mAnimOffset = v;
                }
            }
        }
    }
}




// Sets flag bits on the actor object: 0x160 in the +0xC word and bit 0 in
// the +0x4EC word (retail: two independent read-modify-write pairs).
void cf::CActParamAnimGame::applyFallMove() {
    this->shiftAnimPos();
    this->field394 = 0.75f;
    this->field398 = 0.09375f;
    if ((this->field0C & 0x100) == 0) {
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
        setAnimSubPos(this, &pos);
    }
    if ((this->field0C & 0x20) == 0) {
        this->steerAnimHead();
    }
    this->stopAnimMove();
    this->field0C &= ~0x80;
}

void cf::CActParamAnimGame::runBattleMove() {
    s32 moved = 0;
    u32 flags;
    f32 f28v = 0.0f;
    f32 f29v;
    f32 f31v;
    f32 f30v;
    ml::CVec3 pos;
    ml::CVec3 up;
    ml::CVec3 dir;
    ml::CVec3 up2;
    ml::CVec3 dir2;
    ml::CVec3 accel;
    ml::CVec3 target;
    ml::CVec3 dirM;

    this->field530.clear(0xC0);
    this->field52C = 0;
    this->field4EC.clear(0xC0000);
    this->field394 = 1.0f;
    this->field398 = 1.0f;
    this->mAnimOffset = ml::CVec3::zero;
    setAnimPosVec(this, &ml::CVec3::zero);
    this->shiftAnimPos();

    if ((this->field0C & 0x100) == 0 && this->mModel != 0) {
        moved = 1;
        flags = this->field530 | 0x800;
        this->field530 = (u16)flags;
        pos.x = this->mVec3A8.x;
        pos.y = this->mVec3A8.y;
        pos.z = this->mVec3A8.z;
        if ((flags & 0xC) != 0) {
            this->field530.set(0x80);
            if (this->field530.test(2)) {
                if (this->field530.test(4)) pos.y += 0.5f;
                if (this->field530.test(8)) {
                    pos.y -= 2.0f;
                    pos.x = this->vec514.x - 2.0f * nw4r::math::SinFIdx(40.743663f * this->field444);
                    pos.z = this->vec514.z - 2.0f * nw4r::math::CosFIdx(40.743663f * this->field444);
                }
                this->field530.clear(0xE);
            } else {
                {
                    f32 f31v = CDeviceVI::isTvFormatPal() ? 1.2f : 1.0f;
                    f32 f29v = simGetTvFadeConst();
                    f32 f30v = this->getAttachedAnimRate() - f29v;
                    f32 f29b = this->getAttachedAnimTime();
                    if (this->getAttachedAnimScale() * f31v + f29b >= f30v) {
                    } else {
                        this->field530.set(2);
                    }
                }
                moved = 0;
                pos.x += 0.1f * (this->vec514.x - pos.x);
                pos.z += 0.1f * (this->vec514.z - pos.z);
                {
                    dir = ml::CVec3(nw4r::math::SinFIdx(40.743663f * this->field444), 0.0f, nw4r::math::CosFIdx(40.743663f * this->field444));
                    up = pos + ((this->field530.test(4)) ? ml::CVec3(0.0f, 1.0f, 0.0f) : ml::CVec3(0.0f, -1.5f, 0.0f));
                    ml::CVec3 t3 = up + dir * 3.0f;
                    if (ScnRes_SegQueryForward_E348(&up, &t3, this->field4A8, 0, 0) != 0
                        && ScnRes_EntryFlagThunk_E5A4(8192, 0) != 0) {
                        ml::CVec3 v;
                        ScnRes_CopyEntryMid(&v, 0);
                        if (v.y <= ScnRes_slopeCos45) {
                            setTurnScale(this, 0.024543693f * nw4r::math::Atan2FIdx(-v.x, -v.z));
                        }
                    }
                }
            }
            if (this->field4E8 != 0) this->field4E8->mColi.SetPos(&pos);
            setAnimSubPos(this, &pos);
        } else if ((flags & 0x30) != 0) {
            up2 = pos + ml::CVec3(0.0f, 1.0f, 0.0f);
            dir2 = ml::CVec3(nw4r::math::SinFIdx(40.743663f * this->field444), 0.0f, nw4r::math::CosFIdx(40.743663f * this->field444));
            ml::CVec3 t3b = up2 + dir2 * 2.0f;
            if (ScnRes_SegQueryForward_E348(&up2, &t3b, this->field4A8, 0, 0) != 0
                && ScnRes_EntryFlagThunk_E5A4(8192, 0) != 0) {
                ml::CVec3 v;
                ScnRes_CopyEntryMid(&v, 0);
                if (v.y <= ScnRes_slopeCos45) {
                    setTurnScale(this, 0.024543693f * nw4r::math::Atan2FIdx(-v.x, -v.z));
                }
            }
            if (this->field530.test(0x20)) {
                pos.y += 0.1f * (this->vec514.y - pos.y);
                setAnimSubPos(this, &pos);
            }
            moved = 0;
        } else if (this->field530.test(0x100)) {
            f32 dx = this->vec514.x - pos.x;
            f32 dz = this->vec514.z - pos.z;
            if (dx * dx + dz * dz < 0.0001f) {
                this->field530.clear(0x100);
            } else {
                pos.x += 0.3f * dx;
                pos.z += 0.3f * dz;
                setAnimSubPos(this, &pos);
                moved = 0;
            }
        }
        if (this->field530.test(0x200)) {
            if (this->owner08->vfunc10() != 0 || this->isSpeedBelow() != 0) {
                this->field530.clear(0x200);
            } else {
                static f32 yawUpper = 60.0f * ml::deg2rad;
                static f32 yawLower = -60.0f * ml::deg2rad;
                f32 ang = this->owner08->mFieldC;
                if (!(ang <= yawUpper) || ang <= yawLower) {
                    this->field530.clear(0x200);
                }
            }
        }
        if (moved != 0) {

            f28v = 0.0f;
            accel = ml::CVec3(0.0f, 0.0f, 0.0f);
            if (!this->field530.test(0x200)) {
                f29v = this->owner08->mField14;
                if (f29v * this->field430 >= getAnimMinSpeed()) {
                    f28v = this->owner08->mField14 * this->field394;
                }
                f31v = f28v * (1000.0f * this->getAnimWalkKmh() / 3600.0f) * (this->field390 * CDeviceVI::getSecPerFrame());
                if (this->field530.test(0x400)) {
                    f32 a = this->owner08->mFieldC;
                    f30v = fabsf(f31v * nw4r::math::SinFIdx(40.743663f * a));
                    accel.y = f31v * nw4r::math::CosFIdx(40.743663f * a);
                    ml::CVec3 d2 = ml::CVec3(nw4r::math::SinFIdx(40.743663f * this->field444), 0.0f, nw4r::math::CosFIdx(40.743663f * this->field444));
                    ml::CVec3 d3 = ml::CVec3(nw4r::math::SinFIdx(40.743663f * this->field440), 0.0f, nw4r::math::CosFIdx(40.743663f * this->field440));
                    ml::CVec3 upv = ml::CVec3(0.0f, 1.0f, 0.0f);
                    ml::CVec3 cross;
                    PSVECCrossProduct((const Vec*)&d2, (const Vec*)&upv, (Vec*)&cross);
                    f32 len2 = cross.x * cross.x + cross.y * cross.y + cross.z * cross.z;
                    if (len2 == 0.0f) {
                        cross = ml::CVec3::zero;
                    } else {
                        PSVECNormalize((const Vec*)&cross, (Vec*)&cross);
                    }
                    f32 dot = nw4r::math::VEC3Dot((const nw4r::math::VEC3*)&cross, (const nw4r::math::VEC3*)&d3);
                    if (dot <= 0.0f) f30v = -f30v;
                    accel.x = cross.x * f30v;
                    accel.z = cross.z * f30v;
                } else {
                    accel.x = f31v * nw4r::math::SinFIdx(40.743663f * this->field440);
                    accel.z = f31v * nw4r::math::CosFIdx(40.743663f * this->field440);
                    ml::CVec3 d4 = ml::CVec3(nw4r::math::SinFIdx(40.743663f * this->field444), 0.0f, nw4r::math::CosFIdx(40.743663f * this->field444));
                    ml::CVec3 d5 = ml::CVec3(nw4r::math::SinFIdx(40.743663f * this->field440), 0.0f, nw4r::math::CosFIdx(40.743663f * this->field440));
                    f32 dot = nw4r::math::VEC3Dot((const nw4r::math::VEC3*)&d4, (const nw4r::math::VEC3*)&d5);
                    accel.y = f31v * dot;
                    f32 scale = 1.0f - fabsf(dot);
                    accel.x *= scale;
                    accel.z *= scale;
                }
            }
            {
                target.x = this->mVec3A8.x;
                target.y = this->mVec3A8.y;
                target.z = this->mVec3A8.z;
                dirM = ml::CVec3(nw4r::math::SinFIdx(40.743663f * this->field444), 0.0f, nw4r::math::CosFIdx(40.743663f * this->field444));
                moved = 1;
                u32 hit;
                if (!accel.x && !accel.y && !accel.z) {
                    ml::CVec3 tpd = target + dirM * 2.0f;
                    hit = ScnRes_SegQueryForward_E348(&target, &tpd, 0, 8192, 0) != 0;
                } else {
                    ml::CVec3 va = target + accel;
                    ml::CVec3 vb = dirM * 3.0f;
                    ml::CVec3 vc = va - dirM;
                    ml::CVec3 vd = vc + vb;
                    hit = ScnRes_SegQueryForward_E348(&vc, &vd, 0, 8192, 0) != 0;
                    if (hit == 0) {
                        ml::CVec3 t2 = target + dirM * 2.0f;
                        hit = ScnRes_SegQueryForward_E348(&target, &t2, 0, 8192, 0) != 0;
                    }
                }
                if (hit == 0) {
                    target += ml::CVec3(0.01f, 0.01f, 0.01f);
                    ml::CVec3 tpd = target + dirM * 2.0f;
                    hit = ScnRes_SegQueryForward_E348(&target, &tpd, 0, 8192, 0) != 0;
                }
                if (hit != 0) {
                    f32 nx;
                    f32 nz;
                    ml::CVec3 v;
                    ScnRes_CopyEntryMid(&v, 0);
                    if (!(v.y > ScnRes_slopeCos45)) {
                        nx = -v.x;
                        nz = -v.z;
                        f32 len2 = nx * nx + nz * nz;
                        f32 len = nw4r::math::FSqrt(len2);
                        if (len > 0.001f) {
                            nx *= 1.0f / len;
                            nz *= 1.0f / len;
                            nx = 0.3f * (nx - dirM.x) + dirM.x;
                            nz = 0.3f * (nz - dirM.z) + dirM.z;
                            len2 = nx * nx + nz * nz;
                            f32 lenb = nw4r::math::FSqrt(len2);
                            if (lenb) {
                                nx = nx / lenb;
                                nz = nz / lenb;
                            } else {
                                nx = -v.x;
                                nz = -v.z;
                            }
                        }
                        f28v = 0.024543693f * nw4r::math::Atan2FIdx(nx, nz);
                        setTurnScale(this, f28v);
                        dirM.x = nw4r::math::SinFIdx(40.743663f * f28v);
                        dirM.z = nw4r::math::CosFIdx(40.743663f * f28v);
                        if (accel.x || accel.y || accel.z) {
                            f32 f2v = 0.024543693f * nw4r::math::Atan2FIdx(accel.z * dirM.x - accel.x * dirM.z, accel.y);
                            static f32 quarterPi = ml::pi * 0.25f;
                            f32 p4 = quarterPi;
                            if (p4 >= f2v && f2v >= -p4) {
                                this->field52C = 1;
                            } else if (ml::pi - p4 <= f2v || f2v <= -(ml::pi - p4)) {
                                this->field52C = 2;
                            } else if (p4 < f2v && f2v < 3.0f * p4) {
                                this->field52C = 4;
                            } else if (-p4 > f2v && f2v > 3.0f * -p4) {
                                this->field52C = 3;
                            }
                        }
                        {
                            ml::CVec3 v2;
                            ScnRes_CopyEntryHead(&v2, 0);
                            f32 ddx = pos.y - v2.y;
                            f32 ddz = pos.x - v2.x;
                            if (ddx * ddx + ddz * ddz < 0.0064f) {
                                pos.x = v2.x - 0.08f * nx;
                                pos.z = v2.z - 0.08f * nz;
                            }
                        }
                        if (this->mData.mSubA.mField00 & 0x100) {
                            accel *= 0.2f;
                            ml::CVec3 v2;
                            ScnRes_CopyEntryHead(&v2, 0);
                            if (this->field4E8 != 0) {
                                ml::CVec3 out;
                                ml::CVec3 sum = v2 + accel;
                                this->field4E8->mColi.ResolveMoveDefault(&out, &sum);
                                accel += out;
                            }
                            {
                                ml::CVec3 target2;
                                target2.x = pos.x;
                                target2.y = pos.y + 0.1f;
                                target2.z = pos.z;
                                if (accel.x || accel.y || accel.z) {
                                    if (accel.x || accel.z) {
                                        ml::CVec3 v2c0 = ml::CVec3(accel.x, 0.0f, accel.z);
                                        f32 mag = PSVECMag((const Vec*)&v2c0);
                                        v2c0 *= 1.0f / mag * (0.4f + mag);
                                        ml::CVec3 tp = target2 + v2c0;
                                        if (ScnRes_SegQueryForward_E348(&target2, &tp, this->field4A8, 0, 0) != 0) {
                                            ScnRes_CopyEntryHead(&v2c0, 0);
                                            accel.x = v2c0.x - target2.x;
                                            accel.z = v2c0.z - target2.z;
                                        }
                                    }
                                    ((BD94CFn6)ScnRes_ResolveGroundHeight)(&target2, &accel, this->field4A8, 0, (this->field0C & 0x100) != 0, 0);  // DEBT(callcast): C symbol; this TU's retail calls omit the trailing FP args of the canonical 11-arg decl
                                }
                                target2.y += 0.9f;
                                if (ScnRes_VertRayForward_E398(&target2, 1.4f, 0.0f, this->field4A8, 0, 0) != 0) {
                                    ml::CVec3* e = ScnRes_GetEntryPtr_E50C(0);
                                    target2.y -= 1.4f - (e->y - target2.y);
                                }
                                {
                                    ml::CVec3 d2 = dirM * 2.0f;
                                    ml::CVec3 tmd = target2 - dirM;
                                    ml::CVec3 tpd = target2 + d2;
                                    u32 hit2 = ScnRes_SegQueryForward_E348(&tmd, &tpd, 0, 8192, 0) != 0;
                                    if (hit2 == 0) {
                                        target2 += ml::CVec3(0.01f, 0.01f, 0.01f);
                                        ml::CVec3 tmd2 = target2 - dirM;
                                        ml::CVec3 tpd2 = target2 + dirM * 2.0f;
                                        hit2 = ScnRes_SegQueryForward_E348(&tmd2, &tpd2, 0, 8192, 0) != 0;
                                    }
                                    if (hit2 != 0 && v.y <= ScnRes_slopeCos45) {
                                        ml::CVec3 v3;
                                        ScnRes_CopyEntryHead(&v3, 0);
                                        pos.x = v3.x - 0.08f * nx;
                                        pos.y = v3.y - 1.0f;
                                        pos.z = v3.z - 0.08f * nz;
                                        moved = 0;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            setAnimSubPos(this, &pos);
            if (moved != 0) {
                this->field530.clear(0x800);
                this->field4EC.set(0x40000);
                // startAnimSlot is declared in kyoshin/action/CActParamAnim.hpp
                // (CActParamAnim* first arg); cast the view pointer at the call site.
                startAnimSlot(this, 6, 0, -1, 0);
                setTurnScale(this, this->field444);
                {
                    ml::CVec3 zero2 = ml::CVec3(0.0f, 0.0f, 0.0f);
                    setAnimPosVec(this, &zero2);
                    ml::CVec3 d = ml::CVec3(0.2f * nw4r::math::SinFIdx(40.743663f * this->field444), 0.0f, 0.2f * nw4r::math::CosFIdx(40.743663f * this->field444));
                    pos = pos - d;
                    setAnimSubPos(this, &pos);
                }
            }
        }
    }
    this->field488 = this->field47C = this->mVec3A8.y;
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
        this->field0C &= ~0x80000;
        runBattleMove();
    } else {
        bool over = this->field4F8 > this->field508;
        if (over && (this->field0C & 0x10000) == 0) {
            // Air timer exceeded the fall timer: switch to falling state.
            this->field4EC.set(2);
            this->field0C &= ~0x80000;
            applyFallMove();
        } else {
            if (this->field530.test(0x30)) {
                this->field530.clear(0xA30);
                setAnimSubPos(this, &this->vec514);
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
                setAnimSubPos(this, &p);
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
        // Explicit bool keeps MWCC's dead mfcr/extrwi GT capture of the fcmpo.
        bool over = this->field4F8 > this->field508;
        if (over) goto fail;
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
    if ((mData.mSubA.mField00 & 0x20) && probeWallPair()) {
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
// The position call is retail's 4-arg setAnimSubPos(self, out, pos, delta).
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
    setAnimSubPos(this, &target);
    this->field4EC.set(0x40000);
    this->field0C &= ~0x80;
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
        if (ScnRes_SegQueryForward_E348(&(pos - facing), &(pos + facing * 2.0f), 0, 0x2000, 0) != 0) {
            ml::CVec3 hit;
            ScnRes_CopyEntryHead(&hit, 0);
            f32 dx = hit.x - pos.x;
            f32 dz = hit.z - pos.z;
            if (dx * dx + dz * dz < sStepContactRadius * sStepContactRadius) {
                ml::CVec3 norm;
                ScnRes_CopyEntryMid(&norm, 0);
                // The same ray with the region filter must meet the same point.
                if (ScnRes_SegQueryForward_E348(&(pos - facing), &(pos + facing * 2.0f), this->field4A8, 0, 0) != 0) {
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
        if (ScnRes_VertRayForward_E398(&dest, -2.0f, ScnRes_slopeCos45, this->field4A8, 0, 0) == 0) {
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
        if (ScnRes_VertRayForward_E398(&pos, 2.5f, 0.0f, this->field4A8, 0, 0) == 0) {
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
                        setAnimSubPos(this, &ahead);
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
                setAnimSubPos(this, &vec);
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
            if (ScnRes_SegQueryForward_E348(&(pos - facing), &(pos + facing * 2.0f), 0, 0x2000, 0) != 0) {
                pos = this->mVec3A8 + ml::CVec3(0.0f, 0.5f, 0.0f);
                if (ScnRes_SegQueryForward_E348(&(pos - facing), &(pos + facing * 2.0f), 0, 0x2000, 0) != 0) {
                    ml::CVec3 hit;
                    ScnRes_CopyEntryHead(&hit, 0);
                    f32 dx = hit.x - pos.x;
                    f32 dz = hit.z - pos.z;
                    if (dx * dx + dz * dz < sWallPairRadius * sWallPairRadius) {
                        ml::CVec3 norm;
                        ScnRes_CopyEntryMid(&norm, 0);
                        // The same ray with the region filter must meet the same point.
                        if (ScnRes_SegQueryForward_E348(&(pos - facing), &(pos + facing * 2.0f), this->field4A8, 0, 0) != 0) {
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

// Obstacle/facing update: adjusts the move vector against the linked
// region's probe results and refines it via the two scan loops, then runs
// the ground-follow / fallback logic. Returns a bool-ish status (r31).
int cf::CActParamAnimGame::initAnimBlendVectors(ml::CVec3* pos, ml::CVec3* move) {
    ml::CVec3 moveV(*move);
    ml::CVec3 v134(0.0f, 0.0f, 0.0f);
    int groundOk = 0;

    if (field4E8 != 0) {
        if (field4EC.test(0x8)) {
            if (move->x || move->y) {
                ml::CVec3 v128(*pos);
                ml::CVec3 v11c(*move);
                ml::CVec3 v110(0.0f, 0.0f, 0.0f);
                v128.y = field510;
                v11c.y = 0.0f;
                u16 saved = field4E8->mColi.mLevel;
                field4E8->mColi.mLevel = 0x1f4;
                field4E8->mColi.ResolveMove(&v128, &v11c, &v110);
                field4E8->mColi.mLevel = saved;
                if (v110.x || v110.z) {
                    v128.x += v110.x;
                    v128.z += v110.z;
                    v128.x -= pos->x;
                    v128.z -= pos->z;
                    f32 len2 = v128.x * v128.x + v128.z * v128.z;
                    if (len2 != 0.0f) {
                        f32 len2b = move->x * move->x + move->z * move->z;
                        if (len2b != 0.0f) {
                            f32 len = nw4r::math::FSqrt(len2);
                            f32 inv = 1.0f / len;
                            f32 nx = v128.x * inv;
                            f32 nz = v128.z * inv;
                            f32 lenb = nw4r::math::FSqrt(len2b);
                            f32 invb = 1.0f / lenb;
                            f32 dot = nz * (move->z * invb) + nx * (move->x * invb);
                            if (dot > 0.0f) {
                                move->x = move->x * dot;
                                move->z = move->z * dot;
                            } else {
                                move->x = 0.0f;
                                move->z = 0.0f;
                            }
                        }
                    }
                }
            }
        }
        if (field4E8->mColi.ResolveMove(&v134, pos, move)) {
            if (v134.y > 0.01f) {
                field47C = pos->y + v134.y;
                groundOk = 1;
            }
        } else {
            if (v134.y > 0.01f) {
                if (mVec3C0.y < 0.0f && mVec3C0.y <= -15.0f) {
                    setAnimHeight(mVec3C0.y * 0.95f);
                }
            }
        }
        if (v134.x || v134.y || v134.z) {
            field4EC.set(0x20000000);
        }
        moveV += v134;
    }

    if (field4EC.test(0x28)) {
        ml::CVec3 v38 = moveV * 1.5f;
        ml::CVec3 v8c = v38;
        ml::CVec3 v2c = *pos + v8c;
        ml::CVec3 v98 = v2c;
        ml::CVec3 v80(0.0f, 2.5f, 0.0f);
        ml::CVec3 v20 = v98 + v80;
        ml::CVec3 va4 = v20;
        if (ScnRes_VertRayForward_E398(&va4, -5.0f, ScnRes_slopeCos45, field4A8 & ~0x2000, 0, 1)) {
            if (field4EC.test(0x8)) {
                f32 f29v = -1e+06f;
                int topIdx = -1;
                f32 f31v = 0.0f;
                int idx;
                for (idx = 0; idx < ScnRes_GetEntryCount_E4AC(); idx++) {
                    if ((ScnRes_GetEntryHead2_E520(idx))->y >= f31v) {
                        if (f29v < (ScnRes_GetEntryPtr_E50C(idx))->y) {
                            f29v = (ScnRes_GetEntryPtr_E50C(idx))->y;
                            topIdx = idx;
                        }
                    }
                }
                if (topIdx >= 0) {
                    if (ScnRes_EntryFlagThunk_E5A4(0x40000, topIdx)) {
                        f32 f30v = f29v - 100.0f;
                        int alt;
                        for (alt = 0; alt < ScnRes_GetEntryCount_E4AC(); alt++) {
                            if (topIdx != alt) {
                                f32 g = (ScnRes_GetEntryPtr_E50C(alt))->y;
                                if (f29v > g && f30v < g) {
                                    f30v = (ScnRes_GetEntryPtr_E50C(alt))->y;
                                }
                            }
                        }
                        if (f29v - f30v > field508) {
                            moveV = ml::CVec3(0.0f, 0.0f, 0.0f);
                        }
                    }
                }
            } else {
                if (field4EC.test(0x20)) {
                    if (v134.x || v134.z) {
                        moveV = ml::CVec3::zero;
                    }
                }
            }
        }
    }

    if (field4EC.test(0x8)) {
        ml::CVec3 v104(*pos);
        ml::CVec3 vF8(moveV.x, 0.0f, moveV.z);
        v104.y = field510;
        ScnRes_ResolveGroundHeight(&v104, &vF8, field4A8, 0, (field0C & 0x10000) != 0, 1,
                                 field494, field490, -1.0f, ScnRes_slopeCos45, field484);
        field510 = v104.y;
        v104.x -= pos->x;
        v104.z -= pos->z;
        f32 len2 = v104.x * v104.x + v104.z * v104.z;
        if (len2 != 0.0f) {
            f32 len2b = moveV.x * moveV.x + moveV.z * moveV.z;
            if (len2b != 0.0f) {
                f32 len = nw4r::math::FSqrt(len2);
                f32 inv = 1.0f / len;
                f32 nx = v104.x * inv;
                f32 nz = v104.z * inv;
                f32 lenb = nw4r::math::FSqrt(len2b);
                f32 invb = 1.0f / lenb;
                f32 dot = nz * (moveV.z * invb) + nx * (moveV.x * invb);
                if (dot > 0.0f) {
                    moveV.x = moveV.x * dot;
                    moveV.z = moveV.z * dot;
                } else {
                    moveV.x = 0.0f;
                    moveV.z = 0.0f;
                }
            }
        } else {
            moveV.x = 0.0f;
            moveV.z = 0.0f;
        }
    }

    if (cf::CfGameManager::getQueuedFileEventCount() == 0x31) {
        if (field4E8 != 0 && (field4E8->unk64 & 4)) {
            if (PSVECMag((const Vec*)&moveV) > 0.2f) {
                f32 len2 = moveV.x * moveV.x + moveV.y * moveV.y + moveV.z * moveV.z;
                if (len2 == 0.0f) {
                    moveV = ml::CVec3::zero;
                } else {
                    PSVECNormalize((const Vec*)&moveV, (Vec*)&moveV);
                }
                moveV *= 0.2f;
            }
        }
    }

    if (field4EC.test(0x1000)) {
        field488 = pos->y;
        groundOk = 1;
        field4EC.clear(0x1000);
        ml::CVec3 zz(0.0f, 0.0f, 0.0f);
        setAnimPosVec(this, &zz);
    } else if (mData.mSubA.mField00 & 0x20) {
        f32 f31v = pos->y + moveV.y;
        f32 f29v;
        if (mVec3D8.y <= 0.9f) {
            f29v = -0.1f;
        } else if (mVec3D8.y <= 0.8f) {
            f29v = -0.15f;
        } else {
            f29v = -0.25f;
        }
        if (v134.y > 0.01f) f29v = 0.0f;
        if (field4EC.test(0x20000000)) {
            moveV.x = 0.0f;
            moveV.z = 0.0f;
        }
        if (field530.test(0x400)) {
            ScnRes_XCrossCbThunk_E628(1);
            groundOk = (groundOk | ScnRes_ResolveGroundHeight(pos, &moveV, field4A8, 0,
                        (field0C & 0x10000) != 0, 1,
                        field494, field490, f29v, ScnRes_slopeCos45, field484)) != 0;
            ScnRes_XCrossCbThunk_E628(0);
        } else {
            groundOk = (groundOk | ScnRes_ResolveGroundHeight(pos, &moveV, field4A8, 0,
                        (field0C & 0x10000) != 0, 1,
                        field494, field490, f29v, ScnRes_slopeCos45, field484)) != 0;
        }
        if (ScnRes_GetCrossFlagA_E5B8()) {
            field4EC.set(0x2000000);
            ml::CVec3 v68 = mVec3C0 * 0.99f;
            setAnimPosVec(this, &v68);
            if (0.98f + field464 < pos->y && 0.02f + f31v < pos->y) {
                if (move->x || move->z) {
                    ml::CVec3 vEC(move->x, 0.0f, move->z);
                    f32 clen2 = vEC.x * vEC.x + vEC.y * vEC.y + vEC.z * vEC.z;
                    if (clen2 == 0.0f) {
                        vEC = ml::CVec3::zero;
                    } else {
                        PSVECNormalize((const Vec*)&vEC, (Vec*)&vEC);
                    }
                    field0C |= 0x1000;
                    mGroundNormal = vEC;
                }
            }
        }
        if (moveV.y < 0.0f && pos->y - f31v <= 0.1f && mVec3C0.y <= -15.0f) {
            setAnimHeight(mVec3C0.y * 0.95f);
        }
        if (pos->y - field464 <= 1.5f && mVec3C0.y > 0.0f && !field4EC.test(0x1000000)) {
            groundOk = 0;
        }
        field534 = 0;
        if (field4EC.test(2)) groundOk = 1;
    } else {
        f32 f29v = pos->y + moveV.y;
        f32 f30v;
        if (field4EC.test(2)) {
            f30v = 0.0f;
            groundOk = 1;
        } else if (field0C & 0x10000) {
            f30v = 0.0f;
        } else {
            f32 len2 = move->x * move->x + move->z * move->z;
            if (len2 < 0.1024f) {
                f30v = -0.3f;
            } else {
                f32 len = nw4r::math::FSqrt(len2);
                f30v = -len;
                if (field0C & 0x200000) f30v *= 2.0f;
            }
        }
        if (v134.y > 0.01f) f30v = 0.0f;
        ml::CVec3 vE0 = *pos;
        if (field530.test(0x400)) {
            ScnRes_XCrossCbThunk_E628(1);
            groundOk = (groundOk | ScnRes_ResolveGroundHeight(pos, &moveV, field4A8, 0,
                        (field0C & 0x10000) != 0, 1,
                        field494, field490, f30v, ScnRes_slopeCos45, field484)) != 0;
            ScnRes_XCrossCbThunk_E628(0);
        } else {
            groundOk = (groundOk | ScnRes_ResolveGroundHeight(pos, &moveV, field4A8, 0,
                        (field0C & 0x10000) != 0, 1,
                        field494, field490, f30v, ScnRes_slopeCos45, field484)) != 0;
        }
        if (groundOk != 0) {
            field4EC.set(0x8000);
        } else {
            field4EC.clear(0x8000);
        }
        if (ScnRes_GetCrossFlagA_E5B8()) {
            field4EC.set(0x200000);
        } else {
            field4EC.clear(0x200000);
        }
        if (moveV.y < 0.0f && pos->y - f29v <= 0.1f && mVec3C0.y <= -15.0f) {
            setAnimHeight(mVec3C0.y * 0.95f);
        }
        if (groundOk == 0) {
            if (field4EC.test(0x40000)) {
                if (field4EC.test(0x1000)) {
                    if (field4EC.test(0x800)) {
                        if (!v134.x && !v134.z) {
                            if (vE0.y + moveV.y < pos->y) {
                                field534 = 0;
                                groundOk = 1;
                            } else {
                                s16 a = field534;
                                s16 b = field536;
                                field534 = a + 1;
                                if (a > b) {
                                    field534 = b + 1;
                                } else {
                                    groundOk = 1;
                                }
                            }
                        } else {
                            *pos = vE0;
                            field534 = 0;
                            field4EC.set(0x400);
                            groundOk = 1;
                        }
                    } else {
                        s16 a = field534;
                        s16 b = field536;
                        field534 = a + 1;
                        if (a > b) {
                            field534 = b + 1;
                        } else {
                            groundOk = 1;
                        }
                    }
                } else {
                    field534 = 0;
                }
            } else {
                field534 = 0;
            }
        } else {
            field534 = 0;
        }
        if (mVec3C0.y > 0.0f) groundOk = 0;
    }

    if (ScnRes_GetCrossFlagB_E5C0()) {
        field4EC.set(0x80000000);
    } else {
        field4EC.clear(0x80000000);
    }
    if (groundOk == 0) {
        if (!(field0C & 0x10000)) {
            if (field4EC.test(0x40000)) {
                field4EC = (field4EC & 0xFFF5FFFF) | 0x40000;
            }
            if (field488 < pos->y || mVec3B4.y - mVec3A8.y > 5.0f) {
                field488 = pos->y;
            } else {
                f32 d = field488 - pos->y;
                if (d > 10.0f || (field0C & 0x80)) {
                } else {
                    field4EC.set(0x100000);
                    if (field488 - pos->y <= 10.0f) {
                        int n = (int)(field488 - pos->y);
                        int q = n / 10;
                        int res = q * 20;
                        if (res >= 100) res = 100;
                        field532 = (u16)res;
                    }
                }
            }
        }
    } else {
        if (field4EC.test(0x40000)) {
            if (!(field0C & 0x80) && field488 - pos->y <= 10.0f) {
                if (field4EC.test(2)) {
                    if ((field530.test(0x400)) && field488 - pos->y <= 200.0f) {
                        if (cf::CfGameManager::getEventValue40(0x83) == 0) {
                            cf::CfGameManager::setEventManagerValue(0x83, 1);
                            cf::CfGameManager::queueEventId(0x83);
                        }
                    }
                } else {
                    int n = (int)(field488 - pos->y);
                    int q = n / 10;
                    int res = q * 20;
                    if (res >= 100) res = 100;
                    field532 = (u16)res;
                    field538 = 0;
                    field4EC.set(0x90000);
                }
            }
            field4EC.clear(0x40000);
        } else if (field4EC.test(0x80000)) {
            if (this->getAttachedAnimScale() > 0.0f) {
                s16 c = field538;
                field538 = c + 1;
                if (c > 6) field4EC.clear(0x80000);
            }
        }
    }
    field488 = pos->y;
    field4EC.set(0x20000);
    if (field47C <= pos->y) field47C = pos->y;
    if (field4EC.test(2)) {
        field4EC &= 0xFFE2FFFF;
    }
    if (field4EC.test(0x4000)) {
        if (mModel != 0) {
            IScnPolyShadow* sub = mModel->mPolyShadow;
            if (sub != 0) {
                ml::CVec3 v14 = *pos + ml::CVec3(0.0f, 1.0f, 0.0f);
                ml::CVec3 vBC = v14;
                ml::CVec3 v8 = *pos + ml::CVec3(0.0f, -3.0f, 0.0f);
                ml::CVec3 vB0 = v8;
                ml::CVec3 vD4;
                ml::CVec3 vC8;
if (sEneColiProbe->walkReport(&vD4, &vC8, &vBC, &vB0)) {
                    if (vD4.y > mVec3E4.y - 0.05f) {
                        ml::CVec3 v44 = vD4;
                        sub->setOffsetFrom(&v44);
                        sub->setFlag100(1);
                    }
                }
            }
        }
    }
    return groundOk;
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
    this->field0C |= 0x1000000;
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
    int v0 = mData.mSubA.mField00;
    bool f = false;
    if (((v0 & 0x800000) != 0) || ((mData.mSubB.mField00 & 0x800000) != 0))
        f = true;
    return f;
}

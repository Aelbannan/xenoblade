// CEffectObj: effect object construction, per-frame update and render passes.

#include "monolib/scn/CScn.hpp"
#include <harness_catalog.h>
#include "monolib/scn/code_804BD8E8.hpp"

#include <revolution/GX.h>
#include <revolution/os/OSFastCast.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/core/code_804DEDA8.hpp"
#include "monolib/effect/CERand.hpp"

#include "monolib/effect/code_804CC2B8.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"
#include "monolib/core/code_804F0258.hpp"
#include <revolution/MTX.h>
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

#include "monolib/effect/EffectScene.hpp"
#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/core/CSchedule.hpp"

// Object returned by CScn::findCamera: view matrix at +0xcc, depth scale at +0x1f0.
struct SceneViewObj {
    u8 pad_0x00[0xcc];
    Mtx field_0xcc;         // 0xcc view matrix
    u8 pad_0xfc[0x10c - 0xfc];
    f32 field_0x10c[2];     // 0x10c projection-center xy
    f32 field_0x114[2];     // 0x114 projection z reference
    u8 pad_0x11c[0x1f0 - 0x11c];
    f32 field_0x1f0;        // 0x1f0 depth scale
};

// Init blob (the `data` parameter of CEffectObj::Obj_Construct): two u16
// offsets into the resource base select the offset tables read for the entry
// pointers at 0xdc.
struct EffInitBlob {
    s16 field_0x00;          // 0x00
    s16 field_0x02;          // 0x02
    u16 field_0x04;          // 0x04
    u16 field_0x06;          // 0x06
    u8 field_0x08;           // 0x08 (2 flag bits -> flags1 bits 8-9)
    u8 pad_0x09[0x0d - 0x09];
    u8 field_0x0d;           // 0x0d
    u8 field_0x0e;           // 0x0e (bit -> flags1 bit 7)
    u8 field_0x0f;           // 0x0f (bit -> flags1 bit 6)
    u16 field_0x10;          // 0x10
    u16 field_0x12;          // 0x12
};

// u16 offset table read through the resolved p04/p06 pointers.
struct EffOffList {
    u16 field_0x00;          // 0x00
    u16 field_0x02;          // 0x02
    u16 field_0x04;          // 0x04
    u16 field_0x06;          // 0x06
    u16 field_0x08;          // 0x08
    u16 field_0x0a;          // 0x0a
    u16 field_0x0c;          // 0x0c
    u16 field_0x0e;          // 0x0e
    u16 field_0x10;          // 0x10
    u16 field_0x12;          // 0x12
    u16 field_0x14;          // 0x14
};
// Cross-TU imports.
extern "C" {

void cerandRandArc(ml::CVec3* out, const ml::CVec3* a, const ml::CVec3* b);
}

// Cross-TU imports + in-TU C-linkage declarations (retail symbol names -
// extern "C" keeps the unmangled reloc names; the definitions further down
// inherit this linkage so their symbols match the retail names).

// ScheduleList.cpp (C++ linkage).

extern "C" {

int CERot_RemapIndex(int val);

void EffObj_EmitUpdate(CEffectObj* obj, EffectScene* node, const Mtx* m1,
                   const Mtx* m2, const ml::CMat34* m3, const ml::CMat34* m4);

// Emission packet built by EffObj_EmitUpdate and passed to EffFxSetupSceneXforms as a
// SrcMtx (first 0x54 bytes: three vectors + one matrix); the trailing matrix
// is copied along but not part of SrcMtx.
struct EmitData {
    ml::CVec3 va;            // 0x00
    ml::CVec3 vb;            // 0x0c
    ml::CVec3 d;             // 0x18
    ml::CMat34 m3;           // 0x24
    ml::CMat34 m4;           // 0x54
};
}
void func_804D401C(EffectNode* a, f32 f);
CEffectObj* SchedFx_FetchByHandle(s16 handle);

// Defined in CETrailLight.cpp with C++ linkage.

// EffSys_InitRoot: effect-object initializer, run over every pool element.
// Clear the entry pointers (0xdc..0x11c), set the per-effect defaults (spawn
// timer, -1 pool slot / parent pair, rotation order 4), then chain-init the
// node head at 0x24 via tail call.
void CEffectObj::EffSys_InitRoot() {
    f32 f = 0.0f;
    u32 zero = 0;
    s16 neg = -1;
    u32 four = 4;
    this->mRangeTable = NULL;
    this->mExtraData = NULL;
    this->mAnimAData = NULL;
    this->mAnimAExt = NULL;
    this->mAnimBData = NULL;
    this->mSpawnData = NULL;
    this->mToneTable = NULL;
    this->mSplineData = NULL;
    this->mScalarData = NULL;
    this->mSampleData = NULL;
    this->mSlotsData = NULL;
    this->mQuadData = NULL;
    this->mPosDirData = NULL;
    this->mRandVecData = NULL;
    this->mColorData = NULL;
    this->mScaleData = NULL;
    this->flags1 = zero;
    this->mStartFrame = zero;
    this->mEndFrame = zero;
    this->mSpawnTimer = f;
    this->mPoolSlot = neg;
    this->mField20 = neg;
    this->mPriority = zero;
    this->mRotOrder = four;
    this->mNodeHead.EffFxInitNodeHead();
}

// EffRoot_InitDefaults: effect-object release. Releases the node chain head
// (0x24), clears the entry pointers (0xdc..0x11c), then resets the per-effect
// defaults (time 1.0, spawn timer 0, -1 pool slot / parent pair, cleared
// priority byte).
void CEffectObj::EffRoot_InitDefaults() {
    this->mNodeHead.EffFxReleaseNodeChain();
    this->mRangeTable = NULL;
    this->mExtraData = NULL;
    this->mAnimAData = NULL;
    this->mAnimAExt = NULL;
    this->mAnimBData = NULL;
    this->mSpawnData = NULL;
    this->mToneTable = NULL;
    this->mSplineData = NULL;
    this->mScalarData = NULL;
    this->mSampleData = NULL;
    this->mSlotsData = NULL;
    this->mQuadData = NULL;
    this->mPosDirData = NULL;
    this->mRandVecData = NULL;
    this->mColorData = NULL;
    this->mScaleData = NULL;
    this->flags1 = 0;
    this->mTime = 1.0f;
    this->mStartFrame = 0;
    this->mEndFrame = 0;
    this->mSpawnTimer = 0.0f;
    this->mPoolSlot = -1;
    this->mField20 = -1;
    this->mPriority = 0;
}

// CEffectObj::Obj_Construct: effect-object constructor. Resolves the u16
// offset tables selected by `data` against `base` into the entry pointers at
// 0xdc, binds the six embedded anim records (0x11c/0x14c/0x17c/0x194/0x1c4/
// 0x204), builds flags1 from the data byte fields plus the sign of `parent`,
// then wires the two scene links and the node head. Returns 1 on success, 0
// when the data is empty.
s32 CEffectObj::Obj_Construct(u8* base, const EffInitBlob* data, CSchedule* sched, s32 parent, u8 timerSlot) {
    if (data->field_0x04 == 0) return 0;
    if (data->field_0x06 == 0) return 0;
    const EffOffList* l04 = data->field_0x04 ? (const EffOffList*)(base + data->field_0x04) : 0;
    const EffOffList* l06 = data->field_0x06 ? (const EffOffList*)(base + data->field_0x06) : 0;

    u32 zero = 0;
    this->flags1 = (u16)zero;
    u16 f12 = data->field_0x12;
    u32 two = 2;
    u16 w = l06->field_0x14;
    u32 four = 4;
    f32 fA0 = 0.0f;
    f32 fA4 = 1.0f;
    s16 s0 = data->field_0x00;
    s16 s2 = data->field_0x02;
    u8 bD = data->field_0x0d;

    this->mType = w;
    this->mBlendMode = two;
    this->mTime = fA4;
    this->mFrameDelta = fA0;
    this->mStartFrame = s0;
    this->mEndFrame = s2;
    this->mSpawnTimer = fA0;
    this->mField20 = parent;
    this->mPriority = bD;
    this->mTimerSlot = timerSlot;
    this->mSchedule = sched;
    this->mRotOrder = four;
    this->mTexWrap0 = zero;
    this->mTexWrap1 = zero;
    this->mRangeTable = f12 ? (EffRangeTable*)(base + f12) : 0;
    this->mExtraData = data->field_0x10 ? base + data->field_0x10 : 0;

    this->mAnimAData = l04->field_0x00 ? base + l04->field_0x00 : 0;
    this->mAnimBData = l04->field_0x02 ? base + l04->field_0x02 : 0;
    this->mSpawnData = l04->field_0x04 ? base + l04->field_0x04 : 0;
    this->mToneTable = l06->field_0x00 ? (ToneTable*)(base + l06->field_0x00) : 0;
    this->mSplineData = l06->field_0x02 ? base + l06->field_0x02 : 0;
    this->mScalarData = l06->field_0x04 ? base + l06->field_0x04 : 0;
    this->mSampleData = l06->field_0x06 ? base + l06->field_0x06 : 0;
    this->mSlotsData = l06->field_0x0a ? base + l06->field_0x0a : 0;
    this->mPosDirData = l06->field_0x0c ? base + l06->field_0x0c : 0;
    this->mRandVecData = l06->field_0x0e ? base + l06->field_0x0e : 0;
    this->mColorData = l06->field_0x10 ? base + l06->field_0x10 : 0;
    this->mScaleData = l06->field_0x12 ? base + l06->field_0x12 : 0;

    u8* animA = this->mAnimAData;
    if (animA != 0) {
        u16 off = *(const u16*)(animA - 0xa);
        this->mAnimAExt = off ? base + off : 0;
    }
    u8* slots = this->mSlotsData;
    if (slots != 0) {
        u16 off = *(const u16*)(slots - 0x4);
        this->mQuadData = off ? base + off : 0;
    }

    this->mAnimA.InitVec28(this->mAnimAData);
    this->mAnimB.InitVec28B(this->mAnimBData);
    this->mSpawn.RerollSlots(this->mSpawnData);
    this->mRandVec.InitRand3Ch(this->mRandVecData);
    this->mPosDir.InitPosDir(this->mPosDirData, 0);
    this->mColor.InitColor10(this->mColorData);

    // Pack flags1: 0xC000 base plus sign/type/select bits from the blob via
    // rlwimi inserts (operand order mirrors retail).
    this->mObjFlags.mAlive = 1;
    this->mObjFlags.mActive = 1;
    this->mObjFlags.mSigned = (parent >= 0);
    this->mObjFlags.mSelect = data->field_0x08;
    this->mObjFlags.mBlob0E = data->field_0x0e;
    this->mObjFlags.mBlob0F = data->field_0x0f;
    s32 type = this->mType;
    if (type == 0xc || type == 4 || type == 5 || type == 6 || type == 7) {
        this->mObjFlags.mTypeSet = 1;
    } else {
        this->mObjFlags.mTypeSet = 0;
    }

    u8* animA2 = this->mAnimAData;
    if (animA2 != 0) {
        u32 v = animA2 ? animA2[-0x10] : 0;
        s32 b = (s32)v >= 0x10 && (s32)v <= 0x14;
        this->mObjFlags.mEmitType = b;
    }

    if (this->mType == 8) {
        this->mObjFlags.mSelect = 3;
    }

    this->mLink0.setup(sched,
                  this->mAnimAData ? this->mAnimAData[-0x10] : 0,
                  this->mAnimAData ? (const char*)(this->mAnimAData - 8) : 0,
                  this->mType == 0xe);
    this->mLink1.setup(sched,
                  this->mAnimBData ? this->mAnimBData[-0x10] : 0,
                  this->mAnimBData ? (const char*)(this->mAnimBData - 8) : 0,
                  this->mType == 0xe);

    u8* slots2 = this->mSlotsData;
    if (slots2 != 0) {
        this->mBlendMode = slots2[-1];
    }
    if (this->mBlendMode >= 6 && this->mBlendMode <= 10) {
        this->mObjFlags.mBit10 = 1;
    }
    if (this->mType == 1) {
        this->mBlendMode = 2;
    }
    if (this->mType == 6) {
        if (this->mStartFrame > 0) this->mEndFrame = this->mStartFrame + 1;
    }
    u8* posDir = this->mPosDirData;
    if (posDir != 0) {
        this->mRotOrder = CERot_RemapIndex(posDir ? posDir[-0x1c] : 2);
    }
    u8* quad = this->mQuadData;
    if (quad != 0) {
        this->mTexWrap0 = quad ? quad[-8] : 0;
        u8* quad2 = this->mQuadData;
        if (quad2 != 0) this->mTexWrap1 = quad2[-7];
    }
    this->mNodeHead.EffFxStoreNodeParams(sched, this);
    return 1;
}

// EffObj_Update: per-frame effect-object update. Refreshes the six bound
// anim records with the current lifetime value (delta), clears stale flags
// based on the field_0x08 bitmask / parent handle / lifetime, then when the
// 0x4000 flag is set runs the spawn loop: computes the remaining-duration
// count, spawns nodes via EffFxAppendChainNode, refreshes the 0x17c region and the
// per-node alpha position, advancing through EffFxStepNextNode.
// Spawn argument built on the stack for EffFxAppendChainNode.
struct SpawnArg {
    CSchedule* scene;
    CEffectObj* obj;
    u16 type;
    u8 b0;
};

// Identity-rotation test shared by both update paths: chained element-wise
// comparison of the object matrix against ml::CMat34::identity. Declaration
// order controls MWCC's flag->register assignment (same shape as
// EffObj_GetPriority). Kept inline: retail duplicates this block textually at both
// sites.
static inline s32 EffMtxNearIdentity(CEffectObj* eo) {
    s32 c11 = 0;
    s32 c1 = 0;
    s32 c2 = 0;
    s32 c3 = 0;
    s32 c4 = 0;
    s32 c5 = 0;
    s32 c6 = 0;
    s32 c7 = 0;
    s32 c8 = 0;
    s32 c9 = 0;
    s32 c10 = 0;

    c1 = ml::epsilon >= __fabs(eo->mLink0.mMtx.m[0][0] - ml::CMat34::identity.m[0][0]) &&
         ml::epsilon >= __fabs(eo->mLink0.mMtx.m[0][1] - ml::CMat34::identity.m[0][1]);
    if (c1 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[0][2] - ml::CMat34::identity.m[0][2])) c2 = 1;
    if (c2 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[0][3] - ml::CMat34::identity.m[0][3])) c3 = 1;
    if (c3 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[1][0] - ml::CMat34::identity.m[1][0])) c4 = 1;
    if (c4 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[1][1] - ml::CMat34::identity.m[1][1])) c5 = 1;
    if (c5 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[1][2] - ml::CMat34::identity.m[1][2])) c6 = 1;
    if (c6 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[1][3] - ml::CMat34::identity.m[1][3])) c7 = 1;
    if (c7 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[2][0] - ml::CMat34::identity.m[2][0])) c8 = 1;
    if (c8 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[2][1] - ml::CMat34::identity.m[2][1])) c9 = 1;
    if (c9 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[2][2] - ml::CMat34::identity.m[2][2])) c10 = 1;
    if (c10 && ml::epsilon >= __fabs(eo->mLink0.mMtx.m[2][3] - ml::CMat34::identity.m[2][3])) c11 = 1;
    return c11;
}

// Depth interpolation against the bound scene's projection center: ratio from
// entry f0, clamped/lerped between entries f2/f4 by the projected distance.
// Inline: retail duplicates it at both spawn paths.
static inline f32 EffDepthFactor(CEffectObj* obj, Vec* pos) {
    f32 factor = 1.0f;
    if (obj->mRangeTable == 0) {
        return factor;
    }
    SceneViewObj* view = (SceneViewObj*)obj->mSchedule->field_0x10->findCamera(-1);
    ml::CVec3 diff;
    diff.x = pos->x - view->field_0x10c[0];
    diff.y = pos->y - view->field_0x10c[1];
    diff.z = pos->z - view->field_0x114[0];
    f32 mag = PSVECMag((Vec*)&diff);
    EffRangeTable* dd = obj->mRangeTable;
    f32 v0 = (f32)dd->mPercent;
    f32 ratio = v0 / 100.0f;
    f32 v2 = (f32)dd->mFar;
    if (v2 <= mag) {
        factor = ratio;
    } else {
        f32 v1 = (f32)dd->mNear;
        if (v1 < mag) {
            factor = (1.0f - ratio) * (1.0f - (mag - v1) / (v2 - v1)) + ratio;
        }
    }
    return factor;
}

void CEffectObj::EffObj_Update(f32 delta) {

    if (this->mTime <= 1.0f) {
        this->EffSys_RebindSceneLinks(1, 0);
    }
    this->mFrameDelta = delta;
    if ((f32)delta <= 0.0f) {
        return;
    }

    if (this->mObjFlags.mActive) {
        // Stale-flag sweep for the 0x4000 bit.
        if (this->mSchedule->field_0x00.b6) {
            this->mObjFlags.mActive = 0;
        }
        if (!this->mObjFlags.mSigned) {
            if (this->mEndFrame > 0) {
                // Lifetime gate: clear once field_0x12 passes into the object lifetime.
                f32 t = (f32)this->mEndFrame;
                if (0.0f < t && t <= this->mTime) {
                    this->mObjFlags.mActive = 0;
                }
            }
            if (this->mSpawn.mFlags.mFinished) {
                if (this->mSpawn.mSlot0E == 0) {
                    this->mObjFlags.mActive = 0;
                }
            }
        } else {
            CEffectObj* parent = SchedFx_FetchByHandle(this->mField20);
            if (parent != 0 && !parent->mObjFlags.mAlive) {
                this->mObjFlags.mActive = 0;
            }
        }
    }
    if (!this->mObjFlags.mActive) {
        if (this->mNodeHead.mCount <= 0) {
            this->mObjFlags.mAlive = 0;
        }
    }

    if (!this->mObjFlags.mSigned) {
        // ---- main path (bit 0x1000 clear): refresh regions, then self-spawn ----
        s32 ok;
        if (this->mStartFrame <= 0) {
            ok = 1;
        } else if (this->mTime - 1.0f >= (f32)this->mStartFrame) {
            ok = 1;
        } else {
            ok = 0;
        }
        if (ok) {
            this->mAnimA.AdvanceVec28(this->mAnimAData,
                          this->mFrameDelta, this->mSchedule);
            this->mAnimB.AdvanceVec28B(this->mAnimBData,
                          this->mFrameDelta, this->mSchedule);
            this->mSpawn.AdvanceColor8(this->mSpawnData,
                          this->mFrameDelta, this->mSchedule);
            if (this->mRandVecData ? this->mRandVecData[-0x1c] : 0) {
                this->mRandVec.LerpVec24(this->mRandVecData,
                              this->mFrameDelta, this->mSchedule);
            }
            if (this->mPosDirData ? this->mPosDirData[-0x19] : 0) {
                this->mPosDir.AdvanceQuad(this->mPosDirData,
                              this->mFrameDelta, this->mSchedule);
            }
            if (this->mColorData ? this->mColorData[-0x18] : 0) {
                this->mColor.AdvanceColor10(this->mColorData,
                              this->mFrameDelta, this->mSchedule);
            }
        }

        if (!this->mObjFlags.mActive) {
            return;
        }
        if (this->mStartFrame > 0 && (f32)this->mStartFrame > this->mTime) {
            return;
        }
        if (this->mEndFrame > 0 && (f32)this->mEndFrame <= this->mTime) {
            return;
        }
        {
            // Burn-down of field_0x18; only spawn once it hits zero.
            f32 old = this->mSpawnTimer;
            if (!(old <= 0.0f)) {
                old = old - this->mFrameDelta;
                this->mSpawnTimer = old;
                if (!(old <= 0.0f)) {
                    return;
                }
            }
        }
        if (this->EffSys_RebindSceneLinks(0, 0) == 0) {
            return;
        }

        Vec pos;
        pos.x = this->mAnimA.mVecScale.x;
        pos.y = this->mAnimA.mVecScale.y;
        pos.z = this->mAnimA.mVecScale.z;
        if (!EffMtxNearIdentity(this)) {
            ml::CVec3 out;
            PSMTXMultVec(ml::CMat34::identity.mtx, &pos, (Vec*)&out);
            pos = *(Vec*)&out;
        }

        f32 factor = EffDepthFactor(this, &pos);

        s32 count = (s32)((f32)this->mSpawn.mSlot0C * delta);
        u8 mode = this->mAnimAData ? this->mAnimAData[-0xe] : 0;
        int isB = (mode == 7);
        for (u16 i = 0; i < (u16)count; i++) {
            SpawnArg arg;
            arg.scene = this->mSchedule;
            arg.obj = this;
            arg.type = (u16)-1;
            arg.b0 = 0;
            this->mNodeHead.EffFxAppendChainNode((const EffSrc3*)&arg);
            if (isB) {
                arg.b0 = 1;
                this->mNodeHead.EffFxAppendChainNode((const EffSrc3*)&arg);
            }
        }
        this->mSpawn.BlendFrameU16(this->mSpawnData);
        this->mSpawnTimer = (f32)this->mSpawn.mSlot0C;
    } else {
        // ---- alternate path (bit 0x1000 set): walk the parent effect's node chain ----
        if (!this->mObjFlags.mActive) {
            return;
        }
        CEffectObj* parent = SchedFx_FetchByHandle(this->mField20);
        EffectScene* node = parent->mNodeHead.EffFxFetchHeadNode();
        while (node != 0) {
            s16 idx = this->mStartFrame;
            f32 nt = node->field_0x10;
            int go = 1;
            if (idx == -1) {
                go = ((node->field_0x06 >> 6) & 1);
            } else {
                if (!(node->field_0x06 & 0x8000)) {
                    go = 0;
                } else if (idx > 0 && nt < (f32)idx) {
                    go = 0;
                } else if (this->mEndFrame > 0 && (f32)this->mEndFrame > nt) {
                    go = 0;
                } else {
                    // Per-node spawn-timer slot burn-down (f32 slot mTimerSlot of the node).
                    f32* slot = &((f32*)node)[this->mTimerSlot];
                    f32 nv = *slot;
                    if (0.0f < nv) {
                        nv = nv - this->mFrameDelta;
                        *slot = nv;
                        if (0.0f < nv) {
                            go = 0;
                        }
                    }
                }
            }
            if (go) {
                f32 d = nt - 1.0f;
                this->mAnimA.mField00 = d;
                this->mAnimA.AdvanceVec28(this->mAnimAData,
                              1.0f, this->mSchedule);
                this->mAnimB.mField00 = d;
                this->mAnimB.AdvanceVec28B(this->mAnimBData,
                              1.0f, this->mSchedule);
                this->mSpawn.mField00 = d;
                this->mSpawn.AdvanceColor8(this->mSpawnData,
                              1.0f, this->mSchedule);
                if (this->mRandVecData ? this->mRandVecData[-0x1c] : 0) {
                    this->mRandVec.mField00 = d;
                    this->mRandVec.LerpVec24(this->mRandVecData,
                                  1.0f, this->mSchedule);
                }
                if (this->mPosDirData ? this->mPosDirData[-0x19] : 0) {
                    this->mPosDir.mField00 = d;
                    this->mPosDir.AdvanceQuad(this->mPosDirData,
                                  1.0f, this->mSchedule);
                }
                if (this->mColorData ? this->mColorData[-0x18] : 0) {
                    this->mColor.mField00 = d;
                    this->mColor.AdvanceColor10(this->mColorData,
                                  1.0f, this->mSchedule);
                }
                if (this->EffSys_RebindSceneLinks(1, node) != 0) {
                    Vec pos;
                    pos.x = this->mAnimA.mVecScale.x;
                    pos.y = this->mAnimA.mVecScale.y;
                    pos.z = this->mAnimA.mVecScale.z;
                    if (!EffMtxNearIdentity(this)) {
                        ml::CVec3 out;
                        PSMTXMultVec(ml::CMat34::identity.mtx, &pos, (Vec*)&out);
                        pos = *(Vec*)&out;
                    }

                    f32 factor = EffDepthFactor(this, &pos);

                    s32 count = (s32)((f32)this->mSpawn.mSlot0C * factor);
                    u8 mode = this->mAnimAData ? this->mAnimAData[-0xe] : 0;
                    int isB = (mode == 7);
                    for (u16 i = 0; i < (u16)count; i++) {
                        SpawnArg arg;
                        arg.scene = this->mSchedule;
                        arg.obj = this;
                        arg.type = (u16)node->mIndex;
                        arg.b0 = 0;
                        this->mNodeHead.EffFxAppendChainNode((const EffSrc3*)&arg);
                        if (isB) {
                            arg.b0 = 1;
                            this->mNodeHead.EffFxAppendChainNode((const EffSrc3*)&arg);
                        }
                    }
                    this->mSpawn.BlendFrameU16(this->mSpawnData);
                    ((f32*)node)[this->mTimerSlot] = (f32)this->mSpawn.mSlot0C;
                }
            }
            node = parent->mNodeHead.EffFxStepNextNode();
        }
    }
}

// Build one emission transform pair for the 0x64 (anchor 0x140, position
// 0x128) or 0xac (anchor 0x170, vector 0x158) matrices: negate the anchor
// column, build a matrix with CERotEulerOrder, add the (optionally scaled)
// position, then concatenate. When the bound scene's 0x800 flag is clear the
// scaled variant is just a copy of the unscaled result.
// NOTE: deliberately NOT a helper - retail duplicates this block textually at
// four sites so each instance owns distinct stack slots.
#define EFF_BUILD_PAIR(emMain, emAlt, mtxObj, anchorSrc, addSrc) \
    { \
        Vec neg; \
        ml::CMat34 anchor; \
        neg.x = -(anchorSrc).x; \
        neg.y = -(anchorSrc).y; \
        neg.z = -(anchorSrc).z; \
        CERotEulerOrder(&anchor.mtx, &neg, this->mRotOrder); \
        (emMain) = anchor; \
        (emMain).m[0][3] += (addSrc).x; \
        (emMain).m[1][3] += (addSrc).y; \
        (emMain).m[2][3] += (addSrc).z; \
        ml::CMat34 tmp; \
        PSMTXConcat((mtxObj).mtx, (emMain).mtx, tmp.mtx); \
        (emMain) = tmp; \
        if (!this->mSchedule->field_0x00.b11) { \
            (emAlt) = (emMain); \
        } else { \
            (emAlt) = anchor; \
            (emAlt).m[0][3] += (addSrc).x * this->mSchedule->mScale.x; \
            (emAlt).m[1][3] += (addSrc).y * this->mSchedule->mScale.y; \
            (emAlt).m[2][3] += (addSrc).z * this->mSchedule->mScale.z; \
            ml::CMat34 tmp2; \
            PSMTXConcat((mtxObj).mtx, (emAlt).mtx, tmp2.mtx); \
            (emAlt) = tmp2; \
        } \
    }

// EffSys_AdvanceChain: advance the per-effect node chain head (0x24) using the
// accumulated frame fraction at 0x14.
void CEffectObj::EffSys_AdvanceChain() {
    func_804D401C(&this->mNodeHead, this->mFrameDelta);
}

// EffFrame_Update: per-frame effect-object update. When the lifetime (0x2e) is
// positive, builds the two emission transforms (negated anchor columns via
// CERotEulerOrder, position added, concatenated with the 0x64/0xac matrices;
// optionally rescaled by the bound scene's 0x34 factors) once up front and
// again per node inside the chain walk, calling EffObj_EmitUpdate and folding the
// resulting matrices back into each node.
void CEffectObj::EffFrame_Update() {
    f32 cZero;
    if (this->mNodeHead.mCount <= 0) return;
    s32 ok = 0;

    ml::CMat34 em68;            // transform pair 1: main / scaled
    ml::CMat34 em98;
    ml::CMat34 emC8;            // transform pair 2
    ml::CMat34 emF8;

    if (!this->mObjFlags.mSigned) {
        cZero = 1.0f;
        if (this->EffSys_RebindSceneLinks(this->mTime <= cZero, 0) != 0) {
            // Emission transform 1: negated 0x140 anchor + position 0x128,
            // concatenated with the 0x64 matrix.
            EFF_BUILD_PAIR(em98, em68, this->mLink0.mMtx, this->mAnimA.mVecColor, this->mAnimA.mVecScale)
            // Emission transform 2: negated 0x170 anchor + vector 0x158 with
            // the 0xac matrix.
            EFF_BUILD_PAIR(emF8, emC8, this->mLink1.mMtx, this->mAnimB.mVecColor, this->mAnimB.mVecScale)
            ok = 1;
        }
    }

    EffectScene* node = this->mNodeHead.EffFxFetchHeadNode();
    while (node != 0) {
        if (!this->mObjFlags.mSigned) {
            s32 ok2;
            if (node->field_0x04 >= 0) {
                // Node references another effect node by index: both must be
                // active before the emission update runs for this node.
                EffectScene* ref = SchedNode_FetchByIndex(node->field_0x04);
                if (ref == 0 || ref->mIndex < 0) {
                    ok2 = 0;
                } else {
                    ok2 = this->EffSys_RebindSceneLinks(1, ref);
                }
            } else {
                ok2 = this->EffSys_RebindSceneLinks(this->mTime <= cZero, 0);
            }
            if (ok2) {
                // Per-node rebuild of both emission transforms (same shape as
                // the pre-loop build).
                EFF_BUILD_PAIR(em98, em68, this->mLink0.mMtx, this->mAnimA.mVecColor, this->mAnimA.mVecScale)
                EFF_BUILD_PAIR(emF8, emC8, this->mLink1.mMtx, this->mAnimB.mVecColor, this->mAnimB.mVecScale)
                ok = 1;
            }
        }
        if (ok != 0) {
            if (((node->field_0x06 >> 11) & 1) == 0) {
                EffObj_EmitUpdate(this, node,
                              &em68.mtx, &emC8.mtx, &em98,
                              &emF8);
            }
            // Fold the emission transforms back into the node's two matrix
            // slots: wide (whole-matrix) copies for effect types 9-11, else
            // sparse copies of the translation column (slot A) and the 3x3
            // rotation block (slot A again).
            EffectScene* sink = node;
            u32 fl = this->mObjFlags.mSelect;
            if (fl != 0) {
                if ((u32)(this->mType - 9) <= 2) {
                    if ((fl & 1) != 0) sink->field_0x130 = em98;
                    if ((fl & 2) != 0) sink->field_0x160 = emF8;
                } else {
                    if ((fl & 1) != 0) {
                        sink->field_0x130.m[0][3] = em98.m[0][3];
                        sink->field_0x130.m[1][3] = em98.m[1][3];
                        sink->field_0x130.m[2][3] = em98.m[2][3];
                    }
                    if ((fl & 2) != 0) {
                        sink->field_0x130.m[0][0] = emF8.m[0][0];
                        sink->field_0x130.m[0][1] = emF8.m[0][1];
                        sink->field_0x130.m[0][2] = emF8.m[0][2];
                        sink->field_0x130.m[1][0] = emF8.m[1][0];
                        sink->field_0x130.m[1][1] = emF8.m[1][1];
                        sink->field_0x130.m[1][2] = emF8.m[1][2];
                        sink->field_0x130.m[2][0] = emF8.m[2][0];
                        sink->field_0x130.m[2][1] = emF8.m[2][1];
                        sink->field_0x130.m[2][2] = emF8.m[2][2];
                    }
                }
            }
        }
        ((EffectScene*)node)->EffFxSceneTickDispatch();
        node = this->mNodeHead.EffFxStepNextNode();
    }
}

void CEffectObj::EffObj_StepNode() {
    this->mNodeHead.EffFxProcessNodeChain();
    this->mTime += this->mFrameDelta;
}

// EffSys_RebindSceneLinks: update both scene-bind links (0x4c and 0x94) for a scene
// change. The per-link state is a flag byte 0xd before the bound entry
// blob (mAnimAData / mAnimBData): forced to 3 when `force` is set, bit 1 selects CLytBind::refreshMatrix, bit 0 selects CLytBind::refreshTrans, and
// a non-positive mFrameDelta clears the second link's state. Returns 1 when
// both links resolve.
// node is the pooled chain element whose matrix the CLytBind refresh helpers read (cf. EffFxAccumSubObjDir in code_804CC2B8.cpp).
s32 CEffectObj::EffSys_RebindSceneLinks(u32 force, EffectScene* node) {
    s32 state;
    u8* bound = this->mAnimAData;
    if (bound != 0) {
        state = bound[-0xd];
    } else {
        state = 0;
    }
    if (force != 0) state = 3;
    this->mLink0.refreshPlayer();
    if (state & 2) this->mLink0.refreshMatrix(node);
    if (state & 1) this->mLink0.refreshTrans(node);

    bound = this->mAnimBData;
    if (bound != 0) {
        state = bound[-0xd];
    } else {
        state = 0;
    }
    if (this->mFrameDelta <= 0.0f) state = 0;
    if (force != 0) state = 3;
    this->mLink1.refreshPlayer();
    if (state & 2) this->mLink1.refreshMatrix(node);
    if (state & 1) this->mLink1.refreshTrans(node);

    s32 result = 0;
    if (this->mLink0.canResolveTarget() && this->mLink1.canResolveTarget()) {
        result = 1;
    }
    return result;
}

// EffObj_EmitUpdate: effect-object emission update. When the scene node index is
// valid, refreshes the six anim records with (nodeTime - 1.0), then
// emits two emission vectors (mode/scale from the anim A/B entry headers), builds a
// direction vector (either the difference of the two matrix translations or
// of the emission vectors), normalizes it, and hands the packet to
// EffFxSetupSceneXforms.
void EffObj_EmitUpdate(CEffectObj* obj, EffectScene* node, const Mtx* m1,
                   const Mtx* m2, const ml::CMat34* m3, const ml::CMat34* m4) {
    f32 f31;
    if (node->field_0x04 >= 0) {
        EffectScene* ref = SchedNode_FetchByIndex(node->field_0x04);
        if (ref == 0) return;
        f31 = ref->field_0x10;
        obj->mAnimA.mField00 = f31 - 1.0f;
        obj->mAnimA.AdvanceVec28(obj->mAnimAData, 0.0f, obj->mSchedule);
        obj->mAnimB.mField00 = f31 - 1.0f;
        obj->mAnimB.AdvanceVec28B(obj->mAnimBData, 0.0f, obj->mSchedule);
        obj->mSpawn.mField00 = f31 - 1.0f;
        obj->mSpawn.AdvanceColor8(obj->mSpawnData, 0.0f, obj->mSchedule);
        if ((obj->mRandVecData ? obj->mRandVecData[-0x1c] : 0) != 0) {
            obj->mRandVec.mField00 = f31 - 1.0f;
            obj->mRandVec.LerpVec24(obj->mRandVecData, 0.0f, obj->mSchedule);
        }
        if ((obj->mPosDirData ? obj->mPosDirData[-0x19] : 0) != 0) {
            obj->mPosDir.mField00 = f31 - 1.0f;
            obj->mPosDir.AdvanceQuad(obj->mPosDirData, 0.0f, obj->mSchedule);
        }
        if ((obj->mColorData ? obj->mColorData[-0x18] : 0) != 0) {
            obj->mColor.mField00 = f31 - 1.0f;
            obj->mColor.AdvanceColor10(obj->mColorData, 0.0f, obj->mSchedule);
        }
    }

    EmitData data;
    u32 isE = (obj->mType == 0xe);
    u8* animA = obj->mAnimAData;
    u32 mode1 = animA ? animA[-0xe] : 0;
    u32 scale1 = animA ? *(const u16*)(animA - 0xc) : 100;
    ml::CVec3 out1;
    obj->PickEmitVec(&out1, mode1, scale1, &obj->mAnimA.mVecPos, &obj->mSchedule->mScale);
    Vec tmp1;
    PSMTXMultVec(&(*m1)[0], (const Vec*)&out1, &tmp1);
    data.va = ml::CVec3(tmp1.x, tmp1.y, tmp1.z);
    if (isE) {
        if (mode1 != 0) {
            f31 = obj->mAnimA.mVecPos.y;
        } else {
            f31 = 2.0f * out1.y;
        }
        if (ScnRes_VertRayForward_E398((Vec*)&data.va, -f31, 0.0f, 0x4801, 0, 0) != 0) {
            ScnRes_CopyEntryHead(&data.va, 0);
        } else {
            data.va.y -= f31;
        }
    }
    u8* animB = obj->mAnimBData;
    u32 mode2 = animB ? animB[-0xe] : 0;
    u32 scale2 = animB ? *(const u16*)(animB - 0xc) : 100;
    ml::CVec3 out2;
    obj->PickEmitVec(&out2, mode2, scale2, &obj->mAnimB.mVecPos, &obj->mSchedule->mScale);
    Vec tmp2;
    PSMTXMultVec(&(*m2)[0], (const Vec*)&out2, &tmp2);
    data.vb = ml::CVec3(tmp2.x, tmp2.y, tmp2.z);
    u32 emode = obj->mAnimBData ? obj->mAnimBData[-0xe] : 0;
    if (emode == 1) {
        ml::CVec3 a((*m1)[0][3], (*m1)[1][3], (*m1)[2][3]);
        ml::CVec3 b((*m2)[0][3], (*m2)[1][3], (*m2)[2][3]);
        data.d = b - a;
    } else {
        data.d = data.vb - data.va;
    }
    u32 bxy = (__fabs(data.d.x) <= ml::epsilon) && (__fabs(data.d.y) <= ml::epsilon);
    if (bxy && (__fabs(data.d.z) <= ml::epsilon)) {
    } else if (data.d.x * data.d.x + data.d.y * data.d.y + data.d.z * data.d.z == 0.0f) {
        data.d = ml::CVec3::zero;
    } else {
        PSVECNormalize((const Vec*)&data.d, (Vec*)&data.d);
    }
    data.m3 = *m3;
    data.m4 = *m4;
    ((EffectScene*)node)->EffFxSetupSceneXforms((const SrcMtx*)&data);
}

// EffType_PickEmitVec: fill `out` with a random emission vector selected by `mode`
// (7/1 = zero, 0 = direction, 2 = box, 4 = arc, 3 = cylinder). The radius
// (1.0 - r6/maxScale) is computed up front and stays in f1 as the 4th
// argument of the 4-arg callees (cerandRandArc ignores it). When the object
// type is 0xe the y component is post-processed.
void CEffectObj::PickEmitVec(ml::CVec3* out, s32 mode, s32 emitScale, const ml::CVec3* in, const ml::CVec3* refPos) {
    f32 radius = 1.0f - emitScale / 100.0f;
    switch (mode) {
    case 7:
    case 1:
        *out = ml::CVec3::zero;
        break;
    case 0:
        cerandRandDir(out, in, refPos, radius);
        if (this->mType == 0xe) out->y = __fabs(out->y);
        break;
    case 2:
        cerandRandBox(out, in, refPos, radius);
        if (this->mType == 0xe) out->y = (f32)__fabs(in->y) / 2.0f;
        break;
    case 4:
        cerandRandArc(out, in, refPos);
        break;
    case 3:
        cerandRandCylinder(out, in, refPos, radius);
        if (this->mType == 0xe) out->y = (f32)__fabs(in->y) / 2.0f;
        break;
    }
}

// EffRender_PassBase: bind-linked render pass. Runs only when both CLytBind links
// resolve and flags1 has bits 5, 10 and 11 all clear.
void CEffectObj::EffRender_PassBase() {
    if (!this->mLink0.canResolveTarget()) return;
    if (!this->mLink1.canResolveTarget()) return;
    u16 flags = this->flags1;
    if (this->mObjFlags.mBit10) return;
    if (this->mObjFlags.mTypeSet) return;
    if (this->mObjFlags.mEmitType) return;
    this->mNodeHead.renderDispatch(this->mSchedule->field_0x0c);
}

// EffRender_PassNoHide: bind-linked render pass. Requires both links, bits 5 and 10
// of flags1 clear and bit 11 set; skips the render when bit 7 is set on
// either the effect or its owning schedule.
void CEffectObj::EffRender_PassNoHide() {
    if (!this->mLink0.canResolveTarget()) return;
    if (!this->mLink1.canResolveTarget()) return;
    u16 flags = this->flags1;
    if (this->mObjFlags.mBit10) return;
    if (this->mObjFlags.mTypeSet) return;
    if (!this->mObjFlags.mEmitType) return;
    u32 hide = this->mObjFlags.mBlob0E || this->mSchedule->field_0x00.b7;
    if (hide != 0) return;
    this->mNodeHead.renderDispatch(this->mSchedule->field_0x0c);
}

// EffRender_PassFlag5: bind-linked render pass. Runs when both links resolve and
// flags1 has bit 5 set and bit 10 clear.
void CEffectObj::EffRender_PassFlag5() {
    if (!this->mLink0.canResolveTarget()) return;
    if (!this->mLink1.canResolveTarget()) return;
    u16 flags = this->flags1;
    if (this->mObjFlags.mBit10) return;
    if (!this->mObjFlags.mTypeSet) return;
    this->mNodeHead.renderDispatch(this->mSchedule->field_0x0c);
}

// EffRender_PassHideSet: mirror of EffRender_PassNoHide - render only when the bit-7 hide
// flag is clear on both the effect and its owning schedule.
void CEffectObj::EffRender_PassHideSet() {
    if (!this->mLink0.canResolveTarget()) return;
    if (!this->mLink1.canResolveTarget()) return;
    u16 flags = this->flags1;
    if (this->mObjFlags.mBit10) return;
    if (this->mObjFlags.mTypeSet) return;
    if (!this->mObjFlags.mEmitType) return;
    u32 hide = this->mObjFlags.mBlob0E || this->mSchedule->field_0x00.b7;
    if (hide == 0) return;
    this->mNodeHead.renderDispatch(this->mSchedule->field_0x0c);
}

s32 CEffectObj::EffObj_GetPriority() {
    // Direct-priority path: return the signed priority byte unchanged.
    if (this->mObjFlags.mEmitType) {
        return this->mPriority;
    }

    Vec pos;
    pos.x = this->mAnimA.mVecScale.x;
    pos.y = this->mAnimA.mVecScale.y;
    pos.z = this->mAnimA.mVecScale.z;

    // Chained identity-matrix test over all 12 elements: flag k is only
    // computed when flag k-1 passed; all eleven flags stay live in registers.
    // Declaration order controls MWCC's flag->register assignment (alloc is
    // in declaration order over [r0, r29, r30, r12..r5]); c11 leads so the
    // chain lands in the retail registers.
    s32 c11 = 0;
    s32 c1 = 0;
    s32 c2 = 0;
    s32 c3 = 0;
    s32 c4 = 0;
    s32 c5 = 0;
    s32 c6 = 0;
    s32 c7 = 0;
    s32 c8 = 0;
    s32 c9 = 0;
    s32 c10 = 0;

    c1 = ml::epsilon >= __fabs(this->mLink0.mMtx.m[0][0] - ml::CMat34::identity.m[0][0]) &&
         ml::epsilon >= __fabs(this->mLink0.mMtx.m[0][1] - ml::CMat34::identity.m[0][1]);
    if (c1 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[0][2] - ml::CMat34::identity.m[0][2])) c2 = 1;
    if (c2 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[0][3] - ml::CMat34::identity.m[0][3])) c3 = 1;
    if (c3 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[1][0] - ml::CMat34::identity.m[1][0])) c4 = 1;
    if (c4 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[1][1] - ml::CMat34::identity.m[1][1])) c5 = 1;
    if (c5 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[1][2] - ml::CMat34::identity.m[1][2])) c6 = 1;
    if (c6 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[1][3] - ml::CMat34::identity.m[1][3])) c7 = 1;
    if (c7 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[2][0] - ml::CMat34::identity.m[2][0])) c8 = 1;
    if (c8 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[2][1] - ml::CMat34::identity.m[2][1])) c9 = 1;
    if (c9 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[2][2] - ml::CMat34::identity.m[2][2])) c10 = 1;
    if (c10 && ml::epsilon >= __fabs(this->mLink0.mMtx.m[2][3] - ml::CMat34::identity.m[2][3])) c11 = 1;

    if (c11 == 0) {
        // Non-identity rotation: transform the world position by the object matrix.
        ml::CVec3 out;
        PSMTXMultVec(this->mLink0.mMtx.mtx, &pos, (Vec*)&out);
        pos = *(Vec*)&out;
    }

    // Project through the bound scene's view matrix.
    SceneViewObj* view = (SceneViewObj*)this->mSchedule->field_0x10->findCamera(-1);
    ml::CVec3 out2;
    PSMTXMultVec(view->field_0xcc, &pos, (Vec*)&out2);
    pos = *(Vec*)&out2;

    SceneViewObj* view2 = (SceneViewObj*)this->mSchedule->field_0x10->findCamera(-1);
    // Depth = projected z + priority byte scaled by the scene depth scale.
    f32 depth = (f32)this->mPriority * view2->field_0x1f0 + pos.z;
    return (s32)depth;
}


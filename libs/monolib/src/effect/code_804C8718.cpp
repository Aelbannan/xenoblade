// CEffectObj: effect object construction, per-frame update and render passes.

#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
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

// Init blob (the `data` parameter of CEffectObj::Obj_Construct): two u16
// offsets into the resource base select the offset tables read for the entry
// pointers at 0xdc.
struct EffInitBlob {
    s16 field_0x00;          // 0x00
    s16 field_0x02;          // 0x02
    EffResU16 field_0x04;          // 0x04
    EffResU16 field_0x06;          // 0x06
    u8 field_0x08;           // 0x08 (2 flag bits -> flags1 bits 8-9)
    u8 pad_0x09[0x0d - 0x09];
    u8 field_0x0d;           // 0x0d
    u8 field_0x0e;           // 0x0e (bit -> flags1 bit 7)
    u8 field_0x0f;           // 0x0f (bit -> flags1 bit 6)
    EffResU16 field_0x10;          // 0x10
    EffResU16 field_0x12;          // 0x12
};

// u16 offset table read through the resolved p04/p06 pointers.
struct EffOffList {
    EffResU16 field_0x00;          // 0x00
    EffResU16 field_0x02;          // 0x02
    EffResU16 field_0x04;          // 0x04
    EffResU16 field_0x06;          // 0x06
    EffResU16 field_0x08;          // 0x08
    EffResU16 field_0x0a;          // 0x0a
    EffResU16 field_0x0c;          // 0x0c
    EffResU16 field_0x0e;          // 0x0e
    EffResU16 field_0x10;          // 0x10
    EffResU16 field_0x12;          // 0x12
    EffResU16 field_0x14;          // 0x14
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

void EffObj_EmitUpdate(CEffectObj* obj, EffectScene* node, const ml::CMat34& m1,
                       const ml::CMat34& m2, const ml::CMat34& m3, const ml::CMat34& m4);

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
    this->mFadeTable = NULL;
    this->mRangeTable = NULL;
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
    this->mFadeTable = NULL;
    this->mRangeTable = NULL;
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
    this->flags1 = 0;
    this->mType = l06->field_0x14;
    this->mBlendMode = 2;
    this->mTime = 1.0f;
    this->mFrameDelta = 0.0f;
    this->mStartFrame = data->field_0x00;
    this->mEndFrame = data->field_0x02;
    this->mSpawnTimer = 0.0f;
    this->mField20 = parent;
    this->mPriority = data->field_0x0d;
    this->mTimerSlot = timerSlot;
    this->mSchedule = sched;
    this->mRotOrder = 4;
    this->mTexWrap0 = 0;
    this->mTexWrap1 = 0;
    this->mFadeTable = data->field_0x12 ? (EffFadeTable*)(base + data->field_0x12) : 0;
    this->mRangeTable = data->field_0x10 ? (EffRangeTable*)(base + data->field_0x10) : 0;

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
    if (this->mType == 0xc || this->mType == 4 || this->mType == 5 || this->mType == 6 || this->mType == 7) {
        this->mObjFlags.mTypeSet = 1;
    } else {
        this->mObjFlags.mTypeSet = 0;
    }

    if (this->mAnimAData != 0) {
        u32 v = this->mAnimAData ? this->mAnimAData[-0x10] : 0;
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

    if (this->mSlotsData != 0) {
        this->mBlendMode = this->mSlotsData ? this->mSlotsData[-1] : 0;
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
    if (this->mPosDirData != 0) {
        this->mRotOrder = CERot_RemapIndex(this->mPosDirData ? this->mPosDirData[-0x1c] : 2);
    }
    if (this->mQuadData != 0) {
        this->mTexWrap0 = this->mQuadData ? this->mQuadData[-8] : 0;
        this->mTexWrap1 = this->mQuadData ? this->mQuadData[-7] : 0;
    }
    this->mNodeHead.EffFxStoreNodeParams(sched, this);
    return 1;
}

// Spawn-count factor by camera distance: full count up to mNear, falling to
// mPercent at mFar.
inline f32 CEffectObj::getDistanceFactor(const ml::CVec3& pos) {
    f32 factor = 1.0f;
    if (this->mRangeTable != 0) {
        CScnItemCamera* camera = this->mSchedule->field_0x10->findCamera(-1);
        f32 dist = (pos - camera->mTransform.mPrevPos).length();
        const EffRangeTable* range = this->mRangeTable;
        f32 minFactor = range->mPercent / 100.0f;
        if (range->mFar <= dist) {
            factor = minFactor;
        } else if (range->mNear < dist) {
            factor = (1.0f - minFactor) * (1.0f - (dist - range->mNear) / (range->mFar - range->mNear)) + minFactor;
        }
    }
    return factor;
}

// The same for the emitter's current position.
inline f32 CEffectObj::getSpawnFactor() {
    ml::CVec3 pos = this->mAnimA.mVecScale;
    const ml::CMat34& mtx = this->mLink0.mMtx;
    if (!mtx.isIdentity()) {
        pos = mtx * pos;
    }
    return this->getDistanceFactor(pos);
}

// Spawns this frame's nodes: the rolled count thinned out by camera distance,
// two per step for emit mode 7. `parentNode` is the pool index of the node a
// child effect spawns from (-1 for a free effect).
inline void CEffectObj::spawnNodes(s16 parentNode) {
    u16 i;
    f32 factor = this->getSpawnFactor();
    const u8* anim = this->mAnimAData;
    u16 count = this->mSpawn.mSlot0E * factor;
    u8 mode = anim ? anim[-0xe] : 0;
    bool isPair = mode == 7;
    for (i = 0; i < count; i++) {
        EffSrc3 src;
        src.mSchedule = this->mSchedule;
        src.sub = this;
        src.field_0x08 = parentNode;
        src.field_0x0a = 0;
        this->mNodeHead.EffFxAppendChainNode(&src);
        if (isPair) {
            src.field_0x0a = 1;
            this->mNodeHead.EffFxAppendChainNode(&src);
        }
    }
    this->mSpawn.BlendFrameU16(this->mSpawnData);
}

// EffObj_Update: per-frame effect-object update. Steps the anim records, clears
// the active / alive bits once the effect has run out, and spawns nodes: from
// the object itself, or (mSigned) from every node of the parent effect.
void CEffectObj::EffObj_Update(f32 delta) {
    if (this->mTime <= 1.0f) {
        this->EffSys_RebindSceneLinks(1, 0);
    }
    this->mFrameDelta = delta;
    if (this->mFrameDelta <= 0.0f) {
        return;
    }

    if (this->mObjFlags.mActive) {
        if (this->mSchedule->isRestarting()) {
            this->mObjFlags.mActive = 0;
        }
        if (!this->mObjFlags.mSigned) {
            if (0.0f < this->mEndFrame && this->mEndFrame <= this->mTime) {
                this->mObjFlags.mActive = 0;
            }
            if (this->mSpawn.mFlags.isFinished() && this->mSpawn.mSlot0E == 0) {
                this->mObjFlags.mActive = 0;
            }
        } else {
            CEffectObj* parent = SchedFx_FetchByHandle(this->mField20);
            if (parent != 0 && !parent->isAlive()) {
                this->mObjFlags.mActive = 0;
            }
        }
    }
    if (!this->mObjFlags.mActive && this->mNodeHead.mCount <= 0) {
        this->mObjFlags.mAlive = 0;
    }

    if (!this->mObjFlags.mSigned) {
        // ---- free effect: refresh the anim records, then spawn ----
        if (isStarted(this->mStartFrame, this->mTime - 1.0f)) {
            this->mAnimA.AdvanceVec28(this->mAnimAData, this->mFrameDelta, this->mSchedule);
            this->mAnimB.AdvanceVec28B(this->mAnimBData, this->mFrameDelta, this->mSchedule);
            this->mSpawn.AdvanceColor8(this->mSpawnData, this->mFrameDelta, this->mSchedule);
            if (this->mRandVecData ? this->mRandVecData[-0x1c] : 0) {
                this->mRandVec.LerpVec24(this->mRandVecData, this->mFrameDelta, this->mSchedule);
            }
            if (this->mPosDirData ? this->mPosDirData[-0x19] : 0) {
                this->mPosDir.AdvanceQuad(this->mPosDirData, this->mFrameDelta, this->mSchedule);
            }
            if (this->mColorData ? this->mColorData[-0x18] : 0) {
                this->mColor.AdvanceColor10(this->mColorData, this->mFrameDelta, this->mSchedule);
            }
        }

        if (!this->mObjFlags.mActive) {
            return;
        }
        f32 time = this->mTime;
        if (!isStarted(this->mStartFrame, time)) {
            return;
        }
        if (!isNotEnded(this->mEndFrame, time)) {
            return;
        }
        if (!this->stepSpawnTimer(this->mSpawnTimer)) {
            return;
        }
        if (this->EffSys_RebindSceneLinks(0, 0) == 0) {
            return;
        }
        this->spawnNodes(-1);
        this->mSpawnTimer = this->mSpawn.mSlot0C;
    } else {
        // ---- child effect: spawn from every node of the parent effect ----
        if (!this->mObjFlags.mActive) {
            return;
        }
        EffectScene* node;
        EffectNode* chain = &SchedFx_FetchByHandle(this->mField20)->mNodeHead;
        for (node = chain->EffFxFetchHeadNode(); node != 0; node = chain->EffFxStepNextNode()) {
            f32 time = node->field_0x10;
            s16 start = this->mStartFrame;
            if (start != -1) {
                if (!node->flags.isB15()) continue;
                if (!isStarted(start, time)) continue;
                if (!isNotEnded(this->mEndFrame, time)) continue;
                if (!this->stepSpawnTimer(node->mSpawnTimers[this->mTimerSlot])) continue;
            } else {
                if (!node->flags.isB9()) continue;
            }
            this->mAnimA.mField00 = time - 1.0f;
            this->mAnimA.AdvanceVec28(this->mAnimAData, 1.0f, this->mSchedule);
            this->mAnimB.mField00 = time - 1.0f;
            this->mAnimB.AdvanceVec28B(this->mAnimBData, 1.0f, this->mSchedule);
            this->mSpawn.mField00 = time - 1.0f;
            this->mSpawn.AdvanceColor8(this->mSpawnData, 1.0f, this->mSchedule);
            if (this->mRandVecData ? this->mRandVecData[-0x1c] : 0) {
                this->mRandVec.mField00 = time - 1.0f;
                this->mRandVec.LerpVec24(this->mRandVecData, 1.0f, this->mSchedule);
            }
            if (this->mPosDirData ? this->mPosDirData[-0x19] : 0) {
                this->mPosDir.mField00 = time - 1.0f;
                this->mPosDir.AdvanceQuad(this->mPosDirData, 1.0f, this->mSchedule);
            }
            if (this->mColorData ? this->mColorData[-0x18] : 0) {
                this->mColor.mField00 = time - 1.0f;
                this->mColor.AdvanceColor10(this->mColorData, 1.0f, this->mSchedule);
            }
            if (this->EffSys_RebindSceneLinks(1, node) == 0) continue;
            s16 index = node->mIndex;
            this->spawnNodes(index);
            node->mSpawnTimers[this->mTimerSlot] = this->mSpawn.mSlot0C;
        }
    }
}

// EffSys_AdvanceChain: advance the per-effect node chain head (0x24) using the
// accumulated frame fraction at 0x14.
void CEffectObj::EffSys_AdvanceChain() {
    func_804D401C(&this->mNodeHead, this->mFrameDelta);
}

// Builds one emit matrix from its anchor link: `rot` is turned back, moved to
// `pos` and brought into the link's space. `scaled` is the same with the
// schedule's scale applied to the position.
inline void CEffectObj::buildEmitMtx(ml::CMat34& mtx, ml::CMat34& scaled, const ml::CMat34& link, const ml::CVec3& rot,
                                     const ml::CVec3& pos) {
    ml::CMat34 rotMtx;
    ml::CVec3 ofs;
    ml::CVec3 angle(-rot.x, -rot.y, -rot.z);
    CERotEulerOrder(&rotMtx.mtx, angle, this->mRotOrder);
    mtx = rotMtx;
    mtx.addTranslation(pos);
    ml::CMat34 out;
    PSMTXConcat(link.mtx, mtx.mtx, out.mtx);
    mtx = out;
    if (!this->mSchedule->HasScale()) {
        scaled = mtx;
    } else {
        scaled = rotMtx;
        ofs.x = pos.x * this->mSchedule->mScale.x;
        ofs.y = pos.y * this->mSchedule->mScale.y;
        ofs.z = pos.z * this->mSchedule->mScale.z;
        scaled.addTranslation(ofs);
        ml::CMat34 outScaled;
        PSMTXConcat(link.mtx, scaled.mtx, outScaled.mtx);
        scaled = outScaled;
    }
}

// Refreshes both links (from the parent effect's node when `parentNode` is
// valid) and rebuilds the emit matrices; false when a link is not resolved.
inline bool CEffectObj::updateEmitMtx(s32 parentNode, ml::CMat34& pos, ml::CMat34& posScaled, ml::CMat34& target,
                                      ml::CMat34& targetScaled) {
    if (parentNode < 0) {
        if (!this->EffSys_RebindSceneLinks(this->mTime <= 1.0f, 0)) return false;
    } else {
        EffectScene* parent = SchedNode_FetchByIndex(parentNode);
        if (parent == 0) return false;
        if (parent->mIndex < 0) return false;
        if (!this->EffSys_RebindSceneLinks(1, parent)) return false;
    }
    this->buildEmitMtx(pos, posScaled, this->mLink0.getMtx(), this->mAnimA.mVecColor, this->mAnimA.mVecScale);
    this->buildEmitMtx(target, targetScaled, this->mLink1.getMtx(), this->mAnimB.mVecColor, this->mAnimB.mVecScale);
    return true;
}

// Per-frame node update. Rebuilds the emit matrices (once for a free effect,
// again for every node), gives fresh nodes their emit packet, and copies the
// matrices selected by mSelect into each node before its tick.
inline void CEffectObj::updateNodes() {
    ml::CMat34 posScaled;
    ml::CMat34 pos;
    ml::CMat34 targetScaled;
    ml::CMat34 target;
    bool valid = false;
    if (!this->mObjFlags.mSigned) {
        valid = this->updateEmitMtx(-1, pos, posScaled, target, targetScaled);
    }

    for (EffectScene* node = this->mNodeHead.EffFxFetchHeadNode(); node != 0;
         node = this->mNodeHead.EffFxStepNextNode()) {
        if (this->mObjFlags.mSigned) {
            valid = this->updateEmitMtx(node->field_0x04, pos, posScaled, target, targetScaled);
        }
        if (valid) {
            if (!node->flags.b11) {
                EffObj_EmitUpdate(this, node, posScaled, targetScaled, pos, target);
            }
            u32 select = this->mObjFlags.mSelect;
            if (select != 0) {
                s32 type = this->mType;
                if (type != 9 && type != 10 && type != 11) {
                    if (select & 1) {
                        node->field_0x130.m[0][3] = pos.m[0][3];
                        node->field_0x130.m[1][3] = pos.m[1][3];
                        node->field_0x130.m[2][3] = pos.m[2][3];
                    }
                    if (select & 2) {
                        node->field_0x130.m[0][0] = pos.m[0][0];
                        node->field_0x130.m[1][0] = pos.m[1][0];
                        node->field_0x130.m[2][0] = pos.m[2][0];
                        node->field_0x130.m[0][1] = pos.m[0][1];
                        node->field_0x130.m[1][1] = pos.m[1][1];
                        node->field_0x130.m[2][1] = pos.m[2][1];
                        node->field_0x130.m[0][2] = pos.m[0][2];
                        node->field_0x130.m[1][2] = pos.m[1][2];
                        node->field_0x130.m[2][2] = pos.m[2][2];
                    }
                } else {
                    if (select & 1) node->field_0x130 = pos;
                    if (select & 2) node->field_0x160 = target;
                }
            }
        }
        node->EffFxSceneTickDispatch();
    }
}

void CEffectObj::EffFrame_Update() {
    if (this->mNodeHead.mCount <= 0) return;
    updateNodes();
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

// Unit direction between two points; left zero when they coincide.
static inline void setDirection(ml::CVec3& dir, const ml::CVec3& to, const ml::CVec3& from) {
    dir = to - from;
    if (!dir.isZero()) {
        dir.normalizeSub();
    }
}

// Emit point of one emitter: a random vector picked by the entry blob's mode and
// extent, moved into the emitter's space and, for ground effects, dropped to
// the ground below it.
static inline void calcEmitPos(ml::CVec3& pos, CEffectObj* obj, const u8* anim, const CSchedAnimVec3x3& item,
                               const ml::CMat34& mtx, bool isGround) {
    s32 mode = anim ? anim[-0xe] : 0;
    s32 scale = anim ? *(const u16*)(anim - 0xc) : 100;
    ml::CVec3 ofs;
    obj->PickEmitVec(&ofs, mode, scale, &item.mVecPos, obj->mSchedule->getScale());
    pos = mtx * ofs;
    if (isGround) {
        f32 height;
        if (mode != 0) {
            height = item.mVecPos.y;
        } else {
            height = 2.0f * ofs.y;
        }
        if (ScnRes_VertRayForward_E398(&pos, -height, 0.0f, 0x4801, 0, 0)) {
            ScnRes_CopyEntryHead(&pos, 0);
        } else {
            pos.y -= height;
        }
    }
}

// EffObj_EmitUpdate: effect-object emission update. When the scene node index is
// valid, refreshes the six anim records with (nodeTime - 1.0), then
// emits two emission vectors (mode/scale from the anim A/B entry headers), builds a
// direction vector (either the difference of the two matrix translations or
// of the emission vectors), normalizes it, and hands the packet to
// EffFxSetupSceneXforms.
void EffObj_EmitUpdate(CEffectObj* obj, EffectScene* node, const ml::CMat34& m1,
                       const ml::CMat34& m2, const ml::CMat34& m3, const ml::CMat34& m4) {
    if (node->field_0x04 >= 0) {
        EffectScene* ref = SchedNode_FetchByIndex(node->field_0x04);
        if (ref == 0) return;
        f32 time = ref->field_0x10;
        obj->mAnimA.mField00 = time - 1.0f;
        obj->mAnimA.AdvanceVec28(obj->mAnimAData, 0.0f, obj->mSchedule);
        obj->mAnimB.mField00 = time - 1.0f;
        obj->mAnimB.AdvanceVec28B(obj->mAnimBData, 0.0f, obj->mSchedule);
        obj->mSpawn.mField00 = time - 1.0f;
        obj->mSpawn.AdvanceColor8(obj->mSpawnData, 0.0f, obj->mSchedule);
        if (obj->mRandVecData ? obj->mRandVecData[-0x1c] : 0) {
            obj->mRandVec.mField00 = time - 1.0f;
            obj->mRandVec.LerpVec24(obj->mRandVecData, 0.0f, obj->mSchedule);
        }
        if (obj->mPosDirData ? obj->mPosDirData[-0x19] : 0) {
            obj->mPosDir.mField00 = time - 1.0f;
            obj->mPosDir.AdvanceQuad(obj->mPosDirData, 0.0f, obj->mSchedule);
        }
        if (obj->mColorData ? obj->mColorData[-0x18] : 0) {
            obj->mColor.mField00 = time - 1.0f;
            obj->mColor.AdvanceColor10(obj->mColorData, 0.0f, obj->mSchedule);
        }
    }

    SrcMtx data;
    calcEmitPos(data.mPos, obj, obj->mAnimAData, obj->mAnimA, m1, obj->mType == 0xe);
    calcEmitPos(data.mTarget, obj, obj->mAnimBData, obj->mAnimB, m2, false);
    if ((obj->mAnimBData ? obj->mAnimBData[-0xe] : 0) != 1) {
        setDirection(data.mDir, data.mTarget, data.mPos);
    } else {
        setDirection(data.mDir, m2.getTranslation(), m1.getTranslation());
    }
    data.mPosMtx = m3;
    data.mTargetMtx = m4;
    node->EffFxSetupSceneXforms(&data);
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

    ml::CVec3 pos = this->mAnimA.mVecScale;
    if (!this->mLink0.mMtx.isIdentity()) {
        pos = this->mLink0.mMtx * pos;
    }
    // Project through the scene camera's view matrix.
    pos = this->mSchedule->field_0x10->findCamera(-1)->mTransform.mLocalMatInv * pos;
    // Depth = projected z + priority byte scaled by the far plane distance.
    return this->mPriority * this->mSchedule->field_0x10->findCamera(-1)->mFarZ + pos.z;
}


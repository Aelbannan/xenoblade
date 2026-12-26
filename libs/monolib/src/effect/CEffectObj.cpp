// CEffectObj: effect object construction, per-frame update and render passes.

#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include <harness_catalog.h>
#include "monolib/scn/ScnColi.hpp"

#include <revolution/GX.h>
#include <revolution/os/OSFastCast.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/core/CEffectPool.hpp"
#include "monolib/effect/CERand.hpp"

#include "monolib/effect/EffectScene.hpp"
#include "libs/monolib/src/effect/CETrailLight.hpp"
#include "monolib/core/TexMtxSrc.hpp"
#include <revolution/MTX.h>
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"

#include "monolib/effect/CEffectObj.hpp"
#include "monolib/effect/EffectRoot.hpp"
#include "monolib/core/CSchedule.hpp"

// Offsets of the anim data that describe the emitter of an effect.
struct EffEmitterOffsets {
    EffResU16 mAnimA; // 0x00
    EffResU16 mAnimB; // 0x02
    EffResU16 mSpawn; // 0x04
};

// Offsets of the anim data that describe the nodes of an effect, and its type.
struct EffNodeOffsets {
    EffResU16 mTone;    // 0x00
    EffResU16 mSpline;  // 0x02
    EffResU16 mScalar;  // 0x04
    EffResU16 mSample;  // 0x06
    EffResU16 pad_08;   // 0x08
    EffResU16 mSlots;   // 0x0A
    EffResU16 mPosDir;  // 0x0C
    EffResU16 mRandVec; // 0x0E
    EffResU16 mColor;   // 0x10
    EffResU16 mScale;   // 0x12
    EffResU16 mType;    // 0x14
};

// Defined in CETrailLight.cpp with C++ linkage.

void CEffectObj::clear() {
    f32 f = 0.0f;
    u32 zero = 0;
    s16 neg = -1;
    u32 four = 4;
    this->mFadeTable = nullptr;
    this->mRangeTable = nullptr;
    this->mAnimAData = nullptr;
    this->mAnimAExt = nullptr;
    this->mAnimBData = nullptr;
    this->mSpawnData = nullptr;
    this->mToneTable = nullptr;
    this->mSplineData = nullptr;
    this->mScalarData = nullptr;
    this->mSampleData = nullptr;
    this->mSlotsData = nullptr;
    this->mQuadData = nullptr;
    this->mPosDirData = nullptr;
    this->mRandVecData = nullptr;
    this->mColorData = nullptr;
    this->mScaleData = nullptr;
    this->flags1 = zero;
    this->mStartFrame = zero;
    this->mEndFrame = zero;
    this->mSpawnTimer = f;
    this->mPoolIndex = neg;
    this->mParentHandle = neg;
    this->mPriority = zero;
    this->mRotOrder = four;
    this->mNodeHead.initNodeHead();
}

void CEffectObj::release() {
    this->mNodeHead.releaseNodeChain();
    this->mFadeTable = nullptr;
    this->mRangeTable = nullptr;
    this->mAnimAData = nullptr;
    this->mAnimAExt = nullptr;
    this->mAnimBData = nullptr;
    this->mSpawnData = nullptr;
    this->mToneTable = nullptr;
    this->mSplineData = nullptr;
    this->mScalarData = nullptr;
    this->mSampleData = nullptr;
    this->mSlotsData = nullptr;
    this->mQuadData = nullptr;
    this->mPosDirData = nullptr;
    this->mRandVecData = nullptr;
    this->mColorData = nullptr;
    this->mScaleData = nullptr;
    this->flags1 = 0;
    this->mTime = 1.0f;
    this->mStartFrame = 0;
    this->mEndFrame = 0;
    this->mSpawnTimer = 0.0f;
    this->mPoolIndex = -1;
    this->mParentHandle = -1;
    this->mPriority = 0;
}

// Returns 0 when the entry has no data.
s32 CEffectObj::init(ScheduleEntry* entries, const CItemEntry* data, CSchedule* sched, s32 parent, u8 timerSlot) {
    if (data->mEmitterOffset == 0) return 0;
    if (data->mNodeOffset == 0) return 0;
    const EffEmitterOffsets* emitter = data->mEmitterOffset ? entries->getData<const EffEmitterOffsets>(data->mEmitterOffset) : nullptr;
    const EffNodeOffsets* nodes = data->mNodeOffset ? entries->getData<const EffNodeOffsets>(data->mNodeOffset) : nullptr;
    this->flags1 = 0;
    this->mType = nodes->mType;
    this->mNodeStyle = NODE_QUAD_UPRIGHT;
    this->mTime = 1.0f;
    this->mFrameDelta = 0.0f;
    this->mStartFrame = data->mStartFrame;
    this->mEndFrame = data->mEndFrame;
    this->mSpawnTimer = 0.0f;
    this->mParentHandle = parent;
    this->mPriority = data->mPriority;
    this->mTimerSlot = timerSlot;
    this->mSchedule = sched;
    this->mRotOrder = 4;
    this->mTexWrap0 = 0;
    this->mTexWrap1 = 0;
    this->mFadeTable = data->mFadeOffset ? entries->getData<EffFadeTable>(data->mFadeOffset) : nullptr;
    this->mRangeTable = data->mRangeOffset ? entries->getData<EffRangeTable>(data->mRangeOffset) : nullptr;

    this->mAnimAData = emitter->mAnimA ? entries->getData<CSchedEmitterParams>(emitter->mAnimA) : nullptr;
    this->mAnimBData = emitter->mAnimB ? entries->getData<CSchedEmitterParams>(emitter->mAnimB) : nullptr;
    this->mSpawnData = emitter->mSpawn ? entries->getData<CSchedSpawnParams>(emitter->mSpawn) : nullptr;
    this->mToneTable = nodes->mTone ? entries->getData<ToneTable>(nodes->mTone) : nullptr;
    this->mSplineData = nodes->mSpline ? entries->getData<CSchedSplineParams>(nodes->mSpline) : nullptr;
    this->mScalarData = nodes->mScalar ? entries->getData<CSchedScalarParams>(nodes->mScalar) : nullptr;
    this->mSampleData = nodes->mSample ? entries->getData<ToneNode>(nodes->mSample) : nullptr;
    this->mSlotsData = nodes->mSlots ? entries->getData<CSchedSlotsParams>(nodes->mSlots) : nullptr;
    this->mPosDirData = nodes->mPosDir ? entries->getData<CSchedPosDirParams>(nodes->mPosDir) : nullptr;
    this->mRandVecData = nodes->mRandVec ? entries->getData<CSchedRandVecParams>(nodes->mRandVec) : nullptr;
    this->mColorData = nodes->mColor ? entries->getData<CSchedColorParams>(nodes->mColor) : nullptr;
    this->mScaleData = nodes->mScale ? entries->getData<CSchedScaleParams>(nodes->mScale) : nullptr;

    CSchedEmitterParams* animA = this->mAnimAData;
    if (animA != nullptr) {
        u16 off = animA[-1].mExtOffset;
        this->mAnimAExt = off ? entries->getData<u8>(off) : nullptr;
    }
    CSchedSlotsParams* slots = this->mSlotsData;
    if (slots != nullptr) {
        u16 off = slots[-1].mQuadOffset;
        this->mQuadData = off ? entries->getData<CSchedQuadParams>(off) : nullptr;
    }

    this->mAnimA.init(this->mAnimAData);
    this->mAnimB.init(this->mAnimBData);
    this->mSpawn.init(this->mSpawnData);
    this->mRandVec.init(this->mRandVecData);
    this->mPosDir.init(this->mPosDirData, 0);
    this->mColor.init(this->mColorData);

    this->mObjFlags.mAlive = 1;
    this->mObjFlags.mActive = 1;
    this->mObjFlags.mSigned = (parent >= 0);
    this->mObjFlags.mSelect = data->mSelect;
    this->mObjFlags.mOnTop = data->mOnTop;
    this->mObjFlags.mNoFog = data->mNoFog;
    if (this->mType == TYPE_MARKER || this->mType == TYPE_VIEW_COPIES || this->mType == TYPE_VIEW_BANDS ||
        this->mType == TYPE_VIEW_FAN || this->mType == TYPE_SCREEN_TINT) {
        this->mObjFlags.mDrawsView = 1;
    } else {
        this->mObjFlags.mDrawsView = 0;
    }

    if (this->mAnimAData != nullptr) {
        u32 v = CSchedEmitterParams::getBindType(this->mAnimAData);
        s32 b = (s32)v >= 0x10 && (s32)v <= 0x14;
        this->mObjFlags.mEmitType = b;
    }

    if (this->mType == TYPE_TRAIL) {
        this->mObjFlags.mSelect = 3;
    }

    this->mLink0.setup(sched,
                  CSchedEmitterParams::getBindType(this->mAnimAData),
                  CSchedEmitterParams::getName(this->mAnimAData),
                  this->mType == TYPE_NODES_ABOVE);
    this->mLink1.setup(sched,
                  CSchedEmitterParams::getBindType(this->mAnimBData),
                  CSchedEmitterParams::getName(this->mAnimBData),
                  this->mType == TYPE_NODES_ABOVE);

    if (this->mSlotsData != nullptr) {
        this->mNodeStyle = CSchedSlotsParams::getNodeStyle(this->mSlotsData);
    }
    if (this->mNodeStyle >= NODE_MODEL_VIEW && this->mNodeStyle <= NODE_MODEL_DIRECTION) {
        this->mObjFlags.mIsModel = 1;
    }
    if (this->mType == TYPE_NODES_UPRIGHT) {
        this->mNodeStyle = NODE_QUAD_UPRIGHT;
    }
    if (this->mType == TYPE_VIEW_FAN) {
        if (this->mStartFrame > 0) this->mEndFrame = this->mStartFrame + 1;
    }
    if (this->mPosDirData != nullptr) {
        this->mRotOrder = CERot_RemapIndex(CSchedPosDirParams::getRotOrder(this->mPosDirData));
    }
    if (this->mQuadData != nullptr) {
        this->mTexWrap0 = CSchedQuadParams::getWrapA(this->mQuadData);
        this->mTexWrap1 = CSchedQuadParams::getWrapB(this->mQuadData);
    }
    this->mNodeHead.storeNodeParams(sched, this);
    return 1;
}

// Spawn-count factor by camera distance: full count up to mNear, falling to
// mPercent at mFar.
inline f32 CEffectObj::getDistanceFactor(const ml::CVec3& pos) {
    f32 factor = 1.0f;
    if (this->mRangeTable != nullptr) {
        CScnItemCamera* camera = this->mSchedule->mScene->findCamera(-1);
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
    ml::CVec3 pos = this->mAnimA.mPos;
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
    const CSchedEmitterParams* anim = this->mAnimAData;
    u16 count = this->mSpawn.mCount * factor;
    u8 mode = CSchedEmitterParams::getShape(anim);
    bool isPair = mode == CSchedEmitterParams::SHAPE_PAIR;
    for (i = 0; i < count; i++) {
        EffSrc3 src;
        src.mSchedule = this->mSchedule;
        src.sub = this;
        src.mParentIndex = parentNode;
        src.mIsSecond = 0;
        this->mNodeHead.appendChainNode(&src);
        if (isPair) {
            src.mIsSecond = 1;
            this->mNodeHead.appendChainNode(&src);
        }
    }
    this->mSpawn.reroll(this->mSpawnData);
}

// update: per-frame effect-object update. Steps the anim records, clears
// the active / alive bits once the effect has run out, and spawns nodes: from
// the object itself, or (mSigned) from every node of the parent effect.
void CEffectObj::update(f32 delta) {
    if (this->mTime <= 1.0f) {
        this->rebindSceneLinks(1, nullptr);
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
            if (this->mSpawn.mFlags.isFinished() && this->mSpawn.mCount == 0) {
                this->mObjFlags.mActive = 0;
            }
        } else {
            CEffectObj* parent = SchedFx_FetchByHandle(this->mParentHandle);
            if (parent != nullptr && !parent->isAlive()) {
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
            this->mAnimA.advance(this->mAnimAData, this->mFrameDelta, this->mSchedule);
            this->mAnimB.advance(this->mAnimBData, this->mFrameDelta, this->mSchedule);
            this->mSpawn.advance(this->mSpawnData, this->mFrameDelta, this->mSchedule);
            if (CSchedRandVecParams::isShared(this->mRandVecData)) {
                this->mRandVec.advance(this->mRandVecData, this->mFrameDelta, this->mSchedule);
            }
            if (CSchedPosDirParams::isShared(this->mPosDirData)) {
                this->mPosDir.advance(this->mPosDirData, this->mFrameDelta, this->mSchedule);
            }
            if (CSchedColorParams::isShared(this->mColorData)) {
                this->mColor.advance(this->mColorData, this->mFrameDelta, this->mSchedule);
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
        if (this->rebindSceneLinks(0, nullptr) == 0) {
            return;
        }
        this->spawnNodes(-1);
        this->mSpawnTimer = this->mSpawn.mInterval;
    } else {
        // ---- child effect: spawn from every node of the parent effect ----
        if (!this->mObjFlags.mActive) {
            return;
        }
        EffectScene* node;
        EffectNode* chain = &SchedFx_FetchByHandle(this->mParentHandle)->mNodeHead;
        for (node = chain->fetchHeadNode(); node != nullptr; node = chain->stepNextNode()) {
            f32 time = node->mTime;
            s16 start = this->mStartFrame;
            if (start != -1) {
                if (!node->flags.isAlive()) continue;
                if (!isStarted(start, time)) continue;
                if (!isNotEnded(this->mEndFrame, time)) continue;
                if (!this->stepSpawnTimer(node->mSpawnTimers[this->mTimerSlot])) continue;
            } else {
                if (!node->flags.isReachedNow()) continue;
            }
            this->mAnimA.mFrame = time - 1.0f;
            this->mAnimA.advance(this->mAnimAData, 1.0f, this->mSchedule);
            this->mAnimB.mFrame = time - 1.0f;
            this->mAnimB.advance(this->mAnimBData, 1.0f, this->mSchedule);
            this->mSpawn.mFrame = time - 1.0f;
            this->mSpawn.advance(this->mSpawnData, 1.0f, this->mSchedule);
            if (CSchedRandVecParams::isShared(this->mRandVecData)) {
                this->mRandVec.mFrame = time - 1.0f;
                this->mRandVec.advance(this->mRandVecData, 1.0f, this->mSchedule);
            }
            if (CSchedPosDirParams::isShared(this->mPosDirData)) {
                this->mPosDir.mFrame = time - 1.0f;
                this->mPosDir.advance(this->mPosDirData, 1.0f, this->mSchedule);
            }
            if (CSchedColorParams::isShared(this->mColorData)) {
                this->mColor.mFrame = time - 1.0f;
                this->mColor.advance(this->mColorData, 1.0f, this->mSchedule);
            }
            if (this->rebindSceneLinks(1, node) == 0) continue;
            s16 index = node->mPoolIndex;
            this->spawnNodes(index);
            node->mSpawnTimers[this->mTimerSlot] = this->mSpawn.mInterval;
        }
    }
}

// advanceChain: advance the per-effect node chain head (0x24) using the
// accumulated frame fraction at 0x14.
void CEffectObj::advanceChain() {
    this->mNodeHead.updateNodeChain(this->mFrameDelta);
}

// Builds one emit matrix from its anchor link: `rot` is turned back, moved to
// `pos` and brought into the link's space. `scaled` is the same with the
// schedule's scale applied to the position.
inline void CEffectObj::buildEmitMtx(ml::CMat34& mtx, ml::CMat34& scaled, const ml::CMat34& link, const ml::CVec3& rot,
                                     const ml::CVec3& pos) {
    ml::CMat34 rotMtx;
    ml::CVec3 ofs;
    ml::CVec3 angle(-rot.x, -rot.y, -rot.z);
    CERotEulerOrder(&rotMtx, angle, this->mRotOrder);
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
        if (!this->rebindSceneLinks(this->mTime <= 1.0f, nullptr)) return false;
    } else {
        EffectScene* parent = SchedNode_FetchByIndex(parentNode);
        if (parent == nullptr) return false;
        if (parent->mPoolIndex < 0) return false;
        if (!this->rebindSceneLinks(1, parent)) return false;
    }
    this->buildEmitMtx(pos, posScaled, this->mLink0.getMtx(), this->mAnimA.mRot, this->mAnimA.mPos);
    this->buildEmitMtx(target, targetScaled, this->mLink1.getMtx(), this->mAnimB.mRot, this->mAnimB.mPos);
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

    for (EffectScene* node = this->mNodeHead.fetchHeadNode(); node != nullptr;
         node = this->mNodeHead.stepNextNode()) {
        if (this->mObjFlags.mSigned) {
            valid = this->updateEmitMtx(node->mParentIndex, pos, posScaled, target, targetScaled);
        }
        if (valid) {
            if (!node->flags.mPlaced) {
                emitUpdate(node, posScaled, targetScaled, pos, target);
            }
            u32 select = this->mObjFlags.mSelect;
            if (select != 0) {
                s32 type = this->mType;
                if (type != TYPE_PATH_CURVE && type != TYPE_PATH_LINES && type != TYPE_PATH_STEPS) {
                    if (select & 1) {
                        node->mPosMtx.m[0][3] = pos.m[0][3];
                        node->mPosMtx.m[1][3] = pos.m[1][3];
                        node->mPosMtx.m[2][3] = pos.m[2][3];
                    }
                    if (select & 2) {
                        node->mPosMtx.m[0][0] = pos.m[0][0];
                        node->mPosMtx.m[1][0] = pos.m[1][0];
                        node->mPosMtx.m[2][0] = pos.m[2][0];
                        node->mPosMtx.m[0][1] = pos.m[0][1];
                        node->mPosMtx.m[1][1] = pos.m[1][1];
                        node->mPosMtx.m[2][1] = pos.m[2][1];
                        node->mPosMtx.m[0][2] = pos.m[0][2];
                        node->mPosMtx.m[1][2] = pos.m[1][2];
                        node->mPosMtx.m[2][2] = pos.m[2][2];
                    }
                } else {
                    if (select & 1) node->mPosMtx = pos;
                    if (select & 2) node->mTargetMtx = target;
                }
            }
        }
        node->sceneTickDispatch();
    }
}

void CEffectObj::updateFrame() {
    if (this->mNodeHead.mCount <= 0) return;
    updateNodes();
}

void CEffectObj::stepNode() {
    this->mNodeHead.processNodeChain();
    this->mTime += this->mFrameDelta;
}

// Moves both binds along with the scene: the bone of the emitter and that of its target. The
// parameters of each say what is refreshed, `force` refreshes all of it, and a stopped effect
// leaves the target alone. `node` is the node a child effect spawns from. Returns 1 when both
// binds have something to follow.
s32 CEffectObj::rebindSceneLinks(u32 force, EffectScene* node) {
    s32 state = CSchedEmitterParams::getRefresh(this->mAnimAData);
    if (force != 0) state = SCHED_REFRESH_ALL;
    this->mLink0.refreshPlayer();
    if (state & SCHED_REFRESH_MATRIX) this->mLink0.refreshMatrix(node);
    if (state & SCHED_REFRESH_TRANS) this->mLink0.refreshTrans(node);

    state = CSchedEmitterParams::getRefresh(this->mAnimBData);
    if (this->mFrameDelta <= 0.0f) state = 0;
    if (force != 0) state = SCHED_REFRESH_ALL;
    this->mLink1.refreshPlayer();
    if (state & SCHED_REFRESH_MATRIX) this->mLink1.refreshMatrix(node);
    if (state & SCHED_REFRESH_TRANS) this->mLink1.refreshTrans(node);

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
static inline void calcEmitPos(ml::CVec3& pos, CEffectObj* obj, const CSchedEmitterParams* anim, const CSchedAnimEmitter& item,
                               const ml::CMat34& mtx, bool isGround) {
    s32 mode = CSchedEmitterParams::getShape(anim);
    s32 fill = CSchedEmitterParams::getFill(anim);
    ml::CVec3 ofs;
    obj->pickEmitVec(&ofs, mode, fill, &item.mExtent, obj->mSchedule->getScale());
    pos = mtx * ofs;
    if (isGround) {
        f32 height;
        if (mode != 0) {
            height = item.mExtent.y;
        } else {
            height = 2.0f * ofs.y;
        }
        if (ScnColi_QueryVertical(&pos, -height, 0.0f, 0x4801, 0, 0)) {
            ScnColi_CopyHitPos(&pos, 0);
        } else {
            pos.y -= height;
        }
    }
}

// emitUpdate: effect-object emission update. When the scene node index is
// valid, refreshes the six anim records with (mTime of that node - 1.0), then
// emits two emission vectors (mode/scale from the anim A/B entry headers), builds a
// direction vector (either the difference of the two matrix translations or
// of the emission vectors), normalizes it, and hands the packet to
// setupSceneXforms.
void CEffectObj::emitUpdate(EffectScene* node, const ml::CMat34& posScaled,
                                   const ml::CMat34& targetScaled, const ml::CMat34& posMtx,
                                   const ml::CMat34& targetMtx) {
    if (node->mParentIndex >= 0) {
        EffectScene* ref = SchedNode_FetchByIndex(node->mParentIndex);
        if (ref == nullptr) return;
        f32 time = ref->mTime;
        mAnimA.mFrame = time - 1.0f;
        mAnimA.advance(mAnimAData, 0.0f, mSchedule);
        mAnimB.mFrame = time - 1.0f;
        mAnimB.advance(mAnimBData, 0.0f, mSchedule);
        mSpawn.mFrame = time - 1.0f;
        mSpawn.advance(mSpawnData, 0.0f, mSchedule);
        if (CSchedRandVecParams::isShared(mRandVecData)) {
            mRandVec.mFrame = time - 1.0f;
            mRandVec.advance(mRandVecData, 0.0f, mSchedule);
        }
        if (CSchedPosDirParams::isShared(mPosDirData)) {
            mPosDir.mFrame = time - 1.0f;
            mPosDir.advance(mPosDirData, 0.0f, mSchedule);
        }
        if (CSchedColorParams::isShared(mColorData)) {
            mColor.mFrame = time - 1.0f;
            mColor.advance(mColorData, 0.0f, mSchedule);
        }
    }

    SrcMtx data;
    calcEmitPos(data.mPos, this, mAnimAData, mAnimA, posScaled, mType == TYPE_NODES_ABOVE);
    calcEmitPos(data.mTarget, this, mAnimBData, mAnimB, targetScaled, false);
    if (CSchedEmitterParams::getShape(mAnimBData) != CSchedEmitterParams::SHAPE_POINT) {
        setDirection(data.mDir, data.mTarget, data.mPos);
    } else {
        setDirection(data.mDir, targetScaled.getTranslation(), posScaled.getTranslation());
    }
    data.mPosMtx = posMtx;
    data.mTargetMtx = targetMtx;
    node->setupSceneXforms(&data);
}

// Fills `out` with a random vector: none (modes 1 and 7), along the direction (0), in a box (2),
// on an arc (4) or on a cylinder (3).
void CEffectObj::pickEmitVec(ml::CVec3* out, s32 mode, s32 fill, const ml::CVec3* in, const ml::CVec3* refPos) {
    f32 radius = 1.0f - fill / 100.0f;
    switch (mode) {
    case CSchedEmitterParams::SHAPE_PAIR:
    case CSchedEmitterParams::SHAPE_POINT:
        *out = ml::CVec3::zero;
        break;
    case CSchedEmitterParams::SHAPE_SPHERE:
        cerandRandDir(out, in, refPos, radius);
        if (this->mType == TYPE_NODES_ABOVE) out->y = __fabs(out->y);
        break;
    case CSchedEmitterParams::SHAPE_BOX:
        cerandRandBox(out, in, refPos, radius);
        if (this->mType == TYPE_NODES_ABOVE) out->y = (f32)__fabs(in->y) / 2.0f;
        break;
    case CSchedEmitterParams::SHAPE_ARC:
        cerandRandArc(out, in, refPos);
        break;
    case CSchedEmitterParams::SHAPE_CYLINDER:
        cerandRandCylinder(out, in, refPos, radius);
        if (this->mType == TYPE_NODES_ABOVE) out->y = (f32)__fabs(in->y) / 2.0f;
        break;
    }
}

// renderBase: bind-linked render pass. Runs only when both CLytBind links
// resolve and flags1 has bits 5, 10 and 11 all clear.
void CEffectObj::renderBase() {
    if (!this->mLink0.canResolveTarget()) return;
    if (!this->mLink1.canResolveTarget()) return;
    if (this->mObjFlags.mIsModel) return;
    if (this->mObjFlags.mDrawsView) return;
    if (this->mObjFlags.mEmitType) return;
    this->mNodeHead.renderDispatch(this->mSchedule->mResource);
}

// renderInScene: bind-linked render pass. Requires both links, bits 5 and 10
// of flags1 clear and bit 11 set; skips the render when bit 7 is set on
// either the effect or its owning schedule.
void CEffectObj::renderInScene() {
    if (!this->mLink0.canResolveTarget()) return;
    if (!this->mLink1.canResolveTarget()) return;
    if (this->mObjFlags.mIsModel) return;
    if (this->mObjFlags.mDrawsView) return;
    if (!this->mObjFlags.mEmitType) return;
    u32 hide = this->mObjFlags.mOnTop || this->mSchedule->mFlags.mOnTop;
    if (hide != 0) return;
    this->mNodeHead.renderDispatch(this->mSchedule->mResource);
}

// renderViewEffects (name-guess): bind-linked render pass. Runs when both links resolve and
// flags1 has bit 5 set and bit 10 clear.
void CEffectObj::renderViewEffects() {
    if (!this->mLink0.canResolveTarget()) return;
    if (!this->mLink1.canResolveTarget()) return;
    if (this->mObjFlags.mIsModel) return;
    if (!this->mObjFlags.mDrawsView) return;
    this->mNodeHead.renderDispatch(this->mSchedule->mResource);
}

// renderOnTop: mirror of renderInScene - render only when the bit-7 hide
// flag is clear on both the effect and its owning schedule.
void CEffectObj::renderOnTop() {
    if (!this->mLink0.canResolveTarget()) return;
    if (!this->mLink1.canResolveTarget()) return;
    if (this->mObjFlags.mIsModel) return;
    if (this->mObjFlags.mDrawsView) return;
    if (!this->mObjFlags.mEmitType) return;
    u32 hide = this->mObjFlags.mOnTop || this->mSchedule->mFlags.mOnTop;
    if (hide == 0) return;
    this->mNodeHead.renderDispatch(this->mSchedule->mResource);
}

s32 CEffectObj::getPriority() {
    // Direct-priority path: return the signed priority byte unchanged.
    if (this->mObjFlags.mEmitType) {
        return this->mPriority;
    }

    ml::CVec3 pos = this->mAnimA.mPos;
    if (!this->mLink0.mMtx.isIdentity()) {
        pos = this->mLink0.mMtx * pos;
    }
    // Project through the scene camera's view matrix.
    pos = this->mSchedule->mScene->findCamera(-1)->mTransform.mLocalMatInv * pos;
    // Depth = projected z + priority byte scaled by the far plane distance.
    return this->mPriority * this->mSchedule->mScene->findCamera(-1)->mFarZ + pos.z;
}


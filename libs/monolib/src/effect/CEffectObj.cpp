// CEffectObj: effect object construction, per-frame update and render passes.

#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include <types.h>
#include "monolib/scn/ScnColi.hpp"

#include <revolution/GX.h>
#include <revolution/os/OSFastCast.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/core/CScheduleItem.hpp"
#include "monolib/core/CEffectPool.hpp"
#include "monolib/effect/CERand.hpp"

#include "monolib/effect/EffectNode.hpp"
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
    EffResU16 mSource; // 0x00
    EffResU16 mTarget; // 0x02
    EffResU16 mSpawn; // 0x04
};

// Offsets of the anim data that describe the nodes of an effect, and its type.
struct EffNodeOffsets {
    EffResU16 mLife;    // 0x00
    EffResU16 mPath;  // 0x02
    EffResU16 mSpeed;  // 0x04
    EffResU16 mDrift;   // 0x06
    EffResU16 pad_08;   // 0x08
    EffResU16 mSlots;   // 0x0A
    EffResU16 mRotation;  // 0x0C
    EffResU16 mSize; // 0x0E
    EffResU16 mColor;   // 0x10
    EffResU16 mLocalOffset; // 0x12
    EffResU16 mType;    // 0x14
};

void CEffectObj::clear() {
    f32 f = 0.0f;
    u32 zero = 0;
    s16 neg = -1;
    u32 four = 4;
    this->mFadeTable = nullptr;
    this->mRangeTable = nullptr;
    this->mSourceData = nullptr;
    this->mTrailEndData = nullptr;
    this->mTargetData = nullptr;
    this->mSpawnData = nullptr;
    this->mLifeData = nullptr;
    this->mPathData = nullptr;
    this->mSpeedData = nullptr;
    this->mDriftData = nullptr;
    this->mSlotsData = nullptr;
    this->mTexScrollData = nullptr;
    this->mRotationData = nullptr;
    this->mSizeData = nullptr;
    this->mColorData = nullptr;
    this->mLocalOffsetData = nullptr;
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
    this->mSourceData = nullptr;
    this->mTrailEndData = nullptr;
    this->mTargetData = nullptr;
    this->mSpawnData = nullptr;
    this->mLifeData = nullptr;
    this->mPathData = nullptr;
    this->mSpeedData = nullptr;
    this->mDriftData = nullptr;
    this->mSlotsData = nullptr;
    this->mTexScrollData = nullptr;
    this->mRotationData = nullptr;
    this->mSizeData = nullptr;
    this->mColorData = nullptr;
    this->mLocalOffsetData = nullptr;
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

    this->mSourceData = emitter->mSource ? entries->getData<CSchedEmitterParams>(emitter->mSource) : nullptr;
    this->mTargetData = emitter->mTarget ? entries->getData<CSchedEmitterParams>(emitter->mTarget) : nullptr;
    this->mSpawnData = emitter->mSpawn ? entries->getData<CSchedSpawnParams>(emitter->mSpawn) : nullptr;
    this->mLifeData = nodes->mLife ? entries->getData<EffLifeTable>(nodes->mLife) : nullptr;
    this->mPathData = nodes->mPath ? entries->getData<CSchedPathParams>(nodes->mPath) : nullptr;
    this->mSpeedData = nodes->mSpeed ? entries->getData<CSchedSpeedParams>(nodes->mSpeed) : nullptr;
    this->mDriftData = nodes->mDrift ? entries->getData<EffDriftTable>(nodes->mDrift) : nullptr;
    this->mSlotsData = nodes->mSlots ? entries->getData<CSchedSlotsParams>(nodes->mSlots) : nullptr;
    this->mRotationData = nodes->mRotation ? entries->getData<CSchedRotationParams>(nodes->mRotation) : nullptr;
    this->mSizeData = nodes->mSize ? entries->getData<CSchedSizeParams>(nodes->mSize) : nullptr;
    this->mColorData = nodes->mColor ? entries->getData<CSchedColorParams>(nodes->mColor) : nullptr;
    this->mLocalOffsetData = nodes->mLocalOffset ? entries->getData<CSchedOffsetParams>(nodes->mLocalOffset) : nullptr;

    CSchedEmitterParams* source = this->mSourceData;
    if (source != nullptr) {
        u16 off = source[-1].mExtOffset;
        this->mTrailEndData = off ? entries->getData<u8>(off) : nullptr;
    }
    CSchedSlotsParams* slots = this->mSlotsData;
    if (slots != nullptr) {
        u16 off = slots[-1].mQuadOffset;
        this->mTexScrollData = off ? entries->getData<CSchedTexScrollParams>(off) : nullptr;
    }

    this->mSource.init(this->mSourceData);
    this->mTarget.init(this->mTargetData);
    this->mSpawn.init(this->mSpawnData);
    this->mSize.init(this->mSizeData);
    this->mRotation.init(this->mRotationData, 0);
    this->mColor.init(this->mColorData);

    this->mObjFlags.mAlive = 1;
    this->mObjFlags.mSpawning = 1;
    this->mObjFlags.mIsChild = (parent >= 0);
    this->mObjFlags.mFollow = data->mFollow;
    this->mObjFlags.mOnTop = data->mOnTop;
    this->mObjFlags.mNoFog = data->mNoFog;
    if (this->mType == TYPE_VIEW_WARP || this->mType == TYPE_VIEW_STREAKS || this->mType == TYPE_VIEW_BLUR ||
        this->mType == TYPE_VIEW_ZOOM || this->mType == TYPE_SCREEN_TINT) {
        this->mObjFlags.mDrawsView = 1;
    } else {
        this->mObjFlags.mDrawsView = 0;
    }

    if (this->mSourceData != nullptr) {
        u32 v = CSchedEmitterParams::getBindType(this->mSourceData);
        s32 b = (s32)v >= 0x10 && (s32)v <= 0x14;
        this->mObjFlags.mScreenSpace = b;
    }

    if (this->mType == TYPE_TRAIL) {
        this->mObjFlags.mFollow = 3;
    }

    this->mSourceBind.setup(sched,
                  CSchedEmitterParams::getBindType(this->mSourceData),
                  CSchedEmitterParams::getName(this->mSourceData),
                  this->mType == TYPE_NODES_ABOVE);
    this->mTargetBind.setup(sched,
                  CSchedEmitterParams::getBindType(this->mTargetData),
                  CSchedEmitterParams::getName(this->mTargetData),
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
    if (this->mType == TYPE_VIEW_ZOOM) {
        if (this->mStartFrame > 0) this->mEndFrame = this->mStartFrame + 1;
    }
    if (this->mRotationData != nullptr) {
        this->mRotOrder = CERot_RemapIndex(CSchedRotationParams::getRotOrder(this->mRotationData));
    }
    if (this->mTexScrollData != nullptr) {
        this->mTexWrap0 = CSchedTexScrollParams::getWrapA(this->mTexScrollData);
        this->mTexWrap1 = CSchedTexScrollParams::getWrapB(this->mTexScrollData);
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
    ml::CVec3 pos = this->mSource.mPos;
    const ml::CMat34& mtx = this->mSourceBind.mMtx;
    if (!mtx.isIdentity()) {
        pos = mtx * pos;
    }
    return this->getDistanceFactor(pos);
}

// Spawns this frame's nodes: the rolled count thinned out by camera distance,
// two for each with SHAPE_PAIR. `parentNode` is the pool index of the node a
// child effect spawns from (-1 for a free effect).
inline void CEffectObj::spawnNodes(s16 parentNode) {
    u16 i;
    f32 factor = this->getSpawnFactor();
    const CSchedEmitterParams* anim = this->mSourceData;
    u16 count = this->mSpawn.mCount * factor;
    u8 mode = CSchedEmitterParams::getShape(anim);
    bool isPair = mode == CSchedEmitterParams::SHAPE_PAIR;
    for (i = 0; i < count; i++) {
        EffectNodeInit src;
        src.mSchedule = this->mSchedule;
        src.mOwner = this;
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

// Update for one frame: steps the curves of the emitter, notes when no more nodes come and when the last
// is gone, and spawns nodes: at the emitter, or (mIsChild) at every node of the parent effect.
void CEffectObj::update(f32 delta) {
    if (this->mTime <= 1.0f) {
        this->refreshBinds(1, nullptr);
    }
    this->mFrameDelta = delta;
    if (this->mFrameDelta <= 0.0f) {
        return;
    }

    if (this->mObjFlags.mSpawning) {
        if (this->mSchedule->isStopped()) {
            this->mObjFlags.mSpawning = 0;
        }
        if (!this->mObjFlags.mIsChild) {
            if (0.0f < this->mEndFrame && this->mEndFrame <= this->mTime) {
                this->mObjFlags.mSpawning = 0;
            }
            if (this->mSpawn.mFlags.isFinished() && this->mSpawn.mCount == 0) {
                this->mObjFlags.mSpawning = 0;
            }
        } else {
            CEffectObj* parent = SchedFx_FetchByHandle(this->mParentHandle);
            if (parent != nullptr && !parent->isAlive()) {
                this->mObjFlags.mSpawning = 0;
            }
        }
    }
    if (!this->mObjFlags.mSpawning && this->mNodeHead.mCount <= 0) {
        this->mObjFlags.mAlive = 0;
    }

    if (!this->mObjFlags.mIsChild) {
        // ---- free effect: refresh the anim records, then spawn ----
        if (isStarted(this->mStartFrame, this->mTime - 1.0f)) {
            this->mSource.advance(this->mSourceData, this->mFrameDelta, this->mSchedule);
            this->mTarget.advance(this->mTargetData, this->mFrameDelta, this->mSchedule);
            this->mSpawn.advance(this->mSpawnData, this->mFrameDelta, this->mSchedule);
            if (CSchedSizeParams::isShared(this->mSizeData)) {
                this->mSize.advance(this->mSizeData, this->mFrameDelta, this->mSchedule);
            }
            if (CSchedRotationParams::isShared(this->mRotationData)) {
                this->mRotation.advance(this->mRotationData, this->mFrameDelta, this->mSchedule);
            }
            if (CSchedColorParams::isShared(this->mColorData)) {
                this->mColor.advance(this->mColorData, this->mFrameDelta, this->mSchedule);
            }
        }

        if (!this->mObjFlags.mSpawning) {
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
        if (this->refreshBinds(0, nullptr) == 0) {
            return;
        }
        this->spawnNodes(-1);
        this->mSpawnTimer = this->mSpawn.mInterval;
    } else {
        // ---- child effect: spawn from every node of the parent effect ----
        if (!this->mObjFlags.mSpawning) {
            return;
        }
        EffectNode* node;
        EffectNodeList* chain = &SchedFx_FetchByHandle(this->mParentHandle)->mNodeHead;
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
            this->mSource.mFrame = time - 1.0f;
            this->mSource.advance(this->mSourceData, 1.0f, this->mSchedule);
            this->mTarget.mFrame = time - 1.0f;
            this->mTarget.advance(this->mTargetData, 1.0f, this->mSchedule);
            this->mSpawn.mFrame = time - 1.0f;
            this->mSpawn.advance(this->mSpawnData, 1.0f, this->mSchedule);
            if (CSchedSizeParams::isShared(this->mSizeData)) {
                this->mSize.mFrame = time - 1.0f;
                this->mSize.advance(this->mSizeData, 1.0f, this->mSchedule);
            }
            if (CSchedRotationParams::isShared(this->mRotationData)) {
                this->mRotation.mFrame = time - 1.0f;
                this->mRotation.advance(this->mRotationData, 1.0f, this->mSchedule);
            }
            if (CSchedColorParams::isShared(this->mColorData)) {
                this->mColor.mFrame = time - 1.0f;
                this->mColor.advance(this->mColorData, 1.0f, this->mSchedule);
            }
            if (this->refreshBinds(1, node) == 0) continue;
            s16 index = node->mPoolIndex;
            this->spawnNodes(index);
            node->mSpawnTimers[this->mTimerSlot] = this->mSpawn.mInterval;
        }
    }
}

// Steps the curves of the nodes and drops the nodes that have ended.
void CEffectObj::stepNodeAnims() {
    this->mNodeHead.stepAnims(this->mFrameDelta);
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
        if (!this->refreshBinds(this->mTime <= 1.0f, nullptr)) return false;
    } else {
        EffectNode* parent = SchedNode_FetchByIndex(parentNode);
        if (parent == nullptr) return false;
        if (parent->mPoolIndex < 0) return false;
        if (!this->refreshBinds(1, parent)) return false;
    }
    this->buildEmitMtx(pos, posScaled, this->mSourceBind.getMtx(), this->mSource.mRot, this->mSource.mPos);
    this->buildEmitMtx(target, targetScaled, this->mTargetBind.getMtx(), this->mTarget.mRot, this->mTarget.mPos);
    return true;
}

// Moves the nodes. Rebuilds the emit matrices (once for a free effect, for every node of a
// child effect), places new nodes and takes along those that follow the emitter (mFollow).
inline void CEffectObj::updateNodes() {
    ml::CMat34 posScaled;
    ml::CMat34 pos;
    ml::CMat34 targetScaled;
    ml::CMat34 target;
    bool valid = false;
    if (!this->mObjFlags.mIsChild) {
        valid = this->updateEmitMtx(-1, pos, posScaled, target, targetScaled);
    }

    for (EffectNode* node = this->mNodeHead.fetchHeadNode(); node != nullptr;
         node = this->mNodeHead.stepNextNode()) {
        if (this->mObjFlags.mIsChild) {
            valid = this->updateEmitMtx(node->mParentIndex, pos, posScaled, target, targetScaled);
        }
        if (valid) {
            if (!node->flags.mPlaced) {
                placeNode(node, posScaled, targetScaled, pos, target);
            }
            u32 select = this->mObjFlags.mFollow;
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
        node->move();
    }
}

void CEffectObj::updateFrame() {
    if (this->mNodeHead.mCount <= 0) return;
    updateNodes();
}

void CEffectObj::stepNodeTimes() {
    this->mNodeHead.stepTimes();
    this->mTime += this->mFrameDelta;
}

// Moves both binds along with the scene: the bone of the emitter and that of its target. The
// parameters of each say what is refreshed, `force` refreshes all of it, and a stopped effect
// leaves the target alone. `node` is the node a child effect spawns from. Returns 1 when both
// binds have something to follow.
s32 CEffectObj::refreshBinds(u32 force, EffectNode* node) {
    s32 state = CSchedEmitterParams::getRefresh(this->mSourceData);
    if (force != 0) state = SCHED_REFRESH_ALL;
    this->mSourceBind.refreshPlayer();
    if (state & SCHED_REFRESH_MATRIX) this->mSourceBind.refreshMatrix(node);
    if (state & SCHED_REFRESH_TRANS) this->mSourceBind.refreshTrans(node);

    state = CSchedEmitterParams::getRefresh(this->mTargetData);
    if (this->mFrameDelta <= 0.0f) state = 0;
    if (force != 0) state = SCHED_REFRESH_ALL;
    this->mTargetBind.refreshPlayer();
    if (state & SCHED_REFRESH_MATRIX) this->mTargetBind.refreshMatrix(node);
    if (state & SCHED_REFRESH_TRANS) this->mTargetBind.refreshTrans(node);

    s32 result = 0;
    if (this->mSourceBind.canResolveTarget() && this->mTargetBind.canResolveTarget()) {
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

// Places a new node: draws its start and its target from the shapes of the emitter and of the
// target. It heads for its own target, or along the line of the two centres when the target is a
// point. The curves of a child effect are first set to the age of the node it spawns from.
void CEffectObj::placeNode(EffectNode* node, const ml::CMat34& posScaled,
                                   const ml::CMat34& targetScaled, const ml::CMat34& posMtx,
                                   const ml::CMat34& targetMtx) {
    if (node->mParentIndex >= 0) {
        EffectNode* ref = SchedNode_FetchByIndex(node->mParentIndex);
        if (ref == nullptr) return;
        f32 time = ref->mTime;
        mSource.mFrame = time - 1.0f;
        mSource.advance(mSourceData, 0.0f, mSchedule);
        mTarget.mFrame = time - 1.0f;
        mTarget.advance(mTargetData, 0.0f, mSchedule);
        mSpawn.mFrame = time - 1.0f;
        mSpawn.advance(mSpawnData, 0.0f, mSchedule);
        if (CSchedSizeParams::isShared(mSizeData)) {
            mSize.mFrame = time - 1.0f;
            mSize.advance(mSizeData, 0.0f, mSchedule);
        }
        if (CSchedRotationParams::isShared(mRotationData)) {
            mRotation.mFrame = time - 1.0f;
            mRotation.advance(mRotationData, 0.0f, mSchedule);
        }
        if (CSchedColorParams::isShared(mColorData)) {
            mColor.mFrame = time - 1.0f;
            mColor.advance(mColorData, 0.0f, mSchedule);
        }
    }

    EffectNodeStart data;
    calcEmitPos(data.mPos, this, mSourceData, mSource, posScaled, mType == TYPE_NODES_ABOVE);
    calcEmitPos(data.mTarget, this, mTargetData, mTarget, targetScaled, false);
    if (CSchedEmitterParams::getShape(mTargetData) != CSchedEmitterParams::SHAPE_POINT) {
        setDirection(data.mDir, data.mTarget, data.mPos);
    } else {
        setDirection(data.mDir, targetScaled.getTranslation(), posScaled.getTranslation());
    }
    data.mPosMtx = posMtx;
    data.mTargetMtx = targetMtx;
    node->place(&data);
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

// Draws the nodes of an effect in the scene. This and the next three draw nothing for models, which draw
// themselves, and none while a bind has nothing to follow.
void CEffectObj::renderBase() {
    if (!this->mSourceBind.canResolveTarget()) return;
    if (!this->mTargetBind.canResolveTarget()) return;
    if (this->mObjFlags.mIsModel) return;
    if (this->mObjFlags.mDrawsView) return;
    if (this->mObjFlags.mScreenSpace) return;
    this->mNodeHead.renderDispatch(this->mSchedule->mResource);
}

// Draws the nodes of a screen effect, unless it or its schedule is to be on top.
void CEffectObj::renderInScene() {
    if (!this->mSourceBind.canResolveTarget()) return;
    if (!this->mTargetBind.canResolveTarget()) return;
    if (this->mObjFlags.mIsModel) return;
    if (this->mObjFlags.mDrawsView) return;
    if (!this->mObjFlags.mScreenSpace) return;
    u32 hide = this->mObjFlags.mOnTop || this->mSchedule->mFlags.mOnTop;
    if (hide != 0) return;
    this->mNodeHead.renderDispatch(this->mSchedule->mResource);
}

// Draws an effect that draws the view again. (name-guess)
void CEffectObj::renderViewEffects() {
    if (!this->mSourceBind.canResolveTarget()) return;
    if (!this->mTargetBind.canResolveTarget()) return;
    if (this->mObjFlags.mIsModel) return;
    if (!this->mObjFlags.mDrawsView) return;
    this->mNodeHead.renderDispatch(this->mSchedule->mResource);
}

// Draws the nodes of a screen effect that is to be on top, or whose schedule is.
void CEffectObj::renderOnTop() {
    if (!this->mSourceBind.canResolveTarget()) return;
    if (!this->mTargetBind.canResolveTarget()) return;
    if (this->mObjFlags.mIsModel) return;
    if (this->mObjFlags.mDrawsView) return;
    if (!this->mObjFlags.mScreenSpace) return;
    u32 hide = this->mObjFlags.mOnTop || this->mSchedule->mFlags.mOnTop;
    if (hide == 0) return;
    this->mNodeHead.renderDispatch(this->mSchedule->mResource);
}

s32 CEffectObj::getPriority() {
    // On the screen the priority alone counts.
    if (this->mObjFlags.mScreenSpace) {
        return this->mPriority;
    }

    ml::CVec3 pos = this->mSource.mPos;
    if (!this->mSourceBind.mMtx.isIdentity()) {
        pos = this->mSourceBind.mMtx * pos;
    }
    pos = this->mSchedule->mScene->findCamera(-1)->mTransform.mLocalMatInv * pos;
    // Else the depth in view space: one step of the priority is worth the whole range of the view.
    return this->mPriority * this->mSchedule->mScene->findCamera(-1)->mFarZ + pos.z;
}


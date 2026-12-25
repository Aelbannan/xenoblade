// Runs the actions of a model: starts them, plays their records frame by frame and picks the next one.
// See CActParamData.hpp for the data.

#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/action/CActParamAnim.hpp"

#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/util/FixStr.hpp"
#include <stdarg.h>
#include <string.h>

// Handler tables, filled by CActParamData::initParamStatics. The order of the two is retail's.
ActParamConditionFn sActParamConditions[0x66];
ActParamRecFn sActParamRecFns[ACT_REC_TYPE_COUNT];

CActParamData::CActParamData() {
    this->_pad215 = 0;
    initActParamData(0, 0, 0, 0);
}

CActParamData::~CActParamData() {}

void CActParamData::clearRecordLog() {
    this->mRecordLogPos = 0;
    for (int i = 0; i < RECORD_LOG_COUNT; i++) {
        this->mRecordLog[i] = 0xFFFF;
    }
}

// Resets everything and takes the first stream, when one is given.
void CActParamData::initActParamData(CActParamAnim* owner, CActParamAnim* callbackAnim,
                                     CScnItemAnim* anim, ActParamStream* stream) {
    this->mOwner = owner;
    unregisterActions(anim, stream);

    this->mMain.mFlags.clear();
    this->mMain.mPrevFlags.clear();
    this->mMain.mPrevActionId = 0;
    this->mMain.mActionId = 0;
    this->mMain.mLastActionId = 0;
    this->mMain.mRec = 0;
    this->mMain.mPrevRec = 0;
    this->mMain.mNextAction = 0;
    this->mMain.mNextRecord = 0;
    this->mMain.mBlendFrames = 8.0f;
    this->mMain.mBlendOutFrames = -1.0f;
    this->mMain.mPrevBlendOutFrames = -1.0f;
    this->mMain.mForceBlendOut = 0;
    this->mMain.mPrevForceBlendOut = 0;
    this->mMain.mTurnAngle = 0.0f;
    this->mMain.mPrevTurnAngle = 0.0f;
    this->mMain.mFaceOffset = 0;
    this->mMain.mAnim = 0;
    this->mMain.mNextAnimName = 0;
    this->mMain.mPrevNextAnimName = 0;
    this->mMain.mEndFrame = 0;
    this->mMain.mPrevFrame = 0.0f;
    this->mMain.mFrame = 0.0f;
    this->mMain.mStillFrames = 0;
    this->mMain.mUpdates = 0;
    this->mMain.mEndUpdates = 0;
    this->mMain.mHasLooped = 0;
    this->mMain.mElapsed = 0.0f;
    this->mMain.mLeavingRec = 0;
    this->mMain.mLeavingFrame = -1.0f;
    this->mMain.mActionWindow = 0;
    this->mMain.mHitEffect = 0;
    this->mMain.mShort7C = -1;
    this->mOverlay.mFlags.clear();
    this->mOverlay.mPrevFlags.clear();
    this->mOverlay.mPrevActionId = 0;
    this->mOverlay.mActionId = 0;
    this->mOverlay.mLastActionId = 0;
    this->mOverlay.mRec = 0;
    this->mOverlay.mPrevRec = 0;
    this->mOverlay.mNextAction = 0;
    this->mOverlay.mNextRecord = 0;
    this->mOverlay.mBlendFrames = 8.0f;
    this->mOverlay.mBlendOutFrames = -1.0f;
    this->mOverlay.mPrevBlendOutFrames = -1.0f;
    this->mOverlay.mForceBlendOut = 0;
    this->mOverlay.mPrevForceBlendOut = 0;
    this->mOverlay.mTurnAngle = 0.0f;
    this->mOverlay.mPrevTurnAngle = 0.0f;
    this->mOverlay.mFaceOffset = 0;
    this->mOverlay.mAnim = 0;
    this->mOverlay.mNextAnimName = 0;
    this->mOverlay.mPrevNextAnimName = 0;
    this->mOverlay.mEndFrame = 0;
    this->mOverlay.mPrevFrame = 0.0f;
    this->mOverlay.mFrame = 0.0f;
    this->mOverlay.mStillFrames = 0;
    this->mOverlay.mUpdates = 0;
    this->mOverlay.mEndUpdates = 0;
    this->mOverlay.mHasLooped = 0;
    this->mOverlay.mElapsed = 0.0f;
    this->mOverlay.mLeavingRec = 0;
    this->mOverlay.mLeavingFrame = -1.0f;
    this->mOverlay.mActionWindow = 0;
    this->mOverlay.mHitEffect = 0;
    this->mOverlay.mShort7C = -1;
    this->mAnimKmh = 22.0f;
    this->mStartMoveState = -1;
    this->mEndMoveState = -1;
    this->mEvent = 0;
    this->mStreamCount = 0;
    this->mFirstStream = 0;
    this->mFirstRec = 0;
    this->mWater = 0;
    this->mIsOverlayLast = 0;
    this->mForceMain = 0;
    this->mFixedEffectCount = 0;
    this->mItemVisibility = 0;
    this->mRecordLogPos = 0;
    for (int i = 0; i < RECORD_LOG_COUNT; i++) {
        this->mRecordLog[i] = 0xFFFF;
    }
    for (int i = 0; i < ACTION_COUNT; i++) {
        this->mActions[i] = NULL;
    }
    this->mCallbackAnim = callbackAnim;
    if (anim != 0 && stream != 0) {
        this->mFirstStream = stream;
        this->mFirstRec = &stream->mFirstNameRec;
        registerActions(anim, stream);
        this->mStreamAnims[this->mStreamCount] = anim;
        this->mStreams[this->mStreamCount++] = stream;
    }
}

// Frames of the blend into the current action: its own, unless the action before it gave frames for the way
// out, either for every next action or for the one that was to follow it.
float CActParamData::getBlendFrames(int isOverlay) {
    CActParamData* paramData = this;
    float frames = isOverlay != 0 ? paramData->mOverlay.mBlendFrames : paramData->mMain.mBlendFrames;
    bool isForced = isOverlay != 0 ? paramData->mOverlay.mPrevForceBlendOut != 0 : paramData->mMain.mPrevForceBlendOut != 0;
    if (isForced) {
        frames = isOverlay != 0 ? paramData->mOverlay.mPrevBlendOutFrames : paramData->mMain.mPrevBlendOutFrames;
    } else if ((isOverlay != 0 ? paramData->mOverlay.mPrevNextAnimName : paramData->mMain.mPrevNextAnimName) != 0 &&
               (isOverlay != 0 ? paramData->mOverlay.mRec : paramData->mMain.mRec) != 0) {
        const CActParamRec* rec = isOverlay != 0 ? paramData->mOverlay.mRec : paramData->mMain.mRec;
        char* name = isOverlay != 0 ? paramData->mOverlay.mPrevNextAnimName : paramData->mMain.mPrevNextAnimName;
        if (strcmp(name, rec->mAnimName) == 0 &&
            (isOverlay != 0 ? paramData->mOverlay.mPrevBlendOutFrames : paramData->mMain.mPrevBlendOutFrames) >= 0.0f) {
            frames = isOverlay != 0 ? paramData->mOverlay.mPrevBlendOutFrames : paramData->mMain.mPrevBlendOutFrames;
        }
    }
    return frames;
}

bool isEffectScaleFixed(CActParamData* data, u8 effectType) {
    int count = data->mFixedEffectCount;
    for (int i = 0; i < count; i++) {
        if (effectType == data->mFixedEffectTypes[i]) {
            return true;
        }
    }
    return false;
}

// Takes the frames that the animations of both tracks have reached.
void CActParamData::advanceFrames(float mainFrame, float overlayFrame) {
    // References keep the store program-order (retail scheduling).
    float& prevMain = this->mMain.mPrevFrame;
    float& curMain = this->mMain.mFrame;
    prevMain = curMain;
    this->mMain.mFrame = mainFrame;
    u32 countMain = this->mMain.mUpdates + 1;
    CActParamAnim* ownerMain = this->mOwner;
    this->mMain.mUpdates = countMain;
    float speedMain = ownerMain->mPlaySpeed;
    this->mMain.mElapsed = this->mMain.mElapsed + speedMain;
    if (this->mCallbackAnim->hasReachedEnd(0)) {
        this->mMain.mEndUpdates = this->mMain.mEndUpdates + 1;
    }
    u8 loopedMain;
    if (this->mMain.mFlags.test(ACT_FLAG_REPORT_LOOP)) {
        loopedMain = (this->mMain.mFrame < this->mMain.mPrevFrame && this->mMain.mElapsed > 1.0f)
                    ? 1
                    : 0;
    } else {
        loopedMain = 0;
    }
    this->mMain.mHasLooped = loopedMain;
    if (this->mMain.mFrame < this->mMain.mPrevFrame) {
        this->mMain.mPrevFrame = this->mMain.mFrame - 1.0f;
    }
    if (this->mMain.mFrame == this->mMain.mPrevFrame) {
        this->mMain.mStillFrames = this->mMain.mStillFrames + 1;
    } else {
        this->mMain.mStillFrames = 0;
    }
    float& prevOverlay = this->mOverlay.mPrevFrame;
    float& curOverlay = this->mOverlay.mFrame;
    prevOverlay = curOverlay;
    this->mOverlay.mFrame = overlayFrame;
    u32 countOverlay = this->mOverlay.mUpdates + 1;
    CActParamAnim* ownerOverlay = this->mOwner;
    this->mOverlay.mUpdates = countOverlay;
    float speedOverlay = ownerOverlay->mPlaySpeed;
    this->mOverlay.mElapsed = this->mOverlay.mElapsed + speedOverlay;

    if (this->mCallbackAnim->hasReachedEnd(1)) {
        this->mOverlay.mEndUpdates = this->mOverlay.mEndUpdates + 1;
    }
    u8 loopedOverlay;
    if (this->mOverlay.mFlags.test(ACT_FLAG_REPORT_LOOP)) {
        loopedOverlay = (this->mOverlay.mFrame < this->mOverlay.mPrevFrame &&
                 this->mOverlay.mElapsed > 1.0f)
                    ? 1
                    : 0;
    } else {
        loopedOverlay = 0;
    }
    this->mOverlay.mHasLooped = loopedOverlay;
    if (this->mOverlay.mFrame < this->mOverlay.mPrevFrame) {
        this->mOverlay.mPrevFrame = this->mOverlay.mFrame - 1.0f;
    }
    if (this->mOverlay.mFrame == this->mOverlay.mPrevFrame) {
        this->mOverlay.mStillFrames = this->mOverlay.mStillFrames + 1;
    } else {
        this->mOverlay.mStillFrames = 0;
    }
    if (this->mMain.mFlags.test(ACT_FLAG_SET_GATE)) {
        CActParamAnim::setAnimGate();
    }
}

inline CScnItemAnim* CActParamData::findRecAnim(const CActParamRec* rec) const {
    for (int i = 0; i < mStreamCount; i++) {
        const ActParamStream* stream = mStreams[i];
        u32 size = stream->mSize;
        if ((const u8*)stream < (const u8*)rec && (const u8*)stream + size > (const u8*)rec) {
            return mStreamAnims[i];
        }
    }
    return NULL;
}

u32 CActParamData::startAction(int* out, u32 actionId, u8 forceMain, u32 gate) {
    if (mForceMain == 0) {
        mForceMain = forceMain;
    }
    u32 mainFlags = mMain.mFlags.mFlags;
    mForceMain = (mForceMain | ((mainFlags >> 15) & 1)) != 0;

    if (mFirstRec == NULL || actionId == 0 || actionId >= ACTION_COUNT) {
        *out = -1;
        return 0;
    }
    if (mActions[actionId] == NULL) {
        *out = -1;
        return 0;
    }
    if ((mainFlags & ACT_FLAG_OVERLAY) != 0) {
        mForceMain = 1;
    }
    CActParamRec* rec = mActions[actionId];

    if ((rec->mFlags & ACT_FLAG_OVERLAY) != 0 && gate == 0 && mForceMain == 0) {
        if (rec->mActionId != 0) {
            mOverlay.mPrevActionId = mOverlay.mActionId;
            mOverlay.mActionId = rec->mActionId;
        }
        if (checkConditions(mActions[actionId], 1, 0) != 0) {
            mOverlay.mPrevFrame = 0.0f;
            mOverlay.mFrame = 0.0f;
            mOverlay.mStillFrames = 0;
            *out = -1;
            return 0;
        }
        mOverlay.mAnim = findRecAnim(rec);
        startRecord(out, rec, mForceMain, gate);
        mOverlay.mPrevFrame = 0.0f;
        mOverlay.mFrame = 0.0f;
        mOverlay.mStillFrames = 0;
        return 1;
    }
    if (rec->mActionId != 0) {
        mMain.mPrevActionId = mMain.mActionId;
        mMain.mActionId = rec->mActionId;
    }
    if (checkConditions(mActions[actionId], 0, 0) != 0) {
        mMain.mPrevFrame = 0.0f;
        mMain.mFrame = 0.0f;
        mMain.mStillFrames = 0;
        *out = -1;
        return 0;
    }
    mMain.mAnim = findRecAnim(rec);
    startRecord(out, rec, mForceMain, gate);
    mMain.mPrevFrame = 0.0f;
    mMain.mFrame = 0.0f;
    mMain.mStillFrames = 0;
    return 0;
}

// The record `size` bytes behind `rec`. Byte is u8, or const u8 to walk a const stream.
template <typename To, typename Byte, typename From>
static inline To* recordBehind(From* rec, u16 size) {
    return reinterpret_cast<To*>(reinterpret_cast<Byte*>(rec) + size);
}

static inline ActParamRecHead* nextRec(ActParamRecHead* rec) {
    return recordBehind<ActParamRecHead, u8>(rec, rec->mSize);
}
static inline const ActParamRecHead* nextRec(const ActParamRecHead* rec) {
    return recordBehind<const ActParamRecHead, const u8>(rec, rec->mSize);
}

inline void CActParamData::logRecord(const ActParamRecHead* rec) {
    u16 number = rec->mNumber;
    u32 i;
    for (i = 0; i < mStreamCount; i++) {
        const ActParamStream* stream = mStreams[i];
        if ((const u8*)stream <= (const u8*)rec && (const u8*)stream + stream->mSize > (const u8*)rec) {
            break;
        }
    }
    // Numbers of later streams are marked.
    u16 flag = i != 0 ? 0x8000 : 0;
    mRecordLog[mRecordLogPos++] = number | flag;
    if (mRecordLogPos >= RECORD_LOG_COUNT) {
        mRecordLogPos = 0;
    }
}

// Track being checked, for actStartAfterUpdates and actStartAfterEndUpdates.
static CActParamTrack* spCurTrack;

int CActParamData::checkConditions(const CActParamRec* opening, int isOverlay, u32 gate) {
    CActParamTrack* track = isOverlay != 0 ? &mOverlay : &mMain;
    spCurTrack = track;
    const ActParamRecHead* rec = nextRec(&opening->mHead);
    for (; rec->mType > ACT_REC_END; rec = nextRec(rec)) {
        u16 type = rec->mType;
        if (gate != 0 && type != ACT_REC_START_CONDITION && type != ACT_REC_NAME) {
            break;
        }
        if (type == ACT_REC_START_CONDITION && sActParamRecFns[type](2, this, track, rec) != 0) {
            logRecord(rec);
            logRecord(&opening->mHead);
            return 1;
        }
    }
    return 0;
}

int CActParamData::startRecord(int* out, const CActParamRec* rec, u8 forceMain, u32 gate) {
    if (mForceMain == 0) {
        mForceMain = forceMain;
    }
    mForceMain = (mForceMain | mMain.mFlags.bit(15)) != 0;

    if (rec == NULL || mFirstRec == NULL) {
        *out = -1;
        return 0;
    }
    if (rec->mHead.mType != ACT_REC_ACTION) {
        *out = -1;
        return 0;
    }
    int isOverlay = 0;
    if ((rec->mFlags & ACT_FLAG_OVERLAY) != 0 && gate == 0 && mForceMain == 0) {
        isOverlay = 1;
    }
    if (checkConditions(rec, isOverlay, 1) != 0) {
        if (isOverlay != 0) {
            mOverlay.mPrevFrame = 0.0f;
            mOverlay.mFrame = 0.0f;
            mOverlay.mStillFrames = 0;
        } else {
            mMain.mPrevFrame = 0.0f;
            mMain.mFrame = 0.0f;
            mMain.mStillFrames = 0;
        }
        *out = -1;
        return 0;
    }
    if (isOverlay != 0) {
        fireLeaveEvents(&mOverlay);
        *out = openRecord(&mOverlay, rec);
        if (*out >= 0) {
            mIsOverlayLast = 1;
        }
        return 1;
    }
    fireLeaveEvents(&mMain);
    if ((rec->mFlags & ACT_FLAG_KEEP_OVERLAY) == 0) {
        fireLeaveEvents(&mOverlay);
    }
    *out = openRecord(&mMain, rec);
    mIsOverlayLast = 0;
    return 0;
}

int CActParamData::openRecord(CActParamTrack* track, const CActParamRec* opening) {
    if (opening->mActionId != 0) {
        track->mActionId = opening->mActionId;
    }
    if (track->mRec != NULL) {
        track->mPrevFlags.mFlags = track->mRec->mFlags;
    }
    track->mPrevRec = track->mRec;
    track->mRec = opening;
    track->mNextAction = 0;
    track->mBlendFrames = 8.0f;
    track->mNextRecord = 0;
    track->mEndFrame = 9999;
    track->mFlags.mFlags = opening->mFlags;
    track->mShort7C = -1;
    track->mPrevBlendOutFrames = track->mBlendOutFrames;
    track->mPrevForceBlendOut = track->mForceBlendOut;
    track->mForceBlendOut = 0;
    track->mBlendOutFrames = -1.0f;
    track->mPrevTurnAngle = track->mTurnAngle;
    track->mTurnAngle = 0.0f;
    track->mFaceOffset = 0;
    track->mElapsed = 0.0f;
    track->mHitEffect = 0;
    track->mPrevNextAnimName = track->mNextAnimName;
    track->mNextAnimName = 0;
    mStartMoveState = -1;
    mEndMoveState = -1;
    mItemVisibility = 0;
    mWater = 0;
    track->mUpdates = 0;
    track->mEndUpdates = 0;
    track->mActionWindow = 0;
    mAnimKmh = 22.0f;

    for (const ActParamRecHead* rec = nextRec(&track->mRec->mHead); rec->mType > ACT_REC_END; rec = nextRec(rec)) {
        sActParamRecFns[rec->mType](4, this, track, rec);
    }
    track->mAnim = findRecAnim(opening);
    int anim = opening->mAnimIndex;
    mForceMain = 0;
    return anim;
}

// Fires the item mount events without a frame of the previous action.
void CActParamData::fireLeaveItemMounts() {
    const CActParamTrack& track = mMain;
    if (track.mPrevRec == NULL) {
        return;
    }
    const ActParamEventRec* rec = static_cast<const ActParamEventRec*>(nextRec(&mMain.mPrevRec->mHead));
    // Retail tests the type behind the bodies. A for loop with a switch or ifs puts the tests in
    // front of them, so the jumps stay until its source shape is known.
    goto check;
fire:
    if (rec->mFrame == 0 && mEvent != NULL) {
        mEvent->onItemMount(mOwner, rec->mArg0, rec->mArg1);
    }
next:
    rec = static_cast<const ActParamEventRec*>(nextRec(rec));
check:
    if (rec->mType > ACT_REC_END) {
        if (rec->mType == ACT_REC_ITEM_MOUNT) {
            goto fire;
        }
        goto next;
    }
}

void IActParamEvent::onItemMount(CActParamAnim*, int, int) {}

int CActParamData::hasLooped(u32 isOverlay) {
    if (isOverlay != 0) {
        return this->mOverlay.mHasLooped;
    }
    return this->mMain.mHasLooped;
}

int CActParamData::updateTracks() {
    int overlay = updateTrack(&this->mOverlay);
    int main = updateTrack(&this->mMain);
    return (main | overlay) != 0;
}

// Runs the records of the current action. Returns 1 when another one was started.
int CActParamData::updateTrack(CActParamTrack* track) {
    const CActParamRec* head = track->mRec;
    if (head == NULL || mCallbackAnim == NULL) {
        return 0;
    }
    if (checkConditions(head, track == &mOverlay, 0) != 0) {
        return 1;
    }
    for (const ActParamRecHead* rec = nextRec(&track->mRec->mHead); rec->mType > ACT_REC_END; rec = nextRec(rec)) {
        if (sActParamRecFns[rec->mType](9, this, track, rec) != 0) {
            logRecord(rec);
            logRecord(&head->mHead);
            return 1;
        }
    }

    if (track->mNextAction != 0) {
        if (mCallbackAnim->startNextAction(track->mNextAction, track == &mOverlay) != 0) {
            return 1;
        }
    } else if (track->mNextRecord != 0) {
        if (mCallbackAnim->startNextAction(track->mNextRecord, track == &mOverlay) != 0) {
            return 1;
        }
    }
    if (track->mActionWindow != NULL) {
        if (mCallbackAnim->checkDelayedAnim() != 0) {
            return 1;
        }
    }
    return 0;
}

void CActParamData::fireOverlayLeaveEvents() {
    this->fireLeaveEvents(&this->mOverlay);
}

// A frame is due when it lies in (mPrevFrame, mFrame] while the action plays forwards, or on the first update
// that stands on it.
static inline float actParamPlaySpeed(CActParamData* data) {
    return data->mOwner->mPlaySpeed;
}

static inline bool actParamPastStart(CActParamData* data, CActParamTrack* track, float t) {
    return t > track->mPrevFrame && actParamPlaySpeed(data) > 0.0f;
}

static inline bool actParamInWindow(CActParamData* data, CActParamTrack* track, float t) {
    return t <= track->mFrame && actParamPastStart(data, track, t);
}

static inline bool actParamAtStart(CActParamData* data, CActParamTrack* track, float t) {
    return t == track->mPrevFrame && actParamPlaySpeed(data) > 0.0f;
}

static inline bool actParamAtPoint(CActParamData* data, CActParamTrack* track, float t) {
    return t == track->mFrame && actParamAtStart(data, track, t);
}

static inline bool actParamFirstHit(CActParamData* data, CActParamTrack* track, float t) {
    return actParamAtPoint(data, track, t) && track->mStillFrames < 1;
}

static inline bool actParamShouldFire(CActParamData* data, CActParamTrack* track, float t) {
    if (track->mPrevFrame <= 0.0f && track->mFrame >= 8.0f) {
        return false;
    }
    return actParamInWindow(data, track, t) || actParamFirstHit(data, track, t);
}

// Sends a request event that is due. `isLeaving`: the action is being left, so
// a request still ahead, or without a frame, goes out too.
static inline void fireRequest(CActParamData* data, CActParamTrack* track, const ActParamEventRec* rec, int isLeaving) {
    float t = rec->mFrame;
    if (0.0f == t) {
        t = data->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(data, track, t) ||
        ((rec->mFrame == 0 || track->mLeavingFrame < rec->mFrame) && isLeaving != 0)) {
        if (data->mEvent != NULL) {
            data->mEvent->dispatchRequest(data->mOwner, reinterpret_cast<const CfMoveReqParam*>(rec));
        }
    }
}

// `isLeaving`: the action is being left, so an event still ahead fires too.
static inline bool actParamShouldFireEnd(CActParamData* data, CActParamTrack* track, float t, int isLeaving) {
    if (isLeaving == 0 && track->mPrevFrame <= 0.0f && track->mFrame >= 8.0f) {
        return false;
    }
    return actParamInWindow(data, track, t) || actParamFirstHit(data, track, t) ||
           (isLeaving != 0 && t >= track->mFrame);
}

// Fires the events of the action being left that are still ahead.
void CActParamData::fireLeaveEvents(CActParamTrack* track) {
    const CActParamRec* head = track->mLeavingRec;
    if (head == NULL || mCallbackAnim == NULL) {
        return;
    }
    const ActParamEventRec* rec;
    int fireMounts = (head->mFlags >> 9) & 1;
    rec = static_cast<const ActParamEventRec*>(nextRec(&head->mHead));
    // The same shape as fireLeaveItemMounts.
    goto check;
fireMount:
    if (fireMounts != 0) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFireEnd(this, track, t, 1) && mEvent != NULL) {
            mEvent->onItemMount(mOwner, rec->mArg0, rec->mArg1);
        }
    }
    goto next;
fireRequestRec:
    fireRequest(this, track, rec, 1);
    goto next;
fireRegion:
    fireRegionEvent(track, rec, 1);
next:
    rec = static_cast<const ActParamEventRec*>(nextRec(rec));
check:
    if (rec->mType > ACT_REC_END) {
        if (rec->mType == ACT_REC_ITEM_MOUNT) {
            goto fireMount;
        } else if (rec->mType == ACT_REC_REQUEST) {
            goto fireRequestRec;
        } else if (rec->mType == ACT_REC_REGION) {
            goto fireRegion;
        }
        goto next;
    }
}

void IActParamEvent::onBattleEntry(CActParamAnim*) {}

void IActParamEvent::driveRequest(CActParamAnim*, const CfMoveParam*) {}

void IActParamEvent::dispatchRequest(CActParamAnim*, const CfMoveReqParam*) {}

void IActParamEvent::driveMoveSounds(CActParamAnim*, const CfMoveSndParam*) {}

// Event with two frames (type 0x14): region 0 at the first, region 1 at the second. Without frames the state
// of the owner decides.
int CActParamData::fireRegionEvent(CActParamTrack* track, const ActParamEventRec* rec, int isLeaving) {
    if (mEvent == NULL) {
        return 0;
    }
    if (rec->mFrame == 0 && rec->mEndFrame == 0) {
        if (mOwner->checkAnimDist(0)) {
            mEvent->matchIdSetRegion(mOwner, 0);
            return 1;
        }
        if (mOwner->callAttachFn(0) || isLeaving != 0) {
            mEvent->matchIdSetRegion(mOwner, 1);
            return 1;
        }
    } else {
        if (isLeaving == 0) {
            float t = rec->mFrame;
            if (0.0f == t) {
                t = mOwner->getAttachedAnimRate();
            }
            if (actParamShouldFire(this, track, t)) {
                mEvent->matchIdSetRegion(mOwner, 0);
                return 1;
            }
        }

        float t = rec->mEndFrame;
        if (0.0f == t) {
            t = mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFireEnd(this, track, t, isLeaving)) {
            mEvent->matchIdSetRegion(mOwner, 1);
            return 1;
        }
    }
    return 0;
}

void IActParamEvent::matchIdSetRegion(CActParamAnim*, u32) {}

void IActParamEvent::driveTransition(CActParamAnim*, u32, const CActParamRec*, u32, u32) {}

void IActParamEvent::triggerCamShake(CActParamAnim*, CfMoveCd460Arg*) {}

// Tells the receiver which action was started on a track, and after which one.
void CActParamData::notifyTransition(u32 isOverlay) {
    CActParamData* paramData = this;
    CActParamTrack* track = isOverlay != 0 ? &paramData->mOverlay : &paramData->mMain;
    if ((track->mFlags.mFlags & ACT_FLAG_NO_TRANSITION) != 0) {
        return;
    }
    if (isOverlay != 0) {
        // The overlay has started the action when it has no number of its own.
        if (track->mActionId == 0) {
            track->mActionId = paramData->mMain.mActionId;
            paramData->mMain.mActionId = paramData->mMain.mPrevActionId;
        } else {
            track->mPrevActionId = track->mActionId;
            track->mActionId = 0;
        }
        if (track->mActionId == 0) {
            return;
        }
        if (track->mActionId == 2 && track->mPrevActionId == 2) {
            track->mPrevActionId = 0;
        }
    } else {
        // Coming from an action that ended on the overlay.
        if (paramData->mOverlay.mLastActionId != 0) {
            track->mPrevActionId = paramData->mOverlay.mLastActionId;
            paramData->mOverlay.mLastActionId = 0;
        }
    }
    if (track->mRec == 0) {
        return;
    }
    if (paramData->mEvent == 0) {
        return;
    }
    u32 tick = paramData->mOwner->getAnimTick();
    paramData->mEvent->driveTransition(paramData->mOwner, track->mActionId, track->mRec, track->mPrevActionId, tick);
}

static inline CActParamRec* nextParamRec(CActParamRec* rec) {
    return recordBehind<CActParamRec, u8>(rec, rec->mHead.mSize);
}

// Finds the animations of a stream's actions and enters the actions into the table. An action with a name record
// does not replace one that is there. A stream that is new also gets its own names resolved.
int CActParamData::registerActions(CScnItemAnim* anim, ActParamStream* stream) {
    if (stream->mMode10 != 3) {
        return 0;
    }
    CActParamRec* rec;
    ActParamNameRec* names = &stream->mFirstNameRec;
    rec = &stream->mFirstRec;
    stream->mUseCount++;
    for (;;) {
        u16 type = rec->mHead.mType;
        if (type == ACT_REC_ACTION) {
            if ((s8)rec->mAnimName[0] != 0) {
                rec->mAnimIndex = anim->findChrIndex(rec->mAnimName);
            }
            u32 actionId = rec->mActionId;
            if (actionId != 0) {
                CActParamRec** slot = &this->mActions[actionId];
                CActParamRec* next = nextParamRec(rec);
                if (*slot == 0) {
                    *slot = rec;
                } else if (next->mHead.mType != ACT_REC_NAME) {
                    *slot = rec;
                }
            }
        } else if (type == ACT_REC_END) {
            break;
        }
        rec = nextParamRec(rec);
    }
    int misses = 0;
    if (stream->mUseCount == 1) {
        stream->mPrev = 0;
        stream->mNext = 0;
        misses = resolveNames(names, names);
    }
    if (stream->mSelf == 0) {
        stream->mSelf = stream;
    }
    return misses;
}

void CActParamData::unregisterActions(CScnItemAnim* anim, ActParamStream* stream) {
    if (anim == 0) return;
    if (stream->mUseCount == 0) return;
    ActParamNameRec* names = &stream->mFirstNameRec;
    CActParamRec* rec = &stream->mFirstRec;
    for (;;) {
        u16 type = rec->mHead.mType;
        if (type == ACT_REC_ACTION) {
            rec->mAnimIndex = -1;
            u32 actionId = rec->mActionId;
            if (actionId != 0) {
                CActParamRec* current = this->mActions[actionId];
                if (current == rec) {
                    this->mActions[actionId] = 0;
                }
            }
        } else if (type == ACT_REC_END) {
            break;
        }
        rec = nextParamRec(rec);
    }
    clearNameLinks(names, names);
}

// Enters the actions of a stream into the table where there is room.
void CActParamData::claimActions(ActParamStream* stream) {
    CActParamRec* rec = &stream->mFirstRec;
    for (;;) {
        u16 type = rec->mHead.mType;
        if (type == ACT_REC_ACTION) {
            u32 actionId = rec->mActionId;
            if (actionId != 0) {
                CActParamRec** slot = &this->mActions[actionId];
                CActParamRec* next = nextParamRec(rec);
                if (*slot == 0) {
                    *slot = rec;
                } else if (next->mHead.mType != ACT_REC_NAME) {
                    *slot = rec;
                }
            }
        } else if (type == ACT_REC_END) {
            return;
        }
        rec = nextParamRec(rec);
    }
}

static inline ActParamNameRec* nextNameRec(ActParamNameRec* rec) {
    return static_cast<ActParamNameRec*>(nextRec(rec));
}

inline ActParamNameRec* CActParamData::findNameRec(ActParamNameRec* rec, const char* name) {
    if (mFirstRec == NULL) {
        return NULL;
    }
    ActParamNameRec* found = NULL;
    for (;;) {
        u16 type = rec->mType;
        if (type == ACT_REC_ACTION) {
            found = rec;
        } else if (type == ACT_REC_NAME) {
            if (strcmp(rec->mName, name) == 0) {
                return found;
            }
        } else if (type == ACT_REC_END) {
            break;
        }
        rec = nextNameRec(rec);
    }
    return NULL;
}

int CActParamData::resolveNames(ActParamNameRec* names, ActParamNameRec* rec) {
    int misses = 0;
    for (;; rec = nextNameRec(rec)) {
        if (rec->mType == ACT_REC_START_CONDITION) {
            ActParamNameRec* found = findNameRec(names, rec->mTargetName);
            if (found != NULL) {
                if (rec->mStartRec == NULL) {
                    rec->mStartRec = found;
                }
            } else {
                misses++;
            }
        } else if (rec->mType == ACT_REC_NEXT_RECORD) {
            ActParamNameRec* found = findNameRec(names, rec->mName);
            if (found != NULL) {
                if (rec->mNextRec == NULL) {
                    rec->mNextRec = found;
                }
            } else {
                misses++;
            }
        } else if (rec->mType == ACT_REC_END) {
            break;
        }
    }
    return misses;
}

int CActParamData::clearNameLinks(ActParamNameRec* names, ActParamNameRec* rec) {
    int misses = 0;
    for (;;) {
        u16 type = rec->mType;
        if (type == ACT_REC_START_CONDITION) {
            if (findNameRec(names, rec->mTargetName) != NULL) {
                rec->mStartRec = NULL;
            } else {
                misses++;
            }
        } else if (type == ACT_REC_NEXT_RECORD) {
            if (findNameRec(names, rec->mName) != NULL) {
                rec->mNextRec = NULL;
            } else {
                misses++;
            }
        } else if (type == ACT_REC_END) {
            break;
        }
        rec = nextNameRec(rec);
    }
    return misses;
}

// Appends a stream to the list and resolves the names between it and the others.
void CActParamData::addStream(CScnItemAnim* anim, ActParamStream* stream) {
    registerActions(anim, stream);
    this->mStreamAnims[this->mStreamCount] = anim;
    this->mStreams[this->mStreamCount++] = stream;
    if (stream->mUseCount <= 1) {
        ActParamStream* node = this->mFirstStream;
        for (;;) {
            if (node != stream) {
                resolveNames(&node->mFirstNameRec, &stream->mFirstNameRec);
                resolveNames(&stream->mFirstNameRec, &node->mFirstNameRec);
            }
            if (node->mNext == 0) {
                node->mNext = stream;
                stream->mPrev = node;
                break;
            }
            node = node->mNext;
        }
    }
}

// Takes a stream out of the list and enters the actions of the others again.
// Returns 1 when the current action was one of its actions.
int CActParamData::removeStream(CScnItemAnim* anim) {
    int i;
    ActParamStream* cur = mFirstStream;
    ActParamStream* headNext = cur->mNext;
    ActParamStream* stream = NULL;
    for (i = 0; i < mStreamCount; i++) {
        if (mStreamAnims[i] == anim) {
            stream = mStreams[i];
            break;
        }
    }
    if (stream->mMode10 != 3) {
        return 1;
    }
    if (--stream->mUseCount == 0) {
        for (;;) {
            if (cur == stream) {
                if (cur->mPrev != NULL) {
                    cur->mPrev->mNext = cur->mNext;
                }
                if (cur->mNext != NULL) {
                    cur->mNext->mPrev = cur->mPrev;
                }
                cur->mPrev = NULL;
                cur->mNext = NULL;
                dropStream(anim);
                break;
            }
            cur = cur->mNext;
            if (cur == NULL) {
                return 0;
            }
        }
        if (mFirstStream == stream) {
            mFirstStream = headNext;
        }
        // Drop the links between this stream and every other one.
        ActParamStream* it = mFirstStream;
        while (it != NULL) {
            if (it != stream) {
                clearNameLinks(&it->mFirstNameRec, &stream->mFirstNameRec);
                clearNameLinks(&stream->mFirstNameRec, &it->mFirstNameRec);
            }
            if (it == it->mNext) {
                break;
            }
            it = it->mNext;
        }
        unregisterActions(anim, stream);
        it = mFirstStream;
        while (it != NULL) {
            claimActions(it);
            if (it == it->mNext) {
                break;
            }
            it = it->mNext;
        }
        if (mMain.mAnim == anim) {
            mStartMoveState = 0;
            mMain.mAnim = NULL;
            mMain.mActionId = 0;
            return 1;
        }
    }
    return 0;
}

float CActParamData::getSwimDepth() {
    ActParamWaterRec* rec = mWater;
    if (rec == NULL) {
        return -1.0f;
    }
    return rec->mSwimDepth;
}

float CActParamData::getSwimHeight() {
    ActParamWaterRec* rec = mWater;
    if (rec == NULL) {
        return -1.0f;
    }
    return rec->mSwimHeight;
}

// Ends the action on the overlay but keeps its number for notifyTransition.
void CActParamData::resetOverlay() {
    u32 lastActionId = mOverlay.mActionId;
    if (mOverlay.mPrevActionId == 2) lastActionId = mOverlay.mPrevActionId;
    mOverlay.mFlags.clear();
    mOverlay.mPrevFlags.clear();
    mOverlay.mPrevActionId = 0;
    mOverlay.mActionId = 0;
    mOverlay.mRec = 0;
    mOverlay.mPrevRec = 0;
    mOverlay.mNextAction = 0;
    mOverlay.mNextRecord = 0;
    mOverlay.mBlendFrames = 8.0f;
    mOverlay.mBlendOutFrames = -1.0f;
    mOverlay.mPrevBlendOutFrames = -1.0f;
    mOverlay.mForceBlendOut = 0;
    mOverlay.mPrevForceBlendOut = 0;
    mOverlay.mTurnAngle = 0.0f;
    mOverlay.mPrevTurnAngle = 0.0f;
    mOverlay.mFaceOffset = 0;
    mOverlay.mAnim = 0;
    mOverlay.mNextAnimName = 0;
    mOverlay.mPrevNextAnimName = 0;
    mOverlay.mEndFrame = 0;
    mOverlay.mPrevFrame = 0.0f;
    mOverlay.mFrame = 0.0f;
    mOverlay.mStillFrames = 0;
    mOverlay.mUpdates = 0;
    mOverlay.mEndUpdates = 0;
    mOverlay.mHasLooped = 0;
    mOverlay.mElapsed = 0.0f;
    mOverlay.mLeavingRec = 0;
    mOverlay.mLeavingFrame = -1.0f;
    mOverlay.mActionWindow = 0;
    mOverlay.mHitEffect = 0;
    mOverlay.mShort7C = -1;
    mOverlay.mLastActionId = lastActionId;
}

const char* CActParamData::getOverlayAnimName() {
    const CActParamRec* rec = this->mOverlay.mRec;
    return rec ? rec->mAnimName : 0;
}

int CActParamData::hasOverlay() {
    int result = 0;
    if (this->mOverlay.mRec != 0 || this->mOverlay.mPrevRec != 0)
        result = 1;
    return result;
}

// The actions that run now are about to be replaced.
void CActParamData::saveLeaving() {
    this->mMain.mLeavingRec = this->mMain.mRec;
    this->mMain.mLeavingFrame = this->mMain.mFrame;
    this->mOverlay.mLeavingRec = this->mOverlay.mRec;
    this->mOverlay.mLeavingFrame = this->mOverlay.mFrame;
}

void CActParamData::clearLeaving() {
    float defaultValue = -1.0f;
    this->mMain.mLeavingRec = 0;
    this->mMain.mLeavingFrame = defaultValue;
    this->mOverlay.mLeavingRec = 0;
    this->mOverlay.mLeavingFrame = defaultValue;
}

// The window of the main track counts before that of the overlay.
int CActParamData::getActionStartFrame() {
    CActParamTrack* track = &this->mMain;
    if (this->mMain.mActionWindow == 0)
        track = &this->mOverlay;
    ActParamActionWindowRec* window = track->mActionWindow;
    if (window == NULL)
        return -1;
    return window->mStartFrame;
}

int CActParamData::getActionLatchFrame() {
    CActParamTrack* track = &this->mMain;
    if (this->mMain.mActionWindow == 0)
        track = &this->mOverlay;
    ActParamActionWindowRec* window = track->mActionWindow;
    if (window == NULL)
        return -1;
    return window->mLatchFrame;
}

void CActParamData::clearActionWindow() {
    this->mMain.mActionWindow = 0;
    this->mOverlay.mActionWindow = 0;
}

int CActParamData::getFaceOffset(int isOverlay) {
    CActParamTrack* track;
    if (isOverlay != 0) {
        track = &this->mOverlay;
    } else {
        track = &this->mMain;
    }
    const ActParamFaceOffsetRec* rec = track->mFaceOffset;
    if (rec == NULL) {
        return 0;
    }
    s16 from = rec->mFromFrame;
    if (from == 0) {
        return rec->mAngle;
    }
    if ((float)from > track->mFrame) {
        return 0;
    }
    if ((float)from <= track->mFrame) {
        s16 to = rec->mToFrame;
        if (to == 0 || (float)to > track->mFrame) {
            return rec->mAngle;
        }
    }
    return 0;
}

ActParamHitEffectRec* CActParamData::getHitEffect() {
    if (mMain.mRec != 0) {
        ActParamHitEffectRec* p = mMain.mHitEffect;
        if (p != 0) {
            return p;
        }
    }
    if (mOverlay.mRec != 0) {
        ActParamHitEffectRec* p = mOverlay.mHitEffect;
        if (p != 0) {
            return p;
        }
    }
    return 0;
}

int actParamZero0(CActParamAnim*, u32, u32) {
    return 0;
}

// Start conditions (sActParamConditions), called with the action to start. name-guess: each is named after the
// condition of CActParamAnim that it asks.
void actAnimVt34(CActParamAnim* anim, u32 a) { anim->fireBlendGate(a); }

void actStartAlways(CActParamAnim* anim, u32 a) { anim->startAlways(a); }

void actStartIfTurnRight(CActParamAnim* anim, u32 a) { anim->startIfTurnRight(a); }

void actStartIfTurnFarRight(CActParamAnim* anim, u32 a) { anim->startIfTurnFarRight(a); }

void actStartIfTurnLeft(CActParamAnim* anim, u32 a) { anim->startIfTurnLeft(a); }

void actStartIfTurnFarLeft(CActParamAnim* anim, u32 a) { anim->startIfTurnFarLeft(a); }

void actStartByChance(CActParamAnim* anim, u32 a, u32 b) { anim->startByChance(a, (u32)(u16)b); }

void actStartIfNotRunning(CActParamAnim* anim, u32 a) { anim->startIfNotRunning(a); }

void actStartIfRunning(CActParamAnim* anim, u32 a) { anim->startIfRunning(a); }

void actStartIfMoving(CActParamAnim* anim, u32 a) { anim->startIfMoving(a); }

void actStartIfStopped(CActParamAnim* anim, u32 a) { anim->startIfStopped(a); }

void actStartIfJump(CActParamAnim* anim, u32 a) { anim->startIfJump(a); }

void actStartIfBattleStart(CActParamAnim* anim, u32 a) { anim->startIfBattleStart(a); }

void actStartIfBattleEnd(CActParamAnim* anim, u32 a) { anim->startIfBattleEnd(a); }

void actStartIfAction(CActParamAnim* anim, u32 a) { anim->startIfAction(a); }

void actStartFallAnim(CActParamAnim* anim, u32 a) { anim->startFallAnim(a); }

void actStartIfMoveForward(CActParamAnim* anim, u32 a) { anim->startIfMoveForward(a); }

void actStartIfMoveLeft(CActParamAnim* anim, u32 a) { anim->startIfMoveLeft(a); }

void actStartIfMoveRight(CActParamAnim* anim, u32 a) { anim->startIfMoveRight(a); }

void actStartIfMoveBack(CActParamAnim* anim, u32 a) { anim->startIfMoveBack(a); }

void actStartIfMoveState(CActParamAnim* anim, u32 a, s32 b) { anim->startIfMoveState(a, b); }

void actStartIfSubIndex(CActParamAnim* anim, u32 a, s32 b) { anim->startIfSubIndex(a, b); }

void actStartKnockBack(CActParamAnim* anim, u32 a) { anim->startKnockBack(a); }

void actStartBlowAway(CActParamAnim* anim, u32 a) { anim->startBlowAway(a); }

void actStartIfLanded(CActParamAnim* anim, u32 a) { anim->startIfLanded(a); }

void actStartJump(CActParamAnim* anim, u32 a) { anim->startJump(a); }

void actStartIfOnGround(CActParamAnim* anim, u32 a) { anim->startIfOnGround(a); }

void actStartIfHardLanded(CActParamAnim* anim, u32 a) { anim->startIfHardLanded(a); }

void actStartIfAction01(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 1); }

void actStartIfAction02(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 2); }

int actStartIfAction03(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 3); }

int actStartIfAction04(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 4); }

int actStartIfAction05(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 5); }

int actStartIfAction06(CActParamAnim* anim, int a) { return anim->startIfActionNo((u32)a, 6); }

int actStartIfAction07(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 7); }

int actStartIfAction08(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 8); }

int actStartIfAction09(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 9); }

int actStartIfAction10(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 10); }

int actStartIfAction11(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 11); }

int actStartIfAction12(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 12); }

int actStartIfAction13(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 13); }

int actStartIfAction14(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 14); }

int actStartIfAction15(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 15); }

int actStartIfAction16(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 16); }

int actStartIfAction17(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 17); }

void actStartIfAction18(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x12); }

int actStartIfAction19(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 19); }

int actStartIfAction20(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 20); }

int actStartIfAction21(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 21); }

int actStartIfAction22(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 22); }

int actStartIfAction23(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 23); }

int actStartIfAction24(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 24); }

int actStartIfAction25(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 25); }

int actStartIfAction26(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 26); }

int actStartIfAction27(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 27); }

int actStartIfAction28(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 28); }

int actStartIfAction29(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 29); }

int actStartIfAction30(CActParamAnim* anim, int a) { return anim->startIfActionNo((u32)a, 30); }

int actStartIfAction31(CActParamAnim* anim, u32 a) { return anim->startIfActionNo(a, 31); }

void actStartIfAction32(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x20); }

void actStartIfAction33(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x21); }

void actStartIfAction34(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x22); }

void actStartIfAction35(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x23); }

void actStartIfAction36(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x24); }

void actStartIfAction37(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x25); }

void actStartIfAction38(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x26); }

void actStartIfAction39(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x27); }

void actStartIfAction40(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x28); }

void actStartIfAction41(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x29); }

void actStartIfAction42(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x2a); }

void actStartIfAction43(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x2b); }

void actStartIfAction44(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x2c); }

void actStartIfAction45(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x2d); }

void actStartIfAction46(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x2e); }

void actStartIfAction47(CActParamAnim* anim, u32 a) { anim->startIfActionNo(a, 0x2f); }

void actStartIfActBranch(CActParamAnim* anim, u32 a, s32 b) { anim->startIfActBranch(a, b); }

void actStartIfDamageVariant0(CActParamAnim* anim, u32 a) { anim->startIfDamageVariant(a, 0); }

void actStartIfDamageVariant1(CActParamAnim* anim, u32 a) { anim->startIfDamageVariant(a, 1); }

void actStartIfDamageVariant2(CActParamAnim* anim, u32 a) { anim->startIfDamageVariant(a, 2); }

void actStartIfDeepWater(CActParamAnim* anim, u32 a) { (void)anim->startIfDeepWater(a); }

void actStartIfShallowWater(CActParamAnim* anim, u32 a) { (void)anim->startIfShallowWater(a); }

void actStartClimbMove0(CActParamAnim* anim, u32 a) { anim->startClimbMove(a, 0); }

void actStartClimbMove1(CActParamAnim* anim, u32 a) { anim->startClimbMove(a, 1); }

void actStartClimbMove2(CActParamAnim* anim, u32 a) { anim->startClimbMove(a, 2); }

void actStartClimbMove3(CActParamAnim* anim, u32 a) { anim->startClimbMove(a, 3); }

void actStartClimbOffTop(CActParamAnim* anim, u32 a) { anim->startClimbOff(a, 0); }

void actStartClimbOffBottom(CActParamAnim* anim, u32 a) { anim->startClimbOff(a, 1); }

void actStartWallGrab(CActParamAnim* anim, u32 a) { (void)anim->startWallGrab(a); }

void actStartClimbOnBelow(CActParamAnim* anim, u32 a) { anim->startClimbOn(a, 0); }

void actStartClimbOnAbove(CActParamAnim* anim, u32 a) { anim->startClimbOn(a, 1); }

int actStartAfterUpdates(CActParamAnim* anim, u32 action, u32 updates) {
    if (spCurTrack->mUpdates < updates) {
        return 0;
    }
    return anim->startAfterUpdates(action, updates);
}

int actStartAfterEndUpdates(CActParamAnim* anim, u32 action, u32 updates) {
    if (spCurTrack->mEndUpdates < updates) {
        return 0;
    }
    return anim->startAfterEndUpdates(action, updates);
}

void actStartIfTurning(CActParamAnim* anim, u32 a) { anim->startIfTurning(a); }

void actStartIfNotTurning(CActParamAnim* anim, u32 a) { anim->startIfNotTurning(a); }

void actStartIfFalling(CActParamAnim* anim, u32 a) { (void)anim->startIfFalling(a); }

void actStartIfHpLow(CActParamAnim* anim, u32 a) { (void)anim->startIfHpLow(a); }

void actStartIfWeaponDrawn(CActParamAnim* anim, u32 a) { (void)anim->startIfWeaponDrawn(a); }

void callAnimBlend(CActParamAnim* anim) { (void)anim->isAnimBlendActive(); }

int actParamZero1(u32, CActParamData*, CActParamTrack*, const ActParamRecHead*) {
    return 0;
}

int actParamZero2(u32, CActParamData*, CActParamTrack*, const ActParamRecHead*) {
    return 0;
}

int actParamZero3(u32, CActParamData*, CActParamTrack*, const ActParamRecHead*) {
    return 0;
}

int actParamSetAnimKmh(u32 when, CActParamData* data, CActParamTrack* track, const ActParamFloatRec* rec) {
    if ((when & 4) == 0) return 0;
    data->mAnimKmh = rec->mValue;
    return 0;
}

int actParamSetNextAction(u32 when, CActParamData* data, CActParamTrack* track, const ActParamWordRec* rec) {
    if ((when & 4) == 0) return 0;
    u32 actionId = rec->mValue;
    track->mNextAction = actionId;
    CActParamRec* next = data->mActions[actionId];
    if (next != 0) {
        while (next->mHead.mType != ACT_REC_END) {
            if (next->mHead.mType == ACT_REC_ACTION) {
                track->mNextAnimName = next->mAnimName;
                break;
            }
            next = nextParamRec(next);
        }
    }
    return 0;
}

int actParamSetNextRecord(u32 when, CActParamData* data, CActParamTrack* track, const ActParamNextRec* rec) {
    if ((when & 4) == 0) return 0;
    track->mNextRecord = rec->mRecord;
    return 0;
}

int actParamSetBlendFrames(u32 when, CActParamData* data, CActParamTrack* track, const ActParamFloatRec* rec) {
    if ((when & 4) == 0) return 0;
    track->mBlendFrames = rec->mValue;
    return 0;
}

int actParamSetStartMoveState(u32 when, CActParamData* data, CActParamTrack* track, const ActParamWordRec* rec) {
    if ((when & 4) == 0) return 0;
    data->mStartMoveState = rec->mValue;
    return 0;
}

int actParamItemMountEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    float t = rec->mFrame;
    if (0.0f == t) {
        t = data->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(data, track, t)) {
        if (data->mEvent != 0) {
            data->mEvent->onItemMount(data->mOwner, rec->mArg0, rec->mArg1);
        }
    }
    return 0;
}

int actParamBattleEntryEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    float t = rec->mFrame;
    if (0.0f == t) {
        t = data->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(data, track, t)) {
        if (data->mEvent != 0) {
            data->mEvent->onBattleEntry(data->mOwner);
        }
    }
    return 0;
}

int actParamSetEndFrame(u32 when, CActParamData* data, CActParamTrack* track, const ActParamByteRec* rec) {
    if ((when & 4) == 0) return 0;
    track->mEndFrame = rec->mValue;
    return 0;
}

int actParamSetBlendOut(u32 when, CActParamData* data, CActParamTrack* track, const ActParamBlendOutRec* rec) {
    if ((when & 4) == 0) return 0;
    track->mBlendOutFrames = rec->mFrames;
    track->mForceBlendOut = rec->mIsForced;
    return 0;
}

u32 actParamSetTurnAngle(u32 when, CActParamData* data, CActParamTrack* track, const ActParamShortRec* rec) {
    if ((when & 4) == 0) {
        return 0;
    }
    track->mTurnAngle = (f32)rec->mValue * ml::deg2rad;
    return 0;
}

int actParamSetFaceOffset(u32 when, CActParamData* data, CActParamTrack* track, const ActParamFaceOffsetRec* rec) {
    if ((when & 4) == 0) return 0;
    track->mFaceOffset = rec;
    return 0;
}

int actParamSetItemVisibility(u32 when, CActParamData* data, CActParamTrack* track, u8* rec) {
    if ((when & 4) == 0) return 0;
    data->mItemVisibility = rec;
    return 0;
}

int actParamDriveEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    float t = rec->mFrame;
    if (0.0f == t) {
        t = data->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(data, track, t)) {
        if (data->mEvent != 0) {
            data->mEvent->driveRequest(data->mOwner, reinterpret_cast<const CfMoveParam*>(rec));
        }
    }
    return 0;
}

int actParamSetWater(u32 when, CActParamData* data, CActParamTrack* track, ActParamWaterRec* rec) {
    if ((when & 4) == 0) return 0;
    data->mWater = rec;
    return 0;
}

int actParamRequestEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    fireRequest(data, track, rec, 0);
    return 0;
}

int actParamChangeFlags(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    if (track->mRec != 0) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = data->mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFire(data, track, t)) {
            u8 set = rec->mArg0;
            u32 mask = rec->mMask;
            if (set != 0) {
                track->mFlags.set(mask);
            } else {
                track->mFlags.reset(mask);
            }
        }
    }
    return 0;
}

int actParamSetEndMoveState(u32 when, CActParamData* data, CActParamTrack* track, const ActParamWordRec* rec) {
    if ((when & 4) == 0) return 0;
    data->mEndMoveState = rec->mValue;
    return 0;
}

int actParamSetActionWindow(u32 when, CActParamData* data, CActParamTrack* track, ActParamActionWindowRec* rec) {
    if ((when & 4) == 0) return 0;
    track->mActionWindow = rec;
    return 0;
}

int actParamMoveSoundEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    float t = rec->mFrame;
    if (0.0f == t) {
        t = data->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(data, track, t)) {
        if (data->mEvent != 0) {
            data->mEvent->driveMoveSounds(data->mOwner, reinterpret_cast<const CfMoveSndParam*>(rec));
        }
    }
    return 0;
}

int actParamRegionEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    data->fireRegionEvent(track, rec, 0);
    return 0;
}

int actParamSetShort7C(u32 when, CActParamData* data, CActParamTrack* track, const ActParamShortRec* rec) {
    if ((when & 4) == 0) return 0;
    track->mShort7C = rec->mValue;
    return 0;
}

int actParamTransitionEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    if (track->mRec != 0) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = data->mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFire(data, track, t)) {
            data->mEvent->driveTransition(data->mOwner, rec->mMask, track->mRec, track->mActionId,
                                          data->mOwner->getAnimTick());
        }
    }
    return 0;
}

int actParamSetHitEffect(u32 when, CActParamData* data, CActParamTrack* track, ActParamHitEffectRec* rec) {
    if ((when & 4) == 0) return 0;
    track->mHitEffect = rec;
    return 0;
}

int actParamCamShakeEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    if (track->mRec != 0) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = data->mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFire(data, track, t)) {
            if (data->mEvent != 0) {
                data->mEvent->triggerCamShake(data->mOwner, reinterpret_cast<CfMoveCd460Arg*>(rec));
            }
        }
    }
    return 0;
}

int actParamFixEffectScale(u32 when, CActParamData* data, CActParamTrack* track, const ActParamByteRec* rec) {
    int count;
    if ((when & 4) == 0) return 0;
    if (data->mFixedEffectCount >= 1) {
        return 0;
    }
    u32 effectType = rec->mValue;
    for (int i = 0; i < data->mFixedEffectCount; i++) {
        if (effectType == data->mFixedEffectTypes[i]) {
            return 0;
        }
    }
    count = data->getFixedEffectCount();
    data->mFixedEffectTypes[count] = effectType;
    data->mFixedEffectCount = count + 1;
    return 0;
}

int actParamNodeVisibilityEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & 8) == 0) {
        return 0;
    }
    if (track->mRec != 0) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = data->mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFire(data, track, t)) {
            CScnItemModel* model = data->mOwner->mModel;
            if (model != NULL) {
                model->setNodeVisible(rec->mNodeName, rec->mArg0 != 0);
            }
        }
    }
    return 0;
}

int actParamCheckCondition(u32 when, CActParamData* data, CActParamTrack* track, ActParamConditionRec* rec) {
    if ((when & 1) == 0) {
        return 0;
    }
    if ((rec->mFromFrame == 0 && rec->mToFrame == 0) ||
        (rec->mFromFrame == 0 && rec->mToFrame != 0 && track->mFrame < rec->mToFrame) ||
        (rec->mToFrame == 0 && rec->mFromFrame != 0 && track->mFrame >= rec->mFromFrame) ||
        (rec->mFromFrame != 0 && rec->mToFrame != 0 && track->mFrame >= rec->mFromFrame &&
         track->mFrame < rec->mToFrame)) {
        u32 packed = rec->mCondition;
        if (sActParamConditions[(u16)packed - 0x2A](data->mCallbackAnim, rec->mAction, packed >> 16)) {
            return 1;
        }
    }
    return 0;
}

int actParamCheckStart(u32 when, CActParamData* data, CActParamTrack* track, ActParamStartRec* rec) {
    if ((when & 2) == 0) {
        return 0;
    }
    if ((rec->mFromFrame == 0 && rec->mToFrame == 0) ||
        (rec->mFromFrame == 0 && rec->mToFrame != 0 && track->mFrame < rec->mToFrame) ||
        (rec->mToFrame == 0 && rec->mFromFrame != 0 && track->mFrame >= rec->mFromFrame) ||
        (rec->mFromFrame != 0 && rec->mToFrame != 0 && track->mFrame >= rec->mFromFrame &&
         track->mFrame < rec->mToFrame)) {
        u32 packed = rec->mCondition;
        if (sActParamConditions[(u16)packed - 0x2A](data->mCallbackAnim, rec->mStartRec, packed >> 16)) {
            return 1;
        }
    }
    return 0;
}

void CActParamData::initParamStatics() {
    sActParamRecFns[ACT_REC_ACTION] = actParamZero1;
    sActParamRecFns[ACT_REC_END] = actParamZero2;
    sActParamRecFns[ACT_REC_NAME] = actParamZero3;
    sActParamRecFns[ACT_REC_ANIM_KMH] = (ActParamRecFn)actParamSetAnimKmh;
    sActParamRecFns[4] = actParamZero3;
    sActParamRecFns[ACT_REC_NEXT_ACTION] = (ActParamRecFn)actParamSetNextAction;
    sActParamRecFns[ACT_REC_NEXT_RECORD] = (ActParamRecFn)actParamSetNextRecord;
    sActParamRecFns[ACT_REC_BLEND_FRAMES] = (ActParamRecFn)actParamSetBlendFrames;
    sActParamRecFns[ACT_REC_START_MOVE_STATE] = (ActParamRecFn)actParamSetStartMoveState;
    sActParamRecFns[ACT_REC_ITEM_MOUNT] = (ActParamRecFn)actParamItemMountEvent;
    sActParamRecFns[ACT_REC_BATTLE_ENTRY] = (ActParamRecFn)actParamBattleEntryEvent;
    sActParamRecFns[ACT_REC_END_FRAME] = (ActParamRecFn)actParamSetEndFrame;
    sActParamRecFns[ACT_REC_BLEND_OUT] = (ActParamRecFn)actParamSetBlendOut;
    sActParamRecFns[ACT_REC_DRIVE] = (ActParamRecFn)actParamDriveEvent;
    sActParamRecFns[ACT_REC_WATER] = (ActParamRecFn)actParamSetWater;
    sActParamRecFns[ACT_REC_REQUEST] = (ActParamRecFn)actParamRequestEvent;
    sActParamRecFns[ACT_REC_CHANGE_FLAGS] = (ActParamRecFn)actParamChangeFlags;
    sActParamRecFns[ACT_REC_END_MOVE_STATE] = (ActParamRecFn)actParamSetEndMoveState;
    sActParamRecFns[ACT_REC_ACTION_WINDOW] = (ActParamRecFn)actParamSetActionWindow;
    sActParamRecFns[ACT_REC_MOVE_SOUND] = (ActParamRecFn)actParamMoveSoundEvent;
    sActParamRecFns[ACT_REC_REGION] = (ActParamRecFn)actParamRegionEvent;
    sActParamRecFns[ACT_REC_SHORT7C] = (ActParamRecFn)actParamSetShort7C;
    sActParamRecFns[ACT_REC_TRANSITION] = (ActParamRecFn)actParamTransitionEvent;
    sActParamRecFns[ACT_REC_HIT_EFFECT] = (ActParamRecFn)actParamSetHitEffect;
    sActParamRecFns[ACT_REC_CAM_SHAKE] = (ActParamRecFn)actParamCamShakeEvent;
    sActParamRecFns[ACT_REC_FIX_EFFECT_SCALE] = (ActParamRecFn)actParamFixEffectScale;
    sActParamRecFns[ACT_REC_TURN_ANGLE] = (ActParamRecFn)actParamSetTurnAngle;
    sActParamRecFns[ACT_REC_FACE_OFFSET] = (ActParamRecFn)actParamSetFaceOffset;
    sActParamRecFns[ACT_REC_ITEM_VISIBILITY] = (ActParamRecFn)actParamSetItemVisibility;
    sActParamRecFns[ACT_REC_NODE_VISIBILITY] = (ActParamRecFn)actParamNodeVisibilityEvent;
    sActParamRecFns[30] = actParamZero3;
    sActParamRecFns[31] = actParamZero3;
    sActParamRecFns[32] = actParamZero3;
    sActParamRecFns[33] = actParamZero3;
    sActParamRecFns[34] = actParamZero3;
    sActParamRecFns[35] = actParamZero3;
    sActParamRecFns[36] = actParamZero3;
    sActParamRecFns[37] = actParamZero3;
    sActParamRecFns[38] = actParamZero3;
    sActParamRecFns[39] = actParamZero3;
    sActParamRecFns[ACT_REC_CONDITION] = (ActParamRecFn)actParamCheckCondition;
    sActParamRecFns[ACT_REC_START_CONDITION] = (ActParamRecFn)actParamCheckStart;

    sActParamConditions[0] = actParamZero0;
    sActParamConditions[1] = (ActParamConditionFn)actStartIfMoving;
    sActParamConditions[2] = (ActParamConditionFn)actStartIfRunning;
    sActParamConditions[3] = (ActParamConditionFn)actStartIfJump;
    sActParamConditions[4] = (ActParamConditionFn)actStartIfAction;
    sActParamConditions[5] = (ActParamConditionFn)actStartIfBattleStart;
    sActParamConditions[6] = (ActParamConditionFn)actStartIfBattleEnd;
    sActParamConditions[7] = (ActParamConditionFn)actStartIfNotRunning;
    sActParamConditions[8] = (ActParamConditionFn)actStartIfStopped;
    sActParamConditions[9] = actParamZero0;
    sActParamConditions[10] = actParamZero0;
    sActParamConditions[11] = (ActParamConditionFn)actStartFallAnim;
    sActParamConditions[12] = (ActParamConditionFn)actAnimVt34;
    sActParamConditions[13] = (ActParamConditionFn)actStartIfTurnRight;
    sActParamConditions[14] = (ActParamConditionFn)actStartIfTurnFarRight;
    sActParamConditions[15] = (ActParamConditionFn)actStartIfTurnLeft;
    sActParamConditions[16] = (ActParamConditionFn)actStartIfTurnFarLeft;
    sActParamConditions[17] = (ActParamConditionFn)actStartIfMoveForward;
    sActParamConditions[18] = (ActParamConditionFn)actStartIfMoveBack;
    sActParamConditions[19] = (ActParamConditionFn)actStartIfMoveRight;
    sActParamConditions[20] = (ActParamConditionFn)actStartIfMoveLeft;
    sActParamConditions[21] = (ActParamConditionFn)actStartIfMoveState;
    sActParamConditions[22] = (ActParamConditionFn)actStartJump;
    sActParamConditions[23] = (ActParamConditionFn)actStartIfOnGround;
    sActParamConditions[24] = (ActParamConditionFn)actStartIfAction01;
    sActParamConditions[25] = (ActParamConditionFn)actStartIfAction02;
    sActParamConditions[26] = (ActParamConditionFn)actStartIfAction03;
    sActParamConditions[27] = (ActParamConditionFn)actStartIfAction04;
    sActParamConditions[28] = (ActParamConditionFn)actStartIfAction05;
    sActParamConditions[29] = (ActParamConditionFn)actStartIfAction06;
    sActParamConditions[30] = (ActParamConditionFn)actStartIfAction07;
    sActParamConditions[31] = (ActParamConditionFn)actStartIfAction08;
    sActParamConditions[32] = (ActParamConditionFn)actStartIfAction09;
    sActParamConditions[33] = (ActParamConditionFn)actStartIfAction10;
    sActParamConditions[34] = (ActParamConditionFn)actStartIfAction11;
    sActParamConditions[35] = (ActParamConditionFn)actStartIfAction12;
    sActParamConditions[36] = (ActParamConditionFn)actStartIfAction13;
    sActParamConditions[37] = (ActParamConditionFn)actStartIfAction14;
    sActParamConditions[38] = (ActParamConditionFn)actStartIfAction15;
    sActParamConditions[39] = (ActParamConditionFn)actStartIfAction16;
    sActParamConditions[40] = (ActParamConditionFn)actStartIfAction17;
    sActParamConditions[41] = (ActParamConditionFn)actStartIfAction18;
    sActParamConditions[42] = (ActParamConditionFn)actStartIfAction19;
    sActParamConditions[43] = (ActParamConditionFn)actStartIfAction20;
    sActParamConditions[44] = (ActParamConditionFn)actStartIfAction21;
    sActParamConditions[45] = (ActParamConditionFn)actStartIfAction22;
    sActParamConditions[46] = (ActParamConditionFn)actStartIfAction23;
    sActParamConditions[47] = (ActParamConditionFn)actStartIfAction24;
    sActParamConditions[48] = (ActParamConditionFn)actStartIfAction25;
    sActParamConditions[49] = (ActParamConditionFn)actStartIfAction26;
    sActParamConditions[50] = (ActParamConditionFn)actStartIfAction27;
    sActParamConditions[51] = (ActParamConditionFn)actStartIfAction28;
    sActParamConditions[52] = (ActParamConditionFn)actStartIfAction29;
    sActParamConditions[53] = (ActParamConditionFn)actStartIfAction30;
    sActParamConditions[54] = (ActParamConditionFn)actStartIfAction31;
    sActParamConditions[55] = (ActParamConditionFn)actStartIfAction32;
    sActParamConditions[56] = (ActParamConditionFn)actStartIfAction33;
    sActParamConditions[57] = (ActParamConditionFn)actStartIfAction34;
    sActParamConditions[58] = (ActParamConditionFn)actStartIfAction35;
    sActParamConditions[59] = (ActParamConditionFn)actStartIfAction36;
    sActParamConditions[60] = (ActParamConditionFn)actStartIfAction37;
    sActParamConditions[61] = (ActParamConditionFn)actStartIfAction38;
    sActParamConditions[62] = (ActParamConditionFn)actStartIfAction39;
    sActParamConditions[63] = (ActParamConditionFn)actStartIfAction40;
    sActParamConditions[64] = (ActParamConditionFn)actStartIfAction41;
    sActParamConditions[65] = (ActParamConditionFn)actStartIfAction42;
    sActParamConditions[66] = (ActParamConditionFn)actStartIfAction43;
    sActParamConditions[67] = (ActParamConditionFn)actStartIfAction44;
    sActParamConditions[68] = (ActParamConditionFn)actStartIfAction45;
    sActParamConditions[69] = (ActParamConditionFn)actStartIfAction46;
    sActParamConditions[70] = (ActParamConditionFn)actStartIfAction47;
    sActParamConditions[71] = (ActParamConditionFn)actStartByChance;
    sActParamConditions[72] = (ActParamConditionFn)actStartAlways;
    sActParamConditions[73] = (ActParamConditionFn)actStartIfActBranch;
    sActParamConditions[74] = (ActParamConditionFn)actStartIfDamageVariant0;
    sActParamConditions[75] = (ActParamConditionFn)actStartIfDamageVariant1;
    sActParamConditions[76] = (ActParamConditionFn)actStartIfDamageVariant2;
    sActParamConditions[77] = (ActParamConditionFn)actStartIfDeepWater;
    sActParamConditions[78] = (ActParamConditionFn)actStartIfShallowWater;
    sActParamConditions[79] = (ActParamConditionFn)actStartKnockBack;
    sActParamConditions[80] = (ActParamConditionFn)actStartBlowAway;
    sActParamConditions[81] = (ActParamConditionFn)actStartIfLanded;
    sActParamConditions[82] = (ActParamConditionFn)actStartIfSubIndex;
    sActParamConditions[83] = (ActParamConditionFn)actStartClimbOnBelow;
    sActParamConditions[84] = (ActParamConditionFn)actStartClimbOnAbove;
    sActParamConditions[85] = (ActParamConditionFn)actStartClimbMove0;
    sActParamConditions[86] = (ActParamConditionFn)actStartClimbMove1;
    sActParamConditions[87] = (ActParamConditionFn)actStartClimbMove2;
    sActParamConditions[88] = (ActParamConditionFn)actStartClimbMove3;
    sActParamConditions[89] = (ActParamConditionFn)actStartClimbOffTop;
    sActParamConditions[90] = (ActParamConditionFn)actStartClimbOffBottom;
    sActParamConditions[91] = (ActParamConditionFn)actStartWallGrab;
    sActParamConditions[92] = (ActParamConditionFn)actStartAfterUpdates;
    sActParamConditions[93] = (ActParamConditionFn)actStartAfterEndUpdates;
    sActParamConditions[94] = (ActParamConditionFn)actStartIfHardLanded;
    sActParamConditions[95] = (ActParamConditionFn)actStartIfTurning;
    sActParamConditions[96] = (ActParamConditionFn)actStartIfNotTurning;
    sActParamConditions[97] = (ActParamConditionFn)actStartIfFalling;
    sActParamConditions[98] = (ActParamConditionFn)actStartIfHpLow;
    sActParamConditions[99] = (ActParamConditionFn)actStartIfWeaponDrawn;
    sActParamConditions[100] = (ActParamConditionFn)callAnimBlend;
}

// Retail's copy of FixStr<16>::format comes from this unit, at its end like every deferred template
// track. The function that called it was dropped by the linker.
template void ml::FixStr<16>::format(const char* format, ...);

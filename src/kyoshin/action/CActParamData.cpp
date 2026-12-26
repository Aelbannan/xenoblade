// Runs the actions of a model: starts them, plays their records frame by frame and picks the next one.
// See CActParamData.hpp for the data.

#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/action/CActParamAnim.hpp"

#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/util/FixStr.hpp"
#include <stdarg.h>
#include <string.h>

// Handler tables, filled by CActParamData::initParamStatics.
ActParamConditionFn sActParamConditions[0x66];
ActParamRecFn sActParamRecFns[ACT_REC_TYPE_COUNT];

CActParamData::CActParamData() {
    this->_pad215 = 0;
    init(nullptr, nullptr, nullptr, nullptr);
}

CActParamData::~CActParamData() {}

void CActParamData::clearRecordLog() {
    this->mRecordLogPos = 0;
    for (int i = 0; i < RECORD_LOG_COUNT; i++) {
        this->mRecordLog[i] = 0xFFFF;
    }
}

// Resets everything and takes the first stream, when one is given.
void CActParamData::init(CActParamAnim* owner, CActParamAnim* callbackAnim,
                                     CScnItemAnim* anim, ActParamStream* stream) {
    this->mOwner = owner;
    unregisterActions(anim, stream);

    this->mMain.mFlags.clear();
    this->mMain.mPrevFlags.clear();
    this->mMain.mPrevActionId = 0;
    this->mMain.mActionId = 0;
    this->mMain.mLastActionId = 0;
    this->mMain.mRec = nullptr;
    this->mMain.mPrevRec = nullptr;
    this->mMain.mNextAction = 0;
    this->mMain.mNextRecord = 0;
    this->mMain.mBlendFrames = 8.0f;
    this->mMain.mBlendOutFrames = -1.0f;
    this->mMain.mPrevBlendOutFrames = -1.0f;
    this->mMain.mForceBlendOut = 0;
    this->mMain.mPrevForceBlendOut = 0;
    this->mMain.mTurnAngle = 0.0f;
    this->mMain.mPrevTurnAngle = 0.0f;
    this->mMain.mFaceOffset = nullptr;
    this->mMain.mAnim = nullptr;
    this->mMain.mNextAnimName = nullptr;
    this->mMain.mPrevNextAnimName = nullptr;
    this->mMain.mEndFrame = 0;
    this->mMain.mPrevFrame = 0.0f;
    this->mMain.mFrame = 0.0f;
    this->mMain.mStillFrames = 0;
    this->mMain.mUpdates = 0;
    this->mMain.mEndUpdates = 0;
    this->mMain.mHasLooped = false;
    this->mMain.mElapsed = 0.0f;
    this->mMain.mLeavingRec = nullptr;
    this->mMain.mLeavingFrame = -1.0f;
    this->mMain.mActionWindow = nullptr;
    this->mMain.mHitEffect = nullptr;
    this->mMain.mStartFrame = -1;
    this->mOverlay.mFlags.clear();
    this->mOverlay.mPrevFlags.clear();
    this->mOverlay.mPrevActionId = 0;
    this->mOverlay.mActionId = 0;
    this->mOverlay.mLastActionId = 0;
    this->mOverlay.mRec = nullptr;
    this->mOverlay.mPrevRec = nullptr;
    this->mOverlay.mNextAction = 0;
    this->mOverlay.mNextRecord = 0;
    this->mOverlay.mBlendFrames = 8.0f;
    this->mOverlay.mBlendOutFrames = -1.0f;
    this->mOverlay.mPrevBlendOutFrames = -1.0f;
    this->mOverlay.mForceBlendOut = 0;
    this->mOverlay.mPrevForceBlendOut = 0;
    this->mOverlay.mTurnAngle = 0.0f;
    this->mOverlay.mPrevTurnAngle = 0.0f;
    this->mOverlay.mFaceOffset = nullptr;
    this->mOverlay.mAnim = nullptr;
    this->mOverlay.mNextAnimName = nullptr;
    this->mOverlay.mPrevNextAnimName = nullptr;
    this->mOverlay.mEndFrame = 0;
    this->mOverlay.mPrevFrame = 0.0f;
    this->mOverlay.mFrame = 0.0f;
    this->mOverlay.mStillFrames = 0;
    this->mOverlay.mUpdates = 0;
    this->mOverlay.mEndUpdates = 0;
    this->mOverlay.mHasLooped = false;
    this->mOverlay.mElapsed = 0.0f;
    this->mOverlay.mLeavingRec = nullptr;
    this->mOverlay.mLeavingFrame = -1.0f;
    this->mOverlay.mActionWindow = nullptr;
    this->mOverlay.mHitEffect = nullptr;
    this->mOverlay.mStartFrame = -1;
    this->mAnimKmh = 22.0f;
    this->mStartMoveState = -1;
    this->mEndMoveState = -1;
    this->mEvent = nullptr;
    this->mStreamCount = 0;
    this->mFirstStream = nullptr;
    this->mFirstRec = nullptr;
    this->mWater = nullptr;
    this->mIsOverlayLast = 0;
    this->mForceMain = 0;
    this->mFixedEffectCount = 0;
    this->mItemVisibility = nullptr;
    this->mRecordLogPos = 0;
    for (int i = 0; i < RECORD_LOG_COUNT; i++) {
        this->mRecordLog[i] = 0xFFFF;
    }
    for (int i = 0; i < ACTION_COUNT; i++) {
        this->mActions[i] = nullptr;
    }
    this->mCallbackAnim = callbackAnim;
    if (anim != nullptr && stream != nullptr) {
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
    float frames = isOverlay != 0 ? mOverlay.mBlendFrames : mMain.mBlendFrames;
    if (isOverlay != 0 ? mOverlay.mPrevForceBlendOut != 0 : mMain.mPrevForceBlendOut != 0) {
        frames = isOverlay != 0 ? mOverlay.mPrevBlendOutFrames : mMain.mPrevBlendOutFrames;
    } else if ((isOverlay != 0 ? mOverlay.mPrevNextAnimName : mMain.mPrevNextAnimName) != nullptr &&
               (isOverlay != 0 ? mOverlay.mRec : mMain.mRec) != nullptr) {
        const CActParamRec* rec = isOverlay != 0 ? mOverlay.mRec : mMain.mRec;
        char* name = isOverlay != 0 ? mOverlay.mPrevNextAnimName : mMain.mPrevNextAnimName;
        if (strcmp(name, rec->mAnimName) == 0 &&
            (isOverlay != 0 ? mOverlay.mPrevBlendOutFrames : mMain.mPrevBlendOutFrames) >= 0.0f) {
            frames = isOverlay != 0 ? mOverlay.mPrevBlendOutFrames : mMain.mPrevBlendOutFrames;
        }
    }
    return frames;
}

bool CActParamData::isEffectScaleFixed(u8 effectType) {
    for (int i = 0; i < mFixedEffectCount; i++) {
        if (effectType == mFixedEffectTypes[i]) {
            return true;
        }
    }
    return false;
}

// Takes the frames that the animations of both tracks have reached.
void CActParamData::advanceFrames(float mainFrame, float overlayFrame) {
    this->mMain.mPrevFrame = this->mMain.mFrame;
    this->mMain.mFrame = mainFrame;
    u32 countMain = this->mMain.mUpdates + 1;
    CActParamAnim* ownerMain = this->mOwner;
    this->mMain.mUpdates = countMain;
    float speedMain = ownerMain->mPlaySpeed;
    this->mMain.mElapsed = this->mMain.mElapsed + speedMain;
    if (this->mCallbackAnim->hasReachedEnd(0)) {
        this->mMain.mEndUpdates++;
    }
    bool loopedMain;
    if (this->mMain.mFlags.test(ACT_FLAG_REPORT_LOOP)) {
        loopedMain = (this->mMain.mFrame < this->mMain.mPrevFrame && this->mMain.mElapsed > 1.0f);
    } else {
        loopedMain = false;
    }
    this->mMain.mHasLooped = loopedMain;
    if (this->mMain.mFrame < this->mMain.mPrevFrame) {
        this->mMain.mPrevFrame = this->mMain.mFrame - 1.0f;
    }
    if (this->mMain.mFrame == this->mMain.mPrevFrame) {
        this->mMain.mStillFrames++;
    } else {
        this->mMain.mStillFrames = 0;
    }
    this->mOverlay.mPrevFrame = this->mOverlay.mFrame;
    this->mOverlay.mFrame = overlayFrame;
    u32 countOverlay = this->mOverlay.mUpdates + 1;
    CActParamAnim* ownerOverlay = this->mOwner;
    this->mOverlay.mUpdates = countOverlay;
    float speedOverlay = ownerOverlay->mPlaySpeed;
    this->mOverlay.mElapsed = this->mOverlay.mElapsed + speedOverlay;

    if (this->mCallbackAnim->hasReachedEnd(1)) {
        this->mOverlay.mEndUpdates = this->mOverlay.mEndUpdates + 1;
    }
    bool loopedOverlay;
    if (this->mOverlay.mFlags.test(ACT_FLAG_REPORT_LOOP)) {
        loopedOverlay = (this->mOverlay.mFrame < this->mOverlay.mPrevFrame &&
                 this->mOverlay.mElapsed > 1.0f);
    } else {
        loopedOverlay = false;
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
    if (this->mMain.mFlags.test(ACT_FLAG_FORBID_VISION)) {
        CActParamAnim::forbidVision();
    }
}

inline CScnItemAnim* CActParamData::findRecAnim(const CActParamRec* rec) const {
    const u8* pos = (const u8*)rec;
    for (int i = 0; i < mStreamCount; i++) {
        const ActParamStream* stream = mStreams[i];
        u32 size = stream->mSize;
        const u8* start = (const u8*)stream;
        if (start < pos && start + size > pos) {
            return mStreamAnims[i];
        }
    }
    return nullptr;
}

u32 CActParamData::startAction(int* out, u32 actionId, u8 forceMain, u32 gate) {
    if (mForceMain == 0) {
        mForceMain = forceMain;
    }
    u32 mainFlags = mMain.mFlags.mFlags;
    mForceMain = (mForceMain | ((mainFlags >> 15) & 1)) != 0;

    if (mFirstRec == nullptr || actionId == 0 || actionId >= ACTION_COUNT) {
        *out = -1;
        return 0;
    }
    if (mActions[actionId] == nullptr) {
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

inline ActParamRecHead* ActParamRecHead::next() {
    return recordBehind<ActParamRecHead, u8>(this, mSize);
}
inline const ActParamRecHead* ActParamRecHead::next() const {
    return recordBehind<const ActParamRecHead, const u8>(this, mSize);
}

inline void CActParamData::logRecord(const ActParamRecHead* rec) {
    u16 number = rec->mNumber;
    const u8* pos = (const u8*)rec;
    u32 i;
    for (i = 0; i < mStreamCount; i++) {
        const ActParamStream* stream = mStreams[i];
        const u8* start = (const u8*)stream;
        if (start <= pos && start + stream->mSize > pos) {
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
    const ActParamRecHead* rec = opening->mHead.next();
    for (; rec->mType > ACT_REC_END; rec = rec->next()) {
        u16 type = rec->mType;
        if (gate != 0 && type != ACT_REC_START_CONDITION && type != ACT_REC_NAME) {
            break;
        }
        if (type == ACT_REC_START_CONDITION && sActParamRecFns[type](ACT_WHEN_BEFORE_START, this, track, rec) != 0) {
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

    if (rec == nullptr || mFirstRec == nullptr) {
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
    if (track->mRec != nullptr) {
        track->mPrevFlags.mFlags = track->mRec->mFlags;
    }
    track->mPrevRec = track->mRec;
    track->mRec = opening;
    track->mNextAction = 0;
    track->mBlendFrames = 8.0f;
    track->mNextRecord = 0;
    track->mEndFrame = 9999;
    track->mFlags.mFlags = opening->mFlags;
    track->mStartFrame = -1;
    track->mPrevBlendOutFrames = track->mBlendOutFrames;
    track->mPrevForceBlendOut = track->mForceBlendOut;
    track->mForceBlendOut = 0;
    track->mBlendOutFrames = -1.0f;
    track->mPrevTurnAngle = track->mTurnAngle;
    track->mTurnAngle = 0.0f;
    track->mFaceOffset = nullptr;
    track->mElapsed = 0.0f;
    track->mHitEffect = nullptr;
    track->mPrevNextAnimName = track->mNextAnimName;
    track->mNextAnimName = nullptr;
    mStartMoveState = -1;
    mEndMoveState = -1;
    mItemVisibility = nullptr;
    mWater = nullptr;
    track->mUpdates = 0;
    track->mEndUpdates = 0;
    track->mActionWindow = nullptr;
    mAnimKmh = 22.0f;

    for (const ActParamRecHead* rec = track->mRec->mHead.next(); rec->mType > ACT_REC_END; rec = rec->next()) {
        sActParamRecFns[rec->mType](ACT_WHEN_START, this, track, rec);
    }
    track->mAnim = findRecAnim(opening);
    int anim = opening->mAnimIndex;
    mForceMain = 0;
    return anim;
}

// Fires the item mount events without a frame of the previous action.
void CActParamData::fireLeaveItemMounts() {
    const CActParamTrack& track = mMain;
    if (track.mPrevRec == nullptr) {
        return;
    }
    const ActParamEventRec* rec = static_cast<const ActParamEventRec*>(mMain.mPrevRec->mHead.next());
    // Retail tests the type behind the bodies. A for loop with a switch or ifs puts the tests in
    // front of them, so the jumps stay until its source shape is known.
    goto check;
fire:
    if (rec->mFrame == 0 && mEvent != nullptr) {
        mEvent->onItemMount(mOwner, rec->mArg0, rec->mArg1);
    }
next:
    rec = static_cast<const ActParamEventRec*>(rec->next());
check:
    if (rec->mType > ACT_REC_END) {
        if (rec->mType == ACT_REC_ITEM_MOUNT) {
            goto fire;
        }
        goto next;
    }
}

void IActParamEvent::onItemMount(CActParamAnim*, int, int) {}

bool CActParamData::hasLooped(u32 isOverlay) {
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
    if (head == nullptr || mCallbackAnim == nullptr) {
        return 0;
    }
    if (checkConditions(head, track == &mOverlay, 0) != 0) {
        return 1;
    }
    for (const ActParamRecHead* rec = track->mRec->mHead.next(); rec->mType > ACT_REC_END; rec = rec->next()) {
        if (sActParamRecFns[rec->mType](ACT_WHEN_CONDITION | ACT_WHEN_UPDATE, this, track, rec) != 0) {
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
    if (track->mActionWindow != nullptr) {
        if (mCallbackAnim->startLatchedAction() != 0) {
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
inline float CActParamData::getPlaySpeed() {
    return mOwner->mPlaySpeed;
}

inline bool CActParamData::isPastStart(CActParamTrack* track, float t) {
    return t > track->mPrevFrame && getPlaySpeed() > 0.0f;
}

inline bool CActParamData::isInWindow(CActParamTrack* track, float t) {
    return t <= track->mFrame && isPastStart(track, t);
}

inline bool CActParamData::isAtStart(CActParamTrack* track, float t) {
    return t == track->mPrevFrame && getPlaySpeed() > 0.0f;
}

inline bool CActParamData::isAtPoint(CActParamTrack* track, float t) {
    return t == track->mFrame && isAtStart(track, t);
}

inline bool CActParamData::isFirstHit(CActParamTrack* track, float t) {
    return isAtPoint(track, t) && track->mStillFrames < 1;
}

inline bool CActParamData::shouldFire(CActParamTrack* track, float t) {
    if (track->mPrevFrame <= 0.0f && track->mFrame >= 8.0f) {
        return false;
    }
    return isInWindow(track, t) || isFirstHit(track, t);
}

// Sends a request event that is due. `isLeaving`: the action is being left, so
// a request still ahead, or without a frame, goes out too.
inline void CActParamData::fireRequest(CActParamTrack* track, const ActParamRequestRec* rec, int isLeaving) {
    float t = rec->mFrame;
    if (0.0f == t) {
        t = mOwner->getAttachedAnimLength();
    }
    if (shouldFire(track, t) ||
        ((rec->mFrame == 0 || track->mLeavingFrame < rec->mFrame) && isLeaving != 0)) {
        if (mEvent != nullptr) {
            mEvent->onRequest(mOwner, rec);
        }
    }
}

// `isLeaving`: the action is being left, so an event still ahead fires too.
inline bool CActParamData::shouldFireEnd(CActParamTrack* track, float t, int isLeaving) {
    if (isLeaving == 0 && track->mPrevFrame <= 0.0f && track->mFrame >= 8.0f) {
        return false;
    }
    return isInWindow(track, t) || isFirstHit(track, t) ||
           (isLeaving != 0 && t >= track->mFrame);
}

// Fires the events of the action being left that are still ahead.
void CActParamData::fireLeaveEvents(CActParamTrack* track) {
    const CActParamRec* head = track->mLeavingRec;
    if (head == nullptr || mCallbackAnim == nullptr) {
        return;
    }
    const ActParamEventRec* rec;
    int fireMounts = (head->mFlags >> 9) & 1; // ACT_FLAG_ITEM_MOUNT_ON_LEAVE
    rec = static_cast<const ActParamEventRec*>(head->mHead.next());
    // The same shape as fireLeaveItemMounts.
    goto check;
fireMount:
    if (fireMounts != 0) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = mOwner->getAttachedAnimLength();
        }
        if (shouldFireEnd(track, t, 1) && mEvent != nullptr) {
            mEvent->onItemMount(mOwner, rec->mArg0, rec->mArg1);
        }
    }
    goto next;
fireRequestRec:
    fireRequest(track, reinterpret_cast<const ActParamRequestRec*>(rec), 1);
    goto next;
fireRegion:
    fireColiOffEvent(track, rec, 1);
next:
    rec = static_cast<const ActParamEventRec*>(rec->next());
check:
    if (rec->mType > ACT_REC_END) {
        if (rec->mType == ACT_REC_ITEM_MOUNT) {
            goto fireMount;
        } else if (rec->mType == ACT_REC_REQUEST) {
            goto fireRequestRec;
        } else if (rec->mType == ACT_REC_COLI_OFF) {
            goto fireRegion;
        }
        goto next;
    }
}

void IActParamEvent::onHit(CActParamAnim*) {}

void IActParamEvent::onEffect(CActParamAnim*, const ActParamEffectRec*) {}

void IActParamEvent::onRequest(CActParamAnim*, const ActParamRequestRec*) {}

void IActParamEvent::onSound(CActParamAnim*, const ActParamSoundRec*) {}

// Event with two frames (ACT_REC_COLI_OFF): the collision goes off at the first and on again at the second. Without
// frames it is off for the whole action.
int CActParamData::fireColiOffEvent(CActParamTrack* track, const ActParamEventRec* rec, int isLeaving) {
    if (mEvent == nullptr) {
        return 0;
    }
    if (rec->mFrame == 0 && rec->mEndFrame == 0) {
        if (mOwner->isAttachedAnimAtStart(0)) {
            mEvent->onSetColi(mOwner, 0);
            return 1;
        }
        if (mOwner->isAttachedAnimAtEnd(0) || isLeaving != 0) {
            mEvent->onSetColi(mOwner, 1);
            return 1;
        }
    } else {
        if (isLeaving == 0) {
            float t = rec->mFrame;
            if (0.0f == t) {
                t = mOwner->getAttachedAnimLength();
            }
            if (shouldFire(track, t)) {
                mEvent->onSetColi(mOwner, 0);
                return 1;
            }
        }

        float t = rec->mEndFrame;
        if (0.0f == t) {
            t = mOwner->getAttachedAnimLength();
        }
        if (shouldFireEnd(track, t, isLeaving)) {
            mEvent->onSetColi(mOwner, 1);
            return 1;
        }
    }
    return 0;
}

void IActParamEvent::onSetColi(CActParamAnim*, u32) {}

void IActParamEvent::onTransition(CActParamAnim*, u32, const CActParamRec*, u32, u32) {}

void IActParamEvent::onCamShake(CActParamAnim*, ActParamCamShakeRec*) {}

// Tells the receiver which action was started on a track, and after which one.
void CActParamData::notifyTransition(u32 isOverlay) {
    CActParamTrack* track = isOverlay != 0 ? &mOverlay : &mMain;
    if ((track->mFlags.mFlags & ACT_FLAG_NO_TRANSITION) != 0) {
        return;
    }
    if (isOverlay != 0) {
        // The overlay has started the action when it has no number of its own.
        if (track->mActionId == 0) {
            track->mActionId = mMain.mActionId;
            mMain.mActionId = mMain.mPrevActionId;
        } else {
            track->mPrevActionId = track->mActionId;
            track->mActionId = 0;
        }
        if (track->mActionId == 0) {
            return;
        }
        if (track->mActionId == cf::ACTION_ATTACK && track->mPrevActionId == cf::ACTION_ATTACK) {
            track->mPrevActionId = 0;
        }
    } else {
        // Coming from an action that ended on the overlay.
        if (mOverlay.mLastActionId != 0) {
            track->mPrevActionId = mOverlay.mLastActionId;
            mOverlay.mLastActionId = 0;
        }
    }
    if (track->mRec == nullptr) {
        return;
    }
    if (mEvent == nullptr) {
        return;
    }
    u32 tick = mOwner->getStartedActionNo();
    mEvent->onTransition(mOwner, track->mActionId, track->mRec, track->mPrevActionId, tick);
}

inline CActParamRec* CActParamRec::next() {
    return recordBehind<CActParamRec, u8>(this, mHead.mSize);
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
                CActParamRec* next = rec->next();
                if (*slot == nullptr) {
                    *slot = rec;
                } else if (next->mHead.mType != ACT_REC_NAME) {
                    *slot = rec;
                }
            }
        } else if (type == ACT_REC_END) {
            break;
        }
        rec = rec->next();
    }
    int misses = 0;
    if (stream->mUseCount == 1) {
        stream->mPrev = nullptr;
        stream->mNext = nullptr;
        misses = resolveNames(names, names);
    }
    if (stream->mSelf == nullptr) {
        stream->mSelf = stream;
    }
    return misses;
}

void CActParamData::unregisterActions(CScnItemAnim* anim, ActParamStream* stream) {
    if (anim == nullptr) return;
    if (stream->mUseCount == 0) return;
    ActParamNameRec* names = &stream->mFirstNameRec;
    CActParamRec* rec = &stream->mFirstRec;
    for (;;) {
        u16 type = rec->mHead.mType;
        if (type == ACT_REC_ACTION) {
            rec->mAnimIndex = -1;
            u32 actionId = rec->mActionId;
            if (actionId != 0) {
                if (this->mActions[actionId] == rec) {
                    this->mActions[actionId] = nullptr;
                }
            }
        } else if (type == ACT_REC_END) {
            break;
        }
        rec = rec->next();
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
                CActParamRec* next = rec->next();
                if (*slot == nullptr) {
                    *slot = rec;
                } else if (next->mHead.mType != ACT_REC_NAME) {
                    *slot = rec;
                }
            }
        } else if (type == ACT_REC_END) {
            return;
        }
        rec = rec->next();
    }
}

inline ActParamNameRec* ActParamNameRec::nextName() {
    return static_cast<ActParamNameRec*>(next());
}

inline ActParamNameRec* CActParamData::findNameRec(ActParamNameRec* rec, const char* name) {
    if (mFirstRec == nullptr) {
        return nullptr;
    }
    ActParamNameRec* found = nullptr;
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
        rec = rec->nextName();
    }
    return nullptr;
}

int CActParamData::resolveNames(ActParamNameRec* names, ActParamNameRec* rec) {
    int misses = 0;
    for (;; rec = rec->nextName()) {
        if (rec->mType == ACT_REC_START_CONDITION) {
            ActParamNameRec* found = findNameRec(names, rec->mTargetName);
            if (found != nullptr) {
                if (rec->mStartRec == nullptr) {
                    rec->mStartRec = found;
                }
            } else {
                misses++;
            }
        } else if (rec->mType == ACT_REC_NEXT_RECORD) {
            ActParamNameRec* found = findNameRec(names, rec->mName);
            if (found != nullptr) {
                if (rec->mNextRec == nullptr) {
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
            if (findNameRec(names, rec->mTargetName) != nullptr) {
                rec->mStartRec = nullptr;
            } else {
                misses++;
            }
        } else if (type == ACT_REC_NEXT_RECORD) {
            if (findNameRec(names, rec->mName) != nullptr) {
                rec->mNextRec = nullptr;
            } else {
                misses++;
            }
        } else if (type == ACT_REC_END) {
            break;
        }
        rec = rec->nextName();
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
            if (node->mNext == nullptr) {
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
    ActParamStream* cur = mFirstStream;
    ActParamStream* headNext = cur->mNext;
    ActParamStream* stream = nullptr;
    for (int i = 0; i < mStreamCount; i++) {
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
                if (cur->mPrev != nullptr) {
                    cur->mPrev->mNext = cur->mNext;
                }
                if (cur->mNext != nullptr) {
                    cur->mNext->mPrev = cur->mPrev;
                }
                cur->mPrev = nullptr;
                cur->mNext = nullptr;
                dropStream(anim);
                break;
            }
            cur = cur->mNext;
            if (cur == nullptr) {
                return 0;
            }
        }
        if (mFirstStream == stream) {
            mFirstStream = headNext;
        }
        // Drop the links between this stream and every other one.
        ActParamStream* it = mFirstStream;
        while (it != nullptr) {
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
        while (it != nullptr) {
            claimActions(it);
            if (it == it->mNext) {
                break;
            }
            it = it->mNext;
        }
        if (mMain.mAnim == anim) {
            mStartMoveState = 0;
            mMain.mAnim = nullptr;
            mMain.mActionId = 0;
            return 1;
        }
    }
    return 0;
}

float CActParamData::getSwimDepth() {
    if (mWater == nullptr) {
        return -1.0f;
    }
    return mWater->mSwimDepth;
}

float CActParamData::getSwimHeight() {
    if (mWater == nullptr) {
        return -1.0f;
    }
    return mWater->mSwimHeight;
}

// Ends the action on the overlay but keeps its number for notifyTransition.
void CActParamData::resetOverlay() {
    u32 lastActionId = mOverlay.mActionId;
    if (mOverlay.mPrevActionId == cf::ACTION_ATTACK) lastActionId = mOverlay.mPrevActionId;
    mOverlay.mFlags.clear();
    mOverlay.mPrevFlags.clear();
    mOverlay.mPrevActionId = 0;
    mOverlay.mActionId = 0;
    mOverlay.mRec = nullptr;
    mOverlay.mPrevRec = nullptr;
    mOverlay.mNextAction = 0;
    mOverlay.mNextRecord = 0;
    mOverlay.mBlendFrames = 8.0f;
    mOverlay.mBlendOutFrames = -1.0f;
    mOverlay.mPrevBlendOutFrames = -1.0f;
    mOverlay.mForceBlendOut = 0;
    mOverlay.mPrevForceBlendOut = 0;
    mOverlay.mTurnAngle = 0.0f;
    mOverlay.mPrevTurnAngle = 0.0f;
    mOverlay.mFaceOffset = nullptr;
    mOverlay.mAnim = nullptr;
    mOverlay.mNextAnimName = nullptr;
    mOverlay.mPrevNextAnimName = nullptr;
    mOverlay.mEndFrame = 0;
    mOverlay.mPrevFrame = 0.0f;
    mOverlay.mFrame = 0.0f;
    mOverlay.mStillFrames = 0;
    mOverlay.mUpdates = 0;
    mOverlay.mEndUpdates = 0;
    mOverlay.mHasLooped = false;
    mOverlay.mElapsed = 0.0f;
    mOverlay.mLeavingRec = nullptr;
    mOverlay.mLeavingFrame = -1.0f;
    mOverlay.mActionWindow = nullptr;
    mOverlay.mHitEffect = nullptr;
    mOverlay.mStartFrame = -1;
    mOverlay.mLastActionId = lastActionId;
}

const char* CActParamData::getOverlayAnimName() {
    const CActParamRec* rec = this->mOverlay.mRec;
    return rec ? rec->mAnimName : nullptr;
}

bool CActParamData::hasOverlay() {
    bool result = false;
    if (this->mOverlay.mRec != nullptr || this->mOverlay.mPrevRec != nullptr)
        result = true;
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
    this->mMain.mLeavingRec = nullptr;
    this->mMain.mLeavingFrame = defaultValue;
    this->mOverlay.mLeavingRec = nullptr;
    this->mOverlay.mLeavingFrame = defaultValue;
}

// The window of the main track counts before that of the overlay.
int CActParamData::getActionStartFrame() {
    CActParamTrack* track = &this->mMain;
    if (this->mMain.mActionWindow == nullptr)
        track = &this->mOverlay;
    ActParamActionWindowRec* window = track->mActionWindow;
    if (window == nullptr)
        return -1;
    return window->mStartFrame;
}

int CActParamData::getActionLatchFrame() {
    CActParamTrack* track = &this->mMain;
    if (this->mMain.mActionWindow == nullptr)
        track = &this->mOverlay;
    ActParamActionWindowRec* window = track->mActionWindow;
    if (window == nullptr)
        return -1;
    return window->mLatchFrame;
}

void CActParamData::clearActionWindow() {
    this->mMain.mActionWindow = nullptr;
    this->mOverlay.mActionWindow = nullptr;
}

int CActParamData::getFaceOffset(int isOverlay) {
    CActParamTrack* track;
    if (isOverlay != 0) {
        track = &this->mOverlay;
    } else {
        track = &this->mMain;
    }
    const ActParamFaceOffsetRec* rec = track->mFaceOffset;
    if (rec == nullptr) {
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
    if (mMain.mRec != nullptr) {
        ActParamHitEffectRec* p = mMain.mHitEffect;
        if (p != nullptr) {
            return p;
        }
    }
    if (mOverlay.mRec != nullptr) {
        ActParamHitEffectRec* p = mOverlay.mHitEffect;
        if (p != nullptr) {
            return p;
        }
    }
    return nullptr;
}

int actParamZero0(CActParamAnim*, u32, u32) {
    return 0;
}

// Start conditions (sActParamConditions), called with the action to start. name-guess: each is named after the
// condition of CActParamAnim that it asks.
int actStartIfRunResumed(CActParamAnim* anim, u32 action, u32) { return anim->startIfRunResumed(action); }

int actStartAlways(CActParamAnim* anim, u32 action, u32) { return anim->startAlways(action); }

int actStartIfTurnRight(CActParamAnim* anim, u32 action, u32) { return anim->startIfTurnRight(action); }

int actStartIfTurnFarRight(CActParamAnim* anim, u32 action, u32) { return anim->startIfTurnFarRight(action); }

int actStartIfTurnLeft(CActParamAnim* anim, u32 action, u32) { return anim->startIfTurnLeft(action); }

int actStartIfTurnFarLeft(CActParamAnim* anim, u32 action, u32) { return anim->startIfTurnFarLeft(action); }

int actStartByChance(CActParamAnim* anim, u32 action, u32 chance) { return anim->startByChance(action, (u16)chance); }

int actStartIfNotRunning(CActParamAnim* anim, u32 action, u32) { return anim->startIfNotRunning(action); }

int actStartIfRunning(CActParamAnim* anim, u32 action, u32) { return anim->startIfRunning(action); }

int actStartIfMoving(CActParamAnim* anim, u32 action, u32) { return anim->startIfMoving(action); }

int actStartIfStopped(CActParamAnim* anim, u32 action, u32) { return anim->startIfStopped(action); }

int actStartIfJump(CActParamAnim* anim, u32 action, u32) { return anim->startIfJump(action); }

bool actStartIfBattleStart(CActParamAnim* anim, u32 action, u32) { return anim->startIfBattleStart(action); }

int actStartIfBattleEnd(CActParamAnim* anim, u32 action, u32) { return anim->startIfBattleEnd(action); }

int actStartIfAction(CActParamAnim* anim, u32 action, u32) { return anim->startIfAction(action); }

int actStartFallAnim(CActParamAnim* anim, u32 action, u32) { return anim->startFallAnim(action); }

int actStartIfMoveForward(CActParamAnim* anim, u32 action, u32) { return anim->startIfMoveForward(action); }

int actStartIfMoveLeft(CActParamAnim* anim, u32 action, u32) { return anim->startIfMoveLeft(action); }

int actStartIfMoveRight(CActParamAnim* anim, u32 action, u32) { return anim->startIfMoveRight(action); }

int actStartIfMoveBack(CActParamAnim* anim, u32 action, u32) { return anim->startIfMoveBack(action); }

int actStartIfMoveState(CActParamAnim* anim, u32 action, u32 moveState) { return anim->startIfMoveState(action, moveState); }

int actStartIfSubIndex(CActParamAnim* anim, u32 action, u32 subIndex) { return anim->startIfSubIndex(action, subIndex); }

int actStartKnockBack(CActParamAnim* anim, u32 action, u32) { return anim->startKnockBack(action); }

int actStartBlowAway(CActParamAnim* anim, u32 action, u32) { return anim->startBlowAway(action); }

int actStartIfLanded(CActParamAnim* anim, u32 action, u32) { return anim->startIfLanded(action); }

int actStartJump(CActParamAnim* anim, u32 action, u32) { return anim->startJump(action); }

int actStartIfOnGround(CActParamAnim* anim, u32 action, u32) { return anim->startIfOnGround(action); }

bool actStartIfHardLanded(CActParamAnim* anim, u32 action, u32) { return anim->startIfHardLanded(action); }

int actStartIfAction01(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 1); }

int actStartIfAction02(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 2); }

int actStartIfAction03(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 3); }

int actStartIfAction04(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 4); }

int actStartIfAction05(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 5); }

int actStartIfAction06(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 6); }

int actStartIfAction07(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 7); }

int actStartIfAction08(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 8); }

int actStartIfAction09(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 9); }

int actStartIfAction10(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 10); }

int actStartIfAction11(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 11); }

int actStartIfAction12(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 12); }

int actStartIfAction13(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 13); }

int actStartIfAction14(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 14); }

int actStartIfAction15(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 15); }

int actStartIfAction16(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 16); }

int actStartIfAction17(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 17); }

int actStartIfAction18(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 18); }

int actStartIfAction19(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 19); }

int actStartIfAction20(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 20); }

int actStartIfAction21(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 21); }

int actStartIfAction22(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 22); }

int actStartIfAction23(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 23); }

int actStartIfAction24(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 24); }

int actStartIfAction25(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 25); }

int actStartIfAction26(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 26); }

int actStartIfAction27(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 27); }

int actStartIfAction28(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 28); }

int actStartIfAction29(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 29); }

int actStartIfAction30(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 30); }

int actStartIfAction31(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 31); }

int actStartIfAction32(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 32); }

int actStartIfAction33(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 33); }

int actStartIfAction34(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 34); }

int actStartIfAction35(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 35); }

int actStartIfAction36(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 36); }

int actStartIfAction37(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 37); }

int actStartIfAction38(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 38); }

int actStartIfAction39(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 39); }

int actStartIfAction40(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 40); }

int actStartIfAction41(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 41); }

int actStartIfAction42(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 42); }

int actStartIfAction43(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 43); }

int actStartIfAction44(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 44); }

int actStartIfAction45(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 45); }

int actStartIfAction46(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 46); }

int actStartIfAction47(CActParamAnim* anim, u32 action, u32) { return anim->startIfActionNo(action, 47); }

int actStartIfActBranch(CActParamAnim* anim, u32 action, u32 branch) { return anim->startIfActBranch(action, branch); }

int actStartIfDamageVariant0(CActParamAnim* anim, u32 action, u32) { return anim->startIfDamageVariant(action, 0); }

int actStartIfDamageVariant1(CActParamAnim* anim, u32 action, u32) { return anim->startIfDamageVariant(action, 1); }

int actStartIfDamageVariant2(CActParamAnim* anim, u32 action, u32) { return anim->startIfDamageVariant(action, 2); }

bool actStartIfDeepWater(CActParamAnim* anim, u32 action, u32) { return anim->startIfDeepWater(action); }

bool actStartIfShallowWater(CActParamAnim* anim, u32 action, u32) { return anim->startIfShallowWater(action); }

bool actStartClimbUp(CActParamAnim* anim, u32 action, u32) { return anim->startClimbMove(action, 0); }

bool actStartClimbDown(CActParamAnim* anim, u32 action, u32) { return anim->startClimbMove(action, 1); }

bool actStartClimbRight(CActParamAnim* anim, u32 action, u32) { return anim->startClimbMove(action, 2); }

bool actStartClimbLeft(CActParamAnim* anim, u32 action, u32) { return anim->startClimbMove(action, 3); }

bool actStartClimbOffTop(CActParamAnim* anim, u32 action, u32) { return anim->startClimbOff(action, 0); }

bool actStartClimbOffBottom(CActParamAnim* anim, u32 action, u32) { return anim->startClimbOff(action, 1); }

bool actStartWallGrab(CActParamAnim* anim, u32 action, u32) { return anim->startWallGrab(action); }

bool actStartClimbOnBelow(CActParamAnim* anim, u32 action, u32) { return anim->startClimbOn(action, 0); }

bool actStartClimbOnAbove(CActParamAnim* anim, u32 action, u32) { return anim->startClimbOn(action, 1); }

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

int actStartIfTurning(CActParamAnim* anim, u32 action, u32) { return anim->startIfTurning(action); }

int actStartIfNotTurning(CActParamAnim* anim, u32 action, u32) { return anim->startIfNotTurning(action); }

bool actStartIfFalling(CActParamAnim* anim, u32 action, u32) { return anim->startIfFalling(action); }

bool actStartIfHpLow(CActParamAnim* anim, u32 action, u32) { return anim->startIfHpLow(action); }

bool actStartIfWeaponDrawn(CActParamAnim* anim, u32 action, u32) { return anim->startIfWeaponDrawn(action); }

bool actStartNever(CActParamAnim* anim, u32, u32) { return anim->startNever(); }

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
    if ((when & ACT_WHEN_START) == 0) return 0;
    data->mAnimKmh = rec->mValue;
    return 0;
}

int actParamSetNextAction(u32 when, CActParamData* data, CActParamTrack* track, const ActParamWordRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    u32 actionId = rec->mValue;
    track->mNextAction = actionId;
    CActParamRec* next = data->mActions[actionId];
    if (next != nullptr) {
        while (next->mHead.mType != ACT_REC_END) {
            if (next->mHead.mType == ACT_REC_ACTION) {
                track->mNextAnimName = next->mAnimName;
                break;
            }
            next = next->next();
        }
    }
    return 0;
}

int actParamSetNextRecord(u32 when, CActParamData* data, CActParamTrack* track, const ActParamNextRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    track->mNextRecord = rec->mRecord;
    return 0;
}

int actParamSetBlendFrames(u32 when, CActParamData* data, CActParamTrack* track, const ActParamFloatRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    track->mBlendFrames = rec->mValue;
    return 0;
}

int actParamSetStartMoveState(u32 when, CActParamData* data, CActParamTrack* track, const ActParamWordRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    data->mStartMoveState = rec->mValue;
    return 0;
}

int actParamItemMountEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    float t = rec->mFrame;
    if (0.0f == t) {
        t = data->mOwner->getAttachedAnimLength();
    }
    if (data->shouldFire(track, t)) {
        if (data->mEvent != nullptr) {
            data->mEvent->onItemMount(data->mOwner, rec->mArg0, rec->mArg1);
        }
    }
    return 0;
}

int actParamHitEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    float t = rec->mFrame;
    if (0.0f == t) {
        t = data->mOwner->getAttachedAnimLength();
    }
    if (data->shouldFire(track, t)) {
        if (data->mEvent != nullptr) {
            data->mEvent->onHit(data->mOwner);
        }
    }
    return 0;
}

int actParamSetEndFrame(u32 when, CActParamData* data, CActParamTrack* track, const ActParamByteRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    track->mEndFrame = rec->mValue;
    return 0;
}

int actParamSetBlendOut(u32 when, CActParamData* data, CActParamTrack* track, const ActParamBlendOutRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    track->mBlendOutFrames = rec->mFrames;
    track->mForceBlendOut = rec->mIsForced;
    return 0;
}

u32 actParamSetTurnAngle(u32 when, CActParamData* data, CActParamTrack* track, const ActParamShortRec* rec) {
    if ((when & ACT_WHEN_START) == 0) {
        return 0;
    }
    track->mTurnAngle = (f32)rec->mValue * ml::deg2rad;
    return 0;
}

int actParamSetFaceOffset(u32 when, CActParamData* data, CActParamTrack* track, const ActParamFaceOffsetRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    track->mFaceOffset = rec;
    return 0;
}

int actParamSetItemVisibility(u32 when, CActParamData* data, CActParamTrack* track, u8* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    data->mItemVisibility = rec;
    return 0;
}

int actParamEffectEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEffectRec* rec) {
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    float t = rec->mFrame;
    if (0.0f == t) {
        t = data->mOwner->getAttachedAnimLength();
    }
    if (data->shouldFire(track, t)) {
        if (data->mEvent != nullptr) {
            data->mEvent->onEffect(data->mOwner, rec);
        }
    }
    return 0;
}

int actParamSetWater(u32 when, CActParamData* data, CActParamTrack* track, ActParamWaterRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    data->mWater = rec;
    return 0;
}

int actParamRequestEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamRequestRec* rec) {
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    data->fireRequest(track, rec, 0);
    return 0;
}

int actParamChangeFlags(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    if (track->mRec != nullptr) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = data->mOwner->getAttachedAnimLength();
        }
        if (data->shouldFire(track, t)) {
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
    if ((when & ACT_WHEN_START) == 0) return 0;
    data->mEndMoveState = rec->mValue;
    return 0;
}

int actParamSetActionWindow(u32 when, CActParamData* data, CActParamTrack* track, ActParamActionWindowRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    track->mActionWindow = rec;
    return 0;
}

int actParamSoundEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamSoundRec* rec) {
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    float t = rec->mFrame;
    if (0.0f == t) {
        t = data->mOwner->getAttachedAnimLength();
    }
    if (data->shouldFire(track, t)) {
        if (data->mEvent != nullptr) {
            data->mEvent->onSound(data->mOwner, rec);
        }
    }
    return 0;
}

int actParamColiOffEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    data->fireColiOffEvent(track, rec, 0);
    return 0;
}

int actParamSetStartFrame(u32 when, CActParamData* data, CActParamTrack* track, const ActParamShortRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    track->mStartFrame = rec->mValue;
    return 0;
}

int actParamTransitionEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec) {
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    if (track->mRec != nullptr) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = data->mOwner->getAttachedAnimLength();
        }
        if (data->shouldFire(track, t)) {
            data->mEvent->onTransition(data->mOwner, rec->mMask, track->mRec, track->mActionId,
                                          data->mOwner->getStartedActionNo());
        }
    }
    return 0;
}

int actParamSetHitEffect(u32 when, CActParamData* data, CActParamTrack* track, ActParamHitEffectRec* rec) {
    if ((when & ACT_WHEN_START) == 0) return 0;
    track->mHitEffect = rec;
    return 0;
}

int actParamCamShakeEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamCamShakeRec* rec) {
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    if (track->mRec != nullptr) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = data->mOwner->getAttachedAnimLength();
        }
        if (data->shouldFire(track, t)) {
            if (data->mEvent != nullptr) {
                data->mEvent->onCamShake(data->mOwner, rec);
            }
        }
    }
    return 0;
}

int actParamFixEffectScale(u32 when, CActParamData* data, CActParamTrack* track, const ActParamByteRec* rec) {
    int count;
    if ((when & ACT_WHEN_START) == 0) return 0;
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
    if ((when & ACT_WHEN_UPDATE) == 0) {
        return 0;
    }
    if (track->mRec != nullptr) {
        float t = rec->mFrame;
        if (0.0f == t) {
            t = data->mOwner->getAttachedAnimLength();
        }
        if (data->shouldFire(track, t)) {
            CScnItemModel* model = data->mOwner->mModel;
            if (model != nullptr) {
                model->setNodeVisible(rec->mNodeName, rec->mArg0 != 0);
            }
        }
    }
    return 0;
}

int actParamCheckCondition(u32 when, CActParamData* data, CActParamTrack* track, ActParamConditionRec* rec) {
    if ((when & ACT_WHEN_CONDITION) == 0) {
        return 0;
    }
    if ((rec->mFromFrame == 0 && rec->mToFrame == 0) ||
        (rec->mFromFrame == 0 && rec->mToFrame != 0 && track->mFrame < rec->mToFrame) ||
        (rec->mToFrame == 0 && rec->mFromFrame != 0 && track->mFrame >= rec->mFromFrame) ||
        (rec->mFromFrame != 0 && rec->mToFrame != 0 && track->mFrame >= rec->mFromFrame &&
         track->mFrame < rec->mToFrame)) {
        u32 packed = rec->mCondition;
        if (sActParamConditions[(u16)packed - ACT_COND_FIRST](data->mCallbackAnim, rec->mAction, packed >> 16)) {
            return 1;
        }
    }
    return 0;
}

int actParamCheckStart(u32 when, CActParamData* data, CActParamTrack* track, ActParamStartRec* rec) {
    if ((when & ACT_WHEN_BEFORE_START) == 0) {
        return 0;
    }
    if ((rec->mFromFrame == 0 && rec->mToFrame == 0) ||
        (rec->mFromFrame == 0 && rec->mToFrame != 0 && track->mFrame < rec->mToFrame) ||
        (rec->mToFrame == 0 && rec->mFromFrame != 0 && track->mFrame >= rec->mFromFrame) ||
        (rec->mFromFrame != 0 && rec->mToFrame != 0 && track->mFrame >= rec->mFromFrame &&
         track->mFrame < rec->mToFrame)) {
        u32 packed = rec->mCondition;
        if (sActParamConditions[(u16)packed - ACT_COND_FIRST](data->mCallbackAnim, rec->mStartRec, packed >> 16)) {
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
    sActParamRecFns[ACT_REC_HIT] = (ActParamRecFn)actParamHitEvent;
    sActParamRecFns[ACT_REC_END_FRAME] = (ActParamRecFn)actParamSetEndFrame;
    sActParamRecFns[ACT_REC_BLEND_OUT] = (ActParamRecFn)actParamSetBlendOut;
    sActParamRecFns[ACT_REC_EFFECT] = (ActParamRecFn)actParamEffectEvent;
    sActParamRecFns[ACT_REC_WATER] = (ActParamRecFn)actParamSetWater;
    sActParamRecFns[ACT_REC_REQUEST] = (ActParamRecFn)actParamRequestEvent;
    sActParamRecFns[ACT_REC_CHANGE_FLAGS] = (ActParamRecFn)actParamChangeFlags;
    sActParamRecFns[ACT_REC_END_MOVE_STATE] = (ActParamRecFn)actParamSetEndMoveState;
    sActParamRecFns[ACT_REC_ACTION_WINDOW] = (ActParamRecFn)actParamSetActionWindow;
    sActParamRecFns[ACT_REC_SOUND] = (ActParamRecFn)actParamSoundEvent;
    sActParamRecFns[ACT_REC_COLI_OFF] = (ActParamRecFn)actParamColiOffEvent;
    sActParamRecFns[ACT_REC_START_FRAME] = (ActParamRecFn)actParamSetStartFrame;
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
    sActParamConditions[1] = actStartIfMoving;
    sActParamConditions[2] = actStartIfRunning;
    sActParamConditions[3] = actStartIfJump;
    sActParamConditions[4] = actStartIfAction;
    sActParamConditions[5] = (ActParamConditionFn)actStartIfBattleStart;
    sActParamConditions[6] = actStartIfBattleEnd;
    sActParamConditions[7] = actStartIfNotRunning;
    sActParamConditions[8] = actStartIfStopped;
    sActParamConditions[9] = actParamZero0;
    sActParamConditions[10] = actParamZero0;
    sActParamConditions[11] = actStartFallAnim;
    sActParamConditions[12] = actStartIfRunResumed;
    sActParamConditions[13] = actStartIfTurnRight;
    sActParamConditions[14] = actStartIfTurnFarRight;
    sActParamConditions[15] = actStartIfTurnLeft;
    sActParamConditions[16] = actStartIfTurnFarLeft;
    sActParamConditions[17] = actStartIfMoveForward;
    sActParamConditions[18] = actStartIfMoveBack;
    sActParamConditions[19] = actStartIfMoveRight;
    sActParamConditions[20] = actStartIfMoveLeft;
    sActParamConditions[21] = actStartIfMoveState;
    sActParamConditions[22] = actStartJump;
    sActParamConditions[23] = actStartIfOnGround;
    sActParamConditions[24] = actStartIfAction01;
    sActParamConditions[25] = actStartIfAction02;
    sActParamConditions[26] = actStartIfAction03;
    sActParamConditions[27] = actStartIfAction04;
    sActParamConditions[28] = actStartIfAction05;
    sActParamConditions[29] = actStartIfAction06;
    sActParamConditions[30] = actStartIfAction07;
    sActParamConditions[31] = actStartIfAction08;
    sActParamConditions[32] = actStartIfAction09;
    sActParamConditions[33] = actStartIfAction10;
    sActParamConditions[34] = actStartIfAction11;
    sActParamConditions[35] = actStartIfAction12;
    sActParamConditions[36] = actStartIfAction13;
    sActParamConditions[37] = actStartIfAction14;
    sActParamConditions[38] = actStartIfAction15;
    sActParamConditions[39] = actStartIfAction16;
    sActParamConditions[40] = actStartIfAction17;
    sActParamConditions[41] = actStartIfAction18;
    sActParamConditions[42] = actStartIfAction19;
    sActParamConditions[43] = actStartIfAction20;
    sActParamConditions[44] = actStartIfAction21;
    sActParamConditions[45] = actStartIfAction22;
    sActParamConditions[46] = actStartIfAction23;
    sActParamConditions[47] = actStartIfAction24;
    sActParamConditions[48] = actStartIfAction25;
    sActParamConditions[49] = actStartIfAction26;
    sActParamConditions[50] = actStartIfAction27;
    sActParamConditions[51] = actStartIfAction28;
    sActParamConditions[52] = actStartIfAction29;
    sActParamConditions[53] = actStartIfAction30;
    sActParamConditions[54] = actStartIfAction31;
    sActParamConditions[55] = actStartIfAction32;
    sActParamConditions[56] = actStartIfAction33;
    sActParamConditions[57] = actStartIfAction34;
    sActParamConditions[58] = actStartIfAction35;
    sActParamConditions[59] = actStartIfAction36;
    sActParamConditions[60] = actStartIfAction37;
    sActParamConditions[61] = actStartIfAction38;
    sActParamConditions[62] = actStartIfAction39;
    sActParamConditions[63] = actStartIfAction40;
    sActParamConditions[64] = actStartIfAction41;
    sActParamConditions[65] = actStartIfAction42;
    sActParamConditions[66] = actStartIfAction43;
    sActParamConditions[67] = actStartIfAction44;
    sActParamConditions[68] = actStartIfAction45;
    sActParamConditions[69] = actStartIfAction46;
    sActParamConditions[70] = actStartIfAction47;
    sActParamConditions[71] = actStartByChance;
    sActParamConditions[72] = actStartAlways;
    sActParamConditions[73] = actStartIfActBranch;
    sActParamConditions[74] = actStartIfDamageVariant0;
    sActParamConditions[75] = actStartIfDamageVariant1;
    sActParamConditions[76] = actStartIfDamageVariant2;
    sActParamConditions[77] = (ActParamConditionFn)actStartIfDeepWater;
    sActParamConditions[78] = (ActParamConditionFn)actStartIfShallowWater;
    sActParamConditions[79] = actStartKnockBack;
    sActParamConditions[80] = actStartBlowAway;
    sActParamConditions[81] = actStartIfLanded;
    sActParamConditions[82] = actStartIfSubIndex;
    sActParamConditions[83] = (ActParamConditionFn)actStartClimbOnBelow;
    sActParamConditions[84] = (ActParamConditionFn)actStartClimbOnAbove;
    sActParamConditions[85] = (ActParamConditionFn)actStartClimbUp;
    sActParamConditions[86] = (ActParamConditionFn)actStartClimbDown;
    sActParamConditions[87] = (ActParamConditionFn)actStartClimbRight;
    sActParamConditions[88] = (ActParamConditionFn)actStartClimbLeft;
    sActParamConditions[89] = (ActParamConditionFn)actStartClimbOffTop;
    sActParamConditions[90] = (ActParamConditionFn)actStartClimbOffBottom;
    sActParamConditions[91] = (ActParamConditionFn)actStartWallGrab;
    sActParamConditions[92] = actStartAfterUpdates;
    sActParamConditions[93] = actStartAfterEndUpdates;
    sActParamConditions[94] = (ActParamConditionFn)actStartIfHardLanded;
    sActParamConditions[95] = actStartIfTurning;
    sActParamConditions[96] = actStartIfNotTurning;
    sActParamConditions[97] = (ActParamConditionFn)actStartIfFalling;
    sActParamConditions[98] = (ActParamConditionFn)actStartIfHpLow;
    sActParamConditions[99] = (ActParamConditionFn)actStartIfWeaponDrawn;
    sActParamConditions[100] = (ActParamConditionFn)actStartNever;
}

// Retail has FixStr<16>::format in this file. The function that called it was dropped by the linker.
template void ml::FixStr<16>::format(const char* format, ...);

#pragma once

#include <types.h>
#include "monolib/util/CFlag.hpp"

class CScnItemAnim;
class IActParamEvent; // kyoshin/cf/IActParamEvent.hpp: receiver held at CActParamData+0x24
class CActParamAnim;  // kyoshin/action/CActParamAnim.hpp: owner of the embedded block

// Data of the actions of one model: the "mca" streams that come with its animations. A stream is a run of
// records: ACT_REC_ACTION (CActParamRec) opens an action, the records behind it up to the next one belong to
// it, and ACT_REC_END ends the stream. Each record type has one handler in sActParamRecFns.
// Names are guesses from the use of each record.

// Flag word of an action (CActParamRec::mFlags, CActParamTrack::mFlags). name-guess
enum ActParamFlag {
    ACT_FLAG_SPEED_FROM_MOVE = 0x4,     // plays as fast as the model moves
    ACT_FLAG_MOVE_A = 0x8,              // two kinds of moving actions
    ACT_FLAG_MOVE_B = 0x10,
    ACT_FLAG_AIR = 0x20,                // jumping or falling
    ACT_FLAG_CHAIN_BLEND = 0x40,        // handed to CScnItemModel::playChrAnim
    ACT_FLAG_TURN_OVER_ANIM = 0x80,     // the turn is spread over the animation
    ACT_FLAG_MAY_MOVE = 0x100,          // the model may be moved while it plays
    ACT_FLAG_ITEM_MOUNT_ON_LEAVE = 0x200, // item mount events still ahead fire when it is left
    ACT_FLAG_OVERLAY = 0x400,           // may play on the overlay track
    ACT_FLAG_KEEP_OVERLAY = 0x800,      // does not end the action on the overlay track
    ACT_FLAG_BACKWARDS = 0x1000,        // walks backwards
    ACT_FLAG_NO_TURN = 0x2000,
    ACT_FLAG_REPORT_LOOP = 0x4000,      // sets CActParamTrack::mHasLooped
    ACT_FLAG_FORCE_MAIN = 0x8000,       // whatever follows plays on the main track
    ACT_FLAG_LEAN = 0x10000,            // leans into turns
    ACT_FLAG_LEAN_NOW = 0x40000,        // leans at once, taken once
    ACT_FLAG_NO_TRANSITION = 0x80000,   // starts without a transition event
    ACT_FLAG_FACE_AFTER = 0x100000,     // the next action starts at the angle of the animation
    ACT_FLAG_NO_FACE_AFTER = 0x200000,
    ACT_FLAG_NO_TALK_VOICE = 0x400000,
    ACT_FLAG_BLENDING = 0x800000,
    ACT_FLAG_FORBID_VISION = 0x1000000       // no vision starts while it plays
};

// Type of a record (ActParamRecHead::mType). name-guess
enum ActParamRecType {
    ACT_REC_ACTION = 0,             // opens an action
    ACT_REC_END = 1,                // ends the stream
    ACT_REC_NAME = 2,               // name of the action, for records of other actions
    ACT_REC_ANIM_KMH = 3,
    ACT_REC_NEXT_ACTION = 5,
    ACT_REC_NEXT_RECORD = 6,
    ACT_REC_BLEND_FRAMES = 7,
    ACT_REC_START_MOVE_STATE = 8,
    ACT_REC_ITEM_MOUNT = 9,
    ACT_REC_HIT = 10,
    ACT_REC_END_FRAME = 11,
    ACT_REC_BLEND_OUT = 12,
    ACT_REC_EFFECT = 13,
    ACT_REC_WATER = 14,
    ACT_REC_REQUEST = 15,
    ACT_REC_CHANGE_FLAGS = 16,
    ACT_REC_END_MOVE_STATE = 17,
    ACT_REC_ACTION_WINDOW = 18,
    ACT_REC_SOUND = 19,
    ACT_REC_COLI_OFF = 20,
    ACT_REC_START_FRAME = 21,
    ACT_REC_TRANSITION = 22,
    ACT_REC_HIT_EFFECT = 23,
    ACT_REC_CAM_SHAKE = 24,
    ACT_REC_FIX_EFFECT_SCALE = 25,
    ACT_REC_TURN_ANGLE = 26,
    ACT_REC_FACE_OFFSET = 27,
    ACT_REC_ITEM_VISIBILITY = 28,
    ACT_REC_NODE_VISIBILITY = 29,
    ACT_REC_CONDITION = 40,         // checked on every update
    ACT_REC_START_CONDITION = 41,   // checked before the action starts
    ACT_REC_TYPE_COUNT = 42
};

// Head of every record.
struct ActParamRecHead {
    ActParamRecHead* next();
    const ActParamRecHead* next() const;

    u16 mSize;    // 0x00: bytes to the next record
    u16 mType;    // 0x02: ActParamRecType
    u16 mNumber;  // 0x04: number kept in CActParamData::mRecordLog
    u16 pad_06;
};

// ACT_REC_ACTION.
struct CActParamRec {
    CActParamRec* next();

    ActParamRecHead mHead;  // 0x00
    u32 mActionId;          // 0x08: slot in CActParamData::mActions, 0 = only reached by name
    u32 mFlags;             // 0x0C: ActParamFlag
    u32 mAnimIndex;         // 0x10: animation found by mAnimName (-1 = none)
    char mAnimName[4];      // 0x14: NUL-terminated, may run past 4
};

// ACT_REC_WATER: how the model lies in the water.
struct ActParamWaterRec {
    u8 _pad00[0x08];
    float mSwimDepth;   // 0x08: depth from which it swims
    float mSwimHeight;  // 0x0C: height of the swimming model below the surface
};

// ACT_REC_ACTION_WINDOW: the frames between which the next action may be asked for.
struct ActParamActionWindowRec {
    u8 _pad00[0x08];
    s16 mStartFrame;  // 0x08
    s16 mLatchFrame;  // 0x0A
};

// ACT_REC_HIT_EFFECT: effect of a hit, attached to the target when mTargetFlags & 0x7F, else to the attacker.
struct ActParamHitEffectRec {
    u8 _pad00[0x08];
    u8 mMode;          // 0x08
    u8 _pad09;
    u16 mEffectId;     // 0x0A
    u8 mTargetFlags;   // 0x0C
};

// ACT_REC_FACE_OFFSET: turns the face by an angle between two frames (0 = open).
struct ActParamFaceOffsetRec {
    u8 _pad00[0x08];
    s16 mFromFrame;  // 0x08
    s16 mToFrame;    // 0x0A
    s16 mAngle;      // 0x0C
};

// State of one running action. CActParamData has two: the main one, and an overlay that plays a second
// action over it.
struct CActParamTrack {
    CFlag32 mFlags;                 // 0x00: ActParamFlag
    CFlag32 mPrevFlags;             // 0x04: flags of the previous record
    u32 mPrevActionId;              // 0x08
    u32 mActionId;                  // 0x0C
    u32 mLastActionId;              // 0x10: overlay only: the action that resetOverlay ended
    const CActParamRec* mRec;       // 0x14
    const CActParamRec* mPrevRec;   // 0x18
    u32 mNextAction;                // 0x1C: started at the end of this one
    u32 mNextRecord;                // 0x20: the same, a record given by its name
    float mBlendFrames;             // 0x24: frames of the blend into this action
    float mBlendOutFrames;          // 0x28: frames of the blend into the next one (-1 = not given)
    float mPrevBlendOutFrames;      // 0x2C
    u8 mForceBlendOut;              // 0x30: mBlendOutFrames counts for every next action
    s8 mPrevForceBlendOut;          // 0x31
    u8 _pad32[2];
    CScnItemAnim* mAnim;            // 0x34: animation resource the record belongs to
    char* mNextAnimName;            // 0x38: animation of mNextAction
    char* mPrevNextAnimName;        // 0x3C
    float mTurnAngle;               // 0x40: angle the animation turns by
    float mPrevTurnAngle;           // 0x44
    const ActParamFaceOffsetRec* mFaceOffset; // 0x48
    u32 mEndFrame;                  // 0x4C
    float mPrevFrame;               // 0x50
    float mFrame;                   // 0x54
    s32 mStillFrames;               // 0x58: updates since mFrame last changed
    u32 mUpdates;                   // 0x5C: updates since the start
    u32 mEndUpdates;                // 0x60: updates since the end was reached
    bool mHasLooped;                // 0x64
    u8 _pad65[3];
    float mElapsed;                 // 0x68
    const CActParamRec* mLeavingRec; // 0x6C: record that is being replaced (saveLeaving)
    float mLeavingFrame;            // 0x70
    ActParamActionWindowRec* mActionWindow; // 0x74
    ActParamHitEffectRec* mHitEffect; // 0x78
    s16 mStartFrame;                // 0x7C: frame the animation starts at (-1 = none)
};

struct ActParamEventRec;
struct ActParamStream;
struct ActParamNameRec;
struct ActParamEffectRec;
struct ActParamRequestRec;
struct ActParamSoundRec;
struct ActParamCamShakeRec;
class CActParamData {
public:
    enum {
        ACTION_COUNT = 0x68,
        RECORD_LOG_COUNT = 32
    };

    static void buildVTable();
    static void initParamStatics();
    CActParamData();
    virtual ~CActParamData();
    ActParamHitEffectRec* getHitEffect();

    CActParamAnim* mOwner;            // 0x04
    ActParamNameRec* mFirstRec;       // 0x08: first record of mFirstStream
    ActParamStream* mFirstStream;     // 0x0C
    CActParamAnim* mCallbackAnim;     // 0x10: asked for the start conditions and told to start actions
    float mAnimKmh;                   // 0x14: speed the moving animation is made for
    ActParamWaterRec* mWater;         // 0x18
    s32 mStartMoveState;              // 0x1C: move state set when the action starts (-1 = none)
    s32 mEndMoveState;                // 0x20: move state set when it ends (-1 = none)
    IActParamEvent* mEvent;           // 0x24: receiver of the events
    u8 mFixedEffectTypes[1];          // 0x28: effect types that keep their own scale
    s32 mFixedEffectCount;            // 0x2C
    CActParamRec* mActions[ACTION_COUNT]; // 0x30: opening record of each action
    CScnItemAnim* mStreamAnims[8];    // 0x1D0
    ActParamStream* mStreams[8];      // 0x1F0
    s32 mStreamCount;                 // 0x210
    u8 mIsOverlayLast;                // 0x214: the last action started went to the overlay
    u8 _pad215;                       // 0x215
    u8 mForceMain;                    // 0x216
    u16 mRecordLog[RECORD_LOG_COUNT]; // 0x218: ring of the numbers of the records that fired
    s32 mRecordLogPos;                // 0x258
    u8* mItemVisibility;              // 0x25C: the ACT_REC_ITEM_VISIBILITY record
    CActParamTrack mMain;             // 0x260
    CActParamTrack mOverlay;          // 0x2E0

    CActParamTrack* getOverlay() { return &mOverlay; }
    s32 getFixedEffectCount() const { return mFixedEffectCount; }
    // Action that shows: that of the overlay, or else that of the main track.
    u32 getActionId() {
        if (mOverlay.mActionId != 0) return mOverlay.mActionId;
        return mMain.mActionId;
    }
    float getSwimDepth();
    float getSwimHeight();
    void resetOverlay();
    // Frames of the action window (-1 = the action has none).
    int getActionStartFrame();
    int getActionLatchFrame();
    // In these, 0 means the main track, else the overlay.
    bool hasLooped(u32 isOverlay);
    int getFaceOffset(int isOverlay);
    float getBlendFrames(int isOverlay);
    bool isEffectScaleFixed(u8 effectType);
    void notifyTransition(u32 isOverlay);
    const char* getOverlayAnimName();
    f32 getAnimKmh() const { return mAnimKmh; } // name-guess
    void clearRecordLog();
    // Start an action by its number or its record. *out is the animation to play (-1 = not started). Returns
    // 1 when it went to the overlay.
    u32 startAction(int* out, u32 actionId, u8 forceMain, u32 gate);
    int startRecord(int* out, const CActParamRec* rec, u8 forceMain, u32 gate);
    // Makes a record the current one of a track and runs its records. Returns its animation.
    int openRecord(CActParamTrack* track, const CActParamRec* rec);
    int updateTracks();
    // Events of the action being left that have not fired yet.
    void fireLeaveEvents(CActParamTrack* track);
    void fireOverlayLeaveEvents();
    void fireLeaveItemMounts();
    // Animation whose stream contains the record.
    inline CScnItemAnim* findRecAnim(const CActParamRec* rec) const;
    inline void logRecord(const ActParamRecHead* rec);
    // The action, from `rec` on, that has a name record with this name.
    inline ActParamNameRec* findNameRec(ActParamNameRec* rec, const char* name);
    int fireColiOffEvent(CActParamTrack* track, const ActParamEventRec* rec, int isLeaving);
    void clearLeaving();
    void saveLeaving();
    bool hasOverlay();
    void clearActionWindow();
    // Flags of the action on the main track.
    bool isMoveA() { bool on = mMain.mFlags.test(ACT_FLAG_MOVE_A); return on; }
    bool isMoveB() { bool on = mMain.mFlags.test(ACT_FLAG_MOVE_B); return on; }
    bool isAirAction() { return mMain.mFlags.test(ACT_FLAG_AIR); }
    void dropStream(CScnItemAnim* anim) {
        for (int i = 0; i < mStreamCount; i++) {
            if (mStreamAnims[i] == anim) {
                for (; i < mStreamCount - 1; i++) {
                    mStreamAnims[i] = mStreamAnims[i + 1];
                    mStreams[i] = mStreams[i + 1];
                }
                mStreamCount--;
                break;
            }
        }
    }
    // The animation the current record plays on.
    CScnItemAnim* getAnim() const { return mMain.mAnim; }
    bool isTurnBlocked() { return mMain.mFlags.test(ACT_FLAG_NO_TURN); }
    int takeLeanNow() {
        int result = mMain.mFlags.bit(18);
        mMain.mFlags.reset(ACT_FLAG_LEAN_NOW);
        return result;
    }
    bool isLeanAllowed() { return mMain.mFlags.test(ACT_FLAG_LEAN); }
    void init(CActParamAnim* owner, CActParamAnim* callbackAnim, CScnItemAnim* anim, ActParamStream* stream);
    // 1 when an ACT_REC_START_CONDITION record started another action.
    int checkConditions(const CActParamRec* rec, int isOverlay, u32 gate);
    void advanceFrames(float mainFrame, float overlayFrame);
    int updateTrack(CActParamTrack* track);
    // Streams of the animation resources: records of all of them can name each other.
    void addStream(CScnItemAnim* anim, ActParamStream* stream);
    int removeStream(CScnItemAnim* anim);
    int registerActions(CScnItemAnim* anim, ActParamStream* stream);
    void unregisterActions(CScnItemAnim* anim, ActParamStream* stream);
    void claimActions(ActParamStream* stream);
    // Fill in, or clear, the links from the records of one stream to those named in another. Both return the
    // number of names not found.
    int resolveNames(ActParamNameRec* names, ActParamNameRec* rec);
    int clearNameLinks(ActParamNameRec* names, ActParamNameRec* rec);
    float getPlaySpeed();
    // The parts of shouldFire: whether an event at frame t is due.
    bool isPastStart(CActParamTrack* track, float t);
    bool isInWindow(CActParamTrack* track, float t);
    bool isAtStart(CActParamTrack* track, float t);
    bool isAtPoint(CActParamTrack* track, float t);
    bool isFirstHit(CActParamTrack* track, float t);
    bool shouldFire(CActParamTrack* track, float t);
    void fireRequest(CActParamTrack* track, const ActParamRequestRec* rec, int isLeaving);
    bool shouldFireEnd(CActParamTrack* track, float t, int isLeaving);
};

// Records with a single value.
struct ActParamFloatRec { u8 _pad00[0x08]; float mValue; };
struct ActParamWordRec { u8 _pad00[0x08]; u32 mValue; };
struct ActParamShortRec { u8 _pad00[0x08]; s16 mValue; };
struct ActParamByteRec { u8 _pad00[0x08]; u8 mValue; };
// ACT_REC_NEXT_RECORD.
struct ActParamNextRec { u8 _pad00[0x20]; u32 mRecord; };
// ACT_REC_BLEND_OUT.
struct ActParamBlendOutRec {
    u8 _pad00[0x08];
    float mFrames;   // 0x08
    u8 mIsForced;    // 0x0C
};

// Records that carry a name: ACT_REC_NAME the one of its own action, ACT_REC_NEXT_RECORD and
// ACT_REC_START_CONDITION that of another, with the link to it once it is resolved.
struct ActParamNameRec : ActParamRecHead {
    ActParamNameRec* nextName();

    char mName[4];               // 0x08: NUL-terminated, may run past 4
    char mTargetName[4];         // 0x0C: the name in ACT_REC_START_CONDITION
    u8 _pad10[0x20 - 0x10];
    ActParamNameRec* mNextRec;   // 0x20: link of ACT_REC_NEXT_RECORD
    ActParamNameRec* mStartRec;  // 0x24: link of ACT_REC_START_CONDITION
};

// ACT_REC_CONDITION and ACT_REC_START_CONDITION: start an action while a condition holds between two frames (0 = open).
// The condition has its number (from 0x2A on) in the low half and an argument in the high half.
struct ActParamConditionRec : ActParamRecHead {
    u32 mCondition;   // 0x08
    u32 mAction;      // 0x0C
    u16 mFromFrame;   // 0x10
    u16 mToFrame;     // 0x12
};
struct ActParamStartRec : ActParamRecHead {
    u32 mCondition;   // 0x08
    u8 _pad0C[0x24 - 0x0C];
    u32 mStartRec;    // 0x24
    u16 mFromFrame;   // 0x28
    u16 mToFrame;     // 0x2A
};

// Record of an event that fires at a frame (0 = at the end of the animation).
struct ActParamEventRec : ActParamRecHead {
    u16 mFrame;                    // 0x08
    union {
        u16 mEndFrame;             // 0x0A: ACT_REC_COLI_OFF: the collision is on again
        struct {
            u8 mArg0;              // 0x0A
            u8 mArg1;              // 0x0B
        };
    };
    union {
        u32 mMask;                 // 0x0C: ACT_REC_CHANGE_FLAGS: the flags; ACT_REC_TRANSITION: the action that is reported
        char mNodeName[4];         // 0x0C: ACT_REC_NODE_VISIBILITY, may run past 4
    };
};

// A motion file (.mca): the records of its actions, then the BRRES file with the animations at mSize.
struct ActParamStream {
    s8 mMagic[4];                  // 0x00: "mca"
    u32 mSize;                     // 0x04: bytes of the records, with this head
    ActParamStream* mPrev;         // 0x08
    ActParamStream* mNext;         // 0x0C
    u32 mMode10;                   // 0x10: only streams with 3 are registered
    u32 mUseCount;                 // 0x14
    ActParamStream* mSelf;         // 0x18: set once registered
    u8 _pad1C[4];
    union {                        // 0x20
        CActParamRec mFirstRec;
        ActParamNameRec mFirstNameRec;
    };
};

// Conditions, called as (animation, action to start, argument); number 0x2A is the first.
typedef int (*ActParamConditionFn)(CActParamAnim*, u32, u32);
extern ActParamConditionFn sActParamConditions[0x66];
int actStartAfterUpdates(CActParamAnim* anim, u32 action, u32 updates);
int actStartAfterEndUpdates(CActParamAnim* anim, u32 action, u32 updates);
int actParamZero0(CActParamAnim*, u32, u32);
int actStartIfAction03(CActParamAnim*, u32);
int actStartIfAction04(CActParamAnim*, u32);
int actStartIfAction05(CActParamAnim*, u32);
int actStartIfAction07(CActParamAnim*, u32);
int actStartIfAction08(CActParamAnim*, u32);
int actStartIfAction09(CActParamAnim*, u32);
int actStartIfAction10(CActParamAnim*, u32);
int actStartIfAction11(CActParamAnim*, u32);
int actStartIfAction12(CActParamAnim*, u32);
int actStartIfAction13(CActParamAnim*, u32);
int actStartIfAction14(CActParamAnim*, u32);
int actStartIfAction15(CActParamAnim*, u32);
int actStartIfAction16(CActParamAnim*, u32);
int actStartIfAction17(CActParamAnim*, u32);
int actStartIfAction19(CActParamAnim*, u32);
int actStartIfAction20(CActParamAnim*, u32);
int actStartIfAction21(CActParamAnim*, u32);
int actStartIfAction22(CActParamAnim*, u32);
int actStartIfAction23(CActParamAnim*, u32);
int actStartIfAction24(CActParamAnim*, u32);
int actStartIfAction25(CActParamAnim*, u32);
int actStartIfAction26(CActParamAnim*, u32);
int actStartIfAction27(CActParamAnim*, u32);
int actStartIfAction28(CActParamAnim*, u32);
int actStartIfAction29(CActParamAnim*, u32);
int actStartIfAction31(CActParamAnim*, u32);

// When the records of an action are run; the handlers get it as bits. name-guess
enum ActParamWhen {
    ACT_WHEN_CONDITION = 0x1, // every update, for the conditions
    ACT_WHEN_BEFORE_START = 0x2,
    ACT_WHEN_START = 0x4,
    ACT_WHEN_UPDATE = 0x8 // every update, for the events
};

// Handlers of the record types, called as (when, data, track, record). `when` has bits of ActParamWhen. Each returns 1
// when it started another action.
typedef int (*ActParamRecFn)(u32, CActParamData*, CActParamTrack*, const ActParamRecHead*);
extern ActParamRecFn sActParamRecFns[ACT_REC_TYPE_COUNT];
int actParamZero1(u32, CActParamData*, CActParamTrack*, const ActParamRecHead*);
int actParamZero2(u32, CActParamData*, CActParamTrack*, const ActParamRecHead*);
int actParamZero3(u32, CActParamData*, CActParamTrack*, const ActParamRecHead*);
int actParamSetAnimKmh(u32 when, CActParamData* data, CActParamTrack* track, const ActParamFloatRec* rec);
int actParamSetNextAction(u32 when, CActParamData* data, CActParamTrack* track, const ActParamWordRec* rec);
int actParamSetNextRecord(u32 when, CActParamData* data, CActParamTrack* track, const ActParamNextRec* rec);
int actParamSetBlendFrames(u32 when, CActParamData* data, CActParamTrack* track, const ActParamFloatRec* rec);
int actParamItemMountEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec);
int actParamHitEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec);
int actParamSetEndFrame(u32 when, CActParamData* data, CActParamTrack* track, const ActParamByteRec* rec);
int actParamSetBlendOut(u32 when, CActParamData* data, CActParamTrack* track, const ActParamBlendOutRec* rec);
int actParamSetWater(u32 when, CActParamData* data, CActParamTrack* track, ActParamWaterRec* rec);
int actParamRequestEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamRequestRec* rec);
int actParamChangeFlags(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec);
int actParamSetEndMoveState(u32 when, CActParamData* data, CActParamTrack* track, const ActParamWordRec* rec);
int actParamSetActionWindow(u32 when, CActParamData* data, CActParamTrack* track, ActParamActionWindowRec* rec);
int actParamSoundEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamSoundRec* rec);
int actParamSetStartFrame(u32 when, CActParamData* data, CActParamTrack* track, const ActParamShortRec* rec);
int actParamSetHitEffect(u32 when, CActParamData* data, CActParamTrack* track, ActParamHitEffectRec* rec);
int actParamCamShakeEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamCamShakeRec* rec);
int actParamFixEffectScale(u32 when, CActParamData* data, CActParamTrack* track, const ActParamByteRec* rec);
int actParamSetFaceOffset(u32 when, CActParamData* data, CActParamTrack* track, const ActParamFaceOffsetRec* rec);
int actParamSetItemVisibility(u32 when, CActParamData* data, CActParamTrack* track, u8* rec);
int actParamNodeVisibilityEvent(u32 when, CActParamData* data, CActParamTrack* track, ActParamEventRec* rec);
int actParamCheckStart(u32 when, CActParamData* data, CActParamTrack* track, ActParamStartRec* rec);

// Does the action keep the scale of effects of this type?

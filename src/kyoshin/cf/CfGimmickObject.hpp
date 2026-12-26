#pragma once

// cf::CfGimmickObject: a map object the player can operate (door, lever, chest and the like), one per row of the
// object gimmick table. It runs through five steps (columns s1.. to s5..): step 1 and 2 wait for their conditions,
// step 3 waits for the player to use it, step 4 for the player to leave it, step 5 finishes it. Each step may change
// the LOD models, the map object, an effect, a sound and the camera.

#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

#include "types.h"
#include "kyoshin/cf/CfSoundMan.hpp"

// One of the two sets of conditions of step 2 (columns r1_.. and r2_..); 0 means no condition.
struct CfGimmickObjectCond {
    /* 0x00 */ u16 mQuestId;     // quest_FLG
    /* 0x02 */ u16 mQuestState;  // quest_STFLG: progress the quest must have
    /* 0x04 */ u16 mStoryMin;    // S_FLG_MIN
    /* 0x06 */ u16 mStoryMax;    // S_FLG_MAX
    /* 0x08 */ u16 mGimId;       // gimID: gimmick that must be finished
    /* 0x0A */ u16 mNamedId;     // named_FLG: unique enemy that must be defeated
    /* 0x0C */ u16 mItemId;      // item: item that must be held
    /* 0x0E */ u16 mItemLost;    // item_lost: the item is used up
};

// What one step does (columns s1.. to s5..).
struct CfGimmickObjectStep {
    /* 0x00 */ u16 mPcWait;      // pcwait: frames the player is held (steps 2 to 4)
    /* 0x02 */ u16 mCamId;       // camID: camera event
    /* 0x04 */ u8 mAct;          // ACT: action of the map object
    /* 0x05 */ u8 mLodType;      // LODtype: CfGimmick::LodAttr
    /* 0x06 */ u8 mLodSub;       // LODsub
    /* 0x07 */ u8 mEffect;       // EF
    /* 0x08 */ u16 mEffectAttr;  // EFATR: CfGimmick::EffectAttr
    /* 0x0A */ u16 mSe;          // SE
    /* 0x0C */ u16 mLodStop;     // LODSTOP
    /* 0x0E */ u8 mSeAttr;       // SEATR: CfGimmickObject::SeAttr
    /* 0x0F */ u8 gap_0F;
};


namespace cf {

class CfGimmickObject;

typedef int (CfGimmickObject::*CfGimmickObjectPMF)();

class CfGimmickObject : public CfGimmick {
public:
    CfGimmickObject(s32 row, CfGimmickObject** tail, int count, u32* flagWords);
    virtual ~CfGimmickObject();
    virtual void update();                // +0x10
    virtual void scriptStart();                      // +0x14
    virtual void scriptStop();                   // +0x18
    virtual void scriptFinish();                      // +0x1C
    virtual void updateColliderMatrix();  // +0x20 rebuild both colliders

    // Functions by mStep: sWaitFuncs until the step may run (FLAG_STEP_READY clear), then sRunFuncs.
    // All names of this block are name-guesses.
    static CfGimmickObjectPMF sWaitFuncs[6];
    static CfGimmickObjectPMF sRunFuncs[6];

    // Values of mStep, rows of sWaitFuncs and sRunFuncs.
    enum Step {
        STEP_1 = 0,
        STEP_2 = 1,
        STEP_3 = 2,
        STEP_4 = 3,
        STEP_5 = 4,
        STEP_NEXT = 5,
        STEP_FINISHED = 6
    };

    // Bits of mStateFlags.
    enum StateFlag {
        FLAG_PC_HELD = 0x1,
        FLAG_FADE_IN = 0x2,
        FLAG_FADE_OUT = 0x4,
        FLAG_LOD_SCROLLS = 0x8,
        FLAG_LOD_PLAYS = 0x10,
        FLAG_STEP3_WAITS = 0x20,
        FLAG_TIMER_ALL = 0x3F, // the timers of updateTimers
        FLAG_NEXT_WAITS = 0x40,
        FLAG_STEP4_WAITS = 0x80,
        FLAG_WEATHER = 0x100,
        FLAG_FORBIDS_SAVE = 0x200,
        FLAG_STEP_READY = 0x400, // the step may run
        FLAG_HAS_STEP3_ENEMIES = 0x800,
        FLAG_HAS_STEP5_ENEMIES = 0x1000,
        FLAG_ENEMIES_SPAWNED = 0x2000,
        FLAG_TOUCH_SE_WAITS = 0x4000,
        FLAG_SCRIPT_ONLY = 0x8000,
        FLAG_SCRIPT_STARTED = 0x10000,
        FLAG_MESSAGE = 0x20000, // a message of this gimmick is on screen
        FLAG_SHOW_MARKER = 0x40000, // this frame
        FLAG_MARKER_ON = 0x80000,
        FLAG_SE_WAITING = 0x100000, // mPendingSe starts as soon as sounds are allowed
        FLAG_SE_LOOPS = 0x200000,
        FLAG_ENV_SE_WAITING = 0x400000,
        FLAG_SE_MUTED = 0x800000, // the screen is faded out
        FLAG_SCRIPT_ACT = 0x1000000, // action 0x24 in place of the one from the table
        FLAG_ENEMIES_CALLED = 0x2000000,
        FLAG_ENEMY_MISSING = 0x4000000, // one left the field without dying
        FLAG_STEP_BACK = 0x8000000, // the enemies went missing, the step before runs again
        FLAG_FORCE_LOD_WAIT = 0x10000000,
        FLAG_REWIND_WANTED = 0x20000000,
        FLAG_REWIND = 0x40000000, // the LOD models go back to the first frame when the animation ends
        FLAG_ENEMIES_BEATEN = 0x80000000
    };

    // Bits of mVisible.
    enum VisibleFlag {
        VISIBLE_HIDDEN = 0x2,
        VISIBLE_NO_MARKER = 0x4,
        VISIBLE_MARKER_OFF_AFTER_USE = 0x8,
        VISIBLE_MARKER_AFTER_STEP1 = 0x10,
        VISIBLE_HIDE_PARTY = 0x20, // during the camera event
        VISIBLE_SKIP_IN_EVENT = 0x40,
        VISIBLE_RESTART_AT_STEP3 = 0x80
    };

    // Bits of the bdat column "SEATR".
    enum SeAttr {
        SE_NOT_POSITIONED = 0x1,
        SE_LOOP = 0x2,
        SE_STOP_10 = 0x4, // fades out over 10 frames
        SE_STOP_30 = 0x8,
        SE_STOP_60 = 0x10,
        SE_STOP_ALL = 0x1C,
        SE_RANGE_240 = 0x20,
        SE_RANGE_120 = 0x40
    };

    // Values of mCt; with the others it works until the map is loaded again.
    enum Count {
        CT_REPEAT = 1, // starts over after the last step
        CT_ONCE = 3 // stays finished in the save data
    };

    // Values of mStep3EneSkip, when step 3 is left to the enemies.
    enum EneSkip {
        ENE_SKIP_BEATEN = 1, // wait until the enemies are beaten
        ENE_SKIP_CONDITIONS = 2 // until the conditions end
    };

    // Values of mPendingSeKind.
    enum PendingSeKind {
        PENDING_SE_NORMAL = 0,
        PENDING_SE_RANGE_120 = 1,
        PENDING_SE_RANGE_240 = 2,
        PENDING_SE_NOT_POSITIONED = 3
    };

    // Bits of mCt until the constructor has read them.
    enum CtFlag {
        CT_SCRIPT_ACT = 0x40,
        CT_SCRIPT = 0x80 // only a script starts it
    };

    // name-guess: s3cleartype and s4cleartype, how the object comes or goes (frames of the fade).
    enum ClearType {
        CLEAR_FADE_IN_30 = 1,
        CLEAR_FADE_IN_60 = 2,
        CLEAR_FADE_IN_90 = 3,
        CLEAR_FADE_OUT_30 = 4,
        CLEAR_FADE_OUT_60 = 5,
        CLEAR_FADE_OUT_90 = 6,
        CLEAR_SHOW = 7,
        CLEAR_HIDE = 8,
        CLEAR_FADE_IN_30_B = 9
    };

    enum { LOCK_PC_ABSENT = 0x8000 }; // bit of mStep2LockPc

    int waitStep1();
    int waitStep2();
    int waitStep3();
    int waitStep4();
    int waitStep5();
    int waitNext();
    int runStep1And2();
    int runStep3();
    void changeStep();
    void forbidSaveInStep();
    bool isInsideClose(const ml::CVec3* pos);
    int runStep4();
    int runStep5();
    int runNext();
    // Helpers; name-guess for all of them.
    int fightEneGroups(u16* table);
    void applyStep();
    int updateTimers();
    void updateMarkerAndSound();
    void setMapVisible(int mode);
    void applyClearType(u8 clearType);
    void applyStepResults(int first, int end);
    void applyStepLod(u8 lod, const CfGimmickObjectStep* step);
    int waitTouchSe();
    bool isPcLocked();
    void startLodTimer(u8 lod, int forward);
    void refreshLods(f32 alpha);
    void scrollLods(f32 step);
    void resetLods();
    bool pollNamePost(u16 id);
    void respawnStep3Enemies();

    bool isFlag(u32 mask) const { return (mStateFlags & mask) != 0; }
    // Linked peer (mPeer) is absent or not fading in.
    bool isPeerIdle() const { if (mPeer != nullptr && mPeer->isFlag(FLAG_FADE_IN)) return false; return true; }
    void setFlag(u32 mask) { mStateFlags |= mask; }
    void clrFlag(u32 mask) { mStateFlags &= ~mask; }

    /* 0x84 */ CfGimmickObjectCond mConds[2];
    /* 0xA4 */ CfGimmickObjectStep mSteps[5];
    /* 0xF4 */ CfGimmickCollider mClCollider;  // cl_area: area the player leaves in step 4
    // Conditions of step 1; 0 means no condition.
    /* 0x13C */ u16 mQuestId;          // quest_FLG
    /* 0x13E */ u16 mQuestState;       // quest_STFLG
    /* 0x140 */ u16 mGimId;            // gimID
    /* 0x142 */ u16 mNamedId;          // named_FLG
    /* 0x144 */ u16 mStep3EneIds[3];   // s3gimENID1..3: enemy groups that appear in step 4
    /* 0x14A */ u16 mStep5EneIds[3];   // s5gimENID1..3: enemy groups to beat after step 5
    /* 0x150 */ u16 mNextWait;         // nextwait: frames before step 5
    /* 0x152 */ u16 mStep2LockPc;      // s2lockPC: bit per character; with LOCK_PC_ABSENT they must be absent, else present
    /* 0x154 */ u16 mNextQuestId;      // nextqFLG (not used)
    /* 0x156 */ u16 mStep2MsgId;       // s2MSGID
    /* 0x158 */ u16 mTouchSe;          // s3touchSE
    /* 0x15A */ u16 mStep3Wait;        // s3wait
    /* 0x15C */ u16 mStep4Wait;        // s4wait
    /* 0x15E */ u8 mCt;                // ct: Count, with CtFlag
    /* 0x15F */ u8 mPopStartHour;      // popSTIME
    /* 0x160 */ u8 mPopEndHour;        // popETIME
    /* 0x161 */ u8 mVisible;           // visible: VisibleFlag
    /* 0x162 */ u8 mStep3ClearType;    // s3cleartype, ClearType
    /* 0x163 */ u8 mStep4ClearType;    // s4cleartype, ClearType
    /* 0x164 */ u8 mStep3EneSkip;      // s3gimENskip: EneSkip
    /* 0x165 */ u8 mNextQuestState;    // nextqstFLG (not used)
    /* 0x166 */ u8 gap_166[0x168 - 0x166];
    // From here on name-guesses, except mStep and mLodSub.
    /* 0x168 */ CfGimmickObject* mPeer;  // other gimmick with the same first LOD model
    /* 0x16C */ f32 mFadeTimer;
    /* 0x170 */ f32 mPcWaitTimer;      // also counts the 30 frames after mTouchSe
    /* 0x174 */ f32 mScrollTimer;
    /* 0x178 */ f32 mLodTimer;         // rest of the LOD animation
    /* 0x17C */ f32 mStepTimer;        // counts mStep3Wait and mStep4Wait
    /* 0x180 */ f32 mEffectFadeTimer;
    /* 0x184 */ u32 mDeadEneBits;      // members of the enemy group seen dead
    /* 0x188 */ s16 mStep;             // Step
    /* 0x18A */ s16 mFadeFrames;
    /* 0x18C */ s16 mEneIdIndex;       // enemy group being fought
    /* 0x18E */ s16 mNextTimer;        // counts mNextWait
    /* 0x190 */ u16 mPendingSe;        // sound started as soon as sounds are allowed
    /* 0x192 */ u16 mPendingSeKind;    // PendingSeKind
    /* 0x194 */ u16 mLodSub;
    /* 0x196 */ s16 mEneLeft;
    /* 0x198 */ s16 mEneCount;
};

} // namespace cf

#include "kyoshin/cf/CfMapObjList.hpp"

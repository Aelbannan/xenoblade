#pragma once

// cf::CfGimmickObject: a map object the player can operate (door, lever, chest and the like), one per row of the
// object gimmick table. It runs through five steps (columns s1.. to s5..): step 1 and 2 wait for their conditions,
// step 3 waits for the player to use it, step 4 for the player to leave it, step 5 finishes it. Each step may change
// the LOD models, the map object, an effect, a sound and the camera.

#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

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
    /* 0x05 */ u8 mLodType;      // LODtype: 1 play, 2 play backwards, 4 jump to an end, 8 not looped, 0x40 changes the weather area
    /* 0x06 */ u8 mLodSub;       // LODsub
    /* 0x07 */ u8 mEffect;       // EF
    /* 0x08 */ u16 mEffectAttr;  // EFATR: 0x4 release, 0x10 place at the gimmick, 0x20 stays, 0x40 fade out
    /* 0x0A */ u16 mSe;          // SE
    /* 0x0C */ u16 mLodStop;     // LODSTOP
    /* 0x0E */ u8 mSeAttr;       // SEATR: 0x1 not positioned, 0x2 loops, 0x1C stop, 0x20 / 0x40 audible from 240 / 120
    /* 0x0F */ u8 gap_0F;
};


namespace cf {

class CfGimmickObject;

typedef int (CfGimmickObject::*CfGimmickObjectPMF)();

class CfGimmickObject : public CfGimmick {
public:
    CfGimmickObject(s32 row, CfGimmickObject** tail, int count, u32* flagWords);
    virtual ~CfGimmickObject();
    virtual void CfGimmick_Update();                // +0x10 step-machine driver
    virtual void scriptStart();                      // +0x14
    virtual void scriptStop();                   // +0x18
    virtual void scriptFinish();                      // +0x1C
    virtual void CfGimmick_UpdateColliderMatrix();  // +0x20 rebuild both colliders

    // Functions by mStep: sWaitFuncs until the step may run (state flag 0x400 clear), then sRunFuncs.
    // All names of this block are name-guesses.
    static CfGimmickObjectPMF sWaitFuncs[6];
    static CfGimmickObjectPMF sRunFuncs[6];

    int waitStep1();
    int waitStep2();
    int waitStep3();
    int waitStep4();
    int waitStep5();
    int waitNext();
    int runStep1And2();
    int runStep3();
    int runStep4();
    int runStep5();
    int runNext();
    // Helpers; name-guess for all of them.
    int fightEneGroups(u16* table);
    void applyStep();
    int updateTimers();
    void updateMarkerAndSound();
    void setMapVisible(int mode);
    void applyClearType(u8 arg);
    void applyStepResults(int a, int b);
    void applyStepLod(u8 lod, const CfGimmickObjectStep* step);
    int waitTouchSe();
    int isPcLocked();
    void startLodTimer(u8 lod, int mode);
    void refreshLods(f32 alpha);
    void scrollLods(f32 step);
    void resetLods();
    bool pollNamePost(u16 id);

    bool isFlag(u32 mask) const { return (mStateFlags & mask) != 0; }
    // Linked peer (mPeer) is absent or not fading in (flag 0x2).
    bool isPeerIdle() const { if (mPeer != 0 && mPeer->isFlag(0x2)) return false; return true; }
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
    /* 0x152 */ u16 mStep2LockPc;      // s2lockPC: bit per character; with 0x8000 they must be absent, else present
    /* 0x154 */ u16 mNextQuestId;      // nextqFLG (not used)
    /* 0x156 */ u16 mStep2MsgId;       // s2MSGID
    /* 0x158 */ u16 mTouchSe;          // s3touchSE
    /* 0x15A */ u16 mStep3Wait;        // s3wait
    /* 0x15C */ u16 mStep4Wait;        // s4wait
    /* 0x15E */ u8 mCt;                // ct: 1 starts over after the last step, 3 stays finished in the save data
    /* 0x15F */ u8 mPopStartHour;      // popSTIME
    /* 0x160 */ u8 mPopEndHour;        // popETIME
    /* 0x161 */ u8 mVisible;           // visible (bits)
    /* 0x162 */ u8 mStep3ClearType;    // s3cleartype, see applyClearType
    /* 0x163 */ u8 mStep4ClearType;    // s4cleartype
    /* 0x164 */ u8 mStep3EneSkip;      // s3gimENskip: 1 wait until the enemies are beaten, 2 until the conditions end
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
    /* 0x188 */ s16 mStep;             // 0 to 4 for step 1 to 5, 5 after them, 6 finished
    /* 0x18A */ s16 mFadeFrames;
    /* 0x18C */ s16 mEneIdIndex;       // enemy group being fought
    /* 0x18E */ s16 mNextTimer;        // counts mNextWait
    /* 0x190 */ u16 mPendingSe;        // sound started as soon as sounds are allowed
    /* 0x192 */ u16 mPendingSeKind;    // 3 not positioned, 2 / 1 audible from 240 / 120, 0 normal
    /* 0x194 */ u16 mLodSub;
    /* 0x196 */ s16 mEneLeft;
    /* 0x198 */ s16 mEneCount;
};

} // namespace cf

#include "kyoshin/cf/CfMapObjList.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

void CfGimmick_ForbidMenu();
void CfGimmick_SetGlobalFlagC0042();
void CfGimmick_ForbidSave();
void CfGimmick_SetGlobalFlagC0002();
void CfGimmick_HidePartyInCamEvt();
void CamEvtProgramEventCam(int idx);

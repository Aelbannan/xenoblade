#pragma once

// cf::CfGimmickItem: a place where up to three items are needed (columns A_Item to C_Item, one row of the item
// gimmick table). When the player uses it and has them, an effect and a camera event run, the items marked in
// A_Lost to C_Lost are used up and geItem is given.

#include "kyoshin/cf/CfGimmick.hpp"
#include "types.h"
#include "kyoshin/plugin/ocBdat.hpp"

namespace cf {

class CfGimmickItem : public CfGimmick {
public:
    CfGimmickItem(int rowId);
    virtual ~CfGimmickItem();
    virtual void update();   // runs the current state, then spawns or cleans up

    // One per state; name-guess.
    void waitUse();
    void showFailMessage();
    void runEffect();
    void finishUse();
    void waitLeaveArea();
    void noop();

    // Posts message `id` once; true while it is on screen. name-guess
    bool showMessage(u16 id);

    // name-guess: values of mState, rows of sStateFuncs.
    enum State {
        STATE_WAIT_USE = 0,
        STATE_SHOW_FAIL_MESSAGE = 1,
        STATE_RUN_EFFECT = 2,
        STATE_FINISH_USE = 3,
        STATE_WAIT_LEAVE_AREA = 4,
        STATE_DONE = 5
    };

    // name-guess: bits of mStateFlags.
    enum StateFlag {
        FLAG_LOSE_A = 0x1, // A_Lost: the item is used up; the next two bits stand for B and C
        FLAG_EFFECT = 0x8, // the effect has started
        FLAG_SHOW_MARKER = 0x10, // this frame: the conditions hold
        FLAG_MESSAGE = 0x20 // a message of this gimmick is on screen
    };

    typedef void (CfGimmickItem::*StateFunc)();
    static StateFunc sStateFuncs[6];

    /* 0x84 */ u16 mItemIds[3];          // A_Item..C_Item: items that must be held
    /* 0x8A */ u16 mGetItemId;           // geItem: item received
    /* 0x8C */ u16 mMsgId2;              // MSG2: message after the effect; MSG1 (mMsgId) tells that an item is missing
    /* 0x8E */ u16 mSwitchSe;             // swtSE: sound when the player uses it
    /* 0x90 */ u16 mFinishSe;             // finSE: sound that goes with the effect
    /* 0x92 */ u16 mCamId;               // camID: camera event
    /* 0x94 */ u16 mQuestId;             // quest_FLG
    /* 0x96 */ u8 mQuestMax;              // quest_Max: progress up to which it works
    /* 0x97 */ u8 mQuestMin;              // quest_Min: progress from which it works
    /* 0x98 */ u8 mTime;                 // time: frames between the effect and MSG2
    /* 0x99 */ u8 mLodSub;               // LODSub
    /* 0x9A */ u8 mLodType;              // LODType (not used: the LOD model is run by mCt)
    /* 0x9B */ u8 mEffect;               // EFF
    /* 0x9C */ u8 mCt;                   // ct: 2 or 3 works once, 3 also after loading; else again and again
    /* 0x9E */ u16 mState;             // current state (index into sStateFuncs)
    /* 0xA0 */ u16 mTimer;             // counts mTime
};

} // namespace cf



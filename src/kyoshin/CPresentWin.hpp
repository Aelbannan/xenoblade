#pragma once

#include <types.h>
#include <nw4r/lyt.h>
#include "monolib/work/IWorkEvent.hpp"

// The gift window of the item menu: pick the party member who gives the item, then the one who
// gets it, and the affinity of the two changes.
class CPresentWin : public IWorkEvent {
public:
    enum State {
        STATE_CLOSED = 0,
        STATE_OPENING = 1,
        STATE_OPEN = 2,
        STATE_CLOSING = 3,
        STATE_RESULT = 4
    };

    CPresentWin();
    virtual ~CPresentWin();

    void init(nw4r::lyt::ArcResourceAccessor* accessor);
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void term();
    bool isActive();
    bool isSettled();
    void open();
    void close();
    void give();
    void setItem(u16 itemNo);
    void prevPc();
    void nextPc();
    void movePrevPc();
    void toggleReceiver();
    bool isPickingReceiver();
    bool isGiven();
    nw4r::math::VEC3 getFacePos();
    u8 getGiver();
    u8 getReceiver();
    void stepOpenAnim();
    void stepCloseAnim();
    void stepResultAnim();
    void showGiver();
    void showReceiver();
    void collectParty();
    u8 getPcId(u32 index);

    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x04
    nw4r::lyt::Layout* mpLayout;               // 0x08
    nw4r::lyt::AnimTransform* mAnimIn;         // 0x0C
    nw4r::lyt::AnimTransform* mAnimResult;     // 0x10
    nw4r::lyt::Pane* mPropPane;                // 0x14 "nul_proportion", scaled on a wide screen
    nw4r::lyt::Pane* mGiverFace;               // 0x18
    nw4r::lyt::Pane* mReceiverFace;            // 0x1C
    nw4r::lyt::Pane* mGiverName;               // 0x20
    nw4r::lyt::Pane* mReceiverName;            // 0x24
    nw4r::lyt::Pane* mGiverPic;                // 0x28
    nw4r::lyt::Pane* mReceiverPic;             // 0x2C
    bool mIsActive;                            // 0x30
    bool mPickReceiver;                        // 0x31 false while the giver is picked
    u8 mGiver;                                 // 0x32 index into mParty
    u8 mReceiver;                              // 0x33 index into mParty
    u16 mItemNo;                               // 0x34 row of the item list
    bool mIsGiven;                             // 0x36 the result was shown, only closing is left
    u8 mState;                                 // 0x37
    bool mIsSettled;                           // 0x38 no animation is running
    u8 mParty[8];                              // 0x39 character ids
    u8 mPartyCount;                            // 0x41
};

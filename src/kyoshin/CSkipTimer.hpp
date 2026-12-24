#pragma once

#include <types.h>
#include "kyoshin/CSysWin.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>

// The screen that changes the time of day: a clock (CSkipTimer), the chosen time as digital text
// over a picture of that part of the day (CSkipTimer2), and the message window that opens
// when the player confirms it. The class names are retail's (RTTI); member names come from the layout, pane and message
// names and from what the code does.

class CSkipTimer2 {
public:
    enum State {
        STATE_CLOSED = 0,
        STATE_OPENING = 1,
        STATE_OPEN = 2,
        STATE_CLOSING = 3,
        STATE_PICTURE_OUT = 4,
        STATE_PICTURE_IN = 5
    };

    CSkipTimer2(nw4r::lyt::ArcResourceAccessor* accessor = nullptr);
    virtual ~CSkipTimer2();

    void init();
    void update();
    void term();
    void open(u8 picture);
    void changePicture(u8 picture);
    void setTimeText(int hour, int minute);
    void updateOpening();
    void updateClosing();
    void updatePictureOut();
    void updatePictureIn();
    void setReady();
    void bindAnim();
    void showPicture(u8 picture);

    UnkClass_8045F564 mMemRegion;               // 0x04
    nw4r::lyt::ArcResourceAccessor* mAccessor;  // 0x14 - owned by CSkipTimer
    nw4r::lyt::Layout* mLayout;                 // 0x18
    nw4r::lyt::AnimTransform* mAnim;            // 0x1C
    u8 mVisible;                                // 0x20
    u8 mState;                                  // 0x21
    u8 mReady;                                  // 0x22 - only written
    u8 mIdle;                                   // 0x23 - no animation is running
    u8 mPicture;                                // 0x24 - 1 to 7, pane nul_bg00 to nul_bg06
};
// size: 0x28

class CSkipTimer : public IWorkEvent {
public:
    enum State {
        STATE_CLOSED = 0,
        STATE_OPENING = 1,
        STATE_OPENING_PICTURE = 2,
        STATE_SELECT = 3,
        STATE_CLOSING_PICTURE = 4,
        STATE_CLOSING = 5,
        STATE_OPENING_WINDOW = 6,
        STATE_CLOSING_WINDOW = 7
    };

    CSkipTimer();
    virtual ~CSkipTimer();

    virtual bool OnFileEvent(CEventFile* pEventFile);

    void load();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void term();
    int isReady();
    int isIdle();
    int isDone();
    void nextHour();
    void prevHour();
    void open();
    void close();
    // The confirm and cancel buttons. Without the message window, confirm opens it and cancel ends
    // the screen; with it, either button sets the clock.
    void confirm();
    void cancel();
    // Is the message window open, or the screen finished?
    int isBusy();
    void updateOpening();
    void updateOpeningPicture();
    void updateClosingPicture();
    void updateClosing();
    void updateOpeningWindow();
    void updateClosingWindow();
    void start();
    void updateClock();
    // Number of the picture for the chosen hour.
    int getPicture();
    void bindOpenAnim();
    void bindClockAnim();

    UnkClass_8045F564 mMemRegion;               // 0x04
    CFileHandle* mFileHandle;                   // 0x14
    nw4r::lyt::ArcResourceAccessor* mAccessor;  // 0x18
    nw4r::lyt::Layout* mLayout;                 // 0x1C
    nw4r::lyt::AnimTransform* mOpenAnim;        // 0x20
    nw4r::lyt::AnimTransform* mClockAnim;       // 0x24 - one round is one day
    u8 mVisible;                                // 0x28
    u8 mState;                                  // 0x29
    u8 mReady;                                  // 0x2A
    u8 mIdle;                                   // 0x2B - no animation is running
    s16 mHour;                                  // 0x2C
    s16 mMinute;                                // 0x2E
    u8 mDone;                                   // 0x30 - clock set or cancelled
    CSysWin mSysWin;                            // 0x34
    CSkipTimer2 mSkipTimer2;                    // 0x70
};
// size: 0x98

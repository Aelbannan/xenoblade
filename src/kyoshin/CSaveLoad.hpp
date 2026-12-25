#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
class CBaseCur;
#include <nw4r/lyt.h>

#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"

class CFileHandle;

// The cursor on a slot.
class CSLCur {
public:
    CSLCur(nw4r::lyt::ArcResourceAccessor* accessor);
    ~CSLCur();
    virtual void createLayout();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void destroy();
    void setPos(const nw4r::math::VEC3* pos);
    void tickAnim();
    void bindPane();

    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x04
    nw4r::lyt::Layout* mLayout;                // 0x08
    nw4r::lyt::AnimTransform* mAnimLoop;       // 0x0C
    nw4r::lyt::AnimTransform* mAnimPush;       // 0x10
    u8 mVisible;                               // 0x14
    // mState, after the animation that runs (name-guess)
    enum State {
        STATE_LOOP = 0,
        STATE_PUSH = 1
    };

    u8 mState;                                 // 0x15 a State
};

// The "now saving" window.
class CSLSub {
public:
    CSLSub(nw4r::lyt::ArcResourceAccessor* accessor);
    ~CSLSub();
    void create();
    void update();
    void destroy();
    void setBusy();
    void tickIn();
    void tickOut();
    void bindPane();
    void setMessage(const char* msg);

    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x00
    nw4r::lyt::Layout* mLayout;                // 0x04
    nw4r::lyt::AnimTransform* mAnimTrans;      // 0x08
    // mState (name-guess)
    enum State {
        STATE_IDLE = 0,
        STATE_IN = 1,
        STATE_SHOWN = 2,
        STATE_OUT = 3
    };

    u8 mState;                                 // 0x0C a State
    u8 mShown;                                 // 0x0D
    u8 mIdle;                                  // 0x0E
};

// Data of a slot, 0x20 bytes into its header buffer. What the unknown bytes mean is open.
struct CSLSaveSlot {
    u8 mUnk00;                 // 0x00
    u8 mUnk01;                 // 0x01
    u8 mClockMinute;           // 0x02 time of saving
    u8 mClockSecond;           // 0x03 name-guess
    u16 mYear;                 // 0x04 date of saving
    u16 mMonth;                // 0x06
    u8 mClockHour;             // 0x08
    u8 mDay;                   // 0x09
    u16 mPlayTime;             // 0x0A
    u16 mMinutes;              // 0x0C
    u16 mStartPlace;           // 0x0E
    u8 mUnk10;                 // 0x10
    u8 mGender;                // 0x11
    u16 mUnk12;                // 0x12
    u32 mAwardRecord[7];       // 0x14
    u8 mUnk30[0x14];           // 0x30
    char mPlayerName[0x20];    // 0x44
    u16 mLevel;                // 0x64
    u8 mClassFlag;             // 0x66
    u8 mClassIndex;            // 0x67
    u8 mUnk68[0x18];           // 0x68
    u8 mThumbnail[0x9C00];     // 0x80
};

/* NAND header buffer: the first 0x20 bytes are the transfer header, then
 the save record. */
struct CSLBuffer {
    u8 mNandHeader[0x20];      // 0x00
    CSLSaveSlot mSlot;         // 0x20
};

// The three header buffers.
class CSLData {
public:
    CSLData();
    ~CSLData();
    void allocBufs();
    void freeBufs();
    void bindSlots();
    int isReady();
    CSLSaveSlot* getSlot(u8 index);
    static void onSlotRead(u32 type, u32 slot, u32 ok, s32 result, void* payload);

    CSLBuffer* mBuf[3]; // 0x00
    u8 mRead[3];     // 0x0C - header read finished
    u8 mValid[3];    // 0x0F - header valid
};

class CSaveLoad : public IWorkEvent {
public:
    CSaveLoad(u8 load, u8 arg);
    virtual ~CSaveLoad();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    void loadSaveData();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void reset();
    int isReady();
    int getIdle();
    int isBusy();
    void open();
    void close();
    void curUp();
    void curDown();
    void pageUp();
    void pageDown();
    void confirm();
    void cancel();
    int getDone();
    void openDel();
    u8 getHelpKind();
    void tickOpenA();
    void tickOpenB();
    void tickCloseB();
    void tickCloseA();
    void tickConf();
    void execOp();
    void finish();
    void tickWait();
    void tickWindow();
    void tickSlot();
    void enAnimA();
    void enAnimB();
    void refresh();
    void renderSlots();
    void bestSlot();
    static void onFile(u32 type, u32 slot, u32 ok, s32 result, void* payload);

    CLayoutRegion mMemRegion;                  // 0x04
    CFileHandle* mFileHandle;                      // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcAccessor;  // 0x18
    nw4r::lyt::Layout* mLayout;                    // 0x1C
    nw4r::lyt::AnimTransform* mAnimTransA;         // 0x20
    nw4r::lyt::AnimTransform* mAnimTransB;         // 0x24
    CSLCur mCur;                                   // 0x28
    CCur18 mCursor;                                // 0x40 cursor of the confirm window
    CScrollBar mScrollBar;                         // 0x58
    CSysWin mConfirmWin;                           // 0x98 - confirm window
    CSysWin mResultWin;                            // 0xD4 - result window
    CSLSub mSub;                                   // 0x110
    u8 mIsOpen;                                  // 0x120
    u8 mState;                                     // 0x121 - state
    u8 mReady;                                     // 0x122
    u8 mIdle;                                      // 0x123 - getIdle()
    u8 mCursorRow;                                 // 0x124 - cursor row
    s16 mScrollTop;                                // 0x126 - scroll top
    u8 mConfirmCursor;                             // 0x128 - confirm-window cursor (0/1)
    u8 mLoadMode;                                  // 0x129 - load mode (0 save, nonzero load)
    u8 mDone;                                      // 0x12A - getDone()
    u8 mCantCancel;                                  // 0x12B
    u8 mDeleteMode;                                // 0x12C - erase/delete pending (openDel)
    u8 mLoadConfirmed;                                  // 0x12D
    u8 mErrorPending;                              // 0x12E - error message pending
    u8 mMsgKind;                                   // 0x12F - result handed to onFile
    TPLPalette* mSlotTex[3];                       // 0x130 pictures of the slots, 0x9C00 bytes each
    CSLData mData;                                 // 0x13C

    // mState (name-guess)
    enum State {
        SAVE_LOAD_STATE_CLOSED = 0,
        SAVE_LOAD_STATE_OPENING = 1,
        SAVE_LOAD_STATE_OPENING_SLOTS = 2,
        SAVE_LOAD_STATE_SELECT = 3,
        SAVE_LOAD_STATE_CLOSING_SLOTS = 4,
        SAVE_LOAD_STATE_CLOSING = 5,
        SAVE_LOAD_STATE_OPENING_CONFIRM = 6,
        SAVE_LOAD_STATE_ANSWERED = 7,
        SAVE_LOAD_STATE_OPENING_RESULT = 8,
        SAVE_LOAD_STATE_CLOSING_RESULT = 9,
        SAVE_LOAD_STATE_OPENING_BUSY = 10,
        SAVE_LOAD_STATE_CLOSING_BUSY = 11,
        SAVE_LOAD_STATE_READING_SLOTS = 12
    };

    // Rows of MNU_sysmes for the second answer.
    enum SysMesRow {
        SYSMES_ROW_57 = 0x57, // saving
        SYSMES_ROW_58 = 0x58  // loading
    };
};

int getSaveLoadOp(void);
extern CSaveLoad* gCSaveLoadInstance;

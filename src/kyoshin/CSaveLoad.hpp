#pragma once

#include <types.h>
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CBaseCur.hpp"
class CBaseCur;
#include <nw4r/lyt.h>

#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"

class CFileHandle;
struct CfNandSaveBlock;
struct CfNandSaveBuf;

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
    void stepPush();
    void enableLoopAnim();

    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x04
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
    void open();
    void stepIn();
    void stepOut();
    void enableInAnim();
    void setMessage(const char* msg);

    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x00
    nw4r::lyt::Layout* mLayout;                // 0x04
    nw4r::lyt::AnimTransform* mAnimIn;      // 0x08
    // mState (name-guess)
    enum State {
        STATE_IDLE = 0,
        STATE_IN = 1,
        STATE_SHOWN = 2,
        STATE_OUT = 3
    };

    u8 mState;                                 // 0x0C a State
    bool mShown;                               // 0x0D
    u8 mIdle;                                    // 0x0E
};

// The front parts of the three save files.
class CSLData {
public:
    CSLData();
    ~CSLData();
    void allocBufs();
    void freeBufs();
    void readSlots();
    bool isReady();
    CfNandSaveBuf* getSlot(u8 index);
    static void onSlotRead(u32 type, u32 slot, u32 ok, s32 result, void* payload);

    CfNandSaveBlock* mBuf[3]; // 0x00
    bool mRead[3];   // 0x0C the slot has been read
    u8 mValid[3];    // 0x0F the slot holds a save
};

// The slots of the save files, to save, load or delete one.
class CSaveLoad : public IWorkEvent {
public:
    // Values of gSaveLoadOperation. name-guess
    enum Operation {
        OPERATION_DELETE = 0,
        OPERATION_LOAD = 2,
        OPERATION_SAVE = 3
    };

    CSaveLoad(u8 loadMode, u8 isEventSave);
    virtual ~CSaveLoad();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    void load();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void teardown();
    bool isReady();
    bool isIdle();
    bool isBusy();
    void open();
    void close();
    void cursorUp();
    void cursorDown();
    void pageUp();
    void pageDown();
    void confirm();
    void cancel();
    bool isDone();
    void askDelete();
    u8 getKeyHelpId();
    void stepIn();
    void stepInfoIn();
    void stepInfoOut();
    void stepOut();
    void waitConfirmOpen();
    void startOperation();
    void waitResultClose();
    void waitBusyOpen();
    void openResult();
    void waitSlotsRead();
    void enableInAnim();
    void enableInfoAnim();
    void moveCursor();
    void updateSlots();
    void selectNewestSlot();
    static void onOperationDone(u32 type, u32 slot, u32 ok, s32 result, void* payload);

    CLayoutRegion mMemRegion;                  // 0x04
    CFileHandle* mArcFile;                      // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;  // 0x18
    nw4r::lyt::Layout* mLayout;                    // 0x1C
    nw4r::lyt::AnimTransform* mAnimIn;         // 0x20
    nw4r::lyt::AnimTransform* mAnimInfoIn;         // 0x24
    CSLCur mSlotCursor;                                   // 0x28 cursor on a slot
    CCur18 mCursor;                                // 0x40 cursor of the confirm window
    CScrollBar mScrollBar;                         // 0x58
    CSysWin mConfirmWin;                           // 0x98 the question
    CSysWin mResultWin;                            // 0xD4 the result
    CSLSub mBusyWin;                                   // 0x110
    bool mLoaded;                                  // 0x120 the layout exists
    u8 mState;                                     // 0x121 a State
    bool mReady;                                   // 0x122
    bool mIdle;                                      // 0x123 0 while the opening or closing animation runs
    u8 mCursorRow;                                 // 0x124 row on the page
    s16 mTopRow;                                // 0x126 slot in the first row
    u8 mConfirmCursor;                             // 0x128 answer under the cursor of the confirm window, 0 or 1
    u8 mLoadMode;                                  // 0x129 0 to save, else to load
    bool mDone;                                      // 0x12A the chosen file has been loaded
    u8 mIsEventSave;                               // 0x12B name-guess, see NandSaveSlot
    u8 mDeleteMode;                                // 0x12C the question or the operation is about deleting
    u8 mLoadConfirmed;                                  // 0x12D
    u8 mErrorPending;                              // 0x12E the operation failed
    u8 mErrorKind;                                   // 0x12F the result of the failed operation, 1 to 4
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

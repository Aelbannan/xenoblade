#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"

#include <nw4r/lyt.h>

#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/IWorkEvent.hpp"

struct CTagProcessor;

// Name and comment of one award.
class CPlayAwardEntry {
public:
    CPlayAwardEntry() : mTitle(nullptr), mComment(nullptr) {}
    CPlayAwardEntry(char* title, char* comment) : mTitle(title), mComment(comment) {}
    ~CPlayAwardEntry() {}

    char* mTitle; // 0x0 column "title"
    char* mComment; // 0x4 column "comment1" or "comment2"
};

// The awards on their two pages ("genre"), in the order of the column "order".
class CPlayAwardEntryArray {
public:
    CPlayAwardEntryArray();
    ~CPlayAwardEntryArray();

    CPlayAwardEntry mEntries[2][0x100]; // 0x00-0xFFF [page][row]
    u8 mOwnedCount; // 0x1000 (name-guess)
    u8 mTotalCount; // 0x1001 (name-guess)
    f32 mPercent; // 0x1004 owned of all
    u8 mEntryCounts[2]; // 0x1008-0x1009 rows of each page
    u8 mPageIndex; // 0x100A page of the last award
    s16 mCursorRow; // 0x100C row of the last award
    s16 mTopRow; // 0x100E

    void buildEntries();
    CPlayAwardEntry* findEntry(int index);
};

// List of the awards (menu/jp/PlayAwardList.arc).
class CPlayAwardList : public IWorkEvent {
public:
    CPlayAwardList(int unused = 0); // arg is not used
    virtual ~CPlayAwardList();
    virtual bool OnFileEvent(CEventFile* event);

    void LoadLayouts();
    void UpdateList();
    void DrawList(nw4r::lyt::DrawInfo* drawInfo);
    void ReleaseList();
    bool IsListReady();
    bool IsIdle();
    void RequestOpen();
    void RequestClose();
    void MoveCursorUp();
    void MoveCursorDown();
    void ScrollPageUp();
    void ScrollPageDown();
    void FlipPage();
    s32 GetKeyHelpId();
    void StepIn();
    void StepInfoIn();
    void StepInfoOut();
    void StepOut();
    void EnableInAnim();
    void EnableInfoAnim();
    void RefreshEntryPanes();
    void RefreshCursor();
    void RefreshPageTitles();
    void LoadEntries();

    CLayoutRegion mMemRegion; // 0x04-0x13
    CFileHandle* mArcFile; // 0x14 menu/jp/PlayAwardList.arc
    CFileHandle* mBdatFile; // 0x18 the awards' bdat
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x1C
    nw4r::lyt::Layout* mpLayout; // 0x20
    nw4r::lyt::AnimTransform* mAnimIn; // 0x24 "_in"
    nw4r::lyt::AnimTransform* mAnimInfoIn; // 0x28 "_info_in"
    CTagProcessor* mTagProcessor; // 0x2C of the comments
    CCur18 mCursor; // 0x30-0x47
    CScrollBar mScrollBar; // 0x48-0x87
    u8 mLoaded; // 0x88
    u8 mState; // 0x89 a State
    bool mReady; // 0x8A
    bool mIdle; // 0x8B no opening or closing animation runs
    s16 mCursorRow; // 0x8C 0 to 8
    s16 mTopRow; // 0x8E
    s8 mPage; // 0x90
    CPlayAwardEntryArray mEntryArray; // 0x94

    // Named after the animation that runs (name-guess).
    enum State {
        PLAY_AWARD_STATE_CLOSED = 0,
        PLAY_AWARD_STATE_IN = 1,
        PLAY_AWARD_STATE_INFO_IN = 2,
        PLAY_AWARD_STATE_OPEN = 3,
        PLAY_AWARD_STATE_INFO_OUT = 4,
        PLAY_AWARD_STATE_OUT = 5
    };
};

extern BdatHeader* sPlayAwardBdat;

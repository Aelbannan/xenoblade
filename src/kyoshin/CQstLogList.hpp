#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <stdio.h>
#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"

#include "kyoshin/CSortMenu.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/QstData.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

namespace nw4r { namespace math { struct VEC3; } }

// One row of the quest log's sort menu.
struct CQstLogListEntry {
    CQstLogListEntry(s8 filter = -1, u8 sortKind = 0, const char* text = nullptr);

    s8 mFilter;       // 0x0 map id for kind 4 (QstData::Sort's filter), else -1
    u8 mSortKind;     // 0x1 QstData::Sort's kind
    char mText[0x20]; // 0x2
};

// The list of the quest log menu with its sort menu.
class CQstLogList : public IWorkEvent {
public:
    CQstLogList(u16 arg2);
    virtual ~CQstLogList();
    virtual bool OnFileEvent(CEventFile* event);

    int IsIdle();
    int IsSortMenuOpen(); // name-guess
    int IsReady();
    void LoadArc();
    void FrameUpdate();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    void Teardown();
    void BeginOpen();
    void BeginClose(int flag);
    void ScrollUp();
    void ScrollDown();
    void PageUp();
    void PageDown();
    void ToggleSort();
    void ConfirmSort(int flag);
    void ApplySortSelection();
    u32 GetSelectedQuestLo();
    void StepIn();
    void StepInfoIn();
    void StepInfoOut();
    void StepOut();
    void EnableInAnim();
    void EnableInfoAnim();
    void RefreshRows();
    void DrawRow(BdatHeader* name, int questId, int index, int flag, u8 show, u8 state);
    void ClearRows();
    void MoveCursor();
    void FillSortMenu();
    void RefreshHeader();

    CLayoutRegion mMemRegion;    // 0x04..0x13
    CFileHandle* mArcFile; // 0x14 QstLogList.arc
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x18
    nw4r::lyt::Layout* mpLayout; // 0x1C
    nw4r::lyt::AnimTransform* mAnimIn; // 0x20
    nw4r::lyt::AnimTransform* mAnimInfoIn; // 0x24
    CCur18 mCur18;                   // 0x28..0x3F
    CScrollBar mScrollBar;           // 0x40..0x7F - quest list scroll bar
    CSortMenu mSortMenu;             // 0x80..0x16F
    u8 mLoaded; // 0x170 1 once the layout is built
    s32 mState; // 0x174 State
    u8 mReady; // 0x178
    u8 mIdle; // 0x179 0 while an animation runs or the chosen quest is shown
    u8 mSortMenuOpen; // 0x17A name-guess
    s8 mSortCursor; // 0x17B row of the sort menu. name-guess
    s8 mSortTop; // 0x17C first visible row of the sort menu. name-guess
    s8 mCursorRow; // 0x17D row of the list, 0-9
    s16 mTopRow; // 0x17E first visible quest
    u16 mQuestId; // 0x180 the quest that is selected first. name-guess
    QstData mQstData;                // 0x182..0x2187 quest-info table (0x2006)
    // mState. name-guess
    enum State {
        QST_LOG_STATE_CLOSED = 0,
        QST_LOG_STATE_IN = 1,
        QST_LOG_STATE_INFO_IN = 2,
        QST_LOG_STATE_OPEN = 3,
        QST_LOG_STATE_INFO_OUT = 4,
        QST_LOG_STATE_OUT = 5
    };
};

#include "kyoshin/cf/CtrlRemoteApi.hpp"

extern s32 sQuestCount; // quests of the sorted list. name-guess
extern u32 sSortEntryCount; // rows of the sort menu
// The quest under the cursor: its id, its table (gQuestBdatTables) and its flag. name-guess
extern u32 sSelectedQuestId;
extern u32 sSelectedQuestIndex;
extern u32 sSelectedQuestResource;
extern u32 sQuestLogPaneColor; // colour of an ordinary row

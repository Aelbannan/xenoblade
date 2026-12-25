#pragma once

#include <types.h>
#include <nw4r/lyt.h>

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CSortMenu.hpp"
#include "kyoshin/CBaseCur.hpp"         // CCur18 cursor member
#include "monolib/device/CDeviceFont.hpp" // IDeviceFontInfo / CDeviceFont
#include "kyoshin/code_80135FDC.hpp"  // AnimRewindFrame, advanceAnimTransform, BdatTouchStringCell, LayoutSetTextBoxFmtValue
#include "kyoshin/cf/voice/cvsys/CVS_THREAD_REVIVE.hpp"  // cf::CfObjectActor (TutorialList_PlayTutorialVoice)
#include "kyoshin/code_80135FDC_State.hpp"


// Tutorial id table: the ids of every unlocked tutorial in display order plus
// the page/scroll split of the selected entry.
struct CTutorialIdTable {
    u16 mIds[0x80];   // 0x00: collected tutorial ids
    u16 mCount;       // 0x100: number of entries
    s16 mSelRow;      // 0x102: row of the selected entry within its page
    s16 mScrollBase;  // 0x104: scroll offset of the selected entry's page

    CTutorialIdTable();
    ~CTutorialIdTable();
    void Rebuild(u16 target, int filter);
    u16 GetEntryIdAt(u16 index);
};

// The list of the tutorials seen so far, with the menu that picks a category.
class CTutorialList : public IWorkEvent {
public:
    CTutorialList(u16 targetId);
    virtual ~CTutorialList();
    virtual bool OnFileEvent(CEventFile* event);

    void load();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void teardown();
    int isReady();
    int isIdle();
    void beginOpen();
    void beginClose();
    void cursorUp();
    void cursorDown();
    void pageUp();
    void pageDown();
    u16 getSelectedId(); // name-guess
    void refreshRowTexts();
    void toggleSortMenu(); // name-guess
    int isSortMenuOpen();
    void closeSortMenu(int arg); // name-guess
    void applySort(); // name-guess
    int getKeyHelpId();
    void stepIn();
    void stepInfoIn();
    void stepInfoOut();
    void stepOut();
    void enableInAnim();
    void enableInfoAnim();
    void updateRowTexts();
    void moveCursor();
    void fillSortMenu(); // name-guess
    void updateSortText(); // name-guess
    void setReady(); // name-guess

    CLayoutRegion mMemRegion;            // 0x04: layout build region (0x10000)
    CFileHandle* mArcFile; // 0x14 the list's layout
    CFileHandle* mBdatFile; // 0x18 the common tables
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x1C
    nw4r::lyt::Layout* mpLayout;           // 0x20
    nw4r::lyt::AnimTransform* mAnimIn;    // 0x24
    nw4r::lyt::AnimTransform* mAnimInfoIn;    // 0x28
    CCur18 mCursor;                       // 0x2C
    CScrollBar mScrollBar;                // 0x44
    CSortMenu mSortMenu;                  // 0x84
    u8 mLoaded; // 0x174
    u8 mState; // 0x175 State
    u8 mReady; // 0x176 every file has arrived
    u8 mIdle; // 0x177 1 while no animation runs
    s8 mCursorRow; // 0x178 row of the page under the cursor (0-9)
    s16 mTopRow; // 0x17A first row shown
    u16 mTargetId; // 0x17C tutorial the cursor starts on. name-guess
    s8 mSortCategory; // 0x17E category shown (type_cat of MNU_ttrl), 0 all
    CTutorialIdTable mIdTable;            // 0x180: id table (0x106 bytes, padded to 0x288 total)

    // mState. name-guess
    enum State {
        TUTORIAL_LIST_STATE_IDLE = 0,
        TUTORIAL_LIST_STATE_IN = 1,
        TUTORIAL_LIST_STATE_INFO_IN = 2,
        TUTORIAL_LIST_STATE_OPEN = 3,
        TUTORIAL_LIST_STATE_INFO_OUT = 4,
        TUTORIAL_LIST_STATE_OUT = 5
    };
};

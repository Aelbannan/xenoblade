#pragma once

#include <types.h>
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CTagProcessorApi.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// First art and number of arts of a character in the table of arts. Struct name is a name-guess.
struct CArtsRange {
    u8 id;
    u8 count;
};

// The cursor plays a loop; a confirmed choice plays "on" once. The same two states
// exist for the second cursor of the slots and the table, the pick cursor.
enum ArtsCursorState {
    ARTS_CURSOR_LOOP = 0,
    ARTS_CURSOR_ON = 1,
    ARTS_CURSOR_PICK_LOOP = 2,
    ARTS_CURSOR_PICK_ON = 3
};

// One art in the table. Class name is a name-guess.
struct CArtsTableRow {
    u8 mArtsId; // row of "pc_arts"
    u8 mIdx; // column "idx": the art's index among the arts of its character
    u8 mLevel; // 1 to 10
    u8 _pad03;
    u16 mIcon; // column "icon"
    u16 mIconBase; // column "icon_base"
    u8 mUnlocked7; // levels above 4 are open (name-guess)
    u8 mUnlocked10; // levels above 7 are open (name-guess)
    u8 _pad0A[2];
    char* mName;
};

// The character whose arts are shown, chosen among the party members. Class name is a
// name-guess: retail keeps none for the helper classes of CArtsList.
class CArtsPcSelect {
public:
    CArtsPcSelect(nw4r::lyt::Layout* label, nw4r::lyt::ArcResourceAccessor* accessor);
    ~CArtsPcSelect();

    void load();
    void release();
    void update();
    void selectNext();
    void selectPrev();
    int getAp();
    void useAp(int amount);
    void stepCursorLoop();
    void stepCursorOn();
    void refreshDisplay();
    void buildPcList();
    u8 getPcId(u32 idx);

    nw4r::lyt::Layout* mpLayout; // 0x00 layout of the whole list
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x04 menu/jp/ArtsList.arc
    nw4r::lyt::Layout* mCursorLayout; // 0x08
    nw4r::lyt::AnimTransform* mCursorAnimLoop; // 0x0C "_roop"
    nw4r::lyt::AnimTransform* mCursorAnimOn; // 0x10 "_on"
    u8 mIndex; // index in mPcIds
    u8 mCursorVisible;
    u8 mIdle; // no switch of character is running
    u8 mIsNext; // the last switch went forward: which of the two arrows is shown (name-guess)
    u8 mState; // an ArtsCursorState
    u8 mPcIds[8]; // 0x19-0x20 the party members that have an arts menu
    u8 mPcCount;
    // 0x22-0x23: tail alignment padding - must stay unnamed so the struct
    // assign skips it (a named pad member would be copied memberwise)
};

// name-guess: character 1 has a second art palette; while this is clear, its arts are shown and set there.
extern u8 sArtsFirstPalette;

// The eight arts set for the character and its talent art in the middle. Class name is a name-guess.
class CArtsSlots {
public:
    CArtsSlots(nw4r::lyt::Layout* label, nw4r::lyt::ArcResourceAccessor* accessor);
    ~CArtsSlots();

    void load();
    void release();
    void update();
    void draw(nw4r::lyt::DrawInfo* info);
    void setCursorVisible(bool val);
    void cursorDown(int skipEmpty);
    void cursorUp(int skipEmpty);
    void syncSlots(u8 charId);
    void showPrimary();
    void setArts(s32 val);
    bool isFirstPalette() const { return sArtsFirstPalette != 0 || mPcId != 1; }
    u8 getSelectedArts();
    u8 getSelectedLevel();
    u32 isEmpty();
    void togglePick();
    void leaveTalentSlot();
    void stepCursorLoop();
    void stepCursorOn();
    void stepPickLoop();
    void stepPickOn();
    void refreshCursor();
    void refreshPickCursor();

    nw4r::lyt::Layout* mpLayout; // 0x00 layout of the whole list
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x04 menu/jp/ArtsList.arc
    nw4r::lyt::Layout* mCursorLayout; // 0x08
    nw4r::lyt::AnimTransform* mCursorAnimLoop; // 0x0C "_roop"
    nw4r::lyt::AnimTransform* mCursorAnimOn; // 0x10 "_on"
    nw4r::lyt::Layout* mPickLayout; // 0x14 second cursor, shown while an art is picked up (name-guess)
    nw4r::lyt::AnimTransform* mPickAnimLoop; // 0x18 "_roop"
    nw4r::lyt::AnimTransform* mPickAnimOn; // 0x1C "_on"
    s8 mSlot; // 0x20 0 to 8; 4 is the talent art in the middle
    s8 mPickSlot; // 0x21 slot the picked art comes from (name-guess)
    u8 mActive; // 0x22 the cursor is among the slots (name-guess)
    u8 mIdle; // 0x23 no "on" animation is running
    u8 mCursorState; // 0x24 an ArtsCursorState
    u8 mPickState; // 0x25 an ArtsCursorState
    u8 mPcId; // 0x26
    u8 mPicking; // 0x27 an art was picked up here (name-guess)
    u8 mDrawCursor; // 0x28 (name-guess)
};

// The arts the character has learned, five rows of them visible. Class name is a name-guess.
class CArtsTable {
public:
    CArtsTable(nw4r::lyt::Layout* label, nw4r::lyt::ArcResourceAccessor* accessor, CScrollBar* scrollBar);
    ~CArtsTable();

    void load();
    void release();
    void update();
    void draw(nw4r::lyt::DrawInfo* info);
    void scrollUp();
    void scrollDown();
    void pageUp();
    void pageDown();
    void fill(u8 charId);
    u8 getSelectedArts();
    u8 getLevel(int key);
    u16 getNeedAp(int key);
    void levelUp(int key);
    int isLevelCapped(int key);
    int isAtTop();
    int isAtBottom();
    void resetCursor();
    void clampCursor();
    void togglePick();
    void stepCursorLoop();
    void stepCursorOn();
    void stepPickLoop();
    void stepPickOn();
    void refreshCursor();
    void renderRows();
    u8 isFirstPalette() const { return (sArtsFirstPalette != 0 || mPcId != 1) ? 1 : 0; }
    u8 getPalette() const { return isFirstPalette() ? 0 : 1; }

    nw4r::lyt::Layout* mpLayout; // 0x00 layout of the whole list
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x04 menu/jp/ArtsList.arc
    nw4r::lyt::Layout* mCursorLayout; // 0x08
    nw4r::lyt::AnimTransform* mCursorAnimLoop; // 0x0C "_roop"
    nw4r::lyt::AnimTransform* mCursorAnimOn; // 0x10 "_on"
    nw4r::lyt::Layout* mPickLayout; // 0x14 second cursor, shown while an art is picked up (name-guess)
    nw4r::lyt::AnimTransform* mPickAnimLoop; // 0x18 "_roop"
    nw4r::lyt::AnimTransform* mPickAnimOn; // 0x1C "_on"
    s8 mRow; // 0x20 row of the cursor, 0 to 4
    s8 mTopRow; // 0x21 first visible row
    u8 mActive; // 0x22 the cursor is in the table (name-guess)
    u8 mIdle; // 0x23 no "on" animation is running
    u8 mCursorState; // 0x24 an ArtsCursorState
    u8 mPickState; // 0x25 an ArtsCursorState
    u8 mPcId; // 0x26
    // 0x27: alignment padding, kept unnamed so the struct assign skips it
    CScrollBar* mpScrollBar; // 0x28
    CArtsTableRow mRows[16]; // 0x2C-0x12B
    u8 mRowCount; // 0x12C
    u8 mPicking; // 0x12D an art was picked up here (name-guess)
    u8 mDrawCursor; // 0x12E (name-guess)
};

// List of arts in the arts menu (menu/jp/ArtsList.arc): character, slots, table and description.
class CArtsList : public IWorkEvent {
public:
    CArtsList();
    virtual ~CArtsList();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    int isIdle();
    u32 isLevelUpOpen();
    void setPcCursorVisible(u8 val);
    u32 isSlotsEmpty();
    int isPicking(); // name-guess
    void switchPalette(); // name-guess
    void stepIn();
    void clearSlot();
    void stepInfoOut();
    void teardown();
    int isBusy();
    void selectPrevPc();
    void selectNextPc();
    void confirm();
    void cancel();
    void beginClose();
    void cursorUp();
    void cursorDown();
    void cursorLeft();
    void cursorRight();
    void pick(); // name-guess
    int isWindowOpen();
    void startLoad();
    int isReady();
    void draw(nw4r::lyt::DrawInfo* info);
    void beginOpen();
    u32 getKeyHelpId();
    void refreshArtsInfo();
    void stepInfoIn();
    void stepLevelUp();
    void openNoArtsMessage(); // name-guess
    void update();
    int canSwitchPalette();
    int isSecondPalette();
    void stepOut();
    void setReady();

    CLayoutRegion mMemRegion; // 0x04
    CFileHandle* mArcFile; // 0x14 menu/jp/ArtsList.arc
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x18
    nw4r::lyt::Layout* mpLayout; // 0x1C
    nw4r::lyt::AnimTransform* mAnimIn; // 0x20 "_in"
    nw4r::lyt::AnimTransform* mAnimInfoIn; // 0x24 "_info_in"
    u8 mLoaded; // 0x28
    s32 mState; // 0x2C a State
    u8 mReady; // 0x30
    u8 mIdle; // 0x31 no opening or closing animation runs
    CScrollBar mScrollBar; // 0x34
    CArtsInfo mArtsInfo; // 0x74
    CSysWin mSysWin; // 0xE8
    CArtsPcSelect mPcSelect; // 0x124
    CArtsSlots mSlots; // 0x148
    CArtsTable mTable; // 0x174
    u8 field_0x2A4; // 0x2A4
    u8 field_0x2A5; // 0x2A5
    u8 mNoArtsMessage; // 0x2A6 the message about an empty second palette is open (name-guess)
    // Named after the animation that runs (name-guess).
    enum State {
        ARTS_LIST_STATE_CLOSED = 0,
        ARTS_LIST_STATE_IN = 1,
        ARTS_LIST_STATE_INFO_IN = 2,
        ARTS_LIST_STATE_OPEN = 3,
        ARTS_LIST_STATE_INFO_OUT = 4,
        ARTS_LIST_STATE_OUT = 5,
        ARTS_LIST_STATE_LEVEL_UP = 6
    };
};

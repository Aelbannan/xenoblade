#pragma once

/*
 * CKizunaTalkList.hpp
 * Kizuna (Friendship) Talk List manager.
 * Displays affinity talk messages between characters.
 *
 * Layout (size 0x1494):
 *   +0x00: IWorkEvent (vtable + virtual event handlers)
 *   +0x04: CLayoutRegion - memory region for entries
 *   +0x14: mFileHandle - talk-list layout archive handle
 *   +0x18: mBdatHandle - shared BDAT archive handle
 *   +0x1C: mAccessor - layout ArcResourceAccessor
 *   +0x20: mUnknown20
 *   +0x24: mUnknown24
 *   +0x28: mUnknown28
 *   +0x2C: mCursor - CCur18 cursor widget (0x18 bytes)
 *   +0x44: mScrollBar - CScrollBar widget (0x40 bytes)
 *   +0x84: mState84
 *   +0x85: mState85 (state machine progression)
 *   +0x86: mUnknown86
 *   +0x87: mNeedsRebuild - 1 = needs (re)build, 0 = current
 *   +0x88: mUnknown88
 *   +0x8A: mUnknown8A (short)
 *   +0x8C: mEntryArray - array of talk entries (0x1408 bytes)
 */

#include <types.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CScrollBar.hpp"

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/device/CFileHandle.hpp"
#include <revolution/TPL.h>

// Talk list entry (0x14 bytes each, 256 max).
// Retail emits the inline members weak after their first user
// TalkListEntryArray::Build, in this order: the field ctor (fillTalkEntry),
// Copy (copyTalkEntry: non-const source, so the loads are not hoisted above
// the stores - the source may alias) and the implicit operator=. The order
// only comes out this way with operator= compiler-generated; a second
// operator=(TalkListEntry&) overload instead of Copy makes MWCC reject the
// implicit TalkListEntryArray::operator=.
class TalkListEntry {
public:
    TalkListEntry() {
        mTitleText = 0;
        mCondText = 0;
        mIcon1 = 0;
        mIcon2 = 0;
        mAffinityValue = 0;
        mEntryType = -1;
        mSortOrder = 0;
    }
    TalkListEntry(const char* title, const char* cond, TPLPalette* icon1, TPLPalette* icon2, s8 type, s16 value, u8 order) {
        mTitleText = title;
        mCondText = cond;
        mIcon1 = icon1;
        mIcon2 = icon2;
        mAffinityValue = value;
        mEntryType = type;
        mSortOrder = order;
    }
    void Copy(TalkListEntry& src) {
        mTitleText = src.mTitleText;
        mCondText = src.mCondText;
        mIcon1 = src.mIcon1;
        mIcon2 = src.mIcon2;
        mAffinityValue = src.mAffinityValue;
        mEntryType = src.mEntryType;
        mSortOrder = src.mSortOrder;
    }
    ~TalkListEntry() {}

    const char* mTitleText; // 0x00 title string (txt_tit pane)
    const char* mCondText;  // 0x04 condition string (txt_exp pane, BDAT map name)
    TPLPalette* mIcon1;     // 0x08 icon palette 1 (chara_01)
    TPLPalette* mIcon2;     // 0x0C icon palette 2 (chara_02)
    s16 mAffinityValue;   // 0x10 affinity value (BDAT "friendly")
    s8 mEntryType;        // 0x12 entry type (0-3), initialised to -1
    u8 mSortOrder;        // 0x13 sort order (BDAT "list", bubble-sort key)
};

// Array container holding up to 256 entries; mParent is the layout's
// resource accessor used to resolve the entry icons.
class TalkListEntryArray {
public:
    TalkListEntry mEntries[256];                  // 0x000-0x13FF
    u8 mCount;                                    // 0x1400
    nw4r::lyt::ArcResourceAccessor* mParent;      // 0x1404

    TalkListEntryArray(nw4r::lyt::ArcResourceAccessor* parent);
    ~TalkListEntryArray();
    void Build();
    TalkListEntry* GetEntry(int idx);
    TPLPalette* FindIcon(u8 type);
};

// Kizuna (affinity) talk list widget; receives archive completion through IWorkEvent.
class CKizunaTalkList : public IWorkEvent {
public:
    /* 0x04 */ CLayoutRegion mMemRegion;
    /* 0x14 */ CFileHandle* mFileHandle;            // talk-list layout archive
    /* 0x18 */ CFileHandle* mBdatHandle;            // shared BDAT archive
    /* 0x1C */ nw4r::lyt::ArcResourceAccessor* mAccessor;
    /* 0x20 */ nw4r::lyt::Layout* mpLayout20;
    /* 0x24 */ nw4r::lyt::AnimTransform* mpAnim24;
    /* 0x28 */ nw4r::lyt::AnimTransform* mpAnim28;
    /* 0x2C */ CCur18 mCursor;
    /* 0x44 */ CScrollBar mScrollBar;
    /* 0x84 */ u8 mState84;
    /* 0x85 */ u8 mState85;         // state machine progression flag
    /* 0x86 */ bool mUnknown86;   // talk data built and visible
    /* 0x87 */ u8 mNeedsRebuild;    // 1 = pending rebuild, 0 = built
    u8 needsRebuild() const { return mNeedsRebuild; }
    /* 0x88 */ s8 mUnknown88;
    /* 0x8A */ s16 mUnknown8A;
    /* 0x8C */ TalkListEntryArray mEntryArray;

    CKizunaTalkList(int);
    virtual ~CKizunaTalkList();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void hideTalkList();
    void scrollTalkListUp();
    void scrollTalkListDown();
    void pageTalkListUp();
    void pageTalkListDown();
    void initTalkList();
    int needsTalkRebuild();
    void teardownTalkList();
    bool hasVisibleTalks();
    void showTalkList();
    void drawTalkList(nw4r::lyt::DrawInfo* pDrawInfo);
    void updateTalkList();
    void advanceTalkAnim24();
    void advanceTalkAnim28();
    void rewindTalkAnim28();
    void rewindTalkAnim24();
    void bindScrollOutAnims();
    void bindScrollInAnims();
    void renderTalkRows();
    void moveTalkCursor();
    void rebuildTalkList();

    enum State {
        KIZUNA_TALK_STATE_IDLE = 0,
        KIZUNA_TALK_STATE_OPEN_A = 1,
        KIZUNA_TALK_STATE_OPEN_B = 2,
        KIZUNA_TALK_STATE_SHOWN = 3,
        KIZUNA_TALK_STATE_CLOSE_A = 4,
        KIZUNA_TALK_STATE_CLOSE_B = 5
    };
};

#include "kyoshin/CItemBoxGrid_Color.hpp"

// File-scope data owned by kyoshin/CKizunaTalkList.cpp (retail .sbss).
extern BdatHeader* sKizunaTalkBdatData;   // CBdat::getFP("JNL_kizunalist")
extern CColorS10 sKizunaTalkRowColorNeutralA;
extern CColorS10 sKizunaTalkRowColorNeutralB;
extern CColorS10 sKizunaTalkRowColorSelectedA;
extern CColorS10 sKizunaTalkRowColorSelectedB;

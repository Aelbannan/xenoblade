#pragma once

// List of the heart-to-hearts, with title, map, faces and affinity.

#include <types.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CScrollBar.hpp"

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/device/CFileHandle.hpp"
#include <revolution/TPL.h>

// A row of the list. A second operator= instead of Copy stops the compiler from making the one of TalkListEntryArray.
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
    /* 0x20 */ nw4r::lyt::Layout* mpLayout;
    /* 0x24 */ nw4r::lyt::AnimTransform* mpAnimIn; // "mf31_kiztalk00_in"
    /* 0x28 */ nw4r::lyt::AnimTransform* mpAnimInfoIn; // "mf31_kiztalk00_info_in"
    /* 0x2C */ CCur18 mCursor;
    /* 0x44 */ CScrollBar mScrollBar;
    /* 0x84 */ u8 mIsBuilt;
    /* 0x85 */ u8 mState;           // KIZUNA_TALK_STATE_*
    /* 0x86 */ bool mHasTalks;    // the list has rows
    /* 0x87 */ u8 mNeedsRebuild;    // 1 = pending rebuild, 0 = built
    u8 needsRebuild() const { return mNeedsRebuild; }
    /* 0x88 */ s8 mCursorRow; // row on the screen, 0 to 6
    /* 0x8A */ s16 mScrollTop; // entry in the first row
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
    void advanceTalkAnimIn();
    void advanceTalkInfoIn();
    void rewindTalkInfoIn();
    void rewindTalkAnimIn();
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

extern BdatHeader* sKizunaTalkBdatData;   // CBdat::getFP("JNL_kizunalist")
extern CColorS10 sKizunaTalkRowColorNeutralA;
extern CColorS10 sKizunaTalkRowColorNeutralB;
extern CColorS10 sKizunaTalkRowColorSelectedA;
extern CColorS10 sKizunaTalkRowColorSelectedB;

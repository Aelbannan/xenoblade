#pragma once

// List of the heart-to-hearts, with title, map, faces and affinity.

#include <types.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CScrollBar.hpp"

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/device/CFileHandle.hpp"
#include <revolution/TPL.h>

// A row of the list.
class TalkListEntry {
public:
    // Values of mKind. name-guess
    enum Kind {
        KIND_NONE = -1,
        KIND_DONE = 0,
        KIND_OPEN = 1,
        KIND_LOW_AFFINITY = 2,
        KIND_LATER = 3 // the story is not far enough
    };

    TalkListEntry() {
        mTitleText = nullptr;
        mMapName = nullptr;
        mIcon1 = nullptr;
        mIcon2 = nullptr;
        mNeededAffinity = 0;
        mKind = KIND_NONE;
        mSortOrder = 0;
    }
    TalkListEntry(const char* title, const char* mapName, TPLPalette* icon1, TPLPalette* icon2, s8 kind, s16 neededAffinity, u8 order) {
        mTitleText = title;
        mMapName = mapName;
        mIcon1 = icon1;
        mIcon2 = icon2;
        mNeededAffinity = neededAffinity;
        mKind = kind;
        mSortOrder = order;
    }
    void Copy(TalkListEntry& src) {
        mTitleText = src.mTitleText;
        mMapName = src.mMapName;
        mIcon1 = src.mIcon1;
        mIcon2 = src.mIcon2;
        mNeededAffinity = src.mNeededAffinity;
        mKind = src.mKind;
        mSortOrder = src.mSortOrder;
    }
    ~TalkListEntry() {}

    const char* mTitleText; // 0x00 the same text for every talk that is not done
    const char* mMapName; // 0x04
    TPLPalette* mIcon1; // 0x08 faces of the two characters
    TPLPalette* mIcon2; // 0x0C
    s16 mNeededAffinity; // 0x10 -1 while the story is not far enough
    s8 mKind; // 0x12 a Kind
    u8 mSortOrder; // 0x13 list of JNL_kizunalist
};

// The rows of the list, up to 256.
class TalkListEntryArray {
public:
    TalkListEntry mEntries[256];                  // 0x000-0x13FF
    u8 mCount;                                    // 0x1400
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;      // 0x1404

    TalkListEntryArray(nw4r::lyt::ArcResourceAccessor* resAcc);
    ~TalkListEntryArray();
    void Build();
    TalkListEntry* GetEntry(int idx);
    TPLPalette* FindIcon(u8 charId);
};

// The list of the heart-to-hearts.
class CKizunaTalkList : public IWorkEvent {
public:
    /* 0x04 */ CLayoutRegion mMemRegion;
    /* 0x14 */ CFileHandle* mArcFile;            // the layout of the list
    /* 0x18 */ CFileHandle* mBdatFile;            // the common tables
    /* 0x1C */ nw4r::lyt::ArcResourceAccessor* mArcResAcc;
    /* 0x20 */ nw4r::lyt::Layout* mpLayout;
    /* 0x24 */ nw4r::lyt::AnimTransform* mAnimIn; // "mf31_kiztalk00_in"
    /* 0x28 */ nw4r::lyt::AnimTransform* mAnimInfoIn; // "mf31_kiztalk00_info_in"
    /* 0x2C */ CCur18 mCursor;
    /* 0x44 */ CScrollBar mScrollBar;
    /* 0x84 */ u8 mLoaded;            // the layout and the rows exist
    /* 0x85 */ u8 mState;           // KIZUNA_TALK_STATE_*
    /* 0x86 */ bool mReady;          // both files have arrived
    /* 0x87 */ bool mIdle;           // true while no animation runs
    /* 0x88 */ s8 mCursorRow; // row on the screen, 0 to 6
    /* 0x8A */ s16 mTopRow; // entry in the first row
    /* 0x8C */ TalkListEntryArray mEntryArray;

    CKizunaTalkList(int);
    virtual ~CKizunaTalkList();
    virtual bool OnFileEvent(CEventFile* pEventFile);
    void beginClose();
    void cursorUp();
    void cursorDown();
    void pageUp();
    void pageDown();
    void load();
    bool isIdle();
    void teardown();
    bool isReady();
    void beginOpen();
    void draw(nw4r::lyt::DrawInfo* pDrawInfo);
    void update();
    void stepIn();
    void stepInfoIn();
    void stepInfoOut();
    void stepOut();
    void enableInAnim();
    void enableInfoAnim();
    void updateRowTexts();
    void moveCursor();
    void setReady();

    enum State {
        KIZUNA_TALK_STATE_IDLE = 0,
        KIZUNA_TALK_STATE_IN = 1,
        KIZUNA_TALK_STATE_INFO_IN = 2,
        KIZUNA_TALK_STATE_OPEN = 3,
        KIZUNA_TALK_STATE_INFO_OUT = 4,
        KIZUNA_TALK_STATE_OUT = 5
    };
};

#include "kyoshin/CItemBoxGrid_Color.hpp"

extern BdatHeader* sKizunaTalkBdatData;   // CBdat::getFP("JNL_kizunalist")
extern CColorS10 sKizunaTalkClosedBlack;
extern CColorS10 sKizunaTalkClosedWhite;
extern CColorS10 sKizunaTalkOpenBlack;
extern CColorS10 sKizunaTalkOpenWhite;

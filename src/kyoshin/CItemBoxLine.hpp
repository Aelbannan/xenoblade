#pragma once

#include <types.h>
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/CNumSelect.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/device/CFileHandle.hpp"
#include <monolib/util.hpp>
#include <nw4r/lyt.h>

#include <nw4r/math/math_types.h>

struct CTagProcessor;

class CEventFile;
class CItemBoxPage;

// One item of the list.
struct CIBLTabEntry {
    u16 itemId;   // +0x0
    u32 price;    // +0x4
    bool locked;  // +0x8 locked (price above the party money)
    bool isReady; // +0x9 ready (an unready entry is greyed out)

    CIBLTabEntry(u16 item = 0, u32 value = 0, bool lock = false, bool ready = false);
    void Set(const CIBLTabEntry& other);
};

// The list of one tab.
struct CIBLTab {
    CIBLTab();
    ~CIBLTab();

    void buildTabEntries(u8 kind, u16 row, u8 pc);
    bool getTabEntryLock(unsigned int index) const;
    u32 getTabEntryValue(unsigned int index) const;
    u8 probePageSlot(u32 index);
    u16 getTabEntryItem(unsigned int index) const;
    bool getTabEntryReady(unsigned int index) const;
    char* formatTabEntryName(unsigned int index);
    char* formatDisplayName(u16 index);
    u32 calcCountKey(u16 item); // item price in shop units (x10)
    void allocEntryStock(u32 index, u32 count);
    int probeNameSlot(u32 index);

    CIBLTabEntry entries[12]; // +0x00..0x8F
    u16 count;                // +0x90
    u8 mCategory;                                       // +0x92 a TabKind
    u8 mIsExchange;                                     // +0x93 entries come from the exchange columns, not from "shoplist"
    ml::FixStr<32> mEntryName;                          // +0x94 result of formatTabEntryName
    ml::FixStr<128> mEntryComment;                      // +0xB8 result of formatDisplayName

    enum TabKind {
        ITEM_TAB_KIND_NONE = 0,
        ITEM_TAB_KIND_WEAPON = 2,
        ITEM_TAB_KIND_CRYSTAL = 3,
        ITEM_TAB_KIND_HEAD = 4,
        ITEM_TAB_KIND_BODY = 5,
        ITEM_TAB_KIND_ARM = 6,
        ITEM_TAB_KIND_WAIST = 7,
        ITEM_TAB_KIND_LEGG = 8,
        ITEM_TAB_KIND_ARTS = 13
    };
};

// The cursor on the tabs.
class CIBLTabCur : public CBaseCur {
public:
    CIBLTabCur(nw4r::lyt::ArcResourceAccessor* arcResAcc = nullptr);
    ~CIBLTabCur();
    virtual void initLayout();
};

// The item list of a shop, also used for exchanges.
class CItemBoxLine : public IWorkEvent {
public:
    CItemBoxLine(u16 pageId, u8 mode);
    virtual ~CItemBoxLine();
    virtual bool OnFileEvent(CEventFile* evt);

    int IsReady();
    void LeaveState3();
    void RefreshTabSelect();
    int IsIdle();
    void ResetTabBytes();
    void LoadFiles();
    void UpdateStates();
    void DrawLayout(nw4r::lyt::DrawInfo* drawInfo);
    void UnloadFiles();
    int IsBusy();
    void OpenLine();
    void TabNext();
    void TabPrev();
    void CursorPageBack();
    void CursorPageDown();
    void CursorPageUp();
    void CursorPageDownRow();
    void ConfirmOverlayOrHint();
    void ResolveEntry();
    void RefreshTabPanes();
    int IsItemChosen(); // name-guess
    void ShowPartyCursor(bool show);
    void Info2SelectPrev();
    void Info2SelectNext();
    void ShowDetailWin();
    u8 ResolveFocusId();
    void StepOpening();
    void StepOpeningInfo();
    void StepClosingInfo();
    void StepClosing();
    void PushSyswinCursor();
    void CommitOverlayState();
    void CompactTabList();
    void DrawTabRowText(u32 itemId, u32 row);
    void DrawTabRowIcon(u32 itemId, u32 row);
    void FormatName(u16 itemId, s8 count, u32 row);
    void SetPaneVisible(u32 index, bool visible);
    void RebuildTabList();
    void BindSlotTexture(u8 kind, u32 index);
    void RefreshLineState();
    void RefreshPageList();
    void RefreshTabLabels(unsigned int dir);
    void RefreshLineRows();
    void ResetPageTables();
    void ShowSlotCounts(u16 itemData);
    void ShowSlotCounters(u16 itemData);
    void SetInfo2Item(u16 itemData);
    void ShowPageTabs(u16 itemData);
    void FormatGemName(u16 itemData);
    void FormatKindDName(u16 itemData);
    void BuildPageData(u16 itemData);
    void PushTabByte(unsigned char val);
    u16 TouchTabEntryItem();
    int ProbeAvailability(u16 key);

    CLayoutRegion mMemRegion;                           // +0x04 layout objects
    CLayoutRegion mIconMemRegion;                       // +0x14 objects of the icon archive
    CFileHandle* mArcFile;                              // +0x24 menu/jp/ItemBoxLine.arc
    CFileHandle* mIconFile;                             // +0x28 menu/jp/tpl/ItemIcon.arc
    CFileHandle* mItemBdatFile;                         // +0x2C common/jp/bdat_menu_item.bin
    CFileHandle* mMesBdatFile;                          // +0x30 common/jp/bdat_menu_mes.bin
    u8* mMesBdat;                                       // +0x34 contents of mMesBdatFile, owned
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;         // +0x38
    nw4r::lyt::ArcResourceAccessor* mIconArcResAcc;     // +0x3C
    nw4r::lyt::Layout* mpLayout;                        // +0x40
    nw4r::lyt::AnimTransform* mAnimIn;                  // +0x44 "_in"
    nw4r::lyt::AnimTransform* mAnimInfoIn;              // +0x48 "_info_in"
    u8 mOpen;                                           // +0x4C
    int mState;                                         // +0x50 a State
    CTagProcessor* mTagProcessor;                       // +0x54
    u8 mReady;                                          // +0x58
    u8 mIdle;                                           // +0x59 no opening or closing animation runs
    u8 mTabCategories[9];                               // 0x5A..0x62 TabKind of each tab
    u8 mTabCount;                                       // +0x63
    u8 mTabFilled[9];                                   // 0x64..0x6C whether the tab has entries
    s8 mTabIndex;                                       // +0x6D
    CCur18 mSelectCur;                                  // +0x70 in the count and yes/no windows
    CCur18 mRowCur;                                     // +0x88 on the list
    CIBLTabCur mTabCur;                                 // +0xA0 on the tabs
    CSubCur mPartyCur;                                  // +0xB8 on the party member the item is compared with
    CItemBoxInfo2 mInfo2;               // +0xD0
    CNumSelect mNumSel;                 // +0x2DC
    CScrollBar mScrollBar;              // +0x310
    CSysWin mSysWin;                    // +0x350
    s16 mCursorRow;                                     // +0x38C visible row
    s16 mTopRow;                                        // +0x38E first visible entry
    u8 mMode;                                           // +0x390 a Mode
    s16 mBuyCount;                                      // +0x392
    u16 mPageId;                                        // +0x394 row of "shoplist", or of FLD_NpcList for an exchange
    GXColorS10 mTabColor;                               // +0x396..0x39D
    u8 mItemChosen;                                     // +0x39E name-guess
    s8 mPartyIndex;                                     // +0x39F member mPartyCur is on
    u8 mInSlotSelect;                                   // +0x3A0 the cursor is on the crystal slots of mInfo2
    s8 mSlotRow;                                        // +0x3A1
    s8 mSlotCol;                                        // +0x3A2
    s8 mSysWinChoice;                                   // +0x3A3 0 yes, 1 no
    CIBLTab mTab;                                       // +0x3A4 entries of the tab shown
    CItemBoxPage mPage;         // +0x4E0 slots of the item

    // What the list is opened for. The names are name-guess.
    enum Mode {
        ITEM_LINE_SHOP = 1,
        ITEM_LINE_EXCHANGE = 2
    };

    // The states of mState; the info panel opens after the list and closes before it. The names are name-guess.
    enum State {
        ITEM_LINE_STATE_CLOSED = 0,
        ITEM_LINE_STATE_OPENING = 1,
        ITEM_LINE_STATE_OPENING_INFO = 2,
        ITEM_LINE_STATE_OPEN = 3,
        ITEM_LINE_STATE_CLOSING_INFO = 4,
        ITEM_LINE_STATE_CLOSING = 5,
        ITEM_LINE_STATE_NUM_SELECT_OPENING = 6,
        ITEM_LINE_STATE_NUM_SELECT = 7,
        ITEM_LINE_STATE_NUM_SELECT_CLOSING = 8,
        ITEM_LINE_STATE_CONFIRM_OPENING = 9,
        ITEM_LINE_STATE_CONFIRM = 10,
        ITEM_LINE_STATE_CONFIRM_CLOSING = 11
    };
};

void sinit_801F32EC();

// Text tables and the colours of the tab and page texts.
extern BdatHeader* gItemBoxLineMnuItemMesATable;
extern BdatHeader* gItemBoxLineMnuItemMesBTable;
extern BdatHeader* gItemBoxLineMnuSkillTable;
extern CColorS10 itemBoxLine_tabLabelNeutralTop;
extern CColorS10 itemBoxLine_tabLabelNeutralBottom;
extern CColorS10 itemBoxLine_tabLabelSelectedTop;
extern CColorS10 itemBoxLine_tabLabelSelectedBottom;
extern CColorS10 itemBoxLine_tabValueNeutralTop;
extern CColorS10 itemBoxLine_tabValueNeutralBottom;
extern CColorS10 itemBoxLine_tabValueSelectedTop;
extern CColorS10 itemBoxLine_tabValueSelectedBottom;
extern CColorS10 itemBoxLine_pageLabelNeutralTop;
extern CColorS10 itemBoxLine_pageLabelNeutralBottom;
extern CColorS10 itemBoxLine_pageLabelSelectedTop;
extern CColorS10 itemBoxLine_pageLabelSelectedBottom;
extern CColorS10 itemBoxLine_pageValueSelectedTop;
extern CColorS10 itemBoxLine_pageValueSelectedBottom;

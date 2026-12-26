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
    bool tooExpensive; // +0x8 it costs more than the party has
    bool isUsable; // +0x9 the chosen party member can use it; the others are greyed out

    CIBLTabEntry(u16 item = 0, u32 value = 0, bool lock = false, bool ready = false);
    void Set(const CIBLTabEntry& other);
};

// The list of one tab.
struct CIBLTab {
    CIBLTab();
    ~CIBLTab();

    void buildEntries(u8 kind, u16 row, u8 pc);
    bool isTooExpensive(unsigned int index) const;
    u32 getEntryPrice(unsigned int index) const;
    u8 getMaxCount(u32 index);
    u16 getEntryItem(unsigned int index) const;
    bool isEntryUsable(unsigned int index) const;
    char* formatEntryName(unsigned int index);
    char* formatEntryComment(u16 index);
    u32 calcPrice(u16 item);
    void buyEntry(u32 index, u32 count);
    int getEntryMark(u32 index);

    CIBLTabEntry entries[12]; // +0x00..0x8F
    u16 count;                // +0x90
    u8 mCategory;                                       // +0x92 an ItemKind
    u8 mIsExchange;                                     // +0x93 entries come from the exchange columns, not from "shoplist"
    ml::FixStr<32> mEntryName;                          // +0x94 result of formatEntryName
    ml::FixStr<128> mEntryComment;                      // +0xB8 result of formatEntryComment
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

    bool IsReady();
    void Close();
    void CursorToTabs();
    bool IsIdle();
    void ClearTabs();
    void LoadFiles();
    void UpdateStates();
    void DrawLayout(nw4r::lyt::DrawInfo* drawInfo);
    void UnloadFiles();
    bool IsBusy();
    void Open();
    void NextTab();
    void PrevTab();
    void CursorUp();
    void CursorDown();
    void CursorLeft();
    void CursorRight();
    void Cancel();
    void Confirm();
    void RefreshRows();
    bool IsItemChosen(); // name-guess
    void ShowPartyCursor(bool show);
    void PrevMember();
    void NextMember();
    void ShowSlotHelp();
    u8 GetHelpRow();
    void StepOpening();
    void StepOpeningInfo();
    void StepClosingInfo();
    void StepClosing();
    void ShowConfirmCur();
    void FinishConfirm();
    void OnFileLoaded();
    void SetRowBase(u32 itemId, u32 row);
    void SetRowIcon(u32 itemId, u32 row);
    void SetRowText(u16 itemId, s8 mark, u32 row);
    void SetRowUsable(u32 row, bool isUsable);
    void RefreshTabs();
    void SetTabPicture(u8 kind, u32 index);
    void RebuildRows();
    void RefreshDetails();
    void LightTab(unsigned int isBack);
    void RefreshCursor();
    void ClearItemInfo();
    void ShowWeapon(u16 itemData);
    void ShowArmour(u16 itemData);
    void ShowItemInfo(u16 itemData);
    void ShowCollectable(u16 itemData);
    void ShowGem(u16 itemData);
    void ShowArtsBook(u16 itemData);
    void ShowGemSlots(u16 itemData);
    void AddTab(unsigned char val);
    u16 GetSelectedItem();
    int IsBookUsed(u16 itemId);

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
    bool mReady;                                        // +0x58
    bool mIdle;                                         // +0x59 no opening or closing animation runs
    u8 mTabCategories[9];                               // 0x5A..0x62 ItemKind of each tab
    u8 mTabCount;                                       // +0x63
    u8 mTabFilled[9];                                   // 0x64..0x6C whether the tab has entries
    s8 mTabIndex;                                       // +0x6D
    CCur18 mSelectCur;                                  // +0x70 on the rows and in the yes/no window
    CCur18 mSlotCur;                                    // +0x88 on the gem slots of mInfo2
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
    bool mItemChosen;                                   // +0x39E name-guess
    s8 mPartyIndex;                                     // +0x39F member mPartyCur is on
    bool mInSlotSelect;                                 // +0x3A0 the cursor is on the gem slots of mInfo2
    s8 mSlotCol;                                        // +0x3A1
    s8 mSlotRow;                                        // +0x3A2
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

// Text tables and the colours of the texts.
extern BdatHeader* gItemBoxLineMnuItemMesATable;
extern BdatHeader* gItemBoxLineMnuItemMesBTable;
extern BdatHeader* gItemBoxLineMnuSkillTable;
extern CColorS10 itemBoxLine_labelNeutralBlack;
extern CColorS10 itemBoxLine_labelNeutralWhite;
extern CColorS10 itemBoxLine_labelMutedBlack;
extern CColorS10 itemBoxLine_labelMutedWhite;
extern CColorS10 itemBoxLine_valueNeutralBlack;
extern CColorS10 itemBoxLine_valueNeutralWhite;
extern CColorS10 itemBoxLine_valueMutedBlack;
extern CColorS10 itemBoxLine_valueMutedWhite;
extern CColorS10 itemBoxLine_rowTextBlack;
extern CColorS10 itemBoxLine_rowTextWhite;
extern CColorS10 itemBoxLine_gemSlotMarkBlack;
extern CColorS10 itemBoxLine_gemSlotMarkWhite;
extern CColorS10 itemBoxLine_fixedGemMarkBlack;
extern CColorS10 itemBoxLine_fixedGemMarkWhite;

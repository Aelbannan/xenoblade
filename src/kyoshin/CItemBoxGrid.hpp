#pragma once
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"
#include "kyoshin/CUIWindowManager.hpp"

struct CTagProcessor;

#include <types.h>
#include "kyoshin/MenuUtil.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSortMenu.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CNumSelect.hpp"
#include "kyoshin/CItemBoxGridSubMenu.hpp"
#include "kyoshin/CExchangeWin.hpp"
#include "kyoshin/CPresentWinClass.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
class CFileHandle;
class CEventFile;
namespace nw4r { namespace lyt {
class AnimTransform; class Layout; class ArcResourceAccessor; class DrawInfo;
} }

// Lists of item numbers for the marks on the cells; Rebuild() fills them again.
class CQuestItem {
public:
    CQuestItem() { mCount = 0; }
    virtual ~CQuestItem();     // +0x08
    virtual void Rebuild();    // +0x0C items that open quests need

    bool HasItem(u16 id);
    void AddItem(u16 id);

    u16 mIds[0x400]; // +0x004
    u16 mCount;      // +0x804
};

class CVisionItem : public CQuestItem {
public:
    CVisionItem();
    virtual ~CVisionItem();  // +0x08
    virtual void Rebuild();  // +0x0C items that the open visions need
};

class CArtsBookItem : public CQuestItem {
public:
    CArtsBookItem();
    virtual ~CArtsBookItem();  // +0x08
    virtual void Rebuild();    // +0x0C rows of the arts books that teach nothing more
};

// The kinds of weapons and armour, copied as a whole.
struct GridFilter24 {
    u32 w[6];
};

// A cell of the grid.
struct CItemBoxGridEntry {
    s16 id;        // +0x00 index in the list of its kind, -1 for an empty cell
    u8 mEquipped;                                       // +0x02 0 no, 1 worn by a party member, 2 a gem set in equipment
    u8 mKeep;                                           // +0x03 column "item_keep", or worn by a character with an id above 8
    u8 mQuest;                                          // +0x04 a quest still needs it (mQuestItems)
    u8 mVision;                                         // +0x05 a vision needs it (mVisionItems)
    u8 mBookUsed;                                       // +0x06 an arts book that teaches nothing more (mUsedBooks)
    u8 mIsHeld;                                      // +0x07 one of the last CItemBlock::countHeld slots of its kind
    bool mMarked;  // +0x08 cell marked (toggled by ToggleCellMark)

    CItemBoxGridEntry(s16 a = -1, u8 f0 = 0, u8 f1 = 0, u8 f2 = 0, u8 f3 = 0, u8 f4 = 0, u8 f5 = 0, bool marked = false) {
        id = a;
        mEquipped = f0;
        mKeep = f1;
        mQuest = f2;
        mVision = f3;
        mBookUsed = f4;
        mIsHeld = f5;
        mMarked = marked;
    }
    CItemBoxGridEntry(const CItemBoxGridEntry& other) {
        id = other.id;
        mEquipped = other.mEquipped;
        mKeep = other.mKeep;
        mQuest = other.mQuest;
        mVision = other.mVision;
        mBookUsed = other.mBookUsed;
        mIsHeld = other.mIsHeld;
        mMarked = other.mMarked;
    }

    // Goes through three copies, as the original does in every sort.
    static void Swap(CItemBoxGridEntry& a, CItemBoxGridEntry& b) {
        CItemBoxGridEntry saved(a);
        a = CItemBoxGridEntry(b);
        b = CItemBoxGridEntry(saved);
    }
};

// The cells of all pages with their category, and the lists for the marks.
class CItemBoxGridFull {
public:
    CItemBoxGridFull();
    ~CItemBoxGridFull();

    static CItemBoxGridFull* spInstance;

    void PopulateGridEntries(u8 cat, int pcId, u16 wantedItemNo, int npcId);
    u8 CalcPageCount();
    void NextPage();
    void PrevPage();
    s16 GetCellItemId(u16 idx);
    u32 GetCellSellPrice(u16 idx);
    u32 GetExchangeValue(u16 id, CItemData* item, int npcId);
    u16 GetCellItemNo(u16 idx);
    CItemData* GetCellItemPtr(u16 idx);
    s8 GetCellMark(u16 idx);
    u8 GetCellEquipped(u16 idx);
    int GetCellQuest(u16 idx);
    int GetCellVision(u16 idx);
    int GetCellKeep(u16 idx);  // int, since the callers test the whole word
    int GetCellIsHeld(u16 idx);
    bool IsCellMarked(u16 idx);
    void ToggleCellMark(u16 idx);
    u8 CountMarkedCells();
    u8 GetCategoryCap();
    u8 GetPageRows();
    void ClearUnmarkedItems();
    char* FormatCellName(u32 idx);
    char* FormatCellComment(u16 idx);
    void Sort();
    void RemoveMarkedCells();
    u32 GetItemPrice(CItemData* item);
    s32 GetShopItemValue(u16 id, CItemData* item);
    void SortByKind(u32 kind);
    void GroupBySkillCategory(u32 target);
    void GroupBySkillAttach(u32 target);
    void SortByMaxDamage();
    void SortByWeaponUser();
    void SortByAttLev();
    void SortByGrdRate();
    void GroupByArmType(u32 target);
    void SortByPcType();
    void GroupByMemoryType(u32 target);
    float GetMaxDamage(CItemData* item);
    bool HasFixedGem(CItemData* item);
    u8 FindWeaponUser(CItemData* item);
    void SortByAge();
    void SortByPriceDesc();
    void SortByCollectType();
    void SortByNumber();
    void SortByNeeded();
    void SortLearnableFirst();
    void SortLearnableLast();
    void SortByRankDesc();
    void SortBySlotNumDesc();
    void SortFixedGemFirst();
    void SortFixedGemLast();
    void SortByArmPhy();
    void SortByArmEth();
    void SortByEvaRate();
    void SortBySkillValueDesc();

    CItemBoxGridEntry entries[0x400]; // +0x0000
    u16 mCount;                                         // +0x2800 entries in use
    u8 mCategory;                                       // +0x2802 a Category
    u8 mPageCount;                                      // +0x2803 pages of 30 entries ("txt_pg")
    s8 mPageIndex;                                      // +0x2804 page shown ("txt_pg00", counted from 1 there)
    char mCellName[0x20];                               // +0x2805 result of FormatCellName
    char mCellComment[0x80];                            // +0x2825 result of FormatCellComment ("txt_comment")
    u8 mPageRows[0x400];                                // +0x28A5 rows with entries, by page
    CQuestItem mQuestItems;           // +0x2CA8
    CVisionItem mVisionItems;         // +0x34B0
    CArtsBookItem mUsedBooks;         // +0x3CB8
};

// Screen with the items of the party; also used to sell, to exchange and to give presents.
class CItemBoxGrid : public IWorkEvent {
public:
    CItemBoxGrid(u8 mode, u16 npcId, CScn* menuScene, u8 loadsBdat);
    virtual ~CItemBoxGrid();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    bool IsIdle();
    bool IsConfirmed(); // name-guess
    int GetsPresent();
    void AddTab(unsigned char kind);
    // name-guess: lists the items of every category.
    void AddAllTabs() {
        AddTab(ITEM_KIND_WEAPON);
        AddTab(ITEM_KIND_HEAD);
        AddTab(ITEM_KIND_BODY);
        AddTab(ITEM_KIND_ARM);
        AddTab(ITEM_KIND_WAIST);
        AddTab(ITEM_KIND_LEGG);
        AddTab(ITEM_KIND_MATERIAL);
        AddTab(ITEM_KIND_ARTS);
        AddTab(ITEM_KIND_VALUABLE);
        AddTab(ITEM_KIND_GEM);
        AddTab(ITEM_KIND_CRYSTAL);
        AddTab(ITEM_KIND_COLLECT);
    }
    void LoadItemBoxFiles();
    void UpdateItemBox();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void UnloadItemBox();
    bool IsItemBoxReady();
    bool IsCovered();
    bool HasNothingToExchange(); // name-guess
    bool IsWindowOpen();
    void Open();
    void Close();
    void ClearTabs();
    void NextTab();
    void PrevTab();
    void GridMoveCursorUp();
    void GridMoveCursorDown();
    void GridMoveCursorLeft();
    void GridMoveCursorRight();
    void NextGridPage();
    void PrevGridPage();
    void ToggleSortMenu();
    void HandleCancelBtn(int isSilent);
    void HandleConfirmBtn(); // name-guess
    void SetExchangeItem(u16 itemNo); // name-guess
    bool IsExchanged(); // name-guess
    void ShowSlotHelp();
    void CursorToTabs();
    u8 GetHelpRow();
    void AdvanceOpenAnim();
    void FinishOpenAnim();
    void animateGameClear();
    void AdvanceCloseAnim();
    void FinishCloseAnim();
    void FinishNumSelect();
    void ShowSubMenuCur();
    void FinishSubMenu();
    void ShowExchangeCur();
    void FinishExchange();
    void ShowPresentCur();
    void FinishPresent();
    void ShowConfirmCur();
    void FinishConfirm();
    void FinishMessage();
    void OnFileLoaded();
    void SetCellText(s8 mark, CItemData* item, u16 idx);
    void SetCellMark(u8 equipped, int isQuest, int isVision, u32 idx);
    void SetTabPicture(int kind, int idx);
    void SetCellSelected(bool isSelected, u32 idx);
    void RefreshCategoryTabs();
    void RebuildGrid();
    void RefreshPage();
    void RefreshSelectedCellText();
    void LightTab(int isBack);
    void UpdateCursors();
    void RefreshSortMenu();
    void TakeOffItem(int kind, int id);
    void SetItemCount(CItemData* item, int count);
    char* GetTabName();
    bool IsBookUseful(u16 itemNo);
    void SetCellBase(u32 itemNo, CItemData* item, u16 idx, u32 isHeld);
    void SetCellIcon(u32 itemNo, CItemData* item, u16 idx);

    CScn* mMenuScene;                     // +0x04
    CLayoutRegion mMemRegion;                           // +0x08 layout objects
    CLayoutRegion mIconMemRegion;                       // +0x18 objects of the icon archive
    CFileHandle* mArcFile;                              // +0x28 menu/jp/ItemBoxGrid.arc
    CFileHandle* mIconFile;                             // +0x2C menu/jp/tpl/ItemIcon.arc
    CFileHandle* mItemBdatFile;                         // +0x30 common/jp/bdat_menu_item.bin
    CFileHandle* mMesBdatFile;                          // +0x34 common/jp/bdat_menu_mes.bin
    u8* mMesBdat;                                       // +0x38 contents of mMesBdatFile, owned
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x3C
    nw4r::lyt::ArcResourceAccessor* mIconArcResAcc; // +0x40
    nw4r::lyt::Layout* mpLayout;          // +0x44
    nw4r::lyt::AnimTransform* mAnimIn;                  // +0x48 "_in"
    nw4r::lyt::AnimTransform* mAnimInfoIn;              // +0x4C "_in_info"
    nw4r::lyt::AnimTransform* mAnimSelect;              // +0x50 "_slct"
    u8 mLoaded;                                         // +0x54
    s32 mState;                                         // +0x58 a State
    CTagProcessor* mTagProcessor;                       // +0x5C
    bool mReady;                                        // +0x60
    bool mIdle;                                         // +0x61 no opening or closing animation runs
    u8 mTabCategories[0xC];                             // +0x62 ItemKind of each tab
    u8 mTabCount;                                       // +0x6E
    s8 mTabIndex;                                       // +0x6F
    CCur07 mCur07;                        // +0x70
    CCur09 mCur09;                        // +0x88
    CCur18 mCur18;                        // +0xA0
    CCur16 mCur16;                        // +0xB8
    CCur11 mCur11;                        // +0xD0
    CSortMenu mSortMenu;                  // +0xE8
    CItemBoxInfo mInfo;                   // +0x1D8
    CNumSelect mNumSelect;                // +0x3E4
    CItemBoxGridSubMenu mSubMenu;         // +0x418
    CExchangeWin mExchangeWin;            // +0x440
    CPresentWin mPresentWin;              // +0x468
    CSysWin mConfirmWin;                                // +0x4AC yes/no question
    CSysWin mMessageWin;                                // +0x4E8 message without a choice
    s8 mCursorCol;                                      // +0x524
    s8 mCursorRow;                                      // +0x525 -1 the tabs, -2 the button below the grid
    u8 field_526;                         // +0x526
    u8 mMode;                                           // +0x527 a Mode
    u8 mPopupOpen;                                      // +0x528 a window lies over the grid: the sell count, the small menu, the exchange or the present
    s8 mSelectCount;                                    // +0x529 how many to sell; in the exchange question 0 yes, 1 no
    u16 mNpcId;                                         // +0x52A row of FLD_NpcList that takes the exchange or the present
    bool mExchanged;                                    // +0x52C name-guess
    u8 mGetsPresent;                                    // +0x52D the exchange reached the value for the present
    u16 mExchangeItemId;                                // +0x52E item wanted in the exchange
    u8 field_530;                         // +0x530
    nw4r::math::VEC3 mPageHoleBasePos;    // +0x534 'pic_pghole10' initial translate
    s8 mSysWinChoice;                                   // +0x540 cursor of mConfirmWin: 0 yes, 1 no
    u8 mGemsReturned;                                   // +0x541 name-guess: gems came out of an item that was sold or thrown away, tell the player
    bool mNothingToExchange;                            // +0x542 name-guess: no tab has an entry
    u8 mLoadsBdat;                                      // +0x543 name-guess: load the two menu tables here (no caller has them yet)
    u8 mInSlotSelect;                                   // +0x544 the cursor is on the gem slots of mInfo
    s8 mSlotCol;                                        // +0x545
    s8 mSlotRow;                                        // +0x546
    u8 mSortCursor;                                     // +0x547
    u8 mSortTop;                                        // +0x548
    bool mConfirmed;                                    // +0x549 name-guess: ITEM_GRID_GAME_CLEAR: the choice was confirmed
    CItemBoxGridFull mGrid;               // +0x54C

    // What the grid is opened for. The names are name-guess.
    enum Mode {
        ITEM_GRID_SINGLE = 0,
        ITEM_GRID_SELL = 1,
        ITEM_GRID_EXCHANGE = 2,
        ITEM_GRID_MULTI = 3,
        ITEM_GRID_GAME_CLEAR = 4
    };

    // The states of mState; the info panel opens after the grid and closes before it. The names are name-guess.
    enum State {
        ITEM_GRID_STATE_CLOSED = 0,
        ITEM_GRID_STATE_OPENING = 1,
        ITEM_GRID_STATE_OPENING_INFO = 2,
        ITEM_GRID_STATE_OPEN = 3,
        ITEM_GRID_STATE_CLOSING_INFO = 4,
        ITEM_GRID_STATE_CLOSING = 5,
        ITEM_GRID_STATE_SUBMENU_OPENING = 6,
        ITEM_GRID_STATE_SUBMENU = 7,
        ITEM_GRID_STATE_SUBMENU_CLOSING = 8,
        ITEM_GRID_STATE_NUM_SELECT_OPENING = 9,
        ITEM_GRID_STATE_NUM_SELECT = 10,
        ITEM_GRID_STATE_NUM_SELECT_CLOSING = 11,
        ITEM_GRID_STATE_EXCHANGE_OPENING = 12,
        ITEM_GRID_STATE_EXCHANGE = 13,
        ITEM_GRID_STATE_EXCHANGE_CLOSING = 14,
        ITEM_GRID_STATE_PRESENT_OPENING = 15,
        ITEM_GRID_STATE_PRESENT = 16,
        ITEM_GRID_STATE_PRESENT_CLOSING = 17,
        ITEM_GRID_STATE_MESSAGE_OPENING = 18,
        ITEM_GRID_STATE_MESSAGE = 19,
        ITEM_GRID_STATE_MESSAGE_CLOSING = 20,
        ITEM_GRID_STATE_CONFIRM_OPENING = 21,
        ITEM_GRID_STATE_CONFIRM = 22,
        ITEM_GRID_STATE_CONFIRM_CLOSING = 23,
        ITEM_GRID_STATE_SELL_OPENING = 24,
        ITEM_GRID_STATE_SELL = 25,
        ITEM_GRID_STATE_SELL_CLOSING = 26
    };
};

namespace cf { class CfObjectMove; class CfObjectPc; }
#include "kyoshin/CErrMes.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/KyoshinHeap.hpp"

#pragma once
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CItemBoxGridApi.hpp"

struct CTagProcessor;

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSortMenu.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/CNumSelect.hpp"
#include "kyoshin/CItemBoxGridSubMenu.hpp"
#include "kyoshin/CExchangeWin.hpp"
#include "kyoshin/CPresentWinClass.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
class CFileHandle;
class CEventFile;
namespace nw4r { namespace lyt {
class AnimTransform; class Layout; class ArcResourceAccessor; class DrawInfo;
} }

// Id-pool lists embedded in the item grid (retail RTTI: CVisionItem and
// CArtsBookItem list __RTTI__10CQuestItem as their base). Each holds up to
// 0x400 u16 item ids and a count; Rebuild() refills the pool (retail
// RegisterTeachableItems / PushGatedTypeIds / RegisterLearnedSkills).
// The copy assignment is implicit: -O4,p TUs inline it, while the -O4,s
// CMenuShopSell TU emits the weak __as__10CQuestItemFRC10CQuestItem copy.
class CQuestItem {
public:
    CQuestItem() { mCount = 0; }
    virtual ~CQuestItem();     // +0x08
    virtual void Rebuild();    // +0x0C - retail RegisterTeachableItems

    int HasSlotIdMatch(u16 id);
    void PushUniqueItemId(u16 id);

    u16 mIds[0x400]; // +0x004
    u16 mCount;      // +0x804
};

class CVisionItem : public CQuestItem {
public:
    CVisionItem();
    virtual ~CVisionItem();  // +0x08
    virtual void Rebuild();  // +0x0C - retail PushGatedTypeIds
};

class CArtsBookItem : public CQuestItem {
public:
    CArtsBookItem();
    virtual ~CArtsBookItem();  // +0x08
    virtual void Rebuild();    // +0x0C - retail RegisterLearnedSkills
};

// 7-word per-language slot-name table copied wholesale by FormatCellItemName's
// '$2' tag handler; retail lowers the assignment as a 3x8-byte word-copy
// loop plus a trailing word (a 28-byte struct assignment).
struct CItemBoxLangWordTable {
    u32 w[7];
};


// Plain 3-float view of the two cursor-09 move bounds (the caller-side struct
// copies land in the argument area; CCur09::SetTwoPanes takes them by address).


// 24-byte category-filter row copied around by value in PopulateGridEntries
// (MWCC lowers the struct copies to unrolled lwz/lwzu pairs).
struct GridFilter24 {
    u32 w[6];
};

// 10-byte grid cell (9 data bytes): stored item id + 7 per-cell flag bytes.
// Separate byte members, not an array: the compiler-made operator= copies
// them byte by byte, and stays trivial so `mGrid = CItemBoxGridFull()` is a
// block copy. The user copy ctor stays out of line under the unit's -O4,s;
// retail emits it weak after its first user, CompactGridEntries.
struct CItemBoxGridEntry {
    s16 id;        // +0x00 item id (or -1 for an empty cell)
    u8 mEquipped;                                       // +0x02 0 no, 1 worn by a party member, 2 a crystal set in equipment
    u8 mKeep;                                           // +0x03 column "item_keep", or worn by a character with an id above 8
    u8 mQuest;                                          // +0x04 a quest still needs it (mQuestItems)
    u8 mVision;                                         // +0x05 a vision needs it (mVisionItems)
    u8 mArtsBook;                                       // +0x06 an arts book (mArtsBookItems)
    u8 mOverLimit;                                      // +0x07 one of the last CItem_slotCnt slots of its kind
    bool mMarked;  // +0x08 cell marked (toggled by ToggleCellMark)

    CItemBoxGridEntry(s16 a = -1, u8 f0 = 0, u8 f1 = 0, u8 f2 = 0, u8 f3 = 0, u8 f4 = 0, u8 f5 = 0, bool marked = false) {
        id = a;
        mEquipped = f0;
        mKeep = f1;
        mQuest = f2;
        mVision = f3;
        mArtsBook = f4;
        mOverLimit = f5;
        mMarked = marked;
    }
    CItemBoxGridEntry(const CItemBoxGridEntry& other) {
        id = other.id;
        mEquipped = other.mEquipped;
        mKeep = other.mKeep;
        mQuest = other.mQuest;
        mVision = other.mVision;
        mArtsBook = other.mArtsBook;
        mOverLimit = other.mOverLimit;
        mMarked = other.mMarked;
    }

    // Swap two cells. Each assignment goes through a fresh copy, which is
    // retail's three copy-ctor calls and their slot order in every sort.
    static void Swap(CItemBoxGridEntry& a, CItemBoxGridEntry& b) {
        CItemBoxGridEntry tmp(a);
        a = CItemBoxGridEntry(b);
        b = CItemBoxGridEntry(tmp);
    }
};

// Sort keys come from the CItemData item record (CItem_kindPtr).

// Item-cell grid embedded in CItemBoxGrid at +0x54C (retail ctor
// __ct__801C5514, dtor __dt__801C5670): 0x400 cells plus count/category/
// row/page bytes, three lookup windows and the three id-pool lists.
class CItemBoxGridFull {
public:
    CItemBoxGridFull();
    ~CItemBoxGridFull();

    static CItemBoxGridFull* spInstance;  // set by the ctor, cleared by the dtor

    void PopulateGridEntries(u8 cat, int ownerIdx, u16 refItemId, int valueMode);
    u8 CalcPageCount();
    void IncGridPageIndex();
    void DecGridPageIndex();
    s16 GetCellItemId(u16 idx);
    u32 GetCellSellPrice(u16 idx);
    u32 GetScaledItemValue(u16 id, CItemData* item, int reserved);
    u16 GetCellKind(u16 idx);
    CItemData* GetCellItemPtr(u16 idx);
    s8 CheckCellState(u16 idx);
    u8 GetCellEquipped(u16 idx);
    int GetCellQuest(u16 idx);
    int GetCellVision(u16 idx);
    int GetCellKeep(u16 idx);  // int: retail callers test the full word (no clrlwi)
    int GetCellOverLimit(u16 idx);
    bool IsCellMarked(u16 idx);
    void ToggleCellMark(u16 idx);
    u8 CountMarkedCells();
    u8 GetCategoryCap();
    u8 GetPageRows();
    void InitGridItems();
    char* FormatCellName(u32 idx);
    char* FormatCellItemName(u16 idx);
    void ResortGridEntries();
    void CompactGridEntries();
    u32 GetItemBasePrice(CItemData* item);
    s32 GetShopItemValue(u16 id, CItemData* item);
    void SortGridEntries(u32 mode);
    void GroupBySlotStat(u32 target);
    void GroupBySlotAlt(u32 target);
    void SortGridByValue();
    void SortGridBySlotStatus();
    void SortGridByAttLev();
    void SortGridByGrdRate();
    void GroupByCapKey(u32 target);
    void SortGridByMsgKeyDesc();
    void GroupByKindName(u32 target);
    float GetItemValueFloat(CItemData* item);
    u32 HasEquippedSlot(CItemData* item);
    u8 FindKindPoolIdx(CItemData* item);
    void SortByItemU16();
    void SortByPriceDesc();
    void SortByKindNameD();
    void SortByItemByte6();
    void SortByCellFlags();
    void SortByArtsBookDesc();
    void SortByArtsBookAsc();
    void SortByItemVf08();
    void SortByItemVf30();
    void SortByEquipAsc();
    void SortByEquipDesc();
    void SortByCapKeyAsc();
    void SortByCapKey2Asc();
    void SortByCapKeyDesc();
    void SortByItemVf90();

    CItemBoxGridEntry entries[0x400]; // +0x0000
    u16 mCount;                                         // +0x2800 entries in use
    u8 mCategory;                                       // +0x2802 a Category
    u8 mPageCount;                                      // +0x2803 pages of 30 entries ("txt_pg")
    s8 mPageIndex;                                      // +0x2804 page shown ("txt_pg00", counted from 1 there)
    char mCellName[0x20];                               // +0x2805 result of FormatCellItemName
    char mCellComment[0x80];                            // +0x2825 result of FormatCellName ("txt_comment")
    u8 mPageRows[0x400];                                // +0x28A5 rows with entries, by page
    CQuestItem mQuestItems;           // +0x2CA8
    CVisionItem mVisionItems;         // +0x34B0
    CArtsBookItem mArtsBookItems;     // +0x3CB8

    enum Category {
        ITEM_BOX_CATEGORY_NONE = 0,
        ITEM_BOX_CATEGORY_WEAPON = 2,
        ITEM_BOX_CATEGORY_CRYSTAL = 3,
        ITEM_BOX_CATEGORY_HEAD = 4,
        ITEM_BOX_CATEGORY_BODY = 5,
        ITEM_BOX_CATEGORY_ARM = 6,
        ITEM_BOX_CATEGORY_WAIST = 7,
        ITEM_BOX_CATEGORY_LEGG = 8,
        ITEM_BOX_CATEGORY_9 = 9,
        ITEM_BOX_CATEGORY_10 = 10,
        ITEM_BOX_CATEGORY_11 = 11,
        ITEM_BOX_CATEGORY_12 = 12,
        ITEM_BOX_CATEGORY_ARTS = 13
    };
};

// Item-box grid screen widget (retail __vt__12CItemBoxGrid, IWorkEvent base
// list); receives its archives through IWorkEvent::OnFileEvent.
class CItemBoxGrid : public IWorkEvent {
public:
    CItemBoxGrid(u8 mode, u16 npcId, CScn* menuScene, u8 loadsBdat);
    virtual ~CItemBoxGrid();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    int IsIdle();
    int IsConfirmed(); // name-guess
    int GetsPresent();
    void PushToList(unsigned char val);
    void LoadItemBoxFiles();
    void UpdateItemBox();
    void DrawItemBoxGrid(nw4r::lyt::DrawInfo* drawInfo);
    void UnloadItemBox();
    u32 IsItemBoxReady();
    u32 IsItemBoxActive();
    int HasNothingToExchange(); // name-guess
    u32 IsSubWinActive();
    void InitItemDisplay();
    void AdvanceBoxState();
    void ClearListSlots();
    void IncListIndex();
    void DecListIndex();
    void GridMoveCursorLeft();
    void GridMoveCursorRight();
    void GridMoveCursorDown();
    void GridMoveCursorUp();
    void NextGridPage();
    void PrevGridPage();
    void OpenSortMenu();
    void HandleCancelBtn(int confirmed);
    void HandleConfirmBtn(); // name-guess
    void SetExchangeItem(u16 val); // name-guess
    int IsExchanged(); // name-guess
    void TickItemBoxGrid();
    void SelectCatRow();
    u8 GetPromptState();
    void AdvanceOpenAnim();
    void FinishOpenAnim();
    void CheckState4_Animate();
    void AdvanceCloseAnim();
    void FinishCloseAnim();
    void FinishNumSelect();
    void ShowSubMenuCur();
    void DispatchSubmenuConfirm();
    void ShowExchangeCur();
    void FinishExchange();
    void ShowPresentCur();
    void FinishPresent();
    void OnSysWinOpen();
    void HandleSysWinOK();
    void FinishSysWin();
    void SetGridReady();
    void SetCellCaption(s8 kind, CItemData* item, u16 idx);
    void ShowCellCount(u8 kind, int flag2, int flag3, u32 idx);
    void SetTabHeader(int cat, int idx);
    void SetCellMarkVis(bool val, u32 idx);
    void RefreshCategoryTabs();
    void RebuildGridCat();
    void RebuildGridUI();
    void RefreshSelectedCellText();
    void MoveTabPage(int val);
    void UpdateCursors();
    void RefreshSortMenu();
    void UnequipPartyItem(int kind, int id);
    void DispatchItemEvt(CItemData* item, int count);
    char* GetCatLabelMsg();
    u32 IsItemTeachable(u16 kind);
    void ShowCellIcon(u32 kind, CItemData* item, u16 idx, u32 bt);
    void ShowCellBadge(u32 kind, CItemData* item, u16 idx);

    CScn* mMenuScene;                     // +0x04
    CLayoutRegion mMemRegion;                           // +0x08 layout objects
    CLayoutRegion mIconMemRegion;                       // +0x18 objects of the icon archive
    CFileHandle* mArcFile;                              // +0x28 menu/jp/ItemBoxGrid.arc
    CFileHandle* mIconFile;                             // +0x2C menu/jp/tpl/ItemIcon.arc
    CFileHandle* mItemBdatFile;                         // +0x30 common/jp/bdat_menu_item.bin
    CFileHandle* mMesBdatFile;                          // +0x34 common/jp/bdat_menu_mes.bin
    void* mMesBdat;                                     // +0x38 contents of mMesBdatFile, owned
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x3C
    nw4r::lyt::ArcResourceAccessor* mIconArcResAcc; // +0x40
    nw4r::lyt::Layout* mpLayout;          // +0x44
    nw4r::lyt::AnimTransform* mAnimIn;                  // +0x48 "_in"
    nw4r::lyt::AnimTransform* mAnimInfoIn;              // +0x4C "_in_info"
    nw4r::lyt::AnimTransform* mAnimSelect;              // +0x50 "_slct"
    u8 mLoaded;                                         // +0x54
    s32 mState;                                         // +0x58 a State
    CTagProcessor* mTagProcessor;                       // +0x5C
    u8 mReady;                                          // +0x60
    u8 mIdle;                                           // +0x61 no opening or closing animation runs
    u8 mTabCategories[0xC];                             // +0x62 Category of each tab
    u8 mTabCount;                                       // +0x6E
    s8 mTabIndex;                                       // +0x6F signed: every read is extsb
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
    u8 mPopupOpen;                                      // +0x528 name-guess: sell count or exchange question is up
    s8 mSelectCount;                                    // +0x529 how many to sell; in the exchange question 0 yes, 1 no
    u16 mNpcId;                                         // +0x52A row of FLD_NpcList that takes the exchange or the present
    u8 mExchanged;                                      // +0x52C name-guess
    u8 mGetsPresent;                                    // +0x52D the exchange reached the value for the present
    u16 mExchangeItemId;                                // +0x52E item wanted in the exchange
    u8 field_530;                         // +0x530
    nw4r::math::VEC3 mPageHoleBasePos;    // +0x534 'pic_pghole10' initial translate
    s8 mSysWinChoice;                                   // +0x540 cursor of mConfirmWin: 0 yes, 1 no
    u8 mGemsReturned;                                   // +0x541 name-guess: crystals of a sold item went back, tell the player
    u8 mNothingToExchange;                              // +0x542 name-guess: no tab has an entry
    u8 mLoadsBdat;                                      // +0x543 name-guess: load the two menu tables here (no caller has them yet)
    u8 mInSlotSelect;                                   // +0x544 the cursor is on the crystal slots of mInfo
    s8 mSlotRow;                                        // +0x545
    s8 mSlotCol;                                        // +0x546
    u8 mSortCursor;                                     // +0x547
    u8 mSortTop;                                        // +0x548
    u8 mConfirmed;                                      // +0x549 name-guess: ITEM_GRID_GAME_CLEAR: the choice was confirmed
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


// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)

nw4r::math::VEC3 GridSubMenu_GetCursorPos(CItemBoxGridSubMenu*);


#include "kyoshin/cf/CtrlRemoteApi.hpp"
namespace cf { class CfObjectMove; class CfObjectPc; }
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/CErrMes.hpp"
// Unpacks an RGBA8 word into a GXColorS10 (CColorS10(u32) in CItemBoxGrid_Color.hpp).
#include "kyoshin/CItemBoxGrid_Color.hpp"
u16 CItemBlock_getFlag120EC(int);
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"

// UIWin_BuildFlagBuf is owned by kyoshin/CUIWindowManager.hpp.


// ---- UnequipPartyItem imports/helpers ----

// ---- CItemBoxGrid ctor: mirror shapes of the sub-blocks copied by value out
// of the CItemBoxInfo/CNumSelect/CExchangeWin stack temporaries and
// the 801C5514 sub-grid temp. Named scalars lower to individual moves while
// array members lower to paired lwzu/stwu bdnz loops, matching retail.
struct CibgWords16 {
    u32 w[16];
};
struct CibgWords6 { u32 w[6]; };
struct CibgWords3 { u32 w[3]; };
struct CibgBytes64 { u8 b[0x40]; };
struct CibgBytes32 { u8 b[0x20]; };
struct CibgThreeBytes {
    u8 a, b, c;
};
struct CibgInfoHdr {  // CItemBoxInfo temp +0x24: many named words, no loop
    u32 w00, w01, w02, w03, w04, w05, w06, w07, w08, w09;
    u32 w10, w11, w12, w13, w14, w15, w16, w17, w18, w19;
    u32 w20, w21, w22, w23, w24, w25, w26;
    u8 b0;
    u32 w27;
    u8 b1, b2, b3;
};
struct CibgInfoRow {  // CItemBoxInfo temp +0xAC: trailing word array loops
    u16 a;
    u8 b, c;
    CibgWords6 w;
};
struct CibgWords18 {
    u32 w[18];
};struct CibgInfoFive {
    u32 a, b, c, d, e;
};
struct CibgHeadTail3 {
    u32 head;
    CibgWords3 tail;
};
struct CibgByteArr64 {
    u8 b;
    CibgBytes64 arr;
};
struct CibgNumSel {
    u32 a, b, c, d, e, f;
    u8 g, h, i, j, k;
};
struct CibgExch {
    u32 a, b, c, d;
    u8 e, f, g, h;
};
struct CibgSubGridCells {
    u32 w[0x400];
};
struct CibgSubGridMeta {  // sub-grid temp +0x800
    u16 a;
    u8 b, c, d;
    CibgBytes32 names;
};
struct CibgByteBlock200 {
    u8 arr[0x200];
};

// 16-byte memory region copied as four aligned words by the compiler's
// default assignment (the retail helper's inline body is the same copy).
struct CibgUnk16 {
    u32 w0, w1, w2, w3;
};

// Occupies layout space but emits no copy code: the empty operator= inlines
// away, so struct assignments skip these bytes exactly like retail.
struct CibgSkip4 {
    u32 w;
    CibgSkip4& operator=(const CibgSkip4&) { return *this; }
};

// Whole copied members: one struct assignment per temp region reproduces
// retail's scheduling (copy-ctor bls, early loop-pointer setup, interleaved
// scalar moves). Explicit pad fields mark the uncopied holes.
struct CibgInfoMember {   // p+0x1dc.. <- CItemBoxInfo temp +4
    CibgUnk16 unk1;
    CibgUnk16 unk2;
    CibgInfoHdr hdr;
    CibgSkip4 pad104[4];
    CibgInfoRow row;
    CibgWords18 w18;
    CibgInfoFive five;
    CibgHeadTail3 ht;
    CibgSkip4 pad158[3];
    CibgByteArr64 ba;
};
struct CibgNumSelMember { // p+0x3e8.. <- CNumSelect temp +4
    CibgUnk16 unk;
    u32 a, b, c, dd, e, f;
    u8 g, h, i, j, k;
};
struct CibgExchMember {   // p+0x444.. <- CExchangeWin temp +4
    CibgUnk16 unk;
    u32 a, b, c, d;
    u8 e, f, g, h;
};

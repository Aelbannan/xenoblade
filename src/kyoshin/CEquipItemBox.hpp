#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include <types.h>
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSortMenu.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include <monolib/work/CEventFile.hpp>
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"

namespace nw4r {
namespace math {
    struct VEC3;
}
namespace lyt {
    class Layout;
    class DrawInfo;
    class AnimTransform;
    class ArcResourceAccessor;
}
}

// Cursor of the equipment box. Not a CBaseCur.
class CEIBCur {
public:
    CEIBCur(nw4r::lyt::ArcResourceAccessor* arcResAcc);
    ~CEIBCur();
    virtual void initLayout();

    void Update();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    void Reset();
    void StepAnim();
    void Idle();

    // After the animation that runs. name-guess
    enum State {
        CUR_STATE_LOOP = 0,
        CUR_STATE_ON = 1
    };

    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x04
    nw4r::lyt::Layout* mpLayout;                // 0x08
    nw4r::lyt::AnimTransform* mpAnimLoop;     // 0x0C
    nw4r::lyt::AnimTransform* mpAnimOn;     // 0x10
    u8 mActive;                                 // 0x14
    u8 mState;                                  // 0x15 a State
};

// Cursor of the page arrows.
class CEIBPageCur : public CEIBCur {
public:
    CEIBPageCur(nw4r::lyt::ArcResourceAccessor* arcResAcc);
    ~CEIBPageCur();
    virtual void initLayout();
};

// A cell of the grid.
struct CEquipItemData {
    CEquipItemData(s16 entryId = -1, u8 ownerPc = 0, u8 equipped = 0, u8 gemSlot = 0, u8 keep = 0, u8 equipable = 0, u8 isHeld = 0)
        : id(entryId), mOwnerPc(ownerPc), mEquipped(equipped), mGemSlot(gemSlot), mKeep(keep), mEquipable(equipable), mIsHeld(isHeld) {}
    CEquipItemData(const CEquipItemData& other)
        : id(other.id), mOwnerPc(other.mOwnerPc), mEquipped(other.mEquipped), mGemSlot(other.mGemSlot), mKeep(other.mKeep),
          mEquipable(other.mEquipable), mIsHeld(other.mIsHeld) {}

    s16 id;   // 0x0
    u8 mOwnerPc;                                        // 0x2 character wearing it
    u8 mEquipped;                                       // 0x3 0 no, 1 worn, 2 a gem set in equipment
    u8 mGemSlot;                                        // 0x4 where a worn gem sits: 1..3 weapon slots, 4..8 armour pieces
    u8 mKeep;                                           // 0x5 column "item_keep"
    u8 mEquipable;                                      // 0x6 the character can wear it
    u8 mIsHeld;                                      // 0x7 one of the last places of the box, as many as CItemBlock::countHeld counts: taken by items of characters who are away
};

// The cells of all pages with their category, and the sorts over them.
class CEquipItemGrid {
public:
    CEquipItemGrid();
    ~CEquipItemGrid();

    double getMaxDamage(CItemData* item);
    bool hasFixedGem(CItemData* item);
    u8 getEquipPc(CItemData* item);
    CItemData* getItem(u16 idx);
    u16 getItemNo(u16 idx);
    s16 getItemId(u16 idx);
    void nextPage();
    void prevPage();
    s8 getCellMark(u16 index);
    u8 getEquipped(u16 idx);
    u8 getGemSlot(u16 idx);
    u32 getEquipable(u16 idx);
    u32 getIsHeld(u32 index);
    u8 getPageRows();
    u8 getOwner(u16 idx);
    char* formatItemName(u32 index);
    void sort();
    u32 calcPrice(CItemData* item);
    u32 getRankSlotKey(CItemData* item);
    void sortBase(u32 cat);
    void sortByAge();
    void sortByPrice();
    void sortByRank();
    void sortBySkillCategory(int category);
    void sortBySkillAttach(int attach);
    void sortByMaxDamage();
    void sortBySlotNum();
    void sortFixedGemFirst();
    void sortFixedGemLast();
    void sortByEquipPc(u32 ownFirst);
    void sortByAttLev();
    void sortByGrdRate();
    void sortByArmPhy();
    void sortByArmEth();
    void sortByArmType(int armType);
    void sortByEvaRate();
    void sortBySkillValue();
    void rebuild(u8 kind, u8 pcId, u8 pieceKind);
    u8 countPages();

    CEquipItemData mItems[0x400];  // 0x0000..0x2000 (8-byte elements)
    u16 mCount;                                         // 0x2000 entries in use
    u8 mCategory;                                       // 0x2002 kind of the items
    u8 mPageCount;                                      // 0x2003 pages of 30 entries
    s8 mPageIndex;                                      // 0x2004 page shown
    u8 mPcId;                                           // 0x2005 character the list is for
    char mCellName[0x20];                               // 0x2006 result of formatItemName
    u8 mPageRows[0x400];                                // 0x2026..0x2425 rows with entries, by page
};

// Window in which the equipment and the gems of a party member are picked.
class CEquipItemBox : public IWorkEvent {
public:
    CEquipItemBox();
    virtual ~CEquipItemBox();
    virtual bool OnFileEvent(CEventFile* ev);

    void nextPage();
    void refreshPage();
    void refreshDetails();
    bool isOpen();
    void load();
    void update();
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void unload();
    bool isReady();
    bool isIdle();
    bool isCovered();
    bool isMenuOpen();
    bool isInSlotSelect();
    bool isSysWinOpen();
    void open();
    void close();
    void cursorUp();
    void cursorDown();
    void cursorLeft();
    void cursorRight();
    void prevPage();
    void toggleSortMenu();
    void cancel(int isSilent);
    void closeMessage();
    void setTarget(u32 target, CItemData* focusItem, int keepTab);
    int takeEquipChanged();
    void setItemBoxInfo(CItemBoxInfo* info);
    void refreshGrid(u32 target, CItemData* item);
    void confirm();
    void showDescription();
    bool canConfirm();
    int canTakeOff();
    int getTabCategory();
    u32 findGemSlot();
    void cursorToTabs();
    int getHelpRow();
    bool isOwnItem();
    void stepOpening();
    void stepClosing();
    void stepQuestionOpening();
    void onFileLoaded();
    void setCellBase(u16 kind, CItemData* itemPtr,
                                                   u8 i, u32 isHeld);
    void setCellText(s8 mark,
                                                   CItemData* item, u8 i);
    void setCellIcon(u16 kind, CItemData* item, u8 i);
    void setCellEquipMark(u8 equipped, int cell, int isOwn, u32 isUsable);
    void rebuildGrid(int putsFocus);
    void refreshCursor();
    void fillSortMenu();
    void clearTabs();
    void addTab(u8 val);
    void nextTab();
    void prevTab();
    void refreshTabs();
    void setTabPicture(u8 v, u8 i);
    void lightTab(int isBack);
    void showItem(u16 itemId, CItemData* item);
    void clearItem();
    void showWeapon(u16 itemId, CItemData* item);
    void showArmour(u16 itemId, CItemData* item);
    void showGem(u16 itemId, CItemData* item);
    void showGemSlots(u16 id, CItemData* equip);
    int takeOffSelected();
    char* getTabName();

    CLayoutRegion mMemRegion;                           // 0x04 layout objects
    CLayoutRegion mIconMemRegion;                       // 0x14 objects of the icon archive
    CFileHandle* mArcFile;                              // 0x24 menu/jp/EquipItemBox.arc
    CFileHandle* mIconFile;                             // 0x28 menu/jp/tpl/ItemIcon.arc
    CFileHandle* mMesBdatFile;                          // 0x2C common/jp/bdat_menu_mes.bin
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;         // 0x30
    nw4r::lyt::ArcResourceAccessor* mIconArcResAcc;     // 0x34
    nw4r::lyt::Layout* mpLayout;                        // 0x38
    nw4r::lyt::AnimTransform* mAnimIn;                  // 0x3C "_box_in"
    bool mOpen;                                         // 0x40
    u8 mState;                                          // 0x41 a State
    bool mReady;                                        // 0x42
    bool mIdle;                                         // 0x43 no opening or closing animation runs
    CEIBCur mCellCur;                                   // 0x44 on the grid
    CEIBPageCur mPageCur;                     // 0x5C
    CCur18 mSelectCur;                                  // 0x74 in the sort menu, the gem slots and the yes/no window
    CSortMenu mSortMenu;                      // 0x8C
    CSysWin mQuestionWin;                     // 0x17C yes or no
    CSysWin mMessageWin;                      // 0x1B8 text of a gem
    s8 mCursorCol;                                      // 0x1F4
    s8 mCursorRow;                                      // 0x1F5 -1 the tabs
    u8 unk_1f6;                               // 0x1F6
    u16 pad_1F8;                              // 0x1F8
    u16 unk_1fa;                              // 0x1FA
    u16 mEquipTarget;                                   // 0x1FC name-guess: the place that is filled; party index << 8 | kind << 4 | GemSlot
    u8 mEquipChanged;                                   // 0x1FE name-guess: read and cleared by takeEquipChanged
    nw4r::math::VEC3 mPageHoleBasePos;        // 0x200 (pic_pghole10 base translate)
    CItemBoxInfo* mpItemBoxInfo;              // 0x20C
    CItemBoxPage mPage;                       // 0x210
    u8 mTabCategories[6];                               // 0x36C
    u8 mTabCount;                                       // 0x372
    s8 mTabIndex;                                       // 0x373
    s8 mQuestionChoice;                                 // 0x374 cursor of mQuestionWin: 0 yes, 1 no
    bool mInSlotSelect;                                 // 0x375 the cursor is on the gem slots of the item panel
    s8 mSlotCol;                                        // 0x376
    s8 mSlotRow;                                        // 0x377
    u8 unk_378;                               // 0x378
    u8 mSortCursor;                                     // 0x379
    u8 mSortTop;                                        // 0x37A
    u8 mDrawCursor;                                     // 0x37B name-guess: off while CEquipChange selects a party member
    bool mIsEquipKept;                                  // 0x37C the worn item cannot be taken off (column "item_keep")
    CEquipItemGrid mGrid;                     // 0x37E
    CItemData* mFocusItem;                                 // 0x27A4 name-guess: item to put the cursor on when the page is rebuilt

    enum State {
        EIB_STATE_CLOSED = 0,
        EIB_STATE_OPENING = 1,
        EIB_STATE_OPEN = 2,
        EIB_STATE_CLOSING = 3,
        EIB_STATE_QUESTION_OPENING = 4,
        EIB_STATE_QUESTION_CLOSING = 5
    };
};

extern BdatHeader* equipItemBoxSkillTextTable;

// A piece of equipment that findGemSlot searches for a gem.
struct CEquipItemBoxSlotDef {
    u8 kind;    // 0x0
    u8 _pad1;   // 0x1
    s16 item;   // 0x2 its number in the list of the kind
    u8 firstGemSlot; // 0x4 the GemSlot of its first slot
    u8 _pad5;   // 0x5
};


#include "kyoshin/KyoshinHeap.hpp"

extern CColorS10 equipItemBox_tabLayoutBlack;
extern CColorS10 equipItemBox_tabLayoutWhite;
extern CColorS10 equipItemBox_tabOtherBlack;
extern CColorS10 equipItemBox_tabOtherWhite;
extern CColorS10 equipItemBox_tabEquipBlack;
extern CColorS10 equipItemBox_tabEquipWhite;
extern CColorS10 equipItemBox_tabColor2Black;
extern CColorS10 equipItemBox_tabColor2White;
extern CColorS10 equipItemBox_tabColor3Black;
extern CColorS10 equipItemBox_tabColor3White;
extern CColorS10 equipItemBox_cellLabelNeutralBlack;
extern CColorS10 equipItemBox_cellLabelNeutralWhite;
extern CColorS10 equipItemBox_cellLabelMutedBlack;
extern CColorS10 equipItemBox_cellLabelMutedWhite;
extern CColorS10 equipItemBox_valueNeutralBlack;
extern CColorS10 equipItemBox_valueNeutralWhite;
extern CColorS10 equipItemBox_valueMutedBlack;
extern CColorS10 equipItemBox_valueMutedWhite;
extern CColorS10 equipItemBox_cellTextBlack;
extern CColorS10 equipItemBox_cellTextWhite;
extern CColorS10 equipItemBox_gemSlotMarkBlack;
extern CColorS10 equipItemBox_gemSlotMarkWhite;
extern CColorS10 equipItemBox_fixedGemMarkBlack;
extern CColorS10 equipItemBox_fixedGemMarkWhite;


#include "kyoshin/CErrMes.hpp"
#include "kyoshin/cf/CItem.hpp"

namespace cf { class CfObject; class CfObjectPc; }

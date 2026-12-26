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
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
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
    class Pane;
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

    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x04
    nw4r::lyt::Layout* mpLayout;                // 0x08
    nw4r::lyt::AnimTransform* mpAnimTrans0;     // 0x0C
    nw4r::lyt::AnimTransform* mpAnimTrans1;     // 0x10
    u8 mActive;                                 // 0x14
    u8 mVisible;                                // 0x15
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
    CEquipItemData(s16 entryId = -1, u8 ownerPc = 0, u8 equipped = 0, u8 gemSlot = 0, u8 keep = 0, u8 equipable = 0, u8 overLimit = 0)
        : id(entryId), mOwnerPc(ownerPc), mEquipped(equipped), mGemSlot(gemSlot), mKeep(keep), mEquipable(equipable), mOverLimit(overLimit) {}
    CEquipItemData(const CEquipItemData& other)
        : id(other.id), mOwnerPc(other.mOwnerPc), mEquipped(other.mEquipped), mGemSlot(other.mGemSlot), mKeep(other.mKeep),
          mEquipable(other.mEquipable), mOverLimit(other.mOverLimit) {}

    s16 id;   // 0x0
    u8 mOwnerPc;                                        // 0x2 character wearing it
    u8 mEquipped;                                       // 0x3 0 no, 1 worn, 2 a crystal set in equipment
    u8 mGemSlot;                                        // 0x4 where a worn crystal sits: 1..3 weapon slots, 4..8 armour pieces
    u8 mKeep;                                           // 0x5 column "item_keep"
    u8 mEquipable;                                      // 0x6 the character can wear it
    u8 mOverLimit;                                      // 0x7 one of the last CItemBlock::getSlotCount slots of its kind
};

// The cells of all pages with their category, and the sorts over them.
class CEquipItemGrid {
public:
    CEquipItemGrid();
    ~CEquipItemGrid();

    double getEIBMaxDamage(CItemData* item);
    bool hasEIBSlotFlag(CItemData* item);
    u8 getEIBEquipChara(CItemData* item);
    CItemData* getEIBItemObj(u16 idx);
    u16 getEIBItemKind(u16 idx);
    s16 getEIBItemId(u16 idx);
    void eibGridNext();
    void eibGridPrev();
    s8 chkEIBEquip(u16 index);
    u8 getEIBEquipped(u16 idx);
    u8 getEIBGemSlot(u16 idx);
    u32 getEIBEquipable(u16 idx);
    u32 getEIBOverLimit(u32 index);
    u8 getEIBPageRows();
    u8 getEIBOwner(u16 idx);
    char* fmtEIBItemName(u32 index);
    void sortEIBGridByPage();
    u32 calcEIBCountKey(CItemData* item);
    u32 getEIBJewelKey(CItemData* item);
    void sortEIBGridByCat(u32 cat);
    void sortEIBByFlags();
    void sortEIBByCount();
    void sortEIBByRank();
    void sortEIBBySkillCategory(int category);
    void sortEIBBySkillAttach(int attach);
    void sortEIBByProg();
    void sortEIBBySlotNum();
    void sortEIBFlagAsc();
    void sortEIBFlagDesc();
    void sortEIBByNameMode(u32 mode);
    void sortEIBByAttLev();
    void sortEIBByGrdRate();
    void sortEIBByArmPhy();
    void sortEIBByArmEth();
    void sortEIBByArmType(int key);
    void sortEIBByEvaRate();
    void sortEIBBySkillValue();
    void rebuildEIBGridPage(u8 kind, u8 pcId, u8 hi);
    u8 countEIBPages();

    CEquipItemData mItems[0x400];  // 0x0000..0x2000 (8-byte elements)
    u16 count;                                          // 0x2000 entries in use
    u8 cat;                                             // 0x2002 category passed to the item lookups
    u8 mPageCount;                                      // 0x2003 pages of 30 entries
    s8 idx;                                             // 0x2004 page shown
    u8 mPcId;                                           // 0x2005 character the list is for
    char mCellName[0x20];                               // 0x2006 result of fmtEIBItemName
    u8 mPageRows[0x400];                                // 0x2026..0x2425 rows with entries, by page
};

// Window in which the equipment and the crystals of a party member are picked.
class CEquipItemBox : public IWorkEvent {
public:
    CEquipItemBox();
    virtual ~CEquipItemBox();
    virtual bool OnFileEvent(CEventFile* ev);

    void eibPageNext();
    void refreshEIBPageDisp();
    void refreshEIBItemList();
    bool getEIBOpenFlag();
    void loadEIBFiles();
    void updateEIBBox();
    void drawEIBBox(nw4r::lyt::DrawInfo* drawInfo);
    void closeEIBBox();
    bool eibWindowsReady();
    bool isEIBIdle();
    bool eibInputBlocked();
    bool eibMenuBusy();
    bool isEIBInSlotSelect();
    bool eibSysWinBusy();
    void openEIBBox();
    void finishEIBEntry();
    void eibNavLeft();
    void eibNavDown();
    void eibNavUp();
    void eibNavRight();
    void eibPagePrev();
    void eibConfirmSort();
    void eibHandleSubPage(int isSilent);
    void stepEIBSysWin2();
    void eibOpenPages(u32 v, CItemData* focusItem, int flag);
    int takeEIBAction();
    void setEIBBoxInfo(CItemBoxInfo* info);
    void eibApplySelect(u32 target, CItemData* item);
    void handleEIBConfirm();
    void handleEIBNamePane();
    bool canConfirmEIB();
    int eibRowMatches();
    int getEIBSelCat();
    u32 findEIBEquipSlot();
    void eibTryCloseRow();
    int eibHudPrompt();
    bool isEIBCatMatch();
    void eibPlayEntry();
    void eibCloseAnim();
    void eibSysWin1Done();
    void onEIBFileLoaded();
    void bindEIBCellTexture(u16 kind, CItemData* itemPtr,
                                                   u8 i, u32 useFixedPicture);
    void refreshEIBCellText(s8 v,
                                                   CItemData* item, u8 i);
    void bindEIBCellIcon(u16 kind, CItemData* item, u8 i);
    void bindEIBCellMark(u8 mode, int num, int flag, u32 show);
    void rebuildEIBPage(int a);
    void updateEIBCursorPos();
    void fillEIBSortMenu();
    void clearEIBCatList();
    void pushEIBCatList(u8 val);
    void eibSortPageNext();
    void eibSortPagePrev();
    void refreshEIBSortTabs();
    void bindEIBPageTexture(u8 v, u8 i);
    void refreshEIBSortPages(int isNext);
    void dispatchEIBKind(u16 itemId, CItemData* item);
    void resetEIBPageView();
    void rebuildEIBEquipPage(u16 itemId, CItemData* item);
    void rebuildEIBKind48Page(u16 itemId, CItemData* item);
    void rebuildEIBKind3Page(u16 itemId, CItemData* item);
    void rebuildEIBKind2Cells(u16 id, CItemData* equip);
    int useEIBSelectedItem();
    char* getEIBPageHint();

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
    CCur18 mSelectCur;                                  // 0x74 in the sort menu, the crystal slots and the yes/no window
    CSortMenu mSortMenu;                      // 0x8C
    CSysWin mSysWin1;                         // 0x17C
    CSysWin mSysWin2;                         // 0x1B8
    s8 mCursorCol;                                      // 0x1F4
    s8 mCursorRow;                                      // 0x1F5 -1 the tabs
    u8 unk_1f6;                               // 0x1F6
    u16 pad_1F8;                              // 0x1F8
    u16 unk_1fa;                              // 0x1FA
    u16 mEquipTarget;                                   // 0x1FC name-guess: what is being equipped; party index << 8 | category << 4 | slot
    u8 mEquipChanged;                                   // 0x1FE name-guess: read and cleared by takeEIBAction
    nw4r::math::VEC3 mPgHolePos;              // 0x200 (pic_pghole10 base translate)
    CItemBoxInfo* mpItemBoxInfo;              // 0x20C
    CItemBoxPage mPage;                       // 0x210
    u8 mTabCategories[6];                               // 0x36C
    u8 mTabCount;                                       // 0x372
    s8 mTabIndex;                                       // 0x373
    s8 mSysWinChoice;                                   // 0x374 cursor of mSysWin1: 0 yes, 1 no
    bool mInSlotSelect;                                 // 0x375 the cursor is on the crystal slots of the item panel
    s8 mSlotRow;                                        // 0x376
    s8 mSlotCol;                                        // 0x377
    u8 unk_378;                               // 0x378
    u8 mSortCursor;                                     // 0x379
    u8 mSortTop;                                        // 0x37A
    u8 mDrawCursor;                                     // 0x37B name-guess: off while CEquipChange selects a party member
    bool mIsEquipKept;                                  // 0x37C the worn item cannot be taken off (column "item_keep")
    CEquipItemGrid mGrid;                     // 0x37E
    CItemData* mFocusItem;                                 // 0x27A4 name-guess: item to put the cursor on when the page is rebuilt

    enum State {
        EIB_STATE_IDLE = 0,
        EIB_STATE_ENTRY = 1,
        EIB_STATE_ACTIVE = 2,
        EIB_STATE_CLOSING = 3,
        EIB_STATE_CONFIRM = 4,
        EIB_STATE_WAIT_SYSWIN1 = 5
    };
};

extern BdatHeader* equipItemBoxSkillTextTable;

// A piece of equipment that findEIBEquipSlot searches for a crystal.
struct CEquipItemBoxSlotDef {
    u8 cat;     // 0x0
    u8 _pad1;   // 0x1
    s16 item;   // 0x2
    u8 extra;   // 0x4 (base offset added to the matched instance index)
    u8 _pad5;   // 0x5
};

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

#include "kyoshin/KyoshinHeap.hpp"

extern CColorS10 equipItemBox_sortMenuColorSrcBlack;
extern CColorS10 equipItemBox_sortMenuColorSrcWhite;
extern CColorS10 equipItemBox_sortMenuTabNeutralBlack;
extern CColorS10 equipItemBox_sortMenuTabNeutralWhite;
extern CColorS10 equipItemBox_sortMenuTabSelectedBlack;
extern CColorS10 equipItemBox_sortMenuTabSelectedWhite;
extern CColorS10 equipItemBox_sortMenuTabColor2Black;
extern CColorS10 equipItemBox_sortMenuTabColor2White;
extern CColorS10 equipItemBox_sortMenuTabColor3Black;
extern CColorS10 equipItemBox_sortMenuTabColor3White;
extern CColorS10 equipItemBox_cellLabelNeutralBlack;
extern CColorS10 equipItemBox_cellLabelNeutralWhite;
extern CColorS10 equipItemBox_cellLabelMutedBlack;
extern CColorS10 equipItemBox_cellLabelMutedWhite;
extern CColorS10 equipItemBox_kind48LabelNeutralBlack;
extern CColorS10 equipItemBox_kind48LabelNeutralWhite;
extern CColorS10 equipItemBox_kind48LabelMutedBlack;
extern CColorS10 equipItemBox_kind48LabelMutedWhite;
extern CColorS10 equipItemBox_sortOptionLabelNeutralBlack;
extern CColorS10 equipItemBox_sortOptionLabelNeutralWhite;
extern CColorS10 equipItemBox_sortOptionLabelSelectedBlack;
extern CColorS10 equipItemBox_sortOptionLabelSelectedWhite;
extern CColorS10 equipItemBox_sortOptionLabelAltBlack;
extern CColorS10 equipItemBox_sortOptionLabelAltWhite;

#include "kyoshin/cf/CtrlRemoteApi.hpp"

#include "kyoshin/CErrMes.hpp"
#include "kyoshin/CItemBoxGridApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"

namespace cf { class CfObject; class CfObjectPc; }

#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/code_8025FB10.hpp"

#include <types.h>
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSortMenu.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include <monolib/work/CEventFile.hpp>  // CEventFile (OnFileEvent param)
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager_Res.hpp"  // getBattleFont01
#include "kyoshin/CItemBoxGrid_Color.hpp"  // CColorS10
#include "kyoshin/CTitleAHelp.hpp"  // setGXColorS10 (defined in CTitleAHelp.cpp)
#include "kyoshin/plugin/ocBdat.hpp"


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

/* CEIBCur - equip-box layout cursor. Retail vtable lbl_eu_80538704
   [RTTI CEIBCur, 0, setupEIBCur]: a single virtual (initLayout) and no
   destructor slot; no base list (not a CBaseCur). Its out-of-line empty
   destructor (retail __dt__80285954) is named by the CEquipItemBox ctor's
   DESTROYMEMBER action for +0x44. */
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

/* Layout draw w/ visible flag. Retail symbol IS the mangled name; declare
   with C++ linkage so MWCC mangles drawLayout to the retail symbol. */

/* Bind a named pane to a resource (code_80135FDC unit, 3-arg form). */

/* Layout/anim builders (code_80135FDC unit). C++ linkage so MWCC mangles
   the unmangled identifiers to the retail names. */

/* CEIBPageCur - page cursor (retail vtable lbl_eu_805386EC, base list
   names CEIBCur); overrides initLayout with setupEIBPageCur. */
class CEIBPageCur : public CEIBCur {
public:
    CEIBPageCur(nw4r::lyt::ArcResourceAccessor* arcResAcc);
    ~CEIBPageCur();
    virtual void initLayout();
};

/* 8-byte grid cell. Retail emits the constructor, the assignment and the copy
   constructor out of line, each behind its first user. */
struct CEquipItemData {
    CEquipItemData(s16 a0 = -1, u8 a2 = 0, u8 a3 = 0, u8 a4 = 0, u8 a5 = 0, u8 a6 = 0, u8 a7 = 0)
        : id(a0), mOwnerPc(a2), mEquipped(a3), mGemSlot(a4), mKeep(a5), mEquipable(a6), mOverLimit(a7) {}
    CEquipItemData(const CEquipItemData& other)
        : id(other.id), mOwnerPc(other.mOwnerPc), mEquipped(other.mEquipped), mGemSlot(other.mGemSlot), mKeep(other.mKeep),
          mEquipable(other.mEquipable), mOverLimit(other.mOverLimit) {}

    s16 id;   // 0x0
    u8 mOwnerPc;                                        // 0x2 character wearing it
    u8 mEquipped;                                       // 0x3 0 no, 1 worn, 2 a crystal set in equipment
    u8 mGemSlot;                                        // 0x4 where a worn crystal sits: 1..3 weapon slots, 4..8 armour pieces
    u8 mKeep;                                           // 0x5 column "item_keep"
    u8 mEquipable;                                      // 0x6 the character can wear it
    u8 mOverLimit;                                      // 0x7 one of the last CItem_slotCnt slots of its kind
};


/* CEquipItemGrid - 8-byte item list used by the equip-box helpers. Header
   fields (count, category, pages) sit right after the element array.
   Out-of-line ctor and (empty) dtor: retail places the global
   __dt__14CEquipItemGridFv right after the cell copy, ahead of
   rebuildEIBGridPage, so it is defined in the unit's source order. */
class CEquipItemGrid {
public:
    CEquipItemGrid();
    ~CEquipItemGrid();

    double getEIBProgress(CItemData* item);
    u32 hasEIBSlotFlag(CItemData* item);
    u8 getEIBNameKey(CItemData* item);
    CItemData* getEIBItemObj(u16 idx);
    u16 getEIBItemKind(u16 idx);
    s16 getEIBItemId(u16 idx);
    void eibGridNext();
    void eibGridPrev();
    s8 chkEIBEquip(u16 param);
    u8 getEIBEquipped(u16 idx);
    u8 getEIBGemSlot(u16 idx);
    u32 getEIBEquipable(u16 idx);
    u32 getEIBOverLimit(u32 param);
    u8 getEIBPageRows();
    u8 getEIBOwner(u16 idx);
    char* fmtEIBItemName(u32 param);
    void sortEIBGridByPage();
    u32 calcEIBCountKey(CItemData* item);
    u32 getEIBJewelKey(CItemData* item);
    void sortEIBGridByCat(u32 cat);
    void sortEIBByFlags();
    void sortEIBByCount();
    void sortEIBByVf08();
    void sortEIBBySkillCategory(int param);
    void sortEIBBySkillAttach(int param);
    void sortEIBByProg();
    void sortEIBByVf30();
    void sortEIBFlagAsc();
    void sortEIBFlagDesc();
    void sortEIBByNameMode(u32 mode);
    void sortEIBByAttLev();
    void sortEIBByGrdRate();
    void sortEIBByArmPhy();
    void sortEIBByArmEth();
    void sortEIBByArmType(int key);
    void sortEIBByEvaRate();
    void sortEIBByVf90();
    void rebuildEIBGridPage(u8 v, u8 b, u8 hi);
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

/* CEquipItemBox - equip item box UI widget (retail RTTI "CEquipItemBox",
   vtable 0x80538658, base list IWorkEvent). Member order from the ctor's
   extab DESTROYMEMBER records. */
class CEquipItemBox : public IWorkEvent {
public:
    CEquipItemBox();
    virtual ~CEquipItemBox();
    virtual bool OnFileEvent(CEventFile* ev);

    void eibPageNext();
    void refreshEIBPageDisp();
    void refreshEIBItemList();
    int getEIBOpenFlag();
    void loadEIBFiles();
    void updateEIBBox();
    void drawEIBBox(nw4r::lyt::DrawInfo* drawInfo);
    void closeEIBBox();
    int eibWindowsReady();
    int isEIBIdle();
    int eibInputBlocked();
    int eibMenuBusy();
    int isEIBInSlotSelect();
    int eibSysWinBusy();
    void openEIBBox();
    void finishEIBEntry();
    void eibNavLeft();
    void eibNavDown();
    void eibNavUp();
    void eibNavRight();
    void eibPagePrev();
    void eibConfirmSort();
    void eibHandleSubPage(int param);
    void stepEIBSysWin2();
    void eibOpenPages(u32 v, void* w, int flag);
    int takeEIBAction();
    void setEIBBoxInfo(CItemBoxInfo* info);
    void eibApplySelect(u32 param, void* item);
    void handleEIBConfirm();
    void handleEIBNamePane();
    int isEIBSelectBlocked();
    int eibRowMatches();
    int getEIBSelCat();
    u32 findEIBEquipSlot();
    void eibTryCloseRow();
    int eibHudPrompt();
    int isEIBCatMatch();
    void eibPlayEntry();
    void eibCloseAnim();
    void eibSysWin1Done();
    void closeEIBSortMenu();
    void bindEIBCellTexture(u16 kind, CItemData* itemPtr,
                                                   u8 i, u32 b7);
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
    void refreshEIBSortPages(int a);
    void dispatchEIBKind(u16 a, CItemData* b);
    void resetEIBPageView();
    void rebuildEIBEquipPage(u16 a, CItemData* b);
    void rebuildEIBKind48Page(u16 kind, CItemData* item);
    void rebuildEIBKind3Page(u16 kind, CItemData* item);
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
    u8 mOpen;                                           // 0x40
    u8 mState;                                          // 0x41 a State
    u8 mReady;                                          // 0x42
    u8 mIdle;                                           // 0x43 no opening or closing animation runs
    CEIBCur mCellCur;                                   // 0x44 on the grid
    CEIBPageCur mPageCur;                     // 0x5C
    CCur18 mSelectCur;                                  // 0x74 in the sort menu, the crystal slots and the yes/no window
    CSortMenu mSortMenu;                      // 0x8C
    CSysWin mSysWin1;                         // 0x17C
    CSysWin mSysWin2;                         // 0x1B8
    s8 mCursorCol;                                      // 0x1F4
    s8 mCursorRow;                                      // 0x1F5 -1 the tabs
    u8 unk_1f6;                               // 0x1F6
    u16 unk_1f8;                              // 0x1F8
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
    u8 mInSlotSelect;                                   // 0x375 the cursor is on the crystal slots of the item panel
    s8 mSlotRow;                                        // 0x376
    s8 mSlotCol;                                        // 0x377
    u8 unk_378;                               // 0x378
    u8 mSortCursor;                                     // 0x379
    u8 mSortTop;                                        // 0x37A
    u8 mDrawCursor;                                     // 0x37B name-guess: off while CEquipChange selects a party member
    u8 mIsEquipKept;                                    // 0x37C the worn item cannot be taken off (column "item_keep")
    CEquipItemGrid mGrid;                     // 0x37E
    void* mFocusItem;                                   // 0x27A4 name-guess: item to put the cursor on when the page is rebuilt

    enum State {
        EIB_STATE_IDLE = 0,
        EIB_STATE_ENTRY = 1,
        EIB_STATE_ACTIVE = 2,
        EIB_STATE_CLOSING = 3,
        EIB_STATE_CONFIRM = 4,
        EIB_STATE_WAIT_SYSWIN1 = 5
    };
};

// ---------------------------------------------------------------------------
// CEquipItemBox-unit declarations and retail imports. These used to live in a
// side imports header; they now belong to the unit's real header so every
// caller sees the same declarations and the faithful counter sees them too.
// ---------------------------------------------------------------------------


extern BdatHeader* equipItemBoxEquipListFilePtr;

/* 6-byte equipment-slot definition used by findEIBEquipSlot's slot scan:
   category byte, item-id short and a per-category base offset byte. */
struct CEquipItemBoxSlotDef {
    u8 cat;     // 0x0
    u8 _pad1;   // 0x1
    s16 item;   // 0x2
    u8 extra;   // 0x4 (base offset added to the matched instance index)
    u8 _pad5;   // 0x5
};

/* The CtrlObjectParam_GetCharEntry record is cf::CtrlObjectParamEntry; its
   six s16 shortArr ids at +0x1C..+0x27 supply the ids patched into the slot
   table by findEIBEquipSlot. */


// Texture-name lookup (retail C-ABI; u16 arg, returns the resource name).
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
// Item randomizer: reads the low 16 bits of the first word of the object
// returned by CtrlObjectParam_GetCharEntry (cf/CtrlObjectParam TU; callers pass that obj).
// Item drop-rate helpers (code_80135FDC TU): name-table float probe and the
// (rateA + rateB) clamp divisor shared by the equip-box/line stat displays.
// Item/bdat table handles: canonical type from the owner header (cf/CItem.hpp).

// Item-box state query (retail mangled getItemBoxState__FP12CItemBoxInfo;
// u32 return avoids the u8 call-site mask; same decl as CItemBoxGrid.hpp).
// Per-index value store into the embedded CItemBoxInfo at +0x210
// (retail mangled setItemBoxIndex__FP12CItemBoxInfoUcs; C++ linkage).

// Item-box list refresh helpers (CItemBoxInfo TU, retail plain names).

// Same-TU grid helper (retail plain name; defined in this .cpp).
// Same-TU dispatch helpers used by sortEIBGridByPage (defined in this .cpp).
// Same-TU grid sort helpers dispatched by sortEIBGridByPage (defined below).
// Same-TU grid helpers used by the equip-list refresh (retail plain names).
u16 CItemBlock_getFlag120EC(int);
// Per-frame update helpers (retail plain names, defined in sibling TUs).
#include "kyoshin/KyoshinHeap.hpp"
// Sub-window / cursor / sort-menu draw helpers (retail plain names).
// Layout text/colour setter used by the sort-menu page rebuild (refreshEIBSortTabs);
// the 3rd/4th args are .sbss colour-table pairs referenced via sda21.
// .sbss colour-table initialisers used by sinit_8028DAB0 (retail plain names).

extern CColorS10 equipItemBox_sortMenuColorSrcTop;
extern CColorS10 equipItemBox_sortMenuColorSrcBottom;
extern CColorS10 equipItemBox_sortMenuTabNeutralTop;
extern CColorS10 equipItemBox_sortMenuTabNeutralBottom;
extern CColorS10 equipItemBox_sortMenuTabSelectedTop;
extern CColorS10 equipItemBox_sortMenuTabSelectedBottom;
extern CColorS10 equipItemBox_sortMenuTabColor2Top;
extern CColorS10 equipItemBox_sortMenuTabColor2Bottom;
extern CColorS10 equipItemBox_sortMenuTabColor3Top;
extern CColorS10 equipItemBox_sortMenuTabColor3Bottom;
extern CColorS10 equipItemBox_cellLabelNeutralTop;
extern CColorS10 equipItemBox_cellLabelNeutralBottom;
extern CColorS10 equipItemBox_cellLabelMutedTop;
extern CColorS10 equipItemBox_cellLabelMutedBottom;
extern CColorS10 equipItemBox_kind48LabelNeutralTop;
extern CColorS10 equipItemBox_kind48LabelNeutralBottom;
extern CColorS10 equipItemBox_kind48LabelMutedTop;
extern CColorS10 equipItemBox_kind48LabelMutedBottom;
extern CColorS10 equipItemBox_sortOptionLabelNeutralTop;
extern CColorS10 equipItemBox_sortOptionLabelNeutralBottom;
extern CColorS10 equipItemBox_sortOptionLabelSelectedTop;
extern CColorS10 equipItemBox_sortOptionLabelSelectedBottom;
extern CColorS10 equipItemBox_sortOptionLabelAltTop;
extern CColorS10 equipItemBox_sortOptionLabelAltBottom;

// Same-TU grid helpers used by the equip-slot checks (defined in this .cpp;
// retail plain names). Return u32 (lbz zero-extends; avoids call-site masks).

// Shared item/bdat table id passed as BdatGetU8Direct's group arg by the
// equip-slot checks (same .sbss block as ::cf::CfBdat::spItmWpnListFileData).
// Resource/flag helper: 0 when the named resource id is absent (CQuestLog).
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Item-kind -> display-count probe (calcEIBCountKey's default band).

#include "kyoshin/CErrMes.hpp"
// Layout text bind (code_80135FDC unit): (layout, pane name, text, 0).
// Page-slot word-table accessor used by the grid-cursor scans.
#include "kyoshin/CItemBoxGridApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"

// Small-data global read by getEIBNameKey (item-impl table id, .sbss).

// .sdata2 float constants used by the grid page-count math (rebuildEIBGridPage).

// CfMove enum-list holder helpers (retail plain names; sibling decls in
// CItemBoxGrid.hpp / CfObjectImplMove.hpp).
// Real declaration of getCfObjectPc (defined in cf/object/CfObjectObj.cpp).
// Forward declarations avoid pulling CfObjectMove.hpp's abstract-class
// declarations into this unit's headers.
namespace cf { class CfObjectMove; class CfObjectPc; }
cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove);
namespace cf { class CfObjectPc; }

// Equipment-slot clear helpers (retail plain names; declared here instead of
// pulling in the big cf/CtrlObjectParam headers).

// Item-count / category-base readers (cf/CItem TU, retail plain names).

// Char-data status lookup (code_8025FB10 TU): tests a flag at obj+0x3534.


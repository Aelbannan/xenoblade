#pragma once

// Real base classes for the retail composite vtable.  Their inline-empty
// destructors keep the derived cleanup list in retail order.
#define IUIWINDOW_INLINE_DTOR
#define IWORK_EVENT_INLINE_DTOR
#define CTTASK_INLINE_DTOR

#include <types.h>
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include <revolution/gx/GXTypes.h>

#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

namespace nw4r {
namespace lyt {
class AnimTransform;
class Layout;
class DrawInfo;
}
}

// name-guess: S10 TEV colour the pane-colour globals are built from. Its
// (r,g,b,a) ctor stores a,b,g,r - the retail __sinit store order, and the
// same body as the out-of-line copy CTitleAHelp keeps (setGXColorS10).
struct CMenuGetItemColor : GXColorS10 {
    CMenuGetItemColor(s16 _r, s16 _g, s16 _b, s16 _a) {
        a = _a;
        b = _b;
        g = _g;
        r = _r;
    }
    CMenuGetItemColor& operator=(const GXColorS10& rhs) {
        GXColorS10::operator=(rhs);
        return *this;
    }
};

class CFileHandle;
class CScn;


class CEventFile;

class CMenuGetItemMulti : public IUIWindow,
                          public IWorkEvent,
                          public IScnRender {
public:
    CMenuGetItemMulti(CScn* scn, u32 item0, u32 item1, u32 item2, u32 item3,
                      u32 argF6, u32 arg201, u8 argSpecial);
    CMenuGetItemMulti(CScn* scn, const CItemFour& items);
    virtual ~CMenuGetItemMulti();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEvent);

    void SetCursorToSelection();
    void FitPanes();
    void RefreshList();
    void ShowDetail(int arg2, CItemExt* arg3);
    void ClearRanks();
    void ShowEquipped(int arg2, CItemExt* arg3);
    void ShowEntryDetailPanes(int arg2, CItemExt* arg3);
    void ShowItemRank(int arg2, CItemExt* arg3);
    void ShowIdCategoryPanes(int arg2);
    void FillEntryRankPane(CItemExt* arg3);
    void ShowCat13(int arg2);
    void FillRankSlots(int arg2, CItemExt* arg3);
    void HandlePad();
    void PruneEntries();
    void HandleWindowPadAuto();
    void HandleWindowPadOnce();

    // IUIWindow (+0x00..+0x6B), IWorkEvent (+0x6C) and IScnRender (+0x70)
    // are real bases; MWCC emits their vptrs and the composite vtable.
    CScn* mScn;                              // +0x74
    UnkClass_8045F564 mRegion;               // +0x78 real sub-object (implicit ctor/dtor)
    nw4r::lyt::AnimTransform* mAnim;         // +0x88
    // Four separate ids (not an array): the ctor's mem-initializer list
    // stores them before mItems is built (retail +0xE0..+0xEC).
    u32 mInitialItem0;                       // +0x8C
    u32 mInitialItem1;                       // +0x90
    u32 mInitialItem2;                       // +0x94
    u32 mInitialItem3;                       // +0x98
    int mVisibleItemCount;                   // +0x9C
    CItemFour mItems;                        // +0xA0 (count at +0x170)
    CCur18 mCursor;                          // +0x174
    CSysWin mSystemWindow;                   // +0x18C
    u8 mMaxVisibleItems;                     // +0x1C8
    u8 mHasSpecialItem;                      // +0x1C9
    bool mPaneVisible[6];                    // +0x1CA
    CItemExt* mVisibleEntries[6]; // +0x1D0
    u16 mVisibleItemIds[6];                  // +0x1E8
    u8 mWindowPaneIndex;  // name-guess: +0x1F4 selected CSysWin pane (0/1); passed to CSysWin::getPaneScreenPos, left/right wraps it in the window pad handlers
    u8 mConfirmPending;   // name-guess: +0x1F5 set by HandleWindowPadOnce up-branch when pane index is 0; Move case 7 consumes it to queue the pause item menu
    u8 mHasItemData;      // name-guess: +0x1F6 ctor arg; Init/Term test it alongside mItems.mCount for the presentation-flag set/counter increment
    u8 field_1F7;
    u32 mMoveState;       // +0x1F8 Move() per-frame sub-state (switch 0..11)
    u32 field_1FC;
    u8 mPadInputLockout;  // name-guess: +0x200 set in Init when pad held-bits are down; HandlePad returns early until they clear
    u8 mPauseItemMenuFlag;// name-guess: +0x201 ctor arg (second ctor: 1); forwarded as the flag6 arg to CMenuItem::create via CUICfManager_queuePauseItemMenu
    u8 field_202[2];
    CFileHandle* mFileHandle;
    u32 mLoadedFileData;  // name-guess: +0x208 loaded file buffer stolen from mFileHandle in OnFileEvent, freed in Term
    u8 mSlotCursorActive; // name-guess: +0x20C set when A picks the first filled rank slot; gates slot-grid left/right/down navigation in HandlePad
    u8 mSlotCursorRow;    // name-guess: +0x20D rank-slot cursor row (sel / 4)
    u8 mSlotCursorCol;    // name-guess: +0x20E rank-slot cursor column (sel % 4), scanned left/right
    u8 mInitialSpecialItem;// name-guess: +0x20F ctor byte arg (also seeds mHasSpecialItem); re-applied to mHasSpecialItem in RefreshList
    // Item page (ids, positions, rank flags, selection, name text) shared with
    // CItemBoxInfo/CItemBoxLine/CEquipItemBox; its empty inline dtor is the
    // weak copy retail keeps in this TU (us 0x801B4018).
    CItemBoxPage mPage;               // +0x210 (ends at retail sizeof 0x36C)
};

// --- unit imports ---

// Get-item-multi singleton instance pointer (retail SDA symbol).
extern u32 gpItemMultiInstance;

// Currently-loaded item file buffer pointer (released by Term/GetItemMulti_OnFileEvent).
extern u32 gpItemMultiSkillBdat;

// Item-name font pointer (.sbss, read by GetItemMulti_FillEntryRankPane's item-name lookup).

// Pane colour/position defaults (.sbss, written by sinit_801B9FC8).
extern CMenuGetItemColor gItemMultiPaneColor00;
extern CMenuGetItemColor gItemMultiPaneColor01;
extern CMenuGetItemColor gItemMultiPaneColor02;
extern CMenuGetItemColor gItemMultiPaneColor03;
extern CMenuGetItemColor gItemMultiPaneColor04;
extern CMenuGetItemColor gItemMultiPaneColor05;
extern CMenuGetItemColor gItemMultiPaneColor06;
extern CMenuGetItemColor gItemMultiPaneColor07;
extern CMenuGetItemColor gItemMultiPaneColor08;
extern CMenuGetItemColor gItemMultiPaneColor09;
extern CMenuGetItemColor gItemMultiPaneColor0A;
extern CMenuGetItemColor gItemMultiPaneColor0B;
extern CMenuGetItemColor gItemMultiPaneColor0C;
extern CMenuGetItemColor gItemMultiPaneColor0D;

// Global flag word: bit 21 (0x200000) gates the render path (cbRenderBefore)
// and is cleared by Term.
extern u32 gmPauseFlags;


// Item-window font/table pointers (.sbss) used by the category-4/8 item
// handlers (GetItemMulti_ShowEquipped / GetItemMulti_ShowEntryDetailPanes) and GetItemMulti_FillRankSlots.

// Item-table pointer + fallback name-table font pointer used by
// GetItemMulti_ShowIdCategoryPanes's description/rank text lookups (.sbss).

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// Minimal view of the CfGameManager fields Term's action-source teardown
// touches (the full class exposes these offsets as byte arrays).
struct CfGameManagerTermFields {
    u8 _00[0x64];
    u32 actionSourceFlags; // +0x64 action-source flags (bit 8 = active)
    u32 teardownFlags;     // name-guess: +0x68 flags (|= 0x60 on teardown)
    u8 _6C[0x80 - 0x6C];
    u32 actionSourceId;    // +0x80 action-source id slot
};

// C-ABI imports (retail emits these unmangled). The .sbss/.rodata labels each
// interacts with are noted on the decl.
extern "C" void* Bdat_GetTable_AA34();                    // bdat refresh (paired with the lbl_eu_80504A3C fp lookup)
// UnkClass_8045F564's ctor is declared in monolib/lib/UnkClass_8045F564.hpp.

// GetItemMulti_HandlePad); sysWinSwitchKindPane/BFC8 take CSysWin* (declared in CSysWin.hpp).
// Item removal helpers (item sweeps in GetItemMulti_PruneEntries): release an entry
// and notify the item system.
extern "C" void CItemData_lookupOrAlloc(CItemExt* entry, u32 flags);
extern "C" void CItem_thunkAllocRecord(u32 id, u32 flags);
extern "C" void UIWin_BuildFlagBufRec(u32 a, u32 id, u32 b);
// Slot-window name source used by GetItemMulti_HandlePad's A-press open (no args).
// Cursor position + window selection helpers (pad-input handlers).
// cursor visibility setter
// Per-frame system-window/cursor updates (Move's tail after the state switch).
// System-window lifecycle queries used by Move's state machine.
// Item-menu active check (CMenuItem.cpp) and item-created callback (CUICfManager.cpp).
// Defined in CMenuItem.cpp with C++ linkage.
unsigned long ItemMenu_IsPresent();
extern "C" u32 CUICfManager_queuePauseItemMenu(u8 self, u8 arg1, u8 arg2);
// Rank-window geometry helpers (CItemBoxInfo.cpp family).
extern "C" void removeTboxById(u32 obj);             // action-source teardown (Term, after the gmGameFlags clear)
// UI sound effect (retail pre-mangled name).
// Rank-item pane text setter (retail symbol is the C++-mangled name).
// Retail ctor symbol is the unmangled `__ct__CMenuGetItemMulti` (constructs
// the singleton stored in gpItemMultiInstance); 8 reg args + a byte on the stack.
extern "C" u8* __ct__CMenuGetItemMulti(u8* obj, CScn* pScene, u32 a, u32 b, u32 c,
                                       u32 d, u32 e, u32 f, u8 g);

// C++-linkage actor-id lookup; canonical owner is code_800B06A4.hpp.
void* findObjectById(int id);



// Character-record lookup helpers (GetItemMulti_ShowCat13's category-13 display):
// CtrlObjectParam_GetCharEntry fetches the manager object for a slot id, and
// CtrlObjectParam_GetCurrentRowKey reads the character index from it.
// Active-character id read off the slot-manager object
// (GetItemMulti_ShowEquipped's equipped-item window scaling).

// Per-rank slot record returned by the item impl's getSlot (+0x2C): bit 0
// of the +4 word marks the slot filled, bits 4-15 hold the slot item id,
// bits 7-9 the rank index and bits 10-15 a signed rank value.
struct CMenuGetItemRankSlot {
    u8 _00[4];
    u16 bits04;
};

// Category-13 record view: the flag byte (+0xE8) and the two-bit select byte
// (+0xE9) that pick the alternate rank-name string.
struct CMenuGetItemCat13Record {
    u8 _00[0xe8];
    u8 flagE8;
    u8 bitsE9;
};

class CProcess;

// Free functions defined in this TU (real C++ linkage, retail-mangled names).
IUIWindow* GetItemMulti_CreateInstance(CProcess* pParent, CScn* pScene,
                                       u32 a, u32 b, u32 c, u32 d, u32 e,
                                       u32 f, u8 g);
u8* GetItemMulti_CreateSimple(CProcess* pParent, u32 arg2, u32 arg3);

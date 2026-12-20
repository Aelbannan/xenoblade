#pragma once

#include <types.h>
#include <nw4r/math/math_types.h>
#include "kyoshin/CBaseCur.hpp"

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/CSelShopWin.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager.hpp"

class CScn;
class CProcess;

/*
 * Select-shop menu screen object.
 *
 * Real MI class, from the retail composite vtable __vt__15CMenuSelectShop
 * (0x80532550): IUIWindow at +0x00 (0x6C), IWorkEvent at +0x6C and
 * IScnRender at +0x70; the +0x24 / +0xAC sub-vtables and the base list are
 * the compiler's own output.
 *
 *   0x00  IUIWindow base (CTTask<IUIWindow> Move/Draw ptmf hooks at +0x3C/+0x48)
 *   0x6C  IWorkEvent base
 *   0x70  IScnRender base (render-callback subobject)
 *   0x74  CScn* owning scene
 *   0x78  UnkClass_8045F564 memory region
 *   0x88  CSelShopWin shop window widget
 *   0xB0  CCur18 cursor (0x18 bytes)
 *   0xC8  u8 mState
 *   0xCC  u32 mSelIndex (selection index fed to getShopWinPanePos)
 *   0xD0  u32 mShopListId (ctor arg 3; forwarded to the shop-buy menu on confirm)
 * retail sizeof = 0xD4 (what ShopSel_CreateSingleton allocates).
 */
class CMenuSelectShop : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CMenuSelectShop(CScn* scene, u32 id);
    virtual ~CMenuSelectShop();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    // name-guess: mState dispatch helpers called by Move() (memberized from
    // the ShopSel_State* free helpers).
    void State0Show();
    void State1Cursor();
    void State2Input();
    void State3Done();
    CScn* mScene;                   // 0x74
    UnkClass_8045F564 mMemRegion;   // 0x78
    CSelShopWin mSelShop;           // 0x88
    CCur18 mCursor;                 // 0xB0
    u8  mState;                     // 0xC8
    u8  mPadC9[3];                  // 0xC9-0xCB
    u32 mSelIndex;                  // 0xCC
    u32 mShopListId;              // 0xD0 shop-list id (ctor arg 3; passed to CUICfManager_queueShopBuyMenu)

    enum State {
        SHOP_SELECT_STATE_SHOW = 0,
        SHOP_SELECT_STATE_CURSOR = 1,
        SHOP_SELECT_STATE_INPUT = 2,
        SHOP_SELECT_STATE_CLOSING = 3,
        SHOP_SELECT_STATE_CLOSED = 4
    };
};

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim).
// These mirror the declarations used by the sibling menu TUs (CMenuQstCnt,
// CMenuUpdate, CSysWinSelect).


extern "C" void getShopWinPanePos(nw4r::math::VEC3*, CSelShopWin*, int);

// Singleton factory (called from CUIWindowManager).
CMenuSelectShop* ShopSel_CreateSingleton(CProcess* parent, CScn* pScene, u32 id);

// Shop-window widget hooks. Retail keeps these unmangled (C linkage); they take
// the CSelShopWin explicitly. The is-loaded/animation-active queries return an
// int so the caller's `!= 0` emits a plain cmpi (no u8 zero-extend).

// Select-shop singleton pointer (.sbss) cleared by Term.
extern CMenuSelectShop* spCMenuSelectShopInstance;
CMenuSelectShop* ShopSel_GetSingleton();

// Menu/gate and cursor helper imports (retail C-ABI symbols; keep un-mangled).
int ShopBuy_HasInstance();
int MenuShopSellIsCreated();

// Task-game gate helpers. Declared with C linkage because CTaskGame.hpp
// defines a minimal local CLibHbm view that clashes with the full CLibHbm
// pulled in by CSelShopWin.hpp -> monolib/lib.hpp (same scheme as
// CMenuUpdate / CMenuShopBuy). isFlag01Set takes the task-game instance.

// Shop-window close animation hook + select-shop selection actions (retail
// unmangled C-ABI symbols; defined in CSelShopWin/CUICfManager TUs).

// Global data imports (MWCC does not mangle global-scope data names).
extern u32 gmPauseFlags;             // cbRenderBefore gate flag (.sbss)
extern char lbl_eu_80503AE0[];          // memory-region name string (.rodata)

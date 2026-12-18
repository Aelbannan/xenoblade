// Auto-scaffolded catalog TU for kyoshin/menu/CMenuBattleChain
// Replace stubs with high-level C/C++ during decomp.

#include <nw4r/lyt/lyt_drawInfo.h>

// The retail CMenuBattleChain destructor calls __dt__8CProcessFv directly: the
// IUIWindow / CTTask<IUIWindow> / IWorkEvent destructor bodies are inlined into
// this TU (cs. CSysWinBuff / CTalkWindow).
#define IWORK_EVENT_INLINE_DTOR
#define CTTASK_INLINE_DTOR
#define IUIWINDOW_INLINE_DTOR
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/menu/CMenuBattleChain.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <nw4r/lyt/lyt_layout.h>
#include <monolib/work/CProcess.hpp>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/lyt_animation.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"

class IWorkEvent;
class IScnRender;

/*
 * Battle-chain resource names. Retail keeps them in MWCC's string pool as one
 * literal block: the layout/region name first, then the five anim transforms
 * (+0x11/+0x2a/+0x46/+0x64/+0x87/+0xaa) and the pane names at +0xc9..0x133 that
 * applyChainColorScheme indexes by chain type, plus six trailing zeros. That is
 * why the compiler's own "CMenuBattleChain" type-name string sits ahead of it at
 * .rodata:0x80510878 (the address __RTTI__16CMenuBattleChain points at) and the
 * block follows at 0x8051088C.
 */

// Term helpers (retail names; CDeviceVI static + UnkClass member).
namespace CDeviceVI {
void waitForDrawDone();
}

/*
 * CMenuBattleChain::CMenuBattleChain - CProcess base, then the inlined
 * CTTask<IUIWindow> / IUIWindow base constructors (base vptr, null Move/Draw
 * pmf hooks, layout/state fields), the composite and sub-vptrs, the embedded
 * layout-build region and the animation/state tail. The chain-type byte lands
 * at +0x9D.
 */
CMenuBattleChain::CMenuBattleChain(CScn* parent, u8 arg)
    : mScn(parent), mRegion(), mAnim0(0), mAnim1(0), mAnim2(0), mAnim3(0),
      mAnim4(0), mField9C(CMenuBattleChain::CHAIN_MENU_STATE_START), mField9D(arg), mField9E(0) {}

/*
 * Complete-object destructor. The embedded layout-build region is destroyed
 * (flags -1), then the CProcess base guarded by the nested double null-check
 * (an MWCC D2-inlined-into-D1 artifact; the IUIWindow / CTTask<IUIWindow> /
 * IWorkEvent base dtors are the inline-empty variants selected by the macros
 * at the top of this file), then the deleting path calls operator delete.
 * Same shape as ~CTalkWindow / ~CSysWinSave.
 */
CMenuBattleChain::~CMenuBattleChain() {}

/*
 * Build the battle-chain menu: allocate a 0x4000 scratch region from MEM2,
 * load the layout + five anim transforms from the arc, bind the font onto the
 * root pane, bind and play the first anim, register the IScnRender callback
 * at +0x70 on the owning scene and release the region (the Class_8045F858
 * guard destructs at scope end, after validateHeap).
 */
void CMenuBattleChain::Init() {
    mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
    mRegion.createRegion(mem2, 0x4000, "CMenuBattleChain", 0);
    Class_8045F858 regionGuard(&mRegion);

    buildLayout(&mLayout, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnim0, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnim1, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_glow.brlan");
    bindLayoutAnimTransform(mLayout, &mAnim2, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_chang_out.brlan");
    bindLayoutAnimTransform(mLayout, &mAnim3, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_change_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnim4, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_break.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    ApplyFontToTxtPanes(rootPane, (const nw4r::ut::Font*)getPackedFont());

    // Retail emits two consecutive UnbindAllAnimation dispatches on mLayout
    // here, before the first BindAnimation / SetAnimationEnable pair.
    mLayout->UnbindAllAnimation();
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnim0);
    mLayout->SetAnimationEnable(mAnim0, true);
    mLayout->Animate(0);

    mField67 = 0;

    mScn->addRenderCB(this, 0xa, 0);

    mRegion.validateHeap();
}

void CMenuBattleChain::Term() {
    CDeviceVI::waitForDrawDone();
    mScn->removeRenderCB(this);
    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }
    mRegion.deleteRegion();
CMenuBattleChain::sInstance = 0;
}

void CMenuBattleChain::Move() {
    // Skip while the game task is busy or the render-before flag is set.
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000)) {
        return;
    }
    if (IsMenuState621F0() == 0) {
        return;
    }
    switch (mField9C) {
    case CMenuBattleChain::CHAIN_MENU_STATE_START:
        // Start of the chain: reset the frame counter and play anim0.
        mField9C = CMenuBattleChain::CHAIN_MENU_STATE_ANIM0_ADVANCE;
        mField9E = 0;
        mAnim0->SetFrame(lbl_eu_80668CB0);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnim0);
        mLayout->SetAnimationEnable(mAnim0, true);
        mLayout->Animate(0);
        tickChainCounter(this);
        applyChainColorScheme(this);
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_ANIM0_ADVANCE:
        if (advanceAnimTransform(mAnim0, lbl_eu_80668CB4) != 0) {
            mField9C = CMenuBattleChain::CHAIN_MENU_STATE_ANIM1_ADVANCE;
            mAnim1->SetFrame(lbl_eu_80668CB0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnim1);
            mLayout->SetAnimationEnable(mAnim1, true);
            mLayout->Animate(0);
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_ANIM1_ADVANCE:
        if (advanceAnimTransform(mAnim1, lbl_eu_80668CB4) != 0) {
            mField9C = CMenuBattleChain::CHAIN_MENU_STATE_IDLE;
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_IDLE:
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_CHANGE_IN:
        if (advanceAnimTransform(mAnim2, lbl_eu_80668CB4) != 0) {
            mField9C = CMenuBattleChain::CHAIN_MENU_STATE_CHANGE_OUT;
            mAnim3->SetFrame(lbl_eu_80668CB0);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnim3);
            mLayout->SetAnimationEnable(mAnim3, true);
            mLayout->Animate(0);
            tickChainCounter(this);
            applyChainColorScheme(this);
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_CHANGE_OUT:
        if (advanceAnimTransform(mAnim3, lbl_eu_80668CB4) != 0) {
            mField9C = CMenuBattleChain::CHAIN_MENU_STATE_IDLE;
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_ANIM4_ADVANCE:
        if (advanceAnimTransform(mAnim4, lbl_eu_80668CB4) != 0) {
            mField9C = CMenuBattleChain::CHAIN_MENU_STATE_START;
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_CANCEL_REWIND:
        if (AnimRewindFrame(mAnim0, lbl_eu_80668CB4) != 0) {
            mField9C = CMenuBattleChain::CHAIN_MENU_STATE_FINISHED;
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_FINISHED:
        mField64 = 1;
        break;
    }
    mLayout->Animate(0);
}

void CMenuBattleChain::cbRenderBefore(CScn*) {
    // Gate: skip when the task game is busy or the global mode bit (0x200000)
    // is set.
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000)) {
        return;
    }
    if (IsMenuState621F0() == 0) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mLayout, &drawInfo, 0, 1);
}

/*
 * Create or update the battle-chain menu singleton. If it already exists,
 * switch its chain type and return null; otherwise allocate 0xa0 bytes from
 * the work heap, construct the menu and register it under the parent process.
 */
// (memberized: switchChainType -> CMenuBattleChain::switchChainType; declaration moved into class CMenuBattleChain)
CMenuBattleChain* createBattleChainMenu(CProcess* parent, CScn* scene, u8 chainType) {
if (CMenuBattleChain::sInstance != NULL) {
        CMenuBattleChain::sInstance->switchChainType(chainType);
        return NULL;
    }
    u32 heap = CWorkThreadSystem::getWorkMem();
    // Retail keeps obj live in r3 by chaining the ctor's `this` return
    // through the null-check, avoiding a fourth callee-saved register.
    CMenuBattleChain* obj = new (heap)
        CMenuBattleChain(scene, chainType);
    // Retail keeps obj live in r3 across the singleton store so Regist is
    // called directly on it; the global is re-read only for the return value.
CMenuBattleChain::sInstance = obj;
    ((CProcess*)obj)->Regist(parent, false);
return CMenuBattleChain::sInstance;
}

/*
 * Per-frame hook: if the singleton is live, switch to chain mode 7 and bind /
 * play the first anim transform on the layout.
 */
void requestCancelChain() {
CMenuBattleChain* menu = CMenuBattleChain::sInstance;
    if (menu != NULL) {
        menu->mField9C = CMenuBattleChain::CHAIN_MENU_STATE_CANCEL_REWIND;
        menu->mLayout->UnbindAllAnimation();
        menu->mLayout->BindAnimation(menu->mAnim0);
        menu->mLayout->SetAnimationEnable(menu->mAnim0, true);
        menu->mLayout->Animate(0);
    }
}

/*
 * Switch the displayed chain type. If the requested type equals the current
 * one (or either is 8), replay the second anim transform; otherwise switch to
 * the fourth. The new type is stored back at +0x9D.
 */
void CMenuBattleChain::switchChainType(u8 arg) {
    if (this->mField9D == arg) {
        this->mField9C = CMenuBattleChain::CHAIN_MENU_STATE_CHANGE_IN;
        this->mAnim2->SetFrame(lbl_eu_80668CB0);
        this->mLayout->UnbindAllAnimation();
        this->mLayout->BindAnimation(this->mAnim2);
        this->mLayout->SetAnimationEnable(this->mAnim2, true);
        this->mLayout->Animate(0);
    } else if (this->mField9D == CMenuBattleChain::CHAIN_MENU_TYPE_8 ||
               arg == CMenuBattleChain::CHAIN_MENU_TYPE_8) {
        this->mField9C = CMenuBattleChain::CHAIN_MENU_STATE_CHANGE_IN;
        this->mAnim2->SetFrame(lbl_eu_80668CB0);
        this->mLayout->UnbindAllAnimation();
        this->mLayout->BindAnimation(this->mAnim2);
        this->mLayout->SetAnimationEnable(this->mAnim2, true);
        this->mLayout->Animate(0);
    } else {
        this->mField9C = CMenuBattleChain::CHAIN_MENU_STATE_ANIM4_ADVANCE;
        this->mAnim4->SetFrame(lbl_eu_80668CB0);
        this->mLayout->UnbindAllAnimation();
        this->mLayout->BindAnimation(this->mAnim4);
        this->mLayout->SetAnimationEnable(this->mAnim4, true);
        this->mLayout->Animate(0);
    }
    this->mField9D = arg;
}

/*
 * Apply the battle-chain colour scheme for chain type +0x9D: set the chain
 * title colour pair, three fixed pane colours, the progress gauge position,
 * the gauge colour pair and the four bar colour pairs (all pane names live
 * in the lbl_eu_8051088C name table at +0xc9..0x133). Type 0 has no scheme.
 */
void applyChainColorScheme(CMenuBattleChain* menu) {
    switch (menu->mField9D) {
    case CMenuBattleChain::CHAIN_MENU_TYPE_0:
        break;
    case CMenuBattleChain::CHAIN_MENU_TYPE_1: {
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic", &chainIconColorT1A, &chainIconColorT1B);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain00", -1, chainVtxColorT1);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain01", -1, chainVtxColorT1);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain02", -1, chainVtxColorT1);
        PaneSetColorFieldPair(menu->mLayout, "txt_num", chainTextWhiteT1, chainTextColorT1);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic_gl", &chainIconGlossColorT1A, &chainIconGlossColorT1B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain00_gl", &chainBarColorT1A, &chainBarColorT1B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain01_gl", &chainBarColorT1A, &chainBarColorT1B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain02_gl", &chainBarColorT1A, &chainBarColorT1B);
        PaneMatSetTevColorsByName(menu->mLayout, "txt_num_gl", &chainBarColorT1A, &chainBarColorT1B);
        break;
    }
    case CMenuBattleChain::CHAIN_MENU_TYPE_2: {
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic", &chainIconColorT2A, &chainIconColorT2B);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain00", -1, chainVtxColorT2);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain01", -1, chainVtxColorT2);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain02", -1, chainVtxColorT2);
        PaneSetColorFieldPair(menu->mLayout, "txt_num", chainTextWhiteT2, chainTextColorT2);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic_gl", &chainIconGlossColorT2A, &chainIconGlossColorT2B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain00_gl", &chainBarColorT2A, &chainBarColorT2B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain01_gl", &chainBarColorT2A, &chainBarColorT2B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain02_gl", &chainBarColorT2A, &chainBarColorT2B);
        PaneMatSetTevColorsByName(menu->mLayout, "txt_num_gl", &chainBarColorT2A, &chainBarColorT2B);
        break;
    }
    case CMenuBattleChain::CHAIN_MENU_TYPE_3: {
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic", &chainIconColorT3A, &chainIconColorT3B);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain00", -1, chainVtxColorT3);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain01", -1, chainVtxColorT3);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain02", -1, chainVtxColorT3);
        PaneSetColorFieldPair(menu->mLayout, "txt_num", chainTextWhiteT3, chainTextColorT3);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic_gl", &chainIconGlossColorT3A, &chainIconGlossColorT3B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain00_gl", &chainBarColorT3A, &chainBarColorT3B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain01_gl", &chainBarColorT3A, &chainBarColorT3B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain02_gl", &chainBarColorT3A, &chainBarColorT3B);
        PaneMatSetTevColorsByName(menu->mLayout, "txt_num_gl", &chainBarColorT3A, &chainBarColorT3B);
        break;
    }
    case CMenuBattleChain::CHAIN_MENU_TYPE_4: {
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic", &chainIconColorT4A, &chainIconColorT4B);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain00", -1, chainVtxColorT4);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain01", -1, chainVtxColorT4);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain02", -1, chainVtxColorT4);
        PaneSetColorFieldPair(menu->mLayout, "txt_num", chainTextWhiteT4, chainTextColorT4);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic_gl", &chainIconGlossColorT4A, &chainIconGlossColorT4B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain00_gl", &chainBarColorT4A, &chainBarColorT4B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain01_gl", &chainBarColorT4A, &chainBarColorT4B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain02_gl", &chainBarColorT4A, &chainBarColorT4B);
        PaneMatSetTevColorsByName(menu->mLayout, "txt_num_gl", &chainBarColorT4A, &chainBarColorT4B);
        break;
    }
    case CMenuBattleChain::CHAIN_MENU_TYPE_5: {
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic", &chainIconColorT5A, &chainIconColorT5B);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain00", -1, chainVtxColorT5);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain01", -1, chainVtxColorT5);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain02", -1, chainVtxColorT5);
        PaneSetColorFieldPair(menu->mLayout, "txt_num", chainTextWhiteT5, chainTextColorT5);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic_gl", &chainIconGlossColorT5A, &chainIconGlossColorT5B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain00_gl", &chainBarColorT5A, &chainBarColorT5B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain01_gl", &chainBarColorT5A, &chainBarColorT5B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain02_gl", &chainBarColorT5A, &chainBarColorT5B);
        PaneMatSetTevColorsByName(menu->mLayout, "txt_num_gl", &chainBarColorT5A, &chainBarColorT5B);
        break;
    }
    case CMenuBattleChain::CHAIN_MENU_TYPE_6: {
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic", &chainIconColorT6A, &chainIconColorT6B);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain00", -1, chainVtxColorT6);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain01", -1, chainVtxColorT6);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain02", -1, chainVtxColorT6);
        PaneSetColorFieldPair(menu->mLayout, "txt_num", chainTextWhiteT6, chainTextColorT6);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic_gl", &chainIconGlossColorT6A, &chainIconGlossColorT6B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain00_gl", &chainBarColorT6A, &chainBarColorT6B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain01_gl", &chainBarColorT6A, &chainBarColorT6B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain02_gl", &chainBarColorT6A, &chainBarColorT6B);
        PaneMatSetTevColorsByName(menu->mLayout, "txt_num_gl", &chainBarColorT6A, &chainBarColorT6B);
        break;
    }
    case CMenuBattleChain::CHAIN_MENU_TYPE_7: {
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic", &chainIconColorT7A, &chainIconColorT7B);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain00", -1, chainVtxColorT7);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain01", -1, chainVtxColorT7);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain02", -1, chainVtxColorT7);
        PaneSetColorFieldPair(menu->mLayout, "txt_num", chainTextWhiteT7, chainTextColorT7);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic_gl", &chainIconGlossColorT7A, &chainIconGlossColorT7B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain00_gl", &chainBarColorT7A, &chainBarColorT7B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain01_gl", &chainBarColorT7A, &chainBarColorT7B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain02_gl", &chainBarColorT7A, &chainBarColorT7B);
        PaneMatSetTevColorsByName(menu->mLayout, "txt_num_gl", &chainBarColorT7A, &chainBarColorT7B);
        break;
    }
    case CMenuBattleChain::CHAIN_MENU_TYPE_8: {
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic", &chainIconColorT8A, &chainIconColorT8B);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain00", -1, chainVtxColorT8);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain01", -1, chainVtxColorT8);
        PaneSetVtxColorPairsByName(menu->mLayout, "pic_chain02", -1, chainVtxColorT8);
        PaneSetColorFieldPair(menu->mLayout, "txt_num", chainTextWhiteT8, chainTextColorT8);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_ic_gl", &chainIconGlossColorT8A, &chainIconGlossColorT8B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain00_gl", &chainBarColorT8A, &chainBarColorT8B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain01_gl", &chainBarColorT8A, &chainBarColorT8B);
        PaneMatSetTevColorsByName(menu->mLayout, "pic_chain02_gl", &chainBarColorT8A, &chainBarColorT8B);
        PaneMatSetTevColorsByName(menu->mLayout, "txt_num_gl", &chainBarColorT8A, &chainBarColorT8B);
        break;
    }
    }
}

/*
 * Chain-frame counter: bump the +0x9E counter each call. While the counter is
 * below 5, show the "progress" panes; once it reaches 5, clamp it and show the
 * "done" panes instead. Pane visibility is bit 0 of the byte at +0xBB.
 */
void tickChainCounter(CMenuBattleChain* menu) {
    u8 count = menu->mField9E + 1;
    menu->mField9E = count;
    if (count >= 5) {
        menu->mField9E = 5;
        menu->mLayout->GetRootPane()->FindPaneByName("pic_chain01", true)->SetVisible(false);
        menu->mLayout->GetRootPane()->FindPaneByName("pic_chain02", true)->SetVisible(true);
        menu->mLayout->GetRootPane()->FindPaneByName("txt_num", true)->SetVisible(false);
        menu->mLayout->GetRootPane()->FindPaneByName("pic_chain01_gl", true)->SetVisible(false);
        menu->mLayout->GetRootPane()->FindPaneByName("pic_chain02_gl", true)->SetVisible(true);
        menu->mLayout->GetRootPane()->FindPaneByName("txt_num_gl", true)->SetVisible(false);
    } else {
        menu->mLayout->GetRootPane()->FindPaneByName("pic_chain01", true)->SetVisible(true);
        menu->mLayout->GetRootPane()->FindPaneByName("pic_chain02", true)->SetVisible(false);
        menu->mLayout->GetRootPane()->FindPaneByName("txt_num", true)->SetVisible(true);
        menu->mLayout->GetRootPane()->FindPaneByName("pic_chain01_gl", true)->SetVisible(true);
        menu->mLayout->GetRootPane()->FindPaneByName("pic_chain02_gl", true)->SetVisible(false);
        menu->mLayout->GetRootPane()->FindPaneByName("txt_num_gl", true)->SetVisible(true);
        setLayoutTextBoxNumber(menu->mLayout, "txt_num", menu->mField9E);
        setLayoutTextBoxNumber(menu->mLayout, "txt_num_gl", menu->mField9E);
    }
}

/*
 * Static initializer filling the 48 battle-chain colour records. Written in
 * retail's source order: records in address order, elements stored back-to-
 * front [3][2][1][0] (matches MWCC's register allocation: constants promoted
 * in first-use order 0,0x7f,0xff,0x69,0xf0,0x70,0x32,0xfe,0x0c,0x3a,0x4e,
 * 0x5a,0x1e,0x58; single-use constants re-loaded via r0).
 */
void sinit_802AAF24() {
    chainIconColorT1A.a = 0;
    chainIconColorT1A.b = 0;
    chainIconColorT1A.g = 0;
    chainIconColorT1A.r = 0x7f;
    chainIconColorT1B.a = 0xff;
    chainIconColorT1B.b = 0x69;
    chainIconColorT1B.g = 0x69;
    chainIconColorT1B.r = 0xf0;
    chainIconColorT2A.a = 0;
    chainIconColorT2A.b = 0x70;
    chainIconColorT2A.g = 0;
    chainIconColorT2A.r = 0x32;
    chainIconColorT2B.a = 0xff;
    chainIconColorT2B.b = 0xfe;
    chainIconColorT2B.g = 0x64;
    chainIconColorT2B.r = 0x8a;
    chainIconColorT3A.a = 0;
    chainIconColorT3A.b = 0x0c;
    chainIconColorT3A.g = 0x3a;
    chainIconColorT3A.r = 0;
    chainIconColorT3B.a = 0xff;
    chainIconColorT3B.b = 0x2a;
    chainIconColorT3B.g = 0xba;
    chainIconColorT3B.r = 0x48;
    chainIconColorT4A.a = 0;
    chainIconColorT4A.b = 0;
    chainIconColorT4A.g = 0x4e;
    chainIconColorT4A.r = 0x5a;
    chainIconColorT4B.a = 0xff;
    chainIconColorT4B.b = 0x40;
    chainIconColorT4B.g = 0xdc;
    chainIconColorT4B.r = 0xf0;
    chainIconColorT5A.a = 0;
    chainIconColorT5A.b = 0;
    chainIconColorT5A.g = 0x1e;
    chainIconColorT5A.r = 0x58;
    chainIconColorT5B.a = 0xff;
    chainIconColorT5B.b = 0x2d;
    chainIconColorT5B.g = 0x7f;
    chainIconColorT5B.r = 0xea;
    chainIconColorT6A.a = 0;
    chainIconColorT6A.b = 0xa2;
    chainIconColorT6A.g = 0x3b;
    chainIconColorT6A.r = 0x0c;
    chainIconColorT6B.a = 0xff;
    chainIconColorT6B.b = 0xf2;
    chainIconColorT6B.g = 0x97;
    chainIconColorT6B.r = 0x4d;
    chainIconColorT7A.a = 0;
    chainIconColorT7A.b = 0x4c;
    chainIconColorT7A.g = 0;
    chainIconColorT7A.r = 0x5a;
    chainIconColorT7B.a = 0xff;
    chainIconColorT7B.b = 0xde;
    chainIconColorT7B.g = 0x72;
    chainIconColorT7B.r = 0xe6;
    chainIconColorT8A.a = 0;
    chainIconColorT8A.b = 0x46;
    chainIconColorT8A.g = 0x46;
    chainIconColorT8A.r = 0x46;
    chainIconColorT8B.a = 0xff;
    chainIconColorT8B.b = 0xf0;
    chainIconColorT8B.g = 0xf0;
    chainIconColorT8B.r = 0xf0;
    chainIconGlossColorT1A.a = 0;
    chainIconGlossColorT1A.b = 0;
    chainIconGlossColorT1A.g = 0;
    chainIconGlossColorT1A.r = 0x7f;
    chainIconGlossColorT1B.a = 0xff;
    chainIconGlossColorT1B.b = 0x69;
    chainIconGlossColorT1B.g = 0x69;
    chainIconGlossColorT1B.r = 0xf0;
    chainIconGlossColorT2A.a = 0;
    chainIconGlossColorT2A.b = 0x70;
    chainIconGlossColorT2A.g = 0;
    chainIconGlossColorT2A.r = 0x32;
    chainIconGlossColorT2B.a = 0xff;
    chainIconGlossColorT2B.b = 0xfe;
    chainIconGlossColorT2B.g = 0x64;
    chainIconGlossColorT2B.r = 0x8a;
    chainIconGlossColorT3A.a = 0;
    chainIconGlossColorT3A.b = 0x0c;
    chainIconGlossColorT3A.g = 0x3a;
    chainIconGlossColorT3A.r = 0;
    chainIconGlossColorT3B.a = 0xff;
    chainIconGlossColorT3B.b = 0x2a;
    chainIconGlossColorT3B.g = 0xba;
    chainIconGlossColorT3B.r = 0x48;
    chainIconGlossColorT4A.a = 0;
    chainIconGlossColorT4A.b = 0;
    chainIconGlossColorT4A.g = 0x4e;
    chainIconGlossColorT4A.r = 0x5a;
    chainIconGlossColorT4B.a = 0xff;
    chainIconGlossColorT4B.b = 0x40;
    chainIconGlossColorT4B.g = 0xdc;
    chainIconGlossColorT4B.r = 0xf0;
    chainIconGlossColorT5A.a = 0;
    chainIconGlossColorT5A.b = 0;
    chainIconGlossColorT5A.g = 0x1e;
    chainIconGlossColorT5A.r = 0x58;
    chainIconGlossColorT5B.a = 0xff;
    chainIconGlossColorT5B.b = 0x2d;
    chainIconGlossColorT5B.g = 0x7f;
    chainIconGlossColorT5B.r = 0xea;
    chainIconGlossColorT6A.a = 0;
    chainIconGlossColorT6A.b = 0xa2;
    chainIconGlossColorT6A.g = 0x3b;
    chainIconGlossColorT6A.r = 0x0c;
    chainIconGlossColorT6B.a = 0xff;
    chainIconGlossColorT6B.b = 0xf2;
    chainIconGlossColorT6B.g = 0x97;
    chainIconGlossColorT6B.r = 0x4d;
    chainIconGlossColorT7A.a = 0;
    chainIconGlossColorT7A.b = 0x4c;
    chainIconGlossColorT7A.g = 0;
    chainIconGlossColorT7A.r = 0x5a;
    chainIconGlossColorT7B.a = 0xff;
    chainIconGlossColorT7B.b = 0xde;
    chainIconGlossColorT7B.g = 0x72;
    chainIconGlossColorT7B.r = 0xe6;
    chainIconGlossColorT8A.a = 0;
    chainIconGlossColorT8A.b = 0x46;
    chainIconGlossColorT8A.g = 0x46;
    chainIconGlossColorT8A.r = 0x46;
    chainIconGlossColorT8B.a = 0xff;
    chainIconGlossColorT8B.b = 0xf0;
    chainIconGlossColorT8B.g = 0xf0;
    chainIconGlossColorT8B.r = 0xf0;
    chainBarColorT1A.a = 0;
    chainBarColorT1A.b = 0;
    chainBarColorT1A.g = 0;
    chainBarColorT1A.r = 0x7f;
    chainBarColorT1B.a = 0xff;
    chainBarColorT1B.b = 0xff;
    chainBarColorT1B.g = 0xff;
    chainBarColorT1B.r = 0xff;
    chainBarColorT2A.a = 0;
    chainBarColorT2A.b = 0x70;
    chainBarColorT2A.g = 0;
    chainBarColorT2A.r = 0x32;
    chainBarColorT2B.a = 0xff;
    chainBarColorT2B.b = 0xff;
    chainBarColorT2B.g = 0xff;
    chainBarColorT2B.r = 0xff;
    chainBarColorT3A.a = 0;
    chainBarColorT3A.b = 0x0c;
    chainBarColorT3A.g = 0x3a;
    chainBarColorT3A.r = 0;
    chainBarColorT3B.a = 0xff;
    chainBarColorT3B.b = 0xff;
    chainBarColorT3B.g = 0xff;
    chainBarColorT3B.r = 0xff;
    chainBarColorT4A.a = 0;
    chainBarColorT4A.b = 0;
    chainBarColorT4A.g = 0x4e;
    chainBarColorT4A.r = 0x5a;
    chainBarColorT4B.a = 0xff;
    chainBarColorT4B.b = 0xff;
    chainBarColorT4B.g = 0xff;
    chainBarColorT4B.r = 0xff;
    chainBarColorT5A.a = 0;
    chainBarColorT5A.b = 0;
    chainBarColorT5A.g = 0x1e;
    chainBarColorT5A.r = 0x58;
    chainBarColorT5B.a = 0xff;
    chainBarColorT5B.b = 0xff;
    chainBarColorT5B.g = 0xff;
    chainBarColorT5B.r = 0xff;
    chainBarColorT6A.a = 0;
    chainBarColorT6A.b = 0xa2;
    chainBarColorT6A.g = 0x3b;
    chainBarColorT6A.r = 0x0c;
    chainBarColorT6B.a = 0xff;
    chainBarColorT6B.b = 0xff;
    chainBarColorT6B.g = 0xff;
    chainBarColorT6B.r = 0xff;
    chainBarColorT7A.a = 0;
    chainBarColorT7A.b = 0x4c;
    chainBarColorT7A.g = 0;
    chainBarColorT7A.r = 0x5a;
    chainBarColorT7B.a = 0xff;
    chainBarColorT7B.b = 0xff;
    chainBarColorT7B.g = 0xff;
    chainBarColorT7B.r = 0xff;
    chainBarColorT8A.a = 0;
    chainBarColorT8A.b = 0x46;
    chainBarColorT8A.g = 0x46;
    chainBarColorT8A.r = 0x46;
    chainBarColorT8B.a = 0xff;
    chainBarColorT8B.b = 0xff;
    chainBarColorT8B.g = 0xff;
    chainBarColorT8B.r = 0xff;
}

// Battle-chain singleton instance (retail .sbss head slot;
// the 48 colour records follow it, matching the split range
// 0x80664A60-0x80664BE8).
CMenuBattleChain* CMenuBattleChain::sInstance;
// --- hard-symbol stubs (scaffold_hard_symbols) ---
// Battle-chain pane colour records (zero-init .sbss; values filled at startup
// by sinit_802AAF24). Pairs are consumed by applyChainColorScheme per chain type.
GXColorS10 chainIconColorT1A;
GXColorS10 chainIconColorT1B;
GXColorS10 chainIconColorT2A;
GXColorS10 chainIconColorT2B;
GXColorS10 chainIconColorT3A;
GXColorS10 chainIconColorT3B;
GXColorS10 chainIconColorT4A;
GXColorS10 chainIconColorT4B;
GXColorS10 chainIconColorT5A;
GXColorS10 chainIconColorT5B;
GXColorS10 chainIconColorT6A;
GXColorS10 chainIconColorT6B;
GXColorS10 chainIconColorT7A;
GXColorS10 chainIconColorT7B;
GXColorS10 chainIconColorT8A;
GXColorS10 chainIconColorT8B;
GXColorS10 chainIconGlossColorT1A;
GXColorS10 chainIconGlossColorT1B;
GXColorS10 chainIconGlossColorT2A;
GXColorS10 chainIconGlossColorT2B;
GXColorS10 chainIconGlossColorT3A;
GXColorS10 chainIconGlossColorT3B;
GXColorS10 chainIconGlossColorT4A;
GXColorS10 chainIconGlossColorT4B;
GXColorS10 chainIconGlossColorT5A;
GXColorS10 chainIconGlossColorT5B;
GXColorS10 chainIconGlossColorT6A;
GXColorS10 chainIconGlossColorT6B;
GXColorS10 chainIconGlossColorT7A;
GXColorS10 chainIconGlossColorT7B;
GXColorS10 chainIconGlossColorT8A;
GXColorS10 chainIconGlossColorT8B;
GXColorS10 chainBarColorT1A;
GXColorS10 chainBarColorT1B;
GXColorS10 chainBarColorT2A;
GXColorS10 chainBarColorT2B;
GXColorS10 chainBarColorT3A;
GXColorS10 chainBarColorT3B;
GXColorS10 chainBarColorT4A;
GXColorS10 chainBarColorT4B;
GXColorS10 chainBarColorT5A;
GXColorS10 chainBarColorT5B;
GXColorS10 chainBarColorT6A;
GXColorS10 chainBarColorT6B;
GXColorS10 chainBarColorT7A;
GXColorS10 chainBarColorT7B;
GXColorS10 chainBarColorT8A;
GXColorS10 chainBarColorT8B;

// (The resource-name block above is the 0x144-byte literal at retail
// .rodata:0x8051088C; the compiler emits it into the string pool.)

// Anim-frame constants (retail .sdata2 pool lbl_eu_80668CB0/B4: 0.0f frame
// reset, 1.0f "finished" threshold). Values verified against the retail
// object (build/us/obj/kyoshin/menu/CMenuBattleChain.o .sdata2).
extern const f32 lbl_eu_80668CB0 = 0.0f;
extern const f32 lbl_eu_80668CB4 = 1.0f;

// Chain-type colour/position constants (retail .sdata chainVtxColorT1..DCC).
// Values verified against the retail object
// (build/us/obj/kyoshin/menu/CMenuBattleChain.o .sdata): slots 0x70-0x8C
// are the eight per-type colours, slots 0x90-0xCC repeat them as
// (white, colour) pairs consumed by PaneSetColorFieldPair.
u32 chainVtxColorT1 = 0xF06969FF;
u32 chainVtxColorT2 = 0x8A64FEFF;
u32 chainVtxColorT3 = 0x48BA2AFF;
u32 chainVtxColorT4 = 0xF0DC40FF;
u32 chainVtxColorT5 = 0xEA7F2DFF;
u32 chainVtxColorT6 = 0x4D97F2FF;
u32 chainVtxColorT7 = 0xE672DEFF;
u32 chainVtxColorT8 = 0xA0A0A0FF;
u32 chainTextWhiteT1 = 0xF0F0F0FF;
u32 chainTextColorT1 = 0xF06969FF;
u32 chainTextWhiteT2 = 0xF0F0F0FF;
u32 chainTextColorT2 = 0x8A64FEFF;
u32 chainTextWhiteT3 = 0xF0F0F0FF;
u32 chainTextColorT3 = 0x48BA2AFF;
u32 chainTextWhiteT4 = 0xF0F0F0FF;
u32 chainTextColorT4 = 0xF0DC40FF;
u32 chainTextWhiteT5 = 0xF0F0F0FF;
u32 chainTextColorT5 = 0xEA7F2DFF;
u32 chainTextWhiteT6 = 0xF0F0F0FF;
u32 chainTextColorT6 = 0x4D97F2FF;
u32 chainTextWhiteT7 = 0xF0F0F0FF;
u32 chainTextColorT7 = 0xE672DEFF;
u32 chainTextWhiteT8 = 0xF0F0F0FF;
u32 chainTextColorT8 = 0xA0A0A0FF;


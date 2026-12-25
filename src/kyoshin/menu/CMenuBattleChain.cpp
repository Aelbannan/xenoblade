// Auto-scaffolded catalog TU for kyoshin/menu/CMenuBattleChain
// Replace stubs with high-level C/C++ during decomp.

#include <nw4r/lyt/lyt_drawInfo.h>

// The retail CMenuBattleChain destructor calls __dt__8CProcessFv directly: the
// IUIWindow / CTTask<IUIWindow> / IWorkEvent destructor bodies are inlined into
// this TU (cs. CSysWinBuff / CTalkWindow).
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
    : mScn(parent), mRegion(), mAnimIn(0), mAnimGlow(0), mAnimChangeOut(0), mAnimChangeIn(0),
      mAnimBreak(0), mState(CMenuBattleChain::CHAIN_MENU_STATE_START), mChainType(arg), mCount(0) {}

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
 * at +0x70 on the owning scene and release the region (the CLayoutRegionScope
 * guard destructs at scope end, after validateHeap).
 */
void CMenuBattleChain::Init() {
    mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
    mRegion.createRegion(mem2, 0x4000, "CMenuBattleChain", 0);
    CLayoutRegionScope regionGuard(&mRegion);

    buildLayout(&mLayout, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimGlow, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_glow.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimChangeOut, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_chang_out.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimChangeIn, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_change_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimBreak, CUICfManager_getArcResourceAccessor(), "mf70_cf54_sideinfo_break.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    ApplyFontToTxtPanes(rootPane, (const nw4r::ut::Font*)getBattleFont01());

    // Retail emits two consecutive UnbindAllAnimation dispatches on mLayout
    // here, before the first BindAnimation / SetAnimationEnable pair.
    mLayout->UnbindAllAnimation();
    mLayout->UnbindAllAnimation();
    mLayout->BindAnimation(mAnimIn);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mLayout->Animate(0);

    mIsBlocking = 0;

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
    if (isMenuEnabled() == 0) {
        return;
    }
    switch (mState) {
    case CMenuBattleChain::CHAIN_MENU_STATE_START:
        // Start of the chain: reset the frame counter and play anim0.
        mState = CMenuBattleChain::CHAIN_MENU_STATE_IN;
        mCount = 0;
        mAnimIn->SetFrame(0.0f);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimIn);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mLayout->Animate(0);
        tickChainCounter(this);
        applyChainColorScheme(this);
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_IN:
        if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
            mState = CMenuBattleChain::CHAIN_MENU_STATE_GLOW;
            mAnimGlow->SetFrame(0.0f);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimGlow);
            mLayout->SetAnimationEnable(mAnimGlow, true);
            mLayout->Animate(0);
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_GLOW:
        if (advanceAnimTransform(mAnimGlow, 1.0f) != 0) {
            mState = CMenuBattleChain::CHAIN_MENU_STATE_IDLE;
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_IDLE:
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_OLD_TYPE_OUT:
        if (advanceAnimTransform(mAnimChangeOut, 1.0f) != 0) {
            mState = CMenuBattleChain::CHAIN_MENU_STATE_NEW_TYPE_IN;
            mAnimChangeIn->SetFrame(0.0f);
            mLayout->UnbindAllAnimation();
            mLayout->BindAnimation(mAnimChangeIn);
            mLayout->SetAnimationEnable(mAnimChangeIn, true);
            mLayout->Animate(0);
            tickChainCounter(this);
            applyChainColorScheme(this);
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_NEW_TYPE_IN:
        if (advanceAnimTransform(mAnimChangeIn, 1.0f) != 0) {
            mState = CMenuBattleChain::CHAIN_MENU_STATE_IDLE;
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_BREAK:
        if (advanceAnimTransform(mAnimBreak, 1.0f) != 0) {
            mState = CMenuBattleChain::CHAIN_MENU_STATE_START;
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_CANCEL_REWIND:
        if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
            mState = CMenuBattleChain::CHAIN_MENU_STATE_FINISHED;
        }
        break;
    case CMenuBattleChain::CHAIN_MENU_STATE_FINISHED:
        mRemoveRequest = 1;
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
    if (isMenuEnabled() == 0) {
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
CMenuBattleChain* CMenuBattleChain::create(CProcess* parent, CScn* scene, u8 chainType) {
if (sInstance != NULL) {
        sInstance->switchChainType(chainType);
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
        menu->mState = CMenuBattleChain::CHAIN_MENU_STATE_CANCEL_REWIND;
        menu->mLayout->UnbindAllAnimation();
        menu->mLayout->BindAnimation(menu->mAnimIn);
        menu->mLayout->SetAnimationEnable(menu->mAnimIn, true);
        menu->mLayout->Animate(0);
    }
}

/*
 * Switch the displayed chain type. If the requested type equals the current
 * one (or either is 8), replay the second anim transform; otherwise switch to
 * the fourth. The new type is stored back at +0x9D.
 */
void CMenuBattleChain::switchChainType(u8 arg) {
    if (this->mChainType == arg) {
        this->mState = CMenuBattleChain::CHAIN_MENU_STATE_OLD_TYPE_OUT;
        this->mAnimChangeOut->SetFrame(0.0f);
        this->mLayout->UnbindAllAnimation();
        this->mLayout->BindAnimation(this->mAnimChangeOut);
        this->mLayout->SetAnimationEnable(this->mAnimChangeOut, true);
        this->mLayout->Animate(0);
    } else if (this->mChainType == CMenuBattleChain::CHAIN_MENU_TYPE_8 ||
               arg == CMenuBattleChain::CHAIN_MENU_TYPE_8) {
        this->mState = CMenuBattleChain::CHAIN_MENU_STATE_OLD_TYPE_OUT;
        this->mAnimChangeOut->SetFrame(0.0f);
        this->mLayout->UnbindAllAnimation();
        this->mLayout->BindAnimation(this->mAnimChangeOut);
        this->mLayout->SetAnimationEnable(this->mAnimChangeOut, true);
        this->mLayout->Animate(0);
    } else {
        this->mState = CMenuBattleChain::CHAIN_MENU_STATE_BREAK;
        this->mAnimBreak->SetFrame(0.0f);
        this->mLayout->UnbindAllAnimation();
        this->mLayout->BindAnimation(this->mAnimBreak);
        this->mLayout->SetAnimationEnable(this->mAnimBreak, true);
        this->mLayout->Animate(0);
    }
    this->mChainType = arg;
}

/*
 * Apply the battle-chain colour scheme for chain type +0x9D: set the chain
 * title colour pair, three fixed pane colours, the progress gauge position,
 * the gauge colour pair and the four bar colour pairs (all pane names live
 * in the lbl_eu_8051088C name table at +0xc9..0x133). Type 0 has no scheme.
 * The TN colour records belong to chain type N; storage order is 1, 2, 4, 5, 7, 6, 3, 8.
 */
void applyChainColorScheme(CMenuBattleChain* menu) {
    switch (menu->mChainType) {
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
    u8 count = menu->mCount + 1;
    menu->mCount = count;
    if (count >= 5) {
        menu->mCount = 5;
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
        setLayoutTextBoxNumber(menu->mLayout, "txt_num", menu->mCount);
        setLayoutTextBoxNumber(menu->mLayout, "txt_num_gl", menu->mCount);
    }
}

// Battle-chain singleton instance (retail .sbss head slot;
// the 48 colour records follow it, matching the split range
// 0x80664A60-0x80664BE8).
CMenuBattleChain* CMenuBattleChain::sInstance;
// TEV colour pairs of the chain panes, one pair per chain type; applyChainColorScheme
// picks one.
CColorS10 chainIconColorT1A(0x7f, 0, 0, 0);
CColorS10 chainIconColorT1B(0xf0, 0x69, 0x69, 0xff);
CColorS10 chainIconColorT2A(0x32, 0, 0x70, 0);
CColorS10 chainIconColorT2B(0x8a, 0x64, 0xfe, 0xff);
CColorS10 chainIconColorT4A(0, 0x3a, 0x0c, 0);
CColorS10 chainIconColorT4B(0x48, 0xba, 0x2a, 0xff);
CColorS10 chainIconColorT5A(0x5a, 0x4e, 0, 0);
CColorS10 chainIconColorT5B(0xf0, 0xdc, 0x40, 0xff);
CColorS10 chainIconColorT7A(0x58, 0x1e, 0, 0);
CColorS10 chainIconColorT7B(0xea, 0x7f, 0x2d, 0xff);
CColorS10 chainIconColorT6A(0x0c, 0x3b, 0xa2, 0);
CColorS10 chainIconColorT6B(0x4d, 0x97, 0xf2, 0xff);
CColorS10 chainIconColorT3A(0x5a, 0, 0x4c, 0);
CColorS10 chainIconColorT3B(0xe6, 0x72, 0xde, 0xff);
CColorS10 chainIconColorT8A(0x46, 0x46, 0x46, 0);
CColorS10 chainIconColorT8B(0xf0, 0xf0, 0xf0, 0xff);
CColorS10 chainIconGlossColorT1A(0x7f, 0, 0, 0);
CColorS10 chainIconGlossColorT1B(0xf0, 0x69, 0x69, 0xff);
CColorS10 chainIconGlossColorT2A(0x32, 0, 0x70, 0);
CColorS10 chainIconGlossColorT2B(0x8a, 0x64, 0xfe, 0xff);
CColorS10 chainIconGlossColorT4A(0, 0x3a, 0x0c, 0);
CColorS10 chainIconGlossColorT4B(0x48, 0xba, 0x2a, 0xff);
CColorS10 chainIconGlossColorT5A(0x5a, 0x4e, 0, 0);
CColorS10 chainIconGlossColorT5B(0xf0, 0xdc, 0x40, 0xff);
CColorS10 chainIconGlossColorT7A(0x58, 0x1e, 0, 0);
CColorS10 chainIconGlossColorT7B(0xea, 0x7f, 0x2d, 0xff);
CColorS10 chainIconGlossColorT6A(0x0c, 0x3b, 0xa2, 0);
CColorS10 chainIconGlossColorT6B(0x4d, 0x97, 0xf2, 0xff);
CColorS10 chainIconGlossColorT3A(0x5a, 0, 0x4c, 0);
CColorS10 chainIconGlossColorT3B(0xe6, 0x72, 0xde, 0xff);
CColorS10 chainIconGlossColorT8A(0x46, 0x46, 0x46, 0);
CColorS10 chainIconGlossColorT8B(0xf0, 0xf0, 0xf0, 0xff);
CColorS10 chainBarColorT1A(0x7f, 0, 0, 0);
CColorS10 chainBarColorT1B(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarColorT2A(0x32, 0, 0x70, 0);
CColorS10 chainBarColorT2B(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarColorT4A(0, 0x3a, 0x0c, 0);
CColorS10 chainBarColorT4B(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarColorT5A(0x5a, 0x4e, 0, 0);
CColorS10 chainBarColorT5B(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarColorT7A(0x58, 0x1e, 0, 0);
CColorS10 chainBarColorT7B(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarColorT6A(0x0c, 0x3b, 0xa2, 0);
CColorS10 chainBarColorT6B(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarColorT3A(0x5a, 0, 0x4c, 0);
CColorS10 chainBarColorT3B(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarColorT8A(0x46, 0x46, 0x46, 0);
CColorS10 chainBarColorT8B(0xff, 0xff, 0xff, 0xff);

// (The resource-name block above is the 0x144-byte literal at retail
// .rodata:0x8051088C; the compiler emits it into the string pool.)

// Chain-type colour/position constants (retail .sdata chainVtxColorT1..DCC).
// Values verified against the retail object
// (build/us/obj/kyoshin/menu/CMenuBattleChain.o .sdata): slots 0x70-0x8C
// are the eight per-type colours, slots 0x90-0xCC repeat them as
// (white, colour) pairs consumed by PaneSetColorFieldPair.
u32 chainVtxColorT1 = 0xF06969FF;
u32 chainVtxColorT2 = 0x8A64FEFF;
u32 chainVtxColorT4 = 0x48BA2AFF;
u32 chainVtxColorT5 = 0xF0DC40FF;
u32 chainVtxColorT7 = 0xEA7F2DFF;
u32 chainVtxColorT6 = 0x4D97F2FF;
u32 chainVtxColorT3 = 0xE672DEFF;
u32 chainVtxColorT8 = 0xA0A0A0FF;
u32 chainTextWhiteT1 = 0xF0F0F0FF;
u32 chainTextColorT1 = 0xF06969FF;
u32 chainTextWhiteT2 = 0xF0F0F0FF;
u32 chainTextColorT2 = 0x8A64FEFF;
u32 chainTextWhiteT4 = 0xF0F0F0FF;
u32 chainTextColorT4 = 0x48BA2AFF;
u32 chainTextWhiteT5 = 0xF0F0F0FF;
u32 chainTextColorT5 = 0xF0DC40FF;
u32 chainTextWhiteT7 = 0xF0F0F0FF;
u32 chainTextColorT7 = 0xEA7F2DFF;
u32 chainTextWhiteT6 = 0xF0F0F0FF;
u32 chainTextColorT6 = 0x4D97F2FF;
u32 chainTextWhiteT3 = 0xF0F0F0FF;
u32 chainTextColorT3 = 0xE672DEFF;
u32 chainTextWhiteT8 = 0xF0F0F0FF;
u32 chainTextColorT8 = 0xA0A0A0FF;


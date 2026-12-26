
#include <nw4r/lyt/lyt_drawInfo.h>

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
#include "kyoshin/CUICfManager.hpp"

class IWorkEvent;
class IScnRender;

CMenuBattleChain::CMenuBattleChain(CScn* parent, u8 chainType)
    : mScn(parent), mRegion(), mAnimIn(nullptr), mAnimGlow(nullptr), mAnimChangeOut(nullptr), mAnimChangeIn(nullptr),
      mAnimBreak(nullptr), mState(CMenuBattleChain::CHAIN_MENU_STATE_START), mChainType(chainType), mCount(0) {}

CMenuBattleChain::~CMenuBattleChain() {}

void CMenuBattleChain::Init() {
    mtl::ALLOC_HANDLE mem2 = mtl::MemManager::getHandleMEM2();
    mRegion.createRegion(mem2, 0x4000, "CMenuBattleChain", 0);
    CLayoutRegionScope regionGuard(&mRegion);

    buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf54_sideinfo.brlyt");
    bindLayoutAnimTransform(mLayout, &mAnimIn, CUICfManager::getArcResourceAccessor(), "mf70_cf54_sideinfo_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimGlow, CUICfManager::getArcResourceAccessor(), "mf70_cf54_sideinfo_glow.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimChangeOut, CUICfManager::getArcResourceAccessor(), "mf70_cf54_sideinfo_chang_out.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimChangeIn, CUICfManager::getArcResourceAccessor(), "mf70_cf54_sideinfo_change_in.brlan");
    bindLayoutAnimTransform(mLayout, &mAnimBreak, CUICfManager::getArcResourceAccessor(), "mf70_cf54_sideinfo_break.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    ApplyFontToTxtPanes(rootPane, CUICfManager::getBattleFont01());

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
    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }
    mRegion.deleteRegion();
CMenuBattleChain::sInstance = nullptr;
}

void CMenuBattleChain::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    if (isMenuEnabled() == 0) {
        return;
    }
    switch (mState) {
    case CMenuBattleChain::CHAIN_MENU_STATE_START:
        mState = CMenuBattleChain::CHAIN_MENU_STATE_IN;
        mCount = 0;
        mAnimIn->SetFrame(0.0f);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimIn);
        mLayout->SetAnimationEnable(mAnimIn, true);
        mLayout->Animate(0);
        tickCounter();
        applyColorScheme();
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
            tickCounter();
            applyColorScheme();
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
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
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

// Opens the menu, or shows chainType in the open one.
CMenuBattleChain* CMenuBattleChain::create(CProcess* parent, CScn* scene, u8 chainType) {
if (sInstance != nullptr) {
        sInstance->switchChainType(chainType);
        return nullptr;
    }
    u32 heap = CWorkThreadSystem::getWorkMem();
    CMenuBattleChain* obj = new (heap)
        CMenuBattleChain(scene, chainType);
CMenuBattleChain::sInstance = obj;
    obj->Regist(parent, false);
return CMenuBattleChain::sInstance;
}

// The menu goes away.
void CMenuBattleChain::requestCancel() {
CMenuBattleChain* menu = CMenuBattleChain::sInstance;
    if (menu != nullptr) {
        menu->mState = CMenuBattleChain::CHAIN_MENU_STATE_CANCEL_REWIND;
        menu->mLayout->UnbindAllAnimation();
        menu->mLayout->BindAnimation(menu->mAnimIn);
        menu->mLayout->SetAnimationEnable(menu->mAnimIn, true);
        menu->mLayout->Animate(0);
    }
}

// Shows another chain type. The same type or type 8 plays the change animation from its start.
void CMenuBattleChain::switchChainType(u8 chainType) {
    if (mChainType == chainType) {
        mState = CMenuBattleChain::CHAIN_MENU_STATE_OLD_TYPE_OUT;
        mAnimChangeOut->SetFrame(0.0f);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimChangeOut);
        mLayout->SetAnimationEnable(mAnimChangeOut, true);
        mLayout->Animate(0);
    } else if (mChainType == CMenuBattleChain::CHAIN_MENU_TYPE_8 ||
               chainType == CMenuBattleChain::CHAIN_MENU_TYPE_8) {
        mState = CMenuBattleChain::CHAIN_MENU_STATE_OLD_TYPE_OUT;
        mAnimChangeOut->SetFrame(0.0f);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimChangeOut);
        mLayout->SetAnimationEnable(mAnimChangeOut, true);
        mLayout->Animate(0);
    } else {
        mState = CMenuBattleChain::CHAIN_MENU_STATE_BREAK;
        mAnimBreak->SetFrame(0.0f);
        mLayout->UnbindAllAnimation();
        mLayout->BindAnimation(mAnimBreak);
        mLayout->SetAnimationEnable(mAnimBreak, true);
        mLayout->Animate(0);
    }
    mChainType = chainType;
}

// The colours and the gauge place of the chain type; type 0 has none. TN belongs to type N.
void CMenuBattleChain::applyColorScheme() {
    switch (mChainType) {
    case CHAIN_MENU_TYPE_0:
        break;
    case CHAIN_MENU_TYPE_1: {
        PaneMatSetTevColorsByName(mLayout, "pic_ic", &chainIconBlackT1, &chainIconWhiteT1);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain00", -1, chainVtxColorT1);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain01", -1, chainVtxColorT1);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain02", -1, chainVtxColorT1);
        PaneSetColorFieldPair(mLayout, "txt_num", chainTextWhiteT1, chainTextColorT1);
        PaneMatSetTevColorsByName(mLayout, "pic_ic_gl", &chainIconGlossBlackT1, &chainIconGlossWhiteT1);
        PaneMatSetTevColorsByName(mLayout, "pic_chain00_gl", &chainBarBlackT1, &chainBarWhiteT1);
        PaneMatSetTevColorsByName(mLayout, "pic_chain01_gl", &chainBarBlackT1, &chainBarWhiteT1);
        PaneMatSetTevColorsByName(mLayout, "pic_chain02_gl", &chainBarBlackT1, &chainBarWhiteT1);
        PaneMatSetTevColorsByName(mLayout, "txt_num_gl", &chainBarBlackT1, &chainBarWhiteT1);
        break;
    }
    case CHAIN_MENU_TYPE_2: {
        PaneMatSetTevColorsByName(mLayout, "pic_ic", &chainIconBlackT2, &chainIconWhiteT2);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain00", -1, chainVtxColorT2);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain01", -1, chainVtxColorT2);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain02", -1, chainVtxColorT2);
        PaneSetColorFieldPair(mLayout, "txt_num", chainTextWhiteT2, chainTextColorT2);
        PaneMatSetTevColorsByName(mLayout, "pic_ic_gl", &chainIconGlossBlackT2, &chainIconGlossWhiteT2);
        PaneMatSetTevColorsByName(mLayout, "pic_chain00_gl", &chainBarBlackT2, &chainBarWhiteT2);
        PaneMatSetTevColorsByName(mLayout, "pic_chain01_gl", &chainBarBlackT2, &chainBarWhiteT2);
        PaneMatSetTevColorsByName(mLayout, "pic_chain02_gl", &chainBarBlackT2, &chainBarWhiteT2);
        PaneMatSetTevColorsByName(mLayout, "txt_num_gl", &chainBarBlackT2, &chainBarWhiteT2);
        break;
    }
    case CHAIN_MENU_TYPE_4: {
        PaneMatSetTevColorsByName(mLayout, "pic_ic", &chainIconBlackT4, &chainIconWhiteT4);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain00", -1, chainVtxColorT4);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain01", -1, chainVtxColorT4);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain02", -1, chainVtxColorT4);
        PaneSetColorFieldPair(mLayout, "txt_num", chainTextWhiteT4, chainTextColorT4);
        PaneMatSetTevColorsByName(mLayout, "pic_ic_gl", &chainIconGlossBlackT4, &chainIconGlossWhiteT4);
        PaneMatSetTevColorsByName(mLayout, "pic_chain00_gl", &chainBarBlackT4, &chainBarWhiteT4);
        PaneMatSetTevColorsByName(mLayout, "pic_chain01_gl", &chainBarBlackT4, &chainBarWhiteT4);
        PaneMatSetTevColorsByName(mLayout, "pic_chain02_gl", &chainBarBlackT4, &chainBarWhiteT4);
        PaneMatSetTevColorsByName(mLayout, "txt_num_gl", &chainBarBlackT4, &chainBarWhiteT4);
        break;
    }
    case CHAIN_MENU_TYPE_5: {
        PaneMatSetTevColorsByName(mLayout, "pic_ic", &chainIconBlackT5, &chainIconWhiteT5);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain00", -1, chainVtxColorT5);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain01", -1, chainVtxColorT5);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain02", -1, chainVtxColorT5);
        PaneSetColorFieldPair(mLayout, "txt_num", chainTextWhiteT5, chainTextColorT5);
        PaneMatSetTevColorsByName(mLayout, "pic_ic_gl", &chainIconGlossBlackT5, &chainIconGlossWhiteT5);
        PaneMatSetTevColorsByName(mLayout, "pic_chain00_gl", &chainBarBlackT5, &chainBarWhiteT5);
        PaneMatSetTevColorsByName(mLayout, "pic_chain01_gl", &chainBarBlackT5, &chainBarWhiteT5);
        PaneMatSetTevColorsByName(mLayout, "pic_chain02_gl", &chainBarBlackT5, &chainBarWhiteT5);
        PaneMatSetTevColorsByName(mLayout, "txt_num_gl", &chainBarBlackT5, &chainBarWhiteT5);
        break;
    }
    case CHAIN_MENU_TYPE_7: {
        PaneMatSetTevColorsByName(mLayout, "pic_ic", &chainIconBlackT7, &chainIconWhiteT7);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain00", -1, chainVtxColorT7);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain01", -1, chainVtxColorT7);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain02", -1, chainVtxColorT7);
        PaneSetColorFieldPair(mLayout, "txt_num", chainTextWhiteT7, chainTextColorT7);
        PaneMatSetTevColorsByName(mLayout, "pic_ic_gl", &chainIconGlossBlackT7, &chainIconGlossWhiteT7);
        PaneMatSetTevColorsByName(mLayout, "pic_chain00_gl", &chainBarBlackT7, &chainBarWhiteT7);
        PaneMatSetTevColorsByName(mLayout, "pic_chain01_gl", &chainBarBlackT7, &chainBarWhiteT7);
        PaneMatSetTevColorsByName(mLayout, "pic_chain02_gl", &chainBarBlackT7, &chainBarWhiteT7);
        PaneMatSetTevColorsByName(mLayout, "txt_num_gl", &chainBarBlackT7, &chainBarWhiteT7);
        break;
    }
    case CHAIN_MENU_TYPE_6: {
        PaneMatSetTevColorsByName(mLayout, "pic_ic", &chainIconBlackT6, &chainIconWhiteT6);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain00", -1, chainVtxColorT6);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain01", -1, chainVtxColorT6);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain02", -1, chainVtxColorT6);
        PaneSetColorFieldPair(mLayout, "txt_num", chainTextWhiteT6, chainTextColorT6);
        PaneMatSetTevColorsByName(mLayout, "pic_ic_gl", &chainIconGlossBlackT6, &chainIconGlossWhiteT6);
        PaneMatSetTevColorsByName(mLayout, "pic_chain00_gl", &chainBarBlackT6, &chainBarWhiteT6);
        PaneMatSetTevColorsByName(mLayout, "pic_chain01_gl", &chainBarBlackT6, &chainBarWhiteT6);
        PaneMatSetTevColorsByName(mLayout, "pic_chain02_gl", &chainBarBlackT6, &chainBarWhiteT6);
        PaneMatSetTevColorsByName(mLayout, "txt_num_gl", &chainBarBlackT6, &chainBarWhiteT6);
        break;
    }
    case CHAIN_MENU_TYPE_3: {
        PaneMatSetTevColorsByName(mLayout, "pic_ic", &chainIconBlackT3, &chainIconWhiteT3);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain00", -1, chainVtxColorT3);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain01", -1, chainVtxColorT3);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain02", -1, chainVtxColorT3);
        PaneSetColorFieldPair(mLayout, "txt_num", chainTextWhiteT3, chainTextColorT3);
        PaneMatSetTevColorsByName(mLayout, "pic_ic_gl", &chainIconGlossBlackT3, &chainIconGlossWhiteT3);
        PaneMatSetTevColorsByName(mLayout, "pic_chain00_gl", &chainBarBlackT3, &chainBarWhiteT3);
        PaneMatSetTevColorsByName(mLayout, "pic_chain01_gl", &chainBarBlackT3, &chainBarWhiteT3);
        PaneMatSetTevColorsByName(mLayout, "pic_chain02_gl", &chainBarBlackT3, &chainBarWhiteT3);
        PaneMatSetTevColorsByName(mLayout, "txt_num_gl", &chainBarBlackT3, &chainBarWhiteT3);
        break;
    }
    case CHAIN_MENU_TYPE_8: {
        PaneMatSetTevColorsByName(mLayout, "pic_ic", &chainIconBlackT8, &chainIconWhiteT8);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain00", -1, chainVtxColorT8);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain01", -1, chainVtxColorT8);
        PaneSetVtxColorPairsByName(mLayout, "pic_chain02", -1, chainVtxColorT8);
        PaneSetColorFieldPair(mLayout, "txt_num", chainTextWhiteT8, chainTextColorT8);
        PaneMatSetTevColorsByName(mLayout, "pic_ic_gl", &chainIconGlossBlackT8, &chainIconGlossWhiteT8);
        PaneMatSetTevColorsByName(mLayout, "pic_chain00_gl", &chainBarBlackT8, &chainBarWhiteT8);
        PaneMatSetTevColorsByName(mLayout, "pic_chain01_gl", &chainBarBlackT8, &chainBarWhiteT8);
        PaneMatSetTevColorsByName(mLayout, "pic_chain02_gl", &chainBarBlackT8, &chainBarWhiteT8);
        PaneMatSetTevColorsByName(mLayout, "txt_num_gl", &chainBarBlackT8, &chainBarWhiteT8);
        break;
    }
    }
}

// Counts the chain up. From 5 on the full mark stands in place of the number.
void CMenuBattleChain::tickCounter() {
    u8 count = mCount + 1;
    mCount = count;
    if (count >= 5) {
        mCount = 5;
        mLayout->GetRootPane()->FindPaneByName("pic_chain01", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("pic_chain02", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("txt_num", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("pic_chain01_gl", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("pic_chain02_gl", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("txt_num_gl", true)->SetVisible(false);
    } else {
        mLayout->GetRootPane()->FindPaneByName("pic_chain01", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_chain02", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("txt_num", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_chain01_gl", true)->SetVisible(true);
        mLayout->GetRootPane()->FindPaneByName("pic_chain02_gl", true)->SetVisible(false);
        mLayout->GetRootPane()->FindPaneByName("txt_num_gl", true)->SetVisible(true);
        setLayoutTextBoxNumber(mLayout, "txt_num", mCount);
        setLayoutTextBoxNumber(mLayout, "txt_num_gl", mCount);
    }
}

CMenuBattleChain* CMenuBattleChain::sInstance;
// TEV colour pairs of the chain panes, one pair per chain type; CMenuBattleChain::applyColorScheme
// picks one.
CColorS10 chainIconBlackT1(0x7f, 0, 0, 0);
CColorS10 chainIconWhiteT1(0xf0, 0x69, 0x69, 0xff);
CColorS10 chainIconBlackT2(0x32, 0, 0x70, 0);
CColorS10 chainIconWhiteT2(0x8a, 0x64, 0xfe, 0xff);
CColorS10 chainIconBlackT4(0, 0x3a, 0x0c, 0);
CColorS10 chainIconWhiteT4(0x48, 0xba, 0x2a, 0xff);
CColorS10 chainIconBlackT5(0x5a, 0x4e, 0, 0);
CColorS10 chainIconWhiteT5(0xf0, 0xdc, 0x40, 0xff);
CColorS10 chainIconBlackT7(0x58, 0x1e, 0, 0);
CColorS10 chainIconWhiteT7(0xea, 0x7f, 0x2d, 0xff);
CColorS10 chainIconBlackT6(0x0c, 0x3b, 0xa2, 0);
CColorS10 chainIconWhiteT6(0x4d, 0x97, 0xf2, 0xff);
CColorS10 chainIconBlackT3(0x5a, 0, 0x4c, 0);
CColorS10 chainIconWhiteT3(0xe6, 0x72, 0xde, 0xff);
CColorS10 chainIconBlackT8(0x46, 0x46, 0x46, 0);
CColorS10 chainIconWhiteT8(0xf0, 0xf0, 0xf0, 0xff);
CColorS10 chainIconGlossBlackT1(0x7f, 0, 0, 0);
CColorS10 chainIconGlossWhiteT1(0xf0, 0x69, 0x69, 0xff);
CColorS10 chainIconGlossBlackT2(0x32, 0, 0x70, 0);
CColorS10 chainIconGlossWhiteT2(0x8a, 0x64, 0xfe, 0xff);
CColorS10 chainIconGlossBlackT4(0, 0x3a, 0x0c, 0);
CColorS10 chainIconGlossWhiteT4(0x48, 0xba, 0x2a, 0xff);
CColorS10 chainIconGlossBlackT5(0x5a, 0x4e, 0, 0);
CColorS10 chainIconGlossWhiteT5(0xf0, 0xdc, 0x40, 0xff);
CColorS10 chainIconGlossBlackT7(0x58, 0x1e, 0, 0);
CColorS10 chainIconGlossWhiteT7(0xea, 0x7f, 0x2d, 0xff);
CColorS10 chainIconGlossBlackT6(0x0c, 0x3b, 0xa2, 0);
CColorS10 chainIconGlossWhiteT6(0x4d, 0x97, 0xf2, 0xff);
CColorS10 chainIconGlossBlackT3(0x5a, 0, 0x4c, 0);
CColorS10 chainIconGlossWhiteT3(0xe6, 0x72, 0xde, 0xff);
CColorS10 chainIconGlossBlackT8(0x46, 0x46, 0x46, 0);
CColorS10 chainIconGlossWhiteT8(0xf0, 0xf0, 0xf0, 0xff);
CColorS10 chainBarBlackT1(0x7f, 0, 0, 0);
CColorS10 chainBarWhiteT1(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarBlackT2(0x32, 0, 0x70, 0);
CColorS10 chainBarWhiteT2(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarBlackT4(0, 0x3a, 0x0c, 0);
CColorS10 chainBarWhiteT4(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarBlackT5(0x5a, 0x4e, 0, 0);
CColorS10 chainBarWhiteT5(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarBlackT7(0x58, 0x1e, 0, 0);
CColorS10 chainBarWhiteT7(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarBlackT6(0x0c, 0x3b, 0xa2, 0);
CColorS10 chainBarWhiteT6(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarBlackT3(0x5a, 0, 0x4c, 0);
CColorS10 chainBarWhiteT3(0xff, 0xff, 0xff, 0xff);
CColorS10 chainBarBlackT8(0x46, 0x46, 0x46, 0);
CColorS10 chainBarWhiteT8(0xff, 0xff, 0xff, 0xff);

// The colours of the eight chain types, then the same as pairs with white.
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


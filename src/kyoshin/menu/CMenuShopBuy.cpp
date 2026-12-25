// The buy screen of a shop.

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/scn/CScn.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CTaskGame.hpp"

#include "kyoshin/menu/CMenuShopBuy.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/gx/GXPixel.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"

CMenuShopBuy::CMenuShopBuy(CScn* scene, u32 arg)
    : mScene(scene), mPageId(arg), mBgTex(0), mTitleAHelp(0, 0),
      mItemBoxLine(0, 0) {
    mState = SHOP_BUY_STATE_OPEN_PHASE;
    mFloat6FC = 0.0f;
}

CMenuShopBuy::~CMenuShopBuy() {
}

void CMenuShopBuy::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_shop", "name", 1), 0);

    mTitleAHelp.load();

    mItemBoxLine = CItemBoxLine((u16)mPageId, CItemBoxLine::ITEM_LINE_SHOP);

    mItemBoxLine.ResetTabBytes();
    mItemBoxLine.PushTabByte(2);
    mItemBoxLine.PushTabByte(4);
    mItemBoxLine.PushTabByte(5);
    mItemBoxLine.PushTabByte(6);
    mItemBoxLine.PushTabByte(7);
    mItemBoxLine.PushTabByte(8);
    mItemBoxLine.PushTabByte(0xd);
    mItemBoxLine.LoadFiles();

    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuShopBuy::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mItemBoxLine.UnloadFiles();

    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuShopBuy::Move() {
    if (CTaskGame::getInstance()->isFlag01Set() ||
        (gmPauseFlags & 0x200000))
        return;

    switch (mState) {
    case SHOP_BUY_STATE_OPEN_PHASE:
        ShopBuy_OpenPhase();
        break;
    case SHOP_BUY_STATE_ADVANCE_PHASE:
        ShopBuy_AdvancePhase();
        break;
    case SHOP_BUY_STATE_HANDLE_INPUT:
        ShopBuy_HandleInput();
        break;
    case SHOP_BUY_STATE_MARK_CLOSING:
        ShopBuy_MarkClosing();
        break;
    default:
        break;
    }

    mBgTex.update();
    mItemBoxLine.UpdateStates();
    mTitleAHelp.updateHelp();
}

void CMenuShopBuy::cbRenderBefore(CScn*) {
    // Same single-OR guard shape as Move / CSystemWindow::cbRenderBefore.
    if (CTaskGame::getInstance()->isFlag01Set() ||
        (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mItemBoxLine.DrawLayout(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuShopBuy* CMenuShopBuy::create(CProcess* parent, CScn* scene, u32 arg) {
    if (sInstance != nullptr)
        return 0;

    CMenuShopBuy* obj = new (CWorkThreadSystem::getWorkMem()) CMenuShopBuy(scene, arg);
    sInstance = obj;
    obj->Regist(parent, 0);
    return sInstance;
}

// (CMenuShopBuy::sInstance != 0)
bool CMenuShopBuy::isCreated() { return sInstance != nullptr; }

void CMenuShopBuy::ShopBuy_OpenPhase() {
    if (mBgTex.isLoaded() != 0) {
        if (mTitleAHelp.isInitialized() != 0) {
            if (mItemBoxLine.IsReady() != 0) {
                mTitleAHelp.beginOpen();
                mItemBoxLine.OpenLine();
                mState = SHOP_BUY_STATE_ADVANCE_PHASE;
                playUISound(0x6d);
            }
        }
    }
}

// Phase 1 -> 2 (advance): once the title bar is idle and the item box line
// is ready, move to the next phase.
void CMenuShopBuy::ShopBuy_AdvancePhase() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mItemBoxLine.IsIdle() != 0) {
            mState = SHOP_BUY_STATE_HANDLE_INPUT;
        }
    }
}

// Phase 2 (interaction): poll the pad and drive the item-box line. The two
// branches differ only in the flag layout (input-enabled vs pointer-input
// controller); each handler ends by jumping to the shared focus-refresh.
void CMenuShopBuy::ShopBuy_HandleInput() {
    if (CMenuTutorial::isCreated() != 0) return;

    // Timer clamped to 10.0f, reset to 0.0f on confirm.
    mFloat6FC += 1.0f;
    if (mFloat6FC > 10.0f) mFloat6FC = 10.0f;

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        mItemBoxLine.ShowPartyCursor(0);
        if ((pad->mTurboPressButtonFlags & 0x02000000) &&
            mItemBoxLine.IsBusy() == 0 &&
            getPartyCount() > 1) {
            mItemBoxLine.Info2SelectPrev();
        } else if ((pad->mTurboPressButtonFlags & 0x04000000) &&
                   mItemBoxLine.IsBusy() == 0 &&
                   getPartyCount() > 1) {
            mItemBoxLine.Info2SelectNext();
        } else if (pad->mPad.mPressedButtonFlags & 0x00200000) {
            mItemBoxLine.ResolveEntry();
        } else if (pad->mPad.mPressedButtonFlags & 0x00400000) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mState = SHOP_BUY_STATE_MARK_CLOSING;
            }
        } else if (pad->mTurboPressButtonFlags & 0x8004) {
            mItemBoxLine.CursorPageBack();
        } else if (pad->mTurboPressButtonFlags & 0x10008) {
            mItemBoxLine.CursorPageDown();
        } else if (pad->mTurboPressButtonFlags & 0x2001) {
            mItemBoxLine.CursorPageUp();
        } else if (pad->mTurboPressButtonFlags & 0x4002) {
            mItemBoxLine.CursorPageDownRow();
        } else if (pad->mPad.mPressedButtonFlags & 0x200) {
            mItemBoxLine.ShowDetailWin();
        } else if (pad->mPad.mPressedButtonFlags & 0x400) {
            mItemBoxLine.RefreshTabSelect();
        }
    } else {
        // Pointer input disabled: pad-held/pressed bits drive the flow, and
        // the inner A/B chain exits straight to the shared refresh.
        mItemBoxLine.ShowPartyCursor(0);
        if ((pad->mPad.mHeldButtonFlags & 0x1000) &&
            mItemBoxLine.IsBusy() == 0 &&
            getPartyCount() > 1) {
            if (mFloat6FC > 1.0f) playUISound(2);
            mFloat6FC = 0.0f;
            mItemBoxLine.ShowPartyCursor(1);
            if (pad->mTurboPressButtonFlags & 0x2001) {
                mItemBoxLine.Info2SelectPrev();
            } else if (pad->mTurboPressButtonFlags & 0x4002) {
                mItemBoxLine.Info2SelectNext();
            }
        } else if (pad->mPad.mPressedButtonFlags & 0x10) {
            mItemBoxLine.ResolveEntry();
        } else if (pad->mPad.mPressedButtonFlags & 0x20) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mState = SHOP_BUY_STATE_MARK_CLOSING;
            }
        } else if (pad->mTurboPressButtonFlags & 0x8004) {
            mItemBoxLine.CursorPageBack();
        } else if (pad->mTurboPressButtonFlags & 0x10008) {
            mItemBoxLine.CursorPageDown();
        } else if (pad->mTurboPressButtonFlags & 0x2001) {
            mItemBoxLine.CursorPageUp();
        } else if (pad->mTurboPressButtonFlags & 0x4002) {
            mItemBoxLine.CursorPageDownRow();
        } else if (pad->mPad.mPressedButtonFlags & 0x200) {
            mItemBoxLine.ShowDetailWin();
        } else if (pad->mPad.mPressedButtonFlags & 0x40) {
            mItemBoxLine.RefreshTabSelect();
        }
    }
    mTitleAHelp.layoutHelpRow(mItemBoxLine.ResolveFocusId());
}

void CMenuShopBuy::ShopBuy_MarkClosing() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mItemBoxLine.IsIdle() != 0) {
            mRemoveRequest = 1;
        }
    }
}

// name-guess
CMenuShopBuy* CMenuShopBuy::sInstance;

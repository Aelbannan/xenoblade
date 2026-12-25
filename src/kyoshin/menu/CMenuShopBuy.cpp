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
#include "kyoshin/cf/CItem.hpp" // ItemKind

CMenuShopBuy::CMenuShopBuy(CScn* scene, u32 pageId)
    : mScene(scene), mPageId(pageId), mBgTex(0), mTitleAHelp(nullptr, 0),
      mItemBoxLine(0, 0) {
    mState = SHOP_BUY_STATE_BEGIN_OPEN;
    mPartySelectWait = 0.0f;
}

CMenuShopBuy::~CMenuShopBuy() {
}

void CMenuShopBuy::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_shop", "name", 1), 0);

    mTitleAHelp.load();

    mItemBoxLine = CItemBoxLine((u16)mPageId, CItemBoxLine::ITEM_LINE_SHOP);

    mItemBoxLine.ResetTabBytes();
    mItemBoxLine.PushTabByte(ITEM_KIND_WEAPON);
    mItemBoxLine.PushTabByte(ITEM_KIND_HEAD);
    mItemBoxLine.PushTabByte(ITEM_KIND_BODY);
    mItemBoxLine.PushTabByte(ITEM_KIND_ARM);
    mItemBoxLine.PushTabByte(ITEM_KIND_WAIST);
    mItemBoxLine.PushTabByte(ITEM_KIND_LEGG);
    mItemBoxLine.PushTabByte(ITEM_KIND_ARTS);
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
    cf::CfGameManager::setTimeStop(0);
}

void CMenuShopBuy::Move() {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

    switch (mState) {
    case SHOP_BUY_STATE_BEGIN_OPEN:
        beginOpen();
        break;
    case SHOP_BUY_STATE_WAIT_OPEN:
        waitOpen();
        break;
    case SHOP_BUY_STATE_HANDLE_INPUT:
        handleInput();
        break;
    case SHOP_BUY_STATE_MARK_CLOSING:
        markClosing();
        break;
    default:
        break;
    }

    mBgTex.update();
    mItemBoxLine.UpdateStates();
    mTitleAHelp.updateHelp();
}

void CMenuShopBuy::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mItemBoxLine.DrawLayout(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuShopBuy* CMenuShopBuy::create(CProcess* parent, CScn* scene, u32 pageId) {
    if (sInstance != nullptr)
        return nullptr;

    CMenuShopBuy* obj = new (CWorkThreadSystem::getWorkMem()) CMenuShopBuy(scene, pageId);
    sInstance = obj;
    obj->Regist(parent, 0);
    return sInstance;
}

bool CMenuShopBuy::isCreated() { return sInstance != nullptr; }

void CMenuShopBuy::beginOpen() {
    if (mBgTex.isLoaded() != 0) {
        if (mTitleAHelp.isInitialized() != 0) {
            if (mItemBoxLine.IsReady() != 0) {
                mTitleAHelp.beginOpen();
                mItemBoxLine.OpenLine();
                mState = SHOP_BUY_STATE_WAIT_OPEN;
                playUISound(0x6d);
            }
        }
    }
}

// Starts the input once everything is open. name-guess
void CMenuShopBuy::waitOpen() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mItemBoxLine.IsIdle() != 0) {
            mState = SHOP_BUY_STATE_HANDLE_INPUT;
        }
    }
}

// Input of the menu. The bit positions differ between Classic Controller and Wiimote/Nunchuk.
void CMenuShopBuy::handleInput() {
    if (CMenuTutorial::isCreated() != 0) return;

    // Timer clamped to 10.0f, reset to 0.0f on confirm.
    mPartySelectWait += 1.0f;
    if (mPartySelectWait > 10.0f) mPartySelectWait = 10.0f;

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        mItemBoxLine.ShowPartyCursor(0);
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) &&
            mItemBoxLine.IsBusy() == 0 &&
            getPartyCount() > 1) {
            mItemBoxLine.Info2SelectPrev();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) &&
                   mItemBoxLine.IsBusy() == 0 &&
                   getPartyCount() > 1) {
            mItemBoxLine.Info2SelectNext();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) {
            mItemBoxLine.ResolveEntry();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mState = SHOP_BUY_STATE_MARK_CLOSING;
            }
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) {
            mItemBoxLine.CursorPageBack();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) {
            mItemBoxLine.CursorPageDown();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) {
            mItemBoxLine.CursorPageUp();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) {
            mItemBoxLine.CursorPageDownRow();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) {
            mItemBoxLine.ShowDetailWin();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) {
            mItemBoxLine.RefreshTabSelect();
        }
    } else {
        // Pointer input disabled: pad-held/pressed bits drive the flow, and
        // the inner A/B chain exits straight to the shared refresh.
        mItemBoxLine.ShowPartyCursor(0);
        if ((pad->mPad.mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) &&
            mItemBoxLine.IsBusy() == 0 &&
            getPartyCount() > 1) {
            if (mPartySelectWait > 1.0f) playUISound(2);
            mPartySelectWait = 0.0f;
            mItemBoxLine.ShowPartyCursor(1);
            if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) {
                mItemBoxLine.Info2SelectPrev();
            } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) {
                mItemBoxLine.Info2SelectNext();
            }
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) {
            mItemBoxLine.ResolveEntry();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) {
            if (mItemBoxLine.IsBusy() != 0) {
                mItemBoxLine.ConfirmOverlayOrHint();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.LeaveState3();
                mState = SHOP_BUY_STATE_MARK_CLOSING;
            }
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) {
            mItemBoxLine.CursorPageBack();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) {
            mItemBoxLine.CursorPageDown();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) {
            mItemBoxLine.CursorPageUp();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) {
            mItemBoxLine.CursorPageDownRow();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) {
            mItemBoxLine.ShowDetailWin();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_1) {
            mItemBoxLine.RefreshTabSelect();
        }
    }
    mTitleAHelp.layoutHelpRow(mItemBoxLine.ResolveFocusId());
}

void CMenuShopBuy::markClosing() {
    if (mTitleAHelp.isIdle() != 0) {
        if (mItemBoxLine.IsIdle() != 0) {
            mRemoveRequest = 1;
        }
    }
}

// name-guess
CMenuShopBuy* CMenuShopBuy::sInstance;

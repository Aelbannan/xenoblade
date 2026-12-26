// The buy screen of a shop.

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/scn/CScn.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTaskGame.hpp"

#include "kyoshin/menu/CMenuShopBuy.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <revolution/gx/GXPixel.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/cf/CItem.hpp" // ItemKind

CMenuShopBuy::CMenuShopBuy(CScn* scene, u32 pageId)
    : mScene(scene), mPageId(pageId), mBgTex(0), mTitleAHelp(nullptr, 0),
      mItemBoxLine(0, 0) {
    mState = SHOP_BUY_STATE_LOADING;
    mPartySelectWait = 0.0f;
}

CMenuShopBuy::~CMenuShopBuy() {
}

void CMenuShopBuy::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatGetStrByTableKey("MNU_shop", "name", 1), 0);

    mTitleAHelp.load();

    mItemBoxLine = CItemBoxLine((u16)mPageId, CItemBoxLine::ITEM_LINE_SHOP);

    mItemBoxLine.ClearTabs();
    mItemBoxLine.AddTab(ITEM_KIND_WEAPON);
    mItemBoxLine.AddTab(ITEM_KIND_HEAD);
    mItemBoxLine.AddTab(ITEM_KIND_BODY);
    mItemBoxLine.AddTab(ITEM_KIND_ARM);
    mItemBoxLine.AddTab(ITEM_KIND_WAIST);
    mItemBoxLine.AddTab(ITEM_KIND_LEGG);
    mItemBoxLine.AddTab(ITEM_KIND_ARTS);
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
    case SHOP_BUY_STATE_LOADING:
        beginOpen();
        break;
    case SHOP_BUY_STATE_OPENING:
        waitOpen();
        break;
    case SHOP_BUY_STATE_INPUT:
        handleInput();
        break;
    case SHOP_BUY_STATE_CLOSING:
        waitClose();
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
    if (!isMenuEnabled()) return;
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

// Everything has loaded: open.
void CMenuShopBuy::beginOpen() {
    if (mBgTex.isLoaded()) {
        if (mTitleAHelp.isInitialized()) {
            if (mItemBoxLine.IsReady()) {
                mTitleAHelp.beginOpen();
                mItemBoxLine.Open();
                mState = SHOP_BUY_STATE_OPENING;
                playUISound(0x6d);
            }
        }
    }
}

// Starts the input once everything is open.
void CMenuShopBuy::waitOpen() {
    if (mTitleAHelp.isIdle()) {
        if (mItemBoxLine.IsIdle()) {
            mState = SHOP_BUY_STATE_INPUT;
        }
    }
}

// Input of the menu. The bit positions differ between Classic Controller and Wiimote/Nunchuk.
void CMenuShopBuy::handleInput() {
    if (CMenuTutorial::isCreated()) return;

    mPartySelectWait += 1.0f;
    if (mPartySelectWait > 10.0f) mPartySelectWait = 10.0f;

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1)) {
        mItemBoxLine.ShowPartyCursor(0);
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) &&
            !mItemBoxLine.IsBusy() &&
            getPartyCount() > 1) {
            mItemBoxLine.PrevMember();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) &&
                   !mItemBoxLine.IsBusy() &&
                   getPartyCount() > 1) {
            mItemBoxLine.NextMember();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) {
            mItemBoxLine.Confirm();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) {
            if (mItemBoxLine.IsBusy()) {
                mItemBoxLine.Cancel();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.Close();
                mState = SHOP_BUY_STATE_CLOSING;
            }
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) {
            mItemBoxLine.CursorUp();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) {
            mItemBoxLine.CursorDown();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) {
            mItemBoxLine.CursorLeft();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) {
            mItemBoxLine.CursorRight();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) {
            mItemBoxLine.ShowSlotHelp();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) {
            mItemBoxLine.CursorToTabs();
        }
    } else {
        mItemBoxLine.ShowPartyCursor(0);
        if ((pad->mPad.mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) &&
            !mItemBoxLine.IsBusy() &&
            getPartyCount() > 1) {
            if (mPartySelectWait > 1.0f) playUISound(2);
            mPartySelectWait = 0.0f;
            mItemBoxLine.ShowPartyCursor(1);
            if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) {
                mItemBoxLine.PrevMember();
            } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) {
                mItemBoxLine.NextMember();
            }
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) {
            mItemBoxLine.Confirm();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) {
            if (mItemBoxLine.IsBusy()) {
                mItemBoxLine.Cancel();
            } else {
                mTitleAHelp.beginClose();
                mItemBoxLine.Close();
                mState = SHOP_BUY_STATE_CLOSING;
            }
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) {
            mItemBoxLine.CursorUp();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) {
            mItemBoxLine.CursorDown();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) {
            mItemBoxLine.CursorLeft();
        } else if (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) {
            mItemBoxLine.CursorRight();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) {
            mItemBoxLine.ShowSlotHelp();
        } else if (pad->mPad.mPressedButtonFlags & PAD_INPUT_FLAG_1) {
            mItemBoxLine.CursorToTabs();
        }
    }
    mTitleAHelp.layoutHelpRow(mItemBoxLine.GetHelpRow());
}

// Closed: the screen goes away.
void CMenuShopBuy::waitClose() {
    if (mTitleAHelp.isIdle()) {
        if (mItemBoxLine.IsIdle()) {
            mRemoveRequest = true;
        }
    }
}

// name-guess
CMenuShopBuy* CMenuShopBuy::sInstance;

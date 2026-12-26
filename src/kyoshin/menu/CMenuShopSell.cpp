// The sell screen of a shop.

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuShopSell.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <revolution/GX.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CBgTex.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/cf/CItem.hpp" // ItemKind

CMenuShopSell::CMenuShopSell(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mItemBoxGrid(0, 0, nullptr, 1) {
    mState = SHOP_SELL_STATE_LOADING;
}

CMenuShopSell::~CMenuShopSell() {}

void CMenuShopSell::Init() {
    cf::CfGameManager::setTimeStop(true);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatGetStrByTableKey("MNU_shop", "name", 3), 7);
    mTitleAHelp.load();

    mItemBoxGrid = CItemBoxGrid(CItemBoxGrid::ITEM_GRID_SELL, 0, nullptr, 1);
    mItemBoxGrid.ClearTabs();
    mItemBoxGrid.AddTab(ITEM_KIND_WEAPON);
    mItemBoxGrid.AddTab(ITEM_KIND_HEAD);
    mItemBoxGrid.AddTab(ITEM_KIND_BODY);
    mItemBoxGrid.AddTab(ITEM_KIND_ARM);
    mItemBoxGrid.AddTab(ITEM_KIND_WAIST);
    mItemBoxGrid.AddTab(ITEM_KIND_LEGG);
    mItemBoxGrid.AddTab(ITEM_KIND_MATERIAL);
    mItemBoxGrid.AddTab(ITEM_KIND_ARTS);
    mItemBoxGrid.AddTab(ITEM_KIND_GEM);
    mItemBoxGrid.AddTab(ITEM_KIND_CRYSTAL);
    mItemBoxGrid.AddTab(ITEM_KIND_COLLECT);
    mItemBoxGrid.LoadItemBoxFiles();

    mScene->addRenderCB(this, 13, 0);
}

void CMenuShopSell::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mItemBoxGrid.UnloadItemBox();

    sInstance = nullptr;
    cf::CfGameManager::setTimeStop(0);
}

/* Per-frame update of the shop-sell screen. Gate on the task/busy flags, then
 * drive the 4-state FSM and refresh the bg / item grid / title bar each frame. */
void CMenuShopSell::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;

    switch (mState) {
    case SHOP_SELL_STATE_LOADING:
        beginOpen();
        break;
    case SHOP_SELL_STATE_OPENING:
        waitOpen();
        break;
    case SHOP_SELL_STATE_INPUT:
        handleInput();
        break;
    case SHOP_SELL_STATE_CLOSING:
        waitClose();
        break;
    default:
        break;
    }

    mBgTex.update();
    mItemBoxGrid.UpdateItemBox();
    mTitleAHelp.updateHelp();
}

void CMenuShopSell::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
    mItemBoxGrid.draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

CMenuShopSell* CMenuShopSell::sInstance;

CMenuShopSell* CMenuShopSell::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuShopSell* menu = new (CWorkThreadSystem::getWorkMem()) CMenuShopSell(scene);
    sInstance = menu;
    menu->Regist(parent, 0);
    return sInstance;
}

bool CMenuShopSell::isCreated() { return sInstance != nullptr; }

// Everything has loaded: open.
void CMenuShopSell::beginOpen() {
    if (mBgTex.isLoaded() && mTitleAHelp.isInitialized() &&
        mItemBoxGrid.IsItemBoxReady()) {
        mTitleAHelp.beginOpen();
        mItemBoxGrid.Open();
        mState = SHOP_SELL_STATE_OPENING;
        playUISound(0x6d);
    }
}

// Starts the input once everything is open.
void CMenuShopSell::waitOpen() {
    if (mTitleAHelp.isIdle() &&
        mItemBoxGrid.IsIdle()) {
        mState = SHOP_SELL_STATE_INPUT;
    }
}

// Input of the menu. The bit positions differ between Classic Controller and Wiimote/Nunchuk.
void CMenuShopSell::handleInput() {
    if (CMenuTutorial::isCreated()) return;

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 select;
    u32 cancel;
    u32 up;
    u32 down;
    u32 left;
    u32 right;
    u32 sort;
    u32 detail;
    u32 category;
    if (cf::CfGameManager::isClassicController(-1)) {

        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_Y) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
        category = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
    } else {

        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_FS_C) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_PLUS) & 1;
        category = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_1) & 1;
    }

    if (select) {
        mItemBoxGrid.HandleConfirmBtn();
    } else if (cancel) {
        if (mItemBoxGrid.IsCovered()) {
            mItemBoxGrid.HandleCancelBtn(0);
        } else {
            mTitleAHelp.beginClose();
            mItemBoxGrid.Close();
            mState = SHOP_SELL_STATE_CLOSING;
        }
    } else if (up) {
        mItemBoxGrid.GridMoveCursorUp();
    } else if (down) {
        mItemBoxGrid.GridMoveCursorDown();
    } else if (left) {
        mItemBoxGrid.GridMoveCursorLeft();
    } else if (right) {
        mItemBoxGrid.GridMoveCursorRight();
    } else if (sort) {
        mItemBoxGrid.ToggleSortMenu();
    } else if (detail) {
        mItemBoxGrid.ShowSlotHelp();
    } else if (category) {
        mItemBoxGrid.CursorToTabs();
    }

    u8 helpId = mItemBoxGrid.GetHelpRow();
    mTitleAHelp.layoutHelpRow(helpId);
}

// Closed: the screen goes away.
void CMenuShopSell::waitClose() {
    if (mTitleAHelp.isIdle() &&
        mItemBoxGrid.IsIdle()) {
        mRemoveRequest = true;
    }
}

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
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CBgTexApi.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/cf/CItem.hpp" // ItemKind

CMenuShopSell::CMenuShopSell(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mItemBoxGrid(0, 0, nullptr, 1) {
    mState = SHOP_SELL_STATE_HANDLE_PHASE0;
}

CMenuShopSell::~CMenuShopSell() {}

void CMenuShopSell::Init() {
    cf::CfGameManager::setTimeStop(true);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_shop", "name", 3), 7);
    mTitleAHelp.load();

    mItemBoxGrid = CItemBoxGrid(CItemBoxGrid::ITEM_GRID_SELL, 0, nullptr, 1);
    mItemBoxGrid.ClearListSlots();
    mItemBoxGrid.PushToList(ITEM_KIND_WEAPON);
    mItemBoxGrid.PushToList(ITEM_KIND_HEAD);
    mItemBoxGrid.PushToList(ITEM_KIND_BODY);
    mItemBoxGrid.PushToList(ITEM_KIND_ARM);
    mItemBoxGrid.PushToList(ITEM_KIND_WAIST);
    mItemBoxGrid.PushToList(ITEM_KIND_LEGG);
    mItemBoxGrid.PushToList(ITEM_KIND_MATERIAL);
    mItemBoxGrid.PushToList(ITEM_KIND_ARTS);
    mItemBoxGrid.PushToList(ITEM_KIND_GEM);
    mItemBoxGrid.PushToList(ITEM_KIND_CRYSTAL);
    mItemBoxGrid.PushToList(ITEM_KIND_COLLECT);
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
    case SHOP_SELL_STATE_HANDLE_PHASE0:
        HandlePhase0();
        break;
    case SHOP_SELL_STATE_HANDLE_PHASE1:
        HandlePhase1();
        break;
    case SHOP_SELL_STATE_HANDLE_PHASE2:
        HandlePhase2();
        break;
    case SHOP_SELL_STATE_HANDLE_PHASE3:
        markClosing();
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
    if (isMenuEnabled() == 0) return;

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

void CMenuShopSell::HandlePhase0() {
    if (mBgTex.isLoaded() != 0 && mTitleAHelp.isInitialized() != 0 &&
        mItemBoxGrid.IsItemBoxReady() != 0) {
        mTitleAHelp.beginOpen();
        mItemBoxGrid.InitItemDisplay();
        mState = SHOP_SELL_STATE_HANDLE_PHASE1;
        playUISound(0x6d);
    }
}

void CMenuShopSell::HandlePhase1() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxGrid.IsIdle() != 0) {
        mState = SHOP_SELL_STATE_HANDLE_PHASE2;
    }
}

// Input of the menu. The bit positions differ between Classic Controller and Wiimote/Nunchuk.
void CMenuShopSell::HandlePhase2() {
    if (CMenuTutorial::isCreated() != 0) return;

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 select;
    u32 cancel;
    u32 left;
    u32 right;
    u32 down;
    u32 up;
    u32 sort;
    u32 detail;
    u32 category;
    if (cf::CfGameManager::isClassicController(-1) != 0) {

        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> 24) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> 9) & 1;
        category = (pad->mPad.mPressedButtonFlags >> 10) & 1;
    } else {

        left = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        right = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        sort = (pad->mPad.mPressedButtonFlags >> 11) & 1;
        detail = (pad->mPad.mPressedButtonFlags >> 9) & 1;
        category = (pad->mPad.mPressedButtonFlags >> 6) & 1;
    }

    if (select) {
        mItemBoxGrid.HandleConfirmBtn();
    } else if (cancel) {
        if (mItemBoxGrid.IsItemBoxActive() != 0) {
            mItemBoxGrid.HandleCancelBtn(0);
        } else {
            mTitleAHelp.beginClose();
            mItemBoxGrid.AdvanceBoxState();
            mState = SHOP_SELL_STATE_HANDLE_PHASE3;
        }
    } else if (left) {
        mItemBoxGrid.GridMoveCursorLeft();
    } else if (right) {
        mItemBoxGrid.GridMoveCursorRight();
    } else if (down) {
        mItemBoxGrid.GridMoveCursorDown();
    } else if (up) {
        mItemBoxGrid.GridMoveCursorUp();
    } else if (sort) {
        mItemBoxGrid.OpenSortMenu();
    } else if (detail) {
        mItemBoxGrid.tick();
    } else if (category) {
        mItemBoxGrid.SelectCatRow();
    }

    u8 prompt = mItemBoxGrid.GetPromptState();
    mTitleAHelp.layoutHelpRow(prompt);
}

void CMenuShopSell::markClosing() {
    if (mTitleAHelp.isIdle() != 0 &&
        mItemBoxGrid.IsIdle() != 0) {
        mRemoveRequest = 1;
    }
}

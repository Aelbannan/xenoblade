
#include <types.h>
#include "kyoshin/CTaskGame.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include <revolution/gx/GXPixel.h>
#include <revolution/gx/GXTypes.h>
#include <nw4r/lyt/lyt_drawInfo.h>

#include "kyoshin/menu/CMenuSelectShop.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/menu/CMenuShopBuy.hpp"
#include "kyoshin/menu/CMenuShopSell.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuSelectShop::CMenuSelectShop(CScn* scene, u32 id)
    : mScene(scene), mMemRegion(), mSelShop(), mCursor(nullptr) {
    mState = SHOP_SELECT_STATE_SHOW;
    mSelIndex = 0;
    mShopListId = id;
}

CMenuSelectShop::~CMenuSelectShop() {}

void CMenuSelectShop::Init() {
    mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x2000,
                            "CMenuSelectShop", 0);

    CLayoutRegionScope region(&mMemRegion);

    {
        CSelShopWin tempShop;
        mSelShop.mMemRegion = tempShop.mMemRegion;
        mSelShop.mFileHandle = tempShop.mFileHandle;
        mSelShop.mAccessor = tempShop.mAccessor;
        mSelShop.mLayout = tempShop.mLayout;
        mSelShop.mAnimTransform = tempShop.mAnimTransform;
        mSelShop.mIsLayoutBuilt = tempShop.mIsLayoutBuilt;
        mSelShop.mIsLoaded = tempShop.mIsLoaded;
        mSelShop.mAnimState = tempShop.mAnimState;
        mSelShop.mAnimActive = tempShop.mAnimActive;
    }

    mSelShop.loadShopWinArc();

    mCursor = CCur18(CUICfManager::getArcResourceAccessor());

    mCursor.initLayout();

    playUISound(0x29);

    mScene->addRenderCB(this, 0xd, 0);

    mMemRegion.validateHeap();
}

void CMenuSelectShop::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mSelShop.teardownShopWin();
    mCursor.cleanup();
    mMemRegion.deleteRegion();
    sInstance = nullptr;
}

void CMenuSelectShop::Move() {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;
    if (CMenuShopBuy::isCreated() || CMenuShopSell::isCreated())
        return;

    switch (mState) {
    case SHOP_SELECT_STATE_SHOW:
        State0Show();
        break;
    case SHOP_SELECT_STATE_CURSOR:
        State1Cursor();
        break;
    case SHOP_SELECT_STATE_INPUT:
        State2Input();
        break;
    case SHOP_SELECT_STATE_CLOSING:
        State3Done();
        break;
    }

    mSelShop.driveShopWinAnim();
    mCursor.Update();
}

// Everything has loaded: open.
void CMenuSelectShop::State0Show() {
    if (mSelShop.isShopWinLoaded() != 0) {
        mSelShop.showShopWin();
        mState = SHOP_SELECT_STATE_CURSOR;
    }
}

// The window is open: the cursor goes to the chosen line.
void CMenuSelectShop::State1Cursor() {
    if (mSelShop.isShopWinAnimActive() != 0) {
        mCursor.SetVisible(1);
        nw4r::math::VEC3 out = mSelShop.getPanePos((u8)mSelIndex);
        mCursor.setRootPaneTranslate(&out);
        mState = SHOP_SELECT_STATE_INPUT;
    }
}

// Input while the window is open.
void CMenuSelectShop::State2Input() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    u32 upButton, downButton, okButton, closeButton;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 p = pad->mPad.mPressedButtonFlags;
        u32 f = pad->mTurboPressButtonFlags;
        upButton = (f & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        downButton = (f & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        okButton = (p >> 21) & 1;
        closeButton = (p >> 22) & 1;
    } else {
        u32 p = pad->mPad.mPressedButtonFlags;
        u32 f = pad->mTurboPressButtonFlags;
        upButton = (f & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        downButton = (f & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        okButton = (p >> 4) & 1;
        closeButton = (p >> 5) & 1;
    }

    if (upButton != 0) {
        // DPAD left: decrease the selection, wrapping 0 -> 2.
        s32 v = (s32)mSelIndex - 1;
        mSelIndex = (u32)v;
        if (v < 0) mSelIndex = 2;
        playUISound(1);
        nw4r::math::VEC3 out = mSelShop.getPanePos((u8)mSelIndex);
        mCursor.setRootPaneTranslate(&out);
    } else if (downButton != 0) {
        // DPAD right: increase the selection, wrapping 2 -> 0.
        s32 v = (s32)mSelIndex + 1;
        mSelIndex = (u32)v;
        if (v > 2) mSelIndex = 0;
        playUISound(1);
        nw4r::math::VEC3 out = mSelShop.getPanePos((u8)mSelIndex);
        mCursor.setRootPaneTranslate(&out);
    } else if (okButton != 0) {
        // Buy, sell, or leave.
        switch ((s32)mSelIndex) {
        case 0:
            CUICfManager::queueShopBuyMenu(mShopListId);
            playUISound(3);
            break;
        case 1:
            CUICfManager::queueShopSellMenu();
            playUISound(3);
            break;
        case 2:
            mState = SHOP_SELECT_STATE_CLOSING;
            mSelShop.hideShopWin();
            mCursor.SetVisible(0);
            break;
        }
    } else if (closeButton != 0) {
        // Other dpad direction: close the shop window and leave this state.
        mState = SHOP_SELECT_STATE_CLOSING;
        mSelShop.hideShopWin();
        mCursor.SetVisible(0);
    }
}

void CMenuSelectShop::State3Done() {
    if (mSelShop.isShopWinAnimActive() != 0) {
        mState = SHOP_SELECT_STATE_CLOSED;
        mRemoveRequest = 1;
    }
}

void CMenuSelectShop::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mSelShop.drawShopWin(&drawInfo);
    if ((s32)mSelIndex >= 0)
        mCursor.DrawLayout(&drawInfo);
}

CMenuSelectShop* CMenuSelectShop::create(CProcess* parent, CScn* pScene, u32 id) {
    if (sInstance != nullptr)
        return nullptr;

    CMenuSelectShop* obj =
        new (CWorkThreadSystem::getWorkMem())
            CMenuSelectShop(pScene, id);
    sInstance = obj;
    obj->Regist(parent, 0);
    return sInstance;
}

CMenuSelectShop* CMenuSelectShop::getInstance() { return sInstance; }

CMenuSelectShop* CMenuSelectShop::sInstance = nullptr;

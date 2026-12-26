#include <types.h>

#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <revolution/gx/GXPixel.h>
#include <nw4r/lyt.h>
#include "kyoshin/menu/CMenuTitle.hpp"
#include "kyoshin/MenuUtil.hpp"

CMenuTitle::CMenuTitle(CScn* scene, ITitleMenu* action) : mScene(scene) {
    mState = STATE_INIT;
    mActive = 1;
    mInputLock = 1;
    mIdleFrames = 10.0f;
    mTitle.mpAction = action;
}

CMenuTitle::~CMenuTitle() {}

void CMenuTitle::Init() {
    mScene->addRenderCB(this, 0xd, 1);
    mTitle.startLoad();
}

void CMenuTitle::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    mTitle.teardown();
    sInstance = nullptr;
}

// Runs the current step.
void CMenuTitle::Move() {
    (this->*sStateFuncs[mState])();
    mTitle.update();
}

void CMenuTitle::cbRenderBefore(CScn*) {
    if (mActive != 0) {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        mTitle.draw(&drawInfo);
    }
}

CMenuTitle* CMenuTitle::sInstance;

CMenuTitle* CMenuTitle::create(CProcess* parent, CScn* scene, ITitleMenu* action) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuTitle* menu = new (CWorkThreadSystem::getWorkMem()) CMenuTitle(scene, action);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

void CMenuTitle::stepInit() { mState = STATE_LOADING; }

void CMenuTitle::stepLoading() {
    if (mTitle.isLoadDone()) {
        mState = STATE_OPEN;
    }
}

void CMenuTitle::stepOpen() {
    mState = STATE_OPENING;
    mTitle.beginOpen();
}

void CMenuTitle::stepOpening() {
    if (mTitle.isIdle()) {
        mState = STATE_ANY_KEY;
    }
}

void CMenuTitle::stepAnyKey() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    u32 mask = (cf::CfGameManager::isClassicController(-1))
                   ? PAD_INPUT_FLAG_CLASSIC_ALL | PAD_INPUT_FLAG_DPAD | PAD_INPUT_FLAG_PLUS | PAD_INPUT_FLAG_MINUS
                   : PAD_INPUT_FLAG_CORE_ALL;
    if (pad->mPad.mPressedButtonFlags & mask) {
        mState = STATE_OPENING_MENU;
        mTitle.decideAnyKey();
        mIdleFrames = 10.0f;
    }
}

void CMenuTitle::stepOpeningMenu() {
    // A button skips the rest of the animation.
    if (!mTitle.isIdle()) {
        cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
        u32 mask = (cf::CfGameManager::isClassicController(-1))
                       ? PAD_INPUT_FLAG_CLASSIC_ALL | PAD_INPUT_FLAG_DPAD | PAD_INPUT_FLAG_PLUS | PAD_INPUT_FLAG_MINUS
                       : PAD_INPUT_FLAG_CORE_ALL;
        if (pad->mPad.mPressedButtonFlags & mask) {
            mTitle.skipIn();
        }
        mIdleFrames = 0.0f;
    } else {
        // The input starts 10 frames after the menu has opened.
        mIdleFrames += 1.0f;
        if (mIdleFrames < 10.0f) {
            return;
        }
        mIdleFrames = 10.0f;
        mState = STATE_SELECT;
    }
}

void CMenuTitle::stepSelect() {
    if (mActive == 0 || mInputLock != 0) {
        return;
    }

    {
        cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

        s32 controllerType = cf::CfGameManager::isClassicController(-1);
        u32 turbo;
        u32 pressed;
        u32 confirm;
        u32 cancel;
        u32 down;
        u32 up;
        if (controllerType != 0) {
            turbo = pad->mTurboPressButtonFlags;
            pressed = pad->mPad.mPressedButtonFlags;
            confirm = (pressed >> PAD_INPUT_CLASSIC_A) & 1;
            cancel = (pressed >> PAD_INPUT_CLASSIC_B) & 1;
            up = !!(turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
            down = !!(turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        } else {
            turbo = pad->mTurboPressButtonFlags;
            pressed = pad->mPad.mPressedButtonFlags;
            confirm = (pressed >> PAD_INPUT_CORE_A) & 1;
            cancel = (pressed >> PAD_INPUT_CORE_B) & 1;
            up = !!(turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
            down = !!(turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        }

        if (confirm != 0) {
            if (mTitle.confirmSelection() != 0) {
                mState = STATE_DECIDING;
            }
        } else if (cancel != 0) {
            mState = STATE_CLOSING_MENU;
            mTitle.beginClose();
        } else if (up != 0) {
            mTitle.moveCursorUp();
        } else if (down != 0) {
            mTitle.moveCursorDown();
        }
    }
}

void CMenuTitle::stepClosingMenu() {
    if (mTitle.isIdle()) {
        mState = STATE_OPEN;
    }
}

void CMenuTitle::stepDeciding() {
    if (mTitle.isIdle()) {
        mState = STATE_DECIDED;
    }
}

void CMenuTitle::stepDecided() {}

CMenuTitle::StateFunc CMenuTitle::sStateFuncs[10] = {
    &CMenuTitle::stepInit,
    &CMenuTitle::stepLoading,
    &CMenuTitle::stepOpen,
    &CMenuTitle::stepOpening,
    &CMenuTitle::stepAnyKey,
    &CMenuTitle::stepOpeningMenu,
    &CMenuTitle::stepSelect,
    &CMenuTitle::stepClosingMenu,
    &CMenuTitle::stepDeciding,
    &CMenuTitle::stepDecided,
};

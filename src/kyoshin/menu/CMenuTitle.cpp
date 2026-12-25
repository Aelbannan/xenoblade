#include <types.h>

#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include <revolution/gx/GXPixel.h>
#include <nw4r/lyt.h>
#include "kyoshin/menu/CMenuTitle.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

CMenuTitle::CMenuTitle(CScn* scene, ITitleMenu* action) : mScene(scene) {
    mState = STATE_INIT;
    mInputEnable = 1;
    mInputLock = 1;
    mProgress = 10.0f;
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
    if (mInputEnable != 0) {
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

void CMenuTitle::stateSetReady() { mState = STATE_LOADING; }

void CMenuTitle::stateOnLoadDone() {
    if (mTitle.isLoadDone()) {
        mState = STATE_OPEN;
    }
}

void CMenuTitle::stateShowSub() {
    mState = STATE_OPENING;
    mTitle.beginOpen();
}

void CMenuTitle::stateOnAnimDone4() {
    if (mTitle.isIdle()) {
        mState = STATE_ANY_KEY;
    }
}

void CMenuTitle::statePollPress() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

    u32 mask = (cf::CfGameManager::isClassicController(-1) != 0)
                   ? PAD_INPUT_FLAG_CLASSIC_ALL | PAD_INPUT_FLAG_DPAD | PAD_INPUT_FLAG_PLUS | PAD_INPUT_FLAG_MINUS
                   : PAD_INPUT_FLAG_CORE_ALL;
    if (pad->mPad.mPressedButtonFlags & mask) {
        mState = STATE_OPENING_MENU;
        mTitle.decideAnyKey();
        mProgress = 10.0f;
    }
}

void CMenuTitle::stateAdvanceProgress() {
    // Sub-menu still closed: poll input and open it on the activation mask.
    if (mTitle.isIdle() == 0) {
        cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
        u32 mask = (cf::CfGameManager::isClassicController(-1) != 0)
                       ? PAD_INPUT_FLAG_CLASSIC_ALL | PAD_INPUT_FLAG_DPAD | PAD_INPUT_FLAG_PLUS | PAD_INPUT_FLAG_MINUS
                       : PAD_INPUT_FLAG_CORE_ALL;
        if (pad->mPad.mPressedButtonFlags & mask) {
            mTitle.skipIn();
        }
        mProgress = 0.0f;
    } else {
        // Sub-menu open: advance the progress float toward its threshold.
        mProgress += 1.0f;
        if (mProgress < 10.0f) {
            return;
        }
        mProgress = 10.0f;
        mState = STATE_SELECT;
    }
}

void CMenuTitle::stateHandleInput() {
    if (mInputEnable == 0 || mInputLock != 0) {
        return;
    }

    {
        cf::CfPadData* pad = cf::CfGameManager::getCfPadData();

        // The bit positions differ between Classic Controller and Wiimote/Nunchuk.
        s32 controllerType = cf::CfGameManager::isClassicController(-1);
        u32 turbo;
        u32 pressed;
        u32 trigger1;
        u32 trigger2;
        u32 cancelButton;
        u32 dirButton;
        if (controllerType != 0) {
            turbo = pad->mTurboPressButtonFlags;
            pressed = pad->mPad.mPressedButtonFlags;
            trigger1 = (pressed >> 21) & 1;
            trigger2 = (pressed >> 22) & 1;
            dirButton = !!(turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
            cancelButton = !!(turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        } else {
            turbo = pad->mTurboPressButtonFlags;
            pressed = pad->mPad.mPressedButtonFlags;
            trigger1 = (pressed >> 4) & 1;
            trigger2 = (pressed >> 5) & 1;
            dirButton = !!(turbo & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP));
            cancelButton = !!(turbo & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN));
        }

        if (trigger1 != 0) {
            if (mTitle.confirmSelection() != 0) {
                mState = STATE_DECIDING;
            }
        } else if (trigger2 != 0) {
            mState = STATE_CLOSING_MENU;
            mTitle.beginClose();
        } else if (dirButton != 0) {
            mTitle.moveCursorUp();
        } else if (cancelButton != 0) {
            mTitle.moveCursorDown();
        }
    }
}

void CMenuTitle::stateOnAnimDone2() {
    if (mTitle.isIdle()) {
        mState = STATE_OPEN;
    }
}

void CMenuTitle::stateOnAnimDone9() {
    if (mTitle.isIdle()) {
        mState = STATE_DECIDED;
    }
}

void CMenuTitle::stateNoop() {}

CMenuTitle::StateFunc CMenuTitle::sStateFuncs[10] = {
    &CMenuTitle::stateSetReady,
    &CMenuTitle::stateOnLoadDone,
    &CMenuTitle::stateShowSub,
    &CMenuTitle::stateOnAnimDone4,
    &CMenuTitle::statePollPress,
    &CMenuTitle::stateAdvanceProgress,
    &CMenuTitle::stateHandleInput,
    &CMenuTitle::stateOnAnimDone2,
    &CMenuTitle::stateOnAnimDone9,
    &CMenuTitle::stateNoop,
};


#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuMapSelectSC.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/MenuUtil.hpp"

#include "kyoshin/CScrollBar.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/CTaskGame.hpp"

#include <new>
#include <cstring>
#include <revolution/gx/GXPixel.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"

CMenuMapSelectSC::CMenuMapSelectSC(CScn* scene)
    : mScene(scene), mTitleAHelp(nullptr, 0), mState(MAP_SELECT_SC_STATE_LOADING), mTimer(0.0f) {}

CMenuMapSelectSC::~CMenuMapSelectSC() {}

void CMenuMapSelectSC::Init() {
    cf::CfGameManager::setTimeStop(1);

    char* name = BdatGetStrByTableKey("MNU_map", "name", 1);

    mTitleAHelp = CTitleAHelp(name, 0x4a);

    mTitleAHelp.load();

    mFade = CFade();

    mFade.StartLoad();

    mFloorMap = CFloorMap();

    mScene->addRenderCB(this, 0xd, 1);
}

void CMenuMapSelectSC::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->setDrawEnabled(1);

    mScene->removeRenderCB(this);

    mTitleAHelp.teardown();
    mFade.Unload();
    mFloorMap.Teardown();

    sInstance = nullptr;
    cf::CfGameManager::setTimeStop(0);
}

void CMenuMapSelectSC::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    switch (mState) {
    case MAP_SELECT_SC_STATE_LOADING:
        beginFadeIn();
        break;
    case MAP_SELECT_SC_STATE_FLOOR_SETUP:
        loadFloorMap();
        break;
    case MAP_SELECT_SC_STATE_FLOOR_LOAD:
        openFloorMap();
        break;
    case MAP_SELECT_SC_STATE_WAIT_FLOOR_FADE:
        if (mFade.IsIdle()) {
            mState = MAP_SELECT_SC_STATE_FLOOR_MAP;
        }
        break;
    case MAP_SELECT_SC_STATE_FLOOR_MAP:
        handleInput();
        break;
    case MAP_SELECT_SC_STATE_CLOSING:
        close();
        break;
    case MAP_SELECT_SC_STATE_JUMP:
        jumpToLandmark();
        break;
    case MAP_SELECT_SC_STATE_DONE:
        mRemoveRequest = true;
        break;
    }
    mTitleAHelp.updateHelp();
    mFade.Update();
    mFloorMap.UpdateFrame();
}

void CMenuMapSelectSC::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (!isMenuEnabled()) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mFloorMap.Draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    mFade.Draw(&drawInfo);
}

CMenuMapSelectSC* CMenuMapSelectSC::sInstance;

CMenuMapSelectSC* CMenuMapSelectSC::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    playUISound(4);
    CMenuMapSelectSC* obj = new (CWorkThreadSystem::getWorkMem()) CMenuMapSelectSC(scene);
    CMenuMapSelectSC::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuMapSelectSC::sInstance;
}

bool CMenuMapSelectSC::isCreated() { return sInstance != nullptr; }

// The title bar and the fade are loaded: hide the game.
void CMenuMapSelectSC::beginFadeIn() {
    if (mTitleAHelp.isInitialized() && mFade.IsReady()) {
        mFade.FadeIn();
        mState = MAP_SELECT_SC_STATE_FLOOR_SETUP;
    }
}

// The game is hidden: load the maps of the area the party is in.
void CMenuMapSelectSC::loadFloorMap() {
    if (mFade.IsIdle()) {
        mScene->setDrawEnabled(0);
        mFloorMap.SetMapTable((u8)gCurFldMapRow);
        mFloorMap.LoadMapFiles();
        mState = MAP_SELECT_SC_STATE_FLOOR_LOAD;
        CUIWindowManager::closeAll(1, 0);
    }
}

// The maps are loaded: show them.
void CMenuMapSelectSC::openFloorMap() {
    if (mFloorMap.IsReady()) {
        mTitleAHelp.setTitleVisible(false);
        char* name = BdatGetStrByTableKey("MNU_map", "name", 3);
        mTitleAHelp.setInfoText(name);
        if (getGameFlag(0x3212) != 0) {
            mTitleAHelp.setCautionVisible(true);
        }
        mTitleAHelp.layoutHelpRow(0);
        mTitleAHelp.beginOpen();
        mFloorMap.LoadStageLayout();
        playUISound(0x6d);
        mFade.FadeOut();
        mState = MAP_SELECT_SC_STATE_WAIT_FLOOR_FADE;
    }
}

// Input on the map.
void CMenuMapSelectSC::handleInput() {
    if (mFloorMap.IsScrolling()) {
        return;
    }

    mTimer += 1.0f;
    if (mTimer > 10.0f) {
        mTimer = 10.0f;
    }

    if (cf::CfGameManager::isClassicController(-1)) {
        // Classic controller layout.
        if (mFloorMap.HasCursorRow()) {
            if (mFloorMap.GetFloorCount() > 1 && mFloorMap.IsListVisible()) {
                mTitleAHelp.layoutHelpRow(0x4b);
            } else {
                mTitleAHelp.layoutHelpRow(0x4c);
            }
        } else {
            if (mFloorMap.GetFloorCount() > 1 && mFloorMap.IsListVisible()) {
                mTitleAHelp.layoutHelpRow(0x4d);
            } else {
                mTitleAHelp.layoutHelpRow(0x4e);
            }
        }
        mFloorMap.SetFloorArrowVisible(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) != 0 &&
            mFloorMap.GetFloorCount() > 1 &&
            mFloorMap.IsListActive() &&
            !mFloorMap.IsSysWinBusy()) {
            mFloorMap.ShowPrevFloor();
            return;
        }
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) != 0 &&
            mFloorMap.GetFloorCount() > 1 &&
            mFloorMap.IsListActive() &&
            !mFloorMap.IsSysWinBusy()) {
            mFloorMap.ShowNextFloor();
            return;
        }

        if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
            mFloorMap.Confirm();
            if (mFloorMap.GetSelectedLandmark() != 0) {
                mFade.FadeIn();
                mState = MAP_SELECT_SC_STATE_JUMP;
            }
        } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            if (mFloorMap.IsAskActive()) {
                mFloorMap.CancelAsk();
            } else if (!mFloorMap.IsSysWinBusy()) {
                mFade.FadeIn();
                mState = MAP_SELECT_SC_STATE_CLOSING;
                playUISound(6);
            } else {
                mFloorMap.Confirm();
            }
        } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_X) != 0) {
            if (!mFloorMap.IsSysWinBusy()) {
                mFade.FadeIn();
                mState = MAP_SELECT_SC_STATE_CLOSING;
                playUISound(6);
            }
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_UP) != 0) {
            mFloorMap.CursorUp();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN) != 0) {
            mFloorMap.CursorDown();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LEFT) != 0) {
            mFloorMap.CursorPageUp();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_RIGHT) != 0) {
            mFloorMap.CursorPageDown();
        } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_Y) != 0) {
            mFloorMap.ToggleList();
        } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0) {
            mFloorMap.ToggleLegend();
        } else {
            // No button pressed: move the view with the held stick; when nothing
            // is held the map goes to the landmark under the cursor.
            u32 idle = 1;
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_UP) != 0) {
                mFloorMap.MoveViewUp();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) != 0) {
                mFloorMap.MoveViewDown();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_LEFT) != 0) {
                mFloorMap.MoveViewLeft();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_RIGHT) != 0) {
                mFloorMap.MoveViewRight();
                idle = 0;
            }
            if (idle != 0) {
                mFloorMap.MoveToCursorRow();
            }
        }
    } else {
        // Wiimote/Nunchuk layout.
        if (mFloorMap.HasCursorRow()) {
            if (mFloorMap.GetFloorCount() > 1 && mFloorMap.IsListVisible()) {
                mTitleAHelp.layoutHelpRow(0x4b);
            } else {
                mTitleAHelp.layoutHelpRow(0x4c);
            }
        } else {
            if (mFloorMap.GetFloorCount() > 1 && mFloorMap.IsListVisible()) {
                mTitleAHelp.layoutHelpRow(0x4d);
            } else {
                mTitleAHelp.layoutHelpRow(0x4e);
            }
        }
        mFloorMap.SetFloorArrowVisible(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 &&
            mFloorMap.GetFloorCount() > 1 &&
            mFloorMap.IsListActive() &&
            !mFloorMap.IsSysWinBusy()) {
            mTitleAHelp.layoutHelpRow(0x4f);
            if (mTimer > 1.0f) {
                playUISound(2);
            }
            mTimer = 0.0f;
            mFloorMap.SetFloorArrowVisible(1);
            if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_UP) != 0) {
                mFloorMap.ShowPrevFloor();
            } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN) != 0) {
                mFloorMap.ShowNextFloor();
            }
        } else {
            if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0) {
                mFloorMap.Confirm();
                if (mFloorMap.GetSelectedLandmark() != 0) {
                    mFade.FadeIn();
                    mState = MAP_SELECT_SC_STATE_JUMP;
                }
            } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
                if (mFloorMap.IsAskActive()) {
                    mFloorMap.CancelAsk();
                } else if (!mFloorMap.IsSysWinBusy()) {
                    mFade.FadeIn();
                    mState = MAP_SELECT_SC_STATE_CLOSING;
                    playUISound(6);
                } else {
                    mFloorMap.Confirm();
                }
            } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0) {
                if (!mFloorMap.IsSysWinBusy()) {
                    mFade.FadeIn();
                    mState = MAP_SELECT_SC_STATE_CLOSING;
                    playUISound(6);
                }
            } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_UP) != 0) {
                mFloorMap.CursorUp();
            } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN) != 0) {
                mFloorMap.CursorDown();
            } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LEFT) != 0) {
                mFloorMap.CursorPageUp();
            } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_RIGHT) != 0) {
                mFloorMap.CursorPageDown();
            } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_FS_C) != 0) {
                mFloorMap.ToggleList();
            } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_PLUS) != 0) {
                mFloorMap.ToggleLegend();
            } else {
                u32 idle = 1;
                if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_UP) != 0) {
                    mFloorMap.MoveViewUp();
                    idle = 0;
                }
                if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) != 0) {
                    mFloorMap.MoveViewDown();
                    idle = 0;
                }
                if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_LEFT) != 0) {
                    mFloorMap.MoveViewLeft();
                    idle = 0;
                }
                if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_RIGHT) != 0) {
                    mFloorMap.MoveViewRight();
                    idle = 0;
                }
                if (idle != 0) {
                    mFloorMap.MoveToCursorRow();
                }
            }
        }
    }
}

// The map is hidden: leave.
void CMenuMapSelectSC::close() {
    if (mFade.IsIdle()) {
        mFloorMap.Teardown();
        mState = MAP_SELECT_SC_STATE_DONE;
    }
}

// The map is hidden: go to the landmark that was picked.
void CMenuMapSelectSC::jumpToLandmark() {
    if (mFade.IsIdle()) {
        cf::CfGameManager::warpToLandmark(mFloorMap.GetSelectedLandmark(), 0);
        mState = MAP_SELECT_SC_STATE_DONE;
    }
}

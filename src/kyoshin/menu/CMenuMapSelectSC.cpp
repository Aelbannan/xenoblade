
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuMapSelectSC.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

#include "kyoshin/CScrollBar.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/CTaskGame.hpp"

#include <new>
#include <cstring>
#include <revolution/gx/GXPixel.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"

CMenuMapSelectSC::CMenuMapSelectSC(CScn* scene)
    : mScene(scene), mTitleAHelp(nullptr, 0), mState(MAP_SELECT_SC_STATE_WAIT_READY), mTimer(0.0f) {}

CMenuMapSelectSC::~CMenuMapSelectSC() {}

void CMenuMapSelectSC::Init() {
    cf::CfGameManager::setTimeStop(1);

    char* name = BdatTouchStringCell("MNU_map", "name", 1);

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
    case MAP_SELECT_SC_STATE_WAIT_READY:
        beginFadeIn();
        break;
    case MAP_SELECT_SC_STATE_PREP_FLOOR_MAP:
        prepareFloorMap();
        break;
    case MAP_SELECT_SC_STATE_SHOW_MAP_TEXT:
        showMapText();
        break;
    case MAP_SELECT_SC_STATE_FADE_OUT:
        if (mFade.IsVisible() != 0) {
            mState = MAP_SELECT_SC_STATE_HANDLE_INPUT;
        }
        break;
    case MAP_SELECT_SC_STATE_HANDLE_INPUT:
        handleInput();
        break;
    case MAP_SELECT_SC_STATE_RESET_IDLE:
        resetFloorMapIdle();
        break;
    case MAP_SELECT_SC_STATE_COMMIT_IDLE:
        commitCursorIdle();
        break;
    case MAP_SELECT_SC_STATE_DONE:
        mRemoveRequest = 1;
        break;
    }
    mTitleAHelp.updateHelp();
    mFade.Update();
    mFloorMap.UpdateFrame();
}

void CMenuMapSelectSC::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (isMenuEnabled() == 0) return;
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

// World-map phase 0: wait for the title/help bar and fade to be ready, then
// start the fade-in animation and advance to phase 1.
void CMenuMapSelectSC::beginFadeIn() {
    if (mTitleAHelp.isInitialized() && mFade.IsReady()) {
        mFade.In();
        mState = MAP_SELECT_SC_STATE_PREP_FLOOR_MAP;
    }
}

// World-map phase 2: once the fade has finished hiding, prepare the floor map
// for the current map id, start its file loads, advance to phase 3 and play
// the confirm sound.
void CMenuMapSelectSC::prepareFloorMap() {
    if (mFade.IsVisible() != 0) {
        mScene->setDrawEnabled(0);
        mFloorMap.SetMapTable((u8)gCurFldMapRow);
        mFloorMap.LoadMapFiles();
        mState = MAP_SELECT_SC_STATE_SHOW_MAP_TEXT;
        CUIWindowManager::closeAll(1, 0);
    }
}

// World-map phase 2: once the scrollbar is visible, populate the title/help
// bar text for the current map, start its animation and advance to phase 3.
void CMenuMapSelectSC::showMapText() {
    if (mFloorMap.IsReady() != 0) {
        mTitleAHelp.setTitleVisible(false);
        char* name = BdatTouchStringCell("MNU_map", "name", 3);
        mTitleAHelp.setInfoText(name);
        if (getGameFlag(0x3212) != 0) {
            mTitleAHelp.setCautionVisible(true);
        }
        mTitleAHelp.layoutHelpRow(0);
        mTitleAHelp.beginOpen();
        mFloorMap.LoadStageLayout();
        playUISound(0x6d);
        mFade.FadeOut();
        mState = MAP_SELECT_SC_STATE_FADE_OUT;
    }
}

// Input on the map.
void CMenuMapSelectSC::handleInput() {
    if (mFloorMap.IsScrolling() != 0) {
        return;
    }

    mTimer += 1.0f;
    if (mTimer > 10.0f) {
        mTimer = 10.0f;
    }

    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // Classic controller layout.
        if (mFloorMap.HasCursorRow() != 0) {
            if (mFloorMap.GetBdatMaxRow() > 1 && mFloorMap.IsListVisible() != 0) {
                mTitleAHelp.layoutHelpRow(0x4b);
            } else {
                mTitleAHelp.layoutHelpRow(0x4c);
            }
        } else {
            if (mFloorMap.GetBdatMaxRow() > 1 && mFloorMap.IsListVisible() != 0) {
                mTitleAHelp.layoutHelpRow(0x4d);
            } else {
                mTitleAHelp.layoutHelpRow(0x4e);
            }
        }
        mFloorMap.SetFloorArrowVisible(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) != 0 &&
            mFloorMap.GetBdatMaxRow() > 1 &&
            mFloorMap.IsListActive() != 0 &&
            mFloorMap.IsSysWinBusy() == 0) {
            mFloorMap.ShowPrevFloor();
            return;
        }
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) != 0 &&
            mFloorMap.GetBdatMaxRow() > 1 &&
            mFloorMap.IsListActive() != 0 &&
            mFloorMap.IsSysWinBusy() == 0) {
            mFloorMap.ShowNextFloor();
            return;
        }

        if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
            mFloorMap.OpenRowWindow();
            if (mFloorMap.GetSelectedLandmark() != 0) {
                mFade.In();
                mState = MAP_SELECT_SC_STATE_COMMIT_IDLE;
            }
        } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            if (mFloorMap.IsAskActive() != 0) {
                mFloorMap.CancelAsk();
            } else if (mFloorMap.IsSysWinBusy() == 0) {
                mFade.In();
                mState = MAP_SELECT_SC_STATE_RESET_IDLE;
                playUISound(6);
            } else {
                mFloorMap.OpenRowWindow();
            }
        } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CLASSIC_X) != 0) {
            if (mFloorMap.IsSysWinBusy() == 0) {
                mFade.In();
                mState = MAP_SELECT_SC_STATE_RESET_IDLE;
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
            u32 flag = 1;
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_UP) != 0) {
                mFloorMap.MoveViewUp();
                flag = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) != 0) {
                mFloorMap.MoveViewDown();
                flag = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_LEFT) != 0) {
                mFloorMap.MoveViewLeft();
                flag = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_RIGHT) != 0) {
                mFloorMap.MoveViewRight();
                flag = 0;
            }
            if (flag != 0) {
                mFloorMap.MoveToCursorRow();
            }
        }
    } else {
        // Wiimote/Nunchuk layout.
        if (mFloorMap.HasCursorRow() != 0) {
            if (mFloorMap.GetBdatMaxRow() > 1 && mFloorMap.IsListVisible() != 0) {
                mTitleAHelp.layoutHelpRow(0x4b);
            } else {
                mTitleAHelp.layoutHelpRow(0x4c);
            }
        } else {
            if (mFloorMap.GetBdatMaxRow() > 1 && mFloorMap.IsListVisible() != 0) {
                mTitleAHelp.layoutHelpRow(0x4d);
            } else {
                mTitleAHelp.layoutHelpRow(0x4e);
            }
        }
        mFloorMap.SetFloorArrowVisible(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 &&
            mFloorMap.GetBdatMaxRow() > 1 &&
            mFloorMap.IsListActive() != 0 &&
            mFloorMap.IsSysWinBusy() == 0) {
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
                mFloorMap.OpenRowWindow();
                if (mFloorMap.GetSelectedLandmark() != 0) {
                    mFade.In();
                    mState = MAP_SELECT_SC_STATE_COMMIT_IDLE;
                }
            } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
                if (mFloorMap.IsAskActive() != 0) {
                    mFloorMap.CancelAsk();
                } else if (mFloorMap.IsSysWinBusy() == 0) {
                    mFade.In();
                    mState = MAP_SELECT_SC_STATE_RESET_IDLE;
                    playUISound(6);
                } else {
                    mFloorMap.OpenRowWindow();
                }
            } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0) {
                if (mFloorMap.IsSysWinBusy() == 0) {
                    mFade.In();
                    mState = MAP_SELECT_SC_STATE_RESET_IDLE;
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
                u32 flag = 1;
                if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_UP) != 0) {
                    mFloorMap.MoveViewUp();
                    flag = 0;
                }
                if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) != 0) {
                    mFloorMap.MoveViewDown();
                    flag = 0;
                }
                if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_LEFT) != 0) {
                    mFloorMap.MoveViewLeft();
                    flag = 0;
                }
                if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_RIGHT) != 0) {
                    mFloorMap.MoveViewRight();
                    flag = 0;
                }
                if (flag != 0) {
                    mFloorMap.MoveToCursorRow();
                }
            }
        }
    }
}

// World-map phase 6: wait for the fade to finish hiding, then reset the
// floor map and move to phase 7 (idle).
void CMenuMapSelectSC::resetFloorMapIdle() {
    if (mFade.IsVisible()) {
        mFloorMap.Teardown();
        mState = MAP_SELECT_SC_STATE_DONE;
    }
}

// World-map phase 6 variant: after the fade completes, hand the selected
// floor-map cursor index to the game manager and move to phase 7 (idle).
void CMenuMapSelectSC::commitCursorIdle() {
    if (mFade.IsVisible()) {
        cf::CfGameManager::warpToLandmark(mFloorMap.GetSelectedLandmark(), 0);
        mState = MAP_SELECT_SC_STATE_DONE;
    }
}

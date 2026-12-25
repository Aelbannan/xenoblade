// The map screen.
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuMapSelect.hpp"
#include "kyoshin/CMainMenu.hpp"

#include <monolib/work/CWorkThreadSystem.hpp>
#include <monolib/util/MemManager.hpp>
#include <monolib/core/CPadManager.hpp>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include <monolib/scn/CScn.hpp>
#include "kyoshin/CTaskGame.hpp"
#include <revolution/GX.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CBgTexApi.hpp"
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

CMenuMapSelect* CMenuMapSelect::sInstance;

inline CMenuMapSelect::CMenuMapSelect(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(0, 0), mState(MAP_SELECT_STATE_WAIT_RESOURCES), mTimer(0.0f) {}

CMenuMapSelect::~CMenuMapSelect() {}

void CMenuMapSelect::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatTouchStringCell("MNU_map", "name", 1), 0x4a);
    mTitleAHelp.load();

    mMapSel = CMapSel();
    mMapSel.startLoad();

    mFade = CFade();
    mFade.StartLoad();

    mFloorMap = CFloorMap();

    mScene->addRenderCB(this, 0xd, 1);
}

void CMenuMapSelect::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->setDrawEnabled(1);

    mScene->removeRenderCB(this);

    mBgTex.release();
    mTitleAHelp.teardown();
    mMapSel.term();
    mFade.Unload();
    mFloorMap.Teardown();

    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

// World map and floor map in turn, with a fade between them.
void CMenuMapSelect::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }

    switch (mState) {
    case MAP_SELECT_STATE_WAIT_RESOURCES:
        if (mBgTex.isLoaded() == 0) break;
        if (mTitleAHelp.isInitialized() == 0) break;
        if (mMapSel.getVisibleFlag() == 0) break;
        mTitleAHelp.beginOpen();
        mMapSel.init();
        mState = MAP_SELECT_STATE_WAIT_MAP;
        playUISound(0x6d);
        CUIWindowManager::closeAll(1, 0);
        mScene->setDrawEnabled(0);
        break;

    case MAP_SELECT_STATE_WAIT_MAP:
        if (mTitleAHelp.isIdle() == 0) break;
        if (mMapSel.getInitFlag() == 0) break;
        mState = MAP_SELECT_STATE_WORLD_MAP;
        break;

    case MAP_SELECT_STATE_WORLD_MAP:
        handleWorldMapInput();
        break;

    case MAP_SELECT_STATE_FLAG_READY:
        if (mTitleAHelp.isIdle() == 0) break;
        if (mMapSel.getInitFlag() == 0) break;
        mRemoveRequest = 1;
        break;

    case MAP_SELECT_STATE_FLOOR_SETUP:
        setupFloorMap();
        break;

    case MAP_SELECT_STATE_FLOOR_LOAD:
        if (mFloorMap.IsReady() == 0) break;
        mTitleAHelp.setTitleVisible(false);
        mTitleAHelp.setInfoText(BdatTouchStringCell("MNU_map", "name", 3));
        if (getGameFlag((u32)0x3212) != 0) {
            mTitleAHelp.setCautionVisible(true);
        }
        mTitleAHelp.layoutHelpRow(0);
        mFloorMap.LoadStageLayout();
        playUISound(0x6d);
        mFade.FadeOut();
        mState = MAP_SELECT_STATE_WAIT_FLOOR_FADE;
        break;

    case MAP_SELECT_STATE_WAIT_FLOOR_FADE:
        if (mFade.IsVisible() == 0) break;
        mState = MAP_SELECT_STATE_FLOOR_MAP;
        break;

    case MAP_SELECT_STATE_FLOOR_MAP:
        CMenuMapSelect::handleFloorMapInput();
        break;

    case MAP_SELECT_STATE_FLOOR_EXIT:
        if (mFade.IsVisible() == 0) break;
        mFloorMap.Teardown();
        mTitleAHelp.setTitleVisible(true);
        mTitleAHelp.setInfoText(BdatTouchStringCell("MNU_map", "name", 3));
        mTitleAHelp.setCautionVisible(false);
        mTitleAHelp.layoutHelpRow(0x4a);
        mFade.FadeOut();
        mState = MAP_SELECT_STATE_WAIT_EXIT_FADE;
        break;

    case MAP_SELECT_STATE_WAIT_EXIT_FADE:
        if (mFade.IsVisible() == 0) break;
        mState = MAP_SELECT_STATE_WORLD_MAP;
        break;

    case MAP_SELECT_STATE_EXIT_SCENE:
        if (mFade.IsVisible() == 0) break;
        cf::CfGameManager::warpToLandmark(mFloorMap.GetSelectedLandmark(), 0);
        mState = MAP_SELECT_STATE_COMPLETE;
        if (CMainMenu::isOpen()) {
            CMainMenu::getInstance()->requestClose();
        }
        break;

    case MAP_SELECT_STATE_COMPLETE:
        mRemoveRequest = 1;
        break;
    }

    if (mFloorMap.IsLoaded() == 0) {
        mBgTex.update();
        mMapSel.update();
    }
    mTitleAHelp.updateHelp();
    mFade.Update();
    mFloorMap.UpdateFrame();
}

void CMenuMapSelect::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() != 0 || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (isMenuEnabled() == 0) return;
    if (mState >= MAP_SELECT_STATE_COMPLETE) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mFloorMap.IsLoaded() == 0) {
        mBgTex.draw(&drawInfo);
        mMapSel.draw(&drawInfo);
    }
    mFloorMap.Draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    mFade.Draw(&drawInfo);
}

CMenuMapSelect* CMenuMapSelect::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuMapSelect* menu = new (CWorkThreadSystem::getWorkMem()) CMenuMapSelect(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

u32 CMenuMapSelect::isCreated() {
    return sInstance != nullptr;
}

// Input on the world map.
void CMenuMapSelect::handleWorldMapInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 back;
    u32 close;
    u32 up;
    u32 down;
    u32 pageUp;
    u32 pageDown;
    u32 select;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        back = (pad->mPad.mPressedButtonFlags >> 21) & 1;
        close = (pad->mPad.mPressedButtonFlags >> 22) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 23) & 1;
    } else {
        back = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        close = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 10) & 1;
    }

    if (back) {
        // Back: fade out and leave the world map.
        mFade.In();
        mState = MAP_SELECT_STATE_FLOOR_SETUP;
        playUISound(3);
    } else if (close) {
        mTitleAHelp.beginClose();
        mMapSel.beginClose();
        mState = MAP_SELECT_STATE_FLAG_READY;
    } else if (up) {
        mMapSel.moveUp();
    } else if (down) {
        mMapSel.moveDown();
    } else if (pageUp) {
        mMapSel.movePageUp();
    } else if (pageDown) {
        mMapSel.movePageDown();
    } else if (select) {
        // Confirm selection.
        CMainMenu* mainMenu = CMainMenu::getInstance();
        if (mainMenu != 0) {
            mainMenu->requestClose();
            playUISound(6);
        }
        mState = MAP_SELECT_STATE_COMPLETE;
    }
}

// Loads the floor map for the place under the cursor.
void CMenuMapSelect::setupFloorMap() {
    if (mFade.IsVisible() != 0) {
        mFloorMap = CFloorMap();

        u8 sel = mMapSel.getMapGridCell();
        mFloorMap.SetMapTable(sel);
        mFloorMap.LoadMapFiles();
        mState = MAP_SELECT_STATE_FLOOR_LOAD;
    }
}

// Input on the floor map.
void CMenuMapSelect::handleFloorMapInput() {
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

        // Zoom is only allowed while the floor map is fully shown and idle.
        u32 zoomReady = 0;
        u32 zooming = 0;
        if (mFloorMap.GetBdatMaxRow() > 1 && mFloorMap.IsListActive() != 0) {
            zooming = 1;
        }
        if (zooming != 0 && mFloorMap.IsSysWinBusy() == 0) {
            zoomReady = 1;
        }

        mFloorMap.SetFloorArrowVisible(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) != 0 && zoomReady != 0) {
            mFloorMap.ShowPrevFloor();
            return;
        }
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) != 0 && zoomReady != 0) {
            mFloorMap.ShowNextFloor();
            return;
        }

        u32 pressed = pad->mPressedButtonFlags;
        if ((pressed & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
            mFloorMap.OpenRowWindow();
            if (mFloorMap.GetSelectedLandmark() != 0) {
                mFade.In();
                mState = MAP_SELECT_STATE_EXIT_SCENE;
            }
        } else if ((pressed & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            if (mFloorMap.IsAskActive() != 0) {
                mFloorMap.CancelAsk();
            } else if (mFloorMap.IsSysWinBusy() == 0) {
                mFade.In();
                mState = MAP_SELECT_STATE_FLOOR_EXIT;
                playUISound(6);
            } else {
                mFloorMap.OpenRowWindow();
            }
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_UP) != 0) {
            mFloorMap.CursorUp();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_DOWN) != 0) {
            mFloorMap.CursorDown();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_LEFT) != 0) {
            mFloorMap.CursorPageUp();
        } else if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_RIGHT) != 0) {
            mFloorMap.CursorPageDown();
        } else if ((pressed & PAD_INPUT_FLAG_CLASSIC_Y) != 0) {
            mFloorMap.ToggleList();
        } else if ((pressed & PAD_INPUT_FLAG_PLUS) != 0) {
            mFloorMap.ToggleLegend();
        } else if ((pressed & PAD_INPUT_FLAG_CLASSIC_X) != 0) {
            if (mFloorMap.IsSysWinBusy() == 0) {
                CMainMenu* mainMenu = CMainMenu::getInstance();
                if (mainMenu != 0) {
                    mainMenu->requestClose();
                    playUISound(6);
                }
                mState = MAP_SELECT_STATE_COMPLETE;
            }
        } else {
            // No button pressed: scroll with the held d-pad, or snap the
            // cursor back onto the current row when nothing is held.
            u32 idle = 1;
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_UP) != 0) {
                mFloorMap.ScrollDown();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) != 0) {
                mFloorMap.ScrollUp();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_LEFT) != 0) {
                mFloorMap.ScrollRight();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_RIGHT) != 0) {
                mFloorMap.ScrollLeft();
                idle = 0;
            }
            if (idle != 0) {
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
        if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 && mFloorMap.GetBdatMaxRow() > 1 &&
            mFloorMap.IsListActive() != 0 && mFloorMap.IsSysWinBusy() == 0) {
            // Zoom: hold the trigger and use the d-pad to change rows/floors.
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
            return;
        }

        if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_A) != 0) {
            mFloorMap.OpenRowWindow();
            if (mFloorMap.GetSelectedLandmark() != 0) {
                mFade.In();
                mState = MAP_SELECT_STATE_EXIT_SCENE;
            }
        } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
            if (mFloorMap.IsAskActive() != 0) {
                mFloorMap.CancelAsk();
            } else if (mFloorMap.IsSysWinBusy() == 0) {
                mFade.In();
                mState = MAP_SELECT_STATE_FLOOR_EXIT;
                playUISound(6);
            } else {
                mFloorMap.OpenRowWindow();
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
        } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_MINUS) != 0) {
            if (mFloorMap.IsSysWinBusy() == 0) {
                CMainMenu* mainMenu = CMainMenu::getInstance();
                if (mainMenu != 0) {
                    mainMenu->requestClose();
                    playUISound(6);
                }
                mState = MAP_SELECT_STATE_COMPLETE;
            }
        } else {
            // No button pressed: scroll with the held d-pad, or snap the
            // cursor back onto the current row when nothing is held.
            u32 idle = 1;
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_UP) != 0) {
                mFloorMap.ScrollDown();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_DOWN) != 0) {
                mFloorMap.ScrollUp();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_LEFT) != 0) {
                mFloorMap.ScrollRight();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_LSTICK_RIGHT) != 0) {
                mFloorMap.ScrollLeft();
                idle = 0;
            }
            if (idle != 0) {
                mFloorMap.MoveToCursorRow();
            }
        }
    }
}

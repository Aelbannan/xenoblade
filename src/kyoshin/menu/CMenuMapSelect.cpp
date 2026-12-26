// The map screen.
#include "kyoshin/cf/CfGameFlag.hpp"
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
#include <monolib/scn/CScn.hpp>
#include "kyoshin/CTaskGame.hpp"
#include <revolution/GX.h>
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

CMenuMapSelect* CMenuMapSelect::sInstance;

inline CMenuMapSelect::CMenuMapSelect(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mState(MAP_SELECT_STATE_LOADING), mTimer(0.0f) {}

CMenuMapSelect::~CMenuMapSelect() {}

void CMenuMapSelect::Init() {
    cf::CfGameManager::setTimeStop(1);

    mBgTex = CBgTex(0);
    mBgTex.load();

    mTitleAHelp = CTitleAHelp(BdatGetStrByTableKey("MNU_map", "name", 1), 0x4a);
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
    cf::CfGameManager::setTimeStop(0);
}

// World map and floor map in turn, with a fade between them.
void CMenuMapSelect::Move() {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }

    switch (mState) {
    case MAP_SELECT_STATE_LOADING:
        if (!mBgTex.isLoaded()) break;
        if (!mTitleAHelp.isInitialized()) break;
        if (mMapSel.isLoaded() == 0) break;
        mTitleAHelp.beginOpen();
        mMapSel.init();
        mState = MAP_SELECT_STATE_OPENING;
        playUISound(0x6d);
        CUIWindowManager::closeAll(1, 0);
        mScene->setDrawEnabled(0);
        break;

    case MAP_SELECT_STATE_OPENING:
        if (!mTitleAHelp.isIdle()) break;
        if (mMapSel.isIdle() == 0) break;
        mState = MAP_SELECT_STATE_WORLD_MAP;
        break;

    case MAP_SELECT_STATE_WORLD_MAP:
        handleWorldMapInput();
        break;

    case MAP_SELECT_STATE_CLOSING:
        if (!mTitleAHelp.isIdle()) break;
        if (mMapSel.isIdle() == 0) break;
        mRemoveRequest = true;
        break;

    case MAP_SELECT_STATE_FLOOR_SETUP:
        setupFloorMap();
        break;

    case MAP_SELECT_STATE_FLOOR_LOAD:
        if (!mFloorMap.IsReady()) break;
        mTitleAHelp.setTitleVisible(false);
        mTitleAHelp.setInfoText(BdatGetStrByTableKey("MNU_map", "name", 3));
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
        if (!mFade.IsIdle()) break;
        mState = MAP_SELECT_STATE_FLOOR_MAP;
        break;

    case MAP_SELECT_STATE_FLOOR_MAP:
        CMenuMapSelect::handleFloorMapInput();
        break;

    case MAP_SELECT_STATE_FLOOR_EXIT:
        if (!mFade.IsIdle()) break;
        mFloorMap.Teardown();
        mTitleAHelp.setTitleVisible(true);
        mTitleAHelp.setInfoText(BdatGetStrByTableKey("MNU_map", "name", 3));
        mTitleAHelp.setCautionVisible(false);
        mTitleAHelp.layoutHelpRow(0x4a);
        mFade.FadeOut();
        mState = MAP_SELECT_STATE_WAIT_EXIT_FADE;
        break;

    case MAP_SELECT_STATE_WAIT_EXIT_FADE:
        if (!mFade.IsIdle()) break;
        mState = MAP_SELECT_STATE_WORLD_MAP;
        break;

    case MAP_SELECT_STATE_JUMP:
        if (!mFade.IsIdle()) break;
        cf::CfGameManager::warpToLandmark(mFloorMap.GetSelectedLandmark(), 0);
        mState = MAP_SELECT_STATE_DONE;
        if (CMainMenu::isOpen()) {
            CMainMenu::getInstance()->requestClose();
        }
        break;

    case MAP_SELECT_STATE_DONE:
        mRemoveRequest = true;
        break;
    }

    if (!mFloorMap.IsLoaded()) {
        mBgTex.update();
        mMapSel.update();
    }
    mTitleAHelp.updateHelp();
    mFade.Update();
    mFloorMap.UpdateFrame();
}

void CMenuMapSelect::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) return;
    if (!isMenuEnabled()) return;
    if (mState >= MAP_SELECT_STATE_DONE) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (!mFloorMap.IsLoaded()) {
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

bool CMenuMapSelect::isCreated() {
    return sInstance != nullptr;
}

// Input on the world map.
void CMenuMapSelect::handleWorldMapInput() {
    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    u32 confirm;
    u32 cancel;
    u32 up;
    u32 down;
    u32 pageUp;
    u32 pageDown;
    u32 leave;
    if (cf::CfGameManager::isClassicController(-1)) {
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        leave = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_X) & 1;
    } else {
        confirm = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        cancel = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        up = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_UP | PAD_INPUT_FLAG_LSTICK_UP)) != 0;
        down = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_DOWN | PAD_INPUT_FLAG_LSTICK_DOWN)) != 0;
        pageUp = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LEFT | PAD_INPUT_FLAG_LSTICK_LEFT)) != 0;
        pageDown = (pad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_RIGHT | PAD_INPUT_FLAG_LSTICK_RIGHT)) != 0;
        leave = (pad->mPad.mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
    }

    if (confirm) {
        // Fades to the map of the chosen area.
        mFade.FadeIn();
        mState = MAP_SELECT_STATE_FLOOR_SETUP;
        playUISound(3);
    } else if (cancel) {
        mTitleAHelp.beginClose();
        mMapSel.beginClose();
        mState = MAP_SELECT_STATE_CLOSING;
    } else if (up) {
        mMapSel.moveUp();
    } else if (down) {
        mMapSel.moveDown();
    } else if (pageUp) {
        mMapSel.movePageUp();
    } else if (pageDown) {
        mMapSel.movePageDown();
    } else if (leave) {
        closeMainMenu();
    }
}

// Loads the floor map for the place under the cursor.
void CMenuMapSelect::setupFloorMap() {
    if (mFade.IsIdle()) {
        mFloorMap = CFloorMap();

        u8 sel = mMapSel.getSelectedMap();
        mFloorMap.SetMapTable(sel);
        mFloorMap.LoadMapFiles();
        mState = MAP_SELECT_STATE_FLOOR_LOAD;
    }
}

// name-guess: updateHelpRow. The help for the list and the cursor.
inline void CMenuMapSelect::updateHelpRow() {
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
}

// name-guess: scrollFloorMap. The held stick scrolls the map; without it the map goes to the row of the cursor.
inline void CMenuMapSelect::scrollFloorMap(const CPad* pad) {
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

// name-guess: closeMainMenu. Leaves the main menu too.
inline void CMenuMapSelect::closeMainMenu() {
    CMainMenu* mainMenu = CMainMenu::getInstance();
    if (mainMenu != nullptr) {
        mainMenu->requestClose();
        playUISound(6);
    }
    mState = MAP_SELECT_STATE_DONE;
}

// name-guess: decide. Answers the open window or opens that of the row, and leaves when a landmark was chosen.
inline void CMenuMapSelect::decide() {
    mFloorMap.Confirm();
    if (mFloorMap.GetSelectedLandmark() != 0) {
        mFade.FadeIn();
        mState = MAP_SELECT_STATE_JUMP;
    }
}

// name-guess: cancel. Closes the question or the window, else the floor map.
inline void CMenuMapSelect::cancel() {
    if (mFloorMap.IsAskActive()) {
        mFloorMap.CancelAsk();
    } else if (!mFloorMap.IsSysWinBusy()) {
        mFade.FadeIn();
        mState = MAP_SELECT_STATE_FLOOR_EXIT;
        playUISound(6);
    } else {
        mFloorMap.Confirm();
    }
}

// Input on the floor map.
void CMenuMapSelect::handleFloorMapInput() {
    if (mFloorMap.IsScrolling()) {
        return;
    }

    mTimer += 1.0f;
    if (mTimer > 10.0f) {
        mTimer = 10.0f;
    }

    if (cf::CfGameManager::isClassicController(-1)) {
        // Classic controller layout.
        updateHelpRow();

        // L and R change the floor while the list is there and no window is open.
        u32 canChangeFloor = 0;
        u32 hasFloors = 0;
        if (mFloorMap.GetFloorCount() > 1 && mFloorMap.IsListActive()) {
            hasFloors = 1;
        }
        if (hasFloors != 0 && !mFloorMap.IsSysWinBusy()) {
            canChangeFloor = 1;
        }

        mFloorMap.SetFloorArrowVisible(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_L) != 0 && canChangeFloor != 0) {
            mFloorMap.ShowPrevFloor();
            return;
        }
        if ((pad->mTurboPressButtonFlags & PAD_INPUT_FLAG_CLASSIC_R) != 0 && canChangeFloor != 0) {
            mFloorMap.ShowNextFloor();
            return;
        }

        u32 pressed = pad->mPressedButtonFlags;
        if ((pressed & PAD_INPUT_FLAG_CLASSIC_A) != 0) {
            decide();
        } else if ((pressed & PAD_INPUT_FLAG_CLASSIC_B) != 0) {
            cancel();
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
            if (!mFloorMap.IsSysWinBusy()) {
                closeMainMenu();
            }
        } else {
            // No button pressed: move the view with the held stick; when nothing
            // is held the map goes to the landmark under the cursor.
            scrollFloorMap(pad);
        }
    } else {
        // Wiimote/Nunchuk layout.
        updateHelpRow();

        mFloorMap.SetFloorArrowVisible(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_Z) != 0 && mFloorMap.GetFloorCount() > 1 &&
            mFloorMap.IsListActive() && !mFloorMap.IsSysWinBusy()) {
            // The d-pad changes the floor while Z is held.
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
            decide();
        } else if ((pad->mPressedButtonFlags & PAD_INPUT_FLAG_CORE_B) != 0) {
            cancel();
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
            if (!mFloorMap.IsSysWinBusy()) {
                closeMainMenu();
            }
        } else {
            // No button pressed: move the view with the held stick; when nothing
            // is held the map goes to the landmark under the cursor.
            scrollFloorMap(pad);
        }
    }
}

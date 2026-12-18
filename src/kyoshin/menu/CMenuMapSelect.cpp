// World map screen UI process (kyoshin/menu/CMenuMapSelect).
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuMapSelect.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr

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

extern u32 gmPauseFlags; // .sbss global busy-flag word (bit 21)

void setupFloorMapPhase(CMenuMapSelect* menu);
void handleFloorMapInput(CMenuMapSelect* menu);



extern "C" {
extern char lbl_eu_8050B498[];
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).


void UIWin_ControlWindowLists(u32, u32);









}
int CMainMenu_IsOpen();

extern "C" {

// Callee helpers (retail-unmangled names).
// Use the C++ member (CfGameManager.hpp); no local pre-mangled copy.
void ArtsInfo_SetReadyFlag();

// (memberized: CFade_FadeIn -> CFade::In; declaration moved into class CFade)
// (memberized: FloorMap_SetMapTable -> CFloorMap::SetMapTable; declaration moved into class CFloorMap)


// CTitleAHelp help-bar id setter (retail-unmangled).
}


// Declared by kyoshin/CMainMenu.hpp.

// CTitleAHelp help-bar text reset (retail-unmangled name).

// C++-linkage helper (retail emits the mangled form playUISound__FUl).

CMenuMapSelect* CMenuMapSelect::sInstance;

// Retail builds the IUICf task, the render base and the member widgets in the
// same function as the factory, so the constructor is defined inline here and
// is folded into create().
inline CMenuMapSelect::CMenuMapSelect(CProcess* parentRef)
    : mParent(parentRef), mBgTex(0), mTitleAHelp(0, 0), mState(MAP_SELECT_STATE_WAIT_RESOURCES), mTimer(0.0f) {}

CMenuMapSelect::~CMenuMapSelect() {}

// retail's mFloorMap = CFloorMap() assignment is the 0x494-byte implicit
// CFloorMap::operator=, which puts Init over the inlining budget, so every
// assignment in Init is called out of line.
void CMenuMapSelect::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);
    mBgTex.BgTex_Acquire_3C14();

    mTitleAHelp = CTitleAHelp((char*)BdatTouchStringCell(lbl_eu_8050B498, lbl_eu_8050B498 + 8, 1), 0x4a);
    mTitleAHelp.CTitleAHelp_load();

    mMapSel = CMapSel();
    mMapSel.startLoad();

    mFade = CFade();
    mFade.StartLoad();

    mFloorMap = CFloorMap();

    static_cast<CScn*>(mParent)->addRenderCB(this, 0xd, 1);
}



void CMenuMapSelect::Term() {
    CDeviceVI::waitForDrawDone();
    (static_cast<CScn*>(mParent))->setPauseFlag(1);

    static_cast<CScn*>(mParent)->removeRenderCB(this);

    mBgTex.BgTex_Release_3D9C();
    mTitleAHelp.teardown();
    mMapSel.term();
    (&mFade)->Unload();
    mFloorMap.Teardown();

    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

// CMenuMapSelect state machine. States: 0 waits for bg/help/map resources,
// 1 waits for help idle then arms the map, 2 runs the world map handler,
// 3 waits help idle to raise mField54, 4 world map phase 2, 5 starts fade-in
// for the floor map, 6 waits for the fade, 7 floor map handler, 8 starts
// fade-out back to the world map, 9 waits for that fade, 10 exits the scene,
// 11 marks completion in mField54.
void CMenuMapSelect::Move() {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000)) {
        return;
    }

    switch (mState) {
    case MAP_SELECT_STATE_WAIT_RESOURCES:
        if (mBgTex.BgTex_IsLoaded_3E34() == 0) break;
        if (mTitleAHelp.isInitialized() == 0) break;
        if (mMapSel.getVisibleFlag() == 0) break;
        mTitleAHelp.func_801C412C();
        mMapSel.init();
        mState = MAP_SELECT_STATE_WAIT_MAP;
        playUISound(0x6d);
        UIWin_ControlWindowLists(1, 0);
        (static_cast<CScn*>(mParent))->setPauseFlag(0);
        break;

    case MAP_SELECT_STATE_WAIT_MAP:
        if (mTitleAHelp.func_801C4124() == 0) break;
        if (mMapSel.getInitFlag() == 0) break;
        mState = MAP_SELECT_STATE_WORLD_MAP;
        break;

    case MAP_SELECT_STATE_WORLD_MAP:
        handleWorldMapInput();
        break;

    case MAP_SELECT_STATE_FLAG_READY:
        if (mTitleAHelp.func_801C4124() == 0) break;
        if (mMapSel.getInitFlag() == 0) break;
        mField54 = 1;
        break;

    case MAP_SELECT_STATE_FLOOR_SETUP:
        setupFloorMapPhase(this);
        break;

    case MAP_SELECT_STATE_FLOOR_LOAD:
        if (mFloorMap.GetField42Gated() == 0) break;
        mTitleAHelp.setTitleVisible(false);
        mTitleAHelp.setInfoText(BdatTouchStringCell(lbl_eu_8050B498, lbl_eu_8050B498 + 8, 3));
        if (CtrlRemote_TouchBitByArg((u32)0x3212) != 0) {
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
        handleFloorMapInput(this);
        break;

    case MAP_SELECT_STATE_FLOOR_EXIT:
        if (mFade.IsVisible() == 0) break;
        mFloorMap.Teardown();
        mTitleAHelp.setTitleVisible(true);
        mTitleAHelp.setInfoText(BdatTouchStringCell(lbl_eu_8050B498, lbl_eu_8050B498 + 8, 3));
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
        cf::CfGameManager::warpToLandmark(mFloorMap.GetU16Field5A(), 0);
        mState = MAP_SELECT_STATE_COMPLETE;
        if (CMainMenu_IsOpen()) {
            CMainMenu_GetInstancePtr();
            ArtsInfo_SetReadyFlag();
        }
        break;

    case MAP_SELECT_STATE_COMPLETE:
        mField54 = 1;
        break;
    }

    if (mFloorMap.GetField40Flag() == 0) {
        mBgTex.BgTex_Tick_3D54();
        mMapSel.update();
    }
    mTitleAHelp.updateHelp();
    mFade.Update();
    mFloorMap.UpdateFrame();
}

// CMenuMapSelect::cbRenderBefore - scene render callback. Skips drawing while
// the game task is busy or the global bit-21 busy flag is set, then draws bg,
// map selector, floor map, title help and fade through a stack DrawInfo.
void CMenuMapSelect::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isFlag01Set() != 0 || (gmPauseFlags & 0x200000)) return;
    if (IsMenuState621F0() == 0) return;
    if (mState >= MAP_SELECT_STATE_COMPLETE) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    // Raw 0x60-byte buffer: a typed local would make MWCC emit its own
    // construction; retail calls the ctor/dtor symbols directly (flag -1).
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mFloorMap.GetField40Flag() == 0) {
        mBgTex.BgTex_Draw_3D7C(&drawInfo);
        mMapSel.draw(&drawInfo);
    }
    mFloorMap.Draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    mFade.Draw(&drawInfo);
}

// ---------------------------------------------------------------------------
// us-802443d4 -- CMenuMapCreate: singleton factory.
// Allocates the process from the work heap, constructs it, registers it under
// the parent and returns the singleton (null if it already exists).
// ---------------------------------------------------------------------------
CMenuMapSelect* CMenuMapSelect::create(CProcess* parent, CProcess* parentRef) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuMapSelect* menu = new (CWorkThreadSystem::getWorkMem()) CMenuMapSelect(parentRef);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

// ---------------------------------------------------------------------------
// isMapSelectActive -- singleton guard
// ---------------------------------------------------------------------------
u32 isMapSelectActive() {
    return CMenuMapSelect::sInstance != nullptr;
}

// ---------------------------------------------------------------------------
// us-80244520 -- handleWorldMapInput: world map input handler (phase gate).
// Reads turbo-press flags plus one controller-dependent trigger bit triple,
// then dispatches cursor movement / cancel / help / confirm actions.
// ---------------------------------------------------------------------------
void CMenuMapSelect::handleWorldMapInput() {
    // Read the frame's inputs for the current controller layout, then act on
    // the first one set (back, close, cursor, confirm).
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
        up = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        down = (pad->mTurboPressButtonFlags & 0x10008) != 0;
        pageUp = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        pageDown = (pad->mTurboPressButtonFlags & 0x4002) != 0;
        select = (pad->mPad.mPressedButtonFlags >> 23) & 1;
    } else {
        back = (pad->mPad.mPressedButtonFlags >> 4) & 1;
        close = (pad->mPad.mPressedButtonFlags >> 5) & 1;
        up = (pad->mTurboPressButtonFlags & 0x8004) != 0;
        down = (pad->mTurboPressButtonFlags & 0x10008) != 0;
        pageUp = (pad->mTurboPressButtonFlags & 0x2001) != 0;
        pageDown = (pad->mTurboPressButtonFlags & 0x4002) != 0;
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
        if (CMainMenu_GetInstancePtr() != 0) {
            ArtsInfo_SetReadyFlag();
            playUISound(6);
        }
        mState = MAP_SELECT_STATE_COMPLETE;
    }
}

// ---------------------------------------------------------------------------
// us-802446dc -- setupFloorMapPhase: world map phase 2 -> floor map setup.
// Once the fade reports ready, build a fresh CFloorMap in a stack temporary,
// assign it over the member (implicit operator= skips the vptr), select the
// current map and advance to phase 5.
// ---------------------------------------------------------------------------
void setupFloorMapPhase(CMenuMapSelect* menu) {
    if (menu->mFade.IsVisible() != 0) {
        menu->mFloorMap = CFloorMap();

        u8 sel = menu->mMapSel.getMapGridCell();
        menu->mFloorMap.SetMapTable(sel);
        menu->mFloorMap.LoadMapFiles();
        menu->mState = CMenuMapSelect::MAP_SELECT_STATE_FLOOR_LOAD;
    }
}

// ---------------------------------------------------------------------------
// us-80244be0 -- handleFloorMapInput: floor map input handler (phase 5).
// Advances the animation timer, refreshes the help bar text, then dispatches
// zoom / cursor / selection actions based on the active controller layout.
// ---------------------------------------------------------------------------
void handleFloorMapInput(CMenuMapSelect* menu) {
    if (menu->mFloorMap.ClassifyByte41() != 0) {
        return;
    }

    menu->mTimer += 1.0f;
    if (menu->mTimer > 10.0f) {
        menu->mTimer = 10.0f;
    }

    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // Classic controller layout.
        if (menu->mFloorMap.CheckRowVisited() != 0) {
            if (menu->mFloorMap.GetBdatMaxRow() > 1 && menu->mFloorMap.GetField208Plain() != 0) {
                menu->mTitleAHelp.layoutHelpRow(0x4b);
            } else {
                menu->mTitleAHelp.layoutHelpRow(0x4c);
            }
        } else {
            if (menu->mFloorMap.GetBdatMaxRow() > 1 && menu->mFloorMap.GetField208Plain() != 0) {
                menu->mTitleAHelp.layoutHelpRow(0x4d);
            } else {
                menu->mTitleAHelp.layoutHelpRow(0x4e);
            }
        }

        // Zoom is only allowed while the floor map is fully shown and idle.
        u32 zoomReady = 0;
        u32 zooming = 0;
        if (menu->mFloorMap.GetBdatMaxRow() > 1 && menu->mFloorMap.GetField208Gated() != 0) {
            zooming = 1;
        }
        if (zooming != 0 && menu->mFloorMap.IsSysWinBusy() == 0) {
            zoomReady = 1;
        }

        menu->mFloorMap.SetPaneFlag(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mTurboPressButtonFlags & 0x02000000) != 0 && zoomReady != 0) {
            menu->mFloorMap.UpdateRowPanePos();
            return;
        }
        if ((pad->mTurboPressButtonFlags & 0x04000000) != 0 && zoomReady != 0) {
            menu->mFloorMap.CursorNextFloor();
            return;
        }

        u32 pressed = pad->mPressedButtonFlags;
        if ((pressed & 0x00200000) != 0) {
            menu->mFloorMap.OpenRowWindow();
            if (menu->mFloorMap.GetU16Field5A() != 0) {
                menu->mFade.In();
                menu->mState = CMenuMapSelect::MAP_SELECT_STATE_EXIT_SCENE;
            }
        } else if ((pressed & 0x00400000) != 0) {
            if (menu->mFloorMap.GetActiveFlag58() != 0) {
                menu->mFloorMap.ConfirmSelect();
            } else if (menu->mFloorMap.IsSysWinBusy() == 0) {
                menu->mFade.In();
                menu->mState = CMenuMapSelect::MAP_SELECT_STATE_FLOOR_EXIT;
                playUISound(6);
            } else {
                menu->mFloorMap.OpenRowWindow();
            }
        } else if ((pad->mTurboPressButtonFlags & 0x4) != 0) {
            menu->mFloorMap.UpdateCursorMove();
        } else if ((pad->mTurboPressButtonFlags & 0x8) != 0) {
            menu->mFloorMap.UpdateWorldMap();
        } else if ((pad->mTurboPressButtonFlags & 0x1) != 0) {
            menu->mFloorMap.HandleMapDown();
        } else if ((pad->mTurboPressButtonFlags & 0x2) != 0) {
            menu->mFloorMap.NormalizeMapPos();
        } else if ((pressed & 0x01000000) != 0) {
            menu->mFloorMap.Log2Field208();
        } else if ((pressed & 0x200) != 0) {
            menu->mFloorMap.Log2Field333C();
        } else if ((pressed & 0x800000) != 0) {
            if (menu->mFloorMap.IsSysWinBusy() == 0) {
                if (CMainMenu_GetInstancePtr() != 0) {
                    ArtsInfo_SetReadyFlag();
                    playUISound(6);
                }
                menu->mState = CMenuMapSelect::MAP_SELECT_STATE_COMPLETE;
            }
        } else {
            // No button pressed: scroll with the held d-pad, or snap the
            // cursor back onto the current row when nothing is held.
            u32 idle = 1;
            if ((pad->mHeldButtonFlags & 0x8000) != 0) {
                menu->mFloorMap.ScrollDown();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & 0x10000) != 0) {
                menu->mFloorMap.ScrollUp();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & 0x2000) != 0) {
                menu->mFloorMap.ScrollRight();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & 0x4000) != 0) {
                menu->mFloorMap.ScrollLeft();
                idle = 0;
            }
            if (idle != 0) {
                menu->mFloorMap.MoveToCursorRow();
            }
        }
    } else {
        // Wiimote/Nunchuk layout.
        if (menu->mFloorMap.CheckRowVisited() != 0) {
            if (menu->mFloorMap.GetBdatMaxRow() > 1 && menu->mFloorMap.GetField208Plain() != 0) {
                menu->mTitleAHelp.layoutHelpRow(0x4b);
            } else {
                menu->mTitleAHelp.layoutHelpRow(0x4c);
            }
        } else {
            if (menu->mFloorMap.GetBdatMaxRow() > 1 && menu->mFloorMap.GetField208Plain() != 0) {
                menu->mTitleAHelp.layoutHelpRow(0x4d);
            } else {
                menu->mTitleAHelp.layoutHelpRow(0x4e);
            }
        }

        menu->mFloorMap.SetPaneFlag(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mHeldButtonFlags & 0x1000) != 0 && menu->mFloorMap.GetBdatMaxRow() > 1 &&
            menu->mFloorMap.GetField208Gated() != 0 && menu->mFloorMap.IsSysWinBusy() == 0) {
            // Zoom: hold the trigger and use the d-pad to change rows/floors.
            menu->mTitleAHelp.layoutHelpRow(0x4f);
            if (menu->mTimer > 1.0f) {
                playUISound(2);
            }
            menu->mTimer = 0.0f;
            menu->mFloorMap.SetPaneFlag(1);
            if ((pad->mTurboPressButtonFlags & 0x4) != 0) {
                menu->mFloorMap.UpdateRowPanePos();
            } else if ((pad->mTurboPressButtonFlags & 0x8) != 0) {
                menu->mFloorMap.CursorNextFloor();
            }
            return;
        }

        if ((pad->mPressedButtonFlags & 0x10) != 0) {
            menu->mFloorMap.OpenRowWindow();
            if (menu->mFloorMap.GetU16Field5A() != 0) {
                menu->mFade.In();
                menu->mState = CMenuMapSelect::MAP_SELECT_STATE_EXIT_SCENE;
            }
        } else if ((pad->mPressedButtonFlags & 0x20) != 0) {
            if (menu->mFloorMap.GetActiveFlag58() != 0) {
                menu->mFloorMap.ConfirmSelect();
            } else if (menu->mFloorMap.IsSysWinBusy() == 0) {
                menu->mFade.In();
                menu->mState = CMenuMapSelect::MAP_SELECT_STATE_FLOOR_EXIT;
                playUISound(6);
            } else {
                menu->mFloorMap.OpenRowWindow();
            }
        } else if ((pad->mTurboPressButtonFlags & 0x4) != 0) {
            menu->mFloorMap.UpdateCursorMove();
        } else if ((pad->mTurboPressButtonFlags & 0x8) != 0) {
            menu->mFloorMap.UpdateWorldMap();
        } else if ((pad->mTurboPressButtonFlags & 0x1) != 0) {
            menu->mFloorMap.HandleMapDown();
        } else if ((pad->mTurboPressButtonFlags & 0x2) != 0) {
            menu->mFloorMap.NormalizeMapPos();
        } else if ((pad->mPressedButtonFlags & 0x800) != 0) {
            menu->mFloorMap.Log2Field208();
        } else if ((pad->mPressedButtonFlags & 0x200) != 0) {
            menu->mFloorMap.Log2Field333C();
        } else if ((pad->mPressedButtonFlags & 0x400) != 0) {
            if (menu->mFloorMap.IsSysWinBusy() == 0) {
                if (CMainMenu_GetInstancePtr() != 0) {
                    ArtsInfo_SetReadyFlag();
                    playUISound(6);
                }
                menu->mState = CMenuMapSelect::MAP_SELECT_STATE_COMPLETE;
            }
        } else {
            // No button pressed: scroll with the held d-pad, or snap the
            // cursor back onto the current row when nothing is held.
            u32 idle = 1;
            if ((pad->mHeldButtonFlags & 0x8000) != 0) {
                menu->mFloorMap.ScrollDown();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & 0x10000) != 0) {
                menu->mFloorMap.ScrollUp();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & 0x2000) != 0) {
                menu->mFloorMap.ScrollRight();
                idle = 0;
            }
            if ((pad->mHeldButtonFlags & 0x4000) != 0) {
                menu->mFloorMap.ScrollLeft();
                idle = 0;
            }
            if (idle != 0) {
                menu->mFloorMap.MoveToCursorRow();
            }
        }
    }
}

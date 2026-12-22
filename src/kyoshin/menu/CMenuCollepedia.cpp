// Catalog TU for kyoshin/menu/CMenuCollepedia
// FULL_MATCH: ctor, dtor, Colle_ThunkRender/Colle_ThunkDtor (now compiler-emitted thunks)

#include <nw4r/lyt/lyt_drawInfo.h>
#include <revolution/GX.h>
#include "kyoshin/menu/CMenuCollepedia.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CBgTexApi.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <new>

extern u32 gmPauseFlags; // render-gate mode bitfield (.sbss; bit 21 = busy)

// name-guess: retail CollepediaCreateSingleton allocates a CMenuCollepedia and
// stores it here; Colle_HasInstance reads it and Term clears it.
CMenuCollepedia* spCollepediaInstance;

// This-unit phase handlers (retail-unmangled func_ names), referenced by
// Colle_HandleInput before their definitions below. extern "C" keeps the call
// relocs bare (retail keeps the unmangled names at these call sites).
// (memberized: Colle_NavigateBack -> CMenuCollepedia::Colle_NavigateBack; declaration moved into class CMenuCollepedia)
// (memberized: Colle_CloseMenu -> CMenuCollepedia::Colle_CloseMenu; declaration moved into class CMenuCollepedia)
// (memberized: Colle_BeginOpen -> CMenuCollepedia::Colle_BeginOpen; declaration moved into class CMenuCollepedia)
// (memberized: Colle_OpenMenu -> CMenuCollepedia::Colle_OpenMenu; declaration moved into class CMenuCollepedia)
// (memberized: Colle_HandleInput -> CMenuCollepedia::Colle_HandleInput; declaration moved into class CMenuCollepedia)
// (memberized: Colle_MarkClosing -> CMenuCollepedia::Colle_MarkClosing; declaration moved into class CMenuCollepedia)


CMenuCollepedia::CMenuCollepedia(CScn* scene)
    : mScene(scene), mBgTex(0), mTitleAHelp(nullptr, 0), mState(COLLEPEDIA_STATE_BEGIN_OPEN), mTimer(0.0f) {}

CMenuCollepedia::~CMenuCollepedia() {}

// Re-initialise the collepedia menu screen: rebuild each embedded widget
// (CBgTex / CTitleAHelp / CCollepedia) by constructing a stack temporary and
// copying its body into the embedded storage, then register this screen as a
// render callback on the owning scene (same pattern as CMenuSave::Init).
void CMenuCollepedia::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    // --- Re-initialise the background CBgTex via a temporary ---
    mBgTex = CBgTex(0);

    mBgTex.BgTex_Acquire_3C14();

    // --- Re-initialise the embedded CTitleAHelp ---
    char* name = BdatTouchStringCell("MNU_collect", "name", 0x9);

    mTitleAHelp = CTitleAHelp(name, 0x50);

    mTitleAHelp.CTitleAHelp_load();

    // --- Re-initialise the embedded CCollepedia via a temporary ---
    mCollepedia = CCollepedia();

    mCollepedia.startLoads();

    // Register this screen as a render callback on the owning scene.
    mScene->addRenderCB(this, 0xd, 0);
}

// Tear down the collepedia menu: detach the render callback, release the
// background/title widgets and the collepedia core, clear the singleton, and
// hand control back to the game manager.
void CMenuCollepedia::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.BgTex_Release_3D9C();
    mTitleAHelp.teardown();
    mCollepedia.freeAllRes();

    spCollepediaInstance = 0;
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuCollepedia::Move() {
    switch (mState) {
    case COLLEPEDIA_STATE_BEGIN_OPEN:
        this->Colle_BeginOpen();
        break;
    case COLLEPEDIA_STATE_OPEN_MENU:
        this->Colle_OpenMenu();
        break;
    case COLLEPEDIA_STATE_HANDLE_INPUT:
        this->Colle_HandleInput();
        break;
    case COLLEPEDIA_STATE_MARK_CLOSING:
        this->Colle_MarkClosing();
        break;
    default:
        break;
    }
    mBgTex.BgTex_Tick_3D54();
    mTitleAHelp.updateHelp();
    mCollepedia.doFrameUpd();
}

// Draw the collepedia screen through a stack DrawInfo: gate on the task/busy
// flags and the scene-active check, then draw bg, title/help bar and the
// collepedia window in that order.
void CMenuCollepedia::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.BgTex_Draw_3D7C(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    mCollepedia.drawWindow(&drawInfo);
}

// Factory: refuse if an instance already exists, otherwise construct it in the
// work memory, record it as the singleton, register it under `registParent`
// and return the stored instance.
CMenuCollepedia* CollepediaCreateSingleton(CProcess* registParent, CScn* scene) {
    if (spCollepediaInstance != nullptr) {
        return nullptr;
    }
    CMenuCollepedia* menu = new (CWorkThreadSystem::getWorkMem()) CMenuCollepedia(scene);
    spCollepediaInstance = menu;
    menu->Regist(registParent, false);
    return spCollepediaInstance;
}

int Colle_HasInstance(void) { return spCollepediaInstance != 0; }

// Once the bg texture, title bar and collepedia window are all ready, pick
// the help prompt (claimable or not), start the panel intro, open the
// window, enter state 1 and play the open cue (sound 0x6d).
void CMenuCollepedia::Colle_BeginOpen() {
    if (this->mBgTex.BgTex_IsLoaded_3E34() != 0 && this->mTitleAHelp.isInitialized() != 0 &&
        (&this->mCollepedia)->winIsReady() != 0) {
        if ((&this->mCollepedia)->canClaim() != 0) {
            this->mTitleAHelp.layoutHelpRow(0x50);
        } else {
            this->mTitleAHelp.layoutHelpRow(0x51);
        }
        this->mTitleAHelp.func_801C412C();
        (&this->mCollepedia)->beginOpenS();
        this->mState = COLLEPEDIA_STATE_OPEN_MENU;
        playUISound(0x6d);
    }
}

// Advance the collepedia menu: once the title bar is idle and the collepedia
// core is ready, open the menu (state 2).
void CMenuCollepedia::Colle_OpenMenu() {
    if (this->mTitleAHelp.func_801C4124() != 0) {
        if ((&this->mCollepedia)->getInputOk() != 0) {
            this->mState = COLLEPEDIA_STATE_HANDLE_INPUT;
        }
    }
}

// Advance the collepedia menu input (retail Colle_HandleInput): once the menu is
// open, tick the open timer (clamped to 10s), then read the pad and dispatch
// to the collepedia core / menu handlers. Classic-controller (co-op) and
// Wiimote pad layouts map the same actions to different button bits.
void CMenuCollepedia::Colle_HandleInput() {
    if (GetItemMulti_IsActiveFlag() != 0) {
        return;
    }
    this->mTimer += 1.0f;
    if (this->mTimer > 10.0f) {
        this->mTimer = 10.0f;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // Classic controller layout.
        if ((&this->mCollepedia)->canClaim() != 0) {
            this->mTitleAHelp.layoutHelpRow(0x50);
        } else {
            this->mTitleAHelp.layoutHelpRow(0x51);
        }
        if ((pad->mTurboPressButtonFlags & 0x02000000) != 0) {
            (&this->mCollepedia)->prevCatPg();
        } else if ((pad->mTurboPressButtonFlags & 0x04000000) != 0) {
            (&this->mCollepedia)->nextCatPg();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00200000) != 0) {
            (&this->mCollepedia)->onConfirm();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00400000) != 0) {
            this->Colle_NavigateBack();
        } else if ((pad->mTurboPressButtonFlags & 0x8004) != 0) {
            (&this->mCollepedia)->cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & 0x10008) != 0) {
            (&this->mCollepedia)->cursorRight();
        } else if ((pad->mTurboPressButtonFlags & 0x2001) != 0) {
            (&this->mCollepedia)->cursorUp();
        } else if ((pad->mTurboPressButtonFlags & 0x4002) != 0) {
            (&this->mCollepedia)->cursorDown();
        } else if ((pad->mPad.mPressedButtonFlags & 0x00800000) != 0) {
            this->Colle_CloseMenu();
        }
    } else {
        // Wiimote/Nunchuk layout.
        if ((&this->mCollepedia)->canClaim() != 0) {
            this->mTitleAHelp.layoutHelpRow(0x50);
        } else {
            this->mTitleAHelp.layoutHelpRow(0x51);
        }
        if ((pad->mPad.mHeldButtonFlags & 0x1000) != 0 && (&this->mCollepedia)->isBusy() == 0) {
            // Holding the trigger pages through categories with the d-pad.
            this->mTitleAHelp.layoutHelpRow(0x52);
            if (this->mTimer > 1.0f) {
                playUISound(2);
            }
            this->mTimer = 0.0f;
            if ((pad->mTurboPressButtonFlags & 0x2001) != 0) {
                (&this->mCollepedia)->prevCatPg();
            } else if ((pad->mTurboPressButtonFlags & 0x4002) != 0) {
                (&this->mCollepedia)->nextCatPg();
            }
        } else if ((pad->mPad.mPressedButtonFlags & 0x10) != 0) {
            (&this->mCollepedia)->onConfirm();
        } else if ((pad->mPad.mPressedButtonFlags & 0x20) != 0) {
            this->Colle_NavigateBack();
        } else if ((pad->mTurboPressButtonFlags & 0x8004) != 0) {
            (&this->mCollepedia)->cursorLeft();
        } else if ((pad->mTurboPressButtonFlags & 0x10008) != 0) {
            (&this->mCollepedia)->cursorRight();
        } else if ((pad->mTurboPressButtonFlags & 0x2001) != 0) {
            (&this->mCollepedia)->cursorUp();
        } else if ((pad->mTurboPressButtonFlags & 0x4002) != 0) {
            (&this->mCollepedia)->cursorDown();
        } else if ((pad->mPad.mPressedButtonFlags & 0x400) != 0) {
            this->Colle_CloseMenu();
        }
    }
}

// Same idle+advance check as Colle_OpenMenu, but marks the menu as closing
// (mField54 = 1) instead of opening.
void CMenuCollepedia::Colle_MarkClosing() {
    if (this->mTitleAHelp.func_801C4124() != 0) {
        if ((&this->mCollepedia)->getInputOk() != 0) {
            this->mField54 = 1;
        }
    }
}

// Navigate the collepedia menu: forward input to the core, or close the
// detail view and return to the list (state 3).
void CMenuCollepedia::Colle_NavigateBack() {
    if ((&this->mCollepedia)->isOverlay() != 0) {
        (&this->mCollepedia)->onCancel();
    } else {
        if ((&this->mCollepedia)->isBusy() == 0) {
            this->mTitleAHelp.beginClose();
            (&this->mCollepedia)->reqCloseVw();
            this->mState = COLLEPEDIA_STATE_MARK_CLOSING;
        }
    }
}

// Close the collepedia menu: when the core is not blocking, run the close
// sequence (save prompt + close sound) and set state 4.
void CMenuCollepedia::Colle_CloseMenu() {
    if ((&this->mCollepedia)->isBusy() == 0) {
        CMainMenu* mainMenu = CMainMenu_GetInstancePtr();
        if (mainMenu != 0) {
            mainMenu->requestClose();
            playUISound(6);
        }
        this->mState = COLLEPEDIA_STATE_CLOSED;
        this->mField54 = 1;
    }
}




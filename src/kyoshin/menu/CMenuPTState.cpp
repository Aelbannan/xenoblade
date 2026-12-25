
#include <types.h>
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CPartyStateWin.hpp"
#include "kyoshin/CQuestWindow.hpp"
#include "kyoshin/menu/CMenuPTState.hpp"

#include "kyoshin/CMainMenu.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuPTState::~CMenuPTState() {}

void CMenuPTState::Init() {
    cf::CfGameManager::setPresentationFlag(true);
    cf::CfGameManager::suspendNpcs();
    mBgTex = CBgTex(0);
    mBgTex.load();
    mPartyStateWin = CPartyStateWin(this, mScene);

    mScene->addRenderCB(this, 0xd, 1);
    mScene->setDrawEnabled(0);
}

void CMenuPTState::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->setDrawEnabled(1);
    mScene->removeRenderCB(this);
    mBgTex.release();
    mPartyStateWin.TeardownWindow();
    sInstance = nullptr;
    cf::CfGameManager::resumeNpcs();
    cf::CfGameManager::setPresentationFlag(false);
    CUICfManager::startMapSelectWait();
}

// Per-frame party-menu update: gate on task state, run the open/close input
// edge while the window is settling, then advance the 4-state phase byte.
void CMenuPTState::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() != 0 || (gmPauseFlags & 0x200000) != 0) {
        return;
    }
    {
        if ((u8)(mPhase + 0xff) <= 1) {
            if (mPartyStateWin.QueryMenuClose() == 0) {
                CPad* pad = cf::CfGameManager::getCurrentPad();
                int accept;
                if (cf::CfGameManager::isClassicController(-1) != 0) {
                    accept = (pad->mPressedButtonFlags >> 23) & 1;
                } else {
                    accept = (pad->mPressedButtonFlags >> 10) & 1;
                }
                if (accept != 0) {
                    mPartyStateWin.StepPartySub();
                    CMainMenu* mainMenu = CMainMenu::getInstance();
                    if (mainMenu != 0) {
                        mainMenu->requestClose();
                        playUISound(6);
                    }
                    mPhase = MENU_PT_PHASE_DONE;
                }
            }
        }
        switch (mPhase) {
        case MENU_PT_PHASE_OPEN:
            // Background layout finished loading -> start the window open-in.
            if (mBgTex.isLoaded() != 0) {
                mPartyStateWin.OpenWindow();
                mPhase = MENU_PT_PHASE_ADVANCE;
            }
            break;
        case MENU_PT_PHASE_ADVANCE:
            mPhase = MENU_PT_PHASE_WAIT_LATCH;
            break;
        case MENU_PT_PHASE_WAIT_LATCH:
            if (mPartyStateWin.IsClosed() != 0) {
                mPhase = MENU_PT_PHASE_DONE;
            }
            break;
        case MENU_PT_PHASE_DONE:
            if (CUIBattleManager::isReady() != 0) {
                mRemoveRequest = 1;
            }
            break;
        }
        mBgTex.update();
        if (mPhase != MENU_PT_PHASE_DONE) {
            mPartyStateWin.FrameStep();
        }
    }
}

void CMenuPTState::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() != 0 || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (isMenuEnabled() == 0) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
}
inline CMenuPTState::CMenuPTState(CScn* scene)
    : mScene(scene), mBgTex(0), mPartyStateWin(0, 0), mPhase(MENU_PT_PHASE_OPEN) {}

CMenuPTState* CMenuPTState::sInstance;

CMenuPTState* CMenuPTState::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuPTState* menu = new (CWorkThreadSystem::getWorkMem()) CMenuPTState(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

// Singleton-existence query.
u32 CMenuPTState::isCreated() { return sInstance != nullptr; }

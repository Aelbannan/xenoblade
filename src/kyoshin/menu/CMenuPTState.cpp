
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
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuPTState::~CMenuPTState() {}

void CMenuPTState::Init() {
    cf::CfGameManager::setTimeStop(true);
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
    mPartyStateWin.Term();
    sInstance = nullptr;
    cf::CfGameManager::resumeNpcs();
    cf::CfGameManager::setTimeStop(false);
    CUICfManager::startMapSelectWait();
}

// Runs the menu; the cancel button closes it.
void CMenuPTState::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    {
        if ((u8)(mPhase + 0xff) <= 1) {
            if (!mPartyStateWin.IsBusy()) {
                CPad* pad = cf::CfGameManager::getCurrentPad();
                int leave;
                if (cf::CfGameManager::isClassicController(-1)) {
                    leave = (pad->mPressedButtonFlags >> PAD_INPUT_CLASSIC_X) & 1;
                } else {
                    leave = (pad->mPressedButtonFlags >> PAD_INPUT_MINUS) & 1;
                }
                if (leave != 0) {
                    mPartyStateWin.RefreshBattleUI();
                    CMainMenu* mainMenu = CMainMenu::getInstance();
                    if (mainMenu != nullptr) {
                        mainMenu->requestClose();
                        playUISound(6);
                    }
                    mPhase = MENU_PT_PHASE_CLOSED;
                }
            }
        }
        switch (mPhase) {
        case MENU_PT_PHASE_LOADING:
            if (mBgTex.isLoaded()) {
                mPartyStateWin.Init();
                mPhase = MENU_PT_PHASE_OPENING;
            }
            break;
        case MENU_PT_PHASE_OPENING:
            mPhase = MENU_PT_PHASE_INPUT;
            break;
        case MENU_PT_PHASE_INPUT:
            if (mPartyStateWin.IsClosed()) {
                mPhase = MENU_PT_PHASE_CLOSED;
            }
            break;
        case MENU_PT_PHASE_CLOSED:
            if (CUIBattleManager::isReady()) {
                mRemoveRequest = true;
            }
            break;
        }
        mBgTex.update();
        if (mPhase != MENU_PT_PHASE_CLOSED) {
            mPartyStateWin.Update();
        }
    }
}

void CMenuPTState::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
}
inline CMenuPTState::CMenuPTState(CScn* scene)
    : mScene(scene), mBgTex(0), mPartyStateWin(nullptr, nullptr), mPhase(MENU_PT_PHASE_LOADING) {}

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

bool CMenuPTState::isCreated() { return sInstance != nullptr; }

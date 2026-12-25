#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/makecrystal/CMenuMakeCrystal.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CBgTex.hpp"
#include "revolution/gx/GXPixel.h"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/core/CPadManager.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/menu/MenuSndApi.hpp"

// Render-gate mode bitfield (.sbss); bit 21 set means rendering is blocked.
#include "kyoshin/cf/CfGameManagerData.hpp"

void CTaskGame_stopVoice();
void CCharVoiceMan_FlushAll();

// Defined in CMiniMap.cpp (C++ linkage, retail symbol MiniMapSetActiveFlag__Fv).
void MiniMapSetActiveFlag();

CMenuMakeCrystal::CMenuMakeCrystal(CScn* scene) : mScene(scene), mBgTex(0), mCrystalWin(0, 0) {
    mState = MENU_MAKE_CRYSTAL_LOAD;
    mEtherMakeTutorial = 1;
}

CMenuMakeCrystal::~CMenuMakeCrystal() {}

void CMenuMakeCrystal::Init() {
    CCharVoiceMan_FlushAll();
    MenuSnd_StopAll();
    CTaskGame_stopVoice();
    cf::CfGameManager::setPresentationFlag(1);

    mBgTex = CBgTex(0);

    mBgTex.load();

    // Reset the window by assigning a freshly built one. The implicit
    // CMakeCrystalWin::operator= is inlined here; the member assignments it
    // calls (CModelDispMakeCrystal, CMCCrystalBox, CLoad, ...) are emitted
    // out of line in this unit.
    mCrystalWin = CMakeCrystalWin(this, mScene);

    // Register the render callback (the IScnRender sub-object at +0x58) with
    // the owning scene.
    mScene->addRenderCB(this, 0xD, 1);
    mScene->setDrawEnabled(0);

    mEtherMakeTutorial = (getGameFlag(FLAG_TUTORIAL_ETHER_MAKE) != 0);
    MiniMapSetActiveFlag();
}

#include "kyoshin/code_80135FDC_Lyt.hpp"

void CMenuMakeCrystal::Term() {
    CDeviceVI::waitForDrawDone();
    CUICfManager::queueMiniMap();
    mScene->setDrawEnabled(1);
    IScnRender* render = this;
    mScene->removeRenderCB(render);
    mBgTex.release();
    mCrystalWin.mkCrystalTeardown();
    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuMakeCrystal::Move() {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000))
        return;

    if (mCrystalWin.mkCrystalIsBusyState() == 0) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        u32 btn;
        // Button bit depends on the controller type (classic vs Wii).
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            btn = (pad->mPressedButtonFlags >> 23) & 1;
        } else {
            btn = (pad->mPressedButtonFlags >> 10) & 1;
        }
        if (btn != 0) {
            CMainMenu* mainMenu = CMainMenu_GetInstancePtr();
            if (mainMenu != 0) {
                mainMenu->requestClose();
                playUISound(6);
            }
            mState = MENU_MAKE_CRYSTAL_END;
        }
    }

    switch (mState) {
    case MENU_MAKE_CRYSTAL_LOAD:
        MakeCrystalInitWin();
        break;
    case MENU_MAKE_CRYSTAL_BUILT:
        mState = MENU_MAKE_CRYSTAL_RUN;
        break;
    case MENU_MAKE_CRYSTAL_RUN:
        if (mCrystalWin.isFinished() != 0) {
            mState = MENU_MAKE_CRYSTAL_END;
        }
        break;
    case MENU_MAKE_CRYSTAL_END:
        mRemoveRequest = 1;
        break;
    }

    mBgTex.update();
    mCrystalWin.mkCrystalTick();
}

void CMenuMakeCrystal::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0)
        return;
    GXSetZMode(GX_DISABLE, GX_NEVER, GX_DISABLE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.draw(&drawInfo);
}

// Singleton instance of the crystal-crafting menu.
CMenuMakeCrystal* CMenuMakeCrystal::sInstance;

CMenuMakeCrystal* CMenuMakeCrystal::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuMakeCrystal* menu = new (CWorkThreadSystem::getWorkMem()) CMenuMakeCrystal(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

bool CMenuMakeCrystal::isCreated() { return sInstance != nullptr; }
CScn* CMenuMakeCrystal::getScene() {
    CMenuMakeCrystal* p = CMenuMakeCrystal::sInstance;
    if (p != 0) {
        return p->mCrystalWin.getScene();
    }
    return 0;
}

void CMenuMakeCrystal::MakeCrystalInitWin() {
    if (mBgTex.isLoaded() != 0) {
        mCrystalWin.mkCrystalBuildWin();
        mState = MENU_MAKE_CRYSTAL_BUILT;
    }
}

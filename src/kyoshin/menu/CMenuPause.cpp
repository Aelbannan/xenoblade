#include "kyoshin/menu/CMenuPause.hpp"
#include "kyoshin/menu/MenuSnd.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include <revolution/GX.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include "kyoshin/cf/CfSoundMan.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuPause::~CMenuPause() {}

void CMenuPause::Init() {
    cf::CfGameManager::setTimeStop(true);
    MenuSndManager::pauseAll(1);

    // Scoped MEM2 region guard, then build the layout + animations.
    mMemRegion.createRegion((int)mtl::MemManager::getHandleMEM2(), 0x2000,
                            "CMenuPause", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);
    mtl::MemManager::setMemInitFlag(false);

    buildLayout(&mLayout, CUICfManager::getArcResourceAccessor(), "mf70_cf60_syswin13.brlyt");
    bindLayoutAnimTransform(mLayout,
                  &mAnim,
                  CUICfManager::getArcResourceAccessor(), "mf70_cf60_syswin13_in.brlan");

    nw4r::lyt::Pane* rootPane = mLayout->GetRootPane();
    IDeviceFontInfo* fontInfo =
        CDeviceFont::getFontInfo(1);
    ApplyFontToTxtPanes(rootPane, fontInfo->getFont());

    mLayout->SetAnimationEnable(
        mAnim, true);
    mLayout->Animate(0);

    // Fill the two message-table text fields.
    char* title = BdatTouchStringCell("MNU_sysmes", "name", 8);
    LayoutSetTextBoxFmtValue(mLayout, "txt_titlemes", title, nullptr);
    char* help0 = BdatTouchStringCell("MNU_kyeassign", "help", 0x6b);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes00", help0, nullptr);

    // Button pictures of the controller in use.
    {
        u16 msg = BdatGetU16ByTableKey(
            "MNU_kyeassign",
            cf::CfGameManager::isClassicController(-1) ? "fileID_2"
                                                      : "fileID_1",
            0x6b);
        char* handle = MakeTplNameSysFile(msg);
        TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, handle, nullptr);
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_btn00", tex);
            TPLHeader* header = tex->descriptorArray->textureHeader;
            u16 width = header->width;
            u16 height = header->height;
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()
                                         ->FindPaneByName("pic_btn00",
                                                          true);
            if (pane != nullptr) {
                pane->SetSize(nw4r::lyt::Size(width, height));
            }
        }
    }
    // Middle message-table text field between the two cursor variants.
    char* help1 = BdatTouchStringCell("MNU_kyeassign", "help", 0x6c);
    LayoutSetTextBoxFmtValue(mLayout, "txt_sysmes01", help1, nullptr);
    {
        u16 msg = BdatGetU16ByTableKey(
            "MNU_kyeassign",
            cf::CfGameManager::isClassicController(-1) ? "fileID_2"
                                                      : "fileID_1",
            0x6c);
        char* handle = MakeTplNameSysFile(msg);
        TPLPalette* tex = (TPLPalette*)CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, handle, nullptr);
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_btn01", tex);
            TPLHeader* header = tex->descriptorArray->textureHeader;
            u16 width = header->width;
            u16 height = header->height;
            nw4r::lyt::Pane* pane = mLayout->GetRootPane()
                                         ->FindPaneByName("pic_btn01",
                                                          true);
            if (pane != nullptr) {
                pane->SetSize(nw4r::lyt::Size(width, height));
            }
        }
    }

    mState = STATE_OPENING;
    playUISound(0xd);

    mField74 = 0;

    mScene->addRenderCB(this, 0x12, 0);

    mMemRegion.validateHeap();
}

void CMenuPause::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }

    mMemRegion.deleteRegion();

    sInstance = nullptr;
    MenuSndManager::pauseAll(0);
    cf::CfGameManager::setTimeStop(false);
}

void CMenuPause::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (mLayout == nullptr) {
        return;
    }

    switch (mState) {
    case STATE_OPENING:
        // Opening animation: tick it forward; when it finishes the menu is open.
        if (advanceAnimTransform(mAnim,
                          1.0f) != 0) {
            mState = STATE_OPEN;
        }
        break;
    case STATE_OPEN:
        // Wait for a cancel/confirm input to leave the pause menu.
        handleExitInput();
        break;
    case STATE_CLOSING:
        // Closing animation: when it finishes, the menu is closed.
        if (AnimRewindFrame(mAnim,
                          1.0f) != 0) {
            mState = STATE_CLOSED;
            mRemoveRequest = true;
        }
        break;
    }

    // Pump the layout animation once.
    mLayout->Animate(0);
}

void CMenuPause::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    if (mLayout != nullptr) {
        drawLayout(mLayout, &drawInfo, 0, 1);
    }
}

CMenuPause* CMenuPause::sInstance;

// Only one pause menu exists at a time.
CMenuPause* CMenuPause::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuPause* menu = new (CWorkThreadSystem::getWorkMem()) CMenuPause(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

bool CMenuPause::isInitialized() {
    return sInstance != nullptr;
}

bool CMenuPause::isActive() {
    if (sInstance == nullptr) {
        return false;
    }
    return sInstance->mState != STATE_CLOSING;
}

void CMenuPause::handleExitInput() {
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 confirm;
    u32 cancel;
    if (cf::CfGameManager::isClassicController(-1)) {
        confirm = (pad->mPressedButtonFlags >> 21) & 1;
        cancel = (pad->mPressedButtonFlags >> 22) & 1;
    } else {
        confirm = (pad->mPressedButtonFlags >> 4) & 1;
        cancel = (pad->mPressedButtonFlags >> 5) & 1;
    }
    if (confirm) {
        clearTalkVoiceWait();
        cf::CfGameManager::quitScene();
        cf::CfSoundMan::playRequest(0, 3, 0, 0.6f);
        cf::CfSoundMan::playRequest(0, 0xe, 0, 0.6f);
        mState = STATE_CLOSING;
    } else if (cancel) {
        playUISound(6);
        playUISound(0xe);
        mState = STATE_CLOSING;
    }
}

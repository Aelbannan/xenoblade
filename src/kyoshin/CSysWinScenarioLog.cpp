
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <types.h>

#include "kyoshin/CSysWinScenarioLog.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CDeviceVI.hpp"

#include <revolution/gx/GXPixel.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/lyt/lyt_textBox.h>
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CTagProcessorBase.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CUICfManager.hpp"

// name-guess: no JP map name; cached scenario-log singleton pointer.
CSysWinScenarioLog* CSysWinScenarioLog::sInstance;
// name-guess: no JP map name; cached MNU_scenario BDAT file pointer.
BdatHeader* sSysWinScenarioLogBdat;

CSysWinScenarioLog::CSysWinScenarioLog(CScn* scene)
    : mArchiveHandle(nullptr), mCommonBdatHandle(nullptr), mMemRegion(), mScene(scene), mState(STATE_LOADING),
      mpTagProcessor(nullptr), mpAccessor(nullptr), mpLayout(nullptr), mpAnim(nullptr) {
    cf::CfGameManager::setTimeStop(true);
    pushMenuDepth();
}

CSysWinScenarioLog::~CSysWinScenarioLog() {}

void CSysWinScenarioLog::Init() {
    mScene->addRenderCB(this, 0xD, 0);

    mArchiveHandle = CDeviceFile::readFile(
        mtl::MemManager::getHandleMEM2(), "menu/jp/ScenarioLog.arc", this, 0, 0);

    mCommonBdatHandle = CDeviceFile::readCommonArchiveFile(
        KyoshinHeap::getMenuBdatBuffer(), "/common/jp/bdat_menu_slog.bin", this, 0, 0);
}

void CSysWinScenarioLog::Term() {
    CDeviceVI::waitForDrawDone();
    closeFileHandle(&mArchiveHandle);
    closeFileHandle(&mCommonBdatHandle);
    CBdat::clearEntry(2);

    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    if (mpTagProcessor != nullptr) {
        delete mpTagProcessor;
        mpTagProcessor = nullptr;
    }
    releaseArcResourceAccessor(mpAccessor);
    mpAccessor = nullptr;
    sSysWinScenarioLogBdat = nullptr;
    mMemRegion.deleteRegion();
    CSysWinScenarioLog::sInstance = nullptr;

    mScene->removeRenderCB(this);

    popMenuDepth();
    if (getMenuDepth() == 0) {
        cf::CfGameManager::setTimeStop(false);
    }
}

void CSysWinScenarioLog::Move() {
    if (CTaskGame::getInstance()->isExiting() != 0 ||
        (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (isMenuEnabled() == 0) {
        return;
    }
    if (CMenuTutorial::isCreated() != 0) {
        return;
    }
    if (mpLayout == nullptr) {
        return;
    }
    {
        switch (mState) {
        case STATE_LOADING:
            openContent();
            break;
        case STATE_OPENING:
            if (advanceAnimTransform(mpAnim, 1.0f) != 0) {
                mState = STATE_OPEN;
            }
            break;
        case STATE_OPEN: {
            CPad* pad = cf::CfGameManager::getCurrentPad();
            bool pressed;
            if (cf::CfGameManager::isClassicController(-1) != 0) {
                pressed = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CLASSIC_A | PAD_INPUT_FLAG_CLASSIC_B |
                        PAD_INPUT_FLAG_CLASSIC_R)) != 0;
            } else {
                pressed = (pad->mPressedButtonFlags & (PAD_INPUT_FLAG_CORE_A | PAD_INPUT_FLAG_CORE_B |
                        PAD_INPUT_FLAG_FS_Z)) != 0;
            }
            if (pressed) {
                mState = STATE_CLOSING;
                playUISound(6);
                playUISound(0xE);
            }
            break;
        }
        case STATE_CLOSING:
            if (AnimRewindFrame(mpAnim, 1.0f) != 0) {
                mIsBlocking = 0;
                mRemoveRequest = 1;
            }
            break;
        }
        mpLayout->Animate(0);
    }
}

void CSysWinScenarioLog::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() != 0 ||
        (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (isMenuEnabled() == 0) {
        return;
    }
    if (CMenuTutorial::isCreated() != 0) {
        return;
    }
    if (mpLayout == nullptr) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mpLayout,
                  &drawInfo, 0, 1);
}

CSysWinScenarioLog* CSysWinScenarioLog::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CSysWinScenarioLog* obj = new (CWorkThreadSystem::getWorkMem())
        CSysWinScenarioLog(scene);
    CSysWinScenarioLog::sInstance = obj;
    obj->Regist(parent, false);
    return CSysWinScenarioLog::sInstance;
}

// name-guess: returns the live scenario-log window (CMainMenu treats non-null as busy).
CSysWinScenarioLog* CSysWinScenarioLog::getInstance() {
    return CSysWinScenarioLog::sInstance;
}

// Shows the text of the first row whose flag is not below the progress of the story.
void CSysWinScenarioLog::openContent() {
    if (mpLayout == nullptr) {
        return;
    }
    if (sSysWinScenarioLogBdat == nullptr) {
        return;
    }
    mState = STATE_OPENING;
    playUISound(0xd);
    char* texName;
    u16 maxId = (u16)getGameFlag(FLAG_SCENARIO);
    int chosen = 1;
    u16 count = (u16)CBdat::getMaxRow(sSysWinScenarioLogBdat);
    int i = 1;
    while ((u16)i <= count) {
        if (BdatGetU16Direct(sSysWinScenarioLogBdat, "flag",
                               (u16)i) >= maxId) {
            chosen = i;
            break;
        }
        i++;
    }
    char* s = BdatTouchStringCell("MNU_main", "name", 0x19);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_titlemes", s, nullptr);
    char* t = BdatGetPtrDirect(sSysWinScenarioLogBdat, "help",
                            (u16)chosen);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_sysmes01", t, mpTagProcessor);
    char* u = BdatTouchStringCell("MNU_kyeassign", "help", 0x2c);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_close00", u, nullptr);
    const char* sel = cf::CfGameManager::isClassicController(-1) != 0
                          ? "fileID_2"
                          : "fileID_1";
    u16 msgId = BdatGetU16ByTableKey("MNU_kyeassign", sel, 0x2c);
    texName = MakeTplNameSysFile(msgId);
    nw4r::lyt::ArcResourceAccessor* mgr = CUICfManager::getArcResourceAccessor();
    TPLPalette* tex = static_cast<TPLPalette*>(mgr->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
    if (tex == nullptr) {
        return;
    }
    PaneSetTexPaletteByName(mpLayout, "pic_btn00", tex);
    u16 w = tex->descriptorArray->textureHeader->width;
    u16 h = tex->descriptorArray->textureHeader->height;
    nw4r::lyt::Pane* pane =
        mpLayout->GetRootPane()->FindPaneByName("pic_btn00", 1);
    if (pane == nullptr) {
        return;
    }
    pane->SetSize(nw4r::lyt::Size((f32)(u32)w, (f32)(u32)h));
}

// The first file builds the window, the second holds the texts.
bool CSysWinScenarioLog::OnFileEvent(CEventFile* pEventFile) {
    CFileHandle* handle = pEventFile->mFileHandle;
    if (mArchiveHandle == handle) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x8000,
                                      "CSysWinScenarioLog", 0);
        CLayoutRegionScope memHost(&mMemRegion);
        u8* fileData = mArchiveHandle->getData();
        mtl::MemManager::setMemInitFlag(false);
        mpTagProcessor = new (CLibLayout::getAllocHandle()) CTagProcessor();
        mpAccessor = CLibLayout::createArcResourceAccessor();
        mpAccessor->Attach(fileData, "arc");
        buildLayout(&mpLayout, mpAccessor, "mf70_cf60_syswin14.brlyt");
        bindLayoutAnimTransform(mpLayout, &mpAnim, mpAccessor, "mf70_cf60_syswin14_in.brlan");
        nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
        IDeviceFontInfo* fontObj =
            CDeviceFont::getFontInfo(1);
        nw4r::ut::Font* font = fontObj->getFont();
        ApplyFontToTxtPanes(rootPane, font);
        mpLayout->SetAnimationEnable(mpAnim, true);
        mpLayout->Animate(0);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()
                                    ->FindPaneByName("txt_sysmes01", 1);
        static_cast<nw4r::lyt::TextBox*>(pane)->SetTagProcessor(mpTagProcessor);
        mArchiveHandle = nullptr;
        mMemRegion.validateHeap();
        return 1;
    }
    if (mCommonBdatHandle == handle) {
        CBdat::setBdatEntry(2, mCommonBdatHandle->getData());
        sSysWinScenarioLogBdat = CBdat::getInstance()->getFP("MNU_scenario");
        mCommonBdatHandle = nullptr;
        return 1;
    }
    return 0;
}

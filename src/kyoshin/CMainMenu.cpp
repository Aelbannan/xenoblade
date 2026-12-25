#include "kyoshin/menu/CMenuKizunagram.hpp"
#include "kyoshin/CUICfManager.hpp"
#include <types.h>
#include "monolib/lib/CLibLayout.hpp"
#include <string.h>
#include "kyoshin/CMainMenu.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/makecrystal/CMenuMakeCrystal.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/CSysWinBuff.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Live scenario-log window, non-null while it is open (CSysWinScenarioLog.cpp).
class CSysWinScenarioLog;

#include "kyoshin/cf/CfGameManager.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/menu/CMenuSkipTimer.hpp"

#include "kyoshin/cf/CBattleManager.hpp"

#include "kyoshin/CGimmickGlobal.hpp"

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_pane.h>
#include <nw4r/math/math_types.h>
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/menu/CMenuArtsSet.hpp"
#include "kyoshin/menu/CMenuCollepedia.hpp"
#include "kyoshin/menu/CMenuItem.hpp"
#include "kyoshin/menu/CMenuKizunaTalkList.hpp"
#include "kyoshin/menu/CMenuMapSelect.hpp"
#include "kyoshin/menu/CMenuOption.hpp"
#include "kyoshin/menu/CMenuPTState.hpp"
#include "kyoshin/menu/CMenuPassiveSkill.hpp"
#include "kyoshin/menu/CMenuPlayAward.hpp"
#include "kyoshin/menu/CMenuQuestLog.hpp"
#include "kyoshin/menu/CMenuSave.hpp"
#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/menu/CMenuTutorialList.hpp"
#include "kyoshin/CSysWinScenarioLog.hpp"
#include "kyoshin/CSystemWindow.hpp"

CMainCur::~CMainCur() {}

void CMainCur::initLayout() {
    buildLayout(&mpLayout, mArcResAcc, "mf01_main21_cursor.brlyt");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans0, mArcResAcc, "mf01_main21_cursor_roop.brlan");
    bindLayoutAnimTransform(mpLayout, &mpAnimTrans1, mArcResAcc, "mf01_main21_cursor_on.brlan");
    mpLayout->UnbindAllAnimation();
    DeactivateTail();
}

// Moves the "Param" pane to the cursor position.
void CMainCur::setRootPaneTranslate(const nw4r::math::VEC3* pos) {
    nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("txt_cursor", true);
    if (pane != nullptr) {
        pane->SetTranslate(*pos);
    }
}

CMainMenu::CMainMenu(CScn* scene)
    : mScene(scene),
      mArcFile(nullptr),
      mArcResAcc(nullptr),
      mpLayout(nullptr),
      mAnimIn(nullptr),
      mAnimOut(nullptr),
      mAnimSubIn(nullptr),
      mAnimSubOut(nullptr),
      mMainCur(nullptr),
      mSubCur(nullptr),
      mCursor(MAIN_MENU_ENTRY_PARTY),
      mSubCursor(0),
      mState(MAIN_MENU_STATE_OPEN) {
    mMoveFunc = static_cast<MoveFunc>(&CMainMenu::moveWaitLoad);
}

CMainMenu::~CMainMenu() {}

CMainMenu* CMainMenu::getInstance() {
    return sInstance;
}

static const char* sArcName = "menu/jp/MainMenu.arc";

void CMainMenu::Init() {
    mArcFile = CDeviceFile::readFile(mtl::MemManager::getHandleMEM2(), sArcName, this, 0, 0);
}

void CMainMenu::Term() {
    CDeviceVI::waitForDrawDone();
    mScene->removeRenderCB(this);
    closeFileHandle(&mArcFile);
    mMainCur.cleanup();
    mSubCur.cleanup();
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = nullptr;
    mMemRegion.deleteRegion();
    sInstance = nullptr;
}

static const s16 sCursorPosX[] = {-192, -128, -64, 0, 64, 128, 192};

// Show the name and help text of a menu entry (0: none).
void CMainMenu::updateText(int id) {
    if (id > 0) {
        char* name = BdatTouchStringCell("MNU_main", "name", id);
        char* help = BdatTouchStringCell("MNU_main", "help", id);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_suject", name, nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_helpmess", help, nullptr);
    } else {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_suject", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_helpmess", "", nullptr);
    }
}

// Show the text of the selected main entry.
void CMainMenu::updateMainText() {
    updateText(mCursor + 1);
}

// Move the main cursor to the selected entry and show its text.
void CMainMenu::updateMainCursor() {
    nw4r::lyt::Pane* pane = mMainCur.mpLayout->GetRootPane()->FindPaneByName("txt_cursor", true);
    nw4r::math::VEC3 vec; // not set when the pane is missing
    if (pane != nullptr) {
        vec = pane->GetTranslate();
    }
    vec.x = sCursorPosX[mCursor];
    mMainCur.setRootPaneTranslate(&vec);
    updateMainText();
}

// Waits for OnFileEvent.
void CMainMenu::moveWaitLoad() {
    if (mArcFile != nullptr) {
        return;
    }
    mMoveFunc = static_cast<MoveFunc>(&CMainMenu::moveMain);
}

void CMainMenu::moveMain() {
    if (isMenuEnabled() == 0) {
        return;
    }
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT)) {
        mRemoveRequest = 1;
        return;
    }
    if (CSysWinScenarioLog::getInstance() != nullptr) return;
    if (CSysWinBuff::getInstance() != nullptr) return;
    if (CMenuPTState::isCreated() != 0) return;
    if (CMenuItem::isCreated() != 0) return;
    if (CMenuQuestLog::isCreated() != 0) return;
    if (CMenuMakeCrystal::isCreated() != 0) return;
    if (CMenuArtsSet::isCreated() != 0) return;
    if (CMenuMapSelect::isCreated() != 0) return;
    if (CMenuCollepedia::isCreated() != 0) return;
    if (CMenuKizunagram::isCreated() != 0) return;
    if (CMenuPassiveSkill::isCreated() != 0) return;
    if (CMenuPlayAward::isCreated() != 0) return;
    if (CMenuKizunaTalkList::isCreated() != 0) return;
    if (CMenuSave::isCreated() != 0) return;
    if (CMenuOption::isCreated() != 0) return;
    if (CMenuSkipTimer::isCreated() != 0) return;
    if (CMenuTutorialList::isCreated() != 0) return;

    refreshFlags();

    switch (mState) {
    case MAIN_MENU_STATE_OPEN:
        playUISound(8);
        mState = MAIN_MENU_STATE_IN;
        break;
    case MAIN_MENU_STATE_IN:
        if (advanceAnimTransform(mAnimIn, 1.0f) == 0) {
            break;
        }
        updateMainText();
        mMainCur.SetVisible(1);
        mState = MAIN_MENU_STATE_SELECT;
        break;
    case MAIN_MENU_STATE_SELECT:
        handleInput();
        break;
    case MAIN_MENU_STATE_OUT:
        if (advanceAnimTransform(mAnimOut, 1.0f) == 0) {
            break;
        }
        mRemoveRequest = 1;
        mState = MAIN_MENU_STATE_OPEN;
        break;
    case MAIN_MENU_STATE_OPEN_SCREEN:
        if (isInputBlocked() == 0 && CMenuTutorial::isCreated() == 0) {
            switch (mCursor) {
            case MAIN_MENU_ENTRY_MAP:
                CUICfManager::queueMapSelectMenu();
                break;
            case MAIN_MENU_ENTRY_PARTY:
                CUICfManager::queuePTStateMenu();
                break;
            }
        }
        mState = MAIN_MENU_STATE_SELECT;
        break;
    case MAIN_MENU_STATE_SUB_IN:
        stepSubIn();
        break;
    case MAIN_MENU_STATE_SUB_SELECT:
        handleSubInput();
        break;
    case MAIN_MENU_STATE_SUB_OUT:
        if (advanceAnimTransform(mAnimSubOut, 1.0f) == 0) {
            break;
        }
        updateMainText();
        mState = MAIN_MENU_STATE_SELECT;
        break;
    case MAIN_MENU_STATE_OPEN_SUB_SCREEN:
        openSubScreen();
        break;
    }

    mpLayout->Animate(0);
    mMainCur.Update();
    mSubCur.Update();
}

bool CMainMenu::OnFileEvent(CEventFile* pEventFile) {
    if (mArcFile == pEventFile->mFileHandle) {
        mMemRegion.createRegion(
            mtl::MemManager::getHandleMEM2(), 0xCC00, "CMainMenu", 0);
        CLayoutRegionScope memHost(&mMemRegion);

        u8* fileData = mArcFile->getData();
        mtl::MemManager::setMemInitFlag(false);

            mArcResAcc = CLibLayout::createArcResourceAccessor();
            mArcResAcc->Attach(fileData, "arc");
            buildLayout(&mpLayout, mArcResAcc, "mf01_main00_icon.brlyt");
            bindLayoutAnimTransform(mpLayout, &mAnimIn, mArcResAcc,
                          "mf01_main00_icon_in.brlan");
            bindLayoutAnimTransform(mpLayout, &mAnimOut, mArcResAcc,
                          "mf01_main00_icon_out.brlan");
            bindLayoutAnimTransform(mpLayout, &mAnimSubIn, mArcResAcc,
                          "mf01_main00_icon_sub_in.brlan");
            bindLayoutAnimTransform(mpLayout, &mAnimSubOut, mArcResAcc,
                          "mf01_main00_icon_sub_out.brlan");

            nw4r::lyt::Pane* rootPane = mpLayout->GetRootPane();
            IDeviceFontInfo* fontInfo =
                CDeviceFont::getFontInfo(1);
            ApplyFontToTxtPanes(rootPane, fontInfo->getFont());

            LayoutSetTextBoxFmtValue(mpLayout, "txt_suject", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_helpmess", "", nullptr);

            mpLayout->SetAnimationEnable(mAnimOut, false);
            mpLayout->SetAnimationEnable(mAnimSubIn, false);
            mpLayout->SetAnimationEnable(mAnimSubOut, false);
            mpLayout->SetAnimationEnable(mAnimIn, true);
            mAnimIn->SetFrame(0.0f);
            mpLayout->Animate(0);

            mMainCur = CMainCur(mArcResAcc);
            mMainCur.initLayout();
            mSubCur = CSubCur(mArcResAcc);
            mSubCur.initLayout();

            refreshFlags();

            mScene->addRenderCB(this, 0xa, 0);

            mArcFile = nullptr;
            mMemRegion.validateHeap();
            return true;
    }
    return false;
}

void CMainMenu::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled())
        return;
    if (gmGameFlags & (GAME_MASK_BUSY | GAME_FLAG_EVENT))
        return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawLayout(mpLayout, &drawInfo, 0, 1);
    mMainCur.DrawLayout(&drawInfo);
    mSubCur.DrawLayout(&drawInfo);
}

CMainMenu* CMainMenu::sInstance;

CMainMenu* CMainMenu::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMainMenu* menu = new (CWorkThreadSystem::getWorkMem()) CMainMenu(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

// Whether the main menu or one of its screens is open.
int CMainMenu::isOpen() {
    if (isAnyMenuOpen() != 0) {
        return 1;
    }
    return sInstance != nullptr ? 1 : 0;
}

int CMainMenu::isAnyMenuOpen() {
    if (CMenuPTState::isCreated()) return 1;
    if (CMenuItem::isCreated()) return 1;
    if (CMenuQuestLog::isCreated()) return 1;
    if (CMenuMakeCrystal::isCreated()) return 1;
    if (CMenuArtsSet::isCreated()) return 1;
    if (CMenuMapSelect::isCreated()) return 1;
    if (CMenuCollepedia::isCreated()) return 1;
    if (CMenuKizunagram::isCreated()) return 1;
    if (CMenuPassiveSkill::isCreated()) return 1;
    if (CMenuPlayAward::isCreated()) return 1;
    if (CMenuKizunaTalkList::isCreated()) return 1;
    if (CMenuSave::isCreated()) return 1;
    if (CMenuOption::isCreated()) return 1;
    if (CMenuSkipTimer::isCreated()) return 1;
    return CMenuTutorialList::isCreated();
}

// Whether one of the screens is open or about to open.
u32 CMainMenu::checkOpenState() {
    if (isAnyMenuOpen() != 0) {
        return 1;
    }
    CMainMenu* menu = sInstance;
    if (menu == nullptr) {
        return 0;
    }
    if (menu->mState == MAIN_MENU_STATE_OPEN_SCREEN) {
        return 1;
    }
    return menu->mState == MAIN_MENU_STATE_OPEN_SUB_SCREEN;
}

void CMainMenu::requestClose() {
    mRemoveRequest = 1;
}

// Move the sub-cursor to the selected entry of the open page.
void CMainMenu::updateSubCursorPos() {
    char buf[0x20];
    sprintf(buf, "pic_base%02d_%02d", mCursor + 1, mSubCursor + 1);
    nw4r::lyt::Pane* pane1 =
        mpLayout->GetRootPane()->FindPaneByName(buf, true);
    nw4r::lyt::Pane* pane2 =
        mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
    nw4r::math::VEC3 vec = ScalePaneWorldPos(pane1, pane2,
                  mpLayout->GetRootPane());
    mSubCur.setRootPaneTranslate(&vec);
}

static void showSubBasePanes(CMainMenu* menu, bool showBase2, bool showBase3, bool showBase5, bool showBase6, bool showBase7);

void CMainMenu::handleInput() {
    if (isInputBlocked() != 0) {
        // Closes the menu.
        mpLayout->SetAnimationEnable(mAnimSubIn, false);
        mpLayout->SetAnimationEnable(mAnimSubOut, false);
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimOut, true);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_suject", "", nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_helpmess", "", nullptr);
        mMainCur.SetVisible(0);
        playUISound(9);
        mState = MAIN_MENU_STATE_OUT;
        return;
    }
    if (CMenuTutorial::isCreated() != 0) {
        return;
    }
    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Held-button early-outs per input style.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZL) {
            return;
        }
    } else {
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_C) {
            return;
        }
    }

    u32 bPressed, t, p, down, up, aPressed, confirm;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        p = pad->mPressedButtonFlags;
        t = pad->mTurboPressButtonFlags;
        aPressed = (p >> 21) & 1;
        down = t & PAD_INPUT_FLAG_LEFT;
        confirm = (p & (PAD_INPUT_FLAG_MINUS | PAD_INPUT_FLAG_CLASSIC_B)) != 0;
        up = (t >> 1) & 1;
        bPressed = (p >> 26) & 1;
    } else {
        u32 turboPressed = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPressedButtonFlags;
        aPressed = (pressed >> 4) & 1;
        down = turboPressed & PAD_INPUT_FLAG_LEFT;
        confirm = (pressed & (PAD_INPUT_FLAG_CORE_B | PAD_INPUT_FLAG_MINUS)) != 0;
        up = (turboPressed >> 1) & 1;
        bPressed = (pressed >> 12) & 1;
    }

    if (down != 0) {
        // Down: wrap the main cursor backward and reposition it.
        if (--mCursor < 0) {
            mCursor = MAIN_MENU_ENTRY_SYSTEM;
        }
        updateMainCursor();
        playUISound(0x6a);
        return;
    }
    if (up != 0) {
        // Up: wrap the main cursor forward and reposition it.
        if (++mCursor > MAIN_MENU_ENTRY_SYSTEM) {
            mCursor = MAIN_MENU_ENTRY_MAP;
        }
        updateMainCursor();
        playUISound(0x6a);
        return;
    }
    if (aPressed != 0) {
        // Confirm: reject unavailable entries, otherwise open the selected menu.
        s32 sel = mCursor;
        if (mItemLocked[sel] != 0) {
            playUISound(5);
            return;
        }
        // MAP and PARTY open a screen at once, the others their sub menu.
        switch (sel) {
        case MAIN_MENU_ENTRY_MAP:
        case MAIN_MENU_ENTRY_PARTY:
            // Header entries: activate the main cursor and enter screen-open state.
            mMainCur.SetActive();
            mState = MAIN_MENU_STATE_OPEN_SCREEN;
            playUISound(0x6b);
            return;
        case MAIN_MENU_ENTRY_ITEM: {
            showSubBasePanes(this, true, false, false, false, false);
            mpLayout->SetAnimationEnable(mAnimSubOut, false);
            mpLayout->SetAnimationEnable(mAnimIn, false);
            mpLayout->SetAnimationEnable(mAnimOut, false);
            mpLayout->SetAnimationEnable(mAnimSubIn, true);
            mAnimSubIn->SetFrame(0.0f);
            mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        case MAIN_MENU_ENTRY_ARTS: {
            showSubBasePanes(this, false, true, false, false, false);
            mpLayout->SetAnimationEnable(mAnimSubOut, false);
            mpLayout->SetAnimationEnable(mAnimIn, false);
            mpLayout->SetAnimationEnable(mAnimOut, false);
            mpLayout->SetAnimationEnable(mAnimSubIn, true);
            mAnimSubIn->SetFrame(0.0f);
            mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        case MAIN_MENU_ENTRY_RECORD: {
            showSubBasePanes(this, false, false, true, false, false);
            mpLayout->SetAnimationEnable(mAnimSubOut, false);
            mpLayout->SetAnimationEnable(mAnimIn, false);
            mpLayout->SetAnimationEnable(mAnimOut, false);
            mpLayout->SetAnimationEnable(mAnimSubIn, true);
            mAnimSubIn->SetFrame(0.0f);
            mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        case MAIN_MENU_ENTRY_OTHER: {
            showSubBasePanes(this, false, false, false, true, false);
            mpLayout->SetAnimationEnable(mAnimSubOut, false);
            mpLayout->SetAnimationEnable(mAnimIn, false);
            mpLayout->SetAnimationEnable(mAnimOut, false);
            mpLayout->SetAnimationEnable(mAnimSubIn, true);
            mAnimSubIn->SetFrame(0.0f);
            mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        case MAIN_MENU_ENTRY_SYSTEM: {
            showSubBasePanes(this, false, false, false, false, true);
            mpLayout->SetAnimationEnable(mAnimSubOut, false);
            mpLayout->SetAnimationEnable(mAnimIn, false);
            mpLayout->SetAnimationEnable(mAnimOut, false);
            mpLayout->SetAnimationEnable(mAnimSubIn, true);
            mAnimSubIn->SetFrame(0.0f);
            mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        default:
            break;
        }
    } else {
        if (confirm != 0) {
            // Cancel: same tail as the input-lock branch above.
            mpLayout->SetAnimationEnable(mAnimSubIn, false);
            mpLayout->SetAnimationEnable(mAnimSubOut, false);
            mpLayout->SetAnimationEnable(mAnimIn, false);
            mpLayout->SetAnimationEnable(mAnimOut, true);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_suject", "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_helpmess", "", nullptr);
            mMainCur.SetVisible(0);
            playUISound(9);
            mState = MAIN_MENU_STATE_OUT;
            return;
        }
        if (bPressed != 0) {
            CUIWindowManager::createSysWinScenarioLog();
        }
    }
}

// name-guess: saving is not possible while a gimmick or the game forbids it, while the
// player is busy or in the air, and from late in the story on.
static inline int isSaveLocked() {
    if (getGimmickGlobal() != nullptr && (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_NO_SAVING)) return 1;
    if (gmPauseFlags & PAUSE_FLAG_SAVE_DISABLED) return 1;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != nullptr && cf::CfGameManager::getPlayer(0)->mAnimTarget != nullptr) {
        u32 flags = cf::CfGameManager::getPlayer(0)->mAnimTarget->mMoveFlags;
        if ((flags & cf::CActParamAnimGame::MOVE_ON_VOLUME) ||
            (flags & cf::CActParamAnimGame::MOVE_ON_GROUND) == 0 ||
            (flags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR)) return 1;
    }
    return getGameFlag(FLAG_SCENARIO) >= 0x18E;
}

void CMainMenu::stepSubIn() {
    if (advanceAnimTransform(mAnimSubIn, 1.0f) == 0) {
        return;
    }
    mSubCursor = 0;
    int idx = 0;
    switch (mCursor) {
    case MAIN_MENU_ENTRY_ITEM: idx = 0x8; break;
    case MAIN_MENU_ENTRY_ARTS: idx = 0xb; break;
    case MAIN_MENU_ENTRY_RECORD: idx = 0xd; break;
    case MAIN_MENU_ENTRY_OTHER: idx = 0x11; break;
    case MAIN_MENU_ENTRY_SYSTEM: idx = 0x13; break;
    }
    if (idx == 0x13) {
        if (isSaveLocked() != 0) idx = 0x16;
    }
    updateSubCursorPos();
    updateText(idx);
    mMainCur.SetVisible(0);
    mSubCur.SetVisible(1);
    mState = MAIN_MENU_STATE_SUB_SELECT;
}

static inline void showSubBasePanes(CMainMenu* menu, bool showBase2, bool showBase3, bool showBase5, bool showBase6, bool showBase7) {
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base02_01", true)->SetVisible(showBase2);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base02_02", true)->SetVisible(showBase2);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base02_03", true)->SetVisible(showBase2);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base03_01", true)->SetVisible(showBase3);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base03_02", true)->SetVisible(showBase3);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base05_01", true)->SetVisible(showBase5);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base05_02", true)->SetVisible(showBase5);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base05_03", true)->SetVisible(showBase5);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base05_04", true)->SetVisible(showBase5);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base06_01", true)->SetVisible(showBase6);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base06_02", true)->SetVisible(showBase6);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base07_01", true)->SetVisible(showBase7);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base07_02", true)->SetVisible(showBase7);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base07_03", true)->SetVisible(showBase7);
}

void CMainMenu::handleSubInput() {

    if (isInputBlocked() != 0) {
        // Input locked: stop the intro animations and move to the exit state.
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimOut, false);
        mpLayout->SetAnimationEnable(mAnimSubIn, false);
        mpLayout->SetAnimationEnable(mAnimSubOut, true);
        mAnimSubOut->SetFrame(0.0f);
        mMainCur.SetVisible(1);
        mSubCur.SetVisible(0);
        playUISound(6);
        mState = MAIN_MENU_STATE_SUB_OUT;
        return;
    }
    if (CMenuTutorial::isCreated() != 0) {
        return;
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    // First mode query: held-button early-outs per input style.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZL) {
            return;
        }
    } else {
        if (pad->mHeldButtonFlags & PAD_INPUT_FLAG_FS_C) {
            return;
        }
    }
    u32 bPressed, t, p, down, up, aPressed, confirm;
    // Second mode query picks the button extraction.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        p = pad->mPressedButtonFlags;
        t = pad->mTurboPressButtonFlags;
        u32 cHi = p & PAD_INPUT_FLAG_CLASSIC_B;
        aPressed = (p >> 21) & 1;
        u32 cLo = p & PAD_INPUT_FLAG_MINUS;
        down = t & PAD_INPUT_FLAG_LEFT;
        confirm = (cHi | cLo) != 0;
        up = (t >> 1) & 1;
        bPressed = (p >> 26) & 1;
    } else {
        u32 turboPressed = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPressedButtonFlags;
        u32 c = pressed & (PAD_INPUT_FLAG_CORE_B | PAD_INPUT_FLAG_MINUS);
        aPressed = (pressed >> 4) & 1;
        down = turboPressed & PAD_INPUT_FLAG_LEFT;
        confirm = c != 0;
        up = (turboPressed >> 1) & 1;
        bPressed = (pressed >> 12) & 1;
    }

    if (down != 0) {
        // Down: wrap the sub-cursor backward, then move the cursor pane.
        switch (mCursor) {
        case MAIN_MENU_ENTRY_ITEM:
            if (--mSubCursor < 0) mSubCursor = 2;
            break;
        case MAIN_MENU_ENTRY_ARTS:
            if (--mSubCursor < 0) mSubCursor = 1;
            break;
        case MAIN_MENU_ENTRY_RECORD:
            if (--mSubCursor < 0) mSubCursor = 3;
            break;
        case MAIN_MENU_ENTRY_OTHER:
            if (--mSubCursor < 0) mSubCursor = 1;
            break;
        case MAIN_MENU_ENTRY_SYSTEM:
            if (--mSubCursor < 0) mSubCursor = 2;
            break;
        }
        updateSubCursorPos();
        playUISound(0x6a);
    } else if (up != 0) {
        // Up: wrap the sub-cursor forward, then move the cursor pane.
        switch (mCursor) {
        case MAIN_MENU_ENTRY_ITEM:
            if (++mSubCursor > 2) mSubCursor = 0;
            break;
        case MAIN_MENU_ENTRY_ARTS:
            if (++mSubCursor > 1) mSubCursor = 0;
            break;
        case MAIN_MENU_ENTRY_RECORD:
            if (++mSubCursor > 3) mSubCursor = 0;
            break;
        case MAIN_MENU_ENTRY_OTHER:
            if (++mSubCursor > 1) mSubCursor = 0;
            break;
        case MAIN_MENU_ENTRY_SYSTEM:
            if (++mSubCursor > 2) mSubCursor = 0;
            break;
        }
        updateSubCursorPos();
        playUISound(0x6a);
    } else if (aPressed != 0) {
        // A locked entry only buzzes.
        u8 idx = 0;
        switch (mCursor) {
        case MAIN_MENU_ENTRY_ITEM: idx = mSubCursor; break;
        case MAIN_MENU_ENTRY_ARTS: idx = mSubCursor + 3; break;
        case MAIN_MENU_ENTRY_RECORD: idx = mSubCursor + 5; break;
        case MAIN_MENU_ENTRY_OTHER: idx = mSubCursor + 9; break;
        case MAIN_MENU_ENTRY_SYSTEM: idx = mSubCursor + 0xb; break;
        }
        if (mSubItemLocked[idx] != 0) {
            playUISound(5);
            return;
        }
        if (mCursor == MAIN_MENU_ENTRY_SYSTEM && mSubCursor == SYSTEM_ENTRY_SAVE) {
            cf::CfGameManager::setTimeStop(true);
            cf::CfObjectActor* player =
                static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            if (player != nullptr && player->mAnimTarget != nullptr) {
                player->setPos(&player->mAnimTarget->mPrevPos);
            }
        }
        playUISound(0x6b);
        mState = MAIN_MENU_STATE_OPEN_SUB_SCREEN;
        mSubCur.SetActive();
    } else if (confirm != 0) {
        // Cancel: stop the animations and move to the exit state.
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimOut, false);
        mpLayout->SetAnimationEnable(mAnimSubIn, false);
        mpLayout->SetAnimationEnable(mAnimSubOut, true);
        mAnimSubOut->SetFrame(0.0f);
        mMainCur.SetVisible(1);
        mSubCur.SetVisible(0);
        playUISound(6);
        mState = MAIN_MENU_STATE_SUB_OUT;
    } else if (bPressed != 0) {
        CUIWindowManager::createSysWinScenarioLog();
    }

    // Show the help text of the item under the cursor.
    int idx = 0;
    switch (mCursor) {
    case MAIN_MENU_ENTRY_ITEM: idx = mSubCursor + 0x8; break;
    case MAIN_MENU_ENTRY_ARTS: idx = mSubCursor + 0xb; break;
    case MAIN_MENU_ENTRY_RECORD: idx = mSubCursor + 0xd; break;
    case MAIN_MENU_ENTRY_OTHER: idx = mSubCursor + 0x11; break;
    case MAIN_MENU_ENTRY_SYSTEM:
        idx = mSubCursor + 0x13;
        if (idx == 0x13) {
            if (isSaveLocked() != 0) idx = 0x16;
            if (gmPauseFlags & PAUSE_FLAG_SAVE_DISABLED) idx = 0x17;
        } else if (idx == 0x14 && (gmPauseFlags & PAUSE_FLAG_SAVE_DISABLED)) {
            idx = 0x18;
        }
        break;
    }
    updateText(idx);
}

void CMainMenu::openSubScreen() {
    if (isInputBlocked() == 0 && CMenuTutorial::isCreated() == 0) {
        switch (mCursor) {
        case MAIN_MENU_ENTRY_ITEM:
            switch (mSubCursor) {
            case ITEM_ENTRY_ITEMS: CUICfManager::queueItemMenu(); break;
            case ITEM_ENTRY_MAKE_CRYSTAL: CUICfManager::queueMakeCrystalMenu(); break;
            case ITEM_ENTRY_COLLEPEDIA: CUICfManager::queueCollepediaMenu(); break;
            }
            break;
        case MAIN_MENU_ENTRY_ARTS:
            switch (mSubCursor) {
            case ARTS_ENTRY_ARTS: CUICfManager::queueArtsSetMenu(); break;
            case ARTS_ENTRY_PASSIVE_SKILLS: CUICfManager::queuePassiveSkillMenu(); break;
            }
            break;
        case MAIN_MENU_ENTRY_RECORD:
            switch (mSubCursor) {
            case RECORD_ENTRY_QUEST_LOG: CUICfManager::queueQuestLogMenu(0); break;
            case RECORD_ENTRY_KIZUNAGRAM: CUICfManager::queueKizunagramMenu(1); break;
            case RECORD_ENTRY_KIZUNA_TALKS: CUICfManager::queueKizunaTalkListMenu(); break;
            case RECORD_ENTRY_PLAY_AWARDS: CUICfManager::queuePlayAwardMenu(); break;
            }
            break;
        case MAIN_MENU_ENTRY_OTHER:
            switch (mSubCursor) {
            case OTHER_ENTRY_SKIP_TIMER: CUICfManager::queueSkipTimerMenu(); break;
            case OTHER_ENTRY_TUTORIALS: CUICfManager::queueTutorialListMenu(0); break;
            }
            break;
        case MAIN_MENU_ENTRY_SYSTEM:
            switch (mSubCursor) {
            case SYSTEM_ENTRY_SAVE: CUICfManager::queueSaveMenu(0, 1); break;
            case SYSTEM_ENTRY_LOAD: CUICfManager::openSaveMenu(); break;
            case SYSTEM_ENTRY_OPTIONS: CUICfManager::queueOptionMenu(1); break;
            }
            break;
        }
    }
    mState = MAIN_MENU_STATE_SUB_SELECT;
}

int CMainMenu::isInputBlocked() {
    // 1 while the player is dead, in the air or in battle, or while another window, an event or a gimmick forbids the
    // menu.
    cf::CfObjectActor* player =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player != nullptr) {
        float hp = player->getHp();
        if (0.0f == hp) return 1;
        cf::CActParamAnimGame* anim = player->mAnimTarget;
        if (anim != nullptr) {
            int cond = (anim->mMoveFlags >> 15) & 1;
            if (cf::CfGameManager::isSceneStopped() != 0) cond = 1;
            if ((cond == 0 && (anim->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) ||
                (anim->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) != 0 ||
                (anim->mMoveFlags & cf::CActParamAnimGame::MOVE_DAMAGE_FLOOR) != 0) {
                return 1;
            }
        }
    }
    // Active battle objects (non-empty manager list).
    if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) return 1;
    if (hasQuestWindow()) return 1;
    if (CSystemWindow::getInstance()) return 1;
    if (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_NO_MENU) return 1;
    // Presentation-flag / close gates.
    if (gmTestGameFlags(GAME_FLAG_MAP_JUMP) || gmTestGameFlags(GAME_FLAG_EVENT) ||
        cf::CfGameManager::isEventActive() != 0) {
        return 1;
    }
    return CUICfManager::hasQuestRequest();
}

void CMainMenu::refreshFlags() {
    // Finds out which entries are locked.
    mItemLocked[0] = 0;
    mItemLocked[1] = 0;
    mItemLocked[2] = 0;
    mItemLocked[3] = 0;
    mItemLocked[4] = 0;
    mItemLocked[5] = 0;
    mItemLocked[6] = 0;
    mSubItemLocked[0] = 0;

    // Locked with fewer than two characters in the party, once quest 80 is finished.
    bool partyFlag = getGameFlag(FLAG_QUEST + 80) != QUEST_STATE_FINISHED_A;
    bool locked;
    if (partyFlag) {
        locked = true;
    } else {
        updatePartyList(1);
        locked = getPartyCount() < 2;
    }
    mSubItemLocked[1] = locked;

    mSubItemLocked[2] = getGameFlag(FLAG_TUTORIAL_COLLEPEDIA) == 0 ? 1 : 0;
    mSubItemLocked[3] = getGameFlag(FLAG_TUTORIAL_ARTS_SET) == 0 ? 1 : 0;
    mSubItemLocked[4] = getGameFlag(FLAG_TUTORIAL_PASSIVE_SKILL) == 0 ? 1 : 0;
    mSubItemLocked[5] = getGameFlag(FLAG_TUTORIAL_QUEST_LOG) == 0 ? 1 : 0;
    mSubItemLocked[6] = getGameFlag(FLAG_TUTORIAL_KIZUNAGRAM) == 0 ? 1 : 0;
    mSubItemLocked[7] = getGameFlag(FLAG_TUTORIAL_KIZUNA_TALK) == 0 ? 1 : 0;
    mSubItemLocked[8] = 0;
    mSubItemLocked[9] = 0;
    mSubItemLocked[10] = 0;

    mSubItemLocked[11] = isSaveLocked();

    mSubItemLocked[12] = (gmPauseFlags >> 30) & 1;
    mSubItemLocked[13] = 0;

    // Locked icons get another colour.
    for (u8 i = 0; i < 7; i++) {
        char buf[0x20];
        sprintf(buf, "pic_icon%02d", i + 1);
        if (mItemLocked[i] != 0) {
            GXColorS10 color;
            color.a = 0xff;
            color.b = 0x1e;
            color.g = 0x32;
            color.r = 0x3c;
            PaneMatSetS16QuadByName(mpLayout, buf, &color, 1);
        } else {
            GXColorS10 color;
            color.a = 0xff;
            color.b = 0xff;
            color.g = 0xff;
            color.r = 0xff;
            PaneMatSetS16QuadByName(mpLayout, buf, &color, 1);
        }
    }

    const char* names[14] = {
        "pic_icon02_01", "pic_icon02_02", "pic_icon02_03", "pic_icon03_01",
        "pic_icon03_02", "pic_icon05_01", "pic_icon05_02", "pic_icon05_03",
        "pic_icon05_04", "pic_icon06_01", "pic_icon06_02", "pic_icon07_01",
        "pic_icon07_02", "pic_icon07_03",
    };
    for (u8 i = 0; i < 14; i++) {
        if (mSubItemLocked[i] != 0) {
            GXColorS10 color;
            color.a = 0xff;
            color.b = 0x1e;
            color.g = 0x32;
            color.r = 0x3c;
            PaneMatSetS16QuadByName(mpLayout, names[i], &color, 1);
        } else {
            GXColorS10 color;
            color.a = 0xff;
            color.b = 0xff;
            color.g = 0xff;
            color.r = 0xff;
            PaneMatSetS16QuadByName(mpLayout, names[i], &color, 1);
        }
    }
}

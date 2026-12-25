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

#include "kyoshin/code_801F3BE0.hpp"

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceVI.hpp"          // waitForDrawDone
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
    if (pane != NULL) {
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
      mCursor(3),
      mSubCursor(0),
      mState(MAIN_MENU_STATE_OPEN) {
    mMoveFunc = static_cast<MoveFunc>(&CMainMenu::moveWaitLoad);
}

CMainMenu::~CMainMenu() {}

CMainMenu* CMainMenu::getInstance() {
    return CMainMenu::sInstance;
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
    if (mpLayout != 0) {
        delete mpLayout;
        mpLayout = 0;
    }
    releaseArcResourceAccessor(mArcResAcc);
    mArcResAcc = 0;
    mMemRegion.deleteRegion();
    sInstance = nullptr;
}

static const s16 sCursorPosX[] = {-192, -128, -64, 0, 64, 128, 192};

// Show the name and help text of a menu entry (0: none).
void CMainMenu::updateText(int id) {
    if (id > 0) {
        char* name = BdatTouchStringCell("MNU_main", "name", id);
        char* help = BdatTouchStringCell("MNU_main", "help", id);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_suject", name, 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_helpmess", help, 0);
    } else {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_suject", "", 0);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_helpmess", "", 0);
    }
}

// Show the text of the selected main entry.
void CMainMenu::updateMainText() {
    updateText(mCursor + 1);
}

// Move the main cursor to the selected entry and show its text.
void CMainMenu::updateMainCursor() {
    nw4r::lyt::Pane* pane = mMainCur.mpLayout->GetRootPane()->FindPaneByName("txt_cursor", true);
    nw4r::math::VEC3 vec; // left unset when the pane is missing, as in retail
    if (pane != NULL) {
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
    if (gmGameFlags & 0xAFE40000) {
        mRemoveRequest = 1;
        return;
    }
    if (CSysWinScenarioLog::getInstance() != 0) return;
    if (CSysWinBuff::getInstance() != 0) return;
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

    this->refreshFlags();

    switch ((u32)mState) {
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
        this->handleInput();
        break;
    case MAIN_MENU_STATE_OUT:
        if (advanceAnimTransform(mAnimOut, 1.0f) == 0) {
            break;
        }
        mRemoveRequest = 1;
        mState = MAIN_MENU_STATE_OPEN;
        break;
    case MAIN_MENU_STATE_OPEN_SCREEN:
        if (this->isInputBlocked() == 0 && CMenuTutorial::isCreated() == 0) {
            switch (mCursor) {
            case 0:
                CUICfManager::queueMapSelectMenu();
                break;
            case 3:
                CUICfManager::queuePTStateMenu();
                break;
            }
        }
        mState = MAIN_MENU_STATE_SELECT;
        break;
    case MAIN_MENU_STATE_SUB_IN:
        this->stepSubIn();
        break;
    case MAIN_MENU_STATE_SUB_SELECT:
        this->handleSubInput();
        break;
    case MAIN_MENU_STATE_SUB_OUT:
        if (advanceAnimTransform(mAnimSubOut, 1.0f) == 0) {
            break;
        }
        updateMainText();
        mState = MAIN_MENU_STATE_SELECT;
        break;
    case MAIN_MENU_STATE_OPEN_SUB_SCREEN:
        this->openSubScreen();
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

        u8* fileData = static_cast<u8*>(mArcFile->getData());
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

            LayoutSetTextBoxFmtValue(mpLayout, "txt_suject", "", 0);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_helpmess", "", 0);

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

            this->refreshFlags();

            mScene->addRenderCB(this, 0xa, 0);

            mArcFile = NULL;
            mMemRegion.validateHeap();
            return true;
    }
    return false;
}

void CMainMenu::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (!isMenuEnabled())
        return;
    if (gmGameFlags & 0xAFE40000)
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
    if (CMainMenu::isAnyMenuOpen() != 0) {
        return 1;
    }
    return CMainMenu::sInstance != nullptr ? 1 : 0;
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
    if (CMainMenu::isAnyMenuOpen() != 0) {
        return 1;
    }
    CMainMenu* menu = CMainMenu::sInstance;
    if (menu == NULL) {
        return 0;
    }
    if (menu->mState == CMainMenu::MAIN_MENU_STATE_OPEN_SCREEN) {
        return 1;
    }
    return (menu->mState == CMainMenu::MAIN_MENU_STATE_OPEN_SUB_SCREEN) ? 1 : 0;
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

static void showSubBasePanes(CMainMenu* menu, bool b2, bool b3, bool b5, bool b6, bool b7);

void CMainMenu::handleInput() {
    CMainMenu* menu = this;
    if (menu->isInputBlocked() != 0) {
        // Closes the menu.
        menu->mpLayout->SetAnimationEnable(menu->mAnimSubIn, false);
        menu->mpLayout->SetAnimationEnable(menu->mAnimSubOut, false);
        menu->mpLayout->SetAnimationEnable(menu->mAnimIn, false);
        menu->mpLayout->SetAnimationEnable(menu->mAnimOut, true);
        LayoutSetTextBoxFmtValue(menu->mpLayout, "txt_suject", "", 0);
        LayoutSetTextBoxFmtValue(menu->mpLayout, "txt_helpmess", "", 0);
        menu->mMainCur.SetVisible(0);
        playUISound(9);
        menu->mState = MAIN_MENU_STATE_OUT;
        return;
    }
    if (CMenuTutorial::isCreated() != 0) {
        return;
    }
    CPad* pad = cf::CfGameManager::getCurrentPad();
    // Held-button early-outs per input style.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        if (pad->mHeldButtonFlags & 0x08000000) {
            return;
        }
    } else {
        if (pad->mHeldButtonFlags & 0x800) {
            return;
        }
    }

    // Join colors: r8=aPressed, r6=down, r7=up, r4=bPressed, r0=confirm.
    // Join-scope t,p with decl order bPressed,t,p,down,up,aPressed,confirm.
    u32 bPressed, t, p, down, up, aPressed, confirm;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        p = pad->mPressedButtonFlags;
        t = pad->mTurboPressButtonFlags;
        u32 cHi = p & 0x400000;
        aPressed = (p >> 21) & 1;
        u32 cLo = p & 0x400;
        down = t & 1;
        confirm = (cHi | cLo) != 0;
        up = (t >> 1) & 1;
        bPressed = (p >> 26) & 1;
    } else {
        u32 t2 = pad->mTurboPressButtonFlags;
        u32 p2 = pad->mPressedButtonFlags;
        u32 c = p2 & 0x420;
        aPressed = (p2 >> 4) & 1;
        down = t2 & 1;
        confirm = c != 0;
        up = (t2 >> 1) & 1;
        bPressed = (p2 >> 12) & 1;
    }

    if (down != 0) {
        // Down: wrap the main cursor backward and reposition it.
        s32 idx = menu->mCursor - 1;
        menu->mCursor = idx;
        if (idx < 0) {
            menu->mCursor = 6;
        }
        updateMainCursor();
        playUISound(0x6a);
        return;
    }
    if (up != 0) {
        // Up: wrap the main cursor forward and reposition it.
        if (++menu->mCursor > 6) {
            menu->mCursor = 0;
        }
        updateMainCursor();
        playUISound(0x6a);
        return;
    }
    // Retail: beq aPressed==0 → cancel/B tail; fallthrough = select path.
    if (aPressed != 0) {
        // Confirm: reject unavailable entries, otherwise open the selected menu.
        s32 sel = menu->mCursor;
        if (menu->mItemLocked[sel] != 0) {
            playUISound(5);
            return;
        }
        // Sub-menu open: reveal the four entries of the selected page (14 panes
        // total), swap to the sub-cursor open animation and park the state at 5.
        // Retail duplicates the anim tail inside every case, so each arm carries
        // its own copy here too.
        switch (sel) {
        case 0:
        case 3:
            // Header entries: activate the main cursor and enter screen-open state.
            menu->mMainCur.SetActive();
            menu->mState = MAIN_MENU_STATE_OPEN_SCREEN;
            playUISound(0x6b);
            return;
        case 1: {
            showSubBasePanes(menu, true, false, false, false, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimIn, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubIn, true);
            menu->mAnimSubIn->SetFrame(0.0f);
            menu->mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        case 2: {
            showSubBasePanes(menu, false, true, false, false, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimIn, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubIn, true);
            menu->mAnimSubIn->SetFrame(0.0f);
            menu->mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        case 4: {
            showSubBasePanes(menu, false, false, true, false, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimIn, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubIn, true);
            menu->mAnimSubIn->SetFrame(0.0f);
            menu->mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        case 5: {
            showSubBasePanes(menu, false, false, false, true, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimIn, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubIn, true);
            menu->mAnimSubIn->SetFrame(0.0f);
            menu->mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        case 6: {
            showSubBasePanes(menu, false, false, false, false, true);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimIn, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubIn, true);
            menu->mAnimSubIn->SetFrame(0.0f);
            menu->mState = MAIN_MENU_STATE_SUB_IN;
            playUISound(0x6c);
            return;
        }
        default:
            break;
        }
    } else {
        if (confirm != 0) {
            // Cancel: same tail as the input-lock branch above.
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubIn, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimSubOut, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimIn, false);
            menu->mpLayout->SetAnimationEnable(menu->mAnimOut, true);
            LayoutSetTextBoxFmtValue(menu->mpLayout, "txt_suject", "", 0);
            LayoutSetTextBoxFmtValue(menu->mpLayout, "txt_helpmess", "", 0);
            menu->mMainCur.SetVisible(0);
            playUISound(9);
            menu->mState = MAIN_MENU_STATE_OUT;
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
    if (getGimmickGlobal() != 0 && (getGimmickGlobal()->mFlags & 0x8)) return 1;
    if (gmPauseFlags & 0x40000000) return 1;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != 0 && cf::CfGameManager::getPlayer(0)->mAnimTarget != 0) {
        u32 flags = cf::CfGameManager::getPlayer(0)->mAnimTarget->mMoveFlags;
        if ((flags & 0x1000000) || (flags & 0x8000) == 0 || (flags & 0x100)) return 1;
    }
    return getGameFlag(FLAG_SCENARIO) >= 0x18E;
}

void CMainMenu::stepSubIn() {
    CMainMenu* menu = this;
    // Per-frame menu advance: update the sub-cursor pane names/positions from
    // the current (state, sub-state) pair, then park the state at 6 (idle).
    if (advanceAnimTransform(menu->mAnimSubIn, 1.0f) == 0) {
        return;
    }
    menu->mSubCursor = 0;
    int idx = 0;
    switch (menu->mCursor) {
    case 1: idx = 0x8; break;
    case 2: idx = 0xb; break;
    case 4: idx = 0xd; break;
    case 5: idx = 0x11; break;
    case 6: idx = 0x13; break;
    }
    if (idx == 0x13) {
        if (isSaveLocked() != 0) idx = 0x16;
    }
    updateSubCursorPos();
    updateText(idx);
    menu->mMainCur.SetVisible(0);
    menu->mSubCur.SetVisible(1);
    menu->mState = MAIN_MENU_STATE_SUB_SELECT;
}

static inline void showSubBasePanes(CMainMenu* menu, bool b2, bool b3, bool b5, bool b6, bool b7) {
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base02_01", true)->SetVisible(b2);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base02_02", true)->SetVisible(b2);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base02_03", true)->SetVisible(b2);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base03_01", true)->SetVisible(b3);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base03_02", true)->SetVisible(b3);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base05_01", true)->SetVisible(b5);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base05_02", true)->SetVisible(b5);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base05_03", true)->SetVisible(b5);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base05_04", true)->SetVisible(b5);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base06_01", true)->SetVisible(b6);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base06_02", true)->SetVisible(b6);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base07_01", true)->SetVisible(b7);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base07_02", true)->SetVisible(b7);
    menu->mpLayout->GetRootPane()->FindPaneByName("pic_base07_03", true)->SetVisible(b7);
}

void CMainMenu::handleSubInput() {
    CMainMenu* menu = this;
    // Cursor-select sub-menu input: gate on the global input lock, then
    // handle sub-cursor movement / confirmation / cancel.

    if (menu->isInputBlocked() != 0) {
        // Input locked: stop the intro animations and move to the exit state.
        menu->mpLayout->SetAnimationEnable(menu->mAnimIn, false);
        menu->mpLayout->SetAnimationEnable(menu->mAnimOut, false);
        menu->mpLayout->SetAnimationEnable(menu->mAnimSubIn, false);
        menu->mpLayout->SetAnimationEnable(menu->mAnimSubOut, true);
        menu->mAnimSubOut->SetFrame(0.0f);
        menu->mMainCur.SetVisible(1);
        menu->mSubCur.SetVisible(0);
        playUISound(6);
        menu->mState = MAIN_MENU_STATE_SUB_OUT;
        return;
    }
    if (CMenuTutorial::isCreated() != 0) {
        return;
    }

    CPad* pad = cf::CfGameManager::getCurrentPad();
    // First mode query: held-button early-outs per input style.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        if (pad->mHeldButtonFlags & 0x08000000) {
            return;
        }
    } else {
        if (pad->mHeldButtonFlags & 0x800) {
            return;
        }
    }
    u32 bPressed, t, p, down, up, aPressed, confirm;
    // Second mode query picks the button extraction.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        p = pad->mPressedButtonFlags;
        t = pad->mTurboPressButtonFlags;
        u32 cHi = p & 0x400000;
        aPressed = (p >> 21) & 1;
        u32 cLo = p & 0x400;
        down = t & 1;
        confirm = (cHi | cLo) != 0;
        up = (t >> 1) & 1;
        bPressed = (p >> 26) & 1;
    } else {
        u32 t2 = pad->mTurboPressButtonFlags;
        u32 p2 = pad->mPressedButtonFlags;
        u32 c = p2 & 0x420;
        aPressed = (p2 >> 4) & 1;
        down = t2 & 1;
        confirm = c != 0;
        up = (t2 >> 1) & 1;
        bPressed = (p2 >> 12) & 1;
    }

    if (down != 0) {
        // Down: wrap the sub-cursor backward, then move the cursor pane.
        switch (menu->mCursor) {
        case 1:
            if (--menu->mSubCursor < 0) menu->mSubCursor = 2;
            break;
        case 2:
            if (--menu->mSubCursor < 0) menu->mSubCursor = 1;
            break;
        case 4:
            if (--menu->mSubCursor < 0) menu->mSubCursor = 3;
            break;
        case 5:
            if (--menu->mSubCursor < 0) menu->mSubCursor = 1;
            break;
        case 6:
            if (--menu->mSubCursor < 0) menu->mSubCursor = 2;
            break;
        }
        updateSubCursorPos();
        playUISound(0x6a);
    } else if (up != 0) {
        // Up: wrap the sub-cursor forward, then move the cursor pane.
        switch (menu->mCursor) {
        case 1:
            if (++menu->mSubCursor > 2) menu->mSubCursor = 0;
            break;
        case 2:
            if (++menu->mSubCursor > 1) menu->mSubCursor = 0;
            break;
        case 4:
            if (++menu->mSubCursor > 3) menu->mSubCursor = 0;
            break;
        case 5:
            if (++menu->mSubCursor > 1) menu->mSubCursor = 0;
            break;
        case 6:
            if (++menu->mSubCursor > 2) menu->mSubCursor = 0;
            break;
        }
        updateSubCursorPos();
        playUISound(0x6a);
    } else if (aPressed != 0) {
        // Confirm: reject blocked items with a buzz, otherwise open the
        // selected sub-screen (party state for the special "free roam" item).
        u8 idx = 0;
        switch (menu->mCursor) {
        case 1: idx = menu->mSubCursor; break;
        case 2: idx = menu->mSubCursor + 3; break;
        case 4: idx = menu->mSubCursor + 5; break;
        case 5: idx = menu->mSubCursor + 9; break;
        case 6: idx = menu->mSubCursor + 0xb; break;
        }
        if (menu->mSubItemLocked[idx] != 0) {
            playUISound(5);
            return;
        }
        if (menu->mCursor == 6 && menu->mSubCursor == 0) {
            // Free-roam entry: open the party screen via the spot object.
            // Retail biases the returned pointer back to the player base
            // before the null check and dispatches slot 0x9C with the address
            // of the sub-object's 0x3B4 region.
            cf::CfGameManager::setPresentationFlag(true);
            cf::CfObjectActor* player =
                static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
            if (player != 0 && player->mAnimTarget != 0) {
                player->setPos(&player->mAnimTarget->mPrevPos);
            }
        }
        playUISound(0x6b);
        menu->mState = MAIN_MENU_STATE_OPEN_SUB_SCREEN;
        menu->mSubCur.SetActive();
    } else if (confirm != 0) {
        // Cancel: stop the animations and move to the exit state.
        menu->mpLayout->SetAnimationEnable(menu->mAnimIn, false);
        menu->mpLayout->SetAnimationEnable(menu->mAnimOut, false);
        menu->mpLayout->SetAnimationEnable(menu->mAnimSubIn, false);
        menu->mpLayout->SetAnimationEnable(menu->mAnimSubOut, true);
        menu->mAnimSubOut->SetFrame(0.0f);
        menu->mMainCur.SetVisible(1);
        menu->mSubCur.SetVisible(0);
        playUISound(6);
        menu->mState = MAIN_MENU_STATE_SUB_OUT;
    } else if (bPressed != 0) {
        CUIWindowManager::createSysWinScenarioLog();
    }

    // Show the help text of the item under the cursor.
    int idx = 0;
    switch (menu->mCursor) {
    case 1: idx = menu->mSubCursor + 0x8; break;
    case 2: idx = menu->mSubCursor + 0xb; break;
    case 4: idx = menu->mSubCursor + 0xd; break;
    case 5: idx = menu->mSubCursor + 0x11; break;
    case 6:
        idx = menu->mSubCursor + 0x13;
        if (idx == 0x13) {
            if (isSaveLocked() != 0) idx = 0x16;
            if (gmPauseFlags & 0x40000000) idx = 0x17;
        } else if (idx == 0x14 && (gmPauseFlags & 0x40000000)) {
            idx = 0x18;
        }
        break;
    }
    updateText(idx);
}

void CMainMenu::openSubScreen() {
    CMainMenu* menu = this;
    // Per-frame menu-state dispatch: while no other screen is open, run the
    // handler for the current (state, sub-state) pair, then park the state
    // at 6 (idle) for the next frame.
    if (menu->isInputBlocked() == 0 && CMenuTutorial::isCreated() == 0) {
        switch (menu->mCursor) {
        case 1:
            switch (menu->mSubCursor) {
            case 0: CUICfManager::queueItemMenu(); break;
            case 1: CUICfManager::queueMakeCrystalMenu(); break;
            case 2: CUICfManager::queueCollepediaMenu(); break;
            }
            break;
        case 2:
            switch (menu->mSubCursor) {
            case 0: CUICfManager::queueArtsSetMenu(); break;
            case 1: CUICfManager::queuePassiveSkillMenu(); break;
            }
            break;
        case 4:
            switch (menu->mSubCursor) {
            case 0: CUICfManager::queueQuestLogMenu(0); break;
            case 1: CUICfManager::queueKizunagramMenu(1); break;
            case 2: CUICfManager::queueKizunaTalkListMenu(); break;
            case 3: CUICfManager::queuePlayAwardMenu(); break;
            }
            break;
        case 5:
            switch (menu->mSubCursor) {
            case 0: CUICfManager::queueSkipTimerMenu(); break;
            case 1: CUICfManager::queueTutorialListMenu(0); break;
            }
            break;
        case 6:
            switch (menu->mSubCursor) {
            case 0: CUICfManager::queueSaveMenu(0, 1); break;
            case 1: CUICfManager::openSaveMenu(); break;
            case 2: CUICfManager::queueOptionMenu(1); break;
            }
            break;
        }
    }
    menu->mState = MAIN_MENU_STATE_SUB_SELECT;
}

int CMainMenu::isInputBlocked() {
    CMainMenu* menu = this;
    (void)menu;
    // Gameplay-input gate: returns 1 while input should be blocked (dead
    // player, active battle list, closing menus, or presentation flags).
    cf::CfObjectActor* player =
        static_cast<cf::CfObjectActor*>(cf::CfGameManager::getPlayer(0));
    if (player != 0) {
        float hp = player->getHp();
        if (0.0f == hp) return 1;
        cf::CActParamAnimGame* anim = player->mAnimTarget;
        if (anim != 0) {
            int cond = (anim->mMoveFlags >> 15) & 1;
            if ((int)cf::CfGameManager::isSceneLoading() != 0) cond = 1;
            if ((cond == 0 && (anim->mMoveFlags & 2) == 0) ||
                (anim->mClimbFlags & 1) != 0 ||
                (anim->mMoveFlags & 0x100) != 0) {
                return 1;
            }
        }
    }
    // Active battle objects (non-empty manager list).
    if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) return 1;
    if (hasQuestWindow()) return 1;
    if (CSystemWindow::getInstance()) return 1;
    if (getGimmickGlobal()->mFlags & 0x80000) return 1;
    // Presentation-flag / close gates.
    if (gmTestGameFlags(0x4) || gmTestGameFlags(0x400000) ||
        cf::CfGameManager::isEventActive() != 0) {
        return 1;
    }
    return CUICfManager::hasQuestRequest();
}

void CMainMenu::refreshFlags() {
    CMainMenu* menu = this;
    // Menu availability refresh: recompute cursor flags, sub-menu flags and
    // pane positions/colors from the current game state.
    menu->mItemLocked[0] = 0;
    menu->mItemLocked[1] = 0;
    menu->mItemLocked[2] = 0;
    menu->mItemLocked[3] = 0;
    menu->mItemLocked[4] = 0;
    menu->mItemLocked[5] = 0;
    menu->mItemLocked[6] = 0;
    menu->mSubItemLocked[0] = 0;

    // hasSave: a save-slot count other than 0xFE always enables the save
    // entry; the 0xFE case consults the shared save flag byte. The boolean is
    // materialized arithmetically (subfic/subi/or/srwi) and both branches
    // feed one store at the merge.
    u32 saveOk = getGameFlag(FLAG_QUEST + 80) != 0xFE;
    u32 d0;
    if (saveOk != 0) {
        d0 = 1;
    } else {
        updatePartyList(1);
        d0 = getPartyCount() < 2;
    }
    menu->mSubItemLocked[1] = d0;

    menu->mSubItemLocked[2] = getGameFlag(FLAG_TUTORIAL_COLLEPEDIA) == 0 ? 1 : 0;
    menu->mSubItemLocked[3] = getGameFlag(FLAG_TUTORIAL_ARTS_SET) == 0 ? 1 : 0;
    menu->mSubItemLocked[4] = getGameFlag(FLAG_TUTORIAL_PASSIVE_SKILL) == 0 ? 1 : 0;
    menu->mSubItemLocked[5] = getGameFlag(FLAG_TUTORIAL_QUEST_LOG) == 0 ? 1 : 0;
    menu->mSubItemLocked[6] = getGameFlag(FLAG_TUTORIAL_KIZUNAGRAM) == 0 ? 1 : 0;
    menu->mSubItemLocked[7] = getGameFlag(FLAG_TUTORIAL_KIZUNA_TALK) == 0 ? 1 : 0;
    menu->mSubItemLocked[8] = 0;
    menu->mSubItemLocked[9] = 0;
    menu->mSubItemLocked[10] = 0;

    menu->mSubItemLocked[11] = isSaveLocked();

    menu->mSubItemLocked[12] = (gmPauseFlags >> 30) & 1;
    menu->mSubItemLocked[13] = 0;

    // Main cursor items 0..6: pane name is sprintf'ed, position is bright
    // when available ({0x3c,0x32,0x1e}) else dim ({0xff,0xff,0xff}).
    char buf[0x20];
    for (u32 i = 0; i < 7; i++) {
        sprintf(buf, "pic_icon%02d", (u8)i + 1);
        if (menu->mItemLocked[(u8)i] != 0) {
            GXColorS10 color;
            color.a = 0xff;
            color.b = 0x1e;
            color.g = 0x32;
            color.r = 0x3c;
            PaneMatSetS16QuadByName(menu->mpLayout, buf, &color, 1);
        } else {
            GXColorS10 color;
            color.a = 0xff;
            color.b = 0xff;
            color.g = 0xff;
            color.r = 0xff;
            PaneMatSetS16QuadByName(menu->mpLayout, buf, &color, 1);
        }
    }

    // Sub-menu items 0..13: fixed pane names copied into a stack table.
    const char* names[14] = {
        "pic_icon02_01", "pic_icon02_02", "pic_icon02_03", "pic_icon03_01",
        "pic_icon03_02", "pic_icon05_01", "pic_icon05_02", "pic_icon05_03",
        "pic_icon05_04", "pic_icon06_01", "pic_icon06_02", "pic_icon07_01",
        "pic_icon07_02", "pic_icon07_03",
    };
    for (u32 i = 0; i < 14; i++) {
        if (menu->mSubItemLocked[(u8)i] != 0) {
            GXColorS10 color;
            color.a = 0xff;
            color.b = 0x1e;
            color.g = 0x32;
            color.r = 0x3c;
            PaneMatSetS16QuadByName(menu->mpLayout, names[(u8)i], &color, 1);
        } else {
            GXColorS10 color;
            color.a = 0xff;
            color.b = 0xff;
            color.g = 0xff;
            color.r = 0xff;
            PaneMatSetS16QuadByName(menu->mpLayout, names[(u8)i], &color, 1);
        }
    }
}

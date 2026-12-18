// Auto-scaffolded catalog TU for kyoshin/menu/CMenuTutorialList
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/menu/CMenuTutorialList.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr
#include "kyoshin/CTutorial.hpp"       // playUISound (retail playUISound__FUl)
#include "kyoshin/code_80135FDC.hpp"   // BdatTouchStringCell string-format helper
#include "kyoshin/CTaskGame.hpp"       // CTaskGame::getInstance / isFlag01Set
#include "kyoshin/cf/CfGameManager.hpp" // cf::CfGameManager::getCurrentPad
#include "monolib/core/CPadManager.hpp" // CPad::mPressedButtonFlags
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include <types.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CBgTexApi.hpp"

// Shared .sdata2 constants (retail names; global-scope plain extern
// keeps the symbols unmangled).
extern const float lbl_eu_80668DCC;     // idle timer increment (.sdata2)
extern const float lbl_eu_80668DD0;     // idle timer cap (.sdata2)
// Game-state flags word (bit 21 = menu blocked; shared with CMenuTutorial).
extern u32 gmPauseFlags;

CMenuTutorialList* CMenuTutorialList::sInstance;


// Retail-unmangled callee names (US retail strips the mangling for these
// widget helpers) -- C linkage so calls bind the literal retail symbol.
// Return types are int (not u8) so callers compare with cmpwi directly.




// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
// CfGameManager controller-type query: retail loads r3=-1 into the symbol (the
// no-arg member wrapper drops it), so call through the C name directly.
// UI sound playback (retail unmangled C symbol; id + param).

// Save/skip system busy queries (retail unmangled).
// Declared by kyoshin/CMainMenu.hpp.
extern "C" void ArtsInfo_SetReadyFlag();

/* Constructor: IUICf base (flags 0x54/0x55) is built by its own ctor; the
 * widget sub-objects are constructed in declaration order, then the
 * timer/flag/choice fields are set. Kept out of line so the factory calls it. */
CMenuTutorialList::CMenuTutorialList(CScn* scene, u16 choice)
    : mScene(scene), mBgTex(0), mTitleAHelp((char*)0, 0), mTutorialList(0), mTutorial(0, 0),
      mTimer(0.0f), mFlag(CMenuTutorialList::TUTORIAL_LIST_PHASE_OPEN_LIST), mChoice(choice) {}

/* Destructor: members (CTutorial, the TutorialList storage, CTitleAHelp,
 * CBgTex) and the IUICf base are torn down by the compiler. */
CMenuTutorialList::~CMenuTutorialList() {}

void CMenuTutorialList::Init() {
    cf::CfGameManager::setPresentationFlag(1);
    code80135FDC_postIncByte_64080();

    // Re-initialise the embedded widgets: assignment from a temporary (the
    // implicit operator= copies member by member, then the temporary is
    // destroyed).
    mBgTex = CBgTex(0);
    mBgTex.BgTex_Acquire_3C14();

    mTitleAHelp = CTitleAHelp(
        BdatTouchStringCell("MNU_main", "name", 0x23), 0x73);
    mTitleAHelp.CTitleAHelp_load();

    mTutorialList = CTutorialList(mChoice);
    mTutorialList.TutorialList_LoadLayoutFiles();

    // Register this screen's IScnRender subobject as a render callback on the
    // owning scene.
    mScene->addRenderCB(this, 0xd, 0);
}

void CMenuTutorialList::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    mBgTex.BgTex_Release_3D9C();
    mTitleAHelp.teardown();
    mTutorialList.TutorialList_ReleaseResources();
    mTutorial.Tutorial_TeardownTutorial();

    sInstance = nullptr;

    DecMenuCounter64080();
    if (code80135FDC_getByte_64080() == 0) {
        cf::CfGameManager::setPresentationFlag(0);
    }
}

void CMenuTutorialList::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    // Close request: the menu's close button (classic: bit 23, wii: bit 10)
    // plays the close sound and flags the closing state at 0x54.
    CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 close;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        close = (pad->mPressedButtonFlags >> 23) & 1;
    } else {
        close = (pad->mPressedButtonFlags >> 10) & 1;
    }
    if (close != 0) {
        if (CMainMenu_GetInstancePtr() != 0) {
            ArtsInfo_SetReadyFlag();
        }
        playUISound(6);
        mFlag = TUTORIAL_LIST_PHASE_OPEN_SEQ;
        mField54 = 1;
    }

    // Phase state machine (jumptable dispatch on the phase byte).
    switch (mFlag) {
    case TUTORIAL_LIST_PHASE_OPEN_LIST:
        PhaseOpenList();
        break;
    case TUTORIAL_LIST_PHASE_ADVANCE:
        PhaseAdvance();
        break;
    case TUTORIAL_LIST_PHASE_CONFIRM:
        PhaseConfirm();
        break;
    case TUTORIAL_LIST_PHASE_CLOSE:
        PhaseClose();
        break;
    case TUTORIAL_LIST_PHASE_OPEN_SEQ:
        PhaseOpenSeq();
        break;
    case TUTORIAL_LIST_PHASE_TURN_PAGE:
        PhaseTurnPage();
        break;
    case TUTORIAL_LIST_PHASE_HANDLE_INPUT:
        PhaseHandleInput();
        break;
    case TUTORIAL_LIST_PHASE_INTRO_DONE:
        PhaseIntroDone();
        break;
    }

    mBgTex.BgTex_Tick_3D54();
    mTitleAHelp.updateHelp();
    mTutorialList.TutorialList_UpdatePerFrame();
    mTutorial.Tutorial_Move();
}

void CMenuTutorialList::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    if (IsMenuState621F0() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.BgTex_Draw_3D7C(&drawInfo);
    mTutorialList.TutorialList_DrawVisible(&drawInfo);
    mTutorial.Tutorial_DrawLayoutGated(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
}

/* Factory: lazily allocate + construct the single tutorial-list menu instance
 * and register it as a child of `parent`. Returns the stored instance (or 0 if
 * it already exists). */
CMenuTutorialList* CMenuTutorialList::create(CProcess* parent, CScn* scene, u16 choice) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuTutorialList* menu = new (CWorkThreadSystem::getWorkMem()) CMenuTutorialList(scene, choice);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

extern "C" unsigned long CMenuTutorialList_IsActive(void) { return CMenuTutorialList::sInstance != nullptr; }

// Phase 0 -> 1 (open): once the background, title bar and list data are all
// ready, run the list open sequence (title bar + list) and play the open
// sound, then advance the phase byte.
void CMenuTutorialList::PhaseOpenList() {
    if (mBgTex.BgTex_IsLoaded_3E34() != 0) {
        if (mTitleAHelp.isInitialized() != 0) {
            if (mTutorialList.TutorialList_IsListVisible() != 0) {
                mTitleAHelp.func_801C412C();
                mTutorialList.TutorialList_OpenListInit();
                mFlag = TUTORIAL_LIST_PHASE_ADVANCE;
                playUISound(0x6d);
            }
        }
    }
}

// Phase 1 -> 2 (advance): once the title bar is idle and the list data is
// ready, move to the next phase.
void CMenuTutorialList::PhaseAdvance() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mTutorialList.TutorialList_IsInitialized() != 0) {
            mFlag = TUTORIAL_LIST_PHASE_CONFIRM;
        }
    }
}

// Phase 2 (list browsing): ramp the idle timer, read the pad (classic or Wii
// bit layout), then dispatch the first pressed action: open the highlighted
// tutorial, back out / close, page and cursor movement, or the sort-menu
// toggle (followed by the help-bar refresh).
void CMenuTutorialList::PhaseConfirm() {
    mTimer += lbl_eu_80668DCC;
    if (mTimer > lbl_eu_80668DD0) {
        mTimer = lbl_eu_80668DD0;
    }

    cf::CfPadData* pad = cf::CfGameManager::getCfPadData();
    bool left, right, up, down;
    u32 sortToggle, select, cancel;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        left = (turbo & 0x8004) != 0;
        right = ((turbo & 0x10000) | (turbo & 0x8)) != 0;
        up = (turbo & 0x2001) != 0;
        down = (turbo & 0x4002) != 0;
        select = (pressed >> 21) & 1;
        cancel = (pressed >> 22) & 1;
        sortToggle = (pressed >> 24) & 1;
    } else {
        u32 turbo = pad->mTurboPressButtonFlags;
        u32 pressed = pad->mPad.mPressedButtonFlags;
        left = (turbo & 0x8004) != 0;
        right = ((turbo & 0x10000) | (turbo & 0x8)) != 0;
        up = (turbo & 0x2001) != 0;
        down = (turbo & 0x4002) != 0;
        select = (pressed >> 4) & 1;
        cancel = (pressed >> 5) & 1;
        sortToggle = (pressed >> 11) & 1;
    }

    if (select) {
        if (mTutorialList.TutorialList_IsSortMenuActive() != 0) {
            mTutorialList.TutorialList_RebuildAfterLoad();
        } else {
            mFlag = TUTORIAL_LIST_PHASE_OPEN_SEQ;
            mTutorial = CTutorial(mTutorialList.TutorialList_GetSelectedEntryId(), 0);
            mTutorial.Tutorial_LoadTutorialFiles();
        }
    } else if (cancel) {
        if (mTutorialList.TutorialList_IsSortMenuActive() != 0) {
            mTutorialList.TutorialList_AdvanceSelection(0);
        } else {
            mTitleAHelp.beginClose();
            mTutorialList.TutorialList_BeginClose();
            mFlag = TUTORIAL_LIST_PHASE_CLOSE;
        }
    } else if (left) {
        mTutorialList.TutorialList_PageUpIdle();
    } else if (right) {
        mTutorialList.TutorialList_PageUpWrap();
    } else if (up) {
        mTutorialList.TutorialList_PageDownStep();
    } else if (down) {
        mTutorialList.TutorialList_PageDownBlock();
    } else if (sortToggle) {
        mTutorialList.TutorialList_ConfirmOpenMenu();
    }

    // Refresh the help bar for the current menu state.
    int state = mTutorialList.TutorialList_GetMenuStateCode();
    mTitleAHelp.layoutHelpRow(state);
}

// Close: same idle+ready guard as PhaseAdvance, but marks the closing state
// byte at 0x54 instead of advancing the phase byte.
void CMenuTutorialList::PhaseClose() {
    if (mTitleAHelp.func_801C4124() != 0) {
        if (mTutorialList.TutorialList_IsInitialized() != 0) {
            mField54 = 1;
        }
    }
}

// Phase handler: once the tutorial data is loaded,
// mark phase 5, play the title/help intro, label the current page via the
// list's page counter, then run the tutorial open sequence.
void CMenuTutorialList::PhaseOpenSeq() {
    if (mTutorial.Tutorial_GetField46Mark() != 0) {
        mFlag = TUTORIAL_LIST_PHASE_TURN_PAGE;
        mTitleAHelp.applyPaneTevColorsAlt();
        mTitleAHelp.setNameText(BdatTouchStringCell("MNU_ttrl", "title",
                mTutorialList.TutorialList_GetSelectedEntryId()));
        mTutorial.Tutorial_StartIfIdle();
    }
}

// Phase 5: once the tutorial data is ready, mark phase 6 and repaint the
// title/help labels for the current tutorial phase, then play the page-flip
// sound and advance the list page counter.
void CMenuTutorialList::PhaseTurnPage() {
    if (mTutorial.Tutorial_GetField47Mark() != 0) {
        mFlag = TUTORIAL_LIST_PHASE_HANDLE_INPUT;
        u8 phase = mTutorial.Tutorial_GetPageState();
        switch (phase) {
        default:
            break;
        case 0:
            mTitleAHelp.layoutHelpRow(0x6f);
            break;
        case 1:
            mTitleAHelp.layoutHelpRow(0x70);
            break;
        case 2:
            mTitleAHelp.layoutHelpRow(0x71);
            break;
        case 3:
            mTitleAHelp.layoutHelpRow(0x72);
            break;
        }
        CtrlRemote_SetSharedBit(0x33bf + mTutorialList.TutorialList_GetSelectedEntryId(), 1);
        mTutorialList.TutorialList_RefreshRowTexts();
    }
}

// Phase 6: react to confirm/cancel input on the tutorial widget, then repaint
// the title/help labels according to the widget's current phase.
void CMenuTutorialList::PhaseHandleInput() {
    if (mTutorial.Tutorial_GetField46Mark() != 0) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        u32 first;
        u32 second;
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            first = (pad->mPressedButtonFlags >> 21) & 1;
            second = (pad->mPressedButtonFlags >> 22) & 1;
        } else {
            first = (pad->mPressedButtonFlags >> 4) & 1;
            second = (pad->mPressedButtonFlags >> 5) & 1;
        }
        if (first) {
            mTutorial.Tutorial_NextPage();
            if (mTutorial.Tutorial_GetField52Mark() != 0) {
                mTutorial.Tutorial_AdvanceState3To4();
                mFlag = TUTORIAL_LIST_PHASE_INTRO_DONE;
            }
        } else if (second) {
            mTutorial.Tutorial_PrevPage();
        }

        u8 phase = mTutorial.Tutorial_GetPageState();
        switch (phase) {
        default:
            break;
        case 0:
            mTitleAHelp.layoutHelpRow(0x6f);
            break;
        case 1:
            mTitleAHelp.layoutHelpRow(0x70);
            break;
        case 2:
            mTitleAHelp.layoutHelpRow(0x71);
            break;
        case 3:
            mTitleAHelp.layoutHelpRow(0x72);
            break;
        }
    }
}

// Phase handler: once the tutorial list has finished
// its intro, mark phase 2, repaint the title/help labels, start the tutorial
// and set the help-bar display mode.
void CMenuTutorialList::PhaseIntroDone() {
    if (mTutorial.Tutorial_GetField47Mark() != 0) {
        mFlag = TUTORIAL_LIST_PHASE_CONFIRM;
        mTitleAHelp.applyPaneTevColors();
        mTitleAHelp.setNameText(BdatTouchStringCell("MNU_main", "name", 0x23));
        mTutorial.Tutorial_TeardownTutorial();
        mTitleAHelp.layoutHelpRow(0x73);
    }
}

// Decomp of kyoshin/menu/CMenuTutorial.
// Tutorial menu screen process (IUICf + IScnRender MI).

#include "kyoshin/menu/CMenuTutorial.hpp"
#include "kyoshin/CTaskGame.hpp"

#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmGameFlags)
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
// Forward decl instead of including kyoshin/code_80135FDC.hpp: that header's
// extern "C" BdatGetU8Direct (u8) overload-clashes with CTutorial.hpp's
// (u32) (same clash CMenuPlayAward.cpp works around); this TU only needs
// BdatTouchStringCell.
#include "monolib/core/CPadManager.hpp"

#include <revolution/GX.h>
#include <nw4r/lyt/lyt_layout.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"

// ---- Declarations private to this unit ----

extern u32 gmPauseFlags; // render-gate mode bitfield (bit 21 = busy)

extern "C" void CUICfManager_setTimeout30();

// DrawInfo layout setup (retail MANGLED name
// SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo; declared as plain C++ so MWCC
// re-derives the same mangling).

// Retail-unmangled string pool entries are now literals: "MNU_main"/"name"
// (Init title lookup), "MNU_ttrl"/"title" (Phase0 name lookup).

// Singleton instance (retail lbl_eu_80664A28, .sbss).
CMenuTutorial* CMenuTutorial::sInstance;

// ---- Constructor / destructor ----

// Retail constructor (unmangled global in US, `__ct__CMenuTutorial`). The IUICf
// base (CTTask PTMF slots, mField54/mField55) and the IScnRender sub-vtable are
// set up by the base-class ctors; members follow in declaration order (parent
// ref, CTutorial, CTitleAHelp), then the body stores the state bytes and the
// input-flag snapshot.
CMenuTutorial::CMenuTutorial(CProcess* parent, u32 arg2)
    : mParentRef(parent), mTutorial(0, 0), mTitleAHelp(nullptr, 0) {
    mIsInitialised = MENU_TUTORIAL_STATE_PHASE0;
    mType = arg2;
    mSomething = 0;
    mSavedInputFlags = 0;
    // Bit 1 of the Init flag word decides whether the open event is fired;
    // extracted once and stored, then tested.
    u32 openBit = (gmGameFlags >> 30) & 1;
    mSomething = openBit;
    if (openBit == 0) {
        cf::CfGameManager::setPresentationFlag(1);
    }

    code80135FDC_postIncByte_64080();
    mSavedInputFlags = cf::CfGameManager::getEnabledInputFlags();

    // Re-enable the input-flag set the player had before the tutorial:
    // classic controller (0x00600000) or core pad (0x30).
    u32 padFlags =
        cf::CfGameManager::isClassicController(-1) ? 0x00600000 : 0x30;
    cf::CfGameManager::enablePadFlags((u32)-1, false);
    cf::CfGameManager::enablePadFlags(padFlags, true);
}

// Retail destructor (`__dt__13CMenuTutorialFv`). Members (CTitleAHelp,
// CTutorial) and the IUICf / IScnRender bases are destroyed by the compiler.
CMenuTutorial::~CMenuTutorial() {}

// ---- Member functions ----

void CMenuTutorial::Init() {
    char* name = BdatTouchStringCell("MNU_main", "name", 0x23);

    // Re-initialise the embedded widgets: assignment from a temporary (the
    // implicit operator= copies member by member, then the temporary is
    // destroyed).
    mTitleAHelp = CTitleAHelp(name, 0x6f);

    mTitleAHelp.CTitleAHelp_load();

    mTutorial = CTutorial(mType, 1);

    mTutorial.Tutorial_LoadTutorialFiles();

    // Register this screen's IScnRender subobject as a render callback on the
    // owning scene.
    reinterpret_cast<CScn*>(mParentRef)->addRenderCB(this, 0x11, 0);
}

void CMenuTutorial::Term() {
    CDeviceVI::waitForDrawDone();

    reinterpret_cast<CScn*>(mParentRef)->removeRenderCB(this);

    mTitleAHelp.teardown();
    mTutorial.Tutorial_TeardownTutorial();

    sInstance = nullptr;
    cf::CfGameManager::enablePadFlags((u32)-1, false);
    cf::CfGameManager::enablePadFlags(mSavedInputFlags, true);

    DecMenuCounter64080();
    if (mSomething == 0) {
        if (code80135FDC_getByte_64080() == 0) {
            cf::CfGameManager::setPresentationFlag(0);
        }
        CUICfManager_setTimeout30();
    }
}

void CMenuTutorial::Move() {
    CTaskGame::getInstance();
    // Gate: skip the whole move when the task is busy or the global mode bit
    // (0x200000) is set.
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    switch (mIsInitialised) {
    case MENU_TUTORIAL_STATE_PHASE0:
        handlePhase0();
        break;
    case MENU_TUTORIAL_STATE_PHASE1:
        handlePhase1();
        break;
    case MENU_TUTORIAL_STATE_PHASE2:
        handlePhase2();
        break;
    case MENU_TUTORIAL_STATE_PHASE3:
        handlePhase3();
        break;
    }
    mTitleAHelp.updateHelp();
    mTutorial.Tutorial_Move();
    return;
}

// NOTE: Draw() is intentionally NOT defined here. It is inherited from
// CTTask<IUICf>, and the class vtable is emitted without a local override.

void CMenuTutorial::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    // Gate: skip the render when the task is busy or the global mode bit
    // (0x200000) is set.
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mTutorial.Tutorial_DrawLayoutGated(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    return;
}

// ---- Factory / singleton accessors ----

/*
 * Factory: lazily allocate + construct the single tutorial menu instance and
 * register it as a child of `owner`. Returns the stored instance (or nullptr if
 * it already exists).
 */
CMenuTutorial* CMenuTutorial::create(CProcess* owner, CProcess* parent, u32 arg2) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuTutorial* menu = new (CWorkThreadSystem::getWorkMem()) CMenuTutorial(parent, arg2);
    sInstance = menu;
    menu->Regist(owner, false);
    return sInstance;
}

unsigned long MenuTutorialIsCreated(void) { return CMenuTutorial::sInstance != nullptr; }

// ---- Phase handlers ----

/*
 * Phase 0 handler: run the opening tutorial intro sequence. Advances the
 * tutorial widget phase and schedules the tutorial menu's next stage.
 */
void CMenuTutorial::handlePhase0() {
    if (mTitleAHelp.isInitialized() != 0 &&
        mTutorial.Tutorial_GetField46Mark() != 0) {
        mTitleAHelp.applyPaneTevColorsAlt();
        mTitleAHelp.setNameText(BdatTouchStringCell("MNU_ttrl", "title", mType));

        u8 phase = mTutorial.Tutorial_GetPageState();
        switch (phase) {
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
        mTitleAHelp.func_801C412C();
        mTutorial.Tutorial_StartIfIdle();
        mIsInitialised = CMenuTutorial::MENU_TUTORIAL_STATE_PHASE1;
        playUISound(0x6d);
    }
}

/*
 * When the title/help bar is idle and the tutorial widget has finished its
 * current animation, mark the tutorial as having reached phase 2.
 */
void CMenuTutorial::handlePhase1() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mTutorial.Tutorial_GetField47Mark() != 0) {
        mIsInitialised = CMenuTutorial::MENU_TUTORIAL_STATE_PHASE2;
    }
}

/*
 * Phase 2 (case 2) handler: react to confirm/cancel input on the tutorial
 * widget, then repaint the title/help bar labels according to the widget's
 * current phase.
 */
void CMenuTutorial::handlePhase2() {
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
                mTitleAHelp.beginClose();
                mTutorial.Tutorial_AdvanceState3To4();
                mIsInitialised = CMenuTutorial::MENU_TUTORIAL_STATE_PHASE3;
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

/*
 * Same idle+advance check as handlePhase1, but advances the tutorial to
 * phase 1 (writes the state byte at offset 0x54).
 */
void CMenuTutorial::handlePhase3() {
    if (mTitleAHelp.func_801C4124() != 0 &&
        mTutorial.Tutorial_GetField47Mark() != 0) {
        mField54 = 1;
    }
}

// kyoshin/menu/CMenuPTState -- PT (party-state) menu TU.
// CMenuPTState is an IUICf task (IScnRender at +0x58). Its singleton factory is
// CMenuPTState::create (retail `__ct__CMenuPTState`).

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
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/object/CAIAction.hpp"   // battle-list helpers (getObjectAt / isBattleStatusActive)
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUIBattleManager.hpp"


// Member dtors (~CPartyStateWin, ~CBgTex) and the CProcess base dtor are
// compiler-generated here, matching retail's guard structure.
CMenuPTState::~CMenuPTState() {}

// Party-menu state initialization: rebuild the background texture and the
// party-state window on the stack, copy them member-by-member into the
// persistent fields (region layout per CMenuPTWinCopyView), then register
// the IScnRender sub-object as a render callback at priority 0xd.
void CMenuPTState::Init() {
    cf::CfGameManager::setPresentationFlag(true);
    cf::CfGameManager::processEffectList();
    mBgTex = CBgTex(0);
    mBgTex.BgTex_Acquire_3C14();
    mPartyStateWin = CPartyStateWin((u32)this, (u32)mStoredParent);

    static_cast<CScn*>(mStoredParent)->addRenderCB(this, 0xd, 1);
    (static_cast<CScn*>(mStoredParent))->setPauseFlag(0);
}

void CMenuPTState::Term() {
    CDeviceVI::waitForDrawDone();
    (static_cast<CScn*>(mStoredParent))->setPauseFlag(1);
    static_cast<CScn*>(mStoredParent)->removeRenderCB(this);
    mBgTex.BgTex_Release_3D9C();
    mPartyStateWin.TeardownWindow();
    sInstance = 0;
    cf::CfGameManager::processEventList();
    cf::CfGameManager::setPresentationFlag(false);
    CUICfManager_setTimeout30();
}

// Per-frame party-menu update: gate on task state, run the open/close input
// edge while the window is settling, then advance the 4-state phase byte.
void CMenuPTState::Move() {
    CTaskGame::getInstance();
    // OR-combined guard: retail emits bne-exit for the first disjunct and a
    // beq-body / b-exit pair for the second (same shape as cbRenderBefore).
    if (CTaskGame::isFlag01Set() != 0 || (gmPauseFlags & 0x200000) != 0) {
        return;
    }
    {
        if ((u8)(mPhase + 0xff) <= 1) {
            if (mPartyStateWin.QueryMenuClose() == 0) {
                CPad* pad = cf::CfGameManager::getCurrentPad();
                int accept;
                // Retail extracts single bits via rotate-left forms.
                if (cf::CfGameManager::isClassicController(-1) != 0) {
                    accept = (pad->mPressedButtonFlags >> 23) & 1;
                } else {
                    accept = (pad->mPressedButtonFlags >> 10) & 1;
                }
                if (accept != 0) {
                    mPartyStateWin.StepPartySub();
                    CMainMenu* mainMenu = CMainMenu_GetInstancePtr();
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
            if (mBgTex.BgTex_IsLoaded_3E34() != 0) {
                mPartyStateWin.OpenWindow();
                mPhase = MENU_PT_PHASE_ADVANCE;
            }
            break;
        case MENU_PT_PHASE_ADVANCE:
            mPhase = MENU_PT_PHASE_WAIT_LATCH;
            break;
        case MENU_PT_PHASE_WAIT_LATCH:
            if (mPartyStateWin.GetLatchFlag() != 0) {
                mPhase = MENU_PT_PHASE_DONE;
            }
            break;
        case MENU_PT_PHASE_DONE:
            // System window opened over us: flag completion on the owner.
            if (UIBattleGetFlagE8() != 0) {
                mField54 = 1;
            }
            break;
        }
        mBgTex.BgTex_Tick_3D54();
        if (mPhase != MENU_PT_PHASE_DONE) {
            mPartyStateWin.FrameStep();
        }
    }
}

void CMenuPTState::cbRenderBefore(CScn*) {
    // OR-combined guard: MWCC emits the retail beq-body/b-exit pair for the
    // second disjunct (MWCC_CASES "OR-combined guard" pattern).
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() != 0 || (gmPauseFlags & (1u << 21)) != 0) {
        return;
    }
    if (IsMenuState621F0() == 0) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.BgTex_Draw_3D7C(&drawInfo);
}
// Constructor: builds the IUICf base, the IScnRender subobject, and the members.
// Retail has no separate constructor function: the allocating factory inlines it.
inline CMenuPTState::CMenuPTState(CProcess* storedParent)
    : mStoredParent(storedParent), mBgTex(0), mPartyStateWin(0, 0), mPhase(MENU_PT_PHASE_OPEN) {}

// create: singleton factory (retail `__ct__CMenuPTState`). Fails if the singleton
// already exists; otherwise allocates + constructs, publishes it, and registers it
// under `parent`.
CMenuPTState* CMenuPTState::sInstance;

CMenuPTState* CMenuPTState::create(CProcess* parent, CProcess* storedParent) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuPTState* menu = new (CWorkThreadSystem::getWorkMem()) CMenuPTState(storedParent);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

// Singleton-existence query.
unsigned long menuPTStateIsActive() { return CMenuPTState::sInstance != 0; }

// Auto-scaffolded catalog TU for kyoshin/CPartyStateWin
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/scn/CScnNw4r.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/CPartyStateWin.hpp"

#include "kyoshin/CTitleAHelp.hpp"
#include <revolution/GX.h>
#include "monolib/util/MemManager.hpp"
#include "monolib/core/CTaskManager.hpp"
#include "functions.hpp"
#include "kyoshin/CModelDisp.hpp"
#include "kyoshin/CPartyState.hpp"
#include "kyoshin/CEquipChange.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/core/CViewFrame.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/core/CProc.hpp"
#include <revolution/GX.h>
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/CTitleAHelpImports.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/scn/CScnVirtualLight.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"

CPartyStateWin::CPartyStateWin(u32 arg1, u32 arg2)
    : mArg1(arg1), mArg2(arg2), mScene(0), mWork14(0), mTitleHelp(0, 0), mModelDisp(0),
      mModelDispEquip(0, 0), mSysWin(0) {
    field_6BE4 = PARTY_STATE_OPEN;
    field_6BE5 = 0;
    field_6BE8 = 0.0f;
}

// Screen-active check used by cbRenderBefore (unit-private import) (retail unmangled).



u32 PartyStateWin_GetSharedWinObj(void) {
    return gmCurrentView;
}


CWorkThread* PartyStateWin_GetGameThread(CTaskGame* game) { return game->unk6C; }

CView* PartyStateWin_GetGameView(CTaskGame* game) { return game->unk70; }


// Memory-decommit callback: returns the alloc handle of the region the size belongs to
// (the last getHandle* result; the caller passes it to create__8CScnNw4rFv), and
// shrinks the corresponding free counter by the released size plus the 0x80 block
// header. The 0x10000 / 0x80000 thresholds pick which region the size belongs to.
mtl::ALLOC_HANDLE PartyStateWin_PickAllocHandle(CPartyStateWinMem* mem, s32 size) {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    if (size < mem->field_0x0 - 0x10000) {
        handle = mtl::MemManager::getHandleMEM1();
        mem->field_0x0 -= size + 0x80;
    } else if (size < mem->field_0x4 - 0x80000) {
        handle = gmScene->getBaseHandle();
        mem->field_0x4 -= size + 0x80;
    }
    return handle;
}

// Factory for the party-state window. Builds the child work-thread view,
// sizes the client rect from the shared window object, allocates the scene,
// then constructs each embedded sub-object through a stack temp + copy
// helper + temp-dtor sequence.
#pragma dont_inline on  // noinline-ok: retail calls every small helper and implicit operator= out of line in this function
void CPartyStateWin::OpenWindow() {
    CPartyStateS16Quad quad;
    CPartyStateWinMem mem;
    PartyGaugeRecord gauge;

    CWorkThread* work = PartyStateWin_GetGameView(CTaskGame::getInstance());
    CProc* proc = static_cast<CProc*>(PartyStateWin_GetGameThread(CTaskGame::getInstance()));
    mWork14 = proc->pssCreateView("CPartyStateWin", work, 0);

    PartyStateWin_BuildRectQuad(&quad, reinterpret_cast<CPartyStateWinRectSrc*>(PartyStateWin_GetSharedWinObj()));
    mWork14->setRect(
        *reinterpret_cast<ml::CRect16*>(&quad));

    PartyStateWin_SetViewClearColor(mWork14, ml::CCol4(0.0f, 0.0f, 0.0f, 0.0f));
    PartyStateWin_PushRingRecord(mWork14, 0);

    PartyStateWin_InitMemCounters(&mem);
    PartyStateWin_InitGaugeRecord(&gauge, mArg2, 0.0f, 0x20, 0x20, 0x10);
    mtl::ALLOC_HANDLE handle = PartyStateWin_PickAllocHandle(&mem, 0x90000);

    mScene = CScnNw4r::create(CTaskManager::GetRootProcScn(), "CPartyStateScn", 0x90000,
                              handle, &gauge);
    mScene->swapViewParam(mWork14, 0);
    registerEffScene(mScene);
    getField5C(mScene)->initLights2();
    mtl::MemManager::setOptimalAlloc(true);

    mTitleHelp = CTitleAHelp(BdatTouchStringCell("MNU_party", "name", 1), 0x10);
    mTitleHelp.CTitleAHelp_load();

    mModelDisp = CModelDisp((u8*)mScene);
    mModelDisp.initPoseSlots();

    mPartyState = CPartyState();
    loadPartyLayoutArc(&mPartyState);

    mModelDispEquip = CModelDispEquip((u32)mScene, 0);
    mModelDispEquip.SyncScalePose();

    mEquipChange = CEquipChange();
    mEquipChange.LoadFiles();

    mSysWin = CSysWin(0);

    // Virtual dispatch (vtable +0x88) through a pointer to the embedded window.
    CSysWin* sysWin = &mSysWin;
    sysWin->loadSystemArc();

    mScene->addRenderCB(this, 0xd, 0);
}
#pragma dont_inline reset  // noinline-ok: closes the block above

// us-801fbf10 | CPartyStateWin::TeardownWindow Window teardown: wait for the draw
// callback, switch the mem allocator off the optimal path, unregister the owning
// scene's render callback, destroy the six embedded sub-objects, flag the scene bytes
// and detach the child work thread's view, then clear both owning pointers.
void CPartyStateWin::TeardownWindow() {
    CDeviceVI::waitForDrawDone();
    mtl::MemManager::setOptimalAlloc(false);
    unregisterEffectScene(mScene);
    CScn* scene = mScene;
    if (scene != 0) {
        scene->removeRenderCB(this);
    }
    mTitleHelp.teardown();
    mModelDisp.teardownAll();
    termPartyState(&mPartyState);
    mModelDispEquip.ResetDisplay();
    mEquipChange.CleanupFiles();
    mSysWin.termLayout();
    CScn* scene2 = mScene;
    if (scene2 != 0) {
        // Retail re-reads mScene for the second store (no CSE across the
        // pointer writes - same scheme as CMakeCrystalWin).
        mScene->unk_3E4 = 1;
        mScene->SetRemove();
        mScene = 0;
    }
    CWorkThread* thread = mWork14;
    if (thread != 0) {
        // Retail loads thread->mWorkID into a saved register BEFORE the
        // getInstance call (the value must survive it), then passes it as the
        // pssDetachView argument. Both the value and the receiver are
        // materialized as locals so MWCC cannot sink the load into the call
        // argument slot.
        WORK_ID wid = thread->mWorkID;
        CTaskGame* game = CTaskGame::getInstance();
        // +0x6C is the parent process passed to the CTaskGame ctor.
        static_cast<CProc*>(game->unk6C)->pssDetachView(wid);
        mWork14->wkSetEvent(CWorkThread::EVT_NONE);
        mWork14 = 0;
    }
}

// us-801fbff4 | CPartyStateWin::FrameStep Party-window frame step: dispatch on the
// window state byte (0..0x14) and run the per-state handler, then update every
// embedded sub-object (the equip-change update is skipped while the equip display is
// active, state 0x12) and refresh the child view's client rect from the shared window
// object's stored s16 pair. Forward decls for the per-state handlers
// (defined later in this TU).

// When the equip model display (+0x3090) is active, mark the +0x6BE4 state
// byte 7 and run the +0x18 sub-object init.
void CPartyStateWin::StateMarkEquipActive() {
    if (mModelDispEquip.GetState20() != 0) {
        field_6BE4 = PARTY_STATE_EQUIP_INPUT;
        mTitleHelp.setActive(1);
    }
}

void CPartyStateWin::FrameStep() {
    switch (field_6BE4) {
    case PARTY_STATE_OPEN: StateOpen(); break;
    case PARTY_STATE_GATE_OPEN: StateGateOpen(); break;
    case PARTY_STATE_PARTY_INPUT: StatePartyInput(); break;
    case PARTY_STATE_SETTLE: StateSettle(); break;
    case PARTY_STATE_REFRESH: StateRefresh(); break;
    case PARTY_STATE_EQUIP_INIT:
        mTitleHelp.reopenFromClose();
        mEquipChange.InitScreen();
        field_6BE4 = PARTY_STATE_GATE_EQUIP;
        break;
    case PARTY_STATE_GATE_EQUIP: StateGateEquip(); break;
    case PARTY_STATE_EQUIP_INPUT: StateEquipInput(); break;
    case PARTY_STATE_REBUILD: StateRebuild(); break;
    case PARTY_STATE_GATE_REOPEN: StateGateReopen(); break;
    case PARTY_STATE_EQUIP_NEXT: StateEquipNext(); break;
    case PARTY_STATE_EQUIP_PREV: StateEquipPrev(); break;
    case PARTY_STATE_EQUIP_REFRESH: StateEquipRefresh(); break;
    case PARTY_STATE_WAIT_SYSWIN:
        if (mSysWin.isActive() != 0) {
            field_6BE4 = PARTY_STATE_SHORTCUT_OPEN;
        }
        break;
    case PARTY_STATE_SHORTCUT_OPEN: StateShortcutOpen(); break;
    case PARTY_STATE_WAIT_SHORTCUT:
        if (mSysWin.isActive() != 0) {
            field_6BE4 = PARTY_STATE_EQUIP_INPUT;
        }
        break;
    case PARTY_STATE_EQUIP_EXIT: StateEquipExit(); break;
    case PARTY_STATE_EQUIP_DISPLAY_WAIT:
        if (mModelDispEquip.GetState20() != 0) {
            field_6BE4 = PARTY_STATE_EQUIP_DISPLAY;
        }
        break;
    case PARTY_STATE_EQUIP_DISPLAY: StateEquipDisplay(); break;
    case PARTY_STATE_EQUIP_MENU_OPEN: StateEquipMenuOpen(); break;
    case PARTY_STATE_MARK_EQUIP_ACTIVE: StateMarkEquipActive(); break;
    }
    mTitleHelp.updateHelp();
    mModelDisp.tickState();
    advancePartyPanel(&mPartyState);
    mModelDispEquip.StepStateDispatch();
    if (field_6BE4 != PARTY_STATE_EQUIP_DISPLAY) {
        mEquipChange.AdvanceScreen();
    }
    mSysWin.dispatchPhase();
    if (mWork14 != 0) {
        // The shared window object's stored pair is the rect size; the origin
        // is {0,0}. The quad is fed into setRect through PartyStateWin_BuildS16Quad's call
        // result (retail: mr r4, r3) rather than a fresh address computation.
        CPartyStateWinRectSrc* obj =
            reinterpret_cast<CPartyStateWinRectSrc*>(gmCurrentView);
        CPartyStateS16Pair zero;
        zero.x = 0;
        zero.y = 0;
        CPartyStateS16Quad quad;
        mWork14->setRect(
            *reinterpret_cast<ml::CRect16*>(
                PartyStateWin_BuildS16Quad(&quad, &zero, &obj->mPair1C8)));
    }
}

int CPartyStateWin::GetLatchFlag() { return field_6BE5; }

// Party-state sub-step gate: once the embedded party state at +0x3038 is
// ready (isPartyReady), advance its internal step (UIBattleReleaseAll).
void CPartyStateWin::StepPartySub() {
    if (mPartyState.isPartyReady()) {
        UIBattleReleaseAll();
    }
}

// us-801fc1e0 | CPartyStateWin::QueryMenuClose
// Menu-close gate: returns 1 while the window is armed (state 0xC), the game
// manager is not ready, or the system window is active; otherwise advances the
// equip-change state and returns its result.
int CPartyStateWin::QueryMenuClose() {
    if (field_6BE4 == PARTY_STATE_EQUIP_REFRESH) {
        return 1;
    }
    if (cf::CfGameManager::isPlayerReadyForEvent(0, true) == 0) {
        return 1;
    }
    if (mSysWin.isOpened() != 0) {
        return 1;
    }
    return mEquipChange.IsSubcurBusy();
}

// us-801fc258 | CPartyStateWin::StateOpen
// Party-menu open: once the title help and party state settle, update all
// sub-objects, arm the window (state 0x1) and play the open sound.
void CPartyStateWin::StateOpen() {
    if (mTitleHelp.isInitialized() &&
        mPartyState.isPartySettled()) {
        mTitleHelp.func_801C412C();
        setupPartySelect(&mPartyState);
        mModelDisp.startFadeOut();
        field_6BE4 = PARTY_STATE_GATE_OPEN;
        RefreshTitleHelp();
        playUISound(0x6D);
    }
}

// us-801fc2d0 | CPartyStateWin::StateGateOpen
// Menu-open gate: when the title help is idle, the party state is settled and
// the model display is ready, arm the window (state 0x2).
void CPartyStateWin::StateGateOpen() {
    if (mTitleHelp.func_801C4124() &&
        mPartyState.isPartyIdle() &&
        mModelDisp.getDoneFlag()) {
        field_6BE4 = PARTY_STATE_PARTY_INPUT;
    }
}

// us-801fc330 | CPartyStateWin::StatePartyInput Party-menu pad input step: map the
// turbo/pressed flags to the A/B/Y buttons (classic vs Wii layout) and the four
// directions, then run the party-state sub-step for whichever input is active. A/B act
// on the party-state selection; the directions move the selection cursor; Y opens the
// sort dialog when the party is in the multi-member config. The flag decoding is
// duplicated per controller layout (retail shape: each branch reloads turbo/pressed
// and re-decodes).
void CPartyStateWin::StatePartyInput() {
    cf::CfPadData* cfPad = cf::CfGameManager::getCfPadData();
    bool up, down, left, right;
    u32 a, b, y;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        up = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_UP | PAD_INPUT_FLAG_UP)) != 0;
        down = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_DOWN | PAD_INPUT_FLAG_DOWN)) != 0;
        left = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_LEFT | PAD_INPUT_FLAG_LEFT)) != 0;
        right = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_RIGHT | PAD_INPUT_FLAG_RIGHT)) != 0;
        a = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_A) & 1;
        b = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_B) & 1;
        y = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CLASSIC_Y) & 1;
    } else {
        up = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_UP | PAD_INPUT_FLAG_UP)) != 0;
        down = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_DOWN | PAD_INPUT_FLAG_DOWN)) != 0;
        left = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_LEFT | PAD_INPUT_FLAG_LEFT)) != 0;
        right = (cfPad->mTurboPressButtonFlags & (PAD_INPUT_FLAG_LSTICK_RIGHT | PAD_INPUT_FLAG_RIGHT)) != 0;
        a = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_A) & 1;
        b = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_CORE_B) & 1;
        y = (cfPad->mPad.mPressedButtonFlags >> PAD_INPUT_FS_C) & 1;
    }
    if (a) {
        cancelPartySelect(&mPartyState);
        RefreshTitleHelp();
        if (mPartyState.isPartyCloseRequested() != 0) {
            BuildSlotItemLists(0);
            mTitleHelp.markReplayClose();
            startPartyPanelClose(&mPartyState);
            mModelDisp.startFadeIn();
            field_6BE4 = PARTY_STATE_REFRESH;
        }
    } else if (b) {
        if (mPartyState.isPartyHighlightSet() != 0) {
            func_801FD594(&mPartyState);
            RefreshTitleHelp();
        } else if (cf::CfGameManager::isPlayerReadyForEvent(0, true)) {
            mTitleHelp.beginClose();
            startPartyPanelClose(&mPartyState);
            mModelDisp.startFadeIn();
            field_6BE4 = PARTY_STATE_SETTLE;
        }
    } else if (up) {
        stepPartySelectBack(&mPartyState);
        RefreshTitleHelp();
    } else if (down) {
        stepPartySelectFwd(&mPartyState);
        RefreshTitleHelp();
    } else if (left) {
        pageDownPartySelect(&mPartyState);
        RefreshTitleHelp();
    } else if (right) {
        pageUpPartySelect(&mPartyState);
        RefreshTitleHelp();
    } else if (y) {
        // Sort dialog opens only in the non-default party config with more
        // than one member. Same cfgIsZero idiom as CPartyStateWin::RefreshTitleHelp: the
        // == 0 normalization's srwi. flag feeds the branch directly.
        u32 cfgIsZero = (CtrlRemote_TouchBitByArg(0x3358) == 0);
        if (cfgIsZero || code80135FDC_getByte_64077() <= 1) {
        } else {
            confirmPartySelect(&mPartyState);
            RefreshTitleHelp();
        }
    }
}

// Party menu per-frame settle: once the title help, party state and model
// display are all idle, run the party-state sub-step (with the announce
// sound when it advances) and latch the 0x6BE5 flag.
void CPartyStateWin::StateSettle() {
    if (mTitleHelp.func_801C4124() &&
        mPartyState.isPartyIdle() &&
        mModelDisp.getDoneFlag()) {
        if (field_6BE5 == 0) {
            if (mPartyState.isPartyReady()) {
                UIBattleReleaseAll();
            }
            field_6BE5 = 1;
        }
    }
}

// us-801fc5e8 | CPartyStateWin::StateRefresh
// Window refresh gate: once the title help, party state, model display,
// equip change and system window all settle, rebuild the window (reload the
// string-pool name, stamp it into the title help, set the title-help byte,
// refresh the equip display slot and the equip-change category) and arm
// state 0x5.
void CPartyStateWin::StateRefresh() {
    if (mTitleHelp.func_801C4124() &&
        mPartyState.isPartyIdle() &&
        mModelDisp.getDoneFlag() &&
        mEquipChange.GetSelWhenReady() &&
        mSysWin.isReady()) {
        mModelDisp.teardownAll();
        char* name =
            BdatTouchStringCell("MNU_item", "name", 0x6b);
        mTitleHelp.setNameText(name);
        mTitleHelp.layoutHelpRow(0x15);
        mModelDispEquip.SetEquipSlot((u8)mPartyState.getPartySelectIndex());
        // The slot value goes through a local so the mask lands after the
        // receiver setup (retail: mr r0,r3 / addi r3 / clrlwi r4,r0,24 -
        // same shape as CPartyStateWin::StateEquipNext).
        u32 equipSlot = mModelDispEquip.GetEquipSlot();
        mEquipChange.RefreshCategory((u8)equipSlot);
        field_6BE4 = PARTY_STATE_EQUIP_INIT;
    }
}

// Gate: when the help sub-object is idle and the +0x4150 window accepts
// input, raise the +0x6BE4 state byte to 7.
void CPartyStateWin::StateGateEquip() {
    if (mTitleHelp.func_801C4124() && mEquipChange.IsActiveFlag())
        field_6BE4 = PARTY_STATE_EQUIP_INPUT;
}

// us-801fc71c | CPartyStateWin::StateEquipInput
// Equip-change input step: increments the window timer field_6BE8 (clamped at
// 10.0f), then while the equip-change sub-object is active,
// dispatches on the held/pressed/turbo pad flags. Two mirror chains (classic
// vs Wii controller layout, selected by isClassicController): each chain tests a
// list of flag combinations and either opens a system window (string ids
// 0x84/0x85/0x8A via sysWinSetKindContent/8022BFC8/8022B8B8 + state 0xD), arms a
// display state (0x8/0xA/0xB/0xC/0x10), or plays a sound (playUISound).
// The shared tail refreshes the title help from the sys-win state or the
// equip-change result.
void CPartyStateWin::StateEquipInput() {
    field_6BE8 += 1.0f;
    if (field_6BE8 > 10.0f) {
        field_6BE8 = 10.0f;
    }
    if (mEquipChange.IsActiveFlag() == 0) {
        return;
    }
    cf::CfPadData* cfPad = cf::CfGameManager::getCfPadData();
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // -- classic-controller chain --
        mEquipChange.ShowSubPanes(0);
        if ((cfPad->mTurboPressButtonFlags & 0x02000000) != 0 &&
            code80135FDC_getByte_64077() > 1 &&
            mEquipChange.IsSortOrSubPage() == 0 &&
            mEquipChange.IsWeaponRow() == 0) {
            if (mEquipChange.CheckBoxOpen() != 0 &&
                (u8)mEquipChange.MapCursorToCat() == 3) {
                mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x85), 0);
                mSysWin.applyKind(1);
                mSysWin.openPhase1();
                field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
            } else {
                mModelDispEquip.StartFadeIn();
                field_6BE4 = PARTY_STATE_EQUIP_PREV;
                playUISound(0xA);
            }
        } else if ((cfPad->mTurboPressButtonFlags & 0x04000000) != 0 &&
            code80135FDC_getByte_64077() > 1 &&
            mEquipChange.IsSortOrSubPage() == 0 &&
            mEquipChange.IsWeaponRow() == 0) {
            if (mEquipChange.CheckBoxOpen() != 0 &&
                (u8)mEquipChange.MapCursorToCat() == 3) {
                mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x85), 0);
                mSysWin.applyKind(1);
                mSysWin.openPhase1();
                field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
            } else {
                mModelDispEquip.StartFadeIn();
                field_6BE4 = PARTY_STATE_EQUIP_NEXT;
                playUISound(0xA);
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x00200000) != 0) {
            mEquipChange.ConfirmSelect();
            if (mEquipChange.GetBoxCount() != 0) {
                mModelDispEquip.StartFadeIn();
                field_6BE4 = PARTY_STATE_EQUIP_REFRESH;
            } else if ((u8)mEquipChange.GetLockedState() == 2) {
                playUISound(0x5);
                mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x84), 0);
                mSysWin.applyKind(1);
                mSysWin.openPhase1();
                field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
            } else if (mEquipChange.GetBoxTailByte() != 0) {
                u16 v = mEquipChange.GetEquippedResId(1);
                if (v == 0x296 || v == 0x2A0) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x8A), 0);
                    mSysWin.applyKind(1);
                    mSysWin.openPhase1();
                    field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x00400000) != 0) {
            if (mEquipChange.IsActiveFlag() == 0) {
                return;
            }
            if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.OpenSubPage();
            } else {
                mTitleHelp.markReplayClose();
                mEquipChange.CloseScreen();
                mModelDispEquip.StartFadeIn();
                field_6BE4 = PARTY_STATE_REBUILD;
            }
        } else if ((cfPad->mTurboPressButtonFlags & 0x8004) != 0) {
            mEquipChange.CursorPrev();
        } else if ((cfPad->mTurboPressButtonFlags & 0x00010008) != 0) {
            mEquipChange.CursorNext();
        } else if ((cfPad->mTurboPressButtonFlags & 0x2001) != 0) {
            mEquipChange.CursorUp();
        } else if ((cfPad->mTurboPressButtonFlags & 0x4002) != 0) {
            mEquipChange.CursorRight();
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x01000000) != 0) {
            if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.ConfirmSort();
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x10000000) != 0) {
            if (mEquipChange.IsSortOrSubPage() == 0) {
                u8 v = (u8)mEquipChange.RunMainFlow();
                if (v == 1) {
                    mModelDispEquip.StartFadeIn();
                    field_6BE4 = PARTY_STATE_EQUIP_REFRESH;
                } else if (v == 2) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x84), 0);
                    mSysWin.applyKind(1);
                    mSysWin.openPhase1();
                    field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
                } else if (v != 3) {
                    playUISound(0x5);
                    u16 w = mEquipChange.GetEquippedResId(0);
                    if (w == 0x296 || w == 0x2A0) {
                        mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x8A), 0);
                        mSysWin.applyKind(1);
                        mSysWin.openPhase1();
                        field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
                    }
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x00000200) != 0) {
            if (mEquipChange.IsMenuBusy() == 0 &&
                mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.HandleEIBName();
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x00000400) != 0) {
            if (mEquipChange.IsSortOrSubPage() == 0 &&
                mModelDispEquip.GetState21() != 0 &&
                mEquipChange.CheckBoxOpen() == 0) {
                field_6BE4 = PARTY_STATE_EQUIP_EXIT;
                mModelDispEquip.StartFadeIn();
                playUISound(0x2);
            } else if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.TryCloseEIBRow();
            }
        }
    } else {
        // -- Wii-layout chain --
        mEquipChange.ShowSubPanes(0);
        if ((cfPad->mPad.mHeldButtonFlags & 0x00001000) != 0 &&
            code80135FDC_getByte_64077() > 1 &&
            mEquipChange.IsSortOrSubPage() == 0 &&
            mEquipChange.IsWeaponRow() == 0) {
            if (field_6BE8 > 1.0f) {
                playUISound(0x2);
            }
            field_6BE8 = 0.0f;
            mEquipChange.ShowSubPanes(1);
            if ((cfPad->mTurboPressButtonFlags & 0x2001) != 0) {
                if (mEquipChange.CheckBoxOpen() != 0 &&
                    (u8)mEquipChange.MapCursorToCat() == 3) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x85), 0);
                    mSysWin.applyKind(1);
                    mSysWin.openPhase1();
                    field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
                } else {
                    mModelDispEquip.StartFadeIn();
                    field_6BE4 = PARTY_STATE_EQUIP_PREV;
                    playUISound(0xA);
                }
            } else if ((cfPad->mTurboPressButtonFlags & 0x4002) != 0) {
                if (mEquipChange.CheckBoxOpen() != 0 &&
                    (u8)mEquipChange.MapCursorToCat() == 3) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x85), 0);
                    mSysWin.applyKind(1);
                    mSysWin.openPhase1();
                    field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
                } else {
                    mModelDispEquip.StartFadeIn();
                    field_6BE4 = PARTY_STATE_EQUIP_NEXT;
                    playUISound(0xA);
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x10) != 0) {
            mEquipChange.ConfirmSelect();
            if (mEquipChange.GetBoxCount() != 0) {
                mModelDispEquip.StartFadeIn();
                field_6BE4 = PARTY_STATE_EQUIP_REFRESH;
            } else if ((u8)mEquipChange.GetLockedState() == 2) {
                playUISound(0x5);
                mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x84), 0);
                mSysWin.applyKind(1);
                mSysWin.openPhase1();
                field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
            } else if (mEquipChange.GetBoxTailByte() != 0) {
                u16 v = mEquipChange.GetEquippedResId(1);
                if (v == 0x296 || v == 0x2A0) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x8A), 0);
                    mSysWin.applyKind(1);
                    mSysWin.openPhase1();
                    field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x20) != 0) {
            if (mEquipChange.IsActiveFlag() == 0) {
                return;
            }
            if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.OpenSubPage();
            } else {
                mTitleHelp.markReplayClose();
                mEquipChange.CloseScreen();
                mModelDispEquip.StartFadeIn();
                field_6BE4 = PARTY_STATE_REBUILD;
            }
        } else if ((cfPad->mTurboPressButtonFlags & 0x8004) != 0) {
            mEquipChange.CursorPrev();
        } else if ((cfPad->mTurboPressButtonFlags & 0x00010008) != 0) {
            mEquipChange.CursorNext();
        } else if ((cfPad->mTurboPressButtonFlags & 0x2001) != 0) {
            mEquipChange.CursorUp();
        } else if ((cfPad->mTurboPressButtonFlags & 0x4002) != 0) {
            mEquipChange.CursorRight();
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x800) != 0) {
            if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.ConfirmSort();
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x80) != 0) {
            if (mEquipChange.IsSortOrSubPage() == 0) {
                u8 v = (u8)mEquipChange.RunMainFlow();
                if (v == 1) {
                    mModelDispEquip.StartFadeIn();
                    field_6BE4 = PARTY_STATE_EQUIP_REFRESH;
                } else if (v == 2) {
                    mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x84), 0);
                    mSysWin.applyKind(1);
                    mSysWin.openPhase1();
                    field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
                } else if (v != 3) {
                    playUISound(0x5);
                    u16 w = mEquipChange.GetEquippedResId(0);
                    if (w == 0x296 || w == 0x2A0) {
                        mSysWin.setKindContent(BdatTouchStringCell("MNU_item", "name", 0x8A), 0);
                        mSysWin.applyKind(1);
                        mSysWin.openPhase1();
                        field_6BE4 = PARTY_STATE_WAIT_SYSWIN;
                    }
                }
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x00000200) != 0) {
            if (mEquipChange.IsMenuBusy() == 0 &&
                mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.HandleEIBName();
            }
        } else if ((cfPad->mPad.mPressedButtonFlags & 0x40) != 0) {
            if (mEquipChange.IsSortOrSubPage() == 0 &&
                mModelDispEquip.GetState21() != 0 &&
                mEquipChange.CheckBoxOpen() == 0) {
                field_6BE4 = PARTY_STATE_EQUIP_EXIT;
                mModelDispEquip.StartFadeIn();
                playUISound(0x2);
            } else if (mEquipChange.CheckBoxOpen() != 0) {
                mEquipChange.TryCloseEIBRow();
            }
        }
    }
    if (mSysWin.isOpened() != 0) {
        mTitleHelp.layoutHelpRow(0);
    } else {
        // The equip-change result goes through a u32 local so the mask lands after
        // the receiver setup (retail: mr r0,r3 / addi r3 / clrlwi r4,r0,24 -
        // same shape as CPartyStateWin::StateRefresh / CPartyStateWin::StateEquipNext).
        u32 v = mEquipChange.GetMenuId();
        mTitleHelp.layoutHelpRow((u8)v);
    }
}

// us-801fd21c | CPartyStateWin::StateRebuild
// Party-window refresh: once the title help is idle and the equip display /
// equip-change states are settled, rebuild the window (reload the string
// pool names, refresh all sub-objects) and arm state 0x9.
void CPartyStateWin::StateRebuild() {
    if (mTitleHelp.func_801C4124() &&
        mModelDispEquip.GetState20() &&
        mEquipChange.IsActiveFlag()) {
        mModelDispEquip.ResetDisplay();
        char* name = BdatTouchStringCell("MNU_party", "name", 1);
        mTitleHelp.setNameText(name);
        RefreshTitleHelp();
        mTitleHelp.reopenFromClose();
        setupPartySelect(&mPartyState);
        mModelDisp.startFadeOut();
        field_6BE4 = PARTY_STATE_GATE_REOPEN;
    }
}

// us-801fd2c8 | CPartyStateWin::StateGateReopen (same body as CPartyStateWin::StateGateOpen)
void CPartyStateWin::StateGateReopen() {
    if (mTitleHelp.func_801C4124() &&
        mPartyState.isPartyIdle() &&
        mModelDisp.getDoneFlag()) {
        field_6BE4 = PARTY_STATE_PARTY_INPUT;
    }
}

// us-801fd328 | CPartyStateWin::StateEquipNext
// Equip display enter: once state20 clears, restart the display, hand the
// current equip-slot category to CEquipChange and arm the window (state 0x7).
void CPartyStateWin::StateEquipNext() {
    if (mModelDispEquip.GetState20()) {
        mModelDispEquip.NextEquipSlot();
        u32 equipSlot = mModelDispEquip.GetEquipSlot();
        mEquipChange.RefreshCategory((u8)equipSlot);
        field_6BE4 = PARTY_STATE_EQUIP_INPUT;
    }
}

// us-801fd388 | CPartyStateWin::StateEquipPrev
// Equip display enter (restart variant): once state20 clears, restart the
// display, hand the current equip-slot category to CEquipChange and arm the
// window (state 0x7).
void CPartyStateWin::StateEquipPrev() {
    if (mModelDispEquip.GetState20()) {
        mModelDispEquip.PrevEquipSlot();
        u32 equipSlot = mModelDispEquip.GetEquipSlot();
        mEquipChange.RefreshCategory((u8)equipSlot);
        field_6BE4 = PARTY_STATE_EQUIP_INPUT;
    }
}

// us-801fd3e8 | CPartyStateWin::StateEquipRefresh Equip display refresh: once the
// display settles, reset its slot, hand the current slot to CEquipChange, and when the
// party has fewer than 3 members filter the party list by the slot's name-table entry
// and detach the matching member's object. Arms state 0x7.
void CPartyStateWin::StateEquipRefresh() {
    if (mModelDispEquip.GetState20()) {
        mModelDispEquip.SetEquipSlot(-1);
        // The slot value goes through a local so the mask lands after the
        // receiver setup (retail: mr r0,r3 / addi r3 / clrlwi r4,r0,24).
        u32 v = mModelDispEquip.GetEquipSlot();
        mEquipChange.RefreshCategory((u8)v);
        if ((u8)mModelDispEquip.GetEquipSlot() < 3) {
            u32 names[3] = {0x10, 0x100000, 0x200000};
            CfEnumListHolder holder;
            holder.get()->startEnumObjects(names[(u8)mModelDispEquip.GetEquipSlot()], 0);
            if (holder.get()->mObjList.mCount >= 1) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
                if (slot->object != 0) {
                    reinterpret_cast<cf::CfObjectPc*>(
                        getCfObjectPc__FPQ22cf12CfObjectMove(static_cast<cf::CfObjectMove*>(slot->object)))
                        ->setupFrame(0);
                }
            }
        }
        field_6BE4 = PARTY_STATE_EQUIP_INPUT;
    }
}

// us-801fd4f0 | CPartyStateWin::StateShortcutOpen
// Shortcut-open: when the mode-appropriate button combo is pressed (classic
// mode vs not), arm the window (state 0xF) and open the system window.

void CPartyStateWin::StateShortcutOpen() {
    const CPad* pad = cf::CfGameManager::getCurrentPad();
    u32 cond;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        cond = (pad->mPressedButtonFlags & 0x00600000) != 0;
    } else {
        cond = (pad->mPressedButtonFlags & 0x00000030) != 0;
    }
    if (cond != 0) {
        field_6BE4 = PARTY_STATE_WAIT_SHORTCUT;
        mSysWin.advancePhase3();
    }
}

// us-801fd56c | CPartyStateWin::StateEquipExit
// Equip display exit: once state20 clears, arm the window (state 0x11),
// restart the display and repaint it.
void CPartyStateWin::StateEquipExit() {
    if (mModelDispEquip.GetState20()) {
        field_6BE4 = PARTY_STATE_EQUIP_DISPLAY_WAIT;
        mModelDispEquip.StartFadeOut();
        mModelDispEquip.ResetColorWhite();
    }
}

void CPartyStateWin::StateEquipDisplay() {
    // Equip-display input step (state 0x12): decode the mode-appropriate
    // held/pressed flag set, then walk a fixed dispatch chain over the equip
    // display. The flag decoding is duplicated per controller layout (retail
    // shape: each branch reloads both flag words and re-decodes).
    const CPad* pad = cf::CfGameManager::getCurrentPad();
    int up, down, left, right, y, aCond;
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        u32 pressed = pad->mPressedButtonFlags;
        u32 held = pad->mHeldButtonFlags;
        aCond = (pressed & 0x00400400) != 0;
        y = (pressed >> 9) & 1;
        up = (held >> 25) & 1;
        down = (held >> 28) & 1;
        left = (held >> 1) & 1;
        right = held & 1;
        int c4 = (held >> 17) & 1;
        int c5 = (held >> 18) & 1;
        int c6 = (held >> 2) & 1;
        int c7 = (held >> 3) & 1;
        if (down) {
            mModelDispEquip.ResetColorWhite();
        } else if (left) {
            mModelDispEquip.ScaleDepthDown();
        } else if (right) {
            mModelDispEquip.ScaleDepthUp();
        } else if (c4) {
            mModelDispEquip.FadeAlphaDown();
        } else if (c5) {
            mModelDispEquip.FadeAlphaUp();
        } else if (c6) {
            mModelDispEquip.ScaleHeightUp();
        } else if (c7) {
            mModelDispEquip.ScaleHeightDown();
        } else if (y) {
            goto helpBlock;
        } else if (aCond) {
            goto armBlock;
        }
        mTitleHelp.layoutHelpRow(0x2f);
        return;
    }
    {
        u32 pressed = pad->mPressedButtonFlags;
        u32 held = pad->mHeldButtonFlags;
        aCond = (pressed & 0x00600000) != 0;
        y = (pressed >> 9) & 1;
        int wUp = (held >> 11) & 1;
        int wDown = (held >> 12) & 1;
        int c3 = (held >> 4) & 1;
        int c2 = (held >> 5) & 1;
        int c4b = held & 1;
        int c5b = (held >> 1) & 1;
        int c6b = (held >> 2) & 1;
        int c7b = (held >> 3) & 1;
        up = wUp;
        down = wDown;
        left = c2;
        right = c3;
        if (wUp) {
            mTitleHelp.layoutHelpRow(0x2d);
            if (down) {
                mModelDispEquip.ResetColorWhite();
            } else if (left) {
                mModelDispEquip.ScaleDepthDown();
            } else if (right) {
                mModelDispEquip.ScaleDepthUp();
            } else if (c4b) {
                mModelDispEquip.FadeAlphaDown();
            } else if (c5b) {
                mModelDispEquip.FadeAlphaUp();
            }
            return;
        }
        if (c6b) {
            mModelDispEquip.ScaleHeightDown();
        } else if (c7b) {
            mModelDispEquip.ScaleHeightUp();
        } else if (y) {
            goto helpBlock;
        } else if (aCond) {
            goto armBlock;
        }
        mTitleHelp.layoutHelpRow(0x2c);
        return;
    }
helpBlock:
    // Refresh the title help from the idle state and play the matching cue.
    mTitleHelp.setActive(
        (u32)(mTitleHelp.isActive() == 0));
    if (mTitleHelp.isActive() != 0) {
        playUISound(0xd);
    } else {
        playUISound(0xe);
    }
    return;
armBlock:
    field_6BE4 = PARTY_STATE_EQUIP_MENU_OPEN;
    mModelDispEquip.StartFadeIn();
    playUISound(0x2);
}

// us-801fd89c | CPartyStateWin::StateEquipMenuOpen
// Menu-open for the equip window: once state20 clears, arm the window
// (state 0x14), restart the display and repaint it.
void CPartyStateWin::StateEquipMenuOpen() {
    if (mModelDispEquip.GetState20()) {
        field_6BE4 = PARTY_STATE_MARK_EQUIP_ACTIVE;
        mModelDispEquip.StartFadeOut();
        mModelDispEquip.ResetColorStep();
    }
}

// Window-row styling for the party state: pick one of the four bytes of the
// lbl_eu_806681E4 window-state word by the party-state selection value, and apply it
// to the title help. In the default (3+ member / normal config) cases the selection is
// forced to 3.
void CPartyStateWin::RefreshTitleHelp() {
    CPartyStateWinWord local;
    local.word = lbl_eu_806681E4;
    u8 val = func_801FD5C4(&mPartyState);
    u32 cfgIsZero = (CtrlRemote_TouchBitByArg(0x3358) == 0);
    if (cfgIsZero || code80135FDC_getByte_64077() <= 1) {
        if (val == 0) {
            val = 3;
        }
    }
    mTitleHelp.layoutHelpRow(local.bytes[val]);
}

// us-801faf94 | ctor (retail symbol __ct__14CPartyStateWinFUlUl)
// Constructs the composite vtables, stores the two ctor args, then builds
// the six embedded sub-objects in ascending address order and finishes with
// the byte flags and the field_6BE8 float.

// cbRenderBefore is a large out-of-line function, 0xBC bytes).
void CPartyStateWin::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) {
        return;
    }
    if (IsMenuState621F0() == 0) {
        return;
    }
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    drawPartyState(&mPartyState,
                  &drawInfo);
    if (field_6BE4 < PARTY_STATE_EQUIP_EXIT) {
        mEquipChange.DrawLayouts(&drawInfo);
    }
    mSysWin.drawLayout(&drawInfo);
    mTitleHelp.drawHelp(&drawInfo);
}

// Destroys the embedded sub-objects in reverse construction order (CSysWin at the
// highest offset down to CTitleAHelp). MWCC supplies the null check and the
// delete-this guard (r4 flag) from the dtor shape itself; each embedded dtor is
// invoked with the -1 "delete" flag like the retail calls.
CPartyStateWin::~CPartyStateWin() {}


// us-801fb358 | PartyStateWin_BuildRectQuad
// Content rect for a window row: offset the embedded frame rect by the frame's
// content origin, then copy the offset pair + the stored pair out as a 4x s16
// quad.
// Cached frame reference lets MWCC hoist the second content load above the
// first store (retail interleave).
void PartyStateWin_BuildRectQuad(CPartyStateS16Quad* dst, CPartyStateWinRectSrc* obj) {
    // Origin pair first: local offset slot lands at sp+8, summed pair at sp+12.
    CPartyStateS16Pair origin;
    ml::CPnt16 local = obj->mFrame1DC.getFrame2ViewOffset();
    const CViewFrame& frame = obj->mFrame1DC;
    // Retail loads the y chain first (mContent.y, local.y, mContent.x, ...)
    // interleaved with the stores; the frame reloads off the saved obj ptr.
    s16 cx = frame.mContent.x;
    s16 px = local.x;
    s16 cy = frame.mContent.y;
    s16 py = local.y;
    origin.x = cx + px;
    origin.y = cy + py;
    // NOTE: retail uses speed-mode individual stw/lwz saves; -O4,s emits stmw/lmw.
    PartyStateWin_BuildS16Quad(dst, &origin, &obj->mPair1C8);
}

// Copies two s16 pairs (e.g. a rect) into a 4x s16 quad. Retail: 4x lha + 4x sth.
// Returns dst (which stays in r3 throughout the body, so the return adds no
// instructions - byte-identical to the matched void form) so CPartyStateWin::FrameStep
// can feed the quad straight into setRect via the call result (retail: mr r4, r3).
CPartyStateS16Quad* PartyStateWin_BuildS16Quad(CPartyStateS16Quad* dst, const CPartyStateS16Pair* srcA,
                                                   const CPartyStateS16Pair* srcB) {
    dst->x = srcA->x;
    dst->y = srcA->y;
    dst->z = srcB->x;
    dst->w = srcB->y;
    return dst;
}

// Sets the child view's clear colour (CView::mClearColor at +0x444); OpenWindow
// passes mWork14. Retail copies the colour as four words (4x lwz + 4x stw) and
// keeps the helper out of line; a CCol4 struct assignment here gets inlined.
void PartyStateWin_SetViewClearColor(CView* view, const ml::CCol4& color) {
    const u32* src = reinterpret_cast<const u32*>(&color);
    u32* dst = reinterpret_cast<u32*>(&view->mClearColor);
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

// us-801fb410 | PartyStateWin_PushRingRecord
// Pushes a context message (tag 4, or 5 when flag is set) onto the child
// view's CMsgParam<10> ring (CView::mContextMsg, opened at CPartyStateWin
// +0x14). The record payload is read from an uninitialized
// stack local (retail reads its own frame at sp+0xC..0x2A; the only retail
// caller passes just the object and the 4/5 type flag). The address-taken
// `rp` pointer keeps the member reads as real stack loads, and assigning
// them directly into `*dst` (ascending field order) lets MWCC schedule the
// loads before the address math and color them into the volatile registers.
// The type tag is picked first (r28), the ring math stays in the saved
// registers (total r30, base r29, scaled offset r31), and the tag store
// becomes the stwux that forms `dst` in r29.
//
// Residual (blocked under the no-pragma rule): retail saves r28-r31 with
// four individual stw/lwz (speed-mode frame). This TU is -O4,s, so MWCC
// emits stmw/lmw for n=4 (StackFrame save condition: n > 4 ||
// (optimizesize && n > 1)). Only an optimize_for_size off pragma or a
// per-TU -O4,p flag yields the retail save shape; the body below is
// instruction-identical.
void PartyStateWin_PushRingRecord(CView* view, u32 flag) {
    CMsgParamEntry rec;
    CMsgParamEntry* rp = &rec;
    s32 total;
    u32 type = 4;
    if (flag != 0) {
        type = 5;
    }
    CMsgParamRing<10>& ring = view->mContextMsg.mRing;
    CMsgParamEntry* base = ring.mArrayPtr;
    total = (s32)(ring.mFront + ring.mSize);
    CMsgParamEntry* dst = base + total % (s32)ring.mCapacity;
    dst->command = type;
    dst->wid = rp->wid;
    dst->unk8 = rp->unk8;
    dst->unkC = rp->unkC;
    dst->unk10 = rp->unk10;
    dst->unk14 = rp->unk14;
    dst->unk18 = rp->unk18;
    dst->unk1C = rp->unk1C;
    dst->unk20 = rp->unk20;
    dst->unk22 = rp->unk22;
    dst->unk23 = 0;
    ring.mSize += 1;
    ring.field6 = ring.mSize - 1;
}
// us-801fb4d8 | PartyStateWin_InitMemCounters (0x48)
// Pre-fills the two memory-accounting counters of a CPartyStateWinMem with
// the largest allocatable size of the MEM1 handle and of the scene-alloc
// handle; returns mem (retail keeps `this` in r31 and returns it).
CPartyStateWinMem* PartyStateWin_InitMemCounters(CPartyStateWinMem* mem) {
    mem->field_0x0 = mtl::MemManager::getMaxAllocSize(mtl::MemManager::getHandleMEM1());
    mem->field_0x4 = mtl::MemManager::getMaxAllocSize(gmScene->getBaseHandle());
    return mem;
}

// us-801fb520 | PartyStateWin_InitGaugeRecord (0x30) Records a 6-argument party-window
// payload into a PartyGaugeRecord (layout in CPartyStateWin.hpp).
void PartyStateWin_InitGaugeRecord(PartyGaugeRecord* rec, u32 a, f32 f, u16 b, u16 c,
                              u16 d) {
    rec->field_0 = a;
    rec->field_8 = f;
    rec->field_C = b;
    rec->field_22 = d;
    for (int i = 0; i < 10; i++) {
        rec->gauge[i] = c;
    }
}

#pragma once

#include <types.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "monolib/core/CViewFrame.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CModelDisp.hpp"
#include "kyoshin/CPartyState.hpp"
#include "kyoshin/menu/parts/CModelDispEquipClass.hpp"
#include "kyoshin/CEquipChange.hpp"
#include "kyoshin/CSysWin.hpp"
class CScn;
class CWorkThread;
class IScnRender;
class CProc;

namespace nw4r { namespace lyt { class DrawInfo; } }

class CMenuPTState;

// Party window of the menu: three pages about the party, its equipment and its arts, with the model display.
class CPartyStateWin : public IWorkEvent, public IScnRender {
public:
    CPartyStateWin(CMenuPTState* menu, CScn* menuScene);
    virtual ~CPartyStateWin();
    virtual void cbRenderBefore(CScn* scene);

    CMenuPTState* mMenu;                   // 0x08 the menu that opened this window
    CScn* mMenuScene;                      // 0x0C its scene
    CScn* mScene;                          // 0x10 owning scene (0 until assigned)
    CView* mView;                          // 0x14 its view (0 until assigned)
    CTitleAHelp mTitleHelp;                // 0x18
    CModelDisp mModelDisp;                 // 0x50
    CPartyState mPartyState;               // 0x3038
    CModelDispEquip mModelDispEquip;       // 0x3090
    CEquipChange mEquipChange;             // 0x4150
    CSysWin mSysWin;                       // 0x6BA8
    u8 mState;                             // 0x6BE4 State
    bool mClosed;                          // 0x6BE5 the party screen has gone out. name-guess
    f32 mInputTimer;                       // 0x6BE8 frames since the shoulder button was let go, up to 10. name-guess

    // mState. name-guess
    enum State {
        PARTY_STATE_OPEN = 0,
        PARTY_STATE_GATE_OPEN = 1,
        PARTY_STATE_PARTY_INPUT = 2,
        PARTY_STATE_SETTLE = 3,
        PARTY_STATE_REFRESH = 4,
        PARTY_STATE_EQUIP_INIT = 5,
        PARTY_STATE_GATE_EQUIP = 6,
        PARTY_STATE_EQUIP_INPUT = 7,
        PARTY_STATE_REBUILD = 8,
        PARTY_STATE_GATE_REOPEN = 9,
        PARTY_STATE_EQUIP_NEXT = 10,
        PARTY_STATE_EQUIP_PREV = 11,
        PARTY_STATE_EQUIP_REFRESH = 12,
        PARTY_STATE_WAIT_SYSWIN = 13,
        PARTY_STATE_SHORTCUT_OPEN = 14,
        PARTY_STATE_WAIT_SHORTCUT = 15,
        PARTY_STATE_EQUIP_EXIT = 16,
        PARTY_STATE_EQUIP_DISPLAY_WAIT = 17,
        PARTY_STATE_EQUIP_DISPLAY = 18,
        PARTY_STATE_EQUIP_MENU_OPEN = 19,
        PARTY_STATE_MARK_EQUIP_ACTIVE = 20
    };

    void OpenWindow();
    void TeardownWindow();
    void FrameStep();
    bool IsClosed(); // name-guess
    void StepPartySub();
    int QueryMenuClose();

private:
    // One function for each value of mState.
    void StateOpen();
    void StateGateOpen();
    void StatePartyInput();
    void StateSettle();
    void StateRefresh();
    void StateGateEquip();
    void StateEquipInput();
    void StateRebuild();
    void StateGateReopen();
    void StateEquipNext();
    void StateEquipPrev();
    void StateEquipRefresh();
    void StateShortcutOpen();
    void StateEquipExit();
    void StateEquipDisplay();
    void StateEquipMenuOpen();
    void StateMarkEquipActive();
    void RefreshTitleHelp();
};

#include "monolib/util/MemManager.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"


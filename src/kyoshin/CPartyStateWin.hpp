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
class IScnRender;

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
        PARTY_STATE_LOADING = 0,
        PARTY_STATE_PARTY_IN = 1,
        PARTY_STATE_PARTY = 2,
        PARTY_STATE_PARTY_OUT = 3,
        PARTY_STATE_PARTY_TO_EQUIP = 4,
        PARTY_STATE_EQUIP_OPEN = 5,
        PARTY_STATE_EQUIP_IN = 6,
        PARTY_STATE_EQUIP = 7,
        PARTY_STATE_EQUIP_TO_PARTY = 8,
        PARTY_STATE_PARTY_REOPEN = 9,
        PARTY_STATE_NEXT_MEMBER = 10,
        PARTY_STATE_PREV_MEMBER = 11,
        PARTY_STATE_EQUIP_CHANGED = 12,
        PARTY_STATE_MESSAGE_IN = 13,
        PARTY_STATE_MESSAGE = 14,
        PARTY_STATE_MESSAGE_OUT = 15,
        PARTY_STATE_EQUIP_TO_VIEW = 16,
        PARTY_STATE_VIEW_IN = 17,
        PARTY_STATE_VIEW = 18,
        PARTY_STATE_VIEW_TO_EQUIP = 19,
        PARTY_STATE_EQUIP_MODEL_IN = 20
    };

    void Init();
    void Term();
    void Update();
    bool IsClosed(); // name-guess
    void RefreshBattleUI();
    bool IsBusy();

private:
    // One function for each value of mState.
    void StateLoading();
    void StatePartyIn();
    void StateParty();
    void StatePartyOut();
    void StatePartyToEquip();
    void StateEquipIn();
    void StateEquip();
    void StateEquipToParty();
    void StatePartyReopen();
    void StateNextMember();
    void StatePrevMember();
    void StateEquipChanged();
    void StateMessage();
    void StateEquipToView();
    void StateView();
    void StateViewToEquip();
    void StateEquipModelIn();
    void RefreshTitleHelp();
};

#include "monolib/util/MemManager.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/MenuUtil.hpp"


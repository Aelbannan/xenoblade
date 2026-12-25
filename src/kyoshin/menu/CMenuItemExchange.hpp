#pragma once

#include "kyoshin/CItemBoxLine.hpp"

#include <types.h>

#include <monolib/util/FixStr.hpp>

#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

class CScn;
class IScnRender;

#include "kyoshin/IUIWindow.hpp"
#include "monolib/scn/IScnRender.hpp"

// The screen for changing equipment and giving items away.
class CMenuItemExchange : public IUIWindow, public IScnRender {
public:
    CMenuItemExchange(CScn* scene, u32 pageId);
    virtual ~CMenuItemExchange();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuItemExchange* create(CProcess* registParent, CScn* scene, u32 pageId);
    static bool isCreated();
    static CMenuItemExchange* sInstance;

    void Phase0Load();
    void GateFrom1();
    void Phase2Idle();
    void markClosing();
    void Phase4Fade();
    void GateFrom5();
    void Phase6Input();
    void Phase7Entry();
    void GateFrom8();

    static int getTabMode();

    CScn* mScene;                    // 0x70 owning scene
    u32 mPageId;                   // 0x74 (name-guess)
    CBgTex mBgTex;                   // 0x78
    CTitleAHelp mTitleAHelp;         // 0x98
    CItemBoxLine mItemBoxLine;       // 0xD0
    CItemBoxGrid mItemBoxGrid;       // 0x70C
    u8  mPhase;                      // 0x5118 step of Move, 0 to 8 (name-guess)
    f32 mPartyCursorOffFrames;       // 0x511C frames since the party cursor was last shown, up to 10
    f32 mFadeFrames;                 // 0x5120 frames in ITEM_EXCHANGE_PHASE_FADE

    enum Phase {
        ITEM_EXCHANGE_PHASE_LOAD = 0,
        ITEM_EXCHANGE_PHASE_GATE_FROM_1 = 1,
        ITEM_EXCHANGE_PHASE_IDLE = 2,
        ITEM_EXCHANGE_PHASE_GATE_FROM_3 = 3,
        ITEM_EXCHANGE_PHASE_FADE = 4,
        ITEM_EXCHANGE_PHASE_GATE_FROM_5 = 5,
        ITEM_EXCHANGE_PHASE_INPUT = 6,
        ITEM_EXCHANGE_PHASE_ENTRY = 7,
        ITEM_EXCHANGE_PHASE_GATE_FROM_8 = 8
    };
};

#include "monolib/scn/CScn.hpp"

namespace nw4r { namespace lyt { class DrawInfo; } }
#include "kyoshin/cf/CfGameManagerData.hpp"


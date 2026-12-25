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

    // name-guess: one function for each phase.
    void beginOpen();
    void waitOpen();
    void handleListInput();
    void waitClose();
    void openGrid();
    void waitGridOpen();
    void handleGridInput();
    void reopenList();
    void waitListReopen();

    static int getTabMode();

    CScn* mScene;                    // 0x70 owning scene
    u32 mPageId;                   // 0x74 (name-guess)
    CBgTex mBgTex;                   // 0x78
    CTitleAHelp mTitleAHelp;         // 0x98
    CItemBoxLine mItemBoxLine;       // 0xD0
    CItemBoxGrid mItemBoxGrid;       // 0x70C
    u8  mPhase;                      // 0x5118 step of Move, 0 to 8 (name-guess)
    f32 mPartyCursorOffFrames;       // 0x511C frames since the party cursor was last shown, up to 10
    f32 mGridWaitFrames;             // 0x5120 frames in ITEM_EXCHANGE_PHASE_OPEN_GRID

    enum Phase { // name-guess
        ITEM_EXCHANGE_PHASE_LOAD = 0,
        ITEM_EXCHANGE_PHASE_WAIT_OPEN = 1,
        ITEM_EXCHANGE_PHASE_LIST_INPUT = 2,
        ITEM_EXCHANGE_PHASE_WAIT_CLOSE = 3,
        ITEM_EXCHANGE_PHASE_OPEN_GRID = 4,
        ITEM_EXCHANGE_PHASE_WAIT_GRID = 5,
        ITEM_EXCHANGE_PHASE_GRID_INPUT = 6,
        ITEM_EXCHANGE_PHASE_REOPEN_LIST = 7,
        ITEM_EXCHANGE_PHASE_WAIT_REOPEN = 8
    };
};

#include "monolib/scn/CScn.hpp"

namespace nw4r { namespace lyt { class DrawInfo; } }
#include "kyoshin/cf/CfGameManagerData.hpp"


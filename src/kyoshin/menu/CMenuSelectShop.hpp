#pragma once

#include <types.h>
#include <nw4r/math/math_types.h>
#include "kyoshin/CBaseCur.hpp"

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/CSelShopWin.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager.hpp"

class CScn;
class CProcess;

// The first window of a shop: buy or sell.
class CMenuSelectShop : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CMenuSelectShop(CScn* scene, u32 id);
    virtual ~CMenuSelectShop();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuSelectShop* create(CProcess* parent, CScn* pScene, u32 id);
    static CMenuSelectShop* getInstance();
    static CMenuSelectShop* sInstance;

    // name-guess: the steps of Move.
    void State0Show();
    void State1Cursor();
    void State2Input();
    void State3Done();
    CScn* mScene;                   // 0x74
    CLayoutRegion mMemRegion;   // 0x78
    CSelShopWin mSelShop;           // 0x88
    CCur18 mCursor;                 // 0xB0
    u8  mState;                     // 0xC8
    u8  mPadC9[3];                  // 0xC9-0xCB
    u32 mSelIndex;                  // 0xCC
    u32 mShopListId;              // 0xD0 id of the shop

    enum State {
        SHOP_SELECT_STATE_SHOW = 0,
        SHOP_SELECT_STATE_CURSOR = 1,
        SHOP_SELECT_STATE_INPUT = 2,
        SHOP_SELECT_STATE_CLOSING = 3,
        SHOP_SELECT_STATE_CLOSED = 4
    };
};

// Select-shop singleton pointer (.sbss) cleared by Term.

#include "kyoshin/cf/CfGameManagerData.hpp"

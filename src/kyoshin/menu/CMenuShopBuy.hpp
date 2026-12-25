#pragma once

#include "kyoshin/CItemBoxLine.hpp"

#include <types.h>
#include <monolib/work/CProcess.hpp>
#include <monolib/scn/IScnRender.hpp>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

class CScn;

// The menu for buying in a shop.
class CMenuShopBuy : public IUICf, public IScnRender {
public:
    CMenuShopBuy(CScn* scene, u32 pageId);
    virtual ~CMenuShopBuy();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    void beginOpen();
    void waitOpen();
    void handleInput();
    void markClosing();

    static CMenuShopBuy* create(CProcess* parent, CScn* scene, u32 pageId);
    static bool isCreated();
    static CMenuShopBuy* sInstance;

    CScn* mScene;               // 0x5C: owning scene
    u32 mPageId;               // 0x60 (name-guess)
    CBgTex mBgTex;              // 0x64
    CTitleAHelp mTitleAHelp;    // 0x84
    CItemBoxLine mItemBoxLine;  // 0xBC
    u8 mState;                  // 0x6F8
    f32 mPartySelectWait;       // 0x6FC frames since the party select button was held, up to 10

    enum State { // name-guess
        SHOP_BUY_STATE_BEGIN_OPEN = 0,
        SHOP_BUY_STATE_WAIT_OPEN = 1,
        SHOP_BUY_STATE_HANDLE_INPUT = 2,
        SHOP_BUY_STATE_MARK_CLOSING = 3
    };
};

#include "kyoshin/cf/CfGameManagerData.hpp"

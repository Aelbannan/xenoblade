#pragma once

#include <types.h>
#include "kyoshin/IUICf.hpp"
#include "monolib/scn/IScnRender.hpp"

#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CItemBoxGrid.hpp"

class CProcess;
class CScn;

// The menu for selling in a shop.
class CMenuShopSell : public IUICf, public IScnRender {
public:
    CMenuShopSell(CScn* scene);
    virtual ~CMenuShopSell();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    void cbRenderBefore(CScn* scene);

    static CMenuShopSell* create(CProcess* parent, CScn* scene);
    static bool isCreated();
    static CMenuShopSell* sInstance;

    void beginOpen();
    void waitOpen();
    void handleInput();
    void waitClose();

    CScn* mScene;                    // 0x5C
    CBgTex mBgTex;                   // 0x60
    CTitleAHelp mTitleAHelp;         // 0x80
    CItemBoxGrid mItemBoxGrid;       // 0xB8
    u8 mState;                       // 0x4AC4

    enum State {
        SHOP_SELL_STATE_LOADING = 0,
        SHOP_SELL_STATE_OPENING = 1,
        SHOP_SELL_STATE_INPUT = 2,
        SHOP_SELL_STATE_CLOSING = 3
    };
};


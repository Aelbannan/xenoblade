#pragma once

#include "kyoshin/IUICf.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CSkipTimer.hpp"
#include "monolib/scn/IScnRender.hpp"
#include <types.h>

// The menu that changes the time of day; CSkipTimer does the work.
class CMenuSkipTimer : public IUICf, public IScnRender {
public:
    CMenuSkipTimer(CScn* scene);
    virtual ~CMenuSkipTimer();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void beginOpen();
    void waitOpen();
    void handleInput();
    void waitClose();

    static bool isCreated();

    static CMenuSkipTimer* create(CProcess* registParent, CScn* scene);
    static CMenuSkipTimer* sInstance;

    enum State {
        STATE_LOADING = 0,
        STATE_OPENING = 1,
        STATE_INPUT = 2,
        STATE_CLOSING = 3,
        STATE_CLOSED = 4
    };

    CScn* mScene;             // 0x5C
    CBgTex mBgTex;            // 0x60
    CTitleAHelp mTitleAHelp;  // 0x80
    CSkipTimer mSkipTimer;    // 0xB8
    u8 mState;                // 0x150
};

#include "kyoshin/cf/CfGameManagerData.hpp"


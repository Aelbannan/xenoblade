#pragma once

#include <types.h>
#include "kyoshin/MenuUtil.hpp"

#include <nw4r/lyt.h>

#include <monolib/scn/IScnRender.hpp>
#include <monolib/work/CProcess.hpp>
#include "kyoshin/IUICf.hpp"

#include "kyoshin/CPlayAwardList.hpp"

#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"

class CScn;

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// Award menu: background, title bar and the list of awards.
class CMenuPlayAward : public IUICf, public IScnRender {
public:
    CMenuPlayAward(CScn* scene);
    virtual ~CMenuPlayAward();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    void beginOpen();
    void waitOpen();
    void handleInput();
    void waitClose();

    static CMenuPlayAward* create(CProcess* parent, CScn* scene);
    static bool isCreated();
    static CMenuPlayAward* sInstance;

    CScn* mScene;
    CBgTex mBgTex;
    CTitleAHelp mTitleAHelp;
    CPlayAwardList mPlayAwardList;
    f32 mTimer; // 0x115C frames in the input phase, up to 10
    // mState (name-guess): CLOSED when the button for the main menu was pressed
    enum State {
        STATE_LOADING = 0,
        STATE_OPENING = 1,
        STATE_INPUT = 2,
        STATE_CLOSING = 3,
        STATE_CLOSED = 4
    };

    u8 mState; // 0x1160 a State
};

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/KyoshinHeap.hpp"

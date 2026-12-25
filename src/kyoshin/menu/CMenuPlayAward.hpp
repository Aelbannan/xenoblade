#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"

#include <nw4r/lyt.h>

#include <monolib/scn/IScnRender.hpp>
#include <monolib/work/CProcess.hpp>
#include "kyoshin/IUICf.hpp"

#include "kyoshin/CPlayAwardList.hpp"

#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

class CScn;

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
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

    void showHelp();
    void advancePhase();
    void handleInput();
    void markClosing();

    static CMenuPlayAward* create(CProcess* parent, CScn* scene);
    static u32 isCreated();
    static CMenuPlayAward* sInstance;

    CScn* mScene;
    CBgTex mBgTex;
    CTitleAHelp mTitleAHelp;
    CPlayAwardList mPlayAwardList;
    f32 mPhaseTimer; // 0x115C frames in the input phase, up to 10
    // mPhaseState (name-guess): CLOSED when the button for the main menu was pressed
    enum State {
        STATE_LOADING = 0,
        STATE_OPENING = 1,
        STATE_SELECT = 2,
        STATE_CLOSING = 3,
        STATE_CLOSED = 4
    };

    u8 mPhaseState; // 0x1160 a State
};

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"

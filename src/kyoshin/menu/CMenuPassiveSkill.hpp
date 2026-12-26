#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CPassiveSkill.hpp"
#include <nw4r/lyt.h>

class CScn;
class CMenuPassiveSkill;

// The passive skill menu.
class CMenuPassiveSkill : public IUICf, public IScnRender {
public:
    CMenuPassiveSkill(CScn* scene);
    virtual ~CMenuPassiveSkill();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuPassiveSkill* create(CProcess* parent, CScn* scene);
    static bool isCreated();

    void pollReady();
    void update();
    void dispatchInput();
    void markClosing();
    void cancel();
    void trySwitchPage();
    void exitMenus();
    static CMenuPassiveSkill* sInstance;

    /* 0x5C */ CScn* mScnRef;            // owning scene (addRenderCB / removeRenderCB target)
    /* 0x60 */ CBgTex mBgTex;
    /* 0x80 */ CTitleAHelp mTitleAHelp;
    /* 0xB8 */ UI::CPassiveSkill mPassiveSkill;
    u8 mState;                  // 0x2AC step of Move, 0 to 4
    u8 _pad2AD[3];            // 0x2AD..0x2AF
    f32 mIdleTimer;             // 0x2B0 - idle timer, seeded with 0.0f, ticked +1.0f/frame clamped at 10.0f

    enum State {
        PASSIVE_SKILL_MENU_STATE_POLL_READY = 0,
        PASSIVE_SKILL_MENU_STATE_UPDATE = 1,
        PASSIVE_SKILL_MENU_STATE_INPUT = 2,
        PASSIVE_SKILL_MENU_STATE_SET_READY = 3,
        PASSIVE_SKILL_MENU_STATE_CLOSED = 4
    };
};

#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// mIdleTimer is seeded with 0.0f by the constructor.

#include "kyoshin/cf/CtrlRemoteApi.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

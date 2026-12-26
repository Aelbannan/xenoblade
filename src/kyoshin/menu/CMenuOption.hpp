#pragma once

#include <types.h>
#include <monolib/scn/IScnRender.hpp>
#include <monolib/work/CProcess.hpp>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/COption.hpp"

// The menu for the settings.
class CMenuOption : public IUICf, public IScnRender {
public:
    CMenuOption(CScn* scene, u32 kind);
    virtual ~CMenuOption();

    // CProcess overrides
    virtual void Init();
    virtual void Term();
    virtual void Move();

    virtual void cbRenderBefore(CScn* scene);

    static CMenuOption* create(CProcess* registParent, CScn* scene, u32 kind);
    static bool isCreated();
    static CMenuOption* sInstance;

private:
    // The steps of Move.
    void advanceOptionPhase1();
    void advanceOptionPhase2();
    void handleOptionInput();
    void flagOptionPhase1();

public:

    CScn* mScene;  // 0x5C
    CBgTex mBgTex;                // 0x60
    CTitleAHelp mTitleAHelp;      // 0x80
    COption mOption;              // 0xB8
    u8 mState;                    // 0x1BC
    u8 mOptionKind;                      // 0x1BD

    enum State {
        MENU_OPTION_STATE_ADVANCE_PHASE1 = 0,
        MENU_OPTION_STATE_ADVANCE_PHASE2 = 1,
        MENU_OPTION_STATE_INPUT = 2,
        MENU_OPTION_STATE_FLAG_PHASE1 = 3,
        MENU_OPTION_STATE_CLOSED = 4
    };
};

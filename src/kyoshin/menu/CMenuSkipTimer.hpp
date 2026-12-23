#pragma once

#include "kyoshin/IUICf.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CSkipTimer.hpp"
#include "monolib/scn/IScnRender.hpp"
#include <types.h>


// Skip-timer widget shown during cutscene skipping.
// IUICf task base (0x00-0x57), the IScnRender render-callback subobject at
// +0x58, then the embedded widgets.
class CMenuSkipTimer : public IUICf, public IScnRender {
public:
    CMenuSkipTimer(CProcess* parent);
    virtual ~CMenuSkipTimer();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void Phase0Init();
    void Phase1Mark2();
    void Phase2PollPad();
    void Phase3Handle();

    static CMenuSkipTimer* create(CProcess* registParent, CProcess* parent);
    static CMenuSkipTimer* sInstance;

    // --- member fields ---
    CProcess* mParentRef;          // 0x5C - scn/parent reference (removeRenderCB target)
    CBgTex mBgTex;                 // 0x60
    CTitleAHelp mTitleAHelp;       // 0x80
    CSkipTimer mTimerData;         // 0xB8
    u8 mFlag3;                     // 0x150

    enum State {
        SKIP_TIMER_STATE_PHASE0_INIT = 0,
        SKIP_TIMER_STATE_PHASE1_MARK2 = 1,
        SKIP_TIMER_STATE_PHASE2_POLL_PAD = 2,
        SKIP_TIMER_STATE_PHASE3_HANDLE = 3,
        SKIP_TIMER_STATE_CLOSED = 4
    };
};

// Global mode bitfield defined in kyoshin/CUICfManager.cpp (.sbss).
#include "kyoshin/cf/CfGameManagerData.hpp"


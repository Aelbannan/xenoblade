#pragma once

#include <types.h>
#include "kyoshin/IUICf.hpp"
#include "kyoshin/CTutorial.hpp"
#include "kyoshin/CTitleAHelp.hpp"

#include "monolib/scn/IScnRender.hpp"

// The screen that shows one tutorial.
class CMenuTutorial : public IUICf, public IScnRender {
public:
    CMenuTutorial(CScn* scene, u32 type);
    virtual ~CMenuTutorial();

    // Opens the screen; null when it is open already.
    static CMenuTutorial* create(CProcess* owner, CScn* scene, u32 type);

    // CProcess overrides (Draw is inherited from CTTask<IUICf>)
    virtual void Init();
    virtual void Term();
    virtual void Move();
    void cbRenderBefore(CScn* scene);

    void handlePhase0();
    void handlePhase1();
    void handlePhase2();
    void markClosing();

    CScn* mScene;  // 0x5C
    CTutorial mTutorial;             // 0x60: tutorial widget
    CTitleAHelp mTitleAHelp;         // 0xB4: title/help bar
    u8 mIsInitialised;               // 0xEC: initialisation flag
    u8 mType;                        // 0xED: tutorial type
    u8 mSomething;                   // 0xEE
    u8 _padEF;                       // 0xEF
    u32 mSavedInputFlags;            // 0xF0: input flags snapshot at construction

    enum State {
        MENU_TUTORIAL_STATE_PHASE0 = 0,
        MENU_TUTORIAL_STATE_PHASE1 = 1,
        MENU_TUTORIAL_STATE_PHASE2 = 2,
        MENU_TUTORIAL_STATE_PHASE3 = 3
    };

    static bool isCreated();
    static CMenuTutorial* sInstance;
};

#pragma once

#include <types.h>
#include "kyoshin/IUICf.hpp"
#include "kyoshin/CTutorial.hpp"
#include "kyoshin/CTitleAHelp.hpp"

#include "monolib/scn/IScnRender.hpp"

// The screen that shows one tutorial.
class CMenuTutorial : public IUICf, public IScnRender {
public:
    CMenuTutorial(CScn* scene, u32 tutorialId);
    virtual ~CMenuTutorial();

    // Opens the screen; null when it is open already.
    static CMenuTutorial* create(CProcess* owner, CScn* scene, u32 tutorialId);

    // CProcess overrides (Draw is inherited from CTTask<IUICf>)
    virtual void Init();
    virtual void Term();
    virtual void Move();
    void cbRenderBefore(CScn* scene);

    // The steps of Move.
    void beginOpen();
    void waitOpen();
    void handleInput();
    void waitClose();

    CScn* mScene;  // 0x5C
    CTutorial mTutorial;             // 0x60: tutorial widget
    CTitleAHelp mTitleAHelp;         // 0xB4: title/help bar
    u8 mState;                       // 0xEC a State
    u8 mTutorialId;                  // 0xED row of MNU_ttrl
    u8 mTimeWasStopped;              // 0xEE time stood still before the screen opened
    u8 _padEF;                       // 0xEF
    u32 mSavedInputFlags;            // 0xF0 the buttons that were enabled before

    enum State {
        MENU_TUTORIAL_STATE_LOADING = 0,
        MENU_TUTORIAL_STATE_OPENING = 1,
        MENU_TUTORIAL_STATE_INPUT = 2,
        MENU_TUTORIAL_STATE_CLOSING = 3
    };

    static bool isCreated();
    static CMenuTutorial* sInstance;
};

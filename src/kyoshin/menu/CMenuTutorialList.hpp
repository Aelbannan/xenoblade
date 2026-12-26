#pragma once

#include <types.h>
#include <monolib/work/CProcess.hpp>
#include <monolib/scn/IScnRender.hpp>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTutorial.hpp"
#include "kyoshin/CTutorialList.hpp"

class CScn;

// The list of the tutorials to read again.
class CMenuTutorialList : public IUICf, public IScnRender {
public:
    CMenuTutorialList(CScn* scene, u16 tutorialId);
    virtual ~CMenuTutorialList();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    // The steps of Move, for the list and for the tutorial opened from it.
    void beginOpen();
    void waitOpen();
    void handleInput();
    void waitClose();
    void openTutorial();
    void waitTutorialOpen();
    void handleTutorialInput();
    void waitTutorialClose();

    static CMenuTutorialList* create(CProcess* parent, CScn* scene, u16 tutorialId);
    static bool isCreated();
    static CMenuTutorialList* sInstance;

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CBgTex mBgTex;                            // size 0x20
    /* 0x80 */ CTitleAHelp mTitleAHelp;                  // size 0x38
    /* 0xB8 */ CTutorialList mTutorialList;                      // size 0x288
    /* 0x340 */ CTutorial mTutorial;                     // size 0x54
    /* 0x394 */ f32 mTimer; // frames of input, up to 10; not used
    /* 0x398 */ u8 mState; // a State
    /* 0x39A */ u16 mTutorialId; // the tutorial the cursor starts on. name-guess

    enum State {
        MENU_TUTORIAL_LIST_STATE_LOADING = 0,
        MENU_TUTORIAL_LIST_STATE_OPENING = 1,
        MENU_TUTORIAL_LIST_STATE_INPUT = 2,
        MENU_TUTORIAL_LIST_STATE_CLOSING = 3,
        MENU_TUTORIAL_LIST_STATE_TUTORIAL_LOADING = 4,
        MENU_TUTORIAL_LIST_STATE_TUTORIAL_OPENING = 5,
        MENU_TUTORIAL_LIST_STATE_TUTORIAL_INPUT = 6,
        MENU_TUTORIAL_LIST_STATE_TUTORIAL_CLOSING = 7
    };
}; // size: 0x39C

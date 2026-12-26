#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CTitle.hpp"

class CProcess;

// The title screen.
class CMenuTitle : public CTTask<CMenuTitle>, public IWorkEvent, public IScnRender {
public:
    CMenuTitle(CScn* scene, ITitleMenu* action);
    virtual ~CMenuTitle();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    // Only one title menu exists at a time; returns null when one is already
    // running, otherwise the new instance (also stored in sInstance).
    static CMenuTitle* create(CProcess* parent, CScn* scene, ITitleMenu* action);

    static CMenuTitle* sInstance;

    // Driven by CTaskGame while the title menu is up.
    // Off while another menu is open: neither drawn nor steered. name-guess
    void setActive(u8 active) { mActive = active; }
    void setInputLock(u8 lock) { mInputLock = lock; }

private:
    // The steps of Move.
    void stepInit();
    void stepLoading();
    void stepOpen();
    void stepOpening();
    void stepAnyKey();
    void stepOpeningMenu();
    void stepSelect();
    void stepClosingMenu();
    void stepDeciding();
    void stepDecided();

    typedef void (CMenuTitle::*StateFunc)();
    static StateFunc sStateFuncs[10];

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CTitle mTitle;
    // mState (name-guess): index into sStateFuncs
    enum State {
        STATE_INIT = 0,
        STATE_LOADING = 1,
        STATE_OPEN = 2,
        STATE_OPENING = 3,
        STATE_ANY_KEY = 4,
        STATE_OPENING_MENU = 5,
        STATE_SELECT = 6,
        STATE_CLOSING_MENU = 7,
        STATE_DECIDING = 8,
        STATE_DECIDED = 9
    };

    /* 0xE8 */ u8 mState;       // a State
    /* 0xE9 */ u8 mActive;      // drawn, and takes input
    /* 0xEA */ u8 mInputLock;   // no input while it is not 0
    /* 0xEC */ f32 mIdleFrames; // since the menu has opened, 10 at most
}; // size: 0xF0


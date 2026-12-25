#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CSaveLoad.hpp"

class CProcess;

// Menu save/load screen process (IUICf task + IScnRender render callback).
class CMenuSave : public IUICf, public IScnRender {
public:
    CMenuSave(CScn* scene, bool arg208, bool arg209, bool arg20A);
    virtual ~CMenuSave();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

private:
    // Phase helpers dispatched by Move() on mState.
    void openSaveMenu();
    void advanceSaveMenuPhase();
    void handleSaveMenuInput();
    void flagSaveMenuReady();

public:

    // Only one save menu exists at a time (subsequent calls return NULL).
    static CMenuSave* create(CProcess* parent, CScn* scene, bool arg208,
                             bool arg209, bool arg20A);

    static u32 isCreated();
    static CMenuSave* sInstance;

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CBgTex mBgTex;
    /* 0x80 */ CTitleAHelp mTitleAHelp;
    /* 0xB8 */ CSaveLoad mSaveLoad;
    /* 0x208 */ bool mIsLoad; // opened to load, not to save
    /* 0x209 */ bool mCantCancel; // the button that leaves the main menu does nothing (name-guess)
    /* 0x20A */ bool mSetsPresentation; // sets the presentation flag while it is open (name-guess)
    /* 0x20B */ u8 mState; // a State

    enum State {
        MENU_SAVE_STATE_OPEN = 0,
        MENU_SAVE_STATE_ADVANCE = 1,
        MENU_SAVE_STATE_INPUT = 2,
        MENU_SAVE_STATE_FLAG_READY = 3,
        MENU_SAVE_STATE_CLOSED = 4
    };
}; // size: 0x20C

// True while the save menu singleton exists (CMenuSave.cpp).

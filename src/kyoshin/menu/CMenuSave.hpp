#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CSaveLoad.hpp"

class CProcess;

// The save and load screen.
class CMenuSave : public IUICf, public IScnRender {
public:
    CMenuSave(CScn* scene, bool isLoad, bool isEventSave, bool stopsTime);
    virtual ~CMenuSave();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

private:
    // The steps of Move.
    void beginOpen();
    void waitOpen();
    void handleInput();
    void waitClose();

public:
    // nullptr when the screen is open already.
    static CMenuSave* create(CProcess* parent, CScn* scene, bool isLoad,
                             bool isEventSave, bool stopsTime);

    static bool isCreated();
    static CMenuSave* sInstance;

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CBgTex mBgTex;
    /* 0x80 */ CTitleAHelp mTitleAHelp;
    /* 0xB8 */ CSaveLoad mSaveLoad;
    /* 0x208 */ bool mIsLoad; // opened to load, not to save
    /* 0x209 */ bool mIsEventSave; // name-guess, see NandSaveSlot; not opened from the main menu
    /* 0x20A */ bool mStopsTime; // time stands still while it is open
    /* 0x20B */ u8 mState; // a State

    enum State {
        MENU_SAVE_STATE_LOADING = 0,
        MENU_SAVE_STATE_OPENING = 1,
        MENU_SAVE_STATE_INPUT = 2,
        MENU_SAVE_STATE_CLOSING = 3,
        MENU_SAVE_STATE_CLOSED = 4
    };
}; // size: 0x20C


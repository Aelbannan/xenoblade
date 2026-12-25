#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/makecrystal/CMakeCrystalWinClass.hpp"

class CScn;

// Main menu UI for the crystal crafting system.
// Common IUICf task base at 0x00; IScnRender subobject at 0x58 (requires this-adjusting thunks).
class CMenuMakeCrystal : public IUICf, public IScnRender {
public:
    CMenuMakeCrystal(CScn* scene);
    virtual ~CMenuMakeCrystal();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuMakeCrystal* create(CProcess* parent, CScn* scene);
    void MakeCrystalInitWin(); // builds the crystal window once the background texture is loaded

    static bool isCreated();
    static CScn* getScene(); // scene of the crystal window
    static CMenuMakeCrystal* sInstance;

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CBgTex mBgTex;
    /* 0x80 */ CMakeCrystalWin mCrystalWin;
    /* 0x43E4 */ u8 mState; // a State
    /* 0x43E5 */ u8 mEtherMakeTutorial; // the player has seen the tutorial

    // name-guess
    enum State {
        MENU_MAKE_CRYSTAL_LOAD = 0, // waits for the background, then builds the window
        MENU_MAKE_CRYSTAL_BUILT = 1,
        MENU_MAKE_CRYSTAL_RUN = 2,
        MENU_MAKE_CRYSTAL_END = 3
    };
}; // size: 0x43E8


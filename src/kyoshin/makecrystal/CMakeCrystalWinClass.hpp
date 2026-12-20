#pragma once

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CLoad.hpp"
#include "kyoshin/makecrystal/CMCCrystalBox.hpp"
#include "kyoshin/makecrystal/CModelDispMakeCrystal.hpp"

class CScn;
class CWorkThread;

// Main crystal-crafting window. Sub-objects: a title-help banner
// (CTitleAHelp) at +0x18, the crystal model display at +0x50, the crystal box
// list (CMCCrystalBox) at +0x2E28, the loading overlay (CLoad) at +0x4330,
// then two state bytes. IWorkEvent is the primary base; IScnRender (+0x04)
// carries the cbRenderBefore render callback.
class CMakeCrystalWin : public IWorkEvent, public IScnRender {
public:
    CMakeCrystalWin(u32 arg4, u32 arg5);
    virtual ~CMakeCrystalWin();
    virtual void cbRenderBefore(CScn* scene);

    /* 0x08 */ u32 field_08;            // ctor arg 1
    /* 0x0C */ u32 field_0C;            // ctor arg 2
    /* 0x10 */ CScn* mScene;            // owning scene (0 until assigned)
    /* 0x14 */ CWorkThread* mThread;    // child work thread (0 until assigned)
    /* 0x18 */ CTitleAHelp mTitleAHelp;             // sizeof 0x38
    /* 0x50 */ CModelDispMakeCrystal mModelDisp;    // sizeof 0x2DD8
    /* 0x2E28 */ CMCCrystalBox mCrystalBox;         // sizeof 0x1508
    /* 0x4330 */ CLoad mLoad;                       // sizeof 0x30
    /* 0x4360 */ u8 field_4360;
    /* 0x4361 */ u8 field_4361;

    enum State {
        MAKE_CRYSTAL_STATE_DISMISS = 0,
        MAKE_CRYSTAL_STATE_IDLE = 1,
        MAKE_CRYSTAL_STATE_BOX_SELECT = 2,
        MAKE_CRYSTAL_STATE_FLAG4361 = 3,
        MAKE_CRYSTAL_STATE_BANNER_CLOSE = 4,
        MAKE_CRYSTAL_STATE_BOX_CHARGE = 5,
        MAKE_CRYSTAL_STATE_BANNER_REOPEN = 6,
        MAKE_CRYSTAL_STATE_MODEL_SHOW = 7,
        MAKE_CRYSTAL_STATE_MODEL_READY = 8,
        MAKE_CRYSTAL_STATE_CHARGE_START = 9,
        MAKE_CRYSTAL_STATE_CHARGE_A = 10,
        MAKE_CRYSTAL_STATE_CHARGE_B = 11
    };

    int mkCrystalIsBusyState();
    void mkCrystalBuildWin();
    void mkCrystalTeardown();
    void mkCrystalTick();
    u32 mkCrystalGetFlag4361();
    u32 mkCrystalGetWord10();
    void mkCrystalDismissToState1();
    void mkCrystalToState2Idle();
    void mkCrystalToState3Box();
    void mkCrystalSetFlag4361();
    void mkCrystalToState5Banner();
    void mkCrystalToState6Box();
    void mkCrystalToState2Banner();
    void mkCrystalToState8Box();
    void mkCrystalToState9Ready();
    void mkCrystalToStateAReady();
    void mkCrystalToStateBCharge();
    void mkCrystalRebuildOnChargeC();
};

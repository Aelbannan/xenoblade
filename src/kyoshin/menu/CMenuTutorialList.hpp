#pragma once

#include <types.h>
#include <monolib/work/CProcess.hpp>
#include <monolib/scn/IScnRender.hpp>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTutorial.hpp"
#include "kyoshin/CTutorialList.hpp"

// Forward declaration: the owning scene (CScn.hpp pulls broken monolib
// umbrella headers; keep the pointer opaque, same scheme as CMenuCollepedia).
class CScn;

/**
 * Tutorial list menu widget.
 *
 * Retail layout (ctor 802AE4E8): IUICf base (CProcess + 0x54/0x55 flags) at 0x00,
 * IScnRender subobject at 0x58, members from 0x5C.
 */
class CMenuTutorialList : public IUICf, public IScnRender {
public:
    CMenuTutorialList(CScn* scene, u16 choice);
    virtual ~CMenuTutorialList();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    void PhaseOpenList();
    void PhaseAdvance();
    void PhaseConfirm();
    void PhaseClose();
    void PhaseOpenSeq();
    void PhaseTurnPage();
    void PhaseHandleInput();
    void PhaseIntroDone();

    static CMenuTutorialList* create(CProcess* parent, CScn* scene, u16 choice);
    static u32 isCreated();
    static CMenuTutorialList* sInstance;

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CBgTex mBgTex;                            // size 0x20
    /* 0x80 */ CTitleAHelp mTitleAHelp;                  // size 0x38
    /* 0xB8 */ CTutorialList mTutorialList;                      // size 0x288
    /* 0x340 */ CTutorial mTutorial;                     // size 0x54
    /* 0x394 */ f32 mTimer;
    /* 0x398 */ u8 mFlag;   // phase state machine byte (Move)
    /* 0x39A */ u16 mChoice;

    enum TutorialListPhase {
        TUTORIAL_LIST_PHASE_OPEN_LIST = 0,
        TUTORIAL_LIST_PHASE_ADVANCE = 1,
        TUTORIAL_LIST_PHASE_CONFIRM = 2,
        TUTORIAL_LIST_PHASE_CLOSE = 3,
        TUTORIAL_LIST_PHASE_OPEN_SEQ = 4,
        TUTORIAL_LIST_PHASE_TURN_PAGE = 5,
        TUTORIAL_LIST_PHASE_HANDLE_INPUT = 6,
        TUTORIAL_LIST_PHASE_INTRO_DONE = 7
    };
}; // size: 0x39C

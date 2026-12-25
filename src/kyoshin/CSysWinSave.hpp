#pragma once

#include <types.h>
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/IUIWindow.hpp"

#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// A window with a question and two answers, for the save menu.
class CSysWinSave : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    enum State {
        SYS_WIN_SAVE_STATE_INIT = 0,
        SYS_WIN_SAVE_STATE_WAIT_ACTIVE = 1,
        SYS_WIN_SAVE_STATE_INPUT = 2,
        SYS_WIN_SAVE_STATE_CLOSING = 3
    };

    CSysWinSave(CScn* scene)
        : mScene(scene), mMemRegion(), mSysWin(0), mCur18(NULL), mFlagDC(SYS_WIN_SAVE_STATE_INIT), mFlagDD(0) {}
    virtual ~CSysWinSave();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CSysWinSave* create(CProcess* registerParent, CScn* scene);
    static u32 isCreated();
    static CSysWinSave* sInstance;

    void HandleInput();

    CScn* mScene;                  // 0x74 owning scene
    CLayoutRegion mMemRegion;  // 0x78
    CSysWin mSysWin;               // 0x88
    CCur18 mCur18;                 // 0xC4
    u8  mFlagDC;                   // 0xDC
    s8  mFlagDD;                   // 0xDD signed flag (cf load/release toggle)
};

// name-guess: returns 0 when the window is already open.

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CUICfManager.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"


#pragma once

#include <types.h>
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// A window with a message.
class CSystemWindow : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CSystemWindow(CScn* scene, u32 opt, const char* str1, const char* str2);
    virtual ~CSystemWindow();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CSystemWindow* create(CProcess* parent, CScn* scene, u32 opt, const char* str1, const char* str2);
    static CSystemWindow* getInstance();

    CScn* mScene;            // 0x74 owning scene
    CSysWin mSysWin;         // 0x78
    u8    mState;            // 0xB4 (Move state machine)
    u8    mSysWinKind;       // 0xB5 CSysWin kind (ctor opt, passed to CSysWin(kind) in Init)
    char  mStr1[0x100];      // 0xB6
    char  mStr2[0x100];      // 0x1B6
    u8    mWasPresentation;  // 0x2B6 the presentation flag was set before

    enum State {
        SYS_WIN_STATE_WAIT_READY = 0,
        SYS_WIN_STATE_WAIT_ACTIVE = 1,
        SYS_WIN_STATE_WAIT_CONFIRM = 2,
        SYS_WIN_STATE_CLOSING = 3
    };
};

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"


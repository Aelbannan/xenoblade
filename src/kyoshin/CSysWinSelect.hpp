#pragma once

#include <types.h>
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// A window with a question and two answers.
class CSysWinSelect : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CSysWinSelect(CScn* scene, const char* strA, const char* strB, const char* strC);
    virtual ~CSysWinSelect();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    CScn* mScene;      // 0x74 owning scene
    CSysWin mSysWin;   // 0x78
    CCur18 mCur18;     // 0xB4 cursor
    u8  mState;        // 0xCC selection state (0..3)
    u8  mCursorSel;    // 0xCD cursor selection index (1 = default)
    char mStrA[0x80];  // 0xCE first string (a3)
    char mStrB[0x80];  // 0x14E second string (a4)
    char mStrC[0x80];  // 0x1CE third string (a5)
    u8  field_24E;     // 0x24E

    enum State {
        SYS_WIN_SELECT_STATE_WAIT_READY = 0,
        SYS_WIN_SELECT_STATE_WAIT_ACTIVE = 1,
        SYS_WIN_SELECT_STATE_INPUT = 2,
        SYS_WIN_SELECT_STATE_CLOSING = 3
    };
    void handleInput();

    static CSysWinSelect* create(CProcess* parent, CScn* scene, const char* str1, const char* str2,
                                 const char* str3);
};

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"


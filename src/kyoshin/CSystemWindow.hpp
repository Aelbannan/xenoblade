#pragma once

#include "kyoshin/CSystemWindowApi.hpp"
#include <types.h>
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

/*
 * System window process (singleton, created by SysWinCreateSingleton).
 *
 * Real MI class, same base arrangement as its TU-mate CSysWinSelect:
 *   0x00  IUIWindow base (destructor chain ends at CProcess)
 *   0x6C  IWorkEvent base
 *   0x70  IScnRender base (render callback subobject)
 *   0x74  CScn* owning scene
 *   0x78  CSysWin (0x3C)
 *   0xB4  state machine byte, 0xB5 CSysWin kind used by Init
 *   0xB6/0x1B6 two title strings, 0x2B6 presentation flag
 *
 * Retail CSystemWindow.cpp also defines CSysWinSelect (one TU: the
 * @108@/@112@ CSystemWindow adjustor thunks sit after CSysWinSelect's code,
 * and __vt__13CSystemWindow follows __vt__13CSysWinSelect in .data).
 */
class CSystemWindow : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CSystemWindow(CScn* scene, u32 opt, const char* str1, const char* str2);
    virtual ~CSystemWindow();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    CScn* mScene;            // 0x74 owning scene
    CSysWin mSysWin;         // 0x78
    u8    mState;            // 0xB4 (Move state machine)
    u8    mSysWinKind;       // 0xB5 CSysWin kind (ctor opt, passed to CSysWin(kind) in Init)
    char  mStr1[0x100];      // 0xB6
    char  mStr2[0x100];      // 0x1B6
    u8    mFlag2B6;          // 0x2B6

    enum State {
        SYS_WIN_STATE_WAIT_READY = 0,
        SYS_WIN_STATE_WAIT_ACTIVE = 1,
        SYS_WIN_STATE_WAIT_CONFIRM = 2,
        SYS_WIN_STATE_CLOSING = 3
    };
};

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"

// C++-linkage helpers - MWCC mangles these to the retail symbols
// SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo / playUISound__FUl.

// Singleton factory (args forwarded to the CSystemWindow ctor).
extern "C" CSystemWindow* SysWinCreateSingleton(CProcess* parent, CScn* scene, u32 opt,
                             const char* str1, const char* str2);

// Global data imports (MWCC does not mangle global-scope data names).
extern u32 gmPauseFlags;              // cbRenderBefore flag (.sbss)

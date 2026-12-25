#pragma once

#include <types.h>
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/CErrMesEntry.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CTitle.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include <nw4r/math/math_types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

namespace cf { class CfObjectMove; class CfObjectActor; }

class CUIErrMesWin;
extern CUIErrMesWin* spErrMesWin;  // the open window

class CScn;

#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"

// Shows one message of MNU_sysmes until it is confirmed.
class CUIErrMesWin : public CTTask<CUIErrMesWin>, public IWorkEvent, public IScnRender {
public:
    CUIErrMesWin(CScn* scene, u16 msgId, u8 kind);

    virtual ~CUIErrMesWin();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    void stepInit();
    void stepLoading();
    void stepOpen();
    void stepOpening();
    void stepInput();
    void stepClosing();
    void stepRemove();

    // Per-frame handler of each window state (indexed by mState).
    static void (CUIErrMesWin::*sStateFuncs[7])();

    static CUIErrMesWin* create(CProcess* parent, CScn* scene, u16 msgId, u8 kind);

    /* 0x5C */ CScn* mScene;
    /* 0x60 */ CSysWin mSysWin;
    /* 0x9C */ u8 mState;        // State
    /* 0x9D */ u8 _9D;
    /* 0x9E */ u16 mMsgId;       // row of MNU_sysmes
    /* 0xA0 */ u8 mKind;        // CSysWin kind
    // mState. name-guess
    enum State {
        ERR_MES_STATE_INIT = 0,
        ERR_MES_STATE_LOADING = 1,
        ERR_MES_STATE_OPEN = 2,
        ERR_MES_STATE_OPENING = 3,
        ERR_MES_STATE_INPUT = 4,
        ERR_MES_STATE_CLOSING = 5,
        ERR_MES_STATE_REMOVE = 6
    };
};

// Singleton creator. Returns 0 when the window already exists.
// The scene handle is the retail `u32` (JP mangles the parameter as Ul).
// name-guess: modelled on the retail sibling CSysWinScenarioLog::create(CProcess*, u8*)
// and the JP ErrWin_* prefix of this TU's helpers.
class CProcess;

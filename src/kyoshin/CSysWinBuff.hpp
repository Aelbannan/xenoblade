#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"

#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

class CFileHandle;
class CScn;
class CEventFile;
class CSysWinBuff;

#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// A window with a text of the table MNU_buff.
class CSysWinBuff : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CSysWinBuff(CScn* scene, u16 arg)
        : mFileHandle(NULL), mScene(scene), mSysWin(0), mFlagB8(SYS_WIN_BUFF_STATE_WAIT_READY), mArgBA(arg) {
        cf::CfGameManager::setPresentationFlag(true);
        pushMenuDepth();
    }
    virtual ~CSysWinBuff();
    static CSysWinBuff* create(CProcess* registerParent, CScn* scene, u16 arg);

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEventFile);

    static CSysWinBuff* sInstance;

    static CSysWinBuff* getInstance();

    CFileHandle* mFileHandle;  // 0x74 loaded System.arc handle
    CScn* mScene;              // 0x78 owning scene
    CSysWin mSysWin;           // 0x7C
    u8 mFlagB8;                // 0xB8 state flag byte
    u16 mArgBA;                // 0xBA window-kind argument (u16)

    enum BuffState {
        SYS_WIN_BUFF_STATE_WAIT_READY = 0,
        SYS_WIN_BUFF_STATE_WAIT_ACTIVE = 1,
        SYS_WIN_BUFF_STATE_WAIT_CONFIRM = 2,
        SYS_WIN_BUFF_STATE_CLOSING = 3
    };
};

// Both are empty; CBattleManager calls them on a member of CSuddenCommu.
namespace cf { class CfObjectActor; }
void emptyStubB20(u32* state);
void emptyStubB24(u32* state, cf::CfObjectActor* actor);

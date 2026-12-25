#pragma once

#include <types.h>
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

class CProcess;
namespace nw4r {
namespace lyt {
    class Layout;
    class AnimTransform;
    class ArcResourceAccessor;
}
}

// The screen before an affinity talk: it can begin, or it shows what is missing.
class CEventFile;

class CMenuKizunaTalk : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    static CMenuKizunaTalk* create(CProcess* parent, CScn* scene, u32 charId);
    static bool isCreated();
    static CMenuKizunaTalk* sInstance;

    CMenuKizunaTalk(CScn* scene, u32 charId);
    virtual ~CMenuKizunaTalk();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEvent);

    void kickoffWindow();
    void updateWindow();
    void advanceWindow();
    void drivePad();
    void pollReady();
    void checkGate();

    CScn* mScene;                        // 0x74
    CLayoutRegion mMemRegion;        // 0x78
    CFileHandle* mFile1;                 // 0x88
    CFileHandle* mFile2;                 // 0x8C
    nw4r::lyt::ArcResourceAccessor* mArcAccessor;  // 0x90
    nw4r::lyt::AnimTransform* mAnim;     // 0x94
    u32 mCharId;                         // 0x98
    s8 mPage;                            // 0x9C page (0..1 pane index; wraps in CMenuKizunaTalk::drivePad)
    // mMoveState (name-guess)
    enum MoveState {
        MOVE_STATE_INIT = 0,
        MOVE_STATE_LOADING = 1,
        MOVE_STATE_OPENING = 2,
        MOVE_STATE_INPUT = 3,
        MOVE_STATE_CLOSING = 4
    };

    s32 mMoveState;                      // 0xA0 a MoveState
    u8 mWindowState;                     // 0xA4 window state (0..2; set by CMenuKizunaTalk::checkGate)
    u8 _padA5[3];                        // 0xA5 - padding before mCur
    CCur18 mCur;                         // 0xA8
    CSysWin mSysWin;                     // 0xC0 - CSysWin panel storage

    enum WindowState {
        KIZUNA_TALK_WINDOW_STATE_TALK = 0,
        KIZUNA_TALK_WINDOW_STATE_LOAD = 1,
        KIZUNA_TALK_WINDOW_STATE_LEAVE = 2
    };
};

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"

extern BdatHeader* sKizunaBdatTable;

#pragma once

#include <types.h>
#include "nw4r/ut/ut_WideTagProcessor.h"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

struct CTagProcessor;

class CFileHandle;
class CScn;
class CBattleManagerView;

namespace nw4r { namespace lyt {
    class Layout;
    class AnimTransform;
    class ArcResourceAccessor;
    class DrawInfo;
    class Pane;
}}

class CSysWinScenarioLog : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CSysWinScenarioLog(CScn* scene);
    virtual ~CSysWinScenarioLog();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEventFile);

    static CSysWinScenarioLog* create(CProcess* parent, CScn* scene);
    static CSysWinScenarioLog* sInstance;

    // Move state 0: fills the window text/picture and starts the open anim.
    void openContent();

    static CSysWinScenarioLog* getInstance();

    CFileHandle* mArchiveHandle; // 0x74 layout archive
    CFileHandle* mCommonBdatHandle; // 0x78 common bdat file
    // 0x7C
    CLayoutRegion mMemRegion;
    CScn* mScene;              // 0x8C owning scene (ctor param)
    // mState (name-guess)
    enum State {
        STATE_LOADING = 0,
        STATE_OPENING = 1,
        STATE_OPEN = 2,
        STATE_CLOSING = 3
    };

    /* 0x90 */ u8 mState;    // Move() state machine
    u8 _91[3];                 // 0x91-0x93
    CTagProcessor* mpTagProcessor;               // 0x94 name-guess: installed on txt_sysmes01 via SetTagProcessor
    nw4r::lyt::ArcResourceAccessor* mpAccessor;  // 0x98
    /* 0x9c */ nw4r::lyt::Layout* mpLayout;
    /* 0xa0 */ nw4r::lyt::AnimTransform* mpAnim;
};

#include "kyoshin/cf/CBattleManager.hpp"

extern u16  gNandTeardownFlag;          // pause / non-enemy-scene flag
extern u16  gmMapId;          // current area id (driveAwardCounters gate)

// Float thresholds used by pollAwardBattleEnd's player-range check.

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/Award.hpp"

#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"

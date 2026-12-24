#pragma once

#include <types.h>
#include "nw4r/ut/ut_WideTagProcessor.h"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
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

// Render-callback APIs live on the real monolib CScn (monolib/scn/CScn.hpp,
// pulled in by CTaskGame.hpp at the cpp use site) - only a forward decl is
// needed here for the mScene pointer member.

class CSysWinScenarioLog : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CSysWinScenarioLog(CScn* scene);
    virtual ~CSysWinScenarioLog();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEventFile);

    // Move state 0: fills the window text/picture and starts the open anim.
    void openContent();

    CFileHandle* mFileHandle74;  // 0x74 (released by closeFileHandle in Term)
    CFileHandle* mFileHandle78;  // 0x78 (released by closeFileHandle in Term)
    /* 0x7c: UnkClass_8045F564 embedded region (dtor calls ~UnkClass_8045F564) */
    UnkClass_8045F564 mMemRegion;
    CScn* mScene;              // 0x8C owning scene (ctor param)
    /* 0x90 */ u8 mState;    // Move() state machine
    u8 _91[3];                 // 0x91-0x93
    CTagProcessor* mpTagProcessor;               // 0x94 name-guess: installed on txt_sysmes01 via SetTagProcessor
    nw4r::lyt::ArcResourceAccessor* mpAccessor;  // 0x98
    /* 0x9c */ nw4r::lyt::Layout* mpLayout;
    /* 0xa0 */ nw4r::lyt::AnimTransform* mpAnim;
};

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - do not "fix" the mangled forms).
// Relocated from CSysWinScenarioLog.cpp so every TU that uses these symbols
// gets them from this header instead of inline pseudo-import declarations.
// ---------------------------------------------------------------------------

#include "kyoshin/cf/CBattleManager.hpp"
CSysWinScenarioLog* SysWinLog_Create(CProcess* parent, CScn* scene);

extern "C" u16  gNandTeardownFlag;          // pause / non-enemy-scene flag
extern "C" u16  gmGlobalFlag42;          // current area id (SysWinLog_DriveCounters gate)

extern "C" CSysWinScenarioLog* __ct__CSysWinScenarioLog(CSysWinScenarioLog* _this, void* param); // returns this

// Term / ctor imports (retail C-ABI names; the CfGameManager helper is Fv-mangled
// but takes a vestigial bool arg - same convention as isClassicController above).
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).

// C++-linkage helpers (MWCC mangles the plain names to the retail forms
// closeFileHandle__FPP11CFileHandle / releaseArcResourceAccessor__FPQ34nw4r3lyt19ArcResourceAccessor).

// Float thresholds used by SysWinLog_PollBattleEnd's player-range check.

// Scenario-log unit imports (SysWinLog_ScanDeviceOwners / SysWinLog_CheckOpenGate / SysWinLog_BuildLayout /
// CSysWinScenarioLog::openContent / SysWinLog_SweepSlotPressure). Retail-unmangled C-ABI symbols.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"         // message-count lookup
// BdatGetU16Direct / BdatGetPtrDirect return wider-than-u16 values in retail; the
// call sites truncate with an explicit (u16) cast (see CSysWinScenarioLog::openContent).
// BdatGetPtrDirect's third arg is the u16 row key; declared int so call sites
// control the clrlwi with an explicit cast.


// CSysWinScenarioLog::Move helpers.
u32  MenuTutorialIsCreated();
#include "kyoshin/cf/CfGameManagerData.hpp"

// Retail-unmangled scenario-counter entry points defined in code_8028130C:
// their one canonical declaration lives in SysWinLogCounterApi.hpp.
#include "kyoshin/code_8028130C.hpp"

// Bottom-of-file helper definitions
// here so callers below emit a direct `bl` to the retail symbol instead of an
// inline body at each call site (retail calls them out-of-line).
extern "C" u32 SysWinLog_BumpEventValue(u32 id, u32 amount);
extern "C" void SysWinLog_QueueEvent(u32 id);
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"

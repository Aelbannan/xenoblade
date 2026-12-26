#pragma once

#include <types.h>
#include "nw4r/ut/ut_WideTagProcessor.h"
#include "kyoshin/MenuUtil.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

struct CTagProcessor;

class CFileHandle;
class CScn;

namespace nw4r { namespace lyt {
    class Layout;
    class AnimTransform;
    class ArcResourceAccessor;
}}

// A window with a text for the present point of the story.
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

    // Sets the texts and the picture of the window and opens it.
    void openContent();

    static CSysWinScenarioLog* getInstance();

    CFileHandle* mArchiveHandle; // 0x74 layout archive
    CFileHandle* mCommonBdatHandle; // 0x78 bdat_menu_slog.bin
    CLayoutRegion mMemRegion;  // 0x7C
    CScn* mScene;              // 0x8C owning scene
    // name-guess
    enum State {
        STATE_LOADING = 0,
        STATE_OPENING = 1,
        STATE_OPEN = 2,
        STATE_CLOSING = 3
    };

    /* 0x90 */ u8 mState;    // a State
    u8 pad_91[3];              // 0x91-0x93
    CTagProcessor* mpTagProcessor;               // 0x94 name-guess: for the text "txt_sysmes01"
    nw4r::lyt::ArcResourceAccessor* mpAccessor;  // 0x98
    /* 0x9c */ nw4r::lyt::Layout* mpLayout;
    /* 0xa0 */ nw4r::lyt::AnimTransform* mpAnim;
};

#pragma once
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"

#include "monolib/work/CProcess.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

namespace nw4r {
namespace lyt {
class Layout;
class AnimTransform;
class ArcResourceAccessor;
}
}
class CEventFile;
class CScn;

// Tells that the party has changed.
class CMenuPTChangeNotice : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CMenuPTChangeNotice(CScn* scene);
    virtual ~CMenuPTChangeNotice();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEvent);

    void moveOpen();
    void moveWait();
    void moveClose();

    static bool isCreated();

    static CMenuPTChangeNotice* create(CProcess* parent, CScn* scene);
    static CMenuPTChangeNotice* sInstance;

    CLayoutRegion mMemRegion;               // 0x74
    CScn* mScene;                               // 0x84
    CFileHandle* mFileHandle;                   // 0x88
    nw4r::lyt::ArcResourceAccessor* mAccessor;  // 0x8C
    nw4r::lyt::Layout* mLayout;               // 0x90
    nw4r::lyt::AnimTransform* mAnimIn;          // 0x94
    u8 mState;                                  // 0x98
    u8 mOpenPTMenu;                             // 0x99

    enum State {
        PT_NOTICE_STATE_START = 0,
        PT_NOTICE_STATE_OPENING = 1,
        PT_NOTICE_STATE_WAITING = 2,
        PT_NOTICE_STATE_CLOSING = 3
    };
};

extern const char* sPtChangeNoticeArcPath;


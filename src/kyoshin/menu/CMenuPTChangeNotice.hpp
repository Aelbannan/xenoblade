#pragma once
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"

#include "monolib/work/CProcess.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

namespace nw4r {
namespace lyt {
class Layout;
class AnimTransform;
class ArcResourceAccessor;
}
}
class CEventFile;
class CScn;

/*
 * Party-member change notice screen (size 0x9C).
 *
 * Real MI class, from the retail composite vtable __vt__19CMenuPTChangeNotice
 * (0x80538888): IUIWindow at +0x00, IWorkEvent at +0x6C and IScnRender at
 * +0x70. The +0x24 / +0xAC sub-vtables, the 0x3C base list, the weak RTTI
 * record and the "CMenuPTChangeNotice" type-name string are compiler output,
 * as are the +0x6C / +0x70 adjusting thunks. OnFileEvent is the only class in
 * this family that overrides an IWorkEvent slot, which is why its vtable is
 * one word longer (0xC4) than its siblings'.
 *
 *   0x00  IUIWindow base (CProcess header, Move/Draw ptmf hooks, layout/state
 *         fields at +0x54..+0x68; mField64 is the close request)
 *   0x6C  IWorkEvent base (async arc load completion)
 *   0x70  IScnRender base (render callback registered with the scene)
 *   0x74  mMemRegion  - MEM2 region the layout is built in
 *   0x84  mScene      - owning scene (addRenderCB target, ctor arg)
 *   0x88  mFileHandle - CDeviceFile::readFile result
 *   0x8C  mAccessor   - arc resource accessor for the loaded arc
 *   0x90  mLayout90   - notice layout built from the arc
 *   0x94  mAnim94     - in animation
 *   0x98  mState      - 0 start, 1 opening, 2 waiting for input, 3 closing
 *   0x99  mOpenPTMenu - closed by "open party menu": skip the field restore
 */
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

    static CMenuPTChangeNotice* sInstance;

    UnkClass_8045F564 mMemRegion;               // 0x74
    CScn* mScene;                               // 0x84
    CFileHandle* mFileHandle;                   // 0x88
    nw4r::lyt::ArcResourceAccessor* mAccessor;  // 0x8C
    nw4r::lyt::Layout* mLayout90;               // 0x90
    nw4r::lyt::AnimTransform* mAnim94;          // 0x94
    u8 mState;                                  // 0x98
    u8 mOpenPTMenu;                             // 0x99

    enum State {
        PT_NOTICE_STATE_START = 0,
        PT_NOTICE_STATE_OPENING = 1,
        PT_NOTICE_STATE_WAITING = 2,
        PT_NOTICE_STATE_CLOSING = 3
    };
}; // size: 0x9C

extern "C" CMenuPTChangeNotice* PTNotice_Create_3B9C(CProcess* parent, CScn* scene);
u32 PTNotice_IsActive_3C10();

// Arc path of the notice layout (.sdata pointer to the .rodata literal).
extern const char* sPtChangeNoticeArcPath;


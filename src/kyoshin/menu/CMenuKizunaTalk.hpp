#pragma once

#include <types.h>
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

class CProcess;
namespace nw4r {
namespace lyt {
    class Layout;
    class AnimTransform;
    class ArcResourceAccessor;
}
}

// Layout vtable view: MWCC inserts an offset-to-top + RTTI prefix (2 entries)
// so the first declared virtual sits at vtable + 0x8. All-pure so MWCC emits
// no vtable for the view itself.
class CLayoutView {
public:
    virtual void vf02(int flag) = 0;   // vtable + 0x8 - release/unbind
};

// kickoffKizunaWindow builds its system windows as ordinary CSysWin
// temporaries. MWCC places the case-2 temp at sp+0x20 and the case-0
// temp at sp+0x5c, just like the retail frame, and emits the ctor,
// the memberwise copy into the embedded panel and the dtor at the
// end of each full expression. No raw-byte scratch struct is needed.
// (This is the same construction idiom CQuestWindow uses.)
// The cursor is likewise a real CCur18 temporary built at its call site.

/*
 * Kizuna (friendship) talk screen - singleton, created by createKizunaTalkSingleton.
 *
 * Retail layout (ctor / dtor / Term):
 *   0x00  IUIWindow base (0x6C)
 *   0x6C  IWorkEvent base (composite vtable + 0x24)
 *   0x70  IScnRender base (composite vtable + 0xAC)
 *   0x74  CScn* owning scene (render-callback target)
 *   0x78  UnkClass_8045F564 storage (0x10 bytes)
 *   0x88/0x8C  CFileHandle* (talk-list file / shared archive)
 *   0x90  nw4r::lyt::ArcResourceAccessor*
 *   0x94  nw4r::lyt::AnimTransform*
 *   0x98  character id (BDAT affinity index)
 *   0x9C  page byte (signed; clamps in driveKizunaTalkPad)
 *   0xA0  move state
 *   0xA4  window state (switch in pollKizunaTalkReady)
 *   0xA8  CCur18 cursor storage (0x18 bytes)
 *   0xC0  embedded CSysWin panel (0x3C bytes)
 *   sizeof = 0xFC
 *
 * A real MI class, like CQuestWindow: deriving from the canonical IUIWindow,
 * IWorkEvent and IScnRender makes MWCC emit the composite vtable (with the
 * +0x24 / +0xAC sub-tables), the thunks and the RTTI/base-list data itself.
 * IWorkEvent's dtor is inline-empty, so the retail destructor only destroys
 * the IUIWindow base.
 */
class CEventFile;

class CMenuKizunaTalk : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    static CMenuKizunaTalk* sInstance;

    CMenuKizunaTalk(CScn* scene, u32 charId);
    virtual ~CMenuKizunaTalk();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEvent);

    CScn* mScene;                        // 0x74
    UnkClass_8045F564 mMemRegion;        // 0x78
    CFileHandle* mFile1;                 // 0x88
    CFileHandle* mFile2;                 // 0x8C
    nw4r::lyt::ArcResourceAccessor* mArcAccessor;  // 0x90
    nw4r::lyt::AnimTransform* mAnim;     // 0x94
    u32 mCharId;                         // 0x98
    s8 mPage;                            // 0x9C page (0..1 pane index; wraps in driveKizunaTalkPad)
    s32 mMoveState;                      // 0xA0 Move state (0..4)
    u8 mWindowState;                     // 0xA4 window state (0..2; set by checkKizunaGate)
    u8 _padA5[3];                        // 0xA5 - padding before mCur
    CCur18 mCur;                         // 0xA8
    CSysWin mSysWin;                     // 0xC0 - CSysWin panel storage

    enum WindowState {
        KIZUNA_TALK_WINDOW_STATE_TALK = 0,
        KIZUNA_TALK_WINDOW_STATE_LOAD = 1,
        KIZUNA_TALK_WINDOW_STATE_LEAVE = 2
    };
};

// Singleton factory: NULL when the talk screen already exists.
CMenuKizunaTalk* createKizunaTalkSingleton(CProcess* parent, CScn* scene, u32 charId);

// Move's per-state handlers (mMoveState = 0..4), defined after Move in the TU.
void kickoffKizunaWindow(CMenuKizunaTalk* window);
void updateKizunaTalkWindow(CMenuKizunaTalk* window);
void advanceKizunaWindow(CMenuKizunaTalk* window);
void driveKizunaTalkPad(CMenuKizunaTalk* window);
void pollKizunaTalkReady(CMenuKizunaTalk* window);

extern u32 gmPauseFlags;  // .sbss pause bitfield (bit 21 holds menus)


// Member imports now come from their real headers: CSysWin's ctor/dtor
// from kyoshin/CSysWin.hpp, CProcess's ctor from monolib/work/CProcess.hpp.
// No C-linkage stand-ins for C++ members are needed here.
// (The remaining unmangled helpers come from functions.hpp.)

// Pad input uses cf::CfPadData from kyoshin/cf/CfPadData.hpp: the CPad
// subobject holds the pressed-button flags at +0x4, and the separate
// turbo-press flags sit at +0x104. Those are the two fields the retail
// input path reads here.
//
// The former KizunaTalkPadData view only duplicated those fields under
// invented names, so it is gone.
//

// C-ABI helper imports: only genuinely unmangled, non-member helpers keep
// C-linkage here. The pad getter is the real cf::CfGameManager static
// member declared in include/kyoshin/cf/CfGameManager.hpp.


// Layout animation frame-target check (CSysWin.cpp / CCol6System.hpp decl).

// C-linkage helpers formerly pulled in through CItemBoxGrid.hpp (which now
// defines a real IWorkEvent-derived class and so cannot be included here).
// BdatGetU8Direct keeps the wide-view (u32) decl: the callee's lbz already
// zero-extends and callers keep the raw result (mr), masking only at use.
#include "kyoshin/KyoshinHeap.hpp"
// CDeviceFile's archive readers and CSysWin's ctor are real members,
// declared in their own headers. The CSysWin destructor is a real
// member too: assigning a CSysWin(...) temporary installs the window
// and runs the destructor at the end of the statement, with no fakes.
// MWCC emits every mangled name from those declarations.
#include "kyoshin/cf/CtrlRemoteApi.hpp"
//@@KIZUNA_DECLS@@

// Global data imports (MWCC does not mangle global-scope data names).
extern u8* sKizunaBdatTable;               // BDAT character table pointer (.sbss)

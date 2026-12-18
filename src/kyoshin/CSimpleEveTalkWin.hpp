#pragma once

#include <types.h>

#include "monolib/work/CProcess.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/cf/object/CfObject.hpp"

#include <nw4r/lyt.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

class CScn;

/*
 * CSimpleEveTalkWin - simple event-talk window process (singleton factory
 * eveTalkWinCreateRegister). Vtable: CTTask<IUIWindow>
 * primary, IWorkEvent@0x6C, IScnRender@0x70. Size 0xB0.
 *
 *   0x68  (IUIWindow::mField68) message text id (ctor arg)
 *   0x88  tag-processor object (0x840-byte heap block; deleted via vtable in
 *         Term, viewed as AnimTransform* so the delete goes through its vtable
 *         dtor slot like the retail code)
 *   0x8C  3 layout animations (built by Init; page-state machine in Move /
 *         eveTalkWinAdvancePage)
 *   0xA8  message buffer pointer (ctor arg)
 *   0xAC  ctor byte arg
 *   0xAD  window state (1 intro / 2 advance / 3 close; init 1)
 *   0xAE  page-animation state (4..7; init 4)
 */
class CSimpleEveTalkWin : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CSimpleEveTalkWin(CScn* scene, u32 text, u8* msgBuf, u8 flag);
    virtual ~CSimpleEveTalkWin();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    UnkClass_8045F564 mMemRegion;       // 0x74 layout-build region
    CScn* mScene;                       // 0x84 owning scene
    nw4r::lyt::AnimTransform* mTagProcessor;    // 0x88 tag processor (0x840 heap block)
    nw4r::lyt::AnimTransform* mIntroAnim;       // 0x8C window intro animation (_in.brlan)
    nw4r::lyt::AnimTransform* mCursorInAnim;    // 0x90 cursor-in animation (_cursor_in.brlan)
    nw4r::lyt::AnimTransform* mCursorDefAnim;   // 0x94 cursor default animation (_cursor_def.brlan)
    u8    _98[0xA8 - 0x98];             // 0x98
    u8*   mMsgBuf;                      // 0xA8 message buffer
    u8    mDefaultAnimSetFlag;             // 0xAC default-animation-set flag (ctor arg; 0 = intro set)
    u8    mWindowState;                    // 0xAD window state (1 intro / 2 advance / 3 close; init 1)
    u8    mPageAnimState;                  // 0xAE page-animation state (4..7; init 4)

    enum PageAnimState {
        EVE_TALK_PAGE_ANIM_START = 4,
        EVE_TALK_PAGE_ANIM_CURSOR_IN = 5,
        EVE_TALK_PAGE_ANIM_CURSOR_DEFAULT = 6,
        EVE_TALK_PAGE_ANIM_REWIND = 7
    };
};

// --- Local opaque views used by Init / Move / eveTalkWinAdvancePage / eveTalkWinSetReuseText.
// The retail objects these describe live in other TUs; only the vtable
// offsets and fields below are accessed from this one.


// findObjectById(id) result (retail CfObject-ish "talk source"): the
// vtable+0x40 getter is the talk text (CObjectParam_getParamPtr), and
// +0x98 is a voice sub-object whose vtable+0x58 plays/stops the character
// voice. Call sites cast to cf::CfObject for the text and to
// CSimpleTalkFields for the voice pointer.
class CSimpleTalkVoice {          // voice sub-object at src+0x98
public:
    virtual ~CSimpleTalkVoice();  // 0x00 (dtor at 0x08)
    virtual void v0C();           // 0x0C
    virtual void v10();           // 0x10
    virtual void v14();           // 0x14
    virtual void v18();           // 0x18
    virtual void v1C();           // 0x1C
    virtual void v20();           // 0x20
    virtual void v24();           // 0x24
    virtual void v28();           // 0x28
    virtual void v2C();           // 0x2C
    virtual void v30();           // 0x30
    virtual void v34();           // 0x34
    virtual void v38();           // 0x38
    virtual void v3C();           // 0x3C
    virtual void v40();           // 0x40
    virtual void v44();           // 0x44
    virtual void v48();           // 0x48
    virtual void v4C();           // 0x4C
    virtual void v50();           // 0x50
    virtual void v54();           // 0x54
    virtual void play(int flag, int priority);  // 0x58
};

struct CSimpleTalkFields {        // findObjectById(id) result data
    u8  _00[0x98];               // 0x00 vtable + data
    CSimpleTalkVoice* voice98;   // 0x98 voice sub-object
};

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"

// C-ABI imports (retail symbols are unmangled or pre-mangled; C linkage stops
// MWCC appending a __F<argtypes> suffix to the emitted reloc names).
extern "C" {
// arg1 is the singleton pointer left in r3 by the caller's flag test (retail
// does not set r3 for the call).


void __ct__14Class_8045F858FP17UnkClass_8045F564(void* self,
                                                  UnkClass_8045F564* base);
void __dt__14Class_8045F858Fv(void* self, int flags);
void CUICfManager_queueFadeMenu(u8 a, int b, float c, float d, float e);
int TagProcPumpSEMessage(void* tagProc, nw4r::lyt::Pane* pane);
int TagProcStepSEMessage(nw4r::lyt::AnimTransform* tag, nw4r::lyt::Pane* paneArg);

void TagProcBuildOpenText(void* tagProc, nw4r::lyt::Pane* pane, int flag);
}
int TagProcStartMessage(void* tagProc, nw4r::lyt::Pane* pane);
void eveTalkWinSetReuseText(CSimpleEveTalkWin* owner, u32 textId, u8* msgBuf);
void eveTalkWinAdvancePage(CSimpleEveTalkWin* owner);

// C++-linkage import: retail symbol is the mangled findObjectById__Fi.
void* findObjectById(int id);

// Global data imports (MWCC does not mangle global-scope data names).
extern CSimpleEveTalkWin* spEveTalkWinInstance;  // singleton instance (.sbss)
extern u8 sEveTalkWinTerminated;                  // Term flag (.sbss)
extern u32 gmPauseFlags;                 // cbRenderBefore flag (.sbss)

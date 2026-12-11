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
    nw4r::lyt::AnimTransform* field_88; // 0x88 tag processor (0x840 heap block)
    nw4r::lyt::AnimTransform* field_8C; // 0x8C layout animation 1
    nw4r::lyt::AnimTransform* field_90; // 0x90 layout animation 2
    nw4r::lyt::AnimTransform* field_94; // 0x94 layout animation 3
    u8    _98[0xA8 - 0x98];             // 0x98
    u8*   mMsgBuf;                      // 0xA8 message buffer
    u8    field_AC;                     // 0xAC (ctor arg)
    u8    field_AD;                     // 0xAD (init 1)
    u8    field_AE;                     // 0xAE (init 4)
};

// --- Local opaque views used by Init / Move / eveTalkWinAdvancePage / eveTalkWinSetReuseText.
// The retail objects these describe live in other TUs; only the vtable
// offsets and fields below are accessed from this one.

// CTagProcessorSE view: vtable+0x14 is the message-setup call (retail word:
// TagProcPreprocessMessage, same (src, a, b, c) arity as its free-function signature).
// The retail ctor is C-ABI (__ct__CTagProcessorSE, no class-length mangling)
// and the object is a raw 0x840-byte heap block, so this is a plain cast
// view, never constructed here. Deriving from the real nw4r base puts Proc
// at 0x14 with no filler.
class CSimpleTagProc : public nw4r::ut::TagProcessorBase<wchar_t> {
public:
    virtual u16* Proc(const void* src, f32 a, f32 b, u32 c);  // 0x14
    u8  _04[0x814 - 0x04];
    u8  field_0x814;              // 0x814 layout-needed flag (== 1 -> early out)
    u8  _pad1[0x81A - 0x815];
    u8  field_0x81A;              // 0x81A
    u8  _pad2[0x81C - 0x81B];
    f32 field_0x81C;              // 0x81C
};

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

// getFontInfo(1, layout) result view: vtable+0x24 returns the font handle
// handed to ApplyFontToTxtPanes (CDeviceFont/root-pane font binding).
class CSimpleFontObj {
public:
    virtual ~CSimpleFontObj();    // 0x00 (dtor at 0x08)
    virtual void v0C();           // 0x0C
    virtual void v10();           // 0x10
    virtual void v14();           // 0x14
    virtual void v18();           // 0x18
    virtual void v1C();           // 0x1C
    virtual void v20();           // 0x20
    virtual u32 getFontHandle();  // 0x24
};

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"

// C-ABI imports (retail symbols are unmangled or pre-mangled; C linkage stops
// MWCC appending a __F<argtypes> suffix to the emitted reloc names).
extern "C" {
void __ct__8CProcessFv(CProcess* self);
void __dt__8CProcessFv(CProcess* self, int flags);
void __ct__17UnkClass_8045F564Fv(UnkClass_8045F564* self);
void __dt__17UnkClass_8045F564Fv(UnkClass_8045F564* self, int flags);
void deleteRegion__17UnkClass_8045F564Fv(UnkClass_8045F564* self);
// arg1 is the singleton pointer left in r3 by the caller's flag test (retail
// does not set r3 for the call).


void* __ct__CTagProcessorSE(void* self);  // returns this (r3 survives)
void __ct__14Class_8045F858FP17UnkClass_8045F564(void* self,
                                                  UnkClass_8045F564* base);
void __dt__14Class_8045F858Fv(void* self, int flags);
void CUICfManager_queueFadeMenu(u8 a, int b, float c, float d, float e);
bool isInitialized__10CMenuPauseFv();
void* getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(
    u32, nw4r::lyt::Layout*);
int TagProcPumpSEMessage(void* tagProc, nw4r::lyt::Pane* pane);
int TagProcStepSEMessage(nw4r::lyt::AnimTransform* tag, nw4r::lyt::Pane* paneArg);

void TagProcBuildOpenText(void* tagProc, nw4r::lyt::Pane* pane, int flag);
}
int TagProcStartMessage(void* tagProc, nw4r::lyt::Pane* pane);
void eveTalkWinSetReuseText(CSimpleEveTalkWin* owner, u32 textId, u8* msgBuf);
void eveTalkWinAdvancePage(CSimpleEveTalkWin* self);

// C++-linkage import: retail symbol is the mangled findObjectById__Fi.
void* findObjectById(int id);

// Global data imports (MWCC does not mangle global-scope data names).
extern CSimpleEveTalkWin* spEveTalkWinInstance;  // singleton instance (.sbss)
extern u8 sEveTalkWinTerminated;                  // Term flag (.sbss)
extern u32 gmPauseFlags;                 // cbRenderBefore flag (.sbss)

#pragma once

#include <types.h>
#include "kyoshin/CUIWindowManagerApi.hpp"
class CActParamAnim;

#include "monolib/work/CProcess.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include <nw4r/lyt.h>
#include <nw4r/math/math_types.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CUICfManager.hpp"

class CScn;

/*
 * CTalkWindow - the message/talk window process (created by
 * TalkWin_Create_CC78 on the work heap and registered as a CProcess under the
 * caller's parent).
 *
 * Real MI class: retail __vt__11CTalkWindow (0x8052DFA8) is the composite
 * table with the +0x24 (IWorkEvent) and +0xAC (IScnRender) sub-vtables and the
 * trailing override-pointer block, and the 0x40 base list at 0x8052E068 lists
 * IUIWindow (-> CTTask<IUIWindow> -> CProcess -> CChildListNode ->
 * CDoubleListNode), IWorkEvent and IScnRender. The +0x6C/+0x70 adjusting
 * thunks and the RTTI record are compiler output.
 *
 *   0x00  IUIWindow base (CProcess header, Move/Draw pmf hooks at +0x3C/+0x48,
 *         layout/state fields at +0x54..+0x68)
 *   0x6C  IWorkEvent base
 *   0x70  IScnRender base (render callback registered with the scene)
 *   0x74  mScene      - owner scene
 *   0x78  mMemRegion  - embedded layout-build scratch region (0x10)
 *   0x88  mAnimIn..mAnimFadeIn - the five layout animations (_in/_def/_out/_fadeout/_fadein .brlan)
 *   0x9C  mMsgBuffer    - message-buffer pointer (ctor arg, passed to the tag processor)
 *   0xA0  mDefaultAnimFlag - when 0, Init enables only the intro animation (ctor arg) // name-guess
 *   0xA1  mTailOverFlag - shows pic_tail_over and flips the projected Y (ctor arg) // name-guess
 *   0xA4  mPageIndex    - page index (into the page-pane-name table)
 *   0xA8  mPagePosIndex - page-position table index (TalkWinPagePos)
 *   0xAC  field_AC      - set by UIWin_ShowTalkWindow in CUIWindowManager (not renamed: that TU is outside this unit)
 *   0xB0  mWindowState  - window state (0..5 dispatch in Move)
 *   0xB4  mVoiceEnable  - gates character-voice playback (ctor arg) // name-guess
 */
class CTalkWindow : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CTalkWindow(CScn* scene, u32 sourceId, u8* msg, u32 defaultAnimFlag, u32 tailOverFlag, u32 voiceEnable);
    virtual ~CTalkWindow();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    virtual void cbRenderBefore(CScn* scene);

    CScn* mScene;                       // 0x74 owning scene
    UnkClass_8045F564 mMemRegion;       // 0x78 embedded layout-build region
    nw4r::lyt::AnimTransform* mAnimIn;      // 0x88 _in.brlan (state-1 intro)
    nw4r::lyt::AnimTransform* mAnimDefault; // 0x8C _def.brlan (state-2 idle)
    nw4r::lyt::AnimTransform* mAnimOut;     // 0x90 _out.brlan (state-3 page-out)
    nw4r::lyt::AnimTransform* mAnimFadeOut; // 0x94 _fadeout.brlan (state-4)
    nw4r::lyt::AnimTransform* mAnimFadeIn;  // 0x98 _fadein.brlan (state-5)
    u8*   mMsgBuffer;                     // 0x9C message-buffer pointer
    u8    mDefaultAnimFlag; // 0xA0 default-animation-set flag // name-guess
    u8    mTailOverFlag;    // 0xA1 tail-over/side flag // name-guess
    u8    _A2[2];                       // 0xA2
    u32   mPageIndex;                     // 0xA4 page index
    u32   mPagePosIndex;                     // 0xA8 page-position index
    u32   field_AC;                     // 0xAC
    u32   mWindowState;                     // 0xB0 window state
    u8    mVoiceEnable;                     // 0xB4 voice-enable flag // name-guess
    u8    _B5[3];                       // 0xB5

    enum WindowState {
        TALK_WINDOW_STATE_CLOSED = 0,
        TALK_WINDOW_STATE_INTRO = 1,
        TALK_WINDOW_STATE_MESSAGE = 2,
        TALK_WINDOW_STATE_ADVANCE = 3,
        TALK_WINDOW_STATE_ACCEPT_FADE = 4,
        TALK_WINDOW_STATE_FADE_IN = 5
    };
}; // size: 0xB8

CTalkWindow* TalkWin_Create_CC78(CProcess* parent, CScn* scene, u32 sourceId, const char* msgSrc,
                                 u32 defaultAnimFlag, u32 tailOverFlag, u32 voiceEnable);

// Page-pane names indexed by CTalkWindow::mPageIndex (retail .data +0x00).
// The two short literals are also used directly by Init, which is why they
// appear in the .sdata2 pool as well as here.
extern const char* TalkWinPagePaneName[4];

// Page-position table filled by the TU static initializer (retail .bss 0xC0).
extern nw4r::math::VEC3 TalkWinPagePos[16];

// Talk-window views of the talk-source objects (func_800BBC0C result). The
// character voice sub-object at +0x98 carries play at vtable 0x58 (same
// slot as TagMemberObj::v58 in CTagProcessor.hpp); the message-state object
// at +0xC4 carries the page flags and is fed to getAnimModelId / startAnimSlot.
class CTalkWinVoice {
public:
    virtual ~CTalkWinVoice();  // 0x00 (dtor at 0x08)
    virtual void v0C(); // 0x0C
    virtual void v10(); // 0x10
    virtual void v14(); // 0x14
    virtual void v18(); // 0x18
    virtual void v1C(); // 0x1C
    virtual void v20(); // 0x20
    virtual void v24(); // 0x24
    virtual void v28(); // 0x28
    virtual void v2C(); // 0x2C
    virtual void v30(); // 0x30
    virtual void v34(); // 0x34
    virtual void v38(); // 0x38
    virtual void v3C(); // 0x3C
    virtual void v40(); // 0x40
    virtual void v44(); // 0x44
    virtual void v48(); // 0x48
    virtual void v4C(); // 0x4C
    virtual void v50(); // 0x50
    virtual void v54(); // 0x54
    virtual void play(int flag, int priority); // 0x58
};

struct CTalkWinTalkSrc {
    u8  _00[0x98];                    // 0x00 vtable + data
    CTalkWinVoice* mVoice;            // 0x98 character voice
    u8  _9C[0xC4 - 0x9C];             // 0x9C
    CActParamAnim* mTalkC4;           // 0xC4 message state (anim target)
};

// Talk-window anim frame slot: the retail talk-window AnimTransform variant
// keeps the current frame at +0x10 (the nw4r header does not declare it).
struct CTalkAnimFrame {
    u8  _00[0x10];   // 0x00 vtable + resource data
    f32 mFrame;      // 0x10
};

// findObjectById(id) result (talk-source actor) for Init / updateTalkWindow.
// The actor is a cf::CfObject: its virtuals carry the dispatched slots -
// 0x40 talk text (CObjectParam_getParamPtr), 0xAC position fallback
// (CfObject_getPosVector), 0x120 named-position lookup
// (CfObject_findNodeMatrix) and 0x158 voice stop
// (setPointEnabled). Call sites cast to cf::CfObject and call
// those directly; no TU-local view is emitted. Field +0x8C carries the
// case-4 message id.
struct CTalkActorId {
    u8  _00[0x8C];
    u16 msgId8C;                       // 0x8C message id (case 4)
};


// Opaque CScn::findCamera(scene, -1) pose block passed to CamMan_ProjectToScreen.
struct CTalkWinPose;

namespace cf { class CfObjectMove; }

// C-ABI function imports: these retail symbols are unmangled (or carry a
// pre-mangled name), so they must be declared `extern "C"` to stop MWCC
// appending a __F<argtypes> suffix to the emitted reloc names.
extern "C" {
void driveTalkIntro(CTalkWindow* self);
void driveTalkMessage(CTalkWindow* self);
void layoutTalkPanes(CTalkWindow* self);
cf::CfObjectMove* func_800BBC0C(void* objParam);
int TagProcPumpMessage(nw4r::lyt::AnimTransform* tag, nw4r::lyt::Pane* a,
                  nw4r::lyt::Pane* b, nw4r::lyt::Pane* c);
int TagProcStepMessage(nw4r::lyt::AnimTransform* tag, nw4r::lyt::Pane* a,
                  nw4r::lyt::Pane* b, nw4r::lyt::Pane* c);
void TagProcResetPage(nw4r::lyt::AnimTransform* tag, nw4r::lyt::Pane* a,
                   nw4r::lyt::Pane* b, nw4r::lyt::Pane* c);
void TagProcRenderPage(void* tagProc, nw4r::lyt::Pane* a, nw4r::lyt::Pane* b,
                    nw4r::lyt::Pane* c, int flag);
void CamMan_ProjectToScreen(nw4r::math::VEC3* out, CTalkWinPose* pose,
                   const nw4r::math::VEC3* in);
}
void updateTalkWindow(CTalkWindow* self);

// C++-linkage imports (retail emits the mangled forms).
void* findObjectById(int id);

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"

// Global data imports (MWCC does not mangle global-scope data names).
extern u32 gmPauseFlags;    // cbRenderBefore flag (.sbss)
extern u32 __ptmf_null[3];     // null pointer-to-member-function constant

// Talk-window global state (.sbss 0x80664040..0x80664048).
extern u8 gTalkWinPageModeFlag; // page-mode flag (0 = n-side, 1 = a-side)
extern u32 gTalkWinLiveCount;  // live talk-window counter

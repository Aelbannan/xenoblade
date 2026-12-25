#pragma once

#include <types.h>
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/CTagProcessorApi.hpp"
#include "kyoshin/CUIWindowManager.hpp"
class CActParamAnim;

#include "monolib/work/CProcess.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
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
#include "kyoshin/CUICfManager.hpp"

class CScn;

// The window in which the persons of the field talk.
class CTalkWindow : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CTalkWindow(CScn* scene, u32 sourceId, wchar_t* msg, u32 defaultAnimFlag, u32 tailOverFlag, u32 voiceEnable);
    virtual ~CTalkWindow();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    virtual void cbRenderBefore(CScn* scene);

    void updateTalkWindow();
    void layoutTalkPanes();
    void driveTalkIntro();
    void driveTalkMessage();

    static void clearLiveCount();
    static CTalkWindow* create(CProcess* parent, CScn* scene, u32 sourceId, const char* msgSrc,
                               u32 defaultAnimFlag, u32 tailOverFlag, u32 voiceEnable);
    static bool isActive();

    CScn* mScene;                       // 0x74 owning scene
    CLayoutRegion mMemRegion;       // 0x78
    nw4r::lyt::AnimTransform* mAnimIn;      // 0x88 _in.brlan (state-1 intro)
    nw4r::lyt::AnimTransform* mAnimDefault; // 0x8C _def.brlan (state-2 idle)
    nw4r::lyt::AnimTransform* mAnimOut;     // 0x90 _out.brlan (state-3 page-out)
    nw4r::lyt::AnimTransform* mAnimFadeOut; // 0x94 _fadeout.brlan (state-4)
    nw4r::lyt::AnimTransform* mAnimFadeIn;  // 0x98 _fadein.brlan (state-5)
    wchar_t* mMsgBuffer;                    // 0x9C wide message buffer (Utf8ToWcsCopyFix output)
    u8    mDefaultAnimFlag; // 0xA0 default-animation-set flag // name-guess
    u8    mTailOverFlag;    // 0xA1 tail-over/side flag // name-guess
    u8    _A2[2];                       // 0xA2
    int   mPageIndex;                     // 0xA4 page index
    u32   mPagePosIndex;                     // 0xA8 page-position index
    u32   mCloseWhenDone;               // 0xAC
    int   mWindowState;                     // 0xB0 window state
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
};

// Text pane for each kind of window (mPageIndex).
extern const char* TalkWinPagePaneName[4];

// Places on the screen for <POS=...>.
extern ml::CVec3 TalkWinPagePos[16];

#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

#include "kyoshin/CTaskGame.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

extern u8 gTalkWinPageModeFlag; // page-mode flag (0 = n-side, 1 = a-side)
extern u32 gTalkWinLiveCount;  // live talk-window counter

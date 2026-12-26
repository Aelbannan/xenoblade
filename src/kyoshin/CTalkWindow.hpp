#pragma once

#include <types.h>
#include "kyoshin/CUIWindowManager.hpp"

#include "monolib/work/CProcess.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include <nw4r/lyt.h>
#include <nw4r/math/math_types.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CUICfManager.hpp"

class CScn;

// The window in which the persons of the field talk.
class CTalkWindow : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CTalkWindow(CScn* scene, u32 sourceId, wchar_t* msg, u32 replacesWindow, u32 tailOver, u32 animateSpeaker);
    virtual ~CTalkWindow();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void Draw();
    virtual void cbRenderBefore(CScn* scene);

    void moveToSpeaker();
    void layoutTalkPanes();
    void stepIn();
    void stepMessage();

    static void clearLiveCount();
    static CTalkWindow* create(CProcess* parent, CScn* scene, u32 sourceId, const char* msgSrc,
                               u32 replacesWindow, u32 tailOver, u32 animateSpeaker);
    static bool isActive();

    CScn* mScene;                       // 0x74 owning scene
    CLayoutRegion mMemRegion;       // 0x78
    nw4r::lyt::AnimTransform* mAnimIn;      // 0x88
    nw4r::lyt::AnimTransform* mAnimDefault; // 0x8C while the window is open
    nw4r::lyt::AnimTransform* mAnimOut;     // 0x90
    nw4r::lyt::AnimTransform* mAnimFadeOut; // 0x94 the end of a page
    nw4r::lyt::AnimTransform* mAnimFadeIn;  // 0x98 the start of the next page
    wchar_t* mMsgBuffer;                    // 0x9C the message; only valid until Init has read it
    u8    mReplacesWindow; // 0xA0 it takes the place of an open window of the speaker: no opening animation
    u8    mTailOver;    // 0xA1 the window is below the speaker
    u8    pad_A2[2];                    // 0xA2
    int   mType;                          // 0xA4 a TagParam::WindowKind
    u32   mPos;                           // 0xA8 row of TalkWinPos, 0 at the speaker
    u32   mCloseWhenDone;               // 0xAC
    int   mWindowState;                     // 0xB0 a WindowState
    u8    mAnimateSpeaker;                     // 0xB4 the speaker moves its mouth and plays its talk animation
    u8    pad_B5[3];                    // 0xB5

    enum WindowState {
        TALK_WINDOW_STATE_CLOSED = 0,
        TALK_WINDOW_STATE_IN = 1,
        TALK_WINDOW_STATE_MESSAGE = 2,
        TALK_WINDOW_STATE_OUT = 3,
        TALK_WINDOW_STATE_PAGE_OUT = 4,
        TALK_WINDOW_STATE_PAGE_IN = 5
    };
};

// Text pane for each kind of window (mType).
extern const char* TalkWinPaneName[4];

// Places on the screen for <POS=...>.
extern ml::CVec3 TalkWinPos[16];

#include "monolib/scn/CScn.hpp"
#include "monolib/scn/CScnItemCamera.hpp"

#include "kyoshin/CTaskGame.hpp"

#include "kyoshin/cf/CfGameManagerData.hpp"

extern u8 gTalkWinTailOff; // the tail is hidden; never read
extern u32 gTalkWinLiveCount;  // number of open talk windows

#pragma once

#include <types.h>
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/CTagProcessorApi.hpp"

#include "monolib/work/CProcess.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/cf/object/CfObject.hpp"

#include <nw4r/lyt.h>
#include <nw4r/ut/ut_TagProcessorBase.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

class CScn;

// A simple talk window for events.
class CSimpleEveTalkWin : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CSimpleEveTalkWin(CScn* scene, u32 text, wchar_t* msgBuf, u8 flag);
    virtual ~CSimpleEveTalkWin();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CSimpleEveTalkWin* create(CProcess* parent, CScn* scene, u32 text, const char* msgSrc, u8 flag);
    void setReuseText(u32 textId, wchar_t* msgBuf);
    void advancePage();
    void createWindow();
    void setButtonPicture();
    void openText();
    void destroyWindow();
    void startCursorIn();
    void showName(const char* name);
    void clearName();

    CLayoutRegion mMemRegion;       // 0x74 layout-build region
    CScn* mScene;                       // 0x84 owning scene
    CTagProcessorSE* mTagProcessor;              // 0x88 tag processor (0x840 heap block)
    nw4r::lyt::AnimTransform* mIntroAnim;       // 0x8C window intro animation (_in.brlan)
    nw4r::lyt::AnimTransform* mCursorInAnim;    // 0x90 cursor-in animation (_cursor_in.brlan)
    nw4r::lyt::AnimTransform* mCursorDefAnim;   // 0x94 cursor default animation (_cursor_def.brlan)
    u8    pad_98[0xA8 - 0x98];          // 0x98
    wchar_t* mMsgBuf;                     // 0xA8 message buffer
    u8    mDefaultAnimSetFlag;             // 0xAC default-animation-set flag (ctor arg; 0 = intro set)
    // mWindowState (name-guess)
    enum WindowState {
        WINDOW_STATE_CLOSED = 0,
        WINDOW_STATE_OPENING = 1,
        WINDOW_STATE_MESSAGE = 2,
        WINDOW_STATE_CLOSING = 3
    };

    u8    mWindowState;                    // 0xAD a WindowState
    u8    mPageAnimState;                  // 0xAE page-animation state (4..7; init 4)

    enum PageAnimState {
        EVE_TALK_PAGE_ANIM_START = 4,
        EVE_TALK_PAGE_ANIM_CURSOR_IN = 5,
        EVE_TALK_PAGE_ANIM_CURSOR_DEFAULT = 6,
        EVE_TALK_PAGE_ANIM_REWIND = 7
    };
};

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"

extern CSimpleEveTalkWin* spEveTalkWinInstance;
extern u8 sEveTalkWinTerminated;                  // set by Term
#include "kyoshin/cf/CfGameManagerData.hpp"

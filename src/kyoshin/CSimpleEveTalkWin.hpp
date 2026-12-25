#pragma once

#include <types.h>
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/CTagProcessorApi.hpp"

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
 *   0x68  (IUIWindow::mObjectId) message text id (ctor arg)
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

    CLayoutRegion mMemRegion;       // 0x74 layout-build region
    CScn* mScene;                       // 0x84 owning scene
    CTagProcessorSE* mTagProcessor;              // 0x88 tag processor (0x840 heap block)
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

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"

void eveTalkWinSetReuseText(CSimpleEveTalkWin* owner, u32 textId, u8* msgBuf);
void eveTalkWinAdvancePage(CSimpleEveTalkWin* owner);


// Global data imports (MWCC does not mangle global-scope data names).
extern CSimpleEveTalkWin* spEveTalkWinInstance;  // singleton instance (.sbss)
extern u8 sEveTalkWinTerminated;                  // Term flag (.sbss)
#include "kyoshin/cf/CfGameManagerData.hpp"
CSimpleEveTalkWin* eveTalkWinCreateRegister(CProcess* pParent, CScn* pScene, u32 text, const char* msgSrc, u8 flag);

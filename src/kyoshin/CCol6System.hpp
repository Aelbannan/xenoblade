#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CSystemWindowApi.hpp"
#include <types.h>
#include "kyoshin/CSysWin.hpp"
#include "monolib/work/CProcess.hpp"
#include "kyoshin/CCol6CheckBat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CCol6Invite.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "kyoshin/CBaseCur.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/CLibLayout.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/math/CVec3.hpp"

#include <nw4r/lyt.h>
#include "monolib/device/CDeviceFont.hpp"
#include <revolution/GX.h>

#include "monolib/scn/CScn.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

class UnkClass_80083298;  // cf::CfGameManager::getGameSubManager() result

class CCol6Hint : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CCol6Hint(CProcess* parent);
    void Init();
    void Term();
    void Move();
    virtual bool OnFileEvent(CEventFile* event);
    virtual void cbRenderBefore(CScn* scene);
    virtual ~CCol6Hint();

    /* 0x74 */ UnkClass_8045F564 mMemRegion;
    /* 0x84 */ CProcess* mParentPtr;       // stored parent pointer
    /* 0x88 */ CFileHandle* mField88;      // loaded arc file handle
    /* 0x8C */ u32 mField8C;               // ArcResourceAccessor*
    /* 0x90 */ nw4r::lyt::AnimTransform* mField90;  // AnimTransform* (out anim)
    /* 0x94 */ nw4r::lyt::AnimTransform* mField94;  // AnimTransform* (in anim)
    /* 0x98 */ u8 mFlag98;                 // byte flag, init 0
    /* 0x99 */ u8 mState;                  // state machine (0-5), init 0
    /* 0x9C */ s32 mHintIds[0x20];         // hint-list rows shown in the six slots
    /* 0x11C */ s32 mHintCount;            // init 0
    /* 0x120 */ s8 mCursorRow;             // init 0
    /* 0x121 */ s8 mTopRow;                // init 0
    /* 0x122 */ u8 mPad122[2];             // retail pads to 0x124
    /* 0x124 */ CCur18 mCur18;
    /* 0x13C */ CScrollBar mScrollBar;

    enum State {
        COL6_HINT_STATE_START = 0,
        COL6_HINT_STATE_SLIDE_IN = 1,
        COL6_HINT_STATE_SHOW_LABEL = 2,
        COL6_HINT_STATE_HANDOFF = 3,
        COL6_HINT_STATE_SLIDE_OUT = 4,
        COL6_HINT_STATE_PICK_TARGET = 5
    };
};


class CCol6System : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CCol6System(CProcess* parent);
    void Init();
    void Term();
    void Move();
    virtual bool OnFileEvent(CEventFile* event);
    void SyncBoxSlot_0EE4(s32 arg);
    int ValidateBox_1024();
    void OpenBox_2DB4();
    void Win2CountLadder_3614();
    void Win2Interact_378C();
    virtual void cbRenderBefore(CScn* scene);
    virtual ~CCol6System();

    /* 0x74 */ UnkClass_8045F564 mMemRegion;    // UnkClass_8045F564 scratch region
    /* 0x84 */ CScn* mScn;                      // owning scene (render-CB receiver)
    /* 0x88 */ CFileHandle* mFileHandle;        // loaded arc file handle
    /* 0x8C */ nw4r::lyt::ArcResourceAccessor* mArcAccessor; // arc accessor (Term release)
    /* 0x90 */ nw4r::lyt::AnimTransform* mAnim90;  // layout anims (setAnim targets)
    /* 0x94 */ nw4r::lyt::AnimTransform* mAnim94;
    /* 0x98 */ nw4r::lyt::AnimTransform* mAnim98;
    /* 0x9C */ nw4r::lyt::AnimTransform* mAnim9C;
    /* 0xA0 */ u8 mFlagA0;                      // layout-2 ready flag (cleared in Term)
    /* 0xA1 */ u8 mFlagA1;                      // draw-gate flag (cbRenderBefore)
    /* 0xA2 */ u16 mFieldA2;                    // halfword (retail ctor: sth 0)
    /* 0xA4 */ u8 mFieldA4;                      // state machine (0..0x28), state 0x22 set by Win2Interact_378C
    /* 0xA5 */ s8 mCurPlayer;                      // init 0
    /* 0xA6 */ u8 mPadA5_1;                      // init 0
    /* 0xA7 */ u8 mPadA5_2;
    /* 0xA8 */ CCur18 mCur1;
    /* 0xC0 */ CCur18 mCur2;
    /* 0xD8 */ CSysWin mSysWin1;                 // CSysWin window 1
    /* 0x114 */ CSysWin mSysWin2;                // CSysWin window 2
    /* 0x150 */ ml::CVec3 mCamPos;              // camera position (CfGameManager camera API)
    /* 0x15C */ ml::CVec3 mCamLookAt;           // camera look-at
    /* 0x168 */ ml::CVec3 mVec168;              // ctor init (f,f,f)
    /* 0x174 */ ml::CVec3 mVec174;              // ctor init (f,f,f)
    /* 0x180 */ f32 mField180;                  // ctor init 0.0f
    /* 0x184 */ u8 mField184;                   // ctor init 0
    /* 0x188 */ ml::CVec3 mVec188;              // ctor init (f,f,f)
    /* 0x194 */ ml::CVec3 mVec194;              // ctor init (f,f,f)
    /* 0x1A0 */ ml::CVec3 mVec1A0;              // ctor init (f,f,f)
    /* 0x1AC */ ml::CVec3 mVec1AC;              // ctor init (f,f,f)
    /* 0x1B8 */ f32 mField1B8;                  // ctor init 0.0f
    /* 0x1BC */ u8 mField1BC;                   // ctor init 0
    /* 0x1C0 */ u8 unk1C0[0x80];                // not touched by this TU; col6SysCreate allocates 0x240

    enum State {
        COL6_SYS_STATE_0 = 0,
        COL6_SYS_STATE_1 = 1,
        COL6_SYS_STATE_2 = 2,
        COL6_SYS_STATE_3 = 3,
        COL6_SYS_STATE_4 = 4,
        COL6_SYS_STATE_5 = 5,
        COL6_SYS_STATE_6 = 6,
        COL6_SYS_STATE_7 = 7,
        COL6_SYS_STATE_8 = 8,
        COL6_SYS_STATE_9 = 9,
        COL6_SYS_STATE_10 = 10,
        COL6_SYS_STATE_11 = 11,
        COL6_SYS_STATE_12 = 12,
        COL6_SYS_STATE_13 = 13,
        COL6_SYS_STATE_14 = 14,
        COL6_SYS_STATE_15 = 15,
        COL6_SYS_STATE_16 = 16,
        COL6_SYS_STATE_17 = 17,
        COL6_SYS_STATE_18 = 18,
        COL6_SYS_STATE_19 = 19,
        COL6_SYS_STATE_20 = 20,
        COL6_SYS_STATE_21 = 21,
        COL6_SYS_STATE_22 = 22,
        COL6_SYS_STATE_23 = 23,
        COL6_SYS_STATE_24 = 24,
        COL6_SYS_STATE_25 = 25,
        COL6_SYS_STATE_26 = 26,
        COL6_SYS_STATE_27 = 27,
        COL6_SYS_STATE_28 = 28,
        COL6_SYS_STATE_29 = 29,
        COL6_SYS_STATE_32 = 32,
        COL6_SYS_STATE_33 = 33,
        COL6_SYS_STATE_34 = 34,
        COL6_SYS_STATE_35 = 35,
        COL6_SYS_STATE_36 = 36,
        COL6_SYS_STATE_37 = 37,
        COL6_SYS_STATE_38 = 38,
        COL6_SYS_STATE_39 = 39,
        COL6_SYS_STATE_40 = 40
    };
};

// CMenuFade object (opaque here; getFadeMenu/isFadeActive gate on it).
class CCol6Fade; struct CItemExt;  // CItemExt: cf/CItem.hpp (findRec result below)

// C++-linkage (mangled retail symbols) declared with the unmangled identifier
// so MWCC derives the retail mangled name (moved from code_80135FDC.hpp, which
// this unit no longer includes).

// C-linkage imports (retail symbols are unmangled - keep linkage verbatim)
extern "C" {
// CCur.cpp

void CtrlRemote_SetSharedBit(u32 destination, u32 value);                      // CfGameManager.cpp
void UIWin_CreateItemMulti(u32, u32, u32, u32, u32, u32, u32, u32, u32);     // CUICfManager.cpp

void CItemBlock_setCount(s32);                                             // CItemBoxInfo.cpp
u32 CItem_sumFamilyByte6(u16);                                              // CItemBoxInfo.cpp
void CItemData_initFromFamily(void*, u16, u32);                                 // CItemBoxInfo.cpp
// CItem_initItemImplInstances is declared extern "C" by
// include/kyoshin/cf/CfGameManager.hpp (pulled in via harness_catalog); a
// local redeclaration here would mangle and trip MWCC 10197.

int isFadeActive(CCol6Fade* fade);                                    // CMenuFade.cpp (byte result, tested unmasked)
void CUICfManager_queueFadeMenu(u32 a, u32 b, f32 x, f32 y, f32 z);                // CUICfManager.cpp

void* CfSoundMan_TouchSlotById(u16 handle);                                      // CfSoundMan.cpp


// CScrollBar / CCur18 helpers (retail-unmangled C-linkage names).
void* Bdat_GetTable_AA34();                                               // bdat manager

// CTaskLOD/audio helpers: u8 params (values are passed unmasked by callers).
void ScnData_FwdB7D9C(void*, u8);                                        // code_80135FDC.cpp
void ScnData_FwdB7DD4(void*, u8);                                        // code_80135FDC.cpp
int sprintf(char*, const char*, ...);                                // stdio (CRT)
}
IUIWindow* UIWin_CreateSysWin0(const char* str, void* arg1, u32 arg2);                         // CUICfManager.cpp
void Col6FormatBufferString(char* buffer, const char* format, ...); // EU format helper (unmangled retail)
u32 GetItemMulti_IsActiveFlag();                                                   // code_80135FDC.cpp (any block condition active)
CCol6Fade* getFadeMenu();                                           // CMenuFade.cpp
s32 CItemBlock_getPtr20E8();                                                 // CItemBoxInfo.cpp


// C++-linkage (mangled retail symbols) anim/layout helpers - MUST stay
// outside the extern "C" block so MWCC mangles them (retail reloc names
// advanceAnimTransform__FPQ34nw4r3lyt13AnimTransformf / playUISound__FUl).
// NOTE: AnimRewindFrame is NOT in this group - retail keeps the bare unmangled
// symbol, so it is declared extern "C" below.

// Data symbols for the check-bat/hint factories (defined in CCol6System.cpp /
// CCol6Invite.cpp as common symbols; plain global-scope externs emit the same
// unmangled symbols).
extern char* sCol6ArcPath;   // .sdata arc-path pointer

#include "kyoshin/cf/CtrlRemoteApi.hpp"

void Col6_ClearGlobals_D0B8();
int Col6_ScanItemSlots_D310();
void Col6_ReserveBoxSlot_D3A0();
extern "C" void CUICfManager_setMessageWindowVisible(u8 enable);                                // message-window show/hide
extern "C" void UIWin_CreateQuestWin(int id, int a, int b);                     // window open request
extern u32 gmPauseFlags;  // .sbss mode bitfield (bit 0x400000 gates hint draws)

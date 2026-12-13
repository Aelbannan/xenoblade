#pragma once
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

// Forward declarations
namespace nw4r { namespace lyt {
    class Layout;
    class AnimTransform;
    class DrawInfo;
    class ArcResourceAccessor;
}}

class CProcess;
class CScn;
namespace cf { class CHelpManager; }

// "timg" texture object returned by the resource accessor; the pixel
// dimensions are reached through a two-level chain (obj+8 -> dims).
struct CMenuUpdateTexDims {
    u16 mW; // 0x00
    u16 mH; // 0x02
};
struct CMenuUpdateTexChain {
    CMenuUpdateTexDims* mDims; // 0x00
};
struct CMenuUpdateTexObj {
    u8 _00[8];
    CMenuUpdateTexChain* mChain; // 0x08
};

// One queued side-info window request (16 bytes): the window type and the
// three payload words UpsertEntry was given. The implicit copy-assignment is
// the out-of-line __as__ this TU calls.
struct CMenuUpdateEntry {
    s32 mType; // 0x00: window type (0 = free slot)
    s32 mArg1; // 0x04: e.g. help / quest id
    s32 mArg2; // 0x08
    s32 mArg3; // 0x0C: signed delta

    CMenuUpdateEntry() : mType(0), mArg1(0), mArg2(0), mArg3(0) {}
    CMenuUpdateEntry(u32 type, u32 arg1, u32 arg2, u32 arg3)
        : mType(type), mArg1(arg1), mArg2(arg2), mArg3(arg3) {}
};

// Minimal view of the pad state returned by CfGameManager::getCurrentPad()
// (pressed-button word lives at +0x04).
struct CMenuUpdatePadData {
    u32 mHeldButtonFlags;    // +0x00
    u32 mPressedButtonFlags; // +0x04
};

// Window bases: the real monolib interfaces plus the canonical IUIWindow
// (kyoshin/IUIWindow.hpp). This TU derives from all three; MWCC emits the
// IWorkEvent (+0x6C) and IScnRender (+0x70) sub-vtables itself.
#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CUICfManager.hpp"

class CMenuUpdate : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    // IUIWindow at +0x00 (size 0x6C)
    // IWorkEvent at +0x6C (size 0x04)
    // IScnRender at +0x70 (size 0x04)
    CScn* mScene; // 0x74
    UnkClass_8045F564 mMemRegion; // 0x78 (size 0x10)
    nw4r::lyt::AnimTransform* mAnim1; // 0x88
    nw4r::lyt::AnimTransform* mAnim2; // 0x8C
    nw4r::lyt::AnimTransform* mActiveAnim; // 0x90
    CMenuUpdateEntry mEntries[8]; // 0x94 - 0x113 (queued requests)
    CMenuUpdateEntry mCurrent; // 0x114: request being shown
    u32 mMode; // 0x124, default 2
    f32 mFloat128; // 0x128
    f32 mFloat12C; // 0x12C

    CMenuUpdate(CScn* scene, u32 type, u32 arg1, u32 arg2, u32 arg3);
    virtual ~CMenuUpdate();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void UpsertEntry(int type, u32 arg1, u32 arg2, u32 arg3);

    // Accessors
    void setField67(u8 val) { mField67 = val; }
    int getField64() { return mField64; }  // int: retail callers test with a bare cmpwi
    void setField64(u8 val) { mField64 = val; }
};

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------
// One-arg form: retail emits 'li r3,1; bl' with no r4 setup - the second
// (Layout*) argument arrives as the &mAnim2 pointer the preceding
// bindLayoutAnimTransform call left in r4.
extern "C" void* getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(u32);
// BdatGetPtrDirect: declared with char* return in code_80135FDC.hpp
// BdatTouchStringCell: declared with char* return in code_80135FDC.hpp (caller-tuned)
extern "C" bool CUICfManager_hasInUseSlot();
void UIWin_CreateSysWinBuff(u32);
bool hasQuestWindow();
extern "C" bool QstCnt_HasInstance_6B94();

bool isKizunaTalkActive();
bool SkipTimer_IsActiveFlag();

class CScn;

CScn* CfRes_getGameScene();
extern "C" void CtrlRemote_SetSharedBit(u32, u32);

// C-linkage helpers for thunks
extern "C" CMenuUpdate* MenuUpdate_SpawnProcessForMode(CProcess* process, CScn* scene, int mode, int arg1, int arg2, int arg3);
void MenuUpdate_MarkByte15Ready(cf::CHelpManager* helpManager);
cf::CHelpManager* getGlobalA10();
int getGlobal0E0();
extern "C" void MenuUpdate_SignalGlobalField64();
void MenuUpdate_FormatNotifyText(CMenuUpdate* menuUpdate, const char* name, const char* fmtArg);
void MenuUpdate_RebindLayout(void* self);
int MenuUpdate_CheckBootGates(CMenuUpdate* menuUpdate);
void MenuUpdate_EnterMode1Chime(CMenuUpdate* menuUpdate);
void MenuUpdate_MaintainActive(CMenuUpdate* menuUpdate);
f32 getSceneFadeRemain(CScn* scene);
void MenuUpdate_GuardFirstEntry(CMenuUpdate* menuUpdate);

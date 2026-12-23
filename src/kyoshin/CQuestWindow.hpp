#pragma once
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfBdat.hpp"  // gQuestBdatTables
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include <types.h>
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

// Window base class (kyoshin/IUIWindow.hpp): CRTP task object whose Move/Draw
// behavior is dispatched through the +0x3C/+0x48 pointer-to-member-function
// hooks.
#include "kyoshin/IUIWindow.hpp"

#include "monolib/scn/CScn.hpp"

// +0x90 object destroyed by Term through its first virtual (vtable +0x8).
class CQuestWinRes {
public:
    virtual ~CQuestWinRes();
};

// ---------------------------------------------------------------------------
// Quest window (retail sizeof 0xEC; the factory allocates 0xEC on the work
// heap).
//
// Real MI class: IUIWindow at +0x00 (0x6C, brings the CTTask<IUIWindow> Move/
// Draw ptmf hooks at +0x3C/+0x48 and the layout/state members from +0x54),
// IWorkEvent at +0x6C, IScnRender at +0x70 - so the window fields start at
// +0x74, and retail's __vt__12CQuestWindow carries the +0x24 (IWorkEvent) and
// +0xAC (IScnRender) sub-vtables.
// ---------------------------------------------------------------------------
class CQuestWindow : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CQuestWindow(CScn* scn, u32 id, u32 flag);
    virtual ~CQuestWindow();

    virtual void Init();
    virtual void Term();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEventFile);

    CScn* mpScn;                           // 0x74 owning scene (removeRenderCB receiver)
    UnkClass_8045F564 mMemRegion;          // 0x78 embedded scratch region
    CFileHandle* mpWindowArcFile;               // 0x88 file handle (readFile)
    CFileHandle* mpCommonArcFile;               // 0x8C file handle (readCommonArchiveFile)
    CTagProcessor* mpTagProcessor;             // 0x90 CTagProcessor (OnFileEvent), deleted by Term
    nw4r::lyt::ArcResourceAccessor* mpArcAccessor; // 0x94 arc accessor (Term release)
    nw4r::lyt::AnimTransform* mAnimA;      // 0x98
    nw4r::lyt::AnimTransform* mAnimB;      // 0x9C
    CCur18 mCursor;                        // 0xA0
    u32 mQuestId;                          // 0xB8 quest id (Init table index)
    u8  mWindowState;                        // 0xBC window state byte
    u8  padBD[0xC0 - 0xBD];                // 0xBD
    s32 mCursorIndex;                        // 0xC0 cursor selection index (signed; -1 hides cursor)
    u32 mForce;                            // 0xC4 bdat 'force' (0=two-choice, else single-choice; name-guess)
    u8  mReportOnly;                         // 0xC8 report-only flag (ctor arg3; name-guess)
    u32 mCloseEffectIndex;                 // 0xCC effect-table index bound on close (bindIndexedEffect; name-guess)
    u32 mQuestFileDataPtr;                   // 0xD0 quest-name bdat file ptr (getFP; name-guess)
    u16 mRewardItemIds[3];                   // 0xD4 reward item ids (name-guess)
    u8  mRewardItemCount;                    // 0xDA reward item count/index (name-guess)
    u32 mRewardExp;                        // 0xDC bdat 'reward_exp' * 10 (txt_exp pane; name-guess)
    u32 mRewardMoney;                      // 0xE0 bdat 'reward_money' * 10 (txt_gold00 pane; name-guess)
    u8  mRewardMesKind;                    // 0xE4 bdat 'reward_mes' kind (1=message-only, 3=no item reward; name-guess)
    u32 mSavedPadFlags;                      // 0xE8 pad flags saved in ctor, restored by Term

    enum State {
        QUEST_WINDOW_STATE_INIT = 0,
        QUEST_WINDOW_STATE_OPEN_ANIM = 1,
        QUEST_WINDOW_STATE_RUNNING = 2,
        QUEST_WINDOW_STATE_CLOSING = 3
    };

    void enableAnimB();
    void updateWindow();
    void completeWindowOpen();
    void enableAnimA();
    void handleQuestInput();
    void closeQuestWindow();
    void placeQuestCursor();
    void refreshQuestContent();
    void installMoveHook();
};


// Null pointer-to-member-function constant copied into the Move/Draw hooks.
extern u32 __ptmf_null[3];


extern u32 gQuestWindowRefCount;

// cbRenderBefore busy flag (.sbss; bit 0x200000 gates the draw).
#include "kyoshin/cf/CfGameManagerData.hpp"


// C-ABI imports for the quest-window free functions. These retail symbols are
// unmangled, so they must stay C linkage to stop MWCC appending a
// __F<argtypes> suffix to the call reloc names.
extern "C" {
// cursor visibility setter (CCur)


// cursor per-frame update (CCur)
// cursor draw

// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
// ~UnkClass_8045F564 is a real C++ dtor; MWCC emits its call from the owner.

// CProcess::CProcess is declared in monolib/work/CProcess.hpp.
// UnkClass_8045F564::UnkClass_8045F564 is declared in its own header.
//

// Scratch-region RAII guard
// Class_8045F858 comes from the real monolib/lib/UnkClass_8045F564.hpp.
// Class_8045F858::Class_8045F858(UnkClass_8045F564*) is its real ctor.
// Class_8045F858::~Class_8045F858() is its real dtor.

struct CTagProcessor;

// CfGameManager pad helpers are real static members of the class declared
// in kyoshin/cf/CfGameManager.hpp; the C++ calls emit the retail mangled
// relocations (e.g. isClassicController(-1) keeps its vestigial register arg).

// cf::CfGameManager::enablePadFlags is declared in CfGameManager.hpp.
// cf::CfGameManager::getCurrentPad is declared in CfGameManager.hpp.
// cf::CfGameManager::getCfPadData is declared in CfGameManager.hpp.
// cf::CfGameManager::getPlayer is declared in CfGameManager.hpp.

// C-ABI UI / misc imports used by Term, closeQuestWindow, handleQuestInput.

void CUICfManager_setTimeout30();
void CtrlRemote_SetSharedBit(u32 owner, u32 flag);



// CUICfManager font helpers (OnFileEvent binds the font and rebuilds the
// cursor). CUICfManager_getPackedFont9C returns the font string, CUICfManager_getArcResourceAccessor the shared
// arc accessor.

// BDAT archive attach helpers (OnFileEvent common-archive branch).

// Quest-content helpers (refreshQuestContent). The *_E4/58/2C functions return raw
// u32 values that the caller masks explicitly with & 0xFFFF (retail keeps the
// unmasked value in a callee-saved register between the call and the mask).


// Copy 2 floats from src to self+0x4C (refreshQuestContent cursor-pane placement).
}
#include "kyoshin/KyoshinHeap.hpp"
u32 PTNotice_IsActive_3C10();                       // party-change notice screen active?
u32 CtrlObjectParam_GetWorkField50();
void CtrlObjectParam_SetWorkField50(u16);
u32 GetItemMulti_IsActiveFlag();
u32 menuPTStateIsActive();                       // party-state screen active?

CQuestWindow* createQuestWindow(CProcess* parent, CScn* scene, u32 id, u32 flag);

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/CCol6SystemApi.hpp"

// Retail .sbss pointer (global-scope data symbols are not mangled by MWCC).
// The object is the real CQuestWindow; isQuestWindowOpen reads its +0xDA byte.
extern CQuestWindow* spQuestWindow;

u32 getQuestWindow();
void resetQuestWindow();
bool isQuestWindowOpen();

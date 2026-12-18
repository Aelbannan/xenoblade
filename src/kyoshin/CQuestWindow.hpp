#pragma once
#include "kyoshin/code_8025FB10.hpp"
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
// hooks. This TU owns its key function (the out-of-line ~IUIWindow below) plus
// the CTTask<IUIWindow> destructor / Move / Draw specialisations, which is why
// the retail __vt__9IUIWindow and __vt__18CTTask<9IUIWindow> live in
// CQuestWindow.o.
#include "kyoshin/IUIWindow.hpp"

#include "monolib/scn/CScn.hpp"

// +0x90 object destroyed by Term through its first virtual (vtable +0x8).
class CQuestWinRes {
public:
    virtual ~CQuestWinRes();
};

// Abstract view of the object returned by CDeviceFont::getFontInfo; the
// 8th user virtual (vtable+0x24) yields the u32 bound by ApplyFontToTxtPanes.
// All-pure, never constructed directly (CPartyState::FontHelper scheme) - a
// real C++ virtual call forces MWCC's canonical r12 vtable dispatch.
class CQuestWinFontView {
public:
    virtual void v0() = 0;
    virtual void v1() = 0;
    virtual void v2() = 0;
    virtual void v3() = 0;
    virtual void v4() = 0;
    virtual void v5() = 0;
    virtual void v6() = 0;
    virtual u32 v7() = 0;  // vtable offset 0x24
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
//
// Deriving for real is what makes this TU the owner of the whole window base
// chain: it already defines ~IUIWindow (the class's key function), so the
// compiler emits __vt__9IUIWindow, __vt__18CTTask<9IUIWindow> (the inlined
// CTTask<>/IUIWindow constructors store that vptr before the derived ctor body
// writes the composite table - the retail ctor's two vptr stores), the
// composite __vt__12CQuestWindow and all their RTTI records here, exactly as
// retail's CQuestWindow.o carries them.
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
    CQuestWinRes* mpTagProcessor;              // 0x90 CTagProcessor (onQuestFileEvent), deleted by Term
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
    u16 mRewardItemId0;                      // 0xD4 reward item id 0 (name-guess)
    u16 mRewardItemId1;                      // 0xD6 reward item id 1 (name-guess)
    u16 mRewardItemId2;                      // 0xD8 reward item id 2 (name-guess)
    u8  mRewardItemCount;                    // 0xDA reward item count/index (name-guess)
    u32 mRewardExp;                        // 0xDC bdat 'reward_exp' * 10 (txt_exp pane; name-guess)
    u32 mRewardMoney;                      // 0xE0 bdat 'reward_money' * 10 (txt_gold00 pane; name-guess)
    u8  mRewardMesKind;                    // 0xE4 bdat 'reward_mes' kind (1=message-only, 3=no item reward; name-guess)
    u32 mSavedPadFlags;                      // 0xE8 pad flags saved in ctor, restored by Term
};

// Quest-window object layout as seen by the CQuestWindow-unit free functions
// (installMoveHook / completeWindowOpen / enableAnimA / enableAnimB). Mirrors
// IUIWindow: the CTTask<IUIWindow> base occupies 0x00..0x54 (CProcess storage
// plus the two 12-byte pointer-to-member-function Move/Draw hooks at 0x3C and
// 0x48), followed by the quest-window fields recovered from the retail asm.
struct QuestWinObj {
    u8 pad0[0x3C];                           // 0x00 CTTask<IUIWindow> head
    CTTask<IUIWindow>::MoveFunc mMoveFunc;   // 0x3C Move ptmf hook (12B)
    CTTask<IUIWindow>::DrawFunc mDrawFunc;   // 0x48 Draw ptmf hook (12B)
    nw4r::lyt::Layout* mpLayout;             // 0x54 layout (enableAnimA/FC)
    u8 pad58[0x60 - 0x58];                   // 0x58
    u32 mChoiceResult;                       // 0x60 confirm result = cursor index + 1 (name-guess)
    u8 mPendingRemoval;                    // 0x64 IUIWindow pending-removal flag (closeQuestWindow sets 1; name-guess)
    u8 pad65[0x88 - 0x65];                   // 0x65
    u32 mpWindowArcFile;                     // 0x88 window-arc file handle (idle gate)
    u32 mpCommonArcFile;                     // 0x8C common-arc file handle (idle gate)
    u8 pad90[0x98 - 0x90];                   // 0x90
    nw4r::lyt::AnimTransform* mAnimA;        // 0x98
    nw4r::lyt::AnimTransform* mAnimB;        // 0x9C
    CCur18 mCursor;                          // 0xA0
    u32 mQuestId;                            // 0xB8 quest id (closeQuestWindow)
    u8 mWindowState;                           // 0xBC window state byte
    u8 padBD[0xC0 - 0xBD];                   // 0xBD
    s32 mCursorIndex;                          // 0xC0 cursor selection index (signed)
    u32 mForce;                            // 0xC4 bdat 'force' (0=two-choice, else single-choice; name-guess)
    u8 mReportOnly;                           // 0xC8 report-only flag (name-guess)
    u32 mCloseEffectIndex;                 // 0xCC effect-table index bound on close (bindIndexedEffect; name-guess)
    u32 mQuestFileDataPtr;                   // 0xD0 quest-name bdat file ptr (name-guess)
    u16 mRewardItemId0;                      // 0xD4 reward item id 0 (name-guess)
    u16 mRewardItemId1;                      // 0xD6 reward item id 1 (name-guess)
    u16 mRewardItemId2;                      // 0xD8 reward item id 2 (name-guess)
    u8 mRewardItemCount;                     // 0xDA reward item count/index (name-guess)
    u32 mRewardExp;                        // 0xDC bdat 'reward_exp' * 10 (txt_exp pane; name-guess)
    u32 mRewardMoney;                      // 0xE0 bdat 'reward_money' * 10 (txt_gold00 pane; name-guess)
    u8 mRewardMesKind;                     // 0xE4 bdat 'reward_mes' kind (1=message-only, 3=no item reward; name-guess)
    u32 mSavedPadFlags;                      // 0xE8 saved pad flags

    enum State {
        QUEST_WINDOW_STATE_INIT = 0,
        QUEST_WINDOW_STATE_OPEN_ANIM = 1,
        QUEST_WINDOW_STATE_RUNNING = 2,
        QUEST_WINDOW_STATE_CLOSING = 3
    };

    void enableAnimB();
};

// 12-byte Move-hook ptmf copied into +0x3C by installMoveHook (retail .data).
extern CTTask<IUIWindow>::MoveFunc gQuestWindowMoveFunc;

// 12-byte initial Move-hook ptmf copied into +0x3C by the ctor (retail .data).
extern u32 gQuestWindowInitialMoveFunc[3];

// Null pointer-to-member-function constant copied into the Move/Draw hooks.
extern u32 __ptmf_null[3];


extern u32 gQuestWindowRefCount;

// Quest-name table indexed by SearchThresholdIdx(mQuestId) then passed to
// BdatGetU8Direct (closeQuestWindow).
extern u32 gQuestBdatTables[];

// Quest-name table indexed by SearchThresholdIdx(mQuestId) then passed to getFP
// (onQuestFileEvent stores the file pointer at +0xD0).
extern const char* gQuestBdatTableNames[];

// refreshQuestContent jump-table item-name pointers (.sdata): passed as the first
// arg of BdatGetPtrDirect for the quest-slot name switch (cases 1, 3 and 4).

// Shared string table (placeQuestCursor pane names, closeQuestWindow messages).
extern char lbl_eu_804FEC84[];

// Cursor-position pane-name tables indexed by mCursorIndex (placeQuestCursor):
// each entry's 4 bytes spell the pane name passed to FindPaneByName. Non-const
// with a fixed small size keeps the indexed loads sda21-based (incomplete or
// const arrays go to .rodata/.data with absolute addressing).
extern f32 lbl_eu_80667178[2];
extern f32 lbl_eu_8066717C[2];

// closeQuestWindow loop scaling / rounding constants (.sdata2).
extern const f32 lbl_eu_8066713C;
extern const f32 lbl_eu_8066714C;
extern const f64 lbl_eu_80667150;
extern const f64 lbl_eu_80667158;
extern const f64 lbl_eu_80667160;

// closeQuestWindow 5-byte window-name patch table: the leading word holds float
// bits (read as raw bytes into a stack buffer) plus a trailing byte.
extern const u32 lbl_eu_80667144;
extern const u8 lbl_eu_80667148;

// Anim-completion sentinel float (completeWindowOpen waits on mAnimA against it).
// `const` hoists the sdata2 load above the frame stores (CArtsInfo pattern).
extern const f32 lbl_eu_80667140;


extern const char* gQuestCommonArcNames[];

// Window arc path pointer (.sdata) fed to CDeviceFile::readFile (Init).
extern const char* gQuestWindowArcPath;

// CfPadTask teardown float (.sdata2) passed to setInputDisableTime in the dtor.
// `const` hoists the sdata2 load above the frame stores (CArtsInfo pattern).
extern const f32 lbl_eu_80667138;

// cbRenderBefore busy flag (.sbss; bit 0x200000 gates the draw).
extern u32 gmPauseFlags;


// C-ABI imports for the quest-window free functions. These retail symbols are
// unmangled, so they must stay C linkage to stop MWCC appending a
// __F<argtypes> suffix to the call reloc names.
extern "C" {
// cursor visibility setter (CCur)


// cursor per-frame update (CCur)
// cursor draw

// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
// ~UnkClass_8045F564 is a real C++ dtor; MWCC emits its call from the owner.
// ~IUIWindow is declared in kyoshin/IUIWindow.hpp and defined in this TU.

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


int Col6_ScanItemSlots_D310();
void Col6_ReserveBoxSlot_D3A0();
int UIWin_CreateCol6Check();
void UIWin_CreateItemMulti(u32, u32, u32, u32, u32, u32, u32, u32, u32);

void CItemBlock_setCount(s32 value);

// CUICfManager font helpers (onQuestFileEvent binds the font and rebuilds the
// cursor). CUICfManager_getPackedFont9C returns the font string, CUICfManager_getArcResourceAccessor the shared
// arc accessor.

// BDAT archive attach helpers (onQuestFileEvent common-archive branch).

// Quest-content helpers (refreshQuestContent). The *_E4/58/2C functions return raw
// u32 values that the caller masks explicitly with & 0xFFFF (retail keeps the
// unmasked value in a callee-saved register between the call and the mask).


void UIWin_CreateMenuUpdate(u32, u32, u32, u32);


// Copy 2 floats from src to self+0x4C (refreshQuestContent cursor-pane placement).
}
#include "kyoshin/KyoshinHeap.hpp"
IUIWindow* UIWin_CreateSysWin0(const char* str, void* arg1, u32 arg2);
u32 PTNotice_IsActive_3C10();                       // party-change notice screen active?
u32 CtrlObjectParam_GetWorkField50();
void CtrlObjectParam_SetWorkField50(u16);
u32 GetItemMulti_IsActiveFlag();
u32 menuPTStateIsActive();                       // party-state screen active?
void* CItemBlock_getPtr20E8();

// Same-TU quest-window free functions. The retail names are unmangled, so the
// calls from updateWindow keep C linkage (the definitions below inherit it).
extern "C" {
void updateWindow(QuestWinObj* win);
void completeWindowOpen(QuestWinObj* win);
void enableAnimA(QuestWinObj* win);
void handleQuestInput(QuestWinObj* win);
void closeQuestWindow(QuestWinObj* win);
void placeQuestCursor(QuestWinObj* win);
CQuestWindow* createQuestWindow(CProcess* parent, u32 arg1, u32 arg2, u32 arg3);
// CQuestWindow::OnFileEvent tail-calls onQuestFileEvent with this - 0x6C; the
// event's file handle selects the window-arc (mpWindowArcFile) or common-archive
// (mpCommonArcFile) build branch. refreshQuestContent refreshes the window content after
// either branch completes.
bool onQuestFileEvent(CQuestWindow* win, CEventFile* event);
void refreshQuestContent(CQuestWindow* win);
}

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"

// Retail .sbss pointer (global-scope data symbols are not mangled by MWCC).
// The object is the real CQuestWindow; isQuestWindowOpen reads its +0xDA byte.
extern CQuestWindow* spQuestWindow;

u32 getQuestWindow();
void resetQuestWindow();
bool isQuestWindowOpen();

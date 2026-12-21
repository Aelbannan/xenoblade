#pragma once

#include <types.h>
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/CTagProcessorApi.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CScrollBar.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUICf.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"

class CTitleAHelp;

#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

// One 16-byte row of the arts table (SArts319AC +0x2C), indexed by
// (top row + cursor offset).
struct SArts32C78Row {
    u8 field_0x00;          // art id (matched against getArtsSlotRC)
    u8 field_0x01;          // pc_arts index
    u8 field_0x02;          // level (below 10 draws the numeric gauge)
    u8 _pad03;
    u16 field_0x04;         // name message id
    u16 field_0x06;         // sub message id
    u8 field_0x08;          // pane-offset flag selects (f30)
    u8 field_0x09;          // pane-offset flag selects (f31)
    u8 _pad0A[2];
    char* field_0x0C;       // description text id for LayoutSetTextBoxFmtValue
};

// Character selector at CArtsList +0x124 (0x24 bytes), constructed by
// __ct__80231950 with the menu's label layout and arc accessor. Owns the
// info-window layout (0x08) and its close/open anims (0x0C/0x10), the
// selected character index (0x14) and the list of selectable characters
// (0x19, count at 0x21).
class SArtsSub8022FA58Short {
public:
    SArtsSub8022FA58Short(nw4r::lyt::Layout* label, nw4r::lyt::ArcResourceAccessor* accessor);
    ~SArtsSub8022FA58Short();

    void rebuildUI();
    void release();
    void advance();
    void selectNext();
    void selectPrev();
    int getProgress();
    void shiftProgress(int amount);
    void completeLayoutOut();
    void completeLayoutIn();
    void refreshDisplay();
    void build();
    u8 getId(u32 idx);

    nw4r::lyt::Layout* field_0x00;               // 0x00 label layout
    nw4r::lyt::ArcResourceAccessor* field_0x04;  // 0x04 arc accessor
    nw4r::lyt::Layout* field_0x08;               // 0x08 info-window layout
    nw4r::lyt::AnimTransform* field_0x0C;        // 0x0C close anim
    nw4r::lyt::AnimTransform* field_0x10;        // 0x10 open anim
    u8  field_0x14;        // selected character index (absolute 0x138)
    u8  field_0x15;        // armed (absolute 0x139, CMenuArtsSet_setArmedFlag)
    u8  field_0x16;
    u8  field_0x17;
    u8  field_0x18;        // layout phase
    u8  field_0x19[8];     // 0x19-0x20 selectable character ids
    u8  field_0x21;        // character count
    // 0x22-0x23: tail alignment padding - must stay unnamed so the struct
    // assign skips it (a named pad member would be copied memberwise)
};

// Arts-slot window at CArtsList +0x148 (0x2C bytes), constructed by
// __ct__8023042C: two layout drivers at 0x08/0x14 (AnimTransforms 0x0C/0x10
// and 0x18/0x1C), the slot cursor 0x20 (4 = the empty slot) and its busy
// copy 0x21, phase state 0x22-0x25, the character id 0x26, the busy flag
// 0x27 and the draw flag 0x28.
class SArts3042C {
public:
    SArts3042C(nw4r::lyt::Layout* label, nw4r::lyt::ArcResourceAccessor* accessor);
    ~SArts3042C();

    void load();
    void release();
    void advancePhases();
    void draw(nw4r::lyt::DrawInfo* info);
    void setCursorVisible(bool val);
    void cursorDown(int skipEmpty);
    void cursorUp(int skipEmpty);
    void syncSlots(u8 charId);
    void showPrimary();
    void claimSlot(s32 val);
    u8 getSelectedId();
    u8 getAvailFlag();
    u32 isWindowEmpty();
    void toggleBusy();
    void clampFromEmpty();
    void runLayoutOut();
    void runLayoutIn();
    void runTwinLayoutOut();
    void runTwinLayoutIn();
    void refreshCursor();
    void refreshBusyCursor();

    nw4r::lyt::Layout* field_0x00;               // 0x00 label layout
    nw4r::lyt::ArcResourceAccessor* field_0x04;  // 0x04 arc accessor
    nw4r::lyt::Layout* field_0x08;               // 0x08 layout driver 1
    nw4r::lyt::AnimTransform* field_0x0C;        // 0x0C
    nw4r::lyt::AnimTransform* field_0x10;        // 0x10
    nw4r::lyt::Layout* field_0x14;               // 0x14 layout driver 2
    nw4r::lyt::AnimTransform* field_0x18;        // 0x18
    nw4r::lyt::AnimTransform* field_0x1C;        // 0x1C
    s8  field_0x20;       // 0x20 slot cursor (absolute 0x168)
    s8  field_0x21;       // 0x21 busy-cursor copy
    u8  field_0x22;       // 0x22 enabled (absolute 0x16A)
    u8  field_0x23;       // 0x23 armed (absolute 0x16B)
    u8  field_0x24;       // 0x24 phase (layout in/out)
    u8  field_0x25;       // 0x25 twin phase
    u8  field_0x26;       // 0x26 character id
    u8  field_0x27;       // 0x27 busy (absolute 0x16F)
    u8  field_0x28;       // 0x28 draw enable
};

// Arts table at CArtsList +0x174 (0x130 bytes), constructed by
// __ct__802319AC with the menu's label layout, arc accessor and scroll bar.
// Two layout drivers at 0x08/0x14 (AnimTransforms 0x0C/0x10 and 0x18/0x1C),
// a signed row cursor 0x20/0x21 (row + top offset), phase state 0x22-0x25,
// the character slot at 0x26, and 16 rows of 16 bytes at 0x2C.
class SArts319AC {
public:
    SArts319AC(nw4r::lyt::Layout* label, nw4r::lyt::ArcResourceAccessor* accessor, CScrollBar* scrollBar);
    ~SArts319AC();

    void load();
    void release();
    void advancePhases();
    void draw(nw4r::lyt::DrawInfo* info);
    void scrollUp();
    void scrollDown();
    void pageUp();
    void pageDown();
    void fill(u8 charId);
    u8 getSelectedId();
    u8 getRowValue(int key);
    u16 getRowPct(int key);
    void bumpUsage(int key);
    int isRowSelectable(int key);
    int isAtTop();
    int isAtBottom();
    void resetCursor();
    void clampCursor();
    void toggleBusyPanes();
    void runLayoutOut();
    void runLayoutIn();
    void runTwinLayoutOut();
    void runTwinLayoutIn();
    void refreshCursor();
    void renderRows();

    nw4r::lyt::Layout* field_0x00;               // 0x00 label layout
    nw4r::lyt::ArcResourceAccessor* field_0x04;  // 0x04 arc accessor
    nw4r::lyt::Layout* field_0x08;               // 0x08 layout driver 1
    nw4r::lyt::AnimTransform* field_0x0C;        // 0x0C
    nw4r::lyt::AnimTransform* field_0x10;        // 0x10
    nw4r::lyt::Layout* field_0x14;               // 0x14 layout driver 2
    nw4r::lyt::AnimTransform* field_0x18;        // 0x18
    nw4r::lyt::AnimTransform* field_0x1C;        // 0x1C
    s8  field_0x20;       // 0x20 cursor row
    s8  field_0x21;       // 0x21 top row
    u8  field_0x22;       // 0x22 enabled
    u8  field_0x23;       // 0x23 busy
    u8  field_0x24;       // 0x24 phase (layout in/out)
    u8  field_0x25;       // 0x25 twin phase
    u8  field_0x26;       // 0x26 character slot
    // 0x27: alignment padding, kept unnamed so the struct assign skips it
    CScrollBar* field_0x28;   // 0x28 scroll bar (CScrollBar::PlaceThumb)
    SArts32C78Row mRows[16];  // 0x2C-0x12B
    u8  field_0x12C;      // 0x12C row count
    u8  field_0x12D;      // 0x12D busy-panes toggle
    u8  field_0x12E;      // 0x12E visible
};

// 8-word blocks reloaded by syncSlots onto the stack.
struct SArts308B0Block {
    const char* w[8];   // 0x20 bytes (MWCC counted word-copy loop)
};

// Arts-slot record lookup on the receiver returned by CActorParam_getArtsSet
// (plain-C retail symbol; sel is the demo/character gate complement).

class CArtsList : public IWorkEvent {
public:
    CArtsList();
    virtual ~CArtsList();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    int CMenuArtsSet_getReadyFlag();
    u32 CMenuArtsSet_isArtsInfoActive();
    void CMenuArtsSet_setArmedFlag(u8 val);
    u32 CMenuArtsSet_isSlotWindowEmpty();
    // Menu driver / state-machine helpers (defined in code_80231950.cpp).
    int CMenuArtsSet_isListBusy();
    void CMenuArtsSet_confirmLockedArt();
    void CMenuArtsSet_completeLayoutIn();
    void CMenuArtsSet_resetSubList();
    void CMenuArtsSet_completeLayoutOut();
    void CMenuArtsSet_teardown();
    int CMenuArtsSet_isBusy();
    void CMenuArtsSet_selectPrevChar();
    void artsStepAhead();
    void artsDriveMenu();
    void CMenuArtsSet_advanceIdle();
    void CMenuArtsSet_beginClose();
    void CMenuArtsSet_cursorUp();
    void CMenuArtsSet_cursorDown();
    void CMenuArtsSet_slotCursorUp();
    void CMenuArtsSet_slotCursorDown();
    void CMenuArtsSet_confirmSelect();
    int CMenuArtsSet_isWindowBusy();
    void CArtsList_startLoad();
    int CArtsList_isReady();
    void CMenuArtsSet_draw(nw4r::lyt::DrawInfo* info);
    void CMenuArtsSet_beginOpen();
    u32 CMenuArtsSet_getHelpMode();
    void CMenuArtsSet_refreshArtsInfo();
    void CMenuArtsSet_enterInteract();
    void CMenuArtsSet_returnFromInfo();
    void CMenuArtsSet_armSysWin();
    void artsStepState();
    int CMenuArtsSet_isLockedArtOpen();
    int CMenuArtsSet_isDemoLockedArt();
    void CMenuArtsSet_finishCloseAnim();
    void CMenuArtsSet_markLayoutsReady();

    UnkClass_8045F564 mMemRegion;   // 0x04 (0x10 bytes)
    CFileHandle* field_0x14;        // 0x14  file handle
    nw4r::lyt::ArcResourceAccessor* field_0x18;  // 0x18 arc accessor
    nw4r::lyt::Layout* field_0x1C;            // 0x1C main layout
    nw4r::lyt::AnimTransform* field_0x20;        // 0x20
    nw4r::lyt::AnimTransform* field_0x24;        // 0x24
    u8 field_0x28;                  // 0x28
    s32 field_0x2C;                 // 0x2C
    u8 field_0x30;                  // 0x30
    u8 field_0x31;                  // 0x31
    CScrollBar mScrollBar;          // 0x34 (0x40 bytes)
    CArtsInfo mSubObj74;            // 0x74 (0x74 bytes)
    CSysWin mSysWinE8;              // 0xE8 (0x3C bytes)
    SArtsSub8022FA58Short mSubObj124;   // 0x124 (0x24 bytes)
    SArts3042C mSubObj148;          // 0x148 (0x2C bytes)
    SArts319AC mSubObj174;          // 0x174 (0x130 bytes)
    u8 field_0x2A4;                 // 0x2A4
    u8 field_0x2A5;                 // 0x2A5
    u8 field_0x2A6;                 // 0x2A6
};

extern const float lbl_eu_80668638; // initial menu timer value (.sdata2)

// Arts-set menu: IUICf task base (0x00-0x57), the IScnRender render-callback
// subobject at +0x58, then the embedded widgets.
class CMenuArtsSet : public IUICf, public IScnRender {
public:
    CMenuArtsSet(CScn* scene)
        : mScene(scene), mBgTex(0), mTitleAHelp(0, 0), mList(), mState(0),
          mTimer(0.0f) {}
    virtual ~CMenuArtsSet();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuArtsSet* create(CProcess* parent, CScn* scene);
    static CMenuArtsSet* sInstance;

    CScn* mScene;           // 0x5C
    CBgTex mBgTex;          // 0x60
    CTitleAHelp mTitleAHelp; // 0x80
    CArtsList mList;        // 0xB8
    u8 mState;              // 0x360
    float mTimer;           // 0x364
};

// Arts-row palette byte store (defined in code_80231950.cpp).
void ArtsElem_setDataByte(cf::CtrlObjectParamArtsRow* rows, u8 val, u32 idx, u32 sub, u32 off);

// ---- imports folded from the former CMenuArtsSetImports.hpp ----
// Unit-private import declarations and helper views split out of
// CMenuArtsSet.hpp; included only by CMenuArtsSet.cpp.
#include "kyoshin/menu/CMenuArtsSet.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindow_Pane.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------
// OnFileEvent imports: mem-region resize / font / layout-text helpers
// (retail emits the unmangled names at the call sites).
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
// Actor-param refresh + player resolution tail of claimSlot.
#include "kyoshin/cf/object/CfObjectObj.hpp"

#include "kyoshin/cf/object/CfObjectPc.hpp"


// code_80135FDC helpers (retail C symbols; local decls because
// code_80135FDC.hpp cannot be co-included - BdatTouchStringCell signature clash).
// File-handle / arc-accessor teardown; retail symbols are the mangled C++
// names (closeFileHandle__FPP11CFileHandle etc.) so declare C++-linkage.
// Layout/anim binding helpers (code_80135FDC.cpp). C++ linkage: MWCC mangles
// buildLayout/bindLayoutAnimTransform to the retail names (buildLayout__FPPQ...).
// CSysWin teardown (defined in CSysWin.cpp, C symbol).

// .sdata2 floats for the layout-animation drivers (SArts3042C::runLayoutOut etc.).
// The driver's 1.0f/0.0f are now plain literals at their use sites; MWCC
// pools them into the same .sdata2 slots and keeps the hoisted lfs position
// (the old extern-const declarations were only needed for those pool loads).
// .sdata2 floats for SArts3042C::refreshCursor's 9-entry cursor position table.
extern const float lbl_eu_80668650;
extern const float lbl_eu_80668654;
// .sdata2 zero float for SArts319AC::load's pane-translate reset (VEC2).
extern const float lbl_eu_80668658;
// .sdata2 floats for CMenuArtsSet_completeLayoutIn's scroll-in vector (stack temp fed to
// CScrollBar::InitRootPane).
extern const float lbl_eu_80668678;
extern const float lbl_eu_8066867C;

// Word blocks copied by the arts-table cursor drivers (SArts319AC::refreshCursor copies
// the 5-word lbl_eu_8050AC4C, SArts3042C::refreshCursor the 9-word lbl_eu_8050ABB4) via
// MWCC's counted block-copy path (lwzu/stwu loop).
struct SArtsB88Block {
    const char* w[5];   // 0x14 bytes (pane names)
};
extern const SArtsB88Block lbl_eu_8050AC4C;
struct SArts316F8Block {
    const char* w[9];   // 0x24 bytes
};

// Per-character arts-list block copied onto the stack by SArts319AC::fill
// (18 bytes: nine {id,count} pairs, indexed by character; declared as
// words+tail so MWCC emits the counted block-copy loop).
struct SArts320C0Entry {
    u8 id;
    u8 count;
};
struct SArts320C0Block {
    u16 w[9];   // nine {id,count} pairs; flat array so MWCC emits the
                // counted block-copy loop (2x8 bytes + lhz tail)
};
extern const SArts320C0Block lbl_eu_8050ABFC;
// Scrollbar list rebuild (SArts319AC::fill tail).

// Window-arm chain used by CMenuArtsSet_armSysWin: build a label string pair then
// drive the CSysWin sub-object. sysWinApplyKind is already declared in
// CSysWin.hpp as (CSysWin*, u8).

// AnimRewindFrame is a flat C symbol (anim-frame check helper).

// Arts-element scan / character-data refresh (C symbols).

// BDAT string -> u16 (code_80135FDC.cpp). u32 3rd arg: retail passes the
// raw int (no clrlwi at the call site).
// sprintf (varargs): C declaration mirrors CArtsInfo.hpp (crclr cr1eq at
// the call site comes from the varargs ABI).
extern "C" int sprintf(char*, const char*, ...);

// ---------------------------------------------------------------------------
// artsMenuInput (per-frame input dispatch) callees
// ---------------------------------------------------------------------------
// Party-change notice gate (CUICfManager.cpp).
u32 MenuTutorialIsCreated();
// Dispatch helpers (defined in code_80231950.cpp).
// Scene/fade helpers (imports).
#include "kyoshin/CArtsInfo.hpp" // ArtsInfo_SetReadyFlag
// Title/help bar close + mode-set (CTitleAHelp.cpp; free C symbols - the
// member declarations in CTitleAHelp.hpp mangle differently).
// Member thunks called through their retail unmangled free-symbol forms by
// artsMenuInput (the member declarations mangle differently).

// ---------------------------------------------------------------------------
// Declarations shared by the two TUs the retail link keeps for this unit:
// CMenuArtsSet.cpp (the menu class) and code_80231950.cpp (the CArtsList /
// SArts* helper bodies). Kept here so neither .cpp duplicates them.
// ---------------------------------------------------------------------------
// BgTex_Release_3D9C: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_Tick_3D54: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_IsLoaded_3E34: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_Draw_3D7C: CBgTex member (kyoshin/CBgTex.hpp)
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
extern u32 gmPauseFlags; // mode bitfield (bit 21 = realtime event busy)
void artsMenuInput(CMenuArtsSet* menu);
extern const float lbl_eu_8066863C;     // 0x364 timer increment (.sdata2)
extern const float lbl_eu_80668640;
extern const float lbl_eu_8066865C;     // arts-list gauge scale (.sdata2)
extern const float lbl_eu_80668660;     // default pane offset x (.sdata2)
extern const float lbl_eu_80668664;     // alt pane offset x (row flag 0x34)
extern const float lbl_eu_80668668;     // alt pane offset x (row flag 0x35)
extern const double lbl_eu_80668670;    // int->double conversion bias (.sdata2)

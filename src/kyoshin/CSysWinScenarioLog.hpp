#pragma once

#include <types.h>
#include "nw4r/ut/ut_WideTagProcessor.h"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"

class CFileHandle;
class CScn;
class CBattleManagerView;

namespace nw4r { namespace lyt {
    class Layout;
    class AnimTransform;
    class ArcResourceAccessor;
    class DrawInfo;
    class Pane;
}}

// Render-callback APIs live on the real monolib CScn (monolib/scn/CScn.hpp,
// pulled in by CTaskGame.hpp at the cpp use site) - only a forward decl is
// needed here for the mScene pointer member.

class CSysWinScenarioLog : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CSysWinScenarioLog(CScn* scene);
    virtual ~CSysWinScenarioLog();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEventFile);

    CFileHandle* mFileHandle74;  // 0x74 (released by closeFileHandle in Term)
    CFileHandle* mFileHandle78;  // 0x78 (released by closeFileHandle in Term)
    /* 0x7c: UnkClass_8045F564 embedded region (dtor calls ~UnkClass_8045F564) */
    UnkClass_8045F564 mMemRegion;
    CScn* mScene;              // 0x8C owning scene (ctor param)
    /* 0x90 */ u8 mState;    // Move() state machine
    u8 _91[3];                 // 0x91-0x93
    nw4r::ut::WideTagProcessor* mpTagProcessor;  // 0x94 name-guess: installed on txt_sysmes01 via SetTagProcessor
    nw4r::lyt::ArcResourceAccessor* mpAccessor;  // 0x98
    /* 0x9c */ nw4r::lyt::Layout* mpLayout;
    /* 0xa0 */ nw4r::lyt::AnimTransform* mpAnim;
};

// Term() helper view: a layout object's vtable-slot-2 method (retail vtable
// offset 0x8, called with argument 1 before dropping the layout reference).
// With -RTTI the prefix shifts index N to offset (N+2)*4, so index 0 lands
// exactly on 0x8. A genuine virtual call makes MWCC emit the retail r12-chain
// (`lwz r12,0(rN); lwz r12,0x8(r12); mtctr; bctrl`).
class CSysWinLayoutSlot2View {
public:
    virtual void mSlot2(u32 arg);   // index 0 -> vtable 0x8
};

// SysWinLog_GateDevice vtable view on the device object: with -RTTI, index N sits at
// vtable offset (N+2)*4, so mAt9C (index 37) lands on 0x9c and mAt2BC (index
// 173) on 0x2bc. The slab virtuals are padding to reach those indices.
// Minimal intrusive singly-linked list node used by the battle-list scans
// in this unit (next pointer at +0x00).
struct CSysWinListNode {
    CSysWinListNode* next; // +0x00
};


// SysWinLog_CheckOpenGate view: the owner's +0x4 sub-object carries a virtual at vtable
// offset 0x30 returning an object whose field_0 feeds the testActorStatus
// arts-state gate. With -RTTI, index N sits at (N+2)*4, so mAt30 (index 10)
// lands on 0x30.
struct CSysWinSubResult {
    u32 field_0;                     // +0x0
};
struct CSysWinOwnerSubView {
    u8 _0[4];
    void* field_0x4;                 // +0x4
};
// SysWinLog_OpenContent texture-result view: the GetResource result carries a dims
// pointer at +0x8 (u16 width at +2, u16 height at +0).
struct CSysWinTexDims {
    u16 field_0x0;            // +0x0 height
    u16 field_0x2;            // +0x2 width
};
struct CSysWinTexMeta {
    u8 _0[0x8];
    CSysWinTexDims* field_0x8;  // +0x8
};

// u16 -> f32 conversion helper (CfTFile.cpp convention): build the
// 0x43300000-prefixed bit pattern in memory and subtract the named 2^52
// sdata2 magic (lbl_eu_80668AD8) so the pool reloc matches retail instead of
// an MWCC-synthesised @N entry.
union CSysWinF64Conv {
    u32 w[2];
    double d;
};

// SysWinLog_SweepSlotPressure view: character-slot entry at +0x3534 of the CtrlObjectParam_GetCharEntry
// data (0xC4 stride; five sub-slot pointers at +0x20..+0xA0, 0x20 apart).
struct CSysWinCharSlot {
    u8 _0[0x20];
    void* sub0;             // +0x20
    u8 _24[0x40 - 0x24];
    void* sub1;             // +0x40
    u8 _44[0x60 - 0x44];
    void* sub2;             // +0x60
    u8 _64[0x80 - 0x64];
    void* sub3;             // +0x80
    u8 _84[0xA0 - 0x84];
    void* sub4;             // +0xA0
    u8 _A4[0xC4 - 0xA4];
};

// Battle-manager view used by SysWinLog_PollBattleEnd: the list sentinel node lives at
// +0x48 and the iteration counts nodes until it reaches the sentinel again.
struct CSysWinBattleMgrView {
    u8 _0[0x48];
    CSysWinListNode* mListSentinel; // +0x48
};

// Layout vtable hook: lets Move() call the nw4r Layout virtual at vtable
// offset 0x38 (14 slab padding virtuals then the slot-14 method).
class CSysWinLayoutHook {
public:
    virtual void s0();
    virtual void s1();
    virtual void s2();
    virtual void s3();
    virtual void s4();
    virtual void s5();
    virtual void s6();
    virtual void s7();
    virtual void s8();
    virtual void s9();
    virtual void sA();
    virtual void sB();
    virtual void mAt38(u32 arg);   // index 12 -> vtable offset 0x38
};

// Pad-button view used by Move() (button word at +0x4).
struct CSysWinPadView {
    u8 _0[4];
    u32 mButtons; // +0x4
};

// Type returned by SysWinLog_DriveCounters's per-object virtual calls (vtable offset
// 0x224): the field_0 scalar drives the 0x5d / 0x5e close comparison.
struct CSysWinDevEntry {
    u32 field_0;                          // +0x0
};

// arg2 view for SysWinLog_PollSequenceProgress: window/state dword at +0x74 (bit 8) and
// +0x78 (bit 1).
struct CScenarioLogArg2 {
    u8 _0[0x74];
    u32 field_0x74;                      // +0x74 (bit 8 = battle window)
    u32 field_0x78;                      // +0x78 (bit 1)
};

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - do not "fix" the mangled forms).
// Relocated from CSysWinScenarioLog.cpp so every TU that uses these symbols
// gets them from this header instead of inline pseudo-import declarations.
// ---------------------------------------------------------------------------

#include "kyoshin/cf/CBattleManager.hpp"
extern "C" u16  gNandTeardownFlag;          // pause / non-enemy-scene flag
extern "C" u16  gmGlobalFlag42;          // current area id (SysWinLog_DriveCounters gate)

extern "C" CSysWinScenarioLog* __ct__CSysWinScenarioLog(CSysWinScenarioLog* _this, void* param); // returns this

// Term / ctor imports (retail C-ABI names; the CfGameManager helper is Fv-mangled
// but takes a vestigial bool arg - same convention as isClassicController above).
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).

// C++-linkage helpers (MWCC mangles the plain names to the retail forms
// closeFileHandle__FPP11CFileHandle / releaseArcResourceAccessor__FPQ34nw4r3lyt19ArcResourceAccessor).

// Float thresholds used by SysWinLog_PollBattleEnd's player-range check.

// Scenario-log unit imports (SysWinLog_ScanDeviceOwners / SysWinLog_CheckOpenGate / SysWinLog_BuildLayout /
// SysWinLog_OpenContent / SysWinLog_SweepSlotPressure). Retail-unmangled C-ABI symbols.
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
extern "C" u32 Bdat_GetMaxRow_B1EC(void* fp);               // BDAT row count
#include "kyoshin/cf/CtrlRemoteApi.hpp"         // message-count lookup
// BdatGetU16Direct / BdatGetPtrDirect return wider-than-u16 values in retail; the
// call sites truncate with an explicit (u16) cast (see SysWinLog_OpenContent).
// BdatGetPtrDirect's third arg is the u16 row key; declared int so call sites
// control the clrlwi with an explicit cast.
extern "C" void* Bdat_GetTable_AA34();


// CSysWinScenarioLog::Move helpers.
u32  MenuTutorialIsCreated();
extern "C" u32  gmPauseFlags;
void SysWinLog_OpenContent(CSysWinScenarioLog* self);

// Retail-unmangled scenario-counter entry points defined in code_8028130C:
// their one canonical declaration lives in SysWinLogCounterApi.hpp.
#include "kyoshin/code_8028130C.hpp"

// Bottom-of-file helper definitions
// here so callers below emit a direct `bl` to the retail symbol instead of an
// inline body at each call site (retail calls them out-of-line).
extern "C" u32 __declspec(noinline) SysWinLog_BumpEventValue(u32 self, u32 arg);
extern "C" void __declspec(noinline) SysWinLog_QueueEvent(u32 self);
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"

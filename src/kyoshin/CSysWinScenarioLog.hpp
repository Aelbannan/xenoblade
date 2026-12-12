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
struct CScenarioLogOwner;
// Minimal intrusive singly-linked list node used by the battle-list scans
// in this unit (next pointer at +0x00).
struct CSysWinListNode {
    CSysWinListNode* next; // +0x00
};

// Actor/device-list walk used by SysWinLog_ScanDeviceOwners / SysWinLog_CheckOpenGate: the list
// returned by getListB28__Fv shares the CErrMesList shape (sentinel at
// +0x04, item pointer at +0x08 pointing at the embedded +0x3E9C sub-object).
struct CSysWinActorListNode {
    CSysWinActorListNode* next;  // 0x00
    u8 _04[4];                   // 0x04
    u8* object;                  // 0x08 - item (points at the +0x3E9C sub-object)
};
struct CSysWinActorList {
    u8* field_0x0;               // 0x00
    CSysWinActorListNode* sentinel;  // 0x04
};

// Voice/actor-manager list accessor (retail mangled name getListB28__Fv -
// plain C++ linkage reproduces the Fv suffix).
CSysWinActorList* getListB28();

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

// Sub-object structure used by SysWinLog_AdvanceOwnerLadder: the owner stores a pointer to a
// small sub-state object at +0x3F60 whose +0x8 points at an inner object with
// a u32 sub-state value at +0x18.
struct CScenarioLogSubInner {
    u8 _0[0x18];
    u32 field_0x18;                      // +0x18 sub-state value
};
struct CScenarioLogSub {
    u8 _0[0x8];
    CScenarioLogSubInner* field_0x8;     // +0x8
};

// SysWinLog_PollSequenceProgress / SysWinLog_AdvanceOwnerLadder / SysWinLog_DriveCounters argument view: a big object
// with a scenario-flag dword at +0x3F00 (bit 1 = gate), a u16 flag at
// +0x3E6C (bit 12), and an embedded player object whose address at +0x3E9C is
// compared against CfGameManager::getPlayer(0). The sub-state tracking fields
// (+0x3F28 u16 index, +0x3F60 sub-object pointer) are read by SysWinLog_AdvanceOwnerLadder.
struct CScenarioLogOwner {
    u8 _0[0x4];
    void* field_0x4;                     // +0x4 arts-state source object (SysWinLog_CheckOpenGate)
    u8 _8[0x3374 - 0x8];
    u32 field_0x3374;                    // +0x3374 device flags (SysWinLog_ScanDeviceOwners)
    u8 _3378[0x3E6C - 0x3378];
    u16 field_0x3E6C;                    // +0x3E6C flags (bit 12 = forced player)
    u8 _3E6E[0x3E9C - 0x3E6E];
    u8 field_0x3E9C;                     // +0x3E9C embedded player marker (address compared to getPlayer(0))
    u8 _3E9D[0x3F00 - 0x3E9D];
    u32 field_0x3F00;                    // +0x3F00 scenario flag word (bit 0 = gate)
    u8 _3F04[0x3F28 - 0x3F04];
    u16 field_0x3F28;                    // +0x3F28 sub-state index (0x8 -> base 3)
    u8 _3F2A[0x3F60 - 0x3F2A];
    CScenarioLogSub* field_0x3F60;       // +0x3F60 sub-state object
};

// Type returned by SysWinLog_DriveCounters's per-object virtual calls (vtable offset
// 0x224): the field_0 scalar drives the 0x5d / 0x5e close comparison.
struct CSysWinDevEntry {
    u32 field_0;                          // +0x0
};

// SysWinLog_DriveCounters arg0 view: the device object. Only the flag word at +0x3374
// is read directly here; the vtable calls are dispatched via the helpers below.
struct CSysWinDevice {
    u8 _0[0x3374];
    u32 field_0x3374;                     // +0x3374 flags
};

// SysWinLog_DriveCounters device-object vtable view: with -RTTI a virtual declared at
// index N lands at vtable offset (N+2)*4, so mAtE0 (index 54) sits on 0xE0 and
// mAt224 (index 135) on 0x224. Genuine virtual calls make MWCC emit retail's
// `lwz r12, 0(rN) / lwz r12, off(r12) / mtctr / bctrl` dispatch.
// SysWinLog_DriveCounters helper: invoke a virtual at a runtime vtable offset on a raw
// object pointer. MWCC cannot express these as member calls without emitting a
// whole new vtable, so the call goes through the object's stored vtable.
inline u32 csysWinCallE0(void* self) {
    return ((cf::CActorParam*)self)->CActorParam_getActorType();
}
inline CScenarioLogOwner* csysWinCall9C(void* self) {
    return (CScenarioLogOwner*)((cf::CActorParam*)self)->CBattleState_getOwner();
}
inline CSysWinDevEntry* csysWinCall224(void* self) {
    return (CSysWinDevEntry*)((cf::CActorParam*)self)->CActorParam_getBattleParams();
}

// Vtable view of the scenario-log owner's virtual table used by
// SysWinLog_GateOwner / SysWinLog_DrivePair: the dispatch target sits at retail vtable
// offset 0x28c. With -RTTI on, MWCC inserts a 2-entry (offset-to-top +
// typeinfo) vtable prefix, so a virtual declared at index N lands at vtable
// offset (N+2)*4: the 161 slab virtuals below place mAt28C at index 161 ->
// (161+2)*4 = 0x28c. A genuine virtual call makes MWCC emit the retail
// `lwz r12, 0(rN) / lwz r12, 0x28c(r12) / mtctr / bctrl` dispatch sequence.
// SysWinLog_GateOwner / SysWinLog_DrivePair helper: invoke the virtual at vtable offset
// 0x28c on a scenario-log owner object. Retail uses the returned device/window
// object as an argument to SysWinLog_DriveCounters.
inline CSysWinDevice* csysWinCall28C(CScenarioLogOwner* self) {
    return (CSysWinDevice*)((cf::CActorParam*)self)->CActorParam_getCopyParam();
}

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
extern "C" void* MapFx_ResolveOwner(void* source);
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
extern "C" void* __ct__CTagProcessor(void* self);


// CSysWinScenarioLog::Move helpers.
s32  MenuTutorialIsCreated();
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

#pragma once

#include <types.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "monolib/core/CViewFrame.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

// Verbatim-mangled import: the real retail CfGameManager::isClassicController
// takes the selector argument (call sites pass -1). The inline s16 overload
// in include/kyoshin/cf/CfGameManager.hpp drops it, so callers that need the
// argument use this declaration instead.

#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CModelDisp.hpp"
#include "kyoshin/CPartyState.hpp"
#include "kyoshin/menu/parts/CModelDispEquipClass.hpp"
#include "kyoshin/CEquipChange.hpp"
#include "kyoshin/CSysWin.hpp"
class CScn;
class CWorkThread;
class IScnRender;
class CProc;

// nw4r layout DrawInfo (full definition in <nw4r/lyt/lyt_drawInfo.h>;
// only a pointer is used in declarations here).
namespace nw4r { namespace lyt { class DrawInfo; } }


// Memory-accounting object used by PartyStateWin_PickAllocHandle: two signed counters at
// +0x00/+0x04 that are decremented by the freed size plus the 0x80 block
// header, after pinging the MEM1/MEM2 alloc handles.
struct CPartyStateWinMem {
    s32 field_0x0;   // 0x00
    s32 field_0x4;   // 0x04
};

// Byte view of the u32 window-state word (lbl_eu_806681E4) used by
// CPartyStateWin::RefreshTitleHelp: the word is copied to a stack local and indexed by the
// party-state selection value (retail: lwz/stw copy + lbzx index).
union CPartyStateWinWord {
    u32 word;     // 0x00
    u8 bytes[4];  // 0x00
};

/*
 * Party-state window object (US retail).
 *
 * Retail base list (lbl_eu_80535378): {IScnRender @+4, IWorkEvent @+0}, so
 * IWorkEvent is the primary base and IScnRender sits at +0x04. The compiler
 * vtable __vt__14CPartyStateWin holds the IWorkEvent slots, the IScnRender
 * sub-vtable with the @4@ thunks, and the appended cbRenderBefore override.
 * The six sub-objects are real members (retail ctor/dtor extab records list
 * their member-destroy actions).
 */
class CPartyStateWin : public IWorkEvent, public IScnRender {
public:
    CPartyStateWin(u32 arg1, u32 arg2);
    virtual ~CPartyStateWin();
    virtual void cbRenderBefore(CScn* scene);

    u32 mArg1;                             // 0x08 ctor arg 1
    u32 mArg2;                             // 0x0C ctor arg 2
    CScn* mScene;                          // 0x10 owning scene (0 until assigned)
    CView* mWork14;                        // 0x14 child view (0 until assigned)
    CTitleAHelp mTitleHelp;                // 0x18
    CModelDisp mModelDisp;                 // 0x50
    CPartyState mPartyState;               // 0x3038
    CModelDispEquip mModelDispEquip;       // 0x3090
    CEquipChange mEquipChange;             // 0x4150
    CSysWin mSysWin;                       // 0x6BA8
    u8 field_6BE4;                         // 0x6BE4
    u8 field_6BE5;                         // 0x6BE5 (CPartyStateWin::GetLatchFlag getter)
    f32 field_6BE8;                        // 0x6BE8 (ctor init)

    enum State {
        PARTY_STATE_OPEN = 0,
        PARTY_STATE_GATE_OPEN = 1,
        PARTY_STATE_PARTY_INPUT = 2,
        PARTY_STATE_SETTLE = 3,
        PARTY_STATE_REFRESH = 4,
        PARTY_STATE_EQUIP_INIT = 5,
        PARTY_STATE_GATE_EQUIP = 6,
        PARTY_STATE_EQUIP_INPUT = 7,
        PARTY_STATE_REBUILD = 8,
        PARTY_STATE_GATE_REOPEN = 9,
        PARTY_STATE_EQUIP_NEXT = 10,
        PARTY_STATE_EQUIP_PREV = 11,
        PARTY_STATE_EQUIP_REFRESH = 12,
        PARTY_STATE_WAIT_SYSWIN = 13,
        PARTY_STATE_SHORTCUT_OPEN = 14,
        PARTY_STATE_WAIT_SHORTCUT = 15,
        PARTY_STATE_EQUIP_EXIT = 16,
        PARTY_STATE_EQUIP_DISPLAY_WAIT = 17,
        PARTY_STATE_EQUIP_DISPLAY = 18,
        PARTY_STATE_EQUIP_MENU_OPEN = 19,
        PARTY_STATE_MARK_EQUIP_ACTIVE = 20
    };

    void OpenWindow();
    void TeardownWindow();
    void FrameStep();
    int GetLatchFlag();
    void StepPartySub();
    int QueryMenuClose();

private:
    // Per-state handlers dispatched by FrameStep on field_6BE4.
    void StateOpen();
    void StateGateOpen();
    void StatePartyInput();
    void StateSettle();
    void StateRefresh();
    void StateGateEquip();
    void StateEquipInput();
    void StateRebuild();
    void StateGateReopen();
    void StateEquipNext();
    void StateEquipPrev();
    void StateEquipRefresh();
    void StateShortcutOpen();
    void StateEquipExit();
    void StateEquipDisplay();
    void StateEquipMenuOpen();
    void StateMarkEquipActive();
    void RefreshTitleHelp();
};

// ---- imports folded from the former CPartyStateWinImports.hpp ----
// Unit-private imports, copy views and helper structs of the CPartyStateWin
// translation unit (kept out of CPartyStateWin.hpp so that including the class
// does not pull these flat declarations into unrelated units).

#include "monolib/util/MemManager.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
namespace cf { class CfObjectMove; }
#include "kyoshin/CPartyStateWin.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// C-linkage imports for the embedded CModelDispEquip region (retail names are
// unmangled; the definitions live in kyoshin/menu/parts/CModelDispEquip.cpp
// with the same extern "C" symbols). Return types are int where the retail
// call sites cmpwi the result directly (an u8 return would make MWCC emit a
// normalizing rlwinm before the compare).
class CModelDispEquip;

// C-linkage import for the embedded CEquipChange sub-object used by
// CPartyStateWin::StateRebuild (retail unmangled name; int return so the retail cmpwi
// compares r3 directly).

// C-linkage imports for the embedded CPartyState / CModelDisp / CEquipChange
// sub-objects (retail unmangled names; CModelDisp.cpp / CEquipChange.cpp
// define the same symbols). int returns where the retail cmpwi's the call
// result directly (an u8 return would add a normalizing rlwinm).
void setupPartySelect(CPartyState*);

// Per-frame party-state input handlers used by CPartyStateWin::StatePartyInput's pad chain
// (retail unmangled; CPartyState.hpp cannot be included here). int returns
// where the retail cmpwi's the call result directly.
void cancelPartySelect(CPartyState*);
void func_801FD594(void* self);
void stepPartySelectBack(CPartyState*);
void stepPartySelectFwd(CPartyState*);
void pageDownPartySelect(CPartyState*);
void pageUpPartySelect(CPartyState*);
void confirmPartySelect(CPartyState*);
void startPartyPanelClose(CPartyState*);

// C-linkage imports for the embedded CTitleAHelp sub-object (retail unmangled
// names; CTitleAHelp.cpp defines the same symbols). isInitialized is a real
// member (see CTitleAHelp.hpp).

// String-pool lookup helper (retail unmangled; also declared in
// CMenuKizunagram.hpp) and the string pool it indexes.

// C-linkage CSysWin helper imports (retail unmangled names, defined in
// CSysWin.cpp / CEquipChange-adjacent units).


// CfGameManager controller-type query. Retail materializes r3=-1 into the
// pre-mangled Fv symbol; the inline s16 wrapper in CfGameManager.hpp would
// discard the arg when inlined, so bind the verbatim retail name with the
// int arg (same scheme as CSysWin.hpp / CMenuSkipTimer.hpp).

// UI sound effect (playUISound__FUl). C++ linkage so MWCC emits the mangled
// retail name.

// C-linkage imports for the embedded CPartyState sub-object used by
// CPartyStateWin::StateSettle / CPartyStateWin::RefreshTitleHelp. func_801FD5C4 returns u8 here (the caller
// masks at use sites, retail has no post-call rlwinm); isPartyReady returns
// int (retail cmpwi's the call result directly).
extern "C" u8 func_801FD5C4(CPartyState*);

// Party-state selection getter used by CPartyStateWin::StateRefresh's equip-display refresh
// (retail unmangled; distinct from func_801FD5C4 above). Returns u8 here
// (the caller masks the result with clrlwi at the use site).

// UI sound/announce helper (retail unmangled; declared in
// CfGameManagerUnityHelpers.hpp, which is not included here).
void UIBattleReleaseAll();

// CTitleAHelp byte-setter (retail unmangled; CTitleAHelp.hpp cannot be
// included here).

// Party-size byte / config-word lookups (retail unmangled; also declared in
// CPartyState.hpp / CMapSel.hpp, which cannot be included here).
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Scene object behind the common-archive alloc handle; its alloc-handle
// getter (retail unmangled, same declarations as CPartyState.hpp).

// Window-state word read by CPartyStateWin::RefreshTitleHelp (.sdata, retail unmangled). const
// lets MWCC hoist the sda21 load above the frame stores (retail shape -
// MWCC_CASES "extern const float" pattern).
extern const u32 lbl_eu_806681E4;

// Composite vtable written by the ctor at +0x00/+0x04 (owned by another
// .data unit; +0x88 is the secondary interface vtable offset).

// The ctor's initial field_6BE8 value and the equip-input timer step/clamp are
// plain 0.0f / 1.0f / 10.0f literals in the .cpp (compiler-emitted .sdata2 pool).

// Global mode bitfield (bit 0x400 gates the party-window render).
extern u32 gmPauseFlags;

// CTaskGame / render-gate helpers (retail pre-mangled names; same scheme as
// CMenuKizunagram.hpp - the full CTaskGame.hpp pulls broken monolib umbrella
// headers, so only a forward decl is used here).
class CTaskGame;

// Sub-object render helpers taking a DrawInfo (retail unmangled).
void drawPartyState(CPartyState*, nw4r::lyt::DrawInfo*);



// 2x s16 pair / 4x s16 quad views for PartyStateWin_BuildS16Quad (retail lha/sth copy).
struct CPartyStateS16Pair { s16 x, y; };
struct CPartyStateS16Quad { s16 x, y, z, w; };

// C-linkage sibling copy helper (retail unmangled name). Returns dst so the
// CPartyStateWin::FrameStep call site can pass the copied quad straight to setRect
// (retail: mr r4, r3 after the bl). The body keeps dst in r3 throughout, so
// `return dst` adds no instructions (byte-identical to the void form).
CPartyStateS16Quad* PartyStateWin_BuildS16Quad(CPartyStateS16Quad* dst,
                                               const CPartyStateS16Pair* srcA,
                                               const CPartyStateS16Pair* srcB);

// Source view of PartyStateWin_BuildRectQuad's second argument: an embedded CViewFrame at
// 0x1DC whose content origin (mContent.x/y at frame +0x54/0x56) doubles as the
// s16 pair at 0x230/0x232 read by the offset computation.
struct CPartyStateWinRectSrc {
    u8 _pad00[0x1c8];              // 0x000..0x1C8
    CPartyStateS16Pair mPair1C8;   // 0x1C8
    u8 _pad1CC[0x1dc - 0x1cc];     // 0x1CC..0x1DC
    CViewFrame mFrame1DC;          // 0x1DC (mContent.x@0x230, mContent.y@0x232)
};

// Title-help idle check. The retail symbol is the C++-mangled member name, so
// it is referenced under C linkage with that literal name (repo-wide pattern
// used by CMenuOption/CMenuShopBuy/...); int return avoids the u8-normalizing
// rlwinm at the call sites (retail cmpwi's the result directly).


// Sub-object teardown helpers used by CPartyStateWin::TeardownWindow (retail unmangled; the
// embedded CTitleAHelp/CModelDisp/CPartyState/CEquipChange/CSysWin headers
// cannot be included here). ModelDispEquip_ResetDisplay is declared above.
void termPartyState(CPartyState*);

// Effect-task scene unregister helper (retail unmangled; defined in
// CTaskGameEff.cpp). CPartyStateWin::TeardownWindow calls it unconditionally with the owning
// scene before removing the render callback.
void unregisterEffectScene(CScn*);

// Equip-change / sys-win settle checks used by CPartyStateWin::StateRefresh's gate (retail
// unmangled; int returns so the retail cmpwi compares r3 directly).

// Per-frame sub-object update helpers used by CPartyStateWin::FrameStep's tail (retail
// unmangled; the embedded sub-object headers cannot be included here).
void advancePartyPanel(CPartyState*);

// C-linkage imports for the embedded CEquipChange / CSysWin / CModelDispEquip
// sub-object handlers used by CPartyStateWin::StateEquipInput's pad-dispatch chains (retail
// unmangled; the embedded sub-object headers cannot be included here).
// u8/u16 returns where the retail masks the call result (clrlwi) before
// comparing; int returns where the retail cmpwi's the call result directly.

// Shared window object pointer value (.sdata, retail unmangled; PartyStateWin_GetSharedWinObj
// returns it, CPartyStateWin::FrameStep reads its stored s16 pair at +0x1C8).
extern u32 gmCurrentView;

// CModelDispEquip select-slot setter used by CPartyStateWin::StateRefresh (retail unmangled;
// the value is masked to u8 at the call site, but the parameter is int: the
// CPartyStateWin::StateEquipRefresh call site passes -1 as a full word).

#include "monolib/util/MemManager.hpp"
namespace cf { class CfObjectMove; }

// The CfObjEnumList helper family is declared with opaque void* parameters
// repo-wide (CAIAction.hpp / CItemBoxGrid.hpp): typed parameters would make
// extern "C" re-declarations clash (10197 illegal function overloading) in
// TUs that include both headers. ABI is unchanged.
extern "C" void* getCfObjectPc__FPQ22cf12CfObjectMove(void* objMove);
namespace cf { class CfObjectPc; }

// 6-argument party-window gauge record filled by PartyStateWin_InitGaugeRecord and handed to
// CScnNw4r::create by the factory.
struct PartyGaugeRecord {
    u32 field_0;   // 0x00
    u32 field_4;   // 0x04
    f32 field_8;   // 0x08
    u16 field_C;   // 0x0C
    u16 gauge[10]; // 0x0E..0x22
    u16 field_22;  // 0x22
};

// Factory imports (retail unmangled names; the embedded sub-object headers
// cannot be included here - see the forward-decl note at the top).
// CTitleAHelp::CTitleAHelp_load() is declared in kyoshin/CTitleAHelp.hpp.
void loadPartyLayoutArc(CPartyState* self);
void PartyStateWin_BuildRectQuad(CPartyStateS16Quad* dst, CPartyStateWinRectSrc* obj);
void PartyStateWin_SetViewClearColor(CView* view, const ml::CCol4& color);
// Defined with C++ linkage in CTaskGameEff.cpp; declared here to match.
void registerEffScene(CScn* scn);
class CScnVirtualLight;
extern "C" CScnVirtualLight* getField5C(CScn* scn);
class CProcess;
class CScnNw4r;

// Task-game field readers (defined in this TU): the thread at +0x6C and the view at +0x70.
class CView;
CWorkThread* PartyStateWin_GetGameThread(CTaskGame* game);
CView* PartyStateWin_GetGameView(CTaskGame* game);
u32 PartyStateWin_GetSharedWinObj(void);

// Sibling helpers defined later in this TU (retail unmangled names).
void PartyStateWin_PushRingRecord(CView* view, u32 flag);
extern "C" CPartyStateWinMem* PartyStateWin_InitMemCounters(CPartyStateWinMem* self);
void PartyStateWin_InitGaugeRecord(PartyGaugeRecord* rec, u32 a, f32 f, u16 b, u16 c,
                              u16 d);
extern "C" mtl::ALLOC_HANDLE PartyStateWin_PickAllocHandle(CPartyStateWinMem* self, s32 size);
// Equip-display pad-chain targets used by CPartyStateWin::StateEquipDisplay (retail unmangled;
// the CModelDispEquip header cannot be included here).

// CTitleAHelp idle check distinct from (retail
// unmangled; int return so the caller cntlzw/srwi-normalizes it)->func_801C4124().

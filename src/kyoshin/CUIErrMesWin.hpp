#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CTitle.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "monolib/math/Random.hpp"
#include "kyoshin/cf/voice/CCharVoice.hpp"
#include <nw4r/math/math_types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// CSysWin advance helper (retail C-linkage; same declaration as CSystemWindow.hpp).

// CSysWin content setters / advance-close helpers (retail unmangled names,
// defined in CSysWin.cpp). sysWinApplyKind is declared by CSysWin.hpp.

// Pane-name format helper (code_80135FDC.cpp, retail unmangled name).

// String pool used by ErrWin_LoadText_4F40's error message.
extern char lbl_eu_805135E0[];


// cf::CfGameManager helper. Retail names it with the no-arg Fv suffix, but the
// call site passes three zero args; declare the retail symbol verbatim under
// C linkage so calls bind to it (same pattern as isClassicController in CSysWin.hpp).
extern "C" void lookupEffectForResource__Q22cf13CfGameManagerFv(int, int, int);

// cf::CfGameManager error-message helper (ErrWin_RegEntryS1_48E4 dispatches 0x29/0x24).
// Retail ships the no-arg-Fv mangled name verbatim; keep it under C linkage so
// the call site binds to the retail symbol (same pattern as lookupEffectForResource).
extern "C" void createBattleEffect__Q22cf13CfGameManagerFv(u32, u8*);

// Capsule geometry types used by ErrWin_PlayVoice_5254. nw4r defines these in
// math_geometry.cpp (not in the shipped headers); identical layout here so the
// IntersectionCapsule call binds to the retail mangled symbol.
namespace nw4r {
namespace math {
struct SEGMENT3 {
    VEC3 a;  // 0x00
    VEC3 b;  // 0x0C
};
struct CAPSULE {
    SEGMENT3 segment;  // 0x00
    f32 radius;        // 0x18
};
bool IntersectionCapsule(const CAPSULE* pCapsule0, const CAPSULE* pCapsule1);
}  // namespace math
}  // namespace nw4r

// Global window-active flags cleared by the Term functions (.sbss words).
extern u32 lbl_eu_80664C28;

// Sub-object embedded at CErrMesEntry +0x09, managed by the func_802B5148 /
// ErrWin_UpdateSub_515C / ErrWin_ClearAllLists_58A4 family. Its first byte is an active flag;
// the rest of the layout is opaque to this TU.
struct CErrMesSub {
    u8 field_0;  // +0x00 - active flag
    void Win_UpdateSub(int flag);
    void Win_ClearAllLists();
};

// Error-message record (func_802B48A0 / func_802B48B8 family).
struct CErrMesEntry {
    /* 0x00 */ u32 field_0;
    /* 0x04 */ s32 field_4;   // state word (retail compares it signed: cmpwi)
    /* 0x08 */ u8 field_8;
    /* 0x09 */ CErrMesSub sub;  // embedded sub-object
};

// Error-message sub-object update (defined in this TU; declared extern "C" +
// noinline so ErrWin_ResetRecord_4B84's call stays a direct `bl func_802B5148` instead
// of an inlined stub body).
extern "C" __declspec(noinline) void func_802B5148(CErrMesSub* self);

// Layout DrawInfo setup helper - retail emits the mangled name
// SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo, so it is a plain C++ declaration.

// Circular-list views used by ErrWin_ClearAllLists_58A4's active-flag sweeps. The lists
// returned by getListB28__Fv / getReslistC08 share the same shape: the
// sentinel head lives at +0x04 and each node carries its item at +0x08.
struct CErrMesListNode {
    CErrMesListNode* next;  // 0x00
    u8 _04[4];              // 0x04..0x07
    u8* object;             // 0x08 - item (points at the +0x3E9C sub-object for the actor lists)
};
struct CErrMesList {
    u8* field_0x0;          // 0x00
    CErrMesListNode* sentinel;  // 0x04
};

// Voice/actor-manager list accessor (retail mangled name getListB28__Fv -
// plain C++ linkage reproduces the Fv suffix).
CErrMesList* getListB28();

// Enemy-manager list accessor (retail unmangled C symbol).
CErrMesList* getReslistC08();

// Record base recovered from a list item by subtracting 0x3E9C (the item
// points at the embedded CfObjectMove sub-object). ErrWin_ClearAllLists_58A4 clears the
// +0x4590 active flag on every live record.
struct CErrMesRecord {
    u8 _00[0x4590];
    u8 field_0x4590;  // active flag
};

// Enemy record view for ErrWin_ClearAllLists_58A4's third sweep (byte at +0x6F4).
struct CErrMesEnemyObj {
    u8 _00[0x6F4];
    u8 field_0x6F4;  // active flag
};

// Owner object for ErrWin_RegEntryS1_48E4: battle-object-like layout with the embedded
// CfObjectMove at +0x3E9C (its address is passed to createBattleEffect), a flag
// word at +0x3F00 (bit 1 = battle active) and a comparison word at +0x3F10.
struct CErrMesOwner {
    u8 _00[0x3E9C];             // 0x00..0x3E9B
    u8 field_0x3E9C;            // 0x3E9C - embedded CfObjectMove sub-object
    u8 _3E9D[0x3F00 - 0x3E9D];  // 0x3E9D..0x3EFF
    u32 field_0x3F00;           // 0x3F00 - flag word (bit 1 = battle active)
    u8 _3F04[0x3F10 - 0x3F04];  // 0x3F04..0x3F0F
    u32 field_0x3F10;           // 0x3F10 - comparison word
};


// CfObjectMove-like view (MapFx_ResolveOwner result / error-message owner): the
// embedded CObjectParam sub-object sits at +0x3E9C and its +0x4C virtual
// (CObjectParam_getSelfObjectId) returns the actor/action id fed to
// findObjectById.
struct CErrMesObjView {
    u8 _00[0x3E9C];
    cf::CObjectParam objectParam;  // +0x3E9C
};

// Voice/actor record base (MapFx_ResolveOwner result, e.g. ErrWin_PlayBattleVoice_5970's actor
// sources and ErrWin_PlayVoice_5254's candidate): vtable at +0 is the real actor
// table (cf::CActorParam lineage; the voice-idle check is slot 138 at 0x2BC
// via CActorParam_isBattleLocked, same as CVS_THREAD_HAGE / CBattleManager),
// +0x4 is the actor-state sub-object (slot 0x30 via cf::CHelpBattleSub4::vf30
// from CTitle.hpp), and +0x3E9C is the embedded voice-owner interface
// (getPosition at 0xAC). Plain data - the pad vtables are gone.
struct CErrMesVoiceHandle {
    void* vtable;               // 0x00 - real actor vtable
    cf::CHelpBattleSub4* unk4;  // 0x04 - actor-state sub-object
    u8 _08[0x3E9C - 0x08];      // 0x08..0x3E9B
    CVoiceOwnerIntf sub;        // 0x3E9C - embedded voice-owner interface
};

// d80 scene-object view
struct CErrMesD80 {
    u8 _00[0x10C];
    f32 field_0x10C;  // +0x10C x
    f32 field_0x110;  // +0x110 y
    f32 field_0x114;  // +0x114 z
};

// Voice-list record (ErrWin_PlayVoice_5254 sweep 1): the list item points at the
// embedded +0x3E9C sub-object, so the record base is item - 0x3E9C; the
// active flag lives at +0x4590.
struct CErrMesVoiceRecord {
    u8 _00[0x3E9C];
    CVoiceOwnerIntf sub;         // +0x3E9C - embedded voice-owner interface
    u8 _3E9D[0x4590 - 0x3E9D];   // 0x3E9D..0x458F
    u8 field_0x4590;             // +0x4590 active flag
};

// Gimmick-record sub-object (ErrWin_PlayVoice_5254 sweep 2): the +0x3E9C sub-object
// carries per-record capsule parameters at +0x63C / +0x640.
struct CErrMesGimmickSub : CVoiceOwnerIntf {
    u8 _04[0x63C - 0x04];
    f32 field_0x63C;  // +0x63C capsule radius
    f32 field_0x640;  // +0x640 capsule offset-y
};

// Gimmick record (ErrWin_PlayVoice_5254 sweep 2): same embedding as the voice
// record; item points at the +0x3E9C sub-object.
struct CErrMesGimmickRecord {
    u8 _00[0x3E9C];
    CErrMesGimmickSub sub;       // +0x3E9C
    u8 _3E9D[0x4590 - 0x3E9D];
    u8 field_0x4590;             // +0x4590 active flag
};

// Enemy record (ErrWin_PlayVoice_5254 sweep 3): the list item points at the record
// base; vtable at +0 (getPosition at 0xAC); active flag at +0x6F4.
struct CErrMesEnemyRec {
    CVoiceOwnerIntf sub;     // +0x00
    u8 _04[0x6F4 - 0x04];
    u8 field_0x6F4;          // +0x6F4 active flag
};

// Actor-source view (MapFx_ResolveOwner(findObjectById(...)) result): signed word
// at +0x15E4 (battle-state counter compared against 4).
struct CErrMesActor15E4 {
    u8 _00[0x15E4];
    s32 field_0x15E4;  // +0x15E4
};


// C-ABI imports used by the error-window state machine (retail-unmangled
// names; C linkage stops MWCC appending a __F<argtypes> suffix).
extern "C" {

void* Scn_FindCamItem(void* scene, int index);
void* MapFx_ResolveOwner(void* source);

int RequestVoicePlayback(cf::CCharVoice* voicePtr, int voiceId, int arg);
}
int CfRes_getD80Flag();
void* CCharVoiceMan_DispatchById(int size, int align);

// C++-mangled retail helper (actor id -> action source).
void* findObjectById(int id);

// State-dispatch ptmf tables (retail .data). Indexed by the window state byte
// (field_0x9C / field_0xE8); each entry is a 12-byte ptmf.
class CUIErrMesWin;
extern void (CUIErrMesWin::*const lbl_eu_8053AEB0[])();

#include "monolib/scn/CScn.hpp"

// CProcess/CTask base (0x00-0x53): CDoubleListNode, vtable at +0x10, Move/Draw
// ptmf hooks at +0x3C/+0x48. The retail object is CTTask<CUIErrMesWin>-derived
// (retail emits Move__22CTTask<12CUIErrMesWin>Fv / Draw over the +0x3C/+0x48
// hooks). Both interfaces are public bases, so their sub-objects sit right
// after the task (IWorkEvent +0x54, IScnRender +0x58) and retail's RTTI base
// list names them; MWCC emits the two secondary vtables itself.
class CUIErrMesWin : public CTTask<CUIErrMesWin>, public IWorkEvent, public IScnRender {
public:
    // No out-of-line ctor in retail (only ErrWin_Create's inlined copy).
    CUIErrMesWin(CScn* scene, u16 msgId, u8 kind)
        : mScene(scene), mSysWin(0), field_0x9C(0), field_0x9E(msgId), field_0xA0(kind) {}

    virtual ~CUIErrMesWin();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    /* 0x5C */ CScn* mScene;         // +0x5C - owning scene
    /* 0x60 */ CSysWin mSysWin;      // +0x60 - embedded system window
    /* 0x9C */ u8 field_0x9C;        // window state byte (2=ready, 4=active)
    /* 0x9D */ u8 _9D;
    /* 0x9E */ u16 field_0x9E;       // message id (string-pool index)
    /* 0xA0 */ u8 field_0xA0;        // window kind
};

// Singleton creator (us-802b7864). Returns 0 when the window already exists.
// The scene handle is the retail `u32` (JP mangles the parameter as Ul).
// name-guess: modelled on the retail sibling SysWinLog_Create(CProcess*, u8*)
// and the JP ErrWin_* prefix of this TU's helpers.
class CProcess;
CUIErrMesWin* ErrWin_Create(CProcess* parent, u32 scene, u16 msgId, u8 kind);

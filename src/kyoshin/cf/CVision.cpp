// Auto-scaffolded catalog TU for kyoshin/cf/CVision
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/code_8028130C.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/object/CfObjectMoveApi.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include <types.h>
#include "monolib/scn/CScn.hpp"
#include <PowerPC_EABI_Support/Runtime/MWCPlusLib.h>
#include <new>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/CEquipChange.hpp"
#include "kyoshin/CUIWindowManager.hpp"
// Forward decl: CfGameManager.hpp's `static cf::CfGameManager* init(...)` relies
// on the class name being declared before its include chain is entered.
namespace cf { class CfGameManager; }
// getPlayer__Q22cf13CfGameManagerFi needs no guard: all headers in this
// TU's chain now share the extern "C" void*(int) form (CfObjectImplMove.hpp
// was converted from C++ linkage).
// Shield-clearing note (H3): the enum-list helper family (__ct__16CfEnumListHolderFv /
// get__16CfEnumListHolderFv / getObjectAt / __dt__16CfEnumListHolderFv / startEnumObjects) carries
// ONE identical extern "C" void* form on every header in this TU's include
// chain now -- CAIAction.hpp, CVision.hpp and CfObjectImplMove.hpp all agree
// (return types, parameter lists and linkage) -- so the former
// #define-sym-...Unused rename shields ahead of harness_catalog.hpp are gone.
// The typed C++-linkage variants that used to clash under MWCC 10197 were
// converted to the canonical forms by earlier H3 header-ownership passes.
// MapFx_ResolveOwner likewise has a single extern "C" void*(void*) form across
// the chain (CAIAction.hpp / CChainTimer.hpp / CfObjectImplMove.hpp); the
// int-id view this TU used to keep behind a guard was a stale-r3 dual-arity
// artifact, and its id-passing call sites below now cast their args to
// (void*) instead of redeclaring the symbol with an int parameter.
// CfCode_GetSubObject is declared once in code_800F42AC.hpp; the old no-arg
// copy on CfObjectImplMove.hpp moved TU-local into CfObjectImplMove.cpp,
// which is the only caller of that ABI.
// (Region line count preserved: MWCC -ipa file codegen is line-sensitive.)
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/CTaskGameApi.hpp"
// (CUIWindowManagerApi.hpp omitted: conflicts with this TU's closure.)

extern "C" void UIWin_FlagBufClear();

// The BFC38/BFE8C shields are gone: all headers in this TU's chain now share
// one extern "C" form per symbol (BFC38 unified on the u16-returning
// flat-name form; BFE8C on void(u32,u32,u32)).

#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"  // getObjectAt
#include "kyoshin/cf/code_800F42AC.hpp"  // ScMain_* typed exports

extern "C" void aiRebootAction(void* obj);
extern "C" void aiRingPrepend(void* a, void* b);
extern "C" void setChildF50G_(void* self, float v);
// findObjectById(int) comes from kyoshin/cf/CfSoundMan.hpp.

#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"

// Forward decls for the slot-array construction in CVision::CVision(). The
// retail names are address-mangled (__ct__801A33AC / __dt__801A36D0), so they
// are kept as C-linkage free functions with typed `self` params (same idiom
// as __dt__801A3728 below) to keep the __construct_array reloc names exact.
extern "C" void* __ct__801A33AC(cf::CVisionSlot* self);
extern "C" void* __dt__801A36D0(cf::CVisionSlot* self, int deleting);

// ---------------------------------------------------------------------------
// Include-order workarounds (CMenuArtsSelect.cpp idiom: rename the later
// header's symbols so its C-linkage decls don't overload-conflict with the
// chain headers pulled in by CBattleManager.hpp).
//
// CSuddenCommu.hpp's imports now match the chain headers (see CSuddenCommu.hpp);
// the symbols this TU uses (gmGameFlags,
// Scn_GetFrameDelta, isGlobalCamFlagSet__Fi, IdTable_GetSum) resolve to the
// chain-header / local declarations instead.
//
// MapFx_ResolveOwner's single canonical extern "C" void*(void*) chain form comes
// from CAIAction.hpp / CChainTimer.hpp (identical copies); this TU no longer
// pre-includes them under a rename nor keeps a divergent (int id)
// redeclaration -- id-passing call sites cast to (void*) at the call.
#include "kyoshin/cf/object/CAIActionApi.hpp"
// The former CtrlObjectParam_GetCharEntry / getBdatStringColumnValue / getArtsSlotRC /
// getArtsParamRC2 renames are gone: CAIAction.hpp no longer redeclares
// CtrlObjectParam_GetCharEntry, its getBdatStringColumnValue shim is type-identical to the
// ocBdat.hpp owner decl, and getArtsSlotRC/getArtsParamRC2 live only on
// chain/CChainActorList.hpp (canonical int/const-void* forms).
// CAIAction.hpp declares testActorStatus as void(const void*,void*,int), which
// conflicts with CSuddenCommu.hpp's int(void*,int*,int) form (MWCC 10197).
// This TU uses the CSuddenCommu form; rename the other out of the way.
#include "kyoshin/cf/object/CAIAction.hpp"
#include "kyoshin/code_801A929C.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/chain/CChainTimer.hpp"
// CBattleManager.hpp pulls CfObjectActor.hpp; its declarations of the
// enum-list family and MapFx_ResolveOwner/CfCode_GetSubObject no longer diverge from
// the canonical extern "C" void* forms, so the former #undef/rename
// epilogue after this include is gone entirely.
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/chain/CChainImports.hpp"  // TU imports formerly reached via the fat CBattleManager/chain headers
#include "kyoshin/cf/CfSoundMan.hpp"
// The explicit extern "C" declarations below stay: they are identical
// duplicates of the chain-header forms (legal redeclaration) and act as
// this TU's visible import anchors.
// Removed here: #undef MapFx_ResolveOwner, #undef CfCode_GetSubObject, #undef __ct__16CfEnumListHolderFv,
// #undef get__16CfEnumListHolderFv, #undef getObjectAt, #undef __dt__16CfEnumListHolderFv, #undef startEnumObjects.
// Region line count preserved: MWCC -ipa file codegen in this TU is
// sensitive to downstream source line numbers (CMenuPTGauge case).
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"



using namespace cf;

// name-guess: CVisionClassTableEntry. [first, last] effect-id pair.
struct CVisionClassTableEntry { u32 field_00; u32 field_04; };

// name-guess: visionEffectClassTable. Effect ids bound per vision effect slot
// (createVisionEffect reads the first column).
static const CVisionClassTableEntry visionEffectClassTable[4] = {
    {0xa1, 0xa2}, {0xa3, 0xa4}, {0xb8, 0xb8}, {0xbd, 0xbd}};

// Most C-linkage pseudo-imports for this TU now live in the "C-linkage
// imports" section of kyoshin/cf/CVision.hpp (real imports). The few kept
// inline below stay because sibling TUs that include this header declare the
// same retail symbols with different signatures or stub definitions -- moving
// them here would break those TUs' builds (see the task report).

// Fragment-anchored destructors for the UnkClass_801A36D0 / UnkClass_801A3728
// sub-objects are defined below and passed by address to __destroy_arr.

// ---- TU imports (formerly kyoshin/cf/CVisionImports.hpp) ----
// Other units' functions without an includable owner declaration; sibling
// TUs declare several of them with different parameter types.
extern "C" void setChildF50G_(void* self, float v);
extern "C" void aiRebootAction(void* obj);
extern "C" void aiRingPrepend(void* a, void* b);
extern "C" int aiFetchAction(void* a, void* b);
extern "C" bool CtrlObjectParam_FindSlotTypeIndex(int* a, u32 b, int* outA, int* outB);
extern "C" u8 CtrlObjectParam_GetRowColumnByte(void* row);
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
extern "C" void CtrlObjectParam_RunPartyArtsFlow(void* a, int b, void* c, int d, int e, int f, int g);
extern "C" void CtrlRemote_SetSharedBit(u32 a, u32 b);
extern "C" void cfCam_copySavedState(int id);
extern "C" void CCharVoiceMan_EnqueuePendingActionVoice(u32 a, u32 b, void* c);
extern "C" void startEnumObjects(void* list, u32 type, u32 filter);
extern "C" int getAnimGate(void);
u8* getGlobalSda();
s32 CfRes_getE24Bit22(void);
u32 GetItemMulti_IsActiveFlag(void);
void CBattleManager_preCalcTotalDamage(void* self, void* actor, f32* outDamage, u32* outCount);
bool isVisionSlotAnimating(u32 flags);
void restartVisionSlots(int flags);
void Vision_CopyEngageActor(void* obj, void* dst);
void Vision_CopyFxActor(void* self, void* dst);
extern u8 visionSharedStateFlags;
extern u32 gmPauseFlags;

// Same-TU siblings defined below with C linkage.
extern "C" void manageVisionSlotFx(cf::CVision* self, void* slot, void* r28);
extern "C" void routeVisionSlotFx(cf::CVision* self, void* r25, int r26, int r27, int r28);

// Slot sub-object constructors and vtables used by the slot constructor
// (retail __ct__801A33AC). resetMapMarker is a C-linkage constructor in
// CfMapItemManager.cpp. The vtables are declared larger than the 8-byte SDA
// threshold so MWCC addresses them with lis/addi like retail.
extern "C" void resetMapMarker(void* self);
extern "C" u8 lbl_eu_8052813C[0x40];
extern "C" u8 lbl_eu_8052F5C0[0x40];
extern "C" u8 lbl_eu_8052F5A8[0x40];
#include "kyoshin/cf/CVisionImports.hpp"

// Kept inline (not moved to CVision.hpp): sibling TUs that include this
// header declare the same retail symbols with conflicting signatures/stubs.

void driveVisionUpdate(int id);             // CMenuVision.cpp defines an empty stub
// MapFx_ResolveOwner: uses the chain headers' shared extern "C" void*(void*) form
void CCharVoiceMan_ReleaseVoices(u8 flag);              // CCharVoiceMan.cpp defines an empty stub
extern "C" int IdTable_GetSum(void* self, int id, void* result); // matches CSuddenCommu.hpp / CBattleManager.cpp

// Kept inline (not moved to CVision.hpp): sibling TUs declare/stub these.
// CtrlObjectParam_GetSlotTableBase / CtrlObjectParam_FindSlotTypeIndex / CtrlObjectParam_GetRowColumnByte / CtrlObjectParam_GetCharEntry are declared
// in the imports section of kyoshin/cf/CVision.hpp -- sibling TUs use those
// symbols with different signatures or define stubs, so the shared decls live
// in the common header instead of being repeated inline here.
extern "C" void previewBattleDamage(void* a, void* b, void* c, void* d, void* e); // CBattleManager.cpp defines an empty stub

// Per-battle-slot object iterated in manageVisionSlotFx (stride 0x834).
struct CVisionBtlSlot {
    u32 w_00;       // 0x00
    u32 w_04;       // 0x04
    u8 unk08[0x88 - 0x08];
    u32 w_88;       // 0x88
    u8 unk8C[0x824 - 0x8C];
    u32 w_824;      // 0x824
    u32 w_828;      // 0x828
    u32 w_82C;      // 0x82C
};

// Parameter block used by driveSubVisionFx's FX-setup path. The mid member
// (+0x04..+0x11) is re-cleared by its own memset in retail.
struct CVisionFxParamMid {
    u8 pad0[2];     // +0x04
    u8 b_06;        // +0x06
    u8 pad07[6];
    u8 b_0D;        // +0x0D
    u8 pad0E[2];
    u16 h_10;       // +0x10
};                  // 0xE bytes, ends +0x12
struct CVisionFxParam {
    u32 w_00;               // 0x00 (filled by aiFetchAction)
    CVisionFxParamMid mid;  // 0x04
    u16 h_12;               // 0x12
    f32 f_14;               // 0x14
    CVisionSubRef* obj18;   // 0x18 (filled by aiFetchAction)
};

// Kept inline (not moved to CVision.hpp): sibling TUs stub these.
extern "C" void CCharVoiceMan_PushFreshSoundNode(void* a, void* b); // CCharVoiceMan.cpp defines an empty stub
void resetVisionSlots(int sel);            // CMenuVision.cpp

// Object handed to forwardVisionShowRequests by CfCode_GetSubObject (reads byte at 0x42).
struct CVisionRefObj {
    u8 unk0[0x42];  // 0x00
    s8 b_42;         // 0x42 (signed: retail compares with cmpi)
    u8 unk43[0x78 - 0x43];
    u32 w_78;        // 0x78
};
// Kept inline (not moved to CVision.hpp): sibling TUs declare these.


// Object passed to installVisionStateCallback / initVisionSlots-family (battle object).
struct CVisionObj {
    u8 unk00[0x08];
    u8 field_08;           //0x08 (region handed to isBattleStatusActive)
    u8 unk09[0x3F00 - 0x09];
    u32 field_3F00;        //0x3F00 flag bits
    u8 unk3F04[0x3F10 - 0x3F04];
    u32 field_3F10;        //0x3F10 id/ptr
    u8 unk3F14[0x3F28 - 0x3F14];
    u16 field_3F28;        //0x3F28
    u8 unk3F2A[0x4FFC - 0x3F2A];
};

// Parameter objects traversed by gateVisionByFusionParam via the fusion vtable.
class CVisionPrmHolder;
class CVisionPrm;

// Scan cursor for func_801A70DC's free-slot search: walks from the CVision
// base (so the per-slot id lands at +0x04) with the full 0x834 slot stride.
class CVisionSlotScan {
public:
    u8 pad0[0x4];
    u32 id;                 // 0x04 (= CVisionSub::field_00)
    u8 pad8[0x834 - 0x8];
};

// Result of MapFx_ResolveOwner (per-model battle state). The retail v20 call
// dispatches at vtable offset 0x20; the vtable carries 2 leading slots plus
// 7 declared virtuals (v20 = 7th, index 8).
class CVisionFusionSub {
public:
    virtual void v08();
    virtual void v0C();
    virtual void v10();
    virtual void v14();
    virtual void v18();
    virtual void v1C();
    virtual void v20(u32 flags);   // 0x20
    // Filler slots keep the named entry at its retail vtable offset
    // (declared index N -> vtable offset (N+2)*4).
    virtual void f024(); virtual void f028(); virtual void f02C(); virtual void f030();
    virtual void f034(); virtual void f038(); virtual void f03C(); virtual void f040();
    virtual void f044(); virtual void f048(); virtual void f04C(); virtual void f050();
    virtual void f054(); virtual void f058(); virtual void f05C(); virtual void f060();
    virtual void f064(); virtual void f068(); virtual void f06C(); virtual void f070();
    virtual void f074(); virtual void f078(); virtual void f07C(); virtual void f080();
    virtual void f084(); virtual void f088(); virtual void f08C(); virtual void f090();
    virtual void f094(); virtual void f098(); virtual void f09C(); virtual void f0A0();
    virtual void f0A4(); virtual void f0A8(); virtual void f0AC(); virtual void f0B0();
    virtual void f0B4(); virtual void f0B8(); virtual void f0BC(); virtual void f0C0();
    virtual void f0C4(); virtual void f0C8(); virtual void f0CC(); virtual void f0D0();
    virtual void f0D4(); virtual void f0D8(); virtual void f0DC(); virtual void f0E0();
    virtual void f0E4(); virtual void f0E8(); virtual void f0EC(); virtual void f0F0();
    virtual void f0F4(); virtual void f0F8(); virtual void f0FC(); virtual void f100();
    virtual void f104(); virtual void f108(); virtual void f10C(); virtual void f110();
    virtual void f114(); virtual void f118(); virtual void f11C(); virtual void f120();
    virtual void f124(); virtual void f128(); virtual void f12C(); virtual void f130();
    virtual void f134(); virtual void f138(); virtual void f13C(); virtual void f140();
    virtual void f144(); virtual void f148(); virtual void f14C(); virtual void f150();
    virtual void f154(); virtual void f158(); virtual void f15C(); virtual void f160();
    virtual void f164(); virtual void f168(); virtual void f16C(); virtual void f170();
    virtual void f174(); virtual void f178(); virtual void f17C(); virtual void f180();
    virtual void f184(); virtual void f188(); virtual void f18C(); virtual void f190();
    virtual void f194(); virtual void f198(); virtual void f19C(); virtual void f1A0();
    virtual void f1A4(); virtual void f1A8(); virtual void f1AC(); virtual void f1B0();
    virtual void f1B4(); virtual void f1B8(); virtual void f1BC(); virtual void f1C0();
    virtual void f1C4(); virtual void f1C8(); virtual void f1CC(); virtual void f1D0();
    virtual void f1D4(); virtual void f1D8(); virtual void f1DC(); virtual void f1E0();
    virtual void f1E4(); virtual void f1E8(); virtual void f1EC(); virtual void f1F0();
    virtual void f1F4(); virtual void f1F8(); virtual void f1FC(); virtual void f200();
    virtual void f204(); virtual void f208(); virtual void f20C(); virtual void f210();
    virtual void f214(); virtual void f218(); virtual void f21C(); virtual void f220();
    virtual void f224(); virtual void f228(); virtual void f22C(); virtual void f230();
    virtual void f234(); virtual void f238(); virtual void f23C(); virtual void f240();
    virtual void f244(); virtual void f248(); virtual void f24C(); virtual void f250();
    virtual void f254(); virtual void f258(); virtual void f25C(); virtual void f260();
    virtual void f264(); virtual void f268(); virtual void f26C(); virtual void f270();
    virtual void f274(); virtual void f278(); virtual void f27C(); virtual void f280();
    virtual void f284(); virtual void f288(); virtual void f28C();
    virtual void* vf290();      // 0x290
    virtual void f294(); virtual void f298(); virtual void f29C(); virtual void f2A0();
    // Named slots used by gateVisionByFusionParam (declared index N -> vtable (N+2)*4).
    virtual CVisionPrmHolder* vf2A4();  // 0x2A4 -> index 167
    virtual s32 vf2A8(CVisionPrm* prm); // 0x2A8 -> index 169
    virtual void f2AC(); virtual void f2B0(); virtual void f2B4(); virtual void f2B8();
    virtual s32 vf2BC();        // 0x2BC -> index 175
    // Fillers up to the slots used by resumeVisionFromFader.
    virtual void f2C0(); virtual void f2C4(); virtual void f2C8(); virtual void f2CC();
    virtual void f2D0(); virtual void f2D4(); virtual void f2D8(); virtual void f2DC();
    virtual void f2E0(); virtual void f2E4(); virtual void f2E8(); virtual void f2EC();
    virtual void f2F0(); virtual void f2F4(); virtual void f2F8(); virtual void f2FC();
    virtual void f300(); virtual void f304(); virtual void f308(); virtual void f30C();
    virtual void f310(); virtual void f314(); virtual void f318(); virtual void f31C();
    virtual void f320(); virtual void f324(); virtual void f328(); virtual void f32C();
    virtual void f330(); virtual void f334(); virtual void f338(); virtual void f33C();
    virtual void f340(); virtual void f344(); virtual void f348(); virtual void f34C();
    virtual void f350(); virtual void f354(); virtual void f358(); virtual void f35C();
    virtual void f360(); virtual void f364(); virtual void f368(); virtual void f36C();
    virtual void f370(); virtual void f374(); virtual void f378(); virtual void f37C();
    virtual void f380(); virtual void f384(); virtual void f388(); virtual void f38C();
    virtual void f390(); virtual void f394(); virtual void f398(); virtual void f39C();
    virtual void f3A0(); virtual void f3A4(); virtual void f3A8(); virtual void f3AC();
    virtual void f3B0(); virtual void f3B4(); virtual void f3B8(); virtual void f3BC();
    virtual void f3C0(); virtual void f3C4(); virtual void f3C8(); virtual void f3CC();
    virtual void f3D0(); virtual void f3D4(); virtual void f3D8(); virtual void f3DC();
    virtual void f3E0(); virtual void f3E4(); virtual void f3E8(); virtual void f3EC();
    virtual void f3F0(); virtual void f3F4(); virtual void f3F8(); virtual void f3FC();
    virtual void f400(); virtual void f404(); virtual void f408(); virtual void f40C();
    virtual void f410(); virtual void f414(); virtual void f418(); virtual void f41C();
    virtual void f420(); virtual void f424(); virtual void f428(); virtual void f42C();
    virtual void f430(); virtual void f434(); virtual void f438(); virtual void f43C();
    virtual void f440(); virtual void f444(); virtual void f448(); virtual void f44C();
    virtual void f450(); virtual void f454(); virtual void f458(); virtual void f45C();
    virtual void f460(); virtual void f464(); virtual void f468(); virtual void f46C();
    virtual void f470(); virtual void f474(); virtual void f478(); virtual void f47C();
    virtual void f480(); virtual void f484(); virtual void f488(); virtual void f48C();
    virtual void f490(); virtual void f494(); virtual void f498(); virtual void f49C();
    virtual void f4A0(); virtual void f4A4(); virtual void f4A8(); virtual void f4AC();
    virtual void f4B0(); virtual void f4B4(); virtual void f4B8(); virtual void f4BC();
    virtual void f4C0(); virtual void f4C4(); virtual void f4C8(); virtual void f4CC();
    virtual void f4D0(); virtual void f4D4(); virtual void f4D8(); virtual void f4DC();
    virtual void f4E0(); virtual void f4E4(); virtual void f4E8(); virtual void f4EC();
    virtual void f4F0(); virtual void f4F4(); virtual void f4F8(); virtual void f4FC();
    virtual void f500(); virtual void f504(); virtual void f508(); virtual void f50C();
    virtual void f510(); virtual void f514(); virtual void f518(); virtual void f51C();
    virtual void f520(); virtual void f524(); virtual void f528(); virtual void f52C();
    virtual void f530(); virtual void f534(); virtual void f538(); virtual void f53C();
    virtual void f540(); virtual void f544(); virtual void f548(); virtual void f54C();
    virtual void f550(); virtual void f554(); virtual void f558(); virtual void f55C();
    virtual void f560(); virtual void f564(); virtual void f568(); virtual void f56C();
    virtual void f570(); virtual void f574(); virtual void f578(); virtual void f57C();
    virtual void f580(); virtual void f584(); virtual void f588(); virtual void f58C();
    virtual void f590(); virtual void f594(); virtual void f598(); virtual void f59C();
    virtual void f5A0(); virtual void f5A4(); virtual void f5A8(); virtual void f5AC();
    virtual void f5B0(); virtual void f5B4(); virtual void f5B8();
    // Slots dispatched by resumeVisionFromFader.
    virtual f32 vf5BC();        // 0x5BC
    virtual void f5C0();        // unnamed slot @0x5C0
    virtual void vf5C4(f32 a);  // 0x5C4
    virtual void vf5C8(u32 a);  // 0x5C8
};


struct CVisionFusion {
    u8 unk0[0x4];
    CVisionFusionSub* field_04; //0x4 vtable-holder
    u8 unk08[0x3380 - 0x08];
    void* field_3380;           //0x3380
    u8 unk3384[0x3388 - 0x3384];
    u16 field_3388;             //0x3388
    u8 unk338A[0x3E9C - 0x338A];
    void* field_3E9C;           //0x3E9C vtable
    u8 unk3EA0[0x3F00 - 0x3EA0];
    u32 field_3F00;             //0x3F00 flags
    u8 unk3F04[0x3F60 - 0x3F04];
    void* field_3F60;           //0x3F60
    u8 unk3F64[0x4FFC - 0x3F64];
};



// name-guess: isFusionHpLagging. A real out-of-line function that MWCC inlines
// into every caller; the linker strips the unreferenced copy, but compiling it
// here first is what puts -2.0f at the head of the retail .sdata2 pool.
bool isFusionHpLagging(CVisionFusionV* actor) {
    CVisionHpRef* hp;
    if (actor == NULL || (hp = actor->field_3F60) == NULL) {
        return true;
    }
    return hp->f_3E8 - actor->emb.vfAC()->time < -2.0f;
}

cf::CVision::CVision() {
    // Initialise the four CVisionSub battle slots (0x4..0x20D4, 0x834 stride):
    // field stores, two memset regions, the 10 x 0xBC item array, then the
    // per-slot release callback. Retail hoists one sdata2 zero into a saved FPR.
    f32 zero = 0.0f;
    CVisionSub* p = &this->sub;
    CVisionSub* pEnd = p + 4;
    do {
        p->field_84 = 0;
        for (u32* wp = &p->field_88; wp < &p->field_8C; wp++) *wp = 0;
        p->field_10 = 0;
        p->field_14 = 0;
        p->field_58 = 0;
        p->field_5C = -1;
        p->field_60 = 0;
        p->f_64 = zero; p->f_68 = zero; p->f_6C = zero; p->f_70 = zero; p->f_74 = zero;
        p->field_8C = 0;
        p->field_90 = 0;
        p->field_C8 = 0;
        p->f_78 = zero; p->f_7C = zero;
        p->h_80 = 0; p->h_82 = 0;
        memset(p->unk18, 0, 0x40);
        memset(p->unk94, 0, 0x34);
        p->field_84 = 0;
        p->field_88 = 0;
        CVisionInitBlock* ip = p->items;
        CVisionInitBlock* ipEnd = ip + 10;
        do {
            CVisionInitBlock& it = *ip;
            it.w_74pair[0] = 0;
            for (u32* wp = &it.w_74pair[1]; wp < &it.w_7C; wp++) *wp = 0;
            it.w_00 = 0;
            it.w_04 = 0;
            it.w_48 = 0;
            it.w_4C = -1;
            it.w_50 = 0;
            it.f_54 = zero; it.f_58 = zero; it.f_5C = zero; it.f_60 = zero; it.f_64 = zero;
            it.w_7C = 0;
            it.h_80 = 0;
            it.w_B8 = 0;
            it.f_68 = zero; it.f_6C = zero;
            it.h_70 = 0; it.h_72 = 0;
            memset(it.unk_08, 0, 0x40);
            memset(it.unk_84, 0, 0x34);
            it.w_74pair[0] = 0;
            it.w_74pair[1] = 0;
            ip++;
        } while (ip < ipEnd);
        p->field_824 = 0;
        ScMain_Reset((ScMain*)p);
        p++;
    } while (p < pEnd);

    // The eight 0x4818-byte vision slots, via the retail slot ctor/dtor.
    __construct_array(&this->unk20D4[0], (void*)&__ct__801A33AC,
                      (void*)&__dt__801A36D0, sizeof(CVisionSlot), 8);

    // unk261C4 head (u32/f32/u32 triplet) plus seven more at 0xC stride.
    // The entry-testing for-loop matches the retail cmplw/bge + mtctr/bdnz.
    CVisionU32F32U32* upEnd = &this->unk261C4.arr[7];
    f32 zero261 = 0.0f;
    this->unk261C4.w0 = 0;
    this->unk261C4.f4 = zero261;
    this->unk261C4.w8 = 0;
    for (CVisionU32F32U32* up = this->unk261C4.arr; up != upEnd; up++) {
        up->a = 0;
        up->b = zero261;
        up->c = 0;
    }
    // NOTE (repo-proven): a `<` pointer-walk over this member array makes
    // MWCC emit its unknown-count memset template WITH an 8x-unroll fast path
    // (+0xF8 bytes, retail has none); an `!=` walk emits the plain loop that
    // matches retail's shape much more closely (26% vs 19.8%).

    // unk261C4 tail (this pointer / count) then the vision field resets.
    f32 zeroFields = 0.0f;
    this->unk261C4.w6C = 8;
    *(u32*)upEnd = (u32)&this->unk261C4; // w60: retail reuses the loop-end pointer
    this->unk261C4.field_68 = 0;
    this->unk261C4.field_64 = 0;
    this->field_26194 = zeroFields;
    this->field_26198 = zeroFields;
    this->field_2619C = zeroFields;
    this->field_261A0 = zeroFields;
    this->field_261A4 = 0;
    memset(this->effectArray, 0, sizeof(this->effectArray));

    setState(NULL);
}


// ---------------------------------------------------------------------------
// us-801a4acc: CVisionSlot constructor (retail __ct__801A33AC).
// Each 0x4818-byte vision slot carries a CBattleState, two resetMapMarker
// sub-objects, a CArtsSet (vtable at +0x34) and CAttackSet (vtable at +0x0),
// plus the same 0xBC-byte init blocks as CVisionSub. Member construction is
// manual (placement new / direct calls) so the retail call order is kept.
// ---------------------------------------------------------------------------
extern "C" void* __ct__801A33AC(CVisionSlot* self) {
    self->field_00 = (u32)&lbl_eu_8052813C[0];
    self->field_04 = 0;
    self->field_08 = 0;
    self->field_0C = 0;
    __ct__Q22cf12CBattleStateFv(&self->unk10[0]);
    resetMapMarker(self->unk15F0);
    resetMapMarker(self->unk1668);
    memset(self->unk16E0, 0, 0x1520);
    // One cursor/end pair drives every sub-object loop (retail reuses the
    // same register pair throughout).
    u8* ptr;
    u8* end;
    end = self->blocks2C00 + 0xC0;
    ptr = self->blocks2C00;
    do {
        memset(ptr, 0, 0x18);
        ptr += 0x18;
    } while (ptr < end);
    __ct__Q22cf9_sArtsSetFv(&self->unk2CC8[0]);
    self->field_2CFC = (u32)&lbl_eu_8052F5C0[0];
    ptr = self->unk2D00;
    end = self->unk2D00 + 0xD20;
    do {
        __ct__Q22cf10CArtsParamFv((cf::CArtsParam*)ptr);
        ptr += 0x8C;
    } while (ptr < end);
    self->field_3A2C = (u32)&lbl_eu_8052F5A8[0];
    ptr = self->unk3A30;
    end = self->unk3A30 + 0x330;
    do {
        __ct__Q22cf12CAttackParamFv((cf::CAttackParam*)ptr);
        ptr += 0x88;
    } while (ptr < end);
    // One zero variable spans the tail; MWCC splits its live range like
    // retail (r28 for the item array loop, r30 from block4720 on).
    u32 zero = 0;
    u8* q = self->unk3D8C, *qEnd = self->unk3D8C + 0x200;
    do {
        memset(q + 4, 0, 0xe);
        memset(q, 0, 0x20);
        q += 0x20;
    } while (q < qEnd);
    self->field_3F98 = 0x10;
    *(u32*)qEnd = (u32)self->unk3D8C; // qEnd == &field_3F8C; retail reuses the loop-end reg
    self->field_3F94 = zero;
    self->field_3F90 = zero;
    memset(self->unk3FA0, 0, 0xe);
    memset(self->unk3F9C, 0, 0x20);
    // Item array: retail hoists one sdata2 zero load into a saved FPR.
    f32 zeroItems = 0.0f;
    ptr = (u8*)self->items, end = (u8*)self->items + 10 * 0xBC;
    do {
        CVisionInitBlock& it = *(CVisionInitBlock*)ptr;
        it.w_74pair[0] = zero;
        for (u32* wp = &it.w_74pair[1]; wp < &it.w_7C; wp++) *wp = 0;
        it.w_00 = 0;
        it.w_04 = 0;
        it.w_48 = 0;
        it.w_4C = -1;
        it.w_50 = 0;
        it.f_54 = zeroItems; it.f_58 = zeroItems; it.f_5C = zeroItems;
        it.f_60 = zeroItems; it.f_64 = zeroItems;
        it.w_7C = 0;
        it.h_80 = 0;
        it.w_B8 = 0;
        it.f_68 = zeroItems; it.f_6C = zeroItems;
        it.h_70 = 0; it.h_72 = 0;
        memset(it.unk_08, 0, 0x40);
        memset(it.unk_84, 0, 0x34);
        it.w_74pair[0] = zero;
        it.w_74pair[1] = 0;
        ptr += 0xBC;
    } while (ptr < end);
    CVisionInitBlock& b = self->block4720;
    // Fresh literal zero here: retail rematerialises (r3) after the loop.
    b.w_74pair[0] = 0;
    for (u32* wp = &b.w_74pair[1]; wp < &b.w_7C; wp++) *wp = 0;
    // Fresh sdata2 load (volatile f0 in retail); zt is the tail zero (r30).
    f32 zeroBlock = 0.0f;
    b.w_00 = zero;
    b.w_04 = zero;
    b.w_48 = zero;
    b.w_4C = -1;
    b.w_50 = zero;
    b.f_54 = zeroBlock; b.f_58 = zeroBlock; b.f_5C = zeroBlock;
    b.f_60 = zeroBlock; b.f_64 = zeroBlock;
    b.w_7C = zero;
    b.h_80 = 0;
    b.w_B8 = zero;
    b.f_68 = zeroBlock; b.f_6C = zeroBlock;
    b.h_70 = 0; b.h_72 = 0;
    memset(&b.unk_08, 0, 0x40);
    memset(&b.unk_84, 0, 0x34);
    b.w_74pair[0] = zero;
    b.w_74pair[1] = zero;
    ItemWorkState* state = &self->unk47EC;
    initItemWorkState(state);
    // Slot tail resets (retail reloads the sdata2 zero after the call and
    // stores f_15E8, h_15EE, h_15EC, ... in that order).
    f32 zeroTail = 0.0f;
    self->f_15E8 = zeroTail;
    self->h_15EE = zero;
    self->h_15EC = zero;
    self->w_2CC4 = zero;
    self->w_2CC0 = zero;
    self->f_3D6C = zeroTail;
    self->w_3FBC = zero;
    self->f_3FC0 = zeroTail;
    self->w_4800 = zero;
    self->f_4808 = zeroTail;
    self->w_4810 = zero;
    self->w_4804 = zero;
    self->f_480C = zeroTail;
    self->w_4814 = zero;
    return self;
}



// ---------------------------------------------------------------------------
// us-801a4df0: UnkClass_801A36D0 deleting destructor (__dt__801A36D0).
// Clears the sub-object at +0x3d8c (fields at +0x3f90/+0x3f94), then frees.
// ---------------------------------------------------------------------------
extern "C" void* __dt__801A36D0(CVisionSlot* self, int deleting) {
    if (self != 0) {
        if (&self->unk3D8C[0] != 0) {
            self->field_3F94 = 0;
            self->field_3F90 = 0;
        }
        if (deleting > 0) {
            operator delete(self);
        }
    }
    return self;
}



// ---------------------------------------------------------------------------
// us-801a4e48: UnkClass_801A3728 deleting destructor (__dt__801A3728).
// Clears field_68/field_64, then frees when the deleting flag is set.
// ---------------------------------------------------------------------------
extern "C" void* __dt__801A3728(UnkClass_801A3728* self, int deleting) {
    if (self != 0) {
        self->field_68 = 0;
        self->field_64 = 0;
        if (deleting > 0) {
            operator delete(self);
        }
    }
    return self;
}



cf::CVision::~CVision() {
    clearAllVisionEffects();
    if (&this->unk261C4 != NULL) {
        this->unk261C4.field_68 = 0;
        this->unk261C4.field_64 = 0;
    }
    __destroy_arr(&this->unk20D4[0],
                  reinterpret_cast<ConstructorDestructor*>(
                      const_cast<void*>(reinterpret_cast<const void*>(&__dt__801A36D0))),
                  sizeof(CVisionSlot), 8);
}



// ---------------------------------------------------------------------------
// us-801a4f2c: Initialise all vision slots / effects (retail initVisionSlots).
// Retail keeps self+0x20000 hoisted into a saved GPR for the tail fields and
// resets the eight vision slots via a 2-iteration loop whose body covers four
// slots each (trio + mid-field group per slot, in ctor store order).
// ---------------------------------------------------------------------------
extern "C" void initVisionSlots(CVision* self) {
    f32 zero = 0.0f;
    self->field_26194 = zero;
    self->field_26198 = zero;
    self->field_2619C = zero;
    self->field_261A0 = zero;
    self->field_261A4 = 0;

    self->setState(NULL);

    self->clearAllVisionEffects();

    // Reset the four CVisionSub battle slots (0x834 stride).
    CVisionSub* pSub = &self->sub;
    for (int i = 0; i < 4; i++) {
        ScMain_Reset((ScMain*)pSub);
        pSub++;
    }

    // Reset the eight vision slots: two iterations x four slots.
    f32 zSlot = 0.0f;
    CVisionSlot* s = self->unk20D4;
    for (int k = 0; k < 2; k++) {
        // Four slots per iteration, written out so MWCC emits the same
        // straight-line store run (moving base pointer) as retail.
        CVisionSlot* c = s;
        c->f_15E8 = zSlot;
        c->h_15EE = 0;
        c->h_15EC = 0;
        c->w_2CC4 = 0;
        c->w_2CC0 = 0;
        c->f_3D6C = zSlot;
        c->w_3FBC = 0;
        c->f_3FC0 = zSlot;
        c->w_4800 = 0;
        c->f_4808 = zSlot;
        c->w_4810 = 0;
        c->w_4804 = 0;
        c->f_480C = zSlot;
        c->w_4814 = 0;
        c++;
        c->f_15E8 = zSlot;
        c->h_15EE = 0;
        c->h_15EC = 0;
        c->w_2CC4 = 0;
        c->w_2CC0 = 0;
        c->f_3D6C = zSlot;
        c->w_3FBC = 0;
        c->f_3FC0 = zSlot;
        c->w_4800 = 0;
        c->f_4808 = zSlot;
        c->w_4810 = 0;
        c->w_4804 = 0;
        c->f_480C = zSlot;
        c->w_4814 = 0;
        c++;
        c->f_15E8 = zSlot;
        c->h_15EE = 0;
        c->h_15EC = 0;
        c->w_2CC4 = 0;
        c->w_2CC0 = 0;
        c->f_3D6C = zSlot;
        c->w_3FBC = 0;
        c->f_3FC0 = zSlot;
        c->w_4800 = 0;
        c->f_4808 = zSlot;
        c->w_4810 = 0;
        c->w_4804 = 0;
        c->f_480C = zSlot;
        c->w_4814 = 0;
        c++;
        c->f_15E8 = zSlot;
        c->h_15EE = 0;
        c->h_15EC = 0;
        c->w_2CC4 = 0;
        c->w_2CC0 = 0;
        c->f_3D6C = zSlot;
        c->w_3FBC = 0;
        c->f_3FC0 = zSlot;
        c->w_4800 = 0;
        c->f_4808 = zSlot;
        c->w_4810 = 0;
        c->w_4804 = 0;
        c->f_480C = zSlot;
        c->w_4814 = 0;
        s = c + 1;
    }
}

// name-guess: getVisionFaderRate. Inlined into setupVisionEngagement; its
// stripped out-of-line copy sits here, which is where retail pools -1.0f
// (after the ctor's 0.0f, before driveVisionRingFx's 1/30).
f32 getVisionFaderRate(CVisionSubRef* ref) {
    return ref->field_2C != 0.0f ? ref->field_7C / ref->field_2C : -1.0f;
}

// ---------------------------------------------------------------------------
// us-801a50f8: Drive the vision-slot FX update loop from the ring element
// array (retail driveVisionRingFx). Each queued element decays by the per-frame
// step; while it is still above the threshold the matching flag bit is raised
// on the vision sub-object and the element is removed from the circular ring
// (shifting whichever half of the ring is shorter), then the installed
// callback is dispatched and its fade progress advanced.
// ---------------------------------------------------------------------------
extern "C" void driveVisionRingFx(CVision* self) {
    CVisionSub* sub = (self->sub.field_00 == 0) ? 0 : &self->sub;
    if (sub == 0) {
        // Null path goes through CVision's own members (each address is
        // recomputed from self, matching retail's addis/addi pairs).
        if (self->unk261C4.field_68 != 0) {
            self->unk261C4.field_68 = 0;
            self->unk261C4.field_64 = 0;
        }
        if (self->mState) {
            self->checkVisionCallbackState();
        }
        self->field_261A4 = 0;
        return;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x40000) != 0) {
        return;
    }
    cf::CfGameManager::getInstance();
    switch (CfRes_getE24Bit22()) {
    case 0: {
    // All tail-block state is addressed as direct CVision members; MWCC hoists
    // the shared high base (self+0x20000) into a register itself.
    // Per-frame constants cached in registers across the update loop.
    f32 decay = 0.033333335f;
    f32 zero = 0.0f;
    u32 i = 0;
    while (i < self->unk261C4.field_68) {
        // Ring slot for element i, offset by the write cursor field_64.
        CVisionU32F32U32* el =
            &((CVisionU32F32U32*)self->unk261C4.w60)[(self->unk261C4.field_64 + i) % self->unk261C4.w6C];
        el->b -= decay * Scn_GetFrameDelta(gmScene);
        if (!(zero < el->b)) {
            i++;
            continue;
        }
        switch (el->a) {
        case 1: driveVisionUpdate(1); sub->field_824 |= 0x20; break;
        case 2: driveVisionUpdate(2); sub->field_824 |= 0x40; break;
        case 3: driveVisionUpdate(4); sub->field_824 |= 0x80; break;
        case 4: driveVisionUpdate(8); sub->field_824 |= 0x100; break;
        case 5: driveVisionUpdate(0x10); sub->field_824 |= 0x200; break;
        }
        // Re-read the ring state after the calls above (they may repoint it).
        CVisionU32F32U32* es = (CVisionU32F32U32*)self->unk261C4.w60;
        int cnt = self->unk261C4.field_68;
        int n = self->unk261C4.w6C;
        int cursor = self->unk261C4.field_64;
        CVisionU32F32U32 removed = es[(cursor + i) % n];
        self->unk261C4.field_68 = cnt - 1;
        // Remove element i by shifting the shorter side of the ring over it:
        // past the midpoint shift the tail up (gap falls off the end), before
        // it shift the head up and advance the cursor instead.
        if ((int)i >= (cnt - 1) / 2) {
            for (int j = i; j < cnt - 1; j++) {
                es[(cursor + j) % n] = es[((cursor + j) % n + 1) % n];
            }
        } else {
            for (int j = i - 1; j >= 0; j--) {
                es[(cursor + j) % n] = es[((cursor + j) % n + 1) % n];
            }
            self->unk261C4.field_64 = (cursor + 1) % n;
        }
    }

    if (self->mState) {
        f32 step = 0.033333335f * Scn_GetFrameDelta(gmScene);
        self->field_26198 = self->field_26194;
        self->field_26194 += step;
        (self->*self->mState)();

        // In the poll state, play a sound each time the state clock crosses
        // an integer boundary.
        if (self->mState == &CVision::pollVisionSlots) {
            if ((int)self->field_26198 != (int)self->field_26194) {
                cf::CfSoundMan::playActorSound(0, 0x1c1, 0, 0,
                                               0.6f);
            }
        }
        if (self->field_261A0 != self->field_26194) {
            self->field_2619C += step;
        }
    }

    CVisionSub* subEnd = (self->sub.field_00 != 0) ? &self->sub : 0;
    if (subEnd == 0) {
        for (int pi = 0; pi < 3; pi++) {
            CVisionFusion* p =
                (CVisionFusion*)MapFx_ResolveOwner(
                    cf::CfGameManager::getPlayer(pi));
            if (p != 0) {
                p->field_3388 &= ~0x8u;
            }
        }
        self->setState(NULL);
    }
    }
    break;
    }
}



void CVision::openVisionPairEngage() {
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    CActorParam* p1 = static_cast<CActorParam*>(MapFx_ResolveOwner((void*)findObjectById(sub->field_00)));
    CActorParam* p2 = static_cast<CActorParam*>(MapFx_ResolveOwner((void*)findObjectById(sub->field_04)));
    if (p1 == 0 || p2 == 0) {
        this->teardownVisionFx(1);
        return;
    }
    // Retail materializes the equality test via mfcr/extrwi (value context).
    bool atBase = (0.0f == this->field_2619C);
    if (atBase) {
        cfCam_copySavedState(0);
        CBattleManager::getInstance()->CBattleMan_ResetTimer();
    }
    if (isStateTimeReached(0.0f)) {
        refreshBattleActors(CBattleManager::getInstance(), 0.5f, 3);
    }
    if (isStateTimeReached(0.5f)) {
        refreshBattleActors(CBattleManager::getInstance(), 0.0f, 3);
    }
    if (isStateTimeReached(0.5f)) {
        this->createVisionEffect(0);
        cf::CfSoundMan::playActorSound(0, 0x1be, 0, 0, 0.6f);
    }
    if (isStateTimeReached(0.8333334f)) {
        {
            CfEnumListHolder vdlist;
            startEnumObjects(vdlist.get(), 0x328, 0);
            u32 i = 0;
            while (i < *(u32*)((u8*)vdlist.get() + 0x620)) {
                void* elem = getObjectAt(vdlist.get(), i);
                void* obj = dynamic_cast<cf::CfObjectModel*>(static_cast<cf::CfObject*>(elem));
                if (obj == 0) {
                    this->teardownVisionFx(1);
                    return;
                }
                u32 id = static_cast<cf::CfObjectModel*>(obj)->field_0x74;
                if (sub->field_00 != id && sub->field_04 != id) {
                    ((CVisionEnumElem*)obj)->vf190(1);
                }
                i++;
            }
        }
        if (getGlobalSda() != 0) {
            u8* sda = getGlobalSda();
            sda[0xa8] = 1;
        }
        this->createVisionEffect(1);
        CfSoundMan_ApplyFxSendAll(0, 0x2, 0.5f);
        CfSoundMan_ApplyFxSendAll(1, 0x0, 0.5f);
        CCharVoiceMan_ReleaseVoices(1);
        setState(&CVision::resumeVisionFromFader);
    }
    if (p1->CActorParam_isBattleLocked() != 0 ||
        p2->CActorParam_isBattleLocked() != 0) {
        this->checkVisionCallbackState();
    }
}



// ---------------------------------------------------------------------------
// us-801a5c98: Per-player vision callback management (retail manageVisionPlayerCallbacks).
// ---------------------------------------------------------------------------
void CVision::manageVisionPlayerCallbacks() {
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    if (sub->field_824 & 0x40000) {
        CActorParam* p1 = static_cast<CActorParam*>(MapFx_ResolveOwner((void*)findObjectById(sub->field_00)));
        CActorParam* p2 = static_cast<CActorParam*>(MapFx_ResolveOwner((void*)findObjectById(sub->field_04)));
        if (p1 == 0 || p2 == 0) {
            this->teardownVisionFx(1);
            return;
        }
        // Retail materializes the equality test via mfcr/extrwi (value context).
        bool atBase = (0.0f == this->field_2619C);
        if (atBase) {
            refreshBattleActors(CBattleManager::getInstance(), 0.01f, 3);
        }
        if (isStateTimeReached(1.0f)) {
            CUICfManager_queueFactoryMenu(5, 1.0f);
        }
        if (sub->field_824 & 0x80000) {
            setState(&CVision::openVisionForPairs);
        }
        if (isStateTimeReached(2.0f)) {
            setState(&CVision::runVisionIdleWindows);
        }
        if (p1->CActorParam_isBattleLocked() != 0 ||
            p2->CActorParam_isBattleLocked() != 0) {
            this->checkVisionCallbackState();
        }
    }
}



void CVision::openVisionForPairs() {
    u32 dlt, obj, pfn;
    u32* src;
    CActorParam* p1 = 0;
    CActorParam* p2 = 0;
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    p1 = static_cast<CActorParam*>(MapFx_ResolveOwner((void*)findObjectById(sub->field_00)));
    p2 = static_cast<CActorParam*>(MapFx_ResolveOwner((void*)findObjectById(sub->field_04)));
    if (p1 == 0 || p2 == 0) {
        this->teardownVisionFx(1);
        return;
    }
    // Retail materializes the equality test via mfcr/extrwi (value context).
    bool atBase = (0.0f == this->field_2619C);
    if (atBase) {
        mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
        CTaskGame_openVision(1, 0x12f, 0.9f, (u32)mem, 2, 1);
    }
    if (isStateTimeReached(0.0f)) {
        refreshBattleActors(CBattleManager::getInstance(), 0.5f, 3);
    }
    if (isStateTimeReached(0.5f)) {
        refreshBattleActors(CBattleManager::getInstance(), 0.0f, 3);
    }
    if (isStateTimeReached(0.5f)) {
        this->createVisionEffect(0);
        cf::CfSoundMan::playActorSound(0, 0x1be, 0, 0, 0.6f);
        cf::CfGameManager::lookupEffectForResource(0, 0, 0);
    }
    if (isStateTimeReached(0.8333334f)) {
        {
            CfEnumListHolder vdlist;
            startEnumObjects(vdlist.get(), 0x328, 0x1);
            u32 i = 0;
            while (i < *(u32*)((u8*)vdlist.get() + 0x620)) {
                void* elem = getObjectAt(vdlist.get(), i);
                void* obj = dynamic_cast<cf::CfObjectModel*>(static_cast<cf::CfObject*>(elem));
                if (obj == 0) {
                    this->teardownVisionFx(1);
                    return;
                }
                u32 id = static_cast<cf::CfObjectModel*>(obj)->field_0x74;
                if (sub->field_00 != id && sub->field_04 != id) {
                    ((CVisionEnumElem*)obj)->vf190(1);
                }
                i++;
            }
        }
        if (getGlobalSda() != 0) {
            u8* sda = getGlobalSda();
            sda[0xa8] = 1;
        }
        this->createVisionEffect(1);
        CfSoundMan_ApplyFxSendAll(0, 0x2, 0.5f);
        CfSoundMan_ApplyFxSendAll(1, 0x0, 0.5f);
        CCharVoiceMan_ReleaseVoices(1);
        setState(&CVision::resumeVisionFromFader);
    }
    if (p1->CActorParam_isBattleLocked() != 0 ||
        p2->CActorParam_isBattleLocked() != 0) {
        this->checkVisionCallbackState();
    }
}



void CVision::runVisionIdleWindows() {
    // Retail materializes the equality test via mfcr/extrwi (value context).
    bool atBase = (0.0f == this->field_2619C);
    if (atBase) {
        this->createVisionEffect(3);
        mtl::ALLOC_HANDLE mem = mtl::MemManager::getHandleMEM2();
        CTaskGame_openVision(1, 0x130, 0.9f, (u32)mem, 2, 1);
    }
    if (isStateTimeReached(0.5f)) {
        cf::CfGameManager::lookupEffectForResource(0, 0, 0);
        cfCam_pushStateToActive((cf::CfCamFollow*)0);
    }
    if (isStateTimeReached(3.0f)) {
        this->teardownVisionFx(0);
    }
}



void CVision::resumeVisionFromFader() {
    CVisionSub* sub = (this->sub.field_00 == 0) ? 0 : &this->sub;
    if (sub == 0) {
        this->teardownVisionFx(1);
        return;
    }
    CVisionFusionV* p1 = (CVisionFusionV*)MapFx_ResolveOwner((void*)findObjectById(sub->field_00));
    CVisionFusionV* p2 = (CVisionFusionV*)MapFx_ResolveOwner((void*)findObjectById(sub->field_04));
    if (p1 == 0 || p2 == 0) {
        this->teardownVisionFx(1);
        return;
    }
    // Retail materializes the equality test via mfcr/extrwi (value context).
    bool atBase = (0.0f == this->field_2619C);
    if (atBase) {
        // Resume callback clear: restore the sub fader, play a sound.
        if (sub->field_824 & 0x20000) {
            sub->field_0C->field_7C = 4.0f;
        } else {
            sub->field_0C->field_7C = 2.0f;
        }
        if (sub->field_824 & 0x20000) {
            updateBattleEffectState__Q22cf13CfGameManagerFv(0x26, 0);
        }
        cf::CfSoundMan::playActorSound(0, 0x1bf, 0, 0, 0.6f);
    }
    if (isStateTimeReached(0.0f)) {
        // Virtual dispatches through the retail vtable slots (typed casts so
        // MWCC emits the standard r12 mtctr/bctrl member-call sequence).
        ((CVisionFusionSub*)p1)->vf5C4(1.0f);
        if (sub->field_824 & 0x20000) {
            ((CVisionFusionSub*)p1)->vf5C8(1);
            CfObjectMove_setAnimModeArgs((u8*)p1 + 0x3e9c, 0x11, 1, -1, 1);
        } else {
            CfObjectMove_setAnimModeArgs((u8*)p1 + 0x3e9c, 0x1, 1, -1, 1);
        }
        dispatchItemLoad(p1, 0x4000);
        if (p1 != p2) {
            ((CVisionFusionSub*)p2)->vf5C4(1.0f);
            CfObjectMove_setAnimModeArgs((u8*)p2 + 0x3e9c, 0x1, 1, -1, 1);
            dispatchItemLoad(p2, 0x4000);
            p2->field_3388 |= 0x2;
        }
        if (p2->field_3F00 & 0x2) {
            if (isFusionHpLagging(p2)) {
                this->teardownVisionFx(1);
            }
        }
    }
    if (isStateTimeReached(0.33333334f)) {
        driveVisionUpdate(1);
    }
    f32 f = ((CVisionFusionSub*)p1)->vf5BC();
    if (f == 0.0f) {
        setState(&CVision::checkSecondFusionVision);
    }
}



// ---------------------------------------------------------------------------
// us-801a678c: Second-fusion vision check. When the fusion's 0x2 flag is up,
// cancel vision if the remaining time is short, then run the D08/CE4 timer
// windows (retail checkSecondFusionVision).
// ---------------------------------------------------------------------------
void CVision::checkSecondFusionVision() {
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    CVisionFusionV* p2 = (CVisionFusionV*)MapFx_ResolveOwner((void*)findObjectById(sub->field_04));
    if (p2->field_3F00 & 0x2) {
        if (isFusionHpLagging(p2)) {
            this->teardownVisionFx(1);
        }
    }
    if (isStateTimeReached(0.16666667f)) {
        refreshBattleActors(CBattleManager::getInstance(), 0.0f, 0x24);
    }
    if (isStateTimeReached(0.16666667f)) {
        driveVisionUpdate(2);
    }
    if (isStateTimeReached(0.5f)) {
        setState(&CVision::func_801A5260);
    }
}


// Parameter objects traversed by gateVisionByFusionParam via the fusion vtable.
class CVisionPrmHolder {
public:
    u8 unk0[0x50];
    CVisionPrm* field_50;   // 0x50
};

class CVisionPrm {
public:
    u8 unk0[0x44];
    u8 b_44;                // 0x44 (retail lbz: unsigned byte)
};


void CVision::func_801A5260() {
    if (isStateTimeReached(0.33333334f)) {
        driveVisionUpdate(4);
    }
    if (isStateTimeReached(1.3333334f)) {
        setState(&CVision::runVisionTierWindows);
    }
}



void CVision::runVisionTierWindows() {
    if (isStateTimeReached(0.0f)) {
        refreshBattleActors((CBattleManager*)cf::CBattleManager::getInstance(),
                      1.0f, 0x10);
        refreshBattleActors((CBattleManager*)cf::CBattleManager::getInstance(),
                      1.0f, 0x24);
    }
    if (isStateTimeReached(10.0f)) {
        this->checkVisionCallbackState();
    }
}



// us-801a6b64: Match the vision sub-object's model against `obj`; when it
// matches one of the callback identities, install the associated vision FX
// callback on the vision slots.
void CVision::matchVisionModelCallback(CVisionBattleObj* obj, CVisionBattleObj* other) {
    // Identity/callback table base (retail anchors it in a saved GPR).
    StateFunc state = mState;
    if (!state) {
        return;
    }
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    CVisionBattleObj* fu = (CVisionBattleObj*)MapFx_ResolveOwner((void*)findObjectById(sub->field_00));
    if (fu == 0) {
        this->teardownVisionFx(1);
        return;
    }
    if (obj != fu) {
        return;
    }

    // Only the two FX states install the item blocks; the poll state
    // releases the slot instead.
    if (isState(&CVision::runVisionTierWindows) || isState(&CVision::gateVisionByFusionParam)) {
        // FX-install path: pull the item block and the mid block from `obj`.
        CVisionInitBlock* src = obj->vf298();
        sub->items[obj->vf2A8()] = *src;
        if (obj->vf2A8() == 0) {
            CVisionInitBlock* mid = obj->vf298();
            *(CVisionSubMid*)&sub->field_10 = *(CVisionSubMid*)mid;
            f32 sum = mid->f_5C + mid->f_60;
            int r0;
            if (sum >= 0.0f) {
                if (sub->field_84 & 0x80) {
                    r0 = 0;
                } else {
                    f64 adj = (sum > 0.0f) ? 0.5 : -0.5;
                    r0 = (int)(sum + adj);
                }
            } else {
                r0 = 0;
            }
            if (r0 <= 0) {
                sub->f_6C = 0.0f;
            }
        } else {
            CVisionInitBlock* d = obj->vf298();
            if (d->w_74pair[0] & 1) {
                sub->field_84 |= d->w_74pair[0];
            } else {
                sub->field_88 |= d->w_74pair[0];
            }
        }
        if (obj->vf2A8() > 0) {
            CVisionInitBlock* d2 = obj->vf298();
            f32 sum2 = d2->f_5C + d2->f_60;
            int r0b;
            if (sum2 >= 0.0f) {
                if (d2->w_74pair[0] & 0x80) {
                    r0b = 0;
                } else {
                    f64 adj2 = (sum2 > 0.0f) ? 0.5 : -0.5;
                    r0b = (int)(sum2 + adj2);
                }
            } else {
                r0b = 0;
            }
            if (r0b > 0) {
                CVisionInitBlock* d3 = obj->vf298();
                f32 sum3 = d3->f_5C + d3->f_60;
                int r0c;
                if (sum3 >= 0.0f) {
                    if (d3->w_74pair[0] & 0x80) {
                        r0c = 0;
                    } else {
                        f64 adj3 = (sum3 > 0.0f) ? 0.5 : -0.5;
                        r0c = (int)(sum3 + adj3);
                    }
                } else {
                    r0c = 0;
                }
                if (r0c > 0) {
                    sub->f_6C += (f32)(f64)r0c;
                }
            }
        }
        if (other->vf2BC() != 0 || (obj->vf298()->w_74pair[1] & 0x1000)) {
            sub->field_824 |= 0x400;
        }

        // Install the +0x78 identity callback with the fader fields.
        setState(&CVision::gateVisionByFusionParam);
    } else if (isState(&CVision::pollVisionSlots)) {
        ScMain_Reset((ScMain*)sub);
    } else if (isState(&CVision::driveSubVisionFx)) {
    }
}



void CVision::gateVisionByFusionParam() {
    // Reverse-declaration coloring (see forwardVisionShowRequests): the parameter is
    // consumed before the first calls and dies into cv, which is assigned
    // only after them - so no callee-saved home is needed for the parameter
    // and the locals take p=r31, cv=r30, byte/changed=r29 as in retail.
    CVision* cv;
    u8 byte;
    int changed;
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    // Retail dereferences the conditional sub pointer unconditionally
    // (field_00 != 0 guarantees it is valid in practice).
    CVisionFusion* p = (CVisionFusion*)MapFx_ResolveOwner((void*)findObjectById(sub->field_00));
    cv = this;
    if (p == 0) {
        cv->teardownVisionFx(1);
        return;
    }
    // Retail materializes the equality test via mfcr/extrwi (value context).
    bool atBase = (0.0f == cv->field_2619C);
    if (atBase) {
        p->field_3388 |= 0x2;
    }
    // The MapFx_ResolveOwner object carries its vtable at +0; dispatch through
    // the typed sub view while keeping CVisionFusion for the data fields.
    CVisionPrmHolder* a = ((CVisionFusionSub*)p)->vf2A4();
    CVisionPrm* prm = a->field_50;
    byte = prm->b_44;
    s32 result = ((CVisionFusionSub*)p)->vf2A8(prm);
    // Retail r29 flag: subfc/adde idiom for `byte <= result` (byte is the
    // zero-extended lbz value, so the compare is signed vs [0,255]).
    changed = byte <= result;

    if (cv->isStateTimeReached(0.0f)) {
        if (changed) {
            CBattleManager::getInstance()->CBattleMan_SetTimers(0.25f, 0.415f, 8);
        }
    }
    if (cv->isStateTimeReached(0.0f)) {
        driveVisionUpdate(8);
    }
    if (cv->isStateTimeReached(0.415f)) {
        if (changed) {
            refreshBattleActors(CBattleManager::getInstance(), 0.0f, 3);
        }
    }
    if (cv->isStateTimeReached(0.415f)) {
        // Without the flag, bail out early unless vt2BC says otherwise.
        if (!changed) {
            if (((CVisionFusionSub*)p)->vf2BC() == 0) {
                return;
            }
        }
        cv->setState(&CVision::forwardVisionShowRequests);
    }
}



// ---------------------------------------------------------------------------
// us-801a7578: When the vision field is active, ask each player's battle
// state whether it should show, and forward it to CUICfManager_queueFactoryMenu (retail
// forwardVisionShowRequests).
// ---------------------------------------------------------------------------
void CVision::forwardVisionShowRequests() {
    CVisionSub* sub;
    CActorParam* p;
    int i;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    if (isStateTimeReached(0.0f)) {
        f32 scl = 8.0f;
        if (CfCode_GetSubObject((cf::CfCode800F42AC*)sub) != 0) {
            if (((CVisionRefObj*)CfCode_GetSubObject((cf::CfCode800F42AC*)sub))->b_42 == 1) {
                scl = 12.0f;
            }
        }
        // Each party member's status-table bonus (id 0x6C) widens the range.
        for (i = 0; i < 3; i++) {
            p = static_cast<CActorParam*>(MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i)));
            if (p != 0 && p->CActorParam_getStatusTable() != 0) {
                s32 out;
                if (IdTable_GetSum(p->CActorParam_getStatusTable(), 0x6c, &out) != 0) {
                    scl += out;
                }
            }
        }
        if (sub->field_824 & 0x20000) {
            scl = sub->field_0C->field_2C;
        }
        if (CBattleManager::getInstance()->CheckUnk84Flag(0x400) != 0) {
            scl = 4.0f;
        }
        if (CBattleManager::getInstance()->CheckUnk84Flag(0x800) != 0) {
            scl = 300.0f;
        }
        sub->field_830 = scl;
        driveVisionUpdate(0x10);
    }
    if (isStateTimeReached(0.33333334f)) {
        setState(&CVision::runVisionResetWindows);
    }
}




void CVision::runVisionResetWindows() {
    if (isStateTimeReached(0.0f)) {
        this->createVisionEffect(2);
        CfSoundMan_StopSlotByMode(0, 0x1bf, 0);
        cf::CfSoundMan::playActorSound(0, 0x1c0, 0, 0, 0.6f);
    }
    if (isStateTimeReached(0.33333334f)) {
        {
            CfEnumListHolder vdlist;
            startEnumObjects(vdlist.get(), 0x328, 0);
            // Flag every matching player object; bail out with teardownVisionFx(1) if the
            // cast fails mid-iteration.
            u32 i = 0;
            while (i < *(u32*)((u8*)vdlist.get() + 0x620)) {
                void* elem = getObjectAt(vdlist.get(), i);
                void* obj = dynamic_cast<cf::CfObjectModel*>(static_cast<cf::CfObject*>(elem));
                if (obj == 0) {
                    this->teardownVisionFx(1);
                    return;
                }
                ((CVisionEnumElem*)obj)->vf190(0);
                i++;
            }
        }
        if (getGlobalSda() != 0) {
            u8* sda = getGlobalSda();
            sda[0xa8] = 0;
        }
        this->driveVisionFxUpdates();
        this->clearVisionEffect(1);
        cf::CfGameManager::lookupEffectForResource(0, 0, 0);
        cfCam_pushStateToActive((cf::CfCamFollow*)0);
    }
    if (isStateTimeReached(0.6666667f)) {
        setState(&CVision::evalVisionTrigger);
    }
}



void CVision::evalVisionTrigger() {
    CVisionSub* sub = (this->sub.field_00 == 0) ? 0 : &this->sub;
    CVisionFusion* fr = (CVisionFusion*)MapFx_ResolveOwner((void*)findObjectById(sub->field_00));
    CVisionFusion* fr2 = (CVisionFusion*)MapFx_ResolveOwner((void*)findObjectById(sub->field_04));
    // Retail materializes the equality test via mfcr/extrwi (value context).
    bool atBase = (0.0f == this->field_2619C);
    if (atBase) {
        aiActionClearBits0006(&fr->field_3380);
    }
    if (isStateTimeReached(0.0f)) {
        refreshBattleActors(CBattleManager::getInstance(), 0.0f, 0x3);
    }
    if (isStateTimeReached(0.0f)) {
        refreshBattleActors(CBattleManager::getInstance(), 1.0f, 0x13);
        fr->field_3388 &= 0xFFFD;
        fr->field_04->v20(0x4000);
        if (fr != fr2) {
            fr2->field_3388 &= 0xFFFD;
            fr2->field_04->v20(0x4000);
        }
        sub->field_0C->field_7C = ScMain_GetRoundedMetric(reinterpret_cast<ScMain*>(sub));
        this->checkVisionCallbackState();
    }
}





// ---------------------------------------------------------------------------
// us-801a7c18: Release the zero/zero slot of the battle manager's vision
// sub-object (retail pollVisionSlots).
// ---------------------------------------------------------------------------
void CVision::pollVisionSlots() {
    if (CBattleManager::getInstance() &&
        &CBattleManager::getInstance()->mVision) {
        manageVisionSlotFx(&CBattleManager::getInstance()->mVision, (void*)0, (void*)0);
    }
}



// us-801a7c60: Manage vision FX on the sub-object. When the fade timer is at
// baseline (field_2619C == 0) only the D48 release-window check runs;
// otherwise the FX setup path drives the fusion's parameter block and either
// finishes immediately (B8BC == 0) or programs the battle object state and
// queues ring events 1..5 before falling into the same window check.
void CVision::driveSubVisionFx() {
    CVisionSub* sub = (this->sub.field_00 != 0) ? &this->sub : 0;
    if (sub == 0) {
        this->teardownVisionFx(1);
        return;
    }
    CVisionBattleObj* fu = (CVisionBattleObj*)MapFx_ResolveOwner((void*)findObjectById(sub->field_00));
    if (fu == 0) {
        this->teardownVisionFx(1);
        return;
    }

    if (0.0f != this->field_2619C) {
        // Setup path: begin driving the FX on the fusion parameter block.
        refreshBattleActors(CBattleManager::getInstance(), 0.0f, 0x13);
        sub->field_824 |= 0x100000;
        aiRebootAction(&((CVisionFusion*)fu)->field_3380);
        CVisionFxParam p;
        memset(&p.mid, 0, sizeof(p.mid));
        memset(&p, 0, sizeof(p));
        if (sub->field_0C != 0) {
            p.mid.b_0D = 0x5a;
            p.h_12 = *((u8*)sub->field_0C + 0x77);
        } else {
            p.mid.b_0D = 0xd;
            p.h_12 = -1;
        }
        p.f_14 = 0.0f;
        p.mid.h_10 = 0;
        p.mid.b_06 = 6;
        aiRingPrepend(&((CVisionFusion*)fu)->field_3380, &p);
        CfObjectMove_setAnimModeArgs((u8*)fu + 0x3e9c, 1, 0, -1, 1);
        if (aiFetchAction(&((CVisionFusion*)fu)->field_3380, &p) == 0) {
            aiActionClearBits0006(&((CVisionFusion*)fu)->field_3380);
            refreshBattleActors(CBattleManager::getInstance(), 1.0f, 0x13);
            setState(&CVision::pollVisionSlots);
            return;
        }

        // Program the battle object from the filled-in parameter block.
        fu->vf298()->w_04 = p.w_00;
        fu->vf298()->w_50 = (u32)p.obj18;
        fu->vf298()->w_74pair[1] &= ~0xC00u;
        if (p.obj18->field_78 & 1) {
            fu->vf298()->w_74pair[1] |= 0x40000000 | 0x800;
        } else {
            fu->vf298()->w_74pair[1] |= 0x40000000 | 0x400;
        }
        sub->field_04 = p.w_00;
        sub->field_0C = p.obj18;

        aiActionClearBits0006(&((CVisionFusion*)fu)->field_3380);
        u32 outC;
        u32 out8;
        previewBattleDamage(CBattleManager::getInstance(), sub, fu, &outC, &out8);
        sub->field_830 = 0.0f;

        // Queue FX events 1..5 on the vision ring at step-increasing times.
        // The time accumulator deliberately lives across the isVisionSlotAnimating
        // call (retail keeps it in f31).
        f32 t = 0.5f;
        if (isVisionSlotAnimating(1) == 0) {
            // Build the five ring events (ids 1..5 at step-increasing times),
            // then enqueue them; MWCC fuses the two loops. Ring fields are
            // reached as far-offset CVision members (retail emits a fresh
            // addis/lwz pair per access, no cached base pointer).
            CVisionU32F32U32 ev[5];
            int k;
            for (k = 0; k < 5; k++) {
                ev[k].a = k + 1;
                ev[k].b = t;
                ev[k].c = 0;
                t += 0.0f;
            }
            for (k = 0; k < 5; k++) {
                CVisionU32F32U32* el = &this->unk261C4.arr[
                    (this->unk261C4.field_64 + this->unk261C4.field_68) % this->unk261C4.w6C];
                *el = ev[k];
                this->unk261C4.field_68 = this->unk261C4.field_68 + 1;
            }
        }
    }

    // Release window check shared by the baseline path and post-setup.
    if (isStateTimeReached(2.5f)) {
        refreshBattleActors(CBattleManager::getInstance(), 1.0f, 0x13);
        setState(&CVision::pollVisionSlots);
    }
}



// ---------------------------------------------------------------------------
// us-801a819c: Validate a battle object / slot and, when it passes, install
// the state-change callback (retail installVisionStateCallback).
// ---------------------------------------------------------------------------
extern "C" int installVisionStateCallback(CVision* self, CVisionObj* obj) {
    if (!self->mState) {
        return 0;
    }
    if ((obj->field_3F00 & 0x4) == 0) {
        return 0;
    }
    CVisionSub* sub = (self->sub.field_00 == 0) ? 0 : &self->sub;
    if (sub == 0) {
        return 0;
    }
    if (obj->field_3F10 != sub->field_00) {
        return 0;
    }
    if (((cf::CBattleState*)(&obj->field_08))->CBattleState_isStatusActive(0x113) == 0 &&
        ((cf::CBattleState*)(&obj->field_08))->CBattleState_isStatusActive(0x114) == 0 &&
        ((cf::CBattleState*)(&obj->field_08))->CBattleState_isStatusActive(0x115) == 0) {
        return 0;
    }
    if ((sub->field_824 & 0x4000) == 0) {
        return 0;
    }
    self->setState(&CVision::driveSubVisionFx);
    return 1;
}



// us-801a82ec: Guard chain deciding whether a vision cutscene may engage on
// `obj` (with `r5` supplying the target actor), then HP/damage timing checks
// and the vision-callback install via vt_14. Returns 1 on success.
int CVision::tryEngageVisionCutscene(CVisionObjV* obj, CVisionObjV* targetObj) {
    if ((obj->field_3F00 & 0x4) == 0) {
        return 0;
    }
    if (obj->vt2BC() != 0) {
        return 0;
    }
    if (getAnimGate() != 0) {
        return 0;
    }
    u32 nc = *((u8*)CBattleManager::getInstance() + 0x1aa);
    // Bitwise AND of bools keeps the closest-to-retail two-compare shape.
    bool hi = nc <= 0x18;
    bool outOfRange = (nc >= 1) & hi;
    if (outOfRange) {
        return 0;
    }
    if (*(s16*)((u8*)CBattleManager::getInstance() + 0x20c8) != 0) {
        return 0;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x40000)) {
        return 0;
    }
    cf::CfGameManager::getInstance();
    if (CfRes_getE24Bit22() != 0) {
        return 0;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x200) != 0) {
        return 0;
    }
    if (CBattleManager::getInstance()->CheckUnk84Flag(0x200) != 0) {
        return 0;
    }
    if (GetItemMulti_IsActiveFlag() != 0) {
        return 0;
    }

    // Active-callback gate: retail normalizes each runtime-helper result via
    // '!' (cntlzw), and rejects only callbacks matching NEITHER known identity.
    if (mState && mState != &CVision::pollVisionSlots &&
        mState != &CVision::driveSubVisionFx) {
        return 0;
    }

    // Target fusion from `r5` (+4 id, +0x50 actor requirement).
    CVisionActor50* actor = targetObj->field_50;
    CVisionFusionV* target = (CVisionFusionV*)MapFx_ResolveOwner((void*)findObjectById(targetObj->field_04));
    if (target == NULL || actor == NULL) {
        return 0;
    }
    if (MapFx_ResolveOwner(cf::CfGameManager::getPlayer(0)) == NULL) {
        return 0;
    }

    int engage = 0;
    if (CBattleManager::getInstance()->CheckUnk84Flag(0x100) == 0) {
        // Movie/dialogue mode gates: the pending-event id must be clear and the
        // current event must be an accepted type (or the damage preview failed).
        if (CtrlRemote_TouchBitByArg(0x335e) != 0) {
            return 0;
        }
        s32 mode = CtrlRemote_TouchBitByArg(0x20);
        f32 outDamage;
        u32 outCount;
        s32 ok = CtrlObjectParam_FindSlotTypeIndex(CtrlObjectParam_GetSlotTableBase(), 1, (int*)&outDamage, (int*)&outCount);
        if (ok == 0 && mode != 0x166) {
            return 0;
        }
        void* row = CtrlObjectParam_GetCharEntry(1);
        if (CtrlObjectParam_GetRowColumnByte(row) != 0) {
            return 0;
        }
        if (mode <= 0x1f) {
            return 0;
        }
        if (mode > 0x16a && mode < 0x178) {
            return 0;
        }
    } else {
        if (actor->field_3C != 0) {
            return 0;
        }
    }

    // Cancel while the target's remaining-HP delta falls below the threshold.
    if (target->field_3F00 & 0x2) {
        if (isFusionHpLagging(target)) {
            return 0;
        }
    }

    if ((actor->field_78 & 0x1000) != 0) {
        engage = 1;
    } else if (CBattleManager::getInstance()->CheckUnk84Flag(0x100) != 0) {
        engage = 1;
    } else {
        // The active vision slot (if any) must already hold this model id.
        CVisionSub* active = this->sub.field_00 != 0 ? &this->sub : NULL;
        if (active != NULL && active->field_00 == obj->field_3F10) {
            engage = 1;
        }
    }

    // Damage timing: engage when incoming damage would exceed max HP or drop
    // the HP fraction below the 0.15f threshold.
    if (obj != (CVisionObjV*)target) {
        f32 total = 0.0f;
        u32 hits = 0;
        CBattleManager_preCalcTotalDamage(cf::CBattleManager::getInstance(), obj, &total, &hits);
        if (hits != 0 && total > 0.0f) {
            f32 hpMax = target->vt128();
            if (total >= hpMax) {
                engage = 1;
            }
            f32 hpDen = target->vt12C();
            f32 hpCur = target->vt128();
            f32 frac = (hpCur - total) / hpDen;
            if (frac <= 0.15f) {
                engage = 1;
            }
        }
    }
    if (engage != 0) {
        if (this->setupVisionEngagement(obj, target) == 0) {
            return 0;
        }
    }
    return 1;
}


int CVision::setupVisionEngagement(void* obj, void* obj2) {
    if (obj == 0) {
        this->teardownVisionFx(1);
        return 0;
    }
    CVisionObj* o = (CVisionObj*)obj;
    CVisionSubRef* eff = *(CVisionSubRef**)((u8*)obj + 0x3e74);
    if (eff == 0) {
        this->teardownVisionFx(1);
        return 0;
    }
    // Active vision slot (or none): if one exists it must either be fading
    // out (0x8000) or already own this model id.
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    if (sub != 0) {
        if (eff->field_78 & 0x8000) {
            this->checkVisionCallbackState();
        } else if (sub->field_00 != o->field_3F10) {
            return 0;
        }
    }
    if (sub == 0) {
        // Claim a free slot. A slot already holding this id cancels instead.
        // The scans walk a cursor anchored at `this' (id sits at +0x04) while
        // the hit is materialised from the live index.
        u32 want = o->field_3F10;
        CVisionSub* dup;
        if (want == 0) {
            dup = 0;
        } else {
            CVisionSlotScan* walk = (CVisionSlotScan*)this;
            int i = 0;
            while (1) {
                if (walk->id == want) {
                    dup = &this->sub + i;
                    break;
                }
                walk++;
                i++;
                if (i == 4) {
                    dup = 0;
                    break;
                }
            }
        }
        if (dup != 0) {
            sub = 0;
        } else {
            CVisionSlotScan* walk = (CVisionSlotScan*)this;
            int j = 0;
            while (1) {
                if (walk->id == 0) {
                    sub = &this->sub + j;
                    break;
                }
                walk++;
                j++;
                if (j == 4) {
                    sub = 0;
                    break;
                }
            }
        }    }
    if (sub == 0) {
        return 0;
    }
    // Remaining-vision ratio; zero denominator means the full default.
    if (0.0f == getVisionFaderRate(eff)) {
        return 0;
    }
    ScMain_Reset((ScMain*)sub);
    sub->field_00 = o->field_3F10;
    sub->field_04 = ((CVisionObj*)obj2)->field_3F10;
    sub->field_0C = eff;
    if (eff->field_78 & 0x8000) {
        sub->field_824 |= 0x20000;
        CtrlRemote_SetSharedBit(0x30e3, 0);
        UIWin_BuildFlagBuf(0x375);
        UIWin_FlagBufClear();
    }
    if (o->field_3F00 & 0x4) {
        u16 h = o->field_3F28;
        if (h == 0x967 || h == 0x96b || h == 0x96c || h == 0x969) {
            sub->field_824 |= 0x40000;
        }
    }
    eff->field_7C = eff->field_2C;
    Vision_CopyEngageActor(obj, &this->unk20D4[0]);
    if (obj2 != 0 && obj2 != obj) {
        Vision_CopyEngageActor(obj2, &this->unk20D4[1]);
    }
    // Clear the engaged flag on every other battle actor and refresh its
    // per-slot vision parameter block.
    {
        CfEnumListHolder vdlist;
        startEnumObjects(vdlist.get(), 0x20, 0);
        for (u32 i = 0; i < ((CVisionEnumList*)vdlist.get())->count; i++) {
            void* elem = getObjectAt(vdlist.get(), i);
            void* actor = dynamic_cast<cf::CfObjectActor*>(static_cast<cf::CfObject*>(elem));
            if (actor != obj && actor != obj2) {
                CVisionActor3388* a = (CVisionActor3388*)actor;
                a->field_3388 &= ~0x8u;
                Vision_CopyEngageActor(actor, (u8*)this + i * 0x4818 + 0xB104);
            }
        }
    }
    eff->field_7C = 10.0f;
    this->field_26194 = 0.0f;
    this->field_26198 = 0.0f;
    visionSharedStateFlags |= 0x1;
    gmGameFlags |= 0x400;
    CCharVoiceMan_PushFreshSoundNode(obj, obj2);
    // Install the fade-in / fade-out resume callback depending on the
    // auto-vision flag captured above.
    if (sub->field_824 & 0x40000) {
        setState(&CVision::manageVisionPlayerCallbacks);
    } else {
        setState(&CVision::openVisionPairEngage);
    }
    return 1;
}



// ---------------------------------------------------------------------------
// us-801a8c10: Vision state check. If the installed callback matches the
// 0x114 table entry, clear the vision field; otherwise branch on the 0x120
// entry (retail checkVisionCallbackState).
// ---------------------------------------------------------------------------
void CVision::checkVisionCallbackState() {
    if (!isState(&CVision::evalVisionTrigger)) {
        if (!isState(&CVision::pollVisionSlots)) {
            this->teardownVisionFx(1);
        } else {
            this->teardownVisionFx(0);
        }
        return;
    }
    // 0x114 entry matched: clear the vision field.
    this->field_26194 = 0.0f;
    // Clear the two global state bytes/words (bit-range masks).
    u8 da0 = visionSharedStateFlags;
    visionSharedStateFlags = da0 & 0xFE;
    u32 e24 = gmGameFlags;
    gmGameFlags = e24 & 0xFBFFFFFF;
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    if (sub->field_824 & 0x20000) {
        CtrlRemote_SetSharedBit(0x30e3, 1);
    }
    // Per-player: refill the arts gauge from the status-table sum.
    int i = 0;
    do {
        CActorParam* p = static_cast<CActorParam*>(MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i)));
        if (p != 0 && p->CActorParam_getStatusTable() != 0) {
            s32 out;
            if (IdTable_GetSum(p->CActorParam_getStatusTable(), 0x39, &out) != 0) {
                p->CActorParam_addArtsGauge(out);
            }
        }
        i++;
    } while (i < 3);
    setState(&CVision::pollVisionSlots);
}



// us-801a8e38: Drive vision FX updates on the two sub-object fusions and on
// every other in-play actor, then run the per-slot FX / flag management.
void CVision::driveVisionFxUpdates() {
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    CVisionBattleObj* p1 = (CVisionBattleObj*)MapFx_ResolveOwner((void*)findObjectById(sub->field_00));
    CVisionBattleObj* p2 = (CVisionBattleObj*)MapFx_ResolveOwner((void*)findObjectById(sub->field_04));
    if (p1 == 0) {
        this->teardownVisionFx(1);
        return;
    }
    if (p2 == 0) {
        this->teardownVisionFx(1);
        return;
    }
    p1->sub8.s30(0x10);
    Vision_CopyFxActor(p1, &this->unk20D4[0]);
    if (p2 != 0 && p1 != p2) {
        p2->sub8.s30(0x10);
        Vision_CopyFxActor(p2, &this->unk20D4[1]);
        requestItemLoad(reinterpret_cast<CfMapItemLoader*>(p2), 0x40);
    }

    {
        CfEnumListHolder vdlist;
        startEnumObjects(vdlist.get(), 0x20, 0);
        u32 off, i;
        i = 0;
        off = 0;
        for (; i < ((CVisionEnumList*)vdlist.get())->count; off += 0x4818, i++) {
            void* elem = getObjectAt(vdlist.get(), i);
            void* obj = dynamic_cast<cf::CfObjectActor*>(static_cast<cf::CfObject*>(elem));
            if (obj == (void*)p1 || obj == (void*)p2) {
                continue;
            }
            Vision_CopyFxActor(obj, (u8*)this + (off + 0x10000) - 0x4efc);
            requestItemLoad(reinterpret_cast<CfMapItemLoader*>(obj), 0x40);
        }
    }
    refreshBattleActors(CBattleManager::getInstance(), 0.0f, 3);

    // Push the five sub-item blocks onto the fusion, then copy the first
    // block back into the fusion's own second block.
    CVisionInitBlock* src = sub->items;
    int n = 0;
    do {
        *p1->vf29C(n) = *src;
        n++;
        src++;
    } while (n < 5);
    *p1->vf2A4() = *p1->vf29C(0);
    if (p1 != p2) {
        p1->vf2C4(p2, 0.0f, 2500.0f, 0.0f);
    }
    sub->field_0C->field_7C = 3.0f;
    CfSoundMan_ClearFxEffect(0, 0);
    CfSoundMan_ClearFxEffect(1, 0);
    CCharVoiceMan_ReleaseVoices(0);

    // Enumerate the 0x8000000-tagged list; raise a state flag on every
    // actor whose battle-state id lies outside both vision effect id ranges
    // [0xa1,0xa4] and [0xb8,0xb8] (visionEffectClassTable).
    CfEnumListHolder vdlist2;
    startEnumObjects(vdlist2.get(), 0x80000, 0);
    for (u32 i = 0; i < ((CVisionEnumList*)vdlist2.get())->count; i++) {
        void* elem = getObjectAt(vdlist2.get(), i);
        void* obj = dynamic_cast<cf::CfObjectEff*>(static_cast<cf::CfObject*>(elem));
        if (obj == 0) {
            this->teardownVisionFx(1);
            return;
        }
        CVisionActorRef* act = (CVisionActorRef*)obj;
        if (((CVisionBattleObj*)obj)->vf1A4(2) != 0) {
            int id = act->field_8C;
            if ((id < 0xa1 || 0xa4 < id) && (id < 0xb8 || 0xb8 < id)) {
                act->field_68 |= 0x40;
            }
        }
    }
}



void CVision::teardownVisionFx(int releaseFx) {
    CVisionSub* sub;
    if (this->sub.field_00 == 0) {
        sub = 0;
    } else {
        sub = &this->sub;
    }
    CfEnumListHolder vdlist;
    startEnumObjects(vdlist.get(), 0x328, 0);
    for (u32 i = 0; i < ((CVisionEnumList*)vdlist.get())->count; i++) {
        void* elem = getObjectAt(vdlist.get(), i);
        void* obj = dynamic_cast<cf::CfObjectModel*>(static_cast<cf::CfObject*>(elem));
        if (obj == 0) {
            this->teardownVisionFx(1);
            return;
        }
        // Virtual dispatch through vtable slot 0x190.
        ((CVisionEnumElem*)obj)->vf190(0);
    }
    if (getGlobalSda() != 0) {
        u8* sda = getGlobalSda();
        sda[0xa8] = 0;
    }
    this->clearVisionEffect(1);
    if (releaseFx != 0) {
        cf::CfGameManager::lookupEffectForResource(1, 0, 0);
        cfCam_pushStateToActive((cf::CfCamFollow*)0);
    }
    refreshBattleActors(CBattleManager::getInstance(), 1.0f, 0x13);
    resetVisionSlots(0);
    if (sub != 0) {
        CVisionFusion* p1 = (CVisionFusion*)MapFx_ResolveOwner((void*)findObjectById(sub->field_00));
        CVisionFusion* p2 = (CVisionFusion*)MapFx_ResolveOwner((void*)findObjectById(sub->field_04));
        if (p1 != 0) {
            p1->field_3388 &= 0xFFFD;
            p1->field_04->v20(0x4000);
        }
        if (p2 != 0) {
            p2->field_3388 &= 0xFFFD;
            p2->field_04->v20(0x4000);
        }
        ScMain_Reset((ScMain*)sub);
    }
    startEnumObjects(vdlist.get(), 0x20, 0);
    for (u32 i = 0; i < *(u32*)((u8*)vdlist.get() + 0x620); i++) {
        void* elem = getObjectAt(vdlist.get(), i);
        CVisionFusion* actor = (CVisionFusion*)dynamic_cast<cf::CfObjectActor*>(static_cast<cf::CfObject*>(elem));
        actor->field_3388 &= 0xFFFD;
        actor->field_04->v20(0x4000);
    }
    this->field_26194 = 0.0f;
    CfSoundMan_ClearFxEffect(0, 0);
    CfSoundMan_ClearFxEffect(1, 0);
    CCharVoiceMan_ReleaseVoices(0);
    visionSharedStateFlags &= ~1;
    gmGameFlags &= ~0x04000000;
    setState(NULL);
}



extern "C" int* getNonZeroSlot1(int* param) {
    if (param[1] == 0) {
        return 0;
    }
    return &param[1];
}



// ---------------------------------------------------------------------------
// us-801a97c0: Lazily create the vision effect at `index` and record the
// owning CVision back-pointer (retail createVisionEffect).
// ---------------------------------------------------------------------------
void CVision::createVisionEffect(int index) {
    // Scaled index materialized before the object base is referenced: MWCC
    // colors/creates the value nodes in statement order, which reproduces the
    // retail rlwinm-before-addis schedule.
    u32 addr = (u32)index * 4;
    CVisionEffect** slot =
        (CVisionEffect**)(addr + (u32)this->effectArray);
    if (*slot != 0) {
        return;
    }
    CVisionEffect* eff =
        (CVisionEffect*)bindIndexedEffect(visionEffectClassTable[index].field_00, 0);
    *slot = eff;
    if (eff != 0) {
        eff->field_B0 = (u32)this;
    }
}



// ---------------------------------------------------------------------------
// us-801a9830: Clear the vision effect at `index` (retail clearVisionEffect).
// ---------------------------------------------------------------------------
void CVision::clearVisionEffect(int index) {
    if (this->effectArray[index] != 0) {
        this->effectArray[index]->field_B0 = 0;
        this->effectArray[index]->field_68 |= 0x40;
    }
    this->effectArray[index] = 0;
}



// ---------------------------------------------------------------------------
// us-801a986c: Clear all four vision effect slots (retail clearAllVisionEffects).
// ---------------------------------------------------------------------------
void CVision::clearAllVisionEffects() {
    for (int i = 0; i < 4; i++) {
        if (this->effectArray[i] != 0) {
            this->effectArray[i]->field_B0 = 0;
            this->effectArray[i]->field_68 |= 0x40;
        }
        this->effectArray[i] = 0;
    }
}



// ---------------------------------------------------------------------------
// us-801a9930: Null out the first effect whose object identity matches
// `value` (retail detachVisionEffect).
// ---------------------------------------------------------------------------
void CVision::detachVisionEffect(CVisionEffect* value) {
    for (int i = 0; i < 4; i++) {
        if (this->effectArray[i] == (CVisionEffect*)value) {
            this->effectArray[i] = 0;
            return;
        }
    }
}



// us-801a9978: Validate a battle slot against the vision state and, per the
// mode `r26`, either route its FX type or engage per-player FX on it.
// r26 is the vision mode: 0 = refresh only, 1..5 = escalating FX tiers with
// fall-through (tier N also re-arms every lower tier). `stage` tracks how
// many element-array pushes have happened so far; each push appends a
// {tag, scaled stage, 0} entry to the ring at unk261C4.w60.
void routeVisionSlotFx(CVision* self, void* slotPtr, int mode, int voiceEnabled, int voiceArg) {
    CVisionBattleObj* fu = (CVisionBattleObj*)MapFx_ResolveOwner((void*)findObjectById(((CVisionBtlSlot*)slotPtr)->w_00));
    MapFx_ResolveOwner((void*)findObjectById(((CVisionBtlSlot*)slotPtr)->w_04));
    if (fu == 0) {
        self->teardownVisionFx(1);
        return;
    }
    int engaged = 0;
    int stage = 0;
    CVisionBtlSlot* slot = (CVisionBtlSlot*)slotPtr;
    // Tier gate: modes 1-3 refuse to re-engage while their flag bit is set.
    switch (mode) {
    case 1:
        if (slot->w_824 & 0x8) return;
        break;
    case 2:
        if (slot->w_824 & 0x4) return;
        break;
    case 3:
        if (slot->w_824 & 0x40) return;
        break;
    }
    if (mode != 0) {
        self->unk261C4.field_68 = 0;
        self->unk261C4.field_64 = 0;
    }
    if (mode != 0) {
        CfEnumListHolder vdlist;
        startEnumObjects(vdlist.get(), 0x20, 0);
        for (u32 i = 0; i < ((CVisionEnumList*)vdlist.get())->count; i++) {
            CVisionBattleObj* obj = (CVisionBattleObj*)MapFx_ResolveOwner(getObjectAt(vdlist.get(), i));
            if (obj->vf308() == 3) {
                obj->vf304(4);
            } else if (obj->vf308() == 0) {
                obj->vf304(2);
            }
        }
    }
    if (mode != 0) {
        if (voiceEnabled != 0) {
            CCharVoiceMan_EnqueuePendingActionVoice(mode, voiceArg, fu);
        }
        SysWinLog_AdvanceTiers(mode);
    }

    // Per-mode FX routing. Cases fall through; each block sets its flag bit
    // (and clears the bit the next tier owns), lazily engages the gauge once,
    // then pushes a ring entry while r26 < 4.
    switch (mode) {
    case 5:
        slot->w_824 |= 0x1;
        restartVisionSlots(1);
        ScMain_Reset((ScMain*)slot);
        cf::PartyGaugeAddClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>((u8*)CBattleManager::getInstance() + 0x194), 0);
        func_800F3970(CBattleManager::getInstance(), fu, 0, 0x17, 0);
        engaged = 1;
    case 4:
        slot->w_824 = (slot->w_824 | 0x2) & ~0x40;
        restartVisionSlots(2);
        if (engaged == 0) {
            cf::PartyGaugeAddClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>((u8*)CBattleManager::getInstance() + 0x194), 0);
            func_800F3970(CBattleManager::getInstance(), fu, 0, 0x18, 0);
            engaged = 1;
        }
    case 3:
        slot->w_824 = (slot->w_824 | 0x4) & ~0x80;
        restartVisionSlots(4);
        if (engaged == 0) {
            cf::PartyGaugeAddClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>((u8*)CBattleManager::getInstance() + 0x194), 0);
            func_800F3970(CBattleManager::getInstance(), fu, 0, 0x19, 0);
            engaged = 1;
        }
        if (mode < 4) {
            u32 sum = self->unk261C4.field_64 + self->unk261C4.field_68;
            u32 idx = sum % self->unk261C4.w6C;
            CVisionU32F32U32* arr = (CVisionU32F32U32*)self->unk261C4.w60;
            CVisionU32F32U32 e;
            e.a = 3;
            e.b = 0.5f * stage + 1.0f;
            e.c = 0;
            arr[idx] = e;
            self->unk261C4.field_68++;
        }
        stage = 1;
    case 2:
        slot->w_824 = (slot->w_824 | 0x8) & ~0x100;
        restartVisionSlots(8);
        // Track the actor's fusion-readiness bit in the tier-2 flag word.
        if (slot->w_88 & 0x1000) {
            slot->w_824 |= 0x400;
        } else {
            slot->w_824 &= ~0x400;
        }
        if (engaged == 0) {
            cf::PartyGaugeAddClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>((u8*)CBattleManager::getInstance() + 0x194), 0);
            func_800F3970(CBattleManager::getInstance(), fu, 0, 0x1a, 0);
            engaged = 1;
        }
        if (mode < 4) {
            u32 sum = self->unk261C4.field_64 + self->unk261C4.field_68;
            u32 idx = sum % self->unk261C4.w6C;
            CVisionU32F32U32* arr = (CVisionU32F32U32*)self->unk261C4.w60;
            CVisionU32F32U32 e;
            e.a = 4;
            e.b = 0.5f * stage + 1.0f;
            e.c = 0;
            arr[idx] = e;
            self->unk261C4.field_68++;
        }
        stage = stage + 1;
    case 1:
        slot->w_824 = ((slot->w_824 | 0x10) & ~0x200) | 0x4000;
        restartVisionSlots(0x10);
        if (engaged == 0) {
            cf::PartyGaugeAddClamped(reinterpret_cast<cf::UnkClass_8018C5FC*>((u8*)CBattleManager::getInstance() + 0x194), 0);
            func_800F3970(CBattleManager::getInstance(), fu, 0, 0x1b, 0);
        }
        {
            CBattleManager::getInstance()->CBattleMan_SetTimers(0.1f, 0.5f * (f64)(s32)mode, 0x13);
        }
        if (mode < 4) {
            u32 sum = self->unk261C4.field_64 + self->unk261C4.field_68;
            u32 idx = sum % self->unk261C4.w6C;
            CVisionU32F32U32* arr = (CVisionU32F32U32*)self->unk261C4.w60;
            CVisionU32F32U32 e;
            e.a = 5;
            e.b = 0.5f * stage + 1.0f;
            e.c = 0;
            arr[idx] = e;
            self->unk261C4.field_68++;
        }
    default:
        break;
    }

    gmPauseFlags |= 0x8;
    if (mode != 5) {
        return;
    }
    // Full-tier engage: fire vf1E8 on the slot and spawn a vision effect for
    // each player whose fusion state passes the Counter_TestBit probe.
    {
        CVisionArg5 data = {0.03f, 0.06f, 0.09f, 0.12f, 0.15f};
        for (int i = 0; i < 3; i++) {
            CVisionBattleObj* pl = (CVisionBattleObj*)MapFx_ResolveOwner(cf::CfGameManager::getPlayer(i));
            if (pl == 0) continue;
            if (pl->vf290() == 0) continue;
            if (Counter_TestBit((void*)pl->vf290(), 0x8c) == 0) continue;
            u16 objId = ((CVisionObjV*)pl)->field_3F28;
            u32 rv = (u32)fu->vf1E8(data);
            s32 n = (s32)(data.f[4] * (f64)rv);
            void* handle = CtrlObjectParam_GetCharEntry(objId);
            CtrlObjectParam_RunPartyArtsFlow(handle, n, 0, (int)fu->vf108(), 0, 0, 1);
        }
    }
}



// ---------------------------------------------------------------------------
// us-801aa050: Release an arbitrary slot of the battle manager's vision
// sub-object (retail releaseVisionSlot). Args are forwarded untouched.
// ---------------------------------------------------------------------------
void releaseVisionSlot(void* a, int b) {
    if (CBattleManager::getInstance() &&
        &CBattleManager::getInstance()->mVision) {
        manageVisionSlotFx(&CBattleManager::getInstance()->mVision, a, (void*)b);
    }
}



// us-801aa0b0: Manage per-battle-slot vision FX. With `slot` set, validate
// the matching battle slot (timing/rounding/state checks) and re-engage FX via
// routeVisionSlotFx; with `slot` null, walk the four 0x834-strided vision slots,
// run the gate/flag machinery, and refresh or clear each slot's effect.
extern "C" void manageVisionSlotFx(CVision* self, void* slot, void* dataArg) {
    if (slot != 0) {
        if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
            return;
        }
        CVisionBtlSlot* bs = (CVisionBtlSlot*)cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (bs == 0) {
            return;
        }
        if (bs->w_824 & 0x10000) {
            return;
        }
        if (ScMain_DecodeFlagPriority((ScMain*)bs) > 2) {
            return;
        }
        u32 x = static_cast<CAIPartyObj*>(slot)->unk3F10;
        if (bs->w_00 != x && bs->w_04 != x) {
            return;
        }
        CVisionBattleObj* fu = (CVisionBattleObj*)MapFx_ResolveOwner((void*)findObjectById(bs->w_00));
        if (fu == 0) {
            return;
        }
        if (fu->vf298()->w_04 != 0) {
            u32 v26 = bs->w_828;
            u32 v25 = bs->w_82C;
            CVision* summed = (CVision*)ScMain_GetSummedInt((ScMain*)bs);
            // Out-params land in stack locals (retail reads sp+0x50 back).
            f32 outF;
            s32 outI;
            previewBattleDamage(CBattleManager::getInstance(), bs, fu, &outF, &outI);
            if (ScMain_IsDistinctFrom((ScMain*)bs, (Sc46C0Other*)fu) != 0) {
                return;
            }
            f32 f1 = outF;
            f64 adj = (f1 > 0.0f) ? 0.5 : -0.5;
            int r = (int)(f1 + adj);
            if ((u32)summed != (u32)r || ((bs->w_824 >> 10) & 1) != ((bs->w_88 >> 12) & 1) ||
                v26 != bs->w_828 || v25 != bs->w_82C) {
                // Retail recomputes the rounded value and derives the rounding
                // direction via the sign-bit abs-diff idiom.
                int rc = (int)outF;
                u32 xorv = (u32)summed ^ (u32)rc;
                u32 bump = ((u32)((s32)xorv >> 1) - (xorv & (u32)summed)) >> 31;
                routeVisionSlotFx(&CBattleManager::getInstance()->mVision, bs, 2, bump, 0);
                return;
            }
            if ((void*)fu != slot) {
                return;
            }
            if (dataArg == 0) {
                return;
            }
            if (*(u16*)((u8*)dataArg + 0xc) == 0x10) {
                if (((cf::CBattleState*)((u8*)slot + 8))->CBattleState_isStatusActive(0x10) != 0) {
                    routeVisionSlotFx(&CBattleManager::getInstance()->mVision, bs, 1, 1, 0);
                    return;
                }
                if (*(f32*)((u8*)dataArg + 0x20) > 0.0f) {
                    routeVisionSlotFx(&CBattleManager::getInstance()->mVision, bs, 1, 1, 0);
                    return;
                }
            }
        } else if ((void*)fu == slot && dataArg != 0 &&
                   *(u16*)((u8*)dataArg + 0xc) == 0x9 &&
                   ((cf::CBattleState*)((u8*)slot + 8))->CBattleState_isStatusActive(0x9) != 0) {
            routeVisionSlotFx(&CBattleManager::getInstance()->mVision, bs, 4, 1, 0);
            return;
        }
        return;
    }

    // r4 == 0 path: walk the four 0x834-strided vision slots. The zero
    // constant stays hoisted in a saved FPR across the whole loop.
    f32 f31 = 0.0f;
    CVisionBtlSlot* p = (CVisionBtlSlot*)&self->sub;
    for (u32 i = 0; i < 4; i++, p++) {
        if (p->w_00 == 0) {
            continue;
        }
#define VISION_VT30(subPtr) (*(u32*)((void* (*)(void*))(*(void***)(void*)(subPtr))[0x30 / 4])((void*)(subPtr)))
        // Retail reuses the incoming argument registers for the per-slot
        // working values (slot -> object, r28 -> effect kind).
        slot = MapFx_ResolveOwner((void*)findObjectById(p->w_00));
        // Second id lookup result is discarded (presence check only).
        MapFx_ResolveOwner((void*)findObjectById(p->w_04));
        if (slot == 0) {
            self->teardownVisionFx(1);
            continue;
        }
        u32 local0 = VISION_VT30(((CVisionBattleObj*)slot)->field_04);
        if (testActorStatus((CVisionBattleObj*)slot, (int*)&local0, 0x802) != 0) {
            self->teardownVisionFx(1);
            continue;
        }
        if (p->w_824 & 0x10000) {
            // Five independent gates; passing all of them cancels the vision.
            u32 m0 = VISION_VT30(((CVisionBattleObj*)slot)->field_04);
            if (testActorStatus((CVisionBattleObj*)slot, (int*)&m0, 0x801) == 0) {
                u32 m1 = VISION_VT30(((CVisionBattleObj*)slot)->field_04);
                if (testActorStatus((CVisionBattleObj*)slot, (int*)&m1, 0x13) == 0) {
                    u32 m2 = VISION_VT30(((CVisionBattleObj*)slot)->field_04);
                    if (testActorStatus((CVisionBattleObj*)slot, (int*)&m2, 0x12) == 0) {
                        u32 m3 = VISION_VT30(((CVisionBattleObj*)slot)->field_04);
                        if (testActorStatus((CVisionBattleObj*)slot, (int*)&m3, 0x800) == 0) {
                            u32 m4 = VISION_VT30(((CVisionBattleObj*)slot)->field_04);
                            if (testActorStatus((CVisionBattleObj*)slot, (int*)&m4, 0x6) == 0) {
                                self->teardownVisionFx(1);
                                continue;
                            }
                        }
                    }
                }
            }
        }
        if (ScMain_GetRatio((ScMain*)p) == f31) {
            // Timer expired: re-arm unless a pair of progress bits is half-set
            // (started but not finished) or the effect flag is already up.
            u32 flags = p->w_824;
            if ((((flags & 1) && !(flags & 0x20)) || ((flags & 2) && !(flags & 0x40)) ||
                 ((flags & 4) && !(flags & 0x80)) || ((flags & 8) && !(flags & 0x100)) ||
                 ((flags & 0x10) && !(flags & 0x200)))) {
                // fall through to the refresh flow below
            } else if (!(flags & 0x10000)) {
                resetVisionSlots(0);
                p->w_824 |= 0x10000;
                if (p->w_824 & 0x20000) {
                    CtrlRemote_SetSharedBit(0x30e3, 0);
                    UIWin_BuildFlagBuf(0x375);
                    UIWin_FlagBufClear();
                }
                continue;
            }
        }
        // Effect-kind accumulator reuses the third argument's register in
        // retail (the slot path's dataArg is dead by now).
        dataArg = (void*)0;
        if (!(p->w_824 & 1) && ((CVisionBattleObj*)slot)->vf2BC() != 0) {
            dataArg = (void*)5;
        }
        if (!(p->w_824 & 2) && dataArg == 0) {
            // Nine gate reads, each fetched and tested immediately (each
            // result lives in its own stack word); all passing selects 4.
#define VOBJ ((CVisionBattleObj*)slot)
            u32 n0 = VISION_VT30(VOBJ->field_04);
            if (testActorStatus(VOBJ, (int*)&n0, 0x806) == 0) {
                u32 n1 = VISION_VT30(VOBJ->field_04);
                if (testActorStatus(VOBJ, (int*)&n1, 0x800) == 0) {
                    u32 n2 = VISION_VT30(VOBJ->field_04);
                    if (testActorStatus(VOBJ, (int*)&n2, 0x805) == 0) {
                        u32 n3 = VISION_VT30(VOBJ->field_04);
                        if (testActorStatus(VOBJ, (int*)&n3, 0x18) == 0) {
                            u32 n4 = VISION_VT30(VOBJ->field_04);
                            if (testActorStatus(VOBJ, (int*)&n4, 0x6) == 0) {
                                u32 n5 = VISION_VT30(VOBJ->field_04);
                                if (testActorStatus(VOBJ, (int*)&n5, 0x801) == 0) {
                                    u32 n6 = VISION_VT30(VOBJ->field_04);
                                    if (testActorStatus(VOBJ, (int*)&n6, 0x13) == 0) {
                                        u32 n7 = VISION_VT30(VOBJ->field_04);
                                        if (testActorStatus(VOBJ, (int*)&n7, 0x12) == 0) {
                                            u32 n8 = VISION_VT30(VOBJ->field_04);
                                            if (testActorStatus(VOBJ, (int*)&n8, 0x19) == 0) {
                                                dataArg = (void*)4;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
#undef VOBJ
        }
        if (((cf::CBattleState*)((u8*)slot + 8))->CBattleState_isStatusActive(0xf) != 0 ||
            ((cf::CBattleState*)((u8*)slot + 8))->CBattleState_isStatusActive(0x9) != 0 ||
            ((cf::CBattleState*)((u8*)slot + 8))->CBattleState_isStatusActive(0xb) != 0) {
            dataArg = (void*)4;
        }
        if (((cf::CBattleState*)((u8*)slot + 8))->CBattleState_isStatusActive(0xc) != 0 &&
            (CfCode_GetSubObject((cf::CfCode800F42AC*)p) == 0 ||
             !(((CVisionRefObj*)CfCode_GetSubObject((cf::CfCode800F42AC*)p))->w_78 & 1))) {
            dataArg = (void*)4;
        }
        if (!(p->w_824 & 4) && dataArg == 0) {
            // Fusion hand-off: run the embedded sub-object's slot-0x4C call
            // and feed the result plus both actors to the battle manager.
            if (ScMain_IsDistinctFrom((ScMain*)p, (Sc46C0Other*)slot) != 0 && !(p->w_824 & 0x20000)) {
                dataArg = (void*)3;
                void* emb = ((CVisionFusion*)slot)->field_3E9C;
                u32 res = ((u32 (*)(void*))(*(void***)emb)[0x4C / 4])(emb);
                p->w_04 = res;
                f32 outF2;
                s32 outI2;
                previewBattleDamage(CBattleManager::getInstance(), p, slot, &outF2, &outI2);
            }
        } else if ((p->w_824 & 4) && (p->w_824 & 0x40)) {
            p->w_824 &= 0x1CE;
        }
        // Each finished progress pair collapses its mask down (the st guard
        // only suppresses the collapse while a refresh is pending).
        if ((p->w_824 & 2) && (p->w_824 & 0x40)) {
            p->w_824 &= 0xE7;
        }
        if ((p->w_824 & 8) && dataArg != 0 && (p->w_824 & 0x100)) {
            p->w_824 &= 0x39C;
        }
        if ((p->w_824 & 0x10) && dataArg != 0 && (p->w_824 & 0x200)) {
            p->w_824 &= 0x738;
        }
#undef VISION_VT30
        if (dataArg != 0) {
            routeVisionSlotFx(self, p, (u32)(uintptr_t)dataArg, 1, 0);
        }
    }
}



// ---------------------------------------------------------------------------
// us-801aa980: Like detachVisionEffect, but also clears the effect's owning
// back-pointer before nulling the slot (IObjectInfo::releaseEffect).
// ---------------------------------------------------------------------------
void CVision::releaseEffect(CfObjectEff* eff) {
    for (int i = 0; i < 4; i++) {
        if (this->effectArray[i] == (CVisionEffect*)eff) {
            CVisionEffect* e = this->effectArray[i];
            e->field_B0 = 0;
            this->effectArray[i] = 0;
            return;
        }
    }
}



void cf::CVision::setEffectScale(u32 active) {
    f32 scl = (active != 0) ? 0.0f : 1.0f;
    for (int i = 0; i < 4; i++) {
        if (effectArray[i] != 0) {
            setChildF50G_(effectArray[i], scl);
            if (effectArray[i]->mSchedule != 0) {
                (effectArray[i]->mSchedule)->Update(1.0f);
            }
        }
    }
}

#pragma once
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"  // cf::CtrlObjectParamEntry (owner)
#include <types.h>
namespace nw4r { namespace g3d { struct ResFileData; } }
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/CUICfManager.hpp"

namespace cf {

class CfObjectMove;  // forward decl (getCfObjectPc signature)
class CActParamAnimGame;

// ---------------------------------------------------------------------------
// vtable dispatch views (never instantiated; no vtables emitted).
// With -RTTI on, MWCC reserves two leading vtable slots (offset-to-top +
// typeinfo), so the virtual at declared index N sits at vtable offset (N+2)*4.
// ---------------------------------------------------------------------------

// Sub-object at CfObjectImplPc::field_378: vtable slots 0x08 / 0x0C / 0x10.
class CfObjectImplPcSub {
public:
    virtual void vf08(u32 flag) = 0;                  // index 0 -> vtable offset 0x08
    virtual void vf0C(u32 a, u32 b, u32 c, u32 d) = 0; // index 1 -> vtable offset 0x0C
    virtual void vf10() = 0;                          // index 2 -> vtable offset 0x10
    virtual void s14() = 0;                           // index 3 -> vtable offset 0x14
};

// Battle object's +0x04 sub-object: vtable slots 0x20 (flag setter) and 0x30
// (returns a word holder whose first word is read as an id) are called by
// ObjPc_BattleActorScan_86E8. Never instantiated, so no vtable is emitted.
class CfObjectImplPcBattle4 {
public:
    virtual void b08();              // index 0
    virtual void b0C();              // index 1
    virtual void b10();              // index 2
    virtual void b14();              // index 3
    virtual void b18();              // index 4
    virtual void b1C();              // index 5
    virtual void vf20(u32 flag);     // index 6 -> vtable offset 0x20
    virtual void b24();              // index 7
    virtual void b28();              // index 8
    virtual void b2C();              // index 9
    virtual u32* vf30();             // index 10 -> vtable offset 0x30
};

// Command-name view of the event record passed to ObjPc_BattleEventCmdDispatch_75D4.
struct CfObjectImplPcEvtCmd {
    u8 _pad00[0x0A];
    u8 field_0A;                     // 0x0A request mode (0x12 gate)
    u8 _pad0B[0x1C - 0x0B];
    char cmd[0x18];                  // 0x1C command name
};

// Status-effect request built on the stack in ObjPc_BattleEventCmdDispatch_75D4 (memset 0x34).
struct CfObjectImplPcEffArg {
    u32 field_00;                    // 0x00 battle id
    u8 _pad04[0x08 - 0x04];
    u32 field_08;                    // 0x08 flag word
    u16 field_0C;                    // 0x0C effect id (0x5f/0x58/0x59/0x5a)
    u8 _pad0E[0x10 - 0x0E];
    u32 field_10;                    // 0x10 payload word
    u8 _pad14[0x20 - 0x14];
    f32 field_20;                    // 0x20 payload float
    u8 _pad24[0x2E - 0x24];
    u16 field_2E;                    // 0x2E kind
    u8 _pad30[0x34 - 0x30];
};

// Node of the battle manager's intrusive linked list (sentinel head at
// CBattleManager+0x48; next pointer at offset 0).
struct CfBattleChainNode {
    CfBattleChainNode* mNext;        // 0x00
};

// Manager/effect object handed back by createNpcActor / createBattleActor and by
// the battle object's vtable slot 0x220; vtable slot 0x194 receives the
// event's bit-7 flag. Never instantiated, so no vtable is emitted.
class CfObjectImplPcEffObj {
public:
    virtual void q00();
    virtual void q04();
    virtual void q08();
    virtual void q0C();
    virtual void q10();
    virtual void q14();
    virtual void q18();
    virtual void q1C();
    virtual void q20();
    virtual void q24();
    virtual void q28();
    virtual void q2C();
    virtual void q30();
    virtual void q34();
    virtual void q38();
    virtual void q3C();
    virtual void q40();
    virtual void q44();
    virtual void q48();
    virtual void q4C();
    virtual void q50();
    virtual void q54();
    virtual void q58();
    virtual void q5C();
    virtual void q60();
    virtual void q64();
    virtual void q68();
    virtual void q6C();
    virtual void q70();
    virtual void q74();
    virtual void q78();
    virtual void q7C();
    virtual void q80();
    virtual void q84();
    virtual void q88();
    virtual void q8C();
    virtual void q90();
    virtual void q94();
    virtual void q98();
    virtual void q9C();
    virtual void qA0();
    virtual void qA4();
    virtual void qA8();
    virtual void qAC();
    virtual void qB0();
    virtual void qB4();
    virtual void qB8();
    virtual void qBC();
    virtual void qC0();
    virtual void qC4();
    virtual void qC8();
    virtual void qCC();
    virtual void qD0();
    virtual void qD4();
    virtual void qD8();
    virtual void qDC();
    virtual void qE0();
    virtual void qE4();
    virtual void qE8();
    virtual void qEC();
    virtual void qF0();
    virtual void qF4();
    virtual void qF8();
    virtual void qFC();
    virtual void q100();
    virtual void q104();
    virtual void q108();
    virtual void q10C();
    virtual void q110();
    virtual void q114();
    virtual void q118();
    virtual void q11C();
    virtual void q120();
    virtual void q124();
    virtual void q128();
    virtual void q12C();
    virtual void q130();
    virtual void q134();
    virtual void q138();
    virtual void q13C();
    virtual void q140();
    virtual void q144();
    virtual void q148();
    virtual void q14C();
    virtual void q150();
    virtual void q154();
    virtual void q158();
    virtual void q15C();
    virtual void q160();
    virtual void q164();
    virtual void q168();
    virtual void q16C();
    virtual void q170();
    virtual void q174();
    virtual void q178();
    virtual void q17C();
    virtual void q180();
    virtual void q184();
    virtual void q188();
    virtual void q18C();
    virtual void q190();
    virtual void vf194(u32 flag);    // index 99 -> vtable offset 0x194
};

} // namespace cf

// Event record passed as arg2 to ObjPc_EventDispatch_9A20 / CfObjectImplMove::dispatchStart:
// u16 event id at +0x0C, u16 gate at +0x2E, flag word at +0x30 (bit 1).
struct CfObjectImplPcEvt {
    u8 _pad00[0x0A];
    u8 field_0A;                     // 0x0A request mode (0 = gm effect, 1 =
                                     // slot 0x220, 2 = area manager)
    u8 _pad0B;
    u16 field_0C;
    u8 field_0E;                     // effect type (low 7 bits) + flag bit 7
    u8 _pad0F[0x20 - 0x0F];
    f32 field_20;                    // 0x20 float payload (word-copied by
                                     // the struct copy in ObjPc_ArtsCmdEventDispatch_9CEC)
    u8 _pad24[0x2E - 0x24];
    u16 field_2E;
    u32 field_30;

    // Inline accessor: retail compares run signed (cmpi) on the widened id.
    int id() const { return field_0C; }
};

// ---------------------------------------------------------------------------
// C-ABI imports (retail symbol names - keep linkage/signatures verbatim)
// ---------------------------------------------------------------------------
extern "C" {
void CharEffInit(void* a, void* b, void* c);
void attachOwner(void* self, void* owner);
// Enum-list helper family: single canonical extern "C" void* forms
// (CVision.hpp owner) so TUs including several of these headers see one
// declaration per retail name (MWCC 10197). Opaque pointers - ABI unchanged.

u8* __ct__cf_CPcEffect07(u8* obj, u8* actor);

void CfObjectMove_relaySubB0Slot58(void* sub, u32 a, u32 b);
// CfObjectMove_setAnimModeArgs is TU-local in CfObjectImplPc.cpp (same (void*,u32,u32,s32,u32)
// form as below): the shared CfObjectMove.hpp owner decl (u8*,int x4) is a
// distinct overload here (MWCC 10197), and only this TU uses it.

void dropPendingFx(int value);
// (func_800F3970: single shared import lives on CBattleManager.hpp.)
// startAnimSlot is TU-local in CfObjectImplPc.cpp (same 5-arg form as below):
// the shared CfObjectMove.hpp decl is a 4-arg overload (MWCC 10197).

void CtrlPc_DispatchPadAction(void* a, int b);
float calcBattleDamage(void* obj, void* target, void* source);

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
}
u32 CfRes_getHeapHandle();
void CCharVoiceMan_EnqueuePcStateVoice(void* obj);
void CCharVoiceMan_EnqueuePcActionVoice(void* obj);
void CCharVoiceMan_EnqueueGaugeResultVoice(void* a, void* b);
int isBattleEventKind1(int id);
int isBattleEventKind3(int val);

// C++-mangled imports (plain declarations let MWCC append the retail
// mangling from the parameter types).

namespace cf { class CfObjectPc; }
cf::CfObjectPc* getCfObjectPc(cf::CfObjectMove* objMove);  // getCfObjectPc__FPQ22cf12CfObjectMove
// (findObjectById__Fi is declared by kyoshin/cf/CfSoundMan.hpp)

// Handler-entry table copied to the stack by ObjPc_BattleEventCmdDispatch_75D4 (indexed by the
// battle id at +0x3F28) and the two typeinfo operands of its __dynamic_cast.

// String table (rodata) referenced by ObjPc_TickPlayer_A458 (substring at +0x3B).

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" void aiRingPrepend(void* blk, void* rec);
extern "C" int findObjB48ById(int id);
extern "C" void func_80084654__Q22cf13CfGameManagerFv(int flag);

namespace ml {
namespace math {
int mtRand(int n);                   // mtRand__Q22ml4mathFi
}
}

extern "C" void setChild34Sc_(void* obj, const void* src);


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

} // namespace cf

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


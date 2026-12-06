#pragma once
#include "kyoshin/code_8025FB10.hpp"

// TU-private imports for kyoshin/cf/chain/CChainActorList.cpp (moved out of the public
// CChainActorList.hpp, which keeps the classes).

#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/cf/chain/CChainEffect.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
u32 UIWin_GetInstance();
extern "C" void UIWin_Create6F8B0Win(int);
extern "C" int lbl_eu_80662A80;
extern "C" float lbl_eu_8050EDE0[4];
// Retail .sdata2 zero-float pair (this TU defines it); code reads element [0].
extern float lbl_eu_80668A80[2];

// Tuning-pool constants used by Chain_CheckChanceRoll plus its u16 id table.
// Retail object is 16 bytes (8 entries); the bound spells the retail size so
// MWCC emits exactly one 0x10 object into .rodata (see the tables at EOF).
extern unsigned short lbl_eu_8050EDD0[8];
int lookupWorkAtAddr(void* addr);
extern "C" int isBattleStatusActive(void*, int);
extern "C" void addTableValueWithClamp__Q22cf13CfGameManagerFv(int, int, int);
// CfGameManager pair-value query (retail Fv-form symbol; call sites pass
// two ids even though the suffix does not reflect them) and the tuning-value
// accessor (owner: code_8025FB10.cpp). Single winning decls: extern "C" s32
// form matches CfGameManagerUnityHelpers.hpp; int(void*,u32) form matches
// CChainTimer.hpp so both headers co-exist without rename guards.
namespace cf { class CChainBattleObj; }
extern "C" s32 getTableValueByPair__Q22cf13CfGameManagerFv(s32 firstId, s32 secondId);

extern "C" int GetZealResult(int);
extern "C" int getArtsSlotRC(const void* arts, short index, short subindex);
extern "C" void* getArtsParamRC2(const void* arts, int index, int subindex);
extern "C" void SysWinLog_QueueEvent(u32 self);
extern "C" u32 SysWinLog_BumpEventValue(u32 self, u32 arg);
// Chain-activation dice roll (defined in this TU). Retail callers emit a
// real bl to the unmangled label Chain_CheckChanceRoll (MWCC_CASES CBattleMan_OnActorsEmpty
// record), so it keeps C linkage here like the other imports above; the
// definition in the .cpp inherits it from this declaration.
extern "C" int Chain_CheckChanceRoll(cf::CChainChanceS* self,
                             cf::CChainBattleObj* objA,
                             cf::CChainBattleObj* objB);
extern "C" __declspec(noinline) void ScnLog_ClearStateWords(cf::CChainActorList* self);
extern "C" cf::CChainActor* SysWinLog_AllocFreeSlot(cf::CChainActorList* self);
void Chain_InsertOrdered(cf::CChainActorList* self, cf::CChainActor* actor);
extern "C" u32 getAnimModelId(void* battleObj);

// Tail view of the battle object (shared with CChain.cpp / CSuddenCommu):
// an embedded sub-object with a manual vtable sits at +0x3E9C, and +0x3F60
// holds a battle-object pointer queried by getAnimModelId. This TU now calls
// the same slots through cf::CChainBattleObj (CChainTimer.hpp) instead.
class CChainBattleObjTail {
public:
    u8 field_0[0x3E9C];  //0x0
    u32 field_0x3E9C;    //0x3E9C embedded sub-object (vtable at its +0)
    u8 field_0x3EA0[0x3F60 - 0x3EA0];
    u32 field_0x3F60;    //0x3F60
};

// (Former CChainSub4/CChainVoiceSub pad removed: slots are on the owning objects -
// +0x30 is cf::CChainSub4::f30(), +0x4C is cf::CChainVoiceSub::v17()
// in CChainTimer.hpp. Call sites in CChainActorList.cpp now use those.)


// _reslist_base<CChainActor*> base vtable (retail .data), restored into the
// mChainActorList member's vptr slot by its inlined base destructor.
extern u8 lbl_eu_8053832C[];


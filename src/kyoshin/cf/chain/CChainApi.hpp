#pragma once

#include <types.h>

// Forward declarations of the owning data views (full definitions stay in
// CChain.hpp / CChainActorListImports.hpp).
class CChainBattleObjTail;
namespace cf { class CChain; class CChainFlag; class CChainActor; class CChainBattleObj; }

// Canonical C++ declarations for the helpers owned by chain/CChain.cpp.
void CChain_ReloadVoiceDispatch(u8* a, CChainBattleObjTail* b, int c);
int CChain_QueryVoiceNode();
void CChain_AccumGaugeDelta(cf::CChain* self, cf::CChainFlag* flag, float value);
int CChain_TryActivateChain(cf::CChain* self, u32 param);
int CChain_CheckActivateReady(cf::CChain* self, u32 param);
int CChain_ProbeActorReady(cf::CChain* self, CChainBattleObjTail* target);
bool CChain_HasMemberEntry(cf::CChain* self, CChainBattleObjTail* target);

// Retail-unmangled (C linkage) chain entry points.
extern "C" bool CChain_isValidChain(u8* a1, u8* a2, int a3);
extern "C" void CChain_StartArtsCombo(cf::CChain* chain, cf::CChainBattleObj* target);

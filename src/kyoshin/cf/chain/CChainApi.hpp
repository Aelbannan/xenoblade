#pragma once

#include <types.h>

// Forward declarations of the owning data views (full definitions stay in
// CChain.hpp / CChainActorListImports.hpp).
class CChainBattleObjTail;
namespace cf { class CChain; class CChainFlag; class CChainActor; class CfObjectActor; }

// Canonical C++ declarations for the helpers owned by chain/CChain.cpp.
void CChain_ReloadVoiceDispatch(u8* a, CChainBattleObjTail* b, int c);
int CChain_QueryVoiceNode();
bool CChain_HasMemberEntry(cf::CChain* self, CChainBattleObjTail* target);

// Retail-unmangled (C linkage) chain entry points.
extern "C" bool CChain_isValidChain(u8* a1, u8* a2, int a3);

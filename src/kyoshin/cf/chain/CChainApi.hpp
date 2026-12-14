#pragma once

#include <types.h>

namespace cf { class CChain; class CChainFlag; class CChainActor; class CfObjectActor; }

// Canonical C++ declarations for the helpers owned by chain/CChain.cpp.
void CChain_ReloadVoiceDispatch(int mode, cf::CfObjectActor* speaker, cf::CfObjectActor* other);
int CChain_QueryVoiceNode();

// Retail-unmangled (C linkage) chain entry points.
extern "C" bool CChain_isValidChain(u8* a1, u8* a2, int a3);

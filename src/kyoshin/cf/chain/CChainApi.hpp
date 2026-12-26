#pragma once

#include <types.h>

namespace cf { class CChain; class CChainActor; class CfObjectActor; }

// Canonical C++ declarations for the helpers owned by chain/CChain.cpp.
void playChainVoice(int mode, cf::CfObjectActor* speaker, cf::CfObjectActor* other);
int isChainVoiceActive();


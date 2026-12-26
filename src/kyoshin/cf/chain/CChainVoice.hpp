#pragma once

namespace cf { class CfObjectActor; }

// The spoken lines of a chain attack.
int pickChainVoiceId(int mode, cf::CfObjectActor* from, cf::CfObjectActor* to);
void playChainVoice(int mode, cf::CfObjectActor* speaker, cf::CfObjectActor* other);
int isChainVoiceActive();
void updateChainVoice();
void resetChainVoice();
void discardChainVoice();

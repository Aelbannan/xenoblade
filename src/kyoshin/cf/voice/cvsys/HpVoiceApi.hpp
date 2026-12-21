#pragma once

#include <types.h>

namespace cf { class CfObjectActor; }

// Canonical C++ declarations for the helpers owned by CVS_THREAD_HP.cpp.
int HpVoice_InitPlayerVoice(cf::CfObjectActor* handle);
int HpVoice_InitVoiceId(cf::CfObjectActor* handle);
int HpVoice_MapSubState(cf::CfObjectActor* handle);
int HpVoice_CollectIdle(cf::CfObjectActor** out, int capacity, cf::CfObjectActor* exclude);
int HpVoice_CountActiveVoices(cf::CfObjectActor* exclude);
int HpVoice_CheckPair26(cf::CfObjectActor* a, cf::CfObjectActor* b);
int HpVoice_CheckPair13(cf::CfObjectActor* a, cf::CfObjectActor* b);
int HpVoice_CheckHpBase(cf::CfObjectActor* handle);
int HpVoice_CheckPairGate(cf::CfObjectActor* a, cf::CfObjectActor* b);
int HpVoice_CheckIdleGate(cf::CfObjectActor* handle);
int HpVoice_SeqBelow94();
cf::CfObjectActor* HpVoice_FindBySubState(int match);

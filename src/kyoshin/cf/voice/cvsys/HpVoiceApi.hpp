#pragma once

#include <types.h>

namespace cf { class CfObjectActor; class CVS_THREAD; }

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
cf::CfObjectActor* HpVoice_PickIdleVoice(cf::CfObjectActor* exclude);

// CVS_THREAD_BATTLE_MAIN.cpp
int BmVoice_FindPoolA(cf::CfObjectActor* owner);
int BmVoice_HasEntry(cf::CfObjectActor* owner);

// Voice triggers that play a cue directly; they always return null, so the
// callers' addVoiceThread gets nothing to queue.
cf::CVS_THREAD* TutorialList_PlayTutorialVoice(cf::CfObjectActor* actor);                  // CTutorialList.cpp
cf::CVS_THREAD* BattleGaugeTierVoiceGate(cf::CfObjectActor* actor, f32 cur, f32 prev);   // code_802B9064.cpp

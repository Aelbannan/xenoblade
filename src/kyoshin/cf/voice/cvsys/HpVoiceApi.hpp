#pragma once

#include <types.h>

namespace cf { class CfObjectActor; class CVS_THREAD; }

// CVS_THREAD_HP.cpp. Both play a line directly and always return null (see below).
cf::CVS_THREAD* HpVoice_InitPlayerVoice(cf::CfObjectActor* handle);
cf::CVS_THREAD* HpVoice_InitVoiceId(cf::CfObjectActor* handle);

// HpVoice.cpp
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

// BmVoiceTable.cpp
int BmVoice_FindPoolA(cf::CfObjectActor* owner);
int BmVoice_FindGated(cf::CfObjectActor* thread, cf::CfObjectActor* handle, int id);
int BmVoice_FindPoolB(cf::CfObjectActor* owner);
int BmVoice_FindEquip(cf::CfObjectActor* owner);
int BmVoice_FindRatio(cf::CfObjectActor* owner, int arg);
int BmVoice_FindPoolC(cf::CfObjectActor* owner);
int BmVoice_HasEntry(cf::CfObjectActor* owner);

// Voice triggers that play a cue directly; they always return null, so the
// callers' addVoiceThread gets nothing to queue.
cf::CVS_THREAD* TutorialList_PlayTutorialVoice(cf::CfObjectActor* actor);                  // CTutorialList.cpp
cf::CVS_THREAD* BattleGaugeTierVoiceGate(cf::CfObjectActor* actor, f32 cur, f32 prev);   // code_802B9064.cpp

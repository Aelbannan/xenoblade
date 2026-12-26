#pragma once

#include <types.h>

namespace cf { class CfObjectActor; class CVS_THREAD; }

// CVS_THREAD_HP.cpp. Both play a line directly and always return null (see below).
cf::CVS_THREAD* playPlayerHpVoice(cf::CfObjectActor* handle);
cf::CVS_THREAD* playHpVoice(cf::CfObjectActor* handle);

// HpVoice.cpp
int getVoiceMemberId(cf::CfObjectActor* handle);
bool isVoiceMemberId(int iter);
int collectLivingMembers(cf::CfObjectActor** out, int capacity, cf::CfObjectActor* exclude);
int countLivingMembers(cf::CfObjectActor* exclude);
bool isVoicePair26(cf::CfObjectActor* a, cf::CfObjectActor* b);
bool isVoicePair13(cf::CfObjectActor* a, cf::CfObjectActor* b);
int checkVoiceHpBase(cf::CfObjectActor* handle);
int checkVoicePairGate(cf::CfObjectActor* a, cf::CfObjectActor* b);
int checkVoiceIdleGate(cf::CfObjectActor* handle);
bool isScenarioBelow94();
cf::CfObjectActor* findLivingMember(int match);
cf::CfObjectActor* pickLivingMember(cf::CfObjectActor* exclude);

// BmVoiceTable.cpp
int findBattleVoiceA(cf::CfObjectActor* owner);
int findGatedBattleVoice(cf::CfObjectActor* thread, cf::CfObjectActor* handle, int id);
int findBattleVoiceB(cf::CfObjectActor* owner);
int findEquipBattleVoice(cf::CfObjectActor* owner);
int findRatioBattleVoice(cf::CfObjectActor* owner, int change);
int findBattleVoiceC(cf::CfObjectActor* owner);
bool hasBattleVoice(cf::CfObjectActor* owner);

// Voice triggers that play a cue directly; they always return null, so the
// callers' addVoiceThread gets nothing to queue.
cf::CVS_THREAD* playTutorialVoice(cf::CfObjectActor* actor);                  // CTutorialList.cpp
cf::CVS_THREAD* BattleGaugeTierVoiceGate(cf::CfObjectActor* actor, f32 cur, f32 prev);   // BattleGaugeTierVoiceGate.cpp

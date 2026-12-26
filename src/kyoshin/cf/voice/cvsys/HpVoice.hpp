#pragma once

#include <types.h>

namespace cf { class CfObjectActor; }

// Questions the voice threads ask about the party.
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

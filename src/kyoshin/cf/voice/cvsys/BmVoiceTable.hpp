#pragma once

#include <types.h>

namespace cf { class CfObjectActor; }

// Voice lines of battle_voice for the state an actor is in.
int findBattleVoiceA(cf::CfObjectActor* owner);
int findGatedBattleVoice(cf::CfObjectActor* thread, cf::CfObjectActor* handle, int id);
int findBattleVoiceB(cf::CfObjectActor* owner);
int findEquipBattleVoice(cf::CfObjectActor* owner);
int findRatioBattleVoice(cf::CfObjectActor* owner, int change);
int findBattleVoiceC(cf::CfObjectActor* owner);
bool hasBattleVoice(cf::CfObjectActor* owner);

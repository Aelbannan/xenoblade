#pragma once

#include <types.h>

namespace cf { class CfObjectActor; }

// The voice id of an enemy for an event, or -1. name-guess
int findEnemyBattleBeginVoice(cf::CfObjectActor* owner);
int findEnemyHitVoice(cf::CfObjectActor* owner, cf::CfObjectActor* attacker, int heavy);
int findEnemyDeathVoice(cf::CfObjectActor* owner);
int findEnemyArtsVoice(cf::CfObjectActor* owner);
int findEnemyHpVoice(cf::CfObjectActor* owner, int change);
int findEnemyVisionBreakVoice(cf::CfObjectActor* owner);
bool hasEnemyVoices(cf::CfObjectActor* owner);

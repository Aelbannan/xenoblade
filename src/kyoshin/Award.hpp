#pragma once

#include <types.h>

// Counts what the player does for the play awards (JNL_playaward), and earns them. name-guess: all names.
namespace cf { class CfObjectActor; class CActorParam; class CActorParamStatusTable; struct CActorMove; }

u32 addAwardProgress(u32 id, u32 amount);
void raiseAward(u32 id);

void awardBattleEnd();
void resetAwardState();
void awardBattleStart();
void awardHit(cf::CfObjectActor* attacker, s32 damage, cf::CActorMove* move);
void awardEnemyBeaten(cf::CfObjectActor* enemy, cf::CfObjectActor* attacker);
void noteEnemyDeadBefore(cf::CActorParam* enemy);
void countEnemyDeath(cf::CActorParam* enemy);
void countEnemyDeathByAddedDamage(cf::CActorParam* enemy);
void countEnemyFallDeath(cf::CfObjectActor* enemy);
void countArtsUse(cf::CfObjectActor* actor);
void countPartyDefeat();
void countMissedAttack(cf::CfObjectActor* attacker);
void countBigTensionChange(s32 levels);
void countRevival();
void countBattleStartAffinity();
void countSuddenCommu();

// AwardLevel.cpp
void countVisionChange(s32 change);
void awardLinkedSkillFromAll(cf::CActorParamStatusTable* table);
void awardFullSkillTrees();

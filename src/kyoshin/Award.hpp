#pragma once

#include <types.h>

// Counts what the player does for the play awards (JNL_playaward), and earns them. name-guess: all names.
namespace cf { class CfObjectActor; class CActorParam; class CActorParamSkillTable; struct CActorMove; }

// name-guess: the play awards, rows of JNL_playaward, by what the code asks for; a number at the end is how many or how
// much. With raiseAward and queueAward the first of a group holds the counter for all of it, countPlayAward counts for
// each. 0xAA to 0xAE are not in the code, a script may give them.
enum PlayAward {
    // damage of one hit
    AWARD_HIT_3000 = 0x1, AWARD_HIT_25000, AWARD_HIT_50000,
    // enemies beaten
    AWARD_BEATEN_50 = 0x4, AWARD_BEATEN_200, AWARD_BEATEN_1000, AWARD_BEATEN_5000,
    // named enemies beaten
    AWARD_NAMED_1 = 0x8, AWARD_NAMED_10, AWARD_NAMED_100,
    // attacks of the party that missed
    AWARD_MISSES_100 = 0xB,
    // a battle won in which the leader did nothing
    AWARD_LEADER_IDLE = 0xC,
    // enemies beaten of the families 1 and 2
    AWARD_FAMILY_1_2_30 = 0xD, AWARD_FAMILY_1_2_100, AWARD_FAMILY_1_2_250,
    // others that walk, and that fly
    AWARD_WALKERS_30 = 0x10, AWARD_WALKERS_100, AWARD_WALKERS_250, AWARD_FLIERS_30, AWARD_FLIERS_100,
    AWARD_FLIERS_250,
    // enemies beaten of the families 6, 7 and 9
    AWARD_FAMILY_6_30 = 0x16, AWARD_FAMILY_6_100, AWARD_FAMILY_7_30, AWARD_FAMILY_7_100, AWARD_FAMILY_9_30,
    AWARD_FAMILY_9_100,
    // others that swim
    AWARD_SWIMMERS_30 = 0x1C,
    // changed visions, by degree, and those of the highest degree
    AWARD_VISIONS_1 = 0x1D, AWARD_VISIONS_100, AWARD_VISIONS_1000, AWARD_BEST_VISIONS_1, AWARD_BEST_VISIONS_20,
    AWARD_BEST_VISIONS_50,
    // members helped up again
    AWARD_REVIVALS_10 = 0x23, AWARD_REVIVALS_100, AWARD_REVIVALS_500,
    // critical hits
    AWARD_CRITICALS_50 = 0x26, AWARD_CRITICALS_1500, AWARD_CRITICALS_5000,
    // prompts at the start of a battle hit in time
    AWARD_BATTLE_STARTS_1 = 0x29, AWARD_BATTLE_STARTS_100, AWARD_BATTLE_STARTS_1000,
    // changes of the tension by four levels and more
    AWARD_BIG_TENSION_1 = 0x2C, AWARD_BIG_TENSION_50, AWARD_BIG_TENSION_200,
    // chain attacks
    AWARD_CHAINS_1 = 0x2F, AWARD_CHAINS_50, AWARD_CHAINS_200, AWARD_CHAINS_1000,
    // damage of one chain, and its members
    AWARD_CHAIN_DAMAGE_3000 = 0x33, AWARD_CHAIN_DAMAGE_30000, AWARD_CHAIN_DAMAGE_100000, AWARD_CHAIN_LENGTH_4,
    AWARD_CHAIN_LENGTH_5,
    // strikes from behind at an enemy that did not fight yet, and a battle that began with one
    AWARD_FIRST_STRIKES_1 = 0x38, AWARD_FIRST_STRIKES_50, AWARD_BATTLE_BY_FIRST_STRIKE,
    // a battle won with less than 15% of the HP
    AWARD_NEARLY_DEAD = 0x3B,
    // defeats of the party
    AWARD_DEFEATS_1 = 0x3C,
    // arts used
    AWARD_ARTS_1000 = 0x3D, AWARD_ARTS_10000,
    // arts that the player used, 100 for each
    AWARD_ARTS_SHULK = 0x3F, AWARD_ARTS_REYN, AWARD_ARTS_FIORA, AWARD_ARTS_DUNBAN, AWARD_ARTS_SHARLA,
    AWARD_ARTS_RIKI, AWARD_ARTS_MELIA,
    // an art opened for the levels from 7 and from 10 on with a book
    AWARD_ART_UNLOCK_7 = 0x46, AWARD_ART_UNLOCK_10,
    // highest level of an art
    AWARD_ART_LEVEL_2 = 0x48, AWARD_ART_LEVEL_5, AWARD_ART_LEVEL_10,
    // arts of one character with level 10
    AWARD_ARTS_AT_10_5 = 0x4B, AWARD_ARTS_AT_10_10, AWARD_ARTS_AT_10_16,
    // a skill linked from each of the six others
    AWARD_LINKED_FROM_ALL = 0x4E,
    // skill trees learned in full: one, and three of a character
    AWARD_SKILL_TREE_1 = 0x4F, AWARD_SKILL_TREES_SHULK, AWARD_SKILL_TREES_REYN, AWARD_SKILL_TREES_FIORA,
    AWARD_SKILL_TREES_DUNBAN, AWARD_SKILL_TREES_SHARLA, AWARD_SKILL_TREES_RIKI, AWARD_SKILL_TREES_MELIA,
    // defeats of the party
    AWARD_DEFEATS_50 = 0x57,
    // all five trees of one character, and of everyone
    AWARD_SKILL_TREES_ALL = 0x58, AWARD_SKILL_TREES_EVERYONE,
    // prompts in the middle of a battle hit in time
    AWARD_SUDDEN_COMMUS_1 = 0x5A, AWARD_SUDDEN_COMMUS_300, AWARD_SUDDEN_COMMUS_2000,
    // the leader beat an enemy so many levels above him
    AWARD_ABOVE_LEVEL_5 = 0x5D, AWARD_ABOVE_LEVEL_10,
    // exact damage
    AWARD_HIT_666 = 0x5F, AWARD_HIT_777,
    // landmarks and locations found
    AWARD_PLACES_1 = 0x61, AWARD_PLACES_10, AWARD_PLACES_40, AWARD_PLACES_80, AWARD_PLACES_150,
    // locations alone
    AWARD_LOCATIONS_1 = 0x66, AWARD_LOCATIONS_6, AWARD_LOCATIONS_12,
    // jumps to a landmark
    AWARD_LANDMARK_JUMPS_1 = 0x69, AWARD_LANDMARK_JUMPS_50,
    // boxes opened of rank 2, and of rank 3
    AWARD_RANK_2_BOXES_10 = 0x6B, AWARD_RANK_2_BOXES_50, AWARD_RANK_3_BOXES_1, AWARD_RANK_3_BOXES_10,
    AWARD_RANK_3_BOXES_50,
    // crystals mined, good ones, and one of rank 5
    AWARD_MINED_1 = 0x70, AWARD_MINED_50, AWARD_MINED_500, AWARD_GOOD_MINED_1, AWARD_GOOD_MINED_7,
    AWARD_GOOD_MINED_77, AWARD_MINED_RANK_5,
    // a gem set, and eight at once
    AWARD_GEM_SET = 0x77, AWARD_GEMS_8,
    // making gems: turns, fevers, helps, a gauge filled again when it was full
    AWARD_GEM_TURNS_1 = 0x79, AWARD_GEM_TURNS_250, AWARD_GEM_TURNS_500, AWARD_GEM_FEVERS_1, AWARD_GEM_FEVERS_3,
    AWARD_GEM_HELPS_1, AWARD_GEM_HELPS_5, AWARD_GEM_GAUGE_FULL,
    // days on which the game was played (4:59 of its clock)
    AWARD_DAYS_366 = 0x81,
    // the leader killed by a fall, and a fall of 200 into water
    AWARD_FALL_DEATH = 0x82, AWARD_WATER_JUMP,
    // collepedia: an item, a page, 21 pages
    AWARD_COLLECT_ITEM = 0x84, AWARD_COLLECT_PAGE_1, AWARD_COLLECT_PAGES_21,
    // presents to Shulk (type 7), Reyn (item 0x75A), from Fiora to Shulk, to Dunban (0x775), to Sharla (type 2),
    // from Melia, from Riki (type 5), and of item 0x867
    AWARD_PRESENT_TO_SHULK = 0x87, AWARD_PRESENT_TO_REYN, AWARD_PRESENT_FIORA_SHULK, AWARD_PRESENT_TO_DUNBAN,
    AWARD_PRESENT_TO_SHARLA, AWARD_PRESENT_FROM_MELIA, AWARD_PRESENT_FROM_RIKI, AWARD_PRESENT_867,
    // talks with NPCs, and replies in talks of the party
    AWARD_TALKS_100 = 0x8F, AWARD_TALKS_1000, AWARD_REPLIES_1, AWARD_REPLIES_50, AWARD_REPLIES_300,
    // NPCs met, and everyone of a group (chkAwardFlags98 to 9D)
    AWARD_NPCS_1 = 0x94, AWARD_NPCS_10, AWARD_NPCS_50, AWARD_NPCS_120, AWARD_NPC_GROUP_1, AWARD_NPC_GROUP_2,
    AWARD_NPC_GROUP_3, AWARD_NPC_GROUP_4, AWARD_NPC_GROUP_5, AWARD_NPC_GROUP_6,
    // relations between NPCs: one with the value 5, and known ones
    AWARD_RELATION_5 = 0x9E, AWARD_RELATIONS_10, AWARD_RELATIONS_50, AWARD_RELATIONS_100, AWARD_RELATIONS_200,
    // affinity with a town: 4000 with each of the five, 8000 with one and with all
    AWARD_TOWN_1 = 0xA3, AWARD_TOWN_2, AWARD_TOWN_3, AWARD_TOWN_4, AWARD_TOWN_5, AWARD_TOWN_8000, AWARD_TOWNS_8000,
    // affinity of two party members, and of every pair
    AWARD_AFFINITY_1000 = 0xAF, AWARD_AFFINITY_3000, AWARD_AFFINITY_5000, AWARD_ALL_AFFINITY_2000,
    AWARD_ALL_AFFINITY_5000,
    // quests of the genre 0 or 3, and those of the list in CUICfManager::FlagEvent1
    AWARD_QUESTS_1 = 0xB4, AWARD_QUESTS_10, AWARD_QUESTS_100, AWARD_QUESTS_200, AWARD_QUESTS_300,
    AWARD_COUNTED_QUESTS,
    // boxes opened of rank 2 or 3
    AWARD_BOXES_1000 = 0xBA,
    // exchanges with NPCs, and those for the items 2030, 2101, 2031, 2103 and 2102
    AWARD_EXCHANGES_1 = 0xBB, AWARD_EXCHANGES_20, AWARD_EXCHANGES_100, AWARD_EXCHANGE_2030, AWARD_EXCHANGE_2101,
    AWARD_EXCHANGE_2031, AWARD_EXCHANGE_2103, AWARD_EXCHANGE_2102,
    // people and points of Colony 6. The last one also needs its five battle quests; its flags have the number 0
    AWARD_COL6_PEOPLE_50 = 0xC3, AWARD_COL6_PEOPLE_100, AWARD_COL6_PEOPLE_150, AWARD_COL6_POINTS_1,
    AWARD_COL6_POINTS_50, AWARD_COL6_POINTS_100
};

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
void awardLinkedSkillFromAll(cf::CActorParamSkillTable* table);
void awardFullSkillTrees();

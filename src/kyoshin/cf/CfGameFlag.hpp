#pragma once

#include <types.h>

// The game flags: numbered values kept in the save data. Scripts read and
// write them with getFlag and setFlag (plugin/pluginEve.cpp), bdat rows name them in
// their flag columns.

// First number of each group. A comment gives the size of the group where a bdat column,
// a script command or a loop shows it, and what the number within the group is.
enum GameFlag {
    FLAG_SCENARIO = 0x20,         // progress of the story (bdat scenario_s, scenario_e)
    FLAG_POPULAR = 0x21,          // 7, affinity with a town (popular_no, flg_famous)
    FLAG_PC_RELATE = 0x28,        // 22, affinity between two party members (JNL_PCrelatelist)
    FLAG_LAST_LANDMARK = 0x3F,    // name-guess: landmark to return to
    FLAG_AWARD_COUNT = 0x40,      // 200, progress of a play award
    FLAG_JOINED_CHARS = 0x108,    // one bit for each character
    FLAG_NAMED_COUNT = 0x10A,     // named enemies beaten before (script saveNamedCount)
    FLAG_QUEST = 0x220,           // 1000, state of a quest (quest_no)
    FLAG_RELATE = 0x608,          // 400, affinity between two people (relate_no, flg_relate)
    FLAG_SELECT = 0x798,          // 100, answers given (select_no)
    FLAG_COL6_POINTS = 0x7FC,     // Colony 6 (col6_h_no): development points
    FLAG_COL6_PEOPLE = 0x7FD,     // room for people
    FLAG_COL6_LEVEL = 0x7FE,      // 4, levels of the categories
    FLAG_COL6_TOTAL_LEVEL = 0x802, // level that every category has reached
    FLAG_COL6_BATTLE = 0x804,     // 5, battles: 0 not yet, 1 due, 2 won
    FLAG_NPC_MEET = 0xA20,        // 300, person met (npcmeet_no, rlt_meet)
    FLAG_NAMED = 0x1D44,          // named enemy beaten (NAMED_FLG)
    FLAG_LANDMARK = 0x20C8,       // 1000, landmark found (landmarklist)
    FLAG_KIZUNA_TALK_DONE = 0x24B0, // name-guess: heart-to-heart seen
    FLAG_COL6_K = 0x2578,         // 30, (col6_k_no)
    FLAG_QUEST_EVENT = 0x2596,    // vision of a quest seen (MMU_questeve)
    FLAG_MAP_EFFECT = 0x278A,     // effect on the map (flg_eff)
    FLAG_VAL_POP = 0x2B9C,        // row of FLD_valpoplist taken
    FLAG_GIMMICK = 0x2CC8,        // state of a gimmick
    FLAG_AWARD = 0x312C,          // 200, play award earned (JNL_playaward)
    FLAG_BUFF_HELP = 0x3214,      // help of a buff shown
    FLAG_TUTORIAL = 0x333F,       // 128, tutorial shown, see below
    FLAG_TUTORIAL_READ = 0x33BF,  // tutorial read in the list
    FLAG_KIZUNA_TALK = 0x3440,    // name-guess: set for the character of a heart-to-heart
    FLAG_GAME_CLEAR = 0x3508,     // times the game was finished
    FLAG_PASSIVE_SKILL = 0x3509,  // passive skill line opened ("flag")

    // Tutorials by their number: CHelpManager.cpp lists each with its flag. The
    // names are name-guesses from the feature that stays locked until it was shown.
    FLAG_TUTORIAL_GAME_START = FLAG_TUTORIAL + 0x01,
    FLAG_TUTORIAL_MENU = FLAG_TUTORIAL + 0x0C,
    FLAG_TUTORIAL_MAP = FLAG_TUTORIAL + 0x15,
    FLAG_TUTORIAL_ARTS_SET = FLAG_TUTORIAL + 0x16,
    FLAG_TUTORIAL_PASSIVE_SKILL = FLAG_TUTORIAL + 0x17,
    FLAG_TUTORIAL_CHAIN = FLAG_TUTORIAL + 0x18,
    FLAG_TUTORIAL_PARTY = FLAG_TUTORIAL + 0x19,
    FLAG_TUTORIAL_VISION = FLAG_TUTORIAL + 0x1F,
    FLAG_TUTORIAL_SUDDEN_COMMU = FLAG_TUTORIAL + 0x20,
    FLAG_TUTORIAL_KIZUNAGRAM = FLAG_TUTORIAL + 0x3B,
    FLAG_TUTORIAL_COLLEPEDIA = FLAG_TUTORIAL + 0x3D,
    FLAG_TUTORIAL_ITEM_VISION = FLAG_TUTORIAL + 0x3E,
    FLAG_TUTORIAL_QUEST_LOG = FLAG_TUTORIAL + 0x40,
    FLAG_TUTORIAL_KIZUNA_TALK = FLAG_TUTORIAL + 0x41,
    FLAG_TUTORIAL_ETHER_MAKE = FLAG_TUTORIAL + 0x47
};

// State of a quest, the value of its flag FLAG_QUEST. A quest has two routes, A and B, with up to four conditions each;
// the conditions that must be met in order count the state up. name-guess: the names follow CQuestData, which also
// looks for a quest with the state 2, but nothing sets that.
enum QuestState {
    QUEST_STATE_NONE = 0,
    QUEST_STATE_ACCEPTED = 1,
    QUEST_STATE_A1_DONE = 0x6F,
    QUEST_STATE_B1_DONE = 0x70,
    QUEST_STATE_A2_DONE = 0x79,
    QUEST_STATE_B2_DONE = 0x7A,
    QUEST_STATE_A3_DONE = 0x83,
    QUEST_STATE_B3_DONE = 0x84,
    QUEST_STATE_A4_DONE = 0x8D,
    QUEST_STATE_B4_DONE = 0x8E,
    QUEST_STATE_CLOSED = 0xC8, // is not offered any more, another quest was accepted
    QUEST_STATE_FULFILLED_A = 0xFC, // all conditions are met, the report is missing
    QUEST_STATE_FULFILLED_B = 0xFD,
    QUEST_STATE_FINISHED_A = 0xFE,
    QUEST_STATE_FINISHED_B = 0xFF
};

// name-guess: kinds of quests, the column "qst_genre" of the quest tables. There is also 3, with an icon of its own; for
// the notices and the awards it counts as a normal quest.
enum QuestGenre {
    QUEST_GENRE_NORMAL = 0,
    QUEST_GENRE_STORY = 1, // shown in red and before the others
    QUEST_GENRE_HIDDEN = 2 // no notice, and not in the quest log
};

// Groups for getFlagInRange (CQuestData.hpp): the first flag and how many there are.
enum GameFlagRange {
    FLAG_RANGE_SCENARIO = FLAG_SCENARIO << 16 | 1,
    FLAG_RANGE_POPULAR = FLAG_POPULAR << 16 | 7,
    FLAG_RANGE_PC_RELATE = FLAG_PC_RELATE << 16 | 22,
    FLAG_RANGE_QUEST = FLAG_QUEST << 16 | 1000,
    FLAG_RANGE_RELATE = FLAG_RELATE << 16 | 400,
    FLAG_RANGE_SELECT = FLAG_SELECT << 16 | 100,
    FLAG_RANGE_COL6 = FLAG_COL6_POINTS << 16 | 8,
    FLAG_RANGE_NPC_MEET = FLAG_NPC_MEET << 16 | 300,
    FLAG_RANGE_COL6_K = FLAG_COL6_K << 16 | 30
};

namespace cf {
class IFlagEvent;
}

u32 getGameFlag(int id);
void setGameFlag(u32 id, u32 value);

// name-guess: whether a flag is not zero.
inline bool isGameFlagSet(int id) { return getGameFlag(id) != 0; }

// Skill charts stay locked until their tutorial was shown.
inline bool isSkillLocked() { return !getGameFlag(FLAG_TUTORIAL_PASSIVE_SKILL); }

// Listeners that are told about every write.
void addFlagEvent(cf::IFlagEvent* event);
void removeFlagEvent(cf::IFlagEvent* event);

// The values as one block, for the save file.
u32* getGameFlagData();
int getGameFlagDataSize();
u32* fetchGameFlagData();
void clearGameFlagData();

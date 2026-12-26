#pragma once

#include <types.h>

class CFileHandle;
struct BdatHeader;

// State of the game and lookups. Names marked name-guess say what the callers use a value for; no text of the game
// confirms them. The callers keep a value in a variable of the same width.
void initMenuState();
// 1 from the start on, nothing in the game clears it. Every menu checks it. (name-guess)
bool isMenuEnabled();

// Script functions simpleEventStart and simpleEventEnd.
void startSimpleEvent();
void endSimpleEvent();
bool isSimpleEvent();
// Script functions kizunaTalkStart and kizunaTalkEnd. The start closes the open windows.
void startKizunaTalk();
void endKizunaTalk();
bool isKizunaTalk();
// Script functions setSETalkVoiceWait, clearSETalkVoiceWait and isSETalkVoiceWait, the last one
// also with the option of the same effect.
void setTalkVoiceWait();
void clearTalkVoiceWait();
bool isTalkVoiceWait();

// Affinity handed out by the text of a quest from its start tag on. If the player refuses the
// quest, the next negative amount takes back what was given. The gain is the part that fits
// under the maximum, the shown amount is the one of the text. (name-guess)
void startQuestAffinity();
void endQuestAffinity();
void refuseQuestAffinity();
bool isQuestAffinity();
bool isQuestAffinityRefused();
void setQuestAffinity(u32 gain, u32 shown);
int getQuestAffinityGain();
int getQuestAffinityShown();

// The award the player got last, where the award list opens.
u8 getLastPlayAward();
u8 setLastPlayAward(u8 award);
// Adds one to the counter of a play award and queues the award when it is reached.
void countPlayAward(u32 award);

// Number of open windows that hold the presentation flag. push and pop return the value before.
u8 getMenuDepth();
u8 pushMenuDepth();
u8 popMenuDepth();

// --- settings of the option menu (CGameOption) ---
bool isMiniMapShown();
bool isMiniMapRotating();
bool isKeyAssignShown();
bool isArtsHelpShown();
bool isBuffHelpOnce();
bool isEnemyIconShown();
bool isBattleTelopShown();
bool isSymbolMarkShown();
bool isTalkTextInstant();

// --- party list ---
// Collects the characters of the party, the fighting ones first, and the up to three guests. A
// non-zero skipFlagged leaves out characters whose byte at 0x176C is 1.
void updatePartyList(int skipFlagged);
u8 getPartyCount();
u8 getPartyPcId(u8 idx);
u8 getPartyNpcCount();
u8 getPartyNpcId(u32 idx); // row of the FLD_npclist

// Seconds between two auto attacks of a character, by which the item windows divide the average
// damage of a weapon. (name-guess)
f32 getAttackInterval(u32 pcId);
f32 calcDamageRate(u32 low, u32 high, u32 bonus, f32 interval);

// --- quests and map marks ---
// The quests are numbered through all maps, each map has a range of its own.
u16 getFirstQuestId(u32 mapId);
u32 getQuestMapId(u32 questId);
// Whether a quest is open to the player but not taken.
bool canTakeQuest(BdatHeader* bdat, u32 id);
// Checks the conditions of a row of a map's mark table (character, scenario, time, quest ...).
bool isMapMarkShown(BdatHeader* bdat, u32 id);
// Whether the mark of a gimmick (type 6) is done. (name-guess)
bool isGimmickMarkDone(u32 id);

// --- item / character BDAT lookups ---
char* MakeTplNameSysFile(u32 row);
char* MakeIconTplName(u32 row);
u16 BdatGetItemType(u16 row);
u16 BdatGetItemId(u16 row);
// BDAT file of the item's type table (0 when the item table is not loaded).
BdatHeader* LookupItemTypeTable(u32 row);
char* BuildItemNameStr(u32 row);
// `str` is a decimal row id; returns the name cell for a positive id,
// otherwise `str` itself.
const char* GetBdatNameByNumId(const char* str);
void ItemBlockSetDefaultFlags();

// Column "type" in the marker table of a map: what the number in "marker" stands for. name-guess
enum QuestMarkType {
    QUEST_MARK_NPC = 1,
    QUEST_MARK_POINT = 2,
    QUEST_MARK_ENEMY = 3, // a place where enemies appear
    QUEST_MARK_LANDMARK = 4,
    QUEST_MARK_VALUABLE = 5, // row of FLD_valpoplist
    QUEST_MARK_GIMMICK = 6
};

// The same column of "scmarkerlist", the marks of the story. name-guess
enum StoryMarkType {
    STORY_MARK_AREA = 1,
    STORY_MARK_ENEMY = 2,
    STORY_MARK_POINT = 3,
    STORY_MARK_NPC = 4,
    STORY_MARK_PC_NPC = 5 // a member of the party who stands there as npc
};

// --- people of FLD_npclist ---
u8 getNpcSex(u32 row);
u32 getNpcRace(u32 row); // group of the sex column: 1 to 5 (name-guess)
u32 getNpcTown(u32 row);
u8 getMapTown(int mapId); // whose affinity counts on a map: 1 to 5, 0 is nobody's

// --- affinity (relate) table ---
u16 LookupRelateValue(int a, int b);
void AdjustRelateValue(int a, int b, s8 delta);
void FetchRelatePair(u8* outA, u8* outB, int idx);

// Col6 (colony 6) LOD character tables (script createCol6Init).
void InitCol6LodTables();

// Reveals the whole map `v` (1 to 0x1D).
void SetMapAllBits(u32 v);
int GetMinimapCellFlag(u8 max, u8 count, u16 offset);
void RevealMinimapArea();
void TryRevealMapArea(u8 area);
void stopSoundSlots(s32 mode);

void playUISound(u32 id);
void closeFileHandle(CFileHandle** handle);

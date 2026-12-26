#pragma once

#include <types.h>
#include <revolution/gx/GXTypes.h>
#include <revolution/tpl/TPL.h>
#include "monolib/math/CVec3.hpp"

namespace nw4r {
namespace ut {
class Font;
}
namespace math {
struct VEC3;
}
namespace lyt {
class AnimResource;
class AnimTransform;
class AnimationLink;
class ArcResourceAccessor;
class DrawInfo;
class Layout;
class Pane;
} // namespace lyt
} // namespace nw4r

class CFileHandle;
struct BdatHeader;
struct CTagProcessorBase;

// What the windows and menus share: cells of the tables, texts, layouts, settings, party, quests and maps.
// name-guess: the file name.

// Readers for the cells of a table, and helpers for texts. `table` is the name of a table, `bdat` a loaded one, and
// rows count from 1. The callers keep a value in a variable of the same width.

// --- cells read through a table name ---
u8 BdatGetU8ByTableKey(const char* table, const char* column, u32 row);
u16 BdatGetU16ByTableKey(const char* table, const char* column, u32 row);
s8 BdatGetS8ByTableKey(const char* table, const char* column, u32 row);
s16 BdatGetS16ByTableKey(const char* table, const char* column, u32 row);
char* BdatGetStrByTableKey(const char* table, const char* column, int row);

// --- cells read through a loaded BDAT file ---
u8 BdatGetU8Direct(BdatHeader* bdat, const char* column, int row);
u16 BdatGetU16Direct(BdatHeader* bdat, const char* column, int row);
int BdatGetS8Direct(BdatHeader* bdat, const char* column, int row);
s16 BdatGetS16Direct(BdatHeader* bdat, const char* column, int row);
char* BdatGetStrDirect(BdatHeader* bdat, const char* column, int row);

// --- string helpers ---
u32 Utf8ToWcsCopyFix(const char* src, wchar_t* dst, u32 destLen);
void SjisDotToCommaEU(char* str);
int SplitStringTrim(char* src, char delim, char** outTokens);
int SplitWStringTrim(wchar_t* src, wchar_t delim, wchar_t** outTokens);
void WcsToUpperInPlace(wchar_t* str);

// Helpers for layouts, panes and vectors. `name` is a pane of the layout, `color` a packed RGBA value, and
// `tagProc`, if given, processes the text first.

// --- text boxes ---
void ApplyFontToTxtPanes(nw4r::lyt::Pane* pane, const nw4r::ut::Font* font);
void LayoutSetTextBoxText(nw4r::lyt::Layout* layout, const char* name, const char* text,
                          CTagProcessorBase* tagProc);
// The text is printed through "%s", so percent signs in it are safe.
void LayoutSetTextBoxFmtValue(nw4r::lyt::Layout* layout, const char* name, const char* text,
                              CTagProcessorBase* tagProc);
void LayoutSetTextBoxInt(nw4r::lyt::Pane* textBox, u32 value);
void SetLayoutSelfText(nw4r::lyt::Pane* textBox, const char* text, CTagProcessorBase* tagProc);

// --- animation ---
u32 AnimRewindFrame(nw4r::lyt::AnimTransform* anim, f32 delta);
// The links of an animation to a pane, its materials and its children.
nw4r::lyt::AnimationLink* FindAnimLink(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res);
void SetAnimLinkFrame(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res, f32 frame);
// Advances the frame by one; returns 1 at the last frame, also when there is no link.
int StepAnimLinkFrame(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res);
void AnimResetToFirst(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res);
void AnimJumpToLast(nw4r::lyt::Pane* pane, const nw4r::lyt::AnimResource* res);

// --- pane world positions / vectors ---
nw4r::math::VEC3 AccumPaneWorldPos(nw4r::lyt::Pane* pane);
nw4r::math::VEC3 AccumPaneWorldPosB(nw4r::lyt::Pane* pane);
nw4r::math::VEC3 ScalePaneWorldPos(nw4r::lyt::Pane* pane, nw4r::lyt::Pane* scale,
                                   nw4r::lyt::Pane* offset);
bool CheckViewAngle60(const ml::CVec3& eye, const ml::CVec3& target, const ml::CVec3& pos);

// --- pane vertex colours / textures ---
void PaneSetVtxColorByName(nw4r::lyt::Layout* layout, const char* name, u32 color);
void PaneSetVtxColorAll(nw4r::lyt::Pane* pane, u32 color);
void PaneSetVtxColorPairsByName(nw4r::lyt::Layout* layout, const char* name, u32 top,
                               u32 bottom);
void PaneSetVtxColorPairs(nw4r::lyt::Pane* pane, u32 top, u32 bottom);
void PaneSetTexPaletteByName(nw4r::lyt::Layout* layout, const char* name, TPLPalette* palette);
void PaneSetTexPalette(nw4r::lyt::Pane* pane, TPLPalette* palette);

// --- TEV colours of the material (idx 0 to 2). An absent pane or material gives {0, 0, 0, 0}. ---
GXColorS10 PaneGetTevColorByName(nw4r::lyt::Layout* layout, const char* name, u8 idx);
GXColorS10 PaneGetTevColor(nw4r::lyt::Pane* pane, u8 idx);
void PaneSetTevColorByName(nw4r::lyt::Layout* layout, const char* name, const GXColorS10* color,
                             u8 idx);
void PaneSetTevColor(nw4r::lyt::Pane* pane, const GXColorS10* color, u8 idx);
// Sets TEV colours 0 and 1 (the black/white interpolation pair).
void PaneSetTevColorsByName(nw4r::lyt::Layout* layout, const char* name, const GXColorS10* black,
                               const GXColorS10* white);
void PaneSetTevColors(nw4r::lyt::Pane* pane, const GXColorS10* black, const GXColorS10* white);

// --- text box colours ---
void TextBoxSetColorByName(nw4r::lyt::Layout* layout, const char* name, u32 color);
void TextBoxSetColorsByName(nw4r::lyt::Layout* layout, const char* name, u32 top, u32 bottom);

// --- layouts ---
void buildLayout(nw4r::lyt::Layout** ppLayout, nw4r::lyt::ArcResourceAccessor* accessor,
                 const char* name);
void bindLayoutAnimTransform(nw4r::lyt::Layout* layout, nw4r::lyt::AnimTransform** ppAnim,
                             nw4r::lyt::ArcResourceAccessor* accessor, const char* name);
void drawLayout(nw4r::lyt::Layout* layout, nw4r::lyt::DrawInfo* drawInfo, int useProjection,
                int calcMtx);
void SetWideLocAdjust(nw4r::lyt::DrawInfo* drawInfo);
// name-guess: turns a place in screen pixels into one of a layout, whose origin is the middle, with y upwards.
inline void screenToLayoutPos(ml::CVec3& pos) {
    pos.x -= 320.0f;
    pos.y -= 224.0f;
    pos.y *= -1.0f;
    pos.z = 0.0f;
}
// Advances the frame by `delta`; returns 1 once the last frame is reached.
u32 advanceAnimTransform(nw4r::lyt::AnimTransform* anim, f32 delta);
void releaseArcResourceAccessor(nw4r::lyt::ArcResourceAccessor* accessor);
void setLayoutTextBoxFont(nw4r::lyt::Layout* layout, const char* name, const nw4r::ut::Font* font);
void setLayoutTextBoxNumber(nw4r::lyt::Layout* layout, const char* name, int value);
void LayoutBindAnimResource(nw4r::lyt::Layout* layout, nw4r::lyt::AnimResource** ppAnimRes,
                            nw4r::lyt::ArcResourceAccessor* accessor, const char* name);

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
// non-zero skipFlagged leaves out characters whose CActorParam::mNamed is 1.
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
void SetDefaultItemSort();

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

// --- affinity between the characters ---
// Affinity of two characters, 0 to 5000.
u16 LookupRelateValue(int pcId1, int pcId2);
void AdjustRelateValue(int pcId1, int pcId2, s8 delta);
// The two characters of the affinity flag `flag` (FLAG_PC_RELATE + row).
void FetchRelatePair(u8* out1, u8* out2, int flag);

// Shows the parts of Colony 6 that are built (script createCol6Init).
void ShowCol6Parts();

// --- minimap: which cells the player has seen ---
// Reveals a whole map, 1 to 29.
void RevealMap(u32 map);
int GetMinimapCellFlag(u8 map, u8 floor, u16 cell);
// Reveals the cells around the leader.
void RevealMinimapArea();
// Reveals the whole map once all of its landmarks are found.
void RevealMapIfComplete(u8 map);

// --- sounds and files ---
void playUISound(u32 id);
void stopSoundSlots(s32 sound);
void closeFileHandle(CFileHandle** handle);

// Round to the nearest integer, ties away from zero.
inline s32 RoundHalfAway0(float f) {
    return f + (f > 0.0f ? 0.5 : -0.5);
}

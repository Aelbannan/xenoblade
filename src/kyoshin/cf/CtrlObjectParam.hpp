#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include <types.h>
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CEventDataTable.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"

struct CItemData;


namespace cf { struct CtrlObjectParamWork; }
extern cf::CtrlObjectParamWork* spCtrlObjectParamWork;    // the save data being played


extern f32 sCurEneDispR;
extern const char* sCtrlObjParamStatNames[4];  // stat column names (growStatsTo)

u16 getItemNameIdFromFamily(u16 value);                                        // CItem.cpp (arts level lookup)

#include "kyoshin/cf/CtrlRemoteApi.hpp"                                // CfGameManager.cpp (resource lookup)

namespace cf {

    // Type of the work buffer in the global destructor's delete.
    // The empty inline dtor is elided by MWCC, but `delete` still emits its
    // null-guard, which merges with the outer if into the retail double-beq
    // (same shape as CfObjectSelectorObj::destroy).
    struct CtrlObjectParamWorkBuffer {
        u8 data[0x10];
        ~CtrlObjectParamWorkBuffer() {}
    };

    // -- arts column-name buffer (two prefix words); the third byte of the first
    //    word is overwritten with the digit char. Kept byte-exact: a real char[8]
    //    changes both unmatched callers' instruction selection and size.
    union CtrlObjectParamColName {
        u32 words[2];
        u8  bytes[8];
    };

    // The map the player is on (CtrlObjectParamWork::setMap). The ids are a struct of their own:
    // retail copies them as one word.
    struct CtrlObjectParamMapId {
        u16  mAreaId;
        u16  mMapId;
    };
    struct CtrlObjectParamMap {
        CtrlObjectParamMapId mId;  // 0x00
        char mScriptName[0x20];    // 0x04
    };

    // The party.
    // Character row ids, in three groups that retail also walks as one run of twelve
    // (validate, CfNandSaveImage::build). The groups are arrays of their own: retail tests
    // `i < 3` before loading the same address from either one (updatePartyList),
    // which a single array would fold. Menus copy the whole 0x30 block by value.
    union CtrlObjectParamPartyIds {
        // Row id `index`, counted through the groups. The index is unsigned: retail loops
        // add a separate byte offset to the base instead of walking a pointer.
        int getId(u32 index) const { return all[index]; } // name-guess

        struct {
            int arr1[3];  // +0x00..0x0B: the battle members (slot type 1)
            int arr2[6];  // +0x0C..0x23: the reserve members (slot type 2)
            int arr3[3];  // +0x24..0x2F: trailing ids (updatePartyList listC)
        };
        int all[12];
    };  // 0x30

    struct CtrlObjectParamSlots {
        CtrlObjectParamSlots() {
            field_00 = 0;
            clear();
        }
        int clear();
        int hasValue(int value);
        bool findTypeIndex(int value, int* type, int* index);
        int validate();
        int swapValues(u8 a, u8 b);
        int swapEntries(int firstType, int firstIndex, int secondType, int secondIndex);
        int moveToHead(unsigned int value);
        int insertEntry(int value, int type, int index);
        int insertValue(int value, int type);
        int clearValue(int value);
        void compact();
        // The party row ids; callers walk them as one array. name-guess
        int* getIds() { return ids.all; }

        u8  field_00;                // +0x00 (cleared by CtrlObjectParam_Init)
        CtrlObjectParamPartyIds ids; // +0x04..0x33
        u32 field_34[12];            // +0x34..0x63 (zeroed by clear)
    };  // 0x64

    // Stats of an equipped item, read from the bdat columns named behind them.
    struct CtrlObjectParamArtsBlock {
        f32  hitRangeNear;    // 0x00 hit_range_near
        f32  hitRangeFar;     // 0x04 hit_range_far
        f32  speed;           // 0x08 speed
        s16  dmgLow;          // 0x0C dmg_low
        s16  dmgHi;           // 0x0E dmg_hi
        u16  attLev;          // 0x10 att_lev
        s16  evaRate;         // 0x12 eva_rate
        u16  grdRate;         // 0x14 grd_rate
        s16  armPhy;          // 0x16 arm_phy
        s16  armEth;          // 0x18 arm_eth
        u16  armType;         // 0x1A arm_type
        u8   wpnType;         // 0x1C wpn_type: row of the arts table
        u8   elem;            // 0x1D elem
        u16  flag;            // 0x1E flag
    };  // 0x20

    // Equipped items (index in the item box, -1 = none) and their stats: five armour slots, then
    // the weapon.
    struct CtrlObjectParamEquipStats {
        // Is an item equipped in slot `idx`?
        bool hasItem(int idx) const { return items[idx] > -1; } // name-guess
        // Item instance of slot `idx` (category idx+4, or 2 for the weapon slot 5);
        // NULL when the slot is empty.
        CItemData* getItem(int idx);
        // Stats block of slot `index`.
        CtrlObjectParamArtsBlock* getStats(u32 index);
        // Re-derive stats[index] from the slot's item (or the entry's row ids).
        void refresh(int index, CtrlObjectParamEntry* entry);
        // Empty every slot (items -1) and zero the stats blocks.
        void init();

        s16 items[6];                        // +0x00 (entry +0x1C)
        CtrlObjectParamArtsBlock stats[6];   // +0x0C (entry +0x28)
    };

    // Packed: the row's stride is odd (0x49), yet retail copies a state pair
    // as one halfword (writeEquipSlot).
#pragma pack(push, 1)
    // Learn state of one art: level byte (non-zero once learned) and a flag
    // byte whose top bits gate the arts-book sources.
    struct CtrlObjectParamArtsState {
        union {
            struct {
                u8 mLevel;  // +0x00 // name-guess
                u8 mFlags;  // +0x01 // name-guess
            };
            u16 mPair;      // +0x00: both bytes, the unit of a state copy // name-guess
        };
    };

    // One 0x49-byte arts row: per-art learn state indexed by pc_arts idx, a
    // dirty byte, and the art palette slots CtrlObjectParam_ClaimArtsSlotRow
    // stamps (eight per palette; type 1 uses the second palette for cols > 7).
    struct CtrlObjectParamArtsRow {
        // name-guess. Retail numbers it like a call result (learnArtsSlots).
        CtrlObjectParamArtsState* getArts(u32 index) { return &arts[index]; }

        CtrlObjectParamArtsState arts[24];  // +0x00 // name-guess
        u8 dirty;                           // +0x30 // name-guess
        u8 palette[3][8];                   // +0x31 // name-guess
    };

    // The two arts rows of a character, picked by the weapon type's row key
    // (CtrlObjectParamEntry::getCurrentRowKey). One struct: the save code copies
    // both rows at once, and the functions below take it as their object.
    // name-guess (class and members)
    struct CtrlObjectParamArtsTable {
        bool isLearned(int row, int art);
        // Mark an art of a page of eight (flag 0x80, 0x40).
        void setFlag80(int row, int page, int art);
        void setFlag40(int row, int page, int art);
        // name-guess. Retail numbers it like a call result (rebuildArtsSet).
        u8 getPaletteArt(int row, int palette, int slot) { return rows[row].palette[palette][slot]; }
        // Puts an art into a palette slot and marks the row dirty.
        void setPaletteArt(s32 art, u32 row, u32 palette, u32 slot);
        // Raises the award events for the arts levels.
        void checkLevelAwards();

        CtrlObjectParamArtsRow rows[2];
    };
#pragma pack(pop)

    // Head of an entry: character, equipped items and learned arts. Its
    // constructor empties the equip slots and zeroes the stats and arts rows
    // ahead of the entry's object members.
    struct CtrlObjectParamEntryHead {
        CtrlObjectParamEntryHead() {
            equip.items[0] = -1;
            equip.items[1] = -1;
            equip.items[2] = -1;
            equip.items[3] = -1;
            equip.items[4] = -1;
            equip.items[5] = -1;
            memset(equip.stats, 0, sizeof(equip.stats));
            memset(&artsTable, 0, sizeof(artsTable));
        }

        u16  mCharaId;           // 0x00
        u16  mItemIds[6];        // 0x02 bdat row of the item in each slot (0xFFFF = none)
        u16  mItemRows[6];       // 0x0E bdat row of the character's own part of each slot
        u8   unk_1A[2];          // 0x1A
        CtrlObjectParamEquipStats equip;     // 0x1C
        CtrlObjectParamArtsTable artsTable;  // 0xE8
        u8   unk_17A[2];         // 0x17A
    };

    struct CtrlObjectParamEntry : CtrlObjectParamEntryHead {
        CtrlObjectParamEntry() : mParam(&mObjParam, &mStatusTable) {}

        CActorParam mParam;      // 0x17C
        CObjectParam mObjParam;  // 0x34FC
        // Skill trees and links.
        CActorParamStatusTable mStatusTable;  // 0x3534

        // name-guess: item instance of an equip slot. Retail numbers the result like that of a call inside an
        // inlined function (CItemBlock::rebuildTables, equipItem).
        CItemData* getEquipItem(int slot) { return equip.getItem(slot); }
        // name-guess. Retail numbers it like a call result (CArtsSlots::getSelectedLevel).
        CtrlObjectParamArtsTable* getArtsTable() { return &artsTable; }
        // name-guess (as in CActorParam). Retail numbers it like a call result (CPassiveSkillLine::updateSkillTabs).
        CActorParamStatusTable* getStatusTable() { return &mStatusTable; }

        // Resolved bdat resource for an equip slot (equipped row, else the
        // base part row; 0xFFFF = empty).
        u32 getSlotRes(u16 slot);
        // Bdat row id of an equip slot.
        u32 getSlotRowId(u16 slot) const { return mItemIds[slot]; }
        // Per-slot forms. Retail's copies stand in the CfGameManager TU, in the order in which
        // fillPcSpawnRecord uses them (getBaseRow5: after loadCharResources).
        u32 getSlotRes0() { return getSlotRes(0); }
        u32 getSlotRes1() { return getSlotRes(1); }
        u32 getSlotRes2() { return getSlotRes(2); }
        u32 getSlotRes3() { return getSlotRes(3); }
        u32 getSlotRes4() { return getSlotRes(4); }
        u16 getBaseRow0() { return mItemRows[0]; }
        u16 getBaseRow1() { return mItemRows[1]; }
        u16 getBaseRow2() { return mItemRows[2]; }
        u16 getBaseRow3() { return mItemRows[3]; }
        u16 getBaseRow4() { return mItemRows[4]; }
        u32 getSlotRes5() { return getSlotRes(5); }
        u32 getBaseRow5() { return mItemRows[5]; }
        u16 getSlotRow5() { return mItemIds[5]; }
        void scaleRewards(int* exp, int* ap, int* sp, int enemyLevel, int bonus, int noSp);
        // Character row refresh from the pc bdat (level, gauges, arts block).
        void refreshCharEntry(u32 arg2);
        // Arts slot set from the character's pc bdat columns.
        void initArtsSlotSet();
        // Rebuild the arts set from the weapon type's arts row and pc_arts.
        void rebuildArtsSet(); // name-guess
        void raiseLevelBy(int amount);
        // Copy the live actor's param back into mParam (arg2: reset arts status).
        void syncParamFromActorEx(u32 arg2);
        // Learn every arts slot whose level requirement is met; non-zero when any was learned.
        int learnArtsSlots();
        // Claim one arts slot row (pc_arts id `arg2`).
        void claimArtsSlotRow(int arg2);
        // Adds to the points for skill links (0 to 999).
        void addLinkPoints(int points);
        // Re-apply the arts set after learning; non-zero when anything changed.
        int reapplyArtsSet();
        // Copy the skill chart into character `type`'s entry.
        void mirrorChart(int type); // name-guess
        // Run the actor/param init chain for the character row.
        void activateCharRow();
        u32 getTableLevel();
        // Stats of level `val`, from the bdat columns.
        void setTableLevel(u16 val);
        void growStatsTo(u16 value);
        // Copy the live actor's param back into mParam.
        void syncParamFromActor();
        void gainExpApSp(u32 exp, u32 ap, u32 sp);
        void setLinkPoints(u32 arg2);
        // Row of artsTable for the current weapon.
        u32 getCurrentRowKey();
        // Equip-slot writes: item index `value` into slot `index` (-1 clears
        // it), with the arts-row and stats refresh; setEquipSlotN forward a
        // fixed slot (setEquipSlot4 also learns arts for character 8).
        void removeEquipSlot(int index);
        void writeEquipSlot(int index, int value);
        // Copy the common arts to the row of another weapon type.
        void carryArtsOver(int newType, int oldType); // name-guess
        void setEquipSlot0(s32 item);
        void setEquipSlot1(s32 item);
        void setEquipSlot4(s32 item);
        void setEquipSlot5(s32 item);
        // Equip-slot bdat row id write (mItemIds[index]).
        void setSlotRowId(u16 index, u16 value);
        // Rebuild the arts rows from the equipped items (recollectArtsRows)
        // and reset/commit the param's arts status.
        void refreshArtsStatus();
        void recollectArtsRows();
        // Rewards for a defeated enemy (exp, AP and the SP they bring).
        void giveRewards(int exp, int ap, int enemyLevel, int bonus, int noSp, int expOnly);
        // Arts row selector of the arts item (wpn_list column, byte).
        int getRowColumnByte();
        // Equip-slot setters for slots 2/3 and the equip-id getter.
        void setEquipSlot2(s32 arg);
        void setEquipSlot3(s32 arg);
        s16 getShortAt1C(unsigned long index);
    };  // total 0x3DD4

    // Which map cells the routes of a quest pass.
    struct CtrlObjectParamQuestRoutes {
        CtrlObjectParamQuestRoutes() { memset(mBytes, 0, sizeof(mBytes)); }
        QuestRouteCells mBytes[2]; // the quest's routes A and B
    };

    // The save data being played.
    struct CtrlObjectParamWork {
        CtrlObjectParamWork() { resetWorkBuffer(); }
        // name-guess. Retail numbers it like a call result (FindCharByItemInst).
        CtrlObjectParamPartyIds* getPartyIds() { return &party.ids; }
        void resetWorkBuffer();

        // File-event id block (spCtrlObjectParamWork).
        static CtrlObjectParamWork* getInstance();
        static void create();
        static void destroy();
        static void clearItemBits();
        static char* setMap(u16 arg1, u16 arg2, const char* srcStr);
        static void setMapCellFlag(unsigned int idx, int flag);
        static int getMapCellFlag(unsigned int idx);
        static void setCollepediaFlag(unsigned int idx, int flag);
        static int getCollepediaFlag(unsigned int idx);
        static CtrlObjectParamEntry* getCharEntry(u16 idx);
        static CtrlObjectParamSlots* getSlots();
        static QuestRouteCells* getQuestRoutes(int idx);
        static void setLastTalkNpc(unsigned long val);
        // current kizuna id
        static u32 getLastTalkNpc();
        static unsigned long getActiveQuest();
        static void setActiveQuest(unsigned short value);
        static void copyCharRow(u32 rowA, u32 rowB);
        // CtrlObjectParam_GetExpApRates (level/rank accumulator) -- defined later in this TU, called
        // by CtrlObjectParam_AdjustPartyArtsLevel below.
        static void getExpApRates(u32 rowIndex, int* outA, int* outB, int unkArg4, int unkArg5, int flag);
        // CtrlObjectParam_GetSpRates (party-average level/rank) -- defined later in this TU, called
        // by CtrlObjectParam_AdjustPartyArtsLevel below.
        static void getSpRates(int charId, int* outShare, int* outSp, int targetLevel, int flag);
        static void refreshAllEquipImpls();
        static u32 findCharByItem(CItemData* arg);
        CtrlObjectParamMap mMap;         // 0x0000 current map
        CtrlObjectParamMap mPrevMap;     // 0x0024 the one before
        u32  field_48;                   // 0x0048
        u8   pad_4C[4];                  // 0x004C
        u16  mActiveQuest;               // 0x0050
        s16  field_52;                   // 0x0052
        s16  field_54;                   // 0x0054
        s16  field_56;                   // 0x0056
        CtrlObjectParamQuestRoutes mQuestRoutes[0x3E8];  // 0x0058 by quest
        CtrlObjectParamSlots party;      // 0x1F98
        u8   mMapCellBits[0x186A];       // 0x1FFC minimap cells uncovered (50000 bits)
        u8   mCollepediaBits[0x28];      // 0x3866 items registered in the collepedia (320 bits)
        u8   pad_388E[2];                // 0x388E
        CEventDataTable eventTable;      // 0x3890
        CtrlObjectParamEntry entries[14];  // 0x41F0 one per character
        u32  mLastTalkNpc;               // 0x3A388 set by the scripts
    };  // total 0x3A38C
} // namespace cf


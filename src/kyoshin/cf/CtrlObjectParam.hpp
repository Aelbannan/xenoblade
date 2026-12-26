#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"

#include <types.h>
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CEventDataTable.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CItem.hpp"

struct CItemData;


namespace cf { struct CtrlObjectParamWork; }
extern cf::CtrlObjectParamWork* spCtrlObjectParamWork;    // the save data being played


extern const char* sCtrlObjParamStatNames[4];  // stat column names (growStatsTo)


namespace cf {

    // Type of the work buffer that the destructor of the global deletes. Its destructor is empty, but the null test of
    // `delete` stays, next to that of the caller (as in CfObjectSelectorObj::destroy).
    struct CtrlObjectParamWorkBuffer {
        u8 data[0x10];
        ~CtrlObjectParamWorkBuffer() {}
    };

    // Column name of an art. The third character is overwritten with the digit.
    union CtrlObjectParamColName {
        u32 words[2];
        u8  bytes[8];
    };

    // The map the player is on (CtrlObjectParamWork::setMap). A struct, as the two ids are copied as one word.
    struct CtrlObjectParamMapId {
        u16  mAreaId;
        u16  mMapId;
    };
    struct CtrlObjectParamMap {
        CtrlObjectParamMapId mId;  // 0x00
        char mScriptName[0x20];    // 0x04
    };

    // The party. Character row ids, in three groups that some functions walk as one run (validate,
    // CfNandSaveImage::build). The groups are arrays of their own: updatePartyList tests `i < 3` in front of the same address,
    // which one array would drop. Menus copy the whole block of 0x30 bytes by value.
    union CtrlObjectParamPartyIds {
        // name-guess: the groups a character can be in, as findGroupIndex gives them; 0 = none.
        enum Group {
            PARTY_BATTLE = 1,
            PARTY_RESERVE = 2
        };

        // Row id `index`, counted through the groups. The index is unsigned, an int changes the loops.
        int getId(u32 index) const { return all[index]; } // name-guess

        struct {
            int battle[3];  // +0x00..0x0B: the battle members (PARTY_BATTLE)
            int reserve[6]; // +0x0C..0x23: the reserve members (PARTY_RESERVE)
            int guests[3];  // +0x24..0x2F: the guests (script command makeGuestParty)
        };
        int all[12];
    };  // 0x30

    struct CtrlObjectParamSlots {
        CtrlObjectParamSlots() {
            field_00 = 0;
            clear();
        }
        int clear();
        bool hasMember(int charaId);
        bool findGroupIndex(int charaId, int* group, int* index);
        int validate();
        int swapMembers(u8 a, u8 b);
        int swapEntries(int firstGroup, int firstIndex, int secondGroup, int secondIndex);
        int moveToHead(unsigned int charaId);
        int insertMember(int charaId, int group, int index);
        int addMember(int charaId, int group);
        int removeMember(int charaId);
        void compact();
        // The party row ids; callers walk them as one array. name-guess
        int* getIds() { return ids.all; }

        u8  field_00;                // +0x00 (cleared by clear)
        CtrlObjectParamPartyIds ids; // +0x04..0x33
        u32 field_34[12];            // +0x34..0x63 (zeroed by clear)
    };  // 0x64

    // Stats of an equipped item, read from the bdat columns named behind them.
    struct CtrlObjectParamItemStats {
        // name-guess: bits of flag, for weapons.
        enum Flag {
            WEAPON_PIERCES_ARMOUR = 0x1, // ACTOR_FLAG_PIERCE_ARMOUR
            WEAPON_PIERCES_ALL_ARMOUR = 0x2,
            WEAPON_GROWS = 0x4 // its damage goes by the level of the character
        };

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
        enum {
            SLOT_HEAD = 0,
            SLOT_BODY = 1,
            SLOT_ARM = 2,
            SLOT_WAIST = 3,
            SLOT_LEGG = 4,
            SLOT_WEAPON = 5
        };

        // Is an item equipped in slot `idx`?
        bool hasItem(int idx) const { return items[idx] > -1; } // name-guess
        // Item of slot `idx`, nullptr when the slot is empty.
        CItemData* getItem(int idx);
        // Stats block of slot `index`.
        CtrlObjectParamItemStats* getStats(u32 index);
        // Reads the stats of the slot again from its item.
        void refresh(int index, CtrlObjectParamEntry* entry);
        // Empty every slot (items -1) and zero the stats blocks.
        void init();

        s16 items[6];                        // +0x00 (entry +0x1C)
        CtrlObjectParamItemStats stats[6];   // +0x0C (entry +0x28)
    };

    // Packed: the size of a row is odd (0x49), and writeEquipSlot copies a pair of states as one u16.
#pragma pack(push, 1)
    // Learn state of one art: level byte (non-zero once learned) and a flag
    // byte whose top bits gate the arts-book sources.
    struct CtrlObjectParamArtsState {
        // name-guess: bits of mFlags, a book was read that lets the art go up to this level.
        enum UnlockFlag {
            UNLOCK_LEVEL_10 = 0x40,
            UNLOCK_LEVEL_7 = 0x80
        };
        union {
            struct {
                u8 mLevel;  // +0x00 // name-guess
                u8 mFlags;  // +0x01 // name-guess
            };
            u16 mPair;      // +0x00: both bytes, the unit of a state copy // name-guess
        };
    };

    // The arts of a character with one type of weapon, 0x49 bytes: the state of each art (index: column idx of pc_arts)
    // and the three palettes of eight. The second is for the Monado arts of Shulk, the third for the talent arts.
    struct CtrlObjectParamArtsRow {
        // name-guess; an access without the function changes learnLevelArts.
        CtrlObjectParamArtsState* getArts(u32 index) { return &arts[index]; }

        CtrlObjectParamArtsState arts[24];  // +0x00 // name-guess
        u8 dirty;                           // +0x30 a palette was filled // name-guess
        u8 palette[3][8];                   // +0x31 // name-guess
    };

    // The two arts rows of a character, picked by the weapon type's row key
    // (CtrlObjectParamEntry::getWeaponType). One struct: the save code copies
    // both rows at once, and the functions below take it as their object.
    // name-guess (class and members)
    struct CtrlObjectParamArtsTable {
        bool isLearned(int row, int art);
        // Let an art of a page of eight rise to level 7 (flag 0x80) and 10 (flag 0x40). name-guess
        void unlockLevel7(int row, int page, int art);
        void unlockLevel10(int row, int page, int art);
        // name-guess; an access without the function changes rebuildArtsSet.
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
        u8   pad_1A[2];          // 0x1A
        CtrlObjectParamEquipStats equip;     // 0x1C
        CtrlObjectParamArtsTable artsTable;  // 0xE8
        u8   pad_17A[2];         // 0x17A
    };

    // Ids of the party members (name-guess). The code fits 1 (Monado arts), 4 (12 and 13 stand in for it), 5 (a weapon that
    // cools down), 7 (arts of elements) and 3 with 8 (one column in the present table); 2 and 6 are named by elimination.
    // 9 and up have no name here: addParty swaps 9 with 6, 10 with 7, 12 and 13 with 4.
    enum CharaId {
        CHARA_SHULK = 1,
        CHARA_REYN = 2,
        CHARA_FIORA = 3,
        CHARA_DUNBAN = 4,
        CHARA_SHARLA = 5,
        CHARA_RIKI = 6,
        CHARA_MELIA = 7,
        CHARA_FIORA_MECHON = 8
    };

    struct CtrlObjectParamEntry : CtrlObjectParamEntryHead {
        CtrlObjectParamEntry() : mParam(&mObjParam, &mSkillTable) {}

        CActorParam mParam;      // 0x17C
        CObjectParam mObjParam;  // 0x34FC
        // Skill trees and links.
        CActorParamSkillTable mSkillTable;  // 0x3534

        // name-guess: item of an equipment slot. An access without the function changes CItemBlock::compactAllKinds and
        // equipItem.
        CItemData* getEquipItem(int slot) { return equip.getItem(slot); }
        // name-guess; an access without the function changes CArtsSlots::getSelectedLevel.
        CtrlObjectParamArtsTable* getArtsTable() { return &artsTable; }
        // name-guess (as in CActorParam); an access without the function changes CPassiveSkillLine::updateOwnTree.
        CActorParamSkillTable* getSkillTable() { return &mSkillTable; }

        // Resolved bdat resource for an equip slot (equipped row, else the
        // base part row; 0xFFFF = empty).
        u32 getSlotRes(u16 slot);
        // Bdat row id of an equip slot.
        u32 getSlotRowId(u16 slot) const { return mItemIds[slot]; }
        // One function for each slot. They are emitted in CfGameManager.cpp in the order in which fillPcSpawnRecord
        // uses them (getBaseRow5: after loadCharResources).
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
        u16 getWeaponId() { return mItemIds[5]; }
        void scaleRewards(int* exp, int* ap, int* sp, int enemyLevel, int bonus, int noSp);
        // Rebuilds the character from the bdat tables; with idOnly only the skill table gets the character id.
        void refreshCharEntry(u32 idOnly);
        // Sets up the auto attacks.
        void initAttackSet();
        // Rebuild the arts set from the weapon type's arts row and pc_arts.
        void rebuildArtsSet(); // name-guess
        void raiseLevelBy(int amount);
        // Brings mParam up to date: takes it over from the live actor, or works its stats out.
        void updateParam(u32 saveState);
        // Learns every art whose level is reached; non-zero when any was learned.
        int learnLevelArts();
        // Learns one art (row of pc_arts).
        void learnArts(int artsId);
        // Adds to the points for skill links (0 to 999).
        void addLinkPoints(int points);
        // Learns the skills that the SP suffice for; non-zero when any was learned.
        int learnSkills();
        // Copies the skill table to another character.
        void copySkillsTo(int charaId); // name-guess
        // Run the actor/param init chain for the character row.
        void activateCharRow();
        u32 getTableLevel();
        // Stats of level `val`: those of the starting level, from the bdat columns, raised step by step.
        void setTableLevel(u16 val);
        void growStatsTo(u16 value);
        // Copies mParam to the live actor, if there is one.
        void copyParamToActor();
        void gainExpApSp(u32 exp, u32 ap, u32 sp);
        void setLinkPoints(u32 points);
        // Row of artsTable for the current weapon.
        u32 getWeaponType();
        // Equip-slot writes: item index `value` into slot `index` (-1 clears
        // it), with the arts-row and stats refresh; setEquipSlotN forward a
        // fixed slot (setEquipLeg also learns the talent art of Fiora).
        void removeEquipSlot(int index);
        void writeEquipSlot(int index, int value);
        // Copy the common arts to the row of another weapon type.
        void carryArtsOver(int newType, int oldType); // name-guess
        void setEquipHead(s32 item);
        void setEquipBody(s32 item);
        void setEquipLeg(s32 item);
        void setEquipWeapon(s32 item);
        // Equip-slot bdat row id write (mItemIds[index]).
        void setSlotRowId(u16 index, u16 value);
        // Collects the statuses of the gems in the equipped items; the first one also works out the stats and fills up the HP.
        void refreshGemsAndHeal();
        void collectGems();
        // Rewards for a defeated enemy (exp, AP and the SP they bring).
        void giveRewards(int exp, int ap, int enemyLevel, int bonus, int noSp, int expOnly);
        // Type of the weapon, read from the table again (wpn_type).
        int readWeaponType();
        // Equip-slot setters for slots 2/3 and the equip-id getter.
        void setEquipArm(s32 item);
        void setEquipWaist(s32 item);
        s16 getEquipSlot(unsigned long index);
    };  // total 0x3DD4

    // Progress of the four conditions of one quest route.
    typedef s8 QuestRouteCells[4];

    // The conditions of a quest.
    struct CtrlObjectParamQuestRoutes {
        CtrlObjectParamQuestRoutes() { memset(mBytes, 0, sizeof(mBytes)); }
        QuestRouteCells mBytes[2]; // the quest's routes A and B
    };

    // The save data being played.
    struct CtrlObjectParamWork {
        CtrlObjectParamWork() { resetWorkBuffer(); }
        // name-guess; an access without the function changes findCharByItem.
        CtrlObjectParamPartyIds* getPartyIds() { return &party.ids; }
        void resetWorkBuffer();

        static CtrlObjectParamWork* getInstance();
        static void create();
        static void destroy();
        static void clearQuestAndMapBits();
        static char* setMap(u16 mapId, u16 areaId, const char* srcStr);
        static void setMapCellFlag(unsigned int idx, int flag);
        static int getMapCellFlag(unsigned int idx);
        static void setCollepediaFlag(unsigned int idx, int flag);
        static int getCollepediaFlag(unsigned int idx);
        static CtrlObjectParamEntry* getCharEntry(u16 idx);
        static CtrlObjectParamSlots* getSlots();
        static QuestRouteCells* getQuestRoutes(int idx);
        static void setLastTalkNpc(unsigned long val);
        static u32 getLastTalkNpc();
        static unsigned long getActiveQuest();
        static void setActiveQuest(unsigned short value);
        static void copyCharRow(u32 fromId, u32 toId);
        static void getExpApRates(u32 charaId, int* expRate, int* apRate, int level, int enemyLevel, int bonus);
        static void getSpRates(int charId, int* outShare, int* outSp, int targetLevel, int bonus);
        static void clearAllEquipGems();
        static u32 findCharByItem(CItemData* item);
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

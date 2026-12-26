#pragma once

#include <types.h>
#include <string.h>

// The passive skills of a character: its skill trees and those linked from others.

// A learned skill: a row of the table btl_pskill and its values. Only the low byte of mRow and mFlag are saved
// (CActorSkillSave::pack), learnSkills reads the rest again.
struct CActorSkillEntry {           // 0x20 bytes
    // name-guess: bits of mFlag.
    enum Flag {
        FLAG_OPEN = 0x1, // a linked skill can be put here; stays when the entry is cleared
        FLAG_ADDS_UP = 0x2 // is chained to the other entries with the same skill (registerSkill)
    };

    u32 mRow;                         // 0x00 row of the table btl_pskill, 0 for none
    u16 mSkill; // 0x04 column skill of the table btl_pskill
    u8  pad_06[2];                    // 0x06 .. 0x07
    s32 mVal1; // 0x08 column val1
    s16 mVal2; // 0x0C column val2
    u8  pad_0E[2];                    // 0x0E .. 0x0F
    f32 mTime; // 0x10 column time
    u8  mFlag; // 0x14 Flag, and column flag
    u8  pad_15[3];                    // 0x15 .. 0x17
    CActorSkillEntry* mNext; // 0x18 next entry with the same mSkill
    CActorSkillEntry* mPrev; // 0x1C the one in front

    CActorSkillEntry* WalkToLast();

    CActorSkillEntry* findListHead();
};

struct CActorSkillSlot {                // 0xC4 bytes
    CActorSkillEntry entries[6];    // 0x00 .. 0xBF
    u8 byteC0;                        // 0xC0
    u8 _padC1[3];                     // 0xC1

    CActorSkillEntry* GetEntry(u32 i) { return &entries[i]; }

    // Index (0-4) of the first empty skill entry after the head, or -1.
    int FindFreeEntry() const {
        for (int i = 0; i < 5; i++) {
            if (entries[i + 1].mRow == 0) return i;
        }
        return -1;
    }
};

namespace cf {
// name-guess: the skills whose effect is known, values of the column skill of the table btl_pskill. The code asks for
// each by its number.
enum CharaSkill {
    SKILL_STR_ADD = 0x1,
    SKILL_STR_UP_BY_DAY = 0x2,
    SKILL_STR_UP_AT_NIGHT = 0x3,
    SKILL_STR_UP_AT_FULL_HP = 0x4,
    SKILL_STR_UP_ON_ALLY_FALL = 0x5, // another member was defeated, as the other ON_ALLY_FALL skills
    SKILL_STR_UP_AT_START = 0x6, // AT_START: by chance when a battle starts
    SKILL_STR_UP_VS_STRONGER = 0x7, // VS_STRONGER: when a battle starts and the target is three or more levels above
    SKILL_STR_ARM_PHY_UP_ON_ALLY_FALL = 0x8,
    SKILL_ARM_PHY_UP = 0x9,
    SKILL_ARM_PHY_UP_AT_LOW_HP = 0xA, // at most half, as the other LOW_HP skills
    SKILL_LIGHT_ARMOUR_UP = 0xB, // the values of the worn light armour
    SKILL_MEDIUM_ARMOUR_UP = 0xC,
    SKILL_HEAVY_ARMOUR_UP = 0xD,
    SKILL_ARM_PHY_UP_AT_START = 0xE,
    SKILL_ARM_PHY_UP_VS_STRONGER = 0xF,
    SKILL_ETH_ADD = 0x10,
    SKILL_ETH_UP_AT_LOW_HP = 0x11,
    SKILL_ETH_UP_AT_START = 0x12,
    SKILL_ETH_UP_ON_ALLY_WIN = 0x13, // another member has defeated an enemy
    SKILL_AGI_ADD = 0x14,
    SKILL_EVASION_ADD = 0x15,
    SKILL_EVASION_ADD_AT_LOW_HP = 0x16,
    SKILL_EVASION_UP_AT_START = 0x17,
    SKILL_EVASION_UP_ON_ALLY_FALL = 0x18,
    SKILL_EVASION_UP_VS_STRONGER = 0x19,
    SKILL_UNARMOURED_EVASION = 0x1A,
    SKILL_LOW_TENSION_HIT_UP = 0x1D, // low tension makes it miss less
    SKILL_RESIST_ADD = 0x1E, // physical and ether
    SKILL_PARTY_RESIST_ADD = 0x1F,
    SKILL_PARTY_PHYS_RESIST_UP_ON_PRESS = 0x20, // PARTY_x_ON_PRESS: a good press at the start of a battle
    SKILL_PARTY_ETHER_RESIST_UP_ON_PRESS = 0x21,
    SKILL_ARM_PHY_ADD = 0x22,
    SKILL_ARM_ETH_ADD = 0x23,
    SKILL_HEAVY_ARMOUR_ARM_ETH_ADD = 0x24, // for each piece
    SKILL_MAX_HP_UP = 0x25,
    SKILL_MAX_HP_UP_AT_START = 0x26,
    SKILL_GUARD_RATE_ADD = 0x27,
    SKILL_GUARD_RATE_ADD_AT_LOW_HP = 0x28,
    SKILL_DOUBLE_ATTACK_ADD = 0x29,
    SKILL_COUNTER_ADD = 0x2A,
    SKILL_COUNTER_ADD_AT_LOW_HP = 0x2B,
    SKILL_CRIT_RATE_ADD = 0x2C,
    SKILL_WEAPON_DAMAGE_UP = 0x2D,
    SKILL_ATTRIBUTES_UP_VS_STRONGER = 0x2E, // maximum HP, strength, agility, ether
    SKILL_ATTRIBUTES_UP_BY_SHULK = 0x2F, // the same, when Shulk encourages it
    SKILL_NO_GEMS = 0x30, // all values up without gems
    SKILL_ATTACK_SPEED_UP_AT_START = 0x31,
    SKILL_ATTACK_SPEED_UP_ON_MISS = 0x32,
    SKILL_PARTY_ATTACK_SPEED_UP_ON_PRESS = 0x33,
    SKILL_ATTACK_SPEED_UP_ON_COMMU = 0x34, // the party, when an encouragement succeeds
    SKILL_ATTACK_SPEED_UP_ON_WIN = 0x35, // the party
    SKILL_PARTY_TENSION_ON_PRESS = 0x36,
    SKILL_TENSION_WHEN_HIT = 0x37,
    SKILL_TP_WHEN_HIT = 0x38,
    SKILL_VISION_TP = 0x39, // TP at the end of a vision
    SKILL_CRITICAL_TENSION = 0x3A,
    SKILL_ARTS_TENSION = 0x3B,
    SKILL_TALENT_ARTS_TENSION = 0x3C, // for Shulk with the arts of the Monado
    SKILL_HEAL_UP = 0x3D, // of arts that heal
    SKILL_HEAL_TAKEN_UP = 0x3E,
    SKILL_HEAL_UP_FOR_LOW_HP = 0x3F,
    SKILL_CHAIN_HEAL_UP = 0x40, // in a chain attack
    SKILL_VISION_HEAL_UP = 0x41, // in the turn that changes a vision
    SKILL_WATER_HEAL_UP = 0x42,
    SKILL_ENCOURAGE_HEALS = 0x43, // the one it encourages, by a share of the full HP
    SKILL_CHAIN_END_HEALS = 0x44, // the party
    SKILL_CRITICAL_HEALS = 0x45, // a share of the full HP
    SKILL_HEAL_WHEN_HIT_NEAR_SHULK = 0x46, // by chance, below 30 percent HP
    SKILL_HEAL_ON_COMMU = 0x47,
    SKILL_FALL_HEALS_PARTY = 0x48, // when it is defeated
    SKILL_REVIVE_HP_UP = 0x49, // members get up with more HP
    SKILL_CHAIN_DAMAGE_UP = 0x4A,
    SKILL_CHAIN_DAMAGE_UP_WITH_SHULK = 0x4B, // while Shulk is in the chain
    SKILL_VISION_DAMAGE_UP = 0x4C,
    SKILL_VISION_DAMAGE_UP_FOR_SHULK = 0x4D, // while the player leads with Shulk
    SKILL_ETHER_UP = 0x4E, // but electric and wind arts hurt it more
    SKILL_PHYS_DAMAGE_CUT = 0x4F,
    SKILL_ETHER_DAMAGE_CUT = 0x50,
    SKILL_CRITICAL_DAMAGE_UP = 0x51,
    SKILL_FIRST_ATTACK_UP = 0x52,
    SKILL_HELD_STATUS_DAMAGE_UP = 0x53, // on enemies of family 9
    SKILL_AREA_DAMAGE_CUT = 0x54,
    SKILL_ELECTRIC_UP = 0x55,
    SKILL_WIND_UP = 0x56,
    SKILL_SPIKE_DAMAGE_CUT = 0x57,
    SKILL_SLEEP_DAMAGE_UP = 0x58,
    SKILL_COUNTER_CRITICAL = 0x59,
    SKILL_DOUBLE_ATTACK_CRITICAL = 0x5A,
    SKILL_SPIKE_UP = 0x5B, // also COUNTER_DAMAGE
    SKILL_CAST_FASTER = 0x5C,
    SKILL_HEAL_CAST_FASTER = 0x5D,
    SKILL_RECAST_FASTER_BY_DAY = 0x5E,
    SKILL_RECAST_FASTER_AT_NIGHT = 0x5F,
    SKILL_ENCOURAGE_AFFINITY = 0x60, // more affinity by an encouragement
    SKILL_COMMU_GAUGE_UP = 0x61, // party gauge for an encouragement
    SKILL_LAST_MEMBER_GAUGE = 0x62, // party gauge when only one member is left
    SKILL_HELD_STATUS_GAUGE = 0x63, // party gauge when it gets a held status
    SKILL_ARTS_HATE_DOWN = 0x64,
    SKILL_KEEPS_TENSION = 0x65, // when it is defeated
    SKILL_STAT_DOWN_GUARD = 0x66,
    SKILL_TP_HATE_UP = 0x67,
    SKILL_TP_HATE_UP_FOR_NEW_TARGET = 0x68,
    SKILL_HOLDS_PARTY_GAUGE = 0x69,
    SKILL_EVADE_COMMU_UP = 0x6A,
    SKILL_CHAIN_CHANCE_UP = 0x6B,
    SKILL_VISION_TIME_UP = 0x6C,
    SKILL_HIT_DRAIN_TP = 0x6D,
    SKILL_HIT_HATE_LOSS_UP = 0x6E, // a hit takes more of its hate away
    SKILL_DAMAGE_HATE_UP = 0x6F,
    SKILL_UNARMOURED_HATE_UP = 0x70,
    SKILL_HELD_STATUS_HATE_DOWN = 0x71,
    SKILL_MOVE_SPEED_UP = 0x72,
    SKILL_TENSION_KEPT_BY_SHULK = 0x73, // does not reach the lowest level while Shulk is in the party
    SKILL_MISS_TENSION = 0x74, // also for blocked and guarded blows
    SKILL_HELD_STATUS_LONGER = 0x75,
    SKILL_BLOW_GUARD = 0x76,
    SKILL_ARTS_RANGE_UP = 0x77,
    SKILL_STEAL_EXP = 0x78, // a result of STEAL
    SKILL_STEAL_AP = 0x79,
    SKILL_REVIVE_COST_DOWN = 0x7A, // less of the party gauge
    SKILL_STR_DOWN_GUARD = 0x7B,
    SKILL_DEBUFF_GUARD = 0x7C,
    SKILL_ETH_DOWN_GUARD = 0x7D,
    SKILL_BACK_HIT_UP = 0x7E, // misses less from behind
    SKILL_DOT_C_LONGER = 0x7F,
    SKILL_DOT_B_LONGER = 0x80,
    SKILL_DOT_D_LONGER = 0x81,
    SKILL_ETHER_HIT_UP = 0x82, // by the level of the art
    SKILL_STANCE_TP_LOSS = 0x83, // the two REGENERATION stances
    SKILL_WEARS_MEDIUM_ARMOUR = 0x84,
    SKILL_WEARS_HEAVY_ARMOUR = 0x85,
    SKILL_EXP_UP = 0x86,
    SKILL_EXP_UP_BY_DAY = 0x87,
    SKILL_EXP_UP_AT_NIGHT = 0x88,
    SKILL_QUEST_EXP_UP = 0x89,
    SKILL_DISCOVERY_EXP_UP = 0x8A,
    SKILL_FULL_EXP_IN_RESERVE = 0x8B,
    SKILL_VISION_EXP = 0x8C, // EXP when the enemy of a vision is defeated
    SKILL_AP_UP = 0x8D,
    SKILL_FULL_AP_IN_RESERVE = 0x8E,
    SKILL_EXCHANGE_VALUE_UP = 0x8F,
    SKILL_CRYSTAL_FEVER_UP = 0x90,
    SKILL_MINE_CHANCE_UP = 0x91,
    SKILL_RARE_DROP_RATE_UP = 0x92,
    SKILL_PRICE_UP = 0x93,
    SKILL_SUPER_RARE_DROP_RATE_UP = 0x94,
    SKILL_ARMOUR_UP = 0x95,
    SKILL_PARTY_ARMOUR_UP = 0x96,
    SKILL_EQUIP_EVASION_CUT = 0x97, // takes away from what the worn armour gives or costs
    SKILL_AGI_UP_AT_LOW_HP = 0x98,
    SKILL_UNARMOURED_AGI_UP = 0x99,
    SKILL_AGI_UP_ON_ALLY_FALL = 0x9A,
    SKILL_AGI_UP_VS_STRONGER = 0x9B,
    SKILL_BACK_ARTS_UP = 0x9C,
    SKILL_HEAL_RECAST_FASTER = 0x9D,
    SKILL_COUNT = 0x9E
};

// The passive skills of a character: 11 slots of six skill entries each and a bit for each skill it has. The
// slots 5 to 10 are for the skills that are linked from the other characters.
class CActorParamSkillTable {
public:
    // Clears the 11 slots and the trailing counters (out of line).
    CActorParamSkillTable();
    union {
        CActorSkillSlot slots[0xb];       // 0x000 .. 0x86C
        struct {
            CActorSkillSlot treeSlots[5]; // 0x000 the character's own skill trees
            CActorSkillSlot linkedSlots[6]; // 0x3D4 skills linked from each of the others
        };
    };
    u32 mCharaId;                    // 0x86C character
    u32 idBits[5];                      // 0x870 .. 0x884
    s32 mLinkPoints;                    // 0x884 points for skill links (0 to 999), one per level (bdat "point_SP")
    s32 mRowSp[5];                     // 0x888 SP of each skill tree (0 to 999999)
    int mActiveSlot;                    // 0x89C skill tree that gets the SP

    bool HasSkillId(u16 id) const {
        if (id >= SKILL_COUNT) return false;
        for (int i = 0; i < 0xb; i++) {
            for (int j = 0; j < 6; j++) {
                if (id == slots[i].entries[j].mSkill) return true;
            }
        }
        return false;
    }
    // Unlink the entry from its id list and zero it (keeping FLAG_OPEN);
    // drop the id's bitmap bit once no other entry holds it.
    void ClearEntry(CActorSkillSlot* table, int slot, int idx) {
        CActorSkillEntry* next = table[slot].entries[idx].mNext;
        u32 id = table[slot].entries[idx].mSkill;
        CActorSkillEntry* prev = table[slot].entries[idx].mPrev;
        if (next != nullptr) next->mPrev = prev;
        if (prev != nullptr) prev->mNext = next;
        u8 keep = table[slot].entries[idx].mFlag & CActorSkillEntry::FLAG_OPEN;
        memset(&table[slot].entries[idx], 0, sizeof(CActorSkillEntry));
        table[slot].entries[idx].mFlag = keep;
        if (!HasSkillId(id)) idBits[id >> 5] &= ~(1 << (id & 0x1f));
    }

    // Fills entry idx of a slot from a row of the table btl_pskill (CActorParamSkillSlots.cpp).
    void StoreEntry(CActorSkillSlot* table, int slot, int idx, int row);
    const char* GetActiveSkillName();  // stripped

    // Queries for a skill (CharaSkill), over all entries with it. They are chained by registerSkill.
    s32 SumValues(int skill);                          // sum of mVal1
    s32 MaxVal2(int skill);                            // max of mVal2
    f32 MaxTime(int skill);                            // max of mTime
    bool GetSum(int skill, s32* outSum);
    bool QuerySumFloat(int skill, s32* outSum, f32* outFloat);
    bool GetSumMax(int skill, s32* outSum, s32* outMax);
    bool QuerySumMaxFloat(int skill, s32* outSum, s32* outMax, f32* outFloat);
    int TestBit(u32 skill);                            // idBits test
    void AddRowSp(int tree, int value);                // mRowSp[tree], clamped [0, 999999]
    void SetRowSp(int tree, int value);
    void addLinkPoints(int delta);                     // mLinkPoints, clamped [0, 999]
    void setLinkPoints(int value);
    // Copies the table; the pointers between the entries are moved to the copy.
    void DeepCopy(const CActorParamSkillTable* src);

    void ApplyBonusPercent(int skill, int& rate) {
        CActorParamSkillTable* table = this;
        if (table->TestBit(skill) != 0) {
            rate = table->SumValues(skill) + 100;
        }
    }

    u32 testIdBit(u32 id) { return TestBit(id); }
    // Inline reads with u8 indices (CPartyState CPartyState::setSkillGauge masks the
    // loop counter for this lookup only).
    const CActorSkillEntry& getEntry(u8 slot, u8 idx) const { return slots[slot].entries[idx]; }
    s32 getSp(u8 row) const { return mRowSp[row]; }
    // name-guess
    CActorSkillSlot* getLinkedSlot(u8 i) { return &linkedSlots[i]; }
    // Per-row SP (mRowSp[idx]).
    s32 getRowSp(u32 idx) const { return mRowSp[idx]; }
    void SetActiveSlot(int slotIdx);
    void registerSkill(CActorSkillEntry* entry);
    // name-guess: the next five. Skills linked from another character: slot in linkedSlots, row of btl_pskill.
    void clearLinkedSkill(int slot, int idx);
    void storeLinkedSkill(int slot, int idx, int row);
    // The skill of the selected tree itself (entry 0), its value goes by the number of skills learned in it.
    void updateActiveTreeSkill();
    // The same twice: for an entry that has its row, but not the values of it, and for a skill just learned.
    void reloadSkill(int slot, int idx, int row);
    void storeSkill(int slot, int idx, int row);
};
} // namespace cf

// One slot, packed by CActorSkillSave::pack.
struct CActorSkillSaveSlot {         // 0xD bytes
    u8 bytes[0xD];
};

// All slots, packed.
struct CActorSkillSave {             // 0xAD bytes
    void pack(cf::CActorParamSkillTable* src);
    void unpack(cf::CActorParamSkillTable* dst);
    CActorSkillSaveSlot slots[0xb];  // 0x00 .. 0x8E
    u8 _pad8F;                        // 0x8F
    u32 mLinkPoints;                   // 0x90 (from mLinkPoints)
    u8 mRowSp[0x14];                  // 0x94 .. 0xA7 (from mRowSp)
    u32 mActiveSlot;                   // 0xA8
};

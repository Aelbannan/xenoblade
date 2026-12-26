#pragma once


#include <types.h>
#include <string.h>
#include "kyoshin/plugin/ocBdat.hpp"


namespace cf {
    class CAttackParam;
    class CfObjectActor;

    // Element of a status, an art or a crystal, as the "elem" and "atr_type" columns give it.
    enum Element {
        ELEMENT_NONE = 0,
        ELEMENT_FIRE = 4,
        ELEMENT_WATER = 5,
        ELEMENT_ELECTRIC = 6,
        ELEMENT_ICE = 7,
        ELEMENT_WIND = 8,
        ELEMENT_EARTH = 9
    };

    // name-guess: ids of the statuses and of the battle events that act at once, rows of the buff list table
    // (spBtlBuffListFileData). The code tells these rows apart by number. Named after what the code does with them;
    // an id that is still a number in the source has no known meaning.
    enum BattleStatus {
        BATTLE_STATUS_NO_DAMAGE = 0x1, // hits do no damage
        BATTLE_STATUS_ATTACK_SPEED_UP = 0x2,
        BATTLE_STATUS_MOVE_SPEED_UP = 0x3,
        BATTLE_STATUS_ATTACK_SPEED_DOWN = 0x4, // brings MOVE_SPEED_DOWN with it
        BATTLE_STATUS_MOVE_SPEED_DOWN = 0x5,
        BATTLE_STATUS_BIND = 0x6, // cannot walk
        BATTLE_STATUS_ACT_FAIL = 0x7, // an action may fail (actFailRate)
        BATTLE_STATUS_SLEEP = 0x9, // cannot act, ends with the next hit, which does more damage
        BATTLE_STATUS_SWAY = 0xB, // walks without control
        BATTLE_STATUS_ARTS_SEAL = 0xC,
        BATTLE_STATUS_FAINT = 0xF,
        BATTLE_STATUS_DOWN = 0x10,
        BATTLE_STATUS_TARGET_LOCK = 0x11, // has to aim at the actor whose id is the value
        BATTLE_STATUS_BREAK = 0x12, // DOWN needs it
        BATTLE_STATUS_NO_DEFENCE = 0x13, // armour and resistances do not count
        BATTLE_STATUS_ATTACK_SPEED_DOWN_GUARD = 0x15, // x_GUARD: chance to ward x off, the id is that of x plus 17
        BATTLE_STATUS_BIND_GUARD = 0x17,
        BATTLE_STATUS_ACT_FAIL_GUARD = 0x18,
        BATTLE_STATUS_SLEEP_GUARD = 0x1A,
        BATTLE_STATUS_SWAY_GUARD = 0x1C,
        BATTLE_STATUS_ARTS_SEAL_GUARD = 0x1D,
        BATTLE_STATUS_FAINT_GUARD = 0x20,
        BATTLE_STATUS_DOWN_GUARD = 0x21,
        BATTLE_STATUS_TARGET_LOCK_GUARD = 0x22,
        BATTLE_STATUS_NO_DEFENCE_GUARD = 0x24,
        BATTLE_STATUS_INSTANT_DEATH_GUARD = 0x26,
        BATTLE_STATUS_DEBUFF_GUARD = 0x27, // against all debuffs
        BATTLE_STATUS_BLOW_GUARD = 0x28,
        BATTLE_STATUS_KNOCK_BACK_GUARD = 0x29,
        BATTLE_STATUS_CAST_SLOW = 0x2A,
        BATTLE_STATUS_RECAST_SLOW = 0x2B,
        BATTLE_STATUS_CAST_FAST = 0x2C,
        BATTLE_STATUS_RECAST_FAST = 0x2D,
        BATTLE_STATUS_NO_CAST_TIME = 0x2E,
        BATTLE_STATUS_NO_RECAST = 0x2F,
        BATTLE_STATUS_NO_TP_COST = 0x31,
        BATTLE_STATUS_NO_REACTION = 0x32, // no knock back, blow, DOWN or FAINT
        BATTLE_STATUS_BARRIER = 0x33, // takes the damage up to its value
        BATTLE_STATUS_REGENERATION = 0x34,
        BATTLE_STATUS_NATURAL_RECOVERY = 0x35, // 5 percent of the full HP a second
        BATTLE_STATUS_HEAL_ON_HIT = 0x36, // for a number of hits
        BATTLE_STATUS_HEAL_ON_HIT_CHANCE = 0x37,
        BATTLE_STATUS_NO_DOWN = 0x3A,
        BATTLE_STATUS_NO_FAINT = 0x3B,
        BATTLE_STATUS_PHYS_RESIST_DOWN = 0x3C,
        BATTLE_STATUS_ETHER_RESIST_DOWN = 0x3D,
        BATTLE_STATUS_PHYS_RESIST_UP = 0x44,
        BATTLE_STATUS_ETHER_RESIST_UP = 0x45,
        BATTLE_STATUS_ELECTRIC_UP = 0x4E,
        BATTLE_STATUS_STR_DOWN = 0x52,
        BATTLE_STATUS_AGI_DOWN = 0x53,
        BATTLE_STATUS_ETH_DOWN = 0x54,
        BATTLE_STATUS_ARM_PHY_DOWN = 0x55,
        BATTLE_STATUS_ARM_ETH_DOWN = 0x56,
        BATTLE_STATUS_MAX_HP_DOWN = 0x57,
        BATTLE_STATUS_STR_UP = 0x58,
        BATTLE_STATUS_AGI_UP = 0x59,
        BATTLE_STATUS_ETH_UP = 0x5A,
        BATTLE_STATUS_ARM_PHY_UP = 0x5B,
        BATTLE_STATUS_ARM_ETH_UP = 0x5C,
        BATTLE_STATUS_EVASION_UP = 0x5D,
        BATTLE_STATUS_MAX_HP_UP = 0x5F,
        BATTLE_STATUS_DOUBLE_ATTACK_UP = 0x60,
        BATTLE_STATUS_COUNTER_UP = 0x61,
        BATTLE_STATUS_CRIT_RATE_UP = 0x62,
        BATTLE_STATUS_WEAPON_MIN_UP = 0x63, // the lowest damage of the weapon
        BATTLE_STATUS_WEAPON_MAX_UP = 0x64,
        BATTLE_STATUS_DOT = 0x65, // damage over time without an element
        BATTLE_STATUS_DOT_A = 0x66, // the elements of A to D stand in column elem, which is on the disc only
        BATTLE_STATUS_DOT_B = 0x67,
        BATTLE_STATUS_DOT_C = 0x68,
        BATTLE_STATUS_DOT_D = 0x69,
        BATTLE_STATUS_AURA_DAMAGE_A = 0x6A, // what AURA_x and SPIKE_AURA_x do to those around
        BATTLE_STATUS_AURA_DAMAGE_B = 0x6B,
        BATTLE_STATUS_AURA_DAMAGE_C = 0x6C,
        BATTLE_STATUS_AURA_DAMAGE_D = 0x6D,
        BATTLE_STATUS_SPIKE_A = 0x6E, // damages an attacker
        BATTLE_STATUS_SPIKE_B = 0x6F,
        BATTLE_STATUS_SPIKE_C = 0x70,
        BATTLE_STATUS_SPIKE_D = 0x71,
        BATTLE_STATUS_SPIKE_STATUS = 0x72, // gives an attacker the status in mValue3
        BATTLE_STATUS_AURA_A = 0x73,
        BATTLE_STATUS_AURA_B = 0x74,
        BATTLE_STATUS_AURA_C = 0x75,
        BATTLE_STATUS_AURA_D = 0x76,
        BATTLE_STATUS_SPIKE_AURA_A = 0x78, // both
        BATTLE_STATUS_SPIKE_AURA_B = 0x79,
        BATTLE_STATUS_SPIKE_AURA_C = 0x7A,
        BATTLE_STATUS_SPIKE_AURA_D = 0x7B,
        BATTLE_STATUS_SPIKE_AURA_STATUS = 0x7C,
        BATTLE_STATUS_ADDED_DAMAGE = 0x7D, // from PIERCE_ARMOUR
        BATTLE_STATUS_HIT_DOT_A = 0x7E, // HIT_x: an attack may give the target x
        BATTLE_STATUS_HIT_DOT_B = 0x7F,
        BATTLE_STATUS_HIT_DOT_C = 0x80,
        BATTLE_STATUS_HIT_DOT_D = 0x81,
        BATTLE_STATUS_HIT_AURA_DAMAGE_A = 0x82,
        BATTLE_STATUS_FAINT_DAMAGE_UP = 0x83, // more damage to a target that has FAINT
        BATTLE_STATUS_DOWN_DAMAGE_UP = 0x84,
        BATTLE_STATUS_DOT_A_UP = 0x85,
        BATTLE_STATUS_DOT_A_CUT = 0x86, // less damage, no DOT_x at all from 100 on
        BATTLE_STATUS_DOT_B_UP = 0x87,
        BATTLE_STATUS_DOT_B_CUT = 0x88,
        BATTLE_STATUS_DOT_C_UP = 0x89,
        BATTLE_STATUS_DOT_C_CUT = 0x8A,
        BATTLE_STATUS_DOT_D_UP = 0x8B,
        BATTLE_STATUS_DOT_D_CUT = 0x8C,
        BATTLE_STATUS_SPIKE_CUT = 0x8D,
        BATTLE_STATUS_NATURAL_RECOVERY_DOWN = 0x8E,
        BATTLE_STATUS_NATURAL_RECOVERY_UP = 0x8F,
        BATTLE_STATUS_HELD_REGENERATION = 0x90, // REGENERATION along with a held status
        BATTLE_STATUS_ARTS_HEAL = 0x91, // arts heal the user
        BATTLE_STATUS_SURVIVE_CHANCE = 0x92,
        BATTLE_STATUS_PHYS_ARTS_UP = 0x93,
        BATTLE_STATUS_TP_LOSS = 0x94, // ends the status in mValue2 at 0 TP
        BATTLE_STATUS_ATTACK_CONE = 0x95, // the auto attack hits all in a cone of so many degrees
        BATTLE_STATUS_TP_REGENERATION = 0x97,
        BATTLE_STATUS_TP_GAIN_UP = 0x98,
        BATTLE_STATUS_FAINT_LONGER = 0x9A, // FAINT given by the actor
        BATTLE_STATUS_FAINT_SHORTER = 0x9B,
        BATTLE_STATUS_DOWN_LONGER = 0x9C,
        BATTLE_STATUS_DOWN_SHORTER = 0x9D,
        BATTLE_STATUS_BUFF_LONGER = 0x9E,
        BATTLE_STATUS_DEBUFF_LONGER = 0x9F,
        BATTLE_STATUS_HIT_CHANCE_UP = 0xA0, // for the statuses HIT_x
        BATTLE_STATUS_GEM_CHANCE_UP = 0xA1, // for SURVIVE_CHANCE and HEAL_ON_HIT_CHANCE
        BATTLE_STATUS_NIGHT_ACCURACY = 0xA2,
        BATTLE_STATUS_HIT_STR_DOWN = 0xA3,
        BATTLE_STATUS_HIT_AGI_DOWN = 0xA4,
        BATTLE_STATUS_HIT_ETH_DOWN = 0xA5,
        BATTLE_STATUS_HIT_ATTACK_SPEED_DOWN = 0xA6,
        BATTLE_STATUS_HIT_BIND = 0xA7,
        BATTLE_STATUS_HIT_DRAIN_HP = 0xA8,
        BATTLE_STATUS_HIT_ACT_FAIL = 0xA9,
        BATTLE_STATUS_HIT_BREAK = 0xAA,
        BATTLE_STATUS_HIT_PHYS_RESIST_DOWN = 0xAC,
        BATTLE_STATUS_HIT_ETHER_RESIST_DOWN = 0xAD,
        BATTLE_STATUS_START_TENSION = 0xAE, // tension when a battle starts
        BATTLE_STATUS_START_PHYS_RESIST = 0xAF, // PHYS_RESIST_UP when a battle starts
        BATTLE_STATUS_START_ETHER_RESIST = 0xB0,
        BATTLE_STATUS_FIRST_ATTACK_UP = 0xB1,
        BATTLE_STATUS_BACK_DAMAGE_UP = 0xB2,
        BATTLE_STATUS_HATE_UP = 0xB3, // HATE_x: hate for what it does
        BATTLE_STATUS_ATTACK_HATE_DOWN = 0xB4,
        BATTLE_STATUS_ARTS_HATE_DOWN = 0xB5,
        BATTLE_STATUS_HATE_DOWN = 0xB6,
        BATTLE_STATUS_EXP_UP = 0xB7,
        BATTLE_STATUS_AP_UP = 0xB8,
        BATTLE_STATUS_NOTICED_LESS_ON_GROUND = 0xB9, // enemies on the ground notice it from less far
        BATTLE_STATUS_NOTICED_LESS_IN_WATER = 0xBA,
        BATTLE_STATUS_NOTICED_LESS_IN_AIR = 0xBB,
        BATTLE_STATUS_TENSION_STAGES_SHORTER = 0xBC, // the tension needs less for the next one
        BATTLE_STATUS_FAINT_TENSION = 0xBD, // hitting a target that has FAINT raises the tension
        BATTLE_STATUS_TENSION_KEPT = 0xBF, // it does not fall
        BATTLE_STATUS_NEXT_ARTS_UP = 0xC0, // used up by one art
        BATTLE_STATUS_COMBO = 0xC1, // the next art fits this one, for 5 seconds
        BATTLE_STATUS_CRIT_GUARD = 0xC2,
        BATTLE_STATUS_MIN_HP = 0xC3, // the HP do not fall below a percentage
        BATTLE_STATUS_REVIVE_HP_UP = 0xC4,
        BATTLE_STATUS_HATE_FROM_TARGET = 0xC5,
        BATTLE_STATUS_HATE_FROM_ALL = 0xC6,
        BATTLE_STATUS_NO_HATE = 0xC7,
        BATTLE_STATUS_TP_ATTACK = 0xC8, // attacks do half the damage and give TP
        BATTLE_STATUS_TP_GAIN_DOWN = 0xC9,
        BATTLE_STATUS_NO_ATTACK = 0xCA,
        BATTLE_STATUS_NO_ARTS = 0xCB,
        BATTLE_STATUS_NO_TALENT_ARTS = 0xCC,
        BATTLE_STATUS_NO_MOVE = 0xCD,
        BATTLE_STATUS_ARTS_GUARD = 0xCE, // against talent arts up to its level
        BATTLE_STATUS_PIERCE_ARMOUR = 0xCF, // full damage to family 1
        BATTLE_STATUS_PIERCE_ALL_ARMOUR = 0xD0, // families 1 and 2
        BATTLE_STATUS_EVADE = 0xD1,
        BATTLE_STATUS_HATE_CUT = 0xD4, // from here on also events, which are carried out at once and not kept
        BATTLE_STATUS_HEAL = 0xD5,
        BATTLE_STATUS_REVIVE = 0xD6,
        BATTLE_STATUS_CURE_DEBUFFS = 0xD7, // then DEBUFF_GUARD
        BATTLE_STATUS_REMOVE_BUFFS = 0xD8,
        BATTLE_STATUS_REMOVE_ENEMY_AURAS = 0xD9, // LEVEL_UP to 0x115
        BATTLE_STATUS_ADD_HATE = 0xDA,
        BATTLE_STATUS_TP_TO_HATE = 0xDB,
        BATTLE_STATUS_INSTANT_DEATH = 0xDC,
        BATTLE_STATUS_GIVE_HP = 0xDD, // the user loses HP
        BATTLE_STATUS_MAX_HP_TO_TP = 0xDE, // costs a share of the full HP
        BATTLE_STATUS_DRAIN_HP = 0xDF,
        BATTLE_STATUS_DRAIN_HP_RATE = 0xE0,
        BATTLE_STATUS_DRAIN_DAMAGE = 0xE1, // a share of the damage
        BATTLE_STATUS_DRAIN_TP = 0xE2,
        BATTLE_STATUS_DOWN_OR_BIND = 0xE3,
        BATTLE_STATUS_NATURAL_RECOVERY_ADD = 0xE7,
        BATTLE_STATUS_FALL_DAMAGE_CUT = 0xE8,
        BATTLE_STATUS_FLOOR_DAMAGE_CUT = 0xE9, // of the damage floors
        BATTLE_STATUS_MONADO_ARTS = 0xEA, // opens the row of the Monado arts
        BATTLE_STATUS_GUARD_STANCE = 0xEB,
        BATTLE_STATUS_ALL_RESIST_UP = 0xEC,
        BATTLE_STATUS_HATE_AROUND = 0xED, // TP_TO_HATE works on all enemies in range
        BATTLE_STATUS_DUEL = 0xEE, // the user and the target can only aim at each other
        BATTLE_STATUS_RECAST_STANCE = 0xEF, // RECAST_FAST, NO_ATTACK and NO_MOVE
        BATTLE_STATUS_REGENERATION_STANCE = 0xF0, // costs TP all the time
        BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS = 0xF1,
        BATTLE_STATUS_VANISH = 0xF2, // HATE_CUT and NO_HATE
        BATTLE_STATUS_PARTY_STR_UP = 0xF3, // all members in range
        BATTLE_STATUS_DUEL_DOUBLE_ATTACK = 0xF4,
        BATTLE_STATUS_HIT_AND_EVADE_UP = 0xF5,
        BATTLE_STATUS_STEAL_TP = 0xF6,
        BATTLE_STATUS_REFLECT = 0xF7,
        BATTLE_STATUS_PLAY_DEAD = 0xF8, // counts as dead for the enumerations
        BATTLE_STATUS_RANDOM_BUFF = 0xF9, // one of five
        BATTLE_STATUS_CURE_AND_REGENERATE = 0xFA,
        BATTLE_STATUS_BERSERK = 0xFB, // ATTACK_SPEED_UP, DOUBLE_ATTACK_UP, PHYS_RESIST_DOWN
        BATTLE_STATUS_SURVIVE = 0xFC,
        BATTLE_STATUS_SPIKE_STANCE = 0xFD, // PHYS_RESIST_UP, SPIKE_B, TP_REGENERATION
        BATTLE_STATUS_HATE_STANCE = 0xFE, // its hate grows and gets no less by its hits
        BATTLE_STATUS_SURVIVE_2 = 0x100,
        BATTLE_STATUS_MIN_HATE = 0x101,
        BATTLE_STATUS_HASTE_AND_CURE = 0x102,
        BATTLE_STATUS_FAINT_BY_HELD_STATUS = 0x103, // only while the user has a held status
        BATTLE_STATUS_STEAL = 0x104, // an item, EXP, AP or some of the values
        BATTLE_STATUS_DISTRACT = 0x105, // ACT_FAIL, may end AIM_AT_ONE
        BATTLE_STATUS_COUNTER_DAMAGE = 0x106,
        BATTLE_STATUS_HEAL_BY_DEBUFFS = 0x107, // more for each debuff of the target
        BATTLE_STATUS_DAMAGE_BY_DEBUFFS = 0x108,
        BATTLE_STATUS_ELEMENT_AURA_WIDE = 0x109,
        BATTLE_STATUS_FULL_TP = 0x10A, // CHARA_MELIA
        BATTLE_STATUS_DUEL_CRITICAL = 0x10B,
        BATTLE_STATUS_HP_TO_TP = 0x10D, // costs a share of the present HP
        BATTLE_STATUS_LEVEL_UP = 0x111, // raises the level and stats of an enemy
        BATTLE_STATUS_AIM_AT_ONE = 0x112, // keeps to one target, a new one at random when it dies
        BATTLE_STATUS_ENEMY_REGENERATION = 0x113, // 0x113 to 0x116 are auras of enemies
        BATTLE_STATUS_ENEMY_EVASION = 0x114,
        BATTLE_STATUS_EVADES_ALL = 0x116,
        BATTLE_STATUS_AURA_SEAL = 0x117, // no auras and spikes, no held statuses
        BATTLE_STATUS_SPAWN_CHILDREN = 0x118,
        BATTLE_STATUS_ADD_PARTY_GAUGE = 0x119,
        BATTLE_STATUS_GIVE_TP = 0x11A,
        BATTLE_STATUS_TAKE_HATE = 0x11B, // hate for the target goes over to the user
        BATTLE_STATUS_HELD_LONGER = 0x11C,
        BATTLE_STATUS_ADD_TENSION = 0x11D,
        BATTLE_STATUS_HEAL_ON_HIT_RATE = 0x11E, // HEAL_ON_HIT in percent of the full HP
        BATTLE_STATUS_SPAWN_ELEMENT = 0x11F,
        BATTLE_STATUS_NO_HEAL = 0x120,
        BATTLE_STATUS_TP_ON_HIT = 0x121,
        BATTLE_STATUS_STEAL_ETH = 0x122,
        BATTLE_STATUS_STEAL_STR = 0x123,
        BATTLE_STATUS_REMOVE_ALL = 0x124,
        BATTLE_STATUS_ELEMENT_AURA_ELECTRIC = 0x125,
        BATTLE_STATUS_ELEMENT_AURA_FIRE = 0x126,
        BATTLE_STATUS_ELEMENT_AURA_ICE = 0x127,
        BATTLE_STATUS_ELEMENT_AURA_WIND = 0x128,
        BATTLE_STATUS_ELEMENT_AURA_EARTH = 0x129,
        BATTLE_STATUS_ELEMENT_AURA_WATER = 0x12A,
        BATTLE_STATUS_SET_WEATHER = 0x12B,
        BATTLE_STATUS_ARTS_TP_GAIN_DOWN = 0x12C,
        BATTLE_STATUS_LAST_ELEMENT = 0x12E, // the element used last, for 5 seconds
        BATTLE_STATUS_COUNT = 0x12F,
        BATTLE_STATUS_ANY_BUFF = 0x131, // from here on questions to isStatusActive
        BATTLE_STATUS_ANY_DEBUFF = 0x132,
        BATTLE_STATUS_ANY_FIRE = 0x133, // this and the next five are never true, see there
        BATTLE_STATUS_ANY_WATER = 0x134,
        BATTLE_STATUS_ANY_ELECTRIC = 0x135,
        BATTLE_STATUS_ANY_ICE = 0x136,
        BATTLE_STATUS_ANY_WIND = 0x137,
        BATTLE_STATUS_ANY_EARTH = 0x138,
        BATTLE_STATUS_ANY_BUFF_FIRE = 0x139,
        BATTLE_STATUS_ANY_BUFF_WATER = 0x13A,
        BATTLE_STATUS_ANY_BUFF_ELECTRIC = 0x13B,
        BATTLE_STATUS_ANY_BUFF_ICE = 0x13C,
        BATTLE_STATUS_ANY_BUFF_WIND = 0x13D,
        BATTLE_STATUS_ANY_BUFF_EARTH = 0x13E,
        BATTLE_STATUS_ANY_DEBUFF_FIRE = 0x13F,
        BATTLE_STATUS_ANY_DEBUFF_WATER = 0x140,
        BATTLE_STATUS_ANY_DEBUFF_ELECTRIC = 0x141,
        BATTLE_STATUS_ANY_DEBUFF_ICE = 0x142,
        BATTLE_STATUS_ANY_DEBUFF_WIND = 0x143,
        BATTLE_STATUS_ANY_DEBUFF_EARTH = 0x144
    };

    // One status given by equipped gems (addGemStatus).
    struct CBattleStateGem {
        CBattleStateGem() { memset(this, 0, sizeof(*this)); }

        u16 mSkill;    // 0x00 row of the skill list table
        u16 mAttrType; // 0x02 column atr_type
        u16 mStatusId; // 0x04 column rvs_status
        u16 mRate;     // 0x06
        s16 mValue;    // 0x08
        s16 mValue2;   // 0x0A gets the value instead of mValue when column val_type is set
        u16 mMax;      // 0x0C column max
        union {
            u16 pad_0E; // 0x0E
            struct {
                u16 flag : 1;     // bit15
                u16 srcFlag : 1;  // bit14: the gem slot is in use (addGemStatus)
                u16 : 14;
            };
        };
    };

    // Statuses of the equipped gems, at most eight.
    struct CBattleStateGemTable {
        CBattleStateGemTable() { memset(entries, 0, sizeof(entries)); }

        bool isEmpty() const {
            for (int i = 0; i < 8; i++) {
                if (entries[i].mStatusId != 0) return false;
            }
            return true;
        }

        CBattleStateGem entries[8];
    };

    // A status or gem effect, 0x34 bytes. For the 0x68 statuses and the eight gem effects.
    struct CBattleStateEntry {
        // name-guess: values of mSource.
        enum Source {
            SOURCE_SELF_EVENT = 0x1000, // applySelfEvent
            SOURCE_GEM = 0x2000,
            SOURCE_GEM_ATTACK = 0x4000, // gem effects with the flag bit
            SOURCE_STATUS = 0x8000 // effect of another status or skill
        };

        // name-guess: bits of mValue of the statuses DOWN and FAINT: which guards of the target are ignored.
        enum DownFlag {
            DOWN_IGNORES_GUARD = 0x1,
            DOWN_NEEDS_NO_BREAK = 0x2,
            DOWN_CERTAIN = 0x4 // no test at all
        };

        // name-guess: bits of mFlags.
        enum Flag {
            FLAG_NO_TIME_LIMIT = 0x1,
            FLAG_GROUP_MAIN = 0x2, // the entry that stands for its group (mGroup)
            FLAG_ADD_UP = 0x4, // the values add up
            FLAG_UPDATED = 0x8, // was given again
            FLAG_VISION = 0x10, // given in a vision
            FLAG_NO_FAINT_CHECKS = 0x80, // FAINT and its resistances are not checked
            FLAG_UNTIL_RESET = 0x100, // ends with CfObjectImplMove::onLeaveBattle
            FLAG_ANY_GIVER = 0x200, // for removeStatusEntry: from any giver
            FLAG_SHOW_IN_GROUP = 0x400, // shown although it belongs to a group
            FLAG_SILENT = 0x800, // nothing is shown
            FLAG_SELF_EVENT = 0x1000, // set by applySelfEvent, never tested
            FLAG_HIDE_FAILURE = 0x2000, // nothing is shown when it fails
            FLAG_SHORT_INTERVAL = 0x10000, // effect every 2 seconds in place of 5
            FLAG_FROM_SPIKE = 0x20000
        };

        u32 mGiverId;      // 0x00 object id of the actor that gave the status, 0 when shared by all
        // 0x04 what gave it: the arts of the move, or a number (a status id, 0 = nothing)
        union {
            CAttackParam* mSourceArts;
            u32 mSourceKey;
        };
        u32 mSource;       // 0x08 Source
        u16 mId;           // 0x0C row of the status list table
        s32 mValue;        // 0x10
        s16 mValue2;       // 0x14
        s16 mValue3;       // 0x16
        s16 mMaxValue;     // 0x18 limit of mValue, 0 = none
        s16 mRate;         // 0x1A percent chance
        f32 mTime;         // 0x1C whole duration in seconds
        f32 mTimeLeft;     // 0x20
        f32 mInterval;     // 0x24 seconds between two effects (poison, regeneration)
        f32 mIntervalLeft; // 0x28
        u16 mMoveSerial;   // 0x2C CActorMove::mSerial of the move that gave it
        u16 mGroup;        // 0x2E entries with the same number end together
        u32 mFlags;        // 0x30 Flag
    };
    // The statuses. A struct of its own: it is cleared in front of the gem effects, and copyStatusEntries copies it in
    // one piece.
    struct CBattleStateEntryList {
        CBattleStateEntryList() { memset(entries, 0, sizeof(entries)); }

        CBattleStateEntry entries[0x68];
    };

    // Size 0x15D4.
    class CBattleState {
    public:
        virtual CfObjectActor* getOwner();  //0x8 (base: null; actors return the container)
        virtual const CfObjectActor* getOwner() const;  //0xC
        virtual const char* getObjectName();  //0x10 (owner name pointer)
        virtual void enterStatusId(int val);  //0x14: status with default values and no time limit
        virtual void enterStatusEntry(CBattleStateEntry* entry);  //0x18: gives the status of entry
        virtual void addGemEntry(CBattleStateEntry* entry);  //0x1C: one status of a gem, entries 96..103
        virtual void clearStatusId(u32 id);  // 0x20
        virtual void removeStatusEntry(CBattleStateEntry* entry);  //0x24: ends the status of entry
        virtual void removeStatusAt(int index);  //0x28: ends the status at an index
        virtual void removeGroup(CBattleStateEntry* entry); //0x2C: ends all statuses with the same mGroup
        virtual void clearEntriesByMask(u32 mask); //0x30: clears the entries that have one of the flags
        virtual void clearGemEntry(u32 id); //0x34: the gem entry with this id
        virtual CBattleStateEntry* getStatusSlot(int index); //0x38: entry by index, behind getEntryByIndex
        virtual CBattleStateEntry* getBuffSlot(unsigned long index); //0x3C: name-guess: entries 0..31, the buffs
        virtual CBattleStateEntry* getDebuffSlot(unsigned long index); //0x40: name-guess: entries 32..63, the debuffs
        virtual CBattleStateEntry* getOtherSlot(int index); //0x44: entries 64..95, the held statuses and the rest
        virtual void notifyEntryUpdated(CBattleStateEntry* entry); //0x48: called for every entry that is new or was given again
        virtual void notifyEntryRemoved(CBattleStateEntry* entry = nullptr); //0x4C: called for every entry that is cleared
        virtual void UnkVirtualFunc19(); //0x50
        virtual CBattleStateEntry* getEntryByIndex(int index);  // 0x54: entry by index
        virtual cf::CBattleStateEntry* getBuffEntry(int index); //0x58: through getBuffSlot
        virtual cf::CBattleStateEntry* getDebuffEntry(int index); //0x5C: through getDebuffSlot
        virtual cf::CBattleStateEntry* getOtherEntry(int index); //0x60: through getOtherSlot
        virtual void copyStatusEntries(const CBattleStateEntryList* src);  // 0x64: copies all statuses
        virtual CBattleStateEntryList* getEntryArray();  // 0x68: the statuses
        virtual void setGemTable(const CBattleStateGemTable* table); //0x6C: statuses of the equipped gems (skill list table)
        virtual CBattleStateGemTable* getGemTable(); //0x70
        virtual CBattleStateGem* getGemRecord(unsigned long index);  // 0x74: gem effect by index
        virtual void clearGemEntries(); //0x78: all gem entries
        virtual void addAntiState(u32 flags); //0x7C: column anti_state
        virtual bool hasAntiState(u32 id); //0x80: whether anti_state covers this status id
        virtual void addResiState(u32 flags); //0x84: column resi_state
        virtual bool hasResiState(u32 id); //0x88: whether resi_state covers this status id

        CBattleState();

        bool isStatusActive(u32 id);
        int countStatusEntries(u32 id);
        CBattleStateEntry* findStatusEntry(u32 id);
        CBattleStateEntry* lookupStatusEntry(u32 id);
        CBattleStateEntry* findTopStatusEntry(u32 id);
        CBattleStateEntry* matchStatusEntry(u32 id, u32 giverId, u32 sourceKey, u32 source);
        bool hasStatusEntry(u32 id);

        u16 mAntiState;
        u16 mResiState;
        CBattleStateEntryList mStatus;     // +0x08..+0x1527
        // name-guess: ends the status whose id mHeldStatusId holds, if any.
        void clearHeldStatus() {
            if (mHeldStatusId != 0) {
                clearStatusId(mHeldStatusId);
            }
        }

        u32 mHeldStatusId;  // name-guess: the active held status (isHeldStatus)
        // name-guess: whether this is the active held status.
        bool isHeldStatusId(u32 id) const { return mHeldStatusId == id; }
        CBattleStateGemTable mGems;
        u32 mStatusBits[(0x15D4 - 0x15AC) / 4]; // one bit per active status id
    };
}

// Kinds of the statuses.
bool isBuffStatus(int id);
bool isHeldStatus(int id); // name-guess: a stance or aura, an actor has one at a time (mHeldStatusId)
bool isHealingStatus(u32 id, u32 healOnly);

inline cf::CBattleStateGem* cf::CBattleState::getGemRecord(unsigned long index) {
    return &this->mGems.entries[index];
}
inline cf::CBattleStateGemTable* cf::CBattleState::getGemTable() { return &this->mGems; }
inline cf::CBattleStateEntryList* cf::CBattleState::getEntryArray() { return &this->mStatus; }
inline void cf::CBattleState::copyStatusEntries(const cf::CBattleStateEntryList* src) {
    mStatus = *src;
}
inline cf::CBattleStateEntry* cf::CBattleState::getOtherEntry(int index) {
    return this->getOtherSlot(index);
}
inline cf::CBattleStateEntry* cf::CBattleState::getDebuffEntry(int index) {
    return this->getDebuffSlot(index);
}
inline cf::CBattleStateEntry* cf::CBattleState::getBuffEntry(int index) {
    return this->getBuffSlot(index);
}
inline cf::CBattleStateEntry* cf::CBattleState::getEntryByIndex(int index) {
    return this->getStatusSlot(index);
}

bool isDebuffStatus(int id);
bool isDebuffExceptDown(int id);
cf::Element getBuffElement(int id);
bool isElementAura(unsigned int id);

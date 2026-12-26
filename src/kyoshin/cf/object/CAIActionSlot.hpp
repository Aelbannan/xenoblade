#pragma once

#include <types.h>
#include <string.h>
#include "monolib/util/fixed_ring.hpp"

namespace cf {

class CAttackParam;

// An action of the battle AI, 0xE bytes: twelve bytes and the flags that the store functions set. It is cleared with
// memset.
struct CAIActionEntry {
    CAIActionEntry() {
        memset(this, 0, sizeof(CAIActionEntry));
    }

    // Set by CAIAction::storeEntry. The names are guesses from the use in CAIAction.cpp.
    u8 mSet;           // 0x00 action set (1..10) the entry belongs to
    u8 mTargetFilter;  // 0x01 TargetFilter: which of the candidates may be the target
    u8 mTarget;        // 0x02 TargetType: candidates for the target
    u8 mCheckFilter;   // 0x03 TargetFilter for the candidates of mCheckTarget: somebody has to pass it
    u8 mCheckTarget;   // 0x04 TargetType
    u8 mCond1;         // 0x05 two conditions on the target (distance, angle, level), 0 = none
    u8 mCondValue1;    // 0x06
    u8 mCond2;         // 0x07
    u8 mCondValue2;    // 0x08
    u8 mType;          // 0x09 ActionType
    u8 mRate;          // 0x0A chance in percent
    u16 flags;         // 0x0C EntryFlag

    // name-guess: bits of flags, named after their use.
    enum EntryFlag {
        AI_ACTION_FLAG_TIMED = 0x1, // its condition is a delay, it may be queued beside others
        AI_ACTION_FLAG_RETRIES = 0x2, // stays queued when it cannot be done yet
        AI_ACTION_FLAG_ONE_TRY = 0x4, // dropped when it cannot be done
        AI_ACTION_FLAG_PUT_IN_FRONT = 0x8, // by pushActionFront
        AI_ACTION_FLAG_CASTING = 0x20,
        AI_ACTION_FLAG_HAS_TARGET = 0x200,
        AI_ACTION_FLAG_TAKES_TARGET = 0x400, // the target of the action becomes the target of the actor
        AI_ACTION_FLAG_SLOT_GIVEN = 0x800, // mType counts the slots of the actor, not mIdx of the arts
        AI_ACTION_FLAG_VISION_TELL = 0x1000 // chosen in the turn that a vision gives (CVisionTell): no recast time
    };

    // name-guess: values of mCond1 and mCond2, named after the tests in CAIAction::judgeAction and findActionTarget.
    enum ConditionType {
        AI_ACTION_COND_ALLY_COUNT = 1, // the value of the condition is the number; _MIN: at least, _MAX: at most; without: exactly
        AI_ACTION_COND_ALLY_COUNT_MIN = 2,
        AI_ACTION_COND_ALLY_COUNT_MAX = 3,
        AI_ACTION_COND_OPPONENT_COUNT = 4, // living opponents
        AI_ACTION_COND_OPPONENT_COUNT_MIN = 5,
        AI_ACTION_COND_OPPONENT_COUNT_MAX = 6,
        AI_ACTION_COND_NOT_ATTACKED_YET = 7,
        AI_ACTION_COND_SET_SWITCHED = 9,
        AI_ACTION_COND_DELAY_SECONDS = 10, // wait of the action
        AI_ACTION_COND_DELAY_TENTHS = 11,
        AI_ACTION_COND_DELAY_SECONDS_2 = 12, // the same as DELAY_SECONDS here
        AI_ACTION_COND_DELAY_TENTHS_2 = 13,
        AI_ACTION_COND_ATTACK_DELAY = 14, // the wait of the attack
        AI_ACTION_COND_RING_MARKED = 15,
        AI_ACTION_COND_RING_NOT_MARKED = 16,
        AI_ACTION_COND_TARGET_IN_FRONT = 17, // within the value of the condition and in front of the owner
        AI_ACTION_COND_TARGET_AT_SIDE = 18,
        AI_ACTION_COND_TARGET_BEHIND = 19,
        AI_ACTION_COND_DISTANCE_MIN = 20,
        AI_ACTION_COND_DISTANCE_MAX = 21,
        AI_ACTION_COND_OWNER_IN_FRONT = 22, // the owner is in front of the target
        AI_ACTION_COND_OWNER_AT_SIDE = 23,
        AI_ACTION_COND_OWNER_BEHIND = 24,
        AI_ACTION_COND_NOT_OPEN_FRONT = 25, // getElemTolDir() has no bit for the front
        AI_ACTION_COND_NOT_OPEN_SIDE = 26,
        AI_ACTION_COND_NOT_OPEN_BACK = 27,
        AI_ACTION_COND_ARTS_0 = 28, // arts 0 can be used
        AI_ACTION_COND_ARTS_1 = 29,
        AI_ACTION_COND_ARTS_2 = 30,
        AI_ACTION_COND_ARTS_3 = 31,
        AI_ACTION_COND_ARTS_4 = 32,
        AI_ACTION_COND_ARTS_5 = 33,
        AI_ACTION_COND_ARTS_6 = 34,
        AI_ACTION_COND_ARTS_7 = 35,
        AI_ACTION_COND_ARTS_8 = 36,
        AI_ACTION_COND_ARTS_9 = 37,
        AI_ACTION_COND_ARTS_10 = 38,
        AI_ACTION_COND_ARTS_11 = 39,
        AI_ACTION_COND_ARTS_12 = 40,
        AI_ACTION_COND_ARTS_13 = 41,
        AI_ACTION_COND_ARTS_14 = 42,
        AI_ACTION_COND_ARTS_15 = 43,
        AI_ACTION_COND_ELEMENT_COUNT = 44, // elements that wait at CPcEffect07
        AI_ACTION_COND_ELEMENT_COUNT_MIN = 45,
        AI_ACTION_COND_ELEMENT_COUNT_MAX = 46,
        AI_ACTION_COND_WEATHER_1 = 47, // getWeather() is 1
        AI_ACTION_COND_WEATHER_2 = 48,
        AI_ACTION_COND_WEATHER_3 = 49,
        AI_ACTION_COND_WEATHER_4 = 50,
        AI_ACTION_COND_WEATHER_5 = 51,
        AI_ACTION_COND_WEATHER_6 = 52,
        AI_ACTION_COND_WEATHER_7 = 53,
        AI_ACTION_COND_WEATHER_8 = 54,
        AI_ACTION_COND_WEATHER_9 = 55,
        AI_ACTION_COND_WEATHER_10 = 56,
        AI_ACTION_COND_WEATHER_11 = 57,
        AI_ACTION_COND_WEATHER_12 = 58,
        AI_ACTION_COND_WEATHER_13 = 59,
        AI_ACTION_COND_TARGET_LEVEL_ABOVE_MIN = 60, // levels the target is above the owner
        AI_ACTION_COND_TARGET_LEVEL_ABOVE_MAX = 61,
        AI_ACTION_COND_WEAPON_TYPE = 62, // CtrlObjectParamEntry::getWeaponType()
        AI_ACTION_COND_ARMOUR_TYPE = 63, // column arm_type
        AI_ACTION_COND_PARTY_GAUGE_MIN = 64, // value times ten
        AI_ACTION_COND_PARTY_GAUGE_MAX = 65,
        AI_ACTION_COND_NO_ORDER = 66, // nobody gave a target
        AI_ACTION_COND_HAS_ORDER = 67,
        AI_ACTION_COND_ORDER_GIVEN = 68,
        AI_ACTION_COND_GROUP_COUNT = 69, // members of the enemy group
        AI_ACTION_COND_GROUP_COUNT_MIN = 70,
        AI_ACTION_COND_GROUP_COUNT_MAX = 71,
        AI_ACTION_COND_OWN_LEVEL_ABOVE_MIN = 72, // levels the owner is above the target
        AI_ACTION_COND_OWN_LEVEL_ABOVE_MAX = 73,
        AI_ACTION_COND_HEIGHT_MIN = 74, // difference of the heights
        AI_ACTION_COND_HEIGHT_MAX = 75,
        AI_ACTION_COND_TARGET_HAS_SPIKES = 76, // mActorFlags 0x40000
        AI_ACTION_COND_TARGET_NO_SPIKES = 77,
        AI_ACTION_COND_SPIKE_CUT_MIN = 78, // status SPIKE_CUT and skill effect together
        AI_ACTION_COND_SPIKE_CUT_MAX = 79
    };

    // name-guess: whom an action can be for, named after what findActionTarget and findCheckTarget do. Values of mTarget
    // and mCheckTarget.
    enum TargetType {
        AI_ACTION_TARGET_NONE = 0,
        AI_ACTION_TARGET_OPPONENTS = 1, // or the target that an order or TARGET_LOCK gives
        AI_ACTION_TARGET_SELF = 2,
        AI_ACTION_TARGET_LEADER = 4,
        AI_ACTION_TARGET_TARGET_OF_LEADER = 5,
        AI_ACTION_TARGET_DEFAULT = 6, // the target of an order or of the owner; without one the opponents
        AI_ACTION_TARGET_OWN_SIDE = 7,
        AI_ACTION_TARGET_OWN_SIDE_WITHOUT_SELF = 8,
        AI_ACTION_TARGET_WHOLE_OWN_SIDE = 9, // none of them may be turned down by the filter
        AI_ACTION_TARGET_ALL_OPPONENTS = 10, // as WHOLE_OWN_SIDE
        AI_ACTION_TARGET_TARGETS_OF_OWN_SIDE = 11,
        AI_ACTION_TARGET_ACTOR_OF_VISION = 12,
        AI_ACTION_TARGET_TARGET_OF_VISION = 13,
        AI_ACTION_TARGET_PC_1 = 14, // party member 1
        AI_ACTION_TARGET_PC_2 = 15,
        AI_ACTION_TARGET_PC_3 = 16,
        AI_ACTION_TARGET_PC_4 = 17,
        AI_ACTION_TARGET_PC_5 = 18,
        AI_ACTION_TARGET_PC_6 = 19,
        AI_ACTION_TARGET_PC_7 = 20,
        AI_ACTION_TARGET_PC_8 = 21,
        AI_ACTION_TARGET_OPPONENTS_NOT_HIT_YET = 34,
        AI_ACTION_TARGET_CHOSEN = 35, // the target that mTargetFilter left
        AI_ACTION_TARGET_TARGET_OF_CHOSEN = 36,
        AI_ACTION_TARGET_GIVEN = 37 // mTargetId of the slot is the target
    };

    // name-guess: which of them is taken, named after what selectTarget and findCheckTarget ask. Values of mTargetFilter and
    // mCheckFilter.
    enum TargetFilter {
        AI_ACTION_FILTER_NONE = 0,
        AI_ACTION_FILTER_MOST_HATED = 1, // by the hate of the owner
        AI_ACTION_FILTER_LEAST_HATED = 2,
        AI_ACTION_FILTER_HP_MIN_10 = 19, // at least 10 percent of the full HP
        AI_ACTION_FILTER_HP_MIN_20 = 20,
        AI_ACTION_FILTER_HP_MIN_30 = 21,
        AI_ACTION_FILTER_HP_MIN_40 = 22,
        AI_ACTION_FILTER_HP_MIN_50 = 23,
        AI_ACTION_FILTER_HP_MIN_60 = 24,
        AI_ACTION_FILTER_HP_MIN_70 = 25,
        AI_ACTION_FILTER_HP_MIN_80 = 26,
        AI_ACTION_FILTER_HP_MIN_90 = 27,
        AI_ACTION_FILTER_HP_BELOW_10 = 28, // and not defeated
        AI_ACTION_FILTER_HP_BELOW_20 = 29,
        AI_ACTION_FILTER_HP_BELOW_30 = 30,
        AI_ACTION_FILTER_HP_BELOW_40 = 31,
        AI_ACTION_FILTER_HP_BELOW_50 = 32,
        AI_ACTION_FILTER_HP_BELOW_60 = 33,
        AI_ACTION_FILTER_HP_BELOW_70 = 34,
        AI_ACTION_FILTER_HP_BELOW_80 = 35,
        AI_ACTION_FILTER_HP_BELOW_90 = 36,
        AI_ACTION_FILTER_HP_FULL = 37,
        AI_ACTION_FILTER_TP_MIN_10 = 38, // the same for TP
        AI_ACTION_FILTER_TP_MIN_20 = 39,
        AI_ACTION_FILTER_TP_MIN_30 = 40,
        AI_ACTION_FILTER_TP_MIN_40 = 41,
        AI_ACTION_FILTER_TP_MIN_50 = 42,
        AI_ACTION_FILTER_TP_MIN_60 = 43,
        AI_ACTION_FILTER_TP_MIN_70 = 44,
        AI_ACTION_FILTER_TP_MIN_80 = 45,
        AI_ACTION_FILTER_TP_MIN_90 = 46,
        AI_ACTION_FILTER_TP_BELOW_10 = 47,
        AI_ACTION_FILTER_TP_BELOW_20 = 48,
        AI_ACTION_FILTER_TP_BELOW_30 = 49,
        AI_ACTION_FILTER_TP_BELOW_40 = 50,
        AI_ACTION_FILTER_TP_BELOW_50 = 51,
        AI_ACTION_FILTER_TP_BELOW_60 = 52,
        AI_ACTION_FILTER_TP_BELOW_70 = 53,
        AI_ACTION_FILTER_TP_BELOW_80 = 54,
        AI_ACTION_FILTER_TP_BELOW_90 = 55,
        AI_ACTION_FILTER_TP_FULL = 56,
        AI_ACTION_FILTER_NEAREST = 57,
        AI_ACTION_FILTER_HIGHEST_HP_BELOW_20 = 59, // not defeated, the one with the most HP comes first
        AI_ACTION_FILTER_DEFEATED = 60, // the action of the defeat must be over
        AI_ACTION_FILTER_CASTS_TYPE_1 = 61, // casts an art of type 1
        AI_ACTION_FILTER_CASTS_TYPE_2 = 62,
        AI_ACTION_FILTER_CASTS_TYPE_3 = 63,
        AI_ACTION_FILTER_CASTS_TYPE_4 = 64,
        AI_ACTION_FILTER_CASTS_TYPE_5 = 65,
        AI_ACTION_FILTER_CASTS_TYPE_6 = 66,
        AI_ACTION_FILTER_CASTS_TYPE_7 = 67,
        AI_ACTION_FILTER_CASTS_TYPE_8 = 68,
        AI_ACTION_FILTER_CASTS_TYPE_9 = 69,
        AI_ACTION_FILTER_CASTS_TYPE_10 = 70,
        AI_ACTION_FILTER_CASTS = 71,
        AI_ACTION_FILTER_FAINT_OR_SLEEP = 72,
        AI_ACTION_FILTER_DOWN = 73,
        AI_ACTION_FILTER_DEBUFF = 74, // any of them
        AI_ACTION_FILTER_BUFF_FIRE = 75,
        AI_ACTION_FILTER_BUFF_WATER = 76,
        AI_ACTION_FILTER_BUFF_ELECTRIC = 77,
        AI_ACTION_FILTER_BUFF_ICE = 78,
        AI_ACTION_FILTER_BUFF_WIND = 79,
        AI_ACTION_FILTER_BUFF_EARTH = 80,
        AI_ACTION_FILTER_BUFF = 81,
        AI_ACTION_FILTER_DEBUFF_FIRE = 82,
        AI_ACTION_FILTER_DEBUFF_WATER = 83,
        AI_ACTION_FILTER_DEBUFF_ELECTRIC = 84,
        AI_ACTION_FILTER_DEBUFF_ICE = 85,
        AI_ACTION_FILTER_DEBUFF_WIND = 86,
        AI_ACTION_FILTER_DEBUFF_EARTH = 87,
        AI_ACTION_FILTER_DEBUFF_2 = 88, // the same as DEBUFF here
        AI_ACTION_FILTER_ARTS_GUARD = 89,
        AI_ACTION_FILTER_PIERCE_ARMOUR = 90,
        AI_ACTION_FILTER_EVADE = 91,
        AI_ACTION_FILTER_PLAY_DEAD = 94,
        AI_ACTION_FILTER_REGENERATION = 95,
        AI_ACTION_FILTER_HEAL_ON_HIT = 96,
        AI_ACTION_FILTER_BARRIER = 97,
        AI_ACTION_FILTER_CURE_DEBUFFS = 98,
        AI_ACTION_FILTER_STR_UP = 99,
        AI_ACTION_FILTER_STR_DOWN = 100,
        AI_ACTION_FILTER_AGI_UP = 101,
        AI_ACTION_FILTER_AGI_DOWN = 102,
        AI_ACTION_FILTER_ETH_UP = 103,
        AI_ACTION_FILTER_ETH_DOWN = 104,
        AI_ACTION_FILTER_MAX_HP_DOWN = 105,
        AI_ACTION_FILTER_PHYS_RESIST_UP = 106,
        AI_ACTION_FILTER_PHYS_RESIST_DOWN = 107,
        AI_ACTION_FILTER_ETHER_RESIST_UP = 108,
        AI_ACTION_FILTER_ETHER_RESIST_DOWN = 109,
        AI_ACTION_FILTER_SLEEP = 110,
        AI_ACTION_FILTER_SWAY = 111,
        AI_ACTION_FILTER_ARTS_SEAL = 112,
        AI_ACTION_FILTER_ATTACK_SPEED_DOWN = 116,
        AI_ACTION_FILTER_ATTACK_SPEED_UP = 117,
        AI_ACTION_FILTER_ACT_FAIL = 118,
        AI_ACTION_FILTER_MOVE_SPEED_DOWN = 119,
        AI_ACTION_FILTER_BIND = 120,
        AI_ACTION_FILTER_STATUS_8 = 121,
        AI_ACTION_FILTER_CAST_SLOW = 123,
        AI_ACTION_FILTER_RECAST_SLOW = 124,
        AI_ACTION_FILTER_CAST_FAST = 125,
        AI_ACTION_FILTER_RECAST_FAST = 126,
        AI_ACTION_FILTER_TARGET_LOCK = 127,
        AI_ACTION_FILTER_BREAK = 128,
        AI_ACTION_FILTER_NO_BUFF = 129,
        AI_ACTION_FILTER_NO_DEBUFF = 130,
        AI_ACTION_FILTER_LEVEL_UP = 131,
        AI_ACTION_FILTER_AIM_AT_ONE = 132,
        AI_ACTION_FILTER_NO_LEVEL_UP = 133,
        AI_ACTION_FILTER_NO_AIM_AT_ONE = 134,
        AI_ACTION_FILTER_HOLDS_STATUS = 135, // an aura or another status that costs TP
        AI_ACTION_FILTER_HOLDS_NO_STATUS = 136,
        AI_ACTION_FILTER_TENSION_ABOVE_NORMAL = 137,
        AI_ACTION_FILTER_TENSION_BELOW_NORMAL = 138,
        AI_ACTION_FILTER_UNTARGETED = 139, // no other actor aims at it
        AI_ACTION_FILTER_AIMS_AT_OWNER = 141,
        AI_ACTION_FILTER_AIMS_ELSEWHERE = 142, // an opponent that does not aim at the owner
        AI_ACTION_FILTER_PC_1 = 144, // mCheckFilter only, like FAMILY_x
        AI_ACTION_FILTER_PC_2 = 145,
        AI_ACTION_FILTER_PC_3 = 146,
        AI_ACTION_FILTER_PC_4 = 147,
        AI_ACTION_FILTER_PC_5 = 148,
        AI_ACTION_FILTER_PC_6 = 149,
        AI_ACTION_FILTER_PC_7 = 150,
        AI_ACTION_FILTER_PC_8 = 151,
        AI_ACTION_FILTER_FAMILY_1 = 152, // getFamily() of an enemy
        AI_ACTION_FILTER_FAMILY_2 = 153,
        AI_ACTION_FILTER_FAMILY_3 = 154,
        AI_ACTION_FILTER_FAMILY_4 = 155,
        AI_ACTION_FILTER_FAMILY_5 = 156,
        AI_ACTION_FILTER_FAMILY_6 = 157,
        AI_ACTION_FILTER_FAMILY_7 = 158,
        AI_ACTION_FILTER_FAMILY_8 = 159,
        AI_ACTION_FILTER_FAMILY_9 = 160,
        AI_ACTION_FILTER_FAMILY_10 = 161,
        AI_ACTION_FILTER_FAMILY_11 = 162,
        AI_ACTION_FILTER_FAMILY_12 = 163,
        AI_ACTION_FILTER_AIMS_AT_PC_1 = 164,
        AI_ACTION_FILTER_AIMS_AT_PC_2 = 165,
        AI_ACTION_FILTER_AIMS_AT_PC_3 = 166,
        AI_ACTION_FILTER_AIMS_AT_PC_4 = 167,
        AI_ACTION_FILTER_AIMS_AT_PC_5 = 168,
        AI_ACTION_FILTER_AIMS_AT_PC_6 = 169,
        AI_ACTION_FILTER_AIMS_AT_PC_7 = 170,
        AI_ACTION_FILTER_AIMS_AT_PC_8 = 171,
        AI_ACTION_FILTER_GUARD_STANCE = 172, // mTargetFilter only
        AI_ACTION_FILTER_TENSION_NORMAL = 173,
        AI_ACTION_FILTER_TENSION_VERY_HIGH = 174, // above TENSION_HIGH
        AI_ACTION_FILTER_TENSION_VERY_LOW = 175, // below TENSION_LOW
        AI_ACTION_FILTER_NO_AURA_SEAL = 176,
        AI_ACTION_FILTER_SPIKES_OFF = 177, // has a status SPIKE_x, which does not work now
        AI_ACTION_FILTER_SPIKES_ON = 178
    };

    // name-guess: what is done, named after CtrlAct.
    enum ActionType {
        AI_ACTION_NONE = 0,
        AI_ACTION_TYPE_1 = 1,
        AI_ACTION_ATTACK = 2, // the auto attack
        AI_ACTION_ATTACK_2 = 3, // the same but for CtrlAct, which goes by the shortest range of those that wait
        AI_ACTION_RANDOM_ARTS = 4,
        AI_ACTION_TALENT_ARTS_0 = 5,
        AI_ACTION_TALENT_ARTS_1 = 6,
        AI_ACTION_TALENT_ARTS_2 = 7,
        AI_ACTION_TALENT_ARTS_3 = 8,
        AI_ACTION_TALENT_ARTS_4 = 9,
        AI_ACTION_TALENT_ARTS_5 = 10,
        AI_ACTION_TALENT_ARTS_6 = 11,
        AI_ACTION_TALENT_ARTS_7 = 12,
        AI_ACTION_RANDOM_ATTACK_ARTS = 13, // one that hits (PHYSICAL or ETHER)
        AI_ACTION_RANDOM_READY_ATTACK_ARTS = 14, // and that has recovered
        AI_ACTION_TYPE_15 = 15,
        AI_ACTION_TYPE_16 = 16,
        AI_ACTION_ARTS_0 = 17,
        AI_ACTION_ARTS_1 = 18,
        AI_ACTION_ARTS_2 = 19,
        AI_ACTION_ARTS_3 = 20,
        AI_ACTION_ARTS_4 = 21,
        AI_ACTION_ARTS_5 = 22,
        AI_ACTION_ARTS_6 = 23,
        AI_ACTION_ARTS_7 = 24,
        AI_ACTION_ARTS_8 = 25,
        AI_ACTION_ARTS_9 = 26,
        AI_ACTION_ARTS_10 = 27,
        AI_ACTION_ARTS_11 = 28,
        AI_ACTION_ARTS_12 = 29,
        AI_ACTION_ARTS_13 = 30,
        AI_ACTION_ARTS_14 = 31,
        AI_ACTION_ARTS_15 = 32,
        AI_ACTION_CIRCLE = 39,
        AI_ACTION_BACK_OFF_5 = 40,
        AI_ACTION_BACK_OFF_10 = 41,
        AI_ACTION_BACK_OFF_15 = 42,
        AI_ACTION_BACK_OFF_20 = 43,
        AI_ACTION_BACK_OFF_25 = 44,
        AI_ACTION_APPROACH_0 = 45,
        AI_ACTION_APPROACH_5 = 46,
        AI_ACTION_APPROACH_10 = 47,
        AI_ACTION_PURSUE = 48,
        AI_ACTION_GO_BESIDE = 49,
        AI_ACTION_GO_BEHIND = 50,
        AI_ACTION_WARP_BEHIND = 51,
        AI_ACTION_STOP = 52,
        AI_ACTION_REVIVE = 53,
        AI_ACTION_WAKE = 54,
        AI_ACTION_HELP_UP = 55,
        AI_ACTION_VISION_TELL = 56,
        AI_ACTION_TYPE_58 = 58,
        AI_ACTION_ENCOURAGE = 59,
        AI_ACTION_TYPE_60 = 60,
        AI_ACTION_LEVEL_UP = 61, // gives itself the status
        AI_ACTION_AIM_AT_ONE = 62, // gives itself the status
        AI_ACTION_SET_1 = 63,
        AI_ACTION_SET_2 = 64,
        AI_ACTION_SET_3 = 65,
        AI_ACTION_SET_4 = 66,
        AI_ACTION_SET_5 = 67,
        AI_ACTION_SET_6 = 68,
        AI_ACTION_SET_7 = 69,
        AI_ACTION_SET_8 = 70,
        AI_ACTION_SET_9 = 71,
        AI_ACTION_SET_10 = 72,
        AI_ACTION_RESTART_RECAST_0 = 73,
        AI_ACTION_RESTART_RECAST_1 = 74,
        AI_ACTION_RESTART_RECAST_2 = 75,
        AI_ACTION_RESTART_RECAST_3 = 76,
        AI_ACTION_RESTART_RECAST_4 = 77,
        AI_ACTION_RESTART_RECAST_5 = 78,
        AI_ACTION_RESTART_RECAST_6 = 79,
        AI_ACTION_RESTART_RECAST_7 = 80,
        AI_ACTION_SEND_STOCK = 81, // CfPartyInfo::FLAG_STOCK for the group of the enemy
        AI_ACTION_START_CHAIN = 82, // chain attack of the enemies
        AI_ACTION_FOLLOW_LEADER = 83,
        AI_ACTION_COUNTER = 84,
        AI_ACTION_DOUBLE_ATTACK = 85,
        AI_ACTION_ATTACK_SLOT_0 = 86,
        AI_ACTION_ATTACK_SLOT_1 = 87,
        AI_ACTION_ATTACK_SLOT_2 = 88,
        AI_ACTION_OTHER_ARTS = 89, // a random one that is ready, but not mArtsSlot
        AI_ACTION_OTHER_ATTACK_ARTS = 90 // and that hits
    };

    // Whether both are the same action: mTargetFilter to mType are compared, mSet and mRate are not. Inlined into
    // CAIAction::pushActionBack.
    bool isSameAction(const CAIActionEntry& o) const {
        if (mTargetFilter != o.mTargetFilter)
            return false;
        if (mTarget != o.mTarget)
            return false;
        if (mCheckFilter != o.mCheckFilter)
            return false;
        if (mCheckTarget != o.mCheckTarget)
            return false;
        if (mCond1 != o.mCond1)
            return false;
        if (mCondValue1 != o.mCondValue1)
            return false;
        if (mCond2 != o.mCond2)
            return false;
        if (mCondValue2 != o.mCondValue2)
            return false;
        return mType == o.mType;
    }
};

// An action with its state, 0x20 bytes (in the queue, the current one and the copies of CVision).
struct CAIActionSlot {
    CAIActionSlot() {
        memset(this, 0, sizeof(CAIActionSlot));
    }

    // name-guess: why checkAction turned the action down (mReason). 7: getValue08() is negative.
    enum Reason {
        REASON_NONE = 0,
        REASON_DELAYED = 1, // mDelay is not over
        REASON_CASTING = 2,
        REASON_CANNOT_ACT = 3,
        REASON_TOO_FAR = 4, // or CArtsParam::isUsable says no
        REASON_NOT_IN_LINE = 5, // outside the attack angle, or something is in between
        REASON_NO_TARGET = 6,
        REASON_NO_TP = 8,
        REASON_NO_ARTS = 9, // the slot is empty
        REASON_STATUS = 10, // a status prevents it, or ACT_FAIL struck
        REASON_RECAST = 11,
        REASON_WRONG_STATE = 13,
        REASON_ARTS_FORBIDDEN = 14, // status NO_ARTS
        REASON_TALENT_ARTS_FORBIDDEN = 15
    };

    // name-guess. Asks for the action `type`, with its usual target unless the flags say that it has one.
    void setAction(u8 type, s16 artsSlot, u16 flags) {
        entry.mType = type;
        mArtsSlot = artsSlot;
        mDelay = 0.0f;
        entry.flags = flags;
        if (!(flags & CAIActionEntry::AI_ACTION_FLAG_HAS_TARGET)) {
            entry.mTarget = CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
        } else {
            entry.mTarget = CAIActionEntry::AI_ACTION_TARGET_GIVEN;
        }
    }

    // name-guess. Asks for the action `type` on the object `targetId`.
    void setActionOn(u32 targetId, u8 type, s16 artsSlot, u16 flags, f32 delay) {
        mTargetId = targetId;
        entry.mType = type;
        entry.mRate = 100;
        mArtsSlot = artsSlot;
        mDelay = delay;
        entry.flags = flags;
        entry.mTarget = CAIActionEntry::AI_ACTION_TARGET_GIVEN;
    }

    u32 mTargetId;            // 0x00
    CAIActionEntry entry; // 0x04 .. 0x11
    s16 mArtsSlot;            // 0x12
    f32 mDelay;            // 0x14
    CAttackParam* mArts;  // 0x18 selected arts record (judgeAction)
    s32 mReason;            // 0x1C
    // Reason that checkAction leaves in mReason. const: fetchAction reads it again for its test.
    s32 getReason() const { return mReason; }
};

typedef mtl::fixed_ring<CAIActionSlot, 16> CAIActionSlotQueue;

} // namespace cf

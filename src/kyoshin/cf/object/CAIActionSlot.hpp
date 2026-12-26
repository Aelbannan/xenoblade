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
    u8 mTargetFilter;  // 0x01 QueryKey: which of the candidates may be the target
    u8 mTarget;        // 0x02 TargetType: candidates for the target
    u8 mCheckFilter;   // 0x03 FilterKey, applied to the candidates of mCheckTarget
    u8 mCheckTarget;   // 0x04 CandidateSet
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
        AI_ACTION_FLAG_PUT_IN_FRONT = 0x8, // by ringPrepend
        AI_ACTION_FLAG_CASTING = 0x20,
        AI_ACTION_FLAG_HAS_TARGET = 0x200,
        AI_ACTION_FLAG_TAKES_TARGET = 0x400, // the target of the action becomes the target of the actor
        AI_ACTION_FLAG_SLOT_GIVEN = 0x800, // mType counts the slots of the actor, not mIdx of the arts
        AI_ACTION_FLAG_BY_CHAIN = 0x1000 // chosen in a chain attack: no recast time
    };

    // name-guess: values of mCond1 and mCond2, named after the tests in CAIAction::judgeAction and targetQuery.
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

    enum TargetType {
        AI_ACTION_TARGET_NONE = 0,
        AI_ACTION_TARGET_OWN_SIDE = 1,
        AI_ACTION_TARGET_ENEMY = 2,
        AI_ACTION_TARGET_ENUM16 = 4,
        AI_ACTION_TARGET_ENUM16_FIRST = 5,
        AI_ACTION_TARGET_DEFAULT = 6,
        AI_ACTION_TARGET_PARTY_A = 7,
        AI_ACTION_TARGET_ALLIES_EXCEPT_SELF = 8,
        AI_ACTION_TARGET_PARTY_B = 9,
        AI_ACTION_TARGET_OWN_SIDE_FALLBACK = 10,
        AI_ACTION_TARGET_SIDE = 11,
        AI_ACTION_TARGET_VISION_A = 12,
        AI_ACTION_TARGET_VISION_B = 13,
        AI_ACTION_TARGET_NODE_TAG_FIRST = 14,
        AI_ACTION_TARGET_NODE_TAG_LAST = 21,
        AI_ACTION_TARGET_FILTER_STATUS = 34,
        AI_ACTION_TARGET_PASSTHROUGH = 37
    };

    enum CandidateSet {
        AI_ACTION_CANDIDATE_0 = 0,
        AI_ACTION_CANDIDATE_1 = 1,
        AI_ACTION_CANDIDATE_2 = 2,
        AI_ACTION_CANDIDATE_4 = 4,
        AI_ACTION_CANDIDATE_5 = 5,
        AI_ACTION_CANDIDATE_6 = 6,
        AI_ACTION_CANDIDATE_7 = 7,
        AI_ACTION_CANDIDATE_8 = 8,
        AI_ACTION_CANDIDATE_9 = 9,
        AI_ACTION_CANDIDATE_10 = 10,
        AI_ACTION_CANDIDATE_11 = 11,
        AI_ACTION_CANDIDATE_12 = 12,
        AI_ACTION_CANDIDATE_13 = 13,
        AI_ACTION_CANDIDATE_14 = 14,
        AI_ACTION_CANDIDATE_15 = 15,
        AI_ACTION_CANDIDATE_16 = 16,
        AI_ACTION_CANDIDATE_17 = 17,
        AI_ACTION_CANDIDATE_18 = 18,
        AI_ACTION_CANDIDATE_19 = 19,
        AI_ACTION_CANDIDATE_20 = 20,
        AI_ACTION_CANDIDATE_21 = 21,
        AI_ACTION_CANDIDATE_34 = 34,
        AI_ACTION_CANDIDATE_35 = 35,
        AI_ACTION_CANDIDATE_36 = 36
    };

    enum FilterKey {
        AI_ACTION_FILTER_0 = 0,
        AI_ACTION_FILTER_1 = 1,
        AI_ACTION_FILTER_2 = 2,
        AI_ACTION_FILTER_19 = 19,
        AI_ACTION_FILTER_20 = 20,
        AI_ACTION_FILTER_21 = 21,
        AI_ACTION_FILTER_22 = 22,
        AI_ACTION_FILTER_23 = 23,
        AI_ACTION_FILTER_24 = 24,
        AI_ACTION_FILTER_25 = 25,
        AI_ACTION_FILTER_26 = 26,
        AI_ACTION_FILTER_27 = 27,
        AI_ACTION_FILTER_28 = 28,
        AI_ACTION_FILTER_29 = 29,
        AI_ACTION_FILTER_30 = 30,
        AI_ACTION_FILTER_31 = 31,
        AI_ACTION_FILTER_32 = 32,
        AI_ACTION_FILTER_33 = 33,
        AI_ACTION_FILTER_34 = 34,
        AI_ACTION_FILTER_35 = 35,
        AI_ACTION_FILTER_36 = 36,
        AI_ACTION_FILTER_37 = 37,
        AI_ACTION_FILTER_38 = 38,
        AI_ACTION_FILTER_39 = 39,
        AI_ACTION_FILTER_40 = 40,
        AI_ACTION_FILTER_41 = 41,
        AI_ACTION_FILTER_42 = 42,
        AI_ACTION_FILTER_43 = 43,
        AI_ACTION_FILTER_44 = 44,
        AI_ACTION_FILTER_45 = 45,
        AI_ACTION_FILTER_46 = 46,
        AI_ACTION_FILTER_47 = 47,
        AI_ACTION_FILTER_48 = 48,
        AI_ACTION_FILTER_49 = 49,
        AI_ACTION_FILTER_50 = 50,
        AI_ACTION_FILTER_51 = 51,
        AI_ACTION_FILTER_52 = 52,
        AI_ACTION_FILTER_53 = 53,
        AI_ACTION_FILTER_54 = 54,
        AI_ACTION_FILTER_55 = 55,
        AI_ACTION_FILTER_56 = 56,
        AI_ACTION_FILTER_57 = 57,
        AI_ACTION_FILTER_59 = 59,
        AI_ACTION_FILTER_60 = 60,
        AI_ACTION_FILTER_61 = 61,
        AI_ACTION_FILTER_62 = 62,
        AI_ACTION_FILTER_63 = 63,
        AI_ACTION_FILTER_64 = 64,
        AI_ACTION_FILTER_65 = 65,
        AI_ACTION_FILTER_66 = 66,
        AI_ACTION_FILTER_67 = 67,
        AI_ACTION_FILTER_68 = 68,
        AI_ACTION_FILTER_69 = 69,
        AI_ACTION_FILTER_70 = 70,
        AI_ACTION_FILTER_71 = 71,
        AI_ACTION_FILTER_72 = 72,
        AI_ACTION_FILTER_73 = 73,
        AI_ACTION_FILTER_74 = 74,
        AI_ACTION_FILTER_75 = 75,
        AI_ACTION_FILTER_76 = 76,
        AI_ACTION_FILTER_77 = 77,
        AI_ACTION_FILTER_78 = 78,
        AI_ACTION_FILTER_79 = 79,
        AI_ACTION_FILTER_80 = 80,
        AI_ACTION_FILTER_81 = 81,
        AI_ACTION_FILTER_82 = 82,
        AI_ACTION_FILTER_83 = 83,
        AI_ACTION_FILTER_84 = 84,
        AI_ACTION_FILTER_85 = 85,
        AI_ACTION_FILTER_86 = 86,
        AI_ACTION_FILTER_87 = 87,
        AI_ACTION_FILTER_88 = 88,
        AI_ACTION_FILTER_89 = 89,
        AI_ACTION_FILTER_90 = 90,
        AI_ACTION_FILTER_91 = 91,
        AI_ACTION_FILTER_94 = 94,
        AI_ACTION_FILTER_95 = 95,
        AI_ACTION_FILTER_96 = 96,
        AI_ACTION_FILTER_97 = 97,
        AI_ACTION_FILTER_98 = 98,
        AI_ACTION_FILTER_99 = 99,
        AI_ACTION_FILTER_100 = 100,
        AI_ACTION_FILTER_101 = 101,
        AI_ACTION_FILTER_102 = 102,
        AI_ACTION_FILTER_103 = 103,
        AI_ACTION_FILTER_104 = 104,
        AI_ACTION_FILTER_105 = 105,
        AI_ACTION_FILTER_106 = 106,
        AI_ACTION_FILTER_107 = 107,
        AI_ACTION_FILTER_108 = 108,
        AI_ACTION_FILTER_109 = 109,
        AI_ACTION_FILTER_110 = 110,
        AI_ACTION_FILTER_111 = 111,
        AI_ACTION_FILTER_112 = 112,
        AI_ACTION_FILTER_116 = 116,
        AI_ACTION_FILTER_117 = 117,
        AI_ACTION_FILTER_118 = 118,
        AI_ACTION_FILTER_119 = 119,
        AI_ACTION_FILTER_120 = 120,
        AI_ACTION_FILTER_121 = 121,
        AI_ACTION_FILTER_123 = 123,
        AI_ACTION_FILTER_124 = 124,
        AI_ACTION_FILTER_125 = 125,
        AI_ACTION_FILTER_126 = 126,
        AI_ACTION_FILTER_127 = 127,
        AI_ACTION_FILTER_128 = 128,
        AI_ACTION_FILTER_129 = 129,
        AI_ACTION_FILTER_130 = 130,
        AI_ACTION_FILTER_131 = 131,
        AI_ACTION_FILTER_132 = 132,
        AI_ACTION_FILTER_133 = 133,
        AI_ACTION_FILTER_134 = 134,
        AI_ACTION_FILTER_135 = 135,
        AI_ACTION_FILTER_136 = 136,
        AI_ACTION_FILTER_137 = 137,
        AI_ACTION_FILTER_138 = 138,
        AI_ACTION_FILTER_139 = 139,
        AI_ACTION_FILTER_141 = 141,
        AI_ACTION_FILTER_142 = 142,
        AI_ACTION_FILTER_144 = 144,
        AI_ACTION_FILTER_145 = 145,
        AI_ACTION_FILTER_146 = 146,
        AI_ACTION_FILTER_147 = 147,
        AI_ACTION_FILTER_148 = 148,
        AI_ACTION_FILTER_149 = 149,
        AI_ACTION_FILTER_150 = 150,
        AI_ACTION_FILTER_151 = 151,
        AI_ACTION_FILTER_152 = 152,
        AI_ACTION_FILTER_153 = 153,
        AI_ACTION_FILTER_154 = 154,
        AI_ACTION_FILTER_155 = 155,
        AI_ACTION_FILTER_156 = 156,
        AI_ACTION_FILTER_157 = 157,
        AI_ACTION_FILTER_158 = 158,
        AI_ACTION_FILTER_159 = 159,
        AI_ACTION_FILTER_160 = 160,
        AI_ACTION_FILTER_161 = 161,
        AI_ACTION_FILTER_162 = 162,
        AI_ACTION_FILTER_163 = 163,
        AI_ACTION_FILTER_164 = 164,
        AI_ACTION_FILTER_165 = 165,
        AI_ACTION_FILTER_166 = 166,
        AI_ACTION_FILTER_167 = 167,
        AI_ACTION_FILTER_168 = 168,
        AI_ACTION_FILTER_169 = 169,
        AI_ACTION_FILTER_170 = 170,
        AI_ACTION_FILTER_171 = 171,
        AI_ACTION_FILTER_173 = 173,
        AI_ACTION_FILTER_174 = 174,
        AI_ACTION_FILTER_175 = 175,
        AI_ACTION_FILTER_176 = 176,
        AI_ACTION_FILTER_177 = 177,
        AI_ACTION_FILTER_178 = 178
    };

    enum QueryKey {
        AI_ACTION_QUERY_0 = 0,
        AI_ACTION_QUERY_1 = 1,
        AI_ACTION_QUERY_2 = 2,
        AI_ACTION_QUERY_19 = 19,
        AI_ACTION_QUERY_20 = 20,
        AI_ACTION_QUERY_21 = 21,
        AI_ACTION_QUERY_22 = 22,
        AI_ACTION_QUERY_23 = 23,
        AI_ACTION_QUERY_24 = 24,
        AI_ACTION_QUERY_25 = 25,
        AI_ACTION_QUERY_26 = 26,
        AI_ACTION_QUERY_27 = 27,
        AI_ACTION_QUERY_28 = 28,
        AI_ACTION_QUERY_29 = 29,
        AI_ACTION_QUERY_30 = 30,
        AI_ACTION_QUERY_31 = 31,
        AI_ACTION_QUERY_32 = 32,
        AI_ACTION_QUERY_33 = 33,
        AI_ACTION_QUERY_34 = 34,
        AI_ACTION_QUERY_35 = 35,
        AI_ACTION_QUERY_36 = 36,
        AI_ACTION_QUERY_37 = 37,
        AI_ACTION_QUERY_38 = 38,
        AI_ACTION_QUERY_39 = 39,
        AI_ACTION_QUERY_40 = 40,
        AI_ACTION_QUERY_41 = 41,
        AI_ACTION_QUERY_42 = 42,
        AI_ACTION_QUERY_43 = 43,
        AI_ACTION_QUERY_44 = 44,
        AI_ACTION_QUERY_45 = 45,
        AI_ACTION_QUERY_46 = 46,
        AI_ACTION_QUERY_47 = 47,
        AI_ACTION_QUERY_48 = 48,
        AI_ACTION_QUERY_49 = 49,
        AI_ACTION_QUERY_50 = 50,
        AI_ACTION_QUERY_51 = 51,
        AI_ACTION_QUERY_52 = 52,
        AI_ACTION_QUERY_53 = 53,
        AI_ACTION_QUERY_54 = 54,
        AI_ACTION_QUERY_55 = 55,
        AI_ACTION_QUERY_56 = 56,
        AI_ACTION_QUERY_57 = 57,
        AI_ACTION_QUERY_59 = 59,
        AI_ACTION_QUERY_60 = 60,
        AI_ACTION_QUERY_61 = 61,
        AI_ACTION_QUERY_62 = 62,
        AI_ACTION_QUERY_63 = 63,
        AI_ACTION_QUERY_64 = 64,
        AI_ACTION_QUERY_65 = 65,
        AI_ACTION_QUERY_66 = 66,
        AI_ACTION_QUERY_67 = 67,
        AI_ACTION_QUERY_68 = 68,
        AI_ACTION_QUERY_69 = 69,
        AI_ACTION_QUERY_70 = 70,
        AI_ACTION_QUERY_71 = 71,
        AI_ACTION_QUERY_72 = 72,
        AI_ACTION_QUERY_73 = 73,
        AI_ACTION_QUERY_74 = 74,
        AI_ACTION_QUERY_75 = 75,
        AI_ACTION_QUERY_76 = 76,
        AI_ACTION_QUERY_77 = 77,
        AI_ACTION_QUERY_78 = 78,
        AI_ACTION_QUERY_79 = 79,
        AI_ACTION_QUERY_80 = 80,
        AI_ACTION_QUERY_81 = 81,
        AI_ACTION_QUERY_82 = 82,
        AI_ACTION_QUERY_83 = 83,
        AI_ACTION_QUERY_84 = 84,
        AI_ACTION_QUERY_85 = 85,
        AI_ACTION_QUERY_86 = 86,
        AI_ACTION_QUERY_87 = 87,
        AI_ACTION_QUERY_88 = 88,
        AI_ACTION_QUERY_89 = 89,
        AI_ACTION_QUERY_90 = 90,
        AI_ACTION_QUERY_91 = 91,
        AI_ACTION_QUERY_94 = 94,
        AI_ACTION_QUERY_95 = 95,
        AI_ACTION_QUERY_96 = 96,
        AI_ACTION_QUERY_97 = 97,
        AI_ACTION_QUERY_98 = 98,
        AI_ACTION_QUERY_99 = 99,
        AI_ACTION_QUERY_100 = 100,
        AI_ACTION_QUERY_101 = 101,
        AI_ACTION_QUERY_102 = 102,
        AI_ACTION_QUERY_103 = 103,
        AI_ACTION_QUERY_104 = 104,
        AI_ACTION_QUERY_105 = 105,
        AI_ACTION_QUERY_106 = 106,
        AI_ACTION_QUERY_107 = 107,
        AI_ACTION_QUERY_108 = 108,
        AI_ACTION_QUERY_109 = 109,
        AI_ACTION_QUERY_110 = 110,
        AI_ACTION_QUERY_111 = 111,
        AI_ACTION_QUERY_112 = 112,
        AI_ACTION_QUERY_116 = 116,
        AI_ACTION_QUERY_117 = 117,
        AI_ACTION_QUERY_118 = 118,
        AI_ACTION_QUERY_119 = 119,
        AI_ACTION_QUERY_120 = 120,
        AI_ACTION_QUERY_121 = 121,
        AI_ACTION_QUERY_123 = 123,
        AI_ACTION_QUERY_124 = 124,
        AI_ACTION_QUERY_125 = 125,
        AI_ACTION_QUERY_126 = 126,
        AI_ACTION_QUERY_127 = 127,
        AI_ACTION_QUERY_128 = 128,
        AI_ACTION_QUERY_129 = 129,
        AI_ACTION_QUERY_130 = 130,
        AI_ACTION_QUERY_131 = 131,
        AI_ACTION_QUERY_132 = 132,
        AI_ACTION_QUERY_133 = 133,
        AI_ACTION_QUERY_134 = 134,
        AI_ACTION_QUERY_135 = 135,
        AI_ACTION_QUERY_136 = 136,
        AI_ACTION_QUERY_137 = 137,
        AI_ACTION_QUERY_138 = 138,
        AI_ACTION_QUERY_139 = 139,
        AI_ACTION_QUERY_141 = 141,
        AI_ACTION_QUERY_142 = 142,
        AI_ACTION_QUERY_164 = 164,
        AI_ACTION_QUERY_165 = 165,
        AI_ACTION_QUERY_166 = 166,
        AI_ACTION_QUERY_167 = 167,
        AI_ACTION_QUERY_168 = 168,
        AI_ACTION_QUERY_169 = 169,
        AI_ACTION_QUERY_170 = 170,
        AI_ACTION_QUERY_171 = 171,
        AI_ACTION_QUERY_172 = 172,
        AI_ACTION_QUERY_173 = 173,
        AI_ACTION_QUERY_174 = 174,
        AI_ACTION_QUERY_175 = 175,
        AI_ACTION_QUERY_176 = 176,
        AI_ACTION_QUERY_177 = 177,
        AI_ACTION_QUERY_178 = 178
    };

    enum ActionType {
        AI_ACTION_NONE = 0,
        AI_ACTION_TYPE_1 = 1,
        AI_ACTION_TYPE_2 = 2,
        AI_ACTION_TYPE_3 = 3,
        AI_ACTION_RANDOM_ARTS = 4,
        AI_ACTION_TALENT_ARTS_0 = 5,
        AI_ACTION_TALENT_ARTS_1 = 6,
        AI_ACTION_TALENT_ARTS_2 = 7,
        AI_ACTION_TALENT_ARTS_3 = 8,
        AI_ACTION_TALENT_ARTS_4 = 9,
        AI_ACTION_TALENT_ARTS_5 = 10,
        AI_ACTION_TALENT_ARTS_6 = 11,
        AI_ACTION_TALENT_ARTS_7 = 12,
        AI_ACTION_TYPE_13 = 13,
        AI_ACTION_TYPE_14 = 14,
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
        AI_ACTION_TYPE_53 = 53,
        AI_ACTION_TYPE_54 = 54,
        AI_ACTION_TYPE_55 = 55,
        AI_ACTION_TYPE_56 = 56,
        AI_ACTION_TYPE_58 = 58,
        AI_ACTION_TYPE_59 = 59,
        AI_ACTION_TYPE_60 = 60,
        AI_ACTION_TYPE_61 = 61,
        AI_ACTION_TYPE_62 = 62,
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
        AI_ACTION_TYPE_81 = 81,
        AI_ACTION_TYPE_82 = 82,
        AI_ACTION_FOLLOW_LEADER = 83,
        AI_ACTION_TYPE_84 = 84,
        AI_ACTION_TYPE_85 = 85,
        AI_ACTION_ATTACK_SLOT_0 = 86,
        AI_ACTION_ATTACK_SLOT_1 = 87,
        AI_ACTION_ATTACK_SLOT_2 = 88,
        AI_ACTION_TYPE_89 = 89,
        AI_ACTION_TYPE_90 = 90
    };

    // Whether both are the same action: mTargetFilter to mType are compared, mSet and mRate are not. Inlined into
    // CAIAction::ringAppend.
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

// An action with its state, 0x20 bytes (slots, trailer and export buffer).
struct CAIActionSlot {
    CAIActionSlot() {
        memset(this, 0, sizeof(CAIActionSlot));
    }

    // name-guess: why tagDispatch turned the action down (mReason). 7: getValue08() is negative.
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
            entry.mTarget = CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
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
        entry.mTarget = CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
    }

    u32 mTargetId;            // 0x00
    CAIActionEntry entry; // 0x04 .. 0x11
    s16 mArtsSlot;            // 0x12
    f32 mDelay;            // 0x14
    CAttackParam* mArts;  // 0x18 selected arts record (judgeAction)
    s32 mReason;            // 0x1C
    // Reason that tagDispatch leaves in mReason. const: fetchAction reads it again for its test.
    s32 getReason() const { return mReason; }
};

typedef mtl::fixed_ring<CAIActionSlot, 16> CAIActionSlotQueue;

} // namespace cf

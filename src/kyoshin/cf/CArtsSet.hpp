#pragma once

#include <types.h>
#include <cstring>
#include "monolib/util/FixStr.hpp"

namespace cf {
    class CfObjectActor;
    struct CtrlObjectParamArtsState;

    // Values of an art.
    class CAttackParam {
    public:
        ml::FixStr<32> mName; // 0x00 (mLength at 0x20)
        // 0x24..0x77 are the columns of the BDAT arts tables (pc_arts, ene_arts, ene_atk) under their
        // column names; CtrlObjectParam.cpp and CfObjectEne.cpp load them.
        const char* mHelp;  // 0x24 "help"
        u16 mArtsId;        // 0x28 row number
        u8 mLevel;          // 0x2A "lv"
        u8 unk2B;
        float mCast;        // 0x2C "cast"
        float mRecast;      // 0x30 "recast"
        s16 mTp;            // 0x34 "tp"
        s16 mDex;           // 0x36 "dex"
        s16 mRate[2];       // 0x38 "rate1", "rate2"
        u16 mAtkType;       // 0x3C "atk_type"
        u8 mChainType;      // 0x3E "chain_type"
        u16 mElem;          // 0x40 "elem"
        u8 mArtsType;       // 0x42 "arts_type"
        u8 mDmgType;        // 0x43 "dmg_type"
        u8 mDmgTime;        // 0x44 "dmg_time"
        u16 mHate;          // 0x46 "hate"
        u16 mStType;        // 0x48 "st_type"
        s16 mStVal;         // 0x4A "st_val"
        s16 mStVal2;        // 0x4C "st_val2"
        float mStTime;      // 0x50 "st_time"
        float mStInterval;  // 0x54 "st_itv"
        u16 mKbType;        // 0x58 "kb_type"
        u16 mKbLevel;       // 0x5A "kb_lv"
        u16 mTargetType;    // 0x5C "tgt", ArtsTarget
        u16 mRangeType;     // 0x5E "range_type"
        float mRange;       // 0x60 "range"
        u16 mRangeVal;      // 0x64 "range_val"
        u8 mSpCond;         // 0x66 "sp_cnd"
        u8 mSpProc;         // 0x67 "sp_proc"
        s16 mSpVal1;        // 0x68 "sp_val1"
        s16 mSpVal2;        // 0x6A "sp_val2"
        u8 mGrow[5];        // 0x6C growth per level: "grow_powl", "grow_powh", "grow_st_time", "grow_st_val", "glow_recast"
        u16 mIcon;          // 0x72 "icon"
        u16 mIconBase;      // 0x74 "icon_base"
        u8 mActIdx;         // 0x76 "act_idx"
        u8 mIdx;            // 0x77 "idx"
        u32 mFlags;         // 0x78 ArtsFlag
        float mCastLeft;    // 0x7C seconds until the cast ends (CActorParam::updateRecasts)
        float mRecastLeft;  // 0x80 seconds until the art is ready again

        // name-guess: mAtkType, how the art works.
        enum AtkType {
            ARTS_ATK_TYPE_NONE = 0,
            ARTS_ATK_TYPE_PHYSICAL = 1,
            ARTS_ATK_TYPE_ETHER = 2,
            ARTS_ATK_TYPE_EFFECT = 3, // no blow: heals or gives a status
            ARTS_ATK_TYPE_AURA = 4, // Melia calls an element
            ARTS_ATK_TYPE_AURA_PHYSICAL = 5, // with a blow
            ARTS_ATK_TYPE_AURA_ETHER = 6
        };

        enum RangeType {
            ARTS_RANGE_TYPE_NORMAL = 0,
            ARTS_RANGE_TYPE_CONE = 1,
            ARTS_RANGE_TYPE_CONE_REVERSE = 2,
            ARTS_RANGE_TYPE_DUAL_CONE = 3,
            ARTS_RANGE_TYPE_RANGE = 4,
            ARTS_RANGE_TYPE_SWEEP = 5,
            ARTS_RANGE_TYPE_TARGET_RANGE = 6,
            ARTS_RANGE_TYPE_ENUM_ONLY = 7
        };

        // name-guess: mSpCond, when the special effect takes place.
        enum SpCond {
            ARTS_COND_NONE = 0,
            ARTS_COND_FRONT = 1,
            ARTS_COND_SIDE = 2,
            ARTS_COND_BACK = 3,
            ARTS_COND_COMBO = 4, // the user has the status of START_COMBO
            ARTS_COND_TARGET_DOWN = 5,
            ARTS_COND_TARGET_FAINT = 6,
            ARTS_COND_TARGET_AIMS_AT_USER = 7,
            ARTS_COND_KILLS = 8, // the damage is enough to defeat the target
            ARTS_COND_TARGET_ARMOURED = 9,
            ARTS_COND_TARGET_FAMILY_3 = 10,
            ARTS_COND_WEATHER_1 = 11,
            ARTS_COND_WEATHER_2 = 12,
            ARTS_COND_WEATHER_3 = 13,
            ARTS_COND_WEATHER_4 = 14,
            ARTS_COND_WEATHER_5 = 15,
            ARTS_COND_WEATHER_6 = 16,
            ARTS_COND_WEATHER_7 = 17,
            ARTS_COND_WEATHER_8 = 18,
            ARTS_COND_WEATHER_9 = 19,
            ARTS_COND_WEATHER_10 = 20,
            ARTS_COND_WEATHER_11 = 21,
            ARTS_COND_WEATHER_12 = 22,
            ARTS_COND_WEATHER_13 = 23,
            ARTS_COND_TARGET_LOW_HP = 24, // below 15 percent
            ARTS_COND_SIDE_ARMOURED = 25 // SIDE and TARGET_ARMOURED
        };

        // name-guess: mSpProc, the special effect.
        enum SpProc {
            ARTS_PROC_NONE = 0,
            ARTS_PROC_STATUS = 1, // the status mSpVal1
            ARTS_PROC_TP = 2,
            ARTS_PROC_POWER = 3,
            ARTS_PROC_LOSE_HP = 5,
            ARTS_PROC_INSTANT_DEATH = 6,
            ARTS_PROC_DOWN = 7,
            ARTS_PROC_FAINT = 8,
            ARTS_PROC_STATUS_TIME = 9, // mStType lasts longer
            ARTS_PROC_START_COMBO = 10,
            ARTS_PROC_DOWN_OTHERS = 11, // all enemies but the target
            ARTS_PROC_TENSION = 12,
            ARTS_PROC_DOWN_3_SECONDS = 13
        };

        // name-guess: mTargetType, seen from the user.
        enum ArtsTarget {
            ARTS_TARGET_ENEMY = 1,
            ARTS_TARGET_SELF = 2,
            ARTS_TARGET_ALLY = 3,
            ARTS_TARGET_FALLEN_ALLY = 4,
            ARTS_TARGET_OTHER_ALLIES = 11 // all but the user
        };

        // name-guess: bits of mFlags (bdat "flag"), named after their use.
        enum ArtsFlag {
            ARTS_FLAG_ALWAYS_CRITICAL = 0x2,
            ARTS_FLAG_CRITICAL_ON_FLYING = 0x4, // better chance on a target that flies
            ARTS_FLAG_ALWAYS_HITS = 0x8,
            ARTS_FLAG_CRITICAL_BY_TP = 0x10, // half of the TP is added to the chance
            ARTS_FLAG_GIVES_LEVEL_TP = 0x20, // TP as high as the level of the art
            ARTS_FLAG_NEEDS_TP = 0x40, // at least 10
            ARTS_FLAG_USES_AGILITY = 0x80, // strength and agility count half each
            ARTS_FLAG_HIT_EFFECT_2 = 0x100, // column of sElementEffectTable
            ARTS_FLAG_HIT_EFFECT_3 = 0x200,
            ARTS_FLAG_STATUS_ON_SELF = 0x400, // mStType goes to the user
            ARTS_FLAG_PROC_ON_SELF = 0x800, // the effect of mSpProc goes to the user
            ARTS_FLAG_ALWAYS_FORESEEN = 0x1000, // starts a vision without the damage test
            ARTS_FLAG_LAST_HIT_ONLY = 0x2000, // effects only with hit number mDmgTime
            ARTS_FLAG_MONADO = 0x4000, // art of the Monado: not sealed, gives no TP
            ARTS_FLAG_FATAL_VISION = 0x8000, // the vision shows 99999 damage
            ARTS_FLAG_NEEDS_SIGHT = 0x10000, // targets behind a wall are left out
            ARTS_FLAG_HIT_SOUND_A = 0x1000000, // name-guess: a hit sounds different on armour
            ARTS_FLAG_HIT_SOUND_B = 0x2000000, // it does not
            ARTS_FLAG_IS_ARTS = 0x40000000, // set by the code: an art, not the auto attack
            ARTS_FLAG_TALENT = 0x80000000 // set by the code: ArtsType 1
        };

        // name-guess: reasons against the use of an art: the result of checkUse; in its argument the tests to leave out.
        enum UseFlag {
            USE_NO_ARTS = 0x1,
            USE_RECAST = 0x2,
            USE_CASTING = 0x4, // as a result CANNOT_ACT stands for it
            USE_NO_TP = 0x10,
            USE_NO_TARGET = 0x20,
            USE_SEALED = 0x40,
            USE_CANNOT_ACT = 0x80,
            USE_RUNS = 0x100, // the action of the art is running
            USE_SPECIAL_RULES = 0x200 // rules of single arts; as a result CANNOT_ACT stands for them
        };

        CAttackParam();

        // Help text of the art, or an empty string when it has none.
        const char* getHelpText() const { return mHelp != nullptr ? mHelp : ""; }

        virtual void clearArtsRecord();      // +0x08
        // int: both callers use the result without a conversion.
        virtual int getArtsLevel();       // +0x0C
        virtual void setArtsLevel(int val); // +0x10
        virtual float getRecast();     // +0x14 recast time at the art's level

        // BDAT column "arts_type". An int, as all comparisons are signed.
        int getArtsType() const { return mArtsType; }

        // name-guess: arts gauge the art uses up.
        int getTpCost() const { return mTp; }

        // name-guess: enumeration radius of the art.
        float getRadius() const { return mRange; }

        // One bit of the arts flag word (mFlags).
        u32 testFlag(u32 bit) const { return mFlags & bit; }

        float getStatusTime() { return mStTime + mGrow[2] / 10.0f * (getArtsLevel() - 1); }
        int getStatusValue() { return mStVal + mGrow[3] * (getArtsLevel() - 1); }
        int getRate(int i) { return mRate[i] + mGrow[i] * (getArtsLevel() - 1); }

        // name-guess: how a blow of level mKbLevel moves the target, and how long that is faint after it was blown away.
        float getKnockBackSpeed() const;
        float getBlowSpeed() const;
        float getBlowSpeedUp() const;
        float getBlowFaintTime() const;
        // name-guess: arts for other members of the own side.
        bool isForAllies() const;
        bool isForOtherAllies() const;
        bool canAIUse(CfObjectActor* actor, int flags);
        // The reasons against the use of the art (UseFlag), without the tests in `flags`. canAIUse is true when there is
        // none.
        int checkUse(CfObjectActor* actor, int flags);
        // True when none of the tests in `flags` finds a reason against the use.
        bool isUsable(CfObjectActor* actor, int flags);
    };

    // The art of a character, with what the character adds to its values.
    class CArtsParam : public CAttackParam {
    public:
        CtrlObjectParamArtsState* mLearnState; // 0x88: claimed slot's learn state (set by learnLevelArts)

        CArtsParam();
        virtual void clearArtsRecord();       // +0x08 base clear + mLearnState = 0
        virtual int getArtsLevel();        // +0x0C *mLearnState byte, else mLevel
        virtual void setArtsLevel(int val); // +0x10 *mLearnState byte = val
    };

    // Size 0x38. The two u16 are copied one by one, the slots as one block.
    struct _sArtsSet {
        u16 mActiveRow;               // 0x0: active slot row
        u16 mWeaponRow; // 0x2 row of the equipped weapon
        u16 mArtsSlots[3][8];   // 0x4: arts id per row/column

        _sArtsSet();
        virtual void reset(); // +0x08
    };

    //size: 0xD58
    class CArtsSet : public _sArtsSet {
    public:
        CArtsSet(){}
        virtual void reset(); // +0x08 (also clears every arts record)

        void setArtsSlotRC(unsigned short value, unsigned short row, unsigned short index);
        int getArtsSlotRC(short index, short subindex);
        int getArtsSlotAtCnt(unsigned int index);
        void setArtsSlotByIdx(unsigned short value, int index);
        CArtsParam* getArtsParamRC(int row, int col);
        CArtsParam* getArtsParamRC2(int index1, int index2);
        CArtsParam* getArtsParamByIdx(int index);

        // Arts-set / attack-set record lookups.
        int getSlotByFlatIdx(int index) const;
        CArtsParam* getParamAt(unsigned int index);
        CArtsParam* findParamById(int id);

        CArtsParam mArtsParams[3][8]; //0x38: row x column
    };

    // Header of CAttackSet (cleared by resetAttackSetArts). Its first 8 bytes are one array, they are copied as one
    // block.
    struct _sAttackSet {
        u16 mArtsIds[6]; // arts id per attack slot
    };

    // The attacks of an enemy.
    class CAttackSet : public _sAttackSet {
    public:
        CAttackSet(){}
        virtual void resetAttackSetArts(); // +0x08
        CAttackParam* getAtkParam(int index);
        // name-guess
        u16 getArtsId(s16 slot) const { return mArtsIds[slot]; }
        void setArtsId(u16 slot, u16 id) { mArtsIds[slot] = id; }

        CAttackParam mAttackParams[6]; // 0x10
    };
};

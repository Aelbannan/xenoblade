#pragma once

#include <types.h>
#include <cstring>
#include "monolib/util/FixStr.hpp"

namespace cf {
    class CfObjectActor;
    struct CtrlObjectParamArtsState;

    // Arts record (size 0x88). The vptr follows the 0x84 bytes of members
    // (MWCC places it where the first virtual is declared), so call sites
    // dispatch as lwz r12, 0x84(rX) / lwz r12, 0x8(r12) / bctrl.
    // clearArtsRecord is the key function: CArtsParam.o emits the vtable.
    //
    // Records are copied by the implicit memberwise operator= (CActorParam
    // copyArtsSetBlock / copyAtkSetBlock): mName goes through
    // FixStr::operator= (strlen to +0x20, then strcpy), the vptr is skipped,
    // and 0x3F / 0x71 are alignment padding that the copy never touches.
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
        u16 mTargetType;    // 0x5C "tgt"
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
        u32 mFlags;         // 0x78
        float mCastLeft;    // 0x7C seconds until the cast ends (CActorParam::updateRecasts)
        float mRecastLeft;  // 0x80 seconds until the art is ready again

        enum ArtsType {
            ARTS_ATK_TYPE_NONE = 0,
            ARTS_ATK_TYPE_1 = 1,
            ARTS_ATK_TYPE_2 = 2,
            ARTS_ATK_TYPE_3 = 3,
            ARTS_ATK_TYPE_4 = 4,
            ARTS_ATK_TYPE_5 = 5,
            ARTS_ATK_TYPE_6 = 6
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

        enum SpCond {
            ARTS_COND_NONE = 0,
            ARTS_COND_MOVE_FLAG_01 = 1,
            ARTS_COND_MOVE_FLAG_04 = 2,
            ARTS_COND_MOVE_FLAG_02 = 3,
            ARTS_COND_ATTACKER_STATUS_C1 = 4,
            ARTS_COND_TARGET_DOWN = 5,
            ARTS_COND_TARGET_FAINT = 6,
            ARTS_COND_SELF_TARGET = 7,
            ARTS_COND_TARGET_HP_BELOW_POWER = 8,
            ARTS_COND_TARGET_ACTOR_TYPE_PARTY = 9,
            ARTS_COND_TARGET_ACTOR_TYPE_MECHON = 10,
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
            ARTS_COND_HIT_RATE_LOW = 24,
            ARTS_COND_MOVE_FLAG_04_PARTY = 25
        };

        enum SpProc {
            ARTS_PROC_NONE = 0,
            ARTS_PROC_EVENT_DEFAULT = 1,
            ARTS_PROC_ARTS_GAUGE = 2,
            ARTS_PROC_POWER_MOD = 3,
            ARTS_PROC_HP_DAMAGE = 5,
            ARTS_PROC_EVENT_DC = 6,
            ARTS_PROC_DOWN = 7,
            ARTS_PROC_FAINT = 8,
            ARTS_PROC_SPECIAL = 9,
            ARTS_PROC_EVENT_C1 = 10,
            ARTS_PROC_DOWN_OTHERS = 11,
            ARTS_PROC_TENSION = 12,
            ARTS_PROC_DOWN_FIXED = 13
        };

        // 0x84: vtable

        CAttackParam();

        // Help text of the art, or an empty string when it has none.
        const char* getHelpText() const { return mHelp != NULL ? mHelp : ""; }

        virtual void clearArtsRecord();      // +0x08
        // +0x0C returns full-word: both retail callers use the bctrl result
        // with no rlwinm extend (CtrlAct.s getRecast subi/mullw direct;
        // CActorParam.s xoris direct).
        virtual int getArtsLevel();       // +0x0C
        virtual void setArtsLevel(int val); // +0x10
        virtual float getRecast();     // +0x14 recast time at the art's level

        // BDAT column "arts_type". Retail compares it as an int everywhere.
        int getArtsType() const { return mArtsType; }

        // name-guess: arts gauge the art uses up. Retail keeps the value in a temporary of its own.
        int getTpCost() const { return mTp; }

        // name-guess: enumeration radius of the art. Retail numbers it like a call result (initBattleActorState).
        float getRadius() const { return mRange; }

        // One bit of the arts flag word (mFlags).
        u32 testFlag(u32 bit) const { return mFlags & bit; }

        float getStatusTime() { return mStTime + mGrow[2] / 10.0f * (getArtsLevel() - 1); }
        int getStatusValue() { return mStVal + mGrow[3] * (getArtsLevel() - 1); }
        int getRate(int i) { return mRate[i] + mGrow[i] * (getArtsLevel() - 1); }

        // table[clamp(idx,0,4)]
        float getFacing() const;
        // table[clamp(idx,0,5)]
        float getClampedRate() const;
        // per-frame-scaled table
        float getScaledSpeed() const;
        // table[clamp(idx,0,5)]
        float getGaugeRate() const;
        // True for arts whose target type (mTargetType) is 11.
        int isSpecialKind() const;
        bool hasGauge() const;
        int canAIUse(CfObjectActor* actor, int flags);
        // Arts usability: checkArtsFull returns the raw gate-flag word, canAIUseArts
        // accepts the arts only when every set flag was allowed by the caller.
        int checkUse(CfObjectActor* actor, int flags);
        // Inverted gate: 1 only when no flag outside the allowed mask is set.
        int isUsable(CfObjectActor* actor, int flags);
    };

    // size: 0x8C. Overrides +0x08/+0x0C/+0x10 and inherits +0x14.
    class CArtsParam : public CAttackParam {
    public:
        CtrlObjectParamArtsState* mLearnState; // 0x88: claimed slot's learn state (set by learnArtsSlots)

        CArtsParam();
        virtual void clearArtsRecord();       // +0x08 base clear + mLearnState = 0
        virtual int getArtsLevel();        // +0x0C *mLearnState byte, else mLevel
        virtual void setArtsLevel(int val); // +0x10 *mLearnState byte = val
    };

    //size: 0x38. The implicit copy moves unk0 and unk2 as halfwords and the
    // slot grid as one 0x30-byte block (retail copyArtsSetBlock).
    struct _sArtsSet {
        u16 unk0;               // 0x0: active slot row
        u16 unk2;               // 0x2
        u16 mArtsSlots[3][8];   // 0x4: arts id per row/column

        // 0x34: vtable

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
        CArtsParam* getArtsParamRC(int index460, int index8c);
        CArtsParam* getArtsParamRC2(int index1, int index2);
        CArtsParam* getArtsParamByIdx(int index);

        // Arts-set / attack-set record lookups.
        int getSlotByFlatIdx(int index) const;
        CArtsParam* getParamAt(unsigned int index);
        CArtsParam* findParamById(int id);

        //0x0-0x38: _sArtsSet (vptr at 0x34)
        CArtsParam mArtsParams[3][8]; //0x38: row x column
    };

    // 0xC-byte header of CAttackSet (cleared by resetAttackSetArts).
    // The first 8 bytes are one array (copied as a single block by the
    // implicit CAttackSet::operator=, retail copyAtkSetBlock).
    struct _sAttackSet {
        u16 mArtsIds[6]; // arts id per attack slot
    };

    // size: 0x340. The virtual is declared before the records, so the vptr
    // sits at 0xC (after the base) and the records start at 0x10.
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

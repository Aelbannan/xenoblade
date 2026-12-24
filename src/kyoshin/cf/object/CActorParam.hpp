#pragma once

#include "kyoshin/code_8025FB10.hpp"

#include <types.h>
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CActorState.hpp"
#include "kyoshin/cf/object/CDebugState.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CTensionGauge.hpp"
#include "monolib/math/Utility.hpp"
#include <cstring>

// `const` so MWCC treats the sdata2 pool load as a constant and hoists it
// above the frame stores (MWCC_CASES section extern-const-float-hoist); plain
// `extern float` leaves the lfs after the GPR saves (4-byte shift).
// ml::pi (pi) is declared in CfObjectEnumList.hpp

namespace cf { struct CtrlObjectParamEntry; }

namespace cf {

    // Per-actor status/parameter table (the +0x3534 subobject of the
    // CtrlObjectParam_GetCharEntry character record; CfObjectPc.cpp writes it to +0x15E0).
    // ID-keyed parameter entries + bitmap/counters, read through the
    // code_8025FB10 accessor family (CActorParamStatusTable::GetSum / CActorParamStatusTable::TestBit /
    // CActorParamStatusTable::GetSumMax); defined in CPcKizunagram.hpp.
    class CActorParamStatusTable;

    //might be fake?
    struct CElemTolerance {
        CElemTolerance(){
            mBits = 0;
        }
    
        u8 mBits;
    };

    // name-guess: the tolerance bytes of a parameter block. That they are a class of
    // their own shows in the CActorParam ctor: the end of the four bytes and the flag
    // word behind them are addressed apart.
    struct CElemToleranceTable {
        CElemTolerance mEntries[4];
    };

    struct CActorFlags {
        CActorFlags() { flags = 0; }
        u32 flags;
    };

    // What a hp change comes from; selects the look of the shown number.
    enum DamageType {
        DAMAGE_TYPE_HIT = 0,
        DAMAGE_TYPE_DOT = 1,       // damage over time
        DAMAGE_TYPE_SPIKE = 2,
        DAMAGE_TYPE_RECOVERY = 3,
        DAMAGE_TYPE_4 = 4,
        DAMAGE_TYPE_5 = 5,
        DAMAGE_TYPE_6 = 6,
        DAMAGE_TYPE_7 = 7,
        DAMAGE_TYPE_8 = 8,
        DAMAGE_TYPE_9 = 9,
        DAMAGE_TYPE_ADD = 10
    };

    // One use of an arts or attack, from the choice to the last hit.
    //size: 0xBC
    //
    // pack(4): the u64 alias view below would otherwise give the union 8-byte
    // alignment, which pads the member to 0xC0 and 8-aligns it in CActorParam
    // (retail stride/base are 0xBC / 0x2A84). Retail accesses the q* words as
    // lwz pairs, so the packed form matches its codegen too.
#pragma pack(push, 4)
    struct CActorMove {
        u32 unk0;
        u32 mTargetId; // object id of the main target
        u32 mTargetIds[16]; // 0x08
        u32 mActionNo; // 1-based, 0 for none
        int unk4C;
        CAttackParam* mArts;
        float mBaseDamage; // before the rates
        float mDamageRate; // sum of the bonuses, 1 = none
        float mDamage; // mBaseDamage * mDamageRate
        float mAddedDamage; // fixed part added to mDamage (statuses 223 and 224)
        float unk64;
        float mTargetHp; // hp the target will have
        float mAttackerHp; // hp the attacker will have
        s16 mHitsLeft; // hits until a status with a hit count ends
        s16 mAbsorbLeft; // name-guess: damage status 0x33 still takes, -1 = used up
        CActorFlags mFlags[2]; //0x74
        u32 unk7C;
        u16 mSerial; // number of the move; status entries keep it as mMoveSerial
        // +0x82..+0x83 is padding: pushMove's inline
        // struct copy skips it, so mRolls is declared as a u32 array (the
        // 4-byte alignment forces the gap as natural padding that MWCC's
        // member-wise struct copy omits) instead of u8[0x34].
        u32 mRolls[13]; // 0x84: random numbers 0..99, one for each check of the move
        CActorMove* mParent;  // 0xB8 parent move this chained copy was spread from
        // name-guess: object id of the main target, 0 for none.
        u32 getMainTargetId() const { return mTargetId; }
        // name-guess: whether the main target (mTargetId) is in the target list.
        bool isMainTargetListed() const {
            for (int i = 0; i < 16; i++) {
                u32 id = mTargetIds[i];
                if (id == mTargetId) {
                    return true;
                }
            }
            return false;
        }
        CActorMove() {
            init();
        }

        // Retail order (CActorParam ctor, CBattleManager::updateBattleAction's
        // local, CtrlAct's three dispatch resets): scalars, then the mTargetIds and
        // mRolls wipes, flags last.
        void init(){
            unk0 = 0;
            mTargetId = 0;
            mActionNo = 0;
            unk4C = -1;
            mArts = 0;
            mBaseDamage = 0.0f;
            mDamageRate = 0.0f;
            mDamage = 0.0f;
            mAddedDamage = 0.0f;
            unk64 = 0.0f;
            unk7C = 0;
            mSerial = 0;
            mParent = 0;
            mTargetHp = 0.0f;
            mAttackerHp = 0.0f;
            mHitsLeft = 0;
            mAbsorbLeft = 0;
            std::memset(mTargetIds, 0, sizeof(mTargetIds));
            std::memset(mRolls, 0, sizeof(mRolls));
            mFlags[0].flags = 0;
            mFlags[1].flags = 0;
        }

        // One bit of the first flag word (Flags_74).
        u32 testFlag(u32 bit) const {
            return mFlags[0].flags & bit;
        }

        // One bit of the second flag word.
        u32 testFlag1(u32 bit) const {
            return mFlags[1].flags & bit;
        }

        // Damage-display type of the hit, from its flags.
        DamageType getDamageType() const {
            DamageType type = DAMAGE_TYPE_HIT;
            if (mFlags[0].flags & 0x1000) type = DAMAGE_TYPE_7;
            else if (mFlags[0].flags & 0x2) type = DAMAGE_TYPE_5;
            else if (mFlags[0].flags & 0x10) type = DAMAGE_TYPE_6;
            else if (mFlags[0].flags & 0x800) type = DAMAGE_TYPE_RECOVERY;
            return type;
        }

        // The selected arts is in a state that allows a battle voice line.
        // Rounded damage (mDamage + mAddedDamage): 0 when negative or when the 0x80
        // flag suppresses it.
        int getRoundedDamage() const {
            if (mDamage + mAddedDamage < 0.0f)
                return 0;
            if (mFlags[0].flags & 0x80)
                return 0;
            return ml::math::round(mDamage + mAddedDamage);
        }

        // Same arts / attack param as another move block.
        bool isSameMove(CActorMove* other) {
            if ((s32)mActionNo == (s32)other->mActionNo && mArts == other->mArts) {
                return true;
            }
            return false;
        }

        // The block's own id appears among its participant ids.
        bool hasParticipant() {
            for (int i = 0; i < 16; i++) {
                u32 id = mTargetIds[i];
                if (id == mTargetId) {
                    return true;
                }
            }
            return false;
        }

        bool isArtsActive() {
            CAttackParam* arts = mArts;
            if (arts != NULL) {
                return isBattleStatusKind0(arts->mStType) || isArtsUsable(arts->mStType, 1);
            }
            return false;
        }

        enum Flags_74 {
            FLAG_BIT_0 = (1 << 0),
            FLAG_BIT_1 = (1 << 1),
            FLAG_BIT_2 = (1 << 2),
            FLAG_BIT_3 = (1 << 3),
            FLAG_BIT_4 = (1 << 4),
            FLAG_BIT_5 = (1 << 5),
            FLAG_BIT_6 = (1 << 6),
            FLAG_BIT_7 = (1 << 7),
            FLAG_BIT_8 = (1 << 8),
            FLAG_BIT_9 = (1 << 9),
            FLAG_BIT_10 = (1 << 10),
            FLAG_BIT_11 = (1 << 11),
            FLAG_BIT_12 = (1 << 12),
            FLAG_BIT_13 = (1 << 13),
            FLAG_BIT_14 = (1 << 14),
            FLAG_BIT_15 = (1 << 15),
            FLAG_BIT_16 = (1 << 16),
            FLAG_BIT_17 = (1 << 17),
            FLAG_BIT_18 = (1 << 18),
            FLAG_BIT_19 = (1 << 19),
            FLAG_BIT_20 = (1 << 20),
            FLAG_BIT_21 = (1 << 21),
            FLAG_BIT_22 = (1 << 22),
            FLAG_BIT_23 = (1 << 23),
            FLAG_BIT_24 = (1 << 24),
            FLAG_BIT_25 = (1 << 25),
            FLAG_BIT_26 = (1 << 26),
            FLAG_BIT_27 = (1 << 27),
            FLAG_BIT_28 = (1 << 28),
            FLAG_BIT_29 = (1 << 29),
            FLAG_BIT_30 = (1 << 30),
            FLAG_BIT_31 = (1 << 31),
        };
    };
#pragma pack(pop)

    //size: 0x52
#pragma pack(push, 1)
    struct CActorStatRates {
        CActorStatRates() {
            std::memset(this, 0, sizeof(*this)); //wtf??
        }

        // Percent that is added to the value of the same name.
        s16 field_00; s16 field_02; s16 field_04; s16 hp;
        s16 field_08; s16 field_0A; s16 str; s16 agi;
        s16 eth; s16 field_12; s16 field_14; s16 field_16;
        s16 armPhy; s16 field_1A; s16 armEth; s16 field_1E;
        s16 field_20; s16 critRate; s16 field_24; s16 field_26;
        s16 attackSpeed; s16 field_2A; s16 field_2C; s16 field_2E;
        s16 field_30; s16 field_32; s16 field_34; s16 field_36;
        s16 field_38; s16 field_3A; s16 moveSpeed;
        s16 field_3E[8]; // copied as word pairs, like CActorStats::field_60..6E
        CElemToleranceTable unk4E;
    };
#pragma pack(pop)

    //size: 0x78
    //
    // Battle values of an actor, named after the columns of the enemy, weapon and level tables. Field split recovered from the
    // retail memberwise copies (updateStats copies 0x1650 -> 0x17E4,
    // setTableStats/setCurrentStats copy whole blocks): MWCC copies each
    // declared field with its own width and skips the three interior padding
    // holes (0x22, 0x3D, 0x59), which is exactly the retail load/store set.
    struct CActorStats {
        // Out of line in CActorParam.cpp (inlined into the CActorParam ctor
        // there, called from CVisionSlot's).
        CActorStats();

        u32 level;       // 0x00
        float hp;        // 0x04
        float field_08;  // 0x08 arts are blocked while it is below 0, unless status 0x30 is on
        float tp;        // 0x0C talent gauge
        float maxHp;     // 0x10
        float field_14;  // 0x14 maximum of field_08
        float maxTp;     // 0x18
        s16 str;
        s16 agi;
        s16 eth;
        // 0x22..0x23 padding
        float dmgLow;
        float dmgHi;
        s16 atkPhy; // name-guess: str with its bonus
        s16 armPhy;
        s16 atkEth; // name-guess: eth with its bonus
        s16 armEth;
        s16 field_34;
        s16 evasion; // column eva_rate
        s16 critRate;
        s16 unk3A;
        u8 attLev; // column att_lev, added to critRate
        // 0x3D..0x3F padding
        float delay; // seconds between two attacks (enemy column delay, weapon column speed)
        float hitRangeNear;
        float hitRangeFar;
        float attackAngle; // name-guess: full angle in front in which an attack reaches
        float field_50;
        u8 field_54;
        u8 guardRate; // column grd_rate
        u8 doubleAttack; // percent, column dbl_atk
        u8 counter; // percent, column cnt_atk
        u8 field_58; // set by status 7
        // 0x59..0x5B padding
        float speedRate; // factor on the walking speed
        // 0x60..0x6F: eight s16 counters; the arts-param copies move this
        // range as four words (retail lwz/stw), so both views are declared.
        union {
            struct {
                s16 elemPhx; // columns elem_phx, elem_eth
                s16 elemEth;
                s16 elemRes4; // resistance to the status elements 4..9
                s16 elemRes5;
                s16 elemRes6;
                s16 elemRes7;
                s16 elemRes8;
                s16 elemRes9;
            };
            u32 field_60w[4];
        };
        CElemToleranceTable elemTol; // column elem_tol, one bit per element: [0] half effect, [2] absorbed
        CActorFlags flags;

        int getAttLev() const { return attLev; }

        // Adds the bonus values of a second block.
        void add(const CActorStats& bonus) {
            level += bonus.level;
            str += bonus.str;
            agi += bonus.agi;
            evasion += bonus.evasion;
            eth += bonus.eth;
            field_34 += bonus.field_34;
            guardRate += bonus.guardRate;
            doubleAttack += bonus.doubleAttack;
            counter += bonus.counter;
            elemPhx += bonus.elemPhx;
            elemEth += bonus.elemEth;
            armPhy += bonus.armPhy;
            armEth += bonus.armEth;
        }

        // Keeps the three main stats above a share of the base values.
        void keepMinimum(const CActorStats& base) {
            if (str < 0.7f * base.str) str = 0.7f * base.str;
            if (eth < 0.7f * base.eth) eth = 0.7f * base.eth;
            if (agi < 0.5f * base.agi) agi = 0.5f * base.agi;
        }
    };

    //size: 0x18
    struct CActorHate {
        CActorHate(){
            std::memset(this, 0, sizeof(*this)); //wtf??
        }

        void init(){
            mActorId = 0;
            mTimed2 = 0;
            mTimed1 = 0;
            mLoss2 = 0;
            mLoss1 = 0;
            mFixed = 0;
        }

        void reset() {
            mTimed2 = 0.0f;
            mTimed1 = 0.0f;
            mLoss2 = 0.0f;
            mLoss1 = 0.0f;
            mFixed = sDefaultRate;
        }

        static const float sDefaultRate; // retail .sdata2 0x806677E0

        float mTimed1; // goes down by mLoss1 a second
        float mTimed2; // goes down by mLoss2 a second
        float mLoss1;
        float mLoss2;
        float mFixed; // stays
        u32 mActorId;
    };

    // 8-slot hate table (entries keyed by actor id).  A struct of its
    // own: CActorParam_copyAll copies it with one block assignment (retail
    // 0xC0-byte lwzu/stwu loop), not element by element.
    struct CActorHateTable {
        CActorHate mEntries[8];
    };

    // The declared layout below matches retail field for field (verified with
    // an offsetof probe against every retail displacement).

    // u32<->double conversion helper: pins the 0x4330000080000000 magic to
    // the named sdata2 constant instead of an MWCC-synthesised pool entry
    // (same convention as F64Conv in CtrlAct.hpp). Used by
    // applyStatusHeal.

    //size: 0x3384
    class CActorParam : public CActorState, public CBattleState, public CDebugState {
    public:
        CActorParam(CObjectParam* objParam, CActorParamStatusTable* statusTable);
    #pragma region vtable
        // Slots that set or read a value are named after its BDAT column (CfObjectEne loads the
        // enemy table), the others after what they do. A getter ending in 2 returns the same
        // member as its neighbour; retail may have had a const overload there. setValueNN and
        // getValueNN are for members whose meaning is not known.
        // 0x98/0x9C/0xA0 and 0x360/0x364 re-declare CBattleState slots
        // (CBattleState is the secondary base at +0x8, so MWCC appends them to
        // this tail and points the CBattleState slots at @8@ thunks).
        virtual const char* CObjectParam_getObjectName();   //0x98 (actor name; also overrides CObjectParam +0x40 in CfObjectActor)
        virtual CfObjectActor* getOwner();   //0x9C (base returns NULL; actors return self)
        virtual const CfObjectActor* getOwner() const;   //0xA0
        virtual void updateStats(CtrlObjectParamEntry* arts);   //0xA4: current stats = table stats + equipment + skills + statuses
        virtual void fillHpAndValue08(int flag);   //0xA8: sets (flag != 0) or adds the maximum
        virtual void revive(int val);   //0xAC: back to life with val hp, 0 = full
        virtual void clearRecasts();   //0xB0: recast time of every arts
        virtual void clearCasts();   //0xB4: cast time of every arts
        virtual void clearTimedStatuses();   //0xB8: ends the statuses that are not from equipment
        virtual void addTpForAttack(const CActorMove* move);  //0xBC: name-guess
        virtual void applyStatusHeal(const CActorMove* move);  //0xC0
        virtual void addTpForDamage(const CActorMove* move);  //0xC4: name-guess
        virtual void resetBattleValues();  //0xC8
        virtual void setIconType(u8 val);  //0xCC
        virtual u8 getIconType();  //0xD0
        virtual void setChestHeight(float val);  //0xD4
        virtual float getChestHeight();  //0xD8
        virtual void setFamily(u32 val);  //0xDC
        virtual u32 getFamily();  //0xE0
        virtual void setSize(u32 val);  //0xE4
        virtual void setScale(float val);  //0xE8
        virtual int getSize() { return mSize; }  //0xEC
        virtual float getScale();  //0xF0
        virtual void setBaseLevel(u32 val);  //0xF4
        virtual void addBaseLevel(u32 val);  //0xF8
        virtual u32 getBaseLevel();  //0xFC
        virtual void setLevel(u32 val);  //0x100
        virtual void addLevel(u32 val);  //0x104
        virtual u32 getLevel();  //0x108
        virtual void setBaseMaxHp(float val);  //0x10C
        virtual void addBaseMaxHp(float amount);  //0x110
        virtual float getBaseMaxHp();  //0x114
        virtual void setHp(float val);  //0x118
        virtual void addHp(float value);  //0x11C
        virtual void applyDamage(float value, DamageType type, int dir, int flags);  //0x120: loses -value hp; dir = side of the shown number, flags = CActorMove::mFlags[0]
        virtual void addHpRatio(float val);  //0x124
        virtual float getHp();  //0x128
        virtual float getMaxHp();  //0x12C
        virtual float getHpRatio();  //0x130
        virtual void fillHp();  //0x134
        virtual void setValue08(float val);  //0x138
        virtual void addValue08(float val);  //0x13C
        virtual float getValue08();  //0x140
        virtual float getMaxValue08();  //0x144
        virtual float getValue08Ratio();  //0x148
        virtual void fillValue08();  //0x14C
        virtual void setTp(float val);  //0x150
        virtual void addTp(float delta);  //0x154
        virtual float getTp();  //0x158
        virtual float getMaxTp();  //0x15C
        virtual float getTpRatio();  //0x160
        virtual void fillTp();  //0x164
        virtual void setDownGauge(int val);  //0x168: gauge that ends in status 0x10 (its guard is column down_grd)
        virtual void addDownGauge(int delta);  //0x16C
        virtual void setDownGaugeMax(u16 val);  //0x170
        // int (not s16): notifyEntryUpdated passes the getter result to addDownGauge via mr r4,r3;
        // s16 forces MWCC to insert extsh and breaks the 0x94 match.
        virtual int getDownGauge();  //0x174
        virtual int getDownGaugeMax();  //0x178
        virtual void clearDownGauge();  //0x17C
        virtual void setFaintGauge(int val);  //0x180: gauge that ends in status 0xF (its guard is column faint_grd)
        virtual void addFaintGauge(int delta);  //0x184
        virtual void setFaintGaugeMax(u16 val);  //0x188
        virtual int getFaintGauge();  //0x18C
        virtual int getFaintGaugeMax();  //0x190
        virtual void clearFaintGauge();  //0x194
        virtual void setDownTime(float val);  //0x198
        virtual float getDownTime();  //0x19C
        virtual void endDown();  //0x1A0: lets status 0x10 run out
        virtual void setFaintTime(float val);  //0x1A4
        virtual float getFaintTime();  //0x1A8
        virtual void endFaint();  //0x1AC: lets status 0xF run out
        virtual void setAttackDelay(float val);  //0x1B0
        virtual float getAttackDelay();  //0x1B4
        virtual void setHitRangeNear(float val);  //0x1B8
        virtual void setAttackAngle(float val);  //0x1BC: name-guess: full angle in front in which an attack reaches
        // Retail dispWeapon leaves a booleanized int in r4 into the bctr
        // (ocUnit.cpp); the CfObjectEne Fv impl ignores it.
        virtual f32* getHitRangeNear();  //0x1C0
        virtual f32* getAttackAngle();  //0x1C4
        virtual void setHitRangeFar(float val);  //0x1C8
        virtual void setValue50(float val);  //0x1CC
        virtual float* getHitRangeFar();  //0x1D0
        virtual float* getValue50();  //0x1D4
        virtual void setExp(u32 val);  //0x1D8
        virtual void addExp(u32 val);  //0x1DC
        virtual void addPastExp(u32 addend);  //0x1E0: name-guess: experience of the levels already reached
        virtual u32 getTotalExp();  //0x1E4
        virtual u32 getExp();  //0x1E8
        virtual int getExpToNextLevel();  //0x1EC
        virtual s32 getLevelExp();  //0x1F0
        virtual void gainExpApSp(u32 a, u32 b, u32 c);  //0x1F4
        virtual void setAp(u32 val) { mAp = val; }  //0x1F8
        virtual void addAp(u32 val);  //0x1FC
        virtual u32 getAp() { return mAp; }  //0x200
        virtual void setTableStats(const CActorStats* src);  //0x204
        virtual CActorStats* getTableStats2();  //0x208
        virtual CActorStats* getTableStats();  //0x20C
        virtual CActorStats* getAddedStats();  //0x210: sums from skills and statuses
        virtual CActorStatRates* getRateBonus1();  //0x214: percent bonuses
        virtual CActorStatRates* getRateBonus2();  //0x218: percent bonuses
        virtual void setCurrentStats(const CActorStats* src);  //0x21C
        virtual CActorStats* getCurrentStats2();  //0x220
        virtual CActorStats* getCurrentStats(); //0x224
        virtual CActorStats* getTotalStats(); //0x228 (returns the +0x185c block)
        virtual CActorStatRates* getRateBonusSum(); //0x22C (returns the +0x18d4 block)
        virtual void clearAttackTimer(); //0x230
        virtual float* getAttackTimer(); //0x234
        virtual void setAttackTimer(float val); //0x238
        virtual float getSpeedRate(); //0x23C: factor on the walking speed
        virtual void setDoubleAttackRate(u8 val); //0x240
        virtual void setCounterRate(u8 val); //0x244
        virtual u32 getDoubleAttackRate(); //0x248
        virtual u32 getCounterRate(); //0x24C
        virtual int getValue58(); //0x250
        virtual void setDetects(u32 val); //0x254
        virtual s32* getDetects(); //0x258
        virtual void setAssist(u8 val); //0x25C
        virtual bool isAssist(); //0x260
        virtual void setSearchRange(float val); //0x264
        virtual float* getSearchRange(); //0x268
        virtual void setSearchAngle(float val); //0x26C
        virtual float* getSearchAngle(); //0x270
        virtual void setArtsSet(const CArtsSet* src); //0x274
        virtual CArtsSet* getArtsSet2(); //0x278 (+0x19e8 block)
        virtual CArtsSet* getArtsSet(); //0x27C
        virtual void setAttackSet(const CAttackSet* src); //0x280
        virtual CAttackSet* getAttackSet2(); //0x284 (+0x2740 block)
        virtual CAttackSet* getAttackSet(); //0x288
        virtual CActorParam* getActorParam(); //0x28C: returns this
        virtual CActorParamStatusTable* getStatusTable() { return mStatusTable; } //0x290
        virtual CActorParamStatusTable* getStatusTable2(); //0x294
        virtual CActorMove* getMove(); //0x298: the move at the current index
        virtual CActorMove* getMoveAt(int index); //0x29C: indexed entry into mMoves
        virtual CActorMove* getMoveSnapshot(); //0x2A0: copy of the move as it started
        virtual CActorMove* getSelectedMove(); //0x2A4: name-guess: the move picked by the control or a vision, copied into getMove() when it starts
        virtual int getMoveIndex(); //0x2A8
        virtual void resetMoveIndex(); //0x2AC
        virtual void clearAllMoves(); //0x2B0: the selected move too
        virtual void clearMoves(); //0x2B4
        virtual void pushMove(); //0x2B8
        virtual bool isDead(); //0x2BC: name-guess: no hp left, or object state 0x1C or 0x1E
        virtual u32 getLastTargetId(); //0x2C0: the target of the last tick
        virtual void addHate(CfObjectActor* target, float x, float y, float z); //0x2C4
        virtual void clearHate(u32 id); //0x2C8: keeps the entry
        virtual void clearAllHate(); //0x2CC
        virtual void removeHateEntry(u32 id); //0x2D0
        virtual CActorHate* findHateEntry(unsigned int arg); //0x2D4
        virtual CActorHate* getHateTable(unsigned long idx); //0x2D8: one entry (retail emits it next to its overload at 0x2E0)
        virtual void setHateTable(const CActorHateTable* table); //0x2DC: copies the whole table into mHateTable
        virtual CActorHateTable* getHateTable(); //0x2E0
        virtual void initHateTable(); //0x2E4
        virtual u32 findMostHated(); //0x2E8: actor id with the highest hate
        virtual u32 findLeastHated(); //0x2EC: actor id with the lowest hate
        virtual const CTensionGauge* getTensionGauge() const; //0x2F0
        virtual CTensionGauge* getTensionGauge(); //0x2F4
        virtual void addTension(int arg); //0x2F8
        virtual void setTensionValue(int arg); //0x2FC
        virtual s16 getTensionValue(); //0x300
        virtual void setTensionLevel(int arg); //0x304
        virtual int getTensionLevel(); //0x308
        virtual void addTensionLevel(int delta); //0x30C
        virtual void subTensionLevel(int arg); //0x310
        virtual void initTension(); //0x314
        virtual void setValue336C(u32 val); //0x318
        virtual u32 getValue336C(); //0x31C
        virtual u16* getFaintGuard(); //0x320
        virtual u16* getDownGuard(); //0x324
        virtual u16* getElemTolDir(); //0x328
        virtual void loadArtsSet(); //0x32C
        virtual void loadAttackSet() {} //0x330
        virtual void setFrontAngle(float val); //0x334
        virtual float getFrontAngle2(); //0x338
        virtual float getFrontAngleRest(); //0x33C: pi minus the front angle
        virtual float getFrontAngle(); //0x340
        virtual u32 getDropVlb(); //0x344
        virtual void UnkVirtualFunc173(); //0x348: empty in every class; called when the stats are updated
        // Retail symbol is Fv; real ABI passes arts/char-data in r4 (cf::CtrlObjectParamEntry*).
        virtual void addEquipStats(CtrlObjectParamEntry* arts); //0x34C
        virtual void updateHateEntries(float dt); //0x350
        virtual void updateRecasts(float f1); //0x354: counts cast and recast times down
        virtual void updateStatusEntries(float dt); //0x358
        virtual int levelUp(); //0x35C: CfObjectPc: one level if the experience is enough, returns 1 then
        virtual void notifyEntryUpdated(CBattleStateEntry* entry); //0x360
        virtual void notifyEntryRemoved(CBattleStateEntry* entry = 0); //0x364
        virtual void setLastTargetId(u32 val); //0x368
    #pragma endregion

    bool isCounterRoll(s32 roll) { return roll < (s32)getCounterRate(); } // the move's 0-99 roll against the byte at +0x183B
    // Per-frame tick: hit/arts timers advance by delta (frames, /30 for seconds).
    void updateTick(int arg, float delta);
    bool isDoubleAttackRoll(s32 roll) { return roll < (s32)getDoubleAttackRate(); } // the move's 0-99 roll against the byte at +0x183A

        CObjectParam* mObjectParam;
        CActorParamStatusTable* mStatusTable;
        CActorParamStatusTable* statusTable() { return mStatusTable; } // name-guess
        s32 mSize;
        float mScale;
        u32 mFamily;
        s32 mNamed;          // 0x15F0 kind of named enemy ("named" column of the enemy table)
        // Kind groups; which enemies have kinds 4 to 8 is not known.
        bool isNamed4or5() const { return mNamed == 4 || mNamed == 5; }
        bool isNamed4to6() const { return isNamed4or5() || mNamed == 6; }
        bool isNamed4to7() const { return isNamed4to6() || mNamed == 7; }
        bool isNamed4to8() const { return isNamed4to7() || mNamed == 8; }
        u8 mIconType;
        float mChestHeight;
        float mAttackTimer; // name-guess: seconds since the last attack, compared with the delay
        u32 mUsedExp; // name-guess: experience of the levels already reached
        u32 mExp;
        u32 mAp;

        // name-guess: sets the three together (the save image
        // restores them in one call: its arguments load right to left).
        void setExpAndAp(u32 usedExp, u32 exp, u32 ap) {
            mUsedExp = usedExp;
            mExp = exp;
            mAp = ap;
        }
        s16 mDownGauge; // full = status 0x10 (column down_grd guards against it)
        s16 mDownGaugeMax;
        float mDownTime;
        s16 mFaintGauge; // full = status 0xF (column faint_grd guards against it)
        s16 mFaintGaugeMax;
        float mFaintTime;
        s32 mDetects;          // 0x161C way of noticing (1 = cone of view, 2 = 0xA00 list in range, 3 = arts use, 4 = low health)
        float mSearchRange;
        float mSearchAngle;
        u8 mAssist;
        u8 mTpAtk; // tp for attacks, arts, damage from attacks, damage from arts
        u8 mTpArts;
        u8 mTpAtkDmg;
        u8 mTpArtsDmg;
        float mFrontAngle;
        u32 mSpikeElem; // columns spike_*
        u32 mSpikeRange;
        u32 mSpikeDmg;
        u32 mSpikeState;
        u32 mSpikeStateVal;
        u16 mFaintGuard;
        u16 mDownGuard;
        u16 mElemTolDir;
        CActorStats mTableStats; // 0x1650 from the tables, without bonuses
        CActorStats mAddedStats; // 0x16C8 sums from skills and statuses
        CActorStatRates mRateBonus1; // 0x1740
        CActorStatRates mRateBonus2; // 0x1792
        CActorStats mCurrentStats; // 0x17E4 with all bonuses, used in battle
        CActorStats mTotalStats; // 0x185C table stats plus mAddedStats, for the menus
        CActorStatRates mRateBonusSum; // 0x18D4
        CActorHateTable mHateTable;
        CArtsSet mArtsSet; //0x19E8
        CAttackSet mAttackSet; // 0x2740
        u32 mLastTargetId; // the target of the last tick
        CActorMove mMoves[10];
        CActorMove mMoveSnapshot;
        CActorMove mSelectedMove; // name-guess, see getSelectedMove
        u8 mMoveIndex;
        CTensionGauge mTension; // 0x3358
        u32 unk336C;
        u32 mDropVlb; // column drop_vlb
        u32 mActorFlags; // column flag of the enemy table plus run-time bits
        s16 mEquipEvasion;    // column eva_rate of the equipment
        float mMoveSpeedAdd;  // name-guess: added to the walking speed bonus at the next update
        CActorParam();
    // Name accessor spelled for callers that want the string type.
    };

// Resistance value of the status categories 4..9 (classifyBattleCommand).
inline s16 value16(const cf::CActorStats* bs, int cat) {
    switch (cat) {
        case 4: return bs->elemRes4;
        case 5: return bs->elemRes5;
        case 6: return bs->elemRes6;
        case 7: return bs->elemRes7;
        case 8: return bs->elemRes8;
        case 9: return bs->elemRes9;
        default: return 0;
    }
}
// Plain-bit form of resistBit/resistCheck (updateBattleAction's copy of the
// counter-status loop tests the bits without the u8 narrowing).
inline bool resistBitPlain(const cf::CActorStats* bs, int idx, int cat) {
    switch (cat) {
    case 1: case 2: case 3: return (bs->elemTol.mEntries[idx].mBits & 0x80) != 0;
    case 4: return (bs->elemTol.mEntries[idx].mBits & 0x01) != 0;
    case 5: return (bs->elemTol.mEntries[idx].mBits & 0x02) != 0;
    case 6: return (bs->elemTol.mEntries[idx].mBits & 0x04) != 0;
    case 7: return (bs->elemTol.mEntries[idx].mBits & 0x08) != 0;
    case 8: return (bs->elemTol.mEntries[idx].mBits & 0x10) != 0;
    case 9: return (bs->elemTol.mEntries[idx].mBits & 0x20) != 0;
    default: return false;
    }
}
inline int resistTest(const cf::CActorStats* bs, int idx, int cat, int threshold) {
    switch (cat) {
    case 1: case 2: case 3: return resistBitPlain(bs, idx, cat);
    case 0: return 0;
    default:
        if (value16(bs, cat) >= threshold) return 1;
        return resistBitPlain(bs, idx, cat);
    }
}
// Effect bound to an actor hit by a status of categories 4..9.
inline u32 effectClass(int cat) {
    switch (cat) {
        case 4: return 0x42;
        case 5: return 0x4C;
        case 6: return 0x44;
        case 7: return 0x46;
        case 8: return 0x4A;
        case 9: return 0x48;
        default: return 0;
    }
}

inline u32 cf::CActorParam::getFamily() { return mFamily; }
inline u32 cf::CActorParam::getLevel() { return *(u32*)&mCurrentStats; }
inline s32* cf::CActorParam::getDetects() { return &mDetects; }
inline bool cf::CActorParam::isAssist() { return !!mAssist; }
inline float* cf::CActorParam::getSearchRange() { return &mSearchRange; }
inline float* cf::CActorParam::getSearchAngle() { return &mSearchAngle; }
inline cf::CArtsSet* cf::CActorParam::getArtsSet() { return &mArtsSet; }
}

// Copies the persistent battle parameters of src into dst (member by
// member, base CBattleState by its implicit operator=); returns dst.
cf::CActorParam* CActorParam_copyAll(cf::CActorParam* dst, cf::CActorParam* src);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)

// Inline bodies: retail emits them once, in the first object with the vtable (CfObjectEne).
inline void cf::CActorParam::setLastTargetId(u32 val) { this->mLastTargetId = val; }
inline int cf::CActorParam::levelUp() { return 0; }
inline void cf::CActorParam::UnkVirtualFunc173() {}
inline u32 cf::CActorParam::getDropVlb() { return this->mDropVlb; }
inline float cf::CActorParam::getFrontAngle() { return this->mFrontAngle; }
inline float cf::CActorParam::getFrontAngleRest() {
    // ml::pi declared (const form) in CfObjectEne.hpp / CChain.hpp
    return ml::pi - this->mFrontAngle;
}
inline float cf::CActorParam::getFrontAngle2() { return this->mFrontAngle; }
inline u16* cf::CActorParam::getDownGuard() { return &this->mDownGuard; }
inline u16* cf::CActorParam::getFaintGuard() { return &this->mFaintGuard; }
inline u32 cf::CActorParam::getValue336C() { return this->unk336C; }
inline void cf::CActorParam::setValue336C(u32 val) { this->unk336C = val; }
inline const CTensionGauge* cf::CActorParam::getTensionGauge() const { return &this->mTension; }
// us-800b04d0: zeroes the 8-entry CActorHate array at 0x1928.
// Retail is fully unrolled (48 straight stores: the id, then the five
// floats per entry, in init() order), so
// the 8 explicit init() calls are kept instead of a counted loop.
inline void cf::CActorParam::initHateTable() {
    this->mHateTable.mEntries[0].init();
    this->mHateTable.mEntries[1].init();
    this->mHateTable.mEntries[2].init();
    this->mHateTable.mEntries[3].init();
    this->mHateTable.mEntries[4].init();
    this->mHateTable.mEntries[5].init();
    this->mHateTable.mEntries[6].init();
    this->mHateTable.mEntries[7].init();
}
// us-800b059c: block-copies a whole 8-entry hate table into mHateTable
// (retail counted lwzu/stwu loop, 0xC0 bytes from table+0).
inline void cf::CActorParam::setHateTable(const cf::CActorHateTable* table) {
    this->mHateTable = *table;
}
inline cf::CActorHate* cf::CActorParam::getHateTable(unsigned long idx) {
    return &this->mHateTable.mEntries[idx];
}
inline cf::CActorHateTable* cf::CActorParam::getHateTable() { return &this->mHateTable; }
inline u32 cf::CActorParam::getLastTargetId() { return this->mLastTargetId; }
inline void cf::CActorParam::resetMoveIndex() {
    this->mMoveIndex = 0;
}
inline int cf::CActorParam::getMoveIndex() {
    return this->mMoveIndex;
}
inline cf::CActorMove* cf::CActorParam::getMoveSnapshot() { return &this->mMoveSnapshot; }
inline cf::CActorMove* cf::CActorParam::getMoveAt(int index) { return &this->mMoves[index]; }
inline cf::CActorParamStatusTable* cf::CActorParam::getStatusTable2() { return this->mStatusTable; }
inline cf::CAttackSet* cf::CActorParam::getAttackSet2() { return &this->mAttackSet; }
// us-800b0620: CActorParam::copyAtkSetBlock (virtual +0x280): the implicit
// CAttackSet::operator= (header block, then each CAttackParam memberwise:
// FixStr name, typed fields, vptr skipped).
inline void cf::CActorParam::setAttackSet(const cf::CAttackSet* src) {
    this->mAttackSet = *src;
}
inline cf::CArtsSet* cf::CActorParam::getArtsSet2() { return &this->mArtsSet; }
// us-800b07e8: CActorParam::copyArtsSetBlock (virtual +0x274): the implicit
// CArtsSet::operator= (_sArtsSet header, then the 24 CArtsParam records).
inline void cf::CActorParam::setArtsSet(const cf::CArtsSet* src) {
    this->mArtsSet = *src;
}
inline int cf::CActorParam::getValue58() {
    return this->mCurrentStats.field_58;
}
inline u32 cf::CActorParam::getCounterRate() {
    return this->mCurrentStats.counter;
}
inline u32 cf::CActorParam::getDoubleAttackRate() {
    return this->mCurrentStats.doubleAttack;
}
inline void cf::CActorParam::setCounterRate(u8 val) {
    this->mCurrentStats.counter = val;
}
inline void cf::CActorParam::setDoubleAttackRate(u8 val) {
    this->mCurrentStats.doubleAttack = val;
}
inline void cf::CActorParam::setAttackTimer(float val) { this->mAttackTimer = val; }
inline float* cf::CActorParam::getAttackTimer() { return &this->mAttackTimer; }
inline void cf::CActorParam::clearAttackTimer() {
    this->mAttackTimer = 0.0f;
}
inline cf::CActorStatRates* cf::CActorParam::getRateBonusSum() { return &this->mRateBonusSum; }
inline cf::CActorStats* cf::CActorParam::getTotalStats() { return &this->mTotalStats; }
inline cf::CActorStats* cf::CActorParam::getCurrentStats2() { return &this->mCurrentStats; }
inline cf::CActorStatRates* cf::CActorParam::getRateBonus2() { return &this->mRateBonus2; }
inline cf::CActorStatRates* cf::CActorParam::getRateBonus1() { return &this->mRateBonus1; }
inline cf::CActorStats* cf::CActorParam::getAddedStats() { return &this->mAddedStats; }
inline cf::CActorStats* cf::CActorParam::getTableStats2() { return &this->mTableStats; }
inline void cf::CActorParam::setTableStats(const cf::CActorStats* src) {
    this->mTableStats = *src;
}
// us-800b0be0: retail symbol is Fv; the real ABI passes (self, val, argA, argB).
// Forwards to addExp(val) / addAp(argA), then the +0x15E0 sub-object to
// CActorParamStatusTable::AddRowSp when present (flag = argB).
inline void cf::CActorParam::gainExpApSp(u32 val, u32 argA, u32 argB) {
    this->addExp(val);
    this->addAp(argA);
    cf::CActorParamStatusTable* table = this->mStatusTable;
    if (table != NULL) {
        table->AddRowSp(table->field_0x89C, argB);
    }
}
inline u32 cf::CActorParam::getTotalExp() { return this->mUsedExp + this->mExp; }
inline float* cf::CActorParam::getValue50() { return &this->mCurrentStats.field_50; }
inline float* cf::CActorParam::getHitRangeFar() { return &this->mCurrentStats.hitRangeFar; }
inline void cf::CActorParam::setValue50(float val) { this->mCurrentStats.field_50 = val; }
inline void cf::CActorParam::setHitRangeFar(float val) { this->mCurrentStats.hitRangeFar = val; }
inline f32* cf::CActorParam::getHitRangeNear() { return &this->mCurrentStats.hitRangeNear; }
inline void cf::CActorParam::setHitRangeNear(float val) { this->mCurrentStats.hitRangeNear = val; }
inline float cf::CActorParam::getAttackDelay() { return this->mCurrentStats.delay; }
inline void cf::CActorParam::setAttackDelay(float val) { this->mCurrentStats.delay = val; }
inline float cf::CActorParam::getFaintTime() { return this->mFaintTime; }
inline float cf::CActorParam::getDownTime() { return this->mDownTime; }
inline int cf::CActorParam::getFaintGaugeMax() { return this->mFaintGaugeMax; }
inline int cf::CActorParam::getFaintGauge() { return this->mFaintGauge; }
inline void cf::CActorParam::setFaintGauge(int val) { this->mFaintGauge = val; }
inline int cf::CActorParam::getDownGaugeMax() { return this->mDownGaugeMax; }
inline int cf::CActorParam::getDownGauge() { return this->mDownGauge; }
inline void cf::CActorParam::setDownGauge(int val) { this->mDownGauge = val; }
inline float cf::CActorParam::getTpRatio() { return this->mCurrentStats.tp / this->mCurrentStats.maxTp; }
inline float cf::CActorParam::getMaxTp() { return this->mCurrentStats.maxTp; }
inline float cf::CActorParam::getTp() { return this->mCurrentStats.tp; }
inline void cf::CActorParam::setTp(float val) { this->mCurrentStats.tp = val; }
inline float cf::CActorParam::getValue08Ratio() { return this->mCurrentStats.field_08 / this->mCurrentStats.field_14; }
inline float cf::CActorParam::getMaxValue08() { return this->mCurrentStats.field_14; }
inline float cf::CActorParam::getValue08() { return this->mCurrentStats.field_08; }
// us-800b0d38: add amount to the 0x17EC gauge and clamp into
// [0.0f, field_0x17F8]. Same arg-reuse pattern as addBaseMaxHp
// (lfs f2,cur; lfs f0,min; fadds f1,f2,f1; lfs f2,max; stfs f1); the upper
// compare is against the max local (fcmpo f1,f2; blelr stores max when the
// value exceeds it or is unordered).
inline void cf::CActorParam::addValue08(float amount) {
    float min = 0.0f;
    float cur = this->mCurrentStats.field_08;
    float sum = cur + amount;
    float max = this->mCurrentStats.field_14;
    this->mCurrentStats.field_08 = sum;
    if (sum < min)
        this->mCurrentStats.field_08 = min;
    else if (sum > max)
        this->mCurrentStats.field_08 = max;
}
inline void cf::CActorParam::setValue08(float val) { this->mCurrentStats.field_08 = val; }
inline float cf::CActorParam::getHpRatio() { return this->mCurrentStats.hp / this->mCurrentStats.maxHp; }
// us-800b0d84: retail symbol is Fv; the real ABI passes (self, val). Scales
// val by the gauge field at 0x17F4 and tail-dispatches vtable slot +0x11C
// (addHp).
inline void cf::CActorParam::addHpRatio(float val) {
    this->addHp(this->mCurrentStats.maxHp * val);
}
// us-800b0d9c: virtual slot +0x11C. Adds amount to the 0x17E8 gauge, stores
// it, rounds to the nearest int (half away from zero: (s32)(v +/- 0.5) via the
// fctiwz + s32->f32 magic pair), floors sub-1.0 results back to 0.0f, then
// clamps into [0.0f, 0x17F4].
// Same rounding tail as applyDamage (CfObjectActor.cpp).
inline void cf::CActorParam::addHp(float amount) {
    float v = this->mCurrentStats.hp + amount;
    this->mCurrentStats.hp = v;
    double round;
    if (v > 0.0f) {
        round = 0.5;
    } else {
        round = -0.5;
    }
    v = (float)(s32)((double)v + round);
    this->mCurrentStats.hp = v;
    if (v < 1.0f) {
        this->mCurrentStats.hp = 0.0f;
    }
    v = this->mCurrentStats.hp;
    float max = this->mCurrentStats.maxHp;
    if (v < 0.0f) {
        this->mCurrentStats.hp = 0.0f;
    } else if (v > max) {
        this->mCurrentStats.hp = max;
    }
}
inline float cf::CActorParam::getBaseMaxHp() { return this->mTableStats.maxHp; }
// us-800b0e40: add amount to the 0x1660 gauge and clamp at the 0.0f floor
// Retail emits lfs f2,cur; lfs f0,lbl(0.0f);
// fadds f1,f2,f1; stfs f1 - the floor stays in f0 and the accumulated value
// reuses the arg register. The else-if is the retail dev's always-false
// `amount > amount` guard: fcmpo cr0,f1,f1 / blelr over a redundant store
// (bclr 4,1 = branch when NOT GT keeps the tail-return shape).
inline void cf::CActorParam::addBaseMaxHp(float amount) {
    float min = 0.0f;
    float cur = this->mTableStats.maxHp;
    amount = cur + amount;
    this->mTableStats.maxHp = amount;
    if (amount < min)
        this->mTableStats.maxHp = min;
    else if (amount > amount)
        this->mTableStats.maxHp = amount;
}
inline void cf::CActorParam::setBaseMaxHp(float val) { this->mTableStats.maxHp = val; }
inline void cf::CActorParam::addLevel(u32 val) { this->mCurrentStats.level += val; }
inline void cf::CActorParam::setLevel(u32 val) { this->mCurrentStats.level = val; }
inline void cf::CActorParam::addBaseLevel(u32 val) { this->mTableStats.level += val; }
inline void cf::CActorParam::setBaseLevel(u32 val) { this->mTableStats.level = val; }
inline float cf::CActorParam::getChestHeight() { return this->mChestHeight; }
inline u8 cf::CActorParam::getIconType() {
    return this->mIconType;
}

#pragma once

#include "kyoshin/cf/object/CActorParamSkillTable.hpp"

#include <types.h>
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CActorState.hpp"
#include "kyoshin/cf/object/CDebugState.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CTensionGauge.hpp"
#include "monolib/math/Utility.hpp"
#include <cstring>

namespace cf { struct CtrlObjectParamEntry; }

namespace cf {

    class CActorParamSkillTable;

    // The elements of one tolerance column, see resistsElement.
    struct CElemTolerance {
        // name-guess: see toleratesElement.
        enum ToleranceFlag {
            TOLERATES_FIRE = 0x1,
            TOLERATES_WATER = 0x2,
            TOLERATES_ELECTRIC = 0x4,
            TOLERATES_ICE = 0x8,
            TOLERATES_WIND = 0x10,
            TOLERATES_EARTH = 0x20,
            TOLERATES_PHYSICAL = 0x80 // kinds 1 to 3
        };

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
        DAMAGE_TYPE_MISS = 4,      // from here to 9 the label has a word of the table MNU_battle; 4, 8 and 9 have no number
        DAMAGE_TYPE_GUARDED = 5,
        DAMAGE_TYPE_RESISTED = 6,  // the damage counts, but the status was warded off
        DAMAGE_TYPE_IMMUNE = 7,
        DAMAGE_TYPE_ONLY_RESISTED = 8,
        DAMAGE_TYPE_ONLY_IMMUNE = 9,
        DAMAGE_TYPE_ADD = 10
    };

    // One use of an arts or attack, from the choice to the last hit.
    //size: 0xBC
    struct CActorMove {
        // name-guess: bits of mFlags[0], how the hit went.
        enum ResultFlag {
            RESULT_HIT = 0x1,
            RESULT_GUARDED = 0x2,
            RESULT_EVADED = 0x4,
            RESULT_BLOCKED = 0x8, // an ether attack that did not land
            RESULT_STATUS_RESISTED = 0x10,
            RESULT_ARMOUR = 0x40, // the armour of families 1 and 2 took it
            RESULT_REFLECTED = 0x80,
            RESULT_CRITICAL = 0x100,
            RESULT_TENSION_BONUS = 0x200, // more healing through tension
            RESULT_CONDITION_MET = 0x400, // the condition for the status of the arts was met
            RESULT_ABSORBED = 0x800,
            RESULT_IMMUNE = 0x1000,
            RESULT_ARTS_GUARDED = 0x2000,
            RESULT_IN_CHAIN = 0x4000,
            RESULT_BARRIER = 0x8000,
            RESULT_KNOCK_BACK = 0x10000,
            RESULT_BLOW = 0x20000,
            RESULT_PHYS_RESIST_LOW = 0x100000,
            RESULT_PHYS_RESIST_HIGH = 0x200000,
            RESULT_ETHER_RESIST_LOW = 0x400000,
            RESULT_ETHER_RESIST_HIGH = 0x800000,
            RESULT_FRONT = 0x1000000, // where the attacker stands
            RESULT_BACK = 0x2000000,
            RESULT_SIDE = 0x4000000,
            RESULT_INSTANT_DEATH = 0x10000000,
            RESULT_SURVIVED = 0x20000000, // a skill or status kept the target alive
            RESULT_SET = 0x80000000 // goes with every bit that is set
        };

        // name-guess: bits of mFlags[1], what the move is and what was done for it.
        enum MoveFlag {
            MOVE_SPREAD = 0x1, // copy for another target (mParent)
            MOVE_FIRST_STRIKE = 0x2, // from behind on an enemy that did not fight yet
            MOVE_WORKED_OUT = 0x10,
            MOVE_GUARD_DONE = 0x20,
            MOVE_ROLLED = 0x40, // mRolls is filled
            MOVE_EVENT = 0x100,
            MOVE_ATTACK = 0x200, // plain attack
            MOVE_ARTS = 0x400,
            MOVE_TALENT_ARTS = 0x800,
            MOVE_DEFEATED = 0x1000,
            MOVE_SURVIVE_USED = 0x2000,
            MOVE_HEAL_USED = 0x4000, // the healing of a status with a number of hits was counted
            MOVE_BARRIER_USED = 0x8000,
            MOVE_DOUBLE_ATTACK = 0x1000000,
            MOVE_COUNTER = 0x2000000,
            MOVE_PRECALCULATING = 0x4000000,
            MOVE_PRECALCULATED = 0x8000000,
            MOVE_SET = 0x40000000 // goes with every bit that is set
        };

        u32 unk0;
        u32 mTargetId; // object id of the main target
        u32 mTargetIds[16]; // 0x08
        u32 mActionNo; // 1-based, 0 for none
        int mActBranch;
        CAttackParam* mArts;
        float mBaseDamage; // before the rates
        float mDamageRate; // sum of the bonuses, 1 = none
        float mDamage; // mBaseDamage * mDamageRate
        float mAddedDamage; // fixed part added to mDamage (statuses 223 and 224)
        float mFullDamage; // name-guess: damage before a status took its part, or the hp statuses 223 and 224 give the attacker
        float mTargetHp; // hp the target will have
        float mAttackerHp; // hp the attacker will have
        s16 mHitsLeft; // hits until a status with a hit count ends
        s16 mAbsorbLeft; // name-guess: damage BATTLE_STATUS_BARRIER still takes, -1 = used up
        CActorFlags mFlags[2]; //0x74
        u32 unk7C;
        u16 mSerial; // number of the move; status entries keep it as mMoveSerial
        // u32, as pushMove's copy leaves the gap at 0x82 out: with u8[0x34] it would copy it.
        // name-guess: the random numbers of a move, after what each is compared for.
        enum MoveRoll {
            ROLL_HEAL = 0, // part of the span of a healing
            ROLL_EVADE = 1, // evasion and armour
            ROLL_GUARD = 2,
            ROLL_TALENT_GAUGE = 3, // the talent gauge that a tension keeps or loses
            ROLL_DAMAGE = 4, // part of the span of the damage
            ROLL_CRITICAL = 5,
            ROLL_COUNTER = 6,
            ROLL_DOUBLE_ATTACK = 7,
            ROLL_MISS_SKILL = 8, // the skill that works on a miss
            ROLL_HIT_EFFECT = 9, // skills, gems and statuses that may work on a hit
            ROLL_TOLERANCE = 10, // half of the statuses of an element with half tolerance
            ROLL_STATUS = 11, // whether a status takes, and its random value
            ROLL_STATUS_GUARD = 12, // statuses that ward others off
            ROLL_COUNT = 13
        };
        u32 mRolls[ROLL_COUNT]; // 0x84: random numbers 0..99, by MoveRoll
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

        // The order of the assignments is that of the callers: scalars, then the two arrays, flags last.
        void init(){
            unk0 = 0;
            mTargetId = 0;
            mActionNo = 0;
            mActBranch = -1;
            mArts = nullptr;
            mBaseDamage = 0.0f;
            mDamageRate = 0.0f;
            mDamage = 0.0f;
            mAddedDamage = 0.0f;
            mFullDamage = 0.0f;
            unk7C = 0;
            mSerial = 0;
            mParent = nullptr;
            mTargetHp = 0.0f;
            mAttackerHp = 0.0f;
            mHitsLeft = 0;
            mAbsorbLeft = 0;
            std::memset(mTargetIds, 0, sizeof(mTargetIds));
            std::memset(mRolls, 0, sizeof(mRolls));
            mFlags[0].flags = 0;
            mFlags[1].flags = 0;
        }

        // One bit of the first flag word (ResultFlag).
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
            if (mFlags[0].flags & cf::CActorMove::RESULT_IMMUNE) type = DAMAGE_TYPE_IMMUNE;
            else if (mFlags[0].flags & cf::CActorMove::RESULT_GUARDED) type = DAMAGE_TYPE_GUARDED;
            else if (mFlags[0].flags & cf::CActorMove::RESULT_STATUS_RESISTED) type = DAMAGE_TYPE_RESISTED;
            else if (mFlags[0].flags & cf::CActorMove::RESULT_ABSORBED) type = DAMAGE_TYPE_RECOVERY;
            return type;
        }

        // Rounded damage (mDamage + mAddedDamage), 0 when it is negative or RESULT_REFLECTED is set.
        int getRoundedDamage() const {
            if (mDamage + mAddedDamage < 0.0f)
                return 0;
            if (mFlags[0].flags & cf::CActorMove::RESULT_REFLECTED)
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

        // name-guess: whether the art gives a buff or heals.
        bool isSupportArts() {
            CAttackParam* arts = mArts;
            if (arts != nullptr) {
                return isBuffStatus(arts->mStType) || isHealingStatus(arts->mStType, 1);
            }
            return false;
        }
    };

    //size: 0x52
    struct CActorStatRates {
        CActorStatRates() {
            std::memset(this, 0, sizeof(*this));
        }

        // Percent that is added to the value of the same name in CActorStats; the order is that of its members from hp on.
        s16 hp; s16 field_02; s16 tp; s16 maxHp;
        s16 field_08; s16 maxTp; s16 str; s16 agi;
        s16 eth; s16 dmgLow; s16 dmgHi; s16 atkPhy;
        s16 armPhy; s16 atkEth; s16 armEth; s16 field_1E;
        s16 evasion; s16 critRate; s16 critRateEth; s16 attLev;
        s16 attackSpeed; s16 hitRangeNear; s16 hitRangeFar; s16 attackAngle;
        s16 field_30; s16 guardCut; s16 guardRate; s16 doubleAttack;
        s16 counter; s16 actFailRate; s16 moveSpeed;
        s16 elem[8]; // elemPhx to elemRes9, copied as word pairs
        CElemToleranceTable elemTol;
    };

    // Battle values of an actor, size 0x78, named after the columns of the enemy, weapon and level tables. The field
    // widths are those of the copies in updateStats, setTableStats and setCurrentStats, which skip the holes at 0x22,
    // 0x3D and 0x59.
    struct CActorStats {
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
        float dmgLow;
        float dmgHi;
        s16 atkPhy; // name-guess: str with its bonus
        s16 armPhy;
        s16 atkEth; // name-guess: eth with its bonus
        s16 armEth;
        s16 field_34;
        s16 evasion; // column eva_rate
        s16 critRate;
        s16 critRateEth; // the same for ether attacks
        u8 attLev; // column att_lev, added to critRate
        float delay; // seconds between two attacks (enemy column delay, weapon column speed)
        float hitRangeNear;
        float hitRangeFar;
        float attackAngle; // name-guess: full angle in front in which an attack reaches
        float field_50;
        u8 guardCut; // name-guess: taken from the rate 0.5 of a guarded hit
        u8 guardRate; // column grd_rate
        u8 doubleAttack; // percent, column dbl_atk
        u8 counter; // percent, column cnt_atk
        u8 actFailRate; // name-guess: percent chance that status 7 stops an action
        // 0x59..0x5B padding
        float speedRate; // factor on the walking speed
        // Eight s16 values that some copies move as four words, hence both views.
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
            eth += bonus.eth;
            evasion += bonus.evasion;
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
            std::memset(this, 0, sizeof(*this));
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

        static const float sDefaultRate;

        float mTimed1; // goes down by mLoss1 a frame
        float mTimed2; // goes down by mLoss2 a frame
        float mLoss1;
        float mLoss2;
        float mFixed; // stays
        u32 mActorId;
    };

    // Hate for up to eight actors. A struct of its own: CActorParam's operator= copies it in one piece.
    struct CActorHateTable {
        CActorHate mEntries[8];
    };

    //size: 0x3384
    class CActorParam : public CActorState, public CBattleState, public CDebugState {
    public:
        // name-guess: bits of getElemTolDir(), sides from which the resistance counts in full.
        enum TolDirFlag {
            TOL_DIR_FRONT = 0x1,
            TOL_DIR_BACK = 0x2,
            TOL_DIR_SIDE = 0x4
        };

        enum { GUARD_IMMUNE = 0x8 }; // name-guess: bit of getDownGuard() and getFaintGuard()

        // name-guess: bits of mActorFlags, only those with a known meaning.
        enum ActorFlag {
            ACTOR_FLAG_DOWN_SHORTER = 0x20,
            ACTOR_FLAG_DOWN_LONGER = 0x40,
            ACTOR_FLAG_ONLY_CHAIN_DOWN = 0x80, // DOWN and FAINT only while a chain runs
            ACTOR_FLAG_FLIES = 0x100,
            ACTOR_FLAG_LEANS = 0x200, // sets ANIM_LEAN
            ACTOR_FLAG_LEANS_ALONG_HEADING = 0x400, // sets ANIM_LEAN_ALONG_HEADING
            ACTOR_FLAG_FIXED = 0x800, // keeps its place, does not turn to its target
            ACTOR_FLAG_IMMOBILE = 0x1000, // its speeds in the table are 0, no knock back
            ACTOR_FLAG_NOT_LISTED = 0x2000, // left out of the enemy lists
            ACTOR_FLAG_PIERCE_ARMOUR = 0x4000,
            ACTOR_FLAG_PIERCE_ALL_ARMOUR = 0x8000,
            ACTOR_FLAG_SWIMS = 0x10000,
            ACTOR_FLAG_HEIGHT_BONUS = 0x20000,
            ACTOR_FLAG_SPIKES = 0x40000, // mSpikeElem and the next are used
            ACTOR_FLAG_DISTANCE_TO_BODY = 0x80000, // see CfObject::OBJ_DISTANCE_TO_BODY
            ACTOR_FLAG_DAMAGE_FLOOR_SAFE = 0x100000, // ground that hurts does not hurt it
            ACTOR_FLAG_UNARMOURED = 0x200000, // no armour is worn
            ACTOR_FLAG_OF_LOCK = 0x800000, // one of the enemies of a gimmick lock (CfGimmickLock)
            ACTOR_FLAG_KILLED_BY_GROUND = 0x2000000, // by a fall or a damage floor, cannot be revived in battle
            ACTOR_FLAG_NO_REWARDS = 0x4000000, // killed itself, gives nothing
            ACTOR_FLAG_OUT_OF_BATTLE = 0x8000000
        };

        CActorParam(CObjectParam* objParam, CActorParamSkillTable* statusTable);
        CActorParam& operator=(CActorParam& src); // name-guess
    #pragma region vtable
        // Slots that set or read a value are named after its BDAT column (CfObjectEne loads the enemy table), the
        // others after what they do. A getter ending in 2 returns the same member as its neighbour, there may have been
        // a const overload. setValueNN and getValueNN are for members whose meaning is not known. 0x98/0x9C/0xA0 and
        // 0x360/0x364 are declared again here, they override those of CBattleState.
        virtual const char* getObjectName();   //0x98 (actor name; also overrides CObjectParam +0x40 in CfObjectActor)
        virtual CfObjectActor* getOwner();   //0x9C (base returns NULL; actors return self)
        virtual const CfObjectActor* getOwner() const;   //0xA0
        virtual void updateStats(CtrlObjectParamEntry* chara);   //0xA4: current stats = table stats + equipment + skills + statuses
        virtual void fillHpAndValue08(int flag);   //0xA8: sets (flag != 0) or adds the maximum
        virtual void revive(int val);   //0xAC: back to life with val hp, 0 = full
        virtual void clearRecasts();   //0xB0: recast time of every arts
        virtual void clearCasts();   //0xB4: cast time of every arts
        virtual void clearTimedStatuses();   //0xB8: ends the statuses that are not from equipment
        virtual void addTpForAttack(const CActorMove* move);  //0xBC: name-guess
        virtual void healOnCritical(const CActorMove* move);  //0xC0
        virtual void addTpForDamage(const CActorMove* move);  //0xC4: name-guess
        virtual void resetBattleValues();  //0xC8
        virtual void setIconType(u8 val);  //0xCC
        virtual u8 getIconType();  //0xD0
        virtual void setChestHeight(float val);  //0xD4
        virtual float getChestHeight();  //0xD8
        virtual void setFamily(u32 val);  //0xDC
        // name-guess: column "family" of the enemy table. Blows hardly hurt these two while they stand; the meaning of
        // the other families is not known.
        enum Family {
            FAMILY_ARMOURED = 1, // needs PIERCE_ARMOUR
            FAMILY_FULLY_ARMOURED = 2 // needs PIERCE_ALL_ARMOUR
        };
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
        virtual void setDownGauge(int val);  //0x168: gauge that ends in DOWN (its guard: column down_grd)
        virtual void addDownGauge(int delta);  //0x16C
        virtual void setDownGaugeMax(u16 val);  //0x170
        // int, not s16: notifyEntryUpdated passes the result on without a conversion.
        virtual int getDownGauge();  //0x174
        virtual int getDownGaugeMax();  //0x178
        virtual void clearDownGauge();  //0x17C
        virtual void setFaintGauge(int val);  //0x180: gauge that ends in FAINT (its guard: column faint_grd)
        virtual void addFaintGauge(int delta);  //0x184
        virtual void setFaintGaugeMax(u16 val);  //0x188
        virtual int getFaintGauge();  //0x18C
        virtual int getFaintGaugeMax();  //0x190
        virtual void clearFaintGauge();  //0x194
        virtual void setDownTime(float val);  //0x198
        virtual float getDownTime();  //0x19C
        virtual void endDown();  //0x1A0: lets BATTLE_STATUS_DOWN run out
        virtual void setFaintTime(float val);  //0x1A4
        virtual float getFaintTime();  //0x1A8
        virtual void endFaint();  //0x1AC: lets BATTLE_STATUS_FAINT run out
        virtual void setAttackDelay(float val);  //0x1B0
        virtual float getAttackDelay();  //0x1B4
        virtual void setHitRangeNear(float val);  //0x1B8
        virtual void setAttackAngle(float val);  //0x1BC: name-guess: full angle in front in which an attack reaches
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
        virtual void gainExpApSp(u32 exp, u32 ap, u32 sp);  //0x1F4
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
        virtual int getActFailRate(); //0x250
        virtual void setDetects(u32 val); //0x254
        // name-guess: how an enemy notices the party, see CtrlEnemy.
        enum Detect {
            DETECT_NONE = 0,
            DETECT_SIGHT = 1, // in front of it
            DETECT_SOUND = 2, // all around
            DETECT_ARTS = 3, // who uses arts
            DETECT_LOW_HP = 4
        };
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
        virtual CActorParamSkillTable* getSkillTable() { return mSkillTable; } //0x290
        virtual CActorParamSkillTable* getSkillTable2(); //0x294
        virtual CActorMove* getMove(); //0x298: the move at the current index
        virtual CActorMove* getMoveAt(int index); //0x29C: indexed entry into mMoves
        virtual CActorMove* getMoveSnapshot(); //0x2A0: copy of the move as it started
        virtual CActorMove* getSelectedMove(); //0x2A4: name-guess: the move picked by the control or a vision, copied into getMove() when it starts
        virtual int getMoveIndex(); //0x2A8
        virtual void resetMoveIndex(); //0x2AC
        virtual void clearAllMoves(); //0x2B0: the selected move too
        virtual void clearMoves(); //0x2B4
        virtual void pushMove(); //0x2B8
        virtual bool isDead(); //0x2BC: name-guess: no hp left, or DEFEATED or GONE
        virtual u32 getLastTargetId(); //0x2C0: the target of the last tick
        virtual void addHate(CfObjectActor* target, float fixed, float timed1, float timed2); //0x2C4
        virtual void clearHate(u32 id); //0x2C8: keeps the entry
        virtual void clearAllHate(); //0x2CC
        virtual void removeHateEntry(u32 id); //0x2D0
        virtual CActorHate* findHateEntry(unsigned int actorId); //0x2D4
        virtual CActorHate* getHateTable(unsigned long idx);  // one entry
        virtual void setHateTable(const CActorHateTable* table); //0x2DC: copies the whole table into mHateTable
        virtual CActorHateTable* getHateTable(); //0x2E0
        virtual void initHateTable(); //0x2E4
        virtual u32 findMostHated(); //0x2E8: actor id with the highest hate
        virtual u32 findLeastHated(); //0x2EC: actor id with the lowest hate
        virtual const CTensionGauge* getTensionGauge() const; //0x2F0
        virtual CTensionGauge* getTensionGauge(); //0x2F4
        virtual void addTension(int amount); //0x2F8
        virtual void setTensionValue(int value); //0x2FC
        virtual s16 getTensionValue(); //0x300
        virtual void setTensionLevel(int level); //0x304
        virtual int getTensionLevel(); //0x308
        virtual void addTensionLevel(int delta); //0x30C
        virtual void subTensionLevel(int levels); //0x310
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
        virtual void onStatsUpdate(); //0x348: empty in every class; called when the stats are updated
        virtual void addEquipStats(CtrlObjectParamEntry* chara); //0x34C
        virtual void updateHateEntries(float frames); //0x350
        virtual void updateRecasts(float step); //0x354: counts cast and recast times down
        virtual void updateStatusEntries(float dt); //0x358
        virtual int levelUp(); //0x35C: CfObjectPc: one level if the experience is enough, returns 1 then
        virtual void notifyEntryUpdated(CBattleStateEntry* entry); //0x360
        virtual void notifyEntryRemoved(CBattleStateEntry* entry = nullptr); //0x364
        virtual void setLastTargetId(u32 val); //0x368
    #pragma endregion

    bool isCounterRoll(s32 roll) { return roll < (s32)getCounterRate(); } // the move's 0-99 roll against the byte at +0x183B
    // Once per frame. saveState: also keeps the object state as the one of the last frame.
    void updateTick(int saveState, float frames);
    bool isDoubleAttackRoll(s32 roll) { return roll < (s32)getDoubleAttackRate(); } // the move's 0-99 roll against the byte at +0x183A

        CObjectParam* mObjectParam;
        CActorParamSkillTable* mSkillTable;
        CActorParamSkillTable* statusTable() { return mSkillTable; } // name-guess
        s32 mSize;
        float mScale;
        u32 mFamily;         // Family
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
        s16 mDownGauge; // full = BATTLE_STATUS_DOWN (column down_grd guards against it)
        s16 mDownGaugeMax;
        float mDownTime;
        s16 mFaintGauge; // full = BATTLE_STATUS_FAINT (column faint_grd guards against it)
        s16 mFaintGaugeMax;
        float mFaintTime;
        s32 mDetects;          // 0x161C way of noticing, Detect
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
    };

// Resistance to an element.
inline s16 getElementResist(const cf::CActorStats* bs, int cat) {
    switch (cat) {
        case cf::ELEMENT_FIRE: return bs->elemRes4;
        case cf::ELEMENT_WATER: return bs->elemRes5;
        case cf::ELEMENT_ELECTRIC: return bs->elemRes6;
        case cf::ELEMENT_ICE: return bs->elemRes7;
        case cf::ELEMENT_WIND: return bs->elemRes8;
        case cf::ELEMENT_EARTH: return bs->elemRes9;
        default: return 0;
    }
}
// Whether the tolerance bit of the element is set in column `idx`. CBattleManager.cpp has the same with a u8 mask
// (resistBit).
inline bool toleratesElement(const cf::CActorStats* bs, int idx, int cat) {
    switch (cat) {
    case 1: case 2: case 3: return (bs->elemTol.mEntries[idx].mBits & cf::CElemTolerance::TOLERATES_PHYSICAL) != 0;
    case cf::ELEMENT_FIRE: return (bs->elemTol.mEntries[idx].mBits & cf::CElemTolerance::TOLERATES_FIRE) != 0;
    case cf::ELEMENT_WATER: return (bs->elemTol.mEntries[idx].mBits & cf::CElemTolerance::TOLERATES_WATER) != 0;
    case cf::ELEMENT_ELECTRIC: return (bs->elemTol.mEntries[idx].mBits & cf::CElemTolerance::TOLERATES_ELECTRIC) != 0;
    case cf::ELEMENT_ICE: return (bs->elemTol.mEntries[idx].mBits & cf::CElemTolerance::TOLERATES_ICE) != 0;
    case cf::ELEMENT_WIND: return (bs->elemTol.mEntries[idx].mBits & cf::CElemTolerance::TOLERATES_WIND) != 0;
    case cf::ELEMENT_EARTH: return (bs->elemTol.mEntries[idx].mBits & cf::CElemTolerance::TOLERATES_EARTH) != 0;
    default: return false;
    }
}
// name-guess: columns of CActorStats::elemTol, what an element does to the actor.
enum ToleranceColumn {
    TOLERANCE_HALVES = 0,
    TOLERANCE_IMMUNE = 1,
    TOLERANCE_ABSORBS = 2
};
// The same, or the resistance has reached `threshold`.
inline int resistsElement(const cf::CActorStats* bs, int column, int element, int threshold) {
    switch (element) {
    case 1: case 2: case 3: return toleratesElement(bs, column, element);
    case cf::ELEMENT_NONE: return 0;
    default:
        if (getElementResist(bs, element) >= threshold) return 1;
        return toleratesElement(bs, column, element);
    }
}
// Effect of a hit by an element.
inline u32 getElementHitEffect(int cat) {
    switch (cat) {
        case cf::ELEMENT_FIRE: return 0x42;
        case cf::ELEMENT_WATER: return 0x4C;
        case cf::ELEMENT_ELECTRIC: return 0x44;
        case cf::ELEMENT_ICE: return 0x46;
        case cf::ELEMENT_WIND: return 0x4A;
        case cf::ELEMENT_EARTH: return 0x48;
        default: return 0;
    }
}

inline u32 cf::CActorParam::getFamily() { return mFamily; }
inline u32 cf::CActorParam::getLevel() { return mCurrentStats.level; }
inline s32* cf::CActorParam::getDetects() { return &mDetects; }
inline bool cf::CActorParam::isAssist() { return !!mAssist; }
inline float* cf::CActorParam::getSearchRange() { return &mSearchRange; }
inline float* cf::CActorParam::getSearchAngle() { return &mSearchAngle; }
inline cf::CArtsSet* cf::CActorParam::getArtsSet() { return &mArtsSet; }
}

inline void cf::CActorParam::setLastTargetId(u32 val) { this->mLastTargetId = val; }
inline int cf::CActorParam::levelUp() { return 0; }
inline void cf::CActorParam::onStatsUpdate() {}
inline u32 cf::CActorParam::getDropVlb() { return this->mDropVlb; }
inline float cf::CActorParam::getFrontAngle() { return this->mFrontAngle; }
inline float cf::CActorParam::getFrontAngleRest() {
    return ml::pi - this->mFrontAngle;
}
inline float cf::CActorParam::getFrontAngle2() { return this->mFrontAngle; }
inline u16* cf::CActorParam::getDownGuard() { return &this->mDownGuard; }
inline u16* cf::CActorParam::getFaintGuard() { return &this->mFaintGuard; }
inline u32 cf::CActorParam::getValue336C() { return this->unk336C; }
inline void cf::CActorParam::setValue336C(u32 val) { this->unk336C = val; }
inline const CTensionGauge* cf::CActorParam::getTensionGauge() const { return &this->mTension; }
inline void cf::CActorParam::initHateTable() {
    for (int i = 0; i < 8; i++) {
        mHateTable.mEntries[i].init();
    }
}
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
inline cf::CActorParamSkillTable* cf::CActorParam::getSkillTable2() { return this->mSkillTable; }
inline cf::CAttackSet* cf::CActorParam::getAttackSet2() { return &this->mAttackSet; }
inline void cf::CActorParam::setAttackSet(const cf::CAttackSet* src) {
    this->mAttackSet = *src;
}
inline cf::CArtsSet* cf::CActorParam::getArtsSet2() { return &this->mArtsSet; }
inline void cf::CActorParam::setArtsSet(const cf::CArtsSet* src) {
    this->mArtsSet = *src;
}
inline int cf::CActorParam::getActFailRate() {
    return this->mCurrentStats.actFailRate;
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
// Experience, arts points and skill points (the last ones go to the skill table, if there is one).
inline void cf::CActorParam::gainExpApSp(u32 val, u32 argA, u32 argB) {
    this->addExp(val);
    this->addAp(argA);
    cf::CActorParamSkillTable* table = this->mSkillTable;
    if (table != nullptr) {
        table->AddRowSp(table->mActiveSlot, argB);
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
inline void cf::CActorParam::addHpRatio(float val) {
    this->addHp(this->mCurrentStats.maxHp * val);
}
// Rounds to the nearest whole number; less than 1 is 0. applyDamage (CfObjectActor.cpp) ends the same way.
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
// Not below 0. The second comparison is always false: it compares the amount with itself, probably a mistake for the
// maximum.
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

// Battle-status word probe: tests the actor's status flags against `id`
// (raw bitmask window outside [0x800,0x807], per-category dispatch inside).
// `flags` points at the actor's u32 flag word.
bool testActorStatus(cf::CActorState* obj, u32* flags, u32 id);

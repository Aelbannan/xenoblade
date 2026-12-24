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
    struct CActorParam_UnkStruct6 {
        CActorParam_UnkStruct6(){
            unk0 = 0;
        }
    
        u8 unk0;
    };

    struct CActorParam_Bitflags {
        CActorParam_Bitflags() { flags = 0; }
        u32 flags;
    };

    //size: 0xBC
    //
    // pack(4): the u64 alias view below would otherwise give the union 8-byte
    // alignment, which pads the member to 0xC0 and 8-aligns it in CActorParam
    // (retail stride/base are 0xBC / 0x2A84). Retail accesses the q* words as
    // lwz pairs, so the packed form matches its codegen too.
#pragma pack(push, 4)
    struct CActorParam_UnkStruct1 {
        u32 unk0;
        u32 unk4;
        u32 unk8[16]; // 0x08: participant actor ids
        u32 unk48;
        int unk4C;
        CAttackParam* unk50;
        float unk54;
        float unk58;
        float unk5C;
        float unk60;
        float unk64;
        float unk68;
        float unk6C;
        s16 unk70;
        s16 unk72;
        CActorParam_Bitflags mFlagsArray[2]; //0x74
        u32 unk7C;
        u16 unk80;
        // +0x82..+0x83 is padding: CActorParam_UnkVirtualFunc137's inline
        // struct copy skips it, so unk84 is declared as a u32 array (the
        // 4-byte alignment forces the gap as natural padding that MWCC's
        // member-wise struct copy omits) instead of u8[0x34].
        u32 unk84[13]; // 0x84..0xB7
        CActorParam_UnkStruct1* unkB8;  // 0xB8 parent move this chained copy was spread from
        // name-guess: object id of the main target, 0 for none.
        u32 getMainTargetId() const { return unk4; }
        // name-guess: whether the main target (unk4) is in the target list.
        bool isMainTargetListed() const {
            for (int i = 0; i < 16; i++) {
                u32 id = unk8[i];
                if (id == unk4) {
                    return true;
                }
            }
            return false;
        }
        CActorParam_UnkStruct1() {
            init();
        }

        // Retail order (CActorParam ctor, CBattleManager::updateBattleAction's
        // local, CtrlAct's three dispatch resets): scalars, then the unk8 and
        // unk84 wipes, flags last.
        void init(){
            unk0 = 0;
            unk4 = 0;
            unk48 = 0;
            unk4C = -1;
            unk50 = 0;
            unk54 = 0.0f;
            unk58 = 0.0f;
            unk5C = 0.0f;
            unk60 = 0.0f;
            unk64 = 0.0f;
            unk7C = 0;
            unk80 = 0;
            unkB8 = 0;
            unk68 = 0.0f;
            unk6C = 0.0f;
            unk70 = 0;
            unk72 = 0;
            std::memset(unk8, 0, sizeof(unk8));
            std::memset(unk84, 0, sizeof(unk84));
            mFlagsArray[0].flags = 0;
            mFlagsArray[1].flags = 0;
        }

        // One bit of the first flag word (Flags_74).
        u32 testFlag(u32 bit) const {
            return mFlagsArray[0].flags & bit;
        }

        // One bit of the second flag word.
        u32 testFlag1(u32 bit) const {
            return mFlagsArray[1].flags & bit;
        }

        // Damage-display type of the hit, from its flags.
        u32 getDamageType() const {
            u32 type = 0;
            if (mFlagsArray[0].flags & 0x1000) type = 7;
            else if (mFlagsArray[0].flags & 0x2) type = 5;
            else if (mFlagsArray[0].flags & 0x10) type = 6;
            else if (mFlagsArray[0].flags & 0x800) type = 3;
            return type;
        }

        // The selected arts is in a state that allows a battle voice line.
        // Rounded damage (unk5C + unk60): 0 when negative or when the 0x80
        // flag suppresses it.
        int getRoundedDamage() const {
            if (unk5C + unk60 < 0.0f)
                return 0;
            if (mFlagsArray[0].flags & 0x80)
                return 0;
            return ml::math::round(unk5C + unk60);
        }

        // Same arts / attack param as another move block.
        bool isSameMove(CActorParam_UnkStruct1* other) {
            if ((s32)unk48 == (s32)other->unk48 && unk50 == other->unk50) {
                return true;
            }
            return false;
        }

        // The block's own id appears among its participant ids.
        bool hasParticipant() {
            for (int i = 0; i < 16; i++) {
                u32 id = unk8[i];
                if (id == unk4) {
                    return true;
                }
            }
            return false;
        }

        bool isArtsActive() {
            CAttackParam* arts = unk50;
            if (arts != NULL) {
                return isBattleStatusKind0(arts->unk48) || isArtsUsable(arts->unk48, 1);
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
    struct CActorParam_UnkStruct4 {
        CActorParam_UnkStruct4() {
            std::memset(this, 0, sizeof(*this)); //wtf??
        }

        s16 field_00; s16 field_02; s16 field_04; s16 field_06;
        s16 field_08; s16 field_0A; s16 field_0C; s16 field_0E;
        s16 field_10; s16 field_12; s16 field_14; s16 field_16;
        s16 field_18; s16 field_1A; s16 field_1C; s16 field_1E;
        s16 field_20; s16 field_22; s16 field_24; s16 field_26;
        s16 field_28; s16 field_2A; s16 field_2C; s16 field_2E;
        s16 field_30; s16 field_32; s16 field_34; s16 field_36;
        s16 field_38; s16 field_3A; s16 field_3C;
        s16 field_3E[8]; // copied as word pairs, like CActorParam_UnkStruct3::field_60..6E
        CActorParam_UnkStruct6 unk4E[4];
    };
#pragma pack(pop)

    //size: 0x78
    //
    // The +0x1650/+0x17E4 arts/param block. Field split recovered from the
    // retail memberwise copies (resetArtsStatus copies 0x1650 -> 0x17E4,
    // CActorParam_UnkVirtualFunc92/98 copy whole blocks): MWCC copies each
    // declared field with its own width and skips the three interior padding
    // holes (0x22, 0x3D, 0x59), which is exactly the retail load/store set.
    struct CActorParam_UnkStruct3 {
        // Out of line in CActorParam.cpp (inlined into the CActorParam ctor
        // there, called from CVisionSlot's).
        CActorParam_UnkStruct3();

        u32 field_00;   // 0x00 (CActorParam_getActorLevel)
        float field_04; // 0x04 (CActorParam_getHp)
        float field_08;
        float field_0C;
        float field_10;
        float field_14;
        float field_18;
        s16 field_1C;
        s16 field_1E;
        s16 field_20;
        // 0x22..0x23 padding
        float field_24;
        float field_28;
        s16 field_2C;
        s16 field_2E;
        s16 field_30;
        s16 field_32;
        s16 field_34;
        s16 field_36;
        // s16 (retail reads the two entry counters sign-extended).
        s16 unk38;
        s16 unk3A;
        u8 field_3C;
        // 0x3D..0x3F padding
        float field_40;
        float field_44;
        float field_48;
        float field_4C; // getMoveRate
        float field_50;
        u8 field_54;
        u8 field_55;
        u8 field_56;
        u8 field_57;
        u8 field_58;
        // 0x59..0x5B padding
        float field_5C;
        // 0x60..0x6F: eight s16 counters; the arts-param copies move this
        // range as four words (retail lwz/stw), so both views are declared.
        union {
            struct {
                s16 field_60;
                s16 field_62;
                s16 field_64;
                s16 field_66;
                s16 field_68;
                s16 field_6A;
                s16 field_6C;
                s16 field_6E;
            };
            u32 field_60w[4];
        };
        CActorParam_UnkStruct6 unk70[4];
        CActorParam_Bitflags field_74;

        int getValue3C() const { return field_3C; }

        // Adds the bonus values of a second block.
        void add(const CActorParam_UnkStruct3& bonus) {
            field_00 += bonus.field_00;
            field_1C += bonus.field_1C;
            field_1E += bonus.field_1E;
            field_36 += bonus.field_36;
            field_20 += bonus.field_20;
            field_34 += bonus.field_34;
            field_55 += bonus.field_55;
            field_56 += bonus.field_56;
            field_57 += bonus.field_57;
            field_60 += bonus.field_60;
            field_62 += bonus.field_62;
            field_2E += bonus.field_2E;
            field_32 += bonus.field_32;
        }

        // Keeps the three main stats above a share of the base values.
        void keepMinimum(const CActorParam_UnkStruct3& base) {
            if (field_1C < 0.7f * base.field_1C) field_1C = 0.7f * base.field_1C;
            if (field_20 < 0.7f * base.field_20) field_20 = 0.7f * base.field_20;
            if (field_1E < 0.5f * base.field_1E) field_1E = 0.5f * base.field_1E;
        }
    };

    //size: 0x18
    struct CActorParam_UnkStruct5 {
        CActorParam_UnkStruct5(){
            std::memset(this, 0, sizeof(*this)); //wtf??
        }

        void init(){
            unk14 = 0;
            unk4 = 0;
            unk0 = 0;
            unkC = 0;
            unk8 = 0;
            unk10 = 0;
        }

        void reset() {
            unk4 = 0.0f;
            unk0 = 0.0f;
            unkC = 0.0f;
            unk8 = 0.0f;
            unk10 = sDefaultRate;
        }

        static const float sDefaultRate; // retail .sdata2 0x806677E0

        float unk0;
        float unk4;
        float unk8;
        float unkC;
        float unk10;
        u32 unk14;
    };

    // 8-slot hate table (entries keyed by actor id, unk14).  A struct of its
    // own: CActorParam_copyAll copies it with one block assignment (retail
    // 0xC0-byte lwzu/stwu loop), not element by element.
    struct CActorParamHateTable {
        CActorParam_UnkStruct5 mEntries[8];
    };

    // The declared layout below matches retail field for field (verified with
    // an offsetof probe against every retail displacement).

    // u32<->double conversion helper: pins the 0x4330000080000000 magic to
    // the named sdata2 constant instead of an MWCC-synthesised pool entry
    // (same convention as F64Conv in CtrlAct.hpp). Used by
    // CActorParam_applyStatusHeal.

    //size: 0x3384
    class CActorParam : public CActorState, public CBattleState, public CDebugState {
    public:
        CActorParam(CObjectParam* objParam, CActorParamStatusTable* statusTable);
    #pragma region vtable
        // 0x98/0x9C/0xA0 and 0x360/0x364 re-declare CBattleState slots
        // (CBattleState is the secondary base at +0x8, so MWCC appends them to
        // this tail and points the CBattleState slots at @8@ thunks).
        virtual void* CObjectParam_getParamPtr();   //0x98 (actor name; also overrides CObjectParam +0x40 in CfObjectActor)
        virtual CfObjectActor* CBattleState_getOwner();   //0x9C (base returns NULL; actors return self)
        virtual const CfObjectActor* CBattleState_getOwner() const;   //0xA0
        virtual void CActorParam_resetArtsStatus(CtrlObjectParamEntry* arts);   //0xA4
        virtual void CActorParam_commitArtsStatus(int flag);   //0xA8
        virtual void CActorParam_UnkVirtualFunc6(int val);   //0xAC
        virtual void CActorParam_setupActorState();   //0xB0
        virtual void CActorParam_resetArtsMatrix();   //0xB4
        virtual void CActorParam_refreshBattleStatus();   //0xB8
        virtual void CActorParam_applyTargetEvent(const CActorParam_UnkStruct1* move);  //0xBC
        virtual void CActorParam_applyStatusHeal(const CActorParam_UnkStruct1* move);  //0xC0
        virtual void CActorParam_applyEventStatus(const CActorParam_UnkStruct1* move);  //0xC4
        virtual void CActorParam_resetGaugesAndRefresh();  //0xC8
        virtual void CActorParam_setStatByte(u8 val);  //0xCC
        virtual u8 CActorParam_UnkVirtualFunc15();  //0xD0
        virtual void CActorParam_setStatScale(float val);  //0xD4
        virtual float CActorParam_UnkVirtualFunc17();  //0xD8
        virtual void CActorParam_setActorType(u32 val);  //0xDC (was UnkVirtualFunc18)
        virtual u32 CActorParam_getActorType();  //0xE0
        virtual void CActorParam_setEnemyType(u32 val);  //0xE4 (was UnkVirtualFunc20)
        virtual void CActorParam_setScale(float val);  //0xE8
        virtual int CActorParam_UnkVirtualFunc22() { return unk15E4; }  //0xEC
        virtual float CActorParam_getScale();  //0xF0
        virtual void CActorParam_UnkVirtualFunc24(u32 val);  //0xF4
        virtual void CActorParam_UnkVirtualFunc25(u32 val);  //0xF8
        virtual u32 CActorParam_getArtsLevel();  //0xFC
        virtual void CActorParam_UnkVirtualFunc27(u32 val);  //0x100
        virtual void CActorParam_UnkVirtualFunc28(u32 val);  //0x104
        virtual u32 CActorParam_getActorLevel();  //0x108
        virtual void CActorParam_UnkVirtualFunc30(float val);  //0x10C
        virtual void CActorParam_UnkVirtualFunc31(float amount);  //0x110
        virtual float CActorParam_UnkVirtualFunc32();  //0x114
        virtual void CActorParam_setHp(float val);  //0x118
        virtual void CActorParam_addHp(float value);  //0x11C
        virtual void CActorParam_applyDamage(float value, int a, int b, int c);  //0x120
        virtual void CActorParam_UnkVirtualFunc36(float val);  //0x124
        virtual float CActorParam_getHp();  //0x128
        virtual float CActorParam_getDamageScale();  //0x12C
        virtual float CActorParam_UnkVirtualFunc39();  //0x130
        virtual void CActorParam_applyStoredHp();  //0x134
        virtual void CActorParam_UnkVirtualFunc41(float val);  //0x138
        virtual void CActorParam_UnkVirtualFunc42(float val);  //0x13C
        virtual float CActorParam_UnkVirtualFunc43();  //0x140
        virtual float CActorParam_UnkVirtualFunc44();  //0x144
        virtual float CActorParam_UnkVirtualFunc45();  //0x148
        virtual void CActorParam_applyStoredHitCharge();  //0x14C
        virtual void CActorParam_setTensionPoints(float val);  //0x150
        virtual void CActorParam_addArtsGauge(float delta);  //0x154
        virtual float CActorParam_getArtsGauge();  //0x158
        virtual float CActorParam_UnkVirtualFunc50();  //0x15C
        virtual float CActorParam_UnkVirtualFunc51();  //0x160
        virtual void CActorParam_applyStoredArtsGauge();  //0x164
        virtual void CActorParam_UnkVirtualFunc53(int val);  //0x168
        virtual void CActorParam_addGauge(int delta);  //0x16C
        virtual void CActorParam_setGaugeFlagA(u16 val);  //0x170
        // int (not s16): Unk179 passes the getter result to Unk54 via mr r4,r3;
        // s16 forces MWCC to insert extsh and breaks the 0x94 match.
        virtual int CActorParam_getGauge();  //0x174
        virtual int CActorParam_getGaugeMax();  //0x178
        virtual void CActorParam_clearGauge();  //0x17C
        virtual void CActorParam_UnkVirtualFunc59(int val);  //0x180
        virtual void CActorParam_addSecondGauge(int delta);  //0x184
        virtual void CActorParam_setGaugeFlagB(u16 val);  //0x188
        virtual int CActorParam_getSecondGauge();  //0x18C
        virtual int CActorParam_getSecondGaugeMax();  //0x190
        virtual void CActorParam_clearSecondGauge();  //0x194
        virtual void CActorParam_setGaugeRateA(float val);  //0x198
        virtual float CActorParam_UnkVirtualFunc66();  //0x19C
        virtual void CActorParam_resetGaugeBattleEntry();  //0x1A0
        virtual void CActorParam_setGaugeRateB(float val);  //0x1A4
        virtual float CActorParam_UnkVirtualFunc69();  //0x1A8
        virtual void CActorParam_resetSecondGaugeBattleEntry();  //0x1AC
        virtual void CActorParam_UnkVirtualFunc71(float val);  //0x1B0
        virtual float CActorParam_UnkVirtualFunc72();  //0x1B4
        virtual void CActorParam_UnkVirtualFunc73(float val);  //0x1B8
        virtual void CActorParam_setMoveRate(float val);  //0x1BC
        // Retail dispWeapon leaves a booleanized int in r4 into the bctr
        // (ocUnit.cpp); the CfObjectEne Fv impl ignores it.
        virtual f32* CActorParam_UnkVirtualFunc75();  //0x1C0
        virtual f32* CActorParam_getMoveRate();  //0x1C4
        virtual void CActorParam_UnkVirtualFunc77(float val);  //0x1C8
        virtual void CActorParam_UnkVirtualFunc78(float val);  //0x1CC
        virtual float* CActorParam_UnkVirtualFunc79();  //0x1D0
        virtual float* CActorParam_UnkVirtualFunc80();  //0x1D4
        virtual void CActorParam_setSpentCurrency(u32 val);  //0x1D8
        virtual void CActorParam_addSpentCurrency(u32 val);  //0x1DC
        virtual void CActorParam_addAccumCurrency(u32 addend);  //0x1E0
virtual u32 CActorParam_getTotalCurrency();  //0x1E4
        virtual u32 CActorParam_getSpentCurrency();  //0x1E8
        virtual int CActorParam_getCurrencyBalance();  //0x1EC
        virtual s32 CActorParam_getLevelExp();  //0x1F0
        virtual void CActorParam_UnkVirtualFunc88(u32 a, u32 b, u32 c);  //0x1F4
        virtual void CActorParam_setSecondCurrency(u32 val) { unk1608 = val; }  //0x1F8 (was UnkVirtualFunc89)
        virtual void CActorParam_addSecondCurrency(u32 val);  //0x1FC
        virtual u32 CActorParam_getSecondCurrency() { return unk1608; }  //0x200 (was UnkVirtualFunc91)
        virtual void CActorParam_UnkVirtualFunc92(const CActorParam_UnkStruct3* src);  //0x204
        virtual CActorParam_UnkStruct3* CActorParam_UnkVirtualFunc93();  //0x208
        virtual CActorParam_UnkStruct3* CActorParam_getArtsDataBlock();  //0x20C
        virtual CActorParam_UnkStruct3* CActorParam_getStatusSyncBlock();  //0x210 (retail impl returns the +0x16C8 block)
        virtual CActorParam_UnkStruct4* CActorParam_getArtsSyncBlock();  //0x214 (was UnkVirtualFunc96; retail impl returns the +0x1740 block)
        virtual CActorParam_UnkStruct4* CActorParam_UnkVirtualFunc97();  //0x218
        virtual void CActorParam_UnkVirtualFunc98(const CActorParam_UnkStruct3* src);  //0x21C
        virtual CActorParam_UnkStruct3* CActorParam_UnkVirtualFunc99();  //0x220
        virtual CActorParam_UnkStruct3* CActorParam_getBattleParams(); //0x224
virtual CActorParam_UnkStruct3* CActorParam_getBaseStats(); //0x228 (returns the +0x185c block)
virtual CActorParam_UnkStruct4* CActorParam_getBonusStats(); //0x22C (returns the +0x18d4 block)
        virtual void CActorParam_refreshBattleAction(); //0x230 (was UnkVirtualFunc103)
        virtual float* CActorParam_UnkVirtualFunc104(); //0x234
        virtual void CActorParam_UnkVirtualFunc105(float val); //0x238
        virtual float CActorParam_UnkVirtualFunc106(); //0x23C
        virtual void CActorParam_UnkVirtualFunc107(u8 val); //0x240
        virtual void CActorParam_UnkVirtualFunc108(u8 val); //0x244
        virtual u32 CActorParam_UnkVirtualFunc109(); //0x248
        virtual u32 CActorParam_UnkVirtualFunc110(); //0x24C
        virtual int CActorParam_UnkVirtualFunc111(); //0x250
        virtual void CActorParam_setParam161C(u32 val); //0x254 (was UnkVirtualFunc112)
        virtual s32* CActorParam_UnkVirtualFunc113(); //0x258
        virtual void CActorParam_setFlag1628(u8 val); //0x25C (was UnkVirtualFunc114)
        virtual bool CActorParam_UnkVirtualFunc115(); //0x260
        virtual void CActorParam_setGaugeFloat(float val); //0x264
        virtual float* CActorParam_UnkVirtualFunc117(); //0x268
        virtual void CActorParam_setGauge1624(float val); //0x26C (was UnkVirtualFunc118)
        virtual float* CActorParam_UnkVirtualFunc119(); //0x270
        virtual void CActorParam_copyArtsSetBlock(const CArtsSet* src); //0x274 (was UnkVirtualFunc120)
        virtual CArtsSet* CActorParam_getArtsSetBlock(); //0x278 (was UnkVirtualFunc121; +0x19e8 block)
        virtual CArtsSet* CActorParam_getArtsSet(); //0x27C
        virtual void CActorParam_copyAtkSetBlock(const CAttackSet* src); //0x280 (was UnkVirtualFunc123)
        virtual CAttackSet* CActorParam_getAtkSetBlock(); //0x284 (was UnkVirtualFunc124; +0x2740 block)
        virtual CAttackSet* CActorParam_getArtsSlotIds(); //0x288
        virtual CActorParam* CActorParam_getCopyParam(); //0x28C
        virtual CActorParamStatusTable* CActorParam_getStatusTable() { return unk15E0; } //0x290
        virtual CActorParamStatusTable* CActorParam_UnkVirtualFunc128(); //0x294
        virtual CActorParam_UnkStruct1* CActorParam_getBattleStats(); //0x298
        virtual CActorParam_UnkStruct1* CActorParam_getStatsEntry(int index); //0x29C: indexed entry into unk2A84
        virtual CActorParam_UnkStruct1* CActorParam_getStagingStats(); //0x2A0: unk31DC work slot, snapshot dest
        virtual CActorParam_UnkStruct1* CActorParam_getMoveRecord(); //0x2A4
        virtual int CActorParam_getStatsSlot(); //0x2A8
        virtual void CActorParam_resetStatsSlot(); //0x2AC (was UnkVirtualFunc134)
        virtual void CActorParam_reinitBattleStats(); //0x2B0
        virtual void CActorParam_initBattleStats(); //0x2B4
        virtual void CActorParam_UnkVirtualFunc137(); //0x2B8
        virtual bool CActorParam_isBattleLocked(); //0x2BC
        virtual u32 CActorParam_UnkVirtualFunc139(); //0x2C0
        virtual void CActorParam_addHate(CfObjectActor* target, float x, float y, float z); //0x2C4
        virtual void CActorParam_resetGaugeEntry(u32 id); //0x2C8
        virtual void CActorParam_resetAllGaugeEntries(); //0x2CC
        virtual void CActorParam_UnkVirtualFunc143(u32 id); //0x2D0
        virtual CActorParam_UnkStruct5* CActorParam_findGaugeEntry(unsigned int arg); //0x2D4
        virtual CActorParam_UnkStruct5* CActorParam_getHateTable(unsigned long idx); //0x2D8: one entry (retail emits it next to its overload at 0x2E0)
        virtual void CActorParam_setHateTable(const CActorParamHateTable* table); //0x2DC: copies the whole table into unk1928
        virtual CActorParamHateTable* CActorParam_getHateTable(); //0x2E0
        virtual void CActorParam_resetGaugeEntries(); //0x2E4 (was UnkVirtualFunc148)
        virtual u32 CActorParam_findMaxGaugeEntry(); //0x2E8: actor id with the highest hate
        virtual u32 CActorParam_findMinGaugeEntry(); //0x2EC: actor id with the lowest hate
        virtual const CTensionGauge* CActorParam_getTensionGauge() const; //0x2F0
        virtual CTensionGauge* CActorParam_getTensionGauge(); //0x2F4
        virtual void CActorParam_accumulateTension(int arg); //0x2F8
        virtual void CActorParam_raiseTensionValue(int arg); //0x2FC
        virtual s16 CActorParam_UnkVirtualFunc155(); //0x300
        virtual void CActorParam_resetTensionState(int arg); //0x304
        virtual int CActorParam_getStatusCount(); //0x308
        virtual void CActorParam_UnkVirtualFunc158(int delta); //0x30C
        virtual void CActorParam_UnkVirtualFunc159(int arg); //0x310
        virtual void CActorParam_initStatusCounter(); //0x314
        virtual void CActorParam_UnkVirtualFunc161(u32 val); //0x318
        virtual u32 CActorParam_UnkVirtualFunc162(); //0x31C
        virtual u16* CActorParam_UnkVirtualFunc163(); //0x320
        virtual u16* CActorParam_getActorModeFlags(); //0x324
        virtual u16* CActorParam_getBattleHitFlags(); //0x328
        virtual void CActorParam_UnkVirtualFunc166(); //0x32C
        virtual void CActorParam_UnkVirtualFunc167() {} //0x330
        virtual void CActorParam_setHitRange(float val); //0x334 (was UnkVirtualFunc168)
        virtual float CActorParam_UnkVirtualFunc169(); //0x338
        virtual float CActorParam_UnkVirtualFunc170(); //0x33C
        virtual float CActorParam_UnkVirtualFunc171(); //0x340
        virtual u32 CActorParam_UnkVirtualFunc172(); //0x344
        virtual void CActorParam_UnkVirtualFunc173(); //0x348
        // Retail symbol is Fv; real ABI passes arts/char-data in r4 (cf::CtrlObjectParamEntry*).
        virtual void CActorParam_applyArtsStats(CtrlObjectParamEntry* arts); //0x34C
        virtual void CActorParam_updateHateEntries(float dt); //0x350
        virtual void CActorParam_decayArtsMatrix(float f1); //0x354
        virtual void CActorParam_updateStatusEntries(float dt); //0x358
        virtual int CActorParam_UnkVirtualFunc178(); //0x35C
        virtual void CBattleState_notifyEntryUpdated(CBattleStateEntry* entry); //0x360
        virtual void CBattleState_getLinkedActorId(CBattleStateEntry* entry = 0); //0x364
        virtual void CActorParam_UnkVirtualFunc181(u32 val); //0x368
    #pragma endregion

    // Wave-36/59/62: former UnkVirtual caller aliases that are now real virtuals
    // (setStatByte/setStatScale/getArtsLevel/setGaugeFlagA/B/setGaugeRateA/B/
    // setMoveRate/getMoveRate/setSpentCurrency/addSpentCurrency/
    // addAccumCurrency/getSpentCurrency/addSecondCurrency/setGaugeFloat/
    // getArtsSlotIds/getCopyParam/getTensionStatus;
    // Wave-62 also flipped setActorType/setEnemyType/refreshBattleAction/
    // setParam161C/setFlag1628/setGauge1624/resetStatsSlot/resetGaugeEntries/
    // setHitRange). Remaining aliases below still forward to Unk-named
    // virtuals whose overrides live in out-of-scope TUs (or whose hand-built
    // CREvtModel spellings are not yet promoted).
    void CActorParam_resetActorState(int val) { CActorParam_UnkVirtualFunc6(val); } //0xAC
    void CActorParam_applyCurrencyChange(u32 a, u32 b, u32 c) { CActorParam_UnkVirtualFunc88(a, b, c); } //0x1F4
    void CActorParam_UnkVirtualFunc89(u32 val) { CActorParam_setSecondCurrency(val); } //0x1F8: legacy Unk spelling
    u32 CActorParam_UnkVirtualFunc91() { return CActorParam_getSecondCurrency(); } //0x200: legacy Unk spelling
    void CActorParam_rearmArtsList() { CActorParam_UnkVirtualFunc166(); } //0x32C
    void CActorParam_UnkVirtualFunc18(u32 val) { CActorParam_setActorType(val); } //0xDC: legacy Unk spelling
    void CActorParam_UnkVirtualFunc20(u32 val) { CActorParam_setEnemyType(val); } //0xE4: legacy Unk spelling
    void CActorParam_UnkVirtualFunc168(float val) { CActorParam_setHitRange(val); } //0x334: legacy Unk spelling
    // Wave-64: Unk primary flipped for 0x274/0x278/0x280/0x284; Unk aliases
    // keep CREvtModel Fv spellings. getArtsSetBlock call sites (CMenuArtsSelect)
    // now hit the real virtual.
    CArtsSet* CActorParam_UnkVirtualFunc121() { return CActorParam_getArtsSetBlock(); } //0x278
    CAttackSet* CActorParam_UnkVirtualFunc124() { return CActorParam_getAtkSetBlock(); } //0x284
    float CActorParam_getHitRate() { return CActorParam_UnkVirtualFunc39(); } //0x130: ratio at +0x17E8/+0x17F4, hit-chance gate
    float CActorParam_getHitRange() { return CActorParam_UnkVirtualFunc171(); } //0x340: range at +0x1630, position tolerance
    u16* CActorParam_getStateFlags() { return CActorParam_UnkVirtualFunc163(); } //0x320: flags at +0x1648, u16 bit test
    float CActorParam_getArtsScale() { return CActorParam_UnkVirtualFunc50(); } //0x15C: +0x17FC arts-scale (/100 at call sites)
    void CActorParam_pushBattleStats() { CActorParam_UnkVirtualFunc137(); } //0x2B8: advance slot idx, inherit previous
    u32 CActorParam_getGradeByte() { return CActorParam_UnkVirtualFunc110(); } //0x24C: byte at +0x183B, rank gate
    bool CActorParam_isRollBelowGrade(s32 roll) { return roll < (s32)CActorParam_UnkVirtualFunc110(); } // the move's 0-99 roll against the byte at +0x183B
    void CActorParam_UnkVirtualFunc134() { CActorParam_resetStatsSlot(); } //0x2AC: legacy Unk spelling
    void CActorParam_UnkVirtualFunc148() { CActorParam_resetGaugeEntries(); } //0x2E4: legacy Unk spelling
    float CActorParam_getHitCenter() { return CActorParam_UnkVirtualFunc170(); } //0x33C: pi - hit range, window center
    // Per-frame tick: hit/arts timers advance by delta (frames, /30 for seconds).
    void CActorParam_updateTick(int arg, float delta);
    void CActorParam_addHitCharge(float val) { CActorParam_UnkVirtualFunc42(val); } //0x13C: clamped add to +0x17EC charge
    u32 CActorParam_getRankByte() { return CActorParam_UnkVirtualFunc109(); } //0x248: byte at +0x183A, rank gate
    bool CActorParam_isRollBelowRank(s32 roll) { return roll < (s32)CActorParam_UnkVirtualFunc109(); } // the move's 0-99 roll against the byte at +0x183A
    float CActorParam_getGaugeRateA() { return CActorParam_UnkVirtualFunc66(); } //0x19C: rate at +0x1610, pairs with setGaugeRateA (Func65)
    float CActorParam_getGaugeRateB() { return CActorParam_UnkVirtualFunc69(); } //0x1A8: rate at +0x1618, pairs with setGaugeRateB (Func68)
    void CActorParam_setGauge(int val) { CActorParam_UnkVirtualFunc53(val); } //0x168: store gauge current at +0x160C (base impl in CfObjectEne.cpp)
    void CActorParam_setSecondGauge(int val) { CActorParam_UnkVirtualFunc59(val); } //0x180: store second-gauge current at +0x1614 (base impl in CfObjectEne.cpp)
    CActorParam_UnkStruct4* CActorParam_UnkVirtualFunc96() { return CActorParam_getArtsSyncBlock(); } //0x214: legacy Unk spelling
    void CActorParam_setHitCharge(float val) { CActorParam_UnkVirtualFunc41(val); } //0x138: set at +0x17EC, pairs with addHitCharge (Func42)
    void CActorParam_UnkVirtualFunc103() { CActorParam_refreshBattleAction(); } //0x230: legacy Unk spelling
    // (getArtsSetBlock promoted to virtual +0x278 in Wave-64)
    float CActorParam_getArtsGaugeRatio() { return CActorParam_UnkVirtualFunc51(); } //0x160: arts gauge current/max (+0x17F0/+0x17FC), frame-progress fraction
    void CActorParam_copyArtsBlock1650(const CActorParam_UnkStruct3* src) { CActorParam_UnkVirtualFunc92(src); } //0x204: copies the whole UnkStruct3 to +0x1650 (base impl in CfObjectEne.cpp)
    void CActorParam_copyArtsBlock17E4(const CActorParam_UnkStruct3* src) { CActorParam_UnkVirtualFunc98(src); } //0x21C: copies the whole UnkStruct3 to +0x17E4 (base impl in CfObjectEne.cpp)
    int CActorParam_consumeCurrencyStep() { return CActorParam_UnkVirtualFunc178(); } //0x35C: drains one queued currency unit, 1 when acted (base returns 0)
    // Wave-62: Unk primaries flipped for 0x254/0x25C/0x26C; Unk aliases below.
    // Hand-built tables keep Unk Fv linker names (Ene forced-name bodies).
    void CActorParam_UnkVirtualFunc112(u32 val) { CActorParam_setParam161C(val); } //0x254
    void CActorParam_UnkVirtualFunc114(u8 val) { CActorParam_setFlag1628(val); } //0x25C
    void CActorParam_UnkVirtualFunc118(float val) { CActorParam_setGauge1624(val); } //0x26C
    // Wave-39 caller aliases (non-virtual, inline): behavior-derived names
    // for the enemy-mark slots used by CMenuEnemyState.cpp. 0x258 selects
    // the mark slot-type texture (1/2/3); 0x260 is the mark visibility flag
    // OR'd into the panel highlight bit. Same arity; MWCC inlines them into
    // the identical virtual dispatch.
    s32* CActorParam_getMarkKindPtr() { return CActorParam_UnkVirtualFunc113(); } //0x258
    bool CActorParam_isMarkVisible() { return CActorParam_UnkVirtualFunc115(); } //0x260
    // Wave-40 UnkVirtual mop-up alias (non-virtual, inline): same-slot
    // forwarder for the ocUnit dispWeapon call site (booleanized flag in
    // r4, ignored by the Ene impl which returns the +0x1828 status block).
    // The virtual keeps its Unk name (hand-built vtables spell the mangled
    // name). MWCC inlines the identical virtual dispatch.
    // Wave-41 UnkVirtual mop-up aliases (non-virtual, inline): same-slot
    // forwarders for the CAIAction.cpp call sites. The virtuals keep their
    // Unk names (hand-built vtables spell the mangled names). MWCC inlines
    // the identical virtual dispatch.
    float CActorParam_getHitCharge() { return CActorParam_UnkVirtualFunc43(); } //0x140: +0x17EC charge current, pairs with setHitCharge/addHitCharge
    float CActorParam_getArtsPower() { return CActorParam_UnkVirtualFunc72(); } //0x1B4: +0x1824 power reading, action-power probe
    // (All former Wave-45 same-slot aliases have been promoted to real
    // virtuals above; the CREvtModel.cpp hand-built vtable now spells the
    // behavior names.)

        CObjectParam* unk15DC;
        CActorParamStatusTable* unk15E0;
        CActorParamStatusTable* getStatusTable() { return unk15E0; } // name-guess
        s32 unk15E4;
        float unk15E8;
        u32 unk15EC;
        s32 unk15F0;          // 0x15F0 kind of named enemy ("named" column of the enemy table)
        // Kind groups; which enemies have kinds 4 to 8 is not known.
        bool isNamed4or5() const { return unk15F0 == 4 || unk15F0 == 5; }
        bool isNamed4to6() const { return isNamed4or5() || unk15F0 == 6; }
        bool isNamed4to7() const { return isNamed4to6() || unk15F0 == 7; }
        bool isNamed4to8() const { return isNamed4to7() || unk15F0 == 8; }
        u8 unk15F4[4];        // 0x15F4
        float unk15F8;         // 0x15F8
        float unk15FC;
        u32 unk1600;
        u32 unk1604;
        u32 unk1608;

        // name-guess: sets the three currency words together (the save image
        // restores them in one call: its arguments load right to left).
        void setCurrencies(u32 accum, u32 spent, u32 second) {
            unk1600 = accum;
            unk1604 = spent;
            unk1608 = second;
        }
        s16 unk160C;
        s16 unk160E;
        float unk1610;
        s16 unk1614;
        s16 unk1616;
        float unk1618;
        s32 unk161C;          // 0x161C way of noticing (1 = cone of view, 2 = 0xA00 list in range, 3 = arts use, 4 = low health)
        float unk1620;
        float unk1624;
        u8 unk1628;
        u8 unk1629;
        u8 unk162A;
        u8 unk162B;
        u8 unk162C;
        float unk1630;
        u32 unk1634;
        u32 unk1638;
        u32 unk163C;
        u32 unk1640;
        u32 unk1644;
        u16 unk1648;
        u16 unk164A;
        u16 unk164C;
        u8 unk164E[2];
        CActorParam_UnkStruct3 unk1650;
        CActorParam_UnkStruct3 unk16C8;
        CActorParam_UnkStruct4 unk1740;
        CActorParam_UnkStruct4 unk1792;
        CActorParam_UnkStruct3 unk17E4;
        CActorParam_UnkStruct3 unk185C;
        CActorParam_UnkStruct4 unk18D4;
        u8 unk1926[2]; //filler?
        CActorParamHateTable unk1928;
        CArtsSet mArtsSet; //0x19E8
        CAttackSet mAttackSet; //0x2740 (vptr at 0x274C)
        u32 unk2A80; // 0x2A80: real field (mAttackSet is 0x340, ends here)
        CActorParam_UnkStruct1 unk2A84[10];
        CActorParam_UnkStruct1 unk31DC;
        CActorParam_UnkStruct1 unk3298;
        u8 unk3354;
        u8 unk3355[3]; //padding?
        CTensionGauge mTension; // 0x3358
        u32 unk336C;
        u32 unk3370;
        u32 unk3374;
        union {
            u8 unk3378[4];
            s16 field_3378; // 0x3378: retail reads/writes this sign-extended
        };
        float unk337C;
    CActorParam();
    // Name accessor spelled for callers that want the string type.
    const char* CActorParam_getActorName() { return (const char*)CObjectParam_getParamPtr(); }
    };

// Resistance value of the status categories 4..9 (classifyBattleCommand).
inline s16 value16(const cf::CActorParam_UnkStruct3* bs, int cat) {
    switch (cat) {
        case 4: return bs->field_64;
        case 5: return bs->field_66;
        case 6: return bs->field_68;
        case 7: return bs->field_6A;
        case 8: return bs->field_6C;
        case 9: return bs->field_6E;
        default: return 0;
    }
}
// Plain-bit form of resistBit/resistCheck (updateBattleAction's copy of the
// counter-status loop tests the bits without the u8 narrowing).
inline bool resistBitPlain(const cf::CActorParam_UnkStruct3* bs, int idx, int cat) {
    switch (cat) {
    case 1: case 2: case 3: return (bs->unk70[idx].unk0 & 0x80) != 0;
    case 4: return (bs->unk70[idx].unk0 & 0x01) != 0;
    case 5: return (bs->unk70[idx].unk0 & 0x02) != 0;
    case 6: return (bs->unk70[idx].unk0 & 0x04) != 0;
    case 7: return (bs->unk70[idx].unk0 & 0x08) != 0;
    case 8: return (bs->unk70[idx].unk0 & 0x10) != 0;
    case 9: return (bs->unk70[idx].unk0 & 0x20) != 0;
    default: return false;
    }
}
inline int resistTest(const cf::CActorParam_UnkStruct3* bs, int idx, int cat, int threshold) {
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

inline u32 cf::CActorParam::CActorParam_getActorType() { return unk15EC; }
inline u32 cf::CActorParam::CActorParam_getActorLevel() { return *(u32*)&unk17E4; }
inline s32* cf::CActorParam::CActorParam_UnkVirtualFunc113() { return &unk161C; }
inline bool cf::CActorParam::CActorParam_UnkVirtualFunc115() { return !!unk1628; }
inline float* cf::CActorParam::CActorParam_UnkVirtualFunc117() { return &unk1620; }
inline float* cf::CActorParam::CActorParam_UnkVirtualFunc119() { return &unk1624; }
inline cf::CArtsSet* cf::CActorParam::CActorParam_getArtsSet() { return &mArtsSet; }
}

// Copies the persistent battle parameters of src into dst (member by
// member, base CBattleState by its implicit operator=); returns dst.
cf::CActorParam* CActorParam_copyAll(cf::CActorParam* dst, cf::CActorParam* src);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)

// Inline bodies: retail emits them once, in the first object with the vtable (CfObjectEne).
inline void cf::CActorParam::CActorParam_UnkVirtualFunc181(u32 val) { this->unk2A80 = val; }
inline int cf::CActorParam::CActorParam_UnkVirtualFunc178() { return 0; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc173() {}
inline u32 cf::CActorParam::CActorParam_UnkVirtualFunc172() { return this->unk3370; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc171() { return this->unk1630; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc170() {
    // ml::pi declared (const form) in CfObjectEne.hpp / CChain.hpp
    return ml::pi - this->unk1630;
}
inline float cf::CActorParam::CActorParam_UnkVirtualFunc169() { return this->unk1630; }
inline u16* cf::CActorParam::CActorParam_getActorModeFlags() { return &this->unk164A; }
inline u16* cf::CActorParam::CActorParam_UnkVirtualFunc163() { return &this->unk1648; }
inline u32 cf::CActorParam::CActorParam_UnkVirtualFunc162() { return this->unk336C; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc161(u32 val) { this->unk336C = val; }
inline const CTensionGauge* cf::CActorParam::CActorParam_getTensionGauge() const { return &this->mTension; }
// us-800b04d0: zeroes the 8-entry CActorParam_UnkStruct5 array at 0x1928.
// Retail is fully unrolled (48 straight stores: the u32 slot then the five
// floats, in the init() order unk14/unk4/unk0/unkC/unk8/unk10 per entry), so
// the 8 explicit init() calls are kept instead of a counted loop.
inline void cf::CActorParam::CActorParam_resetGaugeEntries() {
    this->unk1928.mEntries[0].init();
    this->unk1928.mEntries[1].init();
    this->unk1928.mEntries[2].init();
    this->unk1928.mEntries[3].init();
    this->unk1928.mEntries[4].init();
    this->unk1928.mEntries[5].init();
    this->unk1928.mEntries[6].init();
    this->unk1928.mEntries[7].init();
}
// us-800b059c: block-copies a whole 8-entry hate table into unk1928
// (retail counted lwzu/stwu loop, 0xC0 bytes from table+0).
inline void cf::CActorParam::CActorParam_setHateTable(const cf::CActorParamHateTable* table) {
    this->unk1928 = *table;
}
inline cf::CActorParam_UnkStruct5* cf::CActorParam::CActorParam_getHateTable(unsigned long idx) {
    return &this->unk1928.mEntries[idx];
}
inline cf::CActorParamHateTable* cf::CActorParam::CActorParam_getHateTable() { return &this->unk1928; }
inline u32 cf::CActorParam::CActorParam_UnkVirtualFunc139() { return this->unk2A80; }
inline void cf::CActorParam::CActorParam_resetStatsSlot() {
    this->unk3354 = 0;
}
inline int cf::CActorParam::CActorParam_getStatsSlot() {
    return this->unk3354;
}
inline cf::CActorParam_UnkStruct1* cf::CActorParam::CActorParam_getStagingStats() { return &this->unk31DC; }
inline cf::CActorParam_UnkStruct1* cf::CActorParam::CActorParam_getStatsEntry(int index) { return &this->unk2A84[index]; }
inline cf::CActorParamStatusTable* cf::CActorParam::CActorParam_UnkVirtualFunc128() { return this->unk15E0; }
inline cf::CAttackSet* cf::CActorParam::CActorParam_getAtkSetBlock() { return &this->mAttackSet; }
// us-800b0620: CActorParam::copyAtkSetBlock (virtual +0x280): the implicit
// CAttackSet::operator= (header block, then each CAttackParam memberwise:
// FixStr name, typed fields, vptr skipped).
inline void cf::CActorParam::CActorParam_copyAtkSetBlock(const cf::CAttackSet* src) {
    this->mAttackSet = *src;
}
inline cf::CArtsSet* cf::CActorParam::CActorParam_getArtsSetBlock() { return &this->mArtsSet; }
// us-800b07e8: CActorParam::copyArtsSetBlock (virtual +0x274): the implicit
// CArtsSet::operator= (_sArtsSet header, then the 24 CArtsParam records).
inline void cf::CActorParam::CActorParam_copyArtsSetBlock(const cf::CArtsSet* src) {
    this->mArtsSet = *src;
}
inline int cf::CActorParam::CActorParam_UnkVirtualFunc111() {
    return this->unk17E4.field_58;
}
inline u32 cf::CActorParam::CActorParam_UnkVirtualFunc110() {
    return this->unk17E4.field_57;
}
inline u32 cf::CActorParam::CActorParam_UnkVirtualFunc109() {
    return this->unk17E4.field_56;
}
inline void cf::CActorParam::CActorParam_UnkVirtualFunc108(u8 val) {
    this->unk17E4.field_57 = val;
}
inline void cf::CActorParam::CActorParam_UnkVirtualFunc107(u8 val) {
    this->unk17E4.field_56 = val;
}
inline void cf::CActorParam::CActorParam_UnkVirtualFunc105(float val) { this->unk15FC = val; }
inline float* cf::CActorParam::CActorParam_UnkVirtualFunc104() { return &this->unk15FC; }
inline void cf::CActorParam::CActorParam_refreshBattleAction() {
    this->unk15FC = 0.0f;
}
inline cf::CActorParam_UnkStruct4* cf::CActorParam::CActorParam_getBonusStats() { return &this->unk18D4; }
inline cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_getBaseStats() { return &this->unk185C; }
inline cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_UnkVirtualFunc99() { return &this->unk17E4; }
inline cf::CActorParam_UnkStruct4* cf::CActorParam::CActorParam_UnkVirtualFunc97() { return &this->unk1792; }
inline cf::CActorParam_UnkStruct4* cf::CActorParam::CActorParam_getArtsSyncBlock() { return &this->unk1740; }
inline cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_getStatusSyncBlock() { return &this->unk16C8; }
inline cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_UnkVirtualFunc93() { return &this->unk1650; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc92(const cf::CActorParam_UnkStruct3* src) {
    this->unk1650 = *src;
}
// us-800b0be0: retail symbol is Fv; the real ABI passes (self, val, argA, argB).
// Forwards to Unk82(val) / Unk90(argA), then the +0x15E0 sub-object to
// CActorParamStatusTable::AddRowSp when present (flag = argB).
inline void cf::CActorParam::CActorParam_UnkVirtualFunc88(u32 val, u32 argA, u32 argB) {
    this->CActorParam_addSpentCurrency(val);
    this->CActorParam_addSecondCurrency(argA);
    cf::CActorParamStatusTable* table = this->unk15E0;
    if (table != NULL) {
        table->AddRowSp(table->field_0x89C, argB);
    }
}
inline u32 cf::CActorParam::CActorParam_getTotalCurrency() { return this->unk1600 + this->unk1604; }
inline float* cf::CActorParam::CActorParam_UnkVirtualFunc80() { return &this->unk17E4.field_50; }
inline float* cf::CActorParam::CActorParam_UnkVirtualFunc79() { return &this->unk17E4.field_48; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc78(float val) { this->unk17E4.field_50 = val; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc77(float val) { this->unk17E4.field_48 = val; }
inline f32* cf::CActorParam::CActorParam_UnkVirtualFunc75() { return &this->unk17E4.field_44; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc73(float val) { this->unk17E4.field_44 = val; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc72() { return this->unk17E4.field_40; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc71(float val) { this->unk17E4.field_40 = val; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc69() { return this->unk1618; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc66() { return this->unk1610; }
inline int cf::CActorParam::CActorParam_getSecondGaugeMax() { return this->unk1616; }
inline int cf::CActorParam::CActorParam_getSecondGauge() { return this->unk1614; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc59(int val) { this->unk1614 = val; }
inline int cf::CActorParam::CActorParam_getGaugeMax() { return this->unk160E; }
inline int cf::CActorParam::CActorParam_getGauge() { return this->unk160C; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc53(int val) { this->unk160C = val; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc51() { return this->unk17E4.field_0C / this->unk17E4.field_18; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc50() { return this->unk17E4.field_18; }
inline float cf::CActorParam::CActorParam_getArtsGauge() { return this->unk17E4.field_0C; }
inline void cf::CActorParam::CActorParam_setTensionPoints(float val) { this->unk17E4.field_0C = val; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc45() { return this->unk17E4.field_08 / this->unk17E4.field_14; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc44() { return this->unk17E4.field_14; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc43() { return this->unk17E4.field_08; }
// us-800b0d38: add amount to the 0x17EC gauge and clamp into
// [0.0f, field_0x17F8]. Same arg-reuse pattern as Func31
// (lfs f2,cur; lfs f0,min; fadds f1,f2,f1; lfs f2,max; stfs f1); the upper
// compare is against the max local (fcmpo f1,f2; blelr stores max when the
// value exceeds it or is unordered).
inline void cf::CActorParam::CActorParam_UnkVirtualFunc42(float amount) {
    float min = 0.0f;
    float cur = this->unk17E4.field_08;
    float sum = cur + amount;
    float max = this->unk17E4.field_14;
    this->unk17E4.field_08 = sum;
    if (sum < min)
        this->unk17E4.field_08 = min;
    else if (sum > max)
        this->unk17E4.field_08 = max;
}
inline void cf::CActorParam::CActorParam_UnkVirtualFunc41(float val) { this->unk17E4.field_08 = val; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc39() { return this->unk17E4.field_04 / this->unk17E4.field_10; }
// us-800b0d84: retail symbol is Fv; the real ABI passes (self, val). Scales
// val by the gauge field at 0x17F4 and tail-dispatches vtable slot +0x11C
// (CActorParam_addHp).
inline void cf::CActorParam::CActorParam_UnkVirtualFunc36(float val) {
    this->CActorParam_addHp(this->unk17E4.field_10 * val);
}
// us-800b0d9c: virtual slot +0x11C. Adds amount to the 0x17E8 gauge, stores
// it, rounds to the nearest int (half away from zero: (s32)(v +/- 0.5) via the
// fctiwz + s32->f32 magic pair), floors sub-1.0 results back to 0.0f, then
// clamps into [0.0f, 0x17F4].
// Same rounding tail as CActorParam_applyDamage (CfObjectActor.cpp).
inline void cf::CActorParam::CActorParam_addHp(float amount) {
    float v = this->unk17E4.field_04 + amount;
    this->unk17E4.field_04 = v;
    double round;
    if (v > 0.0f) {
        round = 0.5;
    } else {
        round = -0.5;
    }
    v = (float)(s32)((double)v + round);
    this->unk17E4.field_04 = v;
    if (v < 1.0f) {
        this->unk17E4.field_04 = 0.0f;
    }
    v = this->unk17E4.field_04;
    float max = this->unk17E4.field_10;
    if (v < 0.0f) {
        this->unk17E4.field_04 = 0.0f;
    } else if (v > max) {
        this->unk17E4.field_04 = max;
    }
}
inline float cf::CActorParam::CActorParam_UnkVirtualFunc32() { return this->unk1650.field_10; }
// us-800b0e40: add amount to the 0x1660 gauge and clamp at the 0.0f floor
// Retail emits lfs f2,cur; lfs f0,lbl(0.0f);
// fadds f1,f2,f1; stfs f1 - the floor stays in f0 and the accumulated value
// reuses the arg register. The else-if is the retail dev's always-false
// `amount > amount` guard: fcmpo cr0,f1,f1 / blelr over a redundant store
// (bclr 4,1 = branch when NOT GT keeps the tail-return shape).
inline void cf::CActorParam::CActorParam_UnkVirtualFunc31(float amount) {
    float min = 0.0f;
    float cur = this->unk1650.field_10;
    amount = cur + amount;
    this->unk1650.field_10 = amount;
    if (amount < min)
        this->unk1650.field_10 = min;
    else if (amount > amount)
        this->unk1650.field_10 = amount;
}
inline void cf::CActorParam::CActorParam_UnkVirtualFunc30(float val) { this->unk1650.field_10 = val; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc28(u32 val) { this->unk17E4.field_00 += val; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc27(u32 val) { this->unk17E4.field_00 = val; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc25(u32 val) { this->unk1650.field_00 += val; }
inline void cf::CActorParam::CActorParam_UnkVirtualFunc24(u32 val) { this->unk1650.field_00 = val; }
inline float cf::CActorParam::CActorParam_UnkVirtualFunc17() { return this->unk15F8; }
inline u8 cf::CActorParam::CActorParam_UnkVirtualFunc15() {
    return this->unk15F4[0];
}

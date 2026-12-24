#pragma once

#include <types.h>
#include <cstring>
#include "monolib/util/FixStr.hpp"

namespace cf {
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
        const char* mpNameStr; // 0x24 arts name string (arts-select menu labels)
        u16 unk28;
        u8 unk2A;
        u8 unk2B;
        float unk2C;
        float unk30;
        s16 unk34;
        s16 unk36;
        s16 unk38[2]; // cleared by one 4-byte memset; read as two lha (0x38/0x3A)
        u16 unk3C;
        u8 unk3E;
        u16 unk40;
        u8 unk42;
        u8 unk43;
        u8 unk44;
        u16 unk46;
        u16 unk48;
        s16 unk4A;
        s16 unk4C;
        float unk50;
        float unk54;
        u16 unk58;
        u16 unk5A;
        u16 unk5C;
        u16 unk5E;
        float unk60;
        u16 unk64;
        u8 unk66;
        u8 unk67;
        s16 unk68;
        s16 unk6A;
        u8 unk6C[5];
        u16 unk72;
        u16 unk74;
        u8 unk76;
        u8 unk77;
        u32 unk78;
        float unk7C;
        float unk80;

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
            ARTS_COND_TARGET_STATUS_10 = 5,
            ARTS_COND_TARGET_STATUS_0F = 6,
            ARTS_COND_SELF_TARGET = 7,
            ARTS_COND_TARGET_HP_BELOW_POWER = 8,
            ARTS_COND_TARGET_ACTOR_TYPE_PARTY = 9,
            ARTS_COND_TARGET_ACTOR_TYPE_MECHON = 10,
            ARTS_COND_CHAPTER_1 = 11,
            ARTS_COND_CHAPTER_2 = 12,
            ARTS_COND_CHAPTER_3 = 13,
            ARTS_COND_CHAPTER_4 = 14,
            ARTS_COND_CHAPTER_5 = 15,
            ARTS_COND_CHAPTER_6 = 16,
            ARTS_COND_CHAPTER_7 = 17,
            ARTS_COND_CHAPTER_8 = 18,
            ARTS_COND_CHAPTER_9 = 19,
            ARTS_COND_CHAPTER_10 = 20,
            ARTS_COND_CHAPTER_11 = 21,
            ARTS_COND_CHAPTER_12 = 22,
            ARTS_COND_CHAPTER_13 = 23,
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
            ARTS_PROC_EVENT_10_AREA = 7,
            ARTS_PROC_EVENT_0F_AREA = 8,
            ARTS_PROC_SPECIAL = 9,
            ARTS_PROC_EVENT_C1 = 10,
            ARTS_PROC_EVENT_10_ALLIES = 11,
            ARTS_PROC_TENSION = 12,
            ARTS_PROC_EVENT_10_SINGLE = 13
        };

        // 0x84: vtable

        CAttackParam();

        // Help text of the art, or an empty string when it has none.
        const char* getHelpText() const { return mpNameStr != NULL ? mpNameStr : ""; }

        virtual void clearArtsRecord();      // +0x08
        // +0x0C returns full-word: both retail callers use the bctrl result
        // with no rlwinm extend (CtrlAct.s getArtsGaugeMax subi/mullw direct;
        // CActorParam.s xoris direct).
        virtual int getArtsFlagByte();       // +0x0C
        virtual void setArtsFlagByte(int val); // +0x10
        virtual float getArtsGaugeMax();     // +0x14

        // BDAT column "arts_type". Retail compares it as an int everywhere.
        int getArtsType() const { return unk42; }

        // name-guess: arts gauge the art uses up. Retail keeps the value in a temporary of its own.
        int getGaugeCost() const { return unk34; }

        // name-guess: enumeration radius of the art. Retail numbers it like a call result (initBattleActorState).
        float getRadius() const { return unk60; }

        // One bit of the arts flag word (unk78).
        u32 testFlag(u32 bit) const { return unk78 & bit; }

        float getLevelRate() { return unk50 + unk6C[2] / 10.0f * (getArtsFlagByte() - 1); }
        int getLevelValue() { return unk4A + unk6C[3] * (getArtsFlagByte() - 1); }
        int getRangeValue(int i) { return unk38[i] + unk6C[i] * (getArtsFlagByte() - 1); }
    };

    // size: 0x8C. Overrides +0x08/+0x0C/+0x10 and inherits +0x14.
    class CArtsParam : public CAttackParam {
    public:
        CtrlObjectParamArtsState* unk88; // 0x88: claimed slot's learn state (set by learnArtsSlots)

        CArtsParam();
        virtual void clearArtsRecord();       // +0x08 base clear + unk88 = 0
        virtual int getArtsFlagByte();        // +0x0C *unk88 byte, else unk2A
        virtual void setArtsFlagByte(int val); // +0x10 *unk88 byte = val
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

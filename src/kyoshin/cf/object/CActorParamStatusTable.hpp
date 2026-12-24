#pragma once

#include <types.h>
#include <string.h>

// Per-character skill/affinity chart shared by the Kizunagram screens, the
// passive-skill menu and the battle status queries (code_8025FB10 accessor
// family). One copy lives in each CtrlObjectParamEntry at +0x3534; the
// CActorParam built over that entry keeps a pointer to it at +0x15E0.

// Per-0x20 block in an affinity slot: only the low byte of word and byte14
// carry state; the rest is memset to zero. Word-granular access at +0x00
// (retail uses lwz/stw on this field) requires a u32 member.
struct CPcKizunaSlotEntry {           // 0x20 bytes
    u32 word;                         // 0x00 (low byte = value)
    u16 field04;                      // 0x04 - per-entry runtime id (BDAT key)
    u8  field06[2];                   // 0x06 .. 0x07
    s32 field08;                      // 0x08 - skill value (summed by CActorParamStatusTable::SumValues / CActorParamStatusTable::GetSum)
    s16 field0C;                      // 0x0C - skill halfword (maxed by CActorParamStatusTable::MaxValueC)
    u8  field0E[2];                   // 0x0E .. 0x0F
    f32 field10;                      // 0x10 - runtime float (KizunagramStoreChartEntry)
    u8  byte14;                       // 0x14
    u8  field15[3];                   // 0x15 .. 0x17
    CPcKizunaSlotEntry* pField18;     // 0x18 - runtime linked-list next
    CPcKizunaSlotEntry* pField1C;     // 0x1C - runtime linked-list prev

    // Deepest node of the +0x18 chain (recursive; code_8025FB10).
    CPcKizunaSlotEntry* WalkToLast();
};

struct CPcKizunaSlot {                // 0xC4 bytes
    CPcKizunaSlotEntry entries[6];    // 0x00 .. 0xBF
    u8 byteC0;                        // 0xC0
    u8 _padC1[3];                     // 0xC1

    CPcKizunaSlotEntry* GetEntry(u32 i) { return &entries[i]; }
    // Skill entry `i` (0-4) after the head.
    CPcKizunaSlotEntry& getSkill(u32 i) { return entries[i + 1]; } // name-guess

    // Index (0-4) of the first empty skill entry after the head, or -1.
    int FindFreeEntry() const {
        for (int i = 0; i < 5; i++) {
            if (entries[i + 1].word == 0) return i;
        }
        return -1;
    }
};

namespace cf {
// The per-character skill/affinity chart (the +0x3534 block of a
// CtrlObjectParamEntry; CActorParam_getStatusTable() returns the actor's copy):
// 11 slots of six skill entries each, plus the bitmap of skill ids present in
// the chart (bit id, ids below 0x9e). Slots 5..10 are the per-character working
// chart (KizunagramStoreWorkEntry / KizunagramClearChartEntry take a working-row
// index). Read through the code_8025FB10 accessor family (IdTable_* / Counter_*).
class CActorParamStatusTable {
public:
    // Clears the 11 affinity slots and the trailing counters (out of line).
    CActorParamStatusTable();
    union {
        CPcKizunaSlot slots[0xb];       // 0x000 .. 0x86C
        struct {
            CPcKizunaSlot linkSlots[5]; // 0x000 - link (party) slots
            CPcKizunaSlot charSlots[6]; // 0x3D4 - per-character slots
        };
    };
    u32 field_0x86C;                    // 0x86C
    u32 idBits[5];                      // 0x870 .. 0x884
    s32 field_0x884;                    // 0x884 counter clamped to [0, 999] (AddCounter884 / SetCounter884)
    s32 data888[5];                     // 0x888 .. 0x89C values clamped to [0, 999999] (Counter_*Clamped)
    int field_0x89C;                    // 0x89C

    bool HasSkillId(u16 id) const {
        if (id >= 0x9e) return false;
        for (int i = 0; i < 0xb; i++) {
            for (int j = 0; j < 6; j++) {
                if (id == slots[i].entries[j].field04) return true;
            }
        }
        return false;
    }
    // Unlink the entry from its id list and zero it (keeping byte14 bit 0);
    // drop the id's bitmap bit once no other entry holds it.
    void ClearEntry(CPcKizunaSlot* table, int slot, int idx) {
        CPcKizunaSlotEntry* next = table[slot].entries[idx].pField18;
        u32 id = table[slot].entries[idx].field04;
        CPcKizunaSlotEntry* prev = table[slot].entries[idx].pField1C;
        if (next != 0) next->pField1C = prev;
        if (prev != 0) prev->pField18 = next;
        u8 keep = table[slot].entries[idx].byte14 & 1;
        memset(&table[slot].entries[idx], 0, sizeof(CPcKizunaSlotEntry));
        table[slot].entries[idx].byte14 = keep;
        if (!HasSkillId(id)) idBits[id >> 5] &= ~(1 << (id & 0x1f));
    }

    // Clear entry idx of a slot, reload it from the passive-skill row value
    // and persist it (CPcKizunaChart.cpp).
    void StoreEntry(CPcKizunaSlot* table, int slot, int idx, int value);
    const char* GetActiveSkillName();                  // link-stripped in retail

    // code_8025FB10 accessor family.  The queries look the id up (bitmap
    // bit, then the 66-entry table), walk the entry's +0x18 chain to its
    // deepest node and fold that node's +0x1C chain.
    s32 SumValues(int index);                          // sum of +0x08
    s32 MaxValueC(int index);                          // max of +0x0C
    f32 MaxValue10(int index);                         // max of +0x10
    bool GetSum(int index, s32* outSum);
    bool QuerySumFloat(int index, s32* outSum, f32* outFloat);
    bool GetSumMax(int index, s32* outSum, s32* outMax);
    bool QuerySumMaxFloat(int index, s32* outSum, s32* outMax, f32* outFloat);
    int TestBit(u32 index);                            // idBits test
    void AddRowSp(int index, int value);               // data888[index], clamped [0, 999999]
    void SetRowSp(int index, int value);
    void AddCounter884(int delta);                     // field_0x884, clamped [0, 999]
    void SetCounter884(int value);
    // Copy src into this table and rebase the entries' self-relative
    // +0x18/+0x1C chain pointers onto this copy.
    void DeepCopy(const CActorParamStatusTable* src);

    void ApplyBonusPercent(int index, int& rate) {
        CActorParamStatusTable* table = this;
        if (table->TestBit(index) != 0) {
            rate = table->SumValues(index) + 100;
        }
    }

    u32 testIdBit(u32 id) { return TestBit(id); }
    // Inline reads with u8 indices (CPartyState scalePartySlotPane masks the
    // loop counter for this lookup only).
    const CPcKizunaSlotEntry& getEntry(u8 slot, u8 idx) const { return slots[slot].entries[idx]; }
    s32 getSp(u8 row) const { return data888[row]; }
    // name-guess. Retail numbers the pointer like a call result (CPassiveSkillLine::updateLearnGrid).
    CPcKizunaSlot* getCharSlot(u8 i) { return &charSlots[i]; }
    // Per-row SP (data888[idx]).
    s32 getRowSp(u32 idx) const { return data888[idx]; }
    void SetActiveSlot(int slotIdx);
    void PersistSlotEntry(CPcKizunaSlotEntry* entry);
    void KizunagramClearChartEntry(int a, int b);
    void KizunagramStoreWorkEntry(int a, int b, int value);
    void KizunagramRebuildSlotList();
    void KizunagramStoreChartEntry(int a, int b, int value);
    void KizunagramStoreTotalEntry(int a, int b, int value);
};
} // namespace cf

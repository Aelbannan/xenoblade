#pragma once

#include <types.h>
#include <string.h>

// Per-character skill/affinity chart shared by the Kizunagram screens, the
// passive-skill menu and the battle status queries (code_8025FB10 accessor
// family). One copy lives in each CtrlObjectParamEntry at +0x3534; the
// CActorParam built over that entry keeps a pointer to it at +0x15E0.

// Entry of an affinity slot. Only the low byte of `word` and mFlag are used, the rest is 0. `word` is read and written
// as u32.
struct CPcKizunaSlotEntry {           // 0x20 bytes
    u32 word;                         // 0x00 (low byte = value)
    u16 mSkill; // 0x04 column skill of the table btl_pskill
    u8  field06[2];                   // 0x06 .. 0x07
    s32 mVal1; // 0x08 column val1
    s16 mVal2; // 0x0C column val2
    u8  field0E[2];                   // 0x0E .. 0x0F
    f32 mTime; // 0x10 column time
    u8  mFlag; // 0x14 column flag; 1 = learned
    u8  field15[3];                   // 0x15 .. 0x17
    CPcKizunaSlotEntry* mNext; // 0x18 next entry with the same mSkill
    CPcKizunaSlotEntry* mPrev; // 0x1C the one in front

    // Deepest node of the +0x18 chain (recursive; code_8025FB10).
    CPcKizunaSlotEntry* WalkToLast();

    CPcKizunaSlotEntry* findListHead();
};

struct CPcKizunaSlot {                // 0xC4 bytes
    CPcKizunaSlotEntry entries[6];    // 0x00 .. 0xBF
    u8 byteC0;                        // 0xC0
    u8 _padC1[3];                     // 0xC1

    CPcKizunaSlotEntry* GetEntry(u32 i) { return &entries[i]; }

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
// CtrlObjectParamEntry; getStatusTable() returns the actor's copy):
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
    u32 mCharaId;                    // 0x86C character
    u32 idBits[5];                      // 0x870 .. 0x884
    s32 mLinkPoints;                    // 0x884 points for skill links (0 to 999), one per level (bdat "point_SP")
    s32 mRowSp[5];                     // 0x888 SP of each skill tree (0 to 999999)
    int mActiveSlot;                    // 0x89C skill tree that gets the SP

    bool HasSkillId(u16 id) const {
        if (id >= 0x9e) return false;
        for (int i = 0; i < 0xb; i++) {
            for (int j = 0; j < 6; j++) {
                if (id == slots[i].entries[j].mSkill) return true;
            }
        }
        return false;
    }
    // Unlink the entry from its id list and zero it (keeping mFlag bit 0);
    // drop the id's bitmap bit once no other entry holds it.
    void ClearEntry(CPcKizunaSlot* table, int slot, int idx) {
        CPcKizunaSlotEntry* next = table[slot].entries[idx].mNext;
        u32 id = table[slot].entries[idx].mSkill;
        CPcKizunaSlotEntry* prev = table[slot].entries[idx].mPrev;
        if (next != 0) next->mPrev = prev;
        if (prev != 0) prev->mNext = next;
        u8 keep = table[slot].entries[idx].mFlag & 1;
        memset(&table[slot].entries[idx], 0, sizeof(CPcKizunaSlotEntry));
        table[slot].entries[idx].mFlag = keep;
        if (!HasSkillId(id)) idBits[id >> 5] &= ~(1 << (id & 0x1f));
    }

    // Clear entry idx of a slot, reload it from the passive-skill row value
    // and persist it (CPcKizunaChart.cpp).
    void StoreEntry(CPcKizunaSlot* table, int slot, int idx, int value);
    const char* GetActiveSkillName();  // stripped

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
    void AddRowSp(int index, int value);               // mRowSp[index], clamped [0, 999999]
    void SetRowSp(int index, int value);
    void addLinkPoints(int delta);                     // mLinkPoints, clamped [0, 999]
    void setLinkPoints(int value);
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
    // Inline reads with u8 indices (CPartyState CPartyState::scaleSlotPane masks the
    // loop counter for this lookup only).
    const CPcKizunaSlotEntry& getEntry(u8 slot, u8 idx) const { return slots[slot].entries[idx]; }
    s32 getSp(u8 row) const { return mRowSp[row]; }
    // name-guess. Retail numbers the pointer like a call result (CPassiveSkillLine::updateLearnGrid).
    CPcKizunaSlot* getCharSlot(u8 i) { return &charSlots[i]; }
    // Per-row SP (mRowSp[idx]).
    s32 getRowSp(u32 idx) const { return mRowSp[idx]; }
    void SetActiveSlot(int slotIdx);
    void PersistSlotEntry(CPcKizunaSlotEntry* entry);
    void KizunagramClearChartEntry(int a, int b);
    void KizunagramStoreWorkEntry(int a, int b, int value);
    void KizunagramRebuildSlotList();
    void KizunagramStoreChartEntry(int a, int b, int value);
    void KizunagramStoreTotalEntry(int a, int b, int value);
};
} // namespace cf

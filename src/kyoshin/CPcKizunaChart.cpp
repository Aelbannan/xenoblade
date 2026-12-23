// TU for the PC affinity-chart data (cf::CActorParamStatusTable): pack/unpack, slot
// list rebuild and the BDAT-backed entry stores.
// Retail evidence for a TU of its own, separate from CPcKizunagram.cpp: its
// own .rodata string pool ("name", "", "skill", "val1", ...) and .sdata2
// ("val?", int->float magic), contiguous trailing extab/extabindex records,
// and speed-style codegen (the CPcKizunagram.cpp code is size-optimized).

#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

CPcKizunaSlotEntry* KizunaEntryFindListHead(CPcKizunaSlotEntry* p);

// Compress an 11-slot cf::CActorParamStatusTable into the compact CPcKizunaCompact:
// each 0xC4 slot collapses to 0xD bytes (the set state bytes only).
// Retail saves r30/r31 with individual stw's (speed-style prologue) even
// though the unit is -O4,s; disable lmw/stmw for this function only.
// src is non-const: a const param makes MWCC hoist the tail-field loads
// above the LR-save/prologue stores, which retail does not do.
extern "C" void KizunagramPackChart(CPcKizunaCompact* dst, cf::CActorParamStatusTable* src) {
    dst->field_0xA8 = src->field_0x89C;
    dst->field_0x90 = src->field_0x884;
    memcpy(dst->data94, src->data888, 0x14);
    // The nonvolatiles hold the parameters themselves (retail r31=src,
    // r30=dst); the slot cursor aliases src and the entry cursor is a copy
    // taken after the call.
    const CPcKizunaSlot* s = &src->slots[0];
    const CPcKizunaSlot* e = s;
    CPcKizunaCompactSlot* d = &dst->slots[0];
    for (int i = 0; i < 0xb; i++) {
        d->bytes[0xC] = s->byteC0;
        d->bytes[0] = (u8)e->entries[0].word;
        d->bytes[1] = e->entries[0].byte14;
        // Advance the entry cursor right after its last use.
        e++;
        d->bytes[2] = (u8)s->entries[1].word;
        d->bytes[3] = s->entries[1].byte14;
        d->bytes[4] = (u8)s->entries[2].word;
        d->bytes[5] = s->entries[2].byte14;
        d->bytes[6] = (u8)s->entries[3].word;
        d->bytes[7] = s->entries[3].byte14;
        d->bytes[8] = (u8)s->entries[4].word;
        d->bytes[9] = s->entries[4].byte14;
        d->bytes[10] = (u8)s->entries[5].word;
        d->bytes[11] = s->entries[5].byte14;
        s++;
        d++;
    }
}

// Invert KizunagramPackChart: rebuild each 0xC4 slot from its compact 0xD form.
// Retail signature is (src=compact, dst=big) - r3 holds the compact struct.
extern "C" void KizunagramUnpackChart(CPcKizunaCompact* src, cf::CActorParamStatusTable* dst) {
    dst->field_0x89C = src->field_0xA8;
    dst->field_0x884 = src->field_0x90;
    memcpy(dst->data888, src->data94, 0x14);
    memset(dst->idBits, 0, sizeof(dst->idBits));
    // Pointer-walk form mirrors retail: outer cursors advance by 0xD/0xC4,
    // the sub cursor by 0x20 and the compact byte cursor by 2 per sub-entry.
    int k;
    CPcKizunaSlotEntry* sub;
    u8* b;
    CPcKizunaSlotEntry* cur;
    CPcKizunaSlot* s = &dst->slots[0];
    CPcKizunaCompactSlot* cs = &src->slots[0];
    for (int i = 0; i < 0xb; i++, cs++, s++) {
        s->byteC0 = cs->bytes[0xC];
        memset(&s->entries[0], 0, 0x20);
        s->entries[0].word = cs->bytes[0];
        b = cs->bytes;
        // Two lagging cursors 0x20 apart (retail keeps both): cur is the
        // store base (+0x20/+0x34 displacements), sub feeds memset.
        cur = &s->entries[0];
        sub = cur + 1;
        s->entries[0].byte14 = cs->bytes[1];
        k = 0;
        while (k < 5) {
            memset(sub, 0, 0x20);
            cur[1].word = b[2];
            cur[1].byte14 = b[3];
            k++;
            cur++;
            sub++;
            b += 2;
        }
    }
}

// Clear the 11 affinity slots (each 0xC4 bytes) and the trailing counters.
// Declaration order j/slot/sub/i drives the retail register coloring
// (r30/r29/r28/r27) under MWCC's descending declaration-order allocator.
cf::CActorParamStatusTable::CActorParamStatusTable() {
    int j;
    CPcKizunaSlot* slot = &slots[0];
    CPcKizunaSlotEntry* sub;
    int i = 0;
    while (i < 0xb) {
        slot->byteC0 = 0;
        memset(slot, 0, 0x20);
        sub = &slot->entries[1];
        j = 0;
        while (j < 5) {
            memset(sub, 0, 0x20);
            j++;
            sub++;
        }
        i++;
        slot++;
    }
    memset(idBits, 0, sizeof(idBits));
    memset(data888, 0, 0x14);
    field_0x884 = 0;
    field_0x89C = 0;
    field_0x86C = 0;
}

void cf::CActorParamStatusTable::SetActiveSlot(int slotIdx) {
    if (this->field_0x89C != slotIdx) {
        this->field_0x89C = slotIdx;
        KizunagramRebuildSlotList();
    }
}

// Name of the passive skill in the active slot's head entry ("" when empty).
// Retail's linker dropped this function; its two strings still open the unit's
// pool, before "skill". The name and the lookup are a reconstruction.
const char* cf::CActorParamStatusTable::GetActiveSkillName() {
    int value = slots[field_0x89C].entries[0].word;
    BdatValue name;
    name.w = getBdatStringColumnValue(cf::CfBdat::spBtlPsvSkillFileData, "name", value);
    if (value == 0) {
        return "";
    }
    return name.str;
}

// Re-arm the chart after the active link slot changes: clear the head entry
// of the five link slots, then load the active slot's head entry from the
// link BDAT row. Its "valN" column is the first free entry (1-5), or 6 when
// the slot is full.
void cf::CActorParamStatusTable::KizunagramRebuildSlotList() {
    for (int i = 0; i < 5; i++) {
        ClearEntry(slots, i, 0);
    }

    int active;
    int row;
    active = field_0x89C;
    void* bdat = cf::CfBdat::spBtlPsvLinkFileData;
    row = active + (field_0x86C - 1) * 5 + 1;
    CPcKizunaSlot* slot = &slots[active];

    int idx = slot->FindFreeEntry();

    char column[8] = "val?";
    if (idx == -1) {
        column[3] = '6';
    } else {
        column[3] = idx + '1';
    }

    slot->entries[0].field04 = BdatValue::toU8(getBdatStringColumnValue(bdat, "skill", row));
    slot->entries[0].field08 = BdatValue::toU8(getBdatStringColumnValue(bdat, column, row));
    slot->entries[0].byte14 |= 2;

    u32 id = slot->entries[0].field04;
    idBits[id >> 5] |= 1 << (id & 0x1f);
    PersistSlotEntry(&slot->entries[0]);
}

// Persist an affinity entry (KizunagramPersistSlotEntry). If the entry's id is not yet in
// the id bitmap, set its bit and stop. Otherwise, when the entry is flagged
// for list insertion (byte14 bit 1), link it into the doubly-linked list that
// shares its id, inserting before the list head.
void cf::CActorParamStatusTable::PersistSlotEntry(CPcKizunaSlotEntry* entry) {
    u32 id = entry->field04;
    u32 bit = 1u << (id & 0x1f);
    u32 word = idBits[id >> 5];
    if ((bit & word) != 0) {
        if ((entry->byte14 & 2) == 0) return;

    // Search the whole chart for another entry with the same id, then
    // insert this entry before the head of that entry's prev chain.
    // KizunaEntryFindListHead is recursive; MWCC inlines it here 10 levels
    // deep before the call (MWCC_PATTERNS "Hand-unrolled list walks").
    for (int e = 0; e < 66; e++) {
        CPcKizunaSlotEntry* pos = &this->slots[e / 6].entries[0] + (e % 6);
        if (id != pos->field04) continue;
        if (pos == entry) continue;
        CPcKizunaSlotEntry* head = KizunaEntryFindListHead(pos);
        head->pField1C = entry;
        entry->pField18 = head;
        break;
    }
    } else {
        idBits[entry->field04 >> 5] |= bit;
    }
}

// Walk the prev-pointer (0x1C) chain to the list head.
CPcKizunaSlotEntry* KizunaEntryFindListHead(CPcKizunaSlotEntry* p) {
    return p->pField1C != 0 ? KizunaEntryFindListHead(p->pField1C) : p;
}

void cf::CActorParamStatusTable::StoreEntry(CPcKizunaSlot* table, int slot, int idx, int value) {
    ClearEntry(table, slot, idx);
    void* bdat = cf::CfBdat::spBtlPsvSkillFileData;
    table[slot].entries[idx].word = value;
    table[slot].entries[idx].field04 = BdatValue::toU8(getBdatStringColumnValue(bdat, "skill", value));
    table[slot].entries[idx].field08 = BdatValue::toU8(getBdatStringColumnValue(bdat, "val1", value));
    table[slot].entries[idx].field0C = BdatValue::toU8(getBdatStringColumnValue(bdat, "val2", value));
    table[slot].entries[idx].field10 = BdatValue::toU8(getBdatStringColumnValue(bdat, "time", value));
    table[slot].entries[idx].byte14 |= BdatValue::toU8(getBdatStringColumnValue(bdat, "flag", value));
    PersistSlotEntry(&table[slot].entries[idx]);
}

void cf::CActorParamStatusTable::KizunagramStoreChartEntry(int a, int b, int value) {
    StoreEntry(slots, a, b, value);
}

void cf::CActorParamStatusTable::KizunagramStoreTotalEntry(int a, int b, int value) {
    StoreEntry(slots, a, b, value);
}

void cf::CActorParamStatusTable::KizunagramStoreWorkEntry(int a, int b, int value) {
    StoreEntry(charSlots, a, b, value);
}

void cf::CActorParamStatusTable::KizunagramClearChartEntry(int a, int b) {
    ClearEntry(charSlots, a, b);
}

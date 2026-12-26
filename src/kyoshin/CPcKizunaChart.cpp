// The passive skills of a character and their packed form.

#include "kyoshin/CPcKizunagram.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

void CPcKizunaCompact::pack(cf::CActorParamStatusTable* src) {
    mActiveSlot = src->mActiveSlot;
    mLinkPoints = src->mLinkPoints;
    memcpy(mRowSp, src->mRowSp, 0x14);
    const CPcKizunaSlot* s = &src->slots[0];
    const CPcKizunaSlot* e = s;
    CPcKizunaCompactSlot* d = &slots[0];
    for (int i = 0; i < 11; i++, s++, d++) {
        d->bytes[0xC] = s->byteC0;
        d->bytes[0] = e->entries[0].word;
        d->bytes[1] = e->entries[0].mFlag;
        // Advance the entry cursor right after its last use.
        e++;
        d->bytes[2] = s->entries[1].word;
        d->bytes[3] = s->entries[1].mFlag;
        d->bytes[4] = s->entries[2].word;
        d->bytes[5] = s->entries[2].mFlag;
        d->bytes[6] = s->entries[3].word;
        d->bytes[7] = s->entries[3].mFlag;
        d->bytes[8] = s->entries[4].word;
        d->bytes[9] = s->entries[4].mFlag;
        d->bytes[10] = s->entries[5].word;
        d->bytes[11] = s->entries[5].mFlag;
    }
}

void CPcKizunaCompact::unpack(cf::CActorParamStatusTable* dst) {
    dst->mActiveSlot = mActiveSlot;
    dst->mLinkPoints = mLinkPoints;
    memcpy(dst->mRowSp, mRowSp, 0x14);
    memset(dst->idBits, 0, sizeof(dst->idBits));
    int k;
    CPcKizunaSlotEntry* sub;
    u8* b;
    CPcKizunaSlotEntry* cur;
    CPcKizunaSlot* s = &dst->slots[0];
    CPcKizunaCompactSlot* cs = &slots[0];
    for (int i = 0; i < 0xb; i++, cs++, s++) {
        s->byteC0 = cs->bytes[0xC];
        memset(&s->entries[0], 0, 0x20);
        s->entries[0].word = cs->bytes[0];
        b = cs->bytes;
        cur = &s->entries[0];
        sub = cur + 1;
        s->entries[0].mFlag = cs->bytes[1];
        k = 0;
        while (k < 5) {
            memset(sub, 0, 0x20);
            cur[1].word = b[2];
            cur[1].mFlag = b[3];
            k++;
            cur++;
            sub++;
            b += 2;
        }
    }
}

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
    memset(mRowSp, 0, 0x14);
    mLinkPoints = 0;
    mActiveSlot = 0;
    mCharaId = 0;
}

void cf::CActorParamStatusTable::SetActiveSlot(int slotIdx) {
    if (mActiveSlot != slotIdx) {
        mActiveSlot = slotIdx;
        updateActiveTreeSkill();
    }
}

// Name of the skill in the first place of the active slot. Nothing of it is in the retail image but its two
// strings, before "skill"; the name and the lookup are a guess.
const char* cf::CActorParamStatusTable::GetActiveSkillName() {
    int value = slots[mActiveSlot].entries[0].word;
    BdatValue name = getBdatStringColumnValue(cf::CfBdat::spBtlPsvSkillFileData, "name", value);
    if (value == 0) {
        return "";
    }
    return name.str;
}

// Fills the first place of the active slot from its row of the link table. The column "valN" is the number of the
// first free place, or 6 when the slot is full.
void cf::CActorParamStatusTable::updateActiveTreeSkill() {
    for (int i = 0; i < 5; i++) {
        ClearEntry(slots, i, 0);
    }

    BdatHeader* bdat = cf::CfBdat::spBtlPsvLinkFileData;
    int row = mActiveSlot + (mCharaId - 1) * 5 + 1;
    CPcKizunaSlotEntry* entry = &slots[mActiveSlot].entries[0];
    int idx = slots[mActiveSlot].FindFreeEntry();

    char column[8] = "val?";
    if (idx == -1) {
        column[3] = '6';
    } else {
        column[3] = idx + '1';
    }

    entry->mSkill = getBdatStringColumnValue(bdat, "skill", row).b;
    entry->mVal1 = getBdatStringColumnValue(bdat, column, row).b;
    entry->mFlag |= CPcKizunaSlotEntry::FLAG_ADDS_UP;

    u32 id = entry->mSkill;
    idBits[id >> 5] |= 1 << (id & 0x1f);
    PersistSlotEntry(entry);
}

// Marks the id of the entry as present. When it is already present and the entry has FLAG_ADDS_UP, the entry
// is linked to the other one with this id.
void cf::CActorParamStatusTable::PersistSlotEntry(CPcKizunaSlotEntry* entry) {
    u32 id = entry->mSkill;
    u32 bit = 1u << (id & 0x1f);
    u32 word = idBits[id >> 5];
    if ((bit & word) != 0) {
        if ((entry->mFlag & CPcKizunaSlotEntry::FLAG_ADDS_UP) == 0) return;

    for (int e = 0; e < 66; e++) {
        CPcKizunaSlotEntry* pos = &slots[e / 6].entries[0] + (e % 6);
        if (id != pos->mSkill) continue;
        if (pos == entry) continue;
        CPcKizunaSlotEntry* head = pos->findListHead();
        head->mPrev = entry;
        entry->mNext = head;
        break;
    }
    } else {
        idBits[entry->mSkill >> 5] |= bit;
    }
}

// The end of the chain over mPrev.
CPcKizunaSlotEntry* CPcKizunaSlotEntry::findListHead() {
    return mPrev != nullptr ? mPrev->findListHead() : this;
}

void cf::CActorParamStatusTable::StoreEntry(CPcKizunaSlot* table, int slot, int idx, int value) {
    ClearEntry(table, slot, idx);
    BdatHeader* bdat = cf::CfBdat::spBtlPsvSkillFileData;
    table[slot].entries[idx].word = value;
    table[slot].entries[idx].mSkill = getBdatStringColumnValue(bdat, "skill", value).b;
    table[slot].entries[idx].mVal1 = getBdatStringColumnValue(bdat, "val1", value).b;
    table[slot].entries[idx].mVal2 = getBdatStringColumnValue(bdat, "val2", value).b;
    table[slot].entries[idx].mTime = getBdatStringColumnValue(bdat, "time", value).b;
    table[slot].entries[idx].mFlag |= getBdatStringColumnValue(bdat, "flag", value).b;
    PersistSlotEntry(&table[slot].entries[idx]);
}

void cf::CActorParamStatusTable::reloadSkill(int slot, int idx, int value) {
    StoreEntry(slots, slot, idx, value);
}

void cf::CActorParamStatusTable::storeSkill(int slot, int idx, int value) {
    StoreEntry(slots, slot, idx, value);
}

void cf::CActorParamStatusTable::storeLinkedSkill(int slot, int idx, int value) {
    StoreEntry(linkedSlots, slot, idx, value);
}

void cf::CActorParamStatusTable::clearLinkedSkill(int slot, int idx) {
    ClearEntry(linkedSlots, slot, idx);
}

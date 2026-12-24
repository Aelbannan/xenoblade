#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/menu/CMenuBattleDamageSymbols.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include <cstring>
#include <string.h>

#pragma push
#pragma section sdata_type ".sdata" ".sdata"
u8 sBattleStateParamBlock[8] = {0};
#pragma pop      // .sdata object; CObjectParam_getParamPtr returns its address

// name-guess: getTelopDbgString. Debug sibling of getTelopString reading the
// "name_dbg" column; its stripped out-of-line copy is why retail pools
// "name_dbg" ahead of getTelopString's "name" and "".
const char* getTelopDbgString(int index) {
    return getBdatStringColumnValue(::cf::CfBdat::spBtlBuffListFileData,
                                                 "name_dbg", index).str;
}

// Resolve the bdat string for the given row: read the "name" column; when
// it is missing or empty, return the empty string.
const char* getTelopString(int index) {
    BdatValue name = getBdatStringColumnValue(::cf::CfBdat::spBtlBuffListFileData, "name", index);
    if (name.str != 0 && std::strcmp(name.str, "") != 0) {
        return name.str;
    }
    return "";
}

cf::CBattleState::CBattleState() : unk4(0), unk6(0) {
    memset(this, 0, 0x15D4);
}

// Kind of a status id: 0, 1 and 3 are the listed groups, 2 is everything else.
// The entry array has one 32-slot window each for kinds 0, 1 and the rest.
static inline int getEnterStatusKind(int value) {
    int kind;

    switch (value) {
    case 2: case 3: case 0x27: case 0x33: case 0x34: case 0x36: case 0x44: case 0x45:
    case 0x58: case 0x59: case 0x5a: case 0x5b: case 0x5c: case 0x5f: case 0x93:
    case 0xce: case 0xcf: case 0xd0: case 0xd1: case 0xd2: case 0xd3: case 0xec:
    case 0xf7: case 0x11e: case 0x12d:
        kind = 0;
        break;
    case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13:
    case 14: case 15: case 16: case 17: case 18: case 19: case 0x2a: case 0x2b:
    case 0x3c: case 0x3d: case 0x52: case 0x53: case 0x54: case 0x55: case 0x56: case 0x57:
    case 0x65: case 0x66: case 0x67: case 0x68: case 0x69: case 0xdc: case 0xdf:
    case 0xe0: case 0xe1: case 0xe2: case 0x117:
        kind = 1;
        break;
    case 0xea: case 0xed: case 0xee: case 0xef: case 0xf0: case 0xf1: case 0xf2: case 0xf3:
    case 0xf4: case 0xf5: case 0xf6: case 0xf8: case 0xf9: case 0xfa: case 0xfb: case 0xfc:
    case 0xfd: case 0xfe: case 0x100: case 0x101: case 0x102: case 0x106: case 0x109: case 0x10a:
    case 0x10b: case 0x10c: case 0x111: case 0x112: case 0x113: case 0x114: case 0x115: case 0x116:
        kind = 3;
        break;
    default:
        kind = 2;
        break;
    }
    return kind;
}

// Whether any status slot still holds the id.
static int hasStatusEntry(cf::CBattleState* state, u32 id) {
    if (id >= 0x12f) {
        return 0;
    }
    for (int i = 0; i < 0x68; i++) {
        if (state->mStatus.entries[i].unk0C == id) {
            return 1;
        }
    }
    return 0;
}

// Element column ("elem") of a status row.
int classifyBattleCommand(int index) {
    return getBdatStringColumnValue(::cf::CfBdat::spBtlBuffListFileData, "elem", index).b;
}

bool isBattleEventKind3(int value) {
    return getEnterStatusKind(value) == 3;
}

bool isBattleStatusKind1(int value) { return getEnterStatusKind(value) == 1; }

bool isBattleEventKind1(int value) {
    if (value - 0xf <= 1u) {
        return 0;
    }
    return getEnterStatusKind(value) == 1;
}

bool isBattleStatusKind0(int value) { return getEnterStatusKind(value) == 0; }

// With the flag set only three ids pass; without it, a 64-bit mask over
// 0xD5..0x107 picks them.
int isArtsUsable(u32 id, u32 flag) {
    if (flag != 0) {
        int r = 0;

        if (id == 0xd5 || id == 0x107 || id == 0xdd) {
            r = 1;
        }
        return r;
    } else {
        int r = 0;

        if (id - 0xd5 <= 0x32) {
            if ((1ULL << (id - 0xd5)) & 0x0004000000001D01ULL) {
                r = 1;
            }
        }
        return r;
    }
}

bool isBattleStatusValid(unsigned int value) { return value - 0x125u <= 5u; }

void cf::CBattleState::CBattleState_UnkVirtualFunc19() {}

// Puts a new status in place: defaults per id, the status bit, the damage
// notification for its kind, then either a merge into the slot of the same id
// and owner or a copy into a free slot of the kind's window.
void cf::CBattleState::CBattleState_enterStatusEntry(cf::CBattleStateEntry* arg) {
    // Defaults per id.
    {
        u32 id = arg->unk0C;

        switch (id) {
        case 0x2c: case 0x2d:
            if (arg->unk10 == 0) {
                arg->unk10 = 0x64;
            }
            break;
        case 0x35:
            arg->unk24 = 1.0f;
            break;
        case 6: case 9: case 0xb: case 0xc: case 0xf:
            arg->unk04 = 0;
            arg->unk00 = 0;
            break;
        case 0x10:
            arg->unk04 = 0;
            arg->unk00 = 0;
            if (this->CBattleState_getOwner()->unk3374 & 0x20) {
                arg->unk20 *= 0.5f;
            } else if (this->CBattleState_getOwner()->unk3374 & 0x40) {
                arg->unk20 *= 1.5;
            }
            break;
        default:
            break;
        }
    }

    // Bit 0: the status has no duration.
    if (0.0f == arg->unk20) {
        arg->unk30 |= 1;
    } else {
        arg->unk30 &= ~1u;
    }

    if (isBattleEventKind3(arg->unk0C)) {
        this->unk1528 = arg->unk0C;
    }

    {
        u32 bitId = arg->unk0C;
        unk15AC[bitId >> 5] |= 1 << (bitId & 0x1F);
    }

    int kind = getEnterStatusKind(arg->unk0C);

    // Damage notification by source (unk08) and kind.
    if ((arg->unk08 == 0x2000 || arg->unk08 == 0x4000 || arg->unk08 == 0x8000) && !(arg->unk30 & 0x800)) {
        if (isBattleStatusKind0(arg->unk0C)) {
            CfObjectActor* owner = this->CBattleState_getOwner();
            BtlDmg_FilterNotifyDamage(owner->field_0x74, arg->unk0C, 5);
        } else if (isBattleStatusKind1(arg->unk0C)) {
            CfObjectActor* owner = this->CBattleState_getOwner();
            BtlDmg_FilterNotifyDamage(owner->field_0x74, arg->unk0C, 6);
        } else {
            CfObjectActor* owner = this->CBattleState_getOwner();
            BtlDmg_FilterNotifyDamage(owner->field_0x74, arg->unk0C, 4);
        }
        CUIWindowManager::createMenuUpdate(6, arg->unk0C, 0, 0);
    } else {
        if (isBattleStatusKind0(arg->unk0C) && !(arg->unk30 & 0x800)) {
            u32 flags = arg->unk30;
            if (arg->unk2E == 0 || (flags & 2) || (flags & 0x400)) {
                CfObjectActor* owner = this->CBattleState_getOwner();
                BtlDmg_FilterNotifyDamage(owner->field_0x74, arg->unk0C, 1);
                CUIWindowManager::createMenuUpdate(6, arg->unk0C, 0, 0);
            }
        } else if (isBattleStatusKind1(arg->unk0C) && !(arg->unk30 & 0x800)) {
            u32 flags = arg->unk30;
            if (arg->unk2E == 0 || (flags & 2) || (flags & 0x400)) {
                if (flags & 0x20000) {
                    CfObjectActor* owner = this->CBattleState_getOwner();
                    BtlDmg_FilterNotifyDamage(owner->field_0x74, arg->unk0C, 0x20);
                } else {
                    CfObjectActor* owner = this->CBattleState_getOwner();
                    BtlDmg_FilterNotifyDamage(owner->field_0x74, arg->unk0C, 2);
                }
                CUIWindowManager::createMenuUpdate(6, arg->unk0C, 0, 0);
            }
        } else if (isBattleEventKind3(arg->unk0C)) {
            if (!(arg->unk30 & 0x800)) {
                CfObjectActor* owner = this->CBattleState_getOwner();
                BtlDmg_FilterNotifyDamage(owner->field_0x74, arg->unk0C, 1);
                CUIWindowManager::createMenuUpdate(6, arg->unk0C, 0, 0);
            }
        }
    }

    {
        u32 entryId = arg->unk0C;

        // Most ids run the slot scan below; the listed ids skip it.
        switch (entryId) {
        default:
        {
            for (int i = 0; i < 0x68; i++) {
                cf::CBattleStateEntry* slot = &this->mStatus.entries[i];
                if (slot->unk0C != entryId)
                    continue;
                if (slot->unk00 != arg->unk00)
                    continue;
                if (slot->unk04 != arg->unk04)
                    continue;
                if (slot->unk08 != arg->unk08)
                    continue;

                if (entryId - 0xf <= 1u) {
                    f32 old28 = slot->unk28;
                    f32 old20 = slot->unk20;
                    f32 old1C = slot->unk1C;
                    *slot = *arg;
                    slot->unk28 += old28;
                    slot->unk20 += old20;
                    slot->unk1C += old1C;
                    slot->unk30 |= 8;
                    this->CBattleState_notifyEntryUpdated(slot);
                    return;
                }

                if ((slot->unk30 & 4) && (arg->unk30 & 4)) {
                    f32 old28 = slot->unk28;
                    s32 old10 = slot->unk10;
                    *slot = *arg;
                    slot->unk10 += old10;
                    if (slot->unk18 < slot->unk10) {
                        slot->unk10 = slot->unk18;
                    }
                    slot->unk1C = slot->unk20;
                    slot->unk28 = old28;
                    slot->unk30 |= 8;
                    this->CBattleState_notifyEntryUpdated(slot);
                    return;
                }

                if (slot->unk10 > arg->unk10) {
                    if (!(slot->unk20 <= arg->unk20))
                        return;
                }
                {
                    f32 old28 = slot->unk28;
                    *slot = *arg;
                    slot->unk1C = slot->unk20;
                    slot->unk28 = old28;
                    slot->unk30 |= 8;
                    this->CBattleState_notifyEntryUpdated(slot);
                    return;
                }
            }
        }

        {
            for (int i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* dst;
                if (kind == 0) {
                    dst = &this->mStatus.entries[i];
                } else if (kind == 1) {
                    dst = &(&this->mStatus.entries[0x20])[i];
                } else {
                    dst = &(&this->mStatus.entries[0x40])[i];
                }
                if (dst->unk0C == 0) {
                    *dst = *arg;
                    dst->unk1C = dst->unk20;
                    if (0.0f == dst->unk28) {
                        dst->unk28 = 0.9f * dst->unk24;
                    }
                    this->CBattleState_notifyEntryUpdated(dst);
                    return;
                }
            }
        }
            break;
        case 0x99: case 0xd4: case 0xd5: case 0xd6: case 0xd8: case 0xd9: case 0xda:
        case 0xdb: case 0xdc: case 0xdd: case 0xde: case 0xdf: case 0xe0: case 0xe1:
        case 0xe2: case 0xe3: case 0x107: case 0x108: case 0x10d: case 0x118:
        case 0x119: case 0x11b: case 0x11c: case 0x11d: case 0x11f: case 0x124:
            break;
        }
    }
}

cf::CfObjectActor* cf::CBattleState::CBattleState_getOwner() { return 0; }

void cf::CBattleState::CBattleState_notifyEntryUpdated(CBattleStateEntry* entry) {}

void cf::CBattleState::CBattleState_setBattleParam(int id) {
    if ((u32)id >= 0x12f) {
        return;
    }
    if (id == 0) {
        return;
    }

    cf::CBattleStateEntry entry;
    memset(&entry, 0, sizeof(entry));
    entry.unk0C = (u16)id;
    entry.unk30 |= 1;
    this->CBattleState_enterStatusEntry(&entry);
}

// Merges the entry into the staging slot with the same id (highest value,
// clamped), or copies it into a free staging slot.
void cf::CBattleState::CBattleState_addStagingEntry(cf::CBattleStateEntry* arg) {
    u32 id = arg->unk0C;
    unk15AC[id >> 5] |= 1 << (id & 0x1F);
    cf::CBattleStateEntry* entries = &this->mStatus.entries[0x60];

    cf::CBattleStateEntry* p = entries;
    for (int i = 0; i < 8; i++, p++) {
        if (p->unk0C == arg->unk0C) {
            if (p->unk10 < arg->unk10) {
                p->unk10 = arg->unk10;
            }
            if (arg->unk18 != 0 && p->unk10 > arg->unk18) {
                p->unk10 = arg->unk18;
            }
            this->CBattleState_notifyEntryUpdated(p);
            return;
        }
    }

    p = entries;
    for (int i = 0; i < 8; i++, p++) {
        if (p->unk0C == 0) {
            *p = *arg;
            p->unk1C = p->unk20;
            p->unk28 = 0.9f * p->unk24;
            this->CBattleState_notifyEntryUpdated(p);
            return;
        }
    }
}

// Stage the non-empty records of an 8-entry arts table as staging entries
// (0x2000 type, 0x4000 when the record's top flag bit is set), then keep a
// verbatim copy of the table.
void cf::CBattleState::CBattleState_applyArtsTable(const cf::CBattleStateSrcEntry* src) {
    this->CBattleState_clearStagingEntries();

    for (int i = 0; i < 8; i++) {
        bool empty = false;
        if (src[i].unk00 == 0 && src[i].unk02 == 0 && src[i].unk04 == 0) {
            empty = true;
        }
        if (!empty) {
            cf::CBattleStateEntry entry;
            memset(&entry, 0, sizeof(entry));
            entry.unk0C = src[i].unk04;
            entry.unk08 = 0x2000;
            entry.unk10 = src[i].unk08;
            entry.unk14 = src[i].unk0A;
            entry.unk18 = src[i].unk0C;
            entry.unk1A = src[i].unk06;
            entry.unk30 |= 1;
            if (src[i].flag) {
                entry.unk08 = 0x4000;
            }
            this->CBattleState_addStagingEntry(&entry);
        }
    }

    this->unk152C = *(const cf::CBattleStateArtsTable*)src;
}

// Clears the 8 staging slots and the status bits nothing else needs.
void cf::CBattleState::CBattleState_clearStagingEntries() {
    cf::CBattleStateEntry* entry = &this->mStatus.entries[0x60];
    for (int i = 0; i < 8; i++, entry++) {
        u32 id = entry->unk0C;
        memset(entry, 0, sizeof(*entry));
        if (!hasStatusEntry(this, id)) {
            this->unk15AC[id >> 5] &= ~(1 << (id & 0x1F));
        }
    }
    memset(&unk152C, 0, sizeof(unk152C));
}

// Ends a status: removes the slots tied to its key, then the slots with its id
// (and the same owner words, unless bit 0x200 is set).
void cf::CBattleState::CBattleState_applyEventEntry(cf::CBattleStateEntry* entry) {
    if (isBattleEventKind3(entry->unk0C)) {
        this->unk1528 = 0;
    }

    this->CBattleState_removeKeyedEntries(entry);

    cf::CBattleStateEntry* slot = this->mStatus.entries;
    for (int i = 0; i < 0x68; i++, slot++) {
        if (slot->unk0C != entry->unk0C) {
            continue;
        }

        if ((entry->unk30 & 0x200) == 0) {
            if (slot->unk00 != entry->unk00) {
                continue;
            }
            if (slot->unk04 != entry->unk04) {
                continue;
            }
            if (slot->unk08 != entry->unk08) {
                continue;
            }
            if (slot->unk2E != entry->unk2E) {
                continue;
            }
        }

        cf::CBattleStateEntry saved = *slot;
        memset(slot, 0, 0x34);

        this->CBattleState_removeKeyedEntries(&saved);

        u16 savedId = saved.unk0C;
        if (!hasStatusEntry(this, savedId)) {
            this->unk15AC[savedId >> 5] &= ~(1 << (savedId & 0x1F));
        }
        this->CBattleState_getLinkedActorId(&saved);

        if (entry->unk0C == 0) {
            break;
        }
    }
}

void cf::CBattleState::CBattleState_getLinkedActorId(CBattleStateEntry* entry) {}

// Remove every status slot sharing arg's unk2E key (and, unless unk30 bit
// 0x200 is set, the same unk00/04/08 owner words).
void cf::CBattleState::CBattleState_removeKeyedEntries(cf::CBattleStateEntry* arg) {
    if (arg->unk2E == 0) {
        return;
    }

    cf::CBattleStateEntry key = *arg;
    cf::CBattleStateEntry* slot = this->mStatus.entries;
    u16 keyId = key.unk2E;
    u32 anyOwner = key.unk30 & 0x200;
    u32 key04 = key.unk04;
    u32 key08 = key.unk08;
    for (int i = 0; i < 0x68; i++, slot++) {
        if (slot->unk2E != keyId) {
            continue;
        }
        if (anyOwner == 0) {
            if (slot->unk00 != key.unk00 || slot->unk04 != key04 || slot->unk08 != key08) {
                continue;
            }
        }

        if (isBattleEventKind3(slot->unk0C)) {
            this->unk1528 = 0;
        }

        cf::CBattleStateEntry saved = *slot;
        memset(slot, 0, sizeof(*slot));
        u16 savedId = saved.unk0C;
        if (!hasStatusEntry(this, savedId)) {
            this->unk15AC[savedId >> 5] &= ~(1 << (savedId & 0x1F));
        }
        this->CBattleState_getLinkedActorId(&saved);
    }
}

void cf::CBattleState::CBattleState_reapplyStatusEntry(int id) {
    cf::CBattleStateEntry entry = mStatus.entries[id];
    this->CBattleState_applyEventEntry(&entry);
}

void cf::CBattleState::CBattleState_clearStatusId(u32 id) {
    cf::CBattleStateEntry entry;

    if (id >= 0x12f) {
        return;
    }
    if (id == 0) {
        return;
    }
    if (this->CBattleState_isStatusActive(id) == 0) {
        return;
    }

    memset(&entry, 0, sizeof(entry));
    entry.unk0C = id;
    entry.unk30 |= 0x200;
    entry.unk2E = id;
    this->CBattleState_applyEventEntry(&entry);
}

void cf::CBattleState::CBattleState_clearStagingEntry(u32 id) {
    if (id >= 0x12f) {
        return;
    }
    if (id == 0) {
        return;
    }

    cf::CBattleStateEntry* entry = &this->mStatus.entries[0x60];
    for (u32 i = 0; i < 8; i++, entry++) {
        if (entry->unk0C == id) {
            memset(entry, 0, 0x34);
            return;
        }
    }
}

// Removes every slot whose flag word meets the mask.
void cf::CBattleState::CBattleState_clearEntriesByMask(u32 mask) {
    for (int i = 0; i < 0x68; i++) {
        cf::CBattleStateEntry* entry = &this->mStatus.entries[i];
        if (entry->unk30 & mask) {
            this->CBattleState_getLinkedActorId(entry);
            u32 id = entry->unk0C;
            memset(entry, 0, sizeof(*entry));
            if (!hasStatusEntry(this, id)) {
                this->unk15AC[id >> 5] &= ~(1 << (id & 0x1F));
            }
        }
    }
}

cf::CBattleStateEntry* cf::CBattleState::CBattleState_getStatusSlot(int index) {
    return &mStatus.entries[index];
}

cf::CBattleStateEntry* cf::CBattleState::CBattleState_fetchStatusSlot(unsigned long index) {
    return &mStatus.entries[index];
}

cf::CBattleStateEntry* cf::CBattleState::CBattleState_getEventSlot(unsigned long index) {
    return &(&mStatus.entries[0x20])[index];
}

cf::CBattleStateEntry* cf::CBattleState::CBattleState_readStatusSlot(int index) {
    return &(&mStatus.entries[0x40])[index];
}

// Tests a status bit. Ids from 0x12F on are queries over all statuses:
//   0x131 / 0x132  any of kind 0 / 1
//   0x133..0x138   any of one element
//   0x139..0x13E   any of kind 0 of one element
//   0x13F..0x144   any of kind 1 of one element
int cf::CBattleState::CBattleState_isStatusActive(u32 id) {
    int i;

    if (id >= 0x12f) {
        switch (id) {
        case 0x131:
            for (i = 1; i < 0x12f; i++) {
                if (isBattleStatusKind0(i) && ((1u << (i & 0x1F)) & this->unk15AC[(u32)i >> 5])) {
                    return 1;
                }
            }
            break;
        case 0x132:
            for (i = 1; i < 0x12f; i++) {
                if (isBattleStatusKind1(i) && ((1u << (i & 0x1F)) & this->unk15AC[(u32)i >> 5])) {
                    return 1;
                }
            }
            break;
        case 0x133:
        case 0x134:
        case 0x135:
        case 0x136:
        case 0x137:
        case 0x138:
            for (i = 1; i < 0x12f; i++) {
                if (id - 0x139 == classifyBattleCommand(i) - 4u &&
                    ((1u << (i & 0x1F)) & this->unk15AC[(u32)i >> 5])) {
                    return 1;
                }
            }
            break;
        case 0x139:
        case 0x13a:
        case 0x13b:
        case 0x13c:
        case 0x13d:
        case 0x13e:
            for (i = 1; i < 0x12f; i++) {
                if (isBattleStatusKind0(i) &&
                    id - 0x139 == classifyBattleCommand(i) - 4u &&
                    ((1u << (i & 0x1F)) & this->unk15AC[(u32)i >> 5])) {
                    return 1;
                }
            }
            break;
        case 0x13f:
        case 0x140:
        case 0x141:
        case 0x142:
        case 0x143:
        case 0x144:
            for (i = 1; i < 0x12f; i++) {
                if (isBattleStatusKind1(i) &&
                    id - 0x13f == classifyBattleCommand(i) - 4u &&
                    ((1u << (i & 0x1F)) & this->unk15AC[(u32)i >> 5])) {
                    return 1;
                }
            }
            break;
        }
        return 0;
    }
    return ((1u << (id & 0x1F)) & this->unk15AC[id >> 5]) != 0;
}

int cf::CBattleState::CBattleState_countStatusEntries(u32 id) {
    if (id >= 0x12f) {
        return 0;
    }
    int count = 0;
    for (int i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].unk0C == id) {
            count++;
        }
    }
    return count;
}

cf::CBattleStateEntry* cf::CBattleState::CBattleState_findStatusEntry(u32 id) {
    if (id >= 0x12f) {
        return 0;
    }

    for (u32 i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].unk0C == id) {
            return &mStatus.entries[i];
        }
    }
    return 0;
}

cf::CBattleStateEntry* cf::CBattleState::CBattleState_lookupStatusEntry(u32 id) {
    if (id >= 0x12f) {
        return 0;
    }

    for (u32 i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].unk0C == id) {
            return &mStatus.entries[i];
        }
    }
    return 0;
}

// The slot with this id and the highest unk10.
cf::CBattleStateEntry* cf::CBattleState::CBattleState_findTopStatusEntry(u32 id) {
    int best;
    u32 i;

    if (id >= 0x12f) {
        return 0;
    }

    best = -1;
    for (i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].unk0C == id) {
            if (best >= 0) {
                if (mStatus.entries[i].unk10 > mStatus.entries[best].unk10) {
                    best = i;
                }
            } else {
                best = i;
            }
        }
    }

    if (best >= 0) {
        return &mStatus.entries[best];
    }
    return 0;
}

// The slot with this id and owner words; c == 0 matches any unk08.
cf::CBattleStateEntry* cf::CBattleState::CBattleState_matchStatusEntry(u32 id, u32 a, u32 b, u32 c) {
    unsigned int i;

    if (id >= 0x12f) {
        return 0;
    }

    for (i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].unk0C == id && mStatus.entries[i].unk00 == a && mStatus.entries[i].unk04 == b && (c == 0 || mStatus.entries[i].unk08 == c)) {
            return &mStatus.entries[i];
        }
    }
    return 0;
}

void cf::CBattleState::CBattleState_addStatusBits4(u32 flags) {
    unk4 = (u16)(unk4 | flags);
}

int cf::CBattleState::CBattleState_getEventMask(u32 id) {
    u16 mask;

    if (id >= 0x12f) {
        return 0;
    }

    mask = 0;

    switch (id) {
    case 0x4:
        mask = 0x1;
        break;
    case 0x7:
        mask = 0x2;
        break;
    case 0x6:
        mask = 0x4;
        break;
    case 0x11:
        mask = 0x8;
        break;
    case 0x9:
        mask = 0x10;
        break;
    case 0x13:
        mask = 0x20;
        break;
    case 0xb:
        mask = 0x40;
        break;
    case 0xc:
        mask = 0x80;
        break;
    case 0xdc:
        mask = 0x100;
        break;
    case 0x12:
        mask = 0x200;
        break;
    case 0x3c:
        mask = 0x400;
        break;
    case 0x3d:
        mask = 0x800;
        break;
    case 0x52:
        mask = 0x1000;
        break;
    case 0x53:
        mask = 0x2000;
        break;
    case 0x54:
        mask = 0x4000;
        break;
    case 0x117:
        mask = 0x8000;
        break;
    }

    return (unk4 & mask) != 0;
}

void cf::CBattleState::CBattleState_addStatusBits6(u32 flags) {
    unk6 = (u16)(unk6 | flags);
}

int cf::CBattleState::CBattleState_getStatusMask(u32 id) {
    u16 mask;

    if (id >= 0x12f) {
        return 0;
    }

    mask = 0;

    switch (id) {
    case 0x4:
        mask = 0x1;
        break;
    case 0x7:
        mask = 0x2;
        break;
    case 0x6:
        mask = 0x4;
        break;
    case 0x11:
        mask = 0x8;
        break;
    case 0x9:
        mask = 0x10;
        break;
    case 0x13:
        mask = 0x20;
        break;
    case 0xb:
        mask = 0x40;
        break;
    case 0xc:
        mask = 0x80;
        break;
    case 0xdc:
        mask = 0x100;
        break;
    case 0x12:
        mask = 0x200;
        break;
    case 0x3c:
        mask = 0x400;
        break;
    case 0x3d:
        mask = 0x800;
        break;
    case 0x52:
        mask = 0x1000;
        break;
    case 0x53:
        mask = 0x2000;
        break;
    case 0x54:
        mask = 0x4000;
        break;
    case 0x117:
        mask = 0x8000;
        break;
    }

    return (unk6 & mask) != 0;
}

void* cf::CBattleState::CObjectParam_getParamPtr() { return &sBattleStateParamBlock; }

const cf::CfObjectActor* cf::CBattleState::CBattleState_getOwner() const { return 0; }

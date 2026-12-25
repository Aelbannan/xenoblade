#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/IUIWindow.hpp"
#include <types.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include <cstring>
#include <string.h>
#include "kyoshin/menu/CMenuBattleDamage.hpp"

#pragma push
#pragma section sdata_type ".sdata" ".sdata"
char sEmptyName[8] = "";  // the name of a battle state without an actor; writable data
#pragma pop

// name-guess, stripped: like getTelopString for the column "name_dbg". Evidence: that name stands in the string pool in
// front of the "name" and "" of getTelopString.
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

cf::CBattleState::CBattleState() : mAntiState(0), mResiState(0) {
    memset(this, 0, sizeof(*this));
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
inline int cf::CBattleState::hasStatusEntry(u32 id) {
    if (id >= 0x12f) {
        return 0;
    }
    for (int i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id) {
            return 1;
        }
    }
    return 0;
}

// Element column ("elem") of a status row.
cf::Element classifyBattleCommand(int index) {
    return (cf::Element)getBdatStringColumnValue(::cf::CfBdat::spBtlBuffListFileData, "elem", index).b;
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

void cf::CBattleState::UnkVirtualFunc19() {}

// Puts a new status in place: defaults per id, the status bit, the damage
// notification for its kind, then either a merge into the slot of the same id
// and owner or a copy into a free slot of the kind's window.
void cf::CBattleState::enterStatusEntry(cf::CBattleStateEntry* arg) {
    // Defaults per id.
    {
        u32 id = arg->mId;

        switch (id) {
        case 0x2c: case 0x2d:
            if (arg->mValue == 0) {
                arg->mValue = 0x64;
            }
            break;
        case 0x35:
            arg->mInterval = 1.0f;
            break;
        case 6: case 9: case 0xb: case 0xc: case 0xf:
            arg->mSourceKey = 0;
            arg->mGiverId = 0;
            break;
        case 0x10:
            arg->mSourceKey = 0;
            arg->mGiverId = 0;
            if (this->getOwner()->mActorFlags & 0x20) {
                arg->mTimeLeft *= 0.5f;
            } else if (this->getOwner()->mActorFlags & 0x40) {
                arg->mTimeLeft *= 1.5;
            }
            break;
        default:
            break;
        }
    }

    // Bit 0: the status has no duration.
    if (0.0f == arg->mTimeLeft) {
        arg->mFlags |= 1;
    } else {
        arg->mFlags &= ~1u;
    }

    if (isBattleEventKind3(arg->mId)) {
        this->mHeldStatusId = arg->mId;
    }

    {
        u32 bitId = arg->mId;
        mStatusBits[bitId >> 5] |= 1 << (bitId & 0x1F);
    }

    int kind = getEnterStatusKind(arg->mId);

    // Damage notification by source (mSource) and kind.
    if ((arg->mSource == 0x2000 || arg->mSource == 0x4000 || arg->mSource == 0x8000) && !(arg->mFlags & 0x800)) {
        if (isBattleStatusKind0(arg->mId)) {
            CfObjectActor* owner = this->getOwner();
            CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 5);
        } else if (isBattleStatusKind1(arg->mId)) {
            CfObjectActor* owner = this->getOwner();
            CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 6);
        } else {
            CfObjectActor* owner = this->getOwner();
            CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 4);
        }
        CUIWindowManager::createMenuUpdate(6, arg->mId, 0, 0);
    } else {
        if (isBattleStatusKind0(arg->mId) && !(arg->mFlags & 0x800)) {
            u32 flags = arg->mFlags;
            if (arg->mGroup == 0 || (flags & 2) || (flags & 0x400)) {
                CfObjectActor* owner = this->getOwner();
                CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 1);
                CUIWindowManager::createMenuUpdate(6, arg->mId, 0, 0);
            }
        } else if (isBattleStatusKind1(arg->mId) && !(arg->mFlags & 0x800)) {
            u32 flags = arg->mFlags;
            if (arg->mGroup == 0 || (flags & 2) || (flags & 0x400)) {
                if (flags & 0x20000) {
                    CfObjectActor* owner = this->getOwner();
                    CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 0x20);
                } else {
                    CfObjectActor* owner = this->getOwner();
                    CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 2);
                }
                CUIWindowManager::createMenuUpdate(6, arg->mId, 0, 0);
            }
        } else if (isBattleEventKind3(arg->mId)) {
            if (!(arg->mFlags & 0x800)) {
                CfObjectActor* owner = this->getOwner();
                CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 1);
                CUIWindowManager::createMenuUpdate(6, arg->mId, 0, 0);
            }
        }
    }

    {
        u32 entryId = arg->mId;

        // Most ids run the slot scan below; the listed ids skip it.
        switch (entryId) {
        default:
        {
            for (int i = 0; i < 0x68; i++) {
                cf::CBattleStateEntry* slot = &this->mStatus.entries[i];
                if (slot->mId != entryId)
                    continue;
                if (slot->mGiverId != arg->mGiverId)
                    continue;
                if (slot->mSourceKey != arg->mSourceKey)
                    continue;
                if (slot->mSource != arg->mSource)
                    continue;

                if (entryId - 0xf <= 1u) {
                    f32 old28 = slot->mIntervalLeft;
                    f32 old20 = slot->mTimeLeft;
                    f32 old1C = slot->mTime;
                    *slot = *arg;
                    slot->mIntervalLeft += old28;
                    slot->mTimeLeft += old20;
                    slot->mTime += old1C;
                    slot->mFlags |= 8;
                    this->notifyEntryUpdated(slot);
                    return;
                }

                if ((slot->mFlags & 4) && (arg->mFlags & 4)) {
                    f32 old28 = slot->mIntervalLeft;
                    s32 old10 = slot->mValue;
                    *slot = *arg;
                    slot->mValue += old10;
                    if (slot->mMaxValue < slot->mValue) {
                        slot->mValue = slot->mMaxValue;
                    }
                    slot->mTime = slot->mTimeLeft;
                    slot->mIntervalLeft = old28;
                    slot->mFlags |= 8;
                    this->notifyEntryUpdated(slot);
                    return;
                }

                if (slot->mValue > arg->mValue) {
                    if (!(slot->mTimeLeft <= arg->mTimeLeft))
                        return;
                }
                {
                    f32 old28 = slot->mIntervalLeft;
                    *slot = *arg;
                    slot->mTime = slot->mTimeLeft;
                    slot->mIntervalLeft = old28;
                    slot->mFlags |= 8;
                    this->notifyEntryUpdated(slot);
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
                if (dst->mId == 0) {
                    *dst = *arg;
                    dst->mTime = dst->mTimeLeft;
                    if (0.0f == dst->mIntervalLeft) {
                        dst->mIntervalLeft = 0.9f * dst->mInterval;
                    }
                    this->notifyEntryUpdated(dst);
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

cf::CfObjectActor* cf::CBattleState::getOwner() { return 0; }

void cf::CBattleState::notifyEntryUpdated(CBattleStateEntry* entry) {}

void cf::CBattleState::enterStatusId(int id) {
    if ((u32)id >= 0x12f) {
        return;
    }
    if (id == 0) {
        return;
    }

    cf::CBattleStateEntry entry;
    memset(&entry, 0, sizeof(entry));
    entry.mId = (u16)id;
    entry.mFlags |= 1;
    this->enterStatusEntry(&entry);
}

// Merges the entry into the staging slot with the same id (highest value,
// clamped), or copies it into a free staging slot.
void cf::CBattleState::addGemEntry(cf::CBattleStateEntry* arg) {
    u32 id = arg->mId;
    mStatusBits[id >> 5] |= 1 << (id & 0x1F);
    cf::CBattleStateEntry* entries = &this->mStatus.entries[0x60];

    cf::CBattleStateEntry* p = entries;
    for (int i = 0; i < 8; i++, p++) {
        if (p->mId == arg->mId) {
            if (p->mValue < arg->mValue) {
                p->mValue = arg->mValue;
            }
            if (arg->mMaxValue != 0 && p->mValue > arg->mMaxValue) {
                p->mValue = arg->mMaxValue;
            }
            this->notifyEntryUpdated(p);
            return;
        }
    }

    p = entries;
    for (int i = 0; i < 8; i++, p++) {
        if (p->mId == 0) {
            *p = *arg;
            p->mTime = p->mTimeLeft;
            p->mIntervalLeft = 0.9f * p->mInterval;
            this->notifyEntryUpdated(p);
            return;
        }
    }
}

// Stage the non-empty records of an 8-entry arts table as staging entries
// (0x2000 type, 0x4000 when the record's top flag bit is set), then keep a
// verbatim copy of the table.
void cf::CBattleState::setGemTable(const cf::CBattleStateGemTable* table) {
    this->clearGemEntries();

    for (int i = 0; i < 8; i++) {
        bool empty = false;
        if (table->entries[i].mSkill == 0 && table->entries[i].mAttrType == 0 && table->entries[i].mStatusId == 0) {
            empty = true;
        }
        if (!empty) {
            cf::CBattleStateEntry entry;
            memset(&entry, 0, sizeof(entry));
            entry.mId = table->entries[i].mStatusId;
            entry.mSource = 0x2000;
            entry.mValue = table->entries[i].mValue;
            entry.mValue2 = table->entries[i].mValue2;
            entry.mMaxValue = table->entries[i].mMax;
            entry.mRate = table->entries[i].mRate;
            entry.mFlags |= 1;
            if (table->entries[i].flag) {
                entry.mSource = 0x4000;
            }
            this->addGemEntry(&entry);
        }
    }

    this->mGems = *table;
}

// Clears the 8 staging slots and the status bits nothing else needs.
void cf::CBattleState::clearGemEntries() {
    cf::CBattleStateEntry* entry = &this->mStatus.entries[0x60];
    for (int i = 0; i < 8; i++, entry++) {
        u32 id = entry->mId;
        memset(entry, 0, sizeof(*entry));
        if (!hasStatusEntry(id)) {
            this->mStatusBits[id >> 5] &= ~(1 << (id & 0x1F));
        }
    }
    memset(&mGems, 0, sizeof(mGems));
}

// Ends a status: removes the slots tied to its key, then the slots with its id
// (and the same owner words, unless bit 0x200 is set).
void cf::CBattleState::removeStatusEntry(cf::CBattleStateEntry* entry) {
    if (isBattleEventKind3(entry->mId)) {
        this->mHeldStatusId = 0;
    }

    this->removeKeyedEntries(entry);

    cf::CBattleStateEntry* slot = this->mStatus.entries;
    for (int i = 0; i < 0x68; i++, slot++) {
        if (slot->mId != entry->mId) {
            continue;
        }

        if ((entry->mFlags & 0x200) == 0) {
            if (slot->mGiverId != entry->mGiverId) {
                continue;
            }
            if (slot->mSourceKey != entry->mSourceKey) {
                continue;
            }
            if (slot->mSource != entry->mSource) {
                continue;
            }
            if (slot->mGroup != entry->mGroup) {
                continue;
            }
        }

        cf::CBattleStateEntry saved = *slot;
        memset(slot, 0, 0x34);

        this->removeKeyedEntries(&saved);

        u16 savedId = saved.mId;
        if (!hasStatusEntry(savedId)) {
            this->mStatusBits[savedId >> 5] &= ~(1 << (savedId & 0x1F));
        }
        this->notifyEntryRemoved(&saved);

        if (entry->mId == 0) {
            break;
        }
    }
}

void cf::CBattleState::notifyEntryRemoved(CBattleStateEntry* entry) {}

// Remove every status of arg's group (and, unless flag 0x200 is set, of the
// same giver and source).
void cf::CBattleState::removeKeyedEntries(cf::CBattleStateEntry* arg) {
    if (arg->mGroup == 0) {
        return;
    }

    cf::CBattleStateEntry key = *arg;
    cf::CBattleStateEntry* slot = this->mStatus.entries;
    u16 keyId = key.mGroup;
    u32 anyOwner = key.mFlags & 0x200;
    u32 key04 = key.mSourceKey;
    u32 key08 = key.mSource;
    for (int i = 0; i < 0x68; i++, slot++) {
        if (slot->mGroup != keyId) {
            continue;
        }
        if (anyOwner == 0) {
            if (slot->mGiverId != key.mGiverId || slot->mSourceKey != key04 || slot->mSource != key08) {
                continue;
            }
        }

        if (isBattleEventKind3(slot->mId)) {
            this->mHeldStatusId = 0;
        }

        cf::CBattleStateEntry saved = *slot;
        memset(slot, 0, sizeof(*slot));
        u16 savedId = saved.mId;
        if (!hasStatusEntry(savedId)) {
            this->mStatusBits[savedId >> 5] &= ~(1 << (savedId & 0x1F));
        }
        this->notifyEntryRemoved(&saved);
    }
}

void cf::CBattleState::removeStatusAt(int id) {
    cf::CBattleStateEntry entry = mStatus.entries[id];
    this->removeStatusEntry(&entry);
}

void cf::CBattleState::clearStatusId(u32 id) {
    cf::CBattleStateEntry entry;

    if (id >= 0x12f) {
        return;
    }
    if (id == 0) {
        return;
    }
    if (this->isStatusActive(id) == 0) {
        return;
    }

    memset(&entry, 0, sizeof(entry));
    entry.mId = id;
    entry.mFlags |= 0x200;
    entry.mGroup = id;
    this->removeStatusEntry(&entry);
}

void cf::CBattleState::clearGemEntry(u32 id) {
    if (id >= 0x12f) {
        return;
    }
    if (id == 0) {
        return;
    }

    cf::CBattleStateEntry* entry = &this->mStatus.entries[0x60];
    for (u32 i = 0; i < 8; i++, entry++) {
        if (entry->mId == id) {
            memset(entry, 0, 0x34);
            return;
        }
    }
}

// Removes every slot whose flag word meets the mask.
void cf::CBattleState::clearEntriesByMask(u32 mask) {
    for (int i = 0; i < 0x68; i++) {
        cf::CBattleStateEntry* entry = &this->mStatus.entries[i];
        if (entry->mFlags & mask) {
            this->notifyEntryRemoved(entry);
            u32 id = entry->mId;
            memset(entry, 0, sizeof(*entry));
            if (!hasStatusEntry(id)) {
                this->mStatusBits[id >> 5] &= ~(1 << (id & 0x1F));
            }
        }
    }
}

cf::CBattleStateEntry* cf::CBattleState::getStatusSlot(int index) {
    return &mStatus.entries[index];
}

cf::CBattleStateEntry* cf::CBattleState::getBuffSlot(unsigned long index) {
    return &mStatus.entries[index];
}

cf::CBattleStateEntry* cf::CBattleState::getDebuffSlot(unsigned long index) {
    return &(&mStatus.entries[0x20])[index];
}

cf::CBattleStateEntry* cf::CBattleState::getOtherSlot(int index) {
    return &(&mStatus.entries[0x40])[index];
}

// Tests a status bit. Ids from 0x12F on are queries over all statuses:
//   0x131 / 0x132  any of kind 0 / 1
//   0x133..0x138   any of one element
//   0x139..0x13E   any of kind 0 of one element
//   0x13F..0x144   any of kind 1 of one element
int cf::CBattleState::isStatusActive(u32 id) {
    int i;

    if (id >= 0x12f) {
        switch (id) {
        case 0x131:
            for (i = 1; i < 0x12f; i++) {
                if (isBattleStatusKind0(i) && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                    return 1;
                }
            }
            break;
        case 0x132:
            for (i = 1; i < 0x12f; i++) {
                if (isBattleStatusKind1(i) && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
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
                cf::Element elem = classifyBattleCommand(i);
                if (id - 0x139 == elem - cf::ELEMENT_FIRE && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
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
                if (isBattleStatusKind0(i)) {
                    cf::Element elem = classifyBattleCommand(i);
                    if (id - 0x139 == elem - cf::ELEMENT_FIRE && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                        return 1;
                    }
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
                if (isBattleStatusKind1(i)) {
                    cf::Element elem = classifyBattleCommand(i);
                    if (id - 0x13f == elem - cf::ELEMENT_FIRE && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                        return 1;
                    }
                }
            }
            break;
        }
        return 0;
    }
    return ((1u << (id & 0x1F)) & this->mStatusBits[id >> 5]) != 0;
}

int cf::CBattleState::countStatusEntries(u32 id) {
    if (id >= 0x12f) {
        return 0;
    }
    int count = 0;
    for (int i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id) {
            count++;
        }
    }
    return count;
}

cf::CBattleStateEntry* cf::CBattleState::findStatusEntry(u32 id) {
    if (id >= 0x12f) {
        return 0;
    }

    for (u32 i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id) {
            return &mStatus.entries[i];
        }
    }
    return 0;
}

cf::CBattleStateEntry* cf::CBattleState::lookupStatusEntry(u32 id) {
    if (id >= 0x12f) {
        return 0;
    }

    for (u32 i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id) {
            return &mStatus.entries[i];
        }
    }
    return 0;
}

// The slot with this id and the highest value.
cf::CBattleStateEntry* cf::CBattleState::findTopStatusEntry(u32 id) {

    if (id >= 0x12f) {
        return 0;
    }

    int best = -1;
    for (u32 i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id) {
            if (best >= 0) {
                if (mStatus.entries[i].mValue > mStatus.entries[best].mValue) {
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

// The slot with this id and owner words; c == 0 matches any source.
cf::CBattleStateEntry* cf::CBattleState::matchStatusEntry(u32 id, u32 a, u32 b, u32 c) {

    if (id >= 0x12f) {
        return 0;
    }

    for (unsigned int i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id && mStatus.entries[i].mGiverId == a && mStatus.entries[i].mSourceKey == b && (c == 0 || mStatus.entries[i].mSource == c)) {
            return &mStatus.entries[i];
        }
    }
    return 0;
}

void cf::CBattleState::addAntiState(u32 flags) {
    mAntiState = (u16)(mAntiState | flags);
}

int cf::CBattleState::hasAntiState(u32 id) {

    if (id >= 0x12f) {
        return 0;
    }

    u16 mask = 0;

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

    return (mAntiState & mask) != 0;
}

void cf::CBattleState::addResiState(u32 flags) {
    mResiState = (u16)(mResiState | flags);
}

int cf::CBattleState::hasResiState(u32 id) {

    if (id >= 0x12f) {
        return 0;
    }

    u16 mask = 0;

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

    return (mResiState & mask) != 0;
}

const char* cf::CBattleState::getObjectName() { return sEmptyName; }

const cf::CfObjectActor* cf::CBattleState::getOwner() const { return 0; }

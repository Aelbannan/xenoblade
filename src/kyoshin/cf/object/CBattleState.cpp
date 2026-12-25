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
// name-guess
enum StatusKind {
    STATUS_KIND_BUFF = 0,
    STATUS_KIND_DEBUFF = 1,
    STATUS_KIND_OTHER = 2,
    STATUS_KIND_HELD = 3 // one at a time: mHeldStatusId
};

static inline int getEnterStatusKind(int value) {
    int kind;

    switch (value) {
    case cf::BATTLE_STATUS_ATTACK_SPEED_UP: case cf::BATTLE_STATUS_MOVE_SPEED_UP: case cf::BATTLE_STATUS_DEBUFF_GUARD:
    case cf::BATTLE_STATUS_BARRIER: case cf::BATTLE_STATUS_REGENERATION: case cf::BATTLE_STATUS_HEAL_ON_HIT:
    case cf::BATTLE_STATUS_PHYS_RESIST_UP: case cf::BATTLE_STATUS_ETHER_RESIST_UP:
    case cf::BATTLE_STATUS_STR_UP: case cf::BATTLE_STATUS_AGI_UP: case cf::BATTLE_STATUS_ETH_UP: case cf::BATTLE_STATUS_ARM_PHY_UP:
    case cf::BATTLE_STATUS_ARM_ETH_UP: case cf::BATTLE_STATUS_MAX_HP_UP: case cf::BATTLE_STATUS_PHYS_ARTS_UP:
    case cf::BATTLE_STATUS_ARTS_GUARD: case cf::BATTLE_STATUS_PIERCE_ARMOUR: case cf::BATTLE_STATUS_PIERCE_ALL_ARMOUR:
    case cf::BATTLE_STATUS_EVADE: case 0xd2: case 0xd3: case 0xec:
    case cf::BATTLE_STATUS_REFLECT: case cf::BATTLE_STATUS_HEAL_ON_HIT_RATE: case 0x12d:
        kind = STATUS_KIND_BUFF;
        break;
    case cf::BATTLE_STATUS_ATTACK_SPEED_DOWN: case cf::BATTLE_STATUS_MOVE_SPEED_DOWN: case cf::BATTLE_STATUS_BIND:
    case cf::BATTLE_STATUS_ACT_FAIL: case 8: case cf::BATTLE_STATUS_SLEEP: case 10: case cf::BATTLE_STATUS_SWAY:
    case cf::BATTLE_STATUS_ARTS_SEAL: case 13:
    case 14: case cf::BATTLE_STATUS_FAINT: case cf::BATTLE_STATUS_DOWN: case cf::BATTLE_STATUS_TARGET_LOCK:
    case cf::BATTLE_STATUS_BREAK: case cf::BATTLE_STATUS_NO_DEFENCE: case cf::BATTLE_STATUS_CAST_SLOW: case cf::BATTLE_STATUS_RECAST_SLOW:
    case cf::BATTLE_STATUS_PHYS_RESIST_DOWN: case cf::BATTLE_STATUS_ETHER_RESIST_DOWN: case cf::BATTLE_STATUS_STR_DOWN:
    case cf::BATTLE_STATUS_AGI_DOWN: case cf::BATTLE_STATUS_ETH_DOWN: case cf::BATTLE_STATUS_ARM_PHY_DOWN:
    case cf::BATTLE_STATUS_ARM_ETH_DOWN: case cf::BATTLE_STATUS_MAX_HP_DOWN:
    case cf::BATTLE_STATUS_DOT: case cf::BATTLE_STATUS_DOT_A: case cf::BATTLE_STATUS_DOT_B: case cf::BATTLE_STATUS_DOT_C:
    case cf::BATTLE_STATUS_DOT_D: case cf::BATTLE_STATUS_INSTANT_DEATH: case cf::BATTLE_STATUS_DRAIN_HP:
    case cf::BATTLE_STATUS_DRAIN_HP_RATE: case cf::BATTLE_STATUS_DRAIN_DAMAGE: case cf::BATTLE_STATUS_DRAIN_TP: case cf::BATTLE_STATUS_AURA_SEAL:
        kind = STATUS_KIND_DEBUFF;
        break;
    case 0xea: case cf::BATTLE_STATUS_HATE_AROUND: case 0xee: case cf::BATTLE_STATUS_RECAST_STANCE: case 0xf0: case 0xf1: case 0xf2: case 0xf3:
    case 0xf4: case 0xf5: case 0xf6: case cf::BATTLE_STATUS_PLAY_DEAD: case 0xf9: case 0xfa: case 0xfb: case cf::BATTLE_STATUS_SURVIVE:
    case 0xfd: case 0xfe: case cf::BATTLE_STATUS_SURVIVE_2: case cf::BATTLE_STATUS_MIN_HATE: case 0x102:
    case cf::BATTLE_STATUS_COUNTER_DAMAGE: case cf::BATTLE_STATUS_ELEMENT_AURA_WIDE: case cf::BATTLE_STATUS_FULL_TP:
    case 0x10b: case 0x10c: case cf::BATTLE_STATUS_LEVEL_UP: case cf::BATTLE_STATUS_AIM_AT_ONE: case 0x113: case 0x114: case 0x115: case 0x116:
        kind = STATUS_KIND_HELD;
        break;
    default:
        kind = STATUS_KIND_OTHER;
        break;
    }
    return kind;
}

// Whether any status slot still holds the id.
inline int cf::CBattleState::hasStatusEntry(u32 id) {
    if (id >= cf::BATTLE_STATUS_COUNT) {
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
cf::Element getBuffElement(int index) {
    return (cf::Element)getBdatStringColumnValue(::cf::CfBdat::spBtlBuffListFileData, "elem", index).b;
}

bool isBattleStatusKind3(int value) {
    return getEnterStatusKind(value) == STATUS_KIND_HELD;
}

bool isBattleStatusKind1(int value) { return getEnterStatusKind(value) == STATUS_KIND_DEBUFF; }

bool isBattleEventKind1(int value) {
    if (value - cf::BATTLE_STATUS_FAINT <= 1u) {
        return 0;
    }
    return getEnterStatusKind(value) == STATUS_KIND_DEBUFF;
}

bool isBattleStatusKind0(int value) { return getEnterStatusKind(value) == STATUS_KIND_BUFF; }

// With the flag set only three ids pass; without it, a 64-bit mask over
// 0xD5..0x107 picks them.
int isArtsUsable(u32 id, u32 flag) {
    if (flag != 0) {
        int r = 0;

        if (id == cf::BATTLE_STATUS_HEAL || id == cf::BATTLE_STATUS_HEAL_BY_DEBUFFS || id == cf::BATTLE_STATUS_GIVE_HP) {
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

bool isBattleStatusValid(unsigned int value) { return value - cf::BATTLE_STATUS_ELEMENT_AURA_ELECTRIC <= 5u; }

void cf::CBattleState::UnkVirtualFunc19() {}

// Puts a new status in place: defaults per id, the status bit, the damage
// notification for its kind, then either a merge into the slot of the same id
// and owner or a copy into a free slot of the kind's window.
void cf::CBattleState::enterStatusEntry(cf::CBattleStateEntry* arg) {
    // Defaults per id.
    {
        u32 id = arg->mId;

        switch (id) {
        case cf::BATTLE_STATUS_CAST_FAST: case cf::BATTLE_STATUS_RECAST_FAST:
            if (arg->mValue == 0) {
                arg->mValue = 0x64;
            }
            break;
        case cf::BATTLE_STATUS_NATURAL_RECOVERY:
            arg->mInterval = 1.0f;
            break;
        case cf::BATTLE_STATUS_BIND: case cf::BATTLE_STATUS_SLEEP: case cf::BATTLE_STATUS_SWAY: case cf::BATTLE_STATUS_ARTS_SEAL:
        case cf::BATTLE_STATUS_FAINT:
            arg->mSourceKey = 0;
            arg->mGiverId = 0;
            break;
        case cf::BATTLE_STATUS_DOWN:
            arg->mSourceKey = 0;
            arg->mGiverId = 0;
            if (this->getOwner()->mActorFlags & cf::CActorParam::ACTOR_FLAG_DOWN_SHORTER) {
                arg->mTimeLeft *= 0.5f;
            } else if (this->getOwner()->mActorFlags & cf::CActorParam::ACTOR_FLAG_DOWN_LONGER) {
                arg->mTimeLeft *= 1.5;
            }
            break;
        default:
            break;
        }
    }

    // Bit 0: the status has no duration.
    if (0.0f == arg->mTimeLeft) {
        arg->mFlags |= cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
    } else {
        arg->mFlags &= ~cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
    }

    if (isBattleStatusKind3(arg->mId)) {
        this->mHeldStatusId = arg->mId;
    }

    {
        u32 bitId = arg->mId;
        mStatusBits[bitId >> 5] |= 1 << (bitId & 0x1F);
    }

    int kind = getEnterStatusKind(arg->mId);

    // Damage notification by source (mSource) and kind.
    if ((arg->mSource == cf::CBattleStateEntry::SOURCE_GEM || arg->mSource == cf::CBattleStateEntry::SOURCE_GEM_ATTACK ||
        arg->mSource == cf::CBattleStateEntry::SOURCE_STATUS) && !(arg->mFlags & cf::CBattleStateEntry::FLAG_SILENT)) {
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
        if (isBattleStatusKind0(arg->mId) && !(arg->mFlags & cf::CBattleStateEntry::FLAG_SILENT)) {
            u32 flags = arg->mFlags;
            if (arg->mGroup == 0 || (flags & cf::CBattleStateEntry::FLAG_GROUP_MAIN) || (flags & cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP)) {
                CfObjectActor* owner = this->getOwner();
                CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 1);
                CUIWindowManager::createMenuUpdate(6, arg->mId, 0, 0);
            }
        } else if (isBattleStatusKind1(arg->mId) && !(arg->mFlags & cf::CBattleStateEntry::FLAG_SILENT)) {
            u32 flags = arg->mFlags;
            if (arg->mGroup == 0 || (flags & cf::CBattleStateEntry::FLAG_GROUP_MAIN) || (flags & cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP)) {
                if (flags & cf::CBattleStateEntry::FLAG_FROM_SPIKE) {
                    CfObjectActor* owner = this->getOwner();
                    CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 0x20);
                } else {
                    CfObjectActor* owner = this->getOwner();
                    CMenuBattleDamage::filterNotifyDamage(owner->mObjectId, arg->mId, 2);
                }
                CUIWindowManager::createMenuUpdate(6, arg->mId, 0, 0);
            }
        } else if (isBattleStatusKind3(arg->mId)) {
            if (!(arg->mFlags & cf::CBattleStateEntry::FLAG_SILENT)) {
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

                if (entryId - cf::BATTLE_STATUS_FAINT <= 1u) {
                    f32 old28 = slot->mIntervalLeft;
                    f32 old20 = slot->mTimeLeft;
                    f32 old1C = slot->mTime;
                    *slot = *arg;
                    slot->mIntervalLeft += old28;
                    slot->mTimeLeft += old20;
                    slot->mTime += old1C;
                    slot->mFlags |= cf::CBattleStateEntry::FLAG_UPDATED;
                    this->notifyEntryUpdated(slot);
                    return;
                }

                if ((slot->mFlags & cf::CBattleStateEntry::FLAG_ADD_UP) && (arg->mFlags & cf::CBattleStateEntry::FLAG_ADD_UP)) {
                    f32 old28 = slot->mIntervalLeft;
                    s32 old10 = slot->mValue;
                    *slot = *arg;
                    slot->mValue += old10;
                    if (slot->mMaxValue < slot->mValue) {
                        slot->mValue = slot->mMaxValue;
                    }
                    slot->mTime = slot->mTimeLeft;
                    slot->mIntervalLeft = old28;
                    slot->mFlags |= cf::CBattleStateEntry::FLAG_UPDATED;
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
                    slot->mFlags |= cf::CBattleStateEntry::FLAG_UPDATED;
                    this->notifyEntryUpdated(slot);
                    return;
                }
            }
        }

        {
            for (int i = 0; i < 0x20; i++) {
                cf::CBattleStateEntry* dst;
                if (kind == STATUS_KIND_BUFF) {
                    dst = &this->mStatus.entries[i];
                } else if (kind == STATUS_KIND_DEBUFF) {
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
        case 0x99: case cf::BATTLE_STATUS_HATE_CUT: case cf::BATTLE_STATUS_HEAL: case cf::BATTLE_STATUS_REVIVE:
        case cf::BATTLE_STATUS_REMOVE_BUFFS: case 0xd9: case cf::BATTLE_STATUS_ADD_HATE:
        case cf::BATTLE_STATUS_TP_TO_HATE: case cf::BATTLE_STATUS_INSTANT_DEATH: case cf::BATTLE_STATUS_GIVE_HP:
        case cf::BATTLE_STATUS_MAX_HP_TO_TP: case cf::BATTLE_STATUS_DRAIN_HP: case cf::BATTLE_STATUS_DRAIN_HP_RATE:
        case cf::BATTLE_STATUS_DRAIN_DAMAGE:
        case cf::BATTLE_STATUS_DRAIN_TP: case cf::BATTLE_STATUS_DOWN_OR_BIND: case cf::BATTLE_STATUS_HEAL_BY_DEBUFFS:
        case cf::BATTLE_STATUS_DAMAGE_BY_DEBUFFS: case cf::BATTLE_STATUS_HP_TO_TP: case cf::BATTLE_STATUS_SPAWN_CHILDREN:
        case cf::BATTLE_STATUS_ADD_PARTY_GAUGE: case cf::BATTLE_STATUS_TAKE_HATE: case cf::BATTLE_STATUS_HELD_LONGER:
        case cf::BATTLE_STATUS_ADD_TENSION: case cf::BATTLE_STATUS_SPAWN_ELEMENT: case cf::BATTLE_STATUS_REMOVE_ALL:
            break;
        }
    }
}

cf::CfObjectActor* cf::CBattleState::getOwner() { return 0; }

void cf::CBattleState::notifyEntryUpdated(CBattleStateEntry* entry) {}

void cf::CBattleState::enterStatusId(int id) {
    if ((u32)id >= cf::BATTLE_STATUS_COUNT) {
        return;
    }
    if (id == 0) {
        return;
    }

    cf::CBattleStateEntry entry;
    memset(&entry, 0, sizeof(entry));
    entry.mId = (u16)id;
    entry.mFlags |= cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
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
            entry.mSource = cf::CBattleStateEntry::SOURCE_GEM;
            entry.mValue = table->entries[i].mValue;
            entry.mValue2 = table->entries[i].mValue2;
            entry.mMaxValue = table->entries[i].mMax;
            entry.mRate = table->entries[i].mRate;
            entry.mFlags |= cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
            if (table->entries[i].flag) {
                entry.mSource = cf::CBattleStateEntry::SOURCE_GEM_ATTACK;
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
    if (isBattleStatusKind3(entry->mId)) {
        this->mHeldStatusId = 0;
    }

    this->removeKeyedEntries(entry);

    cf::CBattleStateEntry* slot = this->mStatus.entries;
    for (int i = 0; i < 0x68; i++, slot++) {
        if (slot->mId != entry->mId) {
            continue;
        }

        if ((entry->mFlags & cf::CBattleStateEntry::FLAG_ANY_GIVER) == 0) {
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

        if (isBattleStatusKind3(slot->mId)) {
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

    if (id >= cf::BATTLE_STATUS_COUNT) {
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
    entry.mFlags |= cf::CBattleStateEntry::FLAG_ANY_GIVER;
    entry.mGroup = id;
    this->removeStatusEntry(&entry);
}

void cf::CBattleState::clearGemEntry(u32 id) {
    if (id >= cf::BATTLE_STATUS_COUNT) {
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

    if (id >= cf::BATTLE_STATUS_COUNT) {
        switch (id) {
        case cf::BATTLE_STATUS_ANY_BUFF:
            for (i = 1; i < cf::BATTLE_STATUS_COUNT; i++) {
                if (isBattleStatusKind0(i) && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                    return 1;
                }
            }
            break;
        case cf::BATTLE_STATUS_ANY_DEBUFF:
            for (i = 1; i < cf::BATTLE_STATUS_COUNT; i++) {
                if (isBattleStatusKind1(i) && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                    return 1;
                }
            }
            break;
        case cf::BATTLE_STATUS_ANY_FIRE:
        case cf::BATTLE_STATUS_ANY_WATER:
        case cf::BATTLE_STATUS_ANY_ELECTRIC:
        case cf::BATTLE_STATUS_ANY_ICE:
        case cf::BATTLE_STATUS_ANY_WIND:
        case cf::BATTLE_STATUS_ANY_EARTH:
            for (i = 1; i < cf::BATTLE_STATUS_COUNT; i++) {
                cf::Element elem = getBuffElement(i);
                if (id - cf::BATTLE_STATUS_ANY_BUFF_FIRE == elem - cf::ELEMENT_FIRE && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                    return 1;
                }
            }
            break;
        case cf::BATTLE_STATUS_ANY_BUFF_FIRE:
        case cf::BATTLE_STATUS_ANY_BUFF_WATER:
        case cf::BATTLE_STATUS_ANY_BUFF_ELECTRIC:
        case cf::BATTLE_STATUS_ANY_BUFF_ICE:
        case cf::BATTLE_STATUS_ANY_BUFF_WIND:
        case cf::BATTLE_STATUS_ANY_BUFF_EARTH:
            for (i = 1; i < cf::BATTLE_STATUS_COUNT; i++) {
                if (isBattleStatusKind0(i)) {
                    cf::Element elem = getBuffElement(i);
                    if (id - cf::BATTLE_STATUS_ANY_BUFF_FIRE == elem - cf::ELEMENT_FIRE && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                        return 1;
                    }
                }
            }
            break;
        case cf::BATTLE_STATUS_ANY_DEBUFF_FIRE:
        case cf::BATTLE_STATUS_ANY_DEBUFF_WATER:
        case cf::BATTLE_STATUS_ANY_DEBUFF_ELECTRIC:
        case cf::BATTLE_STATUS_ANY_DEBUFF_ICE:
        case cf::BATTLE_STATUS_ANY_DEBUFF_WIND:
        case cf::BATTLE_STATUS_ANY_DEBUFF_EARTH:
            for (i = 1; i < cf::BATTLE_STATUS_COUNT; i++) {
                if (isBattleStatusKind1(i)) {
                    cf::Element elem = getBuffElement(i);
                    if (id - cf::BATTLE_STATUS_ANY_DEBUFF_FIRE == elem - cf::ELEMENT_FIRE && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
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
    if (id >= cf::BATTLE_STATUS_COUNT) {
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
    if (id >= cf::BATTLE_STATUS_COUNT) {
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
    if (id >= cf::BATTLE_STATUS_COUNT) {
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

    if (id >= cf::BATTLE_STATUS_COUNT) {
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

    if (id >= cf::BATTLE_STATUS_COUNT) {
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

    if (id >= cf::BATTLE_STATUS_COUNT) {
        return 0;
    }

    u16 mask = 0;

    switch (id) {
    case cf::BATTLE_STATUS_ATTACK_SPEED_DOWN:
        mask = 0x1;
        break;
    case cf::BATTLE_STATUS_ACT_FAIL:
        mask = 0x2;
        break;
    case cf::BATTLE_STATUS_BIND:
        mask = 0x4;
        break;
    case cf::BATTLE_STATUS_TARGET_LOCK:
        mask = 0x8;
        break;
    case cf::BATTLE_STATUS_SLEEP:
        mask = 0x10;
        break;
    case cf::BATTLE_STATUS_NO_DEFENCE:
        mask = 0x20;
        break;
    case cf::BATTLE_STATUS_SWAY:
        mask = 0x40;
        break;
    case cf::BATTLE_STATUS_ARTS_SEAL:
        mask = 0x80;
        break;
    case cf::BATTLE_STATUS_INSTANT_DEATH:
        mask = 0x100;
        break;
    case cf::BATTLE_STATUS_BREAK:
        mask = 0x200;
        break;
    case cf::BATTLE_STATUS_PHYS_RESIST_DOWN:
        mask = 0x400;
        break;
    case cf::BATTLE_STATUS_ETHER_RESIST_DOWN:
        mask = 0x800;
        break;
    case cf::BATTLE_STATUS_STR_DOWN:
        mask = 0x1000;
        break;
    case cf::BATTLE_STATUS_AGI_DOWN:
        mask = 0x2000;
        break;
    case cf::BATTLE_STATUS_ETH_DOWN:
        mask = 0x4000;
        break;
    case cf::BATTLE_STATUS_AURA_SEAL:
        mask = 0x8000;
        break;
    }

    return (mAntiState & mask) != 0;
}

void cf::CBattleState::addResiState(u32 flags) {
    mResiState = (u16)(mResiState | flags);
}

int cf::CBattleState::hasResiState(u32 id) {

    if (id >= cf::BATTLE_STATUS_COUNT) {
        return 0;
    }

    u16 mask = 0;

    switch (id) {
    case cf::BATTLE_STATUS_ATTACK_SPEED_DOWN:
        mask = 0x1;
        break;
    case cf::BATTLE_STATUS_ACT_FAIL:
        mask = 0x2;
        break;
    case cf::BATTLE_STATUS_BIND:
        mask = 0x4;
        break;
    case cf::BATTLE_STATUS_TARGET_LOCK:
        mask = 0x8;
        break;
    case cf::BATTLE_STATUS_SLEEP:
        mask = 0x10;
        break;
    case cf::BATTLE_STATUS_NO_DEFENCE:
        mask = 0x20;
        break;
    case cf::BATTLE_STATUS_SWAY:
        mask = 0x40;
        break;
    case cf::BATTLE_STATUS_ARTS_SEAL:
        mask = 0x80;
        break;
    case cf::BATTLE_STATUS_INSTANT_DEATH:
        mask = 0x100;
        break;
    case cf::BATTLE_STATUS_BREAK:
        mask = 0x200;
        break;
    case cf::BATTLE_STATUS_PHYS_RESIST_DOWN:
        mask = 0x400;
        break;
    case cf::BATTLE_STATUS_ETHER_RESIST_DOWN:
        mask = 0x800;
        break;
    case cf::BATTLE_STATUS_STR_DOWN:
        mask = 0x1000;
        break;
    case cf::BATTLE_STATUS_AGI_DOWN:
        mask = 0x2000;
        break;
    case cf::BATTLE_STATUS_ETH_DOWN:
        mask = 0x4000;
        break;
    case cf::BATTLE_STATUS_AURA_SEAL:
        mask = 0x8000;
        break;
    }

    return (mResiState & mask) != 0;
}

const char* cf::CBattleState::getObjectName() { return sEmptyName; }

const cf::CfObjectActor* cf::CBattleState::getOwner() const { return 0; }

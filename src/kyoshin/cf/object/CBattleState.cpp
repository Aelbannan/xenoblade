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
    if (name.str != nullptr && std::strcmp(name.str, "") != 0) {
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
    case cf::BATTLE_STATUS_EVADE: case 0xd2: case 0xd3: case cf::BATTLE_STATUS_ALL_RESIST_UP:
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
    case cf::BATTLE_STATUS_MONADO_ARTS: case cf::BATTLE_STATUS_HATE_AROUND: case cf::BATTLE_STATUS_DUEL: case cf::BATTLE_STATUS_RECAST_STANCE: case cf::BATTLE_STATUS_REGENERATION_STANCE: case cf::BATTLE_STATUS_REGENERATION_STANCE_NO_ARTS: case cf::BATTLE_STATUS_VANISH: case cf::BATTLE_STATUS_PARTY_STR_UP:
    case cf::BATTLE_STATUS_DUEL_DOUBLE_ATTACK: case cf::BATTLE_STATUS_HIT_AND_EVADE_UP: case cf::BATTLE_STATUS_STEAL_TP: case cf::BATTLE_STATUS_PLAY_DEAD: case cf::BATTLE_STATUS_RANDOM_BUFF: case cf::BATTLE_STATUS_CURE_AND_REGENERATE: case cf::BATTLE_STATUS_BERSERK: case cf::BATTLE_STATUS_SURVIVE:
    case cf::BATTLE_STATUS_SPIKE_STANCE: case cf::BATTLE_STATUS_HATE_STANCE: case cf::BATTLE_STATUS_SURVIVE_2: case cf::BATTLE_STATUS_MIN_HATE: case cf::BATTLE_STATUS_HASTE_AND_CURE:
    case cf::BATTLE_STATUS_COUNTER_DAMAGE: case cf::BATTLE_STATUS_ELEMENT_AURA_WIDE: case cf::BATTLE_STATUS_FULL_TP:
    case cf::BATTLE_STATUS_DUEL_CRITICAL: case 0x10c: case cf::BATTLE_STATUS_LEVEL_UP: case cf::BATTLE_STATUS_AIM_AT_ONE: case cf::BATTLE_STATUS_ENEMY_REGENERATION: case cf::BATTLE_STATUS_ENEMY_EVASION: case 0x115: case cf::BATTLE_STATUS_EVADES_ALL:
        kind = STATUS_KIND_HELD;
        break;
    default:
        kind = STATUS_KIND_OTHER;
        break;
    }
    return kind;
}

// Whether any status slot still holds the id.
inline bool cf::CBattleState::hasStatusEntry(u32 id) {
    if (id >= cf::BATTLE_STATUS_COUNT) {
        return false;
    }
    for (int i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id) {
            return true;
        }
    }
    return false;
}

// Element column ("elem") of a status row.
cf::Element getBuffElement(int index) {
    return (cf::Element)getBdatStringColumnValue(::cf::CfBdat::spBtlBuffListFileData, "elem", index).b;
}

bool isHeldStatus(int id) {
    return getEnterStatusKind(id) == STATUS_KIND_HELD;
}

bool isDebuffStatus(int id) { return getEnterStatusKind(id) == STATUS_KIND_DEBUFF; }

// A debuff, but not FAINT and DOWN.
bool isDebuffExceptDown(int id) {
    if (id - cf::BATTLE_STATUS_FAINT <= 1u) {
        return 0;
    }
    return getEnterStatusKind(id) == STATUS_KIND_DEBUFF;
}

bool isBuffStatus(int id) { return getEnterStatusKind(id) == STATUS_KIND_BUFF; }

// Whether a status gives HP to its target. Without healOnly the three that drain HP count too.
bool isHealingStatus(u32 id, u32 healOnly) {
    if (healOnly != 0) {
        bool r = false;

        if (id == cf::BATTLE_STATUS_HEAL || id == cf::BATTLE_STATUS_HEAL_BY_DEBUFFS || id == cf::BATTLE_STATUS_GIVE_HP) {
            r = true;
        }
        return r;
    } else {
        int r = false;

        if (id - cf::BATTLE_STATUS_HEAL <= cf::BATTLE_STATUS_HEAL_BY_DEBUFFS - cf::BATTLE_STATUS_HEAL) {
            // HEAL, GIVE_HP, DRAIN_HP, DRAIN_HP_RATE, DRAIN_DAMAGE and HEAL_BY_DEBUFFS
            if ((1ULL << (id - cf::BATTLE_STATUS_HEAL)) & 0x0004000000001D01ULL) {
                r = true;
            }
        }
        return r;
    }
}

bool isElementAura(unsigned int id) { return id - cf::BATTLE_STATUS_ELEMENT_AURA_ELECTRIC <= 5u; }

void cf::CBattleState::UnkVirtualFunc19() {}

// Puts a new status in place: defaults per id, the status bit, the damage
// label for its kind, then either a merge into the entry of the same id, giver
// and source or a copy into a free entry of its kind.
void cf::CBattleState::enterStatusEntry(cf::CBattleStateEntry* entry) {
    // Defaults per id.
    {
        u32 id = entry->mId;

        switch (id) {
        case cf::BATTLE_STATUS_CAST_FAST: case cf::BATTLE_STATUS_RECAST_FAST:
            if (entry->mValue == 0) {
                entry->mValue = 0x64;
            }
            break;
        case cf::BATTLE_STATUS_NATURAL_RECOVERY:
            entry->mInterval = 1.0f;
            break;
        case cf::BATTLE_STATUS_BIND: case cf::BATTLE_STATUS_SLEEP: case cf::BATTLE_STATUS_SWAY: case cf::BATTLE_STATUS_ARTS_SEAL:
        case cf::BATTLE_STATUS_FAINT:
            entry->mSourceKey = 0;
            entry->mGiverId = 0;
            break;
        case cf::BATTLE_STATUS_DOWN:
            entry->mSourceKey = 0;
            entry->mGiverId = 0;
            if (this->getOwner()->mActorFlags & cf::CActorParam::ACTOR_FLAG_DOWN_SHORTER) {
                entry->mTimeLeft *= 0.5f;
            } else if (this->getOwner()->mActorFlags & cf::CActorParam::ACTOR_FLAG_DOWN_LONGER) {
                entry->mTimeLeft *= 1.5;
            }
            break;
        default:
            break;
        }
    }

    // A status without a time has no limit.
    if (0.0f == entry->mTimeLeft) {
        entry->mFlags |= cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
    } else {
        entry->mFlags &= ~cf::CBattleStateEntry::FLAG_NO_TIME_LIMIT;
    }

    if (isHeldStatus(entry->mId)) {
        this->mHeldStatusId = entry->mId;
    }

    {
        u32 bitId = entry->mId;
        mStatusBits[bitId >> 5] |= 1 << (bitId & 0x1F);
    }

    int kind = getEnterStatusKind(entry->mId);

    // The label over the actor, by source and kind.
    if ((entry->mSource == cf::CBattleStateEntry::SOURCE_GEM || entry->mSource == cf::CBattleStateEntry::SOURCE_GEM_ATTACK ||
        entry->mSource == cf::CBattleStateEntry::SOURCE_STATUS) && !(entry->mFlags & cf::CBattleStateEntry::FLAG_SILENT)) {
        if (isBuffStatus(entry->mId)) {
            CfObjectActor* owner = this->getOwner();
            CMenuBattleDamage::showLabel(owner->mObjectId, entry->mId, CMenuBattleDamage::LABEL_BUFF | CMenuBattleDamage::LABEL_GEM);
        } else if (isDebuffStatus(entry->mId)) {
            CfObjectActor* owner = this->getOwner();
            CMenuBattleDamage::showLabel(owner->mObjectId, entry->mId, CMenuBattleDamage::LABEL_DEBUFF | CMenuBattleDamage::LABEL_GEM);
        } else {
            CfObjectActor* owner = this->getOwner();
            CMenuBattleDamage::showLabel(owner->mObjectId, entry->mId, CMenuBattleDamage::LABEL_GEM);
        }
        CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_BUFF, entry->mId, 0, 0);
    } else {
        if (isBuffStatus(entry->mId) && !(entry->mFlags & cf::CBattleStateEntry::FLAG_SILENT)) {
            u32 flags = entry->mFlags;
            if (entry->mGroup == 0 || (flags & cf::CBattleStateEntry::FLAG_GROUP_MAIN) || (flags & cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP)) {
                CfObjectActor* owner = this->getOwner();
                CMenuBattleDamage::showLabel(owner->mObjectId, entry->mId, CMenuBattleDamage::LABEL_BUFF);
                CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_BUFF, entry->mId, 0, 0);
            }
        } else if (isDebuffStatus(entry->mId) && !(entry->mFlags & cf::CBattleStateEntry::FLAG_SILENT)) {
            u32 flags = entry->mFlags;
            if (entry->mGroup == 0 || (flags & cf::CBattleStateEntry::FLAG_GROUP_MAIN) || (flags & cf::CBattleStateEntry::FLAG_SHOW_IN_GROUP)) {
                if (flags & cf::CBattleStateEntry::FLAG_FROM_SPIKE) {
                    CfObjectActor* owner = this->getOwner();
                    CMenuBattleDamage::showLabel(owner->mObjectId, entry->mId, CMenuBattleDamage::LABEL_SPIKE);
                } else {
                    CfObjectActor* owner = this->getOwner();
                    CMenuBattleDamage::showLabel(owner->mObjectId, entry->mId, CMenuBattleDamage::LABEL_DEBUFF);
                }
                CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_BUFF, entry->mId, 0, 0);
            }
        } else if (isHeldStatus(entry->mId)) {
            if (!(entry->mFlags & cf::CBattleStateEntry::FLAG_SILENT)) {
                CfObjectActor* owner = this->getOwner();
                CMenuBattleDamage::showLabel(owner->mObjectId, entry->mId, CMenuBattleDamage::LABEL_BUFF);
                CUIWindowManager::createMenuUpdate(CUIWindowManager::NOTICE_BUFF, entry->mId, 0, 0);
            }
        }
    }

    {
        u32 entryId = entry->mId;

        // The listed ids are carried out at once and are not kept.
        switch (entryId) {
        default:
        {
            for (int i = 0; i < 0x68; i++) {
                cf::CBattleStateEntry* slot = &this->mStatus.entries[i];
                if (slot->mId != entryId)
                    continue;
                if (slot->mGiverId != entry->mGiverId)
                    continue;
                if (slot->mSourceKey != entry->mSourceKey)
                    continue;
                if (slot->mSource != entry->mSource)
                    continue;

                if (entryId - cf::BATTLE_STATUS_FAINT <= 1u) {
                    f32 oldIntervalLeft = slot->mIntervalLeft;
                    f32 oldTimeLeft = slot->mTimeLeft;
                    f32 oldTime = slot->mTime;
                    *slot = *entry;
                    slot->mIntervalLeft += oldIntervalLeft;
                    slot->mTimeLeft += oldTimeLeft;
                    slot->mTime += oldTime;
                    slot->mFlags |= cf::CBattleStateEntry::FLAG_UPDATED;
                    this->notifyEntryUpdated(slot);
                    return;
                }

                if ((slot->mFlags & cf::CBattleStateEntry::FLAG_ADD_UP) && (entry->mFlags & cf::CBattleStateEntry::FLAG_ADD_UP)) {
                    f32 oldIntervalLeft = slot->mIntervalLeft;
                    s32 oldValue = slot->mValue;
                    *slot = *entry;
                    slot->mValue += oldValue;
                    if (slot->mMaxValue < slot->mValue) {
                        slot->mValue = slot->mMaxValue;
                    }
                    slot->mTime = slot->mTimeLeft;
                    slot->mIntervalLeft = oldIntervalLeft;
                    slot->mFlags |= cf::CBattleStateEntry::FLAG_UPDATED;
                    this->notifyEntryUpdated(slot);
                    return;
                }

                if (slot->mValue > entry->mValue) {
                    if (!(slot->mTimeLeft <= entry->mTimeLeft))
                        return;
                }
                {
                    f32 oldIntervalLeft = slot->mIntervalLeft;
                    *slot = *entry;
                    slot->mTime = slot->mTimeLeft;
                    slot->mIntervalLeft = oldIntervalLeft;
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
                    *dst = *entry;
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
        case cf::BATTLE_STATUS_REMOVE_BUFFS: case cf::BATTLE_STATUS_REMOVE_ENEMY_AURAS: case cf::BATTLE_STATUS_ADD_HATE:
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

cf::CfObjectActor* cf::CBattleState::getOwner() { return nullptr; }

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

// Merges the entry into the gem entry with the same id (highest value,
// up to the maximum), or copies it into a free gem entry.
void cf::CBattleState::addGemEntry(cf::CBattleStateEntry* entry) {
    u32 id = entry->mId;
    mStatusBits[id >> 5] |= 1 << (id & 0x1F);
    cf::CBattleStateEntry* entries = &this->mStatus.entries[0x60];

    cf::CBattleStateEntry* p = entries;
    for (int i = 0; i < 8; i++, p++) {
        if (p->mId == entry->mId) {
            if (p->mValue < entry->mValue) {
                p->mValue = entry->mValue;
            }
            if (entry->mMaxValue != 0 && p->mValue > entry->mMaxValue) {
                p->mValue = entry->mMaxValue;
            }
            this->notifyEntryUpdated(p);
            return;
        }
    }

    p = entries;
    for (int i = 0; i < 8; i++, p++) {
        if (p->mId == 0) {
            *p = *entry;
            p->mTime = p->mTimeLeft;
            p->mIntervalLeft = 0.9f * p->mInterval;
            this->notifyEntryUpdated(p);
            return;
        }
    }
}

// Makes an entry of every gem in the table that is not empty and keeps a copy of the table.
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

// Clears the 8 gem entries and the status bits nothing else needs.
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

// Ends a status: removes the entries of its group, then the entries with its id
// (and, unless FLAG_ANY_GIVER is set, of the same giver, source and group).
void cf::CBattleState::removeStatusEntry(cf::CBattleStateEntry* entry) {
    if (isHeldStatus(entry->mId)) {
        this->mHeldStatusId = 0;
    }

    this->removeGroup(entry);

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
        memset(slot, 0, sizeof(*slot));

        this->removeGroup(&saved);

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

// Remove every status of entry's group (and, unless FLAG_ANY_GIVER is set, of the
// same giver and source).
void cf::CBattleState::removeGroup(cf::CBattleStateEntry* entry) {
    if (entry->mGroup == 0) {
        return;
    }

    cf::CBattleStateEntry key = *entry;
    cf::CBattleStateEntry* slot = this->mStatus.entries;
    u16 group = key.mGroup;
    u32 anyGiver = key.mFlags & cf::CBattleStateEntry::FLAG_ANY_GIVER;
    u32 sourceKey = key.mSourceKey;
    u32 source = key.mSource;
    for (int i = 0; i < 0x68; i++, slot++) {
        if (slot->mGroup != group) {
            continue;
        }
        if (anyGiver == 0) {
            if (slot->mGiverId != key.mGiverId || slot->mSourceKey != sourceKey || slot->mSource != source) {
                continue;
            }
        }

        if (isHeldStatus(slot->mId)) {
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

void cf::CBattleState::removeStatusAt(int index) {
    cf::CBattleStateEntry entry = mStatus.entries[index];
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
    if (!this->isStatusActive(id)) {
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
            memset(entry, 0, sizeof(*entry));
            return;
        }
    }
}

// Removes every entry that has one of the flags in the mask.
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

// Tests a status bit. The ids BATTLE_STATUS_ANY_x ask for all statuses of a kind:
//   ANY_BUFF, ANY_DEBUFF              any buff, any debuff
//   ANY_BUFF_FIRE, ANY_DEBUFF_FIRE    and so on, any buff or debuff of the element
//   ANY_FIRE to ANY_EARTH             never true: the element is counted from ANY_BUFF_FIRE, a mistake of the original;
//                                     nothing asks for them
bool cf::CBattleState::isStatusActive(u32 id) {
    int i;

    if (id >= cf::BATTLE_STATUS_COUNT) {
        switch (id) {
        case cf::BATTLE_STATUS_ANY_BUFF:
            for (i = 1; i < cf::BATTLE_STATUS_COUNT; i++) {
                if (isBuffStatus(i) && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                    return true;
                }
            }
            break;
        case cf::BATTLE_STATUS_ANY_DEBUFF:
            for (i = 1; i < cf::BATTLE_STATUS_COUNT; i++) {
                if (isDebuffStatus(i) && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                    return true;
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
                    return true;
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
                if (isBuffStatus(i)) {
                    cf::Element elem = getBuffElement(i);
                    if (id - cf::BATTLE_STATUS_ANY_BUFF_FIRE == elem - cf::ELEMENT_FIRE && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                        return true;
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
                if (isDebuffStatus(i)) {
                    cf::Element elem = getBuffElement(i);
                    if (id - cf::BATTLE_STATUS_ANY_DEBUFF_FIRE == elem - cf::ELEMENT_FIRE && ((1u << (i & 0x1F)) & this->mStatusBits[(u32)i >> 5])) {
                        return true;
                    }
                }
            }
            break;
        }
        return false;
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
        return nullptr;
    }

    for (u32 i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id) {
            return &mStatus.entries[i];
        }
    }
    return nullptr;
}

cf::CBattleStateEntry* cf::CBattleState::lookupStatusEntry(u32 id) {
    if (id >= cf::BATTLE_STATUS_COUNT) {
        return nullptr;
    }

    for (u32 i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id) {
            return &mStatus.entries[i];
        }
    }
    return nullptr;
}

// The entry with this id and the highest value.
cf::CBattleStateEntry* cf::CBattleState::findTopStatusEntry(u32 id) {

    if (id >= cf::BATTLE_STATUS_COUNT) {
        return nullptr;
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
    return nullptr;
}

// The entry with this id, giver and source; source == 0 matches any kind of source.
cf::CBattleStateEntry* cf::CBattleState::matchStatusEntry(u32 id, u32 giverId, u32 sourceKey, u32 source) {

    if (id >= cf::BATTLE_STATUS_COUNT) {
        return nullptr;
    }

    for (unsigned int i = 0; i < 0x68; i++) {
        if (mStatus.entries[i].mId == id && mStatus.entries[i].mGiverId == giverId && mStatus.entries[i].mSourceKey == sourceKey &&
            (source == 0 || mStatus.entries[i].mSource == source)) {
            return &mStatus.entries[i];
        }
    }
    return nullptr;
}

// The bit of a status in mAntiState and mResiState, 0 when it has none.
static inline u16 getGuardStateBit(u32 id) { // name-guess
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

    return mask;
}

void cf::CBattleState::addAntiState(u32 flags) {
    mAntiState = (u16)(mAntiState | flags);
}

bool cf::CBattleState::hasAntiState(u32 id) {
    if (id >= cf::BATTLE_STATUS_COUNT) {
        return false;
    }

    return (mAntiState & getGuardStateBit(id)) != 0;
}

void cf::CBattleState::addResiState(u32 flags) {
    mResiState = (u16)(mResiState | flags);
}

bool cf::CBattleState::hasResiState(u32 id) {
    if (id >= cf::BATTLE_STATUS_COUNT) {
        return false;
    }

    return (mResiState & getGuardStateBit(id)) != 0;
}

const char* cf::CBattleState::getObjectName() { return sEmptyName; }

const cf::CfObjectActor* cf::CBattleState::getOwner() const { return nullptr; }

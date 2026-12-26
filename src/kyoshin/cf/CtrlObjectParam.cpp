#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/CPcKizunagram.hpp"
#include "monolib/math/MathConstants.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"        // cf::CfGameManager static accessors
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfTime.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"

#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"  // findPcByDataId result (CActorParam base)
#include "kyoshin/cf/object/CfObjectPc.hpp"

#include "monolib/util/MemManager.hpp"       // mtl::MemManager (work-buffer alloc)


#include <new>
#include <cstring>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"









static inline cf::CtrlObjectParamSlots* partySlots() {
    return &spCtrlObjectParamWork->party;
}

// Whether `charaId` is one of the battle or reserve members.
static inline bool partyHas(const cf::CtrlObjectParamSlots* slots, int charaId) {
    for (int i = 0; i < 3; ++i) {
        if (charaId == slots->ids.battle[i]) return true;
    }
    for (int i = 0; i < 6; ++i) {
        if (charaId == slots->ids.reserve[i]) return true;
    }
    return false;
}

// Whether the character is one of the battle or reserve members.
static inline bool isPartyMember(int charaId) {
    return partyHas(partySlots(), charaId);
}

cf::CtrlObjectParamWork* spCtrlObjectParamWork;

cf::CtrlObjectParamWork* cf::CtrlObjectParamWork::getInstance() { return spCtrlObjectParamWork; }

void cf::CtrlObjectParamWork::create() {
    // Build the shared work buffer once (MEM1), then reset it; the buffer's
    // own constructor already ran one reset.
    if (spCtrlObjectParamWork == nullptr) {
        spCtrlObjectParamWork = new (mtl::MemManager::getHandleMEM1()) cf::CtrlObjectParamWork;
    }
    spCtrlObjectParamWork->resetWorkBuffer();
}

// name-guess: releases the shared work buffer built by CtrlObjectParamWork::create.
void cf::CtrlObjectParamWork::destroy() {
    // The pointer is tested twice.
    if (spCtrlObjectParamWork != nullptr && spCtrlObjectParamWork != nullptr) {
        ::operator delete(spCtrlObjectParamWork);
        spCtrlObjectParamWork = nullptr;
    }
}

void cf::CtrlObjectParamEquipStats::init() {
    for (int i = 0; i < ARRAY_SIZE(items); i++) {
        items[i] = -1;
    }
    memset(stats, 0, sizeof(stats));
}

CItemData* cf::CtrlObjectParamEquipStats::getItem(int idx) {
    CItemData* result = nullptr;
    if (hasItem(idx)) {
        result = CItemBlock::getKindItem((u32)idx > 4 ? 2 : idx + 4, items[idx]);
    }
    return result;
}

cf::CtrlObjectParamItemStats* cf::CtrlObjectParamEquipStats::getStats(u32 index) {
    return &stats[index];
}

// Reads the stats of a slot from its item, or from the row of the character's own part.
void cf::CtrlObjectParamEquipStats::refresh(int index, cf::CtrlObjectParamEntry* entry) {
    cf::CtrlObjectParamItemStats* blk = &stats[index];
    CItemData* item = getItem(index);
    u32 row = 0;
    if (item != nullptr) {
        row = item->mWord.mRow;
    } else if (entry->mCharaId >= 9 && item == nullptr) {
        if (index == cf::CtrlObjectParamEquipStats::SLOT_WEAPON) {
            row = entry->mItemIds[(u16)index];
        } else {
            row = getItemRow(entry->mItemIds[(u16)index]);
        }
    }
    if (row != 0) {
        if (index == cf::CtrlObjectParamEquipStats::SLOT_WEAPON) {
            BdatHeader* bdat = ::cf::CfBdat::spItmWpnListFileData;
            blk->flag = getBdatStringColumnValue(bdat, "flag", row).b;
            blk->hitRangeNear = 0.01f * getBdatStringColumnValue(bdat, "hit_range_near", row).h;
            blk->hitRangeFar = 0.01f * getBdatStringColumnValue(bdat, "hit_range_far", row).h;
            blk->dmgLow = getBdatStringColumnValue(bdat, "dmg_low", row).s;
            blk->dmgHi = getBdatStringColumnValue(bdat, "dmg_hi", row).s;
            blk->attLev = getBdatStringColumnValue(bdat, "att_lev", row).b;
            blk->speed = 0.1f * getBdatStringColumnValue(bdat, "speed", row).b;
            blk->grdRate = getBdatStringColumnValue(bdat, "grd_rate", row).b;
            blk->armPhy = getBdatStringColumnValue(bdat, "arm_phy", row).b;
            blk->armEth = getBdatStringColumnValue(bdat, "arm_eth", row).b;
            blk->wpnType = getBdatStringColumnValue(bdat, "wpn_type", row).b;
            blk->elem = getBdatStringColumnValue(bdat, "elem", row).b;
        } else {
            BdatHeader* bdat = ::cf::CfBdat::spItmEquipListFileData;
            blk->armPhy = getBdatStringColumnValue(bdat, "arm_phy", row).b;
            blk->armEth = getBdatStringColumnValue(bdat, "arm_eth", row).b;
            blk->armType = getBdatStringColumnValue(bdat, "arm_type", row).b;
            blk->evaRate = getBdatStringColumnValue(bdat, "eva_rate", row).b;
        }
    } else {
        memset(blk, 0, sizeof(*blk));
    }
}

cf::CActorStats* cf::CActorParam::getTableStats() {
    return &this->mTableStats;
}

u32 cf::ItemImpl::getBdatValue(CItemData* item, const char* col) {
    return item->lookupBdatCol(col);
}


void cf::CtrlObjectParamEntry::removeEquipSlot(int index) {
    CItemData* inst = equip.getItem(index);
    if (inst != nullptr) {
        inst->getImpl()->clear(inst);
    }
    this->equip.items[index] = -1;
    mItemRows[index] = 0;
    this->equip.refresh(index, this);
    collectGems();
}

// One halfword column of an item's list row.
static inline u16 getItemColumnU16(CItemData* item, const char* col) { // name-guess
    BdatValue v;
    v.w = item->getImpl()->getBdatValue(item, col);
    return v.h;
}

// Works out the damage of a weapon that grows with the level of the character.
static void updateWeaponPower(cf::CtrlObjectParamEntry* entry) {
    CItemData* item = entry->equip.getItem(cf::CtrlObjectParamEquipStats::SLOT_WEAPON);
    if (item != nullptr) {
        u16 level = entry->mParam.getTableStats()->level;
        if ((entry->equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].flag & cf::CtrlObjectParamItemStats::WEAPON_GROWS) != 0) {
            entry->equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].dmgLow = 1.4f * (level * getItemColumnU16(item, "dmg_low"));
            entry->equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].dmgHi = 1.5f * (level * getItemColumnU16(item, "dmg_hi"));
            if (entry->equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].dmgLow > 999) entry->equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].dmgLow = 999;
            if (entry->equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].dmgHi > 999) entry->equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].dmgHi = 999;
        }
    }
}

// Takes the first eight arts and their palette over to the row of the new weapon type.
inline void cf::CtrlObjectParamEntry::carryArtsOver(int newType, int oldType) {
    if (oldType != newType) {
        for (int i = 0; i < 8; i++) {
            artsTable.rows[newType].arts[i] = artsTable.rows[oldType].arts[i];
            artsTable.rows[newType].palette[0][i] = artsTable.rows[oldType].palette[0][i];
        }
    }
}

void cf::CtrlObjectParamEntry::writeEquipSlot(int index, int value) {
    equip.items[index] = (s16)value;
    u16 oldId = mItemIds[index];
    if (value == -1) {
        mItemRows[index] = 0;
        mItemIds[index] = 0;
    } else {
        CItemData* item = equip.getItem(index);
        if (item != nullptr) {
            mItemRows[index] = item->mWord.mRow;
            mItemIds[index] = item->mWord.mId;
        }
        if (index == cf::CtrlObjectParamEquipStats::SLOT_WEAPON && mCharaId == cf::CHARA_SHULK) {
            // A weapon of another type has its own arts: take the common ones over.
            u16 newId = item->getId();
            BdatHeader* bdat = ::cf::CfBdat::getItmWpnList();
            carryArtsOver(getBdatStringColumnValue(bdat, "wpn_type", newId).b,
                          getBdatStringColumnValue(bdat, "wpn_type", oldId).b);
        }
    }
    equip.refresh(index, this);
    if (index == cf::CtrlObjectParamEquipStats::SLOT_WEAPON && value != -1) {
        updateWeaponPower(this);
    }
    collectGems();
    mParam.updateStats(
        this);
    if (gmGameFlags & GAME_FLAG_RESTORE_SAVE) {
        mParam.fillHpAndValue08(1);
    } else {
        f32 maxHp = mParam.getMaxHp();
        if (mParam.getHp() > maxHp) {
            mParam.setHp(
                mParam.getMaxHp());
        }
        static_cast<cf::CBattleState*>(&mParam)->enterStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
    }
}

void cf::CActorParam::setHp(float val) {
    mCurrentStats.hp = val;
}

void cf::CtrlObjectParamEntry::refreshGemsAndHeal() {
    collectGems();
    mParam.updateStats(this);
    mParam.fillHpAndValue08(1);
}

void cf::CtrlObjectParamEntry::setEquipHead(s32 item) {
    writeEquipSlot(0, item);
}

void cf::CtrlObjectParamEntry::setEquipBody(s32 item) {
    writeEquipSlot(1, item);
}

void cf::CtrlObjectParamEntry::setEquipArm(s32 item) {
    writeEquipSlot(2, item);
}

void cf::CtrlObjectParamEntry::setEquipWaist(s32 item) {
    writeEquipSlot(3, item);
}

void cf::CtrlObjectParamEntry::setEquipLeg(s32 item) {
    // The talent art of Fiora goes by the type of her armour.
    writeEquipSlot(4, item);
    if (mCharaId == cf::CHARA_FIORA_MECHON) {
        if (findPcByDataId(mCharaId) == nullptr) {
            learnLevelArts();
        }
    }
}

void cf::CtrlObjectParamEntry::setEquipWeapon(s32 item) {
    writeEquipSlot(cf::CtrlObjectParamEquipStats::SLOT_WEAPON, item);
}

s16 cf::CtrlObjectParamEntry::getEquipSlot(unsigned long index) {
    return equip.items[index];
}

void cf::CtrlObjectParamEntry::setSlotRowId(u16 index, u16 value) {
    // The kind and the row are not used.
    u16 kind;
    u16 row;
    getItemKindBdat(value, &kind, &row);
    mItemIds[index] = value;
}

u32 cf::CtrlObjectParamEntry::getSlotRes(u16 slot) {
    u16 id = mItemIds[slot];
    u32 itemId = id;
    if (id == 0xFFFF) itemId = 0;
    if (itemId != 0)
        return CfBdat::getItemRes(mCharaId, itemId, 0);
    return CfBdat::getPcPartsRes(mCharaId, (s16)itemId, (u16)(slot + 1), 0);
}

// Lets two members change places. Returns 0 when one of them is not in the party.
int cf::CtrlObjectParamSlots::swapMembers(u8 a, u8 b) {
    int groupA = 0;
    int indexA = 0;
    int groupB = 0;
    int indexB = 0;
    int foundA = findGroupIndex(a, &groupA, &indexA);
    int foundB = findGroupIndex(b, &groupB, &indexB);
    if (foundA != 0 && foundB != 0) {
        return swapEntries(groupA, indexA, groupB, indexB);
    }
    return 0;
}

int cf::CtrlObjectParamSlots::swapEntries(int firstGroup, int firstIndex, int secondGroup, int secondIndex) {
    int* first = nullptr;
    int* second = nullptr;
    if (firstGroup == cf::CtrlObjectParamPartyIds::PARTY_BATTLE)
        first = &ids.battle[firstIndex];
    else if (firstGroup == cf::CtrlObjectParamPartyIds::PARTY_RESERVE)
        first = &ids.reserve[firstIndex];
    if (secondGroup == cf::CtrlObjectParamPartyIds::PARTY_BATTLE)
        second = &ids.battle[secondIndex];
    else if (secondGroup == cf::CtrlObjectParamPartyIds::PARTY_RESERVE)
        second = &ids.reserve[secondIndex];
    int firstId = *first;
    *first = *second;
    *second = firstId;
    return 1;
}

// Whether the character is one of the battle or reserve members.
bool cf::CtrlObjectParamSlots::hasMember(int charaId) {
    return partyHas(this, charaId);
}

bool cf::CtrlObjectParamSlots::findGroupIndex(int charaId, int* group, int* index) {
    for (int i = 0; i < 3; ++i) {
        if (ids.battle[i] == charaId) {
            *group = cf::CtrlObjectParamPartyIds::PARTY_BATTLE;
            *index = i;
            return 1;
        }
    }
    for (int i = 0; i < 6; ++i) {
        if (ids.reserve[i] == charaId) {
            *group = cf::CtrlObjectParamPartyIds::PARTY_RESERVE;
            *index = i;
            return 1;
        }
    }
    return 0;
}

// Whether every battle and reserve id is in range.
int cf::CtrlObjectParamSlots::validate() {
    int ok = 1;
    for (int j = 0; j < 9;) {
        int charaId = ids.getId(j);
        int inRange = 0;
        if (0 <= charaId && charaId <= 0xD)
            inRange = 1;
        if (inRange == 0)
            ok = 0;
        j++;
    }
    return ok;
}

int cf::CtrlObjectParamSlots::moveToHead(unsigned int charaId) {
    // Swap with the first member, or just take its place when `charaId` is not in the party.
    int group = 0, index = 0;
    u32 other = ids.battle[0];
    findGroupIndex(charaId, &group, &index);
    if (other != 0) {
        int indexB, groupB, indexA;
        int groupA = 0;
        indexA = 0;
        groupB = 0;
        indexB = 0;
        int foundA = findGroupIndex(charaId, &groupA, &indexA);
        int foundB = findGroupIndex(other, &groupB, &indexB);
        int result;
        if (foundA != 0 && foundB != 0) {
            result = swapEntries(groupA, indexA, groupB, indexB);
        } else {
            result = 0;
        }
        if (result != 0) {
            return 1;
        }
        ids.battle[0] = charaId;
        return 1;
    }
    ids.battle[0] = charaId;
    return 1;
}

int cf::CtrlObjectParamSlots::addMember(int charaId, int group) { return insertMember(charaId, group, -1); }

int cf::CtrlObjectParamSlots::insertMember(int charaId, int group, int index) {
    // Index -1 takes the first free slot.
    if (partyHas(this, charaId)) return 0;
    if (group == cf::CtrlObjectParamPartyIds::PARTY_BATTLE) {
        if (index != -1) {
            if (ids.battle[index] != 0) return 0;
            ids.battle[index] = charaId;
            return 1;
        }
        for (int i = 0; i < 3; ++i) {
            if (ids.battle[i] == 0) {
                ids.battle[i] = charaId;
                return 1;
            }
        }
        return 0;
    } else if (group == cf::CtrlObjectParamPartyIds::PARTY_RESERVE) {
        if (index != -1) {
            if (ids.reserve[index] != 0) return 0;
            ids.reserve[index] = charaId;
            return 1;
        }
        for (int i = 0; i < 6; ++i) {
            if (ids.reserve[i] == 0) {
                ids.reserve[i] = charaId;
                return 1;
            }
        }
        return 0;
    }
    return 0;
}

int cf::CtrlObjectParamSlots::removeMember(int charaId) {
    for (int i = 0; i < 3; ++i) {
        if (ids.battle[i] == charaId) {
            ids.battle[i] = 0;
            return 1;
        }
    }
    for (int i = 0; i < 6; ++i) {
        if (ids.reserve[i] == charaId) {
            ids.reserve[i] = 0;
            return 1;
        }
    }
    return 0;
}

int cf::CtrlObjectParamSlots::clear() {
    field_00 = 0;
    for (int i = 0; i < 3; ++i) ids.battle[i] = 0;
    for (int i = 0; i < 6; ++i) ids.reserve[i] = 0;
    for (int i = 0; i < 3; ++i) ids.guests[i] = 0;
    for (int i = 0; i < 12; ++i) field_34[i] = 0;
    return 1;
}

void cf::CtrlObjectParamSlots::compact() {
    // Fill each empty battle slot from the battle slots after it, else from the
    // first reserve member, then close the gaps among the reserves.
    for (int i = 0; i < 3; i++) {
        if (ids.battle[i] == 0) {
            int found = 0;
            for (int j = i + 1; j < 3; j++) {
                if (ids.battle[j] != 0) {
                    found = 1;
                    ids.battle[i] = ids.battle[j];
                    ids.battle[j] = 0;
                    break;
                }
            }
            if (!found) {
                for (int j = 0; j < 6; j++) {
                    if (ids.reserve[j] != 0) {
                        ids.battle[i] = ids.reserve[j];
                        ids.reserve[j] = 0;
                        break;
                    }
                }
            }
        }
    }
    for (int i = 0; i < 6; i++) {
        if (ids.reserve[i] == 0) {
            for (int j = i + 1; j < 6; j++) {
                if (ids.reserve[j] != 0) {
                    ids.reserve[i] = ids.reserve[j];
                    ids.reserve[j] = 0;
                    break;
                }
            }
        }
    }
}

void cf::CtrlObjectParamWork::resetWorkBuffer() {
    memset(&mMap, 0, sizeof(mMap));
    memset(&mPrevMap, 0, sizeof(mPrevMap));
    memset(&field_48, 0, 8);
    memset(mMapCellBits, 0, sizeof(mMapCellBits));
    memset(mCollepediaBits, 0, sizeof(mCollepediaBits));
    for (int i = 0; i < 14; ++i) {
        entries[i].mCharaId = 0;
        for (int j = 0; j < 6; ++j) {
            entries[i].mItemIds[j] = 0;
            entries[i].mItemRows[j] = 0;
        }
        for (int j = 0; j < 6; ++j) entries[i].equip.items[j] = -1;
        cf::CtrlObjectParamEntry* e = &entries[i];
        memset(e->equip.stats, 0, sizeof(e->equip.stats));
    }
    for (u32 i = 0; i < 0x3E8; ++i) {
        memset(mQuestRoutes[i].mBytes, 0, sizeof(mQuestRoutes[i].mBytes));
    }
    mLastTalkNpc = 0;
    mActiveQuest = 0;
    field_52 = 0;
    field_54 = 1;
    field_56 = 1;
    eventTable.init();
}

void cf::CtrlObjectParamWork::clearQuestAndMapBits() {
    cf::CtrlObjectParamWork* work = spCtrlObjectParamWork;
    for (u32 i = 0; i < 0x3E8; ++i) {
        memset(work->mQuestRoutes[i].mBytes, 0, 8);
    }
    memset(work->mMapCellBits, 0, 0x186A);
}

char* cf::CtrlObjectParamWork::setMap(u16 mapId, u16 areaId, const char* srcStr) {
    cf::CtrlObjectParamWork* work =
        spCtrlObjectParamWork;
    work->mPrevMap = work->mMap;
    work->mMap.mId.mMapId = mapId;
    work->mMap.mId.mAreaId = areaId;
    return strncpy(work->mMap.mScriptName, srcStr, 0x1f);
}

void cf::CtrlObjectParamWork::setMapCellFlag(unsigned int idx, int flag) {
    if (idx >= 50000) return;
    int mask = 1 << (idx & 7);
    u8* p = &spCtrlObjectParamWork->mMapCellBits[idx >> 3];
    if (flag != 0) {
        *p |= (u8)mask;
    } else {
        *p &= (u8)~mask;
    }
}

int cf::CtrlObjectParamWork::getMapCellFlag(unsigned int idx) {
    if (idx >= 50000) return 0;
    const u8* bitmap = spCtrlObjectParamWork->mMapCellBits;
    return (bitmap[idx >> 3] >> (idx & 7)) & 1;
}

void cf::CtrlObjectParamWork::setCollepediaFlag(unsigned int idx, int flag) {
    if (idx >= 0x140) return;
    int mask = 1 << (idx & 7);
    u8* p = &spCtrlObjectParamWork->mCollepediaBits[idx >> 3];
    if (flag != 0) {
        *p |= (u8)mask;
    } else {
        *p &= (u8)~mask;
    }
}

int cf::CtrlObjectParamWork::getCollepediaFlag(unsigned int idx) {
    if (idx >= 0x140) return 0;
    const u8* bitmap = spCtrlObjectParamWork->mCollepediaBits;
    return (bitmap[idx >> 3] >> (idx & 7)) & 1;
}

cf::CtrlObjectParamEntry* cf::CtrlObjectParamWork::getCharEntry(u16 idx) {
    return &spCtrlObjectParamWork->entries[idx];
}

cf::CtrlObjectParamSlots* cf::CtrlObjectParamWork::getSlots() {
    return partySlots();
}

cf::QuestRouteCells* cf::CtrlObjectParamWork::getQuestRoutes(int idx) {
    return spCtrlObjectParamWork->mQuestRoutes[idx].mBytes;
}

void cf::CtrlObjectParamWork::setLastTalkNpc(unsigned long val) {
    spCtrlObjectParamWork->mLastTalkNpc = val;
}

u32 cf::CtrlObjectParamWork::getLastTalkNpc() {
    return spCtrlObjectParamWork->mLastTalkNpc;
}

unsigned long cf::CtrlObjectParamWork::getActiveQuest() {
    return spCtrlObjectParamWork->mActiveQuest;
}

void cf::CtrlObjectParamWork::setActiveQuest(unsigned short value) {
    spCtrlObjectParamWork->mActiveQuest = value;
}

// Copies the parameters of a character to another one, which keeps its own battle state. The first is set to the
// starting level of the second before. (name-guess)
void cf::CtrlObjectParamWork::copyCharRow(u32 fromId, u32 toId) {
    u8 level = getBdatStringColumnValue(CBdat::getFP("BTL_pclist"), "lv", toId).b;
    cf::CtrlObjectParamEntry* from =
        &spCtrlObjectParamWork->entries[(u16)fromId];
    from->setTableLevel(level);
    cf::CtrlObjectParamEntry* to =
        &spCtrlObjectParamWork->entries[(u16)toId];
    // The receiver keeps its battle state.
    cf::CBattleState state = to->mParam;
    to->mParam = from->mParam;
    static_cast<cf::CBattleState&>(to->mParam) = state;
}

// Rebuilds a character from the bdat tables: level, stats, gauges, equipment and arts. A
// nonzero `idOnly` leaves all of that out.
void cf::CtrlObjectParamEntry::refreshCharEntry(u32 idOnly) {
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    mSkillTable.mCharaId = mCharaId;
    if (idOnly == 0) {
        BdatHeader* bdat = ::cf::CfBdat::spBtlPcListFileData;
        int level = mParam.getLevel();
        if (level > 0) {
            mObjParam.setObjectName(getBdatStringColumnValue(bdat, "name", mCharaId).str);
            mParam.setChestHeight(
                (f32)(u32)getBdatStringColumnValue(bdat, "chest_height", mCharaId).b / 100.0f);
            mParam.setDownGaugeMax(1);
            mParam.setFaintGaugeMax(1);
            mParam.setDownTime(4.0f);
            mParam.setFaintTime(4.0f);
            mParam.setAttackAngle(
                2.0f * (ml::pi / 3.0f));
            mParam.setIconType(getBdatStringColumnValue(bdat, "icon_type", mCharaId).b);
            *mParam.getElemTolDir() |= cf::CActorParam::TOL_DIR_FRONT | cf::CActorParam::TOL_DIR_BACK |
                cf::CActorParam::TOL_DIR_SIDE;
            int rowType = mCharaId;
            if (rowType == cf::CHARA_DUNBAN) {
                if (readWeaponType() == 1) rowType = 12; // the row of Dunban with a weapon of type 1
            }
            cf::CActorParam* param = &mParam;
            param->mTpAtk = getBdatStringColumnValue(bdat, "tp_atk", rowType).b;
            param->mTpArts = getBdatStringColumnValue(bdat, "tp_arts", rowType).b;
            param->mTpAtkDmg = getBdatStringColumnValue(bdat, "tp_atkdmg", rowType).b;
            param->mTpArtsDmg = getBdatStringColumnValue(bdat, "tp_artsdmg", rowType).b;
            param->mTension.setThresholds(getBdatStringColumnValue(bdat, "ts_low", mCharaId).b,
                getBdatStringColumnValue(bdat, "ts_nrm", mCharaId).b, getBdatStringColumnValue(bdat, "ts_high", mCharaId).b);
            param->mTension.resetToMid();
            if (getBdatStringColumnValue(bdat, "guest", mCharaId).b != 0) param->mNamed = 1;
            mParam.setActorStatus(cf::ACTOR_STATE_IDLE);
        } else {
            mObjParam.setObjectName(getBdatStringColumnValue(bdat, "name", mCharaId).str);
            mParam.setChestHeight(
                (f32)(u32)getBdatStringColumnValue(bdat, "chest_height", mCharaId).b / 100.0f);
            mParam.setSearchRange(sCurEneDispR);
            mParam.setDownGaugeMax(1);
            mParam.setFaintGaugeMax(1);
            mParam.setDownTime(4.0f);
            mParam.setFaintTime(4.0f);
            mParam.setAttackAngle(
                2.0f * (ml::pi / 3.0f));
            mParam.setIconType(getBdatStringColumnValue(bdat, "icon_type", mCharaId).b);
            cf::CActorStats* record =
                mParam.getTableStats();
            // The stats of the character table, as in setTableLevel.
            record->level = getBdatStringColumnValue(bdat, "lv", mCharaId).b;
            record->maxHp = (f32)(u32)getBdatStringColumnValue(bdat, "hp", mCharaId).h;
            record->hp = record->maxHp;
            record->tp = 0.0f;
            record->maxTp = 100.0f;
            record->str = getBdatStringColumnValue(bdat, "str", mCharaId).s;
            record->agi = getBdatStringColumnValue(bdat, "agi", mCharaId).s;
            record->eth = getBdatStringColumnValue(bdat, "eth", mCharaId).s;
            record->hitRangeNear = 0.0f;
            record->hitRangeFar = 0.0f;
            record->doubleAttack = getBdatStringColumnValue(bdat, "dbl_atk", mCharaId).b;
            record->counter = getBdatStringColumnValue(bdat, "cnt_atk", mCharaId).b;
            *mParam.getElemTolDir() |= cf::CActorParam::TOL_DIR_FRONT | cf::CActorParam::TOL_DIR_BACK |
                cf::CActorParam::TOL_DIR_SIDE;
            int rowType = mCharaId;
            if (rowType == cf::CHARA_DUNBAN) {
                if (readWeaponType() == 1) rowType = 12; // the row of Dunban with a weapon of type 1
            }
            cf::CActorParam* param = &mParam;
            param->mTpAtk = getBdatStringColumnValue(bdat, "tp_atk", rowType).b;
            param->mTpArts = getBdatStringColumnValue(bdat, "tp_arts", rowType).b;
            param->mTpAtkDmg = getBdatStringColumnValue(bdat, "tp_atkdmg", rowType).b;
            param->mTpArtsDmg = getBdatStringColumnValue(bdat, "tp_artsdmg", rowType).b;
            param->mTension.setThresholds(getBdatStringColumnValue(bdat, "ts_low", mCharaId).b,
                getBdatStringColumnValue(bdat, "ts_nrm", mCharaId).b, getBdatStringColumnValue(bdat, "ts_high", mCharaId).b);
            param->mTension.resetToMid();
            if (getBdatStringColumnValue(bdat, "guest", mCharaId).b != 0) param->mNamed = 1;
            setTableLevel(record->level);
        }
        rebuildArtsSet();
        initAttackSet();
        learnSkills();
        if (actor != nullptr) {
            copyParamToActor();
        }
    }
}

void cf::CActorParam::setChestHeight(float val) {
    mChestHeight = val;
}

void cf::CActorParam::setDownGaugeMax(u16 val) {
    mDownGaugeMax = val;
}

void cf::CActorParam::setFaintGaugeMax(u16 val) {
    mFaintGaugeMax = val;
}

void cf::CActorParam::setDownTime(float val) {
    mDownTime = val;
}

void cf::CActorParam::setFaintTime(float val) {
    mFaintTime = val;
}

void cf::CActorParam::setAttackAngle(float val) {
    mCurrentStats.attackAngle = val;
}

void cf::CActorParam::setIconType(u8 val) {
    mIconType = val;
}

u16* cf::CActorParam::getElemTolDir() {
    return &this->mElemTolDir;
}

void cf::CActorParam::setSearchRange(float val) {
    mSearchRange = val;
}

void cf::CtrlObjectParamEntry::activateCharRow() {
    // The live actor when there is one, else the stored parameters.
    cf::CActorParam* actor = findPcByDataId(mCharaId);
    if (actor != nullptr) {
        actor->revive(0);
        actor->clearRecasts();
        actor->clearTimedStatuses();
    } else {
        this->mParam.revive(0);
        this->mParam.clearRecasts();
        this->mParam.clearTimedStatuses();
    }
    updateParam(1);
    this->mParam.setTensionLevel(TENSION_NORMAL);
    CTensionGauge* gauge = this->mParam.getTensionGauge();
    s32 x = (s32)(gauge->mScale * (f32)(u32)gauge->mThresholds[gauge->mLevel]);
    this->mParam.setTensionValue(x / 2);
    if (actor != nullptr) {
        copyParamToActor();
    }
}

CTensionGauge* cf::CActorParam::getTensionGauge() {
    return &this->mTension;
}

// Sets the arts up for the weapon: takes the palettes of its type, reads the values of each art from its row and keeps
// the recast times that run.
void cf::CtrlObjectParamEntry::rebuildArtsSet() {
    u16 weaponRow = mItemIds[cf::CtrlObjectParamEquipStats::SLOT_WEAPON];
    if (weaponRow == 0) {
        return;
    }
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    // Kept for the recast times.
    cf::CArtsSet old;
    if (actor != nullptr) {
        old = *actor->getArtsSet();
    }
    mParam.getArtsSet()->reset();
    mParam.getArtsSet()->mWeaponRow = weaponRow;

    BdatHeader* artsList = CBdat::getInstance()->getFP("pc_arts");
    cf::CtrlObjectParamArtsTable* table = getArtsTable();
    BdatValue type = getBdatStringColumnValue(cf::CfBdat::spItmWpnListFileData, "wpn_type", weaponRow);
    int rowIdx = type.b;
    if (table->rows[rowIdx].dirty != 0) {
        for (int i = 0; i < 8; i++) {
            u8 id = table->getPaletteArt(rowIdx, 0, i);
            if (id != 0) {
                BdatValue idx = getBdatStringColumnValue(artsList, "idx", id);
                mParam.getArtsSet()->setArtsSlotRC(id, 0, i);
                cf::CArtsParam* arts = mParam.getArtsSet()->getArtsParamRC2(0, i);
                arts->mLearnState = &table->rows[rowIdx].arts[idx.b];
            }
        }
        if (mCharaId == cf::CHARA_SHULK) {
            for (int i = 0; i < 8; i++) {
                u8 id = table->getPaletteArt(rowIdx, 1, i);
                if (id != 0) {
                    BdatValue idx = getBdatStringColumnValue(artsList, "idx", id);
                    mParam.getArtsSet()->setArtsSlotRC(id, 1, i);
                    cf::CArtsParam* arts = mParam.getArtsSet()->getArtsParamRC2(1, i);
                    arts->mLearnState = &table->rows[rowIdx].arts[idx.b];
                }
            }
        }
        for (int i = 0; i < 8; i++) {
            u8 id = table->getPaletteArt(rowIdx, 2, i);
            if (id != 0) {
                BdatValue idx = getBdatStringColumnValue(artsList, "idx", id);
                mParam.getArtsSet()->setArtsSlotRC(id, 2, i);
                cf::CArtsParam* arts = mParam.getArtsSet()->getArtsParamRC2(2, i);
                arts->mLearnState = &table->rows[rowIdx].arts[idx.b];
            }
        }
    } else {
        learnLevelArts();
    }

    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 8; c++) {
            int id = mParam.getArtsSet()->getArtsSlotRC(r, c);
            cf::CArtsParam* arts = mParam.getArtsSet()->getArtsParamRC2(r, c);
            if (id == 0) {
                arts->clearArtsRecord();
            } else {
                arts->mArtsId = id;
                BdatValue name = getBdatStringColumnValue(artsList, "name", id);
                arts->mName = name.str;
                arts->mFlags = getBdatStringColumnValue(artsList, "flag", id).h;
                arts->mCast = getBdatStringColumnValue(artsList, "cast", id).b / 10.0f;
                arts->mRecast = getBdatStringColumnValue(artsList, "recast", id).b;
                arts->mTp = (s8)getBdatStringColumnValue(artsList, "tp", id).b;
                arts->mDex = (s8)getBdatStringColumnValue(artsList, "dex", id).b;
                arts->mRate[0] = getBdatStringColumnValue(artsList, "rate1", id).s;
                arts->mRate[1] = getBdatStringColumnValue(artsList, "rate2", id).s;
                arts->mArtsType = getBdatStringColumnValue(artsList, "arts_type", id).b;
                arts->mAtkType = getBdatStringColumnValue(artsList, "atk_type", id).b;
                arts->mChainType = getBdatStringColumnValue(artsList, "chain_type", id).b;
                arts->mElem = getBdatStringColumnValue(artsList, "elem", id).b;
                arts->mDmgType = getBdatStringColumnValue(artsList, "dmg_type", id).b;
                arts->mDmgTime = getBdatStringColumnValue(artsList, "dmg_time", id).b;
                arts->mHate = getBdatStringColumnValue(artsList, "hate", id).h;
                arts->mKbType = getBdatStringColumnValue(artsList, "kb_type", id).b;
                arts->mKbLevel = getBdatStringColumnValue(artsList, "kb_lv", id).b;
                arts->mTargetType = getBdatStringColumnValue(artsList, "tgt", id).b;
                arts->mRangeType = getBdatStringColumnValue(artsList, "range_type", id).b;
                arts->mRange = getBdatStringColumnValue(artsList, "range", id).h / 100.0f;
                arts->mRangeVal = getBdatStringColumnValue(artsList, "range_val", id).h;
                arts->mHelp = getBdatStringColumnValue(artsList, "help", id).str;
                arts->mStType = getBdatStringColumnValue(artsList, "st_type", id).h;
                arts->mStVal = getBdatStringColumnValue(artsList, "st_val", id).b;
                arts->mStVal2 = getBdatStringColumnValue(artsList, "st_val2", id).b;
                arts->mStTime = getBdatStringColumnValue(artsList, "st_time", id).h / 10.0f;
                arts->mStInterval = getBdatStringColumnValue(artsList, "st_itv", id).b / 10.0f;
                arts->mSpCond = getBdatStringColumnValue(artsList, "sp_cnd", id).b;
                arts->mSpProc = getBdatStringColumnValue(artsList, "sp_proc", id).b;
                arts->mSpVal1 = getBdatStringColumnValue(artsList, "sp_val1", id).s;
                arts->mSpVal2 = getBdatStringColumnValue(artsList, "sp_val2", id).s;
                arts->mGrow[0] = getBdatStringColumnValue(artsList, "grow_powl", id).b;
                arts->mGrow[1] = getBdatStringColumnValue(artsList, "grow_powh", id).b;
                arts->mGrow[2] = getBdatStringColumnValue(artsList, "grow_st_time", id).b;
                arts->mGrow[3] = getBdatStringColumnValue(artsList, "grow_st_val", id).b;
                arts->mGrow[4] = getBdatStringColumnValue(artsList, "glow_recast", id).b;
                arts->mIcon = getBdatStringColumnValue(artsList, "icon", id).h;
                arts->mIconBase = getBdatStringColumnValue(artsList, "icon_base", id).h;
                arts->mActIdx = getBdatStringColumnValue(artsList, "act_idx", id).b;
                arts->mIdx = getBdatStringColumnValue(artsList, "idx", id).b;
                arts->mFlags |= cf::CAttackParam::ARTS_FLAG_IS_ARTS;
                if (arts->mArtsType == 1) {
                    arts->mFlags |= cf::CAttackParam::ARTS_FLAG_TALENT;
                }
            }
        }
    }

    if (actor != nullptr) {
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                cf::CArtsParam* arts = mParam.getArtsSet()->getArtsParamRC2(0, i);
                cf::CArtsParam* prev = old.getArtsParamRC2(0, j);
                if (arts->mArtsId == prev->mArtsId) {
                    arts->mRecastLeft = prev->mRecastLeft;
                }
            }
        }
        copyParamToActor();
    }
}

// Sets up the auto attacks from the columns of the weapon, or without one from those of the character.
void cf::CtrlObjectParamEntry::initAttackSet() {
    u16 weaponRow = mItemIds[cf::CtrlObjectParamEquipStats::SLOT_WEAPON];
    mParam.getAttackSet()->resetAttackSetArts();
    if (weaponRow == 0) {
        BdatHeader* bdat = ::cf::CfBdat::spBtlPcListFileData;
        BdatValue attack1 = getBdatStringColumnValue(bdat, "atk1", mCharaId);
        cf::CAttackSet* attacks = mParam.getAttackSet();
        attacks->setArtsId(0, attack1.b);
        BdatValue attack2 = getBdatStringColumnValue(bdat, "atk2", mCharaId);
        attacks = mParam.getAttackSet();
        attacks->setArtsId(1, attack2.b);
        BdatValue attack3 = getBdatStringColumnValue(bdat, "atk3", mCharaId);
        attacks = mParam.getAttackSet();
        attacks->setArtsId(2, attack3.b);
        attacks = mParam.getAttackSet();
        attacks->setArtsId(3, 0);
        attacks = mParam.getAttackSet();
        attacks->setArtsId(4, 0);
        attacks = mParam.getAttackSet();
        attacks->setArtsId(5, 0);
    } else {
        BdatHeader* bdat = ::cf::CfBdat::spItmWpnListFileData;
        for (int i = 0; i < 6; i++) {
            if (i >= 3) {
                mParam.getAttackSet()->setArtsId(i, 0);
            } else {
                char col[8] = "atk?";
                col[3] = (i + 1) % 10 + '0';
                mParam.getAttackSet()->setArtsId(i, getBdatStringColumnValue(bdat, col, weaponRow).b);
            }
        }
        BdatHeader* fp = CBdat::getInstance()->getFP("pc_atk");
        for (int i = 0; i < 6; i++) {
            int id = mParam.getAttackSet()->getArtsId(i);
            cf::CAttackParam* atk = mParam.getAttackSet()->getAtkParam(i);
            if (id == 0) {
                atk->clearArtsRecord();
            } else {
                atk->mName = getBdatStringColumnValue(fp, "name", id).asStr();
                atk->mFlags = getBdatStringColumnValue(fp, "flag", id).h;
                atk->mCast = 0.0f;
                atk->mRecast = 0.0f;
                atk->mDex = (s16)(s8)getBdatStringColumnValue(fp, "dex", id).b;
                atk->mRate[0] = getBdatStringColumnValue(fp, "rate", id).b;
                atk->mRate[1] = 0;
                atk->mElem = 0;
                atk->mArtsType = 0;
                atk->mAtkType = 0;
                atk->mDmgType = 1;
                atk->mDmgTime = 1;
                atk->mHate = 0;
                atk->mKbType = 0;
                atk->mKbLevel = 0;
                atk->mTargetType = cf::CAttackParam::ARTS_TARGET_ENEMY;
                atk->mRangeType = 0;
                f32 v = *mParam.getAttackAngle();
                atk->mRangeVal = (s16)(v * ml::rad2deg);
                u8 action = getBdatStringColumnValue(fp, "act_idx", id).b;
                atk->mActIdx = action;
                atk->mIdx = action;
                if (equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].flag & 8) atk->mFlags |= cf::CAttackParam::ARTS_FLAG_HIT_SOUND_B;
                if (equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].flag & 7) atk->mFlags |= cf::CAttackParam::ARTS_FLAG_HIT_SOUND_A;
            }
        }
        if (findPcByDataId(mCharaId) != nullptr) {
            copyParamToActor();
        }
    }
}

cf::CAttackSet* cf::CActorParam::getAttackSet() {
    return &this->mAttackSet;
}

f32* cf::CActorParam::getAttackAngle() {
    return &this->mCurrentStats.attackAngle;
}

u32 cf::CtrlObjectParamEntry::getTableLevel() {
    cf::CActorStats* p = mParam.getTableStats();
    return p->level & 0xFFFF;
}

// Sets the stats of the starting level (column "lv") from the bdat row of the character, then raises them step by step
// to level `val`.
void cf::CtrlObjectParamEntry::setTableLevel(u16 val) {
    BdatHeader* statBdat = ::cf::CfBdat::spBtlPcListFileData;
    cf::CActorStats* stats = mParam.getTableStats();

    BdatValue rawHead = getBdatStringColumnValue(statBdat, "lv", mCharaId);
    stats->level = rawHead.b;
    BdatValue rawHp = getBdatStringColumnValue(statBdat, "hp", mCharaId);
    stats->maxHp = (f32)(u32)rawHp.h;
    BdatValue rawA = getBdatStringColumnValue(statBdat, "str", mCharaId);
    stats->str = rawA.s;
    BdatValue rawB = getBdatStringColumnValue(statBdat, "agi", mCharaId);
    stats->agi = rawB.s;
    BdatValue rawC = getBdatStringColumnValue(statBdat, "eth", mCharaId);
    stats->eth = rawC.s;
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    if (actor != nullptr) {
        updateParam(0);
    }
    u16 count = stats->level;
    if (count < val) {
        while (count < val) {
            raiseLevelBy(1);
            if (actor != nullptr) {
                copyParamToActor();
            }
            count++;
            learnLevelArts();
        }
    }
    stats->hp = stats->maxHp;
    cf::CActorStats* other = mParam.getCurrentStats();
    *other = *stats;
    updateWeaponPower(this);
}

cf::CActorStats* cf::CActorParam::getCurrentStats() {
    return &this->mCurrentStats;
}


// Columns with the stats at the highest level; growStatsTo moves the stats towards them.
const char* sCtrlObjParamStatNames[4] = {
    "hp_lv99",
    "str_lv99",
    "agi_lv99",
    "eth_lv99"
};

void cf::CtrlObjectParamEntry::growStatsTo(u16 valueArg) {
    const char* const* pCol;
    cf::CActorStats* tableStats = mParam.getTableStats();
    if (tableStats->level == valueArg) return;
    if (valueArg > 99) return;
    pCol = sCtrlObjParamStatNames;
    BdatHeader* statBdat = static_cast<BdatHeader*>(::cf::CfBdat::spBtlPcListFileData);
    int i = 0;
    do {
        BdatValue colRaw = getBdatStringColumnValue(statBdat, pCol[i], mCharaId);
        u32 highest = colRaw.h;
        u32 current = 0;
        if (i == 0) current = (u32)tableStats->maxHp;
        else if (i == 1) current = tableStats->str;
        else if (i == 2) current = tableStats->agi;
        else if (i == 3) current = tableStats->eth;
        u32 diff = highest - current;
        u32 newVal = (u32)((f32)current +
                           ((25.0f + 120.0f * (f32)diff / (120.0f - (f32)valueArg)) / 50.0f));
        u32 delta = newVal - current;
        if (i == 0) tableStats->maxHp += delta;
        else if (i == 1) tableStats->str += (s16)delta;
        else if (i == 2) tableStats->agi += (s16)delta;
        else if (i == 3) tableStats->eth += (s16)delta;
        ++i;
    } while ((u32)i < 4);
    tableStats->level = valueArg;
    cf::CActorStats* other = mParam.getCurrentStats();
    *other = *tableStats;
}

void cf::CtrlObjectParamEntry::raiseLevelBy(int amount) {
    cf::CActorStats* stats = mParam.getTableStats();
    u16 target = (u16)(stats->level + amount);
    while (amount != 0 && stats->level < target && stats->level < 99) {
        growStatsTo((u16)(stats->level + 1));
    }
    updateWeaponPower(this);
}

void cf::CtrlObjectParamEntry::copyParamToActor() {
    cf::CActorParam* obj = findPcByDataId(mCharaId);
    if (obj != nullptr) {
        cf::CActorParam* value = obj->getActorParam();
        *value = mParam;
    }
}

cf::CActorParam* cf::CActorParam::getActorParam() { return this; }

// Takes the parameters over from the live actor, or works out the stats of the stored ones when there is none.
void cf::CtrlObjectParamEntry::updateParam(u32 saveState) {
    cf::CActorParam* actor = findPcByDataId(mCharaId);
    if (actor != nullptr) {
        actor->updateTick(saveState, 0.0f);
        cf::CActorParam* value = actor->getActorParam();
        mParam = *value;
    } else {
        mParam.updateStats(this);
    }
}

// Learns every art whose level is reached and puts it into the first free palette slot.
// Returns nonzero when one was learned.
int cf::CtrlObjectParamEntry::learnLevelArts() {
    cf::CtrlObjectParamArtsRow* row;
    bool learned = false;
    if (mCharaId == cf::CHARA_FIORA) {
        if (cf::CfGameManager::getStoryProgress() >= 0x1D) {
            return 0;
        }
    }
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    updateParam(0);
    BdatHeader* fp = CBdat::getInstance()->getFP("pc_arts");
    BdatHeader* itemBdat = ::cf::CfBdat::spItmWpnListFileData;
    u16 weaponRow = mItemIds[cf::CtrlObjectParamEquipStats::SLOT_WEAPON];
    u8 rowIdx = getBdatStringColumnValue(itemBdat, "wpn_type", weaponRow).b;
    row = &artsTable.rows[rowIdx];
    for (int gridRow = 0; gridRow < 3; gridRow++) {
        for (int gridCol = 0; gridCol < 8; gridCol++) {
            char col[8] = "arts??";
            col[4] = gridRow + '1';
            col[5] = gridCol + '1';
            int artsId = getBdatStringColumnValue(itemBdat, col, weaponRow).b;
            if (artsId == 0) continue;
            u8 artsIndex = getBdatStringColumnValue(fp, "idx", artsId).b;
            cf::CtrlObjectParamArtsState* state = row->getArts(artsIndex);
            if (mCharaId == cf::CHARA_FIORA_MECHON && gridRow == 2) {
                u16 armorRow = getItemRow(mItemIds[cf::CtrlObjectParamEquipStats::SLOT_LEGG]);
                BdatHeader* armorBdat = ::cf::CfBdat::spItmEquipListFileData;
                if (armorRow != 0) {
                    artsId = artsId + getBdatStringColumnValue(armorBdat, "arm_type", armorRow).b - 4;
                    if (state->mLevel != 0) {
                        row->palette[2][0] = artsId;
                        row->dirty = 1;
                    }
                } else {
                    row->palette[2][0] = artsId;
                    row->dirty = 1;
                }
            }
            if (state->mLevel != 0) continue;
            int getType = getBdatStringColumnValue(fp, "get_type", artsId).b;
            u32 reqLevel = getBdatStringColumnValue(fp, "get_lv", artsId).b;
            if (getType != 1) continue;
            if (mParam.getBaseLevel() < reqLevel) continue;
            state->mLevel = 1;
            // Palette slots in the order they are filled: from the middle outwards, the talent arts from the left.
            int artsOrder[8] = {3, 4, 2, 5, 1, 6, 0, 7};
            int talentOrder[8] = {0, 1, 2, 3, 4, 5, 6, 7};
            learned = true;
            for (int k = 0; k < 8; k++) {
                int palette = 0;
                if (gridRow == 2) palette = 2;
                int slot = (gridRow == 2) ? talentOrder[k] : artsOrder[k];
                if (mCharaId == cf::CHARA_SHULK) palette = gridRow;
                if (row->palette[palette][slot] == 0) {
                    row->palette[palette][slot] = artsId;
                    row->dirty = 1;
                    mParam.getArtsSet()->getArtsParamRC2(palette, slot)->mLearnState = state;
                    mParam.getArtsSet()->setArtsSlotRC(artsId, palette, slot);
                    break;
                }
            }
            cf::CHelpManager::sInstance->mLearnedArts = 1;
        }
    }
    if (actor != nullptr) {
        actor->loadArtsSet();
    }
    return learned;
}

u32 cf::CActorParam::getBaseLevel() {
    return this->mTableStats.level;
}

void cf::CActorParam::loadArtsSet() {}

// Learns one art and puts it into the first free palette slot. Art 0x76 takes the last slot when none is free.
void cf::CtrlObjectParamEntry::learnArts(int artsId) {
    cf::CtrlObjectParamArtsRow* rows;
    if (artsId == 0) return;
    cf::CActorParam* actor = findPcByDataId(mCharaId);
    updateParam(0);
    u16 weaponRow = mItemIds[cf::CtrlObjectParamEquipStats::SLOT_WEAPON];
    rows = artsTable.rows;
    BdatHeader* fp = CBdat::getInstance()->getFP("pc_arts");
    BdatValue v = getBdatStringColumnValue(
        ::cf::CfBdat::spItmWpnListFileData, "wpn_type", weaponRow);
    int rowIdx = v.b;
    getBdatStringColumnValue(fp, "pc", artsId);
    BdatValue artsIndex = getBdatStringColumnValue(fp, "idx", artsId);
    int col = artsIndex.b;
    if (rows[rowIdx].arts[col].mLevel != 0) return;

    // Shulk has a second palette for his arts from number 8 on.
    int found = 0;
    int i = 0;
    rows[rowIdx].arts[col].mLevel = 1;
    int order[8] = {3, 4, 2, 5, 1, 6, 0, 7};
    for (; i < 8; i++) {
        int palette = (mCharaId == cf::CHARA_SHULK && col > 7) ? 1 : 0;
        int slotIndex = order[i];
        u8* slot = &rows[rowIdx].palette[palette][slotIndex];
        if (*slot == 0) {
            rows[rowIdx].palette[palette][order[i]] = (u8)artsId;
            rows[rowIdx].dirty = 1;
            found = 1;
            break;
        }
    }
    if (!found && artsId == 0x76) {
        rows[rowIdx].palette[0][7] = (u8)artsId;
        rows[rowIdx].dirty = 1;
    }
    rebuildArtsSet();
    if (actor != nullptr) {
        copyParamToActor();
        actor->loadArtsSet();
    }
    cf::CHelpManager::sInstance->mLearnedArts = 1;
}


// Percentages for the experience and AP a character gets: 100, 25 more with
// `bonus`, plus those of the skills and of the two statuses.
void cf::CtrlObjectParamWork::getExpApRates(u32 charaId, int* expRate, int* apRate,
                              int level, int enemyLevel, int bonus) {
    cf::CActorParamSkillTable* skills = &spCtrlObjectParamWork->entries[(u16)charaId].mSkillTable;
    *apRate = 100;
    *expRate = 100;
    if (bonus != 0) {
        *expRate = 125;
        *apRate += 25;
    }
    if (skills->TestBit(cf::SKILL_EXP_UP)) {
        *expRate += skills->SumValues(cf::SKILL_EXP_UP);
    }
    if (skills->TestBit(cf::SKILL_AP_UP)) {
        *apRate += skills->SumValues(cf::SKILL_AP_UP);
    }
    u32 time = cf::CfGameManager::getTimeOfDay();
    if (skills->TestBit(cf::SKILL_EXP_UP_BY_DAY) && time != TIME_OF_DAY_NIGHT) {
        *expRate += skills->SumValues(cf::SKILL_EXP_UP_BY_DAY);
    }
    if (skills->TestBit(cf::SKILL_EXP_UP_AT_NIGHT) && time == TIME_OF_DAY_NIGHT) {
        *expRate += skills->SumValues(cf::SKILL_EXP_UP_AT_NIGHT);
    }
    cf::CtrlObjectParamEntry* entry = &spCtrlObjectParamWork->entries[(u16)charaId];
    if (entry->mParam.isStatusActive(cf::BATTLE_STATUS_EXP_UP)) {
        cf::CBattleStateEntry* status = entry->mParam.findStatusEntry(cf::BATTLE_STATUS_EXP_UP);
        *expRate += status->mValue;
    }
    if (entry->mParam.isStatusActive(cf::BATTLE_STATUS_AP_UP)) {
        cf::CBattleStateEntry* status = entry->mParam.findStatusEntry(cf::BATTLE_STATUS_AP_UP);
        *apRate += status->mValue;
    }
}

// Average level of the battle members.
static inline int averagePartyLevel() { // name-guess
    cf::CtrlObjectParamSlots* party = partySlots();
    int sum = 0;
    int count = 0;
    for (int i = 0; i < 3; i++) {
        int id = party->ids.getId(i);
        if (id > 0) {
            sum += (u16)spCtrlObjectParamWork->entries[(u16)id].mParam.getTableStats()->level;
            ++count;
        }
    }
    return count > 0 ? sum / count : 0;
}

// SP a character gets: 10, more for a target above the average level of the battle members and
// less for one below, and the percentage of it (90 for the reserve). Nothing while skills are
// locked.
void cf::CtrlObjectParamWork::getSpRates(int charId, int* outShare, int* outSp,
                              int targetLevel, int bonus) {
    int index;
    int group;
    if (isSkillLocked()) {
        *outShare = 0;
        *outSp = 0;
        return;
    }
    *outShare = 0;
    int found = partySlots()->findGroupIndex(charId, &group, &index);
    if (group == cf::CtrlObjectParamPartyIds::PARTY_BATTLE) {
        *outShare = 100;
    } else {
        *outShare = 90;
    }
    *outSp = 10;
    if (targetLevel > 0 && found != 0) {
        int diff = targetLevel - averagePartyLevel();
        if (diff > 6) {
            *outSp = 20;
        } else if ((u32)(diff - 4) <= 2) {
            *outSp = 15;
        } else if ((u32)(diff + 6) <= 2) {
            *outSp = 5;
        } else if (diff < -6) {
            *outSp = 1;
        }
    }
    if (bonus != 0) {
        *outShare *= 2;
    }
}

// Scales the rewards for a defeated enemy by the level difference, the skills and the place in
// the party, and works out the SP. A character more than 21 levels below the enemy gets the
// "en_exp" and "en_ap" columns of the level 20 above its own.
void cf::CtrlObjectParamEntry::scaleRewards(int* exp, int* ap, int* sp,
                              int enemyLevel, int bonus, int noSp) {
    int expRate;
    int apRate;
    int spBase;
    int spShare;
    BdatValue enemyExp;
    BdatValue enemyAp;
    int index;
    int group;
    cf::CActorParamSkillTable* skills;
    u32 level = mParam.getLevel();
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    if (actor != nullptr) {
        actor->getLevel();
    }
    expRate = 0;
    apRate = 0;
    CtrlObjectParamWork::getExpApRates(mCharaId, &expRate, &apRate, (int)level, enemyLevel, bonus);
    int diff = enemyLevel - (int)level;
    if (enemyLevel > 0) {
        if (2 < diff && diff < 6) {
            *exp = *exp * 125 / 100;
            *ap = *ap * 125 / 100;
        } else if (diff > 5) {
            *exp = *exp * 150 / 100;
            *ap = *ap * 150 / 100;
        } else if (-6 < diff && diff < -2) {
            *exp = *exp / 2;
            *ap = *ap / 2;
        } else if (diff < -5) {
            *exp = *exp / 10;
            *ap = *ap / 10;
        }
    }
    if (diff > 21) {
        level += 20;
        if (level > 99) level = 99;
        BdatHeader* bdat = ::cf::CfBdat::spBtlGrowListFileData;
        enemyExp = getBdatStringColumnValue(bdat, "en_exp", level);
        *exp = enemyExp.h;
        enemyAp = getBdatStringColumnValue(bdat, "en_ap", level);
        *ap = enemyAp.h;
    }
    *exp = *exp * expRate / 100;
    *ap = *ap * apRate / 100;
    partySlots()->findGroupIndex(mCharaId, &group, &index);
    int expShare = (group == cf::CtrlObjectParamPartyIds::PARTY_BATTLE) ? 100 : 90;
    int apShare = expShare;
    skills = &spCtrlObjectParamWork->entries[mCharaId].mSkillTable;
    if (skills->TestBit(cf::SKILL_FULL_EXP_IN_RESERVE)) expShare = 100;
    if (skills->TestBit(cf::SKILL_FULL_AP_IN_RESERVE)) apShare = 100;
    *exp = *exp * expShare / 100;
    *ap = *ap * apShare / 100;
    spBase = 10;
    spShare = 0;
    if (noSp == 0) {
        CtrlObjectParamWork::getSpRates(mCharaId, &spShare, &spBase, enemyLevel, bonus);
        *sp = (s32)((f32)(s32)(spBase * spShare) / 100.0f);
        if (*exp == 0 && *ap == 0) {
            *sp = 0;
        }
    } else {
        *sp = 0;
    }
}

// One level-up, when there is enough experience for it: keeps the rest and gives a link point.
static bool levelUpIfDue(cf::CtrlObjectParamEntry* entry) { // name-guess
    BdatHeader* bdat = ::cf::CfBdat::spBtlGrowListFileData;
    u32 next = entry->mParam.getBaseLevel() + 1;
    int missing;
    if (next > 99) {
        missing = 1;
    } else {
        missing = getBdatStringColumnValue(bdat, "level_exp", next).w;
        missing -= entry->mParam.getExp();
    }
    if (missing <= 0) {
        entry->raiseLevelBy(1);
        entry->mParam.addPastExp(missing + entry->mParam.getExp());
        entry->addLinkPoints(1);
        entry->mParam.setExp(-missing);
        return true;
    }
    return false;
}

// Adds experience, AP and SP, and does the level-ups and the learning that follow.
void cf::CtrlObjectParamEntry::gainExpApSp(u32 exp, u32 ap, u32 sp) {
    if (mCharaId == cf::CHARA_FIORA) {
        if (cf::CfGameManager::getStoryProgress() >= 0x1D) return;
    }
    cf::CfObjectPc* actor = static_cast<cf::CfObjectPc*>(findPcByDataId(mCharaId));
    if (actor != nullptr) {
        actor->gainExpApSp(exp, ap, sp);
        return;
    }
    mParam.addExp(exp);
    mParam.addAp(ap);
    mSkillTable.AddRowSp(mSkillTable.mActiveSlot, sp);
    bool levelled = false;
    while (levelUpIfDue(this)) {
        levelled = true;
    }
    if (levelled) {
        learnLevelArts();
    }
    if (sp != 0) {
        learnSkills();
    }
}



void cf::CActorParam::addExp(u32 addend) {
    u32 cap = 99999999;
    u32 val = mExp + addend;
    mExp = val;
    if (val > cap) {
        mExp = cap;
    }
}

void cf::CActorParam::addAp(u32 addend) {
    u32 cap = 99999999;
    u32 val = mAp + addend;
    mAp = val;
    if (val > cap) {
        mAp = cap;
    }
}

// Gives a party member experience, AP and SP; `expOnly` leaves out AP and SP.
void cf::CtrlObjectParamEntry::giveRewards(int exp, int ap, int enemyLevel, int bonus, int noSp, int expOnly) {
    int reward[3];
    reward[0] = exp;
    reward[1] = ap;
    if (mCharaId < 9) {
        if (!isPartyMember(mCharaId)) {
            if (!cf::CfGameManager::isCharJoined(mCharaId)) return;
        }
        if (mCharaId == cf::CHARA_FIORA) {
            if (cf::CfGameManager::getStoryProgress() >= 0x1D) return;
        }
        findPcByDataId(mCharaId);
        scaleRewards(&reward[0], &reward[1], &reward[2], enemyLevel, bonus, noSp);
        if (expOnly != 0) {
            reward[1] = 0;
            reward[2] = 0;
        }
        gainExpApSp(reward[0], reward[1], reward[2]);
    }
}

void cf::CtrlObjectParamEntry::addLinkPoints(int points) {
    u16 charaId = mCharaId;
    if (charaId >= 9 || points == 0) return;
    if (!isPartyMember(charaId)) {
        if (!cf::CfGameManager::isCharJoined(charaId)) return;
    }
    if (mCharaId == cf::CHARA_FIORA) {
        if (cf::CfGameManager::getStoryProgress() >= 0x1D) return;
    }
    mSkillTable.addLinkPoints(points);
}

void cf::CtrlObjectParamEntry::setLinkPoints(u32 points) {
    u16 charaId = mCharaId;
    if (charaId >= 9 || points == 0) return;
    if (!isPartyMember(charaId)) {
        if (!cf::CfGameManager::isCharJoined(charaId)) return;
    }
    if (mCharaId == cf::CHARA_FIORA) {
        if (cf::CfGameManager::getStoryProgress() >= 0x1D) return;
    }
    mSkillTable.setLinkPoints(points);
}

u32 cf::CActorParam::getExp() {
    return this->mExp;
}

void cf::CActorParam::addPastExp(u32 addend) {
    u32 cap = 99999999;
    u32 val = mUsedExp + addend;
    mUsedExp = val;
    if (val > cap) {
        mUsedExp = cap;
    }
}

void cf::CActorParam::setExp(u32 val) {
    mExp = val;
}

// Copies the skills to another character.
inline void cf::CtrlObjectParamEntry::copySkillsTo(int charaId) {
    cf::CtrlObjectParamEntry* other = &spCtrlObjectParamWork->entries[charaId];
    other->mSkillTable.DeepCopy(&mSkillTable);
    other->mSkillTable.mCharaId = charaId;
}

// Spends the SP of the selected skill tree: learns the next skill of the tree when its cost
// ("point_PP" x 100) is reached, and starts over. Returns nonzero when one was learned.
int cf::CtrlObjectParamEntry::learnSkills() {
    int learned = 0;
    if (mCharaId >= 9) return 0;
    if (mCharaId == cf::CHARA_FIORA && cf::CfGameManager::getStoryProgress() >= 0x1D) return 0;

    int points = mSkillTable.mRowSp[mSkillTable.mActiveSlot];
    int row = mSkillTable.mActiveSlot;
    BdatHeader* table = ::cf::CfBdat::spBtlPsvSkillFileData;
    for (int g = 0; g < 11; g++) {
        for (int s = 0; s < 5; s++) {
            CActorSkillSlot* slot = &mSkillTable.slots[g];
            if (slot->entries[s + 1].mRow == 0 && row == g) {
                int idx = s + row * 5 + (mCharaId - 1) * 25 + 1;
                int cost = getBdatStringColumnValue(table, "point_PP", idx).b * 100;
                if (cost <= points) {
                    mSkillTable.AddRowSp(mSkillTable.mActiveSlot, -cost);
                    mSkillTable.storeSkill(row, s + 1, idx);
                    learnSkills();
                    points = mSkillTable.mRowSp[mSkillTable.mActiveSlot];
                    learned = 1;
                }
                break;
            } else if (slot->entries[s + 1].mRow != 0 && slot->entries[s + 1].mSkill == 0) {
                mSkillTable.reloadSkill(g, s + 1, slot->entries[s + 1].mRow);
            }
        }
    }
    if (mSkillTable.slots[mSkillTable.mActiveSlot].entries[0].mSkill == 0 || learned != 0) {
        mSkillTable.updateActiveTreeSkill();
    }
    // Fiora keeps her skills in both of her bodies.
    if (mCharaId == cf::CHARA_FIORA) {
        copySkillsTo(cf::CHARA_FIORA_MECHON);
    }
    if (mCharaId == cf::CHARA_FIORA_MECHON) {
        copySkillsTo(cf::CHARA_FIORA);
    }
    awardFullSkillTrees();
    return learned;
}

// Puts the status of a gem into the table: on top of the same one when they add up, else into a free place. `inWeapon`
// tells a gem in the weapon.
void addGemStatus(cf::CBattleStateGemTable* table,
                              CItemRec* gem, int inWeapon) {
    u32 skill = gem->mSlot.mId;
    if (skill == 0) return;
    const BdatHeader* bdat = ::cf::CfBdat::spBtlSkillListFileData;
    u16 id = getBdatStringColumnValue(bdat, "rvs_status", skill).h;
    int element = getBdatStringColumnValue(bdat, "atr_type", skill).b;
    u16 cap = getBdatStringColumnValue(bdat, "max", skill).h;
    int valueType = getBdatStringColumnValue(bdat, "val_type", skill).b;
    u8 accumulates = getBdatStringColumnValue(bdat, "accum", skill).b;
    u8 attaches = getBdatStringColumnValue(bdat, "attach", skill).b;
    getBdatStringColumnValue(bdat, "name", skill);
    if (element == 0) return;

    int i;
    for (i = 0; i < 8; i++) {
        cf::CBattleStateGem* s = &table->entries[i];
        if (id == s->mStatusId && (attaches == SKILL_FITS_ALL || (inWeapon == s->flag && accumulates != 0))) {
            break;
        }
    }
    if (i == 8) {
        for (i = 0; i < 8; i++) {
            if (table->entries[i].mSkill == 0) break;
        }
    }

    cf::CBattleStateGem* slot = &table->entries[i];
    slot->mSkill = (u16)skill;
    slot->mAttrType = element;
    slot->mStatusId = id;
    slot->flag = inWeapon;
    slot->srcFlag = gem->mSlot.mEnabled != 0;
    slot->mMax = cap;
    slot->mRate = (u16)(slot->mRate + gem->mWord.mRate);
    if (valueType == 0) {
        s32 sum = slot->mValue + (s16)gem->mWord.mValue;
        slot->mValue = (sum > cap) ? cap : sum;
    } else {
        s32 sum = slot->mValue2 + (s16)gem->mWord.mValue;
        slot->mValue2 = (sum > cap) ? cap : sum;
    }
}

void cf::CtrlObjectParamEntry::collectGems() {
    cf::CBattleStateGemTable table;
    memset(&table, 0, sizeof(table));
    CItemData* item = equip.getItem(cf::CtrlObjectParamEquipStats::SLOT_WEAPON);
    if (item != nullptr) {
        int i = 0;
        while (i < item->getImpl()->getSlotNum(item)) {
            CItemRec* gem = item->getImpl()->getSlotGem(item, i);
            if (gem != nullptr) {
                addGemStatus(&table, gem, 1);
            }
            ++i;
        }
    }
    for (int i = 0; i < 5; ++i) {
        CItemData* item2 = equip.getItem(i);
        if (item2 != nullptr) {
            CItemRec* gem = item2->getImpl()->getSlotGem(item2, 0);
            if (gem != nullptr) {
                addGemStatus(&table, gem, 0);
            }
        }
    }
    static_cast<cf::CBattleState*>(&mParam)->setGemTable(&table);
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    if (actor != nullptr) {
        actor->setGemTable(&table);
    }
}

u32 cf::CtrlObjectParamEntry::getWeaponType() {
    return equip.stats[cf::CtrlObjectParamEquipStats::SLOT_WEAPON].wpnType;
}

int cf::CtrlObjectParamEntry::readWeaponType() {
    // wpn_type column of the equipped weapon's row.
    return getBdatStringColumnValue(::cf::CfBdat::spItmWpnListFileData, "wpn_type", mItemIds[cf::CtrlObjectParamEquipStats::SLOT_WEAPON]).b;
}

// Takes the gems out of all six equipped items of a character.
static inline void clearEquipGems(cf::CtrlObjectParamEntry* entry) {
    for (int j = 0; j <= 5; ++j) {
        CItemData* inst = entry->getEquipItem(j);
        if (inst != nullptr) {
            inst->getImpl()->clearSlotGems(inst);
        }
    }
}

void cf::CtrlObjectParamWork::clearAllEquipGems() {
    for (u32 row = 1; row <= 13; ++row) {
        clearEquipGems(&spCtrlObjectParamWork->entries[(u16)row]);
    }
}

u32 cf::CtrlObjectParamWork::findCharByItem(CItemData* item) {
    cf::CtrlObjectParamWork* work = spCtrlObjectParamWork;
    if (item != nullptr) {
        cf::CtrlObjectParamPartyIds* ids = work->getPartyIds();
        for (int i = 0; i < 9; ++i) {
            if (ids->getId(i) != 0) {
                cf::CtrlObjectParamEntry* row =
                    &spCtrlObjectParamWork->entries[(u16)ids->getId(i)];
                for (int j = 0; j <= 5; ++j) {
                    if (row->getEquipItem(j) == item) {
                        return ids->getId(i);
                    }
                }
            }
        }
    }
    return 0;
}

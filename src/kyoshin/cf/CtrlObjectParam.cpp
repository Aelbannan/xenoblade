// Auto-scaffolded catalog TU for kyoshin/cf/CtrlObjectParam
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfBdat.hpp"       // owning declarations for the shared bdat globals
#include "kyoshin/CPcKizunagram.hpp"  // owning declaration for KizunagramRebuildSlotList
#include "monolib/math/MathConstants.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CHelpManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"        // cf::CfGameManager static accessors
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
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"






// CtrlObjectParam_GetExpApRates (level/rank accumulator) -- defined later in this TU, called
// by CtrlObjectParam_AdjustPartyArtsLevel below.
void CtrlObjectParam_GetExpApRates(u32 rowIndex, int* outA, int* outB,
                              int unkArg4, int unkArg5, int flag);


// CtrlObjectParam_GetSpRates (party-average level/rank) -- defined later in this TU, called
// by CtrlObjectParam_AdjustPartyArtsLevel below.
void CtrlObjectParam_GetSpRates(int charId, int* outShare, int* outSp,
                              int targetLevel, int flag);

static inline cf::CtrlObjectParamSlots* partySlots() {
    return &spCtrlObjectParamWork->party;
}

// Whether `value` is one of the battle or reserve members.
static inline bool slotsContain(const cf::CtrlObjectParamSlots* slots, int value) {
    for (int i = 0; i < 3; ++i) {
        if (value == slots->ids.arr1[i]) return true;
    }
    for (int i = 0; i < 6; ++i) {
        if (value == slots->ids.arr2[i]) return true;
    }
    return false;
}

// Whether the character is one of the battle or reserve members.
static inline bool isPartyMember(int type) {
    return slotsContain(partySlots(), type);
}

// CtrlObjectParam_ResetWorkBuffer is now cf::CtrlObjectParamWork::resetWorkBuffer().

cf::CtrlObjectParamWork* spCtrlObjectParamWork;

cf::CtrlObjectParamWork* CtrlRemote_GetFileEventIds() { return spCtrlObjectParamWork; }

void CtrlObjectParam_CreateWork() {
    // Build the shared work buffer once (MEM1), then reset it; the buffer's
    // own constructor already ran one reset.
    if (spCtrlObjectParamWork == 0) {
        spCtrlObjectParamWork = new (mtl::MemManager::getHandleMEM1()) cf::CtrlObjectParamWork;
    }
    spCtrlObjectParamWork->resetWorkBuffer();
}

// name-guess: releases the shared work buffer built by CtrlObjectParam_CreateWork.
void CtrlObjectParam_DestroyWork() {
    // The local and the && keep the second test of the pointer retail has.
    cf::CtrlObjectParamWork* p = spCtrlObjectParamWork;
    if (p != 0 && p != 0) {
        ::operator delete(p);
        spCtrlObjectParamWork = 0;
    }
}

void cf::CtrlObjectParamEquipStats::init() {
    for (int i = 0; i < ARRAY_SIZE(items); i++) {
        items[i] = -1;
    }
    memset(stats, 0, sizeof(stats));
}

// Item category of an equip slot: armour slots 0-4 are categories 4-8, the
// weapon slot 5 is category 2.
static inline u32 getSlotCategory(u32 slot) { // name-guess
    return slot > 4 ? 2 : slot + 4;
}

CItemData* cf::CtrlObjectParamEquipStats::getItem(int idx) {
    CItemData* result = 0;
    if (hasItem(idx)) {
        result = CItem_kindPtr(getSlotCategory(idx), items[idx]);
    }
    return result;
}

cf::CtrlObjectParamArtsBlock* cf::CtrlObjectParamEquipStats::getStats(u32 index) {
    return &stats[index];
}

// Reads the stats of a slot from its item, or from the row of the character's own part.
void cf::CtrlObjectParamEquipStats::refresh(int index, cf::CtrlObjectParamEntry* entry) {
    cf::CtrlObjectParamArtsBlock* blk = &stats[index];
    CItemData* item = getItem(index);
    u32 artsId = 0;
    if (item != NULL) {
        artsId = item->mWord.mRow;
    } else if (entry->mCharaId >= 9 && item == NULL) {
        if (index == 5) {
            artsId = entry->mItemIds[(u16)index];
        } else {
            artsId = CItem_getNameIdFromFam(entry->mItemIds[(u16)index]);
        }
    }
    if (artsId != 0) {
        if (index == 5) {
            BdatHeader* bdat = ::cf::CfBdat::spItmWpnListFileData;
            blk->flag = getBdatStringColumnValue(bdat, "flag", artsId).b;
            blk->hitRangeNear = 0.01f * getBdatStringColumnValue(bdat, "hit_range_near", artsId).h;
            blk->hitRangeFar = 0.01f * getBdatStringColumnValue(bdat, "hit_range_far", artsId).h;
            blk->dmgLow = getBdatStringColumnValue(bdat, "dmg_low", artsId).s;
            blk->dmgHi = getBdatStringColumnValue(bdat, "dmg_hi", artsId).s;
            blk->attLev = getBdatStringColumnValue(bdat, "att_lev", artsId).b;
            blk->speed = 0.1f * getBdatStringColumnValue(bdat, "speed", artsId).b;
            blk->grdRate = getBdatStringColumnValue(bdat, "grd_rate", artsId).b;
            blk->armPhy = getBdatStringColumnValue(bdat, "arm_phy", artsId).b;
            blk->armEth = getBdatStringColumnValue(bdat, "arm_eth", artsId).b;
            blk->wpnType = getBdatStringColumnValue(bdat, "wpn_type", artsId).b;
            blk->elem = getBdatStringColumnValue(bdat, "elem", artsId).b;
        } else {
            BdatHeader* bdat = ::cf::CfBdat::spItmEquipListFileData;
            blk->armPhy = getBdatStringColumnValue(bdat, "arm_phy", artsId).b;
            blk->armEth = getBdatStringColumnValue(bdat, "arm_eth", artsId).b;
            blk->armType = getBdatStringColumnValue(bdat, "arm_type", artsId).b;
            blk->evaRate = getBdatStringColumnValue(bdat, "eva_rate", artsId).b;
        }
    } else {
        memset(blk, 0, 0x20);
    }
}

cf::CActorStats* cf::CActorParam::getTableStats() {
    return &this->mTableStats;
}

// Item BDAT column lookup for the record's family row (kyoshin/cf/CItem.cpp).

u32 cf::ItemImpl::getBdatValue(CItemData* item, const char* col) {
    return item->lookupBdatCol(col);
}


void cf::CtrlObjectParamEntry::removeEquipSlot(int index) {
    CItemData* inst = equip.getItem(index);
    if (inst != 0) {
        CItem_initItemImplInstances(inst)->clear(inst);
    }
    this->equip.items[index] = -1;
    mItemRows[index] = 0;
    this->equip.refresh(index, this);
    recollectArtsRows();
}

// One halfword column of an item's list row.
static inline u16 getItemColumnU16(CItemData* item, const char* col) { // name-guess
    BdatValue v;
    v.w = CItem_initItemImplInstances(item)->getBdatValue(item, col);
    return v.h;
}

// Rescale the weapon's power pair by the arts level (flag 4 weapons).
static void updateWeaponPower(cf::CtrlObjectParamEntry* self) {
    CItemData* item = self->equip.getItem(5);
    if (item != NULL) {
        u16 level = self->mParam.getTableStats()->level;
        if ((self->equip.stats[5].flag & 4) != 0) {
            self->equip.stats[5].dmgLow = 1.4f * (level * getItemColumnU16(item, "dmg_low"));
            self->equip.stats[5].dmgHi = 1.5f * (level * getItemColumnU16(item, "dmg_hi"));
            if (self->equip.stats[5].dmgLow > 999) self->equip.stats[5].dmgLow = 999;
            if (self->equip.stats[5].dmgHi > 999) self->equip.stats[5].dmgHi = 999;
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
    // A weapon of another type has its own arts: take the common ones over.
    equip.items[index] = (s16)value;
    u16 oldSlot = mItemIds[index];
    if (value == -1) {
        mItemRows[index] = 0;
        mItemIds[index] = 0;
    } else {
        CItemData* item = equip.getItem(index);
        if (item != NULL) {
            mItemRows[index] = item->mWord.mRow;
            mItemIds[index] = item->mWord.mId;
        }
        if (index == 5 && mCharaId == 1) {
            u16 newSlot = item->getId();
            BdatHeader* bdat = ::cf::CfBdat::getItmWpnList();
            carryArtsOver(getBdatStringColumnValue(bdat, "wpn_type", newSlot).b,
                          getBdatStringColumnValue(bdat, "wpn_type", oldSlot).b);
        }
    }
    equip.refresh(index, this);
    if (index == 5 && value != -1) {
        updateWeaponPower(this);
    }
    recollectArtsRows();
    mParam.updateStats(
        this);
    if (gmGameFlags & (1 << 20)) {
        mParam.fillHpAndValue08(1);
    } else {
        f32 v38 = mParam.getMaxHp();
        if (mParam.getHp() > v38) {
            mParam.setHp(
                mParam.getMaxHp());
        }
        static_cast<cf::CBattleState*>(&mParam)->enterStatusId(0x35);
    }
}

void cf::CActorParam::setHp(float val) {
    mCurrentStats.hp = val;
}

void cf::CtrlObjectParamEntry::refreshArtsStatus() {
    recollectArtsRows();
    mParam.updateStats(this);
    mParam.fillHpAndValue08(1);
}

void cf::CtrlObjectParamEntry::setEquipSlot0(s32 c) {
    writeEquipSlot(0, c);
}

void cf::CtrlObjectParamEntry::setEquipSlot1(s32 c) {
    writeEquipSlot(1, c);
}

void cf::CtrlObjectParamEntry::setEquipSlot2(s32 arg) {
    writeEquipSlot(2, arg);
}

void cf::CtrlObjectParamEntry::setEquipSlot3(s32 arg) {
    writeEquipSlot(3, arg);
}

void cf::CtrlObjectParamEntry::setEquipSlot4(s32 arg) {
    // Forward the arg as type 4, then run the type-8 init path when the
    // object's type tag is 8 and no actor exists for it.
    writeEquipSlot(4, arg);
    if (mCharaId == 8) {
        if (findPcByDataId(mCharaId) == 0) {
            learnArtsSlots();
        }
    }
}

void cf::CtrlObjectParamEntry::setEquipSlot5(s32 c) {
    writeEquipSlot(5, c);
}

s16 cf::CtrlObjectParamEntry::getShortAt1C(unsigned long index) {
    return equip.items[index];
}

void cf::CtrlObjectParamEntry::setSlotRowId(u16 index, u16 value) {
    // Resolve the item family (outputs discarded), then store value into the
    // u16 row this at +2.
    u16 a;
    u16 b;
    CItem_resolveFamilyBdat(value, &a, &b);
    mItemIds[index] = value;
}

u32 cf::CtrlObjectParamEntry::getSlotRes(u16 value) {
    // 0xFFFF is an empty slot.
    u16 entry = mItemIds[value];
    u32 itemId = entry;
    if (entry == 0xFFFF) itemId = 0;
    if (itemId != 0)
        return bdatResolveItem(mCharaId, itemId, 0);
    return bdatPcPartsRes(mCharaId, (s16)itemId, (u16)(value + 1), 0);
}

// Locate the (type, index) pair for value a and for value b; when both are
// present, swap them.
int cf::CtrlObjectParamSlots::swapValues(u8 a, u8 b) {
    int t1 = 0;
    int i1 = 0;
    int t2 = 0;
    int i2 = 0;
    int foundA = findTypeIndex(a, &t1, &i1);
    int foundB = findTypeIndex(b, &t2, &i2);
    if (foundA != 0 && foundB != 0) {
        return swapEntries(t1, i1, t2, i2);
    }
    return 0;
}

int cf::CtrlObjectParamSlots::swapEntries(int firstType, int firstIndex, int secondType, int secondIndex) {
    int* first = 0;
    int* second = 0;
    if (firstType == 1)
        first = &ids.arr1[firstIndex];
    else if (firstType == 2)
        first = &ids.arr2[firstIndex];
    if (secondType == 1)
        second = &ids.arr1[secondIndex];
    else if (secondType == 2)
        second = &ids.arr2[secondIndex];
    int value = *first;
    *first = *second;
    *second = value;
    return 1;
}

// Membership test: 1 if value is one of the party row ids (arr1 then arr2).
int cf::CtrlObjectParamSlots::hasValue(int value) {
    return slotsContain(this, value);
}

bool cf::CtrlObjectParamSlots::findTypeIndex(int value, int* type, int* index) {
    for (int i = 0; i < 3; ++i) {
        if (ids.arr1[i] == value) {
            *type = 1;
            *index = i;
            return 1;
        }
    }
    for (int i = 0; i < 6; ++i) {
        if (ids.arr2[i] == value) {
            *type = 2;
            *index = i;
            return 1;
        }
    }
    return 0;
}

// Whether every battle and reserve id is in range.
int cf::CtrlObjectParamSlots::validate() {
    int v;
    int flag;
    int ok = 1;
    for (int j = 0; j < 9;) {
        v = ids.getId(j);
        flag = 0;
        if (0 <= v && v <= 0xD)
            flag = 1;
        if (flag == 0)
            ok = 0;
        j++;
    }
    return ok;
}

int cf::CtrlObjectParamSlots::moveToHead(unsigned int value) {
    // Swap with the first member, or just take its place when `value` is not in the party.
    int t1 = 0, i1 = 0;
    u32 other = ids.arr1[0];
    findTypeIndex(value, &t1, &i1);
    if (other != 0) {
        int i3, t3, i2, t2;
        t2 = 0;
        i2 = 0;
        t3 = 0;
        i3 = 0;
        int foundA = findTypeIndex(value, &t2, &i2);
        int foundB = findTypeIndex(other, &t3, &i3);
        int result;
        if (foundA != 0 && foundB != 0) {
            result = swapEntries(t2, i2, t3, i3);
        } else {
            result = 0;
        }
        if (result != 0) {
            return 1;
        }
        ids.arr1[0] = value;
        return 1;
    }
    ids.arr1[0] = value;
    return 1;
}

int cf::CtrlObjectParamSlots::insertValue(int value, int type) { return insertEntry(value, type, -1); }

int cf::CtrlObjectParamSlots::insertEntry(int value, int type, int index) {
    // Index -1 takes the first free slot.
    if (slotsContain(this, value)) return 0;
    if (type == 1) {
        if (index != -1) {
            if (ids.arr1[index] != 0) return 0;
            ids.arr1[index] = value;
            return 1;
        }
        for (int i = 0; i < 3; ++i) {
            if (ids.arr1[i] == 0) {
                ids.arr1[i] = value;
                return 1;
            }
        }
        return 0;
    } else if (type == 2) {
        if (index != -1) {
            if (ids.arr2[index] != 0) return 0;
            ids.arr2[index] = value;
            return 1;
        }
        for (int i = 0; i < 6; ++i) {
            if (ids.arr2[i] == 0) {
                ids.arr2[i] = value;
                return 1;
            }
        }
        return 0;
    }
    return 0;
}

int cf::CtrlObjectParamSlots::clearValue(int value) {
    // Clear the first occurrence of value in arr1 (3 entries), else in
    // arr2 (6 entries); return 1 on a hit, 0 otherwise.
    for (int i = 0; i < 3; ++i) {
        if (ids.arr1[i] == value) {
            ids.arr1[i] = 0;
            return 1;
        }
    }
    for (int i = 0; i < 6; ++i) {
        if (ids.arr2[i] == value) {
            ids.arr2[i] = 0;
            return 1;
        }
    }
    return 0;
}

int cf::CtrlObjectParamSlots::clear() {
    field_00 = 0;
    for (int i = 0; i < 3; ++i) ids.arr1[i] = 0;
    for (int i = 0; i < 6; ++i) ids.arr2[i] = 0;
    for (int i = 0; i < 3; ++i) ids.arr3[i] = 0;
    for (int i = 0; i < 12; ++i) field_34[i] = 0;
    return 1;
}

void cf::CtrlObjectParamSlots::compact() {
    // Fill each empty battle slot from the battle slots after it, else from the
    // first reserve member, then close the gaps among the reserves.
    for (int i = 0; i < 3; i++) {
        if (ids.arr1[i] == 0) {
            int found = 0;
            for (int j = i + 1; j < 3; j++) {
                if (ids.arr1[j] != 0) {
                    found = 1;
                    ids.arr1[i] = ids.arr1[j];
                    ids.arr1[j] = 0;
                    break;
                }
            }
            if (!found) {
                for (int j = 0; j < 6; j++) {
                    if (ids.arr2[j] != 0) {
                        ids.arr1[i] = ids.arr2[j];
                        ids.arr2[j] = 0;
                        break;
                    }
                }
            }
        }
    }
    for (int i = 0; i < 6; i++) {
        if (ids.arr2[i] == 0) {
            for (int j = i + 1; j < 6; j++) {
                if (ids.arr2[j] != 0) {
                    ids.arr2[i] = ids.arr2[j];
                    ids.arr2[j] = 0;
                    break;
                }
            }
        }
    }
}

void cf::CtrlObjectParamWork::resetWorkBuffer() {
    cf::CtrlObjectParamWork* work = this;
    memset(work, 0, 0x24);
    memset(&work->mPrevMap, 0, 0x24);
    memset(&work->field_48, 0, 8);
    memset(work->mMapCellBits, 0, sizeof(work->mMapCellBits));
    memset(work->mCollepediaBits, 0, sizeof(work->mCollepediaBits));
    for (int i = 0; i < 14; ++i) {
        work->entries[i].mCharaId = 0;
        for (int j = 0; j < 6; ++j) {
            work->entries[i].mItemIds[j] = 0;
            work->entries[i].mItemRows[j] = 0;
        }
        for (int j = 0; j < 6; ++j) work->entries[i].equip.items[j] = -1;
        cf::CtrlObjectParamEntry* e = &work->entries[i];
        memset(e->equip.stats, 0, sizeof(e->equip.stats));
    }
    for (u32 i = 0; i < 0x3E8; ++i) {
        memset(work->mQuestRoutes[i].mBytes, 0, sizeof(work->mQuestRoutes[i].mBytes));
    }
    work->mLastTalkNpc = 0;
    work->mActiveQuest = 0;
    work->field_52 = 0;
    work->field_54 = 1;
    work->field_56 = 1;
    work->eventTable.init();
}

void CtrlObjectParam_ClearItemSlotsBitmap() {
    cf::CtrlObjectParamWork* work = spCtrlObjectParamWork;
    for (u32 i = 0; i < 0x3E8; ++i) {
        memset(work->mQuestRoutes[i].mBytes, 0, 8);
    }
    memset(work->mMapCellBits, 0, 0x186A);
}

char* CtrlObjectParam_SetMap(u16 arg1, u16 arg2, const char* srcStr) {
    // Save the current block to mPrevMap, then write the two ids and the
    // caller's name.
    cf::CtrlObjectParamWork* work =
        spCtrlObjectParamWork;
    work->mPrevMap = work->mMap;
    work->mMap.mId.mMapId = arg1;
    work->mMap.mId.mAreaId = arg2;
    return strncpy(work->mMap.mScriptName, srcStr, 0x1f);
}

void CtrlObjectParam_SetMapCellFlag(unsigned int idx, int flag) {
    if (idx >= 50000) return;
    int mask = 1 << (idx & 7);
    u8* p = &spCtrlObjectParamWork->mMapCellBits[idx >> 3];
    if (flag != 0) {
        *p |= (u8)mask;
    } else {
        *p &= (u8)~mask;
    }
}

int CtrlObjectParam_GetMapCellFlag(unsigned int idx) {
    if (idx >= 50000) return 0;
    const u8* bitmap = spCtrlObjectParamWork->mMapCellBits;
    return (bitmap[idx >> 3] >> (idx & 7)) & 1;
}

void CtrlObjectParam_SetCollepediaFlag(unsigned int idx, int flag) {
    if (idx >= 0x140) return;
    int mask = 1 << (idx & 7);
    u8* p = &spCtrlObjectParamWork->mCollepediaBits[idx >> 3];
    if (flag != 0) {
        *p |= (u8)mask;
    } else {
        *p &= (u8)~mask;
    }
}

int CtrlObjectParam_GetCollepediaFlag(unsigned int idx) {
    if (idx >= 0x140) return 0;
    const u8* bitmap = spCtrlObjectParamWork->mCollepediaBits;
    return (bitmap[idx >> 3] >> (idx & 7)) & 1;
}

cf::CtrlObjectParamEntry* CtrlObjectParam_GetCharEntry(u16 idx) {
    return &spCtrlObjectParamWork->entries[idx];
}

cf::CtrlObjectParamSlots* CtrlObjectParam_GetSlotTableBase() {
    return partySlots();
}

QuestRouteCells* CtrlObjectParam_GetQuestRoutes(int idx) {
    return spCtrlObjectParamWork->mQuestRoutes[idx].mBytes;
}

void CtrlObjectParam_SetLastTalkNpc(unsigned long val) {
    spCtrlObjectParamWork->mLastTalkNpc = val;
}

u32 CtrlObjectParam_GetLastTalkNpc() {
    return spCtrlObjectParamWork->mLastTalkNpc;
}

unsigned long CtrlObjectParam_GetActiveQuest() {
    return spCtrlObjectParamWork->mActiveQuest;
}

void CtrlObjectParam_SetActiveQuest(unsigned short value) {
    spCtrlObjectParamWork->mActiveQuest = value;
}

// Copies the stats of a character to another one, which keeps its own battle state.
// (name-guess)
void CtrlObjectParam_CopyCharRow(u32 rowA, u32 rowB) {
    u8 level = getBdatStringColumnValue(CBdat::getFP("BTL_pclist"), "lv", rowB).b;
    cf::CtrlObjectParamEntry* entryA =
        &spCtrlObjectParamWork->entries[(u16)rowA];
    entryA->setTableLevel(level);
    cf::CtrlObjectParamEntry* entryB =
        &spCtrlObjectParamWork->entries[(u16)rowB];
    // Keep entryB's battle state across the param copy.
    cf::CBattleState state = entryB->mParam;
    CActorParam_copyAll(&entryB->mParam, &entryA->mParam);
    static_cast<cf::CBattleState&>(entryB->mParam) = state;
}

// Rebuilds a character from the bdat tables: level, stats, gauges, equipment and arts. A
// nonzero `arg2` skips the first part and only sets the arts up again.
void cf::CtrlObjectParamEntry::refreshCharEntry(u32 arg2) {
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    mStatusTable.mCharaId = mCharaId;
    if (arg2 == 0) {
        BdatHeader* bdat = ::cf::CfBdat::spBtlPcListFileData;
        int result = mParam.getLevel();
        if (result > 0) {
            mObjParam.CObjectParam_setObjectName(getBdatStringColumnValue(bdat, "name", mCharaId).str);
            mParam.setChestHeight(
                (f32)(u32)getBdatStringColumnValue(bdat, "chest_height", mCharaId).b / 100.0f);
            mParam.setDownGaugeMax(1);
            mParam.setFaintGaugeMax(1);
            mParam.setDownTime(4.0f);
            mParam.setFaintTime(4.0f);
            mParam.setAttackAngle(
                2.0f * (ml::pi / 3.0f));
            mParam.setIconType(getBdatStringColumnValue(bdat, "icon_type", mCharaId).b);
            *mParam.getElemTolDir() |= 7;
            int rowType = mCharaId;
            if (rowType == 4) {
                if (getRowColumnByte() == 1) rowType = 12;
            }
            cf::CActorParam* view =
                &mParam;
            view->mTpAtk = getBdatStringColumnValue(bdat, "tp_atk", rowType).b;
            view->mTpArts = getBdatStringColumnValue(bdat, "tp_arts", rowType).b;
            view->mTpAtkDmg = getBdatStringColumnValue(bdat, "tp_atkdmg", rowType).b;
            view->mTpArtsDmg = getBdatStringColumnValue(bdat, "tp_artsdmg", rowType).b;
            view->mTension.setThresholds(getBdatStringColumnValue(bdat, "ts_low", mCharaId).b, getBdatStringColumnValue(bdat, "ts_nrm", mCharaId).b, getBdatStringColumnValue(bdat, "ts_high", mCharaId).b);
            view->mTension.resetToMid();
            if (getBdatStringColumnValue(bdat, "guest", mCharaId).b != 0) view->mNamed = 1;
            mParam.dispatchItemLoad(3);
        } else {
            mObjParam.CObjectParam_setObjectName(getBdatStringColumnValue(bdat, "name", mCharaId).str);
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
            // Arts-stat record init (column offsets mirror CtrlObjectParam_RampEntryArtsLevel).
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
            *mParam.getElemTolDir() |= 7;
            int rowType = mCharaId;
            if (rowType == 4) {
                if (getRowColumnByte() == 1) rowType = 12;
            }
            cf::CActorParam* view =
                &mParam;
            view->mTpAtk = getBdatStringColumnValue(bdat, "tp_atk", rowType).b;
            view->mTpArts = getBdatStringColumnValue(bdat, "tp_arts", rowType).b;
            view->mTpAtkDmg = getBdatStringColumnValue(bdat, "tp_atkdmg", rowType).b;
            view->mTpArtsDmg = getBdatStringColumnValue(bdat, "tp_artsdmg", rowType).b;
            view->mTension.setThresholds(getBdatStringColumnValue(bdat, "ts_low", mCharaId).b, getBdatStringColumnValue(bdat, "ts_nrm", mCharaId).b, getBdatStringColumnValue(bdat, "ts_high", mCharaId).b);
            view->mTension.resetToMid();
            if (getBdatStringColumnValue(bdat, "guest", mCharaId).b != 0) view->mNamed = 1;
            setTableLevel(record->level);
        }
        // Re-arm the arts list and refresh the actor param.
        rebuildArtsSet();
        initArtsSlotSet();
        reapplyArtsSet();
        if (actor != 0) {
            syncParamFromActor();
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
    if (actor != 0) {
        actor->revive(0);
        actor->clearRecasts();
        actor->clearTimedStatuses();
    } else {
        this->mParam.revive(0);
        this->mParam.clearRecasts();
        this->mParam.clearTimedStatuses();
    }
    syncParamFromActorEx(1);
    this->mParam.setTensionLevel(2);
    CTensionGauge* gauge = this->mParam.getTensionGauge();
    s32 x = (s32)(gauge->mScale * (f32)(u32)gauge->mThresholds[gauge->mLevel]);
    this->mParam.setTensionValue(x / 2);
    if (actor != 0) {
        syncParamFromActor();
    }
}

CTensionGauge* cf::CActorParam::getTensionGauge() {
    return &this->mTension;
}

// Rebuild the arts set from the weapon: slot the learned arts of the weapon
// type's row, fill every slotted record from its pc_arts row, keep the running
// values of arts that stay slotted, and refresh the live actor.
void cf::CtrlObjectParamEntry::rebuildArtsSet() {
    u16 weaponRow = mItemIds[5];
    if (weaponRow == 0) {
        return;
    }
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    // The live arts, kept for the cooldowns restored at the end.
    cf::CArtsSet old;
    if (actor != 0) {
        old = *actor->getArtsSet();
    }
    mParam.getArtsSet()->reset();
    mParam.getArtsSet()->unk2 = weaponRow;

    // Slot the learned arts of the weapon type's row.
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
        if (mCharaId == 1) {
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
        learnArtsSlots();
    }

    // Fill each slotted art's record from its pc_arts row.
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
                arts->mFlags |= 0x40000000;
                if (arts->mArtsType == 1) {
                    arts->mFlags |= 0x80000000;
                }
            }
        }
    }

    // Carry the running values over to the arts that stay slotted.
    if (actor != 0) {
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                cf::CArtsParam* arts = mParam.getArtsSet()->getArtsParamRC2(0, i);
                cf::CArtsParam* prev = old.getArtsParamRC2(0, j);
                if (arts->mArtsId == prev->mArtsId) {
                    arts->mRecastLeft = prev->mRecastLeft;
                }
            }
        }
        syncParamFromActor();
    }
}

// Fills the action ids of the arts set and the auto attacks from the bdat columns of the
// character.
void cf::CtrlObjectParamEntry::initArtsSlotSet() {
    u16 artsKey = mItemIds[5];
    mParam.getAttackSet()->resetAttackSetArts();
    if (artsKey == 0) {
        BdatHeader* bdat = ::cf::CfBdat::spBtlPcListFileData;
        BdatValue c1 = getBdatStringColumnValue(bdat, "atk1", mCharaId);
        cf::CAttackSet* data = mParam.getAttackSet();
        data->setArtsId(0, c1.b);
        BdatValue c2 = getBdatStringColumnValue(bdat, "atk2", mCharaId);
        data = mParam.getAttackSet();
        data->setArtsId(1, c2.b);
        BdatValue c3 = getBdatStringColumnValue(bdat, "atk3", mCharaId);
        data = mParam.getAttackSet();
        data->setArtsId(2, c3.b);
        data = mParam.getAttackSet();
        data->setArtsId(3, 0);
        data = mParam.getAttackSet();
        data->setArtsId(4, 0);
        data = mParam.getAttackSet();
        data->setArtsId(5, 0);
    } else {
        BdatHeader* bdat = ::cf::CfBdat::spItmWpnListFileData;
        for (int loop = 0; loop < 6; loop++) {
            if (loop >= 3) {
                mParam.getAttackSet()->setArtsId(loop, 0);
            } else {
                char col[8] = "atk?";
                col[3] = (loop + 1) % 10 + '0';
                mParam.getAttackSet()->setArtsId(loop, getBdatStringColumnValue(bdat, col, artsKey).b);
            }
        }
        BdatHeader* fp = CBdat::getInstance()->getFP("pc_atk");
        for (int i = 0; i < 6; i++) {
            int slot = mParam.getAttackSet()->getArtsId(i);
            cf::CAttackParam* atk = mParam.getAttackSet()->getAtkParam(i);
            if (slot == 0) {
                atk->clearArtsRecord();
            } else {
                atk->mName = getBdatStringColumnValue(fp, "name", slot).asStr();
                atk->mFlags = getBdatStringColumnValue(fp, "flag", slot).h;
                atk->mCast = 0.0f;
                atk->mRecast = 0.0f;
                atk->mDex = (s16)(s8)getBdatStringColumnValue(fp, "dex", slot).b;
                atk->mRate[0] = getBdatStringColumnValue(fp, "rate", slot).b;
                atk->mRate[1] = 0;
                atk->mElem = 0;
                atk->mArtsType = 0;
                atk->mAtkType = 0;
                atk->mDmgType = 1;
                atk->mDmgTime = 1;
                atk->mHate = 0;
                atk->mKbType = 0;
                atk->mKbLevel = 0;
                atk->mTargetType = 1;
                atk->mRangeType = 0;
                f32 v = *mParam.getAttackAngle();
                atk->mRangeVal = (s16)(v * ml::rad2deg);
                u8 action = getBdatStringColumnValue(fp, "act_idx", slot).b;
                atk->mActIdx = action;
                atk->mIdx = action;
                if (equip.stats[5].flag & 8) atk->mFlags |= 0x2000000;
                if (equip.stats[5].flag & 7) atk->mFlags |= 0x1000000;
            }
        }
        cf::CfObjectActor* actor = findPcByDataId(mCharaId);
        if (actor != 0) {
            syncParamFromActor();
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

// Sets the stats of level 1 from the bdat row of the character, then raises them step by step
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
    if (actor != 0) {
        syncParamFromActorEx(0);
    }
    u16 count = stats->level;
    if (count < val) {
        while (count < val) {
            raiseLevelBy(1);
            if (actor != 0) {
                syncParamFromActor();
            }
            count++;
            learnArtsSlots();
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
    cf::CActorStats* param;
    u32 value = valueArg;
    const char* const* pCol;
    BdatHeader* statBdat;
    int i;
    param = mParam.getTableStats();
    if (param->level == value) return;
    if (value > 99) return;
    // Loop-invariant handles/constants stay live across
    // getBdatStringColumnValue/__cvt_fp2unsigned calls. The u32->f32
    // conversions below are real (f32) casts; MWCC emits its own TU-local
    // conversion doubles and converts the float result back with
    // __cvt_fp2unsigned.
    pCol = sCtrlObjParamStatNames;
    statBdat = static_cast<BdatHeader*>(::cf::CfBdat::spBtlPcListFileData);
    i = 0;
    do {
        BdatValue colRaw = getBdatStringColumnValue(statBdat, pCol[i], mCharaId);
        u32 colByte = colRaw.h;
        u32 current = 0;
        if (i == 0) current = (u32)param->maxHp;
        else if (i == 1) current = param->str;
        else if (i == 2) current = param->agi;
        else if (i == 3) current = param->eth;
        u32 diff = colByte - current;
        u32 newVal = (u32)((f32)current +
                           ((25.0f + 120.0f * (f32)diff / (120.0f - (f32)value)) / 50.0f));
        u32 delta = newVal - current;
        if (i == 0) param->maxHp += delta;
        else if (i == 1) param->str += (s16)delta;
        else if (i == 2) param->agi += (s16)delta;
        else if (i == 3) param->eth += (s16)delta;
        ++i;
    } while ((u32)i < 4);
    param->level = value;
    cf::CActorStats* other = mParam.getCurrentStats();
    *other = *param;
}

void cf::CtrlObjectParamEntry::raiseLevelBy(int amount) {
    cf::CActorStats* view = mParam.getTableStats();
    u16 target = (u16)(view->level + amount);
    while (amount != 0 && view->level < target && view->level < 0x63) {
        // one level per iteration; growStatsTo updates view->mCharaId
        growStatsTo((u16)(view->level + 1));
    }
    updateWeaponPower(this);
}

void cf::CtrlObjectParamEntry::syncParamFromActor() {
    cf::CActorParam* obj = findPcByDataId(mCharaId);
    if (obj != 0) {
        cf::CActorParam* value = obj->getActorParam();
        CActorParam_copyAll(value, &mParam);
    }
}

cf::CActorParam* cf::CActorParam::getActorParam() { return this; }

// Takes the parameters over from the live actor, or sets the stored ones up when there is
// none.
void cf::CtrlObjectParamEntry::syncParamFromActorEx(u32 arg2) {
    cf::CActorParam* actor = findPcByDataId(mCharaId);
    if (actor != 0) {
        actor->updateTick(arg2, 0.0f);
        cf::CActorParam* value = actor->getActorParam();
        CActorParam_copyAll(&mParam, value);
    } else {
        mParam.updateStats(this);
    }
}

// Learns every art whose level is reached and puts it into the first free palette slot.
// Returns nonzero when one was learned.
int cf::CtrlObjectParamEntry::learnArtsSlots() {
    cf::CtrlObjectParamArtsState* slotRow;
    cf::CtrlObjectParamArtsRow* row;
    bool learnFlag = false;
    if (mCharaId == 3) {
        if (cf::CfGameManager::getStoryProgress() >= 0x1D) {   // retail cmpli
            return 0;
        }
    }
    cf::CfObjectActor* actor1 = findPcByDataId(mCharaId);
    syncParamFromActorEx(0);
    BdatHeader* fp = CBdat::getInstance()->getFP("pc_arts");
    BdatHeader* itemBdat = ::cf::CfBdat::spItmWpnListFileData;
    u16 rowKey = mItemIds[5];
    u8 rowIdx = getBdatStringColumnValue(itemBdat, "wpn_type", rowKey).b;
    row = &artsTable.rows[rowIdx];
    for (int gridRow = 0; gridRow < 3; gridRow++) {
        for (int gridCol = 0; gridCol < 8; gridCol++) {
            char col[8] = "arts??";
            col[4] = gridRow + '1';
            col[5] = gridCol + '1';
            int artsId = getBdatStringColumnValue(itemBdat, col, rowKey).b;
            if (artsId == 0) continue;
            u8 col2 = getBdatStringColumnValue(fp, "idx", artsId).b;
            slotRow = row->getArts(col2);
            if (mCharaId == 8 && gridRow == 2) {
                u16 level = CItem_getNameIdFromFam(mItemIds[4]);
                BdatHeader* armorBdat = ::cf::CfBdat::spItmEquipListFileData;
                if (level != 0) {
                    artsId = artsId + getBdatStringColumnValue(armorBdat, "arm_type", level).b - 4;
                    if (slotRow->mLevel != 0) {
                        row->palette[2][0] = artsId;
                        row->dirty = 1;
                    }
                } else {
                    row->palette[2][0] = artsId;
                    row->dirty = 1;
                }
            }
            if (slotRow->mLevel != 0) continue;
            int getType = getBdatStringColumnValue(fp, "get_type", artsId).b;
            u32 reqLevel = getBdatStringColumnValue(fp, "get_lv", artsId).b;
            if (getType != 1) continue;
            if (mParam.getBaseLevel() < reqLevel) continue;
            slotRow->mLevel = 1;
            // Palette slots in the order they are filled: talent row, then the others.
            int slotB[8] = {3, 4, 2, 5, 1, 6, 0, 7};
            int slotA[8] = {0, 1, 2, 3, 4, 5, 6, 7};
            learnFlag = true;
            for (int k = 0; k < 8; k++) {
                int sel = 0;
                if (gridRow == 2) sel = 2;
                int off = (gridRow == 2) ? slotA[k] : slotB[k];
                if (mCharaId == 1) sel = gridRow;
                if (row->palette[sel][off] == 0) {
                    row->palette[sel][off] = artsId;
                    row->dirty = 1;
                    mParam.getArtsSet()->getArtsParamRC2(sel, off)->mLearnState = slotRow;
                    mParam.getArtsSet()->setArtsSlotRC(artsId, sel, off);
                    break;
                }
            }
            cf::CHelpManager::sInstance->mLearnedArts = 1;
        }
    }
    if (actor1 != 0) {
        actor1->loadArtsSet();
    }
    return learnFlag;
}

u32 cf::CActorParam::getBaseLevel() {
    return this->mTableStats.level;
}

void cf::CActorParam::loadArtsSet() {}

// Learns one art and puts it into the first free palette slot.
void cf::CtrlObjectParamEntry::claimArtsSlotRow(int arg2) {
    cf::CtrlObjectParamArtsRow* rows;
    if (arg2 == 0) return;
    cf::CActorParam* actor = findPcByDataId(mCharaId);
    syncParamFromActorEx(0);
    u16 rowKey = mItemIds[5];
    rows = artsTable.rows;
    BdatHeader* fp = CBdat::getInstance()->getFP("pc_arts");
    BdatValue v = getBdatStringColumnValue(
        ::cf::CfBdat::spItmWpnListFileData, "wpn_type", rowKey);
    int rowIdx = v.b;
    getBdatStringColumnValue(fp, "pc", arg2);
    BdatValue v3 = getBdatStringColumnValue(fp, "idx", arg2);
    int col = v3.b;
    if (rows[rowIdx].arts[col].mLevel != 0) return;

    // Character 1 has a second palette for its arts from number 8 on.
    int found = 0;
    int i = 0;
    rows[rowIdx].arts[col].mLevel = 1;
    int order[8] = {3, 4, 2, 5, 1, 6, 0, 7};
    for (; i < 8; i++) {
        int flag = (mCharaId == 1 && col > 7) ? 1 : 0;
        int elem = order[i];
        u8* slot = &rows[rowIdx].palette[flag][elem];
        if (*slot == 0) {
            rows[rowIdx].palette[flag][order[i]] = (u8)arg2;
            rows[rowIdx].dirty = 1;
            found = 1;
            break;
        }
    }
    if (!found && arg2 == 0x76) {
        rows[rowIdx].palette[0][7] = (u8)arg2;
        rows[rowIdx].dirty = 1;
    }
    rebuildArtsSet();
    if (actor != 0) {
        syncParamFromActor();
        actor->loadArtsSet();
    }
    cf::CHelpManager::sInstance->mLearnedArts = 1;
}


// Percentages for the experience (`outA`) and AP (`outB`) a character gets: 100, 25 more with
// `flag`, plus skills (0x86 and 0x8D always, 0x87 by day, 0x88 at night) and status 0xB7/0xB8.
void CtrlObjectParam_GetExpApRates(u32 rowIndex, int* outA, int* outB,
                              int unkArg4, int unkArg5, int flag) {
    cf::CActorParamStatusTable* lookup = &spCtrlObjectParamWork->entries[(u16)rowIndex].mStatusTable;
    *outB = 100;
    *outA = 100;
    if (flag != 0) {
        *outA = 125;
        *outB += 25;
    }
    if (lookup->TestBit(0x86)) {
        *outA += lookup->SumValues(0x86);
    }
    if (lookup->TestBit(0x8D)) {
        *outB += lookup->SumValues(0x8D);
    }
    u32 gameState = cf::CfGameManager::getTimeOfDay();
    if (lookup->TestBit(0x87) && gameState != 4) {
        *outA += lookup->SumValues(0x87);
    }
    if (lookup->TestBit(0x88) && gameState == 4) {
        *outA += lookup->SumValues(0x88);
    }
    // Battle-state status table of the row's CActorParam (its CBattleState
    // base at mParam+8).
    cf::CtrlObjectParamEntry* entry = &spCtrlObjectParamWork->entries[(u16)rowIndex];
    if (entry->mParam.isStatusActive(0xB7)) {
        cf::CBattleStateEntry* status = entry->mParam.findStatusEntry(0xB7);
        *outA += status->mValue;
    }
    if (entry->mParam.isStatusActive(0xB8)) {
        cf::CBattleStateEntry* status = entry->mParam.findStatusEntry(0xB8);
        *outB += status->mValue;
    }
}

// Average arts level of the battle members.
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
void CtrlObjectParam_GetSpRates(int charId, int* outShare, int* outSp,
                              int targetLevel, int flag) {
    int tmpIndex;
    int tmpType;
    int locked = isSkillLocked();
    if (locked) {
        *outShare = 0;
        *outSp = 0;
        return;
    }
    *outShare = 0;
    int found = partySlots()->findTypeIndex(charId, &tmpType, &tmpIndex);
    if (tmpType == 1) {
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
    if (flag != 0) {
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
    int tmpIndex;
    int tmpType;
    cf::CActorParamStatusTable* skills;
    u32 level = mParam.getLevel();
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    if (actor != 0) {
        actor->getLevel();
    }
    expRate = 0;
    apRate = 0;
    CtrlObjectParam_GetExpApRates(mCharaId, &expRate, &apRate, (int)level, enemyLevel, bonus);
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
    partySlots()->findTypeIndex(mCharaId, &tmpType, &tmpIndex);
    int expShare = (tmpType == 1) ? 100 : 90;
    int apShare = expShare;
    skills = &spCtrlObjectParamWork->entries[mCharaId].mStatusTable;
    if (skills->TestBit(0x8B)) expShare = 100;
    if (skills->TestBit(0x8E)) apShare = 100;
    *exp = *exp * expShare / 100;
    *ap = *ap * apShare / 100;
    spBase = 10;
    spShare = 0;
    if (noSp == 0) {
        CtrlObjectParam_GetSpRates(mCharaId, &spShare, &spBase, enemyLevel, bonus);
        *sp = (s32)((f32)(s32)(spBase * spShare) / 100.0f);
        if (*exp == 0 && *ap == 0) {
            *sp = 0;
        }
    } else {
        *sp = 0;
    }
}

// One level-up, when there is enough experience for it: keeps the rest and gives a link point.
static bool levelUpIfDue(cf::CtrlObjectParamEntry* self) { // name-guess
    BdatHeader* bdat = ::cf::CfBdat::spBtlGrowListFileData;
    u32 next = self->mParam.getBaseLevel() + 1;
    int missing;
    if (next > 99) {
        missing = 1;
    } else {
        missing = getBdatStringColumnValue(bdat, "level_exp", next).w;
        missing -= self->mParam.getExp();
    }
    if (missing <= 0) {
        self->raiseLevelBy(1);
        self->mParam.addPastExp(missing + self->mParam.getExp());
        self->addLinkPoints(1);
        self->mParam.setExp(-missing);
        return true;
    }
    return false;
}

// Adds experience, AP and SP, and does the level-ups and the learning that follow.
void cf::CtrlObjectParamEntry::gainExpApSp(u32 exp, u32 ap, u32 sp) {
    if (mCharaId == 3) {
        if (cf::CfGameManager::getStoryProgress() >= 0x1D) return;
    }
    // Party members are CfObjectPc, which overrides the exp gain. (A call through CActorParam would
    // leave a copy of its inline body in this object; retail has none.)
    cf::CfObjectPc* actor = static_cast<cf::CfObjectPc*>(findPcByDataId(mCharaId));
    if (actor != 0) {
        actor->gainExpApSp(exp, ap, sp);
        return;
    }
    mParam.addExp(exp);
    mParam.addAp(ap);
    mStatusTable.AddRowSp(mStatusTable.mActiveSlot, sp);
    bool levelled = false;
    while (levelUpIfDue(this)) {
        levelled = true;
    }
    if (levelled) {
        learnArtsSlots();
    }
    if (sp != 0) {
        reapplyArtsSet();
    }
}



void cf::CActorParam::addExp(u32 addend) {
    u32 cap = 0x05F60000 - 7937;
    u32 val = mExp + addend;
    mExp = val;
    if (val > cap) {
        mExp = cap;
    }
}

void cf::CActorParam::addAp(u32 addend) {
    u32 cap = 0x05F60000 - 7937;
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
            if (cf::CfGameManager::isCharJoined(mCharaId) == 0) return;
        }
        if (mCharaId == 3) {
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
    // Party members only; character 3 until story progress 0x1D.
    u16 type = mCharaId;
    if (type >= 9 || points == 0) return;
    if (!isPartyMember(type)) {
        if (cf::CfGameManager::isCharJoined(type) == 0) return;
    }
    if (mCharaId == 3) {
        if (cf::CfGameManager::getStoryProgress() >= 0x1D) return;
    }
    mStatusTable.addLinkPoints(points);
}

void cf::CtrlObjectParamEntry::setLinkPoints(u32 arg2) {
    u16 type = mCharaId;
    if (type >= 9 || arg2 == 0) return;
    if (!isPartyMember(type)) {
        if (cf::CfGameManager::isCharJoined(type) == 0) return;
    }
    if (mCharaId == 3) {
        if (cf::CfGameManager::getStoryProgress() >= 0x1D) return;
    }
    mStatusTable.setLinkPoints(arg2);
}

u32 cf::CActorParam::getExp() {
    return this->mExp;
}

void cf::CActorParam::addPastExp(u32 addend) {
    u32 cap = 0x05F60000 - 7937;
    u32 val = mUsedExp + addend;
    mUsedExp = val;
    if (val > cap) {
        mUsedExp = cap;
    }
}

void cf::CActorParam::setExp(u32 val) {
    mExp = val;
}

// Copy the skill chart into character `type`'s entry and restamp that copy's
// character row key.
inline void cf::CtrlObjectParamEntry::mirrorChart(int type) {
    cf::CtrlObjectParamEntry* other = &spCtrlObjectParamWork->entries[type];
    other->mStatusTable.DeepCopy(&mStatusTable);
    other->mStatusTable.mCharaId = type;
}

// Spends the SP of the selected skill tree: learns each skill of the tree whose cost
// ("point_PP" x 100) is reached, and starts over. Then sets the arts up again when anything changed.
int cf::CtrlObjectParamEntry::reapplyArtsSet() {
    int learned = 0;
    if (mCharaId >= 9) return 0;
    if (mCharaId == 3 && cf::CfGameManager::getStoryProgress() >= 0x1D) return 0;

    int points = mStatusTable.mRowSp[mStatusTable.mActiveSlot];
    int row = mStatusTable.mActiveSlot;
    BdatHeader* table = ::cf::CfBdat::spBtlPsvSkillFileData;
    for (int g = 0; g < 11; g++) {
        for (int s = 0; s < 5; s++) {
            CPcKizunaSlot* group = &mStatusTable.slots[g];
            if (group->entries[s + 1].word == 0 && row == g) {
                int idx = s + row * 5 + (mCharaId - 1) * 25 + 1;
                int cost = getBdatStringColumnValue(table, "point_PP", idx).b * 100;
                if (cost <= points) {
                    mStatusTable.AddRowSp(mStatusTable.mActiveSlot, -cost);
                    mStatusTable.KizunagramStoreTotalEntry(row, s + 1, idx);
                    reapplyArtsSet();
                    points = mStatusTable.mRowSp[mStatusTable.mActiveSlot];
                    learned = 1;
                }
                break;
            } else if (group->entries[s + 1].word != 0 && group->entries[s + 1].field04 == 0) {
                mStatusTable.KizunagramStoreChartEntry(g, s + 1, group->entries[s + 1].word);
            }
        }
    }
    if (mStatusTable.slots[mStatusTable.mActiveSlot].entries[0].field04 == 0 || learned != 0) {
        mStatusTable.KizunagramRebuildSlotList();
    }
    // Characters 3 and 8 share one chart.
    if (mCharaId == 3) {
        mirrorChart(8);
    }
    if (mCharaId == 8) {
        mirrorChart(3);
    }
    SysWinLog_SweepSlotPressure();
    return learned;
}

// Puts the skill of a gem or an armour into the table: next to the same one when they add up,
// else into a free place.

void CtrlObjectParam_WriteArtsSlotIn(cf::CBattleStateGemTable* table,
                              CItemRec* srcRow, int value) {
    u32 type = srcRow->mSlot.mId;
    if (type == 0) return;
    const BdatHeader* bdat = ::cf::CfBdat::spBtlSkillListFileData;
    u16 id = getBdatStringColumnValue(bdat, "rvs_status", type).h;
    int v2 = getBdatStringColumnValue(bdat, "atr_type", type).b;
    u16 cap = getBdatStringColumnValue(bdat, "max", type).h;
    int v4 = getBdatStringColumnValue(bdat, "val_type", type).b;
    u8 v5 = getBdatStringColumnValue(bdat, "accum", type).b;
    u8 v6 = getBdatStringColumnValue(bdat, "attach", type).b;
    getBdatStringColumnValue(bdat, "name", type);
    if (v2 == 0) return;

    int i;
    for (i = 0; i < 8; i++) {
        cf::CBattleStateGem* s = &table->entries[i];
        if (id == s->mStatusId && (v6 == 0 || (value == s->flag && v5 != 0))) {
            break;
        }
    }
    if (i == 8) {
        for (i = 0; i < 8; i++) {
            if (table->entries[i].mSkill == 0) break;
        }
    }

    cf::CBattleStateGem* slot = &table->entries[i];
    slot->mSkill = (u16)type;
    slot->mAttrType = v2;
    slot->mStatusId = id;
    slot->flag = value;
    slot->srcFlag = srcRow->mSlot.mEnabled != 0;
    slot->mMax = cap;
    slot->mRate = (u16)(slot->mRate + srcRow->mWord.mRate);
    if (v4 == 0) {
        s32 sum = slot->mValue + (s16)srcRow->mWord.mValue;
        slot->mValue = (sum > cap) ? cap : sum;
    } else {
        s32 sum = slot->mValue2 + (s16)srcRow->mWord.mValue;
        slot->mValue2 = (sum > cap) ? cap : sum;
    }
}

void cf::CtrlObjectParamEntry::recollectArtsRows() {
    cf::CBattleStateGemTable table;
    memset(&table, 0, sizeof(table));
    CItemData* item = equip.getItem(5);
    if (item != 0) {
        int i = 0;
        while (i < CItem_initItemImplInstances(item)->getSlotNum(item)) {
            CItemRec* srcRow = CItem_initItemImplInstances(item)->getSlotGem(item, i);
            if (srcRow != 0) {
                CtrlObjectParam_WriteArtsSlotIn(&table, srcRow, 1);
            }
            ++i;
        }
    }
    for (int i = 0; i < 5; ++i) {
        CItemData* item2 = equip.getItem(i);
        if (item2 != 0) {
            CItemRec* srcRow = CItem_initItemImplInstances(item2)->getSlotGem(item2, 0);
            if (srcRow != 0) {
                CtrlObjectParam_WriteArtsSlotIn(&table, srcRow, 0);
            }
        }
    }
    static_cast<cf::CBattleState*>(&mParam)->setGemTable(table.entries);
    cf::CfObjectActor* actor = findPcByDataId(mCharaId);
    if (actor != 0) {
        actor->setGemTable(table.entries);
    }
}

u32 cf::CtrlObjectParamEntry::getCurrentRowKey() {
    return equip.stats[5].wpnType;
}

int cf::CtrlObjectParamEntry::getRowColumnByte() {
    // wpn_type column of the equipped weapon's row. The value is a named local: where this is
    // inlined (refreshCharEntry) it sits at the frame bottom, below the nested column reads.
    BdatValue type = getBdatStringColumnValue(::cf::CfBdat::spItmWpnListFileData, "wpn_type", mItemIds[5]);
    return type.b;
}

void CtrlObjectParam_RefreshAllEquipImpls() {
    CItemData* inst;
    int j;
    cf::CtrlObjectParamEntry* vp;
    for (u32 row = 1; row <= 13; ++row) {
        u8* p = reinterpret_cast<u8*>(spCtrlObjectParamWork);
        p += (u16)row * 0x3DD4;
        vp = reinterpret_cast<cf::CtrlObjectParamEntry*>(p + 0x41F0);
        for (j = 0; j <= 5; ++j) {
            s16& slot = vp->equip.items[0];
            inst = 0;
            if (slot > -1) {
                inst = CItem_kindPtr(
                    getSlotCategory(j),
                    vp->equip.items[0]);
            }
            if (inst != 0) {
                CItem_initItemImplInstances(inst)->clearSlotGems(inst);
            }
            vp = reinterpret_cast<cf::CtrlObjectParamEntry*>(
                reinterpret_cast<char*>(vp) + 2);
        }
    }
}

u32 CtrlObjectParam_FindCharByItemInst(CItemData* arg) {
    cf::CtrlObjectParamWork* work = spCtrlObjectParamWork;
    if (arg != 0) {
        cf::CtrlObjectParamPartyIds* ids = work->getPartyIds();
        for (int i = 0; i < 9; ++i) {
            if (ids->getId(i) != 0) {
                cf::CtrlObjectParamEntry* row =
                    &spCtrlObjectParamWork->entries[(u16)ids->getId(i)];
                for (int j = 0; j <= 5; ++j) {
                    CItemData* inst = row->getEquipItem(j);
                    if (inst == arg) {
                        return ids->getId(i);
                    }
                }
            }
        }
    }
    return 0;
}

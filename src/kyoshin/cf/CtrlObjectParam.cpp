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

// Real item-impl vtable interface (CItem_initItemImplInstances itself is
// declared by kyoshin/cf/CfGameManager.hpp).
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"  // findObjB28ById result (CActorParam base)

#include "monolib/util/MemManager.hpp"       // mtl::MemManager (work-buffer alloc)

// Definition in cf/CItem.cpp; canonical declaration in kyoshin/cf/CItem.hpp.


#include <new>
#include <cstring>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"



// Entry init helper (defined below) -- called by CtrlObjectParam_CopyCharRow.




// CtrlObjectParam_AccumCharLevelRank (level/rank accumulator) -- defined later in this TU, called
// by CtrlObjectParam_AdjustPartyArtsLevel below.
void CtrlObjectParam_AccumCharLevelRank(u32 rowIndex, int* outA, int* outB,
                              int unkArg4, int unkArg5, int flag);

// CtrlObjectParam_AvgPartyArtsLevel (party-average level/rank) -- defined later in this TU, called
// by CtrlObjectParam_AdjustPartyArtsLevel below.
void CtrlObjectParam_AvgPartyArtsLevel(int charId, int* outLevel, int* outRank,
                              int targetLevel, int flag);

// CtrlObjectParam_ReapplyArtsSet (arts-set re-apply) -- defined later in this TU, called by
// CtrlObjectParam_ApplyArtsRankUp below.

// The party slot block inside the work buffer (work+0x1F98).
static inline cf::CtrlObjectParamSlots* partySlots() {
    return &spCtrlObjectParamWork->party;
}

// Membership test over a slot block's row ids (battle members, then reserve);
// fully unrolled wherever it is inlined.
static inline bool slotsContain(const cf::CtrlObjectParamSlots* slots, int value) {
    for (int i = 0; i < 3; ++i) {
        if (value == slots->ids.arr1[i]) return true;
    }
    for (int i = 0; i < 6; ++i) {
        if (value == slots->ids.arr2[i]) return true;
    }
    return false;
}

// Party-membership probe, inlined into ApplyArtsRankUp, RunPartyArtsFlow,
// BumpArtsCounter and WriteArtsCounter.
static inline bool isPartyMember(int type) {
    return slotsContain(partySlots(), type);
}

// CtrlObjectParam_ResetWorkBuffer is now cf::CtrlObjectParamWork::resetWorkBuffer().

void __ct__8009D604() {
    // Build the shared work buffer once (MEM1), then reset it; the buffer's
    // own constructor already ran one reset.
    if (spCtrlObjectParamWork == 0) {
        spCtrlObjectParamWork = new (mtl::MemManager::getHandleMEM1()) cf::CtrlObjectParamWork;
    }
    spCtrlObjectParamWork->resetWorkBuffer();
}

// name-guess: releases the shared work buffer built by __ct__8009D604.
void CtrlObjectParam_DestroyWork() {
    // Free the shared work-buffer pointer. The retail emits two
    // beq's on the same test (cmpwi r3,0; beq epi; beq epi) -- the dead
    // second branch. Only the &&-form on a LOCAL keeps both beq (the same
    // duplicate disjunct on the global folds to one); MWCC CSEs the local
    // test to one cmpwi + two beq (CKizunagram/btm_sec duplicated-test
    // family).
    cf::CtrlObjectParamWork* p = spCtrlObjectParamWork;
    if (p != 0 && p != 0) {
        ::operator delete(p);
        spCtrlObjectParamWork = 0;
    }
}

void cf::CtrlObjectParamEquipStats::init() {
    items[0] = -1;
    items[1] = -1;
    items[2] = -1;
    items[3] = -1;
    items[4] = -1;
    items[5] = -1;
    memset(stats, 0, sizeof(stats));
}

// Item category of an equip slot: armour slots 0-4 are categories 4-8, the
// weapon slot 5 is category 2.
static inline u32 getSlotCategory(u32 slot) { // name-guess
    return slot > 4 ? 2 : slot + 4;
}

CItemData* cf::CtrlObjectParamEquipStats::getItem(int idx) {
    const s16& slot = items[idx];
    CItemData* result = 0;
    if (slot > -1) {
        result = CItem_kindPtr(getSlotCategory(idx), items[idx]);
    }
    return result;
}

// Stats block for equip slot `index`.
cf::CtrlObjectParamArtsBlock* cf::CtrlObjectParamEquipStats::getStats(u32 index) {
    return &stats[index];
}

// -- cf::CtrlObjectParamEquipStats::refresh (us-8009e1cc) -------------------------------------------
// Equip-slot arts/status refresh: resolve the item instance for the slot
// (category = index+4, or 2 for index 5) and derive the arts id from the
// item's first word; without an item, fall back to the self u16 table. Then
// fill the 0x20-byte block at arr + index*0x20 + 0xC from the item bdat
// columns (+0x00..+0x61 for index 5, +0x48..+0x6F otherwise), or zero it.
void cf::CtrlObjectParamEquipStats::refresh(int index, cf::CtrlObjectParamEntry* entry) {
    cf::CtrlObjectParamArtsBlock* blk = &stats[index];
    CItemData* item = getItem(index);
    u32 artsId = 0;
    if (item != NULL) {
        artsId = item->mWord.mRow;
    } else if (entry->field_00 >= 9 && item == NULL) {
        if (index == 5) {
            artsId = entry->field_02[(u16)index];
        } else {
            artsId = CItem_getNameIdFromFam(entry->field_02[(u16)index]);
        }
    }
    if (artsId != 0) {
        if (index == 5) {
            BdatHeader* bdat = ::cf::CfBdat::spItmWpnListFileData;
            blk->field_1E = BdatValue::toU8(getBdatStringColumnValue(bdat, "flag", artsId));
            blk->field_00 = 0.01f * BdatValue::toU16(getBdatStringColumnValue(bdat, "hit_range_near", artsId));
            blk->field_04 = 0.01f * BdatValue::toU16(getBdatStringColumnValue(bdat, "hit_range_far", artsId));
            blk->field_0C = BdatValue::toS16(getBdatStringColumnValue(bdat, "dmg_low", artsId));
            blk->field_0E = BdatValue::toS16(getBdatStringColumnValue(bdat, "dmg_hi", artsId));
            blk->field_10 = BdatValue::toU8(getBdatStringColumnValue(bdat, "att_lev", artsId));
            blk->field_08 = 0.1f * BdatValue::toU8(getBdatStringColumnValue(bdat, "speed", artsId));
            blk->field_14 = BdatValue::toU8(getBdatStringColumnValue(bdat, "grd_rate", artsId));
            blk->field_16 = BdatValue::toU8(getBdatStringColumnValue(bdat, "arm_phy", artsId));
            blk->field_18 = BdatValue::toU8(getBdatStringColumnValue(bdat, "arm_eth", artsId));
            blk->field_1C = BdatValue::toU8(getBdatStringColumnValue(bdat, "wpn_type", artsId));
            blk->field_1D = BdatValue::toU8(getBdatStringColumnValue(bdat, "elem", artsId));
        } else {
            BdatHeader* bdat = ::cf::CfBdat::spItmEquipListFileData;
            blk->field_16 = BdatValue::toU8(getBdatStringColumnValue(bdat, "arm_phy", artsId));
            blk->field_18 = BdatValue::toU8(getBdatStringColumnValue(bdat, "arm_eth", artsId));
            blk->field_1A = BdatValue::toU8(getBdatStringColumnValue(bdat, "arm_type", artsId));
            blk->field_12 = BdatValue::toU8(getBdatStringColumnValue(bdat, "eva_rate", artsId));
        }
    } else {
        memset(blk, 0, 0x20);
    }
}

cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_getArtsDataBlock() {
    return &this->unk1650;
}

// Item BDAT column lookup for the record's family row (kyoshin/cf/CItem.cpp).

u32 cf::ItemImpl::getBdatValue(CItemData* item, const char* col) {
    return item->lookupBdatCol(col);
}


void cf::CtrlObjectParamEntry::removeEquipSlot(int index) {
    // Remove the equip-slot entry: resolve/clear the item, then resync owner state.
    CItemData* inst = equip.getItem(index);
    if (inst != 0) {
        CItem_initItemImplInstances(inst)->clear(inst);
    }
    this->equip.items[index] = -1;
    field_0E[index] = 0;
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
        u16 level = self->mParam.CActorParam_getArtsDataBlock()->field_00;
        if ((self->equip.stats[5].field_1E & 4) != 0) {
            self->equip.stats[5].field_0C = 1.4f * (level * getItemColumnU16(item, "dmg_low"));
            self->equip.stats[5].field_0E = 1.5f * (level * getItemColumnU16(item, "dmg_hi"));
            if (self->equip.stats[5].field_0C > 999) self->equip.stats[5].field_0C = 999;
            if (self->equip.stats[5].field_0E > 999) self->equip.stats[5].field_0E = 999;
        }
    }
}

void cf::CtrlObjectParamEntry::writeEquipSlot(int index, int value) {
    // Equip-slot write: store the item id at shortArr[index], then resolve
    // the item instance for the slot and derive the arts id from its first
    // word (extrwi 11,16 / srwi 20). The index-5 (arts) row additionally
    // copies the 0x49-stride arts row selected by the item/weapon bdat
    // column when the old and new row selectors differ.
    equip.items[index] = (s16)value;
    u16 oldSlot = field_02[index];
    if (value == -1) {
        field_0E[index] = 0;
        field_02[index] = 0;
    } else {
        CItemData* item = equip.getItem(index);
        if (item != NULL) {
            field_0E[index] = item->mWord.mRow;
            field_02[index] = item->mWord.mId;
        }
        if (index == 5 && field_00 == 1) {
            u32 newSlot = item->mWord.mId;
            BdatHeader* bdat = ::cf::CfBdat::spItmWpnListFileData;
            u8 oldType = BdatValue::toU8(getBdatStringColumnValue(bdat, "wpn_type", oldSlot));
            u8 newType = BdatValue::toU8(getBdatStringColumnValue(bdat, "wpn_type", newSlot));
            if (oldType != newType) {
                // Carry the first eight arts (state + palette slot) over to
                // the arts row of the new weapon type.
                for (s16 i = 0; i < 8; i++) {
                    artsRows[newType].arts[i] = artsRows[oldType].arts[i];
                    artsRows[newType].palette[0][i] = artsRows[oldType].palette[0][i];
                }
            }
        }
    }
    equip.refresh(index, this);
    if (index == 5 && value != -1) {
        updateWeaponPower(this);
    }
    recollectArtsRows();
    mParam.CActorParam_resetArtsStatus(
        this);
    if (gmGameFlags & (1 << 20)) {
        mParam.CActorParam_commitArtsStatus(1);
    } else {
        f32 v38 = mParam.CActorParam_getDamageScale();
        if (mParam.CActorParam_getHp() > v38) {
            mParam.CActorParam_setHp(
                mParam.CActorParam_getDamageScale());
        }
        static_cast<cf::CBattleState*>(&mParam)->CBattleState_setBattleParam(0x35);
    }
}

void cf::CActorParam::CActorParam_setHp(float val) {
    unk17E4.field_04 = val;
}

void cf::CtrlObjectParamEntry::refreshArtsStatus() {
    // Rebuild the arts rows (recollectArtsRows), then dispatch virtual
    // slots 0xA4 / 0xA8 through the CActorParam embedded at +0x17C.
    recollectArtsRows();
    mParam.CActorParam_resetArtsStatus(this);
    mParam.CActorParam_commitArtsStatus(1);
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
    if (field_00 == 8) {
        if (findObjB28ById(field_00) == 0) {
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
    field_02[index] = value;
}

u32 cf::CtrlObjectParamEntry::getSlotRes(u16 value) {
    // Read the equip-slot row id at index (u16)value; a 0xFFFF entry marks
    // an empty slot and resolves as item 0.
    u16 entry = field_02[value];
    u32 itemId = entry;
    if (entry == 0xFFFF) itemId = 0;
    if (itemId != 0)
        return bdatResolveItem(field_00, itemId, 0);
    return bdatPcPartsRes(field_00, (s16)itemId, (u16)(value + 1), 0);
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

// Slot-validity check: all 9 slot words (arr1 + arr2) must be in [0, 0xD].
// Retail keeps a 3-trip mtctr/bdnz loop with the three checks unrolled inside
// each trip (plus a dead +2 counter, part of the original loop update).
int cf::CtrlObjectParamSlots::validate() {
    int v;
    int flag;
    int ok = 1;
    for (int j = 0; j < 9;) {
        v = ids.arr1[(u32)j];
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
    // Move value to the head slot: probe the list, then swap the head entry
    // with value's current (type, index); when either lookup misses, just
    // store value at the head slot. The first probe's result is discarded.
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

int cf::CtrlObjectParamSlots::insertEntry(int value, int type, int index) {
    // Slot insertion: refuse when value is already in the block, then store
    // it at the requested (type, index) slot, or the first free slot of that
    // array when index is -1.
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

int cf::CtrlObjectParamSlots::insertValue(int value, int type) { return insertEntry(value, type, -1); }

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

// Zero the 0x64-byte block (work+0x1F98) and return 1. Straight-line
// stores: retail is one stb plus 24 stw with no loop and no memset call.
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
    // Reset the work buffer: zero the header/copy area, the two bitmaps and
    // the per-entry s16 fields, then re-run the per-slot and entry init and
    // refresh the event data table.
    memset(work, 0, 0x24);
    memset(&work->copyDst, 0, 0x24);
    memset(&work->field_48, 0, 8);
    memset(work->bitmap_1FFC, 0, sizeof(work->bitmap_1FFC));
    memset(work->bitmap_3866, 0, sizeof(work->bitmap_3866));
    for (int i = 0; i < 14; ++i) {
        // Row id, then the six equip slots' item ids and their s16 pairs.
        work->entries[i].field_00 = 0;
        for (int j = 0; j < 6; ++j) {
            work->entries[i].field_02[j] = 0;
            work->entries[i].field_0E[j] = 0;
        }
        for (int j = 0; j < 6; ++j) work->entries[i].equip.items[j] = -1;
        cf::CtrlObjectParamEntry* e = &work->entries[i];
        memset(e->equip.stats, 0, sizeof(e->equip.stats));
    }
    for (u32 i = 0; i < 0x3E8; ++i) {
        memset(work->slots_58[i].mBytes, 0, sizeof(work->slots_58[i].mBytes));
    }
    work->field_3A388 = 0;
    work->field_50 = 0;
    work->field_52 = 0;
    work->field_54 = 1;
    work->field_56 = 1;
    work->eventTable.init();
}

void CtrlObjectParam_ClearItemSlotsBitmap() {
    // Zero the 1000 8-byte entry slots at +0x58, then the 50000-bit
    // bitmap (0x186A bytes) at +0x1FFC.
    cf::CtrlObjectParamWork* work = spCtrlObjectParamWork;
    for (u32 i = 0; i < 0x3E8; ++i) {
        memset(work->slots_58[i].mBytes, 0, 8);
    }
    memset(work->bitmap_1FFC, 0, 0x186A);
}

char* func_8009EB2C(u16 arg1, u16 arg2, const char* srcStr) {
    // Save the current block to copyDst, then write the two ids and the
    // caller's name.
    cf::CtrlObjectParamWork* work =
        spCtrlObjectParamWork;
    work->copyDst = work->copy;
    work->copy.ids.field_02 = arg1;
    work->copy.ids.field_00 = arg2;
    return strncpy(work->copy.str, srcStr, 0x1f);
}

void CtrlObjectParam_SetItemBitFlag(unsigned int idx, int flag) {
    // Set (flag != 0) or clear (flag == 0) bit (idx & 7) of the 50000-bit
    // bitmap at work-buffer +0x1FFC.
    if (idx >= 50000) return;
    int mask = 1 << (idx & 7);
    u8* p = &spCtrlObjectParamWork->bitmap_1FFC[idx >> 3];
    if (flag != 0) {
        *p |= (u8)mask;
    } else {
        *p &= (u8)~mask;
    }
}

int CtrlObjectParam_GetItemBitFlag(unsigned int idx) {
    if (idx >= 50000) return 0;
    const u8* bitmap = spCtrlObjectParamWork->bitmap_1FFC;
    return (bitmap[idx >> 3] >> (idx & 7)) & 1;
}

void CtrlObjectParam_SetStateBitFlag(unsigned int idx, int flag) {
    // Set (flag != 0) or clear (flag == 0) bit (idx & 7) of the 320-bit
    // bitmap at work-buffer +0x3866.
    if (idx >= 0x140) return;
    int mask = 1 << (idx & 7);
    u8* p = &spCtrlObjectParamWork->bitmap_3866[idx >> 3];
    if (flag != 0) {
        *p |= (u8)mask;
    } else {
        *p &= (u8)~mask;
    }
}

int CtrlObjectParam_GetStateBitFlag(unsigned int idx) {
    // Flag-bit lookup: bit idx of the 320-bit bitmap at work-buffer +0x3866.
    if (idx >= 0x140) return 0;
    const u8* bitmap = spCtrlObjectParamWork->bitmap_3866;
    return (bitmap[idx >> 3] >> (idx & 7)) & 1;
}

cf::CtrlObjectParamEntry* CtrlObjectParam_GetCharEntry(u32 idx) {
    return &spCtrlObjectParamWork->entries[idx];
}

cf::CtrlObjectParamSlots* CtrlObjectParam_GetSlotTableBase() {
    return partySlots();
}

QuestRouteCells* CtrlObjectParam_GetItemSlotEntry(int idx) {
    return spCtrlObjectParamWork->slots_58[idx].mBytes;
}

void CtrlObjectParam_SetWorkTailValue(unsigned long val) {
    spCtrlObjectParamWork->field_3A388 = val;
}

u32 CtrlObjectParam_GetWorkTailValue() {
    return spCtrlObjectParamWork->field_3A388;
}

unsigned long CtrlObjectParam_GetWorkField50() {
    return spCtrlObjectParamWork->field_50;
}

void CtrlObjectParam_SetWorkField50(unsigned short value) {
    spCtrlObjectParamWork->field_50 = value;
}

// -- CtrlObjectParam_CopyCharRow (us-8009f6e0) ------------------------------
// name-guess: CtrlObjectParam_CopyCharRow (retail symbol is an unmangled
// placeholder; not a constructor - CBattleState's real ctor is separate).
// Character-row copy: ramp entryA's arts level from the bdat column, keep a
// copy of entryB's CBattleState base (its ctor memsets; the copy is the
// memberwise copy-construct, hence the dead __vt__ store), copy entryA's
// CActorParam over entryB's via CActorParam_copyAll, then assign the saved
// CBattleState back.
void CtrlObjectParam_CopyCharRow(u32 rowA, u32 rowB) {
    u8 level = BdatValue::toU8(getBdatStringColumnValue(getFP("BTL_pclist"), "lv", rowB));
    cf::CtrlObjectParamEntry* entryA =
        &spCtrlObjectParamWork->entries[(u16)rowA];
    entryA->rampArtsLevel(level);
    cf::CtrlObjectParamEntry* entryB =
        &spCtrlObjectParamWork->entries[(u16)rowB];
    // Keep entryB's battle state across the param copy.
    cf::CBattleState state = entryB->mParam;
    CActorParam_copyAll(&entryB->mParam, &entryA->mParam);
    static_cast<cf::CBattleState&>(entryB->mParam) = state;
}

// -- CtrlObjectParam_RefreshCharEntry (us-8009f974) -------------------------------------------
// Character-entry refresh: when arg2 is 0, snapshot the type id and run the
// init flow -- the arts-stat gate (slot 0x108) splits into the >0 branch
// (slot 0xD4 level write + 0x170/0x188/0x198/0x1A4/0x1BC arts-set refresh,
// slot 0xCC byte write, then the equip-slot/column block) and the <=0 branch
// (same refresh plus the slot 0x264 float write, then the arts-stat record
// init from the slot 0x20C result and CtrlObjectParam_RampEntryArtsLevel). Both branches finish
// with the 0x17A5..0x17A8 byte columns, the 0x34D4 row-sync helpers and the
// 0x176C flag. The shared tail re-arms the arts list (rebuildArtsSet,
// CtrlObjectParam_InitArtsSlotSet, CtrlObjectParam_ReapplyArtsSet) and refreshes the actor param.
void cf::CtrlObjectParamEntry::refreshCharEntry(u32 arg2) {
    cf::CfObjectActor* actor = findObjB28ById(field_00);
    mStatusTable.field_0x86C = field_00;
    if (arg2 == 0) {
        BdatHeader* bdat = ::cf::CfBdat::spBtlPcListFileData;
        int result = mParam.CActorParam_getActorLevel();
        if (result > 0) {
            u32 v86 = getBdatStringColumnValue(bdat, "name", field_00);
            mObjParam.CObjectParam_setObjectName(reinterpret_cast<const char*>(v86));
            u32 v8B = getBdatStringColumnValue(bdat, "chest_height", field_00);
            mParam.CActorParam_setStatScale(
                (f32)(u32)BdatValue::toU8(v8B) / 100.0f);
            mParam.CActorParam_setGaugeFlagA(1);
            mParam.CActorParam_setGaugeFlagB(1);
            mParam.CActorParam_setGaugeRateA(4.0f);
            mParam.CActorParam_setGaugeRateB(4.0f);
            mParam.CActorParam_setMoveRate(
                2.0f * (ml::pi / 3.0f));
            u32 v98 = getBdatStringColumnValue(bdat, "icon_type", field_00);
            mParam.CActorParam_setStatByte(BdatValue::toU8(v98));
            *mParam.CActorParam_getBattleHitFlags() |= 7;
            int rowType = field_00;
            if (rowType == 4) {
                u32 v = getBdatStringColumnValue(
                    ::cf::CfBdat::spItmWpnListFileData, "wpn_type", field_02[5]);
                if (BdatValue::toU8(v) == 1) rowType = 12;
            }
            cf::CActorParam* view =
                &mParam;
            u32 vA2 = getBdatStringColumnValue(bdat, "tp_atk", rowType);
            view->unk1629 = BdatValue::toU8(vA2);
            u32 vA9 = getBdatStringColumnValue(bdat, "tp_arts", rowType);
            view->unk162A = BdatValue::toU8(vA9);
            u32 vB1 = getBdatStringColumnValue(bdat, "tp_atkdmg", rowType);
            view->unk162B = BdatValue::toU8(vB1);
            u32 vBB = getBdatStringColumnValue(bdat, "tp_artsdmg", rowType);
            view->unk162C = BdatValue::toU8(vBB);
            u32 vC6 = getBdatStringColumnValue(bdat, "ts_high", field_00);
            u32 vCE = getBdatStringColumnValue(bdat, "ts_nrm", field_00);
            u32 vD5 = getBdatStringColumnValue(bdat, "ts_low", field_00);
            view->mTension.setThresholds(BdatValue::toU8(vD5), BdatValue::toU8(vCE), BdatValue::toU8(vC6));
            view->mTension.resetToMid();
            u32 vDC = getBdatStringColumnValue(bdat, "guest", field_00);
            if (BdatValue::toU8(vDC) != 0) view->unk15F0 = 1;
            mParam.dispatchItemLoad(3);
        } else {
            u32 v86 = getBdatStringColumnValue(bdat, "name", field_00);
            mObjParam.CObjectParam_setObjectName(reinterpret_cast<const char*>(v86));
            u32 v8B = getBdatStringColumnValue(bdat, "chest_height", field_00);
            mParam.CActorParam_setStatScale(
                (f32)(u32)BdatValue::toU8(v8B) / 100.0f);
            mParam.CActorParam_setGaugeFloat(sReslistGaugeA);
            mParam.CActorParam_setGaugeFlagA(1);
            mParam.CActorParam_setGaugeFlagB(1);
            mParam.CActorParam_setGaugeRateA(4.0f);
            mParam.CActorParam_setGaugeRateB(4.0f);
            mParam.CActorParam_setMoveRate(
                2.0f * (ml::pi / 3.0f));
            u32 v98 = getBdatStringColumnValue(bdat, "icon_type", field_00);
            mParam.CActorParam_setStatByte(BdatValue::toU8(v98));
            cf::CActorParam_UnkStruct3* record =
                mParam.CActorParam_getArtsDataBlock();
            // Arts-stat record init (column offsets mirror CtrlObjectParam_RampEntryArtsLevel).
            record->field_00 = BdatValue::toU8(getBdatStringColumnValue(bdat, "lv", field_00));
            record->field_10 = (f32)(u32)BdatValue::toU16(getBdatStringColumnValue(bdat, "hp", field_00));
            u32 vE5 = getBdatStringColumnValue(bdat, "str", field_00);
            record->field_1C = BdatValue::toS16(vE5);
            u32 vE9 = getBdatStringColumnValue(bdat, "agi", field_00);
            record->field_1E = BdatValue::toS16(vE9);
            u32 vED = getBdatStringColumnValue(bdat, "eth", field_00);
            record->field_20 = BdatValue::toS16(vED);
            record->field_44 = 0.0f;
            record->field_48 = 0.0f;
            u32 vF1 = getBdatStringColumnValue(bdat, "dbl_atk", field_00);
            record->field_56 = BdatValue::toU8(vF1);
            u32 vF9 = getBdatStringColumnValue(bdat, "cnt_atk", field_00);
            record->field_57 = BdatValue::toU8(vF9);
            *mParam.CActorParam_getBattleHitFlags() |= 7;
            int rowType = field_00;
            if (rowType == 4) {
                u32 v = getBdatStringColumnValue(
                    ::cf::CfBdat::spItmWpnListFileData, "wpn_type", field_02[5]);
                if (BdatValue::toU8(v) == 1) rowType = 12;
            }
            cf::CActorParam* view =
                &mParam;
            u32 vA2 = getBdatStringColumnValue(bdat, "tp_atk", rowType);
            view->unk1629 = BdatValue::toU8(vA2);
            u32 vA9 = getBdatStringColumnValue(bdat, "tp_arts", rowType);
            view->unk162A = BdatValue::toU8(vA9);
            u32 vB1 = getBdatStringColumnValue(bdat, "tp_atkdmg", rowType);
            view->unk162B = BdatValue::toU8(vB1);
            u32 vBB = getBdatStringColumnValue(bdat, "tp_artsdmg", rowType);
            view->unk162C = BdatValue::toU8(vBB);
            u32 vC6 = getBdatStringColumnValue(bdat, "ts_high", field_00);
            u32 vCE = getBdatStringColumnValue(bdat, "ts_nrm", field_00);
            u32 vD5 = getBdatStringColumnValue(bdat, "ts_low", field_00);
            view->mTension.setThresholds(BdatValue::toU8(vD5), BdatValue::toU8(vCE), BdatValue::toU8(vC6));
            view->mTension.resetToMid();
            u32 vDC = getBdatStringColumnValue(bdat, "guest", field_00);
            if (BdatValue::toU8(vDC) != 0) view->unk15F0 = 1;
            rampArtsLevel(record->field_00);
        }
    }
    // Shared tail: re-arm the arts list and refresh the actor param.
    rebuildArtsSet();
    initArtsSlotSet();
    reapplyArtsSet();
    if (actor != 0) {
        cf::CfObjectActor* a3 = findObjB28ById(field_00);
        if (a3 != 0) {
            cf::CActorParam* value = a3->CActorParam_getCopyParam();
            CActorParam_copyAll(value, &mParam);
        }
    }
}

void cf::CActorParam::CActorParam_setStatScale(float val) {
    unk15F8 = val;
}

void cf::CActorParam::CActorParam_setGaugeFlagA(u16 val) {
    unk160E = val;
}

void cf::CActorParam::CActorParam_setGaugeFlagB(u16 val) {
    unk1616 = val;
}

void cf::CActorParam::CActorParam_setGaugeRateA(float val) {
    unk1610 = val;
}

void cf::CActorParam::CActorParam_setGaugeRateB(float val) {
    unk1618 = val;
}

void cf::CActorParam::CActorParam_setMoveRate(float val) {
    unk17E4.field_4C = val;
}

void cf::CActorParam::CActorParam_setStatByte(u8 val) {
    unk15F4[0] = val;
}

u16* cf::CActorParam::CActorParam_getBattleHitFlags() {
    return &this->unk164C;
}

void cf::CActorParam::CActorParam_setGaugeFloat(float val) {
    unk1620 = val;
}

void cf::CtrlObjectParamEntry::activateCharRow() {
    // Character-row activation: run the 0xAC/0xB0/0xB8 init chain on the
    // actor (or the embedded CActorParam when no actor exists), refresh the
    // param via the 0x28C label hook, then pass the halved (level * byte)
    // value into vtable slot 0x2FC. Note the first CActorParam_copyAll call passes
    // (&mParam, value) while the tail passes (value, &mParam) - retail order.
    cf::CActorParam* actor2;
    cf::CActorParam* actor;
    actor = findObjB28ById(field_00);
    if (actor != 0) {
        actor->CActorParam_resetActorState(0);
        actor->CActorParam_setupActorState();
        actor->CActorParam_refreshBattleStatus();
    } else {
        this->mParam.CActorParam_resetActorState(0);
        this->mParam.CActorParam_setupActorState();
        this->mParam.CActorParam_refreshBattleStatus();
    }
    actor2 = findObjB28ById(field_00);
    if (actor2 != 0) {
        actor2->CActorParam_updateTick(1, 0.0f);
        cf::CActorParam* value = actor2->CActorParam_getCopyParam();
        CActorParam_copyAll(&this->mParam, value);
    } else {
        this->mParam.CActorParam_resetArtsStatus(this);
    }
    this->mParam.CActorParam_resetTensionState(2);
    CTensionGauge* gauge = this->mParam.CActorParam_getTensionGauge();
    // (f32)(u32): MWCC emits its own TU-local conversion double and the
    // single-precision fsub/fmul sequence (matches retail bytes).
    s32 x = (s32)(gauge->mScale * (f32)(u32)gauge->mThresholds[gauge->mLevel]);
    this->mParam.CActorParam_raiseTensionValue(x / 2);
    if (actor != 0) {
        cf::CActorParam* a3 = findObjB28ById(field_00);
        if (a3 != 0) {
            cf::CActorParam* value = a3->CActorParam_getCopyParam();
            CActorParam_copyAll(value, &this->mParam);
        }
    }
}

CTensionGauge* cf::CActorParam::CActorParam_getTensionGauge() {
    return &this->mTension;
}

// Rebuild the arts set from the weapon: slot the learned arts of the weapon
// type's row, fill every slotted record from its pc_arts row, keep the running
// values of arts that stay slotted, and refresh the live actor.
void cf::CtrlObjectParamEntry::rebuildArtsSet() {
    u16 weaponRow = field_02[5];
    if (weaponRow == 0) {
        return;
    }
    cf::CfObjectActor* actor = findObjB28ById(field_00);
    // The live arts, kept for the cooldowns restored at the end.
    cf::CArtsSet old;
    if (actor != 0) {
        old = *actor->CActorParam_getArtsSet();
    }
    mParam.CActorParam_getArtsSet()->reset();
    mParam.CActorParam_getArtsSet()->unk2 = weaponRow;

    // Slot the learned arts of the weapon type's row.
    Bdat_GetTable_AA34();
    void* artsList = getFP("pc_arts");
    cf::CtrlObjectParamArtsRow* rows = artsRows;
    BdatValue type;
    type.w = getBdatStringColumnValue(cf::CfBdat::spItmWpnListFileData, "wpn_type", weaponRow);
    if (rows[type.b].dirty != 0) {
        for (int i = 0; i < 8; i++) {
            u8 id = rows[type.b].palette[0][i];
            if (id != 0) {
                BdatValue idx;
                idx.w = getBdatStringColumnValue(artsList, "idx", id);
                mParam.CActorParam_getArtsSet()->setArtsSlotRC(id, 0, i);
                cf::CArtsParam* arts = mParam.CActorParam_getArtsSet()->getArtsParamRC2(0, i);
                arts->unk88 = &rows[type.b].arts[idx.b];
            }
        }
        if (field_00 == 1) {
            for (int i = 0; i < 8; i++) {
                u8 id = rows[type.b].palette[1][i];
                if (id != 0) {
                    BdatValue idx;
                    idx.w = getBdatStringColumnValue(artsList, "idx", id);
                    mParam.CActorParam_getArtsSet()->setArtsSlotRC(id, 1, i);
                    cf::CArtsParam* arts = mParam.CActorParam_getArtsSet()->getArtsParamRC2(1, i);
                    arts->unk88 = &rows[type.b].arts[idx.b];
                }
            }
        }
        for (int i = 0; i < 8; i++) {
            u8 id = rows[type.b].palette[2][i];
            if (id != 0) {
                BdatValue idx;
                idx.w = getBdatStringColumnValue(artsList, "idx", id);
                mParam.CActorParam_getArtsSet()->setArtsSlotRC(id, 2, i);
                cf::CArtsParam* arts = mParam.CActorParam_getArtsSet()->getArtsParamRC2(2, i);
                arts->unk88 = &rows[type.b].arts[idx.b];
            }
        }
    } else {
        learnArtsSlots();
    }

    // Fill each slotted art's record from its pc_arts row.
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 8; c++) {
            int id = mParam.CActorParam_getArtsSet()->getArtsSlotRC(r, c);
            cf::CArtsParam* arts = mParam.CActorParam_getArtsSet()->getArtsParamRC2(r, c);
            if (id == 0) {
                arts->clearArtsRecord();
            } else {
                arts->unk28 = id;
                BdatValue name;
                name.w = getBdatStringColumnValue(artsList, "name", id);
                arts->mName = name.str;
                arts->unk78 = BdatValue::toU16(getBdatStringColumnValue(artsList, "flag", id));
                arts->unk2C = BdatValue::toU8(getBdatStringColumnValue(artsList, "cast", id)) / 10.0f;
                arts->unk30 = BdatValue::toU8(getBdatStringColumnValue(artsList, "recast", id));
                arts->unk34 = (s8)BdatValue::toU8(getBdatStringColumnValue(artsList, "tp", id));
                arts->unk36 = (s8)BdatValue::toU8(getBdatStringColumnValue(artsList, "dex", id));
                arts->unk38[0] = BdatValue::toS16(getBdatStringColumnValue(artsList, "rate1", id));
                arts->unk38[1] = BdatValue::toS16(getBdatStringColumnValue(artsList, "rate2", id));
                arts->unk42 = BdatValue::toU8(getBdatStringColumnValue(artsList, "arts_type", id));
                arts->unk3C = BdatValue::toU8(getBdatStringColumnValue(artsList, "atk_type", id));
                arts->unk3E = BdatValue::toU8(getBdatStringColumnValue(artsList, "chain_type", id));
                arts->unk40 = BdatValue::toU8(getBdatStringColumnValue(artsList, "elem", id));
                arts->unk43 = BdatValue::toU8(getBdatStringColumnValue(artsList, "dmg_type", id));
                arts->unk44 = BdatValue::toU8(getBdatStringColumnValue(artsList, "dmg_time", id));
                arts->unk46 = BdatValue::toU16(getBdatStringColumnValue(artsList, "hate", id));
                arts->unk58 = BdatValue::toU8(getBdatStringColumnValue(artsList, "kb_type", id));
                arts->unk5A = BdatValue::toU8(getBdatStringColumnValue(artsList, "kb_lv", id));
                arts->unk5C = BdatValue::toU8(getBdatStringColumnValue(artsList, "tgt", id));
                arts->unk5E = BdatValue::toU8(getBdatStringColumnValue(artsList, "range_type", id));
                arts->unk60 = BdatValue::toU16(getBdatStringColumnValue(artsList, "range", id)) / 100.0f;
                arts->unk64 = BdatValue::toU16(getBdatStringColumnValue(artsList, "range_val", id));
                arts->mpNameStr = reinterpret_cast<const char*>(getBdatStringColumnValue(artsList, "help", id));
                arts->unk48 = BdatValue::toU16(getBdatStringColumnValue(artsList, "st_type", id));
                arts->unk4A = BdatValue::toU8(getBdatStringColumnValue(artsList, "st_val", id));
                arts->unk4C = BdatValue::toU8(getBdatStringColumnValue(artsList, "st_val2", id));
                arts->unk50 = BdatValue::toU16(getBdatStringColumnValue(artsList, "st_time", id)) / 10.0f;
                arts->unk54 = BdatValue::toU8(getBdatStringColumnValue(artsList, "st_itv", id)) / 10.0f;
                arts->unk66 = BdatValue::toU8(getBdatStringColumnValue(artsList, "sp_cnd", id));
                arts->unk67 = BdatValue::toU8(getBdatStringColumnValue(artsList, "sp_proc", id));
                arts->unk68 = BdatValue::toS16(getBdatStringColumnValue(artsList, "sp_val1", id));
                arts->unk6A = BdatValue::toS16(getBdatStringColumnValue(artsList, "sp_val2", id));
                arts->unk6C[0] = BdatValue::toU8(getBdatStringColumnValue(artsList, "grow_powl", id));
                arts->unk6C[1] = BdatValue::toU8(getBdatStringColumnValue(artsList, "grow_powh", id));
                arts->unk6C[2] = BdatValue::toU8(getBdatStringColumnValue(artsList, "grow_st_time", id));
                arts->unk6C[3] = BdatValue::toU8(getBdatStringColumnValue(artsList, "grow_st_val", id));
                arts->unk6C[4] = BdatValue::toU8(getBdatStringColumnValue(artsList, "glow_recast", id));
                arts->unk72 = BdatValue::toU16(getBdatStringColumnValue(artsList, "icon", id));
                arts->unk74 = BdatValue::toU16(getBdatStringColumnValue(artsList, "icon_base", id));
                arts->unk76 = BdatValue::toU8(getBdatStringColumnValue(artsList, "act_idx", id));
                arts->unk77 = BdatValue::toU8(getBdatStringColumnValue(artsList, "idx", id));
                arts->unk78 |= 0x40000000;
                if (arts->unk42 == 1) {
                    arts->unk78 |= 0x80000000;
                }
            }
        }
    }

    // Carry the running values over to the arts that stay slotted.
    if (actor != 0) {
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                cf::CArtsParam* arts = mParam.CActorParam_getArtsSet()->getArtsParamRC2(0, i);
                cf::CArtsParam* prev = old.getArtsParamRC2(0, j);
                if (arts->unk28 == prev->unk28) {
                    arts->unk80 = prev->unk80;
                }
            }
        }
        cf::CfObjectActor* live = findObjB28ById(field_00);
        if (live != 0) {
            CActorParam_copyAll(live->CActorParam_getCopyParam(), &mParam);
        }
    }
}

// -- CtrlObjectParam_InitArtsSlotSet (us-800a0dcc) -------------------------------------------
// Arts-set init: refresh the six u16 arts-slot words of the getArtsSlotIds
// result through the arts-stat / item bdat columns. The type-0 path writes
// the three header words from stat columns and zeroes the rest; the main path
// fills each slot from the column named by a digit-suffixed prefix, then
// populates the per-slot attack-parameter record (getAtkParam) with the arts
// name / level / flag bytes and the E6-derived flag bits.
void cf::CtrlObjectParamEntry::initArtsSlotSet() {
    u16 artsKey = field_02[5];
    cf::CAttackSet* v125 = mParam.CActorParam_getArtsSlotIds();
    v125->resetAttackSetArts();
    if (artsKey == 0) {
        BdatHeader* bdat = ::cf::CfBdat::spBtlPcListFileData;
        BdatValue c1;
        c1.w = getBdatStringColumnValue(bdat, "atk1", field_00);
        cf::CAttackSet* data = mParam.CActorParam_getArtsSlotIds();
        data->setArtsId(0, c1.b);
        BdatValue c2;
        c2.w = getBdatStringColumnValue(bdat, "atk2", field_00);
        data = mParam.CActorParam_getArtsSlotIds();
        data->setArtsId(1, c2.b);
        BdatValue c3;
        c3.w = getBdatStringColumnValue(bdat, "atk3", field_00);
        data = mParam.CActorParam_getArtsSlotIds();
        data->setArtsId(2, c3.b);
        data = mParam.CActorParam_getArtsSlotIds();
        data->setArtsId(3, 0);
        data = mParam.CActorParam_getArtsSlotIds();
        data->setArtsId(4, 0);
        data = mParam.CActorParam_getArtsSlotIds();
        data->setArtsId(5, 0);
    } else {
        BdatHeader* bdat = ::cf::CfBdat::spItmWpnListFileData;
        int loop = 0;
        do {
            if (loop >= 3) {
                cf::CAttackSet* data = mParam.CActorParam_getArtsSlotIds();
                data->setArtsId(loop, 0);
            } else {
                char col[8] = "atk?";
                col[3] = (loop + 1) % 10 + '0';
                BdatValue c;
                c.w = getBdatStringColumnValue(bdat, col, artsKey);
                cf::CAttackSet* data = mParam.CActorParam_getArtsSlotIds();
                data->setArtsId(loop, c.b);
            }
            loop++;
        } while (loop < 6);
        Bdat_GetTable_AA34();
        void* fp = getFP("pc_atk");
        for (int i = 0; i < 6; i++) {
            cf::CAttackSet* data1 = mParam.CActorParam_getArtsSlotIds();
            u16 slot = data1->getArtsId(i);
            cf::CAttackSet* data2 = mParam.CActorParam_getArtsSlotIds();
            cf::CAttackParam* atk = data2->getAtkParam(i);
            if (slot == 0) {
                atk->clearArtsRecord();
            } else {
                atk->mName = reinterpret_cast<char*>(getBdatStringColumnValue(fp, "name", slot));
                u32 v2 = getBdatStringColumnValue(fp, "flag", slot);
                atk->unk78 = BdatValue::toU16(v2);
                atk->unk2C = 0.0f;
                atk->unk30 = 0.0f;
                u32 v3 = getBdatStringColumnValue(fp, "dex", slot);
                atk->unk36 = (s16)(s8)BdatValue::toU8(v3);
                u32 v4 = getBdatStringColumnValue(fp, "rate", slot);
                atk->unk38[0] = BdatValue::toU8(v4);
                atk->unk38[1] = 0;
                atk->unk40 = 0;
                atk->unk42 = 0;
                atk->unk3C = 0;
                atk->unk43 = 1;
                atk->unk44 = 1;
                atk->unk46 = 0;
                atk->unk58 = 0;
                atk->unk5A = 0;
                atk->unk5C = 1;
                atk->unk5E = 0;
                f32 v = *mParam.CActorParam_getMoveRate();
                atk->unk64 = (s16)(v * ml::rad2deg);
                u8 action = BdatValue::toU8(getBdatStringColumnValue(fp, "act_idx", slot));
                atk->unk76 = action;
                atk->unk77 = action;
                if (equip.stats[5].field_1E & 8) atk->unk78 |= 0x2000000;
                if (equip.stats[5].field_1E & 7) atk->unk78 |= 0x1000000;
            }
        }
        cf::CfObjectActor* actor = findObjB28ById(field_00);
        if (actor != 0) {
            cf::CfObjectActor* actor2 = findObjB28ById(field_00);
            if (actor2 != 0) {
                cf::CActorParam* value = actor2->CActorParam_getCopyParam();
                CActorParam_copyAll(value, &mParam);
            }
        }
    }
}

cf::CAttackSet* cf::CActorParam::CActorParam_getArtsSlotIds() {
    return &this->mAttackSet;
}

f32* cf::CActorParam::CActorParam_getMoveRate() {
    return &this->unk17E4.field_4C;
}

u32 cf::CtrlObjectParamEntry::getArtsDataWord() {
    // Virtual dispatch to CActorParam_getArtsDataBlock (vtable slot 0x20C)
    // through the param embedded at +0x17C; the caller uses the low 16 bits
    // of the returned struct's first word.
    cf::CActorParam_UnkStruct3* p = mParam.CActorParam_getArtsDataBlock();
    return p->field_00 & 0xFFFF;
}

// -- CtrlObjectParam_RampEntryArtsLevel (us-800a1238) -------------------------------------------
// Entry init: fill the stats record (vtable slot 0x20C result) from the
// arts-stat bdat columns (byte/float/short fields), refresh the embedded
// CActorParam from the actor, then ramp the arts level from the current
// value up to `val` (one step per outer-loop trip via rampArtsStatStep),
// refreshing the D4/D6 display fields from the item impl's label tables
// when the E6 bit-2 flag is set, and finally copy the record to the
// slot-0x224 result and repeat the D4/D6 refresh for the (new) item.
void cf::CtrlObjectParamEntry::rampArtsLevel(u16 val) {
    BdatHeader* statBdat = ::cf::CfBdat::spBtlPcListFileData;
    cf::CActorParam_UnkStruct3* stats = mParam.CActorParam_getArtsDataBlock();

    // Column results spill to stack slots in retail (stw + later lbz/lhz/lha
    // reloads), so keep each raw return in a narrow-use local rather than
    // folding the cast straight into the next expression.
    u32 rawHead = getBdatStringColumnValue(statBdat, "lv", field_00);
    stats->field_00 = BdatValue::toU8(rawHead);
    u32 rawHp = getBdatStringColumnValue(statBdat, "hp", field_00);
    stats->field_10 = (f32)(u32)BdatValue::toU16(rawHp);
    u32 rawA = getBdatStringColumnValue(statBdat, "str", field_00);
    stats->field_1C = BdatValue::toS16(rawA);
    u32 rawB = getBdatStringColumnValue(statBdat, "agi", field_00);
    stats->field_1E = BdatValue::toS16(rawB);
    u32 rawC = getBdatStringColumnValue(statBdat, "eth", field_00);
    stats->field_20 = BdatValue::toS16(rawC);
    cf::CfObjectActor* actor = findObjB28ById(field_00);
    if (actor != 0) {
        cf::CActorParam* actor2 = findObjB28ById(field_00);
        if (actor2 != 0) {
            actor2->CActorParam_updateTick(0, 0.0f);
            cf::CActorParam* value = actor2->CActorParam_getCopyParam();
            CActorParam_copyAll(&mParam, value);
        } else {
            mParam.CActorParam_resetArtsStatus(this);
        }
    }
    u16 count = stats->field_00;
    // Retail tests the level once before setting up the loop and again at its
    // head; a lone loop emits only the second compare.
    if (count < val) {
        while (count < val) {
            raiseArtsLevelBy(1);
            if (actor != 0) {
                cf::CfObjectActor* a3 = findObjB28ById(field_00);
                if (a3 != 0) {
                    cf::CActorParam* value = a3->CActorParam_getCopyParam();
                    CActorParam_copyAll(value, &mParam);
                }
            }
            count++;
            learnArtsSlots();
        }
    }
    stats->field_04 = stats->field_10;
    cf::CActorParam_UnkStruct3* other = mParam.CActorParam_getBattleParams();
    *other = *stats;
    updateWeaponPower(this);
}

cf::CActorParam_UnkStruct3* cf::CActorParam::CActorParam_getBattleParams() {
    return &this->unk17E4;
}


// -- CtrlObjectParamEntry::rampArtsStatStep (us-800a183c) -------------------------------------------
// Arts-stat ramp: resolve the stat record via vtable slot 0x20C, bail when
// the head equals the target level (or the target exceeds 99), then walk the
// 4-column stat table, ramping each stat field toward the target level with
// the f32 interpolation (2^52 u32->f64 conversions, shared by the two union
// slots), and finally copy the record to the slot-0x224 result object.
// typed retail data (replaces old byte blobs): strings sized to retail gaps,
// int tables as word arrays, sdata2 floats/tags/doubles in retail order.
// Arts stat column names (rampArtsStatStep).
const char* sCtrlObjParamStatNames[4] = {
    "hp_lv99",
    "str_lv99",
    "agi_lv99",
    "eth_lv99"
};

void cf::CtrlObjectParamEntry::rampArtsStatStep(u16 valueArg) {
    cf::CActorParam_UnkStruct3* param;
    u32 value = valueArg;
    const char* const* pCol;
    BdatHeader* statBdat;
    int i;
    param = mParam.CActorParam_getArtsDataBlock();
    if (param->field_00 == value) return;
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
        // Retail stores the raw column word to a stack slot and reloads the
        // low half as u16 (stw + lhz round-trip).
        union { u32 w; u16 h[2]; } colRaw;
        colRaw.w = getBdatStringColumnValue(statBdat, pCol[i], field_00);
        u32 colByte = colRaw.h[0];
        u32 current = 0;
        if (i == 0) current = (u32)param->field_10;
        else if (i == 1) current = param->field_1C;
        else if (i == 2) current = param->field_1E;
        else if (i == 3) current = param->field_20;
        u32 diff = colByte - current;
        u32 newVal = (u32)((f32)current +
                           ((25.0f + 120.0f * (f32)diff / (120.0f - (f32)value)) / 50.0f));
        u32 delta = newVal - current;
        if (i == 0) param->field_10 += delta;
        else if (i == 1) param->field_1C += (s16)delta;
        else if (i == 2) param->field_1E += (s16)delta;
        else if (i == 3) param->field_20 += (s16)delta;
        ++i;
    } while ((u32)i < 4);
    param->field_00 = value;
    cf::CActorParam_UnkStruct3* other = mParam.CActorParam_getBattleParams();
    *other = *param;
}

void cf::CtrlObjectParamEntry::raiseArtsLevelBy(int amount) {
    // Level-up helper: raise the actor param's arts/status word by `amount`
    // (one step per loop, capped at 99), then refresh the D4/D6 display
    // fields from the item impl's label tables when the E6 bit-2 flag is set.
    cf::CActorParam_UnkStruct3* view = mParam.CActorParam_getArtsDataBlock();
    u16 target = (u16)(view->field_00 + amount);
    while (amount != 0 && view->field_00 < target && view->field_00 < 0x63) {
        // one level per iteration; rampArtsStatStep updates view->field_00
        rampArtsStatStep((u16)(view->field_00 + 1));
    }
    updateWeaponPower(this);
}

void cf::CtrlObjectParamEntry::syncParamFromActor() {
    // Resolve the actor
    // result (a pointer) plus the arts-data write target at +0x17C to
    // CActorParam_copyAll(reinterpret_cast<cf::CActorParam*>(retail arg order: value in r3), reinterpret_cast<cf::CActorParam*>(obj in r4)).
    cf::CActorParam* obj = findObjB28ById(field_00);
    if (obj != 0) {
        cf::CActorParam* value = obj->CActorParam_getCopyParam();
        CActorParam_copyAll(value, &mParam);
    }
}

cf::CActorParam* cf::CActorParam::CActorParam_getCopyParam() { return this; }

// Resolve the actor for this arts type id, then hand the vtable-0x28C result
// (a pointer) plus the arts-data write target at +0x17C to CActorParam_copyAll
// (retail arg order: value in r3, obj in r4). When no actor exists, activate
// the embedded CActorParam at +0x17C through its vtable-0xA4 slot instead.
void cf::CtrlObjectParamEntry::syncParamFromActorEx(u32 arg2) {
    cf::CActorParam* actor = findObjB28ById(field_00);
    if (actor != 0) {
        actor->CActorParam_updateTick(arg2, 0.0f);
        cf::CActorParam* value = actor->CActorParam_getCopyParam();
        CActorParam_copyAll(&mParam, value);
    } else {
        mParam.CActorParam_resetArtsStatus(this);
    }
}

// -- CtrlObjectParam_LearnArtsSlots (us-800a1e34) -------------------------------------------
// Arts-learn flow: gate on the party-member frame count (type 3 / state
// 0x1D), refresh the embedded CActorParam from the actor (or the 0xA4
// slot), then walk the 3x8 column-name grid, claiming an empty arts slot
// in the 0x49-stride row selected by the +0x58 column byte. The claim
// scans the palette in fill order and
// stamps the slot record via getArtsParamRC2 / setArtsSlotRC.
int cf::CtrlObjectParamEntry::learnArtsSlots() {
    bool learnFlag = false;   // retail keeps this in a stack slot across all calls
    if (field_00 == 3) {
        if (cf::CfGameManager::getQueuedFileEventCount() >= 0x1D) {   // retail cmpli
            return 0;
        }
    }
    cf::CfObjectActor* actor1 = findObjB28ById(field_00);
    cf::CActorParam* actor2 = findObjB28ById(field_00);
    if (actor2 != 0) {
        actor2->CActorParam_updateTick(0, 0.0f);
        cf::CActorParam* value = actor2->CActorParam_getCopyParam();
        CActorParam_copyAll(&mParam, value);
    } else {
        mParam.CActorParam_resetArtsStatus(this);
    }
    Bdat_GetTable_AA34();
    void* fp = getFP("pc_arts");
    u16 rowKey = field_02[5];
    BdatHeader* itemBdat = ::cf::CfBdat::spItmWpnListFileData;
    u32 colv = getBdatStringColumnValue(itemBdat, "wpn_type", rowKey);
    u8 rowIdx = BdatValue::toU8(colv);
    cf::CtrlObjectParamArtsRow* row = &artsRows[rowIdx];
    for (int gridRow = 0; gridRow < 3; gridRow++) {
        for (int gridCol = 0; gridCol < 8; gridCol++) {
            char col[8] = "arts??";
            col[4] = gridRow + '1';
            col[5] = gridCol + '1';
            int artsId = BdatValue::toU8(getBdatStringColumnValue(itemBdat, col, rowKey));
            if (artsId == 0) continue;
            u32 v = getBdatStringColumnValue(fp, "idx", artsId);
            u8 col2 = BdatValue::toU8(v);
            cf::CtrlObjectParamArtsState* slotRow = &row->arts[col2];
            if (field_00 == 8 && gridRow == 2) {
                u16 level = CItem_getNameIdFromFam(field_02[4]);
                BdatHeader* armorBdat = ::cf::CfBdat::spItmEquipListFileData;
                if (level != 0) {
                    u32 v2 = getBdatStringColumnValue(armorBdat, "arm_type", level);
                    artsId = artsId + BdatValue::toU8(v2) - 4;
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
            int getType = BdatValue::toU8(getBdatStringColumnValue(fp, "get_type", artsId));
            u32 reqLevel = BdatValue::toU8(getBdatStringColumnValue(fp, "get_lv", artsId));
            if (getType != 1) continue;
            if (mParam.CActorParam_getArtsLevel() < reqLevel) continue;
            learnFlag = true;
            // Palette slots in the order they are filled: talent row, then the others.
            int slotB[8] = {3, 4, 2, 5, 1, 6, 0, 7};
            int slotA[8] = {0, 1, 2, 3, 4, 5, 6, 7};
            slotRow->mLevel = 1;
            for (int k = 0; k < 8; k++) {
                int sel = 0;
                if (gridRow == 2) sel = 2;
                int off = (gridRow == 2) ? slotA[k] : slotB[k];
                if (field_00 == 1) sel = gridRow;
                    if (row->palette[sel][off] == 0) {
                    row->palette[sel][off] = artsId;
                    row->dirty = 1;
                    cf::CArtsSet* artsSet = mParam.CActorParam_getArtsSet();
                    artsSet->getArtsParamRC2(sel, off)->unk88 = slotRow;
                    artsSet = mParam.CActorParam_getArtsSet();
                    artsSet->setArtsSlotRC((u16)artsId, (u16)sel, (u16)off);
                    break;
                }
            }
            cf::CHelpManager::sInstance->mLearnArtsFlag = 1;
        }
    }
    if (actor1 != 0) {
        actor1->CActorParam_rearmArtsList();
    }
    return learnFlag;
}

u32 cf::CActorParam::CActorParam_getArtsLevel() {
    return this->unk1650.field_00;
}

void cf::CActorParam::CActorParam_UnkVirtualFunc166() {}

// -- CtrlObjectParam_ClaimArtsSlotRow (us-800a227c) -------------------------------------------
// Arts-slot update: resolve the actor for the type id, refresh the embedded
// CActorParam (via CActorParam_copyAll or the 0xA4 slot), then claim a slot in
// the arts row (artsRows): the bdat columns +0x58/+0x253/+0x109 select the row and
// the art; the first empty palette slot (offset-table order) is stamped with
// arg2, else a 0x76 fallback takes palette slot 7. Finally re-arms the arts list via
// rebuildArtsSet and refreshes the actor param again.
void cf::CtrlObjectParamEntry::claimArtsSlotRow(int arg2) {
    cf::CtrlObjectParamArtsRow* rows;
    if (arg2 == 0) return;
    cf::CActorParam* actor = findObjB28ById(field_00);
    cf::CActorParam* actor2 = findObjB28ById(field_00);
    if (actor2 != 0) {
        actor2->CActorParam_updateTick(0, 0.0f);
        cf::CActorParam* value = actor2->CActorParam_getCopyParam();
        CActorParam_copyAll(&mParam, value);
    } else {
        mParam.CActorParam_resetArtsStatus(this);
    }
    u16 rowKey = field_02[5];
    rows = artsRows;
    Bdat_GetTable_AA34();
    BdatHeader* fp = getFP("pc_arts");
    union { u32 w; u8 b[4]; } v;
    v.w = getBdatStringColumnValue(
        ::cf::CfBdat::spItmWpnListFileData, "wpn_type", rowKey);
    // Both column bytes are held in an int: retail byte-selects them out of the
    // full-word result (stw/lbz) and tests col with a signed cmpi r5,7.
    int rowIdx = v.b[0];
    getBdatStringColumnValue(fp, "pc", arg2);
    union { u32 w; u8 b[4]; } v3;
    v3.w = getBdatStringColumnValue(fp, "idx", arg2);
    int col = v3.b[0];
    if (rows[rowIdx].arts[col].mLevel != 0) return;

    // Claim the first free palette slot in fill order. The flag selects the second
    // palette when the type id is 1 and the column byte exceeds 7. The row is
    // indexed at each use: retail re-derives it from rows (r31) and the row
    // offset (r0) rather than keeping a pointer.
    int found = 0;
    int i = 0;
    rows[rowIdx].arts[col].mLevel = 1;
    int order[8] = {3, 4, 2, 5, 1, 6, 0, 7};
    for (; i < 8; i++) {
        int flag = (field_00 == 1 && col > 7) ? 1 : 0;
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
        cf::CActorParam* a3 = findObjB28ById(field_00);
        if (a3 != 0) {
            cf::CActorParam* value = a3->CActorParam_getCopyParam();
            CActorParam_copyAll(value, &mParam);
        }
        actor->CActorParam_rearmArtsList();
    }
    cf::CHelpManager::sInstance->mLearnArtsFlag = 1;
}

// CtrlObjectParam_AdjustPartyArtsLevel (char arts/level helper) is defined below; CtrlObjectParam_ApplyArtsRankUp
// (rank/level helper) is a stub in this TU but both are called by
// runPartyArtsFlow below; the retail call-site relocs use the plain names, so
// the stub carries the real parameter list. An empty body would

// Add the character's arts/status counters into *outA / *outB. The 4th/5th
// parameters (r6/r7) are unused by retail; the flag arrives in r8 (6th
// parameter) and switches the base values from 100/100 to 125/125.
void CtrlObjectParam_AccumCharLevelRank(u32 rowIndex, int* outA, int* outB,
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
    u32 gameState = cf::CfGameManager::getCurrentSlotIndex();
    if (lookup->TestBit(0x87) && gameState != 4) {
        *outA += lookup->SumValues(0x87);
    }
    if (lookup->TestBit(0x88) && gameState == 4) {
        *outA += lookup->SumValues(0x88);
    }
    // Battle-state status table of the row's CActorParam (its CBattleState
    // base at mParam+8).
    cf::CtrlObjectParamEntry* entry = &spCtrlObjectParamWork->entries[(u16)rowIndex];
    if (entry->mParam.CBattleState_isStatusActive(0xB7)) {
        cf::CBattleStateEntry* status = entry->mParam.CBattleState_findStatusEntry(0xB7);
        *outA += status->unk10;
    }
    if (entry->mParam.CBattleState_isStatusActive(0xB8)) {
        cf::CBattleStateEntry* status = entry->mParam.CBattleState_findStatusEntry(0xB8);
        *outB += status->unk10;
    }
}

// -- CtrlObjectParam_AvgPartyArtsLevel (us-800a2678) -------------------------------------------
// Compute the party average arts level (slotTable rows 0..2) and derive an
// out-level / out-rank pair from the caller's target level. The 0x3356
// resource lookup gates the whole computation; when no arts rows exist the
// rank falls back through a diff window chain.
void CtrlObjectParam_AvgPartyArtsLevel(int charId, int* outLevel, int* outRank,
                              int targetLevel, int flag) {
    int tmpIndex;
    int tmpType;
    int locked = !CtrlRemote_TouchBitByArg(0x3356);
    if (locked) {
        *outLevel = 0;
        *outRank = 0;
        return;
    }
    *outLevel = 0;
    int found = partySlots()->findTypeIndex(charId, &tmpType, &tmpIndex);
    if (tmpType == 1) {
        *outLevel = 100;
    } else {
        *outLevel = 90;
    }
    *outRank = 10;
    if (targetLevel > 0 && found != 0) {
        int sum = 0;
        int count = 0;
        int i = 0;
        cf::CtrlObjectParamSlots* party = partySlots();
        for (; i < 3; i++) {
            s32 id = party->ids.arr1[i];
            if (id > 0) {
                cf::CtrlObjectParamEntry* entry =
                    &spCtrlObjectParamWork->entries[(u16)id];
                sum += (u16)entry->mParam.CActorParam_getArtsDataBlock()->field_00;
                ++count;
            }
        }
        int avg = (count > 0) ? sum / count : 0;
        int diff = targetLevel - avg;
        if (diff > 6) {
            *outRank = 20;
        } else if ((u32)(diff - 4) <= 2) {
            *outRank = 15;
        } else if ((u32)(diff + 6) <= 2) {
            *outRank = 5;
        } else if (diff < -6) {
            *outRank = 1;
        }
    }
    if (flag != 0) {
        *outLevel *= 2;
    }
}

// -- CtrlObjectParam_AdjustPartyArtsLevel (us-800a2814) -------------------------------------------
// Party-member arts-level adjust: read the member's current arts level
// through vtable slot 0x108 (and the actor's, when one exists), accumulate
// the level/rank totals via CtrlObjectParam_AccumCharLevelRank, then rescale *v1/*v2 by the
// level-difference windows (125%, 150%, half, two-thirds) and, for big
// level gaps, overwrite them from the arts bdat level columns. Finally
// scale by the slot-membership/flag-derived percentages and derive *v3
// (rank * average level / 10) unless arg7 disables it.
// Frame-slot notes: retail locals are conv-scratch(+0x28), a/b(+0x24/+0x20),
// rank/lvl(+0x1C/+0x18), v1v/v2v(+0x14/+0x10), tmpIndex/tmpType(+0xC/+0x8).
void cf::CtrlObjectParamEntry::adjustPartyArtsLevel(int* v1, int* v2, int* v3,
                              int arg5, int arg6, int arg7) {
    int a;
    int b;
    int rank;
    int lvl;
    BdatValue enemyExp;
    BdatValue enemyAp;
    int tmpIndex;
    int tmpType;
    u32 result = mParam.CActorParam_getActorLevel();
    cf::CfObjectActor* actor = findObjB28ById(field_00);
    if (actor != 0) {
        actor->CActorParam_getActorLevel();
    }
    a = 0;
    b = 0;
    CtrlObjectParam_AccumCharLevelRank(field_00, &a, &b, (int)result, arg5, arg6);
    int diff = arg5 - (int)result;
    if (arg5 > 0) {
        if (2 < diff && diff < 6) {
            *v1 = *v1 * 125 / 100;
            *v2 = *v2 * 125 / 100;
        } else if (diff > 5) {
            *v1 = *v1 * 150 / 100;
            *v2 = *v2 * 150 / 100;
        } else if (-6 < diff && diff < -2) {
            *v1 = *v1 / 2;
            *v2 = *v2 / 2;
        } else if (diff < -5) {
            *v1 = *v1 / 10;
            *v2 = *v2 / 10;
        }
    }
    if (diff > 21) {
        result += 20;
        if (result > 99) result = 99;
        BdatHeader* bdat = ::cf::CfBdat::spBtlGrowListFileData;
        enemyExp.w = getBdatStringColumnValue(bdat, "en_exp", result);
        *v1 = enemyExp.h;
        enemyAp.w = getBdatStringColumnValue(bdat, "en_ap", result);
        *v2 = enemyAp.h;
    }
    *v1 = *v1 * a / 100;
    *v2 = *v2 * b / 100;
    partySlots()->findTypeIndex(field_00, &tmpType, &tmpIndex);
    int levelA = (tmpType == 1) ? 100 : 90;
    int levelB = levelA;
    cf::CActorParamStatusTable* lookup =
        &spCtrlObjectParamWork->entries[field_00].mStatusTable;
    if (lookup->TestBit(0x8B)) levelA = 100;
    if (lookup->TestBit(0x8E)) levelB = 100;
    *v1 = *v1 * levelA / 100;
    *v2 = *v2 * levelB / 100;
    rank = 10;
    lvl = 0;
    if (arg7 == 0) {
        CtrlObjectParam_AvgPartyArtsLevel(field_00, &lvl, &rank, arg5, arg6);
        *v3 = (s32)((f32)(s32)(rank * lvl) / 100.0f);
        if (*v1 == 0 && *v2 == 0) {
            *v3 = 0;
        }
    } else {
        *v3 = 0;
    }
}

// One level-up: when the spent currency covers the next level's cost, raise the
// level, carry the excess over and count the change. Returns whether it did.
static bool raiseArtsLevelIfDue(cf::CtrlObjectParamEntry* self) { // name-guess
    BdatHeader* bdat = ::cf::CfBdat::spBtlGrowListFileData;
    u32 next = self->mParam.CActorParam_getArtsLevel() + 1;
    int missing;
    if (next > 99) {
        missing = 1;
    } else {
        missing = getBdatStringColumnValue(bdat, "level_exp", next);
        missing -= self->mParam.CActorParam_getSpentCurrency();
    }
    if (missing <= 0) {
        self->raiseArtsLevelBy(1);
        self->mParam.CActorParam_addAccumCurrency(missing + self->mParam.CActorParam_getSpentCurrency());
        self->bumpArtsCounter(1);
        self->mParam.CActorParam_setSpentCurrency(-missing);
        return true;
    }
    return false;
}

// call site would vanish.
// -- CtrlObjectParam_ApplyArtsRankUp (us-800a2bd0) -------------------------------------------
// Arts rank/level helper: gate on the party-member frame count (type 3 /
// state 0x1D), forward the change to the actor (slot 0x1F4) when present,
// else apply it to the embedded CActorParam (slots 0x1DC/0x1FC) and the
// arts-set helper CActorParamStatusTable::AddRowSp. The loop then levels the arts (slot 0xFC
// count vs the 0x263 column), refreshes the D4/D6 display fields from the
// item impl labels when the E6 bit-2 flag is set, and gates the
// arts-change write (CActorParamStatusTable::AddCounter884) on party membership.
void cf::CtrlObjectParamEntry::applyArtsRankUp(u32 value, u32 a, u32 b) {
    if (field_00 == 3) {
        if (cf::CfGameManager::getQueuedFileEventCount() >= 0x1D) return;
    }
    cf::CfObjectActor* actor = findObjB28ById(field_00);
    if (actor != 0) {
        actor->CActorParam_applyCurrencyChange(value, a, b);
        return;
    }
    mParam.CActorParam_addSpentCurrency(value);
    mParam.CActorParam_addSecondCurrency(a);
    mStatusTable.AddRowSp(mStatusTable.field_0x89C, b);
    bool levelled = false;
    while (raiseArtsLevelIfDue(this)) {
        levelled = true;
    }
    if (levelled) {
        learnArtsSlots();
    }
    if (b != 0) {
        reapplyArtsSet();
    }
}



void cf::CActorParam::CActorParam_addSpentCurrency(u32 addend) {
    u32 cap = 0x05F60000 - 7937;
    u32 val = unk1604 + addend;
    unk1604 = val;
    if (val > cap) {
        unk1604 = cap;
    }
}

void cf::CActorParam::CActorParam_addSecondCurrency(u32 addend) {
    u32 cap = 0x05F60000 - 7937;
    u32 val = unk1608 + addend;
    unk1608 = val;
    if (val > cap) {
        unk1608 = cap;
    }
}

// -- CtrlObjectParamEntry::runPartyArtsFlow (us-800a307c) -------------------------------------------
// Party-member arts/level flow: verify the character row id is a party
// member (slotTable membership), then run the arts/level helper with the
// caller's out-pointer block; arg9 clears the two secondary outputs.
void cf::CtrlObjectParamEntry::runPartyArtsFlow(int arg4, int arg5, int arg6, int arg7, int arg8, int arg9) {
    // Rank/level output block, handed to CtrlObjectParam_AdjustPartyArtsLevel by address.
    int v[3];
    v[0] = arg4;
    v[1] = arg5;
    if (field_00 < 9) {
        if (!isPartyMember(field_00)) {
            if (cf::CfGameManager::isResourceFlagSet(field_00) == 0) return;
        }
        if (field_00 == 3) {
            // Unsigned compare (retail cmpli cr0,0,r3,0x1D).
            if (cf::CfGameManager::getQueuedFileEventCount() >= 0x1D) return;
        }
        findObjB28ById(field_00);
        adjustPartyArtsLevel(&v[0], &v[1], &v[2], arg6, arg7, arg8);
        if (arg9 != 0) {
            v[1] = 0;
            v[2] = 0;
        }
        applyArtsRankUp(v[0], v[1], v[2]);
    }
}

void cf::CtrlObjectParamEntry::bumpArtsCounter(int arg4) {
    // Arts-change gate (same shape as CtrlObjectParam_WriteArtsCounter): valid row id < 9,
    // nonzero delta, party member or isResourceFlagSet pass, and for row 3 the
    // frame counter below 0x1D - then bump the arts counter at +0x3534.
    u16 type = field_00;
    if (type >= 9 || arg4 == 0) return;
    if (!isPartyMember(type)) {
        if (cf::CfGameManager::isResourceFlagSet(type) == 0) return;
    }
    if (field_00 == 3) {
        if (cf::CfGameManager::getQueuedFileEventCount() >= 0x1D) return;
    }
    mStatusTable.AddCounter884(arg4);
}

// -- CtrlObjectParam_WriteArtsCounter (us-800a334c) -------------------------------------------
// Arts-change gate: when the character row id is a party member (or the
// flag-bit test passes) and the sequence is past the 0x1D early frame,
// write the arts-set counter at entry+0x3534.
void cf::CtrlObjectParamEntry::writeArtsCounter(u16 arg2) {
    u16 type = field_00;
    if (type >= 9 || arg2 == 0) return;
    if (!isPartyMember(type)) {
        if (cf::CfGameManager::isResourceFlagSet(type) == 0) return;
    }
    if (field_00 == 3) {
        if (cf::CfGameManager::getQueuedFileEventCount() >= 0x1D) return;
    }
    mStatusTable.SetCounter884(arg2);
}

u32 cf::CActorParam::CActorParam_getSpentCurrency() {
    return this->unk1604;
}

void cf::CActorParam::CActorParam_addAccumCurrency(u32 addend) {
    u32 cap = 0x05F60000 - 7937;
    u32 val = unk1600 + addend;
    unk1600 = val;
    if (val > cap) {
        unk1600 = cap;
    }
}

void cf::CActorParam::CActorParam_setSpentCurrency(u32 val) {
    unk1604 = val;
}

// -- CtrlObjectParam_ReapplyArtsSet (us-800a34c8) ---------------------------------------
// Arts-set re-apply: walk the 11 x 0xC4 arts groups at +0x3534. For the
// group matching the selected row (field_3DD0), claim the first empty slot
// whose bdat cost (byte*100) fits the row's level cap at +0x3DBC: pay it via
// CActorParamStatusTable::AddRowSp, fill the slot (KizunagramStoreTotalEntry), re-run this pass recursively,
// and reload the cap from the (possibly moved) selected row. Non-empty slots
// with a zero flag are re-armed via KizunagramStoreChartEntry. Afterwards rebuild the
// arts set when any group is dirty or a claim happened, mirror it into the
// type-3/type-8 global tables, and tick SysWinLog_SweepSlotPressure.
int cf::CtrlObjectParamEntry::reapplyArtsSet() {
    int learned = 0;
    if (field_00 >= 9) return 0;
    if (field_00 == 3 && cf::CfGameManager::getQueuedFileEventCount() >= 0x1D) return 0;

    int row = mStatusTable.field_0x89C;
    int points = mStatusTable.data888[row];
    BdatHeader* table = ::cf::CfBdat::spBtlPsvSkillFileData;
    for (int g = 0; g < 11; g++) {
        CPcKizunaSlot* group = &mStatusTable.slots[g];
        for (int s = 0; s < 5; s++) {
            if (group->entries[s + 1].word == 0 && row == g) {
                int idx = s + row * 5 + (field_00 - 1) * 25 + 1;
                int cost = BdatValue::toU8(getBdatStringColumnValue(table, "point_PP", idx)) * 100;
                if (cost <= points) {
                    mStatusTable.AddRowSp(mStatusTable.field_0x89C, -cost);
                    mStatusTable.KizunagramStoreTotalEntry(row, s + 1, idx);
                    reapplyArtsSet();
                    points = mStatusTable.data888[mStatusTable.field_0x89C];
                    learned = 1;
                }
                break;
            } else if (group->entries[s + 1].word != 0 && group->entries[s + 1].field04 == 0) {
                mStatusTable.KizunagramStoreChartEntry(g, s + 1, group->entries[s + 1].word);
            }
        }
    }
    if (mStatusTable.slots[mStatusTable.field_0x89C].entries[0].field04 == 0 || learned != 0) {
        mStatusTable.KizunagramRebuildSlotList();
    }
    // Characters 3 and 8 share one chart: mirror it into the other's entry
    // and restamp that copy's character row key.
    if (field_00 == 3) {
        cf::CtrlObjectParamEntry* other = &spCtrlObjectParamWork->entries[8];
        other->mStatusTable.DeepCopy(&mStatusTable);
        other->mStatusTable.field_0x86C = 8;
    }
    if (field_00 == 8) {
        cf::CtrlObjectParamEntry* other = &spCtrlObjectParamWork->entries[3];
        other->mStatusTable.DeepCopy(&mStatusTable);
        other->mStatusTable.field_0x86C = 3;
    }
    SysWinLog_SweepSlotPressure();
    return learned;
}

// -- CtrlObjectParam_WriteArtsSlotIn (us-800a36b0) -------------------------------------------
// Arts-slot write-in: read the source row's 12-bit arts type (top bits of
// the u16 at +4) plus seven bdat columns (ids/levels/flags), scan the source
// row's 2x4 slots for a matching id (honoring the two byte flags v5/v6),
// fall back to the first empty slot of the destination table, then stamp the
// slot: id, byte flags, level, a level bump from the row header, the two
// flag bits, and a clamped level field (+8 or +0xA depending on v4).

void CtrlObjectParam_WriteArtsSlotIn(cf::CBattleStateArtsTable* table,
                              CItemRec* srcRow, int value) {
    u32 type = srcRow->mSlot.hi;
    if (type == 0) return;
    BdatHeader* bdat = ::cf::CfBdat::spBtlSkillListFileData;
    u16 id = BdatValue::toU16(getBdatStringColumnValue(bdat, "rvs_status", type));
    int v2 = BdatValue::toU8(getBdatStringColumnValue(bdat, "atr_type", type));
    u16 cap = BdatValue::toU16(getBdatStringColumnValue(bdat, "max", type));
    int v4 = BdatValue::toU8(getBdatStringColumnValue(bdat, "val_type", type));
    u8 v5 = BdatValue::toU8(getBdatStringColumnValue(bdat, "accum", type));
    u8 v6 = BdatValue::toU8(getBdatStringColumnValue(bdat, "attach", type));
    getBdatStringColumnValue(bdat, "name", type);
    if (v2 == 0) return;

    // A slot matches when it holds the same id and (v6 == 0, or its flag bit
    // equals `value` while v5 is set); otherwise take the first empty slot.
    int i;
    for (i = 0; i < 8; i++) {
        cf::CBattleStateSrcEntry* s = &table->entries[i];
        if (id == s->unk04 && (v6 == 0 || (value == s->flag && v5 != 0))) {
            break;
        }
    }
    if (i == 8) {
        for (i = 0; i < 8; i++) {
            if (table->entries[i].unk00 == 0) break;
        }
    }

    cf::CBattleStateSrcEntry* slot = &table->entries[i];
    slot->unk00 = (u16)type;
    slot->unk02 = v2;
    slot->unk04 = id;
    slot->flag = value;
    slot->srcFlag = srcRow->mSlot.lo != 0;
    slot->unk0C = cap;
    slot->unk06 = (u16)(slot->unk06 + srcRow->mWord.mD);
    if (v4 == 0) {
        s32 sum = slot->unk08 + (s16)srcRow->mWord.mB;
        slot->unk08 = (sum > cap) ? cap : sum;
    } else {
        s32 sum = slot->unk0A + (s16)srcRow->mWord.mB;
        slot->unk0A = (sum > cap) ? cap : sum;
    }
}

void cf::CtrlObjectParamEntry::recollectArtsRows() {
    // Re-collect the arts rows: clear the stack arts table, fold in every row
    // of the +0x26 arts item (flag 1), then one row per equip slot
    // (+0x1C..+0x24, flag 0), and hand the table to the +0x184 sub-object's
    // slot-0x6C hook (and the actor's, when one exists).
    cf::CBattleStateArtsTable table;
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
    static_cast<cf::CBattleState*>(&mParam)->CBattleState_applyArtsTable(table.entries);
    cf::CfObjectActor* actor = findObjB28ById(field_00);
    if (actor != 0) {
        actor->CBattleState_applyArtsTable(table.entries);
    }
}

u32 cf::CtrlObjectParamEntry::getCurrentRowKey() {
    return equip.stats[5].field_1C;
}

int cf::CtrlObjectParamEntry::getRowColumnByte() {
    // bdat column lookup: item/weapon table (::cf::CfBdat::spItmWpnListFileData), column name
    // "wpn_type", row key at +0xC of the object; the returned
    // column value is truncated to a byte via a memory round-trip (retail
    // stw r3,8(sp); lbz r3,8(sp)) -- deref-of-storage, not a cast (the cast
    // folds to rlwinm).
    u32 v = getBdatStringColumnValue(::cf::CfBdat::spItmWpnListFileData,
                                     "wpn_type", field_02[5]);
    return BdatValue::toU8(v);
}

void CtrlObjectParam_RefreshAllEquipImpls() {
    // Refresh every item instance in the equip rows for character rows
    // 1..13: resolve each valid slot entry and run the impl's 0x48 hook.
    // Recipe variant: advance a row-typed cursor manually; both reads share
    // the address computation (single IV at the row base) while keeping
    // retail's +0x1C load displacement.
    CItemData* inst;
    int j;
    cf::CtrlObjectParamEntry* vp;
    for (u32 row = 1; row <= 13; ++row) {
        // Mutate the loaded global so the add stays on r3 (lwz dest)
        // instead of coalescing into the cursor (add r29 / addi r29).
        u8* p = reinterpret_cast<u8*>(spCtrlObjectParamWork);
        p += (u16)row * 0x3DD4;
        vp = reinterpret_cast<cf::CtrlObjectParamEntry*>(p + 0x41F0);
        for (j = 0; j <= 5; ++j) {
            // Element reference for the test; the call re-reads the slot.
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
    // Look a character up in the party's equip slots: walk the 9 party ids
    // (arr1 + arr2); for each non-empty one, walk its 6 equip entries and
    // compare the resolved item instance against arg.
    cf::CtrlObjectParamWork* work = spCtrlObjectParamWork;
    if (arg != 0) {
        int* ids = work->party.ids.arr1;
        for (int i = 0; i < 9; ++i) {
            if (ids[i] != 0) {
                cf::CtrlObjectParamEntry* row =
                    &spCtrlObjectParamWork->entries[(u16)ids[i]];
                for (int j = 0; j <= 5; ++j) {
                    CItemData* inst = row->equip.getItem(j);
                    if (inst == arg) {
                        return ids[i];
                    }
                }
            }
        }
    }
    return 0;
}

int cf::CObjectParam::CObjectParam_hasObjectName() {
    return this->field_30 != 0 ? 1 : 0;
}

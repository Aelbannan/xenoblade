#pragma once

#include <types.h>

struct CItemData;
struct BdatFileData;

// Owner of a gem socketed for a party member (one per member sub-slot):
// the equipment slot holding it (+1; 0 = empty) and the gem index inside it.
struct CItemGemOwner {
    /* 0x0 */ s8 mSlot;
    /* 0x1 */ s8 mGem;
};

// Item-block accessors defined in CItem.cpp.
CItemData* CItemBlock_getKindSlot(s32 kind, u32 index, u32 slot);
CItemGemOwner* CItemBlock_getGemOwner(u32 index, u32 slot);

// The party's money (item block +0x120E8), clamped to 999999999.
void CItemBlock_setMoney(u32 value);
void CItemBlock_addMoney(u32 value);
u32 CItemBlock_getMoney();


// Item-record helpers shared with other units (defined in CItem.cpp).
// Set/clear the per-family flag bit v (1..11).
void CItem_famFlag(u32 v, u32 set);
u32 CItemBlock_testKindFlag(u32 v, u32 kind);
// Item-slot randomizer: counts non-empty slots for a kind.
s32 CItem_slotCnt(u32 kind);
void CItemBlock_setFlag120EC(int index, short value);
u32 CItemBlock_countKindSlots(u16 arg);
// Count the zero records in a kind's list (minus the randomizer result for
// categories 2..8).
s32 CItemBlock_countEmpty(u32 arg);
// Item record lookup by kind + entry id.
CItemData* CItem_kindPtr(u32 kind, s16 idx);
// Item-family BDAT resolver: returns the family's BDAT handle and writes the
// kind/row sub-ids into outA/outB.
BdatFileData* CItem_resolveFamilyBdat(u32 v, u16* outA, u16* outB);
u32 CItem_sumFamilyByte6(u32 family);
CItemData* CItem_findOrCreateRec(u32 a, s16* pOut1, u32 b, u32* pOut2);
CItemData* CItem_thunkAllocRecord(u32 a, u32 b);
// Locate the record whose family id matches (null when none).
CItemData* CItem_findRecByFamily(u32 family);
s32 CItem_consumeFamilyCnt(u32 family, s32 count);

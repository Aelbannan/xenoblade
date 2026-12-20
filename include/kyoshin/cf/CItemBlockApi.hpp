#pragma once

#include <types.h>

// Item-block accessors defined in CItem.cpp.
void* CItemBlock_getKindSlot(s32 kind, u32 index, u32 slot);
char* CItemBlock_getSlotU16(u32 index, u32 slot);

// The party's money (item block +0x120E8), clamped to 999999999.
void CItemBlock_setMoney(u32 value);
void CItemBlock_addMoney(u32 value);
u32 CItemBlock_getMoney();

struct CItemData;
struct CItemExt;

// Item-record helpers shared with other units (defined in CItem.cpp).
// Recount a record's stack from its family data.
void CItem_reCount(CItemExt* rec);
// Set the item's rank through its CItemImpl (vtable +0x0C).
void CItemData_callVf0C(CItemData* rec, u32 arg);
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
CItemExt* CItem_kindPtr(u32 kind, s16 idx);
// Item-family BDAT resolver: returns the family's BDAT handle and writes the
// kind/row sub-ids into outA/outB.
void* CItem_resolveFamilyBdat(u32 v, void* outA, void* outB);
u32 CItem_sumFamilyByte6(u32 family);
void CItem_initKind9Rec(CItemData* rec, u16 id);
void CItemData_enableFamFlag(CItemData* rec, u32 a);
CItemExt* CItem_findOrCreateRec(u32 a, s16* pOut1, u32 b, u32* pOut2);
CItemExt* CItem_thunkAllocRecord(u32 a, u32 b);
// Locate the record whose family id matches (null when none).
CItemExt* CItem_findRecByFamily(u32 family);
CItemExt* CItemData_lookupOrAlloc(CItemData* obj, s16* pOut);
s32 CItem_consumeFamilyCnt(u32 family, s32 count);
void CItem_initSlot(CItemData* rec, u32 family, u32 row, u16 kind);

#pragma once

#include <types.h>

// Item-block accessors defined in CItem.cpp.
void* CItemBlock_getKindSlot(s32 kind, u32 index, u32 slot);
char* CItemBlock_getSlotU16(u32 index, u32 slot);

// The party's money (item block +0x120E8), clamped to 999999999.
void CItemBlock_setMoney(u32 value);
void CItemBlock_addMoney(u32 value);
u32 CItemBlock_getMoney();

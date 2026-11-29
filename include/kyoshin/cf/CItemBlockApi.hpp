#pragma once

#include <types.h>

// Item-block accessors defined in CItem.cpp.
void* CItemBlock_getKindSlot(s32 kind, u32 index, u32 slot);
char* CItemBlock_getSlotU16(u32 index, u32 slot);

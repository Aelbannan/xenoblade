#pragma once

#include <types.h>

namespace cf {
struct CtrlObjectParamSwap;
struct CtrlObjectParamArtsList;
struct CtrlObjectParamArtsView;
struct CtrlObjectParamEntry;
}

// Canonical C++ declarations for the free helpers defined in CtrlObjectParam.cpp.
void CtrlObjectParam_WriteU16RowEntry(cf::CtrlObjectParamEntry* table, u16 index, u16 value);
int CtrlObjectParam_SwapSlotValues(cf::CtrlObjectParamSwap* self, unsigned int a, unsigned int b);
void CtrlObjectParam_SetItemBitFlag(unsigned int idx, int flag);
void CtrlObjectParam_SetStateBitFlag(unsigned int idx, int flag);
u32 CtrlObjectParam_GetArtsListMaxSize(cf::CtrlObjectParamArtsList* list);
// Block-list allocator: buffers are handed out and taken back as data pointers
// (row + 0x20). The allocators' third argument is passed by every caller but
// never read.
extern "C" void CtrlObjectParam_InitArtsListEntry(cf::CtrlObjectParamArtsList* list, void* buf, u32 size, u32 id);
extern "C" void* CtrlObjectParam_AllocArtsListNode(cf::CtrlObjectParamArtsList* list, u32 size, u32 flags);
extern "C" void* func_800A36A4(cf::CtrlObjectParamArtsList* list, u32 size, u32 flags);
extern "C" void CtrlObjectParam_MergeArtsListNode(cf::CtrlObjectParamArtsList* list, void* data);
extern "C" u32 CtrlObjectParam_GetArtsListTotalSize(cf::CtrlObjectParamArtsList* list);
extern "C" int CtrlObjectParam_WriteArtsListEntry(cf::CtrlObjectParamArtsList* list, void* data, u32 index, u32 value);
extern "C" cf::CtrlObjectParamEntry* CtrlObjectParam_GetCharEntry(u32 idx);
// Rebuild the entry's arts rows from its equipped items.
extern "C" void CtrlObjectParam_RecollectArtsRows(cf::CtrlObjectParamEntry* entry);
// Resolved bdat item for an equip slot's row id (0xFFFF = empty).
extern "C" u32 func_8009E120(cf::CtrlObjectParamEntry* entry, u16 slot);
// Equip-slot write: item index into shortArr[index] (-1 clears the slot).
extern "C" void CtrlObjectParam_WriteEquipSlotValue(cf::CtrlObjectParamEntry* entry, u32 index, s32 value);
// Equip-slot setters for slots 0/1/4/5 (slots 2/3 are CtrlObjectParamEntry members).
extern "C" void CtrlObjectParam_SetEquipSlot0(cf::CtrlObjectParamEntry* entry, s32 item);
extern "C" void CtrlObjectParam_SetEquipSlot1(cf::CtrlObjectParamEntry* entry, s32 item);
extern "C" void CtrlObjectParam_SetEquipSlot4(cf::CtrlObjectParamEntry* entry, s32 item);
extern "C" void CtrlObjectParam_SetEquipSlot5(cf::CtrlObjectParamEntry* entry, s32 item);
extern "C" void* CtrlObjectParam_GetArtsStatsRow(void* rows, u32 index);
// Current arts row key of a character entry (stats[5] +0x1C).
extern "C" u32 CtrlObjectParam_GetCurrentRowKey(void* entry);
extern "C" int* CtrlObjectParam_GetSlotTableBase();
void CtrlObjectParam_SyncParamFromActor(void* self);

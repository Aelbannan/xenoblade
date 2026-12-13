#pragma once

#include <types.h>

namespace cf {
struct CtrlObjectParamU16RowTable;
struct CtrlObjectParamSwap;
struct CtrlObjectParamArtsList;
struct CtrlObjectParamArtsView;
struct CtrlObjectParamEntry;
}

// Canonical C++ declarations for the free helpers defined in CtrlObjectParam.cpp.
void CtrlObjectParam_WriteU16RowEntry(cf::CtrlObjectParamU16RowTable* table, u16 index, u16 value);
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
extern "C" void* CtrlObjectParam_GetArtsStatsRow(void* rows, u32 index);
// Current arts row key of a character entry (stats[5] +0x1C).
extern "C" u32 CtrlObjectParam_GetCurrentRowKey(void* entry);
extern "C" int* CtrlObjectParam_GetSlotTableBase();
void CtrlObjectParam_SyncParamFromActor(void* self);

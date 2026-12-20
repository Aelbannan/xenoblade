#pragma once

#include <types.h>

namespace cf {
struct CtrlObjectParamSlots;
struct CtrlObjectParamArtsList;
struct CtrlObjectParamArtsView;
struct CtrlObjectParamEntry;
struct CtrlObjectParamEquipStats;
struct CtrlObjectParamArtsBlock;
}
struct CItemData;

// Canonical C++ declarations for the free helpers defined in CtrlObjectParam.cpp.
void CtrlObjectParam_SetItemBitFlag(unsigned int idx, int flag);
void CtrlObjectParam_SetStateBitFlag(unsigned int idx, int flag);
u32 CtrlObjectParam_GetArtsListMaxSize(cf::CtrlObjectParamArtsList* list);
int CtrlObjectParam_GetItemBitFlag(unsigned int idx);
int CtrlObjectParam_GetStateBitFlag(unsigned int idx);
void CtrlObjectParam_SetWorkTailValue(unsigned long val);
u32 CtrlObjectParam_FindCharByItemInst(CItemData* inst);
char* func_8009EB2C(u16 arg1, u16 arg2, const char* srcStr);
// Block-list allocator: buffers are handed out and taken back as data pointers
// (row + 0x20). The allocators' third argument is passed by every caller but
// never read.
void* func_800A36A4(cf::CtrlObjectParamArtsList* list, u32 value, u32 flags);
void CtrlObjectParam_InitArtsListEntry(cf::CtrlObjectParamArtsList* list, void* buf, u32 size, u32 id);
void* CtrlObjectParam_AllocArtsListNode(cf::CtrlObjectParamArtsList* list, u32 value, u32 flags);
void CtrlObjectParam_MergeArtsListNode(cf::CtrlObjectParamArtsList* list, void* target);
u32 CtrlObjectParam_GetArtsListTotalSize(cf::CtrlObjectParamArtsList* list);
int CtrlObjectParam_WriteArtsListEntry(cf::CtrlObjectParamArtsList* list, void* target, u32 index, u32 value);
cf::CtrlObjectParamEntry* CtrlObjectParam_GetCharEntry(u32 idx);
cf::CtrlObjectParamSlots* CtrlObjectParam_GetSlotTableBase();

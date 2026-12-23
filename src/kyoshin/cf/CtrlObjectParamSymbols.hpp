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
int CtrlObjectParam_GetItemBitFlag(unsigned int idx);
int CtrlObjectParam_GetStateBitFlag(unsigned int idx);
void CtrlObjectParam_SetWorkTailValue(unsigned long val);
// Progress of the four conditions of one quest route.
typedef s8 QuestRouteCells[4];
QuestRouteCells* CtrlObjectParam_GetItemSlotEntry(int idx);
u32 CtrlObjectParam_FindCharByItemInst(CItemData* inst);
char* func_8009EB2C(u16 arg1, u16 arg2, const char* srcStr);
cf::CtrlObjectParamEntry* CtrlObjectParam_GetCharEntry(u16 idx);
cf::CtrlObjectParamSlots* CtrlObjectParam_GetSlotTableBase();

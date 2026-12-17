#pragma once

// Canonical declarations for the C++ helpers defined in code_8025FB10.cpp.
// The object layouts belong to that TU; callers only need opaque pointers so
// the mangled linker names are emitted from these real C++ signatures.

#include <types.h>

class CView;
namespace cf {
class CActorParamStatusTable;
}

s32 IdTable_SumValues(cf::CActorParamStatusTable* obj, int index);
s32 IdTable_MaxValueC(cf::CActorParamStatusTable* obj, int index);
f32 IdTable_MaxValue10(cf::CActorParamStatusTable* obj, int index);
void Counter_AddClamped(cf::CActorParamStatusTable* obj, int index, int value);
void Counter_SetClamped(cf::CActorParamStatusTable* obj, int index, int value);
// Retail symbol is the plain C name Counter_TestBit (config/us/symbols.txt).
extern "C" int Counter_TestBit(cf::CActorParamStatusTable* obj, u32 index);
void Counter884_AddClamped(cf::CActorParamStatusTable* obj, int delta);
void Counter884_SetClamped(u8* obj, int value);
void TextState_Init(CView* arg);
void TextState_Reset(int arg);
// Status-table sum accessors keep plain C names in retail (config/us/symbols.txt).
extern "C" bool IdTable_GetSum(cf::CActorParamStatusTable* obj, int index, s32* outSum);
extern "C" bool IdTable_GetSumMax(cf::CActorParamStatusTable* obj, int index, s32* outSum, s32* outMax);
extern "C" bool IdTable_QuerySumFloat(cf::CActorParamStatusTable* obj, int index, s32* outSum, f32* outFloat);
extern "C" bool IdTable_QuerySumMaxFloat(cf::CActorParamStatusTable* obj, int index, s32* outSum, s32* outMax,
                                         f32* outFloat);

inline void IdTable_ApplyBonusPercent(cf::CActorParamStatusTable* obj, int index, int& rate) {
    cf::CActorParamStatusTable* table = obj;
    if (Counter_TestBit(table, index) != 0) {
        rate = IdTable_SumValues(table, index) + 100;
    }
}

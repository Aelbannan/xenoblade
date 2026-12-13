#pragma once

#include <types.h>

void CTaskGame_setLoadScreen(int, int);
extern "C" void CtrlRemote_SetSharedBit(u32, u32);
// Unmangled retail symbol (not CtrlObjectParam_GetSlotTableBase__Fv).
namespace cf { struct CtrlObjectParamSlots; }
extern "C" cf::CtrlObjectParamSlots* CtrlObjectParam_GetSlotTableBase();
void func_8009E574(int*, int, int, int);

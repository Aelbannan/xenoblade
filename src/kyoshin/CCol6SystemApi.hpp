#pragma once

#include <types.h>

// Thin owner-API header for kyoshin/CCol6System (declarations mirror the
// canonical copies in CCol6System.hpp).
void Col6_ClearGlobals_D0B8();
int Col6_ScanItemSlots_D310();
void Col6_ReserveBoxSlot_D3A0();

class CProcess;
class CScn;
class CCol6Hint;
class CCol6System;
CCol6Hint* col6HintAlloc(CProcess* pParent, CScn* pScene);
CCol6System* col6SysCreate(CProcess* pParent, CScn* pScene);

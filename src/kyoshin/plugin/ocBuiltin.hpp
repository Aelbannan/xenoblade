#pragma once

#include "monolib/vm/yvm2.h"

// "builtin" OC selectors (sBuiltinSelectors in ocBuiltin.cpp).
int isExistProperty(VMThread* pThread, int r4, OCData* pOC);
int isExistSelector(VMThread* pThread, int r4, OCData* pOC);
int getOCName(VMThread* pThread, int r4, OCData* pOC);
void ocBuiltinRegist();

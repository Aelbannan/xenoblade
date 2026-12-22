#pragma once

#include "monolib/vm/yvm2.h"

// "builtin" OC selectors (sBuiltinSelectors in ocBuiltin.cpp).
int isExistProperty(VMThread* pThread, int handle, OCData* pOC);
int isExistSelector(VMThread* pThread, int handle, OCData* pOC);
int getOCName(VMThread* pThread, int handle, OCData* pOC);
void ocBuiltinRegist();

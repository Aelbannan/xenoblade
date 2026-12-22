#pragma once

#include <types.h>
#include "monolib/vm/yvm_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void vmCodePut(VMThread* pThread, u8 code);
void vmStackDump(VMThread* pThread);
void vmPackageDump(void);
void vmThreadDump(void);

#ifdef __cplusplus
}
#endif

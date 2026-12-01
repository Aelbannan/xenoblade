#pragma once

#include <types.h>

// Kyoshin heap-region singleton accessors (defined in code_800A75FC.cpp).

// Allocation handle of the common-archive heap region (state field +0x44);
// callers pass it straight to CDeviceFile::readCommonArchiveFile.
int KyoshinHeap_GetField44();

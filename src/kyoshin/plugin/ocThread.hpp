#pragma once

#include "monolib/vm/yvm2.h"

/* Plugin entry points (script-facing); bodies in ocThread.cpp. */
int thread(VMThread* pThread, int unused, u32 subType);
void ocThreadRegist();

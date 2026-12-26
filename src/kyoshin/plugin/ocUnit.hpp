#pragma once

#include "monolib/vm/yvm2.h"

void ocUnitRegist();

bool isValid();
int walkR(VMThread* pThread, int handle);
int onEvent(VMThread* pThread, int handle);

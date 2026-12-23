#pragma once

#include "monolib/vm/yvm2.h"

// Optional trailing arguments: read the one at idx, or take the default when the script leaves it
// out. idx steps past it either way.
static inline int getOptInt(VMThread* pThread, int& idx, int def) {
    int value;
    if (vmArgOmitChk(pThread, idx)) {
        value = def;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        value = vmArgIntGet(idx, arg);
    }
    return value;
}

static inline const char* getOptString(VMThread* pThread, int& idx, const char* def) {
    const char* value;
    if (vmArgOmitChk(pThread, idx)) {
        value = def;
        idx++;
    } else {
        VMArg* arg = vmArgPtrGet(pThread, idx++);
        value = vmArgStringGet(idx, arg);
    }
    return value;
}

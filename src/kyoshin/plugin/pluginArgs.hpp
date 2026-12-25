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

// name-guess: a number with 12 bits of fraction, still to be divided by 4096.
static inline float getOptFixed(VMThread* pThread, int& idx, float def) {
    if (vmArgOmitChk(pThread, idx)) {
        idx++;
        return def;
    }
    VMArg* arg = vmArgPtrGet(pThread, idx++);
    return (float)vmArgFixedGet(idx, arg);
}

// name-guess: argument `n`, or the default when the script leaves it out.
static inline int getIntArg(VMThread* pThread, int n, int def) {
    int value;
    if (vmArgOmitChk(pThread, n)) {
        value = def;
    } else {
        value = vmArgIntGet(n + 1, vmArgPtrGet(pThread, n));
    }
    return value;
}

static inline int getFixedArg(VMThread* pThread, int n, int def) {
    int value;
    if (vmArgOmitChk(pThread, n)) {
        value = def;
    } else {
        value = vmArgFixedGet(n + 1, vmArgPtrGet(pThread, n));
    }
    return value;
}

static inline int getBoolArg(VMThread* pThread, int n, bool def) {
    int value;
    if (vmArgOmitChk(pThread, n)) {
        value = def;
    } else {
        value = vmArgBoolGet(n + 1, vmArgPtrGet(pThread, n));
    }
    return value;
}

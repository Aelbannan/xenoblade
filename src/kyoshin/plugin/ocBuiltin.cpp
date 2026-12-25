#include "kyoshin/plugin/ocBuiltin.hpp"
#include <cstring>

extern "C" {
void vmBuiltinOCRegist(OCData* pOC);
}

int isExistProperty(VMThread* pThread, int handle, OCData* pOC) {
    VMArg arg;
    VMArg* ptr = vmArgPtrGet(pThread, 1);
    const char* name = vmArgStringGet(2, ptr);
    u32 result = vmPropertySearch(pOC, name);
    arg.type = !((result >> 31) ^ 1) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &arg);
    return 1;
}

int isExistSelector(VMThread* pThread, int handle, OCData* pOC) {
    VMArg arg;
    VMArg* ptr = vmArgPtrGet(pThread, 1);
    const char* name = vmArgStringGet(2, ptr);
    u32 result = vmSelectorSearch(pOC, name);
    arg.type = !((result >> 31) ^ 1) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &arg);
    return 1;
}

int getOCName(VMThread* pThread, int handle, OCData* pOC) {
    VMArg arg;
    arg.type = VM_TYPE_STRING;
    arg.unk2 = strlen(pOC->name);
    arg.value.pointerVal = (void*)pOC->name;
    vmRetValSet(pThread, &arg);
    return 1;
}

// name-guess
OCSelector sBuiltinSelectors[4] = {
    { "isExistProperty", (OCSelectorFunc)isExistProperty, 0 },
    { "isExistSelector", (OCSelectorFunc)isExistSelector, 0 },
    { "getOCName", (OCSelectorFunc)getOCName, 0 },
    { 0, 0, 0 },
};

// name-guess
OCData sBuiltinData[1] = {
    { "builtin", 0, 0, sBuiltinSelectors },
};

void ocBuiltinRegist() {
    vmBuiltinOCRegist(sBuiltinData);
}

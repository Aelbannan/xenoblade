#include "kyoshin/plugin/ocBuiltin.hpp"
#include <cstring>

int isExistProperty(VMThread* pThread, int handle, OCData* pOC) {
    VMArg arg;
    VMArg* ptr = vmArgPtrGet(pThread, 1);
    const char* name = vmArgStringGet(2, ptr);
    int result = vmPropertySearch(pOC, name);
    int exists = result >= 0;
    arg.type = (exists == 0) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &arg);
    return 1;
}

int isExistSelector(VMThread* pThread, int handle, OCData* pOC) {
    VMArg arg;
    VMArg* ptr = vmArgPtrGet(pThread, 1);
    const char* name = vmArgStringGet(2, ptr);
    int result = vmSelectorSearch(pOC, name);
    int exists = result >= 0;
    arg.type = (exists == 0) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &arg);
    return 1;
}

int getOCName(VMThread* pThread, int handle, OCData* pOC) {
    VMArg arg;
    arg.type = VM_TYPE_STRING;
    arg.aux = strlen(pOC->name);
    arg.value.pointerVal = (void*)pOC->name;
    vmRetValSet(pThread, &arg);
    return 1;
}

// name-guess
OCSelector sBuiltinSelectors[4] = {
    { "isExistProperty", (OCSelectorFunc)isExistProperty, 0 },
    { "isExistSelector", (OCSelectorFunc)isExistSelector, 0 },
    { "getOCName", (OCSelectorFunc)getOCName, 0 },
    { nullptr, nullptr, 0 },
};

// name-guess
OCData sBuiltinData[1] = {
    { "builtin", nullptr, nullptr, sBuiltinSelectors },
};

void ocBuiltinRegist() {
    vmBuiltinOCRegist(sBuiltinData);
}

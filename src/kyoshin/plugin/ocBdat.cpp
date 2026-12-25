// kyoshin/plugin/ocBdat: the "bdat" script object.

#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/vm/yvm2.h"
#include <string.h>

void Bdat_WriteVmArg_B800(VMArg* out, BdatValue* value, u32 type) {
    int valueType = type;
    u32 word = 0;
    switch (valueType) {
    case 0:
        break;
    case 1:
        word = value->b;
        break;
    case 2:
        word = value->h;
        break;
    case 3:
        word = value->w;
        break;
    case 4:
        word = value->sb;
        break;
    case 5:
        word = value->s;
        break;
    case 6:
        word = value->w;
        break;
    case 7:
        out->type = VM_TYPE_STRING;
        out->unk2 = strlen(value->str);
        out->value.pointerVal = value->str;
        break;
    case 8:
        out->type = VM_TYPE_FIXED;
        out->value.uintVal = value->w;
        break;
    default:
        break;
    }
    if (valueType != 7 && valueType != 8) {
        out->type = VM_TYPE_INT;
        out->value.uintVal = word;
    }
}

int bdat(VMThread* pThread, void* /*unused*/, u16 unk) {
    const char* name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    VMArg result;
    result.type = VM_TYPE_OC;
    result.unk2 = unk;
    result.value.pointerVal = CBdat::getFP(name);
    vmRetValSet(pThread, &result);
    return 1;
}

int getVal(VMThread* pThread, void* bdat) {
    const char* col = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int row = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    u32 word = getBdatStringColumnValue(static_cast<BdatHeader*>(bdat), col, row).w;
    u32 type = CBdat::getElemType(static_cast<BdatHeader*>(bdat), col);
    VMArg result;
    BdatValue value;
    value.w = word;
    Bdat_WriteVmArg_B800(&result, &value, type);
    vmRetValSet(pThread, &result);
    return 1;
}

int getArrayVal(VMThread* pThread, void* bdat) {
    const char* col = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int row = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int index = vmArgIntGet(4, vmArgPtrGet(pThread, 3));
    u32 word = CBdat::queryCell(static_cast<BdatHeader*>(bdat), col, row, index);
    u32 type = CBdat::getElemType(static_cast<BdatHeader*>(bdat), col);
    VMArg result;
    BdatValue value;
    value.w = word;
    Bdat_WriteVmArg_B800(&result, &value, type);
    vmRetValSet(pThread, &result);
    return 1;
}

int getArrayCount(VMThread* pThread, void* bdat) {
    const char* col = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getArrayCount(static_cast<BdatHeader*>(bdat), col);
    vmRetValSet(pThread, &result);
    return 1;
}

int getVarType(VMThread* pThread, void* bdat) {
    const char* col = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getElemType(static_cast<BdatHeader*>(bdat), col);
    vmRetValSet(pThread, &result);
    return 1;
}

int getIdCount(VMThread* pThread, void* bdat) {
    VMArg result;

    result.type = VM_TYPE_INT;
    result.value.uintVal = Bdat_GetMaxRow_B1EC(static_cast<BdatHeader*>(bdat));
    vmRetValSet(pThread, &result);
    return 1;
}

int getIdTop(VMThread* pThread, void* bdat) {
    VMArg result;

    result.type = VM_TYPE_INT;
    result.value.uintVal = Bdat_GetRowBase_B41C(static_cast<BdatHeader*>(bdat));
    vmRetValSet(pThread, &result);
    return 1;
}

int getFlagVal(VMThread* pThread, void* bdat) {
    const char* col1 = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int row = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    const char* col2 = vmArgStringGet(4, vmArgPtrGet(pThread, 3));
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getFlagValue(static_cast<BdatHeader*>(bdat), col1, row, col2);
    vmRetValSet(pThread, &result);
    return 1;
}

// name-guess: .data selector array at 0x80524DE0, seven script-visible
// selectors followed by the retail null terminator.
OCSelector sBdatSelectors[8] = {
    { "getVal", (OCSelectorFunc)getVal, 0 },
    { "getArrayVal", (OCSelectorFunc)getArrayVal, 0 },
    { "getArrayCount", (OCSelectorFunc)getArrayCount, 0 },
    { "getVarType", (OCSelectorFunc)getVarType, 0 },
    { "getIdCount", (OCSelectorFunc)getIdCount, 0 },
    { "getIdTop", (OCSelectorFunc)getIdTop, 0 },
    { "getFlagVal", (OCSelectorFunc)getFlagVal, 0 },
    { 0, 0, 0 },
};

// name-guess: .data root OCData at 0x80524E40 registered by ocBdatRegist.
OCData sBdatData[1] = {
    { "bdat", (OCCtorFunc)bdat, 0, sBdatSelectors },
};

void ocBdatRegist() {
    vmOCRegist(sBdatData);
}

// kyoshin/plugin/ocBdat: the "bdat" script object.

#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/vm/yvm2.h"
#include <string.h>

void writeBdatVmArg(VMArg* out, BdatValue* value, u32 type) {
    int valueType = type;
    u32 word = 0;
    switch (valueType) {
    case BDAT_CELL_NONE:
        break;
    case BDAT_CELL_U8:
        word = value->b;
        break;
    case BDAT_CELL_U16:
        word = value->h;
        break;
    case BDAT_CELL_U32:
        word = value->w;
        break;
    case BDAT_CELL_S8:
        word = value->sb;
        break;
    case BDAT_CELL_S16:
        word = value->s;
        break;
    case BDAT_CELL_S32:
        word = value->w;
        break;
    case BDAT_CELL_STRING:
        out->type = VM_TYPE_STRING;
        out->aux = strlen(value->str);
        out->value.pointerVal = value->str;
        break;
    case BDAT_CELL_FIXED:
        out->type = VM_TYPE_FIXED;
        out->value.uintVal = value->w;
        break;
    default:
        break;
    }
    if (valueType != BDAT_CELL_STRING && valueType != BDAT_CELL_FIXED) {
        out->type = VM_TYPE_INT;
        out->value.uintVal = word;
    }
}

int bdat(VMThread* pThread, void* /*unused*/, u16 unk) {
    const char* name = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    VMArg result;
    result.type = VM_TYPE_OC;
    result.aux = unk;
    result.value.pointerVal = CBdat::getFP(name);
    vmRetValSet(pThread, &result);
    return 1;
}

int getVal(VMThread* pThread, BdatHeader* bdat) {
    const char* col = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int row = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    u32 word = getBdatStringColumnValue(bdat, col, row).w;
    u32 type = CBdat::getElemType(bdat, col);
    VMArg result;
    BdatValue value;
    value.w = word;
    writeBdatVmArg(&result, &value, type);
    vmRetValSet(pThread, &result);
    return 1;
}

int getArrayVal(VMThread* pThread, BdatHeader* bdat) {
    const char* col = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int row = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    int index = vmArgIntGet(4, vmArgPtrGet(pThread, 3));
    u32 word = CBdat::queryCell(bdat, col, row, index);
    u32 type = CBdat::getElemType(bdat, col);
    VMArg result;
    BdatValue value;
    value.w = word;
    writeBdatVmArg(&result, &value, type);
    vmRetValSet(pThread, &result);
    return 1;
}

int getArrayCount(VMThread* pThread, BdatHeader* bdat) {
    const char* col = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getArrayCount(bdat, col);
    vmRetValSet(pThread, &result);
    return 1;
}

int getVarType(VMThread* pThread, BdatHeader* bdat) {
    const char* col = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getElemType(bdat, col);
    vmRetValSet(pThread, &result);
    return 1;
}

int getIdCount(VMThread* pThread, BdatHeader* bdat) {
    VMArg result;

    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getMaxRow(bdat);
    vmRetValSet(pThread, &result);
    return 1;
}

int getIdTop(VMThread* pThread, BdatHeader* bdat) {
    VMArg result;

    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getRowBase(bdat);
    vmRetValSet(pThread, &result);
    return 1;
}

int getFlagVal(VMThread* pThread, BdatHeader* bdat) {
    const char* col1 = vmArgStringGet(2, vmArgPtrGet(pThread, 1));
    int row = vmArgIntGet(3, vmArgPtrGet(pThread, 2));
    const char* col2 = vmArgStringGet(4, vmArgPtrGet(pThread, 3));
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getFlagValue(bdat, col1, row, col2);
    vmRetValSet(pThread, &result);
    return 1;
}

// name-guess
OCSelector sBdatSelectors[8] = {
    { "getVal", (OCSelectorFunc)getVal, 0 },
    { "getArrayVal", (OCSelectorFunc)getArrayVal, 0 },
    { "getArrayCount", (OCSelectorFunc)getArrayCount, 0 },
    { "getVarType", (OCSelectorFunc)getVarType, 0 },
    { "getIdCount", (OCSelectorFunc)getIdCount, 0 },
    { "getIdTop", (OCSelectorFunc)getIdTop, 0 },
    { "getFlagVal", (OCSelectorFunc)getFlagVal, 0 },
    { nullptr, nullptr, 0 },
};

// name-guess
OCData sBdatData[1] = {
    { "bdat", (OCCtorFunc)bdat, nullptr, sBdatSelectors },
};

void ocBdatRegist() {
    vmOCRegist(sBdatData);
}

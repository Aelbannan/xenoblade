// kyoshin/plugin/ocBdat: the "bdat" script object.

#include "kyoshin/plugin/ocBdat.hpp"
#include "monolib/vm/yvm2.h"
#include <string.h>

void Bdat_WriteVmArg_B800(VMArg* out, BdatValue* value, u32 type){
    VMArg* outArg;
    BdatValue* valueArg;
    s32 typeArg;
    u32 local;

    outArg = out;
    valueArg = value;
    typeArg = static_cast<s32>(type);
    local = 0;
    switch (typeArg) {
    case 0:
        break;
    case 1:
        local = valueArg->b;
        break;
    case 2:
        local = valueArg->h;
        break;
    case 3:
        local = valueArg->w;
        break;
    case 4:
        local = static_cast<u32>(valueArg->sb);
        break;
    case 5:
        local = static_cast<u32>(static_cast<s32>(valueArg->s));
        break;
    case 6:
        local = valueArg->w;
        break;
    case 7:
        outArg->type = VM_TYPE_STRING;
        outArg->unk2 = static_cast<u16>(strlen(valueArg->str));
        outArg->value.pointerVal = valueArg->str;
        break;
    case 8:
        outArg->type = VM_TYPE_FIXED;
        outArg->value.uintVal = valueArg->w;
        break;
    default:
        break;
    }
    if (typeArg != 7 && typeArg != 8) {
        outArg->type = VM_TYPE_INT;
        outArg->value.uintVal = local;
    }
}

int bdat(VMThread* t, void* /*unused*/, u16 unk) {
    VMThread* thread;
    u16 unkArg;
    const char* name;
    VMArg result;

    thread = t;
    unkArg = unk;
    name = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    result.type = VM_TYPE_OC;
    result.unk2 = unkArg;
    result.value.pointerVal = getFP(name);
    vmRetValSet(thread, &result);
    return 1;
}

int getVal(VMThread* t, void* bdat){
    VMThread* thread;
    void* bdatTbl;
    const char* col;
    s32 idx;
    u32 dataSlot;
    u32 type;
    VMArg result;
    BdatValue value;

    thread = t;
    bdatTbl = bdat;
    col = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    idx = vmArgIntGet(3, vmArgPtrGet(thread, 2));
    dataSlot = getBdatStringColumnValue(bdatTbl, col, idx).w;
    type = CBdat::getElemType(bdatTbl, col);
    value.w = dataSlot;
    Bdat_WriteVmArg_B800(&result, &value, type);
    vmRetValSet(thread, &result);
    return 1;
}

int getArrayVal(VMThread* t, void* bdat){
    VMThread* thread;
    void* bdatTbl;
    s32 row;
    const char* col;
    s32 index;
    u32 dataSlot;
    u32 type;
    VMArg result;
    BdatValue value;

    thread = t;
    bdatTbl = bdat;
    col = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    row = vmArgIntGet(3, vmArgPtrGet(thread, 2));
    index = vmArgIntGet(4, vmArgPtrGet(thread, 3));
    dataSlot = CBdat::queryCell(bdatTbl, col, row, index);
    type = CBdat::getElemType(bdatTbl, col);
    value.w = dataSlot;
    Bdat_WriteVmArg_B800(&result, &value, type);
    vmRetValSet(thread, &result);
    return 1;
}

int getArrayCount(VMThread* t, void* bdat) {
    VMThread* thread;
    BdatHeader* bdatTbl;
    const char* col;
    VMArg result;

    thread = t;
    bdatTbl = static_cast<BdatHeader*>(bdat);
    col = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getArrayCount(bdatTbl, col);
    vmRetValSet(thread, &result);
    return 1;
}

int getVarType(VMThread* t, void* bdat) {
    VMThread* thread;
    BdatHeader* bdatTbl;
    const char* col;
    VMArg result;

    thread = t;
    bdatTbl = static_cast<BdatHeader*>(bdat);
    col = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getElemType(bdatTbl, col);
    vmRetValSet(thread, &result);
    return 1;
}

int getIdCount(VMThread* t, void* bdat) {
    VMArg result;

    result.type = VM_TYPE_INT;
    result.value.uintVal = Bdat_GetMaxRow_B1EC(bdat);
    vmRetValSet(t, &result);
    return 1;
}

int getIdTop(VMThread* t, void* bdat) {
    VMArg result;

    result.type = VM_TYPE_INT;
    result.value.uintVal = Bdat_GetRowBase_B41C(bdat);
    vmRetValSet(t, &result);
    return 1;
}

int getFlagVal(VMThread* t, void* bdat) {
    VMThread* thread;
    BdatHeader* bdatTbl;
    const char* col1;
    s32 row;
    const char* col2;
    VMArg result;

    thread = t;
    bdatTbl = static_cast<BdatHeader*>(bdat);
    col1 = vmArgStringGet(2, vmArgPtrGet(thread, 1));
    row = vmArgIntGet(3, vmArgPtrGet(thread, 2));
    col2 = vmArgStringGet(4, vmArgPtrGet(thread, 3));
    result.type = VM_TYPE_INT;
    result.value.uintVal = CBdat::getFlagValue(bdatTbl, col1, row, col2);
    vmRetValSet(thread, &result);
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

#include "kyoshin/plugin/ocCfp.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

// Script object "cfp": the clock of the game. A time index is a block of three hours, 0..7.

int cfp(VMThread* ths, int a, int subType){
    VMArg arg;
    arg.type = VM_TYPE_OC;
    arg.aux = subType;
    arg.value.intVal = 0;
    vmRetValSet(ths, &arg);
    return 1;
}

int hour(VMThread* ths){
    VMArg arg;
    arg.type = VM_TYPE_INT;
    arg.value.intVal = (u16)cf::CfGameManager::getClockHour();
    vmRetValSet(ths, &arg);
    return 1;
}

int min(VMThread* ths){
    VMArg arg;
    arg.type = VM_TYPE_INT;
    arg.value.intVal = (u16)cf::CfGameManager::getClockMinute();
    vmRetValSet(ths, &arg);
    return 1;
}

int timeIdx(VMThread* ths){
    VMArg arg;
    arg.type = VM_TYPE_INT;
    arg.value.intVal = (u16)cf::CfGameManager::getClockHour() / 3;
    vmRetValSet(ths, &arg);
    return 1;
}

int setHour(VMThread* ths){
    VMArg* prop = vmOCPropertyGet(ths);
    u32 hour = prop->value.uintVal;
    cf::CfGameManager::setClockHour(hour);
    return 0;
}

int setMin(VMThread* ths){
    VMArg* prop = vmOCPropertyGet(ths);
    u32 minute = prop->value.uintVal;
    cf::CfGameManager::setClockMinute(minute);
    return 0;
}

// First hour of a time index.
int getTimeIdxMin(VMThread* ths){
    VMArg* argPtr = vmArgPtrGet(ths, 1);
    int idx = vmArgIntGet(2, argPtr);
    VMArg arg;
    if (idx > 7) {
        arg.type = VM_TYPE_INT;
        arg.value.intVal = 0;
        vmOCExceptionThrow(ths);
        return 0;
    }
    arg.type = VM_TYPE_INT;
    arg.value.intVal = idx * 3;
    vmRetValSet(ths, &arg);
    return 1;
}

// First hour after a time index.
int getTimeIdxMax(VMThread* ths){
    VMArg* argPtr = vmArgPtrGet(ths, 1);
    int idx = vmArgIntGet(2, argPtr);
    VMArg arg;
    if (idx > 7) {
        arg.type = VM_TYPE_INT;
        arg.value.intVal = 0;
        vmOCExceptionThrow(ths);
        return 0;
    }
    int val = idx + 1;
    arg.value.intVal = val * 3;
    arg.type = VM_TYPE_INT;
    vmRetValSet(ths, &arg);
    return 1;
}

// name-guess
static OCProperty sCfpProperties[4] = {
    { "hour", (OCGetSetFunc)hour, (OCGetSetFunc)setHour, 0 },
    { "min", (OCGetSetFunc)min, (OCGetSetFunc)setMin, 0 },
    { "timeIdx", (OCGetSetFunc)timeIdx, nullptr, 0 },
    { nullptr, nullptr, nullptr, 0 },
};

// name-guess
static OCSelector sCfpSelectors[3] = {
    { "getTimeIdxMin", (OCSelectorFunc)getTimeIdxMin, 0 },
    { "getTimeIdxMax", (OCSelectorFunc)getTimeIdxMax, 0 },
    { nullptr, nullptr, 0 },
};

// name-guess: the script object "cfp".
static OCData sCfpData[1] = {
    { "cfp", (OCCtorFunc)cfp, sCfpProperties, sCfpSelectors },
};

void ocCfpRegist() {
    vmOCRegist(sCfpData);
}

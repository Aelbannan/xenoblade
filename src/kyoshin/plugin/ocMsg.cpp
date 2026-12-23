// ocMsg plugin: script-facing "OcMsg" / "OcLog" object-code handlers for the
// monolib script VM. Each function is a getter/setter/selector callback
// registered with vmOCRegist() via the OCData tables at the bottom.

#include "kyoshin/plugin/ocMsg.hpp"
#include <types.h>

// ---------------------------------------------------------------------------
// Two-value ring (values live at obj+0x64 / obj+0x68)
// ---------------------------------------------------------------------------

// OC constructor: returns the shared OcMsg list header as a VM object value.
int msgYuka(VMThread* pThread, void*, s16 argType) {
    VMArg args;
    args.type = 9;
    // VMArg::unk2 carries the caller's package index.
    args.unk2 = static_cast<u16>(argType);
    args.value.pointerVal = getOcMsgList();
    vmRetValSet(pThread, &args);
    return 1;
}

int atr(VMThread* pThread, OcMsgTwoValueObj* target) {
    VMArg args;
    args.type = 3;
    args.value.uintVal = target->value0;
    vmRetValSet(pThread, &args);
    return 1;
}

int no(VMThread* pThread, OcMsgTwoValueObj* target) {
    VMArg args;
    args.type = 3;
    args.value.uintVal = target->value1;
    vmRetValSet(pThread, &args);
    return 1;
}

int OcMsgSetValue0(VMThread* pThread, OcMsgTwoValueObj* target) {
    VMArg* prop = (VMArg*)vmOCPropertyGet(pThread);
    target->value0 = prop->value.uintVal;
    return 0;
}

int OcMsgSetValue1(VMThread* pThread, OcMsgTwoValueObj* target) {
    VMArg* prop = (VMArg*)vmOCPropertyGet(pThread);
    target->value1 = prop->value.uintVal;
    return 0;
}

// Empties the ring; 9 is the last slot index.
s32 init(void*, OcMsgRingHdr* list) {
    list->count = 0;
    list->wrap = 0;
    list->writeIdx = 0;
    list->readIdx = 0;
    list->capacity = 9;
    return 0;
}

// ---------------------------------------------------------------------------
// Fill-state queries; the result is a VM bool (1 true, 2 false)
// ---------------------------------------------------------------------------
// True once the ring holds 10 messages.
int isFull(VMThread* pThread, OcMsgRingHdr* target) {
    VMArg args;
    args.type = 1 + ((int)target->count < 10 ? 1 : 0);
    vmRetValSet(pThread, &args);
    return 1;
}

// True while the ring holds no message.
int isEmpty(VMThread* pThread, OcMsgRingHdr* target) {
    VMArg args;
    args.type = 1 + ((int)target->count > 0 ? 1 : 0);
    vmRetValSet(pThread, &args);
    return 1;
}

// ---------------------------------------------------------------------------
// Ring push/pop, two-value variant (8-byte slots)
// ---------------------------------------------------------------------------

// Push obj+0x64/0x68 into the next ring slot.
s32 OcMsgRingPushTwo(s32 ret, OcMsgRingHdr* list) {
    // Reuse `ret` for writeIdx then count so +1 lands in a distinct reg (retail addi r5,r3,1).
    // Signed compare → cmpw (u32 > emits cmplw).
    ret = list->writeIdx;
    s32 capacity = list->capacity;
    s32 newWriteIdx = ret + 1;
    ret = list->count;
    list->writeIdx = newWriteIdx;
    list->count = ret + 1;
    if (newWriteIdx > capacity) {
        list->writeIdx = list->wrap;
    }
    newWriteIdx = list->writeIdx;
    OcMsgTwoValueObj* obj = reinterpret_cast<OcMsgTwoValueObj*>(list);
    u32* slot = reinterpret_cast<u32*>(obj->slots + newWriteIdx * 8);
    slot[0] = obj->value0;
    slot[1] = obj->value1;
    return 0;
}

// Pop the current ring slot into obj+0x64/0x68.
s32 OcMsgRingPopTwo(s32 ret, OcMsgRingHdr* list) {
    ret = list->readIdx;
    s32 capacity = list->capacity;
    s32 newReadIdx = ret + 1;
    ret = list->count;
    list->readIdx = newReadIdx;
    list->count = ret - 1;
    if (newReadIdx > capacity) {
        list->readIdx = list->wrap;
    }
    newReadIdx = list->readIdx;
    OcMsgTwoValueObj* obj = reinterpret_cast<OcMsgTwoValueObj*>(list);
    u32* slot = reinterpret_cast<u32*>(obj->slots + newReadIdx * 8);
    obj->value0 = slot[0];
    obj->value1 = slot[1];
    return 0;
}

// ---------------------------------------------------------------------------
// Three-value ring (values live at obj+0x8c / obj+0x90 / obj+0x94)
// ---------------------------------------------------------------------------

// OC constructor: returns the shared OcLog list header as a VM object value.
int msgNpc(VMThread* pThread, void*, s16 argType) {
    VMArg args;
    args.type = 9;
    // VMArg::unk2 carries the caller's package index.
    args.unk2 = static_cast<u16>(argType);
    args.value.pointerVal = getOcLogList();
    vmRetValSet(pThread, &args);
    return 1;
}

int id(VMThread* pThread, OcMsgThreeValueObj* target) {
    VMArg args;
    args.type = 3;
    args.value.uintVal = target->value0;
    vmRetValSet(pThread, &args);
    return 1;
}

int talk(VMThread* pThread, OcMsgThreeValueObj* target) {
    VMArg args;
    args.type = 3;
    args.value.uintVal = target->value1;
    vmRetValSet(pThread, &args);
    return 1;
}

int dir(VMThread* pThread, OcMsgThreeValueObj* target) {
    VMArg args;
    args.type = 3;
    args.value.uintVal = target->value2;
    vmRetValSet(pThread, &args);
    return 1;
}

int OcLogSetValue0(VMThread* pThread, OcMsgThreeValueObj* target) {
    VMArg* prop = (VMArg*)vmOCPropertyGet(pThread);
    target->value0 = prop->value.uintVal;
    return 0;
}

int OcLogSetValue1(VMThread* pThread, OcMsgThreeValueObj* target) {
    VMArg* prop = (VMArg*)vmOCPropertyGet(pThread);
    target->value1 = prop->value.uintVal;
    return 0;
}

int OcLogSetValue2(VMThread* pThread, OcMsgThreeValueObj* target) {
    VMArg* prop = (VMArg*)vmOCPropertyGet(pThread);
    target->value2 = prop->value.uintVal;
    return 0;
}

// Push obj+0x8c/0x90/0x94 into the next 12-byte ring slot.
s32 OcLogRingPushThree(s32 ret, OcMsgRingHdr* list) {
    ret = list->writeIdx;
    s32 capacity = list->capacity;
    s32 newWriteIdx = ret + 1;
    ret = list->count;
    list->writeIdx = newWriteIdx;
    list->count = ret + 1;
    if (newWriteIdx > capacity) {
        list->writeIdx = list->wrap;
    }
    newWriteIdx = list->writeIdx;
    OcMsgThreeValueObj* obj = reinterpret_cast<OcMsgThreeValueObj*>(list);
    u32* slot = reinterpret_cast<u32*>(obj->slots + newWriteIdx * 12);
    slot[0] = obj->value0;
    slot[1] = obj->value1;
    slot[2] = obj->value2;
    return 0;
}

// Pop the current 12-byte ring slot into obj+0x8c/0x90/0x94.
s32 OcLogRingPopThree(s32 ret, OcMsgRingHdr* list) {
    ret = list->readIdx;
    s32 capacity = list->capacity;
    s32 newReadIdx = ret + 1;
    ret = list->count;
    list->readIdx = newReadIdx;
    list->count = ret - 1;
    if (newReadIdx > capacity) {
        list->readIdx = list->wrap;
    }
    newReadIdx = list->readIdx;
    OcMsgThreeValueObj* obj = reinterpret_cast<OcMsgThreeValueObj*>(list);
    u32* slot = reinterpret_cast<u32*>(obj->slots + newReadIdx * 12);
    obj->value0 = slot[0];
    obj->value1 = slot[1];
    obj->value2 = slot[2];
    return 0;
}

// ---------------------------------------------------------------------------
// Plugin registration
// ---------------------------------------------------------------------------

// ----- Retail data tables (all defined by this TU) -----
// name-guess: VM "OcMsg" property table registered by ocMsgRegist; retail
// .data object 0x80524C70 (two entries plus a null terminator).
static OCProperty sOcMsgProperties[3] = {
    { "atr", (OCGetSetFunc)atr, (OCGetSetFunc)OcMsgSetValue0, 0 },
    { "no", (OCGetSetFunc)no, (OCGetSetFunc)OcMsgSetValue1, 0 },
    { 0, 0, 0, 0 },
};

// name-guess: VM "OcMsg" selector table registered by ocMsgRegist; retail
// .data object 0x80524CA0 (five entries plus a null terminator).
static OCSelector sOcMsgSelectors[6] = {
    { "send", (OCSelectorFunc)OcMsgRingPushTwo, 0 },
    { "receive", (OCSelectorFunc)OcMsgRingPopTwo, 0 },
    { "init", (OCSelectorFunc)init, 0 },
    { "isFull", (OCSelectorFunc)isFull, 0 },
    { "isEmpty", (OCSelectorFunc)isEmpty, 0 },
    { 0, 0, 0 },
};

// name-guess: root OCData for the script-facing "msgYuka" list; retail
// .data object 0x80524CE8.
static OCData sOcMsgData[1] = {
    { "msgYuka", (OCCtorFunc)msgYuka, sOcMsgProperties, sOcMsgSelectors },
};

// name-guess: VM "OcLog" property table registered by ocMsgRegist; retail
// .data object 0x80524CF8 (three entries plus a null terminator).
static OCProperty sOcLogProperties[4] = {
    { "id", (OCGetSetFunc)id, (OCGetSetFunc)OcLogSetValue0, 0 },
    { "talk", (OCGetSetFunc)talk, (OCGetSetFunc)OcLogSetValue1, 0 },
    { "dir", (OCGetSetFunc)dir, (OCGetSetFunc)OcLogSetValue2, 0 },
    { 0, 0, 0, 0 },
};

// name-guess: VM "OcLog" selector table registered by ocMsgRegist; retail
// .data object 0x80524D38 (five entries plus a null terminator).
static OCSelector sOcLogSelectors[6] = {
    { "send", (OCSelectorFunc)OcLogRingPushThree, 0 },
    { "receive", (OCSelectorFunc)OcLogRingPopThree, 0 },
    { "init", (OCSelectorFunc)init, 0 },
    { "isFull", (OCSelectorFunc)isFull, 0 },
    { "isEmpty", (OCSelectorFunc)isEmpty, 0 },
    { 0, 0, 0 },
};

// name-guess: root OCData for the script-facing "msgNpc" list; retail
// .data object 0x80524D80.
static OCData sOcLogData[1] = {
    { "msgNpc", (OCCtorFunc)msgNpc, sOcLogProperties, sOcLogSelectors },
};

void ocMsgRegist() {
    vmOCRegist(sOcMsgData);
    vmOCRegist(sOcLogData);
}

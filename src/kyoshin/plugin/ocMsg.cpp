// Script objects "msgYuka" and "msgNpc", see ocMsg.hpp.

#include "kyoshin/plugin/ocMsg.hpp"

// Constructor of the script object: the queue is shared, so it returns that one.
int msgYuka(VMThread* pThread, void*, s16 subType) {
    VMArg result;
    result.type = VM_TYPE_OC;
    // VMArg::unk2 carries the OC subtype.
    result.unk2 = static_cast<u16>(subType);
    result.value.pointerVal = getOcMsgYuka();
    vmRetValSet(pThread, &result);
    return 1;
}

int atr(VMThread* pThread, OcMsgYuka* msg) {
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = msg->entry.atr;
    vmRetValSet(pThread, &result);
    return 1;
}

int no(VMThread* pThread, OcMsgYuka* msg) {
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = msg->entry.no;
    vmRetValSet(pThread, &result);
    return 1;
}

int setAtr(VMThread* pThread, OcMsgYuka* msg) {
    VMArg* prop = static_cast<VMArg*>(vmOCPropertyGet(pThread));
    msg->entry.atr = prop->value.uintVal;
    return 0;
}

int setNo(VMThread* pThread, OcMsgYuka* msg) {
    VMArg* prop = static_cast<VMArg*>(vmOCPropertyGet(pThread));
    msg->entry.no = prop->value.uintVal;
    return 0;
}

int init(VMThread* pThread, OcMsgRing* ring) {
    ring->clear();
    return 0;
}

int isFull(VMThread* pThread, OcMsgRing* ring) {
    VMArg result;
    result.type = (ring->count < 10 ? 1 : 0) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &result);
    return 1;
}

int isEmpty(VMThread* pThread, OcMsgRing* ring) {
    VMArg result;
    result.type = (ring->count > 0 ? 1 : 0) + VM_TYPE_TRUE;
    vmRetValSet(pThread, &result);
    return 1;
}

// Append the properties to the queue. A full queue is not checked.
int sendYuka(VMThread* pThread, OcMsgYuka* msg) {
    msg->writeIdx++;
    msg->count++;
    if (msg->writeIdx > msg->last) {
        msg->writeIdx = msg->first;
    }
    msg->slots[msg->writeIdx] = msg->entry;
    return 0;
}

// Take the next entry into the properties. An empty queue is not checked.
int receiveYuka(VMThread* pThread, OcMsgYuka* msg) {
    msg->readIdx++;
    msg->count--;
    if (msg->readIdx > msg->last) {
        msg->readIdx = msg->first;
    }
    msg->entry = msg->slots[msg->readIdx];
    return 0;
}

// Constructor of the script object: the queue is shared, so it returns that one.
int msgNpc(VMThread* pThread, void*, s16 subType) {
    VMArg result;
    result.type = VM_TYPE_OC;
    // VMArg::unk2 carries the OC subtype.
    result.unk2 = static_cast<u16>(subType);
    result.value.pointerVal = getOcMsgNpc();
    vmRetValSet(pThread, &result);
    return 1;
}

int id(VMThread* pThread, OcMsgNpc* msg) {
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = msg->entry.id;
    vmRetValSet(pThread, &result);
    return 1;
}

int talk(VMThread* pThread, OcMsgNpc* msg) {
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = msg->entry.talk;
    vmRetValSet(pThread, &result);
    return 1;
}

int dir(VMThread* pThread, OcMsgNpc* msg) {
    VMArg result;
    result.type = VM_TYPE_INT;
    result.value.uintVal = msg->entry.dir;
    vmRetValSet(pThread, &result);
    return 1;
}

int setId(VMThread* pThread, OcMsgNpc* msg) {
    VMArg* prop = static_cast<VMArg*>(vmOCPropertyGet(pThread));
    msg->entry.id = prop->value.uintVal;
    return 0;
}

int setTalk(VMThread* pThread, OcMsgNpc* msg) {
    VMArg* prop = static_cast<VMArg*>(vmOCPropertyGet(pThread));
    msg->entry.talk = prop->value.uintVal;
    return 0;
}

int setDir(VMThread* pThread, OcMsgNpc* msg) {
    VMArg* prop = static_cast<VMArg*>(vmOCPropertyGet(pThread));
    msg->entry.dir = prop->value.uintVal;
    return 0;
}

// Append the properties to the queue. A full queue is not checked.
int sendNpc(VMThread* pThread, OcMsgNpc* msg) {
    msg->writeIdx++;
    msg->count++;
    if (msg->writeIdx > msg->last) {
        msg->writeIdx = msg->first;
    }
    msg->slots[msg->writeIdx] = msg->entry;
    return 0;
}

// Take the next entry into the properties. An empty queue is not checked.
int receiveNpc(VMThread* pThread, OcMsgNpc* msg) {
    msg->readIdx++;
    msg->count--;
    if (msg->readIdx > msg->last) {
        msg->readIdx = msg->first;
    }
    msg->entry = msg->slots[msg->readIdx];
    return 0;
}

// ----- Retail data tables (all defined by this TU) -----
// name-guess: VM "OcMsg" property table registered by ocMsgRegist; retail
// .data object 0x80524C70 (two entries plus a null terminator).
static OCProperty sOcMsgProperties[3] = {
    { "atr", (OCGetSetFunc)atr, (OCGetSetFunc)setAtr, 0 },
    { "no", (OCGetSetFunc)no, (OCGetSetFunc)setNo, 0 },
    { 0, 0, 0, 0 },
};

// name-guess: VM "OcMsg" selector table registered by ocMsgRegist; retail
// .data object 0x80524CA0 (five entries plus a null terminator).
static OCSelector sOcMsgSelectors[6] = {
    { "send", (OCSelectorFunc)sendYuka, 0 },
    { "receive", (OCSelectorFunc)receiveYuka, 0 },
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
    { "id", (OCGetSetFunc)id, (OCGetSetFunc)setId, 0 },
    { "talk", (OCGetSetFunc)talk, (OCGetSetFunc)setTalk, 0 },
    { "dir", (OCGetSetFunc)dir, (OCGetSetFunc)setDir, 0 },
    { 0, 0, 0, 0 },
};

// name-guess: VM "OcLog" selector table registered by ocMsgRegist; retail
// .data object 0x80524D38 (five entries plus a null terminator).
static OCSelector sOcLogSelectors[6] = {
    { "send", (OCSelectorFunc)sendNpc, 0 },
    { "receive", (OCSelectorFunc)receiveNpc, 0 },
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

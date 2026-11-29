#include "kyoshin/plugin/ocThread.hpp"

// Script-facing "thread" plugin entry points. Each callback receives the
// running VM thread plus its script arguments and reports the result through
// vmRetValSet (return value 1 = a result was produced).

// name-guess: shared OcMsg ring storage, retail .bss 0x805704C8 (getOcMsgList).
OcThreadMsgStorage sOcMsgList;
// name-guess: shared OcLog ring storage, retail .bss 0x80570538 (getOcLogList).
OcThreadLogStorage sOcLogList;

// thread(funcId, subType): resolve the function id to an OC instance id and
// return it as an OC-typed result; throws a VM exception if unresolved.
int thread(VMThread* pThread, int unused, u32 subType) {
    VMArg* arg = vmArgPtrGet(pThread, 1);
    u32 func = vmArgFunctionGet(2, arg);
    u32 outId;
    if (vmThreadGetOC(pThread, func, &outId) == 0) {
        vmOCExceptionThrow(pThread);
        return 0;
    }
    VMArg result;
    result.type = VM_TYPE_OC;
    // VMArg::unk2 carries the OC subtype.
    result.unk2 = (u16)subType;
    result.value.uintVal = outId;
    vmRetValSet(pThread, &result);
    return 1;
}

// Script-plugin selectors use C linkage (as in ocUnit).
extern "C" {
// start(threadId): resume a suspended VM thread.
static int start(VMThread* pThread, u32 threadId) {
    vmThreadStart(pThread, threadId);
    return 0;
}

// end(threadId): terminate a VM thread.
static int end(VMThread* pThread, u32 threadId) {
    vmThreadEnd(threadId);
    return 0;
}

// isAlive(threadId): returns true while the thread is runnable.
static int isAlive(VMThread* pThread, u32 threadId) {
    VMArg result;
    result.type = !vmThreadIsAlive(threadId) + 1;
    vmRetValSet(pThread, &result);
    return 1;
}

// join(threadId): block the calling thread until the target finishes.
static int join(VMThread* pThread, u32 threadId) {
    if (vmThreadIsAlive(threadId)) {
        vmWaitModeSet(pThread);
    }
    return 0;
}

// sleep(threadId) / wakeup(threadId): pause and resume a VM thread.
static int sleep(VMThread* pThread, u32 threadId) {
    vmThreadSleep(threadId);
    return 0;
}

static int wakeup(VMThread* pThread, u32 threadId) {
    vmThreadWakeup(threadId);
    return 0;
}
} // extern "C"

// ----- Retail data sections (defined by this TU) -----
// name-guess: script-visible selectors of the "thread" OC plugin; retail
// .data object 0x80524C08. MWCC pools the natural name literals into the
// seven 8-byte .sdata2 slots at 0x80665B98..0x80665BC8 in first-use order.
static OCSelector sOcThreadSelectors[7] = {
    { "start", (OCSelectorFunc)start, 0 },
    { "end", (OCSelectorFunc)end, 0 },
    { "isAlive", (OCSelectorFunc)isAlive, 0 },
    { "join", (OCSelectorFunc)join, 0 },
    { "sleep", (OCSelectorFunc)sleep, 0 },
    { "wakeup", (OCSelectorFunc)wakeup, 0 },
    { 0, 0, 0 },
};

// name-guess: root OCData registered by ocThreadRegist; retail .data object
// 0x80524C60.
static OCData sOcThreadData[1] = {
    { "thread", (OCCtorFunc)thread, 0, sOcThreadSelectors },
};

// Registers this plugin's OC table with the script VM.
void ocThreadRegist() {
    vmOCRegist(sOcThreadData);
}

extern "C" OcThreadListHdr* getOcMsgList() {
    return &sOcMsgList;
}

extern "C" OcThreadListHdr* getOcLogList() {
    return &sOcLogList;
}

// Static initializer: clears both BSS list headers. The odd store order
// mirrors retail; capacity is set to 9 in each header. Locals use the
// derived storage types so no base conversion perturbs MWCC's register
// allocation (header fields are inherited at identical offsets).
void sinit_8003A4F8() {
    OcThreadMsgStorage* a = &sOcMsgList;
    OcThreadLogStorage* b = &sOcLogList;

    // Retail store order (both headers).
    a->count = 0;
    a->wrap = 0;
    a->writeIdx = 0;
    a->readIdx = 0;
    a->capacity = 9;

    b->count = 0;
    b->wrap = 0;
    b->writeIdx = 0;
    b->readIdx = 0;
    b->capacity = 9;
}

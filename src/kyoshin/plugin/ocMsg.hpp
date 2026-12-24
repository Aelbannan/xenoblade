#pragma once

#include "monolib/vm/yvm2.h"

// Script objects "msgYuka" and "msgNpc": two message queues of ten entries. A script writes the
// properties, "send" appends them to the queue, "receive" takes the next entry back into them.
// The two queues are defined in ocThread.cpp.

// Ring indices, shared by both queues. The names are guesses.
struct OcMsgRing {
    OcMsgRing() { clear(); }

    void clear() {
        count = 0;
        first = 0;
        writeIdx = 0;
        readIdx = 0;
        last = 9;
    }

    s32 first;    // 0x00: slot after the last one
    s32 last;     // 0x04
    s32 readIdx;  // 0x08
    s32 writeIdx; // 0x0C
    s32 count;    // 0x10
};

// Queue behind "msgYuka" (yuka: floor): attribute and number.
struct OcMsgYuka : OcMsgRing {
    struct Entry {
        u32 atr;
        u32 no;
    };

    Entry slots[10]; // 0x14
    Entry entry;     // 0x64: the properties
};

// Queue behind "msgNpc".
struct OcMsgNpc : OcMsgRing {
    struct Entry {
        u32 id;
        u32 talk;
        u32 dir;
    };

    Entry slots[10]; // 0x14
    Entry entry;     // 0x8C: the properties
};

OcMsgYuka* getOcMsgYuka();
OcMsgNpc* getOcMsgNpc();

int msgYuka(VMThread* pThread, void*, s16 subType);
int atr(VMThread* pThread, OcMsgYuka* msg);
int no(VMThread* pThread, OcMsgYuka* msg);
int setAtr(VMThread* pThread, OcMsgYuka* msg);
int setNo(VMThread* pThread, OcMsgYuka* msg);

int init(VMThread* pThread, OcMsgRing* ring);
int isFull(VMThread* pThread, OcMsgRing* ring);
int isEmpty(VMThread* pThread, OcMsgRing* ring);

int sendYuka(VMThread* pThread, OcMsgYuka* msg);
int receiveYuka(VMThread* pThread, OcMsgYuka* msg);

int msgNpc(VMThread* pThread, void*, s16 subType);
int id(VMThread* pThread, OcMsgNpc* msg);
int talk(VMThread* pThread, OcMsgNpc* msg);
int dir(VMThread* pThread, OcMsgNpc* msg);
int setId(VMThread* pThread, OcMsgNpc* msg);
int setTalk(VMThread* pThread, OcMsgNpc* msg);
int setDir(VMThread* pThread, OcMsgNpc* msg);
int sendNpc(VMThread* pThread, OcMsgNpc* msg);
int receiveNpc(VMThread* pThread, OcMsgNpc* msg);

void ocMsgRegist();

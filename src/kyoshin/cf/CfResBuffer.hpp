#pragma once

#include <types.h>

namespace cf { class CfGameManager; }

// Game-manager command ring (0x40C, owned at CfGameManager::unkAC). Records
// are popped by CfCmd_PumpRingBuf and dispatched through the 0x29-entry
// member-function table lbl_eu_80532838; the handlers below are the ones
// defined in CfResPcImpl.cpp.
struct CfResBuffer {
    CfResBuffer();
    ~CfResBuffer();
    void clear();

    int pushRec(u8 key, u32 cmd, u32 data, u32* args, int count);
    int pushBackwards(u8 key, u32 cmd, u32 data, u32* args, int count);
    bool markKey(u32 key);
    bool findKey(u32 key);
    int popRecord(u32* headerOut, u32* dataOut);

    int isLoadReady();
    int loadFileEventArchive(int flag, u32 param);
    int handleFileEventLoad(u16 arg2, u32 arg3, u32* arg4, u32 arg5);
    int requestResourceLoad(int arg2, int arg3);
    int reloadMapSection(u32 arg2, u32 arg3);
    int handleMapChangeEvent(u16 arg2);
    int cleanupMgrSlotTable2(u32 arg2, u32 arg3);
    int cleanupMgrSlots();
    void dispatchSlotCleanup(u32 cond, u32 arg3);
    int loadFileEventTable(u32 arg1, u32 arg2);
    int loadPlayerOrEvent2(u16 arg2, u32 arg3, u32* arg4, u32 arg5);
    void refreshMapAreaEvents();

    // Command pump and the handlers defined in code_8018F8D8.cpp.
    int pumpCommands(u32* outFlag);
    int gate8000Fwd(u16 p1, u32 p2, u32* p3, u32 p4);
    int recoverFwd24(u16 p1, u32 p2, u32* p3, u32 p4);
    int clearOrFwd25(u16 p1, u32 p2, u32* p3, u32 p4);
    int partyRebuild(u32 p1, u32 p2, u32 p3, u32 p4);
    int lookupResKeys(void*, u32 p2, u32* p3);
    int partyMove(u16 a, u32 b, u32* c, u32 d);
    int call82C48();
    int stub0060();
    int stub0068();
    int fwdCmd6(u16 p1, u32 p2, u32* p3, u32 p4);
    int refreshUI(int a, int b);
    int fwd1FOrFlush(u16 p1, u32 p2, u32* p3, u32 p4);
    int call86778();
    int fadeColor(u32 p1, u32 color);
    int callC0094(int b);
    int stub027C();
    unsigned long setFlag8();
    int openMenu12(u16 p1, u32 p2, u32* p3, u32 p4);
    int fwd13OrClear(u16 p1, u32 p2, u32* p3, u32 p4);
    int fwd16IfItem(u16 p1, u32 p2, u32* p3, u32 p4);
    int setPAnimMode(void* p1);
    int fwd18IfCam(u16 p1, u32 p2, u32* p3, u32 p4);
    int fadeSetup();
    int partyMenuDisp(u16 cmd, u32 a2, u32* a3, u32 a4);
    int fwd1EIfBusy(u16 p1, u32 p2, u32* p3, u32 p4);
    unsigned long clear80000();
    int flushUI();
    int cond338C8();
    int fwd1BIfLocal(u16 p1, u32 p2, u32* p3, u32 p4);
    int fadeClear();
    int resolveSlot1E4(u32 arg1, u32 arg2);
    int fwd28IfClear(u16 p1, u32 p2, u32* p3, u32 p4);

    u8 buffer[0x400]; // 0x400-byte ring (indexed as u32 words)
    u32 field_400;    // ring read index (byte 0-255)
    u32 field_404;    // remaining word count
    cf::CfGameManager* mManager; // 0x408
};

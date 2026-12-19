#pragma once

#include <types.h>

namespace cf { class CfGameManager; }

// Game-manager command ring (0x40C, owned at CfGameManager::unkAC). Records
// are popped by pumpCommands and dispatched through its 0x29-entry
// member-function table, so every table handler shares the
// int (u16, u32, u32*, u32) signature (a cast entry would make MWCC
// initialize the table at run time).
struct CfResBuffer {
    CfResBuffer();
    ~CfResBuffer();
    void clear();

    int pushRec(u8 key, u32 cmd, u32 data, const u32* args, int count);
    int pushBackwards(u8 key, u32 cmd, u32 data, const u32* args, int count);
    bool markKey(u32 key);
    bool findKey(u32 key);
    int popRecord(u32* headerOut, u32* dataOut);

    int isLoadReady(u16, u32, u32*, u32);
    int loadFileEventArchive(u16 flag, u32 param, u32*, u32);
    int handleFileEventLoad(u16 arg2, u32 arg3, u32* arg4, u32 arg5);
    int requestResourceLoad(u16 arg2, u32 arg3, u32*, u32);
    int reloadMapSection(u16 arg2, u32 arg3, u32*, u32);
    int handleMapChangeEvent(u16 arg2, u32, u32*, u32);
    int cleanupMgrSlotTable2(u32 arg2, u32 arg3);
    int cleanupMgrSlots();
    int dispatchSlotCleanup(u16 cond, u32 arg3, u32*, u32);
    int loadFileEventTable(u16 arg1, u32 arg2, u32*, u32);
    int loadPlayerOrEvent2(u16 arg2, u32 arg3, u32* arg4, u32 arg5);
    void refreshMapAreaEvents();

    // Command pump and the remaining handlers.
    int pumpCommands(u32* outFlag);
    int gate8000Fwd(u16 p1, u32 p2, u32* p3, u32 p4);
    int recoverFwd24(u16 p1, u32 p2, u32* p3, u32 p4);
    int clearOrFwd25(u16 p1, u32 p2, u32* p3, u32 p4);
    int partyRebuild(u16 p1, u32 p2, u32* p3, u32 p4);
    int lookupResKeys(u16, u32 p2, u32* p3, u32);
    int partyMove(u16 a, u32 b, u32* c, u32 d);
    int call82C48(u16, u32, u32*, u32);
    int stub0060(u16, u32, u32*, u32);
    int stub0068(u16, u32, u32*, u32);
    int fwdCmd6(u16 p1, u32 p2, u32* p3, u32 p4);
    int refreshUI(u16 a, u32 b, u32*, u32);
    int fwd1FOrFlush(u16 p1, u32 p2, u32* p3, u32 p4);
    int call86778(u16, u32, u32*, u32);
    int fadeColor(u16 p1, u32 color, u32*, u32);
    int callC0094(u16 b, u32, u32*, u32);
    int stub027C(u16, u32, u32*, u32);
    int setFlag8(u16, u32, u32*, u32);
    int openMenu12(u16 p1, u32 p2, u32* p3, u32 p4);
    int fwd13OrClear(u16 p1, u32 p2, u32* p3, u32 p4);
    int fwd16IfItem(u16 p1, u32 p2, u32* p3, u32 p4);
    int setPAnimMode(u16 p1, u32, u32*, u32);
    int fwd18IfCam(u16 p1, u32 p2, u32* p3, u32 p4);
    int fadeSetup(u16, u32, u32*, u32);
    int partyMenuDisp(u16 cmd, u32 a2, u32* a3, u32 a4);
    int fwd1EIfBusy(u16 p1, u32 p2, u32* p3, u32 p4);
    int clear80000(u16, u32, u32*, u32);
    int flushUI(u16, u32, u32*, u32);
    int cond338C8(u16, u32, u32*, u32);
    int fwd1BIfLocal(u16 p1, u32 p2, u32* p3, u32 p4);
    int fadeClear(u16, u32, u32*, u32);
    int resolveSlot1E4(u16 arg1, u32 arg2, u32*, u32);
    int fwd28IfClear(u16 p1, u32 p2, u32* p3, u32 p4);

    u8 buffer[0x400]; // 0x400-byte ring (indexed as u32 words)
    u32 field_400;    // ring read index (byte 0-255)
    int field_404;    // remaining word count
    cf::CfGameManager* mManager; // 0x408
};

namespace cf {
// 8-byte entry of the map area-event table walked by
// CfResBuffer::refreshMapAreaEvents: scene id plus area id/sub-id pair.
struct CfResPcAreaEntry {
    /* 0x00 */ u32 field_00;
    /* 0x04 */ u16 field_04;
    /* 0x06 */ u16 field_06;
};
} // namespace cf

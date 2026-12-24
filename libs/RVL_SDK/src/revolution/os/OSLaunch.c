// Relaunches the running title through the NAND boot info file.

#include <types.h>
#include <revolution/os/OSArena.h>
#include <revolution/os/OSReset.h>
#include <revolution/os/OSStateFlags.h>
#include <revolution/os/OS.h>
#include <revolution/esp/esp.h>
#include <revolution/os/OSNandbootInfo.h>
#include <revolution/os/OSPlayTime.h>

#include <string.h>

// 0x2000 bytes from MEM1: the boot info occupies the end of the buffer.
typedef struct OSLaunchBuf {
    u8 field_0x0[0x2000 - sizeof(OSNandbootInfo)];
    OSNandbootInfo bootInfo; // at 0xFE0
} OSLaunchBuf;

void __OSRelaunchTitle(u32 resetCode) {
    ESTicketView* ticketView;
    OSNandbootInfo* bootInfo;
    ESTitleId titleId ALIGN(32);
    void* buffer;
    s32 result;
    u32 count = 1;
    s32 limitType;
    u32 remaining;
    OSStateFlags state ALIGN(32);
    OSSetArenaLo((void*)0x81280000);
    OSSetArenaHi((void*)0x812F0000);

    if (ESP_InitLib() != 0)
        __OSReturnToMenuForError();

    if (ESP_GetTitleId(&titleId) != 0)
        __OSReturnToMenuForError();

    ticketView = OSAllocFromMEM1ArenaLo(0xE0, 0x20);
    if (ticketView == (void*)NULL)
        __OSReturnToMenuForError();

    memset(ticketView, 0, 0xE0);

    result = ESP_DiGetTicketView(NULL, ticketView);

    if (result == -0x3F9) {
        if (ESP_GetTicketViews(titleId, NULL, &count) != 0)
            __OSReturnToMenuForError();

        buffer = OSAllocFromMEM1ArenaLo((count * 0xD8 + 0x1F) & ~0x1F, 0x20);
        if (buffer == (void*)NULL)
            __OSReturnToMenuForError();

        if (ESP_GetTicketViews(titleId, (ESTicketView*)buffer, &count) != 0)
            __OSReturnToMenuForError();

        memcpy(ticketView, buffer, 0xD8);

    } else if (result != 0) {
        __OSReturnToMenuForError();

    } else {
        if (OSPlayTimeIsLimited()) {
            limitType = 0;
            remaining = -1;
            __OSGetPlayTime(ticketView, &limitType, &remaining);

            if (remaining == 0) {
                __OSWriteExpiredFlag();
                __OSReturnToMenuForError();
            }
        }
    }

    buffer = OSAllocFromMEM1ArenaLo(0x2000, 0x40);
    bootInfo = &((OSLaunchBuf*)buffer)->bootInfo;

    memset(buffer, 0, 0x2000);

    bootInfo->titleId = titleId;
    bootInfo->appType = OSGetAppType();
    bootInfo->titleType = 1;
    bootInfo->launchCode = resetCode | 0x80000000;

    __OSCreateNandbootInfo();
    __OSWriteNandbootInfo(bootInfo);

    __OSReadStateFlags(&state);
    state.BYTE_0x5 = 3;
    __OSWriteStateFlags(&state);

    if (ESP_LaunchTitle(titleId, ticketView) != 0)
        __OSReturnToMenuForError();

    while (1)
        ;
}

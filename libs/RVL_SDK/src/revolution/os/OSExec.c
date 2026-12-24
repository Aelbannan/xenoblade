#include <revolution/DVD.h>
#include <revolution/ESP.h>
#include <revolution/IPC.h>
#include <revolution/OS.h>

#include <stdio.h>
#include <string.h>

#define MENU_TITLE_ID 0x0000000100000002
#define TICKET_VIEW_SIZE 0xD8

static volatile BOOL Prepared ALIGN(8);
BOOL __OSInReboot;

/**
 * Packs argc/argv into the 0x2000-byte boot-args area at dst:
 * strings are copied back-to-front from the top of the area, and the
 * argv pointer table is written just below them.  *(dst+8) receives
 * the offset of the pointer-table count word.
 */
int PackArgs(void* addr, s32 argc, char* argv[]) {
    s32 numArgs;
    char* bootInfo2;
    char* ptr;
    char** list;
    u32 i;

    bootInfo2 = (char*)addr;
    memset(bootInfo2, 0, 0x2000);

    if (argc == 0) {
        ((OSBI2*)bootInfo2)->argumentOfs = 0;
    } else {
        numArgs = argc;
        ptr = bootInfo2 + 0x2000;
        while (--argc >= 0) {
            ptr -= (strlen(argv[argc]) + 1);
            strcpy(ptr, argv[argc]);
            argv[argc] = (char*)(ptr - bootInfo2);
        }

        ptr = bootInfo2 + ((ptr - bootInfo2) & ~3);
        ptr -= 4 * (numArgs + 1);
        list = (char**)ptr;

        for (i = 0; i < numArgs + 1; i++) {
            list[i] = argv[i];
        }

        ptr -= 4;
        *(s32*)ptr = numArgs;
        ((OSBI2*)bootInfo2)->argumentOfs = (u32)(ptr - bootInfo2);
    }

    return TRUE;
}

BOOL Utf16ToArg(char* dstArg, u16* srcName) {
    char* srcPtr;
    char* dstPtr;
    u8 i;
    u8 mask;
    u8 shift;

    if (srcName != 0) {
        srcPtr = (char*)srcName;
        dstPtr = dstArg;

        while (*srcPtr || *(srcPtr + 1)) {
            for (i = 0; i < 4; i++) {
                mask = (u8)((i & 0x1) ? 0xF : 0xF0);
                shift = (u8)((i & 0x1) ? 0 : 4);

                if (0 <= ((*srcPtr & mask) >> shift) &&
                    ((*srcPtr & mask) >> shift) < 0xA) {
                    *dstPtr = (char)(((*srcPtr & mask) >> shift) + 0x30);
                } else if (0xA <= ((*srcPtr & mask) >> shift) &&
                           ((*srcPtr & mask) >> shift) < 0x10) {
                    *dstPtr = (char)(((*srcPtr & mask) >> shift) + 0x57);
                } else {
                    return FALSE;
                }

                dstPtr++;

                if (i & 1) {
                    srcPtr++;
                }
            }
        }

        *dstPtr++ = 0;
        return TRUE;
    }

    return FALSE;
}

int PackInstallerArgs(void* addr, s32 argc, char* argv[]) {
    s32 numArgs;
    char* bootInfo2;
    char* ptr;
    char** list;
    u32 i;

    bootInfo2 = (char*)addr;
    memset(bootInfo2, 0, 0x2000);

    if (argc == 0) {
        ((OSBI2*)bootInfo2)->argumentOfs = 0;
    } else {
        numArgs = argc;
        ptr = bootInfo2 + 0x2000;

        while (--argc >= 0) {
            if (argc < 2 || (argc % 2)) {
                char* val = argv[argc];
                ptr -= (strlen(argv[argc]) + 1);
                strcpy(ptr, val);
                argv[argc] = (char*)(ptr - bootInfo2);
            } else {
                u16* val = (u16*)argv[argc];
                ptr -= (wcslen(val) * 4 + 1);
                Utf16ToArg(ptr, val);
                argv[argc] = (char*)(ptr - bootInfo2);
            }
        }

        ptr = bootInfo2 + ((ptr - bootInfo2) & ~3);
        ptr -= 4 * (numArgs + 1);

        list = (char**)ptr;

        for (i = 0; i < numArgs + 1; i++) {
            list[i] = argv[i];
        }

        ptr -= 4;
        *(s32*)ptr = numArgs;

        ((OSBI2*)bootInfo2)->argumentOfs = (u32)(ptr - bootInfo2);
    }

    return TRUE;
}

#ifdef __MWERKS__
/* RVL SDK original: hand-written asm (PLAN §17.6 original-asm row). */
asm void Run(register void* entryPoint) {
    // clang-format off
    fralloc
    bl ICFlashInvalidate
    sync
    isync
    mtctr entryPoint
    bctr
    frfree
    blr
    // clang-format on
}
#else
void Run(void* entryPoint) {
    ICFlashInvalidate();
    __sync();
    __isync();
    ((void (*)(void))entryPoint)();
}
#endif

static void Callback(s32 result, DVDCommandBlock* block) {
    Prepared = 1;
}

void __OSGetExecParams(OSExecParams* out) {
    if ((void*)OS_DOL_EXEC_PARAMS >= (void*)0x80000000) {
        memcpy(out, OS_DOL_EXEC_PARAMS, sizeof(OSExecParams));
    } else {
        out->valid = FALSE;
    }
}

/* Partition tables of a disc: four counts and table offsets at 0x40000, then the tables */
typedef struct DVDPartitionTable { /* name-guess */
    u32 numPartitions; // at 0x0
    u32 offset;        // at 0x4, in words
} DVDPartitionTable;

typedef struct DVDPartition { /* name-guess */
    u32 offset; // at 0x0, in words
    u32 type;   // at 0x4
} DVDPartition;

volatile u32 DVDLowIntType;

void callback(u32 type) {
    DVDLowIntType = type;
}

// Unused
void __OSSetExecParams(){
}

static s32 apploaderPosition;
u32 __OSNextPartitionType;
DVDDiskID id ALIGN(32);

void __OSLaunchNextFirmware(void) {
    u8 i;
    ESTicketView *ticketView;
    u32 mem2Size;
    u32 mem2End;
    DVDPartition *entry;
    DVDPartitionTable *tables;
    ESTicketView *views;
    DVDPartition *cur;
    u64 titleId;
    DVDPartition *partitions;
    ESTitleMeta *discTmd;
    s32 err;
    u32 count;
    u32 tmdSize;
    s32 limitType;
    u32 remaining;

    count = 1;
    err = -1;
    tmdSize = 0;

    tables = (DVDPartitionTable *)OSAllocFromMEM1ArenaLo(0x20, 0x20);
    partitions = (DVDPartition *)OSAllocFromMEM1ArenaLo(0x800, 0x20);
    discTmd = (ESTitleMeta *)OSAllocFromMEM1ArenaLo(0x4A00, 0x40);
    ticketView = (ESTicketView *)OSAllocFromMEM1ArenaLo(0xE0, 0x20);

    /* When the running title came from the disc, grab its ticket/TMD via ESP
     * and enforce play-time limits before relaunching firmware. */
    if (__OSNextPartitionType == OS_BOOT_PARTITION_TYPE &&
        OS_BOOT_PARTITION_OFFSET != 0) {
        err = ESP_InitLib();
        if (err == 0) {
            err = ESP_DiGetTicketView(NULL, ticketView);
        }
        if (err == 0) {
            err = ESP_DiGetTmd(NULL, &tmdSize);
        }
        if (err == 0) {
            err = ESP_DiGetTmd(discTmd, &tmdSize);
        }
        ESP_CloseLib();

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

    if (err == 0) {
        /* Restarting from the partition that is already running */
        entry = partitions;
        partitions->type = OS_BOOT_PARTITION_TYPE;
        partitions->offset = OS_BOOT_PARTITION_OFFSET;
    } else {
        DVDLowIntType = 0;
        DVDLowClosePartition(callback);
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport("\nOSExec(): Failed to exec %d in %d\n", DVDLowIntType, 0x398);
            __OSReturnToMenuForError();
        }

        DVDLowIntType = 0;
        DVDLowUnencryptedRead(tables, 0x20, 0x10000, callback);
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport("\nOSExec(): Failed to exec %d in %d\n", DVDLowIntType, 0x3A2);
            __OSReturnToMenuForError();
        }

        DVDLowIntType = 0;
        DVDLowUnencryptedRead(partitions, 0x800, tables[0].offset,
                              callback);
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport("\nOSExec(): Failed to exec %d in %d\n", DVDLowIntType, 0x3AE);
            __OSReturnToMenuForError();
        }

        /* Find the partition of the wanted type, first in the first table,
         * then in the second one. */
        entry = NULL;
        cur = partitions;
        for (i = 0; i < tables[0].numPartitions; i++, cur++) {
            if (cur->type == __OSNextPartitionType) {
                entry = cur;
            }
        }

        if (entry == NULL) {
            cur = partitions + 4;
            for (i = 0; i < tables[1].numPartitions; i++, cur++) {
                if (cur->type == __OSNextPartitionType) {
                    entry = cur;
                }
            }
        }

        if (entry == NULL) {
            OSReport("\nOSExec(): The specified game doesn\'t exist in the disc\n");
            __OSReturnToMenuForError();
        }

        OS_BOOT_PARTITION_TYPE = entry->type;
        OS_BOOT_PARTITION_OFFSET = entry->offset;

        DVDLowIntType = 0;
        if (OS_LOCKED_FLAG == 0x80) {
            DVDLowOpenPartitionWithTmdAndTicketView(
                entry->offset, ticketView, tmdSize, discTmd, 0,
                NULL, callback);
        } else {
            DVDLowOpenPartition(entry->offset, NULL, 0, NULL,
                                discTmd, callback);
        }
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport("\nOSExec(): Failed to exec %d in %d\n", DVDLowIntType, 0x3EB);
            __OSReturnToMenuForError();
        }

        DVDLowIntType = 0;
        DVDLowClosePartition(callback);
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport("\nOSExec(): Failed to exec %d in %d\n", DVDLowIntType, 0x3F5);
            __OSReturnToMenuForError();
        }
    }

    titleId = discTmd->head.sysVersion;
    err = ESP_InitLib();
    if (err != 0) {
        OSReport("\nOSExec(): Failed to exec %d in %d\n", err, 0x400);
        __OSHotResetForError();
    }

    err = ESP_GetTicketViews(titleId, NULL, &count);
    if (count != 1 || err != 0) {
        OSReport("\nOSExec(): Failed to exec %d in %d\n", err, 0x409);
        __OSHotResetForError();
    }

    views = OSAllocFromMEM1ArenaLo((count * TICKET_VIEW_SIZE + 0x1F) & ~0x1Fu,
                                   0x20);
    err = ESP_GetTicketViews(titleId, views, &count);
    if (err != 0) {
        OSReport("\nOSExec(): Failed to exec %d in %d\n", err, 0x412);
        __OSHotResetForError();
    }

    DVDLowFinalize();

    /* Launch the new title. If its firmware reports more MEM2 than before, move
     * the MEM2 bounds in the OS globals back so that the size stays the same. */
    mem2Size = OS_SIMULATED_MEM2_SIZE;
    mem2End = (u32)OS_ACCESSIBLE_MEM2_END;
    DCStoreRange((void *)0x80003100, 0x100);

    err = ESP_LaunchTitle(titleId, views);
    if (err != 0) {
        OSReport("\nOSExec(): Failed to exec %d in %d\n", err, 0x422);
        __OSHotResetForError();
    }

    ESP_CloseLib();

    DCInvalidateRange((void *)0x80003100, 0x100);

    if (mem2Size < OS_SIMULATED_MEM2_SIZE) {
        OS_ACCESSIBLE_MEM2_END = (void*)(mem2Size - (OS_SIMULATED_MEM2_SIZE - (u32)OS_ACCESSIBLE_MEM2_END));
        OS_USABLE_MEM2_END = (void*)(mem2Size - (OS_SIMULATED_MEM2_SIZE - (u32)OS_USABLE_MEM2_END));
        OS_IPC_BUFFER_START = (void*)(mem2Size - (OS_SIMULATED_MEM2_SIZE - (u32)OS_IPC_BUFFER_START));
        OS_IPC_BUFFER_END = (void*)(mem2Size - (OS_SIMULATED_MEM2_SIZE - (u32)OS_IPC_BUFFER_END));
        OS_SIMULATED_MEM2_SIZE = mem2Size;
    }

    if (mem2End < (u32)OS_ACCESSIBLE_MEM2_END) {
        __OSInitMemoryProtection();
    }

    __OSInitIPCBuffer();
    IPCReInit();
    IPCCltReInit();
    DVDLowInit();

    DVDLowIntType = 0;
    DVDLowReadDiskID(&id, callback);
    while (DVDLowIntType == 0) {
    }
    if (DVDLowIntType != 1) {
        OSReport("\nOSExec(): Failed to exec %d in %d\n", DVDLowIntType, 0x44E);
        __OSReturnToMenuForError();
    }

    DVDLowIntType = 0;
    if (OS_LOCKED_FLAG == 0x80) {
        DVDLowOpenPartitionWithTmdAndTicketView(
            entry->offset, ticketView, tmdSize, discTmd, 0, NULL,
            callback);
    } else {
        DVDLowOpenPartition(entry->offset, NULL, 0, NULL, discTmd,
                            callback);
    }
    while (DVDLowIntType == 0) {
    }
    if (DVDLowIntType != 1) {
        OSReport("\nOSExec(): Failed to exec %d in %d\n", DVDLowIntType, 0x465);
        __OSReturnToMenuForError();
    }
}

void __OSLaunchMenu(void) {
    s32 result;
    u32 count = 1;
    void* pviews;

    OSSetArenaLo((void*)0x81280000);
    OSSetArenaHi((void*)0x812f0000);

    result = ESP_InitLib();
    if (result != 0) {
        return;
    }

    result = ESP_GetTicketViews(MENU_TITLE_ID, NULL, &count);
    if (count != 1 || result != 0) {
        return;
    }

    pviews = OSAllocFromMEM1ArenaLo((count * TICKET_VIEW_SIZE + 0x1F) & ~0x1Fu,
                                    0x20);
    result = ESP_GetTicketViews(MENU_TITLE_ID, pviews, &count);
    if (result != 0) {
        return;
    }

    result = ESP_LaunchTitle(MENU_TITLE_ID, pviews);
    if (result != 0) {
        return;
    }

    while (1)
        ;
}

/*
 * Synchronous absolute disc read: spins until the read completes and returns
 * to the menu on any error state.
 */
static void ReadDisc(void* addr, s32 length, s32 offset) {
    DVDCommandBlock block;

    DVDReadAbsAsyncPrio(&block, addr, length, offset, NULL, 0);
    while (DVDGetCommandBlockStatus(&block) != DVD_STATE_IDLE) {
        if (DVDGetCommandBlockStatus(&block) > DVD_STATE_WAITING ||
            DVDGetCommandBlockStatus(&block) < DVD_STATE_IDLE) {
            __OSReturnToMenuForError();
        }
    }
}

/*
 * Reads the apploader start sector from the disc and caches it.
 * 0x800030F4 holds the TGC header offset; the 0x40-byte header carries the
 * apploader offset at +0x38. The cached value is 0x2440 >> 2 when the disc
 * has no TGC header.
 */
static s32 GetApploaderPosition(void) {
    s32* tgcHeader;
    s32 apploaderOffsetInTGC;

    if (apploaderPosition != 0) {
        return apploaderPosition;
    }
    if (*(s32*)0x800030F4 != 0) {
        tgcHeader = OSAllocFromMEM1ArenaLo(0x40, 0x20);
        ReadDisc(tgcHeader, 0x40, *(s32*)0x800030F4 >> 2);
        apploaderOffsetInTGC = tgcHeader[0x38 / sizeof(s32)];
        apploaderPosition = (*(s32*)0x800030F4 + apploaderOffsetInTGC) >> 2;
    } else {
        apploaderPosition = 0x2440 >> 2;
    }
    return apploaderPosition;
}

/* Apploader image header read from the start of the apploader region. */
typedef struct AppLoaderStruct {
    char date[16];
    u32 entry;
    u32 size;
    u32 rebootSize;
    u32 reserved2;
} AppLoaderStruct;

/*
 * name-guess: LoadApploader. Reads the apploader header and image to
 * 0x81200000. The stack order of the command blocks in __OSBootDolSimple shows
 * that these two reads are in an inlined function of their own.
 */
static void LoadApploader(AppLoaderStruct* header) {
    ReadDisc(header, sizeof(AppLoaderStruct), GetApploaderPosition());
    ReadDisc((void*)0x81200000, ROUND_UP(header->size, 32),
             GetApploaderPosition() + (sizeof(AppLoaderStruct) >> 2));
    ICInvalidateRange((void*)0x81200000, ROUND_UP(header->size, 32));
}

static BOOL IsNewApploader(AppLoaderStruct* header) {
    return strncmp(header->date, "2004/02/01", 0xA) > 0 ? TRUE : FALSE;
}

/*
 * Boots the game DOL: prepares the boot-args block, resets the DVD layer,
 * then either runs the disc apploader (which streams the DOL) or loads the
 * DOL directly at 0x81330000.
 */
void __OSBootDolSimple(u32 doloffset, u32 restartCode, void* regionStart,
                       void* regionEnd, BOOL argsUseDefault, s32 argc,
                       char** argv) {
    AppLoaderStruct* header;
    OSExecParams* params;
    OSExecParams* paramsWork;
    u32 offset;
    u32 length;
    void* dst;
    void* (*appLoaderClose)(void);
    BOOL (*appLoaderMain)(void**, u32*, u32*);
    void (*appLoaderInit)(void (*)(const char*, ...));
    ESTitleId titleId ALIGN(32);

    OSDisableInterrupts();
    if (__OSInReboot) {
        __OSNextPartitionType = OS_BOOT_PARTITION_TYPE;
    }
    __OSRestoreCodeExecOnMEM1(0xBA2CF);

    params = (OSExecParams*)OSAllocFromMEM1ArenaLo(sizeof(OSExecParams), 1);
    params->valid = TRUE;
    params->restartCode = restartCode;
    params->regionStart = regionStart;
    params->regionEnd = regionEnd;
    params->argsUseDefault = argsUseDefault;

    if (!argsUseDefault) {
        params->argsAddr = OSAllocFromMEM1ArenaLo(0x2000, 1);
        if (__OSNextPartitionType == 2 && !__OSInReboot) {
            PackInstallerArgs(params->argsAddr, argc, argv);
        } else {
            PackArgs(params->argsAddr, argc, argv);
        }
    }

    DVDInit();
    DVDSetAutoInvalidation(TRUE);
    DVDResume();
    Prepared = FALSE;
    __DVDPrepareResetAsync(Callback);
    __OSMaskInterrupts(-0x10);
    __OSUnmaskInterrupts(0x10);
    OSEnableInterrupts();
    while (Prepared != TRUE) {
        ;
    }
    __OSLaunchNextFirmware();

    if (restartCode == 0xA0000000 && !__OSInReboot) {
        if (ESP_InitLib() != 0) {
            return;
        }
        if (ESP_GetTitleId(&titleId) != 0) {
            return;
        }
        if (ESP_CloseLib() != 0) {
            return;
        }
        snprintf((char*)params->argsAddr + (u32)argv[1], 0x11, "%016llx",
                 titleId);
    }

    header = (AppLoaderStruct*)OSAllocFromMEM1ArenaLo(sizeof(AppLoaderStruct),
                                                      0x20);
    LoadApploader(header);

    if (IsNewApploader(header)) {
        /* Disc apploader path: run the apploader, then stream the DOL
         * through its callbacks. */
        if (doloffset == 0xFFFFFFFF) {
            doloffset = GetApploaderPosition() +
                        ((header->size + sizeof(AppLoaderStruct)) >> 2);
        }
        params->bootDol = doloffset;
        ((void (*)(void*, void*, void*))header->entry)(
            &appLoaderInit, &appLoaderMain, &appLoaderClose);

        paramsWork = (OSExecParams*)OSAllocFromMEM1ArenaLo(sizeof(OSExecParams), 1);
        memcpy(paramsWork, params, sizeof(OSExecParams));
        OS_DOL_EXEC_PARAMS = paramsWork;
        appLoaderInit(OSReport);
        OSSetArenaLo(paramsWork);

        while (appLoaderMain(&dst, &length, &offset)) {
            ReadDisc(dst, (s32)length, (s32)(offset >> __DVDLayoutFormat));
        }
        doloffset = (u32)appLoaderClose();
        {
            u32* boot = (u32*)0x80000000;
            OS_CURRENT_APP_NAME = *boot;
            OS_CURRENT_APP_TYPE = 0x80;
        }
        paramsWork = (OSExecParams*)OSAllocFromMEM1ArenaLo(sizeof(OSExecParams), 1);
        memcpy(paramsWork, params, sizeof(OSExecParams));
        OS_DOL_EXEC_PARAMS = paramsWork;
        PI_HW_REGS[PI_RESET] = 7;
        OSDisableInterrupts();
        Run((void*)doloffset);
    } else {
        /* Direct DOL boot at 0x81330000. */
        *(void**)0x812FDFF0 = regionStart;
        *(void**)0x812FDFEC = regionEnd;
        *(u8*)0x800030E2 = TRUE;
        ReadDisc((void*)0x81330000, ROUND_UP(header->rebootSize, 32),
                 GetApploaderPosition() +
                     ((header->size + sizeof(AppLoaderStruct)) >> 2));
        ICInvalidateRange((void*)0x81330000, ROUND_UP(header->rebootSize, 32));
        OSDisableInterrupts();
        ICFlashInvalidate();
        Run((void*)0x81330000);
    }
}

void __OSBootDol(u32 doloffset, u32 restartCode, u32* argv) {
    char doloffInString[20];
    s32 argvlen;
    char** argvToPass;
    s32 i;
    void* saveStart;
    void* saveEnd;

    OSGetSaveRegion(&saveStart, &saveEnd);
    sprintf(doloffInString, "%d", doloffset);

    argvlen = 0;
    if (argv) {
        while (argv[argvlen]) {
            argvlen++;
        }
    }

    argvlen += 1;
    argvToPass = OSAllocFromMEM1ArenaLo((argvlen + 1) * sizeof(char*), 1);
    argvToPass[0] = doloffInString;

    for (i = 1; i < argvlen; i++) {
        argvToPass[i] = (char*)argv[i - 1];
    }

    __OSBootDolSimple(0xffffffff, restartCode, saveStart, saveEnd,
                      FALSE, argvlen, argvToPass);
}

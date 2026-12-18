#include <revolution/ESP.h>
#include <revolution/IPC.h>
#include <revolution/OS.h>
#include <revolution/os/OSArena.h>

#include <stdio.h>
#include <string.h>

#define MENU_TITLE_ID 0x0000000100000002
#define TICKET_VIEW_SIZE 0xD8

/* retail .sbss object is 8 bytes; only the low word is accessed */
volatile struct { int value; int _pad; } Prepared;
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
        *(u32*)&bootInfo2[8] = 0;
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
        *(u32*)&bootInfo2[8] = (u32)(ptr - bootInfo2);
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
        *(u32*)&bootInfo2[8] = 0;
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

        *(u32*)&bootInfo2[8] = (u32)(ptr - bootInfo2);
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

static void Callback() {
    Prepared.value = 1;
}

void __OSGetExecParams(OSExecParams* out) {
    if ((void*)OS_DOL_EXEC_PARAMS >= (void*)0x80000000) {
        memcpy(out, OS_DOL_EXEC_PARAMS, sizeof(OSExecParams));
    } else {
        out->valid = FALSE;
    }
}

extern volatile unsigned long DVDLowIntType;
void callback(unsigned long type) {
    DVDLowIntType = type;
}

//unused
void __OSSetExecParams(){
}

/**
 * Hex-encodes a UTF-16LE string (up to the first zero byte) into dst.
 * Returns 1 on success, 0 when src is NULL or contains an invalid digit.
 */
/**
 * Hex-encodes a UTF-16LE string (up to the first zero byte) into dst.
 * Returns TRUE on success, FALSE when srcName is NULL or contains an
 * invalid digit.
 */




/**
 * PackInstallerArgs: like PackArgs, but the odd/even index selects
 * UTF-16 (wcslen + Utf16ToArg) vs UTF-8 (strlen + strcpy) packing.
 */



/* Externs for the firmware-launch / disc-boot path (dvd_broadway.h / OS.h). */
typedef void (*DVDLowCallback)(u32 intType);
extern BOOL DVDLowInit(void);
extern BOOL DVDLowReadDiskID(DVDDiskID *out, DVDLowCallback callback);
extern BOOL DVDLowClosePartition(DVDLowCallback callback);
extern BOOL DVDLowUnencryptedRead(void *dst, u32 size, u32 offset,
                                  DVDLowCallback callback);
extern BOOL DVDLowFinalize(void);
extern BOOL DVDLowOpenPartitionWithTmdAndTicketView(const u32 offset,
                                                    const ESTicketView *ticket,
                                                    const u32 ticketViewSize,
                                                    const ESTitleMeta *tmd,
                                                    const u32 tmdSize,
                                                    const u8 *certs,
                                                    DVDLowCallback callback);
extern BOOL DVDLowOpenPartition(const u32 offset, const ESTicket *ticket,
                                const u32 certsSize, const u8 *certs,
                                ESTitleMeta *tmd, DVDLowCallback callback);
/* Retail defines these in OSExec.o (.sbss/.bss). */
volatile u32 DVDLowIntType;
extern void callback(u32 type);
static s32 apploaderPosition;
void* __OSNextPartitionType;
DVDDiskID id ALIGN(32);

extern void __OSGetPlayTime(ESTicketView *ticket, u32 *pLimit, u32 *pUsed);
extern void __OSWriteExpiredFlag(void);
extern BOOL OSPlayTimeIsLimited(void);
extern void __OSReturnToMenuForError(void);
extern void __OSHotResetForError(void);
extern void __OSInitMemoryProtection(void);
extern void __OSInitIPCBuffer(void);
extern void IPCReInit(void);
extern s32 IPCCltReInit(void);

/* Static error/status strings (retail pool). */
/* Retail pool strings (.data).
 * lbl_80551F30 = "\nOSExec(): Failed to exec %d in %d\n"
 * lbl_80551F54 = "\nOSExec(): The specified game doesn't exist in the disc\n" */
static char lbl_80551F30[0x24] =
    "\nOSExec(): Failed to exec %d in %d\n";
static char lbl_80551F54[0x39] =
    "\nOSExec(): The specified game doesn't exist in the disc\n";

void __OSLaunchNextFirmware(void) {
    u8 i;
    ESTicketView *ticketView;
    u32 codeStart;
    u32 codeSize;
    u8 *entry;
    u8 *bootInfo;
    ESTicketView *views;
    u8 *p2;
    u64 titleId;
    u8 *gameTmd;
    ESTitleMeta *discTmd;
    s32 err;
    u32 count;
    u32 tmdSize;
    u32 limit;
    u32 used;

    count = 1;
    err = -1;
    tmdSize = 0;

    bootInfo = (u8 *)OSAllocFromMEM1ArenaLo(0x20, 0x20);
    gameTmd = (u8 *)OSAllocFromMEM1ArenaLo(0x800, 0x20);
    discTmd = (ESTitleMeta *)OSAllocFromMEM1ArenaLo(0x4A00, 0x40);
    ticketView = (ESTicketView *)OSAllocFromMEM1ArenaLo(0xE0, 0x20);

    /* When the running title came from the disc, grab its ticket/TMD via ESP
     * and enforce play-time limits before relaunching firmware. */
    if ((u32)__OSNextPartitionType == *(u32 *)0x80003194 &&
        *(u32 *)0x80003198 != 0) {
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
            limit = 0;
            used = (u32)-1;
            __OSGetPlayTime(ticketView, &limit, &used);
            if (used == 0) {
                __OSWriteExpiredFlag();
                __OSReturnToMenuForError();
            }
        }
    }

    if (err == 0) {
        /* Disc path: stash the current title id at the head of the TMD
         * buffer so the partition lookup below sees it like the rest. */
        entry = gameTmd;
        *(u32 *)(gameTmd + 4) = *(u32 *)0x80003194;
        *(u32 *)(gameTmd + 0) = *(u32 *)0x80003198;
    } else {
        DVDLowIntType = 0;
        DVDLowClosePartition(callback);
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport(lbl_80551F30, DVDLowIntType, 0x398);
            __OSReturnToMenuForError();
        }

        DVDLowIntType = 0;
        DVDLowUnencryptedRead(bootInfo, 0x20, 0x10000, callback);
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport(lbl_80551F30, DVDLowIntType, 0x3A2);
            __OSReturnToMenuForError();
        }

        DVDLowIntType = 0;
        DVDLowUnencryptedRead(gameTmd, 0x800, *(u32 *)(bootInfo + 4),
                              callback);
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport(lbl_80551F30, DVDLowIntType, 0x3AE);
            __OSReturnToMenuForError();
        }

        /* Find the partition whose id matches __OSNextPartitionType: first
         * in the primary table (bootInfo[0] entries), then in the fallback
         * table (bootInfo[8] entries at gameTmd+0x20). */
        entry = NULL;
        p2 = gameTmd;
        for (i = 0; i < *(u32 *)bootInfo; i++, p2 += 8) {
            if (*(u32 *)(p2 + 4) == (u32)__OSNextPartitionType) {
                entry = p2;
            }
        }

        if (entry == NULL) {
            p2 = gameTmd + 0x20;
            for (i = 0; i < *(u32 *)(bootInfo + 8); i++, p2 += 8) {
                if (*(u32 *)(p2 + 4) == (u32)__OSNextPartitionType) {
                    entry = p2;
                }
            }
        }

        if (entry == NULL) {
            OSReport(lbl_80551F54);
            __OSReturnToMenuForError();
        }

        *(u32 *)0x80003194 = *(u32 *)(entry + 4);
        *(u32 *)0x80003198 = *(u32 *)(entry + 0);

        DVDLowIntType = 0;
        if (*(u8 *)0x80003187 == 0x80) {
            DVDLowOpenPartitionWithTmdAndTicketView(
                *(u32 *)(entry + 0), ticketView, tmdSize, discTmd, 0,
                NULL, callback);
        } else {
            DVDLowOpenPartition(*(u32 *)(entry + 0), NULL, 0, NULL,
                                discTmd, callback);
        }
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport(lbl_80551F30, DVDLowIntType, 0x3EB);
            __OSReturnToMenuForError();
        }

        DVDLowIntType = 0;
        DVDLowClosePartition(callback);
        while (DVDLowIntType == 0) {
        }
        if (DVDLowIntType != 1) {
            OSReport(lbl_80551F30, DVDLowIntType, 0x3F5);
            __OSReturnToMenuForError();
        }
    }

    titleId = discTmd->head.sysVersion;
    err = ESP_InitLib();
    if (err != 0) {
        OSReport(lbl_80551F30, err, 0x400);
        __OSHotResetForError();
    }

    err = ESP_GetTicketViews(titleId, NULL, &count);
    if (count != 1 || err != 0) {
        OSReport(lbl_80551F30, err, 0x409);
        __OSHotResetForError();
    }

    views = OSAllocFromMEM1ArenaLo((count * TICKET_VIEW_SIZE + 0x1F) & ~0x1Fu,
                                   0x20);
    err = ESP_GetTicketViews(titleId, views, &count);
    if (err != 0) {
        OSReport(lbl_80551F30, err, 0x412);
        __OSHotResetForError();
    }

    DVDLowFinalize();

    /* Snapshot the MEM1 arena bounds, flush the OS globals page, launch the
     * new title, then re-derive the arena/memory-protection state from the
     * post-launch globals. */
    codeStart = *(u32 *)0x8000311C;
    codeSize = *(u32 *)0x80003120;
    DCStoreRange((void *)0x80003100, 0x100);

    err = ESP_LaunchTitle(titleId, views);
    if (err != 0) {
        OSReport(lbl_80551F30, err, 0x422);
        __OSHotResetForError();
    }

    ESP_CloseLib();

    DCInvalidateRange((void *)0x80003100, 0x100);

    if (codeStart < *(u32 *)0x8000311C) {
        *(u32 *)0x80003120 = codeStart - (*(u32 *)0x8000311C - *(u32 *)0x80003120);
        *(u32 *)0x80003128 = codeStart - (*(u32 *)0x8000311C - *(u32 *)0x80003128);
        *(u32 *)0x80003130 = codeStart - (*(u32 *)0x8000311C - *(u32 *)0x80003130);
        *(u32 *)0x80003134 = codeStart - (*(u32 *)0x8000311C - *(u32 *)0x80003134);
        *(u32 *)0x8000311C = codeStart;
    }

    if (codeSize < *(u32 *)0x80003120) {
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
        OSReport(lbl_80551F30, DVDLowIntType, 0x44E);
        __OSReturnToMenuForError();
    }

    DVDLowIntType = 0;
    if (*(u8 *)0x80003187 == 0x80) {
        DVDLowOpenPartitionWithTmdAndTicketView(
            *(u32 *)(entry + 0), ticketView, tmdSize, discTmd, 0, NULL,
            callback);
    } else {
        DVDLowOpenPartition(*(u32 *)(entry + 0), NULL, 0, NULL, discTmd,
                            callback);
    }
    while (DVDLowIntType == 0) {
    }
    if (DVDLowIntType != 1) {
        OSReport(lbl_80551F30, DVDLowIntType, 0x465);
        __OSReturnToMenuForError();
    }
}

/* .sdata:0x80663240 "%016llx" - retail snprintf format, referenced via
 * sda21 from __OSBootDolSimple. */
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

static char lbl_80665B70[8] = "%016llx";

/* .data:0x8054E8B0 "2004/02/01" - retail apploader date string. */
static char lbl_80551F90[0xB] = "2004/02/01";

/* Missing from revolution/dvd.h. */
extern void DVDSetAutoInvalidation(BOOL invalidate);

/* Defined at the end of this TU (retail .fn Callback, local). */
extern void Callback(void);

/*
 * Synchronous absolute disc read: issues the read and spins until it
 * completes, returning to the menu on any error state. Inlined at every
 * call site (retail has no standalone symbol; each inlined copy owns its
 * own stack command block).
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
 * has no TGC header. Inlined into __OSBootDolSimple (the cache lives in
 * .sbss as "@LOCAL@GetApploaderPosition__Fv@apploaderPosition").
 */
static s32 GetApploaderPosition(void) {
    void* tgcHeader;
    s32 apploaderOffsetInTGC;

    if (apploaderPosition != 0) {
        return apploaderPosition;
    }
    if (*(s32*)0x800030F4 != 0) {
        tgcHeader = OSAllocFromMEM1ArenaLo(0x40, 0x20);
        ReadDisc(tgcHeader, 0x40, *(s32*)0x800030F4 >> 2);
        apploaderOffsetInTGC = *(s32*)((u8*)tgcHeader + 0x38);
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
 * 0x81200000. Evidence for a nested inline (not inline code in
 * __OSBootDolSimple): retail lays out the four inlined command blocks of
 * these two reads in ascending stack order (sp+0x120/0x150/0x180/0x1B0),
 * the reverse of the direct ReadDisc calls in __OSBootDolSimple itself
 * (sp+0xF0/0xC0/0x90/0x60); only an extra inline level reproduces it.
 */
static void LoadApploader(AppLoaderStruct* header) {
    ReadDisc(header, sizeof(AppLoaderStruct), GetApploaderPosition());
    ReadDisc((void*)0x81200000, ROUND_UP(header->size, 32),
             GetApploaderPosition() + (sizeof(AppLoaderStruct) >> 2));
    ICInvalidateRange((void*)0x81200000, ROUND_UP(header->size, 32));
}

static BOOL IsNewApploader(AppLoaderStruct* header) {
    return strncmp(header->date, lbl_80551F90, 0xA) > 0 ? TRUE : FALSE;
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
        __OSNextPartitionType = (void*)*(u32*)0x80003194;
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
        if ((u32)__OSNextPartitionType == 2 && !__OSInReboot) {
            PackInstallerArgs(params->argsAddr, argc, argv);
        } else {
            PackArgs(params->argsAddr, argc, argv);
        }
    }

    DVDInit();
    DVDSetAutoInvalidation(TRUE);
    DVDResume();
    Prepared.value = FALSE;
    __DVDPrepareResetAsync((DVDCommandCallback)Callback);
    __OSMaskInterrupts(-0x10);
    __OSUnmaskInterrupts(0x10);
    OSEnableInterrupts();
    while (Prepared.value != TRUE) {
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
        snprintf((char*)params->argsAddr + (u32)argv[1], 0x11, lbl_80665B70,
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
            *(u32*)0x80003180 = *boot;
            *(u8*)0x80003184 = 0x80;
        }
        paramsWork = (OSExecParams*)OSAllocFromMEM1ArenaLo(sizeof(OSExecParams), 1);
        memcpy(paramsWork, params, sizeof(OSExecParams));
        OS_DOL_EXEC_PARAMS = paramsWork;
        *(u32*)0xCC003024 = 7;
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

/* .sdata:0x80663248 "%d" - retail sprintf format string, referenced via
 * sda21 from __OSBootDol (MWCC_CASES §1h: fixed-size extern keeps the
 * retail pool label instead of a TU-local @N pool symbol). */
static char lbl_80665B78[3] = "%d";

void __OSBootDol(u32 doloffset, u32 restartCode, u32* argv) {
    char doloffInString[20];
    s32 argvlen;
    char** argvToPass;
    s32 i;
    void* saveStart;
    void* saveEnd;

    OSGetSaveRegion(&saveStart, &saveEnd);
    sprintf(doloffInString, lbl_80665B78, doloffset);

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




#ifndef RVL_SDK_OS_NANDBOOT_INFO_H
#define RVL_SDK_OS_NANDBOOT_INFO_H
#include <types.h>

#include <revolution/ESP/esp.h>
#ifdef __cplusplus
extern "C" {
#endif

// Contents of /shared2/sys/NANDBOOTINFO
typedef struct OSNandbootInfo {
    u32 checksum;    // at 0x0
    u32 argsOffset;  // at 0x4
    u8 field_0x8[2];
    u8 appType;      // at 0xA
    u8 titleType;    // at 0xB
    u32 launchCode;  // at 0xC
    u32 field_0x10[2];
    ESTitleId titleId; // at 0x18
    u8 args[0x1000]; // at 0x20
} OSNandbootInfo;    // size 0x1020

BOOL __OSCreateNandbootInfo(void);
BOOL __OSWriteNandbootInfo(OSNandbootInfo* info);

#ifdef __cplusplus
}
#endif
#endif

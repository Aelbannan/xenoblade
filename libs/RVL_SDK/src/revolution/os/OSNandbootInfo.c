#include <revolution/NAND.h>
#include <revolution/OS.h>
#include <revolution/os/OSNandbootInfo.h>

static char NandbootInfoPath[] = "/shared2/sys/NANDBOOTINFO";

// Sum of all words after the checksum itself
static u32 CheckSum(OSNandbootInfo* info) {
    u32* word = (u32*)info + 1;
    u32 sum = 0;
    s32 i;

    for (i = 0; i < (s32)(sizeof(OSNandbootInfo) / sizeof(u32)) - 1; i++) {
        sum += *word;
        word++;
    }

    return sum;
}

BOOL __OSCreateNandbootInfo(void) {
    NANDStatus status;
    NANDResult result = NANDPrivateGetStatus(NandbootInfoPath, &status);
    
    if (result == NAND_RESULT_OK && status.perm == 0x3F) {
        return TRUE;
    }
    
    if(result == NAND_RESULT_OK && status.perm != 0x3F) {
        if (NANDPrivateDelete(NandbootInfoPath)) {
            return FALSE;
        }
    }else if (result != NAND_RESULT_NOEXISTS) {
        return FALSE;
    }
        
    if (NANDPrivateCreate(NandbootInfoPath, 0x3F, 0)) {
        return FALSE;
    }
    
    return TRUE;
}

BOOL __OSWriteNandbootInfo(OSNandbootInfo* info) {
    NANDFileInfo fileInfo;

    u32 checksum = CheckSum(info);
    info->checksum = checksum;

    if (NANDPrivateOpen(NandbootInfoPath, &fileInfo, NAND_ACCESS_WRITE) == NAND_RESULT_OK) {
        if (NANDWrite(&fileInfo, info, sizeof(OSNandbootInfo)) != sizeof(OSNandbootInfo)) {
            NANDClose(&fileInfo);
            return FALSE;
        }
        return NANDClose(&fileInfo) == NAND_RESULT_OK;
    }
    return FALSE;
}

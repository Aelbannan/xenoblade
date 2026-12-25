// MPS header getters: copy the pack / system / packet header block the
// decoder filled in (work + 0x18 / 0x28 / 0xA8) back out to the caller.

#include <types.h>

#include "libs/CriWare/src/sofdec/sfdcore/mps/mps_types.h"


void MPSGET_Init(void) {}

void MPSGET_Finish(void) {}

s32 MPS_GetPackHd(MPS_WORK *work, MPS_PACKHD *hd) {
    if (MPSLIB_CheckHn(work)) {
        return MPSLIB_SetErr(NULL, 0xFF020201);
    }
    *hd = work->pack;
    return 0;
}

s32 MPS_GetSysHd(MPS_WORK *work, MPS_SYSHDR *hd, s32 idx) {
    if (MPSLIB_CheckHn(work)) {
        return MPSLIB_SetErr(NULL, 0xFF020202);
    }
    *hd = work->sys_save[idx];
    return 0;
}

s32 MPS_GetLastSysHd(MPS_WORK *work, MPS_SYSHDR *hd) {
    if (MPSLIB_CheckHn(work)) {
        return MPSLIB_SetErr(NULL, 0xFF020202);
    }
    *hd = work->sys;
    return 0;
}

s32 MPS_GetPketHd(MPS_WORK *work, MPS_PKETHD *hd) {
    if (MPSLIB_CheckHn(work)) {
        return MPSLIB_SetErr(NULL, 0xFF020203);
    }
    *hd = work->pket;
    return 0;
}

// Motion compensation of the MPEG video decoder: where the blocks go.
// libs/CriWare/src/sofdec/sfdcore/mpv/mpv_cmc.c

#include <harness_catalog.h>

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"

void MPVMC08_Init(MpvMcPrm* prm);
void MPVMC16_Init(MpvMcPrm* prm);
void mpvcmc_InitMcOiTa(MpvHn* self);

void MPVCMC_InitObj(MpvHn* hn) {
    MPVMC08_Init(&hn->mcPrm);
    MPVMC16_Init(&hn->mcPrm);
    mpvcmc_InitMcOiTa(hn);
}

void mpvcmc_InitMcOiTa(MpvHn* hn) {
    s32 ccnt = 4;
    MpvMcOi* oi = &hn->mcOiTa;
    MpvMcBlk* blk = oi->blk;
    u8* work = hn->mcWork;
    s32 i;

    if (hn->cfgImg[5] == 0) {
        ccnt = -1;
    }
    oi->ccnt = ccnt;
    for (i = 0; i < 6; i++) {
        blk[i].dst = work;
    }
    for (i = 0; i < 6; i++) {
        blk[i].pitch = 8;
    }
}

void MPVCMC_InitMcOiRt(MpvHn* hn) {
    s32 ccnt = 4;
    MpvMcOi* oi = &hn->mcOiRt;
    MpvMcBlk* blk = oi->blk;
    s32 pitch;
    s32 i;

    if (hn->cfgImg[5] == 0) {
        ccnt = -1;
    }
    oi->ccnt = ccnt;
    pitch = hn->para.plane[1].cpitch;
    for (i = 0; i < 2; i++) {
        blk[i].pitch = pitch;
    }
    pitch = hn->para.plane[1].ypitch;
    for (i = 2; i < 6; i++) {
        blk[i].pitch = pitch;
    }
}

void MPVCMC_SetCcnt(MpvHn* hn) {
    s32 ccnt = 4;
    if (hn->cfgImg[5] == 0) {
        ccnt = -1;
    }
    hn->mcOiTa.ccnt = ccnt;
    hn->mcOiRt.ccnt = ccnt;
}

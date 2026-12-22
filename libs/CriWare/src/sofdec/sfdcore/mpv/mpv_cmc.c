// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/mpv/mpv_cmc
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"

void MPVMC08_Init(u32* dst);
void MPVMC16_Init(void* this_ptr);
void mpvcmc_InitMcOiTa(MpvHn* self);

void MPVCMC_InitObj(void* self) {
    u8* base = (u8*)self;
    MPVMC08_Init((u32*)(base + 0xA4C));
    MPVMC16_Init(base + 0xA4C);
    mpvcmc_InitMcOiTa(self);
}

void mpvcmc_InitMcOiTa(MpvHn* hn) {
    s32 ccnt = 4;
    MpvMcOi* oi = &hn->mcOiTa;
    MpvMcRow* rows = oi->rows;
    s32 work = (s32)hn->mcWork;
    s32 i;

    if (hn->cfgImg[5] == 0) {
        ccnt = -1;
    }
    oi->ccnt = ccnt;
    for (i = 0; i < 6; i++) {
        rows[i].base = work;
    }
    for (i = 0; i < 6; i++) {
        rows[i].stride = 8;
    }
}

void MPVCMC_InitMcOiRt(MpvHn* hn) {
    s32 ccnt = 4;
    MpvMcOi* oi = &hn->mcOiRt;
    MpvMcRow* rows = oi->rows;
    s32 stride;
    s32 i;

    if (hn->cfgImg[5] == 0) {
        ccnt = -1;
    }
    oi->ccnt = ccnt;
    stride = hn->outFrame.stride;
    for (i = 0; i < 2; i++) {
        rows[i].stride = stride;
    }
    stride = hn->outFrame.chromaStride;
    for (i = 2; i < 6; i++) {
        rows[i].stride = stride;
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

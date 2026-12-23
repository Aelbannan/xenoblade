// MPEG video block decoder: default tables and per-frame setup.
// libs/CriWare/src/sofdec/sfdcore/mpv/mpv_bdec.c
#include <harness_catalog.h>
#include <string.h>

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"

#define DCTSIZE2 64

/* A run/level table and the number of bits its codes are shifted down by */
typedef struct MPVBDEC_RUNLEVEL {
    u32 tbl;
    u32 shift;
} MPVBDEC_RUNLEVEL;

/* VLC work area handed to MPVBDEC_Init (allocated by MPV_Init) */
typedef struct MPVBDEC_WORK {
    u8 field_0x0000[0x1100];
    u16 bitmsk[16];              /* 0x1100 */
    s8 zigzag[DCTSIZE2];         /* 0x1120 scan order in the order of the inverse DCT */
    u8 field_0x1160[0x80];
    u8 group_tbl[0x20];          /* 0x11E0 */
    MPVBDEC_RUNLEVEL runlevel[6]; /* 0x1200 */
} MPVBDEC_WORK;

extern int UTY_MemcpyDword(u32* dst, const u32* src, u32 n);
extern void MPVABDEC_Init(void);

/* Tables in use (mpv_vlc.c) */
extern u32 mpvvlc_run_level_4;
extern u32 mpvvlc_run_level_2;
extern u32 mpvvlc_run_level_1;
extern u32 mpvvlc_run_level_0a;
extern u32 mpvvlc_run_level_0b;
extern u32 mpvvlc_run_level_0c;
extern void* mpvvlc_y_dcsiz;
extern void* mpvvlc_c_dcsiz;
extern void* mpvvlc2_y_dcsiz;
extern void* mpvvlc2_c_dcsiz;

/* One entry per inverse DCT; only [2] is used */
extern u32 mpvabdec_funcs_idct[3];

/* Default intra quantizer matrix in the order of the inverse DCT */
u8 mpvbdec_dfl_iqm_general[DCTSIZE2] = {0};

/* One entry per inverse DCT; only [2] is filled in */
s8* mpvbdec_zigzag_idct[3] = {0};
u8* mpvbdec_dfl_iqm[3] = {0};

/* Mask of the bits that are left after n */
const u16 mpvbdec_bitmsk[16] = {
    0xFFFF, 0x7FFF, 0x3FFF, 0x1FFF, 0x0FFF, 0x07FF, 0x03FF, 0x01FF,
    0x00FF, 0x007F, 0x003F, 0x001F, 0x000F, 0x0007, 0x0003, 0x0001,
};

/* ISO 11172-2 scan order */
const s8 zigzag2seq[DCTSIZE2] = {
    0, 1, 8, 16, 9, 2, 3, 10,
    17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63,
};

/* ISO 11172-2 default intra quantizer matrix, raster order */
const u8 org_iqm[DCTSIZE2] = {
    8, 16, 19, 22, 26, 27, 29, 34,
    16, 16, 22, 24, 27, 29, 34, 37,
    19, 22, 26, 27, 29, 34, 34, 38,
    22, 22, 26, 27, 29, 34, 37, 40,
    22, 26, 27, 29, 32, 35, 40, 48,
    26, 27, 29, 32, 35, 40, 48, 58,
    26, 27, 29, 34, 38, 46, 56, 69,
    27, 29, 35, 38, 46, 56, 69, 83,
};

const u8 group_tbl[0x20] = {
    5, 4, 3, 3, 2, 2, 2, 2,
    1, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
};

static inline void mpvbdec_InitSeq2Idct(s8* seq2idct) {
    s32 i;

    for (i = 0; i < DCTSIZE2; i++) {
        seq2idct[i] = i;
    }
}

static inline void mpvbdec_InitScan(MPVBDEC_WORK* work, const s8* seq2idct) {
    s32 i;

    for (i = 0; i < DCTSIZE2; i++) {
        work->zigzag[i] = seq2idct[zigzag2seq[i]];
        mpvbdec_dfl_iqm_general[seq2idct[i]] = org_iqm[i];
    }
}

void MPVBDEC_Init(MPVBDEC_WORK* work) {
    s8 seq2idct[DCTSIZE2];

    mpvbdec_InitSeq2Idct(seq2idct);
    mpvbdec_InitScan(work, seq2idct);
    mpvbdec_zigzag_idct[2] = work->zigzag;
    mpvbdec_dfl_iqm[2] = mpvbdec_dfl_iqm_general;

    UTY_MemcpyDword((u32*)work->bitmsk, (const u32*)mpvbdec_bitmsk, sizeof(mpvbdec_bitmsk) / 4);
    memcpy(work->group_tbl, group_tbl, sizeof(group_tbl));

    work->runlevel[0].tbl = mpvvlc_run_level_4 - 0x10;
    work->runlevel[0].shift = 21;
    work->runlevel[1].tbl = mpvvlc_run_level_2 - 0x20;
    work->runlevel[1].shift = 19;
    work->runlevel[2].tbl = mpvvlc_run_level_1 - 0x20;
    work->runlevel[2].shift = 18;
    work->runlevel[3].tbl = mpvvlc_run_level_0a - 0x20;
    work->runlevel[3].shift = 17;
    work->runlevel[4].tbl = mpvvlc_run_level_0b - 0x20;
    work->runlevel[4].shift = 16;
    work->runlevel[5].tbl = mpvvlc_run_level_0c - 0x20;
    work->runlevel[5].shift = 15;

    MPVABDEC_Init();
}

/* Selects the block decoder and the DC size tables of the picture */
void MPVBDEC_StartFrame(MpvHn* h) {
    MpvIntraFn* funcs = (MpvIntraFn*)mpvabdec_funcs_idct[2];

    if (h->stcCode[0] != 8) {
        if (h->idcPrec == 0) {
            h->intraFn = funcs[0];
        } else {
            h->intraFn = funcs[1];
        }
        h->nintraFn = funcs[2];
        h->field_0xd44 = 0;
    }
    if (h->idcPrec == 0) {
        h->dcSizTblY = mpvvlc_y_dcsiz;
        h->dcSizTblC = mpvvlc_c_dcsiz;
    } else {
        h->dcSizTblY = mpvvlc2_y_dcsiz;
        h->dcSizTblC = mpvvlc2_c_dcsiz;
    }
}

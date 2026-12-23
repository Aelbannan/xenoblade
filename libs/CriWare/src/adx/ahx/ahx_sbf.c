// AHX synthesis filter bank: tables and handles.
// libs/CriWare/src/adx/ahx/ahx_sbf.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/ahx/ahx_sbf.h"

#define AHXSBF_ALIGN32(p) (((u32)(p) + 31) & ~31)

f32* ahxsbf_synthesis_filter_table2 = NULL;  /* aligned copy inside ahxsbf_ftbl's area */
f32* ahxsbf_synthesis_window_table2 = NULL;  /* aligned copy inside ahxsbf_wtbl's area */
s32 ahxsbf_init_cnt = 0;
s32 ahxsbf_filter_flg = 0;
f32* ahxsbf_ftbl = NULL;
f32* ahxsbf_wtbl = NULL;

void ahxsbf_init_filter(void);

void AHXDCD_SetupFtbl(f32* tbl, s32 size) { ahxsbf_ftbl = tbl; }

void AHXDCD_SetupWtbl(f32* tbl, s32 size) { ahxsbf_wtbl = tbl; }

void AHXSBF_Init(void) {
    if (ahxsbf_init_cnt == 0) {
        ahxsbf_init_filter();
    }
    ahxsbf_init_cnt++;
}

/* Moves both tables up to a 32-byte boundary, once, and scales the window to 32-bit samples. */
void ahxsbf_init_filter(void) {
    s8* src;
    s8* dst;
    s32 i;

    if (ahxsbf_filter_flg != 0) return;

    src = (s8*)ahxsbf_wtbl;
    ahxsbf_synthesis_window_table2 = (f32*)AHXSBF_ALIGN32(src);
    dst = (s8*)ahxsbf_synthesis_window_table2;
    for (i = AHXSBF_WTBL_LEN * 4; i >= 0; i--) {
        dst[i] = src[i];
    }
    for (i = 0; i < AHXSBF_WTBL_LEN; i++) {
        ahxsbf_synthesis_window_table2[i] *= 2147483648.0f;
    }

    src = (s8*)ahxsbf_ftbl;
    ahxsbf_synthesis_filter_table2 = (f32*)AHXSBF_ALIGN32(src);
    dst = (s8*)ahxsbf_synthesis_filter_table2;
    for (i = AHXSBF_FTBL_LEN * 4; i >= 0; i--) {
        dst[i] = src[i];
    }

    ahxsbf_filter_flg = 1;
}

void AHXSBF_Finish(void) { ahxsbf_init_cnt--; }

AHXSBF* AHXSBF_Create(void* work, s32 size) {
    AHXSBF* sbf = work;

    memset(sbf, 0, size);
    sbf->pos[1] = 64;
    sbf->pos[0] = 64;
    sbf->wtbl = ahxsbf_synthesis_window_table2;
    sbf->ftbl = ahxsbf_synthesis_filter_table2;
    sbf->used = 1;
    return sbf;
}

void AHXSBF_Destroy(AHXSBF* sbf) { memset(sbf, 0, sizeof(AHXSBF)); }

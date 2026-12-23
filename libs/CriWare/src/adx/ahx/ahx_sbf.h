#ifndef CRIWARE_AHX_SBF_H
#define CRIWARE_AHX_SBF_H

#include <types.h>

#define AHXSBF_NUM_LEV 32
#define AHXSBF_BUF_LEN 1024
#define AHXSBF_FTBL_LEN 2048
#define AHXSBF_WTBL_LEN 512

/* Synthesis filter bank of one channel */
typedef struct AHXSBF {
    s8 used;                     /* 0x00 */
    s32 pos[2];                  /* 0x04 write position in buf, per channel */
    f32* ftbl;                   /* 0x0C 64 rows of 32 cosine terms, 32-byte aligned */
    f32* wtbl;                   /* 0x10 32 rows of 16 window taps, 32-byte aligned */
    f32 buf[1][AHXSBF_BUF_LEN];  /* 0x14 */
} AHXSBF;                        /* 0x1014 */

void AHXDCD_SetupFtbl(f32* tbl, s32 size);
void AHXDCD_SetupWtbl(f32* tbl, s32 size);

void AHXSBF_Init(void);
void AHXSBF_Finish(void);
AHXSBF* AHXSBF_Create(void* work, s32 size);
void AHXSBF_Destroy(AHXSBF* sbf);
void AHXSBF_Synthesize(AHXSBF* sbf, f32* pcm, s32 ch, s16* out);

void ahxsbf_mult_flt_ex(f32* pcm, f32* ftbl, f32* out);

void ahxsbf_mult_float_win0(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win1(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win2(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win3(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win4(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win5(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win6(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win7(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win8(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win9(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win10(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win11(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win12(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win13(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win14(f32* buf, f32* wtbl, s16* out);
void ahxsbf_mult_float_win15(f32* buf, f32* wtbl, s16* out);

#endif

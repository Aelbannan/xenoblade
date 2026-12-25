// CriWare DCT library: inverse transform with integers (dct_isr.c).

#include <harness_catalog.h>
static const double cos_tbl[8] = {
    0.35355339059327379,
    0.49039264020161522,
    0.46193976625564337,
    0.41573480615127262,
    0.35355339059327379,
    0.27778511650980109,
    0.19134171618254489,
    0.097545161008064138,
};

const s32 sDctShift[4] = { 11, 16, 16, 0 };

char* dctisr_version_dummy; /* version string, only kept */
double sfsd_scale_tbl_f[64];
s16 sfsd_scale_tbl[64];
s16 sfsd_scale_tbl2[64];
s16 PreIDCT[0x1000];

#include <math.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/sfdcore/dct/dct.h"

void initSparseTbl(void);

#define DCT_FLOOR(x) (((double)(s32)(x) > (x)) ? ((s32)(x) - 1) : (s32)(x))

/* Initialize DCT ISR coefficient tables (8x8 cos matrix scaled to s16). */
static inline void initScaleTbl(void) {
    int i, j;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            double p = cos_tbl[i] * cos_tbl[j];
            sfsd_scale_tbl_f[i * 8 + j] = p;
            sfsd_scale_tbl[i * 8 + j] = (s16)DCT_FLOOR(p * 131072.0 + 0.5);
            sfsd_scale_tbl2[i * 8 + j] = (s16)DCT_FLOOR(p * 2097152.0 + 0.5);
        }
    }
}

void DCT_IsrInit(void) {
    dctisr_version_dummy = DCT_GetVerStr();
    initScaleTbl();
    initSparseTbl();
}

void DCT_IsrInitScaleTbl(s16* tbl) {
    memcpy(tbl, sfsd_scale_tbl, 0x80);
}

void MSID_JRevDctDense(s16* blk, s32 unused);
void MSID_JRevDctSparse(s16* blk, s32 pos);
void DCT_IsrTrans(s16* coef, s32 last) {
    if (last < 0) {
        MSID_JRevDctDense(coef, -last);
    } else {
        MSID_JRevDctSparse(coef, last);
    }
}

void initSparseTbl(void) {
    s16 buf[64];
    double tmp[64];
    double out[64];
    s16 *row;
    int i;

    memset(PreIDCT, 0, 0x2000);
    DCT_AcInit();

    row = PreIDCT;

    for (i = 0; i < 64; i++, row += 64) {
        s16 *ps = sfsd_scale_tbl;
        double *pt = tmp;
        double *po;
        s16 *pr;
        s16 *pb;
        int col;

        for (col = 0; col < 64; ps++, pt++, col++) {
            if (col == i) {
                *pt = 4194304.0 / (double)*ps;
            } else {
                *pt = 0.0;
            }
        }

        DCT_AcIdctDouble(tmp, out);

        po = out;
        pr = row;
        for (col = 0; col < 64; col++, po++, pr++) {
            double v = *po;
            if (v >= 0.0) {
                double t = 0.5 + v;
                *pr = (s16)DCT_FLOOR(t);
            } else {
                double t = 0.5 + (-v);
                *pr = (s16)(-DCT_FLOOR(t));
            }
        }

        pr = row;
        pb = buf;
        for (col = 0; col < 64; col++) {
            *pb++ = *pr++;
        }
        pb = buf;
        for (col = 0; col < 64; col++) {
            *--pr = *pb++;
        }
    }
}

void MSID_JRevDctSparse(s16* blk, s32 pos) {
    if (pos == 0) {
        u32 pair;
        s32 dc = blk[0];
        s32 val;
        u32* dst = (u32*)blk;
        int i;
        if (dc < 0) {
            dc = -dc;
            val = -(s32)((u32)(dc + 32) >> 6);
        } else {
            val = (s32)((u32)(dc + 32) >> 6);
        }
        pair = ((u32)(u16)val << 16) | (u16)val;
        for (i = 31; i >= 0; i--) {
            dst[i] = pair;
        }
    } else {
        s32 coef = blk[pos];
        s16* dst = blk + 64;
        s16* tbl = &PreIDCT[pos * 64];
        s32 cnt = 16;
        do {
            s32 v;
            v = tbl[0] * coef;
            if (v >= 0) {
                *--dst = (s16)((u32)(v + 1024) >> 11);
            } else {
                *--dst = (s16)(-(s32)((u32)(1024 - v) >> 11));
            }
            v = tbl[1] * coef;
            if (v >= 0) {
                *--dst = (s16)((u32)(v + 1024) >> 11);
            } else {
                *--dst = (s16)(-(s32)((u32)(1024 - v) >> 11));
            }
            v = tbl[2] * coef;
            if (v >= 0) {
                *--dst = (s16)((u32)(v + 1024) >> 11);
            } else {
                *--dst = (s16)(-(s32)((u32)(1024 - v) >> 11));
            }
            v = tbl[3] * coef;
            tbl += 4;
            if (v >= 0) {
                *--dst = (s16)((u32)(v + 1024) >> 11);
            } else {
                *--dst = (s16)(-(s32)((u32)(1024 - v) >> 11));
            }
        } while (--cnt != 0);
    }
}

#define DCTSIZE 8
#define CONST_BITS 16
#define PASS2_BITS 6 /* scale of the coefficients, removed in the second pass */
#define FIX(x) ((s32)((x) * (1 << CONST_BITS) + 0.5))
#define DESCALE(x, n) (((x) + (1 << ((n) - 1))) >> (n))

/*
 * Full inverse DCT after Arai, Agui and Nakajima (the factors 1.082392200, 1.414213562 and 2.613125930 of the
 * scaled 8 point transform), in the frame of the classic j_rev_dct: rows first, with a shortcut for rows that
 * only have a DC term, then columns. The working variables are used again as soon as their value is dead.
 */
void MSID_JRevDctDense(s16* blk, s32 unused) {
    s32 tmp2;
    s32 z12, z11;
    s32 d0, d2, d3, d4, d5, d6, d7, d1;
    s32 colctr;
    s32 tmp0, tmp1;
    s16* dataptr;
    s32 z10;
    s32 rowctr;

    /* Pass 1: rows. */
    dataptr = blk;
    for (rowctr = DCTSIZE - 1; rowctr >= 0; rowctr--, dataptr += DCTSIZE) {
        s32* idataptr = (s32*)dataptr;

        d0 = dataptr[0];
        d1 = dataptr[1];
        if (d1 == 0 && (idataptr[1] | idataptr[2] | idataptr[3]) == 0) {
            if (d0) {
                s32 v = (d0 << 16) | (d0 & 0xffff);

                idataptr[3] = v;
                idataptr[2] = v;
                idataptr[1] = v;
                idataptr[0] = v;
            }
            continue;
        }
        d2 = dataptr[2];
        d4 = dataptr[4];
        d3 = dataptr[3];
        d5 = dataptr[5];
        d6 = dataptr[6];
        d7 = dataptr[7];

        /* Even part. */
        d0 <<= CONST_BITS;
        d4 <<= CONST_BITS;
        tmp1 = d2 - d6;
        tmp0 = d0 + d4;
        d4 = d0 - d4;
        d6 += d2;
        d6 <<= CONST_BITS;
        d2 = tmp1 * FIX(1.414213562);
        d2 -= d6;
        d0 = tmp0 + d6;
        tmp1 = tmp0 - d6;
        tmp2 = d4 + d2;
        tmp0 = d4 - d2;

        /* Odd part. */
        z10 = d5 - d3;
        d3 += d5;
        z12 = d1 - d7;
        z11 = d1 + d7;
        d1 = z11 - d3;
        d1 *= FIX(1.414213562);
        d3 += z11;
        d3 <<= CONST_BITS;
        z11 = (z10 - z12) * FIX(0.765366865);
        z10 = z11 - z10 * FIX(2.613125930);
        z12 = z12 * FIX(1.082392200) - z11;
        z12 -= d3;
        d1 -= z12;
        z10 = -(z10 + d1);

        dataptr[0] = DESCALE(d0 + d3, CONST_BITS);
        dataptr[1] = DESCALE(tmp2 + z12, CONST_BITS);
        dataptr[2] = DESCALE(tmp0 + d1, CONST_BITS);
        dataptr[3] = DESCALE(tmp1 + z10, CONST_BITS);
        dataptr[4] = DESCALE(tmp1 - z10, CONST_BITS);
        dataptr[5] = DESCALE(tmp0 - d1, CONST_BITS);
        dataptr[6] = DESCALE(tmp2 - z12, CONST_BITS);
        dataptr[7] = DESCALE(d0 - d3, CONST_BITS);
    }

    /* Pass 2: columns. */
    dataptr = blk;
    for (colctr = DCTSIZE + 1; --colctr;) {
        d0 = dataptr[DCTSIZE * 0];
        d1 = dataptr[DCTSIZE * 1];
        d2 = dataptr[DCTSIZE * 2];
        d4 = dataptr[DCTSIZE * 4];
        d3 = dataptr[DCTSIZE * 3];
        d5 = dataptr[DCTSIZE * 5];
        d6 = dataptr[DCTSIZE * 6];
        d7 = dataptr[DCTSIZE * 7];

        /* Even part. */
        d0 <<= CONST_BITS;
        d4 <<= CONST_BITS;
        tmp1 = d2 - d6;
        tmp0 = d0 + d4;
        d4 = d0 - d4;
        d6 += d2;
        d6 <<= CONST_BITS;
        d2 = tmp1 * FIX(1.414213562);
        d2 -= d6;
        d0 = tmp0 + d6;
        tmp1 = tmp0 - d6;
        tmp2 = d4 + d2;
        tmp0 = d4 - d2;

        /* Odd part. */
        z10 = d5 - d3;
        d3 += d5;
        z12 = d1 - d7;
        z11 = d1 + d7;
        d1 = z11 - d3;
        d1 *= FIX(1.414213562);
        d3 += z11;
        d3 <<= CONST_BITS;
        z11 = (z10 - z12) * FIX(0.765366865);
        z10 = z11 - z10 * FIX(2.613125930);
        z12 = z12 * FIX(1.082392200) - z11;
        z12 -= d3;
        d1 -= z12;
        z10 = -(z10 + d1);

        dataptr[DCTSIZE * 0] = DESCALE(d0 + d3, CONST_BITS + PASS2_BITS);
        dataptr[DCTSIZE * 1] = DESCALE(tmp2 + z12, CONST_BITS + PASS2_BITS);
        dataptr[DCTSIZE * 2] = DESCALE(tmp0 + d1, CONST_BITS + PASS2_BITS);
        dataptr[DCTSIZE * 3] = DESCALE(tmp1 + z10, CONST_BITS + PASS2_BITS);
        dataptr[DCTSIZE * 4] = DESCALE(tmp1 - z10, CONST_BITS + PASS2_BITS);
        dataptr[DCTSIZE * 5] = DESCALE(tmp0 - d1, CONST_BITS + PASS2_BITS);
        dataptr[DCTSIZE * 6] = DESCALE(tmp2 - z12, CONST_BITS + PASS2_BITS);
        dataptr[DCTSIZE * 7] = DESCALE(d0 - d3, CONST_BITS + PASS2_BITS);
        dataptr++;
    }
}

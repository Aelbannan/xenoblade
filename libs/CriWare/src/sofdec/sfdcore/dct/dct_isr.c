// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/dct/dct_isr
// Replace stubs with high-level C/C++ during decomp.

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

int dctisr_version_dummy;
double sfsd_scale_tbl_f[64];
s16 sfsd_scale_tbl[64];
s16 sfsd_scale_tbl2[64];
s16 PreIDCT[0x1000];

#include <math.h>


extern char *DCT_GetVerStr(void);
extern void initSparseTbl(void);
extern void DCT_AcInit(void);
extern void DCT_AcIdctDouble(const double *in, double *out);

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
    dctisr_version_dummy = (u32)DCT_GetVerStr();
    initScaleTbl();
    initSparseTbl();
}

void* memcpy(void* dst, const void* src, size_t n);
void DCT_IsrInitScaleTbl(void* dst) {
    memcpy(dst, sfsd_scale_tbl, 0x80);
}

void MSID_JRevDctDense(s16* blk, s32 unused);
void MSID_JRevDctSparse(s16* blk, s32 pos);
void DCT_IsrTrans(void* self, s32 val) {
    if (val < 0) {
        MSID_JRevDctDense((s16*)self, -val);
    } else {
        MSID_JRevDctSparse((s16*)self, val);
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

static inline void jrevdct_row(s16* blk) {
    s16* p = blk;
    s32 cnt;

    for (cnt = 0; cnt < 8; cnt++, p += 8) {
        s32 x1 = p[1];
        s32 x0 = p[0];
        if (x1 == 0 && (((u32*)p)[1] | ((u32*)p)[2] | ((u32*)p)[3]) == 0) {
            if (x0 != 0) {
                u32 pair = ((u32)(u16)x0 << 16) | (u16)x0;
                ((u32*)p)[3] = pair;
                ((u32*)p)[2] = pair;
                ((u32*)p)[1] = pair;
                ((u32*)p)[0] = pair;
            }
            continue;
        }
        {
            s32 x7 = p[7];
            s32 x3 = p[3];
            s32 x5 = p[5];
            s32 x2 = p[2];
            s32 x6 = p[6];
            s32 x4 = p[4];

            s32 z10 = x5 - x3;
            s32 z11 = x1 + x7;
            s32 z12 = x1 - x7;
            s32 z13 = x5 + x3;
            s32 tmp7 = (z11 + z13) << 16;
            s32 tmp11 = (z11 - z13) * 92682;
            s32 z5 = (z10 - z12) * 50159;
            s32 tmp10 = z12 * 70936 - z5;
            s32 tmp12 = z5 - z10 * 171254;
            s32 tmp6 = tmp10 - tmp7;
            s32 tmp5 = tmp11 - tmp6;
            s32 tmp4 = -(tmp12 + tmp5);
            s32 d0 = x0 << 16;
            s32 d4 = x4 << 16;
            s32 e3 = (x2 + x6) << 16;
            s32 e2 = (x2 - x6) * 92682 - e3;
            s32 e0 = d0 + d4;
            s32 e1 = d0 - d4;
            s32 tmp0 = e0 + e3;
            s32 tmp3 = e0 - e3;
            s32 tmp1 = e1 + e2;
            s32 tmp2 = e1 - e2;

            p[0] = (s16)((tmp0 + tmp7 + 0x8000) >> 16);
            p[1] = (s16)((tmp1 + tmp6 + 0x8000) >> 16);
            p[2] = (s16)((tmp2 + tmp5 + 0x8000) >> 16);
            p[3] = (s16)((tmp3 + tmp4 + 0x8000) >> 16);
            p[4] = (s16)((tmp3 - tmp4 + 0x8000) >> 16);
            p[5] = (s16)((tmp2 - tmp5 + 0x8000) >> 16);
            p[6] = (s16)((tmp1 - tmp6 + 0x8000) >> 16);
            p[7] = (s16)((tmp0 - tmp7 + 0x8000) >> 16);
        }
    }
}

static inline void jrevdct_col(s16* blk) {
    s32 cnt = 9;

    while (--cnt != 0) {
        s32 x1 = blk[8];
        s32 x7 = blk[56];
        s32 x3 = blk[24];
        s32 x5 = blk[40];
        s32 x2 = blk[16];
        s32 x6 = blk[48];
        s32 x0 = blk[0];
        s32 x4 = blk[32];

        s32 d0 = x0 << 16;
        s32 d4 = x4 << 16;
        s32 e3 = (x2 + x6) << 16;
        s32 e2 = (x2 - x6) * 92682 - e3;
        s32 e0 = d0 + d4;
        s32 e1 = d0 - d4;
        s32 tmp0 = e0 + e3;
        s32 tmp3 = e0 - e3;
        s32 tmp1 = e1 + e2;
        s32 tmp2 = e1 - e2;
        s32 z10 = x5 - x3;
        s32 z11 = x1 + x7;
        s32 z12 = x1 - x7;
        s32 z13 = x5 + x3;
        s32 tmp7 = (z11 + z13) << 16;
        s32 tmp11 = (z11 - z13) * 92682;
        s32 z5 = (z10 - z12) * 50159;
        s32 tmp10 = z12 * 70936 - z5;
        s32 tmp12 = z5 - z10 * 171254;
        s32 tmp6 = tmp10 - tmp7;
        s32 tmp5 = tmp11 - tmp6;
        s32 tmp4 = -(tmp12 + tmp5);

        blk[0]  = (s16)((tmp0 + tmp7 + 0x200000) >> 22);
        blk[8]  = (s16)((tmp1 + tmp6 + 0x200000) >> 22);
        blk[16] = (s16)((tmp2 + tmp5 + 0x200000) >> 22);
        blk[24] = (s16)((tmp3 + tmp4 + 0x200000) >> 22);
        blk[32] = (s16)((tmp3 - tmp4 + 0x200000) >> 22);
        blk[40] = (s16)((tmp2 - tmp5 + 0x200000) >> 22);
        blk[48] = (s16)((tmp1 - tmp6 + 0x200000) >> 22);
        blk[56] = (s16)((tmp0 - tmp7 + 0x200000) >> 22);
        blk++;
    }
}

void MSID_JRevDctDense(s16* blk, s32 unused) {
    (void)unused;
    jrevdct_row(blk);
    jrevdct_col(blk);
}

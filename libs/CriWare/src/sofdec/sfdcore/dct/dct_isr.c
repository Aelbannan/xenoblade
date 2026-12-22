// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/dct/dct_isr
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
// Retail .rodata 0x8051C3B0-0x8051C430 (0x80 B): 16 doubles (first 8 cos, 2 tiny denormals, 0.5, 131072, 2097152, magic, 4194304, 0)
// Use raw bytes to avoid literal range issues for the denormals.
__declspec(section ".rodata") __attribute__((aligned(8))) const unsigned char lbl_eu_8051C3B0[0x80] = {
    0x3F,0xD6,0xA0,0x9E,0x66,0x7F,0x3B,0xCD,0x3F,0xDF,0x62,0x97,0xCF,0xF7,0x5C,0xB0,
    0x3F,0xDD,0x90,0x6B,0xCF,0x32,0x8D,0x46,0x3F,0xDA,0x9B,0x66,0x29,0x0E,0xA1,0xA3,
    0x3F,0xD6,0xA0,0x9E,0x66,0x7F,0x3B,0xCD,0x3F,0xD1,0xC7,0x3B,0x39,0xAE,0x68,0xC8,
    0x3F,0xC8,0x7D,0xE2,0xA6,0xAE,0xA9,0x63,0x3F,0xB8,0xF8,0xB8,0x3C,0x69,0xA6,0x0B,
    0x00,0x00,0x00,0x0B,0x00,0x00,0x00,0x10,0x00,0x00,0x00,0x10,0x00,0x00,0x00,0x00,
    0x3F,0xE0,0x00,0x00,0x00,0x00,0x00,0x00,0x41,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x41,0x40,0x00,0x00,0x00,0x00,0x00,0x00,0x43,0x30,0x00,0x00,0x80,0x00,0x00,0x00,
    0x41,0x50,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
};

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
void DCT_IsrInit(void) {
    double *cos_tbl = (double*)lbl_eu_8051C3B0;
    double s1, bias, s2;
    int i, j;

    dctisr_version_dummy = (u32)DCT_GetVerStr();

    s1 = cos_tbl[11];
    bias = cos_tbl[10];
    s2 = cos_tbl[12];

    for (i = 0; i < 8; i++) {
        double row = cos_tbl[i];
        double *pd = sfsd_scale_tbl_f + i * 8;
        s16 *ps1 = sfsd_scale_tbl + i * 8;
        s16 *ps2 = sfsd_scale_tbl2 + i * 8;
        double *pc = cos_tbl;
        for (j = 0; j < 8; j++) {
            double p = row * *pc++;
            double v1;
            double v2;
            *pd++ = p;
            v1 = s1 * p + bias;
            *ps1++ = (s16)DCT_FLOOR(v1);
            v2 = s2 * p + bias;
            *ps2++ = (s16)DCT_FLOOR(v2);
        }
    }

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
    double out[64];
    double tmp[64];
    double *cos_tbl = (double*)lbl_eu_8051C3B0;
    double bias;
    double scale;
    double zero;
    s16 *row;
    int i;

    memset(PreIDCT, 0, 0x2000);
    DCT_AcInit();

    bias = cos_tbl[10];  /* 0.5 */
    scale = cos_tbl[14]; /* 4194304.0 */
    zero = cos_tbl[15];  /* 0.0 */
    row = PreIDCT;

    for (i = 0; i < 64; i++, row += 64) {
        s16 *ps = sfsd_scale_tbl;
        double *pt = tmp;
        double *po;
        s16 *pr;
        s16 *pb;
        int col;

        for (col = 0; col < 64; col++, ps++, pt++) {
            if (col == i) {
                *pt = scale / (double)*ps;
            } else {
                *pt = zero;
            }
        }

        DCT_AcIdctDouble(tmp, out);

        po = out;
        pr = row;
        for (col = 0; col < 64; col++, po++, pr++) {
            double v = *po;
            if (v >= zero) {
                double t = bias + v;
                *pr = (s16)DCT_FLOOR(t);
            } else {
                double t = bias + (-v);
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

void MSID_JRevDctDense(s16* blk, s32 unused) {
    s16* p = blk;
    s32 cnt;
    (void)unused;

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

            s32 z12 = x1 - x7;
            s32 t10 = z12 * 70936;
            s32 z10 = x5 - x3;
            s32 z13 = x3 + x5;
            s32 e2_diff = x2 - x6;
            s32 e2_sum = x2 + x6;
            s32 z5 = (z10 - z12) * 50159;
            s32 z11 = x1 + x7;
            s32 tmp11_a = z11 - z13;
            s32 tmp7 = (z11 + z13) << 16;
            s32 tmp10 = t10 - z5;
            s32 d0 = x0 << 16;
            s32 t12 = z10 * 171254;
            s32 d4 = x4 << 16;
            s32 e3 = e2_sum << 16;
            s32 e0 = d0 + d4;
            s32 tmp6 = tmp10 - tmp7;
            s32 tmp0 = e0 + e3;
            s32 e2 = e2_diff * 92682 - e3;
            s32 tmp11 = tmp11_a * 92682;
            s32 tmp12 = z5 - t12;
            s32 e1 = d0 - d4;
            s32 tmp1 = e1 + e2;
            s32 tmp2 = e1 - e2;
            s32 tmp5 = tmp11 - tmp6;
            s32 tmp4 = -(tmp12 + tmp5);
            s32 tmp3 = e0 - e3;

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

    p = blk;
    cnt = 9;
    while (--cnt != 0) {
        s32 x1 = p[8];
        s32 x7 = p[56];
        s32 x3 = p[24];
        s32 x5 = p[40];
        s32 x2 = p[16];
        s32 x6 = p[48];
        s32 x0 = p[0];
        s32 x4 = p[32];

        s32 z12 = x1 - x7;
        s32 z10 = x5 - x3;
        s32 z13 = x5 + x3;
        s32 z11 = x1 + x7;
        s32 z5 = (z10 - z12) * 50159;
        s32 tmp10 = z12 * 70936 - z5;
        s32 tmp12 = z5 - z10 * 171254;
        s32 tmp7 = (z11 + z13) << 16;
        s32 tmp11 = (z11 - z13) * 92682;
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

        p[0]  = (s16)((tmp0 + tmp7 + 0x200000) >> 22);
        p[8]  = (s16)((tmp1 + tmp6 + 0x200000) >> 22);
        p[16] = (s16)((tmp2 + tmp5 + 0x200000) >> 22);
        p[24] = (s16)((tmp3 + tmp4 + 0x200000) >> 22);
        p[32] = (s16)((tmp3 - tmp4 + 0x200000) >> 22);
        p[40] = (s16)((tmp2 - tmp5 + 0x200000) >> 22);
        p[48] = (s16)((tmp1 - tmp6 + 0x200000) >> 22);
        p[56] = (s16)((tmp0 - tmp7 + 0x200000) >> 22);
        p++;
    }
}

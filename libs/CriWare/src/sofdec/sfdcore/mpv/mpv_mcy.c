// CriWare Sofdec MPEG video decoder: prediction of a 16x16 block from one
// reference frame (mpv_mcy.c).  The kernels write the four 8x8 blocks of the
// luma plane, the right-hand ones 0x40 bytes behind the left-hand ones.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

const MpvMcFn mpvmc16_oneref1p_func_table[4] = {0};

void MPVMC16_Init(MpvMcPrm* prm) {
    prm->func16[0] = mpvmc16_oneref1p_func_table[0];
    prm->func16[1] = mpvmc16_oneref1p_func_table[1];
    prm->func16[2] = mpvmc16_oneref1p_func_table[2];
    prm->func16[3] = mpvmc16_oneref1p_func_table[3];
}

/* One row of 16 pixels from a reference on a word boundary */
#define MC16_ROW4(n)                                                              \
    {                                                                             \
        u32 a, b, c, d;                                                           \
        a = ((u32*)p)[0];                                                         \
        b = ((u32*)p)[1];                                                         \
        c = ((u32*)p)[2];                                                         \
        d = ((u32*)p)[3];                                                         \
        p += pitch;                                                               \
        dst[(n)] = a;                                                             \
        dst[(n) + 1] = b;                                                         \
        dst[(n) + 16] = c;                                                        \
        dst[(n) + 17] = d;                                                        \
    }

/* Copy.  Every alignment of the reference has its own code. */
void MPVMC16_OneRef1p_TuneC(MpvMcPrm* prm) {
    u8* src = prm->ref0;
    u8* line; /* walks the reference in the loops */

    mpv_Dcbt0(src);
    switch ((u32)src & 7) {
    case 0: {
        u32 pitch;
        s64* dst;
        u8* p;
        s64 x0, y0;
        s64 x1, y1;
        s64 x2, y2;
        s64 x3, y3;
        s64 x4, y4;
        s64 x5, y5;
        s64 x6, y6;
        s64 x7, y7;
        s64 x8, y8;
        s64 x9, y9;
        s64 x10, y10;
        s64 x11, y11;
        s64 x12, y12;
        s64 x13, y13;
        s64 x14, y14;
        s64 x15, y15;

        pitch = prm->pitch / 8 * 8;
        dst = (s64*)prm->dst;
        x0 = ((s64*)src)[0];
        y0 = ((s64*)src)[1];
        p = src + pitch;
        x1 = ((s64*)p)[0];
        y1 = ((s64*)p)[1];
        dst[0] = x0;
        dst[8] = y0;
        p += pitch;
        x2 = ((s64*)p)[0];
        y2 = ((s64*)p)[1];
        dst[1] = x1;
        dst[9] = y1;
        p += pitch;
        x3 = ((s64*)p)[0];
        y3 = ((s64*)p)[1];
        dst[2] = x2;
        dst[10] = y2;
        p += pitch;
        x4 = ((s64*)p)[0];
        y4 = ((s64*)p)[1];
        dst[3] = x3;
        dst[11] = y3;
        p += pitch;
        x5 = ((s64*)p)[0];
        y5 = ((s64*)p)[1];
        dst[4] = x4;
        dst[12] = y4;
        p += pitch;
        x6 = ((s64*)p)[0];
        y6 = ((s64*)p)[1];
        dst[5] = x5;
        dst[13] = y5;
        p += pitch;
        x7 = ((s64*)p)[0];
        y7 = ((s64*)p)[1];
        dst[6] = x6;
        dst[14] = y6;
        p += pitch;
        x8 = ((s64*)p)[0];
        y8 = ((s64*)p)[1];
        dst[7] = x7;
        dst[15] = y7;
        p += pitch;
        x9 = ((s64*)p)[0];
        y9 = ((s64*)p)[1];
        dst[16] = x8;
        dst[24] = y8;
        p += pitch;
        x10 = ((s64*)p)[0];
        y10 = ((s64*)p)[1];
        dst[17] = x9;
        dst[25] = y9;
        p += pitch;
        x11 = ((s64*)p)[0];
        y11 = ((s64*)p)[1];
        dst[18] = x10;
        dst[26] = y10;
        p += pitch;
        x12 = ((s64*)p)[0];
        y12 = ((s64*)p)[1];
        dst[19] = x11;
        dst[27] = y11;
        p += pitch;
        x13 = ((s64*)p)[0];
        y13 = ((s64*)p)[1];
        dst[20] = x12;
        dst[28] = y12;
        p += pitch;
        x14 = ((s64*)p)[0];
        y14 = ((s64*)p)[1];
        dst[21] = x13;
        dst[29] = y13;
        p += pitch;
        x15 = ((s64*)p)[0];
        y15 = ((s64*)p)[1];
        dst[22] = x14;
        dst[30] = y14;
        dst[23] = x15;
        dst[31] = y15;
        break;
    }
    case 4: {
        u32 pitch = prm->pitch / 4 * 4;
        u32* dst = (u32*)prm->dst;
        u8* p;

        {
            u32 a, b, c, d;

            a = ((u32*)src)[0];
            b = ((u32*)src)[1];
            c = ((u32*)src)[2];
            d = ((u32*)src)[3];
            p = src + pitch;
            dst[0] = a;
            dst[1] = b;
            dst[16] = c;
            dst[17] = d;
        }
        MC16_ROW4(2);
        MC16_ROW4(4);
        MC16_ROW4(6);
        MC16_ROW4(8);
        MC16_ROW4(10);
        MC16_ROW4(12);
        MC16_ROW4(14);
        MC16_ROW4(32);
        MC16_ROW4(34);
        MC16_ROW4(36);
        MC16_ROW4(38);
        MC16_ROW4(40);
        MC16_ROW4(42);
        MC16_ROW4(44);
        {
            u32 a, b, c, d;

            a = ((u32*)p)[0];
            b = ((u32*)p)[1];
            c = ((u32*)p)[2];
            d = ((u32*)p)[3];
            dst[46] = a;
            dst[47] = b;
            dst[62] = c;
            dst[63] = d;
        }
        break;
    }
    case 2:
    case 6: {
        u32 a;
        u32 pitch;
        u32 b;
        u32 c;
        u32 d;
        u32 w0;
        u32 w4;
        s32 i;
        u32* dst;
        u32 w1;
        u32 w2;
        u32 w3;

        line = src;
        pitch = prm->pitch / 2 * 2;
        dst = (u32*)prm->dst;
        for (i = 0; i < 16; i++) {
            w1 = *(u32*)(line + 2);
            w2 = *(u32*)(line + 6);
            w3 = *(u32*)(line + 10);
            w0 = *(u16*)line;
            w4 = *(u16*)(line + 14);
            a = w0 << 16 | w1 >> 16;
            b = w1 << 16 | w2 >> 16;
            c = w2 << 16 | w3 >> 16;
            d = w3 << 16 | w4;
            dst[0] = a;
            dst[1] = b;
            dst[16] = c;
            dst[17] = d;
            line += pitch;
            dst += 2;
            if (i == 7) {
                dst += 16;
            }
        }
        break;
    }
    case 1:
    case 5: {
        u32 a;
        u32 b;
        u32 c;
        u32 d;
        u32 w0;
        u32 w4;
        u32 pitch;
        s32 i;
        u32* dst;
        u32 w1;
        u32 w2;
        u32 w3;

        line = src;
        dst = (u32*)prm->dst;
        pitch = prm->pitch;
        for (i = 0; i < 16; i++) {
            mpv_Dcbt(line, pitch);
            w1 = *(u32*)(line + 3);
            w2 = *(u32*)(line + 7);
            w3 = *(u32*)(line + 11);
            w0 = *(u32*)(line - 1);
            w4 = line[15];
            a = w0 << 8 | w1 >> 24;
            b = w1 << 8 | w2 >> 24;
            c = w2 << 8 | w3 >> 24;
            d = w3 << 8 | w4;
            dst[0] = a;
            dst[1] = b;
            dst[16] = c;
            dst[17] = d;
            line += pitch;
            dst += 2;
            if (i == 7) {
                dst += 16;
            }
        }
        break;
    }
    case 3:
    case 7: {
        u32 a;
        u32 b;
        u32 c;
        u32 d;
        u32 w0;
        u32 pitch;
        s32 i;
        u32* dst;
        u32 w1;
        u32 w2;
        u32 w3;
        u32 w4;

        line = src;
        dst = (u32*)prm->dst;
        pitch = prm->pitch;
        for (i = 0; i < 16; i++) {
            mpv_Dcbt(line, pitch);
            w1 = *(u32*)(line + 1);
            w2 = *(u32*)(line + 5);
            w3 = *(u32*)(line + 9);
            w0 = *(u32*)(line - 3);
            w4 = *(u32*)(line + 13);
            a = w0 << 24 | w1 >> 8;
            b = w1 << 24 | w2 >> 8;
            c = w2 << 24 | w3 >> 8;
            d = w3 << 24 | w4 >> 8;
            dst[0] = a;
            dst[1] = b;
            dst[16] = c;
            dst[17] = d;
            line += pitch;
            dst += 2;
            if (i == 7) {
                dst += 16;
            }
        }
        break;
    }
    }
}

/* Average of the pixel and the one below it */
void MPVMC16_OneRefV2_TuneC(MpvMcPrm* prm) {
    u32 pitch;
    u8* dst;
    u8* src0;
    u8* src1;
    s32 i;
    u32 a0, b0, a1, b1, a2, b2, a3, b3, b4, a4;

    src1 = prm->ref1;
    src0 = prm->ref0;
    dst = prm->dst;
    pitch = prm->pitch;
    __dcbt(src1, 0);
    switch ((u32)src0 & 3) {
    case 0:
        for (i = 0; i < 16; i++) {
            __dcbt(src1, pitch);
            a0 = ((u32*)src0)[0];
            b0 = ((u32*)src1)[0];
            a1 = ((u32*)src0)[1];
            b1 = ((u32*)src1)[1];
            a2 = ((u32*)src0)[2];
            b2 = ((u32*)src1)[2];
            a3 = ((u32*)src0)[3];
            b3 = ((u32*)src1)[3];
            ((u32*)dst)[0] = AVG4(a0, b0);
            ((u32*)dst)[1] = AVG4(a1, b1);
            ((u32*)dst)[16] = AVG4(a2, b2);
            ((u32*)dst)[17] = AVG4(a3, b3);
            src0 += pitch;
            src1 += pitch;
            dst += 8;
            if (i == 7) {
                dst += 0x40;
            }
        }
        break;
    case 1:
        src0 -= 1;
        src1 -= 1;
        for (i = 0; i < 16; i++) {
            __dcbt(src1, pitch);
            a0 = ((u32*)src0)[0];
            b0 = ((u32*)src1)[0];
            a1 = ((u32*)src0)[1];
            b1 = ((u32*)src1)[1];
            a2 = ((u32*)src0)[2];
            b2 = ((u32*)src1)[2];
            a3 = ((u32*)src0)[3];
            b3 = ((u32*)src1)[3];
            a0 = a0 << 8 | a1 >> 24;
            b0 = b0 << 8 | b1 >> 24;
            a1 = a1 << 8 | a2 >> 24;
            b1 = b1 << 8 | b2 >> 24;
            a2 = a2 << 8 | a3 >> 24;
            b2 = b2 << 8 | b3 >> 24;
            a4 = a3 << 8 | src0[16];
            b4 = b3 << 8 | src1[16];
            ((u32*)dst)[0] = AVG4(a0, b0);
            ((u32*)dst)[1] = AVG4(a1, b1);
            ((u32*)dst)[16] = AVG4(a2, b2);
            ((u32*)dst)[17] = AVG4(a4, b4);
            src0 += pitch;
            src1 += pitch;
            dst += 8;
            if (i == 7) {
                dst += 0x40;
            }
        }
        break;
    case 2:
        src0 -= 2;
        src1 -= 2;
        for (i = 0; i < 16; i++) {
            __dcbt(src1, pitch);
            a0 = ((u16*)src0)[1];
            b0 = ((u16*)src1)[1];
            a1 = ((u32*)src0)[1];
            b1 = ((u32*)src1)[1];
            a2 = ((u32*)src0)[2];
            b2 = ((u32*)src1)[2];
            a3 = ((u32*)src0)[3];
            b3 = ((u32*)src1)[3];
            a0 = a0 << 16 | a1 >> 16;
            b0 = b0 << 16 | b1 >> 16;
            a1 = a1 << 16 | a2 >> 16;
            b1 = b1 << 16 | b2 >> 16;
            a2 = a2 << 16 | a3 >> 16;
            b2 = b2 << 16 | b3 >> 16;
            a4 = a3 << 16 | ((u16*)src0)[8];
            b4 = b3 << 16 | ((u16*)src1)[8];
            ((u32*)dst)[0] = AVG4(a0, b0);
            ((u32*)dst)[1] = AVG4(a1, b1);
            ((u32*)dst)[16] = AVG4(a2, b2);
            ((u32*)dst)[17] = AVG4(a4, b4);
            src0 += pitch;
            src1 += pitch;
            dst += 8;
            if (i == 7) {
                dst += 0x40;
            }
        }
        break;
    case 3:
        src0 -= 3;
        src1 -= 3;
        for (i = 0; i < 16; i++) {
            __dcbt(src1, pitch);
            a0 = ((u32*)src0)[0];
            b0 = ((u32*)src1)[0];
            a1 = ((u32*)src0)[1];
            b1 = ((u32*)src1)[1];
            a2 = ((u32*)src0)[2];
            b2 = ((u32*)src1)[2];
            a3 = ((u32*)src0)[3];
            b3 = ((u32*)src1)[3];
            a4 = ((u32*)src0)[4];
            b4 = ((u32*)src1)[4];
            a0 = a0 << 24 | a1 >> 8;
            b0 = b0 << 24 | b1 >> 8;
            a1 = a1 << 24 | a2 >> 8;
            b1 = b1 << 24 | b2 >> 8;
            a2 = a2 << 24 | a3 >> 8;
            b2 = b2 << 24 | b3 >> 8;
            a4 = a3 << 24 | a4 >> 8;
            b4 = b3 << 24 | b4 >> 8;
            ((u32*)dst)[0] = AVG4(a0, b0);
            ((u32*)dst)[1] = AVG4(a1, b1);
            ((u32*)dst)[16] = AVG4(a2, b2);
            ((u32*)dst)[17] = AVG4(a4, b4);
            src0 += pitch;
            src1 += pitch;
            dst += 8;
            if (i == 7) {
                dst += 0x40;
            }
        }
        break;
    }
}

/* Average of the pixel and the one to the right of it */
void MPVMC16_OneRefH2_TuneC(MpvMcPrm* prm) {
    u32 pitch;
    u8* dst;
    u8* src;
    u32 w0, w1, w2, w3, w4, b3;
    s32 i;
    u32 a0, b0, a1, b1, a2, b2, a3;

    src = prm->ref0;
    dst = prm->dst;
    pitch = prm->pitch;
    switch ((u32)src & 3) {
    case 0:
        for (i = 0; i < 16; i++) {
            __dcbt(src, pitch);
            a0 = ((u32*)src)[0];
            a1 = ((u32*)src)[1];
            a2 = ((u32*)src)[2];
            a3 = ((u32*)src)[3];
            b0 = a0 << 8 | a1 >> 24;
            b1 = a1 << 8 | a2 >> 24;
            b2 = a2 << 8 | a3 >> 24;
            b3 = a3 << 8 | src[16];
            ((u32*)dst)[0] = AVG4(a0, b0);
            ((u32*)dst)[1] = AVG4(a1, b1);
            ((u32*)dst)[16] = AVG4(a2, b2);
            ((u32*)dst)[17] = AVG4(a3, b3);
            src += pitch;
            dst += 8;
            if (i == 7) {
                dst += 0x40;
            }
        }
        break;
    case 1:
        src -= 1;
        for (i = 0; i < 16; i++) {
            __dcbt(src, pitch);
            w0 = ((u32*)src)[0];
            w1 = ((u32*)src)[1];
            w2 = ((u32*)src)[2];
            w3 = ((u32*)src)[3];
            w4 = ((u32*)src)[4];
            a0 = w0 << 8 | w1 >> 24;
            b0 = w0 << 16 | w1 >> 16;
            a1 = w1 << 8 | w2 >> 24;
            b1 = w1 << 16 | w2 >> 16;
            ((u32*)dst)[0] = AVG4(a0, b0);
            ((u32*)dst)[1] = AVG4(a1, b1);
            a2 = w2 << 8 | w3 >> 24;
            b2 = w2 << 16 | w3 >> 16;
            a3 = w3 << 8 | w4 >> 24;
            b3 = w3 << 16 | w4 >> 16;
            ((u32*)dst)[16] = AVG4(a2, b2);
            ((u32*)dst)[17] = AVG4(a3, b3);
            src += pitch;
            dst += 8;
            if (i == 7) {
                dst += 0x40;
            }
        }
        break;
    case 2:
        src -= 2;
        for (i = 0; i < 16; i++) {
            __dcbt(src, pitch);
            w0 = ((u32*)src)[0];
            w1 = ((u32*)src)[1];
            w2 = ((u32*)src)[2];
            w3 = ((u32*)src)[3];
            w4 = ((u32*)src)[4];
            a0 = w0 << 16 | w1 >> 16;
            b0 = w0 << 24 | w1 >> 8;
            a1 = w1 << 16 | w2 >> 16;
            b1 = w1 << 24 | w2 >> 8;
            ((u32*)dst)[0] = AVG4(a0, b0);
            ((u32*)dst)[1] = AVG4(a1, b1);
            a2 = w2 << 16 | w3 >> 16;
            b2 = w2 << 24 | w3 >> 8;
            a3 = w3 << 16 | w4 >> 16;
            b3 = w3 << 24 | w4 >> 8;
            ((u32*)dst)[16] = AVG4(a2, b2);
            ((u32*)dst)[17] = AVG4(a3, b3);
            src += pitch;
            dst += 8;
            if (i == 7) {
                dst += 0x40;
            }
        }
        break;
    case 3:
        src -= 3;
        for (i = 0; i < 16; i++) {
            __dcbt(src, pitch);
            w0 = ((u32*)src)[0];
            w1 = ((u32*)src)[1];
            w2 = ((u32*)src)[2];
            w3 = ((u32*)src)[3];
            w4 = ((u32*)src)[4];
            a0 = w0 << 24 | w1 >> 8;
            a1 = w1 << 24 | w2 >> 8;
            a2 = w2 << 24 | w3 >> 8;
            a3 = w3 << 24 | w4 >> 8;
            ((u32*)dst)[0] = AVG4(a0, w1);
            ((u32*)dst)[1] = AVG4(a1, w2);
            ((u32*)dst)[16] = AVG4(a2, w3);
            ((u32*)dst)[17] = AVG4(a3, w4);
            src += pitch;
            dst += 8;
            if (i == 7) {
                dst += 0x40;
            }
        }
        break;
    }
}

/* Average of the pixel, the one to the right of it and the two below them */
/* p and q are the pixels of the two lines, c the sums of a column and t the sums
 * of two columns (the first column is collected in t0) */
void MPVMC16_OneRef4p_TuneC(MpvMcPrm* prm) {
    u32 c1, c2, c3, c4, c5, c6, c7, c8, c9, c10, c11, c12, c16;
    u8 q0, p1, q1, p3, q3, p2, p4, p16, q13;
    u32 c15, t15, c13;
    u8 q4, p6, q6, p5, p9, q9, p10, q10, p12, p11, q12, p13, p14, q16, q14, q11;
    u8 p15, q15;
    u32 t0, t4, t3, t6, t5, t9, t10, t2, t1;
    u8 q2, q5, p7, q7, p8, q8;
    u32 t8, t12, t11, t7;
    s32 i;
    u32* dst;
    u8* src0;
    u8* src1;
    u32 pitch;

    src0 = prm->ref0;
    src1 = prm->ref1;
    dst = (u32*)prm->dst;
    pitch = prm->pitch;
    for (i = 0; i < 16; i++) {
        mpv_Dcbt(src1, pitch);
        t0 = *src0++;
        q0 = *src1++;
        t0 = q0 + t0;
        p1 = *src0++;
        q1 = *src1++;
        c1 = q1 + p1;
        t0 = c1 + t0;
        p2 = *src0++;
        q2 = *src1++;
        c2 = q2 + p2;
        t1 = c2 + c1;
        p3 = *src0++;
        q3 = *src1++;
        c3 = q3 + p3;
        t2 = c3 + c2;
        p4 = *src0++;
        q4 = *src1++;
        c4 = q4 + p4;
        t3 = c4 + c3;
        p5 = *src0++;
        q5 = *src1++;
        c5 = q5 + p5;
        t4 = c5 + c4;
        p6 = *src0++;
        q6 = *src1++;
        c6 = q6 + p6;
        t5 = c6 + c5;
        p7 = *src0++;
        q7 = *src1++;
        c7 = q7 + p7;
        t6 = c7 + c6;
        p8 = *src0++;
        q8 = *src1++;
        c8 = q8 + p8;
        t7 = c8 + c7;
        p9 = *src0++;
        q9 = *src1++;
        t0 += 2;
        t1 += 2;
        t2 += 2;
        t3 += 2;
        dst[0] = (t0 >> 2 & 0xFF) << 24 | (t1 >> 2 & 0xFF) << 16 |
                 (t2 >> 2 & 0xFF) << 8 | (t3 >> 2 & 0xFF);
        t4 += 2;
        t5 += 2;
        t6 += 2;
        t7 += 2;
        dst[1] = (t4 >> 2 & 0xFF) << 24 | (t5 >> 2 & 0xFF) << 16 |
                 (t6 >> 2 & 0xFF) << 8 | (t7 >> 2 & 0xFF);
        c9 = q9 + p9;
        t8 = c9 + c8;
        p10 = *src0++;
        q10 = *src1++;
        c10 = q10 + p10;
        t9 = c10 + c9;
        p11 = *src0++;
        q11 = *src1++;
        c11 = q11 + p11;
        t10 = c11 + c10;
        p12 = *src0++;
        q12 = *src1++;
        c12 = q12 + p12;
        t11 = c12 + c11;
        p13 = *src0++;
        q13 = *src1++;
        c13 = q13 + p13;
        t12 = c13 + c12;
        p14 = *src0++;
        q14 = *src1++;
        p15 = *src0++;
        q15 = *src1++;
        c15 = q15 + p15;
        p16 = *src0++;
        q16 = *src1++;
        c16 = p16 + c15;
        t15 = c16 + q16;
        t8 += 2;
        t9 += 2;
        t10 += 2;
        t11 += 2;
        dst[16] = (t8 >> 2 & 0xFF) << 24 | (t9 >> 2 & 0xFF) << 16 |
                  (t10 >> 2 & 0xFF) << 8 | (t11 >> 2 & 0xFF);
        t12 += 2;
        t15 += 2;
        dst[17] = (t12 >> 2 & 0xFF) << 24 | (((q14 + p14) + (q13 + p13) + 2) >> 2 & 0xFF) << 16 |
                  (((q15 + p15) + (q14 + p14) + 2) >> 2 & 0xFF) << 8 | (t15 >> 2 & 0xFF);
        /* back over the 17 pixels, then to the next line */
        src0 -= 17;
        src0 += pitch;
        src1 -= 17;
        src1 += pitch;
        dst += 2;
        if (i == 7) {
            dst += 16;
        }
    }
}

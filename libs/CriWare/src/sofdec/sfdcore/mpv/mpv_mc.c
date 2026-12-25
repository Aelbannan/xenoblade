// CriWare Sofdec MPEG video decoder: prediction of an 8x8 block from one
// reference frame (mpv_mc.c).

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

const MpvMcFn mpvmc_oneref1p_func_table[4] = {0};

void MPVMC08_Init(MpvMcPrm* prm) {
    s32 i;

    for (i = 0; i < 4; i++) {
        prm->func08[i] = mpvmc_oneref1p_func_table[i];
    }
}

/* The original writes these instructions as inline assembler: the compiler
 * keeps the dead update of the last lfdux and one register per operand. */
#ifdef __MWERKS__
#define MPV_LFDUX(d, p, ofs)             asm { lfdux d, p, ofs }
#define MPV_LWZUX(d, p, ofs)             asm { lwzux d, p, ofs }
#define MPV_LWBRX(d, p)                  asm { lwbrx d, r0, p }
#define MPV_ROTLWI(d, s, n)              asm { rotlwi d, s, n }
#define MPV_RLWIMI(d, s, n, mb, me)      asm { rlwimi d, s, n, mb, me }
#else
#define MPV_LFDUX(d, p, ofs)             ((p) += (ofs), (d) = *(f64*)(p))
#define MPV_LWZUX(d, p, ofs)             ((p) += (ofs), (d) = *(u32*)(p))
#define MPV_LWBRX(d, p)                  ((d) = (u32)(p)[3] << 24 | (p)[2] << 16 | (p)[1] << 8 | (p)[0])
#define MPV_ROTLWI(d, s, n)              ((d) = (s) << (n) | (s) >> (32 - (n)))
#define MPV_RLWIMI(d, s, n, mb, me)                                               \
    ((d) = ((d) & ~MPV_MASK(mb, me)) |                                           \
           (((s) << (n) | (s) >> ((32 - (n)) & 31)) & MPV_MASK(mb, me)))
#define MPV_MASK(mb, me)                 (0xFFFFFFFFU >> (mb) & 0xFFFFFFFFU << (31 - (me)))
#endif

/* One row of 8 pixels, put together from the words around a reference that is
 * 2, 1 or 3 bytes behind a word boundary */
#define MC08_ROW2(n)                                                              \
    {                                                                             \
        u32 a, hi, w, lo, b;                                                      \
        w = *(u32*)&((u16*)p)[1];                                                 \
        lo = ((u16*)p)[3];                                                        \
        hi = ((u16*)p)[0];                                                        \
        a = hi << 16 | w >> 16;                                                   \
        b = w << 16 | lo;                                                         \
        dst[(n) * 2] = a;                                                         \
        dst[(n) * 2 + 1] = b;                                                     \
    }
#define MC08_ROW1(n)                                                              \
    {                                                                             \
        u32 a, hi, w, lo, b;                                                      \
        w = *(u32*)(p + 3);                                                       \
        lo = p[7];                                                                \
        hi = *(u32*)(p - 1);                                                      \
        a = hi << 8 | w >> 24;                                                    \
        b = w << 8 | lo;                                                          \
        dst[(n) * 2] = a;                                                         \
        dst[(n) * 2 + 1] = b;                                                     \
    }
#define MC08_ROW3(n)                                                              \
    {                                                                             \
        u32 a, hi, w, lo, b;                                                      \
        w = *(u32*)(p + 1);                                                       \
        lo = *(u32*)(p + 5);                                                      \
        hi = *(u32*)(p - 3);                                                      \
        a = hi << 24 | w >> 8;                                                    \
        b = w << 24 | lo >> 8;                                                    \
        dst[(n) * 2] = a;                                                         \
        dst[(n) * 2 + 1] = b;                                                     \
    }

/* Average of the four bytes of two words, rounded up; the sum replaces a */
#define AVG4_IP(a, b, x)                                                          \
    x = a ^ b;                                                                    \
    a &= b;                                                                       \
    b = x & msb;                                                                  \
    x &= lsb;                                                                     \
    b >>= 1;                                                                      \
    a += x;                                                                       \
    a += b

/* Copy.  Every alignment of the reference has its own code. */
void MPVMC08_OneRef1p_TuneC(MpvMcPrm* prm) {
    register u32 pitch;
    u32* dst;
    register u8* p;
    register u32 a0;
    u32 b0;
    register u8* src;
    register u32 a1;
    u32 b1;
    register u8* p0;
    f64 d0;
    register f64 d1;
    register f64 d2;
    register f64 d3;
    register f64 d4;
    register f64 d5;
    register f64 d6;
    register f64 d7;

    src = prm->ref0;
    mpv_Dcbt0(src);
    switch ((u32)src & 7) {
    case 0: {
        pitch = prm->pitch;
        p0 = src;
        dst = (u32*)prm->dst;
        MPV_LFDUX(d1, p0, pitch);
        MPV_LFDUX(d2, p0, pitch);
        MPV_LFDUX(d3, p0, pitch);
        MPV_LFDUX(d4, p0, pitch);
        MPV_LFDUX(d5, p0, pitch);
        MPV_LFDUX(d6, p0, pitch);
        MPV_LFDUX(d7, p0, pitch);
        d0 = *(f64*)src;
        ((f64*)dst)[0] = d0;
        ((f64*)dst)[1] = d1;
        ((f64*)dst)[2] = d2;
        ((f64*)dst)[3] = d3;
        ((f64*)dst)[4] = d4;
        ((f64*)dst)[5] = d5;
        ((f64*)dst)[6] = d6;
        ((f64*)dst)[7] = d7;
        break;
    }
    case 4: {
        pitch = prm->pitch;
        p = src;
        dst = (u32*)prm->dst;
        a0 = ((u32*)src)[0];
        b0 = ((u32*)src)[1];
        MPV_LWZUX(a1, p, pitch);
        b1 = ((u32*)p)[1];
        dst[0] = a0;
        dst[1] = b0;
        MPV_LWZUX(a0, p, pitch);
        b0 = ((u32*)p)[1];
        dst[2] = a1;
        dst[3] = b1;
        MPV_LWZUX(a1, p, pitch);
        b1 = ((u32*)p)[1];
        dst[4] = a0;
        dst[5] = b0;
        MPV_LWZUX(a0, p, pitch);
        b0 = ((u32*)p)[1];
        dst[6] = a1;
        dst[7] = b1;
        MPV_LWZUX(a1, p, pitch);
        b1 = ((u32*)p)[1];
        dst[8] = a0;
        dst[9] = b0;
        MPV_LWZUX(a0, p, pitch);
        b0 = ((u32*)p)[1];
        dst[10] = a1;
        dst[11] = b1;
        MPV_LWZUX(a1, p, pitch);
        b1 = ((u32*)p)[1];
        dst[12] = a0;
        dst[13] = b0;
        dst[14] = a1;
        dst[15] = b1;
        break;
    }
    case 2:
    case 6: {
        pitch = prm->pitch / 2 * 2;
        dst = (u32*)prm->dst;
        p = src + pitch;
        {
            u32 hi;
            u32 w;
            u32 lo;
            w = *(u32*)&((u16*)src)[1];
            lo = ((u16*)src)[3];
            hi = ((u16*)src)[0];
            a0 = hi << 16 | w >> 16;
            b0 = w << 16 | lo;
            dst[0] = a0;
            dst[1] = b0;
        }
        MC08_ROW2(1);
        p += pitch;
        MC08_ROW2(2);
        p += pitch;
        MC08_ROW2(3);
        p += pitch;
        MC08_ROW2(4);
        p += pitch;
        MC08_ROW2(5);
        p += pitch;
        MC08_ROW2(6);
        p += pitch;
        MC08_ROW2(7);
        break;
    }
    case 1:
    case 5: {
        pitch = prm->pitch;
        dst = (u32*)prm->dst;
        mpv_Dcbt(src, pitch);
        p = src + pitch;
        {
            u32 hi;
            u32 w;
            u32 lo;
            w = *(u32*)(src + 3);
            lo = src[7];
            hi = *(u32*)(src - 1);
            a0 = hi << 8 | w >> 24;
            b0 = w << 8 | lo;
            dst[0] = a0;
            dst[1] = b0;
        }
        mpv_Dcbt(p, pitch);
        MC08_ROW1(1);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW1(2);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW1(3);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW1(4);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW1(5);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW1(6);
        p += pitch;
        MC08_ROW1(7);
        break;
    }
    case 3:
    case 7: {
        pitch = prm->pitch;
        dst = (u32*)prm->dst;
        mpv_Dcbt(src, pitch);
        p = src + pitch;
        {
            u32 hi;
            u32 w;
            u32 lo;
            w = *(u32*)(src + 1);
            lo = *(u32*)(src + 5);
            hi = *(u32*)(src - 3);
            a0 = hi << 24 | w >> 8;
            b0 = w << 24 | lo >> 8;
            dst[0] = a0;
            dst[1] = b0;
        }
        mpv_Dcbt(p, pitch);
        MC08_ROW3(1);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW3(2);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW3(3);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW3(4);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW3(5);
        p += pitch;
        mpv_Dcbt(p, pitch);
        MC08_ROW3(6);
        p += pitch;
        MC08_ROW3(7);
        break;
    }
    }
}

/* Average of the pixel and the one below it */
void MPVMC08_OneRefV2_TuneC(MpvMcPrm* prm) {
    u32 pitch;
    u32* dst;
    u8* src0;
    u8* src1;
    s32 i;
    u32 a0, b0, a1, b1, b2, a2;

    src0 = prm->ref0;
    src1 = prm->ref1;
    dst = (u32*)prm->dst;
    pitch = prm->pitch;
    switch ((u32)src0 & 3) {
    case 0:
        for (i = 0; i < 8; i++) {
            a0 = ((u32*)src0)[0];
            b0 = ((u32*)src1)[0];
            a1 = ((u32*)src0)[1];
            b1 = ((u32*)src1)[1];
            dst[0] = AVG4(a0, b0);
            dst[1] = AVG4(a1, b1);
            src0 += pitch;
            src1 += pitch;
            dst += 2;
        }
        break;
    case 1:
        src0 -= 1;
        src1 -= 1;
        for (i = 0; i < 8; i++) {
            a0 = ((u32*)src0)[0];
            b0 = ((u32*)src1)[0];
            a1 = ((u32*)src0)[1];
            b1 = ((u32*)src1)[1];
            a0 = a0 << 8 | a1 >> 24;
            b0 = b0 << 8 | b1 >> 24;
            a2 = a1 << 8 | src0[8];
            b2 = b1 << 8 | src1[8];
            dst[0] = AVG4(a0, b0);
            dst[1] = AVG4(a2, b2);
            src0 += pitch;
            src1 += pitch;
            dst += 2;
        }
        break;
    case 2:
        src0 -= 2;
        src1 -= 2;
        for (i = 0; i < 8; i++) {
            a0 = ((u16*)src0)[1];
            b0 = ((u16*)src1)[1];
            a1 = ((u32*)src0)[1];
            b1 = ((u32*)src1)[1];
            a0 = a0 << 16 | a1 >> 16;
            b0 = b0 << 16 | b1 >> 16;
            a2 = a1 << 16 | ((u16*)src0)[4];
            b2 = b1 << 16 | ((u16*)src1)[4];
            dst[0] = AVG4(a0, b0);
            dst[1] = AVG4(a2, b2);
            src0 += pitch;
            src1 += pitch;
            dst += 2;
        }
        break;
    case 3:
        src0 -= 3;
        src1 -= 3;
        for (i = 0; i < 8; i++) {
            a0 = ((u32*)src0)[0];
            b0 = ((u32*)src1)[0];
            a1 = ((u32*)src0)[1];
            b1 = ((u32*)src1)[1];
            a2 = ((u32*)src0)[2];
            b2 = ((u32*)src1)[2];
            a0 = a0 << 24 | a1 >> 8;
            b0 = b0 << 24 | b1 >> 8;
            a2 = a1 << 24 | a2 >> 8;
            b2 = b1 << 24 | b2 >> 8;
            dst[0] = AVG4(a0, b0);
            dst[1] = AVG4(a2, b2);
            src0 += pitch;
            src1 += pitch;
            dst += 2;
        }
        break;
    }
}

/* Average of the pixel and the one to the right of it */
void MPVMC08_OneRefH2_TuneC(MpvMcPrm* prm) {
    register u32* dst;
    register u8* src;
    register u32 pitch;
    register u32 x1;
    register u32 a0;
    register u32 b0;
    register u32 a1;
    register u32 b1;
    register u32 x0;
    register u32 msb;
    register u32 lsb;
    u32 n;
    s32 i;

    src = prm->ref0;
    dst = (u32*)prm->dst;
    pitch = prm->pitch;
    msb = 0xFEFEFEFE;
    lsb = 0x01010101;
    // One copy for each alignment of the source; tested in turn, not by a switch.
    n = (u32)src & 3;
    if (n == 0) goto case0;
    if (n == 1) goto case1;
    if (n == 2) goto case2;
    if (n == 3) goto case3;
    return;
case0:
    for (i = 0; i < 8; i++) {
        mpv_Dcbt(src, pitch);
        a0 = ((u32*)src)[0];
        a1 = ((u32*)src)[1];
        b1 = src[8];
        b0 = a0 << 8;
        MPV_RLWIMI(b0, a1, 8, 24, 31);
        MPV_RLWIMI(b1, a1, 8, 0, 23);
        AVG4_IP(a0, b0, x0);
        AVG4_IP(a1, b1, x1);
        dst[0] = a0;
        dst[1] = a1;
        src += pitch;
        dst += 2;
    }
    return;
case1:
    src -= 1;
    for (i = 0; i < 8; i++) {
        mpv_Dcbt(src, pitch);
        b0 = ((u32*)src)[0];
        a1 = ((u32*)src)[1];
        b1 = ((u16*)src)[4];
        a0 = a1 >> 24;
        MPV_RLWIMI(a0, b0, 8, 0, 23);
        MPV_RLWIMI(b0, a1, 0, 0, 15);
        MPV_ROTLWI(b0, b0, 16);
        MPV_RLWIMI(b1, a1, 16, 0, 15);
        a1 <<= 8;
        MPV_RLWIMI(a1, b1, 24, 24, 31);
        AVG4_IP(a0, b0, x0);
        AVG4_IP(a1, b1, x1);
        dst[0] = a0;
        dst[1] = a1;
        src += pitch;
        dst += 2;
    }
    return;
case2:
    src -= 2;
    for (i = 0; i < 8; i++) {
        mpv_Dcbt(src, pitch);
        a0 = ((u32*)src)[0];
        a1 = ((u32*)src)[1];
        x1 = ((u32*)src)[2];
        b0 = a0 << 24;
        a0 <<= 16;
        MPV_RLWIMI(b0, a1, 24, 8, 31);
        MPV_RLWIMI(a0, a1, 16, 16, 31);
        b1 = a1 << 24;
        a1 <<= 16;
        MPV_RLWIMI(b1, x1, 24, 8, 31);
        MPV_RLWIMI(a1, x1, 16, 16, 31);
        AVG4_IP(a0, b0, x0);
        AVG4_IP(a1, b1, x1);
        dst[0] = a0;
        dst[1] = a1;
        src += pitch;
        dst += 2;
    }
    return;
case3:
    src -= 3;
    for (i = 0; i < 8; i++) {
        mpv_Dcbt(src, pitch);
        MPV_LWBRX(a0, src);
        b0 = ((u32*)src)[1];
        MPV_RLWIMI(a0, b0, 24, 8, 31);
        b1 = ((u32*)src)[2];
        a1 = b0 << 24;
        MPV_RLWIMI(a1, b1, 24, 8, 31);
        AVG4_IP(a0, b0, x0);
        AVG4_IP(a1, b1, x1);
        dst[0] = a0;
        dst[1] = a1;
        src += pitch;
        dst += 2;
    }
    return;
}

/* Average of the pixel, the one to the right of it and the two below them */
/* p and q are the pixels of the two lines, c the sums of a column (c0 is
 * collected in p0) and t the sums of two columns */
void MPVMC08_OneRef4p_TuneC(MpvMcPrm* prm) {
    u32 c1, c2, c3, c4, c6, c7, c5, c8;
    u32 p0, q0, p1, q1, p3, q3, p2, q2, p4, q4, p7, q7, p8, p5, q5, q8, p6, q6;
    u32 t0, t1, t2, t3, t4, t7;
    u32* dst;
    u8* src0;
    u8* src1;
    u32 pitch;
    s32 i;

    src0 = prm->ref0;
    src1 = prm->ref1;
    dst = (u32*)prm->dst;
    pitch = prm->pitch;
    for (i = 0; i < 8; i++) {
        p0 = src0[0];
        q0 = src1[0];
        mpv_Dcbt(src1, pitch);
        p0 = q0 + p0;
        p1 = src0[1];
        q1 = src1[1];
        c1 = q1 + p1;
        t0 = c1 + p0;
        p2 = src0[2];
        q2 = src1[2];
        c2 = q2 + p2;
        t1 = c2 + c1;
        p3 = src0[3];
        q3 = src1[3];
        c3 = q3 + p3;
        t2 = c3 + c2;
        p4 = src0[4];
        q4 = src1[4];
        c4 = q4 + p4;
        t3 = c4 + c3;
        p5 = src0[5];
        q5 = src1[5];
        c5 = q5 + p5;
        t4 = c5 + c4;
        p6 = src0[6];
        q6 = src1[6];
        c6 = q6 + p6;
        p7 = src0[7];
        q7 = src1[7];
        c7 = q7 + p7;
        p8 = src0[8];
        q8 = src1[8];
        c8 = p8 + c7;
        t7 = c8 + q8;
        t0 += 2;
        t1 += 2;
        t2 += 2;
        t3 += 2;
        dst[0] = (t0 >> 2 & 0xFF) << 24 | (t1 >> 2 & 0xFF) << 16 |
                 (t2 >> 2 & 0xFF) << 8 | (t3 >> 2 & 0xFF);
        t4 += 2;
        t7 += 2;
        dst[1] = (t4 >> 2 & 0xFF) << 24 | ((c6 + c5 + 2) >> 2 & 0xFF) << 16 |
                 ((c7 + c6 + 2) >> 2 & 0xFF) << 8 | (t7 >> 2 & 0xFF);
        src0 += pitch;
        src1 += pitch;
        dst += 2;
    }
}

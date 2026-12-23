#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"

/* YCbCr 4:2:0 -> ARGB8888 lookup tables, indexed by the component value */
static f32 y__r[256] __attribute__((aligned(32)));
static f32 cb_g[256] __attribute__((aligned(32)));
static f32 cb_b[256] __attribute__((aligned(32)));
static f32 cr_r[256] __attribute__((aligned(32)));
static f32 cr_g[256] __attribute__((aligned(32)));

/* Quantization register saved by converters that the linker dropped */
u32 gqr_save;

/* Clear the destination line about to be written / fetch the next source line */
#ifdef __MWERKS__
static inline void cft_Dcbz(register void* p, register s32 ofs) {
    asm { dcbz p, ofs }
}
static inline void cft_Dcbt(register const void* p, register s32 ofs) {
    asm { dcbt p, ofs }
}
#else
#define cft_Dcbz(p, ofs) ((void)0)
#define cft_Dcbt(p, ofs) ((void)0)
#endif

/* Interleave the high and the low halves of a Cr and a Cb word into Y84C44 texels */
#define Y84C44_HI(cr, cb)                                                         \
    (((cr) & 0xff000000) | (((cb) & 0xff000000) >> 8) | (((cr) & 0x00ff0000) >> 8) | (((cb) & 0x00ff0000) >> 16))
#define Y84C44_LO(cr, cb)                                                         \
    ((((cr) & 0x0000ff00) << 16) | (((cb) & 0x0000ff00) << 8) | (((cr) & 0x000000ff) << 8) | ((cb) & 0x000000ff))

/* Fill the five YCbCr 4:2:0 -> ARGB8888 lookup tables. */
void CFT_Ycc420plnToArgb8888Init(void) {
    f32 v;
    s32 i;

    for (i = 0; i < 256; i++) {
        v = 1.1643835f * (f32)(i - 16);
        y__r[i] = 0.5f + v;
        v = -0.39160714f * (f32)(i - 128);
        cb_g[i] = v;
        v = 2.0172322f * (f32)(i - 128);
        cb_b[i] = v;
        v = 1.5960267f * (f32)(i - 128);
        cr_r[i] = v;
        v = -0.81281245f * (f32)(i - 128);
        cr_g[i] = v;
    }
}

/* Convert a planar YCbCr 4:2:0 frame to the Y84C44 texture layout. */
void CFT_Ycc420plnToY84C44(SFXCftBuf* src, SFXCftBuf* dst, SFXCnvPara* para) {
    s32 i;
    s32 j;
    s32 ofs;
    s32 w;
    s32 w2;
    s32 w3;
    s32 cw;
    s32 cs3;
    s32 h;
    s32 nx;
    s32 ny;
    s32 sadd;
    s32 dadd;
    f64* y0;
    f64* y1;
    f64* y2;
    f64* y3;
    f64* ydst;
    f64 v0;
    f64 v1;
    f64 v2;
    f64 v3;
    u32* cb0;
    u32* cb1;
    u32* cb2;
    u32* cb3;
    u32* cr0;
    u32* cr1;
    u32* cr2;
    u32* cr3;
    u32* cdst;
    u32 a;
    u32 b;

    ofs = 8;
    w = src->plane[0].pitch;
    w2 = w * 2;
    w3 = w * 3;
    ydst = (f64*)dst->plane[0].ptr - 1;
    sadd = w3 / 8;
    y0 = (f64*)src->plane[0].ptr;
    nx = w / 8;
    ny = dst->plane[0].height / 4;
    dadd = ((s32)dst->plane[0].pitch - w) / 8;
    for (i = 0; i < ny; i++) {
        y1 = (f64*)((u8*)y0 + w);
        y2 = (f64*)((u8*)y0 + w2);
        y3 = (f64*)((u8*)y0 + w3);
        for (j = 0; j < nx; j++) {
            cft_Dcbz(ydst, ofs);
            v0 = *y0;
            v1 = *y1;
            v2 = *y2;
            v3 = *y3;
            cft_Dcbt(y0, ofs);
            y0++;
            y1++;
            y2++;
            y3++;
            *++ydst = v0;
            *++ydst = v1;
            *++ydst = v2;
            *++ydst = v3;
        }
        ydst += dadd * 4;
        y0 += sadd;
    }

    ofs = 4;
    w = src->plane[0].pitch;
    nx = w / 2 / 4;
    cw = src->plane[1].pitch;
    cr0 = (u32*)src->plane[1].ptr;
    cb0 = (u32*)src->plane[2].ptr;
    sadd = cw / 4;
    cdst = (u32*)dst->plane[1].ptr - 1;
    cs3 = sadd * 3;
    h = dst->plane[0].height / 2;
    ny = h / 4;
    dadd = (cw - w / 2) / 4;
    for (i = 0; i < ny; i++) {
        cb1 = cb0 + sadd;
        cb2 = cb0 + sadd * 2;
        cb3 = cb0 + cs3;
        cr1 = cr0 + sadd;
        cr2 = cr0 + sadd * 2;
        cr3 = cr0 + cs3;
        for (j = 0; j < nx; j++) {
            cft_Dcbz(cdst, ofs);
            b = *cb0++;
            a = *cr0++;
            cdst[1] = Y84C44_HI(a, b);
            cdst[2] = Y84C44_LO(a, b);
            b = *cb1++;
            a = *cr1++;
            cdst[3] = Y84C44_HI(a, b);
            cdst[4] = Y84C44_LO(a, b);
            b = *cb2++;
            a = *cr2++;
            cdst[5] = Y84C44_HI(a, b);
            cdst[6] = Y84C44_LO(a, b);
            b = *cb3++;
            a = *cr3++;
            cdst[7] = Y84C44_HI(a, b);
            cdst[8] = Y84C44_LO(a, b);
            cdst += 8;
        }
        cdst += dadd * 8;
        cr0 += cs3 + dadd;
        cb0 += cs3 + dadd;
    }
}

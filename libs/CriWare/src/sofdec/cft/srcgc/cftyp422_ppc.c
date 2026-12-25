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

/* Clear the destination line about to be written / fetch the next source line /
 * step on by 8 bytes and store there. In C the compiler joins the steps of four such
 * stores into one, which the original does not have. */
#ifdef __MWERKS__
static inline void cft_Dcbz(register void* p, register s32 ofs) {
    asm { dcbz p, ofs }
}
static inline void cft_Dcbt(register const void* p, register s32 ofs) {
    asm { dcbt p, ofs }
}
static inline u8* cft_Stfdu(register f64 v, register u8* p) {
    asm { stfdu v, 8(p) }
    return p;
}
#else
#define cft_Dcbz(p, ofs) ((void)0)
#define cft_Dcbt(p, ofs) ((void)0)
static inline u8* cft_Stfdu(f64 v, u8* p) {
    p += 8;
    *(f64*)p = v;
    return p;
}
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

/* Reconstructions of four removed functions, up to the Y84C44 converter. Nothing in the game
 * calls them and the linker dropped them; their constants still stand in .rodata in this order.
 * The constants are evidence, the bodies and the names are guesses. */

/* name-guess, stripped. The pixel as a sum, in floats like the tables above: alpha and level from
 * Y, what Cb and Cr add to B, G and R. Evidence: the constants 255, 1.164, 2.017, -0.392, 0,
 * -0.813, 1.596 are the columns of the YCbCr matrix, with the zero that Cb adds to R and Cr adds
 * to B; no 128 stands there, so the offsets were subtracted as integers. */
void CFT_MakeYccToArgbTbl(f32 (*y)[2], f32 (*cb)[3], f32 (*cr)[3]) {
    s32 i;

    for (i = 0; i < 256; i++) {
        y[i][0] = 255.0f;
        y[i][1] = 1.164f * (f32)(i - 16);

        cb[i][0] = 2.017f * (f32)(i - 128);
        cb[i][1] = -0.392f * (f32)(i - 128);
        cb[i][2] = 0.0f;

        cr[i][0] = 0.0f;
        cr[i][1] = -0.813f * (f32)(i - 128);
        cr[i][2] = 1.596f * (f32)(i - 128);
    }
}

/* name-guess: a level as a byte, rounded by the caller */
static inline u8 cft_ClipLevel(f32 v) {
    if (v < 0.0f) {
        v = 0.0f;
    }
    if (v > 255.0f) {
        v = 255.0f;
    }
    return (u8)(s32)v;
}

/* name-guess: entry of a 0x400-byte alpha table, A and three times the level. The layout is a guess. */
static inline void cft_SetAlpEntry(u8* ent, s32 alp, u8 level) {
    ent[0] = alp;
    ent[1] = level;
    ent[2] = level;
    ent[3] = level;
}

/* name-guess, stripped: callback of SFX_SetMakeAlp3110TableCbFunc(). The luma holds one of three
 * alpha values and the level: transparent, 110 steps upwards from 16, 110 steps down to 251.
 * Evidence: the constants 16, 255 / 110 and 251; "110" fits two equal parts and none for the
 * transparent one. The directions and the limit between the two ramps are guesses. */
void CFT_MakeAlp3110Tbl(u8* tbl, s32 alp0, s32 alp1, s32 alp2) {
    f32 v;
    u32 i;

    for (i = 0; i < 256; i++) {
        if (i < 16) {
            cft_SetAlpEntry(&tbl[i * 4], alp0, 0);
        } else if (i < 134) {
            v = (f32)i - 16.0f;
            v *= 255.0f / 110.0f;
            cft_SetAlpEntry(&tbl[i * 4], alp1, cft_ClipLevel(v + 0.5f));
        } else {
            v = 251.0f - (f32)i;
            v *= 255.0f / 110.0f;
            cft_SetAlpEntry(&tbl[i * 4], alp2, cft_ClipLevel(v + 0.5f));
        }
    }
}

/* name-guess, stripped: callback of SFX_SetMakeLumiTableCbFunc(). Alpha from the luma, the level
 * as in CFT_Ycc420plnToArgb8888Init(). Evidence: -18.130136 is 0.5 - 16 * 255 / 219. The alpha
 * ramp from arg1 to arg2 (31 and 100 unless set) is a guess, what arg0 did is unknown. */
void CFT_MakeAlpLumiTbl(s32 arg0, s32 arg1, s32 arg2, u8* tbl) {
    f32 alp;
    f32 v;
    u32 i;

    for (i = 0; i < 256; i++) {
        alp = 255.0f * (f32)((s32)i - arg1) / (f32)(arg2 - arg1);
        v = 255.0f / 219.0f * (f32)i + (0.5f - 255.0f / 219.0f * 16.0f);
        cft_SetAlpEntry(&tbl[i * 4], cft_ClipLevel(alp + 0.5f), cft_ClipLevel(v));
    }
}

/* name-guess, stripped: callback of SFX_SetMakeAlp3TableCbFunc(), like CFT_MakeAlp3110Tbl() with
 * 55 steps upwards from 68 and 111 steps down to 247. Evidence: the constants 68, 255 / 55, 247
 * and 255 / 111; "211" fits parts of 2:1:1. The directions and the limit are guesses. */
void CFT_MakeAlp3211Tbl(u8* tbl, s32 alp0, s32 alp1, s32 alp2) {
    f32 v;
    u32 i;

    for (i = 0; i < 256; i++) {
        if (i < 68) {
            cft_SetAlpEntry(&tbl[i * 4], alp0, 0);
        } else if (i < 130) {
            v = (f32)i - 68.0f;
            v *= 255.0f / 55.0f;
            cft_SetAlpEntry(&tbl[i * 4], alp1, cft_ClipLevel(v + 0.5f));
        } else {
            v = 247.0f - (f32)i;
            v *= 255.0f / 111.0f;
            cft_SetAlpEntry(&tbl[i * 4], alp2, cft_ClipLevel(v + 0.5f));
        }
    }
}

/* Convert a planar YCbCr 4:2:0 frame to the Y84C44 texture layout: four lines of
 * the source make one row of 32-byte tiles. */
void CFT_Ycc420plnToY84C44(const SFXCftBuf* src, const SFXCftBuf* dst, SFXCnvPara* para) {
    s32 i;
    s32 yskip;
    s32 skip;
    u8* ydst;
    s32 ofs;
    s32 line3;
    s32 nx;
    u8* y0;
    s32 line2;
    s32 ny;
    s32 line1;
    s32 w;
    s32 j;
    f64 v0;
    f64 v1;
    f64 v2;
    f64 v3;
    u32* cdst;
    u32 cr;
    u32 cb;
    u32* cr0;
    u32* cb0;

    /* Y: all distances in bytes, 8 pixels of a line and 32 bytes of a tile at a time */
    ydst = dst->plane[0].ptr - 8;
    ofs = 8;
    line1 = src->plane[0].pitch;
    line3 = line1 * 3;
    skip = line3 / 8;
    nx = line1 / 8;
    ny = dst->plane[0].height / 4;
    y0 = src->plane[0].ptr;
    line2 = line1 * 2;
    yskip = skip * 8;
    skip = (dst->plane[0].pitch - line1) / 8 * 32;
    for (i = 0; i < ny; i++) {
        for (j = 0; j < nx; j++) {
            cft_Dcbz(ydst, ofs);
            v0 = *(f64*)y0;
            v1 = *(f64*)(y0 + line1);
            v2 = *(f64*)(y0 + line2);
            v3 = *(f64*)(y0 + line3);
            cft_Dcbt(y0, ofs);
            y0 += 8;
            ydst = cft_Stfdu(v0, ydst);
            ydst = cft_Stfdu(v1, ydst);
            ydst = cft_Stfdu(v2, ydst);
            ydst = cft_Stfdu(v3, ydst);
        }
        ydst += skip;
        y0 += yskip;
    }

    /* Cr and Cb: the distances in words */
    ofs = 4;
    w = src->plane[0].pitch;
    cdst = (u32*)dst->plane[1].ptr - 1;
    nx = w / 2 / 4;
    cr0 = (u32*)src->plane[1].ptr;
    cb0 = (u32*)src->plane[2].ptr;
    skip = (src->plane[1].pitch - w / 2) / 4;
    ny = dst->plane[0].height / 2 / 4;
    line1 = src->plane[1].pitch / 4;
    line2 = line1 * 2;
    line3 = line1 * 3;
    for (i = 0; i < ny; i++) {
        for (j = 0; j < nx; j++) {
            cft_Dcbz(cdst, ofs);
            cr = cr0[0];
            cb = cb0[0];
            cdst[1] = Y84C44_HI(cr, cb);
            cdst[2] = Y84C44_LO(cr, cb);
            cr = cr0[line1];
            cb = cb0[line1];
            cdst[3] = Y84C44_HI(cr, cb);
            cdst[4] = Y84C44_LO(cr, cb);
            cr = cr0[line2];
            cb = cb0[line2];
            cdst[5] = Y84C44_HI(cr, cb);
            cdst[6] = Y84C44_LO(cr, cb);
            cr = cr0[line3];
            cb = cb0[line3];
            cdst[7] = Y84C44_HI(cr, cb);
            cdst[8] = Y84C44_LO(cr, cb);
            cr0++;
            cb0++;
            cdst += 8;
        }
        cdst += skip * 8;
        cr0 += line3 + skip;
        cb0 += line3 + skip;
    }
}

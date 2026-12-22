// CriWare Sofdec MPEG-2 motion compensation dispatch.
// One-reference / output-frame setup for the UMC (unrestricted MC) path.

#include <harness_catalog.h>

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"

extern void MPVMC08_OneRef1p_TuneC(void);
extern void MPVMC08_OneRefV2_TuneC(void);
extern void MPVMC08_OneRefH2_TuneC(void);
extern void MPVMC08_OneRef4p_TuneC(void);
extern void MPVMC16_OneRef1p_TuneC(void);
extern void MPVMC16_OneRefV2_TuneC(void);
extern void MPVMC16_OneRefH2_TuneC(void);
extern void MPVMC16_OneRef4p_TuneC(void);
extern void MPVMC08_OneRefH2_TuneC(void);
extern void MPVMC08_OneRef4p_TuneC(void);
extern void MPVMC16_OneRef1p_TuneC(void);
extern void MPVMC16_OneRefV2_TuneC(void);
extern void MPVMC16_OneRefH2_TuneC(void);
extern void MPVMC16_OneRef4p_TuneC(void);

void (*mpvumc_oneref[8])(s32*);   /* JP map name; 8-px one-reference MC function table */
void (*mpvumc_oneref_y[8])(s32*); /* JP map name; 16-px (luma) one-reference MC function table */

void mpvumc_OneReadMb(MpvHn* ctx, s32 arg, s32* sizes,
                      MpvFrameSub* sub, MpvMvPair* mv);
void mpvumc_OneMakeMb(MpvMcWork* mc, s32* rows, s32 v);

void mpvumc_InitOneRef(void);

void MPVUMC_Init(void) { mpvumc_InitOneRef(); }

void MPVUMC_Finish() {}

/* Install the one-reference motion compensation function tables */
void mpvumc_InitOneRef(void) {
    void (**t08)(s32*) = mpvumc_oneref;
    void (**t16)(s32*) = mpvumc_oneref_y;

    t08[0] = (void (*)(s32*))MPVMC08_OneRef1p_TuneC;
    t08[1] = (void (*)(s32*))MPVMC08_OneRefH2_TuneC;
    t08[2] = (void (*)(s32*))MPVMC08_OneRefV2_TuneC;
    t08[3] = (void (*)(s32*))MPVMC08_OneRef4p_TuneC;
    t08[4] = (void (*)(s32*))MPVMC08_OneRef1p_TuneC;
    t08[5] = (void (*)(s32*))MPVMC08_OneRefH2_TuneC;
    t08[6] = (void (*)(s32*))MPVMC08_OneRefV2_TuneC;
    t08[7] = (void (*)(s32*))MPVMC08_OneRefV2_TuneC;

    t16[0] = (void (*)(s32*))MPVMC16_OneRef1p_TuneC;
    t16[1] = (void (*)(s32*))MPVMC16_OneRefH2_TuneC;
    t16[2] = (void (*)(s32*))MPVMC16_OneRefV2_TuneC;
    t16[3] = (void (*)(s32*))MPVMC16_OneRef4p_TuneC;
    t16[4] = (void (*)(s32*))MPVMC16_OneRef1p_TuneC;
    t16[5] = (void (*)(s32*))MPVMC16_OneRefH2_TuneC;
    t16[6] = (void (*)(s32*))MPVMC16_OneRefV2_TuneC;
    t16[7] = (void (*)(s32*))MPVMC16_OneRefV2_TuneC;
}

/* Validate and set up the output frame buffers (with rounded fallback) */
void MPVUMC_InitOutRfb(MpvHn *ctx) {
    u32 frm0 = ctx->outRfb2;
    u32 x;
    u32 y;
    s16 h;
    s16 w;
    u32 frm1 = ctx->outRfb3;
    s32 mbw = ctx->picAtr.width;
    s32 mbh = ctx->picAtr.height;

    if (frm0 != 0 && (x = ctx->outRfb0) != 0 && (y = ctx->outRfb1) != 0 &&
        (frm0 & 0x1f) == 0 && (x & 0x1f) == 0 && (y & 0x1f) == 0 &&
        frm0 != x && frm0 != y && x != y) {
        if ((h = ctx->outRfbHeight) > 0 && (w = ctx->outRfbWidth) > 0 && h <= 0x4000 &&
            w <= 0x4000 && (h & 0x1f) == 0 &&
            (w & 0x1f) == 0) {
            ctx->outT0 = x;
            ctx->outT1 = y;
            ctx->outT2 = frm0;
            *(u32 *)&ctx->outT3 = *(u32 *)&ctx->outRfbWidth;
            return;
        }
    }

    ctx->outT2 = frm1;
    {
        s32 w1 = (mbw + 15) / 16;
        s32 w2 = ((w1 << 4) + 31) / 32;
        s32 w3 = ((w1 >> 27) & 1) + (w1 << 4);
        s32 w4 = ((w3 >> 1) + 31) / 32;

        ctx->outT4 = (s16)(w2 << 5);
        ctx->outT3 = (s16)(w4 << 5);

        s32 h1 = (mbh + 15) / 16;
        s32 h3 = ((h1 >> 27) & 1) + (h1 << 4);
        s32 h4 = h3 >> 1;

        ctx->outT0 = frm1 + (h1 << 4) * (w2 << 5);
        ctx->outT1 = ctx->outT0 + h4 * (w4 << 5);
    }
}

void MPVUMC_EndOfFrame() {}

/* Skipped-macroblock reconstruction: lay out the six output row bases from
 * the current column/row position, then rebuild each 8x8 block through the
 * quantiser table (cache-line zeroing when the destination is 32B aligned).
 * The quantiser index stream starts at the context head and advances 8
 * entries per output row; the unaligned path is the same row loop unrolled
 * x2 by MWCC (retail ctr=4). Statements are sequenced to mirror retail's
 * evaluation order so loads interleave identically. */
void fn_803AFDB0(MpvHn* ctx) {
    s32 col = ctx->mbColumn;
    s32 t4 = ctx->outT4;
    s32 col16 = col * 16;
    s32 t3 = ctx->outT3;
    s32 col8 = col * 8;
    s32 row = ctx->mbRow;
    s32 lprod = col16 * t4;
    s32 t2 = ctx->outT2;
    s32 row16 = row * 16;
    s32 t0 = ctx->outT0;
    s32 row8 = row * 8;
    s32 t1 = ctx->outT1;
    s32 cprod = col8 * t3;
    s32 lumsum = t2 + row16;
    s32 midoff = t4 * 8;
    u8* tbl = ctx->clipTbl;
    s16* ix = (s16*)ctx;
    s32 lum = lprod + lumsum;
    s32 mid;
    s32 chr;
    s32* p;
    s32 n = 6;

    ctx->mcOiRt.rows[2].base = lum;
    mid = lum + midoff;
    chr = row8 + cprod;
    ctx->mcOiRt.rows[0].base = t0 + chr;
    ctx->mcOiRt.rows[3].base = lum + 8;
    ctx->mcOiRt.rows[1].base = t1 + chr;
    ctx->mcOiRt.rows[4].base = mid;
    ctx->mcOiRt.rows[5].base = mid + 8;

    p = &ctx->mcOiRt.rows[0].base;
    do {
        s32 dv = p[0];
        s32 stride = p[1];
        u8* dst = (u8*)dv;
        p += 2;
        if ((dv & 0x1F) == 0) {
            s32 i;
            for (i = 0; i < 8; i++) {
                s32 j;
                __dcbz(dst, stride);
                for (j = 0; j < 8; j++) {
                    dst[j] = tbl[ix[j]];
                }
                ix += 8;
                dst += stride;
            }
        } else {
            s32 i;
            for (i = 0; i < 8; i++) {
                s32 j;
                for (j = 0; j < 8; j++) {
                    dst[j] = tbl[ix[j]];
                }
                ix += 8;
                dst += stride;
            }
        }
    } while (--n > 0);
}

/* fn_803AFFB4: forward-mode macroblock - read it, then lay out the six
 * output row bases (luma + chroma, with 8-pixel offsets for half rows). */
void fn_803AFFB4(MpvHn* ctx) {
    /* column/row in locals so each is loaded once and shifted twice */
    register s32 row = ctx->mbRow;
    register s32 col = ctx->mbColumn;
    s32 x8 = col * 8;
    s32 x16 = col * 16;
    s32 sizes[2];

    sizes[0] = x8 * ctx->refSub.stride + row * 8;
    sizes[1] = x16 * ctx->refSub.chromaStride + row * 16;
    mpvumc_OneReadMb(ctx, (s32)ctx->mcKernel.src, sizes, &ctx->refSub, &ctx->fwdMv);

    col = ctx->mbColumn;
    row = ctx->mbRow;
    x8 = col * 8;
    x16 = col * 16;
    /* reuse the sizes slots for the output row bases */
    sizes[0] = x8 * ctx->outT3 + row * 8;
    sizes[1] = x16 * ctx->outT4 + row * 16;
    {
        s32 base = ctx->outT2 + sizes[1];
        s32 mid = base + ctx->outT4 * 8;
        ctx->mcOiRt.rows[0].base = ctx->outT0 + sizes[0];
        ctx->mcOiRt.rows[1].base = ctx->outT1 + sizes[0];
        ctx->mcOiRt.rows[2].base = base;
        ctx->mcOiRt.rows[3].base = base + 8;
        ctx->mcOiRt.rows[4].base = mid;
        ctx->mcOiRt.rows[5].base = mid + 8;
    }
    mpvumc_OneMakeMb(&ctx->mcKernel, &ctx->mcOiRt.rows[0].base, ctx->mcMode);
}

/* fn_803B00B8: backward-mode variant of fn_803AFFB4 (different MV vectors
 * and second reference sub-buffers). */
void fn_803B00B8(MpvHn* ctx) {
    /* Temporaries pinned so each column/row field is loaded exactly once per
     * call phase; all four shifted products are formed before each size sum. */
    s32 sizes[2];
    s32 col;
    s32 st8;
    s32 row;
    s32 y8;
    s32 x16;
    s32 y16;
    s32 t3;
    s32 v0;
    s32 t4;
    s32 v1;
    s32 t0;
    s32 t1;
    s32 t2;
    s32 sz0;
    s32 sz1;
    s32 b;
    s32 mid;

    col = ctx->mbColumn;
    st8 = ctx->outFrame.stride;
    row = ctx->mbRow;
    x16 = col * 16;
    y8 = row * 8;
    y16 = row * 16;
    sizes[0] = y8 + col * 8 * st8;
    sizes[1] = y16 + x16 * ctx->outFrame.chromaStride;
    mpvumc_OneReadMb(ctx, (s32)ctx->mcKernel.src, sizes, &ctx->outFrame, &ctx->backMv);

    /* chroma bases derive from the out[4] value in-register */
    col = ctx->mbColumn;
    t3 = ctx->outT3;
    row = ctx->mbRow;
    x16 = col * 16;
    y8 = row * 8;
    y16 = row * 16;
    v0 = y8 + col * 8 * t3;
    sizes[0] = v0;
    t4 = ctx->outT4;
    v1 = y16 + x16 * t4;
    sizes[1] = v1;
    t0 = ctx->outT0;
    t1 = ctx->outT1;
    ctx->mcOiRt.rows[0].base = t0 + v0;
    t2 = ctx->outT2;
    sz0 = sizes[0];
    ctx->mcOiRt.rows[1].base = t1 + sz0;
    sz1 = sizes[1];
    b = t2 + sz1;
    ctx->mcOiRt.rows[2].base = b;
    ctx->mcOiRt.rows[3].base = b + 8;
    mid = b + t4 * 8;
    ctx->mcOiRt.rows[4].base = mid;
    ctx->mcOiRt.rows[5].base = mid + 8;
    mpvumc_OneMakeMb(&ctx->mcKernel, &ctx->mcOiRt.rows[0].base, ctx->mcMode);
}

void mpvumc_BiMakeMb(MpvMcWork* mc, s32* rows, s32 v);

/* fn_803B01BC: bidirectional macroblock - read both references, then make.
 * Column/row are re-read per phase so MWCC spills the row bases through
 * sizes[] exactly like retail (no cross-call CSE of the offsets). */
void fn_803B01BC(MpvHn* ctx) {
    s32 sizes[2];
    s32 st = ctx->refSub.stride;
    s32 col = ctx->mbColumn;
    s32 row = ctx->mbRow;
    s32 p0 = col * 8 * st;
    col = col * 16;
    s32 r16 = row * 16;
    s32 r8 = row * 8;
    sizes[0] = r8 + p0;
    sizes[1] = r16 + col * ctx->refSub.chromaStride;
    mpvumc_OneReadMb(ctx, (s32)ctx->mcKernel.src, sizes, &ctx->refSub, &ctx->fwdMv);
    mpvumc_OneReadMb(ctx, (s32)ctx->mcKernel.src2, sizes, &ctx->outFrame, &ctx->backMv);

    col = ctx->mbColumn;
    s32 t3 = ctx->outT3;
    s32 q0 = col * 8;
    row = ctx->mbRow;
    q0 = q0 * t3;
    col = col * 16;
    s32 rr8 = row * 8;
    s32 rr16 = row * 16;
    sizes[0] = rr8 + q0;
    s32 t4 = ctx->outT4;
    s32 v1 = col * t4;
    s32 t48 = t4 * 8;
    sizes[1] = rr16 + v1;
    ctx->mcOiRt.rows[0].base = ctx->outT0 + sizes[0];
    ctx->mcOiRt.rows[1].base = ctx->outT1 + sizes[0];
    {
        s32 b = ctx->outT2 + sizes[1];
        ctx->mcOiRt.rows[2].base = b;
        ctx->mcOiRt.rows[3].base = b + 8;
        ctx->mcOiRt.rows[4].base = b + t48;
        ctx->mcOiRt.rows[5].base = b + t48 + 8;
    }
    mpvumc_BiMakeMb(&ctx->mcKernel, &ctx->mcOiRt.rows[0].base, ctx->mcMode);
}

/* One-reference macroblock read: picks the MC kernels for luma/chroma from
 * the dispatch tables (indexed by MB column and rounded MV half-pel bits),
 * computes the three block source offsets and drives the three kernel
 * calls (two luma blocks at +0/+64, one chroma pair at +128). */
void mpvumc_OneReadMb(MpvHn* ctx, s32 arg, s32* sizes,
                      MpvFrameSub* sub, MpvMvPair* mv) {
    s32* out = ctx->mcParams;
    s32 v = mv->cac;
    s32 b = mv->ca8;
    u32 cc = ctx->cfgImg[3];
    /* round toward zero by adding the sign bit; the low bits select the
     * interpolation kernels (luma: bit 1 of the rounded vectors, chroma:
     * raw LSBs) */
    s32 vx = v + ((u32)v >> 31);
    s32 bx = b + ((u32)b >> 31);
    s32 h1 = sub->stride;
    s32 h2 = sub->chromaStride;
    s32 da = sizes[0] + (bx >> 2) + (vx >> 2) * h1;
    s32 db = sizes[1] + (b >> 1) + (v >> 1) * h2;
    s32 fl = ((bx >> 1) & 1) & cc;
    s32 fc = (b & 1) & cc;
    void (*fn2)(s32*) = mpvumc_oneref[cc * 4 + ((vx >> 1) & 1) * 2 + ((bx >> 1) & 1)];
    void (*fn1)(s32*) = mpvumc_oneref_y[cc * 4 + (v & 1) * 2 + (b & 1)];
    /* luma blocks: bases differ only in the sub-block origin word */
    s32 d9 = (s32)sub->bases.plane0 + da;
    s32 d10 = d9 + fl + h1;
    out[8] = h1;
    out[6] = arg;
    out[9] = d9;
    out[10] = d10;
    fn2(out);

    d9 = (s32)sub->bases.word4 + da;
    d10 = d9 + fl + h1;
    out[6] = arg + 64;
    out[9] = d9;
    out[10] = d10;
    fn2(out);

    /* chroma: table 16 kernel, half-pel edge flag from the raw LSB */
    s32 d11 = (s32)sub->bases.plane1 + db;
    d10 = d11 + h2 + fc;
    out[6] = arg + 128;
    out[8] = h2;
    out[9] = d11;
    out[10] = d10;
    fn1(out);
}

/* Lay the six decoded blocks back over the frame: with v < 0 every pixel is
 * remapped through the quantiser table (idx[4k+j] selects the table bias for
 * byte j of word k), otherwise the source words are copied verbatim into
 * stride-aligned rows. */
void mpvumc_OneMakeMb(MpvMcWork* mcArg, s32* rows, s32 v) {
    u8* src = mcArg->src;
    s16* idx = mcArg->idx;
    const u8* tbl = mcArg->tbl;
    s32* pairs = rows;
    s32 i;
    for (i = 0; i < 6; i++) {
        u8* d = (u8*)pairs[0];
        s32 stride = pairs[1];
        pairs += 2;
        if (v >= 0) {
            /* aligned copy: read the whole 64-byte block up front, then lay
             * eight 2-word rows spaced by the stride rounded down to 8 */
            s32 off = stride & ~7;
            u8* p = d + off;
            u32 w0 = ((u32*)src)[0];
            u32 w1 = ((u32*)src)[1];
            u32 w2 = ((u32*)src)[2];
            u32 w3 = ((u32*)src)[3];
            u32 w4 = ((u32*)src)[4];
            u32 w5 = ((u32*)src)[5];
            u32 w6 = ((u32*)src)[6];
            u32 w7 = ((u32*)src)[7];
            idx += 64;
            ((u32*)d)[0] = w0;
            ((u32*)d)[1] = w1;
            *(u32*)p = w2;
            ((u32*)p)[1] = w3;
            p += off;
            ((u32*)p)[0] = w4;
            ((u32*)p)[1] = w5;
            p += off;
            ((u32*)p)[0] = w6;
            ((u32*)p)[1] = w7;
            p += off;
            w0 = ((u32*)src)[8];
            w1 = ((u32*)src)[9];
            w2 = ((u32*)src)[10];
            w3 = ((u32*)src)[11];
            w4 = ((u32*)src)[12];
            w5 = ((u32*)src)[13];
            w6 = ((u32*)src)[14];
            w7 = ((u32*)src)[15];
            ((u32*)p)[0] = w0;
            ((u32*)p)[1] = w1;
            p += off;
            ((u32*)p)[0] = w2;
            ((u32*)p)[1] = w3;
            p += off;
            ((u32*)p)[0] = w4;
            ((u32*)p)[1] = w5;
            p += off;
            ((u32*)p)[0] = w6;
            ((u32*)p)[1] = w7;
            src += 64;
        } else {
            /* remap through the quantiser table: the s16 entries select the
             * bias per destination byte, sourced from rotated source bytes */
            s32 k;
            for (k = 0; k < 8; k++) {
                u32 w = *(u32*)src;
                u32 w2 = *(u32*)(src + 4);
                ((u32*)d)[0] = (u32)tbl[idx[0] + ((w >> 16) & 0xFF)] << 24
                             | (u32)tbl[idx[1] + ((w >> 8) & 0xFF)] << 16
                             | (u32)tbl[idx[2] + (w >> 24)] << 8
                             | (u32)tbl[idx[3] + (w & 0xFF)];
                ((u32*)d)[1] = (u32)tbl[idx[4] + ((w2 >> 16) & 0xFF)] << 24
                             | (u32)tbl[idx[5] + ((w2 >> 8) & 0xFF)] << 16
                             | (u32)tbl[idx[6] + (w2 >> 24)] << 8
                             | (u32)tbl[idx[7] + (w2 & 0xFF)];
                src += 8;
                idx += 8;
                d += stride;
            }
        }
        v *= 2;
    }
}

/* Per-byte bidirectional average: each output byte is (a_i + b_i + 1) >> 1,
 * computed byte-wise so carries never cross bytes. */
static inline u32 mpvBiAvg(u32 a, u32 b) {
    return ((a >> 24) + (b >> 24) + 1) >> 1 << 24
         | (((a >> 16) & 0xFF) + ((b >> 16) & 0xFF) + 1) >> 1 << 16
         | (((a >> 8) & 0xFF) + ((b >> 8) & 0xFF) + 1) >> 1 << 8
         | ((a & 0xFF) + (b & 0xFF) + 1) >> 1;
}

/* Bidirectional average remapped through the quantiser table: the averaged
 * byte is used as an offset into tbl, indexed per byte by the s16 values in
 * ix (ix[0] pairs with the top byte, ix[1] with bits 16-23, ...). */
static inline u32 mpvBiAvgTbl(u32 a, u32 b, const s16* ix, const u8* tbl) {
    /* sequential accumulation keeps peak temporaries low in the
     * quantiser-remap path */
    u32 r = (u32)tbl[(((a >> 24) + (b >> 24) + 1) >> 1) + ix[0]] << 24;
    r |= (u32)tbl[((((a >> 16) & 0xFF) + ((b >> 16) & 0xFF) + 1) >> 1) + ix[1]] << 16;
    r |= (u32)tbl[((((a >> 8) & 0xFF) + ((b >> 8) & 0xFF) + 1) >> 1) + ix[2]] << 8;
    r |= (u32)tbl[(((a & 0xFF) + (b & 0xFF) + 1) >> 1) + ix[3]];
    return r;
}

/* Bidirectional motion-compensation make: renders one macroblock row into
 * each of the six 16-byte-row destinations listed in rows[1..12], averaging
 * the two reference pictures. With v < 0 the averaged pixels are remapped
 * through the quantiser table. The direct path zeroes the destination cache
 * line first (dcbz), the table path skips it. */
void mpvumc_BiMakeMb(MpvMcWork* mc, s32* rows, s32 v) {
    s16* idx = mc->idx;
    u8* src = mc->src;
    u8* src2 = mc->src2;
    u8* tbl = mc->tbl;
    s32* pairs = rows;
    s32 i;
    for (i = 0; i < 6; i++) {
        u8* d = (u8*)pairs[0];
        s32 stride = pairs[1];
        pairs += 2;
        if (((u32)d & 0x1F) == 0) {
            if (v >= 0) {
                s32 k;
                idx += 64;
                for (k = 0; k < 8; k++) {
                    /* one word pair live at a time - mirrors retail's
                     * register reuse across both stores */
                    u32 a = ((u32*)src)[0];
                    u32 b = ((u32*)src2)[0];
                    __dcbz(d, 0);
                    ((u32*)d)[0] = mpvBiAvg(a, b);
                    a = ((u32*)src)[1];
                    b = ((u32*)src2)[1];
                    ((u32*)d)[1] = mpvBiAvg(a, b);
                    src += 8;
                    src2 += 8;
                    d += stride;
                }
            } else {
                s32 k;
                for (k = 0; k < 8; k++) {
                    u32 a = ((u32*)src)[0];
                    u32 b = ((u32*)src2)[0];
                    __dcbz(d, 0);
                    ((u32*)d)[0] = mpvBiAvgTbl(a, b, idx, tbl);
                    a = ((u32*)src)[1];
                    b = ((u32*)src2)[1];
                    ((u32*)d)[1] = mpvBiAvgTbl(a, b, idx + 4, tbl);
                    src += 8;
                    src2 += 8;
                    idx += 8;
                    d += stride;
                }
            }
        } else {
            if (v >= 0) {
                s32 k;
                idx += 64;
                for (k = 0; k < 8; k++) {
                    u32 a = ((u32*)src)[0];
                    u32 b = ((u32*)src2)[0];
                    ((u32*)d)[0] = mpvBiAvg(a, b);
                    a = ((u32*)src)[1];
                    b = ((u32*)src2)[1];
                    ((u32*)d)[1] = mpvBiAvg(a, b);
                    src += 8;
                    src2 += 8;
                    d += stride;
                }
            } else {
                s32 k;
                for (k = 0; k < 8; k++) {
                    u32 a = ((u32*)src)[0];
                    u32 b = ((u32*)src2)[0];
                    ((u32*)d)[0] = mpvBiAvgTbl(a, b, idx, tbl);
                    a = ((u32*)src)[1];
                    b = ((u32*)src2)[1];
                    ((u32*)d)[1] = mpvBiAvgTbl(a, b, idx + 4, tbl);
                    src += 8;
                    src2 += 8;
                    idx += 8;
                    d += stride;
                }
            }
        }
        v *= 2;
    }
}

/* P-picture skipped macroblock handler. Defined before mpvumc_PpicSkipMb so
 * MWCC cannot inline the skip-MB worker into this caller (retail keeps it as
 * an out-of-line bl). */
void mpvumc_PpicSkipMb(s32* sizes, MpvFrameSub* src, MpvFrameSub* dst);

void MPVUMC_PpicSkipped(MpvHn* ctx, s32 n) {
    s32 end = ctx->mbIndex;
    ctx->mbIndex = end - (n - 1);
    ctx->mbRow -= n - 1;
    while (ctx->mbRow < 0) {
        ctx->mbRow += (s32)ctx->picAtr.field_0x08;
        ctx->mbColumn -= 1;
    }
    s32 zero = 0;
    while (ctx->mbIndex < end) {
        s32 sizes[2];
        s32 x8 = ctx->mbColumn * 8;
        s32 x16 = ctx->mbColumn * 16;
        sizes[0] = ctx->mbRow * 8 + x8 * ctx->refSub.stride;
        sizes[1] = ctx->mbRow * 16 + x16 * ctx->refSub.chromaStride;
        mpvumc_PpicSkipMb(sizes, &ctx->refSub, &ctx->outFrame);
        if (++ctx->mbRow >= (s32)ctx->picAtr.field_0x08) {
            ctx->mbRow = zero;
            ctx->mbColumn += 1;
        }
        ctx->mbIndex += 1;
    }
}

/* P-picture skipped macroblock: plain copy of the reference macroblock into
 * the output frame (no MC filtering). Luma is copied as 5 chunks of two 8-byte
 * rows spaced by the rounded stride, chroma as 16 rows of 16 bytes; when the
 * destination offset is 32-byte aligned the destination cache lines are zeroed
 * first (dcbz), otherwise a straight copy is emitted. Strides come from the
 * frame descriptors, divided by 8 with truncation. */
void mpvumc_PpicSkipMb(s32* sizes, MpvFrameSub* src, MpvFrameSub* dst) {
    /* strides come from the frame descriptors, divided by 8 with truncation */
    s32 h;
    s32 h8;
    s32 h16;
    s32 o;
    u8* d;
    u8* d2;
    u8* s;
    u32 a0;
    u32 a1;
    u32 b0;
    u32 b1;

    h = dst->stride / 8;
    if ((sizes[0] & 0x1F) == 0) {
        d = dst->bases.plane0 + sizes[0];
        s = src->bases.plane0 + sizes[0];
        __dcbz(d, 0);
        h8 = h * 8;
        a0 = *(u32*)(src->bases.plane0 + sizes[0]);
        a1 = *(u32*)(s + 4);
        __dcbz(d, h8);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d2 = d + h8;
        h16 = h * 16;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h16);
        a1 = *(u32*)(s + 4);
        __dcbz(d, h8);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d2 = d + h8;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h16);
        a1 = *(u32*)(s + 4);
        __dcbz(d, h8);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d2 = d + h8;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h16);
        a1 = *(u32*)(s + 4);
        __dcbz(d, h8);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d2 = d + h8;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h16);
        a1 = *(u32*)(s + 4);
        __dcbz(d, h8);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d2 = d + h8;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
    } else {
        d = dst->bases.plane0 + sizes[0];
        s = src->bases.plane0 + sizes[0];
        h8 = h * 8;
        a0 = *(u32*)(src->bases.plane0 + sizes[0]);
        a1 = *(u32*)(s + 4);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        d2 = d + h8;
        h16 = h * 16;
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
        a0 = *(u32*)(s += h16);
        a1 = *(u32*)(s + 4);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        d2 = d + h8;
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
        a0 = *(u32*)(s += h16);
        a1 = *(u32*)(s + 4);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        d2 = d + h8;
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
        a0 = *(u32*)(s += h16);
        a1 = *(u32*)(s + 4);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        d2 = d + h8;
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
        a0 = *(u32*)(s += h16);
        a1 = *(u32*)(s + 4);
        b0 = *(u32*)(s + h8);
        b1 = *(u32*)(s + h8 + 4);
        d2 = d + h8;
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        d += h16;
        ((u32*)d2)[1] = b1;
        ((u32*)d2)[0] = b0;
    }

    h = dst->chromaStride / 8;
    if ((sizes[1] & 0x1F) == 0) {
        d = dst->bases.plane1 + sizes[1];
        s = src->bases.plane1;
        __dcbz(d, 0);
        h8 = h * 8;
        o = sizes[1];
        a0 = *(u32*)(s += o);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        __dcbz(d, 0);
        a0 = ((u32*)s)[0];
        a1 = ((u32*)s)[1];
        b0 = ((u32*)s)[2];
        b1 = ((u32*)s)[3];
        ((u32*)d)[0] = a0;
        ((u32*)d)[1] = a1;
        ((u32*)d)[2] = b0;
        ((u32*)d)[3] = b1;
        d += h8;
        s += h8;
        __dcbz(d, 0);
        a0 = ((u32*)s)[0];
        a1 = ((u32*)s)[1];
        b0 = ((u32*)s)[2];
        b1 = ((u32*)s)[3];
        ((u32*)d)[0] = a0;
        ((u32*)d)[1] = a1;
        ((u32*)d)[2] = b0;
        ((u32*)d)[3] = b1;
        d += h8;
        s += h8;
        __dcbz(d, 0);
        a0 = ((u32*)s)[0];
        a1 = ((u32*)s)[1];
        b0 = ((u32*)s)[2];
        b1 = ((u32*)s)[3];
        ((u32*)d)[0] = a0;
        ((u32*)d)[1] = a1;
        ((u32*)d)[2] = b0;
        ((u32*)d)[3] = b1;
        d += h8;
        s += h8;
    } else {
        d = dst->bases.plane1 + sizes[1];
        s = src->bases.plane1;
        o = sizes[1];
        h8 = h * 8;
        a0 = *(u32*)(s += o);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = ((u32*)s)[0];
        a1 = ((u32*)s)[1];
        b0 = ((u32*)s)[2];
        b1 = ((u32*)s)[3];
        ((u32*)d)[0] = a0;
        ((u32*)d)[1] = a1;
        ((u32*)d)[2] = b0;
        ((u32*)d)[3] = b1;
        d += h8;
        s += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
        a0 = *(u32*)(s += h8);
        b0 = *(u32*)(s + 8);
        b1 = *(u32*)(s + 12);
        a1 = *(u32*)(s + 4);
        ((u32*)d)[1] = a1;
        ((u32*)d)[0] = a0;
        ((u32*)d)[3] = b1;
        ((u32*)d)[2] = b0;
        d += h8;
    }
}

/* B-picture skip: rewind the macroblock cursor and replay the skipped
 * macroblocks through the P-picture skip dispatcher (field_0xc74). */
void MPVUMC_BpicSkipped(MpvHn* ctx, s32 n) {
    s32 end = ctx->mbIndex;
    void (*fn)(MpvHn*);
    ctx->mcMode = 0;
    fn = ctx->skipMbCb;
    ctx->mbIndex = end - (n - 1);
    ctx->mbRow -= n - 1;
    while (ctx->mbRow < 0) {
        ctx->mbRow += (s32)ctx->picAtr.field_0x08;
        ctx->mbColumn -= 1;
    }
    s32 zero = 0;
    while (ctx->mbIndex < end) {
        fn(ctx);
        ctx->mbRow += 1;
        if (ctx->mbRow >= (s32)ctx->picAtr.field_0x08) {
            ctx->mbRow = zero;
            ctx->mbColumn += 1;
        }
        ctx->mbIndex += 1;
    }
}

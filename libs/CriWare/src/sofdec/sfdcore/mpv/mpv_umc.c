// Motion compensation of the MPEG video decoder: reading the references and
// writing the macroblocks to the frame buffer.
// libs/CriWare/src/sofdec/sfdcore/mpv/mpv_umc.c

#include <harness_catalog.h>

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"

#define MB_SIZE    16
#define BLK_SIZE   8
#define BLK_NUM    6
#define CACHE_LINE 32
#define IS_ALIGNED(x) (((u32)(x) & (CACHE_LINE - 1)) == 0)
#define RFB_PITCH_MAX 0x4000

extern void MPVMC08_OneRef1p_TuneC(MpvMcPrm* prm);
extern void MPVMC08_OneRefV2_TuneC(MpvMcPrm* prm);
extern void MPVMC08_OneRefH2_TuneC(MpvMcPrm* prm);
extern void MPVMC08_OneRef4p_TuneC(MpvMcPrm* prm);
extern void MPVMC16_OneRef1p_TuneC(MpvMcPrm* prm);
extern void MPVMC16_OneRefV2_TuneC(MpvMcPrm* prm);
extern void MPVMC16_OneRefH2_TuneC(MpvMcPrm* prm);
extern void MPVMC16_OneRef4p_TuneC(MpvMcPrm* prm);

/* Clears the cache line that p is in, so that it is not read from memory */
#ifdef __MWERKS__
static inline void mpv_Dcbz(register void* p) {
    asm { dcbz r0, p }
}
#else
#define mpv_Dcbz(p) ((void)0)
#endif

/* Kernels for chroma and luma: [cfgImg[3]][half pixel down][half pixel right] */
MpvMcFn mpvumc_oneref[2][2][2];
MpvMcFn mpvumc_oneref_y[2][2][2];

void mpvumc_InitOneRef(void);
void mpvumc_OutputIntra6blk(s16* coef, MpvMcOi* oi, u8* clip);
void mpvumc_OneReadMb(MpvHn* hn, u8* dst, s32* ofst, SfdYccPlane* rfb, MpvMvPair* mv);
void mpvumc_OneMakeMb(MpvMcWork* work, MpvMcOi* oi, s32 cbp);
void mpvumc_BiMakeMb(MpvMcWork* work, MpvMcOi* oi, s32 cbp);
void mpvumc_PpicSkipMb(s32* ofst, SfdYccPlane* src, SfdYccPlane* dst);

void MPVUMC_Init(void) { mpvumc_InitOneRef(); }

void mpvumc_InitOneRef(void) {
    mpvumc_oneref[0][0][0] = MPVMC08_OneRef1p_TuneC;
    mpvumc_oneref[0][0][1] = MPVMC08_OneRefH2_TuneC;
    mpvumc_oneref[0][1][0] = MPVMC08_OneRefV2_TuneC;
    mpvumc_oneref[0][1][1] = MPVMC08_OneRef4p_TuneC;
    mpvumc_oneref[1][0][0] = MPVMC08_OneRef1p_TuneC;
    mpvumc_oneref[1][0][1] = MPVMC08_OneRefH2_TuneC;
    mpvumc_oneref[1][1][0] = MPVMC08_OneRefV2_TuneC;
    mpvumc_oneref[1][1][1] = MPVMC08_OneRefV2_TuneC;

    mpvumc_oneref_y[0][0][0] = MPVMC16_OneRef1p_TuneC;
    mpvumc_oneref_y[0][0][1] = MPVMC16_OneRefH2_TuneC;
    mpvumc_oneref_y[0][1][0] = MPVMC16_OneRefV2_TuneC;
    mpvumc_oneref_y[0][1][1] = MPVMC16_OneRef4p_TuneC;
    mpvumc_oneref_y[1][0][0] = MPVMC16_OneRef1p_TuneC;
    mpvumc_oneref_y[1][0][1] = MPVMC16_OneRefH2_TuneC;
    mpvumc_oneref_y[1][1][0] = MPVMC16_OneRefV2_TuneC;
    mpvumc_oneref_y[1][1][1] = MPVMC16_OneRefV2_TuneC;
}

void MPVUMC_Finish(void) {}

/* Validate and set up the output frame buffers (with rounded fallback) */
void MPVUMC_InitOutRfb(MpvHn* hn) {
    SfdYccPlane* rfb = &hn->para.user;
    u8* work = hn->para.picBuf;
    s32 width = hn->picAtr.width;
    s32 height = hn->picAtr.height;
    s32 mbw;
    s32 mbh;
    s32 ypitch;
    s32 cpitch;

    if (rfb->y != NULL && rfb->cb != NULL && rfb->cr != NULL &&
        IS_ALIGNED(rfb->y) && IS_ALIGNED(rfb->cb) && IS_ALIGNED(rfb->cr) &&
        rfb->y != rfb->cb && rfb->y != rfb->cr && rfb->cb != rfb->cr &&
        rfb->ypitch > 0 && rfb->cpitch > 0 && rfb->ypitch <= RFB_PITCH_MAX && rfb->cpitch <= RFB_PITCH_MAX &&
        IS_ALIGNED(rfb->ypitch) && IS_ALIGNED(rfb->cpitch)) {
        hn->outRfb = *rfb;
        return;
    }

    mbw = (width + 15) / 16;
    mbh = (height + 15) / 16;
    ypitch = (mbw * 16 + 31) / 32;
    cpitch = (mbw * 16 / 2 + 31) / 32;
    hn->outRfb.y = work;
    hn->outRfb.ypitch = ypitch * 32;
    hn->outRfb.cpitch = cpitch * 32;
    hn->outRfb.cb = work + mbh * 16 * (ypitch * 32);
    hn->outRfb.cr = hn->outRfb.cb + mbh * 16 / 2 * (cpitch * 32);
}


void MPVUMC_EndOfFrame(MpvHn* hn) {}

/* Offsets of the macroblock at chroma position (cx, cy) in the chroma and luma
 * planes of rfb */
static inline void mpvumc_CalcOfst(s32 cx, s32 cy, SfdYccPlane* rfb, s32* ofst) {
    s32 yx = cx * 2;
    s32 yy = cy * 2;

    ofst[0] = cx + cy * rfb->cpitch;
    ofst[1] = yx + yy * rfb->ypitch;
}

/* Points the six output blocks at ofst in the planes of rfb */
static inline void mpvumc_SetOutBlk(MpvMcOi* oi, SfdYccPlane* rfb, s32* ofst) {
    MpvMcBlk* blk = oi->blk;
    s32 ypitch = rfb->ypitch;

    blk[0].dst = rfb->cb + ofst[0];
    blk[1].dst = rfb->cr + ofst[0];
    blk[2].dst = rfb->y + ofst[1];
    blk[3].dst = blk[2].dst + 8;
    blk[4].dst = blk[2].dst + ypitch * 8;
    blk[5].dst = blk[4].dst + 8;
}

void MPVUMC_Intra(MpvHn* hn) {
    MpvMcOi* oi = &hn->mcOiRt;
    s32 cx = hn->mbX * 8;
    s32 cy = hn->mbY * 8;
    s32 ofst[2];

    mpvumc_CalcOfst(cx, cy, &hn->outRfb, ofst);
    mpvumc_SetOutBlk(oi, &hn->outRfb, ofst);
    mpvumc_OutputIntra6blk((s16*)hn->intraWork, oi, hn->clipTbl);
}

void mpvumc_OutputIntra6blk(s16* coef, MpvMcOi* oi, u8* clip) {
    MpvMcBlk* blk = oi->blk;
    s16 p0;
    s16 p1;
    s16 p2;
    s16 p3;
    s32 n;
    s32 i;

    for (n = BLK_NUM; n > 0; n--) {
        u8* dst = blk->dst;
        s32 pitch = blk->pitch;
        blk++;
        if (IS_ALIGNED(dst)) {
            for (i = 0; i < BLK_SIZE; i++) {
                __dcbz(dst, 0);
                p0 = coef[0];
                p1 = coef[1];
                p2 = coef[2];
                p3 = coef[3];
                p1 = clip[p1];
                p2 = clip[p2];
                p3 = clip[p3];
                dst[0] = clip[p0];
                dst[1] = p1;
                dst[2] = p2;
                dst[3] = p3;
                p0 = coef[4];
                p1 = coef[5];
                p2 = coef[6];
                p3 = coef[7];
                p1 = clip[p1];
                p2 = clip[p2];
                p3 = clip[p3];
                dst[4] = clip[p0];
                dst[5] = p1;
                dst[6] = p2;
                dst[7] = p3;
                coef += BLK_SIZE;
                dst += pitch;
            }
        } else {
            for (i = 0; i < BLK_SIZE; i++) {
                p0 = coef[0];
                p1 = coef[1];
                p2 = coef[2];
                p3 = coef[3];
                p1 = clip[p1];
                p2 = clip[p2];
                p3 = clip[p3];
                dst[0] = clip[p0];
                dst[1] = p1;
                dst[2] = p2;
                dst[3] = p3;
                p0 = coef[4];
                p1 = coef[5];
                p2 = coef[6];
                p3 = coef[7];
                p1 = clip[p1];
                p2 = clip[p2];
                p3 = clip[p3];
                dst[4] = clip[p0];
                dst[5] = p1;
                dst[6] = p2;
                dst[7] = p3;
                coef += BLK_SIZE;
                dst += pitch;
            }
        }
    }
}

void MPVUMC_Forward(MpvHn* hn) {
    MpvMcOi* oi;
    s32 ofst[2];

    mpvumc_CalcOfst(hn->mbX * 8, hn->mbY * 8, &hn->para.plane[0], ofst);
    mpvumc_OneReadMb(hn, hn->mcKernel.src, ofst, &hn->para.plane[0], &hn->fwdMv);
    oi = &hn->mcOiRt;
    mpvumc_CalcOfst(hn->mbX * 8, hn->mbY * 8, &hn->outRfb, ofst);
    mpvumc_SetOutBlk(oi, &hn->outRfb, ofst);
    mpvumc_OneMakeMb(&hn->mcKernel, oi, hn->cbp);
}

void MPVUMC_Backward(MpvHn* hn) {
    MpvMcOi* oi;
    s32 ofst[2];

    mpvumc_CalcOfst(hn->mbX * 8, hn->mbY * 8, &hn->para.plane[1], ofst);
    mpvumc_OneReadMb(hn, hn->mcKernel.src, ofst, &hn->para.plane[1], &hn->backMv);
    oi = &hn->mcOiRt;
    mpvumc_CalcOfst(hn->mbX * 8, hn->mbY * 8, &hn->outRfb, ofst);
    mpvumc_SetOutBlk(oi, &hn->outRfb, ofst);
    mpvumc_OneMakeMb(&hn->mcKernel, oi, hn->cbp);
}

void MPVUMC_BiDirect(MpvHn* hn) {
    MpvMcOi* oi;
    s32 ofst[2];

    mpvumc_CalcOfst(hn->mbX * 8, hn->mbY * 8, &hn->para.plane[0], ofst);
    mpvumc_OneReadMb(hn, hn->mcKernel.src, ofst, &hn->para.plane[0], &hn->fwdMv);
    mpvumc_OneReadMb(hn, hn->mcKernel.src2, ofst, &hn->para.plane[1], &hn->backMv);
    oi = &hn->mcOiRt;
    mpvumc_CalcOfst(hn->mbX * 8, hn->mbY * 8, &hn->outRfb, ofst);
    mpvumc_SetOutBlk(oi, &hn->outRfb, ofst);
    mpvumc_BiMakeMb(&hn->mcKernel, oi, hn->cbp);
}

/* Reads the prediction of one macroblock at the place the vector points to */
void mpvumc_OneReadMb(MpvHn* hn, u8* dst, s32* ofst, SfdYccPlane* rfb, MpvMvPair* mv) {
    MpvMcPrm* prm = &hn->mcPrm;
    s32 vx = mv->x;
    s32 vy = mv->y;
    u32 mode = hn->cfgImg[3];
    s32 cpitch = rfb->cpitch;
    s32 ypitch = rfb->ypitch;
    s32 cvx = vx / 2;
    s32 cvy = vy / 2;
    MpvMcFn cfn = mpvumc_oneref[mode][cvy & 1][cvx & 1];
    MpvMcFn yfn = mpvumc_oneref_y[mode][vy & 1][vx & 1];
    s32 cofst = ofst[0] + (cvx >> 1) + (cvy >> 1) * cpitch;
    s32 yofst = ofst[1] + (vx >> 1) + (vy >> 1) * ypitch;
    s32 cnext = cvx & 1 & mode;
    s32 ynext = vx & 1 & mode;

    prm->pitch = cpitch;
    prm->dst = dst;
    prm->ref0 = rfb->cb + cofst;
    prm->ref1 = prm->ref0 + cnext + cpitch;
    cfn(prm);
    prm->dst = dst + 0x40;
    prm->ref0 = rfb->cr + cofst;
    prm->ref1 = prm->ref0 + cnext + cpitch;
    cfn(prm);
    prm->dst = dst + 0x80;
    prm->pitch = ypitch;
    prm->ref0 = rfb->y + yofst;
    prm->ref1 = prm->ref0 + ynext + ypitch;
    yfn(prm);
}

/* Writes a macroblock: the prediction, plus the coefficients of coded blocks */
void mpvumc_OneMakeMb(MpvMcWork* work, MpvMcOi* oi, s32 cbp) {
    u8* clip;
    MpvMcBlk* blk;
    u8* dst;
    u32* src;
    s16* coef;
    s32 pitch;
    s32 i;
    s32 j;

    coef = work->coef;
    src = (u32*)work->src;
    clip = work->clip;
    blk = oi->blk;
    for (i = 0; i < BLK_NUM; i++) {
        dst = blk->dst;
        pitch = blk->pitch;
        blk++;
        if (cbp >= 0) {
            s64* s = (s64*)src;
            s64* t = (s64*)dst;
            s64 a, b, c, d;
            s32 p = pitch >> 3;
            coef += 64;
            a = s[0];
            b = s[1];
            c = s[2];
            d = s[3];
            t[0] = a;
            t += p;
            t[0] = b;
            t += p;
            t[0] = c;
            t += p;
            t[0] = d;
            t += p;
            a = s[4];
            b = s[5];
            c = s[6];
            d = s[7];
            t[0] = a;
            t += p;
            t[0] = b;
            t += p;
            t[0] = c;
            t += p;
            t[0] = d;
            src += 16;
        } else {
            for (j = 0; j < BLK_SIZE; j++) {
                u32 w;
                w = src[0];
                ((u32*)dst)[0] = clip[(w >> 24) + coef[0]] << 24 | clip[(w >> 16 & 0xFF) + coef[1]] << 16
                               | clip[(w >> 8 & 0xFF) + coef[2]] << 8 | clip[(w & 0xFF) + coef[3]];
                w = src[1];
                ((u32*)dst)[1] = clip[(w >> 24) + coef[4]] << 24 | clip[(w >> 16 & 0xFF) + coef[5]] << 16
                               | clip[(w >> 8 & 0xFF) + coef[6]] << 8 | clip[(w & 0xFF) + coef[7]];
                src += 2;
                coef += BLK_SIZE;
                dst += pitch;
            }
        }
        cbp <<= 1;
    }
}

/* Pixels n and n + 1 of both predictions */
#define BYTE(w, n)     ((w) >> (24 - (n) * 8) & 0xFF)
#define BI_GET2(n)                                                                \
    a0 = BYTE(w0, n);                                                             \
    b0 = BYTE(w1, n);                                                             \
    a1 = BYTE(w0, (n) + 1);                                                       \
    b1 = BYTE(w1, (n) + 1)
/* Average, rounded up */
#define BI_AVG(p, a, b)                                                           \
    p = (a) + 1;                                                                  \
    p += (b);                                                                     \
    p >>= 1
/* Collects the four pixels of a word in p2 */
#define BI_PACK01()                                                               \
    p0 = p0 << 24;                                                                \
    p1 = (p1 & 0xFF) << 16;                                                       \
    p1 |= p0
#define BI_PACK23()                                                               \
    p0 = (p0 & 0xFF) << 8;                                                        \
    p0 |= p1;                                                                     \
    p2 = p2 & 0xFF;                                                               \
    p2 |= p0

/* Like mpvumc_OneMakeMb, with the average of two predictions */
void mpvumc_BiMakeMb(MpvMcWork* work, MpvMcOi* oi, s32 cbp) {
    u32 w0;
    u8* clip;
    u32* src0;
    u32* src1;
    u8* dst;
    s16* coef;
    s32 pitch;
    MpvMcBlk* blk;
    s32 i;
    s32 j;

    coef = work->coef;
    src0 = (u32*)work->src;
    src1 = (u32*)work->src2;
    clip = work->clip;
    blk = oi->blk;
    for (i = 0; i < BLK_NUM; i++) {
        dst = blk->dst;
        pitch = blk->pitch;
        blk++;
        if (IS_ALIGNED(dst)) {
            if (cbp >= 0) {
                u32 w1;
                u32 p0;
                u32 p1;
                u32 p2;
                u32 a0;
                u32 b0;
                u32 a1;
                u32 b1;

                coef += 64;
                for (j = 0; j < BLK_SIZE; j++) {
                    w0 = src0[0];
                    w1 = src1[0];
                    mpv_Dcbz(dst);
                    BI_GET2(0);
                    BI_AVG(p0, a0, b0);
                    BI_AVG(p1, a1, b1);
                    BI_PACK01();
                    BI_GET2(2);
                    BI_AVG(p0, a0, b0);
                    BI_AVG(p2, a1, b1);
                    BI_PACK23();
                    ((u32*)dst)[0] = p2;
                    w0 = src0[1];
                    w1 = src1[1];
                    BI_GET2(0);
                    BI_AVG(p0, a0, b0);
                    BI_AVG(p1, a1, b1);
                    BI_PACK01();
                    BI_GET2(2);
                    BI_AVG(p0, a0, b0);
                    BI_AVG(p2, a1, b1);
                    BI_PACK23();
                    ((u32*)dst)[1] = p2;
                    src0 += 2;
                    src1 += 2;
                    dst += pitch;
                }
            } else {
                u32 w1;
                s32 c0;
                s32 c1;
                u32 p0;
                u32 p1;
                u32 p2;
                u32 a0;
                u32 b0;
                u32 a1;
                u32 b1;

                for (j = 0; j < BLK_SIZE; j++) {
                    w0 = src0[0];
                    w1 = src1[0];
                    mpv_Dcbz(dst);
                    BI_GET2(0);
                    c0 = coef[0];
                    c1 = coef[1];
                    BI_AVG(p0, a0, b0);
                    p0 = clip[p0 + c0];
                    BI_AVG(p1, a1, b1);
                    p1 = clip[p1 + c1];
                    BI_PACK01();
                    BI_GET2(2);
                    c0 = coef[2];
                    c1 = coef[3];
                    BI_AVG(p0, a0, b0);
                    p0 = clip[p0 + c0];
                    BI_AVG(p2, a1, b1);
                    p2 = clip[p2 + c1];
                    BI_PACK23();
                    ((u32*)dst)[0] = p2;
                    w0 = src0[1];
                    w1 = src1[1];
                    BI_GET2(0);
                    c0 = coef[4];
                    c1 = coef[5];
                    BI_AVG(p0, a0, b0);
                    p0 = clip[p0 + c0];
                    BI_AVG(p1, a1, b1);
                    p1 = clip[p1 + c1];
                    BI_PACK01();
                    BI_GET2(2);
                    c0 = coef[6];
                    c1 = coef[7];
                    BI_AVG(p0, a0, b0);
                    p0 = clip[p0 + c0];
                    BI_AVG(p2, a1, b1);
                    p2 = clip[p2 + c1];
                    BI_PACK23();
                    ((u32*)dst)[1] = p2;
                    src0 += 2;
                    src1 += 2;
                    coef += BLK_SIZE;
                    dst += pitch;
                }
            }
        } else {
            if (cbp >= 0) {
                u32 w1;
                u32 p0;
                u32 p1;
                u32 p2;
                u32 a0;
                u32 b0;
                u32 a1;
                u32 b1;

                coef += 64;
                for (j = 0; j < BLK_SIZE; j++) {
                    w0 = src0[0];
                    w1 = src1[0];
                    BI_GET2(0);
                    BI_AVG(p0, a0, b0);
                    BI_AVG(p1, a1, b1);
                    BI_PACK01();
                    BI_GET2(2);
                    BI_AVG(p0, a0, b0);
                    BI_AVG(p2, a1, b1);
                    BI_PACK23();
                    ((u32*)dst)[0] = p2;
                    w0 = src0[1];
                    w1 = src1[1];
                    BI_GET2(0);
                    BI_AVG(p0, a0, b0);
                    BI_AVG(p1, a1, b1);
                    BI_PACK01();
                    BI_GET2(2);
                    BI_AVG(p0, a0, b0);
                    BI_AVG(p2, a1, b1);
                    BI_PACK23();
                    ((u32*)dst)[1] = p2;
                    src0 += 2;
                    src1 += 2;
                    dst += pitch;
                }
            } else {
                u32 w1;
                s32 c0;
                s32 c1;
                u32 p0;
                u32 p1;
                u32 p2;
                u32 a0;
                u32 b0;
                u32 a1;
                u32 b1;

                for (j = 0; j < BLK_SIZE; j++) {
                    w0 = src0[0];
                    w1 = src1[0];
                    BI_GET2(0);
                    c0 = coef[0];
                    c1 = coef[1];
                    BI_AVG(p0, a0, b0);
                    p0 = clip[p0 + c0];
                    BI_AVG(p1, a1, b1);
                    p1 = clip[p1 + c1];
                    BI_PACK01();
                    BI_GET2(2);
                    c0 = coef[2];
                    c1 = coef[3];
                    BI_AVG(p0, a0, b0);
                    p0 = clip[p0 + c0];
                    BI_AVG(p2, a1, b1);
                    p2 = clip[p2 + c1];
                    BI_PACK23();
                    ((u32*)dst)[0] = p2;
                    w0 = src0[1];
                    w1 = src1[1];
                    BI_GET2(0);
                    c0 = coef[4];
                    c1 = coef[5];
                    BI_AVG(p0, a0, b0);
                    p0 = clip[p0 + c0];
                    BI_AVG(p1, a1, b1);
                    p1 = clip[p1 + c1];
                    BI_PACK01();
                    BI_GET2(2);
                    c0 = coef[6];
                    c1 = coef[7];
                    BI_AVG(p0, a0, b0);
                    p0 = clip[p0 + c0];
                    BI_AVG(p2, a1, b1);
                    p2 = clip[p2 + c1];
                    BI_PACK23();
                    ((u32*)dst)[1] = p2;
                    src0 += 2;
                    src1 += 2;
                    coef += BLK_SIZE;
                    dst += pitch;
                }
            }
        }
        cbp <<= 1;
    }
}

void MPVUMC_PpicSkipped(MpvHn* hn, s32 n) {
    s32 end = hn->mbIndex;
    s32 ofst[2];

    n--;
    hn->mbIndex -= n;
    hn->mbX -= n;
    while (hn->mbX < 0) {
        hn->mbX += hn->picAtr.mbWidth;
        hn->mbY--;
    }
    while (hn->mbIndex < end) {
        mpvumc_CalcOfst(hn->mbX * 8, hn->mbY * 8, &hn->para.plane[0], ofst);
        mpvumc_PpicSkipMb(ofst, &hn->para.plane[0], &hn->para.plane[1]);
        hn->mbX++;
        if (hn->mbX >= hn->picAtr.mbWidth) {
            hn->mbX = 0;
            hn->mbY++;
        }
        hn->mbIndex++;
    }
}

/* Two lines of a chroma block; p is the pitch in s64 */
#define COPY_C2(s, d, p)                                                          \
    a = (s)[0];                                                                   \
    b = (s)[p];                                                                   \
    (d)[0] = a;                                                                   \
    (d)[p] = b
#define COPY_C2_Z(s, d, p)                                                        \
    __dcbz(d, 0);                                                                 \
    a = (s)[0];                                                                   \
    __dcbz(d, (p) * 8);                                                           \
    b = (s)[p];                                                                   \
    (d)[0] = a;                                                                   \
    (d)[p] = b
/* One line of the luma block */
#define COPY_Y(s, d)                                                              \
    a = (s)[0];                                                                   \
    b = (s)[1];                                                                   \
    (d)[0] = a;                                                                   \
    (d)[1] = b
#define COPY_Y_Z(s, d)                                                            \
    __dcbz(d, 0);                                                                 \
    COPY_Y(s, d)

/* Copies a macroblock without a change. */
void mpvumc_PpicSkipMb(s32* ofst, SfdYccPlane* src, SfdYccPlane* dst) {
    s32 p;
    s64* s;
    s64* d;
    s64 a;
    s64 b;

    p = dst->cpitch / 8;
    if (IS_ALIGNED(ofst[0])) {
        s = (s64*)(src->cb + ofst[0]);
        d = (s64*)(dst->cb + ofst[0]);
        COPY_C2_Z(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2_Z(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2_Z(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2_Z(s, d, p);
        s = (s64*)(src->cr + ofst[0]);
        d = (s64*)(dst->cr + ofst[0]);
        COPY_C2_Z(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2_Z(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2_Z(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2_Z(s, d, p);
    } else {
        s = (s64*)(src->cb + ofst[0]);
        d = (s64*)(dst->cb + ofst[0]);
        COPY_C2(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2(s, d, p);
        s = (s64*)(src->cr + ofst[0]);
        d = (s64*)(dst->cr + ofst[0]);
        COPY_C2(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2(s, d, p);
        s += p * 2;
        d += p * 2;
        COPY_C2(s, d, p);
    }

    p = dst->ypitch / 8;
    if (IS_ALIGNED(ofst[1])) {
        s = (s64*)(src->y + ofst[1]);
        d = (s64*)(dst->y + ofst[1]);
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
        s += p;
        d += p;
        COPY_Y_Z(s, d);
    } else {
        s = (s64*)(src->y + ofst[1]);
        d = (s64*)(dst->y + ofst[1]);
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
        s += p;
        d += p;
        COPY_Y(s, d);
    }
}

void MPVUMC_BpicSkipped(MpvHn* hn, s32 n) {
    s32 end = hn->mbIndex;
    void (*func)(MpvHn*) = hn->mcFunc[MPV_MC_LAST];

    hn->cbp = 0;
    n--;
    hn->mbIndex -= n;
    hn->mbX -= n;
    while (hn->mbX < 0) {
        hn->mbX += hn->picAtr.mbWidth;
        hn->mbY--;
    }
    while (hn->mbIndex < end) {
        func(hn);
        hn->mbX++;
        if (hn->mbX >= hn->picAtr.mbWidth) {
            hn->mbX = 0;
            hn->mbY++;
        }
        hn->mbIndex++;
    }
}

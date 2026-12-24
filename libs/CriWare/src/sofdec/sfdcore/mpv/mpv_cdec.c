// CriWare Sofdec MPEG video decoder: the coefficients of a macroblock
// (mpv_cdec.c).

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"
#include "libs/CriWare/src/sofdec/sfdcore/dct/dct.h"

s32 mpvcdec_IntraBlocksInt1(MpvHn* self);
s32 mpvcdec_NintraBlocksInt1(MpvHn* self);
void mpvcdec_DctErrFunc(void* obj, s32 err);

/* Decoders for intra and for other macroblocks */
const MpvBlksFn mpvcdec_funcs_int1[2] = {
    mpvcdec_IntraBlocksInt1,
    mpvcdec_NintraBlocksInt1,
};

MpvTblWork* mpvcdec_ixa = NULL;
const MpvBlksFn* mpvcdec_funcs_idct[3] = {0};

void MPVCDEC_Init(MpvTblWork* work) {
    mpvcdec_ixa = work;
    DCT_SetErrFunc(mpvcdec_DctErrFunc, NULL);
    DCT_IsrInit();
    DCT_IsrInitScaleTbl(work->scaleTbl);
    mpvcdec_funcs_idct[2] = mpvcdec_funcs_int1;
}

/* name-guess: errors of the DCT library */
void mpvcdec_DctErrFunc(void* obj, s32 err) { MPVERR_SetCode(NULL, err); }

void MPVCDEC_StartFrame(MpvHn* hn) {
    hn->idctFunc = DCT_IsrTrans;
    hn->scaleTbl = mpvcdec_ixa->scaleTbl;
    hn->intraBlksFunc = mpvcdec_funcs_idct[2][0];
    hn->nintraBlksFunc = mpvcdec_funcs_idct[2][1];
}

/* Intra macroblock: all six blocks are there */
s32 mpvcdec_IntraBlocksInt1(MpvHn* self) {
    MpvHn* dec = self;
    u64* z = (u64*)dec->intraWork;
    u32 h, r2, r3, r4, r5, r6;

    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;
    *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0; *z++ = 0;

    {
    MpvBlk* blk = &dec->blk;
    blk->quant = dec->quantScale;
    blk->qm = dec->iqm;
    blk->isInter = 0;
    blk->dcSizTbl = dec->dcSizTblY;
    blk->dcPred = &dec->dcPred[0];

    blk->coef = dec->blkCoef[0];
    h = dec->intraBlkFunc(dec, blk);

    blk->coef = dec->blkCoef[1];
    r2 = dec->intraBlkFunc(dec, blk);

    blk->coef = dec->blkCoef[2];
    r3 = dec->intraBlkFunc(dec, blk);

    blk->coef = dec->blkCoef[3];
    r4 = dec->intraBlkFunc(dec, blk);

    blk->dcSizTbl = dec->dcSizTblC;
    blk->dcPred = &dec->dcPred[1];
    blk->coef = dec->blkCoef[4];
    r5 = dec->intraBlkFunc(dec, blk);

    blk->dcPred = &dec->dcPred[2];
    blk->coef = dec->blkCoef[5];
    r6 = dec->intraBlkFunc(dec, blk);

    dec->idctFunc(dec->blkCoef[0], h);
    dec->idctFunc(dec->blkCoef[1], r2);
    dec->idctFunc(dec->blkCoef[2], r3);
    dec->idctFunc(dec->blkCoef[3], r4);
    dec->idctFunc(dec->blkCoef[4], r5);
    dec->idctFunc(dec->blkCoef[5], r6);
    }

    return 0;
}

s32 mpvcdec_NintraBlocksInt1(MpvHn* self) {
    MpvHn* dec = self;
    MpvBlk* blk = &dec->blk;
    u32 results[6];
    s32 r, i;

    blk->quant = dec->quantScale;
    blk->qm = dec->niqm;
    blk->isInter = 1;
    r = (s32)(dec->cbp << 2);

    for (i = 0; i < 6; i++) {
        if (r < 0) {
            blk->coef = dec->blkCoef[i];
            results[i] = dec->nintraBlkFunc(dec, blk);
        }
        r <<= 1;
    }

    r = (s32)(dec->cbp << 2);
    if (r < 0) dec->idctFunc(dec->blkCoef[0], results[0]);
    r <<= 1;
    if (r < 0) dec->idctFunc(dec->blkCoef[1], results[1]);
    r <<= 1;
    if (r < 0) dec->idctFunc(dec->blkCoef[2], results[2]);
    r <<= 1;
    if (r < 0) dec->idctFunc(dec->blkCoef[3], results[3]);
    r <<= 1;
    if (r < 0) dec->idctFunc(dec->blkCoef[4], results[4]);
    r <<= 1;
    if (r < 0) dec->idctFunc(dec->blkCoef[5], results[5]);

    return 0;
}

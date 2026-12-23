// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/mpv/mpv_cdec
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"
#include <string.h>

/* dct_isr.c, mpv_err.c */
extern void DCT_IsrInit(void);
extern void DCT_IsrInitScaleTbl(void* tbl);
extern void DCT_IsrTrans(void* self, s32 val);
extern void fn_803BDF3C(void (*func)(void), s32 b);

s32 mpvcdec_IntraBlocksInt1(MpvHn* self);
s32 mpvcdec_NintraBlocksInt1(MpvHn* self);
void fn_803A7770(void);

/* Decoders for intra and for other macroblocks */
const MpvBlksFn mpvcdec_funcs_int1[2] = {
    mpvcdec_IntraBlocksInt1,
    mpvcdec_NintraBlocksInt1,
};

u8* mpvcdec_ixa = NULL;
const MpvBlksFn* mpvcdec_funcs_idct[3] = {0};

void MPVCDEC_Init(u8* work) {
    mpvcdec_ixa = work;
    fn_803BDF3C(fn_803A7770, 0);
    DCT_IsrInit();
    DCT_IsrInitScaleTbl(work + 0x1160);
    mpvcdec_funcs_idct[2] = mpvcdec_funcs_int1;
}

void fn_803A7770(void) { MPVERR_SetCode(0); }

void MPVCDEC_StartFrame(MpvHn* hn) {
    hn->dctTransFn = DCT_IsrTrans;
    hn->dctBlockBase = (u32)(mpvcdec_ixa + 0x1160);
    hn->intraBlksFunc = mpvcdec_funcs_idct[2][0];
    hn->nintraBlksFunc = mpvcdec_funcs_idct[2][1];
}

/* Process intra blocks (non-zeroing flavour).  The block descriptor is the
 * handle's real MpvHn::intraBlk member; MpvHn::plane[] holds the referenced
 * block pointers for the 6 MPEG macroblock types.
 */
s32 mpvcdec_IntraBlocksInt1(MpvHn* self) {
    MpvHn *dec = self;
    u64 *z = (u64 *)dec->intraWork;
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

    /* Per-decode block descriptor at handle+0x9c4 */
    {
    MpvIntraBlock *blk = &dec->intraBlk;
    blk->quant = dec->quantScale;
    blk->work = (u32)dec->iqm;
    blk->flag = 0;
    blk->dcSizTbl = dec->dcSizTblY;
    blk->src = (u32)&dec->dcPred[0];

    blk->ref = (u32)dec->plane[0];
    h = dec->intraFn(dec, blk);

    blk->ref = (u32)dec->plane[1];
    r2 = dec->intraFn(dec, blk);

    blk->ref = (u32)dec->plane[2];
    r3 = dec->intraFn(dec, blk);

    blk->ref = (u32)dec->plane[3];
    r4 = dec->intraFn(dec, blk);

    blk->dcSizTbl = dec->dcSizTblC;
    blk->src = (u32)&dec->dcPred[1];
    blk->ref = (u32)dec->plane[4];
    r5 = dec->intraFn(dec, blk);

    blk->src = (u32)&dec->dcPred[2];
    blk->ref = (u32)dec->plane[5];
    r6 = dec->intraFn(dec, blk);

    dec->dctTransFn(dec->plane[0], h);
    dec->dctTransFn(dec->plane[1], r2);
    dec->dctTransFn(dec->plane[2], r3);
    dec->dctTransFn(dec->plane[3], r4);
    dec->dctTransFn(dec->plane[4], r5);
    dec->dctTransFn(dec->plane[5], r6);
    }

    return 0;
}

s32 mpvcdec_NintraBlocksInt1(MpvHn* self) {
    MpvHn *dec = self;
    MpvIntraBlock *blk = &dec->intraBlk;
    u32 results[6];
    s32 r, i;

    blk->quant = dec->quantScale;
    blk->work = (u32)dec->niqm;
    blk->flag = 1;
    r = (s32)(dec->cbp << 2);

    for (i = 0; i < 6; i++) {
        if (r < 0) {
            blk->ref = (u32)dec->plane[i];
            results[i] = dec->nintraFn(dec, blk);
        }
        r <<= 1;
    }

    r = (s32)(dec->cbp << 2);
    if (r < 0) dec->dctTransFn(dec->plane[0], results[0]);
    r <<= 1;
    if (r < 0) dec->dctTransFn(dec->plane[1], results[1]);
    r <<= 1;
    if (r < 0) dec->dctTransFn(dec->plane[2], results[2]);
    r <<= 1;
    if (r < 0) dec->dctTransFn(dec->plane[3], results[3]);
    r <<= 1;
    if (r < 0) dec->dctTransFn(dec->plane[4], results[4]);
    r <<= 1;
    if (r < 0) dec->dctTransFn(dec->plane[5], results[5]);

    return 0;
}

// CriWare Sofdec MPEG video decoder: the coefficients of a block (mpvabdec.c).

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

const MpvBlkFn* mpvabdec_funcs_idct[3]; /* one entry per inverse DCT, only [2] is used */
s32 mpvabdec_IntraBlock_Isr(MpvHn* hn, MpvBlk* blk);
s32 mpvabdec_IntraBlockDc11_Isr(MpvHn* hn, MpvBlk* blk);
s32 mpvabdec_NintraBlock_Isr(MpvHn* hn, MpvBlk* blk);

/* Block decoders for the integer inverse DCT */
const MpvBlkFn mpvabdec_funcs_isr[4] = {
    mpvabdec_IntraBlock_Isr,
    mpvabdec_IntraBlockDc11_Isr,
    mpvabdec_NintraBlock_Isr,
    NULL,
};

void MPVABDEC_Init(void) {
    mpvabdec_funcs_idct[2] = mpvabdec_funcs_isr;
}

/* Drops N bits of the bit buffer and refills it */
#define MPVABDEC_SKIP_BITS(N) \
    bc += (N); \
    if (bc >= 0x20) { \
        bc -= 0x20; \
        hi = lo << bc; \
        lo = *ptr++; \
    } else { \
        hi <<= (N); \
    }

/* Dequantised coefficient of a short code, SIGN is - or nothing */
#define MPVABDEC_PUT_SHORT_CODE(ZIGZAG, LEVEL, SIGN) { \
        s32 c = (s8)(ZIGZAG); \
        blk->last = c; \
        s32 s = ((MPVABDEC_FACTOR(LEVEL) * (s32)blk->quant) * (s32)blk->qm[c]) >> 4; \
        s = SIGN((s - 1) | 1); \
        blk->coef[c] = (s16)((s * (s32)hn->scaleTbl[c] + 0x400) >> 11); \
    }

/* Run, level and sign from an entry of a code table; the sign is the bit behind the code */
#define MPVABDEC_SET_RUN_LEVEL(CODE) \
    blk->run = (CODE) & 0xFF; \
    blk->level = (s8)((CODE) >> 8); \
    blk->sign = bits & 1

/* Run/level tail shared by every escape and table-driven AC case:
 * advance the zigzag position by run+1, then dequantise level into block[]
 * (ISO 11172-2 2.4.4: intra uses 2*level*q, non-intra (2*level+1)*q,
 * both followed by oddification). */
#define MPVABDEC_PUT_COEF() \
    s32 run = blk->run; \
    p += run + 1; \
    s32 c = (s8)*p; \
    blk->last = c; \
    s32 lev = MPVABDEC_FACTOR(blk->level); \
    s32 s = ((s32)blk->qm[c] * (lev * (s32)blk->quant)) >> 4; \
    s = (s - 1) | 1; \
    if (blk->sign != 0) s = -s; \
    blk->coef[c] = (s16)((s * (s32)hn->scaleTbl[c] + 0x400) >> 11)

/* Twice the level of a coefficient, for intra blocks */
#define MPVABDEC_FACTOR(LEVEL) (2 * (LEVEL))

s32 mpvabdec_IntraBlock_Isr(MpvHn* hn, MpvBlk* blk) {
    s32 *sum;
    u32 hi;
    u32 lo;
    s32 bc;
    u32 *ptr;
    u32 t;
    u8 v;
    u32 size;
    u32 low;
    s32 dc;
    u32 one;
    u8* p;
    s16 *masktbl;
    u32 code;
    hi = hn->bitsHi;
    lo = hn->bitsLo;
    bc = hn->bitCnt;
    ptr = hn->bitPtr;
    t = hi >> 16;
    if (bc > 0x10) t |= lo >> (0x30 - bc);
    v = blk->dcSizTbl[t >> 9];
    size = (u32)v >> 4;
    low = v & 0xF;
    dc = size;
    if (size != 0) {
        masktbl = hn->bitMsk;
        t &= masktbl[low];
        low += size;
        t >>= 16 - low;
        one = 1u << (size - 1);
        if ((t & one) == 0) t += 1 - (one << 1);
        dc = (s32)(t << 3);
    }
    MPVABDEC_SKIP_BITS(low);
    sum = blk->dcPred;
    dc += *sum;
    *sum = dc;
    blk->coef[0] = (s16)(dc << 3);
    blk->first = 0;
    blk->last = 0;
    p = (u8*)hn->zigzag;

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpvabdec_ac.h"
}

s32 mpvabdec_IntraBlockDc11_Isr(MpvHn* hn, MpvBlk* blk) {
    s32 *sum;
    u32 code;
    u32 hi = hn->bitsHi;
    u32 lo = hn->bitsLo;
    s32 bc = hn->bitCnt;
    u32 *ptr = hn->bitPtr;
    u32 bits = hi;
    if (bc != 0) bits |= lo >> (32 - bc);
    u8 v = blk->dcSizTbl[bits >> 22];
    u32 size = (u32)v >> 4;
    u32 low = v & 0xF;
    s32 dc = size;
    if (size != 0) {
        bits <<= low;
        low += size;
        bits = (s32)bits >> 1;
        bits ^= 0x80000000u;
        dc = (s32)((bits >> 31) + ((s32)bits >> (31 - size)));
    }
    MPVABDEC_SKIP_BITS(low);
    sum = blk->dcPred;
    dc += *sum;
    *sum = dc;
    blk->coef[0] = (s16)(dc << 3);
    blk->first = 0;
    blk->last = 0;
    u8* p = (u8*)hn->zigzag;

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpvabdec_ac.h"
}

#undef MPVABDEC_FACTOR

/* ... and for the others */
#define MPVABDEC_FACTOR(LEVEL) (2 * (LEVEL) + 1)

s32 mpvabdec_NintraBlock_Isr(MpvHn* hn, MpvBlk* blk) {
    u8* p;
    u32 hi;
    u32 lo;
    s32 bc;
    u32 *ptr;
    u32 bits;
    u32 code;
    u32 v;
    u32 t;
    u32 *b0 = (u32 *)blk->coef;
    b0[1] = 0; b0[0] = 0; b0[3] = 0; b0[2] = 0;
    b0[5] = 0; b0[4] = 0; b0[7] = 0; b0[6] = 0;
    b0[9] = 0; b0[8] = 0; b0[11] = 0; b0[10] = 0;
    b0[13] = 0; b0[12] = 0; b0[15] = 0; b0[14] = 0;
    b0[17] = 0; b0[16] = 0; b0[19] = 0; b0[18] = 0;
    b0[21] = 0; b0[20] = 0; b0[23] = 0; b0[22] = 0;
    b0[25] = 0; b0[24] = 0; b0[27] = 0; b0[26] = 0;
    b0[29] = 0; b0[28] = 0; b0[31] = 0; b0[30] = 0;
    bc = hn->bitCnt;
    hi = hn->bitsHi;
    lo = hn->bitsLo;
    ptr = hn->bitPtr;
    bits = hi;
    if (bc != 0) bits |= lo >> (32 - bc);

    if ((s32)bits < 0) {
        blk->sign = (bits >> 30) & 1;
        blk->level = 1;
        blk->run = 0;
        blk->codeLen = 2;
    } else {
        bits <<= 1;
        v = bits >> 24;
        switch (v) {
        default: {
            code = hn->runLevel8[(v << 1) >> 2];
            blk->run = code & 0xFF;
            if (blk->run != 0x40) {
                blk->codeLen = code >> 16;
                blk->level = (s8)(code >> 8);
                bits >>= 0x21 - (s32)blk->codeLen;
                blk->sign = bits & 1;
            } else {
                s32 v = (s32)((bits >> 11) & 0xFFFF) >> 2;
                blk->run = (s8)((v >> 8) & 0xFFFFFF);
                blk->codeLen = 0x14;
                v = (s8)((bits >> 13) & 0xFF);
                if ((v & 0x7F) == 0) {
                    blk->codeLen = 0x1C;
                    v = (v << 1) | (s32)((bits >> 5) & 0xFF);
                }
                if (v < 0) {
                    blk->sign = 1;
                    v = -v;
                } else {
                    blk->sign = 0;
                }
                blk->level = v;
            }
            goto first_done; /* these codes have set run, level and sign */
        }
        case 4: case 5: case 6: case 7:
            blk->codeLen = 0x0B;
            bits >>= 22;
            t = hn->runLevel4[bits >> 1];
            break;
        case 2: case 3:
            blk->codeLen = 0x0D;
            bits >>= 20;
            t = hn->runLevel2[bits >> 1];
            break;
        case 1:
            blk->codeLen = 0x0E;
            bits >>= 19;
            t = hn->runLevel1[bits >> 1];
            break;
        case 0:
            bits <<= 8;
            if ((s32)bits < 0) {
                blk->codeLen = 0x0F;
                bits = (bits >> 26) & 0x1F;
                t = hn->runLevel0a[bits >> 1];
                break;
            }
            bits <<= 1;
            if ((s32)bits < 0) {
                blk->codeLen = 0x10;
                bits = (bits >> 26) & 0x1F;
                t = hn->runLevel0b[bits >> 1];
                break;
            }
            blk->codeLen = 0x11;
            bits = (bits >> 25) & 0x1F;
            t = hn->runLevel0c[bits >> 1];
            break;
        }
        MPVABDEC_SET_RUN_LEVEL(t);
    first_done:;
    }
    MPVABDEC_SKIP_BITS(blk->codeLen);
    p = (u8*)hn->zigzag + blk->run;
    s32 c = (s8)*p;
    blk->first = c;
    blk->last = c;
    s32 lev = MPVABDEC_FACTOR(blk->level);
    s32 s = ((s32)blk->qm[c] * (lev * (s32)blk->quant)) >> 4;
    s = (s - 1) | 1;
    if (blk->sign != 0) s = -s;
    blk->coef[c] = (s16)((s * (s32)hn->scaleTbl[c] + 0x400) >> 11);

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpvabdec_ac.h"
}

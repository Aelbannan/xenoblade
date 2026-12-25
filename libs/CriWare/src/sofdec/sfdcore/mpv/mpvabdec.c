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

/* Dequantised coefficient of a short code: MUL is 2*level for intra blocks and 2*level+1 for the others, SIGN is - or nothing */
#define MPVABDEC_PUT_SHORT_CODE(ZIGZAG, MUL, SIGN) { \
        s32 c = (s8)(ZIGZAG); \
        blk->last = c; \
        s32 s = (((MUL) * (s32)blk->quant) * (s32)blk->qm[c]) >> 4; \
        s = SIGN((s - 1) | 1); \
        blk->coef[c] = (s16)((s * (s32)hn->scaleTbl[c] + 0x400) >> 11); \
    }

/* 6-bit run + 8/16-bit level escape (ISO 11172-2 escape code). A level byte
 * of 0x00/0x80 extends to a 16-bit level, growing the code to 28 bits. */
#define MPVABDEC_DECODE_ESCAPE() \
    s32 v = (s32)((bits >> 11) & 0xFFFF) >> 2; \
    blk->run = (s8)((v >> 8) & 0xFFFFFF); \
    v = (s8)((bits >> 13) & 0xFF); \
    if ((v & 0x7F) == 0) { \
        blk->codeLen = 0x1C; \
        v = (v << 1) | (s32)((bits >> 5) & 0xFF); \
    } \
    if (v < 0) { \
        blk->sign = 1; \
        v = -v; \
    } else { \
        blk->sign = 0; \
    } \
    blk->level = v

/* Run, level and sign from an entry of a code table; the sign is the bit behind the code */
#define MPVABDEC_SET_RUN_LEVEL(CODE) \
    blk->run = (CODE) & 0xFF; \
    blk->level = (s8)((CODE) >> 8); \
    blk->sign = bits & 1

/* Run/level tail shared by every escape and table-driven AC case:
 * advance the zigzag position by run+1, then dequantise level into block[]
 * (ISO 11172-2 2.4.4: intra uses 2*level*q, non-intra (2*level+1)*q,
 * both followed by oddification). */
#define MPVABDEC_PUT_COEF(LEV) \
    s32 run = blk->run; \
    p += run + 1; \
    s32 c = (s8)*p; \
    blk->last = c; \
    s32 lev = (LEV); \
    s32 s = ((s32)blk->qm[c] * (lev * (s32)blk->quant)) >> 4; \
    s = (s - 1) | 1; \
    if (blk->sign != 0) s = -s; \
    blk->coef[c] = (s16)((s * (s32)hn->scaleTbl[c] + 0x400) >> 11)

#define MPVABDEC_PUT_INTRA_COEF()  MPVABDEC_PUT_COEF(2 * blk->level)
#define MPVABDEC_PUT_NINTRA_COEF() MPVABDEC_PUT_COEF(2 * blk->level + 1)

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

    for (;;) {
        u32 bits = hi;
        if (bc != 0) bits |= lo >> (32 - bc);
        u32 idx = bits >> 24;
        switch (idx) {
        default:
            break;
        case 252: case 253: case 255: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 248: case 249: case 251: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 238: case 239: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 236: case 237: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 235: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 234: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 233: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 232: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 224: case 225: case 226: case 227: case 228: case 229: case 230: case 231: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(3);
            continue;
        }
        case 220: case 221: case 223: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 216: case 217: case 219: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 206: case 207: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 204: case 205: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 203: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 202: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 201: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 200: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 192: case 193: case 194: case 195: case 196: case 197: case 198: case 199: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(3);
            continue;
        }
        case 126: case 127: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 124: case 125: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 119: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 118: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 112: case 113: case 114: case 115: case 116: case 117: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(4);
            continue;
        }
        case 110: case 111: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 108: case 109: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 103: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 102: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 96: case 97: case 98: case 99: case 100: case 101: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(4);
            continue;
        }
        case 95: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 94: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 88: case 89: case 90: case 91: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 87: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 86: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 80: case 81: case 82: case 83: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 79: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 4, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 78: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 4, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 72: case 73: case 74: case 75: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 71: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 4, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 70: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 4, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 64: case 65: case 66: case 67: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 60: case 61: case 63: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 56: case 57: case 59: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 52: case 53: case 55: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 48: case 49: case 51: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 44: case 45: case 47: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 6, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 40: case 41: case 43: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 6, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 32: case 33: case 34: case 35: case 36: case 37: case 38: case 39: {
            bits <<= 1;
            u32 t = hn->runLevel8[(bits >> 25) & 0x7F];
            blk->run = t & 0xFF;
            if (blk->run != 0x40) {
                blk->codeLen = t >> 16;
                blk->level = (s8)(t >> 8);
                bits >>= 0x21 - (s32)blk->codeLen;
                blk->sign = bits & 1;
            } else {
                blk->codeLen = 0x14;
                MPVABDEC_DECODE_ESCAPE();
            }
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_INTRA_COEF();
            continue;
        }
        case 30: case 31: {
            p += 6;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 28: case 29: {
            p += 6;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 26: case 27: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 24: case 25: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 22: case 23: {
            p += 7;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 20: case 21: {
            p += 7;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 18: case 19: {
            p += 8;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 16: case 17: {
            p += 8;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 15: {
            p += 9;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 14: {
            p += 9;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 13: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 8, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 12: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 8, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 11: {
            p += 10;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 10: {
            p += 10;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 9: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 8: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 4: case 5: case 6: case 7: {
            bits <<= 1;
            blk->codeLen = 0x14;
            MPVABDEC_DECODE_ESCAPE();
            MPVABDEC_PUT_INTRA_COEF();
            MPVABDEC_SKIP_BITS(blk->codeLen);
            continue;
        }
        case 2: case 3: {
            blk->codeLen = 0x0B;
            bits <<= 1;
            bits >>= 22;
            u32 t = hn->runLevel4[bits >> 1];
            MPVABDEC_SET_RUN_LEVEL(t);
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_INTRA_COEF();
            continue;
        }
        case 1: {
            blk->codeLen = 0x0D;
            bits <<= 1;
            bits >>= 20;
            u32 t = hn->runLevel2[bits >> 1];
            MPVABDEC_SET_RUN_LEVEL(t);
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_INTRA_COEF();
            continue;
        }
        case 0: {
            bits <<= 1;
            u32 t;
            if ((bits >> 24) != 0) {
                blk->codeLen = 0x0E;
                bits >>= 19;
                t = hn->runLevel1[bits >> 1];
            } else {
                bits <<= 8;
                if ((s32)bits < 0) {
                    blk->codeLen = 0x0F;
                    bits = (bits >> 26) & 0x1F;
                    t = hn->runLevel0a[bits >> 1];
                } else {
                    bits <<= 1;
                    if ((s32)bits < 0) {
                        blk->codeLen = 0x10;
                        bits = (bits >> 26) & 0x1F;
                        t = hn->runLevel0b[bits >> 1];
                    } else {
                        blk->codeLen = 0x11;
                        bits = (bits >> 25) & 0x1F;
                        t = hn->runLevel0c[bits >> 1];
                    }
                }
            }
            MPVABDEC_SET_RUN_LEVEL(t);
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_INTRA_COEF();
            continue;
        }
        case 254: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 250: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 240: case 241: case 242: case 243: case 244: case 245: case 246: case 247: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(5);
            break;
        }
        case 222: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 218: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 208: case 209: case 210: case 211: case 212: case 213: case 214: case 215: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(5);
            break;
        }
        case 128: case 129: case 130: case 131: case 132: case 133: case 134: case 135: case 136: case 137: case 138: case 139: case 140: case 141: case 142: case 143: case 144: case 145: case 146: case 147: case 148: case 149: case 150: case 151: case 152: case 153: case 154: case 155: case 156: case 157: case 158: case 159: case 160: case 161: case 162: case 163: case 164: case 165: case 166: case 167: case 168: case 169: case 170: case 171: case 172: case 173: case 174: case 175: case 176: case 177: case 178: case 179: case 180: case 181: case 182: case 183: case 184: case 185: case 186: case 187: case 188: case 189: case 190: case 191: {
            MPVABDEC_SKIP_BITS(2);
            break;
        }
        case 120: case 121: case 122: case 123: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            break;
        }
        case 104: case 105: case 106: case 107: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            break;
        }
        case 92: case 93: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 84: case 85: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 76: case 77: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 68: case 69: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 62: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 58: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 54: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 50: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 46: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 6, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 42: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 6, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        }
        break;
    }

    s32 last = blk->last;
    if (last != blk->first) last = -last;
    blk->last = last;
    hn->bitsHi = hi;
    hn->bitsLo = lo;
    hn->bitCnt = bc;
    hn->bitPtr = ptr;
    return blk->last;
}

s32 mpvabdec_IntraBlockDc11_Isr(MpvHn* hn, MpvBlk* blk) {
    s32 *sum;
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

    for (;;) {
        u32 bits = hi;
        if (bc != 0) bits |= lo >> (32 - bc);
        u32 idx = bits >> 24;
        switch (idx) {
        default:
            break;
        case 252: case 253: case 255: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 248: case 249: case 251: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 238: case 239: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 236: case 237: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 235: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 234: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 233: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 232: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 224: case 225: case 226: case 227: case 228: case 229: case 230: case 231: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(3);
            continue;
        }
        case 220: case 221: case 223: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 216: case 217: case 219: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 206: case 207: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 204: case 205: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 203: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 202: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 201: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 200: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 192: case 193: case 194: case 195: case 196: case 197: case 198: case 199: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(3);
            continue;
        }
        case 126: case 127: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 124: case 125: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 119: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 118: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 112: case 113: case 114: case 115: case 116: case 117: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(4);
            continue;
        }
        case 110: case 111: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 108: case 109: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 103: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 102: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 96: case 97: case 98: case 99: case 100: case 101: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(4);
            continue;
        }
        case 95: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 94: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 2, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 88: case 89: case 90: case 91: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 87: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 86: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 2, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 80: case 81: case 82: case 83: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 79: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 4, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 78: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 4, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 72: case 73: case 74: case 75: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 71: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 4, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 70: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 4, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 64: case 65: case 66: case 67: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 60: case 61: case 63: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 56: case 57: case 59: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 52: case 53: case 55: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 48: case 49: case 51: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 44: case 45: case 47: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 6, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 40: case 41: case 43: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 6, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 32: case 33: case 34: case 35: case 36: case 37: case 38: case 39: {
            bits <<= 1;
            u32 t = hn->runLevel8[(bits >> 25) & 0x7F];
            blk->run = t & 0xFF;
            if (blk->run != 0x40) {
                blk->codeLen = t >> 16;
                blk->level = (s8)(t >> 8);
                bits >>= 0x21 - (s32)blk->codeLen;
                blk->sign = bits & 1;
            } else {
                blk->codeLen = 0x14;
                MPVABDEC_DECODE_ESCAPE();
            }
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_INTRA_COEF();
            continue;
        }
        case 30: case 31: {
            p += 6;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 28: case 29: {
            p += 6;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 26: case 27: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 24: case 25: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 22: case 23: {
            p += 7;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 20: case 21: {
            p += 7;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 18: case 19: {
            p += 8;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 16: case 17: {
            p += 8;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 15: {
            p += 9;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 14: {
            p += 9;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 13: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 8, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 12: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 8, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 11: {
            p += 10;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 10: {
            p += 10;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 9: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 8: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 4: case 5: case 6: case 7: {
            bits <<= 1;
            blk->codeLen = 0x14;
            MPVABDEC_DECODE_ESCAPE();
            MPVABDEC_PUT_INTRA_COEF();
            MPVABDEC_SKIP_BITS(blk->codeLen);
            continue;
        }
        case 2: case 3: {
            blk->codeLen = 0x0B;
            bits <<= 1;
            bits >>= 22;
            u32 t = hn->runLevel4[bits >> 1];
            MPVABDEC_SET_RUN_LEVEL(t);
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_INTRA_COEF();
            continue;
        }
        case 1: {
            blk->codeLen = 0x0D;
            bits <<= 1;
            bits >>= 20;
            u32 t = hn->runLevel2[bits >> 1];
            MPVABDEC_SET_RUN_LEVEL(t);
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_INTRA_COEF();
            continue;
        }
        case 0: {
            bits <<= 1;
            u32 t;
            if ((bits >> 24) != 0) {
                blk->codeLen = 0x0E;
                bits >>= 19;
                t = hn->runLevel1[bits >> 1];
            } else {
                bits <<= 8;
                if ((s32)bits < 0) {
                    blk->codeLen = 0x0F;
                    bits = (bits >> 26) & 0x1F;
                    t = hn->runLevel0a[bits >> 1];
                } else {
                    bits <<= 1;
                    if ((s32)bits < 0) {
                        blk->codeLen = 0x10;
                        bits = (bits >> 26) & 0x1F;
                        t = hn->runLevel0b[bits >> 1];
                    } else {
                        blk->codeLen = 0x11;
                        bits = (bits >> 25) & 0x1F;
                        t = hn->runLevel0c[bits >> 1];
                    }
                }
            }
            MPVABDEC_SET_RUN_LEVEL(t);
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_INTRA_COEF();
            continue;
        }
        case 254: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 250: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 240: case 241: case 242: case 243: case 244: case 245: case 246: case 247: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(5);
            break;
        }
        case 222: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 218: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 2, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 208: case 209: case 210: case 211: case 212: case 213: case 214: case 215: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(5);
            break;
        }
        case 128: case 129: case 130: case 131: case 132: case 133: case 134: case 135: case 136: case 137: case 138: case 139: case 140: case 141: case 142: case 143: case 144: case 145: case 146: case 147: case 148: case 149: case 150: case 151: case 152: case 153: case 154: case 155: case 156: case 157: case 158: case 159: case 160: case 161: case 162: case 163: case 164: case 165: case 166: case 167: case 168: case 169: case 170: case 171: case 172: case 173: case 174: case 175: case 176: case 177: case 178: case 179: case 180: case 181: case 182: case 183: case 184: case 185: case 186: case 187: case 188: case 189: case 190: case 191: {
            MPVABDEC_SKIP_BITS(2);
            break;
        }
        case 120: case 121: case 122: case 123: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(6);
            break;
        }
        case 104: case 105: case 106: case 107: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(6);
            break;
        }
        case 92: case 93: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 84: case 85: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 76: case 77: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, -);
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 68: case 69: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 4, );
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 62: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 58: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 54: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 50: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 2, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 46: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 6, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 42: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 6, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        }
        break;
    }

    s32 last = blk->last;
    if (last != blk->first) last = -last;
    blk->last = last;
    hn->bitsHi = hi;
    hn->bitsLo = lo;
    hn->bitCnt = bc;
    hn->bitPtr = ptr;
    return blk->last;
}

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
    s32 lev = 2 * blk->level + 1;
    s32 s = ((s32)blk->qm[c] * (lev * (s32)blk->quant)) >> 4;
    s = (s - 1) | 1;
    if (blk->sign != 0) s = -s;
    blk->coef[c] = (s16)((s * (s32)hn->scaleTbl[c] + 0x400) >> 11);

    for (;;) {
        u32 bits = hi;
        if (bc != 0) bits |= lo >> (32 - bc);
        u32 idx = bits >> 24;
        switch (idx) {
        default:
            break;
        case 252: case 253: case 255: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 248: case 249: case 251: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 238: case 239: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 236: case 237: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 235: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 234: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 233: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 232: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 224: case 225: case 226: case 227: case 228: case 229: case 230: case 231: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(3);
            continue;
        }
        case 220: case 221: case 223: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 216: case 217: case 219: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 206: case 207: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 204: case 205: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 203: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 202: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 201: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 200: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 192: case 193: case 194: case 195: case 196: case 197: case 198: case 199: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(3);
            continue;
        }
        case 126: case 127: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 3, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 124: case 125: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 3, -);
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 119: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 3, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 118: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 3, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 112: case 113: case 114: case 115: case 116: case 117: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(4);
            continue;
        }
        case 110: case 111: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 3, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 108: case 109: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 3, );
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 103: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 3, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 102: {
            MPVABDEC_PUT_SHORT_CODE(p[2], 3, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 96: case 97: case 98: case 99: case 100: case 101: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(4);
            continue;
        }
        case 95: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 3, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 94: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 3, -);
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 88: case 89: case 90: case 91: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 87: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 3, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 86: {
            MPVABDEC_PUT_SHORT_CODE(p[3], 3, );
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 80: case 81: case 82: case 83: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 79: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 5, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 78: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 5, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 72: case 73: case 74: case 75: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, -);
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 71: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 5, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 70: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 5, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 64: case 65: case 66: case 67: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, );
            MPVABDEC_SKIP_BITS(5);
            continue;
        }
        case 60: case 61: case 63: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 56: case 57: case 59: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 52: case 53: case 55: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 48: case 49: case 51: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 44: case 45: case 47: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 7, -);
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 40: case 41: case 43: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 7, );
            MPVABDEC_SKIP_BITS(6);
            continue;
        }
        case 32: case 33: case 34: case 35: case 36: case 37: case 38: case 39: {
            bits <<= 1;
            code = hn->runLevel8[(bits >> 25) & 0x7F];
            blk->run = code & 0xFF;
            if (blk->run != 0x40) {
                blk->codeLen = code >> 16;
                blk->level = (s8)(code >> 8);
                bits >>= 0x21 - (s32)blk->codeLen;
                blk->sign = bits & 1;
            } else {
                blk->codeLen = 0x14;
                code = (s32)((bits >> 11) & 0xFFFF) >> 2;
                blk->run = (s8)(((s32)code >> 8) & 0xFFFFFF);
                code = (s8)((bits >> 13) & 0xFF);
                if ((code & 0x7F) == 0) {
                    blk->codeLen = 0x1C;
                    code = (code << 1) | ((bits >> 5) & 0xFF);
                }
                if ((s32)code < 0) {
                    blk->sign = 1;
                    code = -code;
                } else {
                    blk->sign = 0;
                }
                blk->level = code;
            }
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_NINTRA_COEF();
            continue;
        }
        case 30: case 31: {
            p += 6;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 28: case 29: {
            p += 6;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 26: case 27: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 24: case 25: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 22: case 23: {
            p += 7;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 20: case 21: {
            p += 7;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 18: case 19: {
            p += 8;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 16: case 17: {
            p += 8;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(7);
            continue;
        }
        case 15: {
            p += 9;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 14: {
            p += 9;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 13: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 9, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 12: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 9, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 11: {
            p += 10;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 10: {
            p += 10;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 9: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, -);
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 8: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, );
            MPVABDEC_SKIP_BITS(8);
            continue;
        }
        case 4: case 5: case 6: case 7: {
            bits <<= 1;
            blk->codeLen = 0x14;
            MPVABDEC_DECODE_ESCAPE();
            MPVABDEC_PUT_NINTRA_COEF();
            MPVABDEC_SKIP_BITS(blk->codeLen);
            continue;
        }
        case 2: case 3: {
            blk->codeLen = 0x0B;
            bits <<= 1;
            bits >>= 22;
            u32 t = hn->runLevel4[bits >> 1];
            MPVABDEC_SET_RUN_LEVEL(t);
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_NINTRA_COEF();
            continue;
        }
        case 1: {
            blk->codeLen = 0x0D;
            bits <<= 1;
            bits >>= 20;
            u32 t = hn->runLevel2[bits >> 1];
            MPVABDEC_SET_RUN_LEVEL(t);
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_NINTRA_COEF();
            continue;
        }
        case 0: {
            bits <<= 1;
            u32 t;
            if ((bits >> 24) != 0) {
                blk->codeLen = 0x0E;
                bits >>= 19;
                t = hn->runLevel1[bits >> 1];
            } else {
                bits <<= 8;
                if ((s32)bits < 0) {
                    blk->codeLen = 0x0F;
                    bits = (bits >> 26) & 0x1F;
                    t = hn->runLevel0a[bits >> 1];
                } else {
                    bits <<= 1;
                    if ((s32)bits < 0) {
                        blk->codeLen = 0x10;
                        bits = (bits >> 26) & 0x1F;
                        t = hn->runLevel0b[bits >> 1];
                    } else {
                        blk->codeLen = 0x11;
                        bits = (bits >> 25) & 0x1F;
                        t = hn->runLevel0c[bits >> 1];
                    }
                }
            }
            MPVABDEC_SET_RUN_LEVEL(t);
            MPVABDEC_SKIP_BITS(blk->codeLen);
            MPVABDEC_PUT_NINTRA_COEF();
            continue;
        }
        case 254: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 250: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, -);
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 240: case 241: case 242: case 243: case 244: case 245: case 246: case 247: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(5);
            break;
        }
        case 222: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 218: {
            MPVABDEC_PUT_SHORT_CODE(p[1], 3, );
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 208: case 209: case 210: case 211: case 212: case 213: case 214: case 215: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(5);
            break;
        }
        case 128: case 129: case 130: case 131: case 132: case 133: case 134: case 135: case 136: case 137: case 138: case 139: case 140: case 141: case 142: case 143: case 144: case 145: case 146: case 147: case 148: case 149: case 150: case 151: case 152: case 153: case 154: case 155: case 156: case 157: case 158: case 159: case 160: case 161: case 162: case 163: case 164: case 165: case 166: case 167: case 168: case 169: case 170: case 171: case 172: case 173: case 174: case 175: case 176: case 177: case 178: case 179: case 180: case 181: case 182: case 183: case 184: case 185: case 186: case 187: case 188: case 189: case 190: case 191: {
            MPVABDEC_SKIP_BITS(2);
            break;
        }
        case 120: case 121: case 122: case 123: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(6);
            break;
        }
        case 104: case 105: case 106: case 107: {
            p += 2;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(6);
            break;
        }
        case 92: case 93: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 84: case 85: {
            p += 3;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 76: case 77: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, -);
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 68: case 69: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 5, );
            MPVABDEC_SKIP_BITS(7);
            break;
        }
        case 62: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 58: {
            p += 4;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 54: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 50: {
            p += 5;
            MPVABDEC_PUT_SHORT_CODE(p[0], 3, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 46: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 7, -);
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        case 42: {
            p += 1;
            MPVABDEC_PUT_SHORT_CODE(p[0], 7, );
            MPVABDEC_SKIP_BITS(8);
            break;
        }
        }
        break;
    }

    s32 last = blk->last;
    if (last != blk->first) last = -last;
    blk->last = last;
    hn->bitsHi = hi;
    hn->bitsLo = lo;
    hn->bitCnt = bc;
    hn->bitPtr = ptr;
    return blk->last;
}

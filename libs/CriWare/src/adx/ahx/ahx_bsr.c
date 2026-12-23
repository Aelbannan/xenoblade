// AHX Bitstream Reader
// libs/CriWare/src/adx/ahx/ahx_bsr.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/ahx/ahx_bsr.h"

extern const u32 ahxbsr_bit_masks[];

AHXBSR* AHXBSR_Create(SJ sj, void* buf, s32 size) {
    AHXBSR* bsr;
    s32 size0, size1;

    if (size < 0x34) {
        return NULL;
    }

    bsr = (AHXBSR*)ROUND_UP_PTR(buf, 8);
    memset(bsr, 0, sizeof(AHXBSR));

    bsr->sj = sj;
    bsr->position = 0;

    size0 = sj->vtbl->GetNumData(sj, SJ_FREE);
    size1 = sj->vtbl->GetNumData(sj, SJ_DATA);

    bsr->bufSize = size1 + size0;
    bsr->bufSizeWords = bsr->bufSize / 4;

    bsr->dataRemain = 0;
    bsr->ck.data = NULL;
    bsr->ck.len = 0;
    bsr->dataPtr = NULL;
    bsr->used = 1;

    return bsr;
}

void AHXBSR_Destroy(AHXBSR* bsr) {
    if (bsr == NULL) return;
    memset(bsr, 0, sizeof(AHXBSR));
}

void AHXBSR_Restruct(AHXBSR* bsr, SJ sj) {
    u32 size0, size1;

    if (bsr == NULL) return;

    memset(bsr, 0, sizeof(AHXBSR));
    bsr->sj = sj;
    bsr->position = 0;

    size0 = sj->vtbl->GetNumData(sj, SJ_FREE);
    size1 = sj->vtbl->GetNumData(sj, SJ_DATA);

    bsr->bufSize = size1 + size0;
    bsr->bufSizeWords = bsr->bufSize / 4;
    bsr->dataRemain = 0;
    bsr->ck.data = NULL;
    bsr->ck.len = 0;
    bsr->dataPtr = NULL;
    bsr->used = 1;
}

static void ahxbsr_get_data(AHXBSR* bsr) {
    s32 needed = (32 - bsr->bitCnt) / 8;
    s32 count;
    u8* src;
    u32 val;

    if (bsr->dataRemain < 4) {
        SJCK ck1;
        SJCK ck2;
        ck1 = bsr->ck;

        if (ck1.len != 0) {
            s32 chunk;
            ck2.len = ck1.len;
            chunk = ck2.len - bsr->dataRemain;
            if (ck2.len > chunk) {
                ck1.len = chunk;
            }
            /* New position only advances when the clamped length differs. */
            ck2.len -= ck1.len;
            if (ck2.len == 0) {
                ck2.data = NULL;
            } else {
                ck2.data = ck1.data + ck1.len;
            }
            bsr->sj->vtbl->PutChunk(bsr->sj, SJ_FREE, &ck1);
            bsr->sj->vtbl->UngetChunk(bsr->sj, SJ_DATA, &ck2);
        }

        bsr->sj->vtbl->GetChunk(bsr->sj, SJ_DATA, bsr->bufSizeWords, &bsr->ck);

        bsr->dataPtr = bsr->ck.data;
        bsr->dataRemain = bsr->ck.len;
    }

    count = bsr->dataRemain;
    if (needed < count) {
        count = needed;
    }

    if (count == 3) {
        src = bsr->dataPtr;
        val = bsr->bitBuf;
        val = (val << 8) | *src++;
        val = (val << 8) | *src++;
        val = (val << 8) | *src++;
        bsr->dataPtr = src;
        bsr->bitBuf = val;
        bsr->bitCnt += 24;
        bsr->dataRemain -= 3;
    } else if (count == 2) {
        src = bsr->dataPtr;
        val = bsr->bitBuf;
        val = (val << 8) | *src++;
        val = (val << 8) | *src++;
        bsr->dataPtr = src;
        bsr->bitBuf = val;
        bsr->bitCnt += 16;
        bsr->dataRemain -= 2;
    } else if (count == 1) {
        src = bsr->dataPtr;
        val = bsr->bitBuf;
        val = (val << 8) | *src++;
        bsr->dataPtr = src;
        bsr->bitBuf = val;
        bsr->bitCnt += 8;
        bsr->dataRemain -= 1;
    } else if (count == 4) {
        src = bsr->dataPtr;
        val = bsr->bitBuf;
        val = (val << 8) | *src++;
        val = (val << 8) | *src++;
        val = (val << 8) | *src++;
        val = (val << 8) | *src++;
        bsr->dataPtr = src;
        bsr->bitBuf = val;
        bsr->bitCnt += 32;
        bsr->dataRemain -= 4;
    }
}

s32 AHXBSR_IsDataAvailable(AHXBSR* bsr, s32 bits) {
    if (bsr->bitCnt < bits) {
        ahxbsr_get_data(bsr);
    }
    if (bits > bsr->bitCnt) {
        return 0;
    }
    return 1;
}

s32 AHXBSR_GetBitStm(AHXBSR* bsr, s32 bits) {
    s32 shift;
    s32 result;

    if (bsr->bitCnt < bits) {
        ahxbsr_get_data(bsr);
    }

    shift = bsr->bitCnt;
    if (bits > shift) {
        bsr->position += bsr->bitCnt;
        bsr->bitCnt = 0;
        return 0;
    }

    shift = bsr->bitCnt - bits;
    result = bsr->bitBuf;
    result >>= shift;
    result &= ahxbsr_bit_masks[bits];
    bsr->bitCnt -= bits;
    bsr->position += bits;
    return result;
}

s32 AHXBSR_Tell(AHXBSR* bsr) {
    return bsr->position;
}

// name-guess: ahxbsr_is_eos (dead-stripped after inlining into AHXBSR_SearchSync)
static s32 ahxbsr_is_eos(AHXBSR* bsr) {
    if (bsr->sj->vtbl->GetNumData(bsr->sj, SJ_DATA) == 0 &&
        bsr->bitCnt == 0 && bsr->dataRemain == 0) {
        return 1;
    }
    return 0;
}

s32 AHXBSR_SearchSync(AHXBSR* bsr) {
    u32 bits, sync, val;
    s32 skip, shift, tmp;

    bits = bsr->position & 7;
    if (bits != 0) {
        skip = 8 - bits;
        if (bsr->bitCnt < skip) {
            ahxbsr_get_data(bsr);
        }
        if (skip > bsr->bitCnt) {
            bsr->position += bsr->bitCnt;
            bsr->bitCnt = 0;
        } else {
            bsr->bitCnt -= skip;
            bsr->position += skip;
        }
    }

    if (bsr->bitCnt < 12) {
        ahxbsr_get_data(bsr);
    }

    if (bsr->bitCnt < 12) {
        bsr->position += bsr->bitCnt;
        bsr->bitCnt = 0;
        sync = 0;
    } else {
        tmp = bsr->bitBuf;
        shift = bsr->bitCnt - 12;
        tmp >>= shift;
        sync = tmp & 0xFFF;
        bsr->bitCnt -= 12;
        bsr->position += 12;
    }

    /* Continue while any data remains in the stream object or the local buffer. */
    while (ahxbsr_is_eos(bsr) == 0) {
        val = sync & 0xFFF;
        if (val == 0xFFF) {
            return 1;
        }
        if (sync == 0x8001000C) {
            return 2;
        }

        sync <<= 4;
        if (bsr->bitCnt < 4) {
            ahxbsr_get_data(bsr);
        }

        if (bsr->bitCnt < 4) {
            bsr->position += bsr->bitCnt;
            bsr->bitCnt = 0;
            val = 0;
        } else {
            tmp = bsr->bitBuf;
            shift = bsr->bitCnt - 4;
            tmp >>= shift;
            val = tmp & 0xF;
            bsr->bitCnt -= 4;
            bsr->position += 4;
        }
        sync |= val;
    }

    return -1;
}

/* Bit-count to sign-extension mask table. */
const u32 ahxbsr_bit_masks[] = {
    0, 1, 3, 7, 15, 31, 63, 127,
    255, 511, 1023, 2047, 4095, 8191, 16383, 32767,
    65535, 131071, 262143, 524287, 1048575, 2097151, 4194303, 8388607,
    16777215, 33554431, 67108863, 134217727, 268435455, 536870911, 1073741823, 2147483647,
    4294967295, 0,
};


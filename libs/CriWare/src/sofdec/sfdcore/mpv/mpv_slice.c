// CriWare Sofdec MPEG video decoder: the slices of a picture (mpv_slice.c).

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

/* What MPVSL_DecSliceOne tells about its slice */
typedef struct MpvSliceOut {
    s32 numErr;             /* 0x00 difference of MpvErrInf::numErr */
    s32 field_0x04;         /* 0x04 difference of MpvErrInf::field_0x10 */
    s32 sliceErr;           /* 0x08 MpvHn::sliceErr */
    s32 field_0x0c;         /* 0x0c */
    s32 field_0x10;         /* 0x10 */
    s32 isLast;             /* 0x14 1 = the last macroblock was reached */
} MpvSliceOut;              /* 0x18 */

void MPVSL_DecSliceOne(MpvHn* self, SJ sj, MpvSliceOut* out);

void MPVSL_Init(void) {}
void MPVSL_Finish(void) {}
void MPVSL_Create(MpvHn* hn) {}
void MPVSL_Destroy(MpvHn* hn) {}

s32 MPVSL_DecPicture(MpvHn* self, SJ sj) {
    SJCK st;
    MpvSliceOut out;
    s32 total = 0;
    u32 maxCode = 257;
    s32 ret;

    self->para.numSlice = 0;
    for (;;) {
        if (self->stopRequest != 0)
            return 0;
        ret = MPVHDEC_RecoverSj(self, -1, sj);
        if (ret != 0)
            return MPVERR_SetCode(self, ret);
        sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &st);
        sj->vtbl->UngetChunk(
            sj, 1, &st);
        if (st.len >= 4 && (MPV_CheckDelim(st.data) & 1)) {
            u32 code = (u32)st.data[3] | 0x100;
            if (maxCode <= code) {
                maxCode = code;
            } else {
                self->errInf.numErr++;
                break;
            }
            self->para.numSlice++;
            MPVSL_DecSliceOne(self, sj, &out);
            total += out.sliceErr;
            if (out.isLast == 0)
                continue;
            break;
        }
        break;
    }
    if (self->mbIndex != self->mbLast)
        self->errInf.numErr++;
    if (total != 0)
        self->errInf.numErr += total;
    return 0;
}

void MPVSL_DecSliceOne(MpvHn* self, SJ sj, MpvSliceOut* out) {
    SJCK rest;
    u32 buf;
    u32 cur;
    s32 bitoff;
    u8* wp;
    s32 be8;
    s32 bec;

    out->numErr = 0;
    out->field_0x04 = 0;
    out->sliceErr = 0;
    out->field_0x0c = -1;
    out->field_0x10 = -1;
    out->isLast = 0;
    self->sliceErr = 0;
    self->mbCbCnt = self->mbCbNum;
    be8 = self->errInf.numErr;
    bec = self->errInf.field_0x10;

    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &self->ck);

    {
        const u8* p8 = self->ck.data;
        const u8* qa = (const u8*)(uintptr_t)((u32)(uintptr_t)p8 & ~3u);
        bitoff = (s32)(p8 - qa) << 3;
        const u32* q = (const u32*)(uintptr_t)qa;
        u32 w1;
        u32 hi = q[0];
        u8 byte0;

        w1 = q[1];
        hi <<= bitoff;
        if (bitoff != 0) {
            buf = w1 << bitoff;
            hi |= w1 >> (32 - bitoff);
        } else {
            buf = w1;
        }
        /* First payload byte carries the macroblock count for this slice. */
        byte0 = (u8)hi;
        cur = q[2];
        self->mbX = -1;
        self->mbY = (s32)byte0 - 1;
        self->mbIndex = ((s32)byte0 - 1) * self->picAtr.mbWidth - 1;
        wp = (u8*)(uintptr_t)q + 0xC;
    }

    /* Read the next 5 bits into c8c (dc/chroma size prefix). */
    if (bitoff >= 0x1B) {
        bitoff -= 0x1B;
        if (bitoff != 0) {
            buf |= cur >> (5 - bitoff);
            self->quantScale = (s32)(buf >> 27);
            buf = cur << bitoff;
        } else {
            self->quantScale = (s32)(buf >> 27);
            buf = cur;
        }
        cur = *(u32*)(uintptr_t)wp;
        wp += 4;
    } else {
        self->quantScale = (s32)(buf >> 27);
        buf <<= 5;
        bitoff += 5;
    }

    MPVDEC_ResetMv(&self->fwdMv);
    MPVDEC_ResetMv(&self->backMv);
    MPVDEC_ResetDc(self);

    /* Scan the slice payload: while the MSB is 1 consume 9 bits; a 0 bit
     * marks the slice-end code. Exhausting the chunk stops without a split. */
    do {
        if ((buf >> 31) == 0) {
            bitoff += 1;
            if (bitoff >= 0x20) {
                bitoff -= 0x20;
                wp += 4;
            }
            goto slice_end;
        }
        bitoff += 9;
        if (bitoff >= 0x20) {
            bitoff -= 0x20;
            buf = cur << bitoff;
            cur = *(u32*)(uintptr_t)wp;
            wp += 4;
        } else {
            buf <<= 9;
        }
    } while (self->ck.len >
             (s32)(wp + ((bitoff + 7) >> 3) - 8) - (s32)(uintptr_t)self->ck.data);
    return;

    /* Slice end: split the remainder, hand it back to the job, decode a row. */
slice_end:
    {
        s32 byte_off = bitoff & 7;
        s32 used = (bitoff - byte_off + 7) >> 3;
        self->ckBit = byte_off;
        SJ_SplitChunk(&self->ck,
                      (s32)(wp + used - 8) - (s32)(uintptr_t)self->ck.data,
                      &self->ck, &rest);
        sj->vtbl->PutChunk(sj, SJ_FREE, &self->ck);
        sj->vtbl->UngetChunk(
            sj, 1, &rest);
        self->mbsFunc(self, sj);
        if (self->mbIndex >= self->mbLast)
            out->isLast = 1;
        out->numErr = self->errInf.numErr - be8;
        out->field_0x04 = self->errInf.field_0x10 - bec;
        out->sliceErr = self->sliceErr;
    }
}

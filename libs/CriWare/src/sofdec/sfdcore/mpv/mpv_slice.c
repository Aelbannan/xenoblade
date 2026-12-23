// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/mpv/mpv_slice
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_hdec.h"

/* DecSliceOne output: per-slice statistics written into the caller's struct. */
typedef struct MpvSliceOut {
    s32 field_0x00;  /* 0x00 */
    s32 field_0x04;  /* 0x04 */
    s32 field_0x08;  /* 0x08 */
    s32 field_0x0C;  /* 0x0C */
    s32 field_0x10;  /* 0x10 */
    s32 field_0x14;  /* 0x14 */
} MpvSliceOut;

extern s32 MPV_CheckDelim(const u8* p);
extern s32 MPVERR_SetCode(void* self, u32 code);
extern void MPVDEC_ResetMv(MpvMvPair* mv);
extern void MPVDEC_ResetDc(MpvHn* hn);

void MPVSL_DecSliceOne(MpvHn* self, SJ sj, MpvSliceOut* out);

void MPVSL_Init(void) {}
void MPVSL_Finish(void) {}
void MPVSL_Create(void *self) { (void)self; }
void MPVSL_Destroy(void *self) { (void)self; }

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
        sj->vtbl->GetChunk(
            sj, 1, 0x7FFFFFFF, &st);
        sj->vtbl->UngetChunk(
            sj, 1, &st);
        if (st.len >= 4 && (MPV_CheckDelim(st.data) & 1)) {
            u32 code = (u32)st.data[3] | 0x100;
            if (maxCode <= code) {
                maxCode = code;
            } else {
                self->field_0xbe8++;
                break;
            }
            self->para.numSlice++;
            MPVSL_DecSliceOne(self, sj, &out);
            total += out.field_0x08;
            if (out.field_0x14 == 0)
                continue;
            break;
        }
        break;
    }
    if (self->mbIndex != self->mbLast)
        self->field_0xbe8++;
    if (total != 0)
        self->field_0xbe8 += total;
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

    out->field_0x00 = 0;
    out->field_0x04 = 0;
    out->field_0x08 = 0;
    out->field_0x0C = -1;
    out->field_0x10 = -1;
    out->field_0x14 = 0;
    self->sliceErr = 0;
    self->mbCbCnt = self->mbCbNum;
    be8 = self->field_0xbe8;
    bec = self->field_0xbec;

    sj->vtbl->GetChunk(
        sj, 1, 0x7FFFFFFF, &self->ck);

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
        sj->vtbl->PutChunk(
            sj, 0, &self->ck);
        sj->vtbl->UngetChunk(
            sj, 1, &rest);
        self->mbsFunc(self, sj);
        if (self->mbIndex >= self->mbLast)
            out->field_0x14 = 1;
        out->field_0x00 = self->field_0xbe8 - be8;
        out->field_0x04 = self->field_0xbec - bec;
        out->field_0x08 = self->sliceErr;
    }
}

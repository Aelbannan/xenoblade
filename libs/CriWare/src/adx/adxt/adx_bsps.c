// Auto-scaffolded catalog TU for CriWare/src/adx/adxt/adx_bsps
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"

// ADX SPSD info block layout (subset consumed by ADX_DecodeInfoSpsd).
struct AdxsInfo {
    char field_0x0[7]; // 0x00
    u8 field_0x7;      // 0x07 - block size low bits
    u8 field_0x8;      // 0x08 - codec/version selector
    u8 field_0x9;      // 0x09 - channel flags
    char field_0xA[2]; // 0x0A
    s32 field_0xC;     // 0x0C - total sample count
    char field_0x10[0x1A];
    u16 field_0x2A;    // 0x2A
};

int ADX_DecodeInfoSpsd(struct AdxsInfo *hdr, int size, s16 *outBps, s8 *outCodec,
    s8 *outVer, s8 *outCh, s8 *outX, s32 *outNum, s32 *outSmp,
    s32 *outBlk, s16 *outX2)
{
    *outBps = hdr->field_0x7 << 4;
    *outX = (hdr->field_0x9 & 3) + 1;
    *outNum = hdr->field_0x2A;

    // Selector codec switch: MWCC emits a decision tree - merged cases 2/3
    // (4-bit family) are range-tested first, then equality tests for 0 and 1.
    switch (hdr->field_0x8) {
    case 0:
        *outVer = 0x10;
        *outCh = *outX << 1;
        *outBlk = 1;
        *outSmp = hdr->field_0xC / 2;
        *outX2 = 0;
        break;
    case 1:
        *outVer = 8;
        *outCh = *outX;
        *outBlk = 1;
        *outSmp = hdr->field_0xC;
        *outX2 = 1;
        break;
    case 2:
    case 3:
        *outVer = 4;
        *outCh = *outX;
        *outBlk = 2;
        *outSmp = hdr->field_0xC * 2;
        *outX2 = 2;
        break;
    }

    // SPSD output is always fixed stereo/16-bit regardless of the source codec.
    *outCh = 2;
    *outBlk = 1;
    *outSmp = hdr->field_0xC / 2;
    *outVer = 0x10;
    *outCodec = -1;
    return 0;
}

s32 ADXB_DecodeHeaderSpsd(ADXB* self, const u8* data, s32 size)
{
    s16 outBps;

    self->hdrDone = 1;
    if (ADX_DecodeInfoSpsd((struct AdxsInfo*)data, size, &outBps, &self->encoding,
            &self->bitPerSmpl, &self->blkByte, &self->numChan,
            &self->sfreq, &self->totalSmpl, &self->blkSmpl,
            &self->fmtSub) < 0) {
        return 0;
    }

    self->coefPos = 0;
    self->lpType = 0;
    self->numLoop = 0;
    self->lpEndOfst = 0;
    self->lpEndPos = 0;
    self->lpStartOfst = 0;
    self->lpStartPos = 0;
    self->lpInsNsmpl = 0;
    self->decNumChan = self->numChan;
    self->decBlkByte = self->blkByte;
    self->decBlkSmpl = self->blkSmpl;
    self->decBuf = self->pcmBuf;
    self->decBufSmpl = self->pcmBufSmpl;
    self->decBufDist = self->pcmBufDist;
    self->decPos = 0;
    self->readSmpl = 0;
    self->fmt = 2;
    return outBps;
}

void ADXB_ExecOneSpsd(ADXB* self)
{
    u16* dst1;
    u16* dst2;
    s32 i;
    // Source sample buffer, kept live across the whole function (r31).
    const u16* src = (const u16*)self->data;
    s32 w;

    if (self->stat == 1 && ADXPD_GetStat(self->pd) == 0) {
        // Query the write position via the registered getWr callback
        self->getWr(
            self->getWrObj, &self->wrPos, &self->wrRoom, &self->wrTrap);

        // Clamp the decodable count: space to buffer end, writer distance, caller limit.
        w = self->decBufSmpl - self->wrPos;
        if (w > self->wrRoom) w = self->wrRoom;
        if (w > self->maxBlks) w = self->maxBlks;

        // dst1 = pcmBase + pos*2 bytes; stereo splits L/R into two half buffers.
        {
            dst1 = (u16*)self->decBuf + self->wrPos;
            if (self->numChan == 2) {
                dst2 = (u16*)self->decBuf + (self->decBufDist + self->wrPos);
                for (i = 0; i < w; i++) {
                    dst1[i] = src[i * 2];
                    dst2[i] = src[i * 2 + 1];
                }
            } else {
                for (i = 0; i < w; i++) {
                    dst1[i] = src[i];
                }
            }
        }
        self->decNumSmpl = w;
        self->decDtLen = self->numChan * (w << 1);
        self->stat = 2;
    }

    if (self->stat == 2) {
        // End-of-stream callback with (decDtLen, decSmpl)
        self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
        self->stat = 3;
    }
}

s32 ADXB_CheckSpsd(const u8* buf) {
    return !memcmp(buf, "SPSD", 4);
}

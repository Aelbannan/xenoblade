// adx_bsps.c - SPSD part of the basic decoder

#include <types.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"

// ADX SPSD info block layout (subset consumed by ADX_DecodeInfoSpsd).
struct AdxsInfo {
    char field_0x0[7]; // 0x00
    u8 hdrBlk;         // 0x07 - header size / 16
    u8 codec;          // 0x08 - 0 16 bit, 1 8 bit, 2 and 3 4 bit
    u8 chFlags;        // 0x09 - bits 0 and 1: number of channels - 1
    char field_0xA[2]; // 0x0A
    s32 dataSiz;       // 0x0C - data size in bytes
    char field_0x10[0x1A];
    u16 sfreq;         // 0x2A - sampling frequency
};

int ADX_DecodeInfoSpsd(struct AdxsInfo *hdr, int size, s16 *hdrSiz, s8 *encoding,
    s8 *bitPerSmpl, s8 *blkByte, s8 *numChan, s32 *sfreq, s32 *totalSmpl,
    s32 *blkSmpl, s16 *fmtSub)
{
    *hdrSiz = hdr->hdrBlk << 4;
    *numChan = (hdr->chFlags & 3) + 1;
    *sfreq = hdr->sfreq;

    switch (hdr->codec) {
    case 0:
        *bitPerSmpl = 0x10;
        *blkByte = *numChan << 1;
        *blkSmpl = 1;
        *totalSmpl = hdr->dataSiz / 2;
        *fmtSub = 0;
        break;
    case 1:
        *bitPerSmpl = 8;
        *blkByte = *numChan;
        *blkSmpl = 1;
        *totalSmpl = hdr->dataSiz;
        *fmtSub = 1;
        break;
    case 2:
    case 3:
        *bitPerSmpl = 4;
        *blkByte = *numChan;
        *blkSmpl = 2;
        *totalSmpl = hdr->dataSiz * 2;
        *fmtSub = 2;
        break;
    }

    // SPSD output is always fixed stereo/16-bit regardless of the source codec.
    *blkByte = 2;
    *blkSmpl = 1;
    *totalSmpl = hdr->dataSiz / 2;
    *bitPerSmpl = 0x10;
    *encoding = -1;
    return 0;
}

s32 ADXB_DecodeHeaderSpsd(ADXB* self, const u8* data, s32 size)
{
    s16 hdrSiz;

    self->hdrDone = 1;
    if (ADX_DecodeInfoSpsd((struct AdxsInfo*)data, size, &hdrSiz, &self->encoding,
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
    return hdrSiz;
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

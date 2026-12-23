// Auto-scaffolded catalog TU for CriWare/src/adx/adxt/adx_bwav
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"

/* Chunk ids. */
const char adxbwav_fmt_chunk[] = "fmt ";
const char adxbwav_data_chunk[] = "data";

/* The body of the "fmt " chunk, little-endian. */
typedef struct WavFmt {
    u16 format;            /* 0x00 1 = PCM */
    u16 numChan;           /* 0x02 */
    u32 sfreq;             /* 0x04 */
    u32 bytePerSec;        /* 0x08 */
    u16 blkByte;           /* 0x0c */
    u16 bitPerSmpl;        /* 0x0e */
    u16 extSize;           /* 0x10 */
    u16 blkSmpl;           /* 0x12 */
} WavFmt;                  /* 0x14 */

#define SWAP16(x) ((((x) >> 8) & 0xFF) | (((x) & 0xFF) << 8))
#define SWAP32(x) ((((x) & 0xFF000000) >> 24) | (((x) & 0xFF0000) >> 8) | (((x) & 0xFF00) << 8) | (((x) & 0xFF) << 24))

s32 ADX_DecodeInfoWav(u8* src, s32 size, s16* outOfst, s8* outEnc, s8* outBps, s8* outBlkByte,
                      s8* outNumChan, s32* outSfreq, s32* outTotalSmpl, s32* outBlkSmpl, s16* outFmtSub) {
    static const char* fmtId = adxbwav_fmt_chunk;
    static const char* dataId = adxbwav_data_chunk;
    WavFmt fmt;
    s32 dataSize;
    s32 i;
    const char* tag;
    tag = fmtId;
    for (i = 0; i < size; i++) {
        if (memcmp(&src[i], tag, 4) == 0)
            break;
    }
    if (i == size)
        return -1;
    memcpy(&fmt, &src[i + 8], sizeof(fmt));
    if ((s16)SWAP16(fmt.format) > 1)
        return -1;
    tag = dataId;
    for (i = 0; i < size; i++) {
        if (memcmp(&src[i], tag, 4) == 0)
            break;
    }
    if (i == size)
        return -1;
    i += 4;
    dataSize = src[i] | (src[i + 1] << 8) | (src[i + 2] << 16) | (src[i + 3] << 24);
    *outOfst = i + 4;
    *outEnc = -1;
    *outSfreq = SWAP32(fmt.sfreq);
    *outNumChan = SWAP16(fmt.numChan);
    *outBps = SWAP16(fmt.bitPerSmpl);
    *outBlkByte = SWAP16(fmt.blkByte);
    *outTotalSmpl = dataSize / *outBlkByte;
    *outBlkSmpl = 1;
    if (*outBps == 16) {
        *outFmtSub = 0;
    } else if (*outBps == 8) {
        *outFmtSub = 1;
    } else if (*outBps == 4) {
        *outBlkByte = *outNumChan * 2;
        *outBlkSmpl = 4;
        *outTotalSmpl = dataSize / 2 / *outNumChan;
        *outBps = 16;
        *outFmtSub = 2;
    }
    if (*outBps == 0)
        return -1;
    if (*outBlkByte == 0)
        return -1;
    if (*outNumChan < 1 || *outNumChan > 2)
        return -1;
    return (*outSfreq == 0) ? -1 : 0;
}

// Decode the WAV header into the ADXB context. Returns the block size (out9
// from ADX_DecodeInfoWav) or the negative error code on failure.
s32 ADXB_DecodeHeaderWav(ADXB* self, const u8* data, s32 size)
{
    s16 outBps;
    s32 r;

    self->hdrDone = 1;
    r = ADX_DecodeInfoWav((u8*)data, size, &outBps, &self->encoding,
            &self->bitPerSmpl, &self->blkByte, &self->numChan,
            &self->sfreq, &self->totalSmpl,
            &self->blkSmpl, &self->fmtSub);
    if (r < 0)
        return r;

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
    self->fmt = 1;
    return outBps;
}

// Deinterleave one block of 16-bit WAV PCM: the source samples are
// little-endian, so each one is byte-swapped.
void ADXB_ExecOneWav16(ADXB* self)
{
    const u16* src;
    s16* dst1;
    s16* dst2;
    s32 i;
    s32 w;

    src = (const u16*)self->data;
    if (self->stat == 1) {
        if (ADXPD_GetStat(self->pd) == 0) {
            self->getWr(self->getWrObj, &self->wrPos, &self->wrRoom, &self->wrTrap);

            w = self->decBufSmpl - self->wrPos;
            if (w > self->wrRoom)
                w = self->wrRoom;
            if (w > self->maxBlks)
                w = self->maxBlks;

            dst1 = self->decBuf + self->wrPos;
            if (self->numChan == 2) {
                dst2 = self->decBuf + (self->decBufDist + self->wrPos);
                for (i = 0; i < w; i++) {
                    dst1[i] = SWAP16(src[i * 2]);
                    dst2[i] = SWAP16(src[i * 2 + 1]);
                }
            } else {
                for (i = 0; i < w; i++)
                    dst1[i] = SWAP16(src[i]);
            }
            self->decNumSmpl = w;
            self->decDtLen = self->numChan * (w << 1);
            self->stat = 2;
        }
    }

    if (self->stat == 2) {
        self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
        self->stat = 3;
    }
}

// One block of 8-bit WAV PCM: unsigned bytes are centered (b - 0x80) and
// stored in the high byte of each 16-bit output sample.
void ADXB_ExecOneWav8(ADXB* self)
{
    const u8* src;
    s16* dst1;
    s16* dst2;
    s32 i;
    s32 w;

    src = self->data;
    if (self->stat == 1) {
        if (ADXPD_GetStat(self->pd) == 0) {
            self->getWr(self->getWrObj, &self->wrPos, &self->wrRoom, &self->wrTrap);

            w = self->decBufSmpl - self->wrPos;
            if (w > self->wrRoom)
                w = self->wrRoom;
            if (w > self->maxBlks)
                w = self->maxBlks;

            dst1 = self->decBuf + self->wrPos;
            if (self->numChan == 2) {
                dst2 = self->decBuf + (self->decBufDist + self->wrPos);
                for (i = 0; i < w; i++) {
                    dst1[i] = (u16)(u8)(src[2 * i] - 0x80) << 8;
                    dst2[i] = (u16)(u8)(src[2 * i + 1] - 0x80) << 8;
                }
            } else {
                for (i = 0; i < w; i++)
                    dst1[i] = (u16)(u8)(src[i] - 0x80) << 8;
            }
            self->decNumSmpl = w;
            self->decDtLen = w * self->numChan;
            self->stat = 2;
        }
    }

    if (self->stat == 2) {
        self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
        self->stat = 3;
    }
}

// One block of 4-bit WAV PCM: two 4-bit samples per byte, packed
// little-endian into the 16-bit output words.
void ADXB_ExecOneWav4(ADXB* self)
{
    const u8* src;
    s16* dst1;
    s16* dst2;
    s32 i;
    s32 w;

    src = self->data;
    if (self->stat == 1) {
        if (ADXPD_GetStat(self->pd) == 0) {
            self->getWr(self->getWrObj, &self->wrPos, &self->wrRoom, &self->wrTrap);

            w = self->decBufSmpl - self->wrPos;
            if (w > self->wrRoom)
                w = self->wrRoom;
            if (w > self->maxBlks)
                w = self->maxBlks;

            dst1 = self->decBuf + self->wrPos;
            if (self->numChan == 2) {
                dst2 = self->decBuf + (self->decBufDist + self->wrPos);
                for (i = 0; i < w; i++) {
                    dst1[i] = (u16)(src[4 * i] | (src[4 * i + 2] << 8));
                    dst2[i] = (u16)(src[4 * i + 1] | (src[4 * i + 3] << 8));
                }
            } else {
                for (i = 0; i < w; i++)
                    dst1[i] = (u16)(src[2 * i] | (src[2 * i + 1] << 8));
            }
            self->decNumSmpl = w;
            self->decDtLen = self->numChan * (w << 1);
            self->stat = 2;
        }
    }

    if (self->stat == 2) {
        self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
        self->stat = 3;
    }
}

s32 ADXB_CheckWav(const u8* self) {
    if (memcmp(self, "RIFF", 4) == 0 &&
        memcmp(self + 8, "WAVE", 4) == 0)
        return 1;
    return 0;
}

void ADXB_ExecOneWav(ADXB* self) {
    s32 codec = self->fmtSub;
    if (codec == 2)
        ADXB_ExecOneWav4(self);
    else if (codec == 1)
        ADXB_ExecOneWav8(self);
    else if (codec == 0)
        ADXB_ExecOneWav16(self);
}

s32 ADX_ScanInfoCodeWav(const u8* codes, s32 size, u16* out) {
    s32 i;
    s32 found = 0x7FFFFFFF;
    for (i = 0; i < size - 3; i++) {
        if (memcmp(codes + i, "RIFF", 4) == 0) {
            found = 0x7FFFFFFF;
            if (i < found)
                found = i;
            break;
        }
    }
    if (found != 0x7FFFFFFF) {
        *out = (u16)found;
        return 0;
    }
    *out = 0;
    return -1;
}

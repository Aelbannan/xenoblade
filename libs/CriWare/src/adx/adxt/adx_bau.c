// ADX Audio Unit functions
// libs/CriWare/src/adx/adxt/adx_bau.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"

static u16 sAdxBauUlawDecodeTable[256] = {0x8284,0x8684,0x8A84,0x8E84,0x9284,0x9684,0x9A84,0x9E84,0xA284,0xA684,0xAA84,0xAE84,0xB284,0xB684,0xBA84,0xBE84,0xC184,0xC384,0xC584,0xC784,0xC984,0xCB84,0xCD84,0xCF84,0xD184,0xD384,0xD584,0xD784,0xD984,0xDB84,0xDD84,0xDF84,0xE104,0xE204,0xE304,0xE404,0xE504,0xE604,0xE704,0xE804,0xE904,0xEA04,0xEB04,0xEC04,0xED04,0xEE04,0xEF04,0xF004,0xF0C4,0xF144,0xF1C4,0xF244,0xF2C4,0xF344,0xF3C4,0xF444,0xF4C4,0xF544,0xF5C4,0xF644,0xF6C4,0xF744,0xF7C4,0xF844,0xF8A4,0xF8E4,0xF924,0xF964,0xF9A4,0xF9E4,0xFA24,0xFA64,0xFAA4,0xFAE4,0xFB24,0xFB64,0xFBA4,0xFBE4,0xFC24,0xFC64,0xFC94,0xFCB4,0xFCD4,0xFCF4,0xFD14,0xFD34,0xFD54,0xFD74,0xFD94,0xFDB4,0xFDD4,0xFDF4,0xFE14,0xFE34,0xFE54,0xFE74,0xFE8C,0xFE9C,0xFEAC,0xFEBC,0xFECC,0xFEDC,0xFEEC,0xFEFC,0xFF0C,0xFF1C,0xFF2C,0xFF3C,0xFF4C,0xFF5C,0xFF6C,0xFF7C,0xFF88,0xFF90,0xFF98,0xFFA0,0xFFA8,0xFFB0,0xFFB8,0xFFC0,0xFFC8,0xFFD0,0xFFD8,0xFFE0,0xFFE8,0xFFF0,0xFFF8,0x0000,0x7D7C,0x797C,0x757C,0x717C,0x6D7C,0x697C,0x657C,0x617C,0x5D7C,0x597C,0x557C,0x517C,0x4D7C,0x497C,0x457C,0x417C,0x3E7C,0x3C7C,0x3A7C,0x387C,0x367C,0x347C,0x327C,0x307C,0x2E7C,0x2C7C,0x2A7C,0x287C,0x267C,0x247C,0x227C,0x207C,0x1EFC,0x1DFC,0x1CFC,0x1BFC,0x1AFC,0x19FC,0x18FC,0x17FC,0x16FC,0x15FC,0x14FC,0x13FC,0x12FC,0x11FC,0x10FC,0x0FFC,0x0F3C,0x0EBC,0x0E3C,0x0DBC,0x0D3C,0x0CBC,0x0C3C,0x0BBC,0x0B3C,0x0ABC,0x0A3C,0x09BC,0x093C,0x08BC,0x083C,0x07BC,0x075C,0x071C,0x06DC,0x069C,0x065C,0x061C,0x05DC,0x059C,0x055C,0x051C,0x04DC,0x049C,0x045C,0x041C,0x03DC,0x039C,0x036C,0x034C,0x032C,0x030C,0x02EC,0x02CC,0x02AC,0x028C,0x026C,0x024C,0x022C,0x020C,0x01EC,0x01CC,0x01AC,0x018C,0x0174,0x0164,0x0154,0x0144,0x0134,0x0124,0x0114,0x0104,0x00F4,0x00E4,0x00D4,0x00C4,0x00B4,0x00A4,0x0094,0x0084,0x0078,0x0070,0x0068,0x0060,0x0058,0x0050,0x0048,0x0040,0x0038,0x0030,0x0028,0x0020,0x0018,0x0010,0x0008,0x0000}; // name-guess: no retail name; ulaw decode table

#define LE32(p) ((p)[0] | ((p)[1] << 8) | ((p)[2] << 16) | ((u32)(p)[3] << 24))

static inline u32 swap32(u32 x) {
    return ((x & 0xFF000000) >> 24) | ((x & 0xFF0000) >> 8) | ((x & 0xFF00) << 8) | ((x & 0xFF) << 24);
}

u8* AU_GetInfo(u8* data, s32 maxBytes, s32* outSfreq, s32* outNumChan,
               s32* outBps, s32* outNumSmpl, s32* outFormat) {
    // Big-endian AU (.snd) header: magic, header size, data size, encoding,
    // sampling rate, channel count.
    u32 dataSize;
    u32 formatId;
    u32 sig = LE32(data);
    if (sig != 0x0064732E && sig != 0x646E732E) {
        return NULL;
    }

    u32 hdrSize = swap32(LE32(data + 4));
    if ((s32)hdrSize > maxBytes) {
        return NULL;
    }

    dataSize = LE32(data + 8);
    formatId = LE32(data + 0xC);
    formatId = swap32(formatId);
    dataSize = swap32(dataSize);

    switch (formatId) {
    case 1:
        *outFormat = 2;
        *outBps = 8;
        break;
    case 2:
        *outFormat = 1;
        *outBps = 8;
        break;
    case 3:
        *outFormat = 0;
        *outBps = 0x10;
        break;
    default:
        return NULL;
    }

    *outSfreq = (s32)swap32(LE32(data + 0x10));
    s32 numChan = (s32)swap32(LE32(data + 0x14));
    *outNumChan = numChan;

    s32 fmt = *outFormat;
    if (fmt == 2) {
        *outNumSmpl = (s32)dataSize / numChan;
    } else if (fmt == 1) {
        *outNumSmpl = (s32)dataSize / numChan;
    } else if (fmt == 0) {
        // 16-bit samples: bytes/2 then per-channel
        *outNumSmpl = ((s32)dataSize / 2) / numChan;
    } else {
        *outNumSmpl = 0x7FFF0000;
    }

    return data + hdrSize;
}

s32 ADXB_CheckAu(const u8* data) {
    if (memcmp(data, ".snd", 4) == 0 || memcmp(data, ".sd", 4) == 0) {
        return 1;
    }
    return 0;
}

s32 ADX_DecodeInfoAu(u8* data, s32 maxBytes, s16* outHeaderSize,
                     s8* outEnc, s8* outBps, s8* outBlkByte, s8* outNumChan,
                     s32* outSfreq, s32* outTotalSmpl, s32* outBlkSmpl, s32* outFormat) {
    s32 sfreq = 0;
    s32 numChan = 0;
    s32 bitPerSmpl = 0;
    s32 numSmpl = 0;

    if (maxBytes < 8) {
        *outHeaderSize = 0;
        return -1;
    }

    u8* end = AU_GetInfo(data, maxBytes, &sfreq, &numChan, &bitPerSmpl,
                         &numSmpl, outFormat);
    if (end == NULL) {
        return -1;
    }

    s16 consumed = end - data;
    *outHeaderSize = consumed;
    if (consumed <= 0) {
        return -1;
    }

    *outSfreq = sfreq;
    *outNumChan = (s8)numChan;
    *outBps = (s8)bitPerSmpl;
    *outTotalSmpl = numSmpl;
    *outEnc = -1;
    // bits per sample / 8: signed chars multiplied, rounded division by 8
    *outBlkByte = *outNumChan * *outBps / 8;
    *outBlkSmpl = 1;

    return 0;
}

s32 ADXB_DecodeHeaderAu(ADXB* self, u8* data, s32 maxBytes) {
    s16 headerSize;
    s32 fmtLocal;

    self->hdrDone = 1;

    s32 result = ADX_DecodeInfoAu(data, maxBytes, &headerSize,
        &self->encoding, &self->bitPerSmpl, &self->blkByte,
        &self->numChan,
        &self->sfreq, &self->totalSmpl, &self->blkSmpl, &fmtLocal);

    if (result < 0) {
        return 0;
    }

    // Reset decoder state fields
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
    self->fmt = 4;
    self->fmtSub = (s16)fmtLocal;

    return headerSize;
}

void ADXB_ExecOneAu16(ADXB* self) {
    const u16* src = (const u16*)self->data;
    u16* dstL;
    u16* dstR;
    s32 i;
    s32 remain;

    if (self->stat == 1) {
        if (ADXPD_GetStat(self->pd) != 0) {
            goto done;
        }

        // Pull a block of source samples via callback
        self->getWr(self->getWrObj, &self->wrPos, &self->wrRoom,
                      &self->wrTrap);

        remain = self->decBufSmpl - self->wrPos;
        if (remain > self->wrRoom) {
            remain = self->wrRoom;
        }
        if (remain > self->maxBlks) {
            remain = self->maxBlks;
        }

        dstL = (u16*)self->decBuf + self->wrPos;

        if (self->numChan == 2) {
            // Stereo: deinterleave L/R and byte-swap big-endian u16 pairs
            dstR = (u16*)self->decBuf + (self->decBufDist + self->wrPos);
            for (i = 0; i < remain; i++) {
                s32 l = src[i * 2];
                dstL[i] = (u16)(((l << 8) & 0xFFFF00) | (l >> 8));
                l = src[i * 2 + 1];
                dstR[i] = (u16)(((l << 8) & 0xFFFF00) | (l >> 8));
            }
        } else {
            // Mono: byte-swap big-endian u16 in place
            for (i = 0; i < remain; i++) {
                s32 v = src[i];
                dstL[i] = (u16)(((v << 8) & 0xFFFF00) | (v >> 8));
            }
        }

        self->decNumSmpl = remain;
        self->decDtLen = self->numChan * (remain * 2);
        self->stat = 2;
    }

done:
    if (self->stat == 2) {
        self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
        self->stat = 3;
    }
}

void ADXB_ExecOneAu8(ADXB* self) {
    const u8* src = self->data;
    u16* dstL;
    u16* dstR;
    s32 i;
    s32 remain;

    if (self->stat == 1) {
        if (ADXPD_GetStat(self->pd) != 0) {
            goto done;
        }

        // Pull a block of source samples via callback
        self->getWr(self->getWrObj, &self->wrPos, &self->wrRoom,
                      &self->wrTrap);

        remain = self->decBufSmpl - self->wrPos;
        if (remain > self->wrRoom) {
            remain = self->wrRoom;
        }
        if (remain > self->maxBlks) {
            remain = self->maxBlks;
        }

        dstL = (u16*)self->decBuf + self->wrPos;

        if (self->numChan == 2) {
            // Stereo: deinterleave and expand 8-bit to signed 16-bit
            dstR = (u16*)self->decBuf + (self->decBufDist + self->wrPos);
            for (i = 0; i < remain; i++) {
                dstL[i] = (u16)(src[i * 2] << 8);
                dstR[i] = (u16)(src[i * 2 + 1] << 8);
            }
        } else {
            // Mono: expand 8-bit to signed 16-bit
            for (i = 0; i < remain; i++) {
                dstL[i] = (u16)(src[i] << 8);
            }
        }

        self->decNumSmpl = remain;
        self->decDtLen = remain * self->numChan;
        self->stat = 2;
    }

done:
    if (self->stat == 2) {
        self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
        self->stat = 3;
    }
}

// Ulaw decoder: pulls a block via callback, expands 8-bit ulaw samples to
// 16-bit PCM through the lookup table. MWCC unrolls the copy loops x8.
void ADXB_ExecOneAuUlaw(ADXB* self) {
    const u8* src = self->data;
    u16* dstL;
    u16* dstR;
    s32 i;
    s32 remain;

    if (self->stat == 1) {
        if (ADXPD_GetStat(self->pd) != 0) {
            goto done;
        }

        // Pull a block of source samples via callback
        self->getWr(self->getWrObj, &self->wrPos, &self->wrRoom,
                      &self->wrTrap);

        remain = self->decBufSmpl - self->wrPos;
        if (remain > self->wrRoom) {
            remain = self->wrRoom;
        }
        if (remain > self->maxBlks) {
            remain = self->maxBlks;
        }

        dstL = (u16*)self->decBuf + self->wrPos;

        if (self->numChan == 2) {
            // Stereo: deinterleave ulaw sample pairs through the decode table
            dstR = (u16*)self->decBuf + (self->decBufDist + self->wrPos);
            for (i = 0; i < remain; i++) {
                dstL[i] = sAdxBauUlawDecodeTable[src[i * 2]];
                dstR[i] = sAdxBauUlawDecodeTable[src[i * 2 + 1]];
            }
        } else {
            // Mono ulaw decode
            for (i = 0; i < remain; i++) {
                dstL[i] = sAdxBauUlawDecodeTable[src[i]];
            }
        }

        self->decNumSmpl = remain;
        self->decDtLen = remain * self->numChan;
        self->stat = 2;
    }

done:
    if (self->stat == 2) {
        self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
        self->stat = 3;
    }
}

void ADXB_ExecOneAu(ADXB* self) {
    s16 fmt = self->fmtSub;
    if (fmt == 2) {
        ADXB_ExecOneAuUlaw(self);
    } else if (fmt == 1) {
        ADXB_ExecOneAu8(self);
    } else {
        ADXB_ExecOneAu16(self);
    }
}

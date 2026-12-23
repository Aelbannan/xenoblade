// Auto-scaffolded catalog TU for CriWare/src/adx/adxt/adx_baif
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"

// Little-endian byte assembly of the (big-endian) chunk fields; the AiffSwap
// helpers put the numeric ones back into order.
#define AIFF_LE16(p) ((u16)((p)[0] | ((p)[1] << 8)))
#define AIFF_LE32(p) ((u32)(p)[0] | ((u32)(p)[1] << 8) | ((u32)(p)[2] << 16) | ((u32)(p)[3] << 24))

static u16 AiffSwap16(u16 x) {
    return ((x >> 8) & 0xFF) | ((x & 0xFF) << 8);
}

static u32 AiffSwap32(u32 x) {
    return (((x & 0x000000FFu) << 24) | ((x & 0x0000FF00u) << 8)) |
           (((x & 0xFF000000u) >> 24) | ((x & 0x00FF0000u) >> 8));
}

u8* AIFF_GetInfo(u8* buf, u32* outFreq, u32* outNch, u32* outBps, u32* outNsmpl) {
    u8* p = buf + 12;
    u8* end;
    u32 id;
    u32 size;
    u32 form;
    u32 raw32;
    s32 comm = 0;
    s32 ssnd = 0;
    u8* ssndPtr = NULL;

    raw32 = AIFF_LE32(buf);
    id = raw32;
    raw32 = AIFF_LE32(buf + 4);
    size = AiffSwap32(raw32);
    raw32 = AIFF_LE32(buf + 8);
    form = raw32;

    if (id != 0x4D524F46) return NULL;
    if (form != 0x46464941) return NULL;

    end = p + size - 4;
    while (p < end) {
        id = AIFF_LE32(p);
        size = AiffSwap32(AIFF_LE32(p + 4));
        p += 8;
        switch (id) {
        case 0x4D4D4F43:
            if (comm == 0) {
                u16 raw16;
                s32 exp;
                s32 man;
                if ((s32)size < 18) return NULL;
                *outNch = AiffSwap16(AIFF_LE16(p));
                *outNsmpl = AiffSwap32(AIFF_LE32(p + 2));
                *outBps = AiffSwap16(AIFF_LE16(p + 6));
                raw16 = AIFF_LE16(p + 8);
                exp = AiffSwap16(raw16);
                raw16 = AIFF_LE16(p + 10);
                man = AiffSwap16(raw16);
                *outFreq = man >> (16398 - exp);
                p += 18;
                comm = 1;
                if (ssnd != 0) return ssndPtr;
            }
            break;
        case 0x444E5353:
            if (ssnd == 0) {
                u32 off = AiffSwap32(AIFF_LE32(p));
                p += 4;
                ssndPtr = p + off;
                ssnd = 1;
                if (comm != 0) return ssndPtr;
            }
            break;
        default:
            p += ((s32)size + 1) & ~1;
            break;
        }
    }
    return ssndPtr;
}

s32 ADXB_CheckAiff(const u8* buf) {
    if (memcmp(buf, "FORM", 4) == 0 && memcmp(buf + 8, "AIFF", 4) == 0)
        return 1;
    return 0;
}

s32 ADX_DecodeInfoAiff(u8* src, s32 size, s16* outA, s8* outB, s8* outE, u8* outD, s8* outF, s32* outG, s32* outH, s32* outC) {
    s32 v1 = 0, v2 = 0, v3 = 0, v4 = 0;
    u8* r;
    if (size < 4096) {
        *outA = 0;
        return -1;
    }
    r = AIFF_GetInfo(src, (u32*)&v1, (u32*)&v2, (u32*)&v3, (u32*)&v4);
    if (r == NULL)
        return -1;
    {
        s32 off = r - src;
        s16 s = (s16)off;
        *outA = s;
        if (s <= 0)
            return -1;
    }
    *outG = v1;
    *outF = (u8)v2;
    *outE = (u8)v3;
    *outH = v4;
    *outB = -1;
    *outD = (s8)((s8)*outF * (s8)*outE / 8);
    *outC = 1;
    return 0;
}

s32 ADXB_DecodeHeaderAiff(ADXB* self, u8* data, s32 size) {
    s16 outA;
    s32 ret;
    self->hdrDone = 1;
    ret = ADX_DecodeInfoAiff(data, size, &outA, &self->encoding, &self->bitPerSmpl,
                             (u8*)&self->blkByte, &self->numChan,
                             &self->sfreq, &self->totalSmpl, &self->blkSmpl);
    if (ret < 0)
        return 0;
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
    self->fmt = 3;
    if (self->bitPerSmpl == 8) {
        self->fmtSub = 1;
    } else {
        self->fmtSub = 0;
    }
    return outA;
}

void ADXB_ExecOneAiff16(ADXB* self) {
    const u16* src = (const u16*)self->data;
    if (self->stat == 1 && ADXPD_GetStat(self->pd) == 0) {
        u16* dstL;
        u16* dstR;
        s32 i;
        s32 nsmpl;
        self->getWr(self->getWrObj, &self->wrPos, &self->wrRoom, &self->wrTrap);
        nsmpl = self->decBufSmpl - self->wrPos;
        if (nsmpl > self->wrRoom) {
            nsmpl = self->wrRoom;
        }
        if (nsmpl > self->maxBlks) {
            nsmpl = self->maxBlks;
        }
        dstL = (u16*)self->decBuf + self->wrPos;
        if (self->numChan == 2) {
            dstR = (u16*)self->decBuf + (self->decBufDist + self->wrPos);
            for (i = 0; i < nsmpl; i++) {
                dstL[i] = src[i * 2];
                dstR[i] = src[i * 2 + 1];
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                dstL[i] = src[i];
            }
        }
        self->decNumSmpl = nsmpl;
        self->decDtLen = self->numChan * (nsmpl * 2);
        self->stat = 2;
    }
    if (self->stat == 2) {
        self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
        self->stat = 3;
    }
}

void ADXB_ExecOneAiff8(ADXB* self) {
    const u8* src = self->data;
    if (self->stat == 1 && ADXPD_GetStat(self->pd) == 0) {
        u16* dstL;
        u16* dstR;
        s32 i;
        s32 nsmpl;
        self->getWr(self->getWrObj, &self->wrPos, &self->wrRoom, &self->wrTrap);
        nsmpl = self->decBufSmpl - self->wrPos;
        if (nsmpl > self->wrRoom) {
            nsmpl = self->wrRoom;
        }
        if (nsmpl > self->maxBlks) {
            nsmpl = self->maxBlks;
        }
        dstL = (u16*)self->decBuf + self->wrPos;
        if (self->numChan == 2) {
            dstR = (u16*)self->decBuf + (self->decBufDist + self->wrPos);
            for (i = 0; i < nsmpl; i++) {
                dstL[i] = (u16)(((u32)src[i * 2] & 0xFF) << 8);
                dstR[i] = (u16)(((u32)src[i * 2 + 1] & 0xFF) << 8);
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                dstL[i] = (u16)(((u32)src[i] & 0xFF) << 8);
            }
        }
        self->decNumSmpl = nsmpl;
        self->decDtLen = nsmpl * self->numChan;
        self->stat = 2;
    }
    if (self->stat == 2) {
        self->addWr(self->addWrObj, self->decDtLen, self->decNumSmpl);
        self->stat = 3;
    }
}

void ADXB_ExecOneAiff(ADXB* self) {
    if (self->fmtSub == 1) {
        ADXB_ExecOneAiff8(self);
    } else {
        ADXB_ExecOneAiff16(self);
    }
}

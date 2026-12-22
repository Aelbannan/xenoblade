// Auto-scaffolded catalog TU for CriWare/src/adx/adxt/adx_baif
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"

extern s32 ADXPD_GetStat(void*);

typedef void (*AdxbGetWrFn)(void*, s32*, s32*, s32*);
typedef void (*AdxbEndCbFn)(void*, u32, u32);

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

int ADXB_CheckAiff(void* buf) {
    if (memcmp(buf, "FORM", 4) == 0 && memcmp((u8*)buf + 8, "AIFF", 4) == 0)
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

s32 ADXB_DecodeHeaderAiff(void* obj, u8* src, u32 size) {
    ADXB* adxb = (ADXB*)obj;
    s16 outA;
    s32 ret;
    adxb->hdrDone = 1;
    ret = ADX_DecodeInfoAiff(src, size, &outA, &adxb->encoding, &adxb->bitPerSmpl,
                             (u8*)&adxb->blkByte, &adxb->numChan,
                             (s32*)&adxb->sfreq, (s32*)&adxb->totalSmpl, (s32*)&adxb->blkSmpl);
    if (ret < 0)
        return 0;
    adxb->coefPos = 0;
    adxb->lpType = 0;
    adxb->numLoop = 0;
    adxb->lpEndOfst = 0;
    adxb->lpEndPos = 0;
    adxb->lpStartOfst = 0;
    adxb->lpStartPos = 0;
    adxb->lpInsNsmpl = 0;
    adxb->blkSmplW = adxb->numChan;
    adxb->blkSmplP = adxb->blkByte;
    adxb->blkByteW = (s32)adxb->blkSmpl;
    adxb->pcmBase = (u32)adxb->pcmBuf;
    adxb->pcmBufSize = (s32)adxb->workBuf;
    adxb->chByte = (s32)adxb->workSize;
    adxb->decPos = 0;
    adxb->readSmpl = 0;
    adxb->fmt = 3;
    if (adxb->bitPerSmpl == 8) {
        adxb->fmtSub = 1;
    } else {
        adxb->fmtSub = 0;
    }
    return outA;
}

void ADXB_ExecOneAiff16(void* obj) {
    ADXB* adxb = (ADXB*)obj;
    u16* src = (u16*)adxb->data;
    if ((s32)adxb->stat == 1 && ADXPD_GetStat(adxb->pd) == 0) {
        u16* dstL;
        u16* dstR;
        s32 i;
        s32 nsmpl;
        ((AdxbGetWrFn)adxb->getWr)(adxb->getWrCtx, &adxb->pcmOfst, &adxb->maxWrPos, &adxb->wrPos);
        nsmpl = adxb->pcmBufSize - adxb->pcmOfst;
        if (nsmpl > adxb->maxWrPos) {
            nsmpl = adxb->maxWrPos;
        }
        if (nsmpl > (s32)adxb->maxBlks) {
            nsmpl = (s32)adxb->maxBlks;
        }
        dstL = (u16*)adxb->pcmBase + adxb->pcmOfst;
        if (adxb->numChan == 2) {
            dstR = (u16*)adxb->pcmBase + (adxb->chByte + adxb->pcmOfst);
            for (i = 0; i < nsmpl; i++) {
                dstL[i] = src[i * 2];
                dstR[i] = src[i * 2 + 1];
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                dstL[i] = src[i];
            }
        }
        adxb->decNumSmpl = nsmpl;
        adxb->decDtLen = adxb->numChan * (nsmpl * 2);
        adxb->stat = 2;
    }
    if ((s32)adxb->stat == 2) {
        ((AdxbEndCbFn)adxb->endCb)(adxb->endCbCtx, adxb->decDtLen, adxb->decNumSmpl);
        adxb->stat = 3;
    }
}

void ADXB_ExecOneAiff8(void* obj) {
    ADXB* adxb = (ADXB*)obj;
    u8* src = (u8*)adxb->data;
    if ((s32)adxb->stat == 1 && ADXPD_GetStat(adxb->pd) == 0) {
        u16* dstL;
        u16* dstR;
        s32 i;
        s32 nsmpl;
        ((AdxbGetWrFn)adxb->getWr)(adxb->getWrCtx, &adxb->pcmOfst, &adxb->maxWrPos, &adxb->wrPos);
        nsmpl = adxb->pcmBufSize - adxb->pcmOfst;
        if (nsmpl > adxb->maxWrPos) {
            nsmpl = adxb->maxWrPos;
        }
        if (nsmpl > (s32)adxb->maxBlks) {
            nsmpl = (s32)adxb->maxBlks;
        }
        dstL = (u16*)adxb->pcmBase + adxb->pcmOfst;
        if (adxb->numChan == 2) {
            dstR = (u16*)adxb->pcmBase + (adxb->chByte + adxb->pcmOfst);
            for (i = 0; i < nsmpl; i++) {
                dstL[i] = (u16)(((u32)src[i * 2] & 0xFF) << 8);
                dstR[i] = (u16)(((u32)src[i * 2 + 1] & 0xFF) << 8);
            }
        } else {
            for (i = 0; i < nsmpl; i++) {
                dstL[i] = (u16)(((u32)src[i] & 0xFF) << 8);
            }
        }
        adxb->decNumSmpl = nsmpl;
        adxb->decDtLen = nsmpl * adxb->numChan;
        adxb->stat = 2;
    }
    if ((s32)adxb->stat == 2) {
        ((AdxbEndCbFn)adxb->endCb)(adxb->endCbCtx, adxb->decDtLen, adxb->decNumSmpl);
        adxb->stat = 3;
    }
}

void ADXB_ExecOneAiff(void* obj) {
    ADXB* adxb = obj;
    if ((int)adxb->fmtSub == 1) {
        ADXB_ExecOneAiff8(adxb);
    } else {
        ADXB_ExecOneAiff16(adxb);
    }
}

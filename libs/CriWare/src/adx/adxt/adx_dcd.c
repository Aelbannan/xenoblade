// adx_dcd.c - ADX decode info parsing (CriWare ADX)

#include <types.h>
#include <math.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxt/adx_dcd.h"

// Fixed part of an ADX header
typedef struct ADXINFO { /* name-guess */
    u16 sync;       /* 0x00 0x8000 */
    s16 hdrSize;    /* 0x02 offset of the sound data - 4 */
    s8 encoding;    /* 0x04 */
    s8 blkByte;     /* 0x05 */
    s8 bitPerSmpl;  /* 0x06 */
    s8 numChan;     /* 0x07 */
    s32 sfreq;      /* 0x08 */
    s32 totalSmpl;  /* 0x0C */
    s16 cutoff;     /* 0x10 */
    u8 version;     /* 0x12 */
    u8 flags;       /* 0x13 */
    u8 field_0x14[4]; /* 0x14 from here on only in version 4 */
    s16 dly[2][2];  /* 0x18 the two filter delays of both channels */
} ADXINFO;          /* 0x20 */

// Loop part, behind the fixed part
typedef struct ADXINFO_LOOP { /* name-guess */
    s16 insNsmpl;   /* 0x00 */
    s16 numLoop;    /* 0x02 */
    s16 no;         /* 0x04 */
    s16 type;       /* 0x06 */
    s32 startPos;   /* 0x08 */
    s32 startOfst;  /* 0x0C */
    s32 endPos;     /* 0x10 */
    s32 endOfst;    /* 0x14 */
} ADXINFO_LOOP;     /* 0x18 */

// "AINF" part, behind the loop part
typedef struct ADXINFO_AINF { /* name-guess */
    u8 tag[4];      /* 0x00 */
    s32 len;        /* 0x04 */
    u8 id[16];      /* 0x08 */
    s16 outVol;     /* 0x18 */
    s16 field_0x1A; /* 0x1A */
    s16 pan[2];     /* 0x1C */
} ADXINFO_AINF;     /* 0x20 */

#define ADXINFO_AINF_TAG 0x41494E46

// Coefficients of the prediction filter for a high-pass frequency
void ADX_GetCoefficient(int highpass_frequency, int sample_rate, s16* coef1_ptr, s16* coef2_ptr)
{
    float sqrt2SubCos;
    float sqrt2Sub1;
    float r;
    sqrt2SubCos = (float)cos((6.2831855f * highpass_frequency) / sample_rate);
    sqrt2SubCos = (float)sqrt(2.0) - sqrt2SubCos;
    sqrt2Sub1 = (float)sqrt(2.0) - 1.0f;
    r = (sqrt2SubCos - (float)sqrt((sqrt2SubCos + sqrt2Sub1) * (sqrt2SubCos - sqrt2Sub1))) / sqrt2Sub1;
    *coef1_ptr = (s16)(4096.0f * (2.0f * r));
    *coef2_ptr = (s16)(4096.0f * (-r * r));
}

int ADX_ScanInfoCode(const u16* codes, int size, u16* out)
{
    int i = 0;
    int found = 0x7FFFFFFF;
    for (i = 0; i < size - 1; i += 2, codes++) {
        if (*codes == 0x8000) {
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

int ADX_DecodeInfo(u8* info, int size, s16* ofst, s8* encoding, s8* bitPerSmpl,
                   s8* blkByte, s8* numChan, s32* sfreq, s32* totalSmpl, s32* blkSmpl)
{
    if (size < 0x10)
        return -1;
    if ((u16)((info[0] << 8) | info[1]) != 0x8000)
        return -2;
    *ofst = (s16)((u16)((info[2] << 8) | info[3]) + 4);
    *encoding = info[4];
    *blkByte = info[5];
    *bitPerSmpl = info[6];
    *numChan = info[7];
    *sfreq = ((info[8] << 24) | (info[9] << 16) | (info[10] << 8) | info[11]);
    *totalSmpl = ((info[12] << 24) | (info[13] << 16) | (info[14] << 8) | info[15]);
    if (*bitPerSmpl == 0) {
        *blkSmpl = 0;
    } else {
        *blkSmpl = ((*blkByte - 2) * 8 / *bitPerSmpl);
    }
    return 0;
}

int ADX_DecodeInfoExADPCM2(u8* info, int size, s16* cutoff)
{
    if (size < 0x12)
        return -1;
    if (((ADXINFO*)info)->sync != 0x8000)
        return -2;
    if (((ADXINFO*)info)->hdrSize < 0xE)
        return -1;
    *cutoff = ((ADXINFO*)info)->cutoff;
    return 0;
}

int ADX_DecodeInfoExVer(u8* info, int size, u8* version, u8* flags)
{
    if (size < 0x14)
        return -1;
    if (((ADXINFO*)info)->sync != 0x8000)
        return -2;
    if (((ADXINFO*)info)->hdrSize < 0x10)
        return -1;
    *version = ((ADXINFO*)info)->version;
    *flags = ((ADXINFO*)info)->flags;
    return 0;
}

int ADX_DecodeInfoExIdly(u8* info, int size, s16* dly1, s16* dly2)
{
    int err = 0;
    u8 ch;
    if (size < 0x14) {
        err = -1;
    } else if (((ADXINFO*)info)->sync != 0x8000) {
        err = -2;
    } else if (((ADXINFO*)info)->hdrSize < 0x10) {
        err = -1;
    } else {
        ch = ((ADXINFO*)info)->version;
        err = 0;
    }
    if (err != 0)
        return -1;
    if (ch >= 4) {
        if (size < 0x20)
            return -1;
        if (((ADXINFO*)info)->sync != 0x8000)
            return -2;
        if (((ADXINFO*)info)->hdrSize < 0x1C)
            return -1;
        *dly1 = ((ADXINFO*)info)->dly[0][0];
        *dly2 = ((ADXINFO*)info)->dly[0][1];
        *(dly1 + 1) = ((ADXINFO*)info)->dly[1][0];
        *(dly2 + 1) = ((ADXINFO*)info)->dly[1][1];
    } else {
        *(dly2 + 1) = 0;
        *(dly1 + 1) = 0;
        *dly2 = 0;
        *dly1 = 0;
    }
    return 0;
}

int ADX_DecodeInfoExLoop(u8* info, int size, s32* insNsmpl, s16* numLoop,
                         s16* type, s32* startPos, s32* startOfst, s32* endPos, s32* endOfst)
{
    int err = 0;
    int minSize;
    int off;
    u8 ch;
    *numLoop = 0;
    if (size < 0x14) {
        err = -1;
    } else if (((ADXINFO*)info)->sync != 0x8000) {
        err = -2;
    } else if (((ADXINFO*)info)->hdrSize < 0x10) {
        err = -1;
    } else {
        ch = ((ADXINFO*)info)->version;
        err = 0;
    }
    if (err != 0)
        return err;
    {
        minSize = 0x30;
        if (ch == 4)
            minSize = 0x3C;
        if (size < minSize)
            return -1;
        if (((ADXINFO*)info)->sync != 0x8000)
            return -2;
        if (((ADXINFO*)info)->hdrSize < minSize - 4)
            return -1;
        {
            off = 0x14;
            if (ch == 4)
                off = 0x20;
            const ADXINFO_LOOP* loop;
            *insNsmpl = ((const ADXINFO_LOOP*)(info + off))->insNsmpl;
            loop = (const ADXINFO_LOOP*)((u32)off + (u32)info);
            *numLoop = loop->numLoop;
            if (*numLoop != 1)
                return -2;
            *type = loop->type;
            *startPos = loop->startPos;
            *startOfst = loop->startOfst;
            *endPos = loop->endPos;
            *endOfst = loop->endOfst;
        }
    }
    return 0;
}

int ADX_DecodeInfoAinf(u8* info, int size, s32* len, u8* id, s16* outVol, s16* pan)
{
    int err;
    int minSize;
    u8 ch;
    *len = 0;
    if (size < 0x14) {
        err = -1;
    } else if (((ADXINFO*)info)->sync != 0x8000) {
        err = -2;
    } else if (((ADXINFO*)info)->hdrSize < 0x10) {
        err = -1;
    } else {
        ch = ((ADXINFO*)info)->version;
        err = 0;
    }
    if (err != 0)
        return err;
    {
        minSize = 0x3C;
        if (ch == 4)
            minSize = 0x48;
        if (size < minSize)
            return -1;
        if (((ADXINFO*)info)->sync != 0x8000)
            return -2;
        if (((ADXINFO*)info)->hdrSize < minSize - 4)
            return -1;
        {
            int off = 0x14;
            if (ch == 4)
                off = 0x20;
            const ADXINFO_LOOP* loop = (const ADXINFO_LOOP*)((u32)off + (u32)info);
            off += 4;
            if (loop->numLoop != 0)
                off += 0x14;
            {
                const ADXINFO_AINF* ainf;
                const u8* p = info + off;
                u32 tag = ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
                if (tag != ADXINFO_AINF_TAG)
                    return -2;
                *len = ((const ADXINFO_AINF*)p)->len;
                memcpy(id, ((const ADXINFO_AINF*)p)->id, 0x10);
                ainf = (const ADXINFO_AINF*)((u32)off + (u32)info);
                *outVol = ainf->outVol;
                *pan = ainf->pan[0];
                *(pan + 1) = ainf->pan[1];
            }
        }
    }
    return 0;
}

int ADX_DecodeFooter(u8* info, int size, s16* len) {
    if (size < 0x10) return -1;
    if (((ADXINFO*)info)->sync != 0x8001) return -2;
    *len = ((ADXINFO*)info)->hdrSize + 4;
    return 0;
}

/* Trailer of the ADX coefficient literal pool: CRI copyright tag. */
const char adxdcd_copyright[8] = "(c)CRI";

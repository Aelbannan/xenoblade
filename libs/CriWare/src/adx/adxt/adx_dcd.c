// adx_dcd.c - ADX decode info parsing (CriWare ADX)
// Retail .text slice: 0x8038CD48..0x8038D40C

#include <harness_catalog.h>
#include <math.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxt/adx_dcd.h"

// ADX coefficient constant pool (retail .rodata 0x80517468, size 0x30):
//   [0] f32  2*pi
//   [1] f64  2.0
//   [2] f32  1.0
//   [3] f32  4096.0
//   [4] f32  2.0
//   [5] f64  0x4330000080000000 (u32->double magic)
void ADX_GetCoefficient(int highpass_frequency, int sample_rate, s16* coef1_ptr, s16* coef2_ptr)
{
    float f21;
    float f20;
    float r;
    f21 = (float)cos((6.2831855f * highpass_frequency) / sample_rate);
    f21 = (float)sqrt(2.0) - f21;
    f20 = (float)sqrt(2.0) - 1.0f;
    r = (f21 - (float)sqrt((f21 + f20) * (f21 - f20))) / f20;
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
    if (*(u16*)info != 0x8000)
        return -2;
    if (*(s16*)(info + 2) < 0xE)
        return -1;
    *cutoff = *(s16*)(info + 0x10);
    return 0;
}

int ADX_DecodeInfoExVer(u8* info, int size, u8* version, u8* flags)
{
    if (size < 0x14)
        return -1;
    if (*(u16*)info != 0x8000)
        return -2;
    typedef struct ADXDecodeInfoHeader {
        u16 format;
        s16 version;
    } ADXDecodeInfoHeader;
    if (((ADXDecodeInfoHeader*)info)->version < 0x10)
        return -1;
    *version = info[0x12];
    *flags = info[0x13];
    return 0;
}

int ADX_DecodeInfoExIdly(u8* info, int size, s16* dly1, s16* dly2)
{
    int err = 0;
    u8 ch;
    if (size < 0x14) {
        err = -1;
    } else if (*(u16*)info != 0x8000) {
        err = -2;
    } else if (*(s16*)(info + 2) < 0x10) {
        err = -1;
    } else {
        ch = info[0x12];
        err = 0;
    }
    if (err != 0)
        return -1;
    if (ch >= 4) {
        if (size < 0x20)
            return -1;
        if (*(u16*)info != 0x8000)
            return -2;
        if (*(s16*)(info + 2) < 0x1C)
            return -1;
        *dly1 = *(s16*)(info + 0x18);
        *dly2 = *(s16*)(info + 0x1A);
        *(dly1 + 1) = *(s16*)(info + 0x1C);
        *(dly2 + 1) = *(s16*)(info + 0x1E);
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
    } else if (*(u16*)info != 0x8000) {
        err = -2;
    } else if (*(s16*)(info + 2) < 0x10) {
        err = -1;
    } else {
        ch = info[0x12];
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
        if (*(u16*)info != 0x8000)
            return -2;
        if (*(s16*)(info + 2) < minSize - 4)
            return -1;
        {
            off = 0x14;
            if (ch == 4)
                off = 0x20;
            *insNsmpl = *(s16*)(info + off);
            const u8* p = (u8*)((u32)off + (u32)info);
            {
                s16 loop = *(s16*)(p + 2);
                *numLoop = loop;
                if (loop != 1)
                    return -2;
            }
            *type = *(s16*)(p + 6);
            *startPos = *(s32*)(p + 8);
            *startOfst = *(s32*)(p + 0xC);
            *endPos = *(s32*)(p + 0x10);
            *endOfst = *(s32*)(p + 0x14);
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
    } else if (*(u16*)info != 0x8000) {
        err = -2;
    } else if (*(s16*)(info + 2) < 0x10) {
        err = -1;
    } else {
        ch = info[0x12];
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
        if (*(u16*)info != 0x8000)
            return -2;
        if (*(s16*)(info + 2) < minSize - 4)
            return -1;
        {
            int off = 0x14;
            if (ch == 4)
                off = 0x20;
            const u8* p = (u8*)((u32)off + (u32)info);
            off += 4;
            if (*(s16*)(p + 2) != 0)
                off += 0x14;
            {
                const u8* p2 = info + off;
                u32 tag = ((u32)p2[0] << 24) | ((u32)p2[1] << 16) | ((u32)p2[2] << 8) | p2[3];
                if (tag != 0x41494E46)
                    return -2;
                *len = *(s32*)(p2 + 4);
                memcpy(id, p2 + 8, 0x10);
                const u8* tail = (u8*)((u32)off + (u32)info);
                *outVol = *(s16*)(tail + 0x18);
                *pan = *(s16*)(tail + 0x1C);
                *(pan + 1) = *(s16*)(tail + 0x1E);
            }
        }
    }
    return 0;
}

int ADX_DecodeFooter(u8* info, int size, s16* len) {
    if (size < 0x10) return -1;
    if (*(u16*)info != 0x8001) return -2;
    *len = *(s16*)(info + 2) + 4;
    return 0;
}

/* Trailer of the ADX coefficient literal pool: CRI copyright tag. */
const char adxdcd_copyright[8] = { 0x28, 0x63, 0x29, 0x43, 0x52, 0x49, 0x00, 0x00 };

// Unpacks an ADX header.
// libs/CriWare/src/adx/ahx/adx_hdr.c

#include <types.h>
#include "libs/CriWare/src/adx/ahx/adx_hdr.h"

#define ADXHDR_GET16(p) (((p)[0] << 8) | (p)[1])
#define ADXHDR_GET32(p) (((u32)(p)[0] << 24) | ((u32)(p)[1] << 16) | ((u32)(p)[2] << 8) | (p)[3])

void adxhdr_get_base_info(u8* data, ADXHDR* hdr) {
    hdr->encoding = data[0];
    hdr->blkByte = data[1];
    hdr->bitPerSmpl = data[2];
    hdr->numChan = data[3];
    hdr->sfreq = ADXHDR_GET32(data + 4);
    hdr->totalSmpl = ADXHDR_GET32(data + 8);
    hdr->cutoff = ADXHDR_GET16(data + 12);
    hdr->version = data[14];
    hdr->flags = data[15];
}

void adxhdr_get_ply_prm(u8* data, ADXHDR_PLYPRM* prm) {
    if ((prm->field_0x00 = ADXHDR_GET16(data)) > 0) {
        prm->field_0x02 = ADXHDR_GET16(data + 2);
    }
    if ((prm->flag0 = data[4]) > 0) {
        prm->val0 = data[5];
    }
    if ((prm->flag1 = data[6]) > 0) {
        prm->val1 = data[7];
    }
    if ((prm->flag2 = data[8]) > 0) {
        prm->val2 = data[9];
    }
    if ((prm->flag3 = data[10]) > 0) {
        prm->val3 = data[11];
    }
}

s32 ADX_DecodeHeader(u8* data, s32 size, s32* hdrSize, ADXHDR* hdr) {
    u8* p;
    s32 rest;
    s32 i;

    if (hdrSize != NULL) {
        *hdrSize = 0;
    }
    if (size < 4) return -1;
    if ((u16)ADXHDR_GET16(data) != 0x8000) return -4;

    rest = ADXHDR_GET16(data + 2);
    if (hdrSize != NULL) *hdrSize = rest;
    if (hdr == NULL) return 0;

    if (size < rest + 4) return -2;
    if (rest - 6 < 16) return -2;

    adxhdr_get_base_info(data + 4, hdr);
    p = data + 0x14;
    rest -= 0x16;
    if (hdr->version == 4) {
        p += 12;
        rest -= 12;
    }

    if (rest < 4) return 0;
    hdr->numLoop = ADXHDR_GET16(p + 2);
    p += 4;

    if (rest < hdr->numLoop * 20) return 0;
    /* BUG: p does not advance, so every loop entry is read from the same 20 bytes */
    for (i = 0; i < hdr->numLoop; i++) {
        hdr->loop[i].no = ADXHDR_GET16(p);
        hdr->loop[i].type = ADXHDR_GET16(p + 2);
        hdr->loop[i].startPos = ADXHDR_GET32(p + 4);
        hdr->loop[i].startOfst = ADXHDR_GET32(p + 8);
        hdr->loop[i].endPos = ADXHDR_GET32(p + 12);
        hdr->loop[i].endOfst = ADXHDR_GET32(p + 16);
    }
    rest -= hdr->numLoop * 20;

    for (i = 0; i < hdr->numChan; i++) {
        if (rest < 12) return 0;
        adxhdr_get_ply_prm(p, &hdr->plyPrm[i]);
        p += 12;
        rest -= 12;
    }
    return 0;
}

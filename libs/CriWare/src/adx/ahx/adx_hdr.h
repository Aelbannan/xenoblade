#ifndef CRIWARE_ADX_HDR_H
#define CRIWARE_ADX_HDR_H

#include <types.h>

/* Play parameters of one channel.  Each value is preceded by a flag byte. */
typedef struct ADXHDR_PLYPRM {
    s16 field_0x00;
    s16 field_0x02; /* only read when field_0x00 > 0 */
    s8 flag0;       /* 0x04 */
    u8 val0;        /* 0x05 */
    s8 flag1;       /* 0x06 */
    u8 val1;        /* 0x07 */
    s8 flag2;       /* 0x08 */
    u8 val2;        /* 0x09 */
    s8 flag3;       /* 0x0A */
    u8 val3;        /* 0x0B */
} ADXHDR_PLYPRM;    /* 0x0C */

typedef struct ADXHDR_LOOP {
    u16 no;         /* 0x00 */
    u16 type;       /* 0x02 */
    u32 startPos;   /* 0x04 */
    u32 startOfst;  /* 0x08 */
    u32 endPos;     /* 0x0C */
    u32 endOfst;    /* 0x10 */
} ADXHDR_LOOP;      /* 0x14 */

/* An ADX header unpacked by ADX_DecodeHeader() */
typedef struct ADXHDR {
    u8 encoding;            /* 0x00 */
    u8 blkByte;             /* 0x01 */
    u8 bitPerSmpl;          /* 0x02 */
    s8 numChan;             /* 0x03 */
    u32 sfreq;              /* 0x04 */
    u32 totalSmpl;          /* 0x08 */
    u16 cutoff;             /* 0x0C */
    s16 numLoop;            /* 0x0E */
    ADXHDR_LOOP loop[1];    /* 0x10 */
    ADXHDR_PLYPRM plyPrm[2]; /* 0x24 one per channel */
    s8 version;             /* 0x3C */
    s8 flags;               /* 0x3D */
} ADXHDR;                   /* 0x40 */

s32 ADX_DecodeHeader(u8* data, s32 size, s32* hdrSize, ADXHDR* hdr);

#endif

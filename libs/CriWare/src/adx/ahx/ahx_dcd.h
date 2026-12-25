#ifndef CRIWARE_AHX_DCD_H
#define CRIWARE_AHX_DCD_H

#include "libs/CriWare/src/adx/ahx/ahx_bsr.h"
#include <types.h>
#include "libs/CriWare/src/adx/ahx/adx_hdr.h"
#include "libs/CriWare/src/adx/ahx/ahx_atbl.h"
#include "libs/CriWare/src/adx/ahx/ahx_sbf.h"

#define AHXDCD_MAX_CH 2
#define AHXDCD_NUM_LEV 32

/* MPEG audio frame header, field by field as read from the bit stream */
typedef struct AHXDCD_BHDR {
    s32 id;            /* 0x00 1 = MPEG-1 */
    s32 layer;         /* 0x04 4 - (2 bits) */
    s32 protect;       /* 0x08 inverted bit: 1 = CRC follows */
    s32 bitRate;       /* 0x0C 4 bits: bit rate code */
    s32 sfreq;         /* 0x10 2 bits: sampling frequency code */
    s32 padding;       /* 0x14 1 bit */
    s32 priv;          /* 0x18 1 bit */
    s32 mode;          /* 0x1C 2 bits: 1 = joint stereo, 3 = mono */
    s32 modeExt;       /* 0x20 2 bits: joint stereo bound code */
    s32 copyright;     /* 0x24 1 bit */
    s32 original;      /* 0x28 1 bit */
    s32 emphasis;      /* 0x2C 2 bits */
} AHXDCD_BHDR;         /* 0x30 */

/* What the frame decoder works from */
typedef struct AHXDCD_INF {
    s32 hdrValid;      /* 0x00 numCh and sfreq come from the ADX header */
    s32 numCh;         /* 0x04 */
    s32 sfreq;         /* 0x08 */
    s32 totalSmpl;     /* 0x0C */
    s32 maxLev;        /* 0x10 number of coded levels */
    s32 bound;         /* 0x14 first level the channels share */
    ATblEntry* atbl;   /* 0x18 quantisers of each level */
    ADXHDR_PLYPRM plyPrm[2]; /* 0x1C */
    s16 key[4];        /* 0x34 */
} AHXDCD_INF;          /* 0x3C */

typedef struct AHXDCD {
    f32 (*pcm)[3][AHXDCD_NUM_LEV]; /* 0x000 dequantised samples, 32-byte aligned */
    u8 pcmBuf[0x340];              /* 0x004 space for pcm */
    f32* mtbl;                     /* 0x344 scale factor multipliers */
    s8 field_0x348;                /* 0x348 */
    s8 hdrDecoded;                 /* 0x349 a frame header has been decoded */
    u8 field_0x34a;                /* 0x34A */
    s8 outBps;                     /* 0x34B */
    s32 part;                      /* 0x34C granule of the frame, 12 = end */
    AHXBSR* bsr;                   /* 0x350 */
    AHXSBF* sbf;                   /* 0x354 */
    AHXDCD_BHDR bhdr;              /* 0x358 */
    AHXDCD_INF inf;                /* 0x388 */
    s32 bitalloc[AHXDCD_MAX_CH][AHXDCD_NUM_LEV];  /* 0x3C4 */
    s32 scfsi[AHXDCD_MAX_CH][AHXDCD_NUM_LEV];     /* 0x4C4 */
    s32 scale[AHXDCD_MAX_CH][3][AHXDCD_NUM_LEV];  /* 0x5C4 */
    u8 field_0x8c4[0x300];         /* 0x8C4 */
    s16 extPrm[4];                 /* 0xBC4 key given by the caller */
} AHXDCD;                          /* 0xBCC */

void AHXSJD_SetupAtbl(ATblEntry* tbl, s32 size);
void AHXSJD_SetupMtbl(f32* tbl, s32 size);
void AHXSJD_SetupFtbl(f32* tbl, s32 size);
void AHXSJD_SetupWtbl(f32* tbl, s32 size);

void AHXDCD_SetupAtbl(ATblEntry* tbl, s32 size);
s32 AHXCMN_SetAlcInfTbl(s32 no, ATblEntry** atbl);

void AHXDCD_Init(void);
void AHXDCD_Finish(void);
AHXDCD* AHXDCD_Create(void* work, s32 size);
void AHXDCD_Destroy(AHXDCD* dcd);
void AHXDCD_Reset(AHXDCD* dcd);
void AHXDCD_SetBsr(AHXDCD* dcd, AHXBSR* bsr);
void AHXDCD_DecodeHeader(AHXDCD* dcd);
s32 AHXDCD_DecodeFrmHdr(AHXDCD* dcd);
s32 AHXDCD_IsEof(AHXDCD* dcd);
s32 AHXDCD_DecodeData(AHXDCD* dcd, s16* out, s32 ofst, s32 numSmpl);
s32 AHXDCD_GetOutBps(AHXDCD* dcd);
s32 AHXDCD_GetOutSmpl(AHXDCD* dcd);
s32 AHXDCD_GetTotalNumSmpl(AHXDCD* dcd);
void AHXDCD_SetExtPrm(AHXDCD* dcd, s16* key);

#endif

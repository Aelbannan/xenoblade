#ifndef CRIWARE_AHX_BSR_H
#define CRIWARE_AHX_BSR_H

#include "libs/CriWare/src/adx/sj/sj.h"

/* AHXBSR: bit reader on the data line of a stream joint */
typedef struct AHXBSR {
    s32 used;              /* 0x00 */
    SJ sj;                 /* 0x04 */
    s32 bitBuf;            /* 0x08 */
    s32 bitCnt;            /* 0x0C */
    s32 position;          /* 0x10 bits read */
    s32 bufSize;           /* 0x14 both lines of the joint together */
    s32 bufSizeWords;      /* 0x18 */
    SJCK ck;               /* 0x1C */
    s32 dataRemain;        /* 0x24 */
    u8* dataPtr;           /* 0x28 */
} AHXBSR;                  /* 0x2C */

AHXBSR* AHXBSR_Create(SJ sj, void* work, s32 size);
void AHXBSR_Destroy(AHXBSR* bsr);
void AHXBSR_Restruct(AHXBSR* bsr, SJ sj);
s32 AHXBSR_IsDataAvailable(AHXBSR* bsr, s32 bits);
s32 AHXBSR_GetBitStm(AHXBSR* bsr, s32 bits);
s32 AHXBSR_Tell(AHXBSR* bsr);
s32 AHXBSR_SearchSync(AHXBSR* bsr);

#endif

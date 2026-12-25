#ifndef CRIWARE_AHX_SJD_H
#define CRIWARE_AHX_SJD_H

#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/adx/ahx/ahx_dcd.h"
#include "libs/CriWare/src/adx/ahx/ahx_bsr.h"

/* Same callback as ADXSJD_EntryFltFunc(): the samples just decoded */
typedef void (*AHXSJD_FLTFUNC)(void* obj, s32 ch, u8* data, s32 nbyte);

/* AHXSJD: AHX decoder between an input and an output stream joint */
typedef struct AHXSJD {
    AHXDCD* dcd;           /* 0x00 */
    AHXBSR* bsr;           /* 0x04 */
    u8 used;               /* 0x08 */
    s8 stat;               /* 0x09 0 stop, 1 header, 2 decoding, 3 end */
    u8 numChan;            /* 0x0A */
    u32 termSupply;        /* 0x0C */
    SJ inSj;               /* 0x10 */
    SJ outSj[2];           /* 0x14 */
    s32 field_0x1c;        /* 0x1C */
    s32 decTotal;          /* 0x20 samples decoded, the ones held back included */
    s32 decDtLen;          /* 0x24 bytes read */
    s32 decNumSmpl;        /* 0x28 samples put out of the current stream */
    s32 lnkNumSmpl;        /* 0x2C samples of the linked streams before it */
    s32 totalDecSmpl;      /* 0x30 samples decoded, not reset at a link as decTotal is; not read; name-guess */
    s32 maxDecSmpl;        /* 0x34 */
    u32 lnkSw;             /* 0x38 */
    s32 trapNumSmpl;       /* 0x3C samples until trapFunc is called, -1 = never */
    s32 trapCnt;           /* 0x40 */
    s32 trapDtLen;         /* 0x44 not used, see ADXSJD */
    u32 field_0x48;        /* 0x48 */
    void (*trapFunc)(void* obj); /* 0x4C */
    void* trapObj;         /* 0x50 */
    AHXSJD_FLTFUNC fltFunc;/* 0x54 */
    void* fltObj;          /* 0x58 */
} AHXSJD;                  /* 0x5C */

void AHXSJD_Init(void);
void AHXSJD_Finish(void);
AHXSJD* AHXSJD_Create(SJ inSj, s32 numChan, SJ* outSj, void* work, s32 workSize);
void AHXSJD_Destroy(AHXSJD* sjd);
s32 AHXSJD_GetStat(AHXSJD* sjd);
void AHXSJD_SetInSj(AHXSJD* sjd, SJ sj);
void AHXSJD_Start(AHXSJD* sjd);
void AHXSJD_Stop(AHXSJD* sjd);
void AHXSJD_ExecHndl(AHXSJD* sjd);
s32 AHXSJD_GetDecDtLen(AHXSJD* sjd);
s32 AHXSJD_GetDecNumSmpl(AHXSJD* sjd);
void AHXSJD_EntryFltFunc(AHXSJD* sjd, AHXSJD_FLTFUNC func, void* obj);
void AHXSJD_SetExtPrm(AHXSJD* sjd, s16* key);
void AHXSJD_SetDecSmpl(AHXSJD* sjd, s32 nsmpl);
void AHXSJD_TermSupply(AHXSJD* sjd);
void AHXSJD_SetLnkSw(AHXSJD* sjd, s32 sw);

#endif

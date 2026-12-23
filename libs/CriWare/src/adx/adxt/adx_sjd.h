#ifndef CRIWARE_ADX_SJD_H
#define CRIWARE_ADX_SJD_H

#include <types.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"

typedef void (*ADXSJD_TRAPFUNC)(void* obj);
typedef void (*ADXSJD_FLTFUNC)(void* obj, s32 fmt, s32 nch, s32 sfreq, s32 nsmpl);
typedef void (*ADXSJD_DATACB)(void* obj, s32 ch, u8* data, s32 nbyte);

/*
 * One of the 16 stream-decoder handles ADXSJD_Create() carves out of the
 * module work area.  A handle owns the ADXB decoder it created, the input SJ
 * it pulls coded data from, one output SJ per channel and the chunk that is
 * currently staged for the decoder.
 */
typedef struct ADXSJD {
    s8   inUse;            /* 0x00 1 = handle in use */
    s8   status;           /* 0x01 decoder state */
    s8   numChan;          /* 0x02 channel count */
    s8   ahxFlag;          /* 0x03 stream carries an AHX footer */
    ADXB* adxb;            /* 0x04 bound ADXB handle */
    SJ   inSj;             /* 0x08 input stream journal */
    SJ   chan[2];          /* 0x0c per-channel output SJs (numChan used) */
    SJCK chunk;            /* 0x14 chunk staged for the decoder */
    SJCK chanChunk[2];     /* 0x1c per-channel chunk handed to the SJ writes */
    s32  totalSmpl;        /* 0x2c decoded samples so far */
    s32  totalDtLen;       /* 0x30 coded bytes so far */
    s32  decPos;           /* 0x34 decoder position in samples */
    s32  maxDecSmpl;       /* 0x38 ADXSJD_SetMaxDecSmpl */
    s32  trapNumSmpl;      /* 0x3c trap point, -1 = none */
    s32  trapCnt;          /* 0x40 samples decoded at the trap point */
    s32  trapDtLen;        /* 0x44 coded bytes decoded at the trap point */
    ADXSJD_TRAPFUNC trapFunc; /* 0x48 trap callback */
    void* trapObj;         /* 0x4c */
    ADXSJD_FLTFUNC fltFunc; /* 0x50 stream-property filter callback */
    void* fltObj;          /* 0x54 */
    ADXSJD_DATACB dataCb;  /* 0x58 decoded-data callback */
    void* dataCbObj;       /* 0x5c */
    u8   spsd[0x40];       /* 0x60 inline SPSD information */
    s32  hdrLen;           /* 0xa0 coded bytes consumed by the header */
    u32  lnkSw;            /* 0xa4 link switch */
    s32  insertCnt;        /* 0xa8 samples still to insert */
    s32  discardCnt;       /* 0xac samples still to discard */
    s32  pcmLoop;          /* 0xb0 non-zero keeps looping PCM alive */
} ADXSJD;                  /* 0xb4 */

/* adx_sjd.c */
void ADXSJD_Init(void);
void ADXSJD_Finish(void);
ADXSJD* ADXSJD_Create(SJ inSj, s32 numChan, SJ* chan);
void ADXSJD_Destroy(ADXSJD* self);
s32 ADXSJD_GetStat(ADXSJD* self);
void ADXSJD_SetInSj(ADXSJD* self, SJ sj);
void ADXSJD_SetMaxDecSmpl(ADXSJD* self, s32 nsmpl);
void ADXSJD_TermSupply(ADXSJD* self);
void ADXSJD_Start(ADXSJD* self);
void ADXSJD_Stop(ADXSJD* self);
void ADXSJD_ExecHndl(ADXSJD* self);
void ADXSJD_ExecServer(void);
s32 ADXSJD_GetDecDtLen(ADXSJD* self);
s32 ADXSJD_GetDecNumSmpl(ADXSJD* self);
void ADXSJD_SetDecPos(ADXSJD* self, s32 pos);
void ADXSJD_SetLnkSw(ADXSJD* self, s32 sw);
void ADXSJD_SetDefFmt(ADXSJD* self, void* fmt);
void ADXSJD_EntryFltFunc(ADXSJD* self, ADXSJD_FLTFUNC func, void* obj);
void ADXSJD_EntryTrapFunc(ADXSJD* self, ADXSJD_TRAPFUNC func, void* obj);
void ADXSJD_SetTrapNumSmpl(ADXSJD* self, s32 nsmpl);
void ADXSJD_SetTrapCnt(ADXSJD* self, s32 cnt);
void ADXSJD_SetTrapDtLen(ADXSJD* self, s32 len);
s32 ADXSJD_GetFormat(ADXSJD* self);
s32 ADXSJD_GetSfreq(ADXSJD* self);
s32 ADXSJD_GetNumChan(ADXSJD* self);
s32 ADXSJD_GetOutBps(ADXSJD* self);
s32 ADXSJD_GetBlkSmpl(ADXSJD* self);
s32 ADXSJD_GetTotalNumSmpl(ADXSJD* self);
s32 ADXSJD_GetNumLoop(ADXSJD* self);
s32 ADXSJD_GetLpStartPos(ADXSJD* self);
s32 ADXSJD_GetLpStartOfst(ADXSJD* self);
s32 ADXSJD_GetLpEndPos(ADXSJD* self);
s32 ADXSJD_GetLpEndOfst(ADXSJD* self);
s16 ADXSJD_GetDefOutVol(ADXSJD* self);
s16 ADXSJD_GetDefPan(ADXSJD* self, s32 ch);
u8* ADXSJD_GetSpsdInfo(ADXSJD* self);
void ADXSJD_TakeSnapshot(ADXSJD* self);
void ADXSJD_RestoreSnapshot(ADXSJD* self);

#endif

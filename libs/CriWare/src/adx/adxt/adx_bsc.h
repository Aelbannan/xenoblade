#ifndef CRIWARE_ADX_BSC_H
#define CRIWARE_ADX_BSC_H

#include <types.h>

#include "libs/CriWare/src/adx/adxt/adx_xpnd.h"
#include "libs/CriWare/src/adx/sj/sj.h"

/* Where the next block goes: returns the PCM buffer and stores the write
 * position in it, the room behind that position and the number of samples up
 * to the next trap, all in samples. */
typedef s16* (*ADXB_GETWR)(void* obj, s32* wpos, s32* nroom, s32* ntrap);
/* One block is done: ndata coded bytes became nsmpl samples. */
typedef void (*ADXB_ADDWR)(void* obj, s32 ndata, s32 nsmpl);
typedef void (*ADXB_WRCB)(void* obj, s32 ndata, s32 nbyte);

/* ADXB.stat */
#define ADXB_STAT_STOP   0
#define ADXB_STAT_START  1
#define ADXB_STAT_DECODE 2
#define ADXB_STAT_END    3

/* ADXB.fmt */
#define ADXB_FMT_ADX  0
#define ADXB_FMT_WAV  1
#define ADXB_FMT_SPSD 2
#define ADXB_FMT_AIFF 3
#define ADXB_FMT_AU   4
#define ADXB_FMT_AHX  10

struct AHXSJD;

/*
 * One of the 16 ADXB decoder handles.  ADXB_Create() carves a handle out of the
 * module work array, creates the ADXPD decoder object it owns and records the
 * PCM buffer the application supplied.  The fields at 0x4c-0x74 describe the
 * block being decoded; they are seeded from the header information and from
 * the get-write-position callback.
 */
typedef struct ADXB {
    s16  used;             /* 0x00 1 = handle in use */
    s16  hdrDone;          /* 0x02 1 = header decoded */
    s32  stat;             /* 0x04 ADXB_STAT_* */
    ADXPD* pd;             /* 0x08 ADPCM decoder object */
    s8   encoding;         /* 0x0c codec/encoding id of the stream */
    s8   bitPerSmpl;       /* 0x0d bits per sample */
    s8   numChan;          /* 0x0e channel count */
    s8   blkByte;          /* 0x0f bytes per coded block */
    s32  blkSmpl;          /* 0x10 samples per coded block */
    s32  sfreq;            /* 0x14 sample rate */
    s32  totalSmpl;        /* 0x18 total sample count */
    s16  coefPos;          /* 0x1c ADPCM coefficient set */
    s16  field_0x1e;       /* 0x1e */
    s32  lpInsNsmpl;       /* 0x20 loop inserted samples */
    s16  numLoop;          /* 0x24 loop count */
    s16  lpType;           /* 0x26 loop type */
    s32  lpStartPos;       /* 0x28 loop start position */
    s32  lpStartOfst;      /* 0x2c loop start offset */
    s32  lpEndPos;         /* 0x30 loop end position */
    s32  lpEndOfst;        /* 0x34 loop end offset */
    s32  maxChan;          /* 0x38 channels the application asked for */
    s16* pcmBuf;           /* 0x3c decoded PCM buffer */
    s32  pcmBufSmpl;       /* 0x40 its size in samples */
    s32  pcmBufDist;       /* 0x44 samples between the two channels */
    const u8* data;        /* 0x48 coded data handed to ADXB_EntryData */
    s32  maxBlks;          /* 0x4c blocks in that data */
    s32  decNumChan;       /* 0x50 channel count */
    s32  decBlkByte;       /* 0x54 bytes per block */
    s32  decBlkSmpl;       /* 0x58 samples per block */
    s16* decBuf;           /* 0x5c PCM buffer */
    s32  decBufSmpl;       /* 0x60 its size in samples */
    s32  decBufDist;       /* 0x64 samples between the two channels */
    s32  wrPos;            /* 0x68 write position in samples */
    s32  wrRoom;           /* 0x6c room behind the write position */
    s32  wrTrap;           /* 0x70 samples up to the next trap */
    s32  field_0x74;       /* 0x74 */
    ADXB_GETWR getWr;      /* 0x78 get-write-position callback */
    void* getWrObj;        /* 0x7c its object */
    ADXB_ADDWR addWr;      /* 0x80 block-done callback */
    void* addWrObj;        /* 0x84 its object */
    s32  readSmpl;         /* 0x88 samples read out so far */
    s32  decPos;           /* 0x8c write position of the default callbacks */
    s32  decNumSmpl;       /* 0x90 samples decoded by the last block */
    s32  decDtLen;         /* 0x94 data length decoded by the last block */
    s16  fmt;              /* 0x98 ADXB_FMT_* */
    s16  defFmt;           /* 0x9a */
    s16  fmtSub;           /* 0x9c sample format: 0 16-bit, 1 8-bit, 2 4-bit (WAV) or u-law (AU) */
    s16  field_0x9e;       /* 0x9e */
    s16  key[3];           /* 0xa0 decode keys */
    s16  extPrm[3];        /* 0xa6 extended decoder parameters */
    u32  lnkSw;            /* 0xac link switch */
    s16  dly[2];           /* 0xb0 decoder delay snapshot */
    s16  dly2[2];          /* 0xb4 */
    struct AHXSJD* ahxsjd; /* 0xb8 AHX decoder attached by ADXT_AttachAhx */
    s32  ahxDecSmpl;       /* 0xbc ADXB_SetAhxDecSmpl */
    s32  ahxNumExec;       /* 0xc0 AHX blocks to decode per call */
    s32  ainfLen;          /* 0xc4 AINF chunk length */
    u8   loopTbl[0x10];    /* 0xc8 loop bookkeeping */
    s16  defOutVol;        /* 0xd8 default output volume */
    s16  defPan[2];        /* 0xda default pan */
    void* pl2;             /* 0xe0 Pro Logic II encoder object */
    u8   field_0xe4[0x08]; /* 0xe4 */
    u8   version;          /* 0xec stream version */
    u8   flags;            /* 0xed stream flags */
    u8   field_0xee[0x02]; /* 0xee */
    s32  prevDecDtLen;     /* 0xf0 data length reported by the previous block */
    s32  field_0xf4;       /* 0xf4 */
    ADXB_WRCB wrCb;        /* 0xf8 decoded-data callback */
    void* wrCbObj;         /* 0xfc its object */
} ADXB;                    /* 0x100 */

/* adx_bsc.c */
/* Hooks of the AHX decoder and of the Pro Logic II encoder. */
extern void (*ahxsetextfunc)(struct AHXSJD* ahxsjd, s16* key);
extern void (*pl2encodefunc)(ADXB* self, s16 smpl, s16* out1, s16* out2);
extern void (*pl2resetfunc)(ADXB* self);

s32 ADXB_GetDecErrMode(void);
void ADXB_Init(void);
ADXB* ADXB_Create(s32 maxChan, s16* pcmBuf, s32 bufSmpl, s32 bufDist);
void ADXB_Destroy(ADXB* self);
s32 ADXB_DecodeHeaderAdx(ADXB* self, u8* data, s32 size);
void ADXB_SetDefFmt(ADXB* self, void* fmt);
void ADXB_SetDefPrm(ADXB* self);
s32 ADXB_DecodeHeader(ADXB* self, u8* data, s32 size);
void ADXB_EntryGetWrFunc(ADXB* self, ADXB_GETWR func, void* obj);
s16* ADXB_GetPcmBuf(ADXB* self);
s32 ADXB_GetFormat(ADXB* self);
s32 ADXB_GetSfreq(ADXB* self);
s32 ADXB_GetNumChan(ADXB* self);
s32 ADXB_GetFmtBps(ADXB* self);
s32 ADXB_GetOutBps(ADXB* self);
s32 ADXB_GetBlkSmpl(ADXB* self);
s32 ADXB_GetTotalNumSmpl(ADXB* self);
s32 ADXB_GetNumLoop(ADXB* self);
s32 ADXB_GetLpStartPos(ADXB* self);
s32 ADXB_GetLpStartOfst(ADXB* self);
s32 ADXB_GetLpEndPos(ADXB* self);
s32 ADXB_GetLpEndOfst(ADXB* self);
s32 ADXB_GetAinfLen(ADXB* self);
s16 ADXB_GetDefOutVol(ADXB* self);
s16 ADXB_GetDefPan(ADXB* self, s32 ch);
void ADXB_TakeSnapshot(ADXB* self);
void ADXB_RestoreSnapshot(ADXB* self);
void ADXB_SetLnkSw(ADXB* self, s32 sw);
s32 ADXB_GetStat(ADXB* self);
void ADXB_EntryData(ADXB* self, const u8* data, s32 size);
void ADXB_Start(ADXB* self);
void ADXB_Stop(ADXB* self);
void ADXB_Reset(ADXB* self);
s32 ADXB_GetDecDtLen(ADXB* self);
s32 ADXB_GetDecNumSmpl(ADXB* self);
void ADXB_ExecHndl(ADXB* self);
void ADXB_ResetFmt(ADXB* self);

/* adx_bahx.c */
void ADXB_SetAhxInSj(ADXB* self, SJ sj);
void ADXB_SetAhxDecSmpl(ADXB* self, s32 nsmpl);
void ADXB_ExecOneAhx(ADXB* self);
void ADXB_AhxTermSupply(ADXB* self);

/* adx_bwav.c, adx_bsps.c, adx_baif.c, adx_bau.c */
s32 ADXB_CheckWav(const u8* data);
s32 ADXB_DecodeHeaderWav(ADXB* self, const u8* data, s32 size);
void ADXB_ExecOneWav(ADXB* self);
s32 ADXB_CheckSpsd(const u8* data);
s32 ADXB_DecodeHeaderSpsd(ADXB* self, const u8* data, s32 size);
void ADXB_ExecOneSpsd(ADXB* self);
s32 ADXB_CheckAiff(const u8* data);
s32 ADXB_DecodeHeaderAiff(ADXB* self, u8* data, s32 size);
void ADXB_ExecOneAiff(ADXB* self);
s32 ADXB_CheckAu(const u8* data);
s32 ADXB_DecodeHeaderAu(ADXB* self, u8* data, s32 size);
void ADXB_ExecOneAu(ADXB* self);

/* Primes the decode keys are picked from; the AHX decoder uses them too. */
#define SKG_TBL_SIZE 1024
extern const s16 skg_prim_tbl[];

/* adx_bahx.c: entries of the AHX library, set by ADXT_AttachAhx() */
extern void (*ahxexecfunc)(ADXB* adxb);
extern void (*ahxtermsupplyfunc)(struct AHXSJD* sjd);
extern void (*ahxsetdecsmplfunc)(struct AHXSJD* sjd, s32 nsmpl);
extern void (*ahxsetsjifunc)(struct AHXSJD* sjd, SJ sj);

#endif

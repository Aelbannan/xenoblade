#ifndef CRIWARE_ADX_TLK_H
#define CRIWARE_ADX_TLK_H

#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/adx/adxt/adx_stmc.h"
#include "libs/CriWare/src/adx/adxt/adx_sjd.h"
#include "libs/CriWare/src/adx/adxt/adx_rna.h"
#include "libs/CriWare/src/adx/adxt/adx_amp.h"
#include "libs/CriWare/src/adx/lsc/lsc.h"

#define ADXT_MAX_HN 16
#define ADXT_MAX_CH 2

/* ADXT.stat: ADXT_GetStat() */
#define ADXT_STAT_STOP 0
#define ADXT_STAT_DECINFO 1    /* waiting for the header */
#define ADXT_STAT_PREP 2       /* filling the output buffer */
#define ADXT_STAT_PLAYING 3
#define ADXT_STAT_DECEND 4     /* all decoded, still sounding */
#define ADXT_STAT_PLAYEND 5
#define ADXT_STAT_ERROR 6

/* ADXT.mode: what is being played */
#define ADXT_MODE_FNAME 0
#define ADXT_MODE_AFS 1
#define ADXT_MODE_MEM 2        /* inSj belongs to the handle */
#define ADXT_MODE_SJ 3
#define ADXT_MODE_LSC 4        /* linked streams, fed by lsc */

#define ADXT_PAN_AUTO (-128)

/* One ADXT player, 16 of them in adxt_handle_table */
typedef struct ADXT {
    s8 used;               /* 0x00 */
    s8 stat;               /* 0x01 ADXT_STAT_* */
    s8 mode;               /* 0x02 ADXT_MODE_* */
    s8 maxChan;            /* 0x03 */
    ADXSJD* sjd;           /* 0x04 decoder */
    ADXSTM* stm;           /* 0x08 file reader */
    ADXRNA* rna;           /* 0x0C sound output */
    SJ stmSj;              /* 0x10 what stm fills */
    SJ inSj;               /* 0x14 what sjd reads: stmSj or the caller's */
    SJ outSj[ADXT_MAX_CH]; /* 0x18 decoded samples */
    u8* ibuf;              /* 0x20 buffer of stmSj */
    s32 ibufSize;          /* 0x24 */
    s32 ibufExtra;         /* 0x28 */
    s16* obuf;             /* 0x2C buffers of outSj */
    s32 obufSmpl;          /* 0x30 samples in one of them */
    s32 obufDist;          /* 0x34 samples from one to the next */
    s32 svrFreq;           /* 0x38 server calls a second */
    s16 maxSct;            /* 0x3C sectors in ibuf */
    s16 minSct;            /* 0x3E read again below this */
    s16 outVol;            /* 0x40 0.1 dB */
    s16 outPan[ADXT_MAX_CH]; /* 0x42 */
    s16 outBalance;        /* 0x46 name-guess: adxt_SetOutBalance() */
    s32 maxDecSmpl;        /* 0x48 samples decoded in one server call */
    s32 lpCnt;             /* 0x4C loops played: adxt_GetLpCnt() */
    s32 lpSkipLen;         /* 0x50 bytes from the loop end to the next sector */
    s32 field_0x54;        /* 0x54 */
    s32 field_0x58;        /* 0x58 */
    s32 field_0x5c;        /* 0x5C */
    s16 errCode;           /* 0x60 */
    s32 field_0x64;        /* 0x64 */
    s16 field_0x68;        /* 0x68 */
    s16 field_0x6a;        /* 0x6A */
    s8 lpFlg;              /* 0x6C */
    s8 autoRcvr;           /* 0x6D */
    s8 field_0x6e;         /* 0x6E */
    s8 field_0x6f;         /* 0x6F */
    s8 waitPlay;           /* 0x70 stay in PREP: adxt_SetWaitPlayStart() */
    s8 readyPlay;          /* 0x71 adxt_IsReadyPlayStart() */
    s8 pause;              /* 0x72 */
    s8 starved;            /* 0x73 output stopped because the data ran out */
    ADXAMP* amp;           /* 0x74 */
    SJ ampInSj[ADXT_MAX_CH];  /* 0x78 */
    SJ ampOutSj[ADXT_MAX_CH]; /* 0x80 */
    s32 timeOfst;          /* 0x88 */
    s32 lpEndSct;          /* 0x8C sector the loop ends in */
    s32 trapNumSmpl;       /* 0x90 samples to the next loop trap */
    LSC* lsc;              /* 0x94 */
    s8 lnkSw;              /* 0x98 the next stream follows without a gap */
    s32 svrTime;           /* 0x9C time at svrCnt */
    s32 svrCnt;            /* 0xA0 adxt_tlk_tick_count when playing started */
    s32 lnkNumSmpl;        /* 0xA4 samples of the linked streams before this one */
    s8 stmReq;             /* 0xA8 start stm as soon as it has stopped */
    s8 defVolSw;           /* 0xA9 add volume and pan of the file */
    char* fnameBuf;        /* 0xAC behind ibuf */
    char* fname;           /* 0xB0 arguments of adxt_start_stm() */
    void* dir;             /* 0xB4 */
    s32 ofst;              /* 0xB8 */
    s32 nsct;              /* 0xBC */
    s32 stopDtLen;         /* 0xC0 end after this much data: loop turned off */
} ADXT;                    /* 0xC4 */

/* adx_inis.c */
extern ADXT adxt_handle_table[ADXT_MAX_HN];
extern s32 adxt_tlk_tick_count;        /* vsyncs */
extern s32 adxt_default_pan_disabled;
void ADXT_Init(void);
void ADXT_Finish(void);

/* adx_tlk.c */
ADXT* ADXT_Create(s32 maxChan, void* work, s32 workSize);
ADXT* adxt_Create(s32 maxChan, void* work, s32 workSize);
void ADXT_Destroy(ADXT* adxt);
void adxt_Destroy(ADXT* adxt);
void ADXT_DestroyAll(void);
void adxt_start_sj(ADXT* adxt, SJ sj);
void adxt_start_stm(ADXT* adxt, char* fname, void* dir, s32 ofst, s32 nsct);
void ADXT_StartSj(ADXT* adxt, SJ sj);
void adxt_StopWithoutLsc(ADXT* adxt);
void adxt_Stop(ADXT* adxt);
void ADXT_Stop(ADXT* adxt);
s32 ADXT_GetStat(ADXT* adxt);
void ADXT_GetTime(ADXT* adxt, s32* time, s32* unit);
void adxt_GetTime(ADXT* adxt, s32* time, s32* unit);
s32 ADXT_GetTimeReal(ADXT* adxt);
s32 ADXT_GetNumSmpl(ADXT* adxt);
s32 ADXT_GetSfreq(ADXT* adxt);
s32 ADXT_GetNumChan(ADXT* adxt);
void ADXT_SetOutPan(ADXT* adxt, s32 ch, s32 pan);
void adxt_SetOutPan(ADXT* adxt, s32 ch, s32 pan);
s32 ADXT_GetOutPan(ADXT* adxt, s32 ch);
void ADXT_SetOutVol(ADXT* adxt, s32 vol);
s32 ADXT_GetOutVol(ADXT* adxt);
void ADXT_SetDefSvrFreq(s32 freq);
void ADXT_SetSvrFreq(ADXT* adxt, s32 freq);
s32 ADXT_GetNumSctIbuf(ADXT* adxt);
s32 ADXT_GetNumSmplObuf(ADXT* adxt, s32 ch);
void ADXT_SetAutoRcvr(ADXT* adxt, s32 mode);
void ADXT_ExecServer(void);
void adxt_ExecServer(void);
s32 ADXT_GetErrCode(ADXT* adxt);
void adxt_SetLpFlg(ADXT* adxt, s32 flg);
void ADXT_Pause(ADXT* adxt, s32 sw);
void adxt_Pause(ADXT* adxt, s32 sw);
void ADXT_SetTranspose(ADXT* adxt, s32 transpose, s32 cent);
void ADXT_GetTranspose(ADXT* adxt, s32* transpose, s32* cent);
void ADXT_TermSupply(ADXT* adxt);
s32 ADXT_DiscardSmpl(ADXT* adxt, s32 nsmpl);
void ADXT_SetTimeOfst(ADXT* adxt, s32 ofst);
void ADXT_SetLnkSw(ADXT* adxt, s32 sw);
void ADXT_EntryFltFunc(ADXT* adxt, ADXSJD_FLTFUNC func, void* obj);
s32 ADXT_IsHeader(u8* data, s32 size, s32* hdrSize);
s32 ADXT_IsEndcode(u8* data, s32 size, s32* endSize);
s32 ADXT_InsertSilence(ADXT* adxt, s32 nch, s32 nsmpl);
s32 adxt_InsertSilence(ADXT* adxt, s32 nch, s32 nsmpl);

/* adx_tlk2.c */
void ADXT_StartAfs(ADXT* adxt, s32 ptid, s32 flid);
void adxt_StartAfs(ADXT* adxt, s32 ptid, s32 flid);
void ADXT_StartFnameRange(ADXT* adxt, const char* fname);

/* adx_tsvr.c */
void criware_eu_803878BC(ADXT* adxt, void* fmt); /* only calls ADXSJD_SetDefFmt() */
void ADXT_ExecHndl(ADXT* adxt);
void adxt_ExecHndl(ADXT* adxt);

/* ahx_link.c */
extern void (*ahxdetachfunc)(ADXT* adxt);
void ADXT_AttachAhx(ADXT* adxt, void* work, s32 workSize);
void ADXT_DetachAhx(ADXT* adxt);

/* adx_fsvr.c */
void ADXT_ExecFsSvr(void);
void adxt_ExecFsSvr(void);

#endif

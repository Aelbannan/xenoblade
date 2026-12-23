// ADXT library: the player API.
// libs/CriWare/src/adx/adxt/adx_tlk.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"
#include "libs/CriWare/src/adx/adxt/adx_crs.h"
#include "libs/CriWare/src/adx/adxt/adx_dcd.h"
#include "libs/CriWare/src/adx/adxt/adx_errs.h"

/* The adxt_* function behind every ADXT_* one is inlined into it.  Those whose
 * error text is in the string pool but which no retail code calls were dropped
 * by the linker: only their names are known, the bodies are guesses. */

/* Work area: for every channel obuf and the memory of the RNA decoder, then
 * ibuf with its extra bytes and the file name. */
#define ADXT_OBUF_SMPL 0x2000
#define ADXT_OBUF_DIST 0x2060
#define ADXT_RNA_SMPL 0x1000
#define ADXT_CHBUF_SMPL (ADXT_OBUF_DIST + ADXT_RNA_SMPL)
#define ADXT_IBUF_XLEN 0x24
#define ADXT_FNAME_LEN 0x100
#define ADXT_SCT_SIZE 2048

#define ADXT_SCT_MAX 0x7FFFFFFF

/* Called around the parts of adxt_ExecServer() */
void (*adxt_svr_start_cb)(void* obj) = NULL;
void* adxt_svr_start_cb_obj = NULL;
void (*adxt_svr_end_cb)(void* obj) = NULL;
void* adxt_svr_end_cb_obj = NULL;
void (*adxrna_svr_start_cb)(void* obj) = NULL;
void* adxrna_svr_start_cb_obj = NULL;
void (*adxrna_svr_end_cb)(void* obj) = NULL;
void* adxrna_svr_end_cb_obj = NULL;
s32 adxt_time_mode = 0;          /* 0: samples put out, else: server clock */
s32 adxt_tsvr_enter_cnt = 0;           /* part of adxt_ExecServer() running */
s32 adxt_def_svrfreq = 0;
s32 adxt_last_svrfreq = 0;
void (*ahxdetachfunc)(ADXT* adxt) = NULL;
void (*pl2detachfunc)(ADXT* adxt) = NULL;
s32 adxt_time_unit = 0;          /* server clock: 100 a vsync */
s32 adxt_time_adjust_cnt = 0;
f32 adxt_diff_av = 0;          /* ms the server clock is behind */
/* Only used by functions that the game does not link; names of the JP symbol map */
u32 adxt_fileid_buf[4] = {0};
s32 adxt_svrcnt = 0;
s32 adxt_svrcnt_sjd = 0;
s32 adxt_svrcnt_rna = 0;
s32 adxt_svrcnt_adxf = 0;
s32 adxt_svrcnt_adxstm = 0;
s32 adxt_svrcnt_hndl = 0;
s32 adxt_mvtmp_d = 0;
s32 adxt_mviop_d = 0;
s32 adxt_mviop_f = 0;

s32 ADXT_EosMode = 25;
u32 ADXT_RecalcSw = 1;

ADXT* ADXT_Create(s32 maxChan, void* work, s32 workSize) {
    ADXT* adxt;

    ADXCRS_Enter();
    adxt = adxt_Create(maxChan, work, workSize);
    ADXCRS_Leave();
    return adxt;
}

ADXT* adxt_Create(s32 maxChan, void* work, s32 workSize) {
    ADXT* adxt;
    s32 i;
    u8* buf = (u8*)ROUND_UP_PTR(work, 64);
    s32 bufSize = workSize - (buf - (u8*)work);

    if (maxChan < 0 || work == NULL || workSize < 0) {
        ADXERR_CallErrFunc1_("E02080804 adxt_Create: parameter error");
        return NULL;
    }
    for (i = 0; i < ADXT_MAX_HN; i++) {
        if (adxt_handle_table[i].used == 0) break;
    }
    if (i == ADXT_MAX_HN) {
        ADXERR_CallErrFunc1_("E03100801 adxt_Create: Too many handles.");
        return NULL;
    }
    adxt = &adxt_handle_table[i];
    memset(adxt, 0, sizeof(ADXT));
    adxt->maxChan = maxChan;

    adxt->ibuf = buf + maxChan * ADXT_CHBUF_SMPL * sizeof(s16);
    adxt->ibufSize = (bufSize - (s32)(maxChan * ADXT_CHBUF_SMPL * sizeof(s16)) - (ADXT_IBUF_XLEN + ADXT_FNAME_LEN)) /
                     ADXT_SCT_SIZE * ADXT_SCT_SIZE;
    if (adxt->ibufSize < 0) {
        ADXERR_CallErrFunc1_("E06022201 adxt_Create: Work size is too short.");
        return NULL;
    }
    adxt->ibufExtra = ADXT_IBUF_XLEN;
    adxt->fnameBuf = (char*)adxt->ibuf + adxt->ibufSize + ADXT_IBUF_XLEN;
    adxt->obuf = (s16*)buf;
    adxt->obufSmpl = ADXT_OBUF_SMPL;
    adxt->obufDist = ADXT_OBUF_DIST;

    adxt->inSj = NULL;
    adxt->stmSj = SJRBF_Create(adxt->ibuf, adxt->ibufSize, ADXT_IBUF_XLEN);
    if (adxt->stmSj == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    adxt->stm = ADXSTM_Create(adxt->stmSj, 0);
    if (adxt->stm == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    for (i = 0; i < maxChan; i++) {
        adxt->outSj[i] = SJRBF_Create((u8*)(adxt->obuf + adxt->obufDist * i), adxt->obufSmpl * 2,
                                      (adxt->obufDist - adxt->obufSmpl) * 2);
        if (adxt->outSj[i] == NULL) {
            adxt_Destroy(adxt);
            return NULL;
        }
    }
    adxt->sjd = ADXSJD_Create(adxt->stmSj, maxChan, adxt->outSj);
    if (adxt->sjd == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    adxt->rna = ADXRNA_Create(adxt->outSj, maxChan, buf + maxChan * (ADXT_OBUF_DIST * 2));
    if (adxt->rna == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    if ((adxt->lsc = LSC_Create(adxt->stmSj)) == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    LSC_SetStmHndl(adxt->lsc, adxt->stm);

    ADXCRS_Lock();
    adxt->svrFreq = adxt_def_svrfreq;
    adxt->maxSct = adxt->ibufSize / ADXT_SCT_SIZE;
    adxt->minSct = 0.85f * adxt->maxSct;
    adxt->outVol = 0;
    for (i = 0; i < maxChan; i++) {
        adxt->outPan[i] = ADXT_PAN_AUTO;
    }
    adxt->outBalance = 0;
    adxt->lpFlg = 1;
    adxt->field_0x54 = 0;
    adxt->field_0x58 = 0;
    adxt->field_0x5c = 0;
    adxt->errCode = 0;
    adxt->field_0x64 = 0;
    adxt->field_0x68 = 0;
    adxt->field_0x6a = 0;
    adxt->autoRcvr = 1;
    adxt->pause = 0;
    adxt->timeOfst = 0;
    adxt->lnkSw = 0;
    if (adxt->sjd != NULL) ADXSJD_SetLnkSw(adxt->sjd, 0);
    adxt->defVolSw = 1;
    adxt->used = 1;
    ADXCRS_Unlock();
    return adxt;
}

void ADXT_Destroy(ADXT* adxt) {
    ADXCRS_Enter();
    adxt_Destroy(adxt);
    ADXCRS_Leave();
}

void adxt_Destroy(ADXT* adxt) {
    s32 i;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080805 adxt_Destroy: parameter error");
        return;
    }
    if (ahxdetachfunc != NULL) ahxdetachfunc(adxt);
    if (pl2detachfunc != NULL) pl2detachfunc(adxt);
    if (adxt->used == 1) adxt_Stop(adxt);

    if (adxt->rna != NULL) {
        ADXRNA* rna = adxt->rna;
        adxt->rna = NULL;
        ADXRNA_Destroy(rna);
    }
    if (adxt->sjd != NULL) {
        ADXSJD* sjd = adxt->sjd;
        adxt->sjd = NULL;
        ADXSJD_Destroy(sjd);
    }
    if (adxt->stm != NULL) {
        ADXSTM* stm = adxt->stm;
        adxt->stm = NULL;
        ADXSTM_EntryEosFunc(stm, NULL, NULL);
        ADXSTM_Destroy(stm);
    }
    if (adxt->lsc != NULL) {
        LSC* lsc = adxt->lsc;
        adxt->lsc = NULL;
        LSC_Destroy(lsc);
    }
    ADXCRS_Lock();
    if (adxt->stmSj != NULL) {
        SJ sj = adxt->stmSj;
        adxt->stmSj = NULL;
        sj->vtbl->Destroy(sj);
    }
    for (i = 0; i < adxt->maxChan; i++) {
        if (adxt->outSj[i] != NULL) {
            SJ sj = adxt->outSj[i];
            adxt->outSj[i] = NULL;
            sj->vtbl->Destroy(sj);
        }
        if (adxt->ampInSj[i] != NULL) {
            SJ sj = adxt->ampInSj[i];
            adxt->ampInSj[i] = NULL;
            sj->vtbl->Destroy(sj);
        }
        if (adxt->ampOutSj[i] != NULL) {
            SJ sj = adxt->ampOutSj[i];
            adxt->ampOutSj[i] = NULL;
            sj->vtbl->Destroy(sj);
        }
    }
    if (adxt->amp != NULL) {
        ADXAMP* amp = adxt->amp;
        adxt->amp = NULL;
        ADXAMP_Destroy(amp);
    }
    memset(adxt, 0, sizeof(ADXT));
    adxt->used = 0;
    ADXCRS_Unlock();
}

void ADXT_DestroyAll(void) {
    s32 i;
    ADXT* adxt;

    ADXCRS_Enter();
    adxt = adxt_handle_table;
    for (i = 0; i < ADXT_MAX_HN; i++, adxt++) {
        if (adxt->used == 1) adxt_Destroy(adxt);
    }
    ADXCRS_Leave();
}

void adxt_start_sj(ADXT* adxt, SJ sj) {
    s32 i;

    for (i = 0; i < adxt->maxChan; i++) {
        adxt->outSj[i]->vtbl->Reset(adxt->outSj[i]);
    }
    ADXSJD_SetInSj(adxt->sjd, sj);
    adxt->inSj = sj;
    ADXSJD_Start(adxt->sjd);
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->lpCnt = 0;
    adxt->readyPlay = 0;
    adxt->lpEndSct = ADXT_SCT_MAX;
    adxt->trapNumSmpl = -1;
    adxt->svrTime = 0;
    adxt->lnkNumSmpl = 0;
    adxt->svrCnt = adxt_tlk_tick_count;
    adxt->stopDtLen = 0;
    if (adxt->mode == ADXT_MODE_LSC) {
        ADXCRS_Enter();
        adxt_SetLpFlg(adxt, 0);
        ADXCRS_Leave();
    }
    if (adxt->amp != NULL) ADXAMP_Start(adxt->amp);
}

void adxt_start_stm(ADXT* adxt, char* fname, void* dir, s32 ofst, s32 nsct) {
    ADXSTM_SetBufSize(adxt->stm, adxt->minSct * ADXT_SCT_SIZE, adxt->maxSct * ADXT_SCT_SIZE);
    ADXSTM_SetEos(adxt->stm, ADXT_EosMode);
    ADXSTM_EntryEosFunc(adxt->stm, NULL, NULL);
    ADXSTM_Seek(adxt->stm, 0);
    ADXSTM_StopNw(adxt->stm);
    ADXSTM_ReleaseFileNw(adxt->stm);
    ADXSTM_BindFileNw(adxt->stm, fname, dir, ofst, (s64)nsct * ADXT_SCT_SIZE);
    ADXSTM_Start(adxt->stm);
    adxt_start_sj(adxt, adxt->stmSj);
}

void adxt_StartSj(ADXT* adxt, SJ sj) {
    if (adxt == NULL || sj == NULL) {
        ADXERR_CallErrFunc1_("E02080812 adxt_StartSj: parameter error");
        return;
    }
    adxt_Stop(adxt);
    ADXCRS_Lock();
    adxt->mode = ADXT_MODE_SJ;
    adxt_start_sj(adxt, sj);
    adxt->lnkSw = 1;
    if (adxt->sjd != NULL) ADXSJD_SetLnkSw(adxt->sjd, 1);
    ADXCRS_Unlock();
}

void ADXT_StartSj(ADXT* adxt, SJ sj) {
    ADXCRS_Enter();
    adxt_StartSj(adxt, sj);
    ADXCRS_Leave();
}

void adxt_StopWithoutLsc(ADXT* adxt) {
    ADXCRS_Lock();
    ADXRNA_SetTransSw(adxt->rna, 0);
    ADXRNA_SetPlaySw(adxt->rna, 0);
    ADXSJD_Stop(adxt->sjd);
    if (adxt->mode == ADXT_MODE_MEM) {
        if (adxt->inSj != NULL) {
            SJ sj = adxt->inSj;
            adxt->inSj = NULL;
            sj->vtbl->Destroy(sj);
        }
    }
    if (adxt->amp != NULL) ADXAMP_Stop(adxt->amp);
    adxt->inSj = NULL;
    adxt->stat = ADXT_STAT_STOP;
    adxt->stmReq = 0;
    ADXCRS_Unlock();
}

void adxt_Stop(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080813 adxt_Stop: parameter error");
        return;
    }
    if (adxt->stm != NULL) ADXSTM_ReleaseFileNw(adxt->stm);
    ADXCRS_Lock();
    if (adxt->mode == ADXT_MODE_LSC) {
        LSC_Stop(adxt->lsc);
        if (adxt->inSj != NULL) adxt->inSj->vtbl->Reset(adxt->inSj);
    }
    adxt_StopWithoutLsc(adxt);
    ADXCRS_Unlock();
}

void ADXT_Stop(ADXT* adxt) {
    ADXCRS_Enter();
    adxt_Stop(adxt);
    ADXCRS_Leave();
}

s32 adxt_GetStat(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080814 adxt_GetStat: parameter error");
        return -1;
    }
    return adxt->stat;
}

s32 ADXT_GetStat(ADXT* adxt) {
    s32 stat;

    ADXCRS_Enter();
    stat = adxt_GetStat(adxt);
    ADXCRS_Leave();
    return stat;
}

/* Time from the samples put out */
void adxt_GetTimeSfreq2(ADXT* adxt, s32* time, s32* unit) {
    if (adxt->stat == ADXT_STAT_PLAYING || adxt->stat == ADXT_STAT_DECEND) {
        s32 numDec;

        *unit = ADXSJD_GetSfreq(adxt->sjd);
        numDec = ADXSJD_GetDecNumSmpl(adxt->sjd);
        numDec -= ADXRNA_GetNumData(adxt->rna) + ADXT_GetNumSmplObuf(adxt, 0);
        *time = adxt->lnkNumSmpl + numDec;
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        *time = ADXSJD_GetTotalNumSmpl(adxt->sjd);
        *unit = ADXSJD_GetSfreq(adxt->sjd);
        *time *= 16 / ADXSJD_GetOutBps(adxt->sjd);
        *time += adxt->lnkNumSmpl;
    } else {
        *time = 0;
        *unit = 1;
    }
    *time += adxt->timeOfst;
    if (*time < 0) *time = 0;
}

void ADXT_GetTime(ADXT* adxt, s32* time, s32* unit) {
    ADXCRS_Enter();
    adxt_GetTime(adxt, time, unit);
    ADXCRS_Leave();
}

void adxt_GetTime(ADXT* adxt, s32* time, s32* unit) {
    s32 smplTime;
    s32 smplUnit;

    if (adxt == NULL || time == NULL || unit == NULL) {
        ADXERR_CallErrFunc1_("E02080815 adxt_GetTime: parameter error");
        return;
    }
    if (adxt_time_mode == 0) {
        adxt_GetTimeSfreq2(adxt, time, unit);
        return;
    }
    adxt_diff_av = 0.0f;
    if (adxt->stat == ADXT_STAT_PLAYING || adxt->stat == ADXT_STAT_DECEND) {
        if (adxt->pause == 0) {
            *time = adxt->svrTime + (adxt_tlk_tick_count - adxt->svrCnt) * 100;
        } else {
            *time = adxt->svrTime;
        }
        adxt_GetTimeSfreq2(adxt, &smplTime, &smplUnit);
        adxt_diff_av = ((f32)smplTime / (f32)smplUnit - (f32)*time / (f32)adxt_time_unit) * 1000.0f;
        if (adxt_diff_av > 60.0f || adxt_diff_av < -60.0f) {
            if (ADXT_RecalcSw == 1) {
                s32 mode = adxt_time_mode;

                adxt_time_mode = 0;
                adxt_GetTime(adxt, &smplTime, &smplUnit);
                adxt_time_mode = mode;
                adxt_time_adjust_cnt++;
            }
            adxt->svrTime = (u32)((f32)adxt_time_unit * ((f32)smplTime / (f32)smplUnit));
            adxt->svrCnt = adxt_tlk_tick_count;
        }
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        smplTime = ADXSJD_GetTotalNumSmpl(adxt->sjd);
        smplUnit = ADXSJD_GetSfreq(adxt->sjd);
        smplTime *= 16 / ADXSJD_GetOutBps(adxt->sjd);
        *time = (f32)adxt_time_unit * ((f32)smplTime / (f32)smplUnit);
        *time += adxt->svrTime + 1;
    } else {
        *time = 0;
    }
    *time += adxt->timeOfst;
    *unit = adxt_time_unit;
}

s32 ADXT_GetTimeReal(ADXT* adxt) {
    s32 unit;
    s32 time;
    s32 ret;

    ADXCRS_Enter();
    adxt_GetTime(adxt, &time, &unit);
    ret = (f32)time / (f32)unit * 100.0f;
    ADXCRS_Leave();
    return ret;
}

s32 adxt_GetNumSmpl(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080817 adxt_GetNumSmpl: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) return ADXSJD_GetTotalNumSmpl(adxt->sjd);
    return 0;
}

s32 ADXT_GetNumSmpl(ADXT* adxt) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxt_GetNumSmpl(adxt);
    ADXCRS_Leave();
    return ret;
}

s32 adxt_GetSfreq(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080819 adxt_GetSfreq: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) return ADXSJD_GetSfreq(adxt->sjd);
    return 0;
}

s32 ADXT_GetSfreq(ADXT* adxt) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxt_GetSfreq(adxt);
    ADXCRS_Leave();
    return ret;
}

s32 adxt_GetNumChan(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080820 adxt_GetNumChan: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) return ADXSJD_GetNumChan(adxt->sjd);
    return 0;
}

s32 ADXT_GetNumChan(ADXT* adxt) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxt_GetNumChan(adxt);
    ADXCRS_Leave();
    return ret;
}

s32 adxt_GetHdrLen(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080822 adxt_GetHdrLen: parameter error");
        return -1;
    }
    return 0;
}

s32 adxt_GetFmtBps(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080821 adxt_GetFmtBps: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) return ADXSJD_GetOutBps(adxt->sjd);
    return 0;
}

void ADXT_SetOutPan(ADXT* adxt, s32 ch, s32 pan) {
    ADXCRS_Enter();
    adxt_SetOutPan(adxt, ch, pan);
    ADXCRS_Leave();
}

void adxt_SetOutPan(ADXT* adxt, s32 ch, s32 pan) {
    s32 defPan;
    s32 outPan;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080825 adxt_SetOutPan: Null pointer is passed");
        return;
    }
    if (ch != 0 && ch != 1) {
        ADXERR_CallErrFunc1_("E07041801 adxt_SetOutPan: parameter error");
        return;
    }
    if (pan != ADXT_PAN_AUTO) {
        if (pan < -15) {
            pan = -15;
        } else if (pan > 15) {
            pan = 15;
        }
    }
    if (adxt->defVolSw == 1) {
        defPan = ADXSJD_GetDefPan(adxt->sjd, ch);
        if (defPan == ADXT_PAN_AUTO) defPan = 0;
    } else {
        defPan = 0;
    }
    if (adxt_default_pan_disabled == 0) {
        if (pan == ADXT_PAN_AUTO) {
            if (ADXSJD_GetNumChan(adxt->sjd) == 2) {
                outPan = (ch == 0) ? -15 : 15;
            } else {
                outPan = 0;
            }
            outPan += defPan;
        } else {
            outPan = pan + defPan;
        }
    } else {
        outPan = 0;
    }
    adxt->outPan[ch] = pan;
    if (ch < adxt->maxChan) {
        ADXRNA_SetOutPan(adxt->rna, ch, outPan);
    } else {
        ADXERR_CallErrFunc1_("E8101208 adxt_SetOutPan: parameter error");
    }
}

s32 adxt_GetOutPan(ADXT* adxt, s32 ch) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080826 adxt_GetOutPan: parameter error");
        return 0;
    }
    return adxt->outPan[ch];
}

s32 ADXT_GetOutPan(ADXT* adxt, s32 ch) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxt_GetOutPan(adxt, ch);
    ADXCRS_Leave();
    return ret;
}

void adxt_SetOutBalance(ADXT* adxt, s32 balance) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080870 adxt_SetOutBalance: parameter error");
        return;
    }
    adxt->outBalance = balance;
}

s32 adxt_GetOutBalance(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080871 adxt_GetOutBalance: parameter error");
        return 0;
    }
    return adxt->outBalance;
}

void adxt_SetOutVol(ADXT* adxt, s32 vol) {
    s32 defVol;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080823 adxt_SetOutVol: parameter error");
        return;
    }
    adxt->outVol = vol;
    if (adxt->defVolSw == 1) {
        defVol = ADXSJD_GetDefOutVol(adxt->sjd);
    } else {
        defVol = 0;
    }
    ADXRNA_SetOutVol(adxt->rna, adxt->outVol + defVol);
}

void ADXT_SetOutVol(ADXT* adxt, s32 vol) {
    ADXCRS_Enter();
    adxt_SetOutVol(adxt, vol);
    ADXCRS_Leave();
}

s32 adxt_GetOutVol(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080824 adxt_GetOutVol: parameter error");
        return 0;
    }
    return adxt->outVol;
}

s32 ADXT_GetOutVol(ADXT* adxt) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxt_GetOutVol(adxt);
    ADXCRS_Leave();
    return ret;
}

void ADXT_SetDefSvrFreq(s32 freq) {
    ADXCRS_Enter();
    adxt_def_svrfreq = freq;
    adxt_last_svrfreq = freq;
    ADXCRS_Leave();
}

void adxt_SetSvrFreq(ADXT* adxt, s32 freq) {
    ADXSJD* sjd;
    s32 sfreq;
    s32 num;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080840 adxt_SetSvrFreq: parameter error");
        return;
    }
    adxt_last_svrfreq = adxt->svrFreq = freq;
    sjd = adxt->sjd;
    if (ADXSJD_GetStat(sjd) == 2) {
        sfreq = ADXSJD_GetSfreq(sjd);
        if (ADXSJD_GetNumLoop(sjd) > 0) {
            adxt->maxDecSmpl = sfreq / adxt->svrFreq * 3;
        } else {
            adxt->maxDecSmpl = sfreq / adxt->svrFreq * 3 / 2;
        }
        num = ADXSJD_GetBlkSmpl(sjd) * 2;
        adxt->maxDecSmpl = (adxt->maxDecSmpl + num) / num * num;
        ADXSJD_SetMaxDecSmpl(sjd, adxt->maxDecSmpl);
    }
}

void ADXT_SetSvrFreq(ADXT* adxt, s32 freq) {
    ADXCRS_Enter();
    adxt_SetSvrFreq(adxt, freq);
    ADXCRS_Leave();
}

void adxt_SetReloadTime(ADXT* adxt, f32 time, s32 nch, s32 sfreq) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080838 adxt_SetReloadTime: parameter error");
        return;
    }
    adxt->minSct = (s32)(time * nch * sfreq) / 32 * 18 / ADXT_SCT_SIZE;
}

void adxt_ResetReloadTime(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E03111501 adxt_ResetReloadTime: parameter error");
        return;
    }
    adxt->minSct = 0.85f * adxt->maxSct;
}

void adxt_SetReloadSct(ADXT* adxt, s32 minsct) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080839 adxt_SetReloadSct: parameter error");
        return;
    }
    adxt->minSct = minsct;
}

s32 ADXT_GetNumSctIbuf(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080834 adxt_GetNumSctIbuf: parameter error");
        return -1;
    }
    if (adxt->inSj != NULL) return adxt->inSj->vtbl->GetNumData(adxt->inSj, SJ_DATA) / ADXT_SCT_SIZE;
    return 0;
}

s32 ADXT_GetNumSmplObuf(ADXT* adxt, s32 ch) {
    if (adxt == NULL || ch < 0) {
        ADXERR_CallErrFunc1_("E02080837 adxt_GetNumSmplObuf: parameter error");
        return -1;
    }
    if (adxt->outSj[ch] != NULL) return adxt->outSj[ch]->vtbl->GetNumData(adxt->outSj[ch], SJ_DATA) / 2;
    return 0;
}

f32 adxt_GetIbufRemainTime(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080835 adxt_GetIbufRemainTime: parameter error");
        return -1.0f;
    }
    return 0.0f;
}

s32 ADXT_IsIbufSafety(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080836 ADXT_IsIbufSafety: parameter error");
        return 0;
    }
    return ADXT_GetNumSctIbuf(adxt) >= adxt->minSct;
}

void ADXT_SetAutoRcvr(ADXT* adxt, s32 mode) {
    ADXCRS_Enter();
    adxt->autoRcvr = mode;
    ADXCRS_Leave();
}

s32 adxt_IsCompleted(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080802 adxt_IsCompleted: parameter error");
        return 0;
    }
    return adxt->stat == ADXT_STAT_PLAYEND;
}

void ADXT_ExecServer(void) {
    ADXCRS_Enter();
    adxt_ExecServer();
    ADXCRS_Leave();
}

void adxt_ExecServer(void) {
    s32 i;

    ADXCRS_Lock();
    if (adxt_tsvr_enter_cnt != 0) {
        ADXCRS_Unlock();
        return;
    }
    adxt_tsvr_enter_cnt = 1;
    ADXCRS_Unlock();
    if (adxt_svr_start_cb != NULL) adxt_svr_start_cb(adxt_svr_start_cb_obj);
    ADXSJD_ExecServer();
    adxt_tsvr_enter_cnt = 2;
    for (i = 0; i < ADXT_MAX_HN; i++) {
        if (adxt_handle_table[i].used == 1) ADXT_ExecHndl(&adxt_handle_table[i]);
    }
    adxt_tsvr_enter_cnt = 3;
    if (adxrna_svr_start_cb != NULL) adxrna_svr_start_cb(adxrna_svr_start_cb_obj);
    ADXRNA_ExecServer();
    if (adxrna_svr_end_cb != NULL) adxrna_svr_end_cb(adxrna_svr_end_cb_obj);
    adxt_tsvr_enter_cnt = 0;
    if (adxt_svr_end_cb != NULL) adxt_svr_end_cb(adxt_svr_end_cb_obj);
}

s32 adxt_GetErrCode(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080843 adxt_GetErrCode: parameter error");
        return -1;
    }
    return adxt->errCode;
}

s32 ADXT_GetErrCode(ADXT* adxt) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxt_GetErrCode(adxt);
    ADXCRS_Leave();
    return ret;
}

void adxt_ClearErrCode(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080844 adxt_ClearErrCode: parameter error");
        return;
    }
    adxt->errCode = 0;
}

s32 adxt_GetLpCnt(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080829 adxt_GetLpCnt: parameter error");
        return -1;
    }
    return adxt->lpCnt;
}

void adxt_SetLpFlg(ADXT* adxt, s32 flg) {
    s32 lpStart;
    s32 lpEnd;
    s32 lpLen;
    s32 dtLen;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080828 adxt_SetLpFlg: parameter error");
        return;
    }
    if (adxt->inSj == NULL) {
        dtLen = 0;
    } else {
        dtLen = adxt->inSj->vtbl->GetNumData(adxt->inSj, SJ_DATA);
    }
    if (adxt->mode != ADXT_MODE_LSC && adxt->lpFlg == 1 && flg == 0) {
        /* play to the end of the loop that has been read already */
        dtLen += ADXSJD_GetDecDtLen(adxt->sjd);
        lpStart = (ADXSJD_GetLpStartOfst(adxt->sjd) + (ADXT_SCT_SIZE - 1)) / ADXT_SCT_SIZE * ADXT_SCT_SIZE;
        lpEnd = (ADXSJD_GetLpEndOfst(adxt->sjd) + (ADXT_SCT_SIZE - 1)) / ADXT_SCT_SIZE * ADXT_SCT_SIZE;
        lpLen = lpEnd - lpStart;
        if (lpLen <= 0) {
            adxt->stopDtLen = 0;
        } else {
            adxt->stopDtLen = lpStart + (dtLen - lpStart) / lpLen * lpLen;
        }
    }
    adxt->lpFlg = flg;
}

SJ adxt_GetInputSj(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080833 adxt_GetInputSj: parameter error");
        return NULL;
    }
    return adxt->inSj;
}

void adxt_SetWaitPlayStart(ADXT* adxt, s32 flg) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080830 adxt_SetWaitPlayStart: parameter error");
        return;
    }
    adxt->waitPlay = flg;
}

s32 adxt_IsReadyPlayStart(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080831 adxt_IsReadyPlayStart: parameter error");
        return -1;
    }
    return adxt->readyPlay;
}

void ADXT_Pause(ADXT* adxt, s32 sw) {
    ADXCRS_Enter();
    adxt_Pause(adxt, sw);
    ADXCRS_Leave();
}

/* Makes the server clock agree with the samples put out */
static void adxt_ResetSvrTime(ADXT* adxt) {
    s32 mode = adxt_time_mode;
    s32 unit;
    s32 time;

    adxt_time_mode = 0;
    adxt_GetTime(adxt, &time, &unit);
    adxt_time_mode = mode;
    adxt->svrTime = (u32)((f32)adxt_time_unit * ((f32)time / (f32)unit));
}

void adxt_Pause(ADXT* adxt, s32 sw) {
    s32 stat;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080846 adxt_Pause: parameter error");
        return;
    }
    stat = adxt->stat;
    if (sw == adxt->pause) return;
    ADXCRS_Lock();
    adxt->pause = sw;
    if (stat == ADXT_STAT_PLAYING || stat == ADXT_STAT_DECEND) {
        if (sw == 1) {
            ADXRNA_SetPlaySw(adxt->rna, 0);
        } else if (adxt->starved == 1) {
            /* sound again after running dry, once there is enough data */
            ADXSTM* stm = adxt->stm;
            ADXRNA* rna = adxt->rna;
            ADXSJD* sjd = adxt->sjd;
            s32 nsct = ADXSTM_GetFileSct(stm) - ADXSTM_Tell(stm);

            if (adxt->minSct < nsct) nsct = adxt->minSct;
            if (ADXT_GetNumSctIbuf(adxt) > nsct && ADXT_GetNumSmplObuf(adxt, 0) > 0) {
                s32 numData = ADXRNA_GetNumData(rna);
                s32 numRoom = ADXRNA_GetNumRoom(rna);

                if (numData >= MIN(adxt->maxDecSmpl, 0x2000) || numRoom <= ADXSJD_GetBlkSmpl(sjd) ||
                    ADXSJD_GetStat(sjd) == 3) {
                    if (adxt->pause == 0) {
                        ADXRNA_SetPlaySw(rna, 1);
                        adxt->starved = 0;
                        adxt->svrCnt = adxt_tlk_tick_count;
                    }
                }
            }
        } else {
            ADXRNA_SetPlaySw(adxt->rna, 1);
            adxt->svrCnt = adxt_tlk_tick_count;
        }
        adxt_ResetSvrTime(adxt);
    }
    ADXCRS_Unlock();
}

s32 adxt_GetStatPause(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080847 adxt_GetStatPause: parameter error");
        return -1;
    }
    return adxt->pause;
}

/* Not even the name of this one is known */
void adxt_E2005111601(ADXT* adxt, s32 val) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E2005111601 : NULL pointer is passed.");
        return;
    }
    if (val < 0) {
        ADXERR_CallErrFunc1_("E2006110200: Invalid values.");
        return;
    }
}

void ADXT_SetTranspose(ADXT* adxt, s32 transpose, s32 cent) {
    ADXCRS_Enter();
    ADXCRS_Leave();
}

void ADXT_GetTranspose(ADXT* adxt, s32* transpose, s32* cent) {
    ADXCRS_Enter();
    ADXCRS_Leave();
}

s32 adxt_GetDecNumSmpl(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080818 adxt_GetDecNumSmpl: parameter error");
        return -1;
    }
    return ADXSJD_GetDecNumSmpl(adxt->sjd);
}

s32 adxt_GetDecDtLen(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E04041901 adxt_GetDecDtLen: parameter error");
        return -1;
    }
    return ADXSJD_GetDecDtLen(adxt->sjd);
}

void ADXT_TermSupply(ADXT* adxt) {
    ADXCRS_Enter();
    ADXSJD_TermSupply(adxt->sjd);
    ADXCRS_Leave();
}

s32 ADXT_DiscardSmpl(ADXT* adxt, s32 nsmpl) {
    s32 mode;
    s32 ret;
    s32 unit;
    s32 time;

    ADXCRS_Enter();
    if (adxt->pause == 0) {
        ret = 0;
    } else {
        ret = ADXRNA_DiscardData(adxt->rna, nsmpl);
        ADXT_ExecServer();
        mode = adxt_time_mode;
        adxt_time_mode = 0;
        adxt_GetTime(adxt, &time, &unit);
        adxt_time_mode = mode;
        adxt->svrTime = (u32)((f32)time / (f32)unit * (f32)adxt_time_unit);
        adxt->svrCnt = adxt_tlk_tick_count;
    }
    ADXCRS_Leave();
    return ret;
}

void ADXT_SetTimeOfst(ADXT* adxt, s32 ofst) {
    ADXCRS_Enter();
    adxt->timeOfst = ofst;
    ADXCRS_Leave();
}

void ADXT_SetLnkSw(ADXT* adxt, s32 sw) {
    ADXCRS_Enter();
    adxt->lnkSw = sw;
    if (adxt->sjd != NULL) ADXSJD_SetLnkSw(adxt->sjd, sw);
    ADXCRS_Leave();
}

void ADXT_EntryFltFunc(ADXT* adxt, ADXSJD_FLTFUNC func, void* obj) {
    ADXCRS_Enter();
    ADXSJD_EntryFltFunc(adxt->sjd, func, obj);
    ADXCRS_Leave();
}

void ADXT_SetCbDec(ADXT* adxt, ADXSJD_DATACB func, void* obj) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E04041902 ADXT_SetCbDec: parameter error");
        return;
    }
    adxt->sjd->dataCb = func;
    adxt->sjd->dataCbObj = obj;
}

s32 ADXT_IsHeader(u8* data, s32 size, s32* hdrSize) {
    s16 ofst;
    s8 encoding;
    s8 bitPerSmpl;
    s8 blkByte;
    s8 numChan;
    s32 sfreq;
    s32 totalSmpl;
    s32 blkSmpl;

    if (size < 2) return 0;
    if (*(u16*)data != 0x8000) return 0;
    if (ADX_DecodeInfo(data, size, &ofst, &encoding, &bitPerSmpl, &blkByte, &numChan, &sfreq, &totalSmpl,
                       &blkSmpl) < 0) {
        return 0;
    }
    *hdrSize = ofst;
    return 1;
}

s32 ADXT_IsEndcode(u8* data, s32 size, s32* endSize) {
    if (size < 2) return 0;
    if (*(u16*)data != 0x8001) return 0;
    *endSize = size;
    return 1;
}

void adxt_SetKeyString(ADXT* adxt, const char* key) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080860 adxt_SetKeyString: parameter error");
        return;
    }
}

s32 ADXT_InsertSilence(ADXT* adxt, s32 nch, s32 nsmpl) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxt_InsertSilence(adxt, nch, nsmpl);
    ADXCRS_Leave();
    return ret;
}

/* Puts blocks of zeros into the input; returns the samples they stand for */
s32 adxt_InsertSilence(ADXT* adxt, s32 nch, s32 nsmpl) {
    s32 blkSize;
    SJ sj;
    s32 nbyte;
    s32 len1;
    s32 len2;
    SJCK ck;
    SJCK rest;

    sj = adxt->inSj;
    if (sj == NULL) return 0;
    blkSize = nch * 18;
    nbyte = nsmpl / 32 * blkSize;

    sj->vtbl->GetChunk(sj, SJ_FREE, nbyte, &ck);
    len1 = ck.len / blkSize * blkSize;
    memset(ck.data, 0, len1);
    SJ_SplitChunk(&ck, len1, &ck, &rest);
    sj->vtbl->PutChunk(sj, SJ_DATA, &ck);
    sj->vtbl->UngetChunk(sj, SJ_FREE, &rest);

    /* the second part when the ring wraps around */
    sj->vtbl->GetChunk(sj, SJ_FREE, nbyte - len1, &ck);
    len2 = ck.len / blkSize * blkSize;
    memset(ck.data, 0, len2);
    SJ_SplitChunk(&ck, len2, &ck, &rest);
    sj->vtbl->PutChunk(sj, SJ_DATA, &ck);
    sj->vtbl->UngetChunk(sj, SJ_FREE, &rest);

    return (len1 + len2) / blkSize * 32;
}

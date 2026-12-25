// ADXT library: server functions, one step of every player.
// libs/CriWare/src/adx/adxt/adx_tsvr.c

#include <types.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"
#include "libs/CriWare/src/adx/adxt/adx_crs.h"
#include "libs/CriWare/src/adx/adxt/adx_dcd.h"
#include "libs/CriWare/src/adx/adxt/adx_errs.h"

#define ADXT_SCT_SIZE 2048
#define ADXT_SCT_MAX 0x7FFFFFFF

/* Less than this left in the output buffers counts as empty */
#define ADXT_OBUF_END 0x40

void adxt_trap_entry(void* obj);

/* Called when the header has been decoded */
void (*adxt_enddecinfo_cbfn)(ADXT* adxt, s32 sfreq, s32 nch, s32 nsmpl);

/* Watched in the debugger only: written, never read */
s32 adxt_dbg_nch;
s32 adxt_dbg_ndt;
s32 adxt_dbg_rna_ndata;

void ADXT_SetDefFmt(ADXT* adxt, void* fmt) { /* name-guess */
    ADXCRS_Enter();
    ADXSJD_SetDefFmt(adxt->sjd, fmt);
    ADXCRS_Leave();
}

/* The decoder is at the loop start for the first time */
void adxt_trap_entry_lps(void* obj) {
    ADXT* adxt = obj;
    ADXSJD* sjd = adxt->sjd;
    s32 lpStart = ADXSJD_GetLpStartPos(sjd);
    s32 lpOfst = ADXSJD_GetLpStartOfst(sjd);
    s32 lpEnd = ADXSJD_GetLpEndPos(sjd);

    ADXSJD_TakeSnapshot(sjd);
    ADXSJD_SetTrapCnt(sjd, 0);
    adxt->trapNumSmpl = lpEnd - lpStart;
    ADXSJD_SetTrapNumSmpl(sjd, adxt->trapNumSmpl);
    ADXSJD_SetTrapDtLen(sjd, lpOfst);
    ADXSJD_SetDecPos(sjd, lpStart);
    ADXSJD_EntryTrapFunc(sjd, adxt_trap_entry, adxt);
}

/* The decoder is at the loop end */
void adxt_trap_entry(void* obj) {
    ADXT* adxt = obj;
    ADXSJD* sjd = adxt->sjd;
    SJ sj = adxt->inSj;
    SJCK ck;
    s32 lpStart = ADXSJD_GetLpStartPos(sjd);
    s32 lpOfst = ADXSJD_GetLpStartOfst(sjd);
    s32 lpEnd = ADXSJD_GetLpEndPos(sjd);

    if ((adxt->mode == ADXT_MODE_MEM || adxt->mode == ADXT_MODE_SJ) && adxt->lpFlg == 0) {
        ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
        return;
    }
    sj->vtbl->GetChunk(sj, SJ_DATA, adxt->lpSkipLen, &ck);
    if (ck.len < adxt->lpSkipLen) {
        ADXERR_CallErrFunc1_("E8101201 adxt_trap_entry: not enough data");
    }
    sj->vtbl->PutChunk(sj, SJ_FREE, &ck);
    ADXSJD_SetTrapCnt(sjd, 0);
    adxt->trapNumSmpl = lpEnd - lpStart;
    ADXSJD_SetTrapNumSmpl(sjd, adxt->trapNumSmpl);
    ADXSJD_SetTrapDtLen(sjd, lpOfst);
    ADXSJD_SetDecPos(sjd, lpStart);
    if (adxt->mode == ADXT_MODE_MEM) {
        /* everything is in memory: start over and skip to the loop start */
        sj->vtbl->Reset(sj);
        sj->vtbl->GetChunk(sj, SJ_DATA, lpOfst, &ck);
        sj->vtbl->PutChunk(sj, SJ_FREE, &ck);
    }
    ADXSJD_RestoreSnapshot(sjd);
    adxt->lpCnt++;
}

/* The file has been read up to the sector the loop ends in */
void adxt_eos_entry(void* obj) {
    ADXT* adxt = obj;
    ADXSTM* stm = adxt->stm;
    ADXSJD* sjd = adxt->sjd;
    s32 lpOfst;

    if (stm == NULL || sjd == NULL) return;
    lpOfst = ADXSJD_GetLpStartOfst(sjd);
    if (adxt->mode == ADXT_MODE_LSC) {
        ADXSTM_SetEos(adxt->stm, ADXT_SCT_MAX);
        return;
    }
    if (adxt->lpFlg == 0) {
        if (ADXSJD_GetDecDtLen(adxt->sjd) >= adxt->stopDtLen) {
            ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
        }
        ADXSTM_SetEos(adxt->stm, ADXT_SCT_MAX);
        return;
    }
    ADXSTM_Seek(stm, lpOfst / ADXT_SCT_SIZE);
}

/* The decoder is at the end of a stream without a loop.  With linked streams,
 * go to the header of the next one, which may be in either half of the ring. */
void adxt_nlp_trap_entry(void* obj) {
    ADXT* adxt = obj;
    ADXSJD* sjd;
    SJ sj;
    SJCK ck1;
    SJCK rest1;
    SJCK ck2;
    SJCK rest2;
    s16 len1;
    s16 len2;
    s32 ofst1;
    s32 ret1;
    s32 ofst2;
    s32 ret2;

    sjd = adxt->sjd;
    sj = adxt->inSj;
    if (adxt->lnkSw == 0) return;

    len2 = 0;
    len1 = 0;
    ADXCRS_Lock();
    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &ck1);
    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &ck2);
    if (ADXSJD_GetFormat(sjd) == 0 && ADX_DecodeFooter(ck1.data, ck1.len, &len1) != 0) {
        ADXT_SetLnkSw(adxt, 0);
        sj->vtbl->UngetChunk(sj, SJ_DATA, &ck2);
        sj->vtbl->UngetChunk(sj, SJ_DATA, &ck1);
        ADXCRS_Unlock();
        return;
    }

    ofst1 = len1;
    if (ADXSJD_GetFormat(sjd) == 1) {
        ret1 = ADX_ScanInfoCodeWav(ck1.data + ofst1, ck1.len - ofst1, (u16*)&len1);
        if (ret1 == 0) {
            ret2 = -1;
        } else {
            ret2 = ADX_ScanInfoCodeWav(ck2.data, ck2.len, (u16*)&len2);
        }
    } else {
        ret1 = ADX_ScanInfoCode((const u16*)(ck1.data + ofst1), ck1.len - ofst1, (u16*)&len1);
        if (ret1 == 0) {
            ret2 = -1;
        } else {
            ret2 = ADX_ScanInfoCode((const u16*)ck2.data, ck2.len, (u16*)&len2);
        }
    }
    ofst1 += len1;
    ofst2 = len2;
    if (ret1 != 0 && ret2 != 0) {
        sj->vtbl->UngetChunk(sj, SJ_DATA, &ck2);
        sj->vtbl->UngetChunk(sj, SJ_DATA, &ck1);
        ADXT_SetLnkSw(adxt, 0);
        ADXCRS_Unlock();
        return;
    }
    if (ret1 == 0) {
        sj->vtbl->UngetChunk(sj, SJ_DATA, &ck2);
        SJ_SplitChunk(&ck1, ofst1, &ck1, &rest1);
        sj->vtbl->PutChunk(sj, SJ_FREE, &ck1);
        sj->vtbl->UngetChunk(sj, SJ_DATA, &rest1);
    } else {
        sj->vtbl->PutChunk(sj, SJ_FREE, &ck1);
        SJ_SplitChunk(&ck2, ofst2, &ck2, &rest2);
        sj->vtbl->PutChunk(sj, SJ_FREE, &ck2);
        sj->vtbl->UngetChunk(sj, SJ_DATA, &rest2);
    }
    ADXCRS_Unlock();

    adxt->lnkNumSmpl += ADXSJD_GetDecNumSmpl(sjd);
    ADXSJD_Stop(sjd);
    ADXSJD_Start(sjd);
    ADXSJD_ExecHndl(sjd);
    if (ADXSJD_GetStat(sjd) != 2) {
        ADXT_SetLnkSw(adxt, 0);
        return;
    }
    ADXSJD_SetMaxDecSmpl(sjd, adxt->maxDecSmpl);
    ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
    ADXSJD_SetTrapDtLen(sjd, 0);
    ADXSJD_SetTrapCnt(sjd, 0);
}

/* ADXT_STAT_DECINFO: start the file, wait for the header and set up for it */
void adxt_stat_decinfo(ADXT* adxt) {
    ADXSJD* sjd = adxt->sjd;
    char buf[0x20];
    s32 transpose = 0;
    s32 cent = 0;
    s32 stat;
    s32 sfreq;
    s32 nch;
    s32 nsmpl;
    s32 numLoop;

    if ((adxt->mode == ADXT_MODE_FNAME || adxt->mode == ADXT_MODE_AFS) && adxt->stmReq == 1) {
        if (ADXSTM_GetStat(adxt->stm) == 2) return;
        if (adxt->stmSj != NULL) adxt->stmSj->vtbl->Reset(adxt->stmSj);
        adxt_start_stm(adxt, adxt->fname, adxt->dir, adxt->ofst, adxt->nsct);
        adxt->stmReq = 0;
    }
    stat = ADXSJD_GetStat(sjd);
    if (stat == 2) {
        s32 maxChan;
        s32 blkSmpl;

        nch = ADXSJD_GetNumChan(sjd);
        maxChan = adxt->maxChan;
        if (nch > maxChan) {
            ADXERR_ItoA2(nch, maxChan, buf, 16);
            ADXERR_CallErrFunc2_("E9081001 adxt_stat_decinfo: can't play this number of channels", buf);
            ADXT_Stop(adxt);
            return;
        }

        sfreq = ADXSJD_GetSfreq(sjd);
        numLoop = ADXSJD_GetNumLoop(sjd);
        if (ADXSJD_GetFormat(sjd) == 10) {
            adxt->maxDecSmpl = sfreq / adxt->svrFreq;
            blkSmpl = ADXSJD_GetBlkSmpl(sjd);
        } else {
            if (numLoop > 0) {
                adxt->maxDecSmpl = sfreq / adxt->svrFreq * 3;
            } else {
                adxt->maxDecSmpl = sfreq / adxt->svrFreq * 3 / 2;
            }
            blkSmpl = ADXSJD_GetBlkSmpl(sjd) * 2;
        }
        adxt->maxDecSmpl = (adxt->maxDecSmpl + blkSmpl) / blkSmpl * blkSmpl;
        ADXSJD_SetMaxDecSmpl(sjd, adxt->maxDecSmpl);

        if (numLoop > 0) {
            if (adxt->mode == ADXT_MODE_MEM) {
                adxt->lpSkipLen = 0;
            } else {
                s32 lpOfst = ADXSJD_GetLpEndOfst(sjd);

                adxt->lpSkipLen = (ADXT_SCT_SIZE - lpOfst % ADXT_SCT_SIZE) % ADXT_SCT_SIZE;
                adxt->lpEndSct = (lpOfst + (ADXT_SCT_SIZE - 1)) / ADXT_SCT_SIZE;
                ADXSTM_SetEos(adxt->stm, adxt->lpEndSct);
                ADXSTM_EntryEosFunc(adxt->stm, adxt_eos_entry, adxt);
            }
            ADXSJD_GetLpEndPos(sjd);
            adxt->trapNumSmpl = ADXSJD_GetLpStartPos(sjd);
            ADXSJD_SetTrapNumSmpl(sjd, adxt->trapNumSmpl);
            ADXSJD_SetTrapDtLen(sjd, 0);
            ADXSJD_SetTrapCnt(sjd, 0);
            ADXSJD_EntryTrapFunc(sjd, adxt_trap_entry_lps, adxt);
        } else {
            if (adxt->stm != NULL) ADXSTM_SetEos(adxt->stm, ADXT_SCT_MAX);
            ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
            ADXSJD_SetTrapDtLen(sjd, 0);
            ADXSJD_SetTrapCnt(sjd, 0);
            ADXSJD_EntryTrapFunc(sjd, adxt_nlp_trap_entry, adxt);
        }

        sfreq = ADXSJD_GetSfreq(sjd);
        nch = ADXSJD_GetNumChan(sjd);
        nsmpl = ADXSJD_GetTotalNumSmpl(sjd);
        ADXRNA_SetBitPerSmpl(adxt->rna, ADXSJD_GetOutBps(sjd));
        ADXRNA_SetSfreq(adxt->rna, sfreq);
        ADXRNA_SetNumChan(adxt->rna, nch);
        ADXRNA_SetTotalNumSmpl(adxt->rna, nsmpl);
        ADXT_SetOutVol(adxt, adxt->outVol);
        ADXT_GetTranspose(adxt, &transpose, &cent);
        if (transpose != 0 || cent != 0) ADXT_SetTranspose(adxt, transpose, cent);
        if (ADXSJD_GetNumChan(adxt->sjd) == 1) {
            ADXT_SetOutPan(adxt, 0, adxt->outPan[0]);
        } else {
            ADXT_SetOutPan(adxt, 0, adxt->outPan[0]);
            ADXT_SetOutPan(adxt, 1, adxt->outPan[1]);
        }
        if (adxt->amp != NULL) ADXAMP_SetSfreq(adxt->amp, sfreq);
        if (ADXSJD_GetFormat(sjd) == 2) ADXRNA_SetStmHdInfo(adxt->rna, ADXSJD_GetSpsdInfo(sjd));
        ADXRNA_SetTransSw(adxt->rna, 1);
        if (adxt_enddecinfo_cbfn != NULL) adxt_enddecinfo_cbfn(adxt, sfreq, nch, nsmpl);
        adxt->stat = ADXT_STAT_PREP;
    } else if (stat == 4) {
        adxt->stat = ADXT_STAT_ERROR;
    }
}

/* ADXT_STAT_PREP: start sounding when the output buffer is full enough */
void adxt_stat_prep(ADXT* adxt) {
    ADXRNA* rna = adxt->rna;
    ADXSJD* sjd = adxt->sjd;
    s32 numData = ADXRNA_GetNumData(rna);
    s32 numRoom = ADXRNA_GetNumRoom(rna);
    s32 i;

    if (numData >= MIN(adxt->maxDecSmpl, 0x2000) || numRoom <= ADXSJD_GetBlkSmpl(sjd) ||
        ADXSJD_GetStat(adxt->sjd) == 3) {
        if (adxt->waitPlay == 0) {
            if (adxt->pause == 0) {
                ADXRNA_SetPlaySw(rna, 1);
                adxt->svrTime = 0;
                adxt->svrCnt = adxt_vsync_cnt;
            }
            adxt->stat = ADXT_STAT_PLAYING;
        }
        adxt->readyPlay = 1;
    }
    if (ADXSJD_GetStat(adxt->sjd) == 3) {
        s32 nch = ADXT_GetNumChan(adxt);
        s32 size = adxt->maxDecSmpl * nch * 2;

        for (i = 0; i < nch; i++) {
            SJ sj = adxt->outSj[i];
            SJCK ck;

            sj->vtbl->GetChunk(sj, SJ_FREE, size, &ck);
            memset(ck.data, 0, ck.len);
            sj->vtbl->PutChunk(sj, SJ_DATA, &ck);
        }
    }
    adxt->starved = 0;
}

/* While playing: silence the output when the data has run out, and go on when
 * there is enough again */
void adxt_ChkStarve(ADXT* adxt) { /* name-guess */
    ADXRNA* rna = adxt->rna;
    ADXSJD* sjd = adxt->sjd;
    ADXSTM* stm = adxt->stm;

    if (adxt->stat != ADXT_STAT_PLAYING) return;
    if (adxt->starved == 0) {
        if (ADXT_GetNumSctIbuf(adxt) <= 1 && ADXT_GetNumSmplObuf(adxt, 0) < 16) {
            ADXRNA_SetPlaySw(rna, 0);
            adxt->starved = 1;
        }
    } else {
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
                }
            }
        }
    }
}

/* ADXT_STAT_PLAYING: wait for the end of the decoder */
void adxt_stat_playing(ADXT* adxt) {
    s32 nch;
    s32 i;

    if (adxt->lpFlg == 0 && adxt->stopDtLen != 0) {
        if (ADXSJD_GetDecDtLen(adxt->sjd) >= adxt->stopDtLen) {
            ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
        }
    }
    if (ADXSJD_GetStat(adxt->sjd) == 3) {
        nch = ADXSJD_GetNumChan(adxt->sjd);
        adxt_dbg_nch = nch;
        for (i = 0; i < nch; i++) {
            s32 len = adxt->outSj[i]->vtbl->GetNumData(adxt->outSj[i], SJ_DATA);

            adxt_dbg_ndt = len;
            if (len >= ADXT_OBUF_END) break;
        }
        if (i == nch) {
            ADXRNA_SetTransSw(adxt->rna, 0);
            adxt->stat = ADXT_STAT_DECEND;
        }
    }
    adxt_ChkStarve(adxt);
}

void ADXT_ExecHndl(ADXT* adxt) {
    ADXCRS_Enter();
    adxt_ExecHndl(adxt);
    ADXCRS_Leave();
}

void adxt_ExecHndl(ADXT* adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080842 adxt_ExecHndl: parameter error");
        return;
    }
    if (adxt->stat == ADXT_STAT_PLAYING) {
        adxt_stat_playing(adxt);
    } else if (adxt->stat == ADXT_STAT_DECINFO) {
        adxt_stat_decinfo(adxt);
    } else if (adxt->stat == ADXT_STAT_PREP) {
        adxt_stat_prep(adxt);
    } else if (adxt->stat == ADXT_STAT_DECEND) {
        /* wait until the last sample has sounded */
        adxt_dbg_rna_ndata = ADXRNA_GetNumData(adxt->rna);
        if (ADXRNA_GetNumData(adxt->rna) <= 0) {
            ADXRNA_SetPlaySw(adxt->rna, 0);
            adxt->stat = ADXT_STAT_PLAYEND;
        }
    }

    if (adxt->stm != NULL && ADXT_GetStat(adxt) != ADXT_STAT_STOP) {
        switch (adxt->mode) {
        case ADXT_MODE_FNAME:
        case ADXT_MODE_AFS:
            if (ADXSTM_GetStat(adxt->stm) == 3) ADXSJD_TermSupply(adxt->sjd);
            break;
        case ADXT_MODE_MEM:
            ADXSJD_TermSupply(adxt->sjd);
            break;
        }
    }
    if (adxt->stm != NULL && ADXSTM_GetStat(adxt->stm) == 4) {
        adxt->errCode = -1;
        adxt->stat = ADXT_STAT_ERROR;
    }
    if (adxt->lsc != NULL && LSC_GetStat(adxt->lsc) == LSC_STAT_ERR) {
        adxt->errCode = -1;
        adxt->stat = ADXT_STAT_ERROR;
    }
}

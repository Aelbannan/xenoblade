// ADX stream controller: reads files into a stream joint sector by sector.
// libs/CriWare/src/adx/adxt/adx_stmc.c
#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_stmc.h"
#include "libs/CriWare/src/adx/svm/svm.h"

/* cri_cvfs.c */
void* cvFsOpen(const char* fname, void* dir, s32 mode);
void cvFsClose(void* fp);
s32 cvFsTell(void* fp);
s32 cvFsSeek(void* fp, s32 ofst, s32 origin);
s32 cvFsReqRd(void* fp, s32 nsct, void* buf);
void cvFsStopTr(void* fp);
void cvFsExecServer(void);
s32 cvFsGetStat(void* fp);
s32 cvFsGetFileSize(const char* fname);
s32 cvFsIsAvailableRetry(void* fp);

void ADXCRS_Lock(void);
void ADXCRS_Unlock(void);
void ADXCRS_Enter(void);
void ADXCRS_Leave(void);
void ADXERR_CallErrFunc2_(const char* msg, const char* detail);
void ADXT_ExecFsSvr(void);

#define CVFS_STAT_END 1
#define CVFS_STAT_ERR 3

#define ADXSTM_SCT_SIZE 2048
#define ADXSTM_NUM_HN   40
/* "Up to the end of the file" */
#define ADXSTM_MAX_SCT  0xFFFFF

/* Handles for real-time streams come first, the normal ones follow. */
s32 adxstmf_rtim_num = 24;
s32 adxstmf_nrml_ofst = 24;
s32 adxstmf_nrml_num = 16;

s32 adxstm_init_count = 0;
s32 adxstmf_rtim_ofst = 0;
s32 adxstmf_execsvr_flg = 0;
s32 adxstmf_num_rtry = 0;
ADXSTM adxstmf_obj[ADXSTM_NUM_HN] = {0};
s32 adxstm_sj_internal_error_cnt = 0;

s32 ADXSTM_Init(void) {
    adxstm_init_count++;
    if (adxstm_init_count == 1) {
        memset(adxstmf_obj, 0, sizeof(adxstmf_obj));
    }
    return 1;
}

void ADXSTM_Finish(void) {
    if (--adxstm_init_count != 0) return;
    memset(adxstmf_obj, 0, sizeof(adxstmf_obj));
}

void ADXSTMF_SetupHandleMember(ADXSTM* stm, void* fp, s32 ofst, s32 fsize, SJ sj) {
    ADXCRS_Lock();
    stm->stat = ADXSTM_STAT_STOP;
    stm->rdFlag = 0;
    stm->sj = sj;
    stm->fp = fp;
    stm->ofst = ofst;
    stm->fsize = fsize;
    stm->numSct = fsize / ADXSTM_SCT_SIZE + (fsize % ADXSTM_SCT_SIZE > 0);
    stm->reqRdSct = 0x200;
    stm->curSct = 0;
    stm->maxRdSct = ADXSTM_MAX_SCT;
    stm->eosSct = stm->numSct;
    if (sj != NULL) {
        stm->bufSize = sj->vtbl->GetNumData(sj, SJ_FREE) + sj->vtbl->GetNumData(sj, SJ_DATA);
        stm->maxBuf = stm->bufSize;
        stm->minBuf = stm->bufSize;
    }
    stm->pause = 0;
    stm->used = 1;
    ADXCRS_Unlock();
}

ADXSTM* ADXSTM_Create(SJ sj, s32 prio) {
    ADXSTM* stm;

    ADXCRS_Enter();
    if (prio < 0x100) {
        s32 i;
        s32 no;
        s32 num;
        num = adxstmf_rtim_num;
        no = adxstmf_rtim_ofst;
        stm = NULL;
        for (i = 0; i < num; i++) {
            stm = &adxstmf_obj[no++];
            if (stm->used == 0) break;
        }
        if (i == num) {
            stm = NULL;
        } else {
            ADXSTMF_SetupHandleMember(stm, NULL, 0, 0, sj);
            stm->rtim = 1;
        }
    } else {
        s32 i;
        s32 no;
        s32 num;
        no = adxstmf_nrml_ofst;
        num = adxstmf_nrml_num;
        stm = NULL;
        for (i = 0; i < num; i++) {
            stm = &adxstmf_obj[no++];
            if (stm->used == 0) break;
        }
        if (i == num) {
            stm = NULL;
        } else {
            ADXSTMF_SetupHandleMember(stm, NULL, 0, 0, sj);
            stm->rtim = 0;
        }
    }
    ADXCRS_Leave();
    return stm;
}

static inline void adxstm_StopNw(ADXSTM* stm) {
    ADXCRS_Enter();
    ADXCRS_Lock();
    if (stm->stat == ADXSTM_STAT_EXEC && stm->rdFlag == 1) {
        stm->stopReq = 1;
        if (stm->startReq == 1) {
            stm->startReq = 0;
        }
    } else {
        stm->stat = ADXSTM_STAT_STOP;
    }
    ADXCRS_Unlock();
    ADXCRS_Leave();
}

static inline void adxstm_Stop(ADXSTM* stm) {
    ADXCRS_Enter();
    if (stm->fp != NULL && stm->closeReq == 0) {
        cvFsStopTr(stm->fp);
    }
    ADXCRS_Lock();
    stm->stat = ADXSTM_STAT_STOP;
    stm->rdFlag = 0;
    stm->ck.data = NULL;
    ADXCRS_Unlock();
    adxstm_StopNw(stm);
    for (;;) {
        if (stm->stat == ADXSTM_STAT_STOP && stm->ck.data == NULL) break;
        ADXT_ExecFsSvr();
    }
    ADXCRS_Leave();
}

static inline void adxstm_ReleaseFileNw(ADXSTM* stm) {
    ADXCRS_Enter();
    adxstm_StopNw(stm);
    ADXCRS_Lock();
    if (stm->opened == 1) {
        stm->closeReq = 1;
    }
    stm->openReq = 0;
    ADXCRS_Unlock();
    ADXCRS_Leave();
}

static inline void adxstm_ReleaseFile(ADXSTM* stm) {
    ADXCRS_Enter();
    adxstm_Stop(stm);
    adxstm_ReleaseFileNw(stm);
    for (;;) {
        if (stm->opened == 0 && stm->closeReq == 0) break;
        ADXT_ExecFsSvr();
    }
    ADXCRS_Leave();
}

void ADXSTM_Destroy(ADXSTM* stm) {
    ADXCRS_Enter();
    if (stm != NULL) {
        adxstm_Stop(stm);
        adxstm_ReleaseFile(stm);
        stm->used = 0;
        memset(stm, 0, sizeof(*stm));
    }
    ADXCRS_Leave();
}

void ADXSTM_BindFileNw(ADXSTM* stm, const char* fname, void* dir, s32 ofst, s64 fsize) {
    ADXCRS_Enter();
    ADXCRS_Lock();
    stm->ofst = ofst;
    stm->fsize = fsize;
    stm->numSct = (fsize + ADXSTM_SCT_SIZE - 1) / ADXSTM_SCT_SIZE;
    stm->fname = fname;
    stm->dir = dir;
    stm->openReq = 1;
    ADXCRS_Unlock();
    ADXCRS_Leave();
}

void ADXSTM_ReleaseFileNw(ADXSTM* stm) {
    adxstm_ReleaseFileNw(stm);
}

void ADXSTM_ReleaseFile(ADXSTM* stm) {
    adxstm_ReleaseFile(stm);
}

s32 ADXSTM_IsOpened(ADXSTM* stm) {
    if (stm->closeReq != 0) return 1;
    if (stm->openReq != 0) return 0;
    return stm->opened ? 1 : 0;
}

s32 ADXSTM_IsOpenReq(ADXSTM* stm) {
    if (stm->openReq == 0 && stm->opened == 0) {
        return 0;
    }
    return 1;
}

s32 ADXSTM_GetStat(ADXSTM* stm) {
    s32 stat;
    ADXCRS_Enter();
    stat = stm->stat;
    ADXCRS_Leave();
    return stat;
}

s32 ADXSTM_Seek(ADXSTM* stm, s32 sct) {
    s32 num;
    ADXCRS_Enter();
    num = stm->numSct;
    stm->curSct = sct;
    if (stm->curSct > num) {
        stm->curSct = num;
    }
    sct = stm->curSct;
    ADXCRS_Leave();
    return sct;
}

s32 ADXSTM_Tell(ADXSTM* stm) {
    s32 sct;
    ADXCRS_Enter();
    if (stm->fp != NULL) {
        sct = stm->curSct;
    } else {
        sct = 0;
    }
    ADXCRS_Leave();
    return sct;
}

s32 ADXSTM_Start(ADXSTM* stm) {
    ADXCRS_Enter();
    ADXCRS_Lock();
    stm->rdByte = 0;
    stm->rtryCnt = 0;
    if (stm->numSct == 0) {
        stm->stat = ADXSTM_STAT_END;
    } else {
        stm->stat = ADXSTM_STAT_EXEC;
    }
    stm->rdFlag = 0;
    stm->ck.data = NULL;
    stm->ck.len = 0;
    stm->startReq = 1;
    stm->maxRdSct = ADXSTM_MAX_SCT;
    ADXCRS_Unlock();
    ADXCRS_Leave();
    return 1;
}

s32 ADXSTM_Start2(ADXSTM* stm, s32 nsct) {
    ADXCRS_Enter();
    ADXCRS_Lock();
    stm->rdByte = 0;
    stm->rtryCnt = 0;
    if (stm->numSct == 0) {
        stm->stat = ADXSTM_STAT_END;
    } else {
        stm->stat = ADXSTM_STAT_EXEC;
    }
    stm->rdFlag = 0;
    stm->ck.data = NULL;
    stm->ck.len = 0;
    stm->startReq = 1;
    stm->maxRdSct = nsct;
    ADXCRS_Unlock();
    ADXCRS_Leave();
    return 1;
}

void ADXSTM_StopNw(ADXSTM* stm) {
    adxstm_StopNw(stm);
}

void ADXSTM_Stop(ADXSTM* stm) {
    adxstm_Stop(stm);
}

void ADXSTM_EntryEosFunc(ADXSTM* stm, void (*func)(void* obj), void* obj) {
    ADXCRS_Enter();
    stm->eosFunc = func;
    stm->eosObj = obj;
    ADXCRS_Leave();
}

void ADXSTM_SetEos(ADXSTM* stm, s32 sct) {
    ADXCRS_Enter();
    if (sct >= 0) {
        stm->eosSct = sct;
    } else {
        stm->eosSct = stm->numSct;
    }
    ADXCRS_Leave();
}

/* Counts a failed read; gives up when the file system cannot retry or the
 * retry limit is reached. */
static inline void adxstmf_retry(ADXSTM* stm) {
    if (cvFsIsAvailableRetry(stm->fp) == 0) {
        stm->stat = ADXSTM_STAT_ERR;
    } else if (adxstmf_num_rtry >= 0 && stm->rtryCnt >= adxstmf_num_rtry) {
        stm->stat = ADXSTM_STAT_ERR;
    } else if (stm->rtryCnt < 0x7FFFFFFF) {
        stm->rtryCnt++;
    }
}

void adxstmf_stat_exec(ADXSTM* stm) {
    SJ sj = stm->sj;
    SJCK ck1;
    SJCK ck2;
    SJCK ck;
    s32 stat;
    s32 numSct;
    s32 nbyte;
    s32 nsct;

    stat = cvFsGetStat(stm->fp);
    ADXCRS_Lock();
    if (stm->rdFlag == 1) {
        if (stat == CVFS_STAT_END) {
            stm->rdFlag = 0;
            ADXCRS_Unlock();
            nbyte = stm->rdSct * ADXSTM_SCT_SIZE;
            SJ_SplitChunk(&stm->ck, nbyte, &ck1, &ck2);
            sj->vtbl->PutChunk(sj, SJ_DATA, &ck1);
            sj->vtbl->UngetChunk(sj, SJ_FREE, &ck2);
            stm->curSct += stm->rdSct;
            stm->rdByte += nbyte;
            stm->ck.data = NULL;
            stm->ck.len = 0;
            numSct = stm->numSct;
            if (stm->curSct == stm->eosSct && stm->eosFunc != NULL) {
                stm->eosFunc(stm->eosObj);
            }
            if (stm->curSct >= numSct) {
                stm->stat = ADXSTM_STAT_END;
            } else if ((u32)stm->rdByte / ADXSTM_SCT_SIZE >= (u32)stm->maxRdSct && (u32)stm->maxRdSct < ADXSTM_MAX_SCT) {
                stm->stat = ADXSTM_STAT_END;
            }
            stm->rtryCnt = 0;
        } else if (stat == CVFS_STAT_ERR) {
            stm->rdFlag = 0;
            ADXCRS_Unlock();
            sj->vtbl->UngetChunk(sj, SJ_FREE, &stm->ck);
            stm->ck.data = NULL;
            stm->ck.len = 0;
            adxstmf_retry(stm);
        } else {
            ADXCRS_Unlock();
        }
    } else {
        ADXCRS_Unlock();
    }

    if (stm->stat == ADXSTM_STAT_ERR) return;

    ADXCRS_Lock();
    if (stm->rdFlag == 0) {
        stm->rdFlag = 1;
        stm->ck.data = NULL;
        stm->ck.len = 0;
        ADXCRS_Unlock();

        if (stm->pause == 1 || stm->stopReq == 1) {
            stm->rdFlag = 0;
            return;
        }
        if (stm->numSct == 0) {
            stm->rdFlag = 0;
            stm->rdSct = 0;
            stm->stat = ADXSTM_STAT_END;
            return;
        }
        if (sj == NULL || sj->vtbl == NULL) {
            stm->rdFlag = 0;
            adxstm_sj_internal_error_cnt++;
            return;
        }
        if (stm->bufSize - sj->vtbl->GetNumData(sj, SJ_FREE) >= stm->minBuf) {
            stm->rdFlag = 0;
            return;
        }

        sj->vtbl->GetChunk(sj, SJ_FREE, stm->maxBuf, &ck);
        nsct = ck.len / ADXSTM_SCT_SIZE;
        nsct = (nsct < stm->eosSct - stm->curSct) ? nsct : stm->eosSct - stm->curSct;
        nsct = (nsct < stm->numSct - stm->curSct) ? nsct : stm->numSct - stm->curSct;
        nsct = (nsct < stm->reqRdSct) ? nsct : stm->reqRdSct;
        cvFsSeek(stm->fp, stm->ofst + stm->curSct, 0);
        if (stm->maxRdSct != ADXSTM_MAX_SCT) {
            nsct = (nsct < stm->maxRdSct - stm->rdByte / ADXSTM_SCT_SIZE) ? nsct : stm->maxRdSct - stm->rdByte / ADXSTM_SCT_SIZE;
        }
        stm->rdSct = cvFsReqRd(stm->fp, nsct, ck.data);
        stm->ck.data = ck.data;
        stm->ck.len = ck.len;
        if (stm->rdSct <= 0) {
            sj->vtbl->UngetChunk(sj, SJ_FREE, &stm->ck);
            stm->ck.data = NULL;
            stm->ck.len = 0;
            stm->rdFlag = 0;
            if (cvFsGetStat(stm->fp) == CVFS_STAT_ERR) {
                adxstmf_retry(stm);
            }
        }
    } else {
        ADXCRS_Unlock();
    }
}

void ADXSTMF_ExecHndl(ADXSTM* stm) {
    s64 fsize;
    s32 sct;
    s32 unlocked;

    if (stm->rdFlag == 0) {
        if (stm->stopReq == 1) {
            stm->stopReq = 0;
            if (stm->startReq == 0) {
                stm->stat = ADXSTM_STAT_STOP;
            }
        }
        if (stm->closeReq == 1) {
            if (stm->fp != NULL) {
                void* fp = stm->fp;
                stm->fp = NULL;
                cvFsClose(fp);
            }
            ADXCRS_Lock();
            stm->closeReq = 0;
            stm->opened = 0;
            ADXCRS_Unlock();
        }

        ADXCRS_Lock();
        unlocked = 0;
        if (stm->openReq == 1) {
            if (stm->closeReq == 1) return;
            if (stm->opened == 0) {
                stm->opened = 1;
                ADXCRS_Unlock();
                unlocked = 1;
                if (stm->fp == NULL) {
                    stm->fp = cvFsOpen(stm->fname, stm->dir, 0);
                    if (stm->fp == NULL) {
                        ADXERR_CallErrFunc2_("E02110501 adxstmf_stat_exec: can't open ", stm->fname);
                        stm->stat = ADXSTM_STAT_ERR;
                        stm->opened = 0;
                        stm->openReq = 0;
                        return;
                    }
                }
            }
            if (stm->opened == 1) {
                if (unlocked == 0) {
                    ADXCRS_Unlock();
                }
                if (stm->openReq == 1 && stm->closeReq == 1) return;

                if (stm->dir == NULL) {
                    fsize = cvFsGetFileSize(stm->fname);
                    if (fsize < 0) {
                        fsize = cvFsGetFileSize(stm->fname);
                    }
                    sct = (fsize + ADXSTM_SCT_SIZE - 1) / ADXSTM_SCT_SIZE;
                } else {
                    cvFsSeek(stm->fp, 0, 2);
                    sct = cvFsTell(stm->fp);
                    fsize = sct * ADXSTM_SCT_SIZE;
                    cvFsSeek(stm->fp, 0, 0);
                }
                if (stm->fsize == ADXSTM_MAX_SCT * ADXSTM_SCT_SIZE) {
                    stm->fsize = fsize;
                    stm->numSct = sct;
                }
                if (stm->ofst > sct) {
                    stm->ofst = sct;
                }
                if (stm->numSct + stm->ofst > sct) {
                    stm->numSct = sct - stm->ofst;
                    stm->fsize = (s64)stm->numSct * ADXSTM_SCT_SIZE;
                }
                ADXSTM_Seek(stm, 0);
                stm->openReq = 0;
                if (cvFsGetStat(stm->fp) == CVFS_STAT_ERR) {
                    ADXERR_CallErrFunc2_("E05072801 adxstmf_stat_exec: can't open ", stm->fname);
                    if (stm->fp != NULL) {
                        void* fp = stm->fp;
                        stm->fp = NULL;
                        cvFsClose(fp);
                    }
                    stm->stat = ADXSTM_STAT_ERR;
                    stm->opened = 0;
                    stm->openReq = 0;
                    return;
                }
            }
        } else {
            ADXCRS_Unlock();
        }
        if (stm->startReq == 1) {
            stm->startReq = 0;
        }
    }

    if (stm->stat == ADXSTM_STAT_EXEC && stm->opened == 1 && stm->openReq == 0) {
        adxstmf_stat_exec(stm);
    }
}

void ADXSTM_ExecServer(void) {
    s32 i;
    ADXSTM* stm;

    ADXCRS_Enter();
    if (SVM_TestAndSet(&adxstmf_execsvr_flg)) {
        stm = adxstmf_obj;
        for (i = 0; i < ADXSTM_NUM_HN; i++) {
            if (stm->used == 1) {
                ADXSTMF_ExecHndl(stm);
            }
            stm++;
        }
        adxstmf_execsvr_flg = 0;
    }
    ADXCRS_Leave();
}

void ADXSTM_ExecFsSvr(void) {
    ADXCRS_Enter();
    cvFsExecServer();
    ADXCRS_Leave();
}

void ADXSTM_ExecFsIdle(void) {
}

s32 ADXSTM_SetBufSize(ADXSTM* stm, s32 min, s32 max) {
    ADXCRS_Enter();
    stm->minBuf = min;
    stm->maxBuf = max;
    ADXCRS_Leave();
    return 1;
}

s32 ADXSTM_SetReqRdSize(ADXSTM* stm, s32 nsct) {
    ADXCRS_Enter();
    stm->reqRdSct = nsct;
    ADXCRS_Leave();
    return 1;
}

s32 ADXSTM_GetFileLen(ADXSTM* stm) {
    s32 len;
    ADXCRS_Enter();
    len = stm->fsize;
    ADXCRS_Leave();
    return len;
}

s64 ADXSTM_GetFileLen64(ADXSTM* stm) {
    s64 len;
    ADXCRS_Enter();
    len = stm->fsize;
    ADXCRS_Leave();
    return len;
}

s32 ADXSTM_GetFileSct(ADXSTM* stm) {
    s32 sct;
    ADXCRS_Enter();
    sct = stm->numSct;
    ADXCRS_Leave();
    return sct;
}

void ADXSTM_SetPause(ADXSTM* stm, s32 sw) {
    ADXCRS_Enter();
    stm->pause = sw;
    ADXCRS_Leave();
}

void ADXSTM_SetSj(ADXSTM* stm, SJ sj) {
    ADXCRS_Enter();
    stm->sj = sj;
    ADXCRS_Lock();
    stm->bufSize = sj->vtbl->GetNumData(sj, SJ_FREE) + sj->vtbl->GetNumData(sj, SJ_DATA);
    ADXCRS_Unlock();
    stm->maxBuf = stm->bufSize;
    stm->minBuf = stm->bufSize;
    ADXCRS_Leave();
}

s32 ADXSTM_IsOpenedFile(ADXSTM* stm) {
    return stm->opened;
}

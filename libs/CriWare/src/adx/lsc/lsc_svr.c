// Link stream controller: the server that reads the entered files in turn.
// libs/CriWare/src/adx/lsc/lsc_svr.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/lsc/lsc.h"

void lsc_StatWait(LSC* lsc);
void lsc_StatEnd(LSC* lsc);

/* name-guess: retail keeps the join behind a test that the compiler removed, so rdFlag is tested here */
static void lsc_StartRead(LSC* lsc) {
    if (lsc->rdFlag == 0) {
        ADXSTM_SetBufSize(lsc->adxstm, lsc->flowLimit, lsc->bufSiz);
        ADXSTM_Seek(lsc->adxstm, 0);
        ADXSTM_Start(lsc->adxstm);
        lsc->rdFlag = 1;
    }
}

/* Start reading the file in turn */
void lsc_StatWait(LSC* lsc) {
    LSC_STM* stm = &lsc->stm[lsc->rdIdx];
    char* fname;
    u32 len;
    u32 sum;
    u32 i;

    if (lsc->numStm <= 0) return;

    ADXSTM_StopNw(lsc->adxstm);
    ADXSTM_ReleaseFileNw(lsc->adxstm);

    fname = stm->fname;
    len = strlen(fname);
    sum = 0;
    for (i = 0; i < len; i++) {
        sum += (u8)fname[i];
    }
    if (sum != stm->sum) {
        LSC_CallErrFunc_("E0013: '%s' is different from entry file name.(LSC_ExecServer)\n", fname);
        return;
    }

    ADXSTM_BindFileNw(lsc->adxstm, fname, stm->dir, stm->ofst, (s64)stm->nsct << 11);
    ADXSTM_SetEos(lsc->adxstm, stm->nsct);
    lsc->nsct = stm->nsct;
    stm->rdSct = 0;
    lsc->rdFlag = 0;
    lsc_StartRead(lsc);
    stm->stat = LSC_STM_STAT_READ;
}

/* Watch the file being read */
static void lsc_StatRead(LSC* lsc) {
    LSC_STM* stm = &lsc->stm[lsc->rdIdx];
    s32 stat;

    if (lsc->adxstm == NULL) {
        LSC_CallErrFunc_("E0007: lsc->fp=NULL\n");
        return;
    }
    stat = ADXSTM_GetStat(lsc->adxstm);
    switch (stat) {
    case ADXSTM_STAT_ERR:
        lsc->stat = LSC_STAT_ERR;
        break;
    case ADXSTM_STAT_EXEC:
        stm->rdSct = ADXSTM_Tell(lsc->adxstm);
        break;
    case ADXSTM_STAT_END:
        stm->rdSct = lsc->nsct;
        stm->stat = LSC_STM_STAT_END;
        break;
    }
}

/* Go on to the next file, entering the finished one again when looping */
void lsc_StatEnd(LSC* lsc) {
    char* fname = NULL;
    void* dir = NULL;
    s32 ofst = 0;
    s32 nsct = 0;

    if (lsc->adxstm == NULL) return;

    if (lsc->lpFlag == 1) {
        LSC_STM* stm = &lsc->stm[lsc->rdIdx];

        fname = stm->fname;
        dir = stm->dir;
        ofst = stm->ofst;
        nsct = stm->nsct;
    }
    lsc->numStm--;
    lsc->rdIdx = (lsc->rdIdx + 1) % LSC_MAX_STM;
    if (lsc->numStm <= 0) {
        LSC_CallStatFunc();
        lsc->stat = LSC_STAT_WAIT;
    }
    if (lsc->lpFlag == 1) {
        LSC_EntryFileRange(lsc, fname, dir, ofst, nsct);
    }
}

void lsc_ExecHndl(LSC* lsc) {
    if (lsc->pause == 1) return;
    if (lsc->stat != LSC_STAT_EXEC) return;
    if (lsc->numStm <= 0) return;

    if (lsc->stm[lsc->rdIdx].stat == LSC_STM_STAT_READ) {
        lsc_StatRead(lsc);
    }
    if (lsc->stm[lsc->rdIdx].stat == LSC_STM_STAT_END) {
        lsc_StatEnd(lsc);
    }
    if (lsc->stm[lsc->rdIdx].stat == LSC_STM_STAT_WAIT) {
        lsc_StatWait(lsc);
    }
}

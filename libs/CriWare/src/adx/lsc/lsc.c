// Link stream controller: handles and the ring of entered files.
// libs/CriWare/src/adx/lsc/lsc.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/lsc/lsc.h"

static LSC* lsc_Create(SJ sj);
static void lsc_ResetEntry(LSC* lsc);
static s32 lsc_EntryFileRange(LSC* lsc, char* fname, void* dir, s32 ofst, s32 nsct);

LSC* LSC_Create(SJ sj) {
    LSC* lsc;

    LSC_Enter();
    lsc = lsc_Create(sj);
    LSC_Leave();
    return lsc;
}

static LSC* lsc_Create(SJ sj) {
    s32 crs;
    LSC* lsc;
    s32 i;
    LSC* p;

    if (sj == NULL) {
        LSC_CallErrFunc_("E2005012801: Invalid parameter=sj (LSC_Create)\n");
        return NULL;
    }
    LSC_LockCrs(&crs);
    lsc = NULL;
    for (i = 0, p = lsc_obj; i < LSC_MAX_OBJ; p++, i++) {
        if (p->used == 0) {
            lsc = &lsc_obj[i];
            break;
        }
    }
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012802: Not enough instance (LSC_Create)\n");
    } else {
        memset(lsc, 0, sizeof(LSC_OBJ));
        lsc->sj = sj;
        lsc->stat = LSC_STAT_STOP;
        lsc->bufSiz = sj->vtbl->GetNumData(sj, SJ_FREE) + sj->vtbl->GetNumData(sj, SJ_DATA);
        lsc->flowLimit = lsc->bufSiz * 8 / 10;
        for (i = 0; i < LSC_MAX_STM; i++) {
            lsc->stm[i].stat = LSC_STM_STAT_WAIT;
        }
        lsc->used = 1;
    }
    LSC_UnlockCrs(&crs);
    return lsc;
}

void LSC_Destroy(LSC* lsc) {
    LSC_Enter();
    if (lsc != NULL) {
        LSC_Stop(lsc);
        lsc->used = 0;
        memset(lsc, 0, sizeof(LSC_OBJ));
    }
    LSC_Leave();
}

void LSC_SetStmHndl(LSC* lsc, ADXSTM* stm) {
    LSC_Enter();
    lsc->adxstm = stm;
    LSC_Leave();
}

s32 LSC_EntryFname(LSC* lsc, char* fname) {
    s32 id;

    LSC_Enter();
    id = lsc_EntryFileRange(lsc, fname, NULL, 0, 0xFFFFF);
    LSC_Leave();
    return id;
}

s32 LSC_EntryFileRange(LSC* lsc, char* fname, void* dir, s32 ofst, s32 nsct) {
    s32 id;

    LSC_Enter();
    id = lsc_EntryFileRange(lsc, fname, dir, ofst, nsct);
    LSC_Leave();
    return id;
}

static s32 lsc_EntryFileRange(LSC* lsc, char* fname, void* dir, s32 ofst, s32 nsct) {
    LSC_STM* stm;
    s32 id;
    u32 i;
    u32 len;

    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012803: Invalid parameter lsc=NULL\n");
        return -1;
    }
    if (lsc->numStm >= LSC_MAX_STM) return -1;
    if (fname == NULL) {
        LSC_CallErrFunc_("E2005012804: Invalid parameter fname=%s\n");
        return -1;
    }

    id = lsc->stm[(lsc->wrIdx + LSC_MAX_STM - 1) % LSC_MAX_STM].id;
    id = (id == 0x7FFFFFFF) ? 0 : id + 1;
    stm = &lsc->stm[lsc->wrIdx];
    stm->id = id;
    stm->fname = fname;
    len = strlen(fname);
    stm->sum = 0;
    for (i = 0; i < len; i++) {
        stm->sum += (u8)fname[i];
    }
    stm->ofst = ofst;
    stm->nsct = nsct;
    stm->dir = dir;
    stm->stat = LSC_STM_STAT_WAIT;
    stm->rdSct = 0;
    lsc->numStm++;
    lsc->wrIdx = (lsc->wrIdx + 1) % LSC_MAX_STM;
    if (lsc->stat == LSC_STAT_WAIT) lsc->stat = LSC_STAT_EXEC;
    return id;
}

/* Forget the entered files of a stopped controller */
static void lsc_ResetEntry(LSC* lsc) {
    LSC_Enter();
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012805: Invalid parameter lsc=NULL\n");
    } else if (lsc->stat == LSC_STAT_STOP) {
        lsc->wrIdx = 0;
        lsc->rdIdx = 0;
        lsc->numStm = 0;
    }
    LSC_Leave();
}

void LSC_Start(LSC* lsc) {
    s32 crs;

    LSC_Enter();
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012806: Invalid parameter lsc=NULL\n");
    } else {
        LSC_LockCrs(&crs);
        if (lsc->stat != LSC_STAT_STOP) {
            LSC_Stop(lsc);
        }
        if (lsc->numStm > 0) {
            lsc->stat = LSC_STAT_EXEC;
        } else {
            lsc->stat = LSC_STAT_WAIT;
        }
        LSC_UnlockCrs(&crs);
    }
    LSC_Leave();
}

void LSC_Stop(LSC* lsc) {
    LSC_Enter();
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012807: Invalid parameter lsc=NULL\n");
    } else {
        if (lsc->adxstm != NULL) {
            ADXSTM_Stop(lsc->adxstm);
            lsc->rdFlag = 0;
        }
        if (lsc->stat != LSC_STAT_STOP) {
            lsc->stat = LSC_STAT_STOP;
            lsc->nsct = 0;
            lsc_ResetEntry(lsc);
            lsc->field_0x34 = 0;
        }
    }
    LSC_Leave();
}

void LSC_Pause(LSC* lsc, s32 sw) {
    LSC_Enter();
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012808: Invalid parameter lsc=NULL\n");
    } else if (sw == 1) {
        lsc->pause = 1;
    } else {
        lsc->pause = 0;
    }
    LSC_Leave();
}

void LSC_ExecServer(void) {
    s32 crs;
    s32 i;
    LSC* lsc;

    LSC_Enter();
    LSC_LockCrs(&crs);
    lsc = lsc_obj;
    for (i = 0; i < LSC_MAX_OBJ; i++, lsc++) {
        if (lsc->used == 1) {
            lsc_ExecHndl(lsc);
        }
    }
    LSC_UnlockCrs(&crs);
    LSC_Leave();
}

s32 LSC_GetStat(LSC* lsc) {
    s32 stat;

    LSC_Enter();
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012809: Invalid parameter lsc=NULL\n");
        stat = -1;
    } else {
        stat = lsc->stat;
    }
    LSC_Leave();
    return stat;
}

s32 LSC_GetNumStm(LSC* lsc) {
    s32 num;

    LSC_Enter();
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012810: Invalid parameter lsc=NULL\n");
        num = -1;
    } else {
        num = lsc->numStm;
    }
    LSC_Leave();
    return num;
}

// name-guess: LSC_GetStmId to LSC_GetStmRdSct and LSC_GetFlowLimit are not
// linked into the game, only their error texts are.
s32 LSC_GetStmId(LSC* lsc, s32 no) {
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012811: Invalid parameter lsc=NULL\n");
        return -1;
    }
    if (no < 0 || no >= lsc->numStm) {
        LSC_CallErrFunc_("E2005012812: Invalid parameter no=%d\n", no);
        return -1;
    }
    return lsc->stm[(lsc->rdIdx + no) % LSC_MAX_STM].id;
}

static LSC_STM* lsc_SearchStm(LSC* lsc, s32 id) {
    s32 i;

    for (i = 0; i < LSC_MAX_STM; i++) {
        if (lsc->stm[i].id == id) return &lsc->stm[i];
    }
    return NULL;
}

const char* LSC_GetStmFname(LSC* lsc, s32 id) {
    LSC_STM* stm;

    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012813: Invalid parameter lsc=NULL\n");
        return NULL;
    }
    stm = lsc_SearchStm(lsc, id);
    if (stm == NULL) {
        LSC_CallErrFunc_("E2005012814: Can not find stream ID =%d\n", id);
        return NULL;
    }
    return stm->fname;
}

s32 LSC_GetStmStat(LSC* lsc, s32 id) {
    LSC_STM* stm;

    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012815: Invalid parameter lsc=NULL\n");
        return -1;
    }
    stm = lsc_SearchStm(lsc, id);
    if (stm == NULL) {
        LSC_CallErrFunc_("E2005012816: Can not find stream ID =%d\n", id);
        return -1;
    }
    return stm->stat;
}

s32 LSC_GetStmRdSct(LSC* lsc, s32 id) {
    LSC_STM* stm;

    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012817: Invalid parameter lsc=NULL\n");
        return -1;
    }
    stm = lsc_SearchStm(lsc, id);
    if (stm == NULL) {
        LSC_CallErrFunc_("E2005012818: Can not find stream ID =%d\n", id);
        return -1;
    }
    return stm->rdSct;
}

void LSC_SetFlowLimit(LSC* lsc, s32 min) {
    LSC_Enter();
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012819: Invalid parameter lsc=NULL\n");
    } else if (min < 0 || min > lsc->bufSiz) {
        LSC_CallErrFunc_("E2005012820: Invalid parameter min_val=%d\n", min);
    } else {
        lsc->flowLimit = min;
    }
    LSC_Leave();
}

s32 LSC_GetFlowLimit(LSC* lsc) {
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012821: Invalid parameter lsc=NULL\n");
        return -1;
    }
    return lsc->flowLimit;
}

/* Called when every entered file has been read */
void (*lsc_stat_func)(void* obj, void* arg);
void* lsc_stat_obj1;
void* lsc_stat_obj2;

void LSC_CallStatFunc(void) {
    if (lsc_stat_func != NULL) {
        lsc_stat_func(lsc_stat_obj1, lsc_stat_obj2);
    }
}

void LSC_SetLpFlg(LSC* lsc, s32 flg) {
    LSC_Enter();
    if (lsc == NULL) {
        LSC_CallErrFunc_("E2005012822: Invalid parameter lsc=NULL\n");
    } else {
        lsc->lpFlag = flg;
    }
    LSC_Leave();
}

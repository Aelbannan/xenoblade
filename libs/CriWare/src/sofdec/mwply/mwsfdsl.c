// Seamless ("link stream") and endless playback of a player.
// libs/CriWare/src/sofdec/mwply/mwsfdsl.c

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"
#include "libs/CriWare/src/adx/adxf/adxf.h"


void mwPlyEntryFname(MWSFDPLY* self, char* fname) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122633 mwPlyEntryFname: handle is invalid.");
        return;
    }
    if (fname == NULL) {
        MWSFSVM_Error("E10915B mwPlyEntryFname: fname is NULL.");
        return;
    }
    if (gpMwPlyTraceCb != NULL) {
        sTraceEntryFname.entry.args[0].value = self;
        sTraceEntryFname.entry.args[1].value = (void*)fname;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceEntryFname.entry);
    }
    if (self->prm.fmt != 10) {
        if (LSC_EntryFname(self->lsc, fname) < 0) {
            self->stat = MWSFD_STAT_ERROR;
            MWSFSVM_Error("E204021: mwPlyEntryFname: Can't entry file'%s'", fname);
        } else {
            self->entryNum++;
        }
    }
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceEntryFname.exit);
    }
}

void mwPlyStartSeamless(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122634 mwPlyStartSeamless: handle is invalid.");
        return;
    }
    if (gpMwPlyTraceCb != NULL) {
        sTraceStartSeamless.entry.args[0].value = self;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceStartSeamless.entry);
    }
    mwPlyLinkStm(self, 1);
    mwPlyStartSj(self, self->rbf);
    MWSFPLY_SetFlowLimit(self);
    LSC_Start(self->lsc);
    if (self->sj != NULL) {
        self->sj->vtbl->Reset(self->sj);
    }
    MWSFCRE_SetSupplySj(self);
    self->frmApi = 0;
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceStartSeamless.exit);
    }
}

void mwPlySetSeamlessLp(MWSFDPLY* self, s32 flg) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122641 mwPlySetLpFlg: handle is invalid.");
        return;
    }
    if (gpMwPlyTraceCb != NULL) {
        sTraceSetSeamlessLp.entry.args[0].value = self;
        sTraceSetSeamlessLp.entry.args[1].value = &flg;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceSetSeamlessLp.entry);
    }
    LSC_SetLpFlg(self->lsc, flg);
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceSetSeamlessLp.exit);
    }
}

void mwPlyStartFnameLp(MWSFDPLY* self, char* fname) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122630 mwPlyStartFnameLp: handle is invalid.");
        return;
    }
    if (fname == NULL) {
        MWSFSVM_Error("E10915A mwPlyStartFnameLp: fname is NULL.");
        return;
    }
    if (gpMwPlyTraceCb != NULL) {
        sTraceStartFnameLp.entry.args[0].value = self;
        sTraceStartFnameLp.entry.args[1].value = (void*)fname;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceStartFnameLp.entry);
    }
    MWSFPLY_RecordFname(self, fname);
    if (self->prm.fmt != 10) {
        LSC_Stop(self->lsc);
        mwPlyEntryFname(self, self->fname);
        mwPlySetSeamlessLp(self, 1);
        mwPlyStartSeamless(self);
        self->lpType = MWSFD_LP_FNAME;
        self->lpStart = 1;
        if (self->lpRestart == 0) {
            self->lpStat = 1;
        }
    }
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceStartFnameLp.exit);
    }
}

void mwPlyReleaseLp(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122631 mwPlyReleaseLp: handle is invalid.");
        return;
    }
    if (gpMwPlyTraceCb != NULL) {
        sTraceReleaseLp.entry.args[0].value = self;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceReleaseLp.entry);
    }
    mwPlySetSeamlessLp(self, 0);
    mwPlyReleaseSeamless(self);
    self->lpStat = 4;
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceReleaseLp.exit);
    }
}

void mwPlyReleaseSeamless(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122635 mwPlyReleaseSeamless: handle is invalid.");
        return;
    }
    if (gpMwPlyTraceCb != NULL) {
        sTraceReleaseSeamless.entry.args[0].value = self;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceReleaseSeamless.entry);
    }
    mwPlyLinkStm(self, 0);
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceReleaseSeamless.exit);
    }
}

void mwPlyEntryAfs(MWSFDPLY* self, s32 pid, s32 fid) {
    LSC* lsc;
    void* dir;
    s32 ofst;
    s32 nsct;

    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122636 mwPlyEntryAfs: handle is invalid.");
        return;
    }
    lsc = self->lsc;
    if (ADXF_GetFnameRangeEx(pid, fid, self->fname, &dir, &ofst, &nsct) == 0) {
        LSC_EntryFileRange(lsc, ADXF_GetFnameFromPt(pid), dir, ofst, nsct);
    } else {
        MWSFSVM_Error("E008311 mwPlyEntryAfs: can't entry pid=%d fid=%d", pid, fid);
    }
}

void mwPlyStartAfsLp(MWSFDPLY* self, s32 pid, s32 fid) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122632 mwPlyStartAfsLp: handle is invalid.");
        return;
    }
    LSC_Stop(self->lsc);
    mwPlyEntryAfs(self, pid, fid);
    mwPlySetSeamlessLp(self, 1);
    mwPlyStartSeamless(self);
    self->lpType = MWSFD_LP_AFS;
    self->lpPid = pid;
    self->lpFid = fid;
    self->lpStart = 1;
    if (self->lpRestart == 0) {
        self->lpStat = 1;
    }
}

void mwPlyEntryFnameRange(MWSFDPLY* self, char* fname, s32 ofst, s32 nsct) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E407023 mwPlyEntryFnameRange: handle is invalid.");
        return;
    }
    LSC_EntryFileRange(self->lsc, fname, NULL, ofst, nsct);
}

void mwPlyStartFnameRangeLp(MWSFDPLY* self, char* fname, s32 ofst, s32 nsct) {
    char* name;

    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E407024 mwPlyStartFnameRangeLp: handle is invalid.");
        return;
    }
    MWSFPLY_RecordFname(self, fname);
    LSC_Stop(self->lsc);
    name = self->fname;
    mwPlyEntryFnameRange(self, name, ofst, nsct);
    mwPlySetSeamlessLp(self, 1);
    mwPlyStartSeamless(self);
    self->lpType = MWSFD_LP_RANGE;
    self->lpOfst = ofst;
    self->lpNsct = nsct;
    self->lpStart = 1;
    if (self->lpRestart == 0) {
        self->lpStat = 1;
    }
}

s32 MWSFLSC_IsFsStatErr(LSC* lsc) { return LSC_GetStat(lsc) == LSC_STAT_ERR; }

void MWSFLSC_SetFlowLimit(MWSFDPLY* self, s32 min) {
    if (self->lsc != NULL) {
        LSC_SetFlowLimit(self->lsc, min);
    }
}

void MWSFLSC_Pause(MWSFDPLY* self, s32 sw) {
    if (self->lsc != NULL) {
        LSC_Pause(self->lsc, sw);
    }
}

void mwPlyLinkStm(MWSFDPLY* self, s32 sw) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122642 mwPlyLinkStm: handle is invalid.");
        return;
    }
    if (self->linkSw == 1 && sw == 0) {
        self->linkEnd = 1;
    }
    self->linkSw = sw;
}

// Only the error texts of the next two are linked.
void mwPlyGetSlFname(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122637 mwPlyGetSlFname: handle is invalid.");
    }
}

// name-guess: the two orphan retail strings name an stm-number formatter.
void mwPlyFormatStmNo(s32 stmNo, u32 hi, u32 lo) {
    if ((u32)stmNo > 0xf) {
        MWSFSVM_Error("E10821B : Invalid value of stm_no : %d", stmNo);
        return;
    }
    MWSFSVM_Error("%08x.%08x", hi, lo);
}

/* Time at which the last round of the loop has to be released: one and a half
 * lengths of the stream before the end of what is buffered */
static s32 mwsfsl_CalcLpTime(MWSFDPLY* self) {
    s32 bufTime;
    s32 fps;

    MWSFD_GetCond(self, 54, &bufTime);
    SFD_GetFps(self->sfd, &fps);
    if (fps <= 0) {
        MWSFSVM_Error("E05080801 framerate of movie is invalid.");
        self->lpTime = bufTime;
        return -1;
    }
    self->lpTime = bufTime - mwPlyGetTotalFrmNum(self) * 1000 / fps * 3000 / 2;
    return self->lpTime;
}

/* Start again after the playback has ended */
static void mwsfsl_RestartLp(MWSFDPLY* self) {
    s32 ncount;
    s32 tscale;

    mwPlyGetTime(self, &ncount, &tscale);
    self->lpRestart = 1;
    switch (self->lpType) {
    case MWSFD_LP_FNAME:
        mwPlyStartFnameLp(self, self->fname);
        break;
    case MWSFD_LP_AFS:
        mwPlyStartAfsLp(self, self->lpPid, self->lpFid);
        break;
    case MWSFD_LP_RANGE:
        mwPlyStartFnameRangeLp(self, self->fname, self->lpOfst, self->lpNsct);
        break;
    }
    self->lpRestart = 0;
    self->lpCnt++;
}

/* Let the stream end when the time has come */
static void mwsfsl_CheckReleaseLp(MWSFDPLY* self) {
    s32 ncount;
    s32 tscale;

    mwPlyGetTime(self, &ncount, &tscale);
    if (self->lpTime / 1000 > ncount / tscale) return;
    if (self->lpStat == 2) {
        mwPlyReleaseLp(self);
        self->lpStat = 3;
    }
}

/* Keep a player that was started by one of the loop functions going */
void mwPlyExecInfiniteLoopHandle(MWSFDPLY* self) {
    if (self->lpSw == 0) return;
    if (self->lpStart == 0) return;

    if (self->lpStat == 1 && mwPlyGetStat(self) == MWSFD_STAT_PLAYING) {
        if (mwsfsl_CalcLpTime(self) >= 0) {
            self->lpStat = 2;
        } else {
            return;
        }
    }
    if (self->lpStat == 2 || self->lpStat == 3) {
        if (mwPlyGetRareStat(self) == MWSFD_STAT_PLAYEND) {
            mwsfsl_RestartLp(self);
        }
        mwsfsl_CheckReleaseLp(self);
    }
}

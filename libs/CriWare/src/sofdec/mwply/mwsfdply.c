// Starting, stopping and pausing a player.
// libs/CriWare/src/sofdec/mwply/mwsfdply.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"

// name-guess: the mwPly functions without a retail address are not linked into
// the game; their names and first checks come from the error texts.

s32 mwPlySfdStandby(MWSFDPLY* self) {
    if (SFD_Standby(self->sfd) != 0) {
        MWSFLIB_SetErrCode(-0x137);
        MWSFSVM_Error("E20010703F mwPlySfdStandby");
        return -0x137;
    }
    return 0;
}

s32 mwPlySfdStart(MWSFDPLY* self) {
    if (SFD_Start(self->sfd) != 0) {
        MWSFLIB_SetErrCode(-0x133);
        MWSFSVM_Error("E20010703G mwPlySfdStart");
        return -0x133;
    }
    return 0;
}

void mwsfply_ChkPaStat(s32 stat) {
    if (stat < 0) MWSFSVM_Error("E10821A : Invalid value of SFD_GetPaStat : %d", stat);
}

void mwPlyTermSupply(MWSFDPLY* self) {
    if (SFD_TermSupply(self->sfd) != 0) {
        MWSFSVM_Error("E06083101 mwPlyTermSupply: can't term");
    }
}

/* Whether the player decodes at a pause boundary has to be waited for */
static void mwsfply_SleepSvr(MWSFDPLY* self, SfdHandle* sfd) {
    s32 sw;

    if (MWSFD_GetPauseBdr() == 1 && self->prm.fmt == 1) {
        if (SFD_GetCond(sfd, 6, &sw) == 0) {
            if (sw == 1) mwlSfdSleepDecSvr(self);
        } else {
            mwlSfdSleepDecSvr(self);
        }
    }
}

static void mwsfply_Pause(MWSFDPLY* self, s32 sw) {
    SfdHandle* sfd;

    sfd = self->sfd;
    mwsfply_SleepSvr(self, sfd);
    if (SFD_Pause(sfd, sw) != 0) {
        MWSFLIB_SetErrCode(-0x136);
        MWSFSVM_Error("E2007 mwPlyPause; can't pause (%s)", (sw == 1) ? "ON" : "OFF");
    }
    MWSST_GetTime(&self->sst[0], sw);
    MWSST_GetTime(&self->sst[1], sw);
    self->pause = sw;
}

/* Forget the chunks of a playback from memory */
static void mwsfply_ResetUni(MWSFDPLY* self) {
    SJ uni = self->uni;

    self->uniCkFlg = 0;
    self->uniCk.data = NULL;
    self->uniCk.len = 0;
    self->uniCkNum = 0;
    if (uni != NULL) {
        uni->vtbl->Reset(uni);
    }
}

/* Pause again a player that was started while it was paused */
static void mwsfply_RestorePause(MWSFDPLY* self, s32 sw) {
    if (self->pause == 0 && sw == 0) return;
    mwsfply_Pause(self, sw);
}

/* Bring a stopped player to the state in which SFD waits for data */
void mw_sfd_start_ex(MWSFDPLY* self) {
    MWSFLIB_GetLibWorkPtr();
    self->stopReq = 0;
    MWSFLSC_Pause(self, 0);
    if (self->sfd != NULL) {
        if (MWSFCRE_ResetSfdHn(self) != 0) {
            MWSFSVM_Error("E0203263 mw_sfd_start_ex: RESET failed.");
            return;
        }
        MWSST_Reset(self, 0);
        MWSST_Reset(self, 1);
        MWSFTAG_ResetAinfSj(self);
        if (MWSFTAG_SetAinfSj(self) != 0) {
            MWSFSVM_Error("E201213 mw_sfd_start_ex: can't set AddInfSJ");
            return;
        }
        MWSFTAG_InitTagInf(self);
        MWSFFRM_InitSfhInfTable(self);
    }
    if (self->startFn != NULL) {
        self->startFn(self->startObj);
    }
    self->field_0x684 = -1;
    self->field_0x688 = -1;
    self->field_0x68c = -1;
    self->getFrmCnt = 0;
    self->relFrmCnt = 0;
    if (self->linkSw == 1) {
        if (SFD_SetConcatPlay(self->sfd) != 0) {
            MWSFSVM_Error("E08031101 mwPlyStartXX: can't link stream");
        }
        MWSST_SetLnkSw(&self->sst[0], 1);
        MWSST_SetLnkSw(&self->sst[1], 1);
    }
    mwPlySfdStandby(self);
    mwsfply_RestorePause(self, self->pause);
    MWSST_GetTime(&self->sst[0], 1);
    MWSST_GetTime(&self->sst[1], 1);
    MWSST_StartSj(&self->sst[0]);
    MWSST_StartSj(&self->sst[1]);
    MWSFD_SetAudioSw(self, self->audioSw);
    MWSFD_SetVideoSw(self, self->videoSw);
    self->skipFrmCnt = 0;
    self->linkEnd = 0;
    self->stat = MWSFD_STAT_PREP;
    self->frmApi = 0;
}

void mwPlyStartFname(MWSFDPLY* self, const char* fname) {
    if (gpMwPlyTraceCb != NULL) {
        sTraceStartFname.entry.args[0].value = self;
        sTraceStartFname.entry.args[1].value = (void*)fname;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceStartFname.entry);
    }
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122601 mwPlyStartFname: handle is invalid.");
    } else if (fname == NULL) {
        MWSFSVM_Error("E10915C mwPlyStartFname: fname is NULL.");
    } else if (self->prm.fmt != 10) {
        MWSFD_SetProhibitServer(1);
        mwPlySetSeamlessLp(self, 0);
        mwPlyLinkStm(self, 0);
        self->sj = self->rbf;
        mwSfdStopDec(self);
        mw_sfd_start_ex(self);
        MWSFD_SetProhibitServer(0);
        MWSFPLY_RecordFname(self, fname);
        self->fileDir = NULL;
        self->fileOfst = 0;
        self->fileNsct = 0xFFFFF;
        self->startReq = 1;
        MWSFSEE_StartFnameSub1(self, 0, -1);
        MWSFSEE_StartFnameSub2(self, 0, -1);
    }
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceStartFname.exit);
    }
}

void mwPlyEntryMem(MWSFDPLY* self, s32 num, s32 siz) {
    if (num > 16) MWSFSVM_Error("E08111003 memory entry is over 16.");
    if (siz < 0) MWSFSVM_Error("E08111002 failed to get file size form sofdec header.");
}

void mwPlyStartMemSeamless(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E08111004 mwPlyStartMemSeamless: handle is invalid.");
        return;
    }
    if (self->prm.fmt == 2) {
        MWSFSVM_Error("E08111005 mwPlyStartMemSeamless: can't play file type MPV. Use memory file system(MFS).");
    }
}

void mwPlyStartMem(MWSFDPLY* self, s32 siz) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122610 mwPlyStartMem: handle is invalid.");
        return;
    }
    if (self->prm.fmt == 2) {
        MWSFSVM_Error("E4111701 mwPlyStartMem: can't play file type MPV. Use memory file system(MFS).");
        return;
    }
    if (siz < 0) MWSFSVM_Error("E08111001 failed to get file size form sofdec header.");
}

void mwPlyStartSj(MWSFDPLY* self, SJ sj) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122609 mwply_StartSj: handle is invalid.");
        return;
    }
    MWSFD_SetProhibitServer(1);
    mwSfdStopDec(self);
    self->sj = sj;
    self->usrSjType = 2;
    self->usrSjBuf = NULL;
    self->usrSjSiz = 0;
    self->usrSjExt = 0;
    mw_sfd_start_ex(self);
    MWSFD_SetProhibitServer(0);
}

void mwSfdStopDec(MWSFDPLY* self) {
    SfdHandle* sfd = self->sfd;

    if (sfd == NULL) return;
    mwlSfdSleepDecSvr(self);
    self->stat = MWSFD_STAT_STOP;
    self->sfd = NULL;
    if (SFD_Stop(sfd) != 0) {
        MWSFLIB_SetErrCode(-0x134);
        MWSFSVM_Error("E2003 mwSfdStop:can't stop SFD");
    }
    self->sfd = sfd;
    MWSST_Stop(&self->sst[0]);
    MWSST_Stop(&self->sst[1]);
    self->field_0x630 = 0;
    if (self->stm != NULL) {
        MWSTM_ReqStop(self->stm);
    }
    if (self->lsc != NULL) {
        LSC_Stop(self->lsc);
    }
    mwsfply_ResetUni(self);
    if (self->lpRestart == 0) {
        self->lpStat = 0;
        self->lpType = 0;
        self->lpStart = 0;
        self->lpCnt = 0;
        self->lpTime = -1;
    } else {
        self->lpStat = 2;
    }
    self->stopReq = 0;
    MWSFLSC_Pause(self, 0);
}

void mwPlyStop(MWSFDPLY* self) {
    mwPlyRequestStop(self);
    if (gpMwPlyTraceCb != NULL) {
        sTraceStop.entry.args[0].value = self;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceStop.entry);
    }
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122602 mwSfdStop: handle is invalid.");
    } else {
        mwSfdStopDec(self);
        mwPlyLinkStm(self, 0);
        self->entryNum = 0;
        LSC_Stop(self->lsc);
    }
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceStop.exit);
    }
}

void mwPlyStepFrame(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E11226041 mwPlyStepFrame; handle is invalid.");
}

void mwPlyPause(MWSFDPLY* self, s32 sw) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122604 mwPlyPause; handle is invalid.");
        return;
    }
    if (self->pause == 0 && sw == 0) return;
    if (self->pause == 1 && sw == 1) return;
    mwsfply_Pause(self, sw);
}

void mwPlyControlVideoDecoding_ext(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E1110801 mwPlyControlVideoDecoding_ext; handle is invalid.");
}

void MWSFPLY_SetFlowLimit(MWSFDPLY* self) {
    s32 siz = self->rbfSiz;

    MWSFD_SetFlowLimit(self, siz * 0.8, siz);
}

void mwPlyStartAfs(MWSFDPLY* self, s32 pid, s32 fid) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122638 mwPlyStartAfs: handle is invalid.");
        return;
    }
    MWSFSVM_Error("E211151 ADXF_GetFnameRangeEx() faild.");
    MWSFSVM_Error("%08x.%08x", pid, fid);
}

void mwPlyChkSupply(MWSFDPLY* self) {
    if (self->stm != NULL && MWSTM_GetStat(self->stm) == ADXSTM_STAT_END) {
        mwPlyTermSupply(self);
    }
}

void MWSFPLY_RecordFname(MWSFDPLY* self, const char* fname) {
    if ((s32)strlen(fname) > self->fnameSiz) {
        MWSFSVM_Error("E211121 filename is longer.");
        strncpy(self->fname, fname, self->fnameSiz);
    } else {
        strcpy(self->fname, fname);
    }
}

void mwPlyStartFnameRange(MWSFDPLY* self, const char* fname) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E407021 mwPlyStartFnameRange: handle is invalid.");
        return;
    }
    if (fname == NULL) MWSFSVM_Error("E407022 mwPlyStartFnameRange: fname is NULL.");
}

void mwPlyStartIpicture(MWSFDPLY* self, const s32* tbl, s32 num) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E7021901 mwPlyStartIpicture: handle is invalid.");
        return;
    }
    if (tbl == NULL) {
        MWSFSVM_Error("E7021901 mwPlyStartIpicture: parametar error.");
        return;
    }
    if (num <= 0) {
        MWSFSVM_Error("E7021901 mwPlyStartIpicture: seekipic_tbl indicates that data is not only I picture.");
    }
}

/* Ask for a stop, the server carries it out when the file system is idle */
void mwPlyRequestStop(MWSFDPLY* self) {
    if (gpMwPlyTraceCb != NULL) {
        sTraceRequestStop.entry.args[0].value = self;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceRequestStop.entry);
    }
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E5090602 mwPlyRequestStop: handle is invalid.");
    } else if (self->stat != MWSFD_STAT_STOP && self->stopReq != 1) {
        self->stopReq = 1;
        SFD_RequestStop(self->sfd);
        MWSFD_RequestStopRead(self);
    }
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceRequestStop.exit);
    }
}

s32 MWSFD_IsEndPrepareStop(MWSFDPLY* self) {
    if (MWSFD_IsFsBdr(self) == 0) return 0;
    if (MWSFSVR_IsSvrBdrHndl(self) == 0) return 0;
    return 1;
}

void mwPlyStopInternalDecodeProcess(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E5090603 mwPlyStopInternalDecodeProcess: handle is invalid.");
}

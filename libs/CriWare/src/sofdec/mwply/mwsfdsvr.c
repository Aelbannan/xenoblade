// Servers of the movie players: vsync, decoding and start/stop requests.
// libs/CriWare/src/sofdec/mwply/mwsfdsvr.c

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"
#include "libs/CriWare/src/adx/adxt/adxm.h"

s32 SJUNI_GetNumChunk(SJ sj, s32 id);

s32 mwsfsvr_DecodeServer(void* obj);
s32 mwply_ExecSvrHndl(MWSFDPLY* self);
s32 mwsfd_ExecSvrHndl(MWSFDPLY* self);
void mwPlyExecRequestServer(void* obj);

/* Start SFD and the sub streams together once all of them have data */
void mwsfsvr_SyncStartSst(MWSFDPLY* self) {
    MwsfSstHn* sst;

    if (SFD_GetHnStat(self->sfd) != 3) return;

    sst = &self->sst[0];
    if (sst->state == 1 && MWSST_GetStat(sst) != 2) {
        SJ sj = sst->sj;

        if (sj->vtbl->GetNumData(sj, SJ_DATA) != 0) return;
    }
    sst = &self->sst[1];
    if (sst->state == 1 && MWSST_GetStat(sst) != 2) {
        SJ sj = sst->sj;

        if (sj->vtbl->GetNumData(sj, SJ_DATA) != 0) return;
    }

    mwPlySfdStart(self);
    if (self->pause == 0) {
        mwPlyPause(self, 0);
    }
    if (self->pause == 0) {
        MWSST_GetTime(&self->sst[0], 0);
        MWSST_GetTime(&self->sst[1], 0);
    }
}

/* Returns 1 when the request is done with, -1 to try again */
s32 mwsfsvr_StartStream(MWSFDPLY* self) {
    if (MWSTM_GetStat(self->stm) == ADXSTM_STAT_EXEC) return -1;
    if (self->stopReq == 1) return 1;
    if (self->sj != NULL) {
        SJ sj = self->sj;

        sj->vtbl->Reset(sj);
    }
    MWSTM_SetFileRange(self->stm, self->fname, self->fileDir, self->fileOfst, self->fileNsct);
    if (MWSTM_ReqStart(self->stm) == -1) {
        self->stat = MWSFD_STAT_ERROR;
        MWSFLIB_SetErrCode(-102);
        MWSFSVM_Error("E211141 MWSTM_ReqStart: can't start '%s'", self->fname);
        self->startReq = 0;
        return -1;
    }
    MWSFCRE_SetSupplySj(self);
    return 1;
}

/* A playing player ends when SFD and the sub streams have */
void mwlSfdExecDecSvrPlaying(MWSFDPLY* self) {
    SfdHandle* sfd = self->sfd;
    void* hn0;
    void* hn1;
    s32 stat;
    s32 stat0;
    s32 stat1;

    if (self->stopReq != 0) return;
    stat = SFD_GetHnStat(sfd);
    stat0 = 4;
    stat1 = 4;
    hn0 = mwPlyGetSstCoreHnByIdx(self, 0);
    if (hn0 != NULL) {
        stat0 = MWSST_GetStat(&self->sst[0]);
    }
    hn1 = mwPlyGetSstCoreHnByIdx(self, 1);
    if (hn1 != NULL) {
        stat1 = MWSST_GetStat(&self->sst[1]);
    }
    if (stat == 6 && stat0 != 2 && stat1 != 2) {
        self->stat = MWSFD_STAT_PLAYEND;
    }
}

u32 mwsfsvr_tick_a = 0;
u32 mwsfd_tick_count_b = 0;

/* Serves SFD's vsync, unless the last call is still running */
static s32 mwsfsvr_VbIn(void) {
    mwsfsvr_tick_a++;
    mwsfd_tick_count_b++;
    if (mwply_vsync_enabled == 1) {
        MWSFDLibWork* wk = MWSFLIB_GetLibWorkPtr();

        if (MWSFSVM_TestAndSet(&wk->vsyncFlg) == 1) {
            if (mwply_vsync_enabled == 1) SFD_VbIn();
            wk->vsyncFlg = 0;
        }
    }
    return 0;
}

s32 MWSFSVR_VsyncThrdProc(void* obj) {
    s32 remain;

    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &mwply_svm_handle_block.entry);
    }
    remain = 0;
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &mwsfdsvr_player_server_slot.entry);
    }
    mwsfsvr_VbIn();
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &mwsfdsvr_player_server_slot.exit);
    }
    remain = 0;
    if (gpMwPlyTraceCb != NULL) {
        mwply_svm_handle_block.exit.args[0].value = &remain;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &mwply_svm_handle_block.exit);
    }
    return remain;
}

/* Take the free chunk of a player that plays from memory and give back the
 * one that has been read */
static void mwsfsvr_ExecUniHndl(MWSFDPLY* self) {
    SJCK ck;

    if (self->uni == NULL) return;
    self->uni->vtbl->GetChunk(self->uni, SJ_FREE, 0x7FFFFFFF, &ck);
    if (self->uniCkFlg == 1 && self->uni->vtbl->GetNumData(self->uni, SJ_DATA) <= 3) {
        self->uni->vtbl->PutChunk(self->uni, SJ_DATA, &self->uniCk);
    }
}

static void mwsfsvr_ExecUni(void) {
    MWSFDLibWork* wk;
    s32 i;

    if (mwply_vsync_enabled != 1) return;
    wk = MWSFLIB_GetLibWorkPtr();
    if (MWSFLIB_GetLibWorkPtr()->prohibitSvr == 1) return;
    for (i = 0; i < 8; i++) {
        MWSFDPLY* ply = &wk->ply[i];

        if (ply != NULL) mwsfsvr_ExecUniHndl(ply);
    }
}

static void mwsfsvr_ExecLp(void) {
    MWSFDLibWork* wk;
    s32 i;

    if (mwply_vsync_enabled != 1) return;
    wk = MWSFLIB_GetLibWorkPtr();
    if (MWSFLIB_GetLibWorkPtr()->prohibitSvr == 1) return;
    for (i = 0; i < 8; i++) {
        MWSFDPLY* ply = &wk->ply[i];

        if (ply != NULL) mwPlyExecInfiniteLoopHandle(ply);
    }
}

static s32 mwsfsvr_DecodeServerTrc(void* obj) {
    s32 remain;

    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceDecodeServer.entry);
    }
    remain = mwsfsvr_DecodeServer(obj);
    if (gpMwPlyTraceCb != NULL) {
        sTraceDecodeServer.exit.args[0].value = &remain;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceDecodeServer.exit);
    }
    return remain;
}

s32 MWSFSVR_MainThrdProc(void* obj) {
    s32 remain;

    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceMainThrd.entry);
    }
    remain = 0;
    mwsfsvr_ExecUni();
    mwsfsvr_ExecLp();
    mwPlyExecRequestServer(obj);
    if (MWSFLIB_GetLibWorkPtr()->decSvr == 1) {
        remain = mwsfsvr_DecodeServerTrc(obj);
    }
    if (gpMwPlyTraceCb != NULL) {
        sTraceMainThrd.exit.args[0].value = &remain;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceMainThrd.exit);
    }
    return remain;
}

/* MWSFSVR_IdleThrdProc() in the trace and thread names */
s32 criware_803A2908(void* obj) {
    s32 remain;

    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceIdleThrd.entry);
    }
    remain = 0;
    if (MWSFLIB_GetLibWorkPtr()->decSvr != 1) {
        remain = mwsfsvr_DecodeServerTrc(obj);
    }
    if (gpMwPlyTraceCb != NULL) {
        sTraceIdleThrd.exit.args[0].value = &remain;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceIdleThrd.exit);
    }
    return remain;
}

/* The three functions the application can hang into the decode server */
static void mwsfsvr_CallPreFn(void) {
    MWSFDLibWork* wk = MWSFLIB_GetLibWorkPtr();
    void* obj = wk->preObj;

    if (wk->preFn != NULL) wk->preFn(obj);
}

static void mwsfsvr_CallPostFn(void) {
    MWSFDLibWork* wk = MWSFLIB_GetLibWorkPtr();
    void* obj = wk->postObj;

    if (wk->postFn != NULL) wk->postFn(obj);
}

static void mwsfsvr_CallIdleFn(void) {
    MWSFDLibWork* wk = MWSFLIB_GetLibWorkPtr();
    void* obj = wk->idleObj;

    if (wk->idleFn != NULL) wk->idleFn(obj);
}

/* Returns 1 while one of the players has work left */
s32 mwsfsvr_DecodeServer(void* obj) {
    MWSFDLibWork* wk;
    s32 i;
    s32 remain;

    if (mwply_vsync_enabled != 1) return 0;
    wk = MWSFLIB_GetLibWorkPtr();
    if (MWSFSVM_TestAndSet(&wk->mwsfdSvrFlg) != 1) return 0;
    mwsfsvr_CallPreFn();
    remain = 0;
    if (MWSFLIB_GetLibWorkPtr()->prohibitSvr != 1) {
        for (i = 0; i < 8; i++) {
            MWSFDPLY* ply = &wk->ply[i];

            if (ply != NULL && mwply_ExecSvrHndl(ply) == 1) remain = 1;
        }
    }
    wk = MWSFLIB_GetLibWorkPtr();
    wk->mwsfdSvrFlg = 0;
    mwsfsvr_CallPostFn();
    if (remain != 1 && MWSFLIB_GetLibWorkPtr()->sleepFlg != 1) {
        mwsfsvr_CallIdleFn();
    }
    return remain;
}

s32 mwply_ExecSvrHndl(MWSFDPLY* self) {
    s32 remain;

    if (mwply_vsync_enabled != 1) return 0;
    if (self == NULL) {
        MWSFSVM_Error("E1071901 mwPlyExecSvrHndl: NULL handle.");
        return 0;
    }
    if (self->enable != 1) return 0;
    if (self->mwplySvrFlg == 1) return 0;
    if (MWSFLIB_GetLibWorkPtr()->sleepFlg == 1) return 0;
    if (self->stopReq == 1) return 0;
    if (gpMwPlyTraceCb != NULL) {
        sTraceExecSvrHndl.entry.args[0].value = self;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceExecSvrHndl.entry);
    }
    remain = mwsfd_ExecSvrHndl(self);
    if (gpMwPlyTraceCb != NULL) {
        sTraceExecSvrHndl.exit.args[0].value = &remain;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceExecSvrHndl.exit);
    }
    return remain;
}

MWSFDPLY* mwply_last_sfd_server = NULL;

/* A prepared player starts when SFD is ready */
static void mwsfsvr_StartPrep(MWSFDPLY* self) {
    if (self->sst[0].state == 1 || self->sst[1].state == 1) {
        mwsfsvr_SyncStartSst(self);
    } else if (SFD_GetHnStat(self->sfd) == 3) {
        mwPlySfdStart(self);
        if (self->pause == 0) {
            mwPlyPause(self, 0);
        }
    }
}

static void mwsfsvr_ExecPrep(MWSFDPLY* self) {
    SfdHandle* sfd = self->sfd;

    MWSFSET_ExecSetCyclicFrameOutput(self);
    if (self->startReq != 1) {
        s32 stat;

        mwsfsvr_StartPrep(self);
        stat = SFD_GetHnStat(sfd);
        if (stat == 4 || stat == 6) {
            self->stat = MWSFD_STAT_PLAYING;
        }
    }
}

/* Returns 1 while the player has work left */
s32 mwsfd_ExecSvrHndl(MWSFDPLY* self) {
    SfdHandle* sfd;
    s32 remain;

    self->mwplySvrFlg = 1;
    if (self->enable != 1) {
        self->mwplySvrFlg = 0;
        return 0;
    }
    sfd = self->sfd;
    mwply_last_sfd_server = self;
    self->sfdSvrFlg = 1;
    SFD_ExecOne(sfd);
    if (self->uni != NULL) {
        self->uniCkNum = SJUNI_GetNumChunk(self->uni, SJ_DATA);
    } else {
        self->uniCkNum = 0;
    }
    self->sfdSvrFlg = 0;
    if (self->stat == MWSFD_STAT_STOP) {
        self->field_0x84 = 0;
    } else {
        self->field_0x84 = 1;
        switch (self->stat) {
        case MWSFD_STAT_PREP:
            mwsfsvr_ExecPrep(self);
            break;
        case MWSFD_STAT_PLAYING:
            mwlSfdExecDecSvrPlaying(self);
            break;
        }
        if (self->stm != NULL && MWSTM_IsFsStatErr(self->stm) != 0) {
            self->stat = MWSFD_STAT_ERROR;
        }
        if (self->lsc != NULL && MWSFLSC_IsFsStatErr(self->lsc) == 1) {
            self->stat = MWSFD_STAT_ERROR;
        }
        if (self->stat == MWSFD_STAT_PREP || self->stat == MWSFD_STAT_PLAYING) {
            if (self->linkEnd == 1) {
                if (LSC_GetNumStm(self->lsc) == 0) {
                    mwPlyTermSupply(self);
                    self->linkEnd = 0;
                }
            }
            if (self->linkSw == 0 && self->linkEnd == 0) {
                if (LSC_GetNumStm(self->lsc) == 0) {
                    mwPlyChkSupply(self);
                }
            }
        }
        if (self->stat != MWSFD_STAT_STOP && self->stat != MWSFD_STAT_PLAYEND) {
            if (criware_803C9FC0(mwPlyGetSfdHn(self)) == 1) {
                if (mwPlyGetSstCoreHnByIdx(self, 0) != NULL) MWSST_Create(&self->sst[0]);
                if (mwPlyGetSstCoreHnByIdx(self, 1) != NULL) MWSST_Create(&self->sst[1]);
            }
        }
    }
    remain = SFD_IsHnSvrWait(sfd) != 1;
    self->mwplySvrFlg = 0;
    return remain;
}

void MWSFSVR_SetMwsfdSvrFlg(s32 flg) { MWSFLIB_GetLibWorkPtr()->mwsfdSvrFlg = flg; }

void MWSFSVR_SetHnMwplySvrFlg(MWSFDPLY* self, s32 flg) { self->mwplySvrFlg = flg; }

void MWSFSVR_SetHnSfdSvrFlg(MWSFDPLY* self, s32 flg) { self->sfdSvrFlg = flg; }

s32 MWSFSVR_IsSvrBdrHndl(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E2011101 MWSFSVR_IsSvrBdrHndl: handle is invalid.");
        return 0;
    }
    return self->mwplySvrFlg != 1;
}

/* Keep the server away from one player, or from all of them */
static void mwsfsvr_SetSleep(MWSFDPLY* self, s32 sw) {
    MWSFDLibWork* wk = MWSFLIB_GetLibWorkPtr();

    if (self != NULL) {
        self->sleepFlg = sw;
    }
    wk->sleepFlg = sw;
}

/* Wait until the server has left the player */
void mwlSfdSleepDecSvr(MWSFDPLY* self) {
    s32 i;

    mwPlySaveRsc();
    mwsfsvr_SetSleep(self, 1);
    MWSFSVM_GotoIdleBorder();
    mwsfsvr_SetSleep(self, 0);
    mwPlyRestoreRsc();
    if (self->mwplySvrFlg == 1) {
        for (i = 0; i < 10; i++) {
            mwsfsvr_SetSleep(self, 1);
            ADXM_WaitVsync();
            mwsfsvr_SetSleep(self, 0);
            if (self->mwplySvrFlg != 1) break;
        }
    }
}

void MWSFD_RequestStopRead(MWSFDPLY* self) {
    MWSFLSC_Pause(self, 1);
    MWSTM_ReqStop(MWSFD_GetStmHn(self));
}

/* Whether no file is being read */
s32 MWSFD_IsFsBdr(MWSFDPLY* self) { return MWSTM_GetReadFlg(MWSFD_GetStmHn(self)) != 1; }

void MWSFD_SetProhibitServer(s32 sw) { MWSFLIB_GetLibWorkPtr()->prohibitSvr = sw; }

/* Carries out the start and stop requests */
void mwPlyExecRequestServer(void* obj) {
    MWSFDLibWork* wk;
    s32 i;

    if (mwply_vsync_enabled != 1) return;
    wk = MWSFLIB_GetLibWorkPtr();
    if (MWSFLIB_GetLibWorkPtr()->prohibitSvr == 1) return;
    for (i = 0; i < 8; i++) {
        MWSFDPLY* ply = &wk->ply[i];

        if (ply != NULL) {
            if (ply->startReq == 1) {
                if (mwsfsvr_StartStream(ply) == 1) ply->startReq = 0;
            }
            if (ply->stopReq == 1) {
                if (MWSFD_IsEndPrepareStop(ply) == 1) mwPlyStop(ply);
            }
        }
    }
}

// name-guess: only the error text is linked into the game.
s32 mwPlyIsDecoderWaiting(MWSFDPLY* self) {
    if (self == NULL) {
        MWSFSVM_Error("E211142 mwPlyIsDecoderWaiting: can't use on multi thread.");
        return 0;
    }
    return SFD_IsHnSvrWait(self->sfd);
}

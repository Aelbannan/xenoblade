// CriWare Sofdec player core - sfd_ply TU
// High-level C reconstruction for MWCC matching.

#include <types.h>
#include <stdio.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

/* JP map: SFPLY_cond_dfl */
const s32 SFPLY_cond_dfl[101] = {1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 1, -3, 1, -4, 1, 0, 4, 4096, 0, 1, 60, 1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 1, 0, -30000, -14000, 8000, 59940, 4000, 4000, 41, 0, 0, 0, 0, 5, 0, 5, -1, 0, 0, 0, 2147483647, 0, 0, 1, 10, 16683, 200000, 0, 0, 1, 66732, 133464, 512000, 1, 1, 0, 0, -1, -1, -1, 1, 1, 1, -1, -1, 0, 0, 0, 4, 0, 1515870810, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};



/* Values copied as a block over a reset, see sfply_ResetHn() */
typedef struct SfdBlk5C {
    u32 w[0x17];
} SfdBlk5C;

void sfply_ExecOne(SfdHandle* self);
s32 sfply_StatPrep(SfdHandle* self, s32 term);
s32 fn_803CC170(SfdHandle* self);
void fn_803CC238(SfdHandle* self);
s32 sfply_IsBpaOn(SfdHandle* self);
s32 sfply_IsBpaOff(SfdHandle* self);
s32 sfply_IsEtrg(SfdHandle* self);
s32 sfply_IsPlayTimeAutoStop(SfdHandle* self);
void criware_803CA124(SfdHandle* self, s32 unit);
SfdHandle* sfply_InitHn(SfdCreateCfg* cfg, u8* mpvWork);
void sfply_InitPlyInf(SfdPlyInf* inf);
s32 sfply_ResetHn(SfdHandle* self);

// Global data
void (*SFPLY_recordgetfrm)(SfdHandle* self, SfdFrmInfo* frm);
u32 sfply_last_hnctrl_wksiz;
void (*SFPLY_ResetPtsm)(SfdPtsBlk* blk);
s32 (*SFPLY_SetPtsInfo)(SfdPtsBlk* blk, SfdPtsInf* inf);
static s32 sfply_StopTrt(SfdHandle* self) {
    if (self->errorState == 4) {
        s32 err = SFTRN_CallTrtTrif(self, 7, 7, 0, 0);
        if (err != 0) return err;
    }
    self->errorState = 1;
    self->substatus = 1;
    return 0;
}

void SFPLY_Init(void) {
    SFPLY_recordgetfrm = NULL;
}

void SFD_VbIn(void) {
    s32 cs;
    SFLIB_LockCs(&cs);
    SFTIM_VbIn();
    SFLIB_UnlockCs(&cs);
}

s32 SFD_IsHnSvrWait(SfdHandle* self) {
    s32 status = self->errorState;
    if ((u32)(status - 1) > 3) return 1;
    if (self->field_0x0064 == 1) return 1;
    return (self->execFlg == 0) ? 1 : 0;
}

s32 SFD_ExecOne(SfdHandle* self) {
    SfdTraceCtx* ctx;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xff000138);
    } else {
        ctx = gpSfdCoreTraceCb;
        if (ctx) {
            sTraceSfdExecOne.entry.args[0].value = self;
            ctx->vtbl->trace(ctx, &sTraceSfdExecOne.entry);
        }

        sfply_ExecOne(self);

        ctx = gpSfdCoreTraceCb;
        if (ctx) {
            ctx->vtbl->trace(ctx, &sTraceSfdExecOne.exit);
        }
        return 0;
    }
}

static s32 sfply_StopPlay(SfdHandle* self) {
    s32 tr = sfply_StopTrt(self);
    if (tr != 0) return tr;
    {
        /* park in sub-state 6 and refresh the frame-rate estimate */
        u64 unit;
        s64 diff;
        self->substatus = 6;
        self->field_0x2768 = SFTMR_GetTmr(self);
        unit = SFTMR_GetTmrUnit(self);
        diff = (s64)(self->field_0x2768 - self->field_0x2760);
        self->field_0x2770 = unit;
        self->field_0x2778 = self->plyInf.getFrm;
        if (diff != 0) {
            self->field_0x277c =
                (f32)(self->field_0x2778 * (s64)self->field_0x2770) /
                (f32)diff;
        }
    }
    return 0;
}

void sfply_ExecOne(SfdHandle* self) {
    u64 startTmr;
    s32 canExec;
    s32 pauseErr;
    s32 next;
    s32 limUsec;
    s32 limSec;
    s32 status;
    s32 result;
    s32 cs;
    s32 timeUsec, timeSec;

    status = self->errorState;
    if ((u32)(status - 1) > 3) return;
    if (self->execFlg == 0) return;

    self->execFlg = 0;
    if (!fn_803C1CAC(self)) return;

    {
        s32 term = SFBUF_GetTermFlg(self, self->trn[0].termIdx);
        canExec = (term != 0);
    }

    if (self->field_0x0064 == 1) return;

    startTmr = SFTMR_GetTmr(self);

    // Sub-state processing
    if ((u32)(status - 2) <= 2) {
        SFTRN_CallTrSetup(self, 2);
        SFSEE_ExecServer(self);
    }

    result = self->errorState;
    switch (result) {
    case 1: {
        s32 ss = self->substatus;
        if ((u32)(ss - 2) <= 2 || ss == 6) {
            result = 2;
        }
        break;
    }
    case 2:
        result = sfply_StatPrep(self, canExec);
        break;
    case 3: {
        s32 nextSub = self->substatus;
        next = result;
        switch (nextSub) {
        case 2: next = 2; break;
        case 3: next = 3; break;
        case 4: case 6: {
            /* any stall condition or user event forces a transport teardown */
            s32 shouldStop;
            if (!self->cond[14]) shouldStop = 1;
            else if (!self->cond[5]) shouldStop = 1;
            else if (self->tim.field_0x2b8) shouldStop = 1;
            else if (self->tim.field_0x2d4 >= self->cond[45]) shouldStop = 1;
            else {
                s32 etrg = sfply_IsEtrg(self);
                shouldStop = (etrg != 0);
            }
            if (shouldStop) {
                SFTRN_CallTrtTrif(self, 7, 6, 0, 0);
                next = 4;
            }
            break;
        }
        default: break;
        }
        result = next;
        break;
    }
    case 4: {
        /* playback monitor: enforce the seek deadline, event triggers,
           stagnation and auto-stop; otherwise service pause requests */
        s32 reached;
        s32 tr;
        limSec = self->cond[20];
        limUsec = self->cond[21];
        if (limSec == -4) {
            reached = 0;
        } else {
            SFTIM_GetTime(self, &timeSec, &timeUsec);
            if (timeSec < 0) {
                reached = 0;
            } else {
                reached = (UTY_CmpTime(timeSec, timeUsec, limSec, limUsec) == 0);
            }
        }
        if (reached) {
            goto stop_path;
        }
        if (sfply_IsEtrg(self)) {
            goto stop_path;
        }
        {
            s32 stag;
            if (self->errorState != 4 || self->pause == 1 ||
                self->plyInf.bpa == 1) {
                stag = 0;
            } else {
                s32 s = SFTIM_IsStagnant(self);
                stag = (s != 0);
            }
            if (stag || sfply_IsPlayTimeAutoStop(self) || self->field_0x0070 != 0) {
            stop_path:
                tr = sfply_StopPlay(self);
            } else {
                tr = 0;
            }
        }
        if (tr != 0) {
            result = self->errorState;
            break;
        }
        /* pause servicing under the player critical section */
        SFLIB_LockCs(&cs);
        pauseErr = 0;
        if (self->plyInf.bpa == 0) {
            if (sfply_IsBpaOn(self)) {
                self->plyInf.bpa = 1;
                self->plyInf.bpaCnt = self->plyInf.bpaCnt + 1;
                pauseErr = SFPL2_Pause(self, 1);
            }
        } else {
            if (sfply_IsBpaOff(self)) {
                self->plyInf.bpa = 0;
                pauseErr = SFPL2_Pause(self, 0);
            }
        }
        SFLIB_UnlockCs(&cs);
        if (pauseErr != 0) {
            result = self->errorState;
        } else {
            result = self->errorState;
            if (self->substatus == 6) {
                result = 6;
            }
        }
        break;
    }
    case 6:
        result = self->errorState;
        break;
    default:
        break;
    }

    self->errorState = result;
    SFTMR_AddTsum(&self->execTsum, (s64)(SFTMR_GetTmr(self) - startTmr));
}

s32 sfply_StatPrep(SfdHandle* self, s32 canExec) {
    s32 origStatus = self->errorState; /* 0x54 */
    s32 origSub = self->substatus;     /* 0x58 */
    s32 newState;

    if (!fn_803CC170(self)) return origStatus;

    /* clear a pending pause request once its buffer queue has fully drained */
    if (self->cond[5] == 1) {
        if (SFBUF_GetWTot(self, 1) == 0 && SFBUF_GetRTot(self, 1) == 0)
            self->cond[5] = 0;
    }
    if (self->cond[6] == 1) {
        if (SFBUF_GetWTot(self, 2) == 0 && SFBUF_GetRTot(self, 2) == 0)
            self->cond[6] = 0;
    }

    SFSEE_FixAvPlay(self, self->cond[5], self->cond[6]);

    if (!self->cond[6] && self->cond[15] == 2)
        SFSET_SetCond(self, 0xF, 1);
    if (!self->cond[5] && self->cond[15] == 1)
        SFSET_SetCond(self, 0xF, 2);
    if (self->cond[15] == 1) {
        if (self->tim.extClockFn)
            SFSET_SetCond(self, 0xF, 5);
        else
            SFSET_SetCond(self, 0xF, 1);
    }

    fn_803CC238(self);

    /* Trace: stash handle + pause/mode field pointers into the static record,
       then invoke the debug context's vtable entry */
 {
        SfdTraceCtx* ctx = gpSfdCoreTraceCb;
        if (ctx) {
            sTraceAdjustPrepEnd.entry.args[0].value = self;
            sTraceAdjustPrepEnd.entry.args[1].value = &self->cond[5];
            sTraceAdjustPrepEnd.entry.args[2].value = &self->cond[6];
            sTraceAdjustPrepEnd.entry.args[3].value = &self->cond[15];
            sTraceAdjustPrepEnd.entry.args[4].value = &self->cond[0x19];
            {
                ctx->vtbl->trace(ctx, &sTraceAdjustPrepEnd.entry);
            }
        }
    }

    switch (origSub) {
    case 2: newState = 2; break;
    case 3: newState = 3; break;
    case 4:
    case 6: {
        /* decide whether playback should stop (any stall condition or user event) */
        s32 shouldStop;
        if (!self->cond[14]) shouldStop = 1;
        else if (!self->cond[5]) shouldStop = 1;
        else if (self->tim.field_0x2b8) shouldStop = 1;
        else if (self->tim.field_0x2d4 >= self->cond[45]) shouldStop = 1;
        else {
            s32 etrg = sfply_IsEtrg(self);
            shouldStop = (etrg != 0);
        }
        if (shouldStop) {
            SFTRN_CallTrtTrif(self, 7, 6, 0, 0);
            newState = 4;
        } else {
            newState = 3;
        }
        break;
    }
    default: newState = origStatus; break;
    }
    return newState;
}

s32 fn_803CC170(SfdHandle* self) {
    s32 ready5, ready6;
    if (!SFSET_GetCond(self, 5)) {
        ready5 = 1;
    } else {
        s32 p = SFTRN_GetPrepFlg(self, 6);
        s32 t = SFTRN_GetTermFlg(self, 6);
        ready5 = p | t;
    }
    if (!SFSET_GetCond(self, 6)) {
        ready6 = 1;
    } else {
        s32 p = SFTRN_GetPrepFlg(self, 7);
        s32 t = SFTRN_GetTermFlg(self, 7);
        ready6 = p | t;
    }
    if (!ready5) goto ret0;
    if (ready6) goto ret1;
ret0:
    return 0;
ret1:
    return 1;
}

void fn_803CC238(SfdHandle* self) {
    s32 avFlags = 0;
    s32 cond;
    if (self->cond[6] == 1) avFlags |= 1;
    if (self->cond[5] == 1) avFlags |= 2;

    if (avFlags == 1) goto case1;
    if (avFlags == 2) goto case2;
    if (avFlags == 3) goto case3;
    goto caseDefault;
case1:
    cond = 1;
    goto setCond;
case2:
    cond = 2;
    goto setCond;
case3:
    cond = SFSET_GetCond(self, 0x19);
    if (cond) goto setCond;
    if (UTY_IsTmrVoid()) goto set3;
    if (SFSET_GetCond(self, 0x48)) goto setCond;
set3:
    cond = 3;
    goto setCond;
caseDefault:
    cond = 3;
setCond:
    SFSET_SetCond(self, 0x19, cond);
}

s32 sfply_IsBpaOn(SfdHandle* self) {
    s32 flag;
    s32 i;
    s32 sec, usec;
    s32 playSec;
    s32 playFrac;

    if (!SFSET_GetCond(self, 0x43)) return 0;
    if (!SFSET_GetCond(self, 0xF)) return 0;
    if (self->pause) return 0;
    if (self->errorState != 4) return 0;

    /* any active transport/buffer still terminating disqualifies BPA-on */
    if (SFSET_GetCond(self, 5) && SFTRN_GetTermFlg(self, 6)) {
        flag = 1;
    } else if (SFSET_GetCond(self, 6) && SFTRN_GetTermFlg(self, 7)) {
        flag = 1;
    } else {
        for (i = 0; i < 8; i++) {
            if (SFBUF_GetTermFlg(self, i)) {
                flag = 1;
                goto flagDone;
            }
        }
        flag = 0;
flagDone:;
    }
    if (flag) return 0;

    if (SFSET_GetCond(self, 5) == 1 && self->plyInf.field_0x28 == 0) return 0;
    if (SFSET_GetCond(self, 6) == 1 && SFBUF_RingGetDataSiz(self, 2) > 0) return 0;
    if (SFTRN_IsSetup(self, 1) && SFBUF_RingGetDataSiz(self, 0) > 0) return 0;

    if (SFSET_GetCond(self, 5) == 1) {
        /* video track fill level: obj->vtable[9](obj, 1) vs field*80/100 and
           the configured cap; over-full means BPA cannot engage */
        SfdBuf* buf = &self->buf[self->trn[2].bufIdx];
        SJ sj = buf->u.ring.sup.sj;
        s32 result = sj->vtbl->GetNumData(sj, SJ_DATA);
        s32 thr = buf->u.ring.sup.size * 80 / 100;
        s32 over;

        if (result >= thr || result >= SFSET_GetCond(self, 0x46)) {
            over = 1;
        } else {
            over = 0;
        }
        if (over) return 0;
    }

    {
        SFTIM_GetTime(self, &sec, &usec);
        playSec = self->tim.maxTime;
        playFrac = self->tim.maxTimeUnit;
        playSec -= UTY_MulDiv(SFSET_GetCond(self, 0x44), playFrac, 1000000);
        if (sec <= 0 || playSec <= 0) return 0;
        return !UTY_CmpTime(sec, usec, playSec, playFrac);
    }
}

s32 sfply_IsBpaOff(SfdHandle* self) {
    s32 i;
    s32 ended;
    s32 timeSec, timeUsec;
    s32 playStartSec, playStartFrac;
    s32 limitVal, scaled;

    /* any transport/buffer still running counts as BPA-active */
    if (SFSET_GetCond(self, 5) && SFTRN_GetTermFlg(self, 6)) {
        ended = 1;
        goto check_ended;
    }
    if (SFSET_GetCond(self, 6) && SFTRN_GetTermFlg(self, 7)) {
        ended = 1;
        goto check_ended;
    }
    for (i = 0; i < 8; i++) {
        if (SFBUF_GetTermFlg(self, i)) {
            ended = 1;
            goto check_ended;
        }
    }
    ended = 0;
check_ended:
    if (ended) return 1;

    if (SFSET_GetCond(self, 5) == 1) {
        SfdBuf* buf = &self->buf[self->trn[2].bufIdx];
        SJ sj = buf->u.ring.sup.sj;
        s32 result = sj->vtbl->GetNumData(sj, SJ_DATA);
        s32 over;
        if (result >= buf->u.ring.sup.size * 80 / 100 ||
            result >= SFSET_GetCond(self, 0x46)) {
            over = 1;
        } else {
            over = 0;
        }
        if (over) return 1;
    }

    if (SFSET_GetCond(self, 6) == 1) {
        SfdBuf* buf = &self->buf[self->trn[3].bufIdx];
        SJ sj = buf->u.ring.sup.sj;
        s32 result = sj->vtbl->GetNumData(sj, SJ_DATA);
        if (result >= buf->u.ring.sup.size * 80 / 100) return 1;
    }

    SFTIM_GetTime(self, &timeSec, &timeUsec);
    playStartSec = self->tim.maxTime;
    playStartFrac = self->tim.maxTimeUnit;
    limitVal = SFSET_GetCond(self, 0x45);
    playStartSec -= UTY_MulDiv(limitVal, playStartFrac, 1000000);
    if (UTY_CmpTime(timeSec, timeUsec, playStartSec, playStartFrac))
        return 1;
    return 0;
}

s32 sfply_IsEtrg(SfdHandle* self) {
    s32 vf, af, tf, c19;
    s32 result;
    if (!self->cond[6] && !self->cond[5]) return 1;
    result = 0;
    vf = SFTRN_GetTermFlg(self, 6);
    af = SFTRN_GetTermFlg(self, 7);
    tf = SFTRN_GetTermFlg(self, 1);
    c19 = SFSET_GetCond(self, 0x19);
    if (c19 == 1) goto case1;
    if (c19 == 2) goto case2;
    if (c19 == 3) goto case3;
    if (c19 == 0) goto case0;
    goto after;
case1:
    result = af;
    goto after;
case2:
    result = vf;
    goto after;
case3:
    result = af | vf;
    goto after;
case0:
    result = af & vf;
after:
    if (SFTRN_IsSetup(self, 1)) result &= tf;
    if (result) goto ret1;
    return 0;
ret1:
    return 1;
}

s32 criware_803C9FC0(SfdHandle* self) {
    s32 result = 0;
    if (SFTRN_IsSetup(self, 1)) {
        s32 st = self->errorState;
        if ((u32)(st - 2) <= 2) goto callBlock;
        if (st == 6) goto set1;
        goto set0;
callBlock:
        if (SFTRN_GetTermFlg(self, 1)) result = 1;
        goto end;
set1:
        result = 1;
        goto end;
set0:
        result = 0;
end:;
    }
    return result;
}

s32 sfply_IsPlayTimeAutoStop(SfdHandle* self) {
    s32 timeSec, timeUsec;
    s32 limitTime;
    if (self->errorState != 4) goto ret0;
    if (self->pause == 1) goto ret0;
    if (self->plyInf.bpa != 1) goto cont;
ret0:
    return 0;
cont:
    if (SFTIM_GetTimeSub(self, &timeSec, &timeUsec)) return 0;
    if (timeSec < 0) return 0;
    criware_803CA124(self, timeUsec);
    SFD_GetLimitTime(self, &limitTime);
    if (limitTime == -1) return 0;
    return (UTY_CmpTime(limitTime, 1000, timeSec, timeUsec) != 0);
}

void criware_803CA124(SfdHandle* self, s32 fpsArg) {
    s32 limit;
    s32 condF;

    if (SFSET_GetCond(self, 0x36) != -1) return;
    if (fpsArg == 1) return;

    if (fpsArg >= 1000) {
        limit = (1 - (0x7FFFFFFF / fpsArg)) * -1000;
    } else {
        limit = 0x7FFFFFFF - 1000;
    }

    if (self->tim.ttuBase.flag) {
        s32 limit2;
        fpsArg = self->tim.ttuBase.unit;
        if (fpsArg != 1) {
            if (fpsArg >= 1000) limit2 = (1 - (0x7FFFFFFF / fpsArg)) * -1000;
            else limit2 = 0x7FFFFFFF - 1000;
            if (limit > limit2) limit = limit2;
        }
    }

    condF = SFSET_GetCond(self, 0xF);
    if (condF == 2) {
        s32 gf = SFLIB_libwork.tim.field_0x08;
        s32 gl;
        if (gf >= 1000) gl = (1 - (0x7FFFFFFF / gf)) * -1000;
        else gl = 0x7FFFFFFF - 1000;
        if (limit > gl) limit = gl;
    }
    SFSET_SetCond(self, 0x36, limit);
}

static s32 sfply_ChkCreateCfg(SfdCreateCfg* cfg) {
    if (cfg->stmBuf == NULL) return SFLIB_SetErr(NULL, 0xFF000204);
    if (cfg->workSize < sizeof(SfdHandle) + 0x20) return SFLIB_SetErr(NULL, 0xFF000205);
    return 0;
}

static s32 sfply_SearchFreeHn(void) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (SFLIB_libwork.hn[i] == NULL) return i;
    }
    return -1;
}

static SfdHandle* sfply_Create(SfdCreateCfg* cfg, u8* mpvWork) {
    SfdHandle** tbl = SFLIB_libwork.hn;
    SfdHandle* hn;
    s32 no;

    if (sfply_ChkCreateCfg(cfg) != 0) return NULL;
    no = sfply_SearchFreeHn();
    if (no == -1) {
        SFLIB_SetErr(NULL, 0xFF000206);
        return NULL;
    }
    hn = sfply_InitHn(cfg, mpvWork);
    tbl[no] = hn;
    return hn;
}

SfdHandle* SFD_Create(SfdCreateCfg* cfg, u8* mpvWork) {
    char msg[0x200];
    SfdHandle* hn;

    if (gpSfdCoreTraceCb != NULL) {
        sprintf(msg, "%p, %ld, %ld, %ld, %ld, %ld, %ld, %ld, %ld, %ld, %ld, %ld, %ld, %d, %p, %ld",
                cfg->stmBuf, cfg->bufSiz[0], cfg->bufSiz[1], cfg->bufSiz[2], cfg->bufSiz[3],
                cfg->bufSiz[4], cfg->bufSiz[5], cfg->bufSiz[6], cfg->bufSiz[7], cfg->packSiz,
                cfg->field_0x30, cfg->width, cfg->height, cfg->modeIdx, cfg->work, cfg->workSize);
        if (gpSfdCoreTraceCb != NULL) {
            sTraceSfdCreate.entry.args[0].value = msg;
            gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfdCreate.entry);
        }
    }
    hn = sfply_Create(cfg, mpvWork);
    if (gpSfdCoreTraceCb != NULL) {
        sTraceSfdCreate.exit.args[0].value = hn;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfdCreate.exit);
    }
    return hn;
}

SfdHandle* sfply_InitHn(SfdCreateCfg* config, u8* mpvWork) {
    u8* work = config->work;
    u32 size = config->workSize;
    /* evaluated before the guards in retail: MWCC keeps it at decl point */
    u32 words = size >> 2;

    if (work == NULL) return NULL;
    if ((s32)size <= 0 || size > 0x73A0) return NULL;
    if ((s32)sfply_last_hnctrl_wksiz != 0 && (s32)sfply_last_hnctrl_wksiz != (s32)size) return NULL;
    sfply_last_hnctrl_wksiz = size;

    UTY_MemsetDword(work, 0, words);

    {
        SfdHandle* hn;
        f32 fps;
        s32 i;

        hn = (SfdHandle*)(((u32)work + 0x1F) & ~0x1F);

        /* the handle's first 0x50 bytes mirror the config block; the
           stream-position field of the config is 32-byte aligned first */
        hn->substatus = 0;
        hn->errorState = 0;
        config->stmBuf = (void*)((((u32)config->stmBuf) + 0x1F) & ~0x1F);
        *(SfdCreateCfg*)hn = *config;

        hn->execFlg = 1;
        hn->pause = 0;
        hn->pauseCnt = 0;
        hn->field_0x0064 = 0;
        hn->field_0x0068 = 0;
        hn->displayCount = 0;
        hn->field_0x0070 = 0;

        SFHDS_InitFhd(&hn->fhd);

        UTY_MemsetDword(&hn->picInf, 0, sizeof(hn->picInf) / 4);
        hn->picInf.width = 0;
        hn->picInf.height = 0;
        hn->picInf.field_0x08 = 0;
        hn->picInf.field_0x0c = 0;
        hn->picInf.bitRate = 0;
        hn->picInf.rateIndex = 0;
        hn->picInf.field_0x18 = 0;
        hn->picInf.field_0x1c = 1;
        hn->picInf.vbvSiz = 0;
        hn->picInf.field_0x24 = -1;
        hn->picInf.field_0x28 = -1;
        hn->picInf.field_0x2c = -1;

        sfply_InitPlyInf(&hn->plyInf);

        UTY_MemsetDword(hn->decTsum, 0, 0x38);
        {
            SfdTsum* tsum = hn->decTsum;
            for (i = 0; i < 5; i++) {
                SFTMR_InitTsum(tsum);
                tsum++;
            }
        }
        SFTMR_InitTsum(&hn->execTsum);

        hn->field_0x2760 = 0;
        fps = 0.0f; /* retail .rodata word 0x00000000 */
        hn->field_0x2768 = 0;
        hn->field_0x2770 = 0;
        hn->field_0x2778 = 0;
        hn->field_0x277c = fps;

        fn_803C34DC(&hn->err);
        MEM_Copy(hn->cond, SFLIB_libwork.cond, sizeof(hn->cond));
        MEM_Copy(hn->condBak, SFLIB_libwork.cond, sizeof(hn->condBak));
        memset(&hn->hdrCb, 0, 0x5C);
        hn->field_0x0d8c = (void*)0x7FFFFFFF;
        SFTIM_InitHn(hn, &hn->tim);

        if (SFBUF_InitHn(hn, hn->buf, config)) return NULL;

        SFTRN_InitHn(hn, hn->trn, config, mpvWork);
        SFSEEKI_InitHn(&hn->seeki);
        SFSEE_InitHn(&hn->see);
        if (SFTRN_CallTrSetup(hn, 3)) return NULL;

        hn->substatus = 1;
        hn->errorState = 1;
        return hn;
    }
}

void sfply_InitPlyInf(SfdPlyInf* inf) {
    UTY_MemsetDword(inf, 0, sizeof(*inf) / 4);
    inf->decPic = 0;
    inf->skipPic = 0;
    inf->dctCnt = 0;
    inf->field_0x0c = 0;
    inf->emptyB = 0;
    inf->getFrm = 0;
    inf->relFrm = 0;
    inf->bpa = 0;
    inf->bpaCnt = 0;
    inf->field_0x28 = 0;
    inf->field_0x2c = 0;
    inf->field_0x30 = 0;
    inf->mpsSupplied = 0;
    inf->mpsConsumed = 0;
    inf->mpsDiscarded = 0;
    inf->mpvSupplied = 0;
    inf->mpvConsumed = 0;
    inf->mpvDiscarded = 0;
    inf->flowSrcRead = 0;
    inf->flowSrcWrite = 0;
    inf->flowSkip = 0;
    inf->flowAdxtRead = 0;
    inf->flowAdxtWrite = 0;
    inf->field_0x90 = 0;
}

void SFPLY_AddDecPic(SfdHandle* self, s32 num, void* pic) {
    SfdPicFn fn = self->decPicFn;

    self->plyInf.decPic += num;
    if (fn != NULL) {
        fn(self->decPicObj, pic, &self->plyInf);
    }
}

void SFPLY_AddSkipPic(SfdHandle* self, s32 num, void* pic) {
    SfdPicFn fn = self->skipPicFn;

    self->plyInf.skipPic += num;
    if (fn != NULL) {
        fn(self->skipPicObj, pic, &self->plyInf);
    }
}

/* Shared body of SFD_Stop and SFD_Destroy: an idle handle only cancels its
 * pending buffer term; otherwise the transports are stopped and the handle reset. */
static SfdErr sfply_StopHn(SfdHandle* self) {
    s32 err;

    if (self->errorState == 1) {
        SFBUF_SetTermFlg(self, self->trn[0].termIdx, 0);
        return 0;
    }
    err = sfply_StopTrt(self);
    if (err != 0) return err;
    self->substatus = 0;
    self->errorState = 0;
    SFLIB_libwork.field_0x1f0 = 1;
    err = sfply_ResetHn(self);
    SFLIB_libwork.field_0x1f0 = 0;
    if (err != 0) return err;
    return 0;
}

s32 SFD_Destroy(SfdHandle* self) {
    s32 result;
    SfdTraceCtx* ctx;
    s32 cs2;
    s32 cs1;
    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xff000131);
    }

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        sTraceSfdDestroy.entry.args[0].value = self;
        ctx->vtbl->trace(ctx, &sTraceSfdDestroy.entry);
    }

    sfply_StopHn(self);
    SFHDS_FinishFhd(&self->fhd);
    SFBUF_DestroySj(self);
    SFLIB_LockCs(&cs1);
    self->errorState = 0;
    self->substatus = 0;
    SFLIB_UnlockCs(&cs1);
    result = SFTRN_CallTrSetup(self, 4);
    SFLIB_LockCs(&cs2);
    {
        /* clear any handle-table slot still pointing at us */
        s32 i;
        SfdHandle** p = SFLIB_libwork.hn;
        for (i = 0; i < 8; i++, p++) {
            if (*p == self) *p = NULL;
        }
    }
    SFLIB_UnlockCs(&cs2);

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        ctx->vtbl->trace(ctx, &sTraceSfdDestroy.exit);
    }
    return result;
}

s32 SFD_Start(SfdHandle* self) {
    s32 result;
    SfdTraceCtx* ctx;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xff000132);
    }
    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        sTraceSfdStart.entry.args[0].value = self;
        ctx->vtbl->trace(ctx, &sTraceSfdStart.entry);
    }

    if (SFSET_GetCond(self, 0x2F) == 1) {
        result = SFPL2_Standby(self);
    } else {
        self->substatus = 4;
        result = 0;
    }
    self->execFlg = 1;

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        ctx->vtbl->trace(ctx, &sTraceSfdStart.exit);
    }
    return result;
}

s32 fn_803CD484(SfdHandle* self) {
    s32 result = SFTRN_CallTrtTrif(self, 2, 6, 0, 0);
    s32 ret = 0;
    if (result != 0) {
        ret = result;
    }
    return ret;
}

SfdErr SFD_Stop(SfdHandle* self) {
    SfdTraceCtx* ctx;
    SfdErr result;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xff000133);
    }
    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        sTraceSfdStop.entry.args[0].value = self;
        ctx->vtbl->trace(ctx, &sTraceSfdStop.entry);
    }

    result = sfply_StopHn(self);
    self->execFlg = 1;

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        ctx->vtbl->trace(ctx, &sTraceSfdStop.exit);
    }
    return result;
}

s32 SFPLY_GetResetFlg(void) {
    return SFLIB_libwork.field_0x1f0;
}

s32 sfply_ResetHn(SfdHandle* hn) {
    /* snapshot of the original config header (bytes 0x00..0x4F), reused as
       the config for the rebuilt handle */
    SfdCreateCfg cfgHdr;
    /* output blocks for the transport 'treat' callbacks */
    u32 trifOut[8];
    s32 cs;
    s32 newTermId;
    s32 oldTermId;
    /* saved media-processor condition buffer */
    s32 mpvCond[16];
    /* temp copy of the 0x190-byte info block */
    s32 tmpInfo[100];

    s32 mpvRet;
    s32 hadTrk;
    s32 savTermId = 0;
    s32 sav0x64;
    void* savA0C;
    void* sav1078;
    s32 sav108C;
    void* sav1090;
    SfdErrFn pA08;
    SfdUsrTimeFn p1074;
    SfdExtClockFn p107C;
    void* pDB0;
    s32 spdNum;
    s32 spdDen;
    s32 limitTime;
    SfdAvp* seekData;
    s32 skByRate;
    s32 skFileSize;
    s32 skTotSec;
    s32 skTotFrac;
    s32 skPos;
    SfdPtsEntry* vPts;
    s32 vPtsType;
    SfdBlk5C blkD38;
    SfdPtsBlk cbGrp1;
    SfdPtsBlk cbGrp2;
    SfdCycFrm cycGrp;
    SfdWriteHook hook;

    cfgHdr = *(SfdCreateCfg*)hn;
    hadTrk = hn->cond[8];

    if (hadTrk != 0) {
        if (SFLIB_CheckHn(hn)) {
            SFLIB_SetErr(NULL, 0xFF000134);
        } else {
            SFTRN_CallTrtTrif(hn, 0, 9, trifOut, 0);
        }
        savTermId = trifOut[5];
    }

    SFHDS_FinishFhd(&hn->fhd);
    SFBUF_DestroySj(hn);

    /* save every piece of runtime state that must survive the rebuild */
    {
        sav0x64 = hn->field_0x0064;
        blkD38 = *(SfdBlk5C*)&hn->hdrCb;
        savA0C = hn->err.obj;
        sav1078 = hn->tim.usrTimeFnArg;
        sav108C = hn->tim.extClockWrap;
        sav1090 = hn->tim.extClockArg;
        pA08 = hn->err.fn;
        p1074 = hn->tim.usrTimeFn;
        p107C = hn->tim.extClockFn;
        pDB0 = hn->tim.field_0x018;
        spdNum = hn->tim.speedNum;
        spdDen = hn->tim.speedDen;
        cbGrp1 = hn->tim.ptsBlk0;
        cbGrp2 = hn->tim.ptsBlk1;
        limitTime = hn->tim.limitTime;
        seekData = hn->see.avplay;
        cycGrp = hn->tim.cyc;
        if (seekData != NULL) {
            skByRate = seekData->setByteRate;
            skFileSize = seekData->fileSize;
            skTotSec = seekData->totalSize;
            skTotFrac = seekData->totalTime;
            skPos = seekData->seekPos;
        } else {
            skPos = 0;
            skTotFrac = 0;
            skTotSec = 0;
            skFileSize = 0;
            skByRate = 0;
        }
        vPts = hn->buf[1].u.ring.pts.entries;
        vPtsType = hn->buf[1].u.ring.pts.maxIdx * sizeof(SfdPtsEntry);
        hook = hn->writeHook;
        mpvRet = SFMPV_SaveCond(hn, mpvCond, sizeof(mpvCond));
        SFLIB_LockCs(&cs);
        hn->errorState = 0;
        hn->substatus = 0;
        SFLIB_UnlockCs(&cs);

        {
            s32 tr = SFTRN_CallTrSetup(hn, 4);
            if (tr != 0) return tr;
        }

        MEM_Copy(tmpInfo, hn->condBak, sizeof(tmpInfo));

        {
            hn = sfply_InitHn(&cfgHdr, NULL);
            if (hn == NULL) {
                return SFLIB_SetErr(NULL, 0xFF000202);
            }

            MEM_Copy(hn->cond, tmpInfo, sizeof(tmpInfo));
            MEM_Copy(hn->condBak, tmpInfo, sizeof(tmpInfo));
            SFMPV_RestoreCond(hn, mpvCond, mpvRet);

            if (hadTrk != 0) {
                s32 tr9;
                s32 trA;
                if (SFLIB_CheckHn(hn)) {
                    tr9 = SFLIB_SetErr(NULL, 0xFF000134);
                } else {
                    tr9 = SFTRN_CallTrtTrif(hn, 0, 9, trifOut, 0);
                }
                if (tr9 != 0) return tr9;
                oldTermId = savTermId;
                newTermId = trifOut[5];
                if (SFLIB_CheckHn(hn)) {
                    trA = SFLIB_SetErr(NULL, 0xFF000135);
                } else {
                    trA = SFTRN_CallTrtTrif(hn, 0, 0xA, &oldTermId, &newTermId);
                }
                if (trA != 0) return trA;

                /* trace-enter */
                {
                    SfdTraceCtx* ctx = gpSfdCoreTraceCb;
                    if (ctx) {
                        sTraceSfdTermSupply.entry.args[0].value = hn;
                        ctx->vtbl->trace(ctx, &sTraceSfdTermSupply.entry);
                    }
                }

                if (SFLIB_CheckHn(hn)) {
                    SFLIB_SetErr(NULL, 0xFF00013D);
                } else {
                    s32 termId = hn->trn[0].termIdx;
                    if (SFBUF_GetTermFlg(hn, termId) != 1) {
                        SFBUF_SetTermFlg(hn, termId, 1);
                        hn->execFlg = 1;
                    }
                }

                /* trace-exit */
                {
                    SfdTraceCtx* ctx = gpSfdCoreTraceCb;
                    if (ctx) {
                        ctx->vtbl->trace(ctx, &sTraceSfdTermSupply.exit);
                    }
                }
            }

            hn->field_0x0064 = sav0x64;
            *(SfdBlk5C*)&hn->hdrCb = blkD38;

            {
                u32 mbEn = hn->field_0x0d84;
                if (mbEn != 0) {
                    SFD_SetMbCb(hn, hn->field_0x0d8c, mbEn, hn->field_0x0d88);
                }
            }
            if (pA08 != NULL) criware_803C0D94(hn, pA08, savA0C);
            if (p1074 != NULL) SFD_SetUsrTimeFn(hn, p1074, sav1078);
            if (p107C != NULL) SFD_SetExtClockFn(hn, p107C, sav108C, sav1090);
            if (pDB0 != NULL) SFD_SetUsrIsSkipFn(hn, pDB0);
            if (spdNum != spdDen) SFD_SetSpeedRational(hn, spdNum, spdDen);

            if (cbGrp1.field_0x00 != 0) {
                hn->tim.ptsBlk0 = cbGrp1;
                void (*fp)(SfdPtsBlk* blk) = SFPLY_ResetPtsm;
                if (fp != NULL) fp(&cbGrp1);
            }
            if (cbGrp2.field_0x00 != 0) {
                hn->tim.ptsBlk1 = cbGrp2;
                void (*fp)(SfdPtsBlk* blk) = SFPLY_ResetPtsm;
                if (fp != NULL) fp(&cbGrp2);
            }

            if (cycGrp.den != 0) SFD_SetCyclicFrameOutput(hn, cycGrp.num, cycGrp.den);
            if (limitTime != -1) SFD_SetLimitTime(hn, limitTime);
            if (seekData != NULL) {
                SFD_EntrySeek(hn, seekData);
                SFD_SetByteRate(hn, skByRate);
                SFD_SetFileSize(hn, skFileSize);
                SFD_SetTotTime(hn, skTotSec, skTotFrac);
                SFD_SetSeekPos(hn, skPos);
            }
            if (vPts != NULL) SFD_SetVideoPts(hn, vPts, vPtsType);
            if (hook.fn != NULL) criware_803C1570(hn, hook.fn, hook.obj);
        }
    }
    return 0;
}

void SFD_RequestStop(SfdHandle* self) {
    SfdTraceCtx* ctx;

    if (SFLIB_CheckHn(self)) {
        SFLIB_SetErr(NULL, 0xff00013C);
        return;
    }
    if (self->errorState == 1) return;

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        sTraceSfdRequestStop.entry.args[0].value = self;
        ctx->vtbl->trace(ctx, &sTraceSfdRequestStop.entry);
    }

    self->field_0x0070 = 1;
    SFTRN_CallTrtTrif(self, 1, 5, 0, 0);
    SFTRN_CallTrtTrif(self, 2, 5, 0, 0);
    SFTRN_CallTrtTrif(self, 3, 5, 0, 0);

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        ctx->vtbl->trace(ctx, &sTraceSfdRequestStop.exit);
    }
}

s32 SFD_TermSupply(SfdHandle* self) {
    SfdTraceCtx* ctx;
    s32 bufId;
    s32 result;

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        sTraceSfdTermSupply.entry.args[0].value = self;
        ctx->vtbl->trace(ctx, &sTraceSfdTermSupply.entry);
    }

    if (SFLIB_CheckHn(self)) {
        result = SFLIB_SetErr(NULL, 0xff00013D);
        goto out;
    }
    bufId = self->trn[0].termIdx;
    if (SFBUF_GetTermFlg(self, bufId) == 1) {
        result = 0;
        goto out;
    }
    SFBUF_SetTermFlg(self, bufId, 1);
    self->execFlg = 1;
    result = 0;
out:
    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        ctx->vtbl->trace(ctx, &sTraceSfdTermSupply.exit);
    }
    return result;
}

s32 SFD_GetFrm(SfdHandle* self, SfdFrmInfo** outFrm) {
    s32 result = 0;
    SfdTraceCtx* ctx;
    s32 frmState;
    s32 gc;

    *outFrm = NULL;
    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xff000136);
    }

    frmState = self->field_0x0068;
    if (frmState == 0) {
        self->field_0x0068 = 1;
        result = 0;
    } else if (frmState == 1) {
        result = 0;
    } else {
        result = SFLIB_SetErr(self, 0xff000207);
    }
    if (result) return result;

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        sTraceSfdGetFrm.entry.args[0].value = self;
        ctx->vtbl->trace(ctx, &sTraceSfdGetFrm.entry);
    }

    result = SFTRN_CallTrtTrif(self, 6, 0xB, outFrm, 0);

    if (*outFrm) {
        gc = self->plyInf.getFrm;
        if (gc == self->plyInf.relFrm) {
            if (gc == 0) {
                self->field_0x2760 = SFTMR_GetTmr(self);
            }
            self->plyInf.getFrm++;
        }
        ctx = gpSfdCoreTraceCb;
        if (ctx) {
            sTraceSfdGetFrm.exit.args[0].value = *outFrm;
            sTraceSfdGetFrm.exit.args[1].value = &(*outFrm)->time;
            sTraceSfdGetFrm.exit.args[2].value = &(*outFrm)->field_0x10;
            ctx->vtbl->trace(ctx, &sTraceSfdGetFrm.exit);
        }
    } else {
        ctx = gpSfdCoreTraceCb;
        if (ctx) {
            sTraceSfdGetFrm.exit.args[0].value = NULL;
            sTraceSfdGetFrm.exit.args[1].value = NULL;
            sTraceSfdGetFrm.exit.args[2].value = NULL;
            ctx->vtbl->trace(ctx, &sTraceSfdGetFrm.exit);
        }
    }

    if (SFPLY_recordgetfrm != NULL) {
        SFPLY_recordgetfrm(self, *outFrm);
    }
    return result;
}

s32 SFD_RelFrm(SfdHandle* self, SfdFrmInfo* frm) {
    s32 result;
    SfdTraceCtx* ctx;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xff000137);
    }

    {
        s32 frmState = self->field_0x0068;
        if (frmState == 0) {
            self->field_0x0068 = 1;
            result = 0;
        } else if (frmState == 1) {
            result = 0;
        } else {
            result = SFLIB_SetErr(self, 0xff000207);
        }
    }
    if (result != 0) return result;

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        sTraceSfdRelFrm.entry.args[0].value = self;
        sTraceSfdRelFrm.entry.args[1].value = frm;
        ctx->vtbl->trace(ctx, &sTraceSfdRelFrm.entry);
    }

    {
        s32 rc = self->plyInf.relFrm;
        if (rc < self->plyInf.getFrm) {
            self->plyInf.relFrm = rc + 1;
        }
    }

    result = SFTRN_CallTrtTrif(self, 6, 0xC, frm, 0);

    ctx = gpSfdCoreTraceCb;
    if (ctx) {
        ctx->vtbl->trace(ctx, &sTraceSfdRelFrm.exit);
    }
    return result;
}

s32 SFD_SetSupplySj(SfdHandle* self, SfdSupplySj* sup) {
    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xff000139);
    }
    return SFBUF_SetSupplySj(self, sup);
}

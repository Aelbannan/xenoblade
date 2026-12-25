// SFTIM - playback clock and time-code conversion.

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

/* External functions */

/* Picture rates of the MPEG codes, in 1/1000 Hz */
const s32 SFTIM_prate[10] = {1, 23976, 24000, 25000, 29970, 30000, 50000, 59940, 60000, 0};

/* Last start positions computed below; only written */
s64 sftim_as_pts;
s32 sftim_a_sample;
s32 sftim_v_time;
s32 sftim_v_sample;

void sftim_Tc2Time23N(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div);
void sftim_Tc2Time23D(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div);
void sftim_Tc2TimeN(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div);
void sftim_Tc2Time29N(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div);
void sftim_Tc2Time29D(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div);
void sftim_Tc2Time59N(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div);
void sftim_Tc2Time59D(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div);

/* Time code conversions by picture rate and drop-frame flag */
void (*const sftim_tc2time[9][2])(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div) = {
    { NULL, NULL },
    { sftim_Tc2Time23N, sftim_Tc2Time23D },
    { sftim_Tc2TimeN, sftim_Tc2TimeN },
    { sftim_Tc2TimeN, sftim_Tc2TimeN },
    { sftim_Tc2Time29N, sftim_Tc2Time29D },
    { sftim_Tc2TimeN, sftim_Tc2TimeN },
    { sftim_Tc2TimeN, sftim_Tc2TimeN },
    { sftim_Tc2Time59N, sftim_Tc2Time59D },
    { sftim_Tc2TimeN, sftim_Tc2TimeN },
};


/* Forward declarations for function pointers */
s32 sftim_GetTimeNone(SfdHandle* h, s32* time, s32* unit);
s32 sftim_GetTimeVsync(SfdHandle* h, s32* time, s32* unit);
s32 sftim_GetTimeUfrm(SfdHandle* h, s32* time, s32* unit);
s32 sftim_GetTimeUtim(SfdHandle* h, s32* time, s32* unit);
s32 sftim_GetTimeExtClock(SfdHandle* h, s32* time, s32* unit);
void sftim_IsGrExecTime(SfdHandle* h, s32 frmTime, s32 frmUnit, s32 timeVal, s32 timeUnit, s32* out);
void SFTIM_IsExecTime(SfdHandle* h, s32 frmTime, s32 frmUnit, s32* out, s32 latency);

void SFTIM_Init(SfdTimCtx *sftim, s32 vsyncRate) {
    sftim->vsyncCnt = 0;
    sftim->field_0x04 = 0;
    sftim->vsyncRate = vsyncRate;
    if (vsyncRate % 10 == 0) {
        sftim->timeUnit = vsyncRate / 10;
        sftim->vsyncTime = 100;
    } else {
        sftim->timeUnit = vsyncRate;
        sftim->vsyncTime = 1000;
    }
}

void SFTIM_InitHn(SfdHandle* h, SfdTim* tim) {
    /* Function pointer table */
    h->tim.getTimeFn[0] = sftim_GetTimeNone;
    h->tim.getTimeFn[1] = sftim_GetTimeVsync;
    h->tim.getTimeFn[2] = NULL;
    h->tim.getTimeFn[3] = sftim_GetTimeUfrm;
    h->tim.getTimeFn[4] = sftim_GetTimeUtim;
    h->tim.getTimeFn[5] = sftim_GetTimeExtClock;

    /* Handle initialization - block 1 */
    tim->usrIsSkipFn = 0;
    tim->tc.rate = 0;
    tim->tc.drop = 0;
    tim->tc.hour = 0;
    tim->tc.minute = 0;
    tim->tc.second = 0;
    tim->tc.pict = 0;
    tim->tc.tempRef = 0;
    tim->tc.repNum = 0;
    tim->tc.repFld = 0;

    SFTIM_InitTtu(&tim->ttuC, 0);
    SFTIM_InitTtu(&tim->ttuBase, 0x7FFFFFFF);
    SFTIM_InitTtu(&tim->ttuA, -1);
    SFTIM_InitTtu(&tim->ttuB, -1);
    SFTIM_InitTtu(&tim->ttuD, -1);
    SFTIM_InitTtu(&tim->ttuE, 0x7FFFFFFF);
    tim->firstPts = -1;
    tim->audioPts = -1;

    /* Block 8 */
    tim->startTime = 0;
    tim->startTimeUnit = 0;

    /* Block 9 - large zero region */
    tim->concatFrmCnt = 0;
    tim->concat.time = 0;
    tim->concat.idx = 0;
    for (s32 i = 0; i < 32; ++i)
        tim->concat.timeQueue[i] = 0;
    tim->concat.value = 1;

    /* Block 10 */
    tim->concat.totalSmpl = 0;
    tim->concat.readSmpl = 0;
    tim->concat.wr = 0;
    tim->concat.rd = 0;
    for (s32 i = 0; i < 32; ++i)
        tim->concat.smplQueue[i] = 0;

    /* Block 11 - timing state */
    tim->curTime = -5;
    tim->curTimeUnit = 1;
    tim->maxTime = -5;
    tim->maxTimeUnit = 1;
    tim->time = -1;
    tim->timeUnit = 1;
    tim->lastItime = -5;
    tim->nextItime = 0x7FFFFFFF;
    tim->maxDelta = 0;
    tim->minDelta = 0x7FFFFFFF;
    tim->field_0x2a8 = 0;
    tim->vsyncTime = 0;
    tim->speedNum = 1;
    tim->speedDen = 1;
    tim->field_0x2b8 = 0;
    tim->field_0x2bc = 0;
    tim->field_0x2c0 = 1;
    tim->grayCnt = 100;
    tim->grayCntTime = -1;
    tim->grayResult = 0;
    tim->grayTime = -1;
    tim->standbyTime = -1;
    tim->lastChgClock = tim->vsyncTime;
    tim->extClockFn = NULL;
    tim->extClock = -5;
    tim->extTime = 0;
    tim->extTimeUnit = 1;
    tim->extClockWrap = -1;
    tim->extClockArg = NULL;

    /* Block 12 - tail */
    tim->ptsBlkAud.field_0x00 = 0;
    tim->ptsBlkAud.field_0x04 = 0;
    tim->ptsBlkAud.field_0x08 = 0;
    tim->ptsBlkVid.field_0x00 = 0;
    tim->ptsBlkVid.field_0x04 = 0;
    tim->ptsBlkVid.field_0x08 = 0;
    tim->cyc.num = 0;
    tim->cyc.den = 0;
    tim->cyc.outCnt = 0;
    tim->cyc.vsyncCnt = 0;
    tim->limitTime = -1;
}

void SFTIM_InitTtu(SfdTimTtu* ttu, s32 time) {
    ttu->flag = 0;
    ttu->tc.rate = 0;
    ttu->tc.drop = 0;
    ttu->tc.hour = 0;
    ttu->tc.minute = 0;
    ttu->tc.second = 0;
    ttu->tc.pict = 0;
    ttu->tc.tempRef = 0;
    ttu->tc.repNum = 0;
    ttu->tc.repFld = 0;
    ttu->time = time;
    ttu->unit = 1;
}

void SFTIM_UpdateItime(SfdTim* tim, s32 itime) {
    s32 delta;
    s32 target;
    s32 newMin;
    s32 prevMin;
    s32 newMax;
    s32 prevMax;
    s32 diff;
    s32 lastItime;

    lastItime = tim->lastItime;
    if (lastItime == -5) {
        tim->lastItime = itime;
        return;
    }
    diff = itime - lastItime;
    if (diff == 0) {
        return;
    }
    prevMax = tim->maxDelta;
    newMax = diff;
    tim->lastItime = itime;
    if (prevMax > diff) {
        newMax = prevMax;
    }
    prevMin = tim->minDelta;
    newMin = diff;
    tim->maxDelta = newMax;
    if (prevMin < diff) {
        newMin = prevMin;
    }
    target = tim->nextItime;
    tim->minDelta = newMin;
    if (target == 0x7FFFFFFF) {
        tim->nextItime = diff;
        return;
    }
    if (target <= diff) {
        tim->nextItime = diff;
        return;
    }
    delta = (target - diff) / 8;
    if (delta != 0) {
        tim->nextItime = target - delta;
    } else {
        tim->nextItime = diff;
    }
}

s32 SFTIM_GetNextItime(SfdTim* tim, s32 time) {
    s32 last = tim->lastItime;
    s32 next = tim->nextItime;
    s32 maxDelta = tim->maxDelta;
    s32 minTime = last + next;
    s32 maxTime = last + maxDelta;
    if (time < minTime) return minTime;
    if (time >= maxTime) return 0x7FFFFFFF;
    return maxTime;
}

static s32 sftim_IsPlaying(SfdHandle* h) { /* name-guess */
    if (h->errorState != 4) return 0;
    if (h->pause != 0) return 0;
    return h->plyInf.bpa == 0;
}

void SFTIM_VbIn(void) {
    SfdSys* sys = &SFLIB_libwork;
    s32 delta;
    SfdHandle** hn;
    s32 i;
    SfdHandle* h;
    s32 time;
    s32 unit;
    s32 csB;
    s32 csA;

    hn = sys->hn;
    sys->tim.vsyncCnt++;

    for (i = 0; i < 8; i++, hn++) {
        h = *hn;
        if (SFLIB_CheckHn(h) == -1) {
            continue;
        }

        delta = h->tim.speedNum * sys->tim.vsyncTime / h->tim.speedDen;

        {
            if (sftim_IsPlaying(h)) {
                h->tim.vsyncTime += delta;
                if (h->tim.cyc.den != 0) {
                    SFLIB_LockCs(&csA);
                    if (h->tim.cyc.vsyncCnt != -1) {
                        h->tim.cyc.vsyncCnt += 1;
                        if (h->tim.cyc.vsyncCnt >= h->tim.cyc.den) {
                            h->tim.cyc.outCnt = h->tim.cyc.vsyncCnt = 0;
                        }
                    }
                    SFLIB_UnlockCs(&csA);
                }
            }
        }

        {
            s32 audioActive;
            if (h->tim.standbyTime == -1) {
                audioActive = 0;
            } else {
                audioActive = (h->substatus == 4);
            }
            if (audioActive) {
                h->tim.standbyTime += delta;
            }
        }

        if (SFSET_GetCond(h, 0x47) != 1) {
            continue;
        }

        {
            SfdGetTimeFn getTime;

            SFLIB_LockCs(&csB);
            getTime = h->tim.getTimeFn[SFSET_GetCond(h, 0x0F)];
            if (getTime == NULL) {
                getTime = sftim_GetTimeNone;
            }
            getTime(h, &time, &unit);
            SFLIB_UnlockCs(&csB);

            if (h->tim.time != time || h->tim.timeUnit != unit) {
                if (SFSET_GetCond(h, 0x47) == 1) {
                    h->tim.lastChgClock = h->tim.vsyncTime;
                } else {
                    h->tim.lastChgClock = h->tim.extTime;
                }
                h->tim.time = time;
                h->tim.timeUnit = unit;

                if (gpSfdCoreTraceCb != NULL) {
                    sSfdTimTraceData.entry.args[0].value = h;
                    sSfdTimTraceData.entry.args[1].value = &time;
                    sSfdTimTraceData.entry.args[2].value = &unit;
                    gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sSfdTimTraceData.entry);
                }
            }
            h->execFlg = 1;
        }
    }
}

s32 SFTIM_IsStagnant(SfdHandle* h) {
    s32 stagnant;

    if (SFSET_GetCond(h, 6) == 0) {
        stagnant = 0;
    } else {
        s32 limit = SFSET_GetCond(h, 0x33);

        if (limit == 0) {
            stagnant = 0;
        } else {
            s32 num;
            s32 den;

            if (SFSET_GetCond(h, 0x47) == 1) {
                num = h->tim.vsyncTime - h->tim.lastChgClock;
                den = SFLIB_libwork.tim.timeUnit;
            } else {
                num = h->tim.extTime - h->tim.lastChgClock;
                den = h->tim.extTimeUnit;
            }
            stagnant = num / den > limit;
        }
    }

    if (stagnant) {
        SFLIB_SetErr(h, 0xFF000222);
        return 1;
    }
    return 0;
}

s32 SFTIM_GetAudioStartSample(SfdTim* tim, s32 sampleRate) {
    s64 startTime = tim->audioPts;

    if (startTime < 0) {
        return -1;
    }

    {
        s32 result = (s32)(startTime * sampleRate / 90000);
        sftim_as_pts = startTime;
        sftim_a_sample = result;
        return result;
    }
}

s32 SFTIM_GetVideoStartSample(SfdTim* tim, s32 mul, s32* isTtu) {
    s32 valid = tim->ttuE.flag;
    s32 num;
    s32 den;
    s32 smpl;

    *isTtu = valid;
    if (valid != 0) {
        num = tim->ttuE.time;
        den = tim->ttuE.unit;
    } else {
        num = tim->ttuD.time;
        if (num >= 0) {
            den = tim->ttuD.unit;
        } else {
            return -1;
        }
    }

    smpl = UTY_MulDiv(num, mul, den);
    sftim_v_time = num;
    sftim_v_sample = smpl;
    return smpl;
}

void SFTIM_SetStartTime(SfdTim* tim, u32 time, u32 unit) {
    tim->startTime = time;
    tim->startTimeUnit = unit;
}


s32 SFD_GetTime(SfdHandle* h, s32* time, s32* unit) {
    if (SFLIB_CheckHn(h) != 0) {
        return SFLIB_SetErr(0, 0xFF000121);
    }
    return SFTIM_GetTimeSub(h, time, unit);
}

s32 SFTIM_GetTimeSub(SfdHandle* h, s32* time, s32* unit) {
    SfdTim* tim = &h->tim;
    SfdTimTtu* ttu = &tim->ttuE;

    *time = tim->time;
    *unit = tim->timeUnit;
    if (*unit == 1) {
        return 0;
    }
    if (*unit == tim->startTimeUnit) {
        *time += tim->startTime;
    } else if (ttu->flag != 0) {
        *time += UTY_MulDiv(ttu->time, *unit, ttu->unit);
    }
    return 0;
}

s32 SFTIM_GetTime(SfdHandle* h, s32* time, s32* unit) {
    *time = h->tim.time;
    *unit = h->tim.timeUnit;
    return 0;
}

/* The states 4 and 6 have a time, also after an error in them (-4, -6) */
static s32 sftim_ChkRegularTime(SfdHandle* h, s32* time, s32* unit) { /* name-guess */
    if (h->errorState != 4 && h->errorState != -4 && h->errorState != 6 && h->errorState != -6) {
        *time = -1;
        *unit = 1;
        return 0;
    }
    return 1;
}

s32 sftim_GetTimeNone(SfdHandle* h, s32 *time, s32 *unit) {
    if (!sftim_ChkRegularTime(h, time, unit)) return 0;
    *time = -2;
    *unit = 1;
    return 0;
}

s32 sftim_GetTimeVsync(SfdHandle* h, s32* time, s32* unit) {
    if (!sftim_ChkRegularTime(h, time, unit)) return 0;
    *time = h->tim.vsyncTime;
    *unit = SFLIB_libwork.tim.timeUnit;
    return 0;
}

s32 sftim_GetTimeUfrm(SfdHandle* h, s32* time, s32* unit) {
    sftim_ChkRegularTime(h, time, unit);
    return 0;
}

s32 sftim_GetTimeUtim(SfdHandle* h, s32* time, s32* unit) {
    if (!sftim_ChkRegularTime(h, time, unit)) return 0;

    {
        SfdUsrTimeFn fn = h->tim.usrTimeFn;
        if (fn == NULL) {
            *time = -2;
            *unit = 1;
            return 0;
        }
        return fn(h->tim.usrTimeFnArg, time, unit);
    }
}

s32 sftim_GetTimeExtClock(SfdHandle* h, s32* time, s32* unit) {
    if (!sftim_ChkRegularTime(h, time, unit)) return 0;

    {
        SfdExtClockFn fn = h->tim.extClockFn;
        s32 clockVal, clockUnit;

        if (fn == NULL) {
            *time = -2;
            *unit = 1;
            return 0;
        }

        fn(h->tim.extClockArg, &clockVal, &clockUnit);

        {
            if (sftim_IsPlaying(h)) {
                if (h->tim.extClock != -5) {
                    s32 diff = clockVal - h->tim.extClock;
                    if (diff < 0) {
                        diff += h->tim.extClockWrap + 1;
                    }
                    h->tim.extTime += diff;
                }
            }
        }

        h->tim.extClock = clockVal;
        h->tim.extTimeUnit = clockUnit;
        *time = h->tim.extTime;
        *unit = h->tim.extTimeUnit;
    }
}

s32 SFTIM_ChkRegularTime(SfdHandle* h, s32* time, s32* unit) {
    return sftim_ChkRegularTime(h, time, unit);
}

s32 SFD_SetUsrIsSkipFn(SfdHandle* h, SfdIsSkipFn fn) {
    if (SFLIB_CheckHn(h) != 0) {
        return SFLIB_SetErr(0, 0xFF000124);
    }
    h->tim.usrIsSkipFn = fn;
    return 0;
}

s32 SFD_SetUsrTimeFn(SfdHandle* h, SfdUsrTimeFn fn, void* arg) {
    if (SFLIB_CheckHn(h) != 0) {
        return SFLIB_SetErr(0, 0xFF000123);
    }
    h->tim.usrTimeFn = fn;
    h->tim.usrTimeFnArg = arg;
    return 0;
}

s32 SFD_SetExtClockFn(SfdHandle* h, SfdExtClockFn fn, s32 wrap, void* arg) {
    if (SFLIB_CheckHn(h) != 0) {
        return SFLIB_SetErr(0, 0xFF000129);
    }
    if (fn != NULL) {
        h->tim.extClockFn = fn;
        h->tim.extClockWrap = wrap;
        h->tim.extClockArg = arg;
    } else {
        h->tim.extClockArg = arg;
        h->tim.extClockWrap = wrap;
        h->tim.extClockFn = NULL;
    }
    return 0;
}

void SFTIM_SetTimeFn(SfdHandle* h, SfdGetTimeFn fn, u32 idx) {
    h->tim.getTimeFn[idx] = fn;
}

void SFTIM_Tc2Time(SfdTc* tc, s32* time, s32* unit) {
    void (*fn)(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div) = sftim_tc2time[tc->rate][tc->drop];

    if (fn == NULL) {
        SFLIB_SetErr(0, 0xFF000221);
        *time = 0;
        *unit = 1;
        return;
    }
    /* the scale that keeps 23976 exact is 4, every other rate divides by 10 */
    fn(SFTIM_prate[tc->rate], tc, time, unit, (tc->rate == 1) ? 4 : 10);
}

/* Time-code conversion helpers.  Every rate is scaled down by div first; the
 * drop-frame variants use frames-per-minute/hour constants with the dropped
 * numbers taken out and add back the two kept every tenth minute. */
void sftim_Tc2TimeN(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div) {
    s32 frmUnit = 1000;
    s32 sec;
    s32 frm;

    frmUnit /= div;
    prate /= div;

    sec = prate * (tc->second + tc->minute * 60 + tc->hour * 3600);
    frm = tc->pict + tc->tempRef;
    *time = sec + frm * frmUnit + tc->repFld * (frmUnit / 2);
    *unit = prate;
}

void sftim_Tc2Time23N(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div) {
    s32 secUnit = 24000;
    s32 frmUnit = 1000;
    s32 sec;
    s32 frm;

    secUnit /= div;
    frmUnit /= div;
    prate /= div;

    sec = secUnit * (tc->second + tc->minute * 60 + tc->hour * 3600);
    frm = tc->pict + tc->tempRef;
    *time = sec + frm * frmUnit + tc->repFld * (frmUnit / 2);
    *unit = prate;
}

void sftim_Tc2Time29N(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div) {
    s32 secUnit = 30000;
    s32 frmUnit = 1000;
    s32 sec;
    s32 frm;

    secUnit /= div;
    frmUnit /= div;
    prate /= div;

    sec = secUnit * (tc->second + tc->minute * 60 + tc->hour * 3600);
    frm = tc->pict + tc->tempRef;
    *time = sec + frm * frmUnit + tc->repFld * (frmUnit / 2);
    *unit = prate;
}

void sftim_Tc2Time59N(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div) {
    s32 secUnit = 60000;
    s32 frmUnit = 1000;
    s32 sec;
    s32 frm;

    secUnit /= div;
    frmUnit /= div;
    prate /= div;

    sec = secUnit * (tc->second + tc->minute * 60 + tc->hour * 3600);
    frm = tc->pict + tc->tempRef;
    *time = sec + frm * frmUnit + tc->repFld * (frmUnit / 2);
    *unit = prate;
}

void sftim_Tc2Time23D(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div) {
    s32 frmUnit = 1000;
    s32 frm;

    frmUnit /= div;
    prate /= div;

    frm = tc->hour * 86292 + tc->minute * 1438 + tc->minute / 10 * 2 + tc->second * 24 + (tc->pict + tc->tempRef);
    frm *= frmUnit;
    *time = frm + tc->repFld * (frmUnit / 2);
    *unit = prate;
}

void sftim_Tc2Time29D(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div) {
    s32 frmUnit = 1000;
    s32 frm;

    frmUnit /= div;
    prate /= div;

    frm = tc->hour * 107892 + tc->minute * 1798 + tc->minute / 10 * 2 + tc->second * 30 + (tc->pict + tc->tempRef);
    frm *= frmUnit;
    *time = frm + tc->repFld * (frmUnit / 2);
    *unit = prate;
}

void sftim_Tc2Time59D(s32 prate, SfdTc* tc, s32* time, s32* unit, s32 div) {
    s32 frmUnit = 1000;
    s32 frm;

    frmUnit /= div;
    prate /= div;

    frm = tc->hour * 215892 + tc->minute * 3598 + tc->minute / 10 * 2 + tc->second * 60 + (tc->pict + tc->tempRef);
    frm *= frmUnit;
    *time = frm + tc->repFld * (frmUnit / 2);
    *unit = prate;
}

void SFTIM_Pause(SfdHandle* h, s32 mode) {
    if (mode == 2) {
        s32 num, den;
        s32 fps = h->picInf.rateIndex;
        s32 cs1;
        s32 cs2;

        if (fps == 0) {
            num = 0;
            den = 0x7512;
        } else {
            num = 1000;
            den = SFTIM_prate[fps];
        }

        {
            s32 delta = UTY_MulDiv(SFLIB_libwork.tim.timeUnit, num, den);
            s32 time;
            SFLIB_LockCs(&cs1);
            time = h->tim.vsyncTime;
            time += delta;
            h->tim.vsyncTime = time;
            time = h->tim.standbyTime;
            time += delta;
            h->tim.standbyTime = time;
            SFLIB_UnlockCs(&cs1);
        }

        {
            s32 delta2 = UTY_MulDiv(h->tim.extTimeUnit, num, den);
            s32 extTime;
            SFLIB_LockCs(&cs2);
            extTime = h->tim.extTime;
            extTime += delta2;
            h->tim.extTime = extTime;
            SFLIB_UnlockCs(&cs2);
        }
    }
}

void SFTIM_GetTimeOneFrmVideo(SfdHandle* h, s32* time, s32* unit) {
    s32 fps = h->picInf.rateIndex;
    if (fps == 0) {
        *time = 0;
        *unit = 0x7512;
    } else {
        *time = 1000;
        *unit = SFTIM_prate[fps];
    }
}

s32 SFD_GetFps(SfdHandle* h, s32* out) {
    *out = -1;
    if (SFLIB_CheckHn(h) != 0) {
        return SFLIB_SetErr(0, 0xFF00011B);
    }

    {
        s32 fps = h->picInf.rateIndex;
        if (fps == 0) {
            return 0;
        }
        *out = SFTIM_prate[fps];
        if (h->fhd.info.active != 0) {
            s32 ovrFps = h->fhd.info.video[4];
            if (ovrFps != -1) {
                *out = ovrFps;
            }
        }
    }
    return 0;
}

s32 SFTIM_IsGetFrmTime(SfdHandle* h, SfdFrmInfo* frm) {
    s32 frmUnit;
    s32 frmTime;
    s32 result;

    if (frm == NULL) {
        return 0;
    }

    frmUnit = frm->timeUnit;
    frmTime = frm->time;

    if (h->cond[14] != 0) {
        return 1;
    }

    SFTIM_IsExecTime(h, frmTime, frmUnit, &result, h->cond[44]);
    return result;
}

s32 SFTIM_IsGetFrmTimeTunit(SfdHandle* h, s32 frmTime, s32 frmUnit) {
    if (h->cond[14] != 0) {
        return 1;
    }
    {
        s32 result;
        SFTIM_IsExecTime(h, frmTime, frmUnit, &result, h->cond[44]);
        return result;
    }
}

void SFTIM_IsExecTime(SfdHandle* h, s32 frmTime, s32 frmUnit, s32* out, s32 latency) {
    SfdSys* sys = &SFLIB_libwork;
    s32 mode = h->cond[15];

    if (mode == 0) {
        *out = 1;
        return;
    }

    {
        s32 timeVal = h->tim.time;
        s32 timeUnit = h->tim.timeUnit;

        if (timeUnit == 1) {
            if (h->tim.standbyTime < 0) {
                h->tim.standbyTime = 0;
                *out = 1;
                return;
            }
            {
                s32 audioTime = h->tim.standbyTime;
                if (UTY_CmpTime(frmTime, frmUnit, audioTime, sys->tim.timeUnit) != 0) {
                    *out = 1;
                } else {
                    *out = 0;
                }
            }
        } else {
            s32 offset = (timeUnit * latency) / sys->tim.vsyncRate;
            timeVal += offset;
            if (mode != 1) {
                sftim_IsGrExecTime(h, frmTime, frmUnit, timeVal, timeUnit, out);
            } else {
                if (UTY_CmpTime(frmTime, frmUnit, timeVal, timeUnit) != 0) {
                    *out = 1;
                } else {
                    *out = 0;
                }
            }
        }
    }
}

void sftim_IsGrExecTime(SfdHandle* h, s32 frmTime, s32 frmUnit, s32 timeVal, s32 timeUnit, s32* out) {
    s32 grParam = h->cond[46];
    s32 grOffset = (grParam * timeUnit) / 10000;

    if (UTY_CmpTime(frmTime, frmUnit, timeVal + grOffset, timeUnit) == 0) {
        *out = 0;
        return;
    }

    if (UTY_CmpTime(frmTime, frmUnit, timeVal - grOffset, timeUnit) != 0) {
        *out = 1;
        if (h->tim.grayTime != frmTime && h->tim.grayCntTime != frmTime) {
            h->tim.grayCntTime = frmTime;
            h->tim.grayCnt = h->tim.grayCnt + 1;
        }
        return;
    }

    {
        if (!sftim_IsPlaying(h)) {
            if (UTY_CmpTime(frmTime, frmUnit, timeVal + grOffset / 2, timeUnit) != 0) {
                *out = 1;
                h->tim.grayCntTime = frmTime;
                h->tim.grayCnt = h->tim.grayCnt + 1;
            } else {
                *out = 0;
            }
            return;
        }

        {
            s32 threshold = 0;
            s32 counter = h->tim.grayCnt;

            if (SFLIB_libwork.tim.vsyncRate == 59940) {
                if (h->picInf.rateIndex <= 2) {
                    if (h->tim.speedNum == h->tim.speedDen) {
                        threshold = 1;
                    }
                }
            }

            if (counter <= threshold) {
                *out = h->tim.grayResult;
            } else {
                if (UTY_CmpTime(frmTime, frmUnit, timeVal, timeUnit) != 0) {
                    *out = 1;
                } else {
                    *out = 0;
                }
            }

            h->tim.grayCnt = 0;
            h->tim.grayResult = *out;
            h->tim.grayTime = frmTime;
        }
    }
}

s32 SFTIM_IsVideoTerm(SfdHandle* h) {
    s32 decPic = h->plyInf.decPic;
    s32 curTime = h->tim.curTime;
    s32 curUnit = h->tim.curTimeUnit;

    if (decPic == 0) {
        return 1;
    }

    if (curTime == -5) {
        return 0;
    }

    return (UTY_CmpTime(curTime + (curUnit * 2000) / 59940,
                        curUnit,
                        h->tim.time,
                        h->tim.timeUnit) != 0);
}

void SFTIM_SetSpeed(SfdHandle* h, s32 num, s32 den) {
    h->tim.speedNum = num;
    h->tim.speedDen = den;
}

void SFTIM_GetSpeed(SfdHandle* h, s32* num, s32* den) {
    *num = h->tim.speedNum;
    *den = h->tim.speedDen;
}

s32 SFD_SetCyclicFrameOutput(SfdHandle* h, s32 num, s32 den) {
    if (SFLIB_CheckHn(h) != 0) {
        return SFLIB_SetErr(0, 0xFF00012B);
    }
    {
        s32 cs;
        SFLIB_LockCs(&cs);
        h->tim.cyc.num = num;
        h->tim.cyc.den = den;
        if (den != 0) {
            h->tim.cyc.vsyncCnt = -1;
        }
        SFLIB_UnlockCs(&cs);
    }
    return 0;
}

s32 SFTIM_ExecCyclicFrameOutput(SfdHandle* h) {
    s32 result;

    if (h->tim.cyc.den != 0) {
        s32 cs;
        SFLIB_LockCs(&cs);
        if (h->tim.cyc.vsyncCnt == -1) {
            h->tim.cyc.vsyncCnt = 0;
            h->tim.cyc.outCnt = 0;
        }
        {
            s32 counter = h->tim.cyc.outCnt;
            s32 den = h->tim.cyc.den;
            s32 idx = h->tim.cyc.vsyncCnt;
            s32 num = h->tim.cyc.num;
            if (counter * den <= idx * num) {
                h->tim.cyc.outCnt = counter + 1;
                result = 1;
            } else {
                result = 0;
            }
        }
        SFLIB_UnlockCs(&cs);
    } else {
        result = 1;
    }
    return result;
}

void SFD_CalcCycleFromFps(s32 fps, s32* num, s32* den) {
    /* The playback cycle is picked from the ratio of the vsync interval to the
     * frame duration. */
    f32 ratio = (f32)SFLIB_libwork.tim.vsyncRate / (f32)fps;

    if (ratio < 0.4f) {
        *num = (s32)(0.5f + 1.0f / ratio);
        *den = 1;
    } else if (ratio < 0.75f) {
        *num = 2;
        *den = 1;
    } else if (ratio < 1.1f) {
        *num = 1;
        *den = 1;
    } else if (ratio < 1.5f) {
        *num = 5;
        *den = 6;
    } else if (ratio < 2.2f) {
        *num = 1;
        *den = 2;
    } else if (ratio < 2.45f) {
        *num = 5;
        *den = 12;
    } else if (ratio < 2.75f) {
        *num = 2;
        *den = 5;
    } else if (ratio < 3.5f) {
        *num = 1;
        *den = 3;
    } else {
        *num = 1;
        *den = (s32)(0.5f + ratio);
    }
}

void SFD_SetLimitTime(SfdHandle* h, s32 time) {
    h->tim.limitTime = time;
}

void SFD_GetLimitTime(SfdHandle* h, s32* out) {
    s32 cond = SFSET_GetCond(h, 0x36);
    s32 limitTime = h->tim.limitTime;

    if (limitTime == -1) {
        *out = cond;
    } else if (cond == -1) {
        *out = limitTime;
    } else {
        *out = (cond < limitTime) ? cond : limitTime;
    }
}
// sfd_tst.c - Sofdec time adjustment between the audio clock and the host clock

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

extern void *memset(void *, int, unsigned long);
extern void *memcpy(void *, const void *, unsigned long);
extern char* strcpy(char*, const char*);
extern unsigned long strlen(const char*);
extern int sprintf(char*, const char*, ...);
extern s32 sfadxt_stat;

u32 sftst_debout_siz = 0;
char* sftst_debout_buf = NULL;
char* sftst_debout_write = NULL;
char* sftst_debout_round = NULL;
char* sftst_last = NULL;

void SFTST_Create(SfdTst* tst) {
    memset(tst, 0, 0x1D0);
    tst->tstFlg = 1;
    tst->pause = 0;
    tst->adjmode = 0;
    tst->adjFlg = 1;
    tst->movaveRange = 10;
    memset(tst->table, 0, sizeof(tst->table));
    tst->histIdx = 0;
    tst->last_mt.count = 0;
    tst->last_mt.scale = 1;
    tst->last_ht.count = 0;
    tst->last_ht.scale = 1;
    tst->last_ot.count = 0;
    tst->last_ot.scale = 1;
    tst->tolerance.count = 16683;
    tst->tolerance.scale = 1000000;
    tst->excessErr.count = 200000;
    tst->excessErr.scale = 1000000;
    tst->adjStart.count = 0;
    tst->adjStart.scale = 1000000;
    tst->adjPoff.count = 0;
    tst->adjPoff.scale = 1000000;
    tst->prevTime = -1;
    tst->baseHt = -1;
    tst->baseMt = 0;
    tst->mtMax = 0;
    tst->speedNum = 1;
    tst->speedDen = 1;
    tst->adj_limit = 0;
    tst->adj_front = 0;
    tst->adj_rear = 0;
    tst->resethist = 0;
    tst->excesserr = 0;
    tst->movave_1st = 0;
    tst->movave_2nd = 0;
    tst->diff_l_max = 0;
    tst->diff_l_min = 0;
    tst->diff_a_max = 0;
    tst->diff_a_min = 0;
    {
        char local[274] = "tst, help_time_sec, help_time_msec, help_time_64, help_time, mt_max, master_time, out_time,  mt_ot, mtmax_ot,  diff_l_max, diff_l_min, diff_a_max, tst->diff_a_min, pastat, adjmode, resethist, excesserr, adj_limit, adj_front, adj_rear,  movave_1st, movave_2nd,  adxt_stat \n\n";

        if (sftst_debout_buf != NULL) {
            memset(sftst_debout_buf, 0, sftst_debout_siz);
            sftst_debout_write = sftst_debout_buf;
            strcpy(sftst_debout_write, local);
            sftst_debout_write += strlen(local);
            sftst_debout_round = sftst_debout_write;
        }
    }
}

static const char sftst_debout_fmt[] = "%p, %ld, %ld, 0x%08lX%08lX, %ld, %ld, %ld, %ld,   %ld, %ld,   %ld, %ld, %ld, %ld,   %ld, %ld,   %ld, %ld, %ld, %ld, %ld,   %ld, %ld,   %ld \n";

void SFTST_SetTstFlg(SfdTst* tst, u32 val) { tst->tstFlg = val; }

void SFTST_SetTolerance(SfdTst* tst, SfdTime64* val) {
    tst->tolerance = *val;
}

void SFTST_SetExcessErr(SfdTst* tst, SfdTime64* val) {
    tst->excessErr = *val;
}

void SFTST_SetAdjStart(SfdTst* tst, SfdTime64* val) {
    tst->adjStart = *val;
}

void SFTST_SetAdjPoff(SfdTst* tst, SfdTime64* val) {
    tst->adjPoff = *val;
}

void SFTST_SetMovaveRange(SfdTst* tst, s32 val) {
    if (val > 0) {
        tst->movaveRange = val;
    }
}

void SFTST_Pause(SfdTst* tst, u32 val) { tst->pause = val; }

void SFTST_SetAdjFlg(SfdTst* tst, u32 val) { tst->adjFlg = val; }

void SFTST_GoNextFrame(SfdTst* tst, SfdTime64* frame) {
    if (tst->adjFlg == 0) {
        tst->last_ot.count += tst->last_ot.scale * frame->count / frame->scale;
    }
}

void SFTST_SetSpeed(SfdTst* tst, u32 a, u32 b) {
    tst->speedNum = a;
    tst->speedDen = b;
}

static void sftst_CalcSub(SfdTst* tst, SfdTime64* mt, SfdTime64* ht, SfdTime64* ot);

void SFTST_Calc(SfdTst* tst, SfdTime64* mt, SfdTime64* ht, SfdTime64* ot) {
    s32 num = tst->speedNum;
    s32 den = tst->speedDen;

    if (num == den) {
        sftst_CalcSub(tst, mt, ht, ot);
    } else {
        /* the adjustment works in played time: scale the clock by the speed */
        SfdTime64 scaledMt;
        SfdTime64 scaledOt;

        scaledMt.count = mt->count;
        scaledMt.scale = mt->scale * num / den;
        sftst_CalcSub(tst, &scaledMt, ht, &scaledOt);
        ot->count = scaledOt.count;
        ot->scale = mt->scale;
    }
}

static inline s64 sftst_CalcEst(SfdTst* tst, const SfdTime64* ht, const SfdTime64* mt) {
    if (tst->baseHt == -1) {
        return 0;
    }
    return tst->baseMt + (mt->scale * (ht->count - tst->baseHt)) / ht->scale;
}

static inline s32 sftst_CalcMovave(SfdTst* tst) {
    s32 sum = 0;
    s32 i;
    for (i = 0; i < tst->movaveRange; i++) {
        sum += tst->table[i];
    }
    return sum / tst->movaveRange;
}

static inline void sftst_SubMovave(SfdTst* tst, s32 val) {
    s32 i;
    for (i = 0; i < tst->movaveRange; i++) {
        tst->table[i] -= val;
    }
}

static void sftst_CalcSub(SfdTst* tst, SfdTime64* mt, SfdTime64* ht, SfdTime64* ot) {
    SfdTime64 help_time;
    s64 est;
    s64 out_cnt;
    s64 diff;
    s64 help_time_64;
    s32 mt_ot;

    if (ht->scale == 1 || tst->tstFlg == 0) {
        *ot = *mt;
        return;
    }

    if (tst->prevTime == -1) {
        tst->prevTime = ht->count;
    }
    help_time.count = ht->count - tst->prevTime;
    help_time.scale = ht->scale;

    mt->count = (tst->mtMax > mt->count) ? tst->mtMax : mt->count;

    if (tst->pause == 1) {
        tst->adjmode = 0;
        if (tst->baseHt == -1) {
            tst->baseHt = help_time.count;
            tst->baseMt = mt->count;
        }
    } else if (tst->adjmode == 0) {
        if (tst->mtMax < mt->count) {
            s64 ofs;
            tst->adjmode = 1;
            if (tst->baseHt == -1) {
                ofs = (mt->scale * tst->adjStart.count) / tst->adjStart.scale;
            } else {
                ofs = (mt->scale * tst->adjPoff.count) / tst->adjPoff.scale;
            }
            tst->baseHt = help_time.count;
            tst->baseMt = mt->count + ofs;
            memset(tst->table, 0, 0xF0);
            tst->histIdx = 0;
            tst->resethist++;
        } else if (tst->adjFlg == 0) {
            tst->adjmode = 1;
        }
    }

    tst->mtMax = (tst->mtMax > mt->count) ? tst->mtMax : mt->count;

    est = sftst_CalcEst(tst, &help_time, mt);

    if (tst->adjmode == 0) {
        if (est > tst->mtMax) {
            if (tst->adjFlg != 0) {
                tst->baseHt = help_time.count;
                tst->baseMt = tst->mtMax;
            } else {
                tst->baseHt = help_time.count;
                tst->baseMt = tst->last_ot.count;
            }
            tst->adj_limit++;
        }
    } else if (tst->adjFlg == 1) {
        s64 ex;
        s64 abs_diff;
        diff = mt->count - est;
        ex = (mt->scale * tst->excessErr.count) / tst->excessErr.scale;
        abs_diff = (diff < 0) ? -diff : diff;
        if (ex < abs_diff) {
            tst->baseHt = help_time.count;
            tst->baseMt = mt->count;
            memset(tst->table, 0, 0xF0);
            tst->histIdx = 0;
            tst->resethist++;
            tst->excesserr++;
        } else {
            s64 avg64;
            s64 tol;
            s64 abs_avg;
            tst->table[tst->histIdx++ % tst->movaveRange] = (s32)diff;
            avg64 = sftst_CalcMovave(tst);
            tst->movave_1st = (s32)avg64;
            tst->movave_2nd = (s32)avg64;
            tol = (mt->scale * tst->tolerance.count) / tst->tolerance.scale;
            abs_avg = (avg64 < 0) ? -avg64 : avg64;
            if (tol < abs_avg) {
                s64 step_n;
                s64 delta;
                if (tol < avg64) {
                    step_n = ((avg64 * 2) / tol) - 1;
                    tst->adj_front += (s32)step_n;
                } else {
                    step_n = ((avg64 * 2) / tol) + 1;
                    tst->adj_rear += (s32)(-step_n);
                }
                delta = (step_n * tol) / 2;
                tst->baseHt = help_time.count;
                tst->baseMt = est + delta;
                sftst_SubMovave(tst, (s32)delta);
                tst->movave_2nd = sftst_CalcMovave(tst);
            }
        }
    }

    out_cnt = sftst_CalcEst(tst, &help_time, mt);
    ot->count = out_cnt;
    ot->scale = mt->scale;
    if (ot->count < tst->last_ot.count) {
        *ot = tst->last_ot;
    }

    tst->last_mt = *mt;
    tst->last_ht = help_time;
    tst->last_ot = *ot;

    mt_ot = (s32)(mt->count - ot->count);
    if (tst->adjmode == 0) {
        tst->diff_l_max = (tst->diff_l_max > mt_ot) ? tst->diff_l_max : mt_ot;
        tst->diff_l_min = (tst->diff_l_min < mt_ot) ? tst->diff_l_min : mt_ot;
    } else {
        tst->diff_a_max = (tst->diff_a_max > mt_ot) ? tst->diff_a_max : mt_ot;
        tst->diff_a_min = (tst->diff_a_min < mt_ot) ? tst->diff_a_min : mt_ot;
    }

    sftst_last = (char*)tst;
    if (sftst_debout_buf != NULL) {
        char str[256];
        int len;
        help_time_64 = tst->last_ht.count;
        len = sprintf(str, sftst_debout_fmt,
            tst,
            (s32)(help_time_64 / tst->last_ht.scale),
            (s32)((help_time_64 * 1000) / tst->last_ht.scale),
            (u32)(help_time_64 >> 32), (u32)help_time_64,
            (s32)(help_time_64 & 0x7FFFFFFF),
            (s32)tst->mtMax, (s32)tst->last_mt.count, (s32)tst->last_ot.count,
            (s32)(tst->last_mt.count - tst->last_ot.count),
            (s32)(tst->mtMax - tst->last_ot.count),
            tst->diff_l_max, tst->diff_l_min,
            tst->diff_a_max, tst->diff_a_min,
            tst->pause, tst->adjmode,
            tst->resethist, tst->excesserr,
            tst->adj_limit, tst->adj_front, tst->adj_rear,
            tst->movave_1st, tst->movave_2nd,
            sfadxt_stat);
        strcpy(sftst_debout_write, str);
        sftst_debout_write += len;
        if (sftst_debout_write >= sftst_debout_buf + sftst_debout_siz - 0x400) {
            sftst_debout_write = sftst_debout_round;
        }
    }
}

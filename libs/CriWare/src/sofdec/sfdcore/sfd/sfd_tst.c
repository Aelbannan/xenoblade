// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/sfd/sfd_tst
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

extern void *memset(void *, int, unsigned long);
extern void *memcpy(void *, const void *, unsigned long);
extern char* strcpy(char*, const char*);
extern unsigned long strlen(const char*);
extern int sprintf(char*, const char*, ...);
extern s32 sfadxt_stat;

typedef struct SfdTime64 {
    s64 count;
    s64 scale;
} SfdTime64;

typedef struct SfdTst64 {
    s32 tstFlg;          /* 0x000 */
    s32 pause;           /* 0x004 */
    s32 adjmode;         /* 0x008 */
    s32 adjFlg;          /* 0x00c */
    s32 movaveRange;     /* 0x010 */
    s32 histIdx;         /* 0x014 */
    s32 table[60];       /* 0x018..0x107 */
    SfdTime64 last_mt;   /* 0x108 */
    SfdTime64 last_ht;   /* 0x118 */
    SfdTime64 last_ot;   /* 0x128 */
    SfdTime64 tolerance; /* 0x138 */
    SfdTime64 excessErr; /* 0x148 */
    SfdTime64 adjStart;  /* 0x158 */
    SfdTime64 adjPoff;   /* 0x168 */
    s64 prevTime;        /* 0x178 */
    s64 baseHt;          /* 0x180 */
    s64 baseMt;          /* 0x188 */
    s64 mtMax;           /* 0x190 */
    s32 speedNum;        /* 0x198 */
    s32 speedDen;        /* 0x19c */
    s32 adj_limit;       /* 0x1a0 */
    s32 adj_front;       /* 0x1a4 */
    s32 adj_rear;        /* 0x1a8 */
    s32 resethist;       /* 0x1ac */
    s32 excesserr;       /* 0x1b0 */
    s32 movave_1st;      /* 0x1b4 */
    s32 movave_2nd;      /* 0x1b8 */
    s32 diff_l_max;      /* 0x1bc */
    s32 diff_l_min;      /* 0x1c0 */
    s32 diff_a_max;      /* 0x1c4 */
    s32 diff_a_min;      /* 0x1c8 */
    s32 field_0x1cc;     /* 0x1cc */
} SfdTst64;

u32 sftst_debout_siz = 0;
char* sftst_debout_buf = NULL;
char* sftst_debout_write = NULL;
char* sftst_debout_round = NULL;
char* sftst_last = NULL;

void SFTST_Create(SfdTst* tst) {
    memset(tst, 0, 0x1D0);
    tst->tstFlg = 1;
    tst->pause = 0;
    tst->field_0x008 = 0;
    tst->adjFlg = 1;
    tst->movaveRange = 10;
    memset(tst->table, 0, 0xF0);
    tst->field_0x014 = 0;
    tst->field_0x10c = 0; tst->field_0x108 = 0;
    tst->field_0x114 = 1; tst->field_0x110 = 0;
    tst->field_0x11c = 0; tst->field_0x118 = 0;
    tst->field_0x124 = 1; tst->field_0x120 = 0;
    tst->position[1] = 0; tst->position[0] = 0;
    tst->step[1] = 1; tst->step[0] = 0;
    tst->tolerance[1] = 16683; tst->tolerance[0] = 0;
    tst->tolerance[3] = 1000000; tst->tolerance[2] = 0;
    tst->excessErr[1] = 200000; tst->excessErr[0] = 0;
    tst->excessErr[3] = 1000000; tst->excessErr[2] = 0;
    tst->adjStart[1] = 0; tst->adjStart[0] = 0;
    tst->adjStart[3] = 1000000; tst->adjStart[2] = 0;
    tst->adjPoff[1] = 0; tst->adjPoff[0] = 0;
    tst->adjPoff[3] = 1000000; tst->adjPoff[2] = 0;
    tst->prevTime[1] = -1; tst->prevTime[0] = -1;
    tst->field_0x180[1] = -1; tst->field_0x180[0] = -1;
    tst->field_0x188[1] = 0; tst->field_0x188[0] = 0;
    tst->baseTime[1] = 0; tst->baseTime[0] = 0;
    tst->speedNum = 1; tst->speedDen = 1;
    tst->field_0x1a0[0] = 0;
    tst->field_0x1a0[1] = 0;
    tst->field_0x1a0[2] = 0;
    tst->field_0x1a0[3] = 0;
    tst->field_0x1a0[4] = 0;
    tst->field_0x1a0[5] = 0;
    tst->field_0x1a0[6] = 0;
    tst->field_0x1a0[7] = 0;
    tst->field_0x1a0[8] = 0;
    tst->field_0x1a0[9] = 0;
    tst->field_0x1a0[10] = 0;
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

void SFTST_SetTolerance(SfdTst* tst, s32* param) {
    s32 v0 = param[0];
    s32 v1 = param[1];
    tst->tolerance[1] = v1;
    tst->tolerance[0] = v0;
    s32 v2 = param[2];
    s32 v3 = param[3];
    tst->tolerance[3] = v3;
    tst->tolerance[2] = v2;
}

void SFTST_SetExcessErr(SfdTst* tst, s32* param) {
    s32 v0 = param[0];
    s32 v1 = param[1];
    tst->excessErr[1] = v1;
    tst->excessErr[0] = v0;
    s32 v2 = param[2];
    s32 v3 = param[3];
    tst->excessErr[3] = v3;
    tst->excessErr[2] = v2;
}

void SFTST_SetAdjStart(SfdTst* tst, s32* param) {
    s32 v0 = param[0];
    s32 v1 = param[1];
    tst->adjStart[1] = v1;
    tst->adjStart[0] = v0;
    s32 v2 = param[2];
    s32 v3 = param[3];
    tst->adjStart[3] = v3;
    tst->adjStart[2] = v2;
}

void SFTST_SetAdjPoff(SfdTst* tst, s32* param) {
    s32 v0 = param[0];
    s32 v1 = param[1];
    tst->adjPoff[1] = v1;
    tst->adjPoff[0] = v0;
    s32 v2 = param[2];
    s32 v3 = param[3];
    tst->adjPoff[3] = v3;
    tst->adjPoff[2] = v2;
}

void SFTST_SetMovaveRange(SfdTst* tst, s32 val) {
    if (val > 0) {
        tst->movaveRange = val;
    }
}

void SFTST_Pause(SfdTst* tst, u32 val) { tst->pause = val; }

void SFTST_SetAdjFlg(SfdTst* tst, u32 val) { tst->adjFlg = val; }

void SFTST_GoNextFrame(SfdTst* tst, s32* param) {
    if (tst->adjFlg == 0) {
        /* 64-bit fixed-point accumulate: accum += (control * param) / param_d */
        s64 val_a = *(s64*)&tst->step[0];
        s64 val_b = *(s64*)param;
        s64 val_d = *(s64*)(param + 2);

        *(s64*)&tst->position[0] += val_a * val_b / val_d;
    }
}

void SFTST_SetSpeed(SfdTst* tst, u32 a, u32 b) {
    tst->speedNum = a;
    tst->speedDen = b;
}

static void sftst_CalcSub(SfdTst64* tst, SfdTime64* mt, SfdTime64* ht, SfdTime64* ot);

void SFTST_Calc(SfdTst* tst, s32* param, s32* arg5, s32* out) {
    s32 speed_a = tst->speedNum;
    s32 speed_b = tst->speedDen;

    if (speed_a == speed_b) {
        /* No speed change: pass through directly */
        sftst_CalcSub((SfdTst64*)tst, (SfdTime64*)param, (SfdTime64*)arg5, (SfdTime64*)out);
    } else {
        /* Rescale the position by the speed ratio before adjusting */
        s32 local_param[4];
        s32 result[4];

        *(s64*)&local_param[0] = *(s64*)&param[0];
        *(s64*)&local_param[2] = *(s64*)(param + 2) * speed_a / (s64)speed_b;

        sftst_CalcSub((SfdTst64*)tst, (SfdTime64*)local_param, (SfdTime64*)arg5, (SfdTime64*)result);

        *(s64*)&out[0] = *(s64*)&result[0];
        *(s64*)&out[2] = *(s64*)&param[2];
    }
}

static inline s64 sftst_CalcEst(SfdTst64* tst, const SfdTime64* ht, const SfdTime64* mt) {
    if (tst->baseHt == -1) {
        return 0;
    }
    return tst->baseMt + (mt->scale * (ht->count - tst->baseHt)) / ht->scale;
}

static inline s32 sftst_CalcMovave(SfdTst64* tst) {
    s32 sum = 0;
    s32 i;
    for (i = 0; i < tst->movaveRange; i++) {
        sum += tst->table[i];
    }
    return sum / tst->movaveRange;
}

static inline void sftst_SubMovave(SfdTst64* tst, s32 val) {
    s32 i;
    for (i = 0; i < tst->movaveRange; i++) {
        tst->table[i] -= val;
    }
}

static void sftst_CalcSub(SfdTst64* tst, SfdTime64* mt, SfdTime64* ht, SfdTime64* ot) {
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

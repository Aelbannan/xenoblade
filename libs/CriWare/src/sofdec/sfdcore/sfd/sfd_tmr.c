#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

extern int UTY_IsTmrVoid(s32);
extern u64 UTY_GetTmrUnit(void);
extern u64 UTY_GetTmr(void);

u32 sftmr_tmrunit[2];  /* timer base (hi/lo) - .bss 0x80619BC8 size 0x8 */
extern u32 sSfdGlob[];   /* SFD work area */

/* SFTMR_GetTmr: get current timer value as 64-bit */
u64 SFTMR_GetTmr(void *sfd) {
    if (UTY_IsTmrVoid((s32)sfd) == 0) {
        /* use UTY timer directly */
        u64 unit = UTY_GetTmrUnit();
        sftmr_tmrunit[0] = (u32)(unit >> 32);
        sftmr_tmrunit[1] = (u32)(unit);
        return UTY_GetTmr();
    }

    if (sfd != NULL) {
        u32 *p = (u32 *)sfd;
        if (p[0x54/4] != 0 && p[0x107C/4] != 0) {
            void (*gettime)(u32, u32 *, u32 *) = (void (*)(u32, u32 *, u32 *))p[0x107C/4];
            u32 v1, v2;
            u32 arg = p[0x1090/4];
            gettime(arg, &v1, &v2);
            sftmr_tmrunit[1] = v2;
            sftmr_tmrunit[0] = (u32)((s32)v2 >> 31);
            return (u64)(s32)v1;
        }
    }

    /* fallback: use SFD work area frame timing */
    {
        u32 rate = sSfdGlob[0x19C/4];
        u32 frame_num_lo = sSfdGlob[0x1AC/4];
        u32 frame_num_hi = sSfdGlob[0x1A8/4];
        u32 prod = rate * frame_num_lo;
        sftmr_tmrunit[1] = frame_num_hi;
        sftmr_tmrunit[0] = (u32)((s32)frame_num_hi >> 31);
        return (u64)(s32)prod;
    }
}

/* External-clock callback installed in the SFD handle (see SFD_SetExtClockFn). */
typedef struct SfdTmrClock {
    u8 pad_0x00[0x54];                          /* 0x00 */
    s32 clock_status;                           /* 0x54 */
    u8 pad_0x58[0x107C - 0x58];                 /* 0x58 */
    void (*get_clock)(void *arg, s32 *out1, s32 *out2); /* 0x107C */
    u8 pad_0x1080[0x1090 - 0x1080];             /* 0x1080 */
    void *get_clock_arg;                        /* 0x1090 */
} SfdTmrClock;

/* SFTMR_GetTmrUnit: get timer unit/period as 64-bit */
u64 SFTMR_GetTmrUnit(SfdTmrClock *sfd) {
    union {
        s64 t;
        s32 w[2];
    } outs;
    if ((sftmr_tmrunit[1] | sftmr_tmrunit[0]) == 0) {
        if (UTY_IsTmrVoid((s32)sftmr_tmrunit[1]) == 0) {
            /* use UTY timer directly */
            u64 unit = UTY_GetTmrUnit();
            sftmr_tmrunit[1] = (u32)unit;
            sftmr_tmrunit[0] = (u32)(unit >> 32);
            UTY_GetTmr();
        } else if (sfd != NULL && sfd->clock_status != 0 &&
                   sfd->get_clock != NULL) {
            /* use the SFD handle's external clock callback */
            sfd->get_clock(sfd->get_clock_arg, &outs.w[0], &outs.w[1]);
            sftmr_tmrunit[1] = (u32)outs.w[1];
            /* high word of the sign-extended pair */
            sftmr_tmrunit[0] = (u32)((s64)outs.w[1] >> 32);
        } else {
            /* fallback: SFD work-area frame counter (mirrors SFTMR_GetTmr);
             * retail also issues the (dead) 0x19C rate load here */
            u32 frame;
            sftmr_tmrunit[1] = frame = sSfdGlob[0x1A8 / 4];
            sftmr_tmrunit[0] = (u32)((s64)(s32)frame >> 32);
            *(volatile u32 *)&sSfdGlob[0x19C / 4];
        }
    }
    return ((u64)sftmr_tmrunit[0] << 32) | sftmr_tmrunit[1];
}

/* SFTMR_InitTsum: initialize a time accumulator */
void SFTMR_InitTsum(SfdTsum *tsum) {
    tsum->sum = 0;
    tsum->min = 0x7FFFFFFFFFFFFFFFLL;
    tsum->max = 0;
    tsum->num = 0;
}

/* SFTMR_AddTsum: add a 64-bit delta to the accumulator and track min/max of deltas */
void SFTMR_AddTsum(SfdTsum *tsum, s64 delta) {
    tsum->sum += delta;

    tsum->min = (delta < tsum->min) ? delta : tsum->min;
    tsum->max = (tsum->max < delta) ? delta : tsum->max;
    tsum->num++;
}

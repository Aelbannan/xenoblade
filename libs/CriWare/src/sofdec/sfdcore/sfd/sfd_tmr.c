// Timer of the SFD library and the time accumulators.
// libs/CriWare/src/sofdec/sfdcore/sfd/sfd_tmr.c

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

u64 UTY_GetTmrUnit(void);
u64 UTY_GetTmr(void);

s64 sftmr_tmrunit; /* counts per second of the timer in use */

/* The hardware timer, else the external clock of the player, else the
 * vsync counter of the library */
u64 SFTMR_GetTmr(SfdHandle* self) {
    if (UTY_IsTmrVoid() == 0) {
        sftmr_tmrunit = UTY_GetTmrUnit();
        return UTY_GetTmr();
    }
    if (self != NULL && self->errorState != 0 && self->tim.extClockFn != NULL) {
        s32 time;
        s32 unit;

        self->tim.extClockFn(self->tim.extClockArg, &time, &unit);
        sftmr_tmrunit = unit;
        return time;
    }
    sftmr_tmrunit = SFLIB_libwork.tim.field_0x0c;
    return SFLIB_libwork.tim.vsyncCnt * SFLIB_libwork.tim.field_0x10;
}

u64 SFTMR_GetTmrUnit(SfdHandle* self) {
    if (sftmr_tmrunit == 0) {
        SFTMR_GetTmr(self);
    }
    return sftmr_tmrunit;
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

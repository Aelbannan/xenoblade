// Pause, standby and speed of a player.
// libs/CriWare/src/sofdec/sfdcore/sfd/sfd_pl2.c

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

/* What a pause request comes down to */
#define SFPL2_RESUME      0
#define SFPL2_PAUSE       1
#define SFPL2_PAUSE_AGAIN 2 /* paused already */

/* Hand the request to the output transport */
static SfdErr sfpl2_PauseTr(SfdHandle* self, s32 op) {
    s32 val;
    s32 err;

    if (self->substatus != 3 && self->substatus != 4) return SFD_ERR_OK;
    SFTIM_Pause(self, op);
    val = op;
    err = SFTRN_CallTrtTrif(self, 7, 8, &val, NULL);
    if (err != 0) return err;
    return SFD_ERR_OK;
}

s32 SFD_Pause(SfdHandle* self, s32 sw) {
    s32 op;
    s32 ret;
    s32 cur;

    if (SFLIB_CheckHn(self) != 0) return SFLIB_SetErr(NULL, 0xFF000142);
    cur = self->pause;
    if (sw == 0) {
        if (cur == 0) return 0;
        op = SFPL2_RESUME;
    } else {
        op = SFPL2_PAUSE_AGAIN;
        if (cur == 0) op = SFPL2_PAUSE;
    }
    self->pause = sw;
    ret = SFPL2_Pause(self, op);
    self->execFlg = 1;
    return ret;
}

/* Requests nest: only the first pause and the last resume take effect */
s32 SFPL2_Pause(SfdHandle* self, s32 op) {
    s32 ret = 0;

    switch (op) {
    case SFPL2_PAUSE_AGAIN:
        if (self->errorState == 4) ret = sfpl2_PauseTr(self, SFPL2_PAUSE_AGAIN);
        break;
    case SFPL2_PAUSE:
        if (self->pauseCnt++ == 0) ret = sfpl2_PauseTr(self, SFPL2_PAUSE);
        break;
    case SFPL2_RESUME:
        if (--self->pauseCnt == 0) ret = sfpl2_PauseTr(self, SFPL2_RESUME);
        break;
    }
    return ret;
}

s32 SFD_Standby(SfdHandle* self) {
    if (SFLIB_CheckHn(self) != 0) return SFLIB_SetErr(NULL, 0xFF000143);
    fn_803CD484(self);
    self->substatus = 3;
    return 0;
}

s32 SFPL2_Standby(SfdHandle* self) {
    fn_803CD484(self);
    self->substatus = 3;
    return 0;
}

s32 SFD_SetSpeedRational(SfdHandle* self, s32 num, s32 den) {
    if (SFLIB_CheckHn(self) != 0) return SFLIB_SetErr(NULL, 0xFF000144);
    SFTIM_SetSpeed(self, num, den);
    SFAOAP_SetSpeed(self, num, den);
    return 0;
}

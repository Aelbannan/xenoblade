// Concatenated playback: end code handling and the time queues.
// libs/CriWare/src/sofdec/sfdcore/sfd/sfd_con.c

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

/* condition words */
#define SFCON_COND_CONCAT  0x31
#define SFCON_COND_SYS_END 0x38 /* 1 = go on after an end code of the system stream */
#define SFCON_COND_VID_END 0x39 /* 1 = the same for the video stream */

s32 SFD_SetConcatPlay(SfdHandle* self) {
    if (SFLIB_CheckHn(self) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000161);
    }
    SFSET_SetCond(self, SFCON_COND_CONCAT, 1);
    return 0;
}

s32 SFCON_IsEndcodeSkip(SfdHandle* self) { return SFSET_GetCond(self, SFCON_COND_CONCAT) ? 1 : 0; }

s32 SFCON_IsSystemEndcodeSkip(SfdHandle* self) {
    if (SFSET_GetCond(self, SFCON_COND_CONCAT) != 0 || SFSET_GetCond(self, SFCON_COND_SYS_END) != 0) return 1;
    return 0;
}

s32 SFCON_IsVideoEndcodeSkip(SfdHandle* self) {
    if (SFSET_GetCond(self, SFCON_COND_CONCAT) != 0 || SFSET_GetCond(self, SFCON_COND_VID_END) != 0) return 1;
    return 0;
}
void SFCON_UpdateConcatTime(SfdHandle* h, s32 delta) {
    s32 cs;
    SfdTim* tim = &h->tim;
    SFLIB_LockCs(&cs);
    s32 idx = tim->concat.idx;
    s32 time = tim->concat.time;
    idx++;
    s32 new_time = time + delta;
    tim->concat.time = new_time;
    tim->concat.timeQueue[idx % 32] = new_time;
    tim->concat.idx = idx;
    SFLIB_UnlockCs(&cs);
}

s32 SFCON_WriteTotSmplQue(SfdHandle* h, s32 lastSmpl, s32 value) {
    s32 cs;
    SfdTim* tim = &h->tim;
    s32 rd;
    s32 wr;
    s32 r;
    SFLIB_LockCs(&cs);
    wr = tim->concat.wr;
    rd = tim->concat.rd;
    /* ring full check: writer has lapped the reader by 32 entries */
    if (tim->concat.wr - tim->concat.rd >= 32) {
        r = 0;
    } else {
        tim->concat.value = value;
        tim->concat.smplQueue[tim->concat.wr % 32] = lastSmpl;
        tim->concat.wr += 1;
        tim->concat.totalSmpl += lastSmpl;
        r = 1;
    }
    SFLIB_UnlockCs(&cs);
    return r;
}

s32 SFCON_ReadTotSmplQue(SfdHandle* h, s32* lastSmpl, s32* value) {
    s32 cs;
    SfdTim* tim = &h->tim;
    s32 rd;
    s32 wr;
    s32 r;
    SFLIB_LockCs(&cs);
    rd = tim->concat.rd;
    wr = tim->concat.wr;
    if (wr - rd <= 0) {
        *lastSmpl = -1;
        r = 0;
    } else {
        *value = tim->concat.value;
        *lastSmpl = tim->concat.smplQueue[tim->concat.rd % 32];
        tim->concat.rd += 1;
        r = 1;
    }
    SFLIB_UnlockCs(&cs);
    return r;
}

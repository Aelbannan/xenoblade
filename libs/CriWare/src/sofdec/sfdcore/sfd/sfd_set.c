// State and condition words of a player.
// libs/CriWare/src/sofdec/sfdcore/sfd/sfd_set.c

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

s32 SFD_GetHnStat(SfdHandle* self) {
    if (SFLIB_CheckHn(self))
        SFLIB_SetErr(NULL, 0xff000111);
    return self->errorState;
}

/* Whether the word can take the value: 5 and 6 switch the sound and the
 * picture on, for which the player must have a decoder */
static s32 sfset_IsCondValid(SfdHandle* self, s32 id, s32 val) {
    if (id == 6 && val == 1 && SFTRN_IsSetup(self, 3) == 0) return 0;
    if (id == 5 && val == 1 && SFTRN_IsSetup(self, 2) == 0) return 0;
    return 1;
}

/* Set the word of every open player and the one new players start with */
static void sfset_SetCondAll(s32 id, s32 val) {
    SfdHandle** p;
    s32 i;
    SfdHandle* hn;

    p = SFLIB_libwork.hn;
    for (i = 0; i < 8; i++, p++) {
        hn = *p;
        if (SFLIB_CheckHn(hn) != 0) continue;
        if (sfset_IsCondValid(hn, id, val)) hn->cond[id] = val;
    }
    SFLIB_libwork.cond[id] = val;
}

s32 SFD_SetCond(SfdHandle* self, s32 id, s32 val) {
    if (self == NULL) {
        sfset_SetCondAll(id, val);
    } else {
        if (SFLIB_CheckHn(self) != 0) return SFLIB_SetErr(NULL, 0xFF000112);
        if (sfset_IsCondValid(self, id, val)) self->cond[id] = val;
        if (sfset_IsCondValid(self, id, val)) self->condBak[id] = val;
    }
    return 0;
}

void SFSET_SetCond(SfdHandle* self, s32 id, s32 val) {
    if (sfset_IsCondValid(self, id, val)) self->cond[id] = val;
}

s32 SFD_GetCond(SfdHandle* self, s32 id, s32* val) {
    if (self == NULL) {
        *val = SFLIB_libwork.cond[id];
    } else {
        if (SFLIB_CheckHn(self) != 0)
            return SFLIB_SetErr(NULL, 0xFF000113);
        *val = self->cond[id];
    }
    return 0;
}

s32 SFSET_GetCond(SfdHandle* self, s32 id) {
    return self->cond[id];
}

void SFD_SetSfdHeaderFn(SfdHandle* self, SfdHeaderFn fn, void* arg) {
    self->hdrCbArg = arg;
    self->hdrCb = fn;
}

s32 SFD_GetSofdecHeader(SfdHandle* self, s32 no, u8** header) {
    u8** hdr;

    if (SFLIB_CheckHn(self) != 0) return SFLIB_SetErr(NULL, 0xFF000117);
    hdr = self->trn[no].hdr;
    if (hdr == NULL) {
        *header = NULL;
    } else {
        *header = *hdr;
    }
    return 0;
}

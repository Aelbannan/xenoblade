// sfd_trn.c - transfer modules of a handle

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

/* Entry point of a transfer module; the arguments depend on the slot of
 * SfdTrIf.  Returns 0 or an error code. */
typedef s32 (*SfdTrFn)(SfdHandle* self, void* arg1, void* arg2, void* arg3); /* name-guess */

static s32 sftrn_BuildAll(SfdHandle* self, const SfdTrIf** trTbl);
static void sftrn_BuildSystem(SfdHandle* self, const SfdTrIf** trTbl);

s32 SFTRN_Init(SfdTrLst* work, SfdTrLst* lst) {
    s32 i;
    s32 ret = 0;

    *work = *lst;

    /* Initialise every module; stop on the first failure. */
    for (i = 0; i < 15; i++) {
        const SfdTrIf* tr = lst->tr[i];
        if (tr == NULL) break;
        ret = ((SfdTrFn)tr->init)(NULL, NULL, NULL, NULL);
        if (ret != 0) break;
    }
    return ret;
}

s32 SFTRN_InitHn(SfdHandle* self, SfdTrn* trn, SfdCreateCfg* cfg, u8* mpvWork) {
    const SfdTrIf** trTbl = cfg->trTbl;
    s32 i;

    for (i = 0; i < 9; i++, trn++) {
        const SfdTrIf* tr;

        trn->hdr = NULL;
        tr = trTbl[i];
        trn->termFlg = 0;
        trn->prepFlg = 0;
        trn->table = tr;
        trn->bufIdx = 8;
        trn->termIdx = 8;
        trn->vidIdx = 8;
        trn->usrIdx = 8;
        trn->field_0x20 = -1;
    }
    if (sftrn_BuildAll(self, trTbl) != 0)
        return SFLIB_SetErr(self, 0xff000302);
    return 0;
}

static s32 sftrn_BuildAll(SfdHandle* self, const SfdTrIf** trTbl) {
    if (trTbl[1] != NULL) {
        self->trn[0].termIdx = 0;
        self->buf[0].inTrn = 0;
        sftrn_BuildSystem(self, trTbl);
    } else if (trTbl[2] != NULL) {
        self->trn[0].termIdx = 1;
        self->buf[1].inTrn = 0;
        self->buf[1].outTrn = 2;
        self->trn[2].bufIdx = 1;
        self->trn[2].termIdx = 3;
        self->buf[3].inTrn = 2;
        if (trTbl[4] != NULL) {
            self->buf[3].outTrn = 4;
            self->trn[4].bufIdx = 3;
            self->trn[4].termIdx = 5;
            self->buf[5].inTrn = 4;
            self->buf[5].outTrn = 6;
            self->trn[6].bufIdx = 5;
        } else {
            self->buf[3].outTrn = 6;
            self->trn[6].bufIdx = 3;
        }
        SFSET_SetCond(self, 6, 0);
        self->condBak[6] = 0;
    } else if (trTbl[3] != NULL) {
        self->trn[0].termIdx = 2;
        self->buf[2].inTrn = 0;
        self->buf[2].outTrn = 3;
        self->trn[3].bufIdx = 2;
        self->trn[3].termIdx = 4;
        self->buf[4].inTrn = 3;
        if (trTbl[5] != NULL) {
            self->buf[4].outTrn = 5;
            self->trn[5].bufIdx = 4;
            self->trn[5].termIdx = 6;
            self->buf[6].inTrn = 5;
            self->buf[6].outTrn = 7;
            self->trn[7].bufIdx = 6;
        } else {
            self->buf[4].outTrn = 7;
            self->trn[7].bufIdx = 4;
        }
        SFSET_SetCond(self, 5, 0);
        self->condBak[5] = 0;
    } else if (trTbl[8] != NULL) {
        self->trn[0].termIdx = 7;
        self->buf[7].inTrn = 0;
        self->buf[7].outTrn = 8;
        self->trn[8].bufIdx = 7;
        SFSET_SetCond(self, 6, 0);
        SFSET_SetCond(self, 5, 0);
        self->condBak[6] = 0;
        self->condBak[5] = 0;
    } else {
        return -1;
    }
    return 0;
}

static void sftrn_BuildSystem(SfdHandle* self, const SfdTrIf** trTbl) {
    self->buf[0].outTrn = 1;
    self->trn[1].bufIdx = 0;
    if (trTbl[2] != NULL) {
        self->trn[1].termIdx = 1;
        self->buf[1].inTrn = 1;
        self->buf[1].outTrn = 2;
        self->trn[2].bufIdx = 1;
        self->trn[2].termIdx = 3;
        self->buf[3].inTrn = 2;
        if (trTbl[4] != NULL) {
            self->buf[3].outTrn = 4;
            self->trn[4].bufIdx = 3;
            self->trn[4].termIdx = 5;
            self->buf[5].inTrn = 4;
            self->buf[5].outTrn = 6;
            self->trn[6].bufIdx = 5;
        } else {
            self->buf[3].outTrn = 6;
            self->trn[6].bufIdx = 3;
        }
    } else {
        SFSET_SetCond(self, 5, 0);
        self->condBak[5] = 0;
    }
    if (trTbl[3] != NULL) {
        self->trn[1].vidIdx = 2;
        self->buf[2].inTrn = 1;
        self->buf[2].outTrn = 3;
        self->trn[3].bufIdx = 2;
        self->trn[3].termIdx = 4;
        self->buf[4].inTrn = 3;
        if (trTbl[5] != NULL) {
            self->buf[4].outTrn = 5;
            self->trn[5].bufIdx = 4;
            self->trn[5].termIdx = 6;
            self->buf[6].inTrn = 5;
            self->buf[6].outTrn = 7;
            self->trn[7].bufIdx = 6;
        } else {
            self->buf[4].outTrn = 7;
            self->trn[7].bufIdx = 4;
        }
    } else {
        SFSET_SetCond(self, 6, 0);
        self->condBak[6] = 0;
    }
    if (trTbl[8] != NULL) {
        self->trn[1].usrIdx = 7;
        self->buf[7].inTrn = 1;
        self->buf[7].outTrn = 8;
        self->trn[8].bufIdx = 7;
    }
}

/* Calls entry point fn of every module the player has */
s32 SFTRN_CallTrSetup(SfdHandle* self, s32 fn) {
    s32 i;
    s32 ret = 0;
    SfdTrn* trn = self->trn;

    for (i = 0; i < 9; i++, trn++) {
        const SfdTrFn* tbl = (const SfdTrFn*)trn->table;
        if (tbl != NULL) {
            ret = tbl[fn](self, 0, 0, 0);
            if (ret != 0) break;
        }
    }
    return ret;
}

/* Calls entry point fn of one module */
s32 SFTRN_CallTrtTrif(SfdHandle* self, s32 trn, s32 fn, void* arg1, void* arg2) {
    const SfdTrFn* tbl = (const SfdTrFn*)self->trn[trn].table;

    if (tbl == NULL) return 0;
    return tbl[fn](self, arg1, arg2, 0);
}

void SFTRN_SetPrepFlg(SfdHandle* self, s32 trn, s32 flg) {
    self->trn[trn].prepFlg = flg;
}

s32 SFTRN_GetPrepFlg(SfdHandle* self, s32 trn) {
    return self->trn[trn].prepFlg;
}

void SFTRN_SetTermFlg(SfdHandle* self, s32 trn, s32 flg) {
    self->trn[trn].termFlg = flg;
}

s32 SFTRN_GetTermFlg(SfdHandle* self, s32 trn) {
    return self->trn[trn].termFlg;
}

s32 SFTRN_IsSetup(SfdHandle* self, s32 trn) {
    return self->trn[trn].table != NULL ? 1 : 0;
}

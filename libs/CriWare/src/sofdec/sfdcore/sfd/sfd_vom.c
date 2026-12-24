// sfd_vom.c - manual video output

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

s32 SFVOM_Init(void) { return 0x0; }

s32 SFVOM_Finish(void) { return 0x0; }


s32 SFVOM_ExecServer(SfdHandle* self) {
    s32 flag;
    if (SFSET_GetCond(self, 5) == 0)
        return 0;
    if (SFTRN_GetTermFlg(self, 6) != 1) {
        if (SFBUF_GetTermFlg(self, self->trn[6].bufIdx) == 1) {
            if (SFSET_GetCond(self, 0xf) == 0) {
                flag = 1;
            } else {
                flag = SFTIM_IsVideoTerm(self) != 0;
            }
            if (flag)
                SFTRN_SetTermFlg(self, 6, 1);
        }
    }
    if (SFTRN_GetPrepFlg(self, 6) != 1) {
        if (SFBUF_GetPrepFlg(self, self->trn[6].bufIdx) == 1) {
            SFTRN_SetPrepFlg(self, 6, 1);
        }
    }
    return 0;
}

s32 SFVOM_Create(void) { return 0x0; }

s32 SFVOM_Destroy(void) { return 0x0; }

s32 SFVOM_RequestStop(void) { return 0x0; }

s32 SFVOM_Start(void) { return 0x0; }

s32 SFVOM_Stop(void) { return 0x0; }

s32 SFVOM_Pause(void) { return 0x0; }

s32 SFVOM_GetWrite(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000701);
}

s32 SFVOM_AddWrite(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000701);
}


s32 SFVOM_GetRead(SfdHandle* self, SfdFrmInfo** info, s32* dispId) {
    s32 ret;

    if (self->errorState != 3 && self->errorState != 4) {
        *info = NULL;
        return 0;
    }
    ret = SFBUF_VfrmGetRead(self, self->trn[6].bufIdx, info, dispId);
    if (ret != 0) return ret;
    return 0;
}

s32 SFVOM_AddRead(SfdHandle* self, SfdFrmInfo* info, s32* dispId) {
    return SFBUF_VfrmAddRead(self, self->trn[6].bufIdx, info, dispId);
}

s32 SFVOM_Seek(void) { return 0x0; }

/* Video output transfer module interface */
const SfdTrIf SFD_tr_vo_manu = {
    SFVOM_Init, SFVOM_Finish, SFVOM_ExecServer, SFVOM_Create,
    SFVOM_Destroy, SFVOM_RequestStop, SFVOM_Start, SFVOM_Stop,
    SFVOM_Pause, SFVOM_GetWrite, SFVOM_AddWrite, SFVOM_GetRead,
    SFVOM_AddRead, SFVOM_Seek, NULL,
};

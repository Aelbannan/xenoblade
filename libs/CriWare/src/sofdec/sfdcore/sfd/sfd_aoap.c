// sfd_aoap.c - audio output transfer module (SFAOAP)

#include <harness_catalog.h>

#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_buf.h"

s32 SFLIB_CheckHn(void* h);
s32 SFLIB_SetErr(void* h, u32 err_code);
u32 SFSET_GetCond(void* self, u32 idx);
s32 SFTRN_CallTrtTrif(void* self, int idx, int funcIdx, int arg4, int arg5);
s32 SFTRN_GetPrepFlg(void* self, u32 idx);
void SFTRN_SetPrepFlg(void* self, u32 idx, u32 val);
s32 SFTRN_GetTermFlg(void* self, u32 idx);
void SFTRN_SetTermFlg(void* self, u32 idx, u32 val);

/* Set the audio-out volume of the AOAP player. */
void SFD_SetOutVol(SfdHandle* self, s32 vol) {
    if (SFLIB_CheckHn(self)) {
        SFLIB_SetErr(NULL, 0xFF0001A3);
        return;
    }
    if (SFSET_GetCond(self, 6)) {
        SfdAoapIf* t = self->trn[7].hdr;
        t->setOutVol(self, vol);
    }
}

/* Return the audio-out volume of the AOAP player. */
s32 SFD_GetOutVol(SfdHandle* self) {
    if (SFLIB_CheckHn(self)) {
        SFLIB_SetErr(NULL, 0xFF0001A4);
        return 0;
    }
    if (SFSET_GetCond(self, 6) == 0) {
        return 0;
    }
    {
        SfdAoapIf* t = self->trn[7].hdr;
        return t->getOutVol(self);
    }
}

/* Set the playback speed of the AOAP player. */
void SFAOAP_SetSpeed(SfdHandle* self, s32 num, s32 den) {
    if (SFSET_GetCond(self, 6)) {
        SfdAoapIf* t = self->trn[7].hdr;
        void (*fn)(SfdHandle* self, s32 num, s32 den) = t->setSpeed;
        if (fn != NULL) {
            fn(self, num, den);
        }
    }
}

int SFAOAP_Init(void) { return 0x0; }

int SFAOAP_Finish(void) { return 0x0; }

/* AOAP server: mirror BUF prep/term flags into the TRN flags. */
int SFAOAP_ExecServer(SfdHandle* self) {
    if (SFSET_GetCond(self, 6) == 0) {
        return 0;
    }
    if (SFTRN_GetPrepFlg(self, 7) != 1 && SFBUF_GetPrepFlg(self, self->trn[7].bufIdx) == 1) {
        SFTRN_SetPrepFlg(self, 7, 1);
    }
    if (SFTRN_GetTermFlg(self, 7) != 1 && SFBUF_GetTermFlg(self, self->trn[7].bufIdx) == 1) {
        SFTRN_SetTermFlg(self, 7, 1);
    }
    return 0;
}

/* Create the AOAP player and hook its implementation object. */
int SFAOAP_Create(SfdHandle* self) {
    if (SFSET_GetCond(self, 6) == 0) {
        return 0;
    }
    self->trn[7].hdr = &self->aoapIf;
    return 0;
}
int SFAOAP_Destroy(void) { return 0x0; }

int SFAOAP_RequestStop(SfdHandle* self) {
    SFSET_GetCond(self, 6);
    return 0;
}

int SFAOAP_Start(SfdHandle* self) {
    if (SFSET_GetCond(self, 6) == 0) {
        return 0;
    }
    {
        s32 result = SFTRN_CallTrtTrif(self, 3, 6, 0, 0);
        s32 ret = 0;
        if (result != 0)
            ret = result;
        return ret;
    }
}

int SFAOAP_Stop(SfdHandle* self) {
    if (SFSET_GetCond(self, 6) == 0) {
        return 0;
    }
    {
        s32 result = SFTRN_CallTrtTrif(self, 3, 7, 0, 0);
        s32 ret = 0;
        if (result != 0)
            ret = result;
        return ret;
    }
}

int SFAOAP_Pause(SfdHandle* self, s32 flag) {
    if (SFSET_GetCond(self, 6) == 0) {
        return 0;
    }
    {
        s32 result = SFTRN_CallTrtTrif(self, 3, 8, flag, 0);
        s32 ret = 0;
        if (result != 0)
            ret = result;
        return ret;
    }
}

s32 SFAOAP_GetWrite(SfdHandle* self) {
    return SFLIB_SetErr(self, 0xff000a01);
}

s32 SFAOAP_AddWrite(SfdHandle* self) {
    return SFLIB_SetErr(self, 0xff000a01);
}

s32 SFAOAP_GetRead(SfdHandle* self) {
    return SFLIB_SetErr(self, 0xff000a01);
}

s32 SFAOAP_AddRead(SfdHandle* self) {
    return SFLIB_SetErr(self, 0xff000a01);
}

int SFAOAP_Seek(void) { return 0x0; }

/* Audio output transfer module interface */
const SfdTrIf SFD_tr_ao_auto_p = {
    SFAOAP_Init, SFAOAP_Finish, SFAOAP_ExecServer, SFAOAP_Create,
    SFAOAP_Destroy, SFAOAP_RequestStop, SFAOAP_Start, SFAOAP_Stop,
    SFAOAP_Pause, SFAOAP_GetWrite, SFAOAP_AddWrite, SFAOAP_GetRead,
    SFAOAP_AddRead, SFAOAP_Seek, NULL,
};

// sfd_uo.c - CriWare Sofdec user-operation (UO) unit
//
// Provides the "user operation" channel of an SofDec movie handle: a small
// table of 16-byte-stride entries (one per stream index) that the buffer
// unit (SFBUF) watches via SFBUF_SetUoch. Most lifecycle entry points are
// no-ops in this build; only SetUsrSj / ExecServer / Create carry logic.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_buf.h"

/* sfd_lib.c */
extern s32 SFLIB_SetErr(SfdHandle* h, u32 err_code);
extern s32 SFLIB_CheckHn(SfdHandle* h);
/* sfd_buf.c */
/* sfd_trn.c */
extern s32 SFTRN_GetTermFlg(SfdHandle* self, s32 ch);
extern s32 SFTRN_GetPrepFlg(SfdHandle* self, s32 ch);
extern void SFTRN_SetTermFlg(SfdHandle* self, s32 ch, s32 val);
extern void SFTRN_SetPrepFlg(SfdHandle* self, s32 ch, s32 val);

/*
 * Register the joint that receives the packets of user stream `ch`; fn is
 * called after each packet.
 */
s32 SFD_SetUsrSj(SfdHandle* self, s32 ch, SJ sj, void (*fn)(SfdHandle* self, s32 ch)) {
    s32 bufIdx;
    SfdUo* uo;

    if (SFLIB_CheckHn(self))
        return SFLIB_SetErr(NULL, 0xFF000191);
    bufIdx = self->trn[8].bufIdx;
    uo = self->trn[8].hdr;
    if (bufIdx == 8)
        return SFLIB_SetErr(self, 0xFF000602);

    uo->uoch[ch].sj = sj;
    uo->uoch[ch].fn = fn;
    uo->uoch[ch].usrFn = NULL;
    uo->uoch[ch].usrArg = NULL;
    SFBUF_SetUoch(self, bufIdx, ch, &uo->uoch[ch]);
    return 0;
}

int SFUO_Init(void) { return 0x0; }

int SFUO_Finish(void) { return 0x0; }

/*
 * Per-frame server callback: mirror the buffer unit's terminate/prepare
 * status (channel 8) into the transport-unit flags once both sides agree.
 */
s32 SFUO_ExecServer(SfdHandle* self) {
    if (SFTRN_GetTermFlg(self, 8) != 1 && SFBUF_GetTermFlg(self, self->trn[8].bufIdx) == 1) {
        SFTRN_SetTermFlg(self, 8, 1);
    }
    if (SFTRN_GetPrepFlg(self, 8) != 1 && SFBUF_GetPrepFlg(self, self->trn[8].bufIdx) == 1) {
        SFTRN_SetPrepFlg(self, 8, 1);
    }
    return 0;
}

/* Clears the channels and registers them with the buffer slot. */
s32 SFUO_Create(SfdHandle* self) {
    s32 i;
    SfdUo* uo = &self->uo;
    SfdUoch* uoch = uo->uoch;
    s32 bufIdx;

    self->trn[8].hdr = uo;
    bufIdx = self->trn[8].bufIdx;
    uo->field_0x00 = 0;
    for (i = 0; i < 3; i++, uoch++) {
        uo->uoch[i].sj = NULL;
        uo->uoch[i].fn = NULL;
        uo->uoch[i].usrFn = NULL;
        uo->uoch[i].usrArg = NULL;
        SFBUF_SetUoch(self, bufIdx, i, uoch);
    }
    return 0;
}

int SFUO_Destroy(void) { return 0x0; }

int SFUO_RequestStop(void) { return 0x0; }

int SFUO_Start(void) { return 0x0; }

int SFUO_Stop(void) { return 0x0; }

int SFUO_Pause(void) { return 0x0; }

/* Read/write accessors are unsupported on this unit's channel type. */
s32 SFUO_GetWrite(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000601);
}

s32 SFUO_AddWrite(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000601);
}

s32 SFUO_GetRead(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000601);
}

s32 SFUO_AddRead(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000601);
}

int SFUO_Seek(void) { return 0x0; }

/* SFD transport interface table for the UO channel. */
__attribute__((aligned(8))) const void* const SFD_tr_uo[16] = {
    (void*)SFUO_Init,
    (void*)SFUO_Finish,
    (void*)SFUO_ExecServer,
    (void*)SFUO_Create,
    (void*)SFUO_Destroy,
    (void*)SFUO_RequestStop,
    (void*)SFUO_Start,
    (void*)SFUO_Stop,
    (void*)SFUO_Pause,
    (void*)SFUO_GetWrite,
    (void*)SFUO_AddWrite,
    (void*)SFUO_GetRead,
    (void*)SFUO_AddRead,
    (void*)SFUO_Seek,
    0,
    0,
};


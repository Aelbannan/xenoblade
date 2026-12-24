// sfd_mem.c - Sofdec memory-input transfer module

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"

s32 SFMEM_Init(void) { return 0x0; }

s32 SFMEM_Finish(void) { return 0x0; }

s32 SFMEM_ExecServer(SfdHandle* p) {
    SFBUF_SetPrepFlg(p, p->trn[0].termIdx, 1);
    return 0;
}

s32 SFMEM_Create(void) { return 0x0; }

s32 SFMEM_Destroy(void) { return 0x0; }

s32 SFMEM_RequestStop(void) { return 0x0; }

s32 SFMEM_Start(void) { return 0x0; }

s32 SFMEM_Stop(void) { return 0x0; }

s32 SFMEM_Pause(void) { return 0x0; }

s32 SFMEM_GetWrite(SfdHandle* self, SfdRingInf* inf) {
    return SFBUF_RingGetWrite(self, self->trn[0].termIdx, inf);
}

s32 SFMEM_AddWrite(SfdHandle* self, s32* size, s32* arg) {
    return SFBUF_RingAddWrite(self, self->trn[0].termIdx, *size, *arg);
}

s32 SFMEM_GetRead(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000501);
}

s32 SFMEM_AddRead(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000501);
}

s32 SFMEM_Seek(void) { return 0x0; }

/* JP map: SFD_tr_in_mem (memory-input transfer module interface) */
const SfdTrIf SFD_tr_in_mem = {
    SFMEM_Init, SFMEM_Finish, SFMEM_ExecServer, SFMEM_Create,
    SFMEM_Destroy, SFMEM_RequestStop, SFMEM_Start, SFMEM_Stop,
    SFMEM_Pause, SFMEM_GetWrite, SFMEM_AddWrite, SFMEM_GetRead,
    SFMEM_AddRead, SFMEM_Seek, NULL,
};

// code_803A3AE4.c - the memory of the players

#include <types.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"

/* Frees every block of the player, the newest first */
void MWSFD_FreeAll(MWSFDPLY* self) { /* name-guess */
    s32 i;

    for (i = 0; i < 32; i++) {
        u8** adr = &self->mallocAdr[31 - i];

        if (*adr != NULL) {
            if (self->heapTop != NULL) {
                MWSFCRE_FreeWork(self, *adr);
            } else {
                MWSFCRE_FreeUsr(*adr);
            }
            self->mallocNum--;
            *adr = NULL;
        }
    }
}

u8* MWSFD_Malloc(MWSFDPLY* self, s32 size) {
    u8* adr;

    if (size < 0) {
        return NULL;
    }
    if (self->mallocNum >= 32) {
        MWSFSVM_Error("E2053001 MWSFD_Malloc: cnt over.");
        return NULL;
    }
    if (self->heapTop != NULL) {
        adr = MWSFCRE_MallocWork(self, size);
    } else {
        adr = MWSFCRE_MallocUsr(size);
    }
    if (adr == NULL) {
        MWSFSVM_Error("E2053001 MWSFD_Malloc: cnt over.");
        return NULL;
    }
    self->mallocAdr[self->mallocNum] = adr;
    self->mallocNum++;
    return adr;
}

void MWSFD_InitMallocNum(MWSFDPLY* self) { /* name-guess */ self->mallocNum = 0; }

s32 MWSFD_GetMallocNum(MWSFDPLY* self) { /* name-guess */ return self->mallocNum; }

s32 MWSFD_IsSupportH264(void) { /* name-guess */ return 0; }

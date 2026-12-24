// code_803A3AE4.c - the memory of the players

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"

extern void MWSFSVM_Error(const char* message, ...);

/* Frees every block of the player, the newest first */
void criware_803A3A48(MWSFDPLY* self) {
    s32 i;

    for (i = 0; i < 32; i++) {
        u8** adr = &self->mallocAdr[31 - i];

        if (*adr != NULL) {
            if (self->heapTop != NULL) {
                criware_803A0C1C(self, *adr);
            } else {
                criware_803A0C20(*adr);
            }
            self->mallocNum--;
            *adr = NULL;
        }
    }
}

u8* criware_803A3AE4(MWSFDPLY* self, s32 size) {
    u8* adr;

    if (size < 0) {
        return NULL;
    }
    if (self->mallocNum >= 32) {
        MWSFSVM_Error("E2053001 MWSFD_Malloc: cnt over.");
        return NULL;
    }
    if (self->heapTop != NULL) {
        adr = criware_803A0BA8(self, size);
    } else {
        adr = criware_803A0BDC(size);
    }
    if (adr == NULL) {
        MWSFSVM_Error("E2053001 MWSFD_Malloc: cnt over.");
        return NULL;
    }
    self->mallocAdr[self->mallocNum] = adr;
    self->mallocNum++;
    return adr;
}

void criware_803A3B98(MWSFDPLY* self) { self->mallocNum = 0; }

s32 fn_803A7320(MWSFDPLY* self) { return self->mallocNum; }

int fn_803A7328(void) { return 0; }

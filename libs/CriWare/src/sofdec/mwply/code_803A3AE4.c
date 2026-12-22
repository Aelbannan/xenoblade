// code_803A3AE4.c - transfer module tables and creation parameters of the
// decoder per stream format, and the memory of the players

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"

const char lbl_eu_8051BF28[] = "E2053001 MWSFD_Malloc: cnt over.";

extern const SfdTrIf SFD_tr_in_mem;
extern const SfdTrIf SFD_tr_sd_mps;
extern const SfdTrIf SFD_tr_vd_mpv;
extern const SfdTrIf SFD_tr_ad_adxt;
extern const SfdTrIf SFD_tr_vo_manu;
extern const SfdTrIf SFD_tr_ao_auto_p;
extern const void* const SFD_tr_uo[16];

const void * const sSfdTrTblMode1[9] __attribute__((aligned(8))) = {
    &SFD_tr_in_mem,
    &SFD_tr_sd_mps,
    &SFD_tr_vd_mpv,
    &SFD_tr_ad_adxt,
    0,0,
    &SFD_tr_vo_manu,
    &SFD_tr_ao_auto_p,
    SFD_tr_uo
};

__attribute__((aligned(4))) const void * const sSfdTrTblMode2[9] = {
    &SFD_tr_in_mem,
    0,
    &SFD_tr_vd_mpv,
    0,0,0,
    &SFD_tr_vo_manu,
    0,0
};

__attribute__((aligned(4))) const void * const sSfdTrTblMode3[10] = {
    &SFD_tr_in_mem,
    &SFD_tr_sd_mps,
    &SFD_tr_vd_mpv,
    0,0,0,
    &SFD_tr_vo_manu,
    0,
    SFD_tr_uo,
    0
};

SfdCreateCfg sSfdCondTblMode1 = {
    sSfdTrTblMode1, NULL,
    { 0x10000, 0x50800, 0x12000, 0, 0, 0, 0, 0 },
    0, 0x800, 3, 0, 0, 0, 3, NULL, 0, 0,
};

SfdCreateCfg sSfdCondTblMode2 = {
    sSfdTrTblMode2, NULL,
    { 0x10000, 0x50800, 0x12000, 0, 0, 0, 0, 0 },
    0, 0x800, 3, 0, 0, 0, 3, NULL, 0, 0,
};

SfdCreateCfg sSfdCondTblMode3 = {
    sSfdTrTblMode3, NULL,
    { 0x10000, 0x50800, 0x12000, 0, 0, 0, 0, 0 },
    0, 0x800, 3, 0, 0, 0, 3, NULL, 0, 0,
};

SfdMpvPara sMpvInfo = {
    192, 240, 352, 480, 0, 352, 480, 4, 0,
};

SfdAdxtPara sAdxtConfig = {
    0x5dcc, 0x120, NULL, 2, 48000, 0xc1c0, NULL,
};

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
        MWSFSVM_Error(lbl_eu_8051BF28);
        return NULL;
    }
    if (self->heapTop != NULL) {
        adr = criware_803A0BA8(self, size);
    } else {
        adr = criware_803A0BDC(size);
    }
    if (adr == NULL) {
        MWSFSVM_Error(lbl_eu_8051BF28);
        return NULL;
    }
    self->mallocAdr[self->mallocNum] = adr;
    self->mallocNum++;
    return adr;
}

void criware_803A3B98(MWSFDPLY* self) { self->mallocNum = 0; }

s32 fn_803A7320(MWSFDPLY* self) { return self->mallocNum; }

int fn_803A7328(void) { return 0; }

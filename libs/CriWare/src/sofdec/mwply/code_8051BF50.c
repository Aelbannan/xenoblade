// code_8051BF50.c - transfer module tables and creation parameters of the
// decoder per stream format (file without functions; only mwsfdcre.c reads it)

#include <types.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"

const SfdTrIf* const sSfdTrTblMode1[9] = {
    &SFD_tr_in_mem,
    &SFD_tr_sd_mps,
    &SFD_tr_vd_mpv,
    &SFD_tr_ad_adxt,
    NULL, NULL,
    &SFD_tr_vo_manu,
    &SFD_tr_ao_auto_p,
    &SFD_tr_uo
};

const SfdTrIf* const sSfdTrTblMode2[9] = {
    &SFD_tr_in_mem,
    NULL,
    &SFD_tr_vd_mpv,
    NULL, NULL, NULL,
    &SFD_tr_vo_manu,
    NULL, NULL
};

const SfdTrIf* const sSfdTrTblMode3[10] = {
    &SFD_tr_in_mem,
    &SFD_tr_sd_mps,
    &SFD_tr_vd_mpv,
    NULL, NULL, NULL,
    &SFD_tr_vo_manu,
    NULL,
    &SFD_tr_uo,
    NULL
};

SfdCreateCfg sSfdCondTblMode1 = {
    (const SfdTrIf**)sSfdTrTblMode1, NULL,
    { 0x10000, 0x50800, 0x12000, 0, 0, 0, 0, 0 },
    0, 0x800, 3, 0, 0, 0, 3, NULL, 0, 0,
};

SfdCreateCfg sSfdCondTblMode2 = {
    (const SfdTrIf**)sSfdTrTblMode2, NULL,
    { 0x10000, 0x50800, 0x12000, 0, 0, 0, 0, 0 },
    0, 0x800, 3, 0, 0, 0, 3, NULL, 0, 0,
};

SfdCreateCfg sSfdCondTblMode3 = {
    (const SfdTrIf**)sSfdTrTblMode3, NULL,
    { 0x10000, 0x50800, 0x12000, 0, 0, 0, 0, 0 },
    0, 0x800, 3, 0, 0, 0, 3, NULL, 0, 0,
};

SfdMpvPara sMpvInfo = {
    192, 240, 352, 480, 0, 352, 480, 4, 0,
};

SfdAdxtPara sAdxtConfig = {
    0x5dcc, 0x120, NULL, 2, 48000, 0xc1c0, NULL,
};

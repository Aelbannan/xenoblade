// Tables shared by the AHX coders.
// libs/CriWare/src/adx/ahx/ahx_cmn.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/ahx/ahx_dcd.h"

static ATblEntry* ahxdcd_atbl;

void AHXDCD_SetupAtbl(ATblEntry* tbl, s32 size) { ahxdcd_atbl = tbl; }

/* Returns the number of levels the table covers. */
s32 AHXCMN_SetAlcInfTbl(s32 no, ATblEntry** atbl) {
    *atbl = ahxdcd_atbl;
    return 30;
}

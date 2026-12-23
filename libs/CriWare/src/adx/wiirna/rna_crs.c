#include <harness_catalog.h>
#include "libs/CriWare/src/adx/sj/sj_crs.h"
#include "libs/CriWare/src/adx/wiirna/rna_crs.h"

void GCRNA_LockCs(void) { SJCRS_Lock(); }

void GCRNA_UnlockCs(void) { SJCRS_Unlock(); }

// Link stream controller: critical sections.
// libs/CriWare/src/adx/lsc/lsc_crs.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/lsc/lsc.h"
#include "libs/CriWare/src/adx/svm/svm.h"

/* svm.c */

void LSC_Enter(void) {}

void LSC_Leave(void) {}

void LSC_LockCrs(s32* crs) { SVM_Lock(); }

void LSC_UnlockCrs(s32* crs) { SVM_Unlock(); }

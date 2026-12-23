// ADXRNA: sound output of the ADXT library, done by AXRNA on this platform.
// libs/CriWare/src/adx/adxt/srcwii/adx_rnawii.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_rna.h"
#include "libs/CriWare/src/adx/wiirna/ax_rna.h"

void ADXRNA_Init(void) { AXRNA_Init(); }

void ADXRNA_Finish(void) { AXRNA_Finish(); }

void ADXRNA_EntryErrFunc(void (*func)(void* obj, const char* msg), void* obj) { AXRNA_EntryErrFunc(func, obj); }

ADXRNA* ADXRNA_Create(SJ* sj, s32 maxChan, u8* work) { return AXRNA_Create(sj, maxChan, work); }

void ADXRNA_Destroy(ADXRNA* rna) {
    AXRNA_SetPlaySw(rna, 0);
    AXRNA_SetTransSw(rna, 0);
    AXRNA_Destroy(rna);
}

void ADXRNA_SetTransSw(ADXRNA* rna, s32 sw) { AXRNA_SetTransSw(rna, sw); }

void ADXRNA_SetPlaySw(ADXRNA* rna, s32 sw) { AXRNA_SetPlaySw(rna, sw); }

s32 ADXRNA_GetNumData(ADXRNA* rna) { return AXRNA_GetNumData(rna); }

s32 ADXRNA_GetNumRoom(ADXRNA* rna) { return AXRNA_GetNumRoom(rna); }

void ADXRNA_ExecServer(void) { AXRNA_ExecServer(); }

void ADXRNA_SetNumChan(ADXRNA* rna, s32 nch) { AXRNA_SetNumChan(rna, nch); }

void ADXRNA_SetSfreq(ADXRNA* rna, s32 sfreq) { AXRNA_SetSfreq(rna, sfreq); }

void ADXRNA_SetOutVol(ADXRNA* rna, s32 vol) { AXRNA_SetOutVol(rna, vol); }

void ADXRNA_SetOutPan(ADXRNA* rna, s32 ch, s32 pan) { AXRNA_SetOutPan(rna, ch, pan); }

void ADXRNA_SetBitPerSmpl(ADXRNA* rna, s32 bps) { AXRNA_SetBitPerSmpl(rna, bps); }

s32 ADXRNA_DiscardData(ADXRNA* rna, s32 nsmpl) { return AXRNA_DiscardData(rna, nsmpl); }

void ADXRNA_SetTotalNumSmpl(ADXRNA* rna, s32 nsmpl) {}

s32 ADXRNA_SetStmHdInfo(ADXRNA* rna, u8* info) {
    AXRNA_SetStmHdInfo(rna, info);
    return 0;
}

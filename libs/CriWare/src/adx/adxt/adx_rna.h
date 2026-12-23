#ifndef CRIWARE_ADX_RNA_H
#define CRIWARE_ADX_RNA_H

#include "libs/CriWare/src/adx/sj/sj.h"

/* Sound output of the ADXT library; on this platform a thin layer over AXRNA */
typedef struct AXRNA_OBJ ADXRNA;

void ADXRNA_Init(void);
void ADXRNA_Finish(void);
void ADXRNA_EntryErrFunc(void (*func)(void* obj, const char* msg), void* obj);
ADXRNA* ADXRNA_Create(SJ* sj, s32 maxChan, u8* work);
void ADXRNA_Destroy(ADXRNA* rna);
void ADXRNA_SetTransSw(ADXRNA* rna, s32 sw);
void ADXRNA_SetPlaySw(ADXRNA* rna, s32 sw);
s32 ADXRNA_GetNumData(ADXRNA* rna);
s32 ADXRNA_GetNumRoom(ADXRNA* rna);
void ADXRNA_ExecServer(void);
void ADXRNA_SetNumChan(ADXRNA* rna, s32 nch);
void ADXRNA_SetSfreq(ADXRNA* rna, s32 sfreq);
void ADXRNA_SetOutVol(ADXRNA* rna, s32 vol);
void ADXRNA_SetOutPan(ADXRNA* rna, s32 ch, s32 pan);
void ADXRNA_SetBitPerSmpl(ADXRNA* rna, s32 bps);
s32 ADXRNA_DiscardData(ADXRNA* rna, s32 nsmpl);
void ADXRNA_SetTotalNumSmpl(ADXRNA* rna, s32 nsmpl);
s32 ADXRNA_SetStmHdInfo(ADXRNA* rna, u8* info);

#endif

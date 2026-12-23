#ifndef CRIWARE_AX_RNA_H
#define CRIWARE_AX_RNA_H

#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/adx/wiirna/rna_err.h"

/* AXRNA: sound output of the CRI libraries on the AX voices of the console */
typedef struct AXRNA_OBJ AXRNA_OBJ;

void AXRNA_Init(void);
void AXRNA_Finish(void);
void AXRNA_EntryErrFunc(RnaErrFunc func, void* obj);
AXRNA_OBJ* AXRNA_Create(SJ* sj, s32 maxnch, u8* work);
void AXRNA_Destroy(AXRNA_OBJ* rna);
void AXRNA_SetTransSw(AXRNA_OBJ* rna, s32 sw);
void AXRNA_SetPlaySw(AXRNA_OBJ* rna, s32 sw);
s32 AXRNA_GetNumData(AXRNA_OBJ* rna);
s32 AXRNA_GetNumRoom(AXRNA_OBJ* rna);
void AXRNA_ExecServer(void);
void AXRNA_SetNumChan(AXRNA_OBJ* rna, s32 nch);
void AXRNA_SetSfreq(AXRNA_OBJ* rna, s32 sfreq);
void AXRNA_SetOutVol(AXRNA_OBJ* rna, s32 vol);
void AXRNA_SetOutPan(AXRNA_OBJ* rna, s32 ch, s32 pan);
void AXRNA_SetBitPerSmpl(AXRNA_OBJ* rna, s32 bps);
s32 AXRNA_SetStmHdInfo(AXRNA_OBJ* rna, u8* info);
s32 AXRNA_DiscardData(AXRNA_OBJ* rna, s32 nsmpl);

#endif

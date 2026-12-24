// CriWare Sofdec MPEG video decoder: place of the MPEG-2 decoder (mpv_m2v.c).
// This build has none: the functions do nothing or return an error.

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

void MPVM2V_Init(void) {}

void MPVM2V_Finish(void) {}

void* MPVM2V_Create(MpvHn* hn) { return NULL; }

void MPVM2V_Destroy(MpvHn* hn) {}

void MPVM2V_SetCond(MpvHn* hn) {}

void MPVM2V_SetMbCb(MpvHn* hn, s32 num, void (*func)(void* obj), void* obj) {}

s32 MPVM2V_DecodePicAtr(MpvHn* hn, SJ sj) { return -1; }

s32 MPVM2V_DecodeFrm(MpvHn* hn, SJ sj, SfdMpvFrmPara* para) { return -1; }

s32 MPVM2V_RequestStop(MpvHn* hn) {} /* returns nothing useful */

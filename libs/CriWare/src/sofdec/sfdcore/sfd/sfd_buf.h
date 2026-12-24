#pragma once

#include <types.h>

#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

/* Buffer slots of a player (sfd_buf.c) */
void SFBUF_Init(void* work);
s32 SFBUF_InitHn(SfdHandle* hn, SfdBuf* base, SfdCreateCfg* cfg);
void SFBUF_DestroySj(SfdHandle* self);
s32 SFBUF_SetSupplySj(SfdHandle* self, SfdSupplySj* sup);
void SFBUF_SetUoch(SfdHandle* self, s32 idx, s32 sub_idx, SfdUoch* src);
void SFBUF_GetUoch(SfdHandle* self, s32 idx, s32 sub_idx, SfdUoch* dst);
s32 SFBUF_RingGetWrite(SfdHandle* self, s32 idx, SfdRingInf* inf);
s32 SFBUF_RingGetRead(SfdHandle* self, s32 idx, SfdRingInf* inf);
s32 SFBUF_RingAddWrite(SfdHandle* self, s32 idx, s32 size, s32 arg3);
s32 SFBUF_RingAddRead(SfdHandle* self, s32 idx, s32 size);
void SFBUF_RingGetDlm(SfdHandle* self, s32 idx, u8** dlm, u8** end);
void SFBUF_RingSetDlm(SfdHandle* self, s32 idx, u8* dlm, u8* end);
s32 SFBUF_GetRingBufSiz(SfdHandle* self, s32 idx);
s32 SFBUF_GetRTot(SfdHandle* self, s32 idx);
s32 SFBUF_GetWTot(SfdHandle* self, s32 idx);
s32 SFBUF_RingGetSj(SfdHandle* self, s32 idx, SJ* out);
void SFBUF_AddRtotSj(SfdHandle* self, s32 idx, s32 addend);
s32 SFBUF_VfrmGetRead(SfdHandle* self, s32 idx, SfdFrmInfo** info, s32* dispId);
s32 SFBUF_VfrmAddRead(SfdHandle* self, s32 idx, SfdFrmInfo* info, s32* dispId);
void SFBUF_SetPrepFlg(SfdHandle* self, s32 idx, u32 val);
s32 SFBUF_GetPrepFlg(SfdHandle* self, s32 idx);
void SFBUF_SetTermFlg(SfdHandle* self, s32 idx, u32 val);
s32 SFBUF_GetTermFlg(SfdHandle* self, s32 idx);
s32 SFBUF_RingGetDataSiz(SfdHandle* self, s32 idx);
void SFBUF_GetFlowCnt(SJ sj, u32* readCnt, u32* writeCnt);
u64 SFBUF_UpdateFlowCnt(u32 hi, u32 lo, u32 x);

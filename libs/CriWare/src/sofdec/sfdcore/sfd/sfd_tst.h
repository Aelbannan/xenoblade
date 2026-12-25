#pragma once

#include <types.h>

#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

/* Time adjustment between the audio clock and the host clock (sfd_tst.c) */
void SFTST_Create(SfdTst* tst);
void SFTST_SetTstFlg(SfdTst* tst, u32 flg);
void SFTST_SetTolerance(SfdTst* tst, SfdTime64* val);
void SFTST_SetExcessErr(SfdTst* tst, SfdTime64* val);
void SFTST_SetAdjStart(SfdTst* tst, SfdTime64* val);
void SFTST_SetAdjPoff(SfdTst* tst, SfdTime64* val);
void SFTST_SetMovaveRange(SfdTst* tst, s32 range);
void SFTST_Pause(SfdTst* tst, u32 sw);
void SFTST_SetAdjFlg(SfdTst* tst, u32 flg);
void SFTST_GoNextFrame(SfdTst* tst, SfdTime64* frame);
void SFTST_SetSpeed(SfdTst* tst, u32 num, u32 den);
void SFTST_Calc(SfdTst* tst, SfdTime64* mt, SfdTime64* ht, SfdTime64* ot);

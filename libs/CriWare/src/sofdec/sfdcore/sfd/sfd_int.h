#ifndef CRIWARE_SFD_INT_H
#define CRIWARE_SFD_INT_H

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_buf.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_err.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_pts.h"

/* Functions and work areas the units of the SFD library share.  Functions
 * returning s32 without a comment return 0 or an error code. */

/* sfd_lib.c */
extern SfdErrInf sfd_lib_ctx_table;
extern SfdTraceCtx* gpSfdCoreTraceCb;
extern SfdSys SFLIB_libwork;
void fn_803C34DC(SfdErrInf* inf);
s32 SFLIB_SetErr(SfdHandle* self, s32 err);
s32 fn_803C34F8(SfdHandle* self, s32 err); /* only calls SFLIB_SetErr() */
s32 SFLIB_CheckHn(SfdHandle* self); /* 0 = open player */
void SFLIB_LockCs(s32* cs);
void SFLIB_UnlockCs(s32* cs);
extern SfdTrcRec sTraceSfdInit;
extern SfdTrcRec sTraceSfdCreate;
extern SfdTrcRec sTraceSfdDestroy;
extern SfdTrcRec sTraceSfdStart;
extern SfdTrcRec sTraceSfdStop;
extern SfdTrcRec sTraceSfdRequestStop;
extern SfdTrcRec sTraceSfdTermSupply;
extern SfdTrcRec sTraceSfdGetFrm;
extern SfdTrcRec sTraceSfdRelFrm;
extern SfdTrcRec sTraceSfdExecOne;
extern SfdTrcRec sTraceSflibSetErr;
extern SfdTrcRec sTraceSfmpsExecServer;
extern SfdTrcRecIn sTraceAdjustPrepEnd;

/* sfd_ply.c */
extern const s32 SFPLY_cond_dfl[];
extern s32 (*SFPLY_SetPtsInfo)(SfdPtsBlk* blk, SfdPtsInf* inf);
void SFPLY_Init(void);
s32 SFPLY_GetResetFlg(void);
void SFPLY_AddDecPic(SfdHandle* self, s32 num, void* pic);
void SFPLY_AddSkipPic(SfdHandle* self, s32 num, void* pic);
s32 fn_803CD484(SfdHandle* self);

/* sfd_pl2.c */
s32 SFPL2_Pause(SfdHandle* self, s32 op);
s32 SFPL2_Standby(SfdHandle* self);
s32 SFD_SetSpeedRational(SfdHandle* self, s32 num, s32 den);

/* sfd_set.c */
s32 SFSET_GetCond(SfdHandle* self, s32 id);
void SFSET_SetCond(SfdHandle* self, s32 id, s32 val);

/* sfd_trn.c */
s32 SFTRN_Init(SfdTrLst* work, SfdTrLst* lst);
void SFTRN_InitHn(SfdHandle* self, SfdTrn* trn, SfdCreateCfg* cfg, u8* mpvWork);
s32 SFTRN_CallTrSetup(SfdHandle* self, s32 fn);
s32 SFTRN_CallTrtTrif(SfdHandle* self, s32 trn, s32 fn, void* arg1, void* arg2);
s32 SFTRN_GetPrepFlg(SfdHandle* self, s32 trn);
s32 SFTRN_GetTermFlg(SfdHandle* self, s32 trn);
void SFTRN_SetTermFlg(SfdHandle* self, s32 trn, s32 flg);
s32 SFTRN_IsSetup(SfdHandle* self, s32 trn);

/* sfd_tim.c, sfd_tmr.c */
void SFTIM_Init(SfdTimCtx* tim, s32 vsyncRate);
void SFTIM_InitHn(SfdHandle* self, SfdTim* tim);
void SFTIM_VbIn(void);
s32 SFTIM_GetTime(SfdHandle* self, s32* time, s32* unit);
s32 SFTIM_GetTimeSub(SfdHandle* self, s32* time, s32* unit);
s32 SFTIM_IsStagnant(SfdHandle* self);
void SFTIM_Pause(SfdHandle* self, s32 op);
void SFTIM_SetSpeed(SfdHandle* self, s32 num, s32 den);
u64 SFTMR_GetTmr(SfdHandle* self);
u64 SFTMR_GetTmrUnit(SfdHandle* self);
void SFTMR_InitTsum(SfdTsum* tsum);
void SFTMR_AddTsum(SfdTsum* tsum, s64 delta);
s32 SFD_SetUsrTimeFn(SfdHandle* self, SfdUsrTimeFn fn, void* arg);
s32 SFD_SetExtClockFn(SfdHandle* self, SfdExtClockFn fn, s32 wrap, void* arg);
s32 SFD_SetUsrIsSkipFn(SfdHandle* self, void* fn);
void SFD_SetLimitTime(SfdHandle* self, s32 time);
void SFD_GetLimitTime(SfdHandle* self, s32* time);

/* sfd_see.c, sfd_seeki.c */
void SFSEE_InitHn(SfdSee* see);
void SFSEE_ExecServer(SfdHandle* self);
void SFSEE_FixAvPlay(SfdHandle* self, s32 aplay, s32 vplay);
void SFSEEKI_InitHn(SfdSeeki* seeki);
s32 SFD_EntrySeek(SfdHandle* self, SfdAvp* avplay);
s32 SFD_SetByteRate(SfdHandle* self, s32 rate);
s32 SFD_SetFileSize(SfdHandle* self, s32 size);
s32 SFD_SetTotTime(SfdHandle* self, s32 time, s32 unit);
s32 SFD_SetSeekPos(SfdHandle* self, s32 pos);

/* sfd_hds.c */
void SFHDS_Init(void);
void SFHDS_InitFhd(SfdFhd* fhd);
void SFHDS_FinishFhd(SfdFhd* fhd);
s32 SFHDS_SetHdr(SfdHandle* self, s32 type, u8* buf, s32 size, s32* flag);
void SFHDS_ReprocessHdr(SfdHandle* self);

/* sfd_con.c */
s32 SFCON_IsEndcodeSkip(SfdHandle* self);
s32 SFCON_IsSystemEndcodeSkip(SfdHandle* self);
s32 SFCON_IsVideoEndcodeSkip(SfdHandle* self);

/* sfd_mpv.c, sfd_mps.c, sfd_aoap.c, sfd_mem.c */
void SFD_SetMbCb(SfdHandle* self, void* fn, u32 enable, u32 arg);
s32 SFMPV_SaveCond(SfdHandle* self, s32* buf, s32 size);
void SFMPV_RestoreCond(SfdHandle* self, s32* buf, s32 num);
void SFAOAP_SetSpeed(SfdHandle* self, s32 num, s32 den);
s32 fn_803C1CAC(SfdHandle* self); /* 0 = nothing to do yet */
void criware_803C1570(SfdHandle* self, void (*fn)(void* arg, u8* adr, s32 size), void* arg);
void criware_803BFD20(void);

/* uty, mem */
s32 UTY_CmpTime(s32 time1, s32 unit1, s32 time2, s32 unit2);
s32 UTY_MulDiv(s32 a, s32 b, s32 c);
s32 UTY_IsTmrVoid(void);
void UTY_InitTmr(s32 enable);
void UTY_MemsetDword(void* dst, u32 val, u32 num);
void MEM_Copy(void* dst, const void* src, u32 size);

#endif

#ifndef CRIWARE_SFD_INT_H
#define CRIWARE_SFD_INT_H

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_buf.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_err.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_pts.h"
#include "libs/CriWare/src/sofdec/sfdcore/uty/uty.h"

/* Fills in the information about a frame that is handed out */
typedef void (*SfdSetFrmInfFn)(SfdHandle* self, SfdFrame* frm, SfdFrmInfo* info); /* name-guess */

/* Functions and work areas the units of the SFD library share.  Functions
 * returning s32 without a comment return 0 or an error code. */

/* sfd_lib.c */
extern SfdErrInf sfd_lib_ctx_table;
extern SfdTraceCtx* gpSfdCoreTraceCb;
extern SfdSys SFLIB_libwork;
void SFLIB_InitErrInf(SfdErrInf* inf);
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
extern SfdTrcRec sTraceSfmpvExecServer;
extern SfdTrcRec sTraceSfadxtExecServer;
extern SfdTrcRec sTraceDecodePicAtr;
extern SfdTrcRec sTraceDecodeFrm;
extern SfdTrcRecIn sTraceDecodePicAtrRet;
extern SfdTrcRecIn sTraceAdjustPrepEnd;
extern SfdTrcRecIn sTraceSfdIsSkip;
extern SfdTrcRecIn sTraceSfdWaitSupply;
extern SfdTrcRecIn sTraceSfdWaitRelFrm;
extern SfdTrcRecIn sTraceSfmpvConcatSub;
extern SfdTrcRecIn sSfdTimTraceData;

/* sfd_ply.c */
extern const s32 SFPLY_cond_dfl[];
extern s32 (*SFPLY_SetPtsInfo)(SfdPtsBlk* blk, SfdPtsInf* inf);
void SFPLY_Init(void);
s32 SFPLY_GetResetFlg(void);
void SFPLY_AddDecPic(SfdHandle* self, s32 num, s32 type);
void SFPLY_AddSkipPic(SfdHandle* self, s32 num, s32 type);
s32 SFPLY_StartVideo(SfdHandle* self);

/* sfd_pl2.c */
s32 SFPL2_Pause(SfdHandle* self, s32 op);
s32 SFPL2_Standby(SfdHandle* self);
s32 SFD_SetSpeedRational(SfdHandle* self, s32 num, s32 den);

/* sfd_set.c */
s32 SFSET_GetCond(SfdHandle* self, s32 id);
void SFSET_SetCond(SfdHandle* self, s32 id, s32 val);

/* sfd_trn.c */
s32 SFTRN_Init(SfdTrLst* work, SfdTrLst* lst);
s32 SFTRN_InitHn(SfdHandle* self, SfdTrn* trn, SfdCreateCfg* cfg, u8* mpvWork);
s32 SFTRN_CallTrSetup(SfdHandle* self, s32 fn);
s32 SFTRN_CallTrtTrif(SfdHandle* self, s32 trn, s32 fn, void* arg1, void* arg2); /* fn: index into SfdTrIf */
s32 SFTRN_GetPrepFlg(SfdHandle* self, s32 trn);
s32 SFTRN_GetTermFlg(SfdHandle* self, s32 trn);
void SFTRN_SetPrepFlg(SfdHandle* self, s32 trn, s32 flg);
void SFTRN_SetTermFlg(SfdHandle* self, s32 trn, s32 flg);
s32 SFTRN_IsSetup(SfdHandle* self, s32 trn);

/* sfd_tim.c, sfd_tmr.c */
extern const s32 SFTIM_prate[10];
void SFTIM_Init(SfdTimCtx* tim, s32 vsyncRate);
void SFTIM_InitHn(SfdHandle* self, SfdTim* tim);
void SFTIM_VbIn(void);
s32 SFTIM_GetTime(SfdHandle* self, s32* time, s32* unit);
s32 SFTIM_GetTimeSub(SfdHandle* self, s32* time, s32* unit);
s32 SFTIM_IsStagnant(SfdHandle* self);
void SFTIM_InitTtu(SfdTimTtu* ttu, s32 time);
void SFTIM_UpdateItime(SfdTim* tim, s32 itime);
s32 SFTIM_GetNextItime(SfdTim* tim, s32 itime);
s32 SFTIM_GetAudioStartSample(SfdTim* tim, s32 sampleRate);
s32 SFTIM_GetVideoStartSample(SfdTim* tim, s32 sampleRate, s32* fixed);
void SFTIM_SetStartTime(SfdTim* tim, u32 time, u32 unit);
s32 SFTIM_ChkRegularTime(SfdHandle* self, s32* time, s32* unit);
void SFTIM_SetTimeFn(SfdHandle* self, SfdGetTimeFn fn, u32 idx);
void SFTIM_Tc2Time(SfdTc* tc, s32* time, s32* unit);
void SFTIM_GetTimeOneFrmVideo(SfdHandle* self, s32* time, s32* unit);
s32 SFTIM_IsGetFrmTime(SfdHandle* self, SfdFrmInfo* frm);
s32 SFTIM_IsGetFrmTimeTunit(SfdHandle* self, s32 time, s32 unit);
s32 SFTIM_IsVideoTerm(SfdHandle* self);
s32 SFTIM_ExecCyclicFrameOutput(SfdHandle* self);
void SFTIM_GetSpeed(SfdHandle* self, s32* num, s32* den);
void SFTIM_Pause(SfdHandle* self, s32 op);
void SFTIM_SetSpeed(SfdHandle* self, s32 num, s32 den);
u64 SFTMR_GetTmr(SfdHandle* self);
u64 SFTMR_GetTmrUnit(SfdHandle* self);
void SFTMR_InitTsum(SfdTsum* tsum);
void SFTMR_AddTsum(SfdTsum* tsum, s64 delta);
s32 SFD_SetUsrTimeFn(SfdHandle* self, SfdUsrTimeFn fn, void* arg);
s32 SFD_SetExtClockFn(SfdHandle* self, SfdExtClockFn fn, s32 wrap, void* arg);
s32 SFD_SetUsrIsSkipFn(SfdHandle* self, SfdIsSkipFn fn);
void SFD_SetLimitTime(SfdHandle* self, s32 time);
void SFD_GetLimitTime(SfdHandle* self, s32* time);

/* sfd_see.c, sfd_seeki.c */
void SFSEE_InitHn(SfdSee* see);
void SFSEE_ExecServer(SfdHandle* self);
void SFSEE_FixAvPlay(SfdHandle* self, s32 aplay, s32 vplay);
void SFSEEKI_InitHn(SfdSeeki* seeki);
s32 SFSEEKI_IsSkip(SfdHandle* self, u32* skipCount);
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
int SFHDS_GetMuxVerNum(SfdHandle* self);
s32 SFHDS_GetColType(SfdHandle* self);

/* sfd_con.c */
s32 SFCON_IsEndcodeSkip(SfdHandle* self);
s32 SFCON_IsSystemEndcodeSkip(SfdHandle* self);
s32 SFCON_IsVideoEndcodeSkip(SfdHandle* self);
void SFCON_UpdateConcatTime(SfdHandle* self, s32 delta);
s32 SFCON_WriteTotSmplQue(SfdHandle* self, s32 lastSmpl, s32 value); /* 0 = full */
s32 SFCON_ReadTotSmplQue(SfdHandle* self, s32* lastSmpl, s32* value); /* 0 = empty */

/* sfd_mpvf.c */
void SFMPVF_InitPool(void);
s32 SFMPVF_ReadGlobalMpvPara(SfdHandle* self);
void SFMPVF_WriteGlobalMpvPara(SfdHandle* self);
s32 SFMPVF_ResetPicUsrBuf(SfdHandle* self);
void SFMPVF_InitPicUsr(SfdPicUsrBuf* usr);
s32 SFMPVF_GetRead(SfdHandle* self, SfdFrmInfo** info, s32* dispId, SfdSetFrmInfFn func);
s32 SFMPVF_AddRead(SfdHandle* self, SfdFrmInfo* info, s32* dispId);
void SFMPVF_TermDec(SfdHandle* self);
u32 SFMPVF_IsTermDec(SfdHandle* self);
void SFMPVF_SetGopStat(SfdHandle* self);
s32 SFMPVF_GetNumFrm(SfdHandle* self);
SfdFrame* SFMPVF_AllocFrm(SfdHandle* self);
SfdFrame* SFMPVF_HoldFrm(SfdHandle* self);
void SFMPVF_FreeFrm(SfdFrame* frm);
void SFMPVF_StbyFrm(SfdFrame* frm);
void SFMPVF_RefStbyFrm(SfdFrame* frm);
void SFMPVF_EndRefFrm(SfdFrame* frm);
s32 SFMPVF_ChkImageSize(SfdHandle* self, u32 width, u32 height);


/* sfd_mpv.c, sfd_mps.c, sfd_aoap.c, sfd_mem.c */
s32 SFMPS_GetConcatCnt(SfdHandle* self);
void SFD_SetMbCb(SfdHandle* self, s32 num, void (*func)(void* obj), void* obj); /* see MPV_SetMbCb() */
s32 SFMPV_SaveCond(SfdHandle* self, s32* buf, u32 size);
void SFMPV_RestoreCond(SfdHandle* self, s32* buf, s32 num);
void SFAOAP_SetSpeed(SfdHandle* self, s32 num, s32 den);
s32 SFBUF_IsSupplySetup(SfdHandle* self); /* 0 = nothing to do yet */
void SFMPS_SetReadHook(SfdHandle* self, void (*fn)(void* arg, u8* adr, s32 size), void* arg);
void criware_803BFD20(void);

#endif

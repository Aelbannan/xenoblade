#ifndef CRIWARE_SFD_API_H
#define CRIWARE_SFD_API_H

#include <types.h>
#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_err.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

/* Functions of the SFD library the mwPly layer calls.  Unless noted they
 * return 0 or an error code. */

/* sfd_lib.c */
s32 SFD_IsVersionCompatible(const char* ver, s32 build); /* 1 = yes */
s32 SFD_Init(SfdInitCfg* cfg);
s32 criware_803C0D94(SfdHandle* self, SfdErrFn fn, void* obj); /* SFD_SetErrFn() in the error texts */

/* sfd_hds.c */
const char* fn_803C3300(void);

/* sfd_ply.c */
void SFD_VbIn(void);
s32 SFD_IsHnSvrWait(SfdHandle* self);
s32 SFD_ExecOne(SfdHandle* self);
s32 criware_803C9FC0(SfdHandle* self);
SfdHandle* SFD_Create(SfdCreateCfg* cfg, u8* mpvWork);
s32 SFD_Destroy(SfdHandle* self);
s32 SFD_Start(SfdHandle* self);
SfdErr SFD_Stop(SfdHandle* self);
void SFD_RequestStop(SfdHandle* self);
s32 SFD_TermSupply(SfdHandle* self);
s32 SFD_GetFrm(SfdHandle* self, SfdFrmInfo** frm);
s32 SFD_RelFrm(SfdHandle* self, SfdFrmInfo* frm);
s32 SFD_SetSupplySj(SfdHandle* self, SfdSupplySj* sup);

/* sfd_pl2.c */
s32 SFD_Standby(SfdHandle* self);
s32 SFD_Pause(SfdHandle* self, s32 sw);

/* sfd_con.c */
s32 SFD_SetConcatPlay(SfdHandle* self);

/* sfd_mps.c */
s32 SFD_SetElementOutSj(SfdHandle* self, s32 stmId, SJ sj, void (*notify)(void* arg, s32 stmId), void* notifyArg);

/* sfd_mpv.c, sfd_mpvf.c */
s32 SFD_SetMpvCond(SfdHandle* self, s32 id, s32 val);
void SFD_SetMpvParaTbl(SfdMpvPara* para, u8** rfb, u8** ta);
void SFD_CalcYccPlane(u8* base, s32 width, s32 height, SfdYccPlane* ycc);
s32 SFD_SetPicUsrBuf(SfdHandle* self, u8* buf, s32 bufNum, s32 buf1Siz);
s32 SFD_IsNextFrmReady(SfdHandle* self);

/* sfd_adxt.c, sfd_aoap.c */
void SFD_SetAdxtPara(SfdAdxtPara* para);
void SFD_SetOutVol(SfdHandle* self, s32 vol);
s32 SFD_GetOutVol(SfdHandle* self);

/* sfd_set.c */
s32 SFD_GetHnStat(SfdHandle* self);
s32 SFD_SetCond(SfdHandle* self, s32 id, s32 val);
s32 SFD_GetCond(SfdHandle* self, s32 id, s32* val);
void SFD_SetSfdHeaderFn(SfdHandle* self, SfdHeaderFn fn, void* arg);
s32 SFD_GetSofdecHeader(SfdHandle* self, s32 no, u8** header);

/* sfd_tim.c */
s32 SFD_GetTime(SfdHandle* self, s32* ncount, s32* tscale);
s32 SFD_GetFps(SfdHandle* self, s32* fps);
s32 SFD_SetCyclicFrameOutput(SfdHandle* self, s32 num, s32 den);
void SFD_CalcCycleFromFps(s32 fps, s32* num, s32* den);

/* sfd_uo.c */
s32 SFD_SetUsrSj(SfdHandle* self, s32 ch, SJ sj, void (*fn)(SfdHandle* self, s32 ch));

/* Transfer modules */
extern const SfdTrIf SFD_tr_in_mem;    /* sfd_mem.c */
extern const SfdTrIf SFD_tr_sd_mps;    /* sfd_mps.c */
extern const SfdTrIf SFD_tr_vd_mpv;    /* sfd_mpv.c */
extern const SfdTrIf SFD_tr_ad_adxt;   /* sfd_adxt.c */
extern const SfdTrIf SFD_tr_vo_manu;   /* sfd_vom.c */
extern const SfdTrIf SFD_tr_ao_auto_p; /* sfd_aoap.c */
extern const SfdTrIf SFD_tr_uo;        /* sfd_uo.c */

#endif

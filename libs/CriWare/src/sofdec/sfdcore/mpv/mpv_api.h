#ifndef CRIWARE_SOFDEC_MPV_API_H
#define CRIWARE_SOFDEC_MPV_API_H

#include <types.h>
#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"

/* Functions of the MPV library the SFD library calls.  Unless noted they
 * return 0 or an error code. */

/* mpv_lib.c */
s32 MPV_Init(s32 hnNum, void* work);
void MPV_Finish(void);
MPV MPV_Create(void);
s32 MPV_Destroy(MPV mpv);
s32 MPV_SetCond(MPV mpv, s32 id, s32 val); /* mpv NULL = all */
s32 MPV_GetCond(MPV mpv, s32 id, s32* val);
void MPV_SetMbCb(MPV mpv, s32 num, void (*func)(void* obj), void* obj);
void MPV_GetDctCnt(MPV mpv, u32* fwd, u32* bwd);

/* mpv_err.c */
s32 MPV_SetErrFunc(MPV mpv, MpvErrFn func, void* obj);

/* mpv_hdec.c */
void MPV_SetUsrSj(MPV mpv, s32 kind, SJ sj, void (*func)(void* obj, s32 kind), void* obj);
void MPV_SetPicUsrBuf(MPV mpv, u8* buf, s32 bufSiz);
void MPV_GetPicUsr(MPV mpv, u8** buf, s32* siz);
s32 MPV_DecodePicAtrSj(MPV mpv, SJ sj);
s32 MPV_DecodePicAtr(MPV mpv, SJCK* ck, s32* nbyte);
s32 MPV_GoNextDelimSj(SJ sj);              /* kind of the start code */
s32 MPV_MoveChunk(SJ sj, s32 id, s32 nbyte); /* number of bytes moved */

/* mpv_frm.c */
s32 MPV_DecodeFrmSj(MPV mpv, SJ sj, SfdMpvFrmPara* para);
s32 MPV_SkipFrmSj(MPV mpv, SJ sj);
s32 MPV_RequestStop(MPV mpv);

/* mpv_get.c */
s32 MPV_GetPicAtr(MPV mpv, SfdMpvPicAtr* atr);
s32 MPV_GetBitRate(MPV mpv, s32* bitRate);
s32 MPV_GetVbvBufSiz(MPV mpv, s32* siz, s32* delay, s32* max); /* max -1 = variable bit rate */
s32 MPV_GetLinkFlg(MPV mpv, s32* closed, s32* broken);

/* mpv_deli.c: kinds of start codes are bits */
s32 MPV_CheckDelim(const u8* p);           /* 0 = no start code at p */
u8* MPV_SearchDelim(const u8* p, s32 size, s32 mask);
u8* MPV_BsearchDelim(const u8* end, s32 size, s32 mask);

/* mpv_emp.c: 1 = the picture has no coded macroblocks */
s32 MPV_IsEmptyBpic(const u8* p, s32 size, s32 numMb);
s32 MPV_IsEmptyPpic(const u8* p, s32 size, s32 numMb);

#endif

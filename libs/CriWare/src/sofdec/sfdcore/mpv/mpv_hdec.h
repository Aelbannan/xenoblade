#ifndef CRIWARE_SOFDEC_MPV_HDEC_H
#define CRIWARE_SOFDEC_MPV_HDEC_H

#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"

void MPVHDEC_Init(void);
void MPV_SetUsrSj(MPV mpv, s32 kind, SJ sj, void (*func)(void* obj, s32 kind), void* obj);
void MPV_SetPicUsrBuf(MPV mpv, u8* buf, s32 bufSiz);
void MPV_GetPicUsr(MPV mpv, u8** buf, s32* siz);
s32 MPV_DecodePicAtrSj(MPV mpv, SJ sj);
s32 MPV_DecodePicAtr(MPV mpv, SJCK* ck, s32* nbyte);
s32 MPV_GoNextDelimSj(SJ sj);
s32 MPVHDEC_RecoverSj(MpvHn* hn, s32 mask, SJ sj);
s32 MPV_MoveChunk(SJ sj, s32 id, s32 nbyte);

#endif

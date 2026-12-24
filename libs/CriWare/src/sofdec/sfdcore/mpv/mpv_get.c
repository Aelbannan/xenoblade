// CriWare Sofdec MPEG video decoder: what is known about the stream
// (mpv_get.c).

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

s32 MPV_GetPicAtr(MPV mpv, SfdMpvPicAtr* atr) {
    MpvHn* hn = (MpvHn*)mpv;

    if (MPVLIB_CheckHn(hn)) {
        return MPVERR_SetCode(NULL, 0xFF03020C);
    }
    *atr = hn->picAtr;
    return 0;
}

s32 MPV_GetBitRate(MPV mpv, s32* bitRate) {
    MpvHn* hn = (MpvHn*)mpv;

    if (MPVLIB_CheckHn(hn)) {
        return MPVERR_SetCode(NULL, 0xFF03020D);
    }
    *bitRate = hn->bitRate;
    return 0;
}

/* Size of the buffer in bytes and the bytes that arrive during vbv_delay */
s32 MPV_GetVbvBufSiz(MPV mpv, s32* siz, s32* delay, s32* max) {
    MpvHn* hn = (MpvHn*)mpv;

    if (MPVLIB_CheckHn(hn)) {
        return MPVERR_SetCode(NULL, 0xFF03020F);
    }
    *siz = hn->vbvSize << 11;
    *delay = hn->vbvDelay;
    if (hn->bitRate == 0x3FFFF) { /* variable */
        *max = -1;
    } else {
        *max = hn->vbvDelay * hn->bitRate / 1800;
    }
    return 0;
}

s32 MPV_GetLinkFlg(MPV mpv, s32* closed, s32* broken) {
    MpvHn* hn = (MpvHn*)mpv;

    if (MPVLIB_CheckHn(hn)) {
        return MPVERR_SetCode(NULL, 0xFF03020E);
    }
    *closed = hn->closedGop;
    *broken = hn->brokenLink;
    return 0;
}

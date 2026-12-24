// CriWare Sofdec MPEG video decoder: decoding and skipping of one picture
// (mpv_frm.c).

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

void MPVFRM_Init(void) {}

s32 MPV_DecodeFrmSj(MPV mpv, SJ sj, SfdMpvFrmPara* para) {
    MpvHn* hn = (MpvHn*)mpv;
    s32 ret;
    u32 numErr;
    u32 cnt;

    if (MPVLIB_CheckHn(hn) != 0) {
        return MPVERR_SetCode(NULL, 0xFF030209);
    }
    if (hn->codecMode == 2) {
        return MPVM2V_DecodeFrm(hn, sj, para);
    }
    numErr = hn->errInf.numErr;
    cnt = hn->errInf.field_0x10;
    hn->para = *para;
    MPVUMC_InitOutRfb(hn);
    MPVCMC_InitMcOiRt(hn);
    MPVCMC_SetCcnt(hn);
    MPVCDEC_StartFrame(hn);
    MPVBDEC_StartFrame(hn);
    ret = MPVSL_DecPicture(hn, sj);
    MPVUMC_EndOfFrame(hn);
    *para->picAtr = hn->picAtr;
    para->numErr = hn->errInf.numErr - numErr;
    para->field_0x3c = hn->errInf.field_0x10 - cnt;
    para->numSlice = hn->para.numSlice;
    return ret;
}

/* Skips the data of one picture */
s32 MPV_SkipFrmSj(MPV mpv, SJ sj) {
    MpvHn* hn = (MpvHn*)mpv;
    s32 code;

    if (MPVLIB_CheckHn(hn) != 0) {
        return MPVERR_SetCode(NULL, 0xFF03020A);
    }
    code = 0xFF030305;
    for (;;) {
        s32 delim = MPV_GoNextDelimSj(sj);

        if (delim == 0) {
            break;
        }
        if (delim & 0xCC) {
            code = 0;
            break;
        }
        if (MPV_MoveChunk(sj, SJ_DATA, 4) != 4) {
            break;
        }
    }
    return MPVERR_SetCode(hn, code);
}

s32 MPV_RequestStop(MPV mpv) {
    MpvHn* hn = (MpvHn*)mpv;

    if (MPVLIB_CheckHn(hn) != 0) {
        return MPVERR_SetCode(NULL, 0xFF030211);
    }
    hn->stopRequest = 1;
    if (hn->codecMode == 2) {
        return MPVM2V_RequestStop(hn);
    }
    return 1;
}

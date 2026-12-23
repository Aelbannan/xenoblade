// CriWare Sofdec MPEG video decoder: decoding and skipping of one picture
// (mpv_frm.c).

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_hdec.h"

extern void MPVUMC_InitOutRfb(MpvHn* hn);
extern void MPVUMC_EndOfFrame(MpvHn* hn);
extern void MPVCMC_InitMcOiRt(MpvHn* hn);
extern void MPVCMC_SetCcnt(MpvHn* hn);
extern void MPVCDEC_StartFrame(MpvHn* hn);
extern void MPVBDEC_StartFrame(MpvHn* hn);
extern s32 MPVSL_DecPicture(MpvHn* hn, SJ sj);
extern s32 MPVM2V_DecodeFrm(MpvHn* hn, SJ sj, SfdMpvFrmPara* para);
extern s32 MPVM2V_RequestStop(MpvHn* hn);
extern s32 MPVLIB_CheckHn(MpvHn* hn);
extern s32 MPVERR_SetCode(MpvHn* hn, u32 code);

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
    numErr = hn->field_0xbe8;
    cnt = hn->field_0xbec;
    hn->para = *para;
    MPVUMC_InitOutRfb(hn);
    MPVCMC_InitMcOiRt(hn);
    MPVCMC_SetCcnt(hn);
    MPVCDEC_StartFrame(hn);
    MPVBDEC_StartFrame(hn);
    ret = MPVSL_DecPicture(hn, sj);
    MPVUMC_EndOfFrame(hn);
    *para->picAtr = hn->picAtr;
    para->numErr = hn->field_0xbe8 - numErr;
    para->field_0x3c = hn->field_0xbec - cnt;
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

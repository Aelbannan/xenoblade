// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/mpv/mpv_frm
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"

void MPVFRM_Init(void) {}

extern s32 MPVM2V_DecodeFrm(void* h, void* a, void* b);
extern void MPVUMC_InitOutRfb(void* h);
extern void MPVCMC_InitMcOiRt(void* h);
extern void MPVCMC_SetCcnt(void* h);
extern void MPVCDEC_StartFrame(void* h);
extern void MPVBDEC_StartFrame(void* h);
extern s32 MPVSL_DecPicture(void* h, void* a);
extern void MPVUMC_EndOfFrame(void* h);

/* 128B decoded-stream block copied to the caller's output buffer. */
typedef struct MpvDecBuf {
    u32 w[32];              /* 128B */
} MpvDecBuf;

/* SJ frame info passed in/out of MPV_DecodeFrmSj. */
typedef struct MpvFrmInfo {
    u32 field_0x00[13];     /* 0x00 */
    u32* outBuf;            /* 0x34: output buffer for the decoded stream */
    u32 field_0x38;         /* 0x38: byte-delta outputs */
    u32 field_0x3c;         /* 0x3c */
    s16 field_0x40;         /* 0x40 */
    u8 pad_0x42[2];
} MpvFrmInfo;

/* MPV decode handle - only the fields this TU touches are modelled.
 * DEBT(view_struct): full decode-handle layout still lives here instead of
 * in the canonical mpv_types.h; the request-stop path already uses the real
 * MpvHn type from that header. */
typedef struct MpvFrmHn {
    u8 pad_0x00[0xb5c];
    MpvDecBuf decBuf;       /* 0xb5c: retail addi r4,r31,0xb58 then lwzu 8(r4) */
    u8 pad_0xbdc[0xc];
    u32 field_0xbe8;        /* 0xbe8 */
    u32 field_0xbec;        /* 0xbec */
    MpvFrmInfo savedFrm;    /* 0xbf0: 68B copied from the SJ frame info */
    u8 pad_0xc34[0xc8];
    s32 mode;               /* 0xcfc: codec mode (2 = MPEG2 video) */
} MpvFrmHn;

s32 MPV_DecodeFrmSj(void* mpv, void* a2, MpvFrmInfo* a3) {
    MpvFrmHn* h = (MpvFrmHn*)mpv;  // public SFD API passes the handle as void*
    s32 r;
    u32 sv1;
    u32 sv2;
    if (MPVLIB_CheckHn(h))
        return MPVERR_SetCode(NULL, 0xFF030209);
    if (h->mode == 2)
        return MPVM2V_DecodeFrm(h, a2, a3);
    sv1 = h->field_0xbe8;
    sv2 = h->field_0xbec;
    /* Copy the 68B SJ frame info into the handle output area. */
    h->savedFrm = *a3;
    MPVUMC_InitOutRfb(h);
    MPVCMC_InitMcOiRt(h);
    MPVCMC_SetCcnt(h);
    MPVCDEC_StartFrame(h);
    MPVBDEC_StartFrame(h);
    r = MPVSL_DecPicture(h, a2);
    MPVUMC_EndOfFrame(h);
    /* Copy 128B of decoded stream from the handle to a3->outBuf. */
    *(MpvDecBuf*)a3->outBuf = h->decBuf;
    a3->field_0x38 = h->field_0xbe8 - sv1;
    a3->field_0x3c = h->field_0xbec - sv2;
    a3->field_0x40 = h->savedFrm.field_0x40;
    return r;
}

extern s32 MPV_GoNextDelimSj(void* a);
extern s32 MPV_MoveChunk(void* a, s32 b, s32 c);

s32 MPV_SkipFrmSj(void* hn, void* sj) {
    MpvHn* h = (MpvHn*)hn;  // public SFD API passes the handle as void*
    s32 code;
    /* Walk SJ delimiters, skipping chunks, until an error/end condition. */
    if (MPVLIB_CheckHn(h) != 0)
        return MPVERR_SetCode(NULL, 0xFF03020A);
    code = 0xFF030305;
    for (;;) {
        int r = MPV_GoNextDelimSj(sj);
        if (r == 0)
            break;
        if (r & 0xCC) {
            code = 0;
            break;
        }
        if (MPV_MoveChunk(sj, 1, 4) == 4)
            continue;
        break;
    }
    return MPVERR_SetCode(h, code);
}

extern int MPVLIB_CheckHn(void*);
extern int MPVERR_SetCode(void*, int);
extern int MPVM2V_RequestStop(void*);

s32 MPV_RequestStop(MpvHn* handle) {
    if (MPVLIB_CheckHn(handle)) {
        return MPVERR_SetCode(NULL, 0xFF030211);
    }
    handle->stopRequest = 1;
    if (handle->codecMode == 2) {
        return MPVM2V_RequestStop(handle);
    }
    return 1;
}

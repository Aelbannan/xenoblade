// CriWare Sofdec MPEG video decoder: error function and error codes
// (mpv_err.c).

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

MpvErrInf mpverrinf; /* used without a handle */

void MPVERR_Init(void) {}

void MPVERR_InitErrInf(MpvErrInf* inf) {
    inf->func = NULL;
    inf->obj = NULL;
    inf->code = 0;
    inf->numErr = 0;
    inf->field_0x10 = 0;
}

/* func NULL = none, mpv NULL = for errors without a handle */
s32 MPV_SetErrFunc(MPV mpv, MpvErrFn func, void* obj) {
    MpvHn* hn = (MpvHn*)mpv;
    MpvErrInf* inf;

    if (hn == NULL) {
        inf = &mpverrinf;
    } else if (MPVLIB_CheckHn(hn)) {
        mpverrinf.code = 0xFF030203;
        if (mpverrinf.func != NULL) {
            mpverrinf.func(mpverrinf.obj, 0xFF030203);
        }
        return 0xFF030203;
    } else {
        inf = &hn->errInf;
    }
    inf->func = func;
    inf->obj = obj;
    return 0;
}

/* Keeps the code and tells the application */
s32 MPVERR_SetCode(MpvHn* hn, u32 err) {
    if (hn == NULL) {
        mpverrinf.code = err;
        if (err != 0) {
            MpvErrFn func = mpverrinf.func;
            if (func != NULL) {
                func(mpverrinf.obj, err);
            }
        }
    } else {
        hn->errInf.code = err;
        if (err != 0) {
            MpvErrFn func = hn->errInf.func;
            if (func != NULL) {
                func(hn->errInf.obj, err);
            }
        }
    }
    return err;
}

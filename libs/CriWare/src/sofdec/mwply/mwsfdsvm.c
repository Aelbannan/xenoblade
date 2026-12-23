// Server registration and error output of the movie player.
// libs/CriWare/src/sofdec/mwply/mwsfdsvm.c

#include <harness_catalog.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/adx/svm/svm.h"

/* svm.c */

/* Server slots this library has taken */
s32 mwg_vbin_fid; /* only cleared */
s32 mwg_vsync_fid;
s32 mwg_idle_fid;
s32 mwg_main_fid;

void MWSFSVM_Init(void) {
    SVM_Init();
    mwg_vbin_fid = 0;
    mwg_vsync_fid = 0;
    mwg_idle_fid = 0;
    mwg_main_fid = 0;
}

void MWSFSVM_EntryIdVfunc(s32 no, s32 (*fn)(void* obj), void* obj, const char* name) {
    SVM_SetCbSvrIdWithString(2, no, fn, obj, name);
    mwg_vsync_fid = no;
}

void MWSFSVM_EntryIdleFunc(s32 (*fn)(void* obj), void* obj, const char* name) {
    mwg_idle_fid = SVM_SetCbSvrWithString(6, fn, obj, name);
}

void MWSFSVM_EntryMainFunc(s32 (*fn)(void* obj), void* obj, const char* name) {
    mwg_main_fid = SVM_SetCbSvrWithString(5, fn, obj, name);
}

s32 MWSFSVM_TestAndSet(s32* flg) { return SVM_TestAndSet(flg); }

void MWSFSVM_Error(const char* fmt, ...) {
    static char errstr[256];
    va_list ap;

    memset(errstr, 0, sizeof(errstr));
    va_start(ap, fmt);
    vsprintf(errstr, fmt, ap);
    if (gpMwPlyTraceCb != NULL) {
        sTraceSvmError.entry.args[0].value = errstr;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceSvmError.entry);
    }
    SVM_CallErr1(errstr);
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceSvmError.exit);
    }
}

/* Wait until the idle server is between two calls */
void MWSFSVM_GotoIdleBorder(void) {
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceGotoIdleBorder.entry);
    }
    SVM_GotoSvrBorder(6);
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceGotoIdleBorder.exit);
    }
}

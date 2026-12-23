// Server registration and error output of the movie player.
// libs/CriWare/src/sofdec/mwply/mwsfdsvm.c

#include <harness_catalog.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"

/* svm.c */
void SVM_Init(void);
s32 SVM_SetCbSvrWithString(u32 svrId, void* fn, void* obj, const char* name);
void SVM_SetCbSvrIdWithString(u32 svrId, u32 slot, void* fn, void* obj, const char* name);
s32 SVM_TestAndSet(s32* flg);
void SVM_GotoSvrBorder(s32 svrId);
void SVM_CallErr1(const char* msg);

/* Server slots this library has taken.  name-guess: no symbol survives. */
s32 mwsfSvmCbSpare; /* only cleared */
s32 mwsfSvmIdCbFunc;
s32 mwsfSvmIdleSvrId;
s32 mwsfSvmMainSvrId;
__declspec(align(8)) char mwsfSvmErrMsg[256];

void MWSFSVM_Init(void) {
    SVM_Init();
    mwsfSvmCbSpare = 0;
    mwsfSvmIdCbFunc = 0;
    mwsfSvmIdleSvrId = 0;
    mwsfSvmMainSvrId = 0;
}

void MWSFSVM_EntryIdVfunc(s32 no, s32 (*fn)(void* obj), void* obj, const char* name) {
    SVM_SetCbSvrIdWithString(2, no, fn, obj, name);
    mwsfSvmIdCbFunc = no;
}

void MWSFSVM_EntryIdleFunc(s32 (*fn)(void* obj), void* obj, const char* name) {
    mwsfSvmIdleSvrId = SVM_SetCbSvrWithString(6, fn, obj, name);
}

void MWSFSVM_EntryMainFunc(s32 (*fn)(void* obj), void* obj, const char* name) {
    mwsfSvmMainSvrId = SVM_SetCbSvrWithString(5, fn, obj, name);
}

s32 MWSFSVM_TestAndSet(s32* flg) { return SVM_TestAndSet(flg); }

void MWSFSVM_Error(const char* fmt, ...) {
    va_list ap;

    memset(mwsfSvmErrMsg, 0, sizeof(mwsfSvmErrMsg));
    va_start(ap, fmt);
    vsprintf(mwsfSvmErrMsg, fmt, ap);
    if (gpMwPlyTraceCb != NULL) {
        sTraceSvmError.entry.args[0].value = mwsfSvmErrMsg;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceSvmError.entry);
    }
    SVM_CallErr1(mwsfSvmErrMsg);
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

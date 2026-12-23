#ifndef CRIWARE_SVM_H
#define CRIWARE_SVM_H

#include <types.h>

/* SVM: the server manager. Every server type runs up to six functions. */
typedef enum SVM_SVTYPE {
    SVM_SVTYPE_VINT,
    SVM_SVTYPE_USRVSYNC,
    SVM_SVTYPE_VSYNC,
    SVM_SVTYPE_UHIGH,
    SVM_SVTYPE_FS,
    SVM_SVTYPE_MAIN,
    SVM_SVTYPE_MWIDLE,
    SVM_SVTYPE_USRIDLE
} SVM_SVTYPE;

typedef s32 (*SVM_SVRFN)(void* obj);
typedef void (*SVM_CBFN)(void* obj);
typedef void (*SVM_ERRFN)(void* obj, const char* msg);
typedef s32 (*SVM_TASFN)(s32* flag);

void SVM_Init(void);
void SVM_Finish(void);
void SVM_Lock(void);
void SVM_Unlock(void);
void SVM_CallErr(const char* fmt, ...);
void SVM_CallErr1(const char* msg);
s32 SVM_SetCbSvrWithString(u32 svtype, SVM_SVRFN func, void* obj, const char* name);
void SVM_SetCbSvrIdWithString(u32 svtype, u32 id, SVM_SVRFN func, void* obj, const char* name);
void SVM_DelCbSvr(u32 svtype, u32 id);
void SVM_SetCbBdr(u32 svtype, SVM_CBFN func, void* obj);
void SVM_GotoSvrBorder(u32 svtype);
void SVM_SetCbErr(SVM_ERRFN func, void* obj);
void SVM_SetCbLock(SVM_CBFN func, void* obj);
void SVM_SetCbUnlock(SVM_CBFN func, void* obj);
s32 SVM_ExecSvrVint(void);
s32 SVM_ExecSvrUsrVsync(void);
s32 SVM_ExecSvrVsync(void);
s32 SVM_ExecSvrUhigh(void);
s32 SVM_ExecSvrFs(void);
s32 SVM_ExecSvrMain(void);
s32 SVM_ExecSvrMwIdle(void);
s32 SVM_ExecSvrUsrIdle(void);
s32 SVM_TestAndSet(s32* flag);

#endif

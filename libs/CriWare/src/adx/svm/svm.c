// svm.c - CRI ADX server manager (server callback table, lock/unlock and
// error-callback plumbing).
//
// Retail keeps the work areas as separate .bss objects (init/lock counters,
// the two lock callbacks, the message buffer, the error callback + server
// table, and the exec/border area); references to them are merged onto one
// base register per function by MWCC's address folder.

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/svm/svm.h"

// Cross-TU imports (C linkage): the CRI runtime string helpers.
extern char* CRICRW_Strncpy(char* dst, void* ignored, const char* src, size_t n);
extern int CRICRW_Vsprintf(char* s, void* ignored, const char* fmt, va_list ap);


typedef struct SvmCb {
    SVM_CBFN func;
    void* object;
} SvmCb;

// Error callback pair.
typedef struct SvmErrCb {
    SVM_ERRFN func;
    void* object;
} SvmErrCb;

// One server entry: the server function, its context and its (optional) name.
typedef struct SvmSvrEntry {
    SVM_SVRFN func;
    void* object;
    const char* name;
} SvmSvrEntry;

#define SVM_MAX_SVR  8
#define SVM_MAX_FUNC 6

// The nesting levels and the lock type are read again after every write in
// retail (SVM_Unlock, SVM_Finish), so they are volatile: the servers run on
// several threads.
volatile s32 svm_init_level = 0;                // volatile-ok: retail reloads it
volatile s32 svm_lock_level = 0;                // volatile-ok: retail reloads it
volatile s32 svm_locking_type = 0;              // volatile-ok: retail reloads it
SvmCb svm_lock_func;                            // user lock callback
SvmCb svm_unlock_func;                          // user unlock callback
char svmerr_msg[0x100];
SvmErrCb svm_err_func;                          // user error callback
SvmSvrEntry svm_svr_ftbl[SVM_MAX_SVR][SVM_MAX_FUNC];
SvmCb svm_goto_border_func[SVM_MAX_SVR];
s32 svm_svr_exec_flag[SVM_MAX_SVR];
s32 svm_exec_cnt[SVM_MAX_SVR];
SvmCb svm_pre_waitv_func;                       // nothing in the game sets these two
SvmCb svm_post_waitv_func;
SVM_TASFN svm_tas_fptr;                      // hardware test-and-set

s32 svm_SetCbSvr(u32 svrId, SVM_SVRFN func, void* object, const char* name);
void svm_SetCbSvrId(u32 svrId, u32 slot, SVM_SVRFN func, void* object, const char* name);

// Lock the server manager: notify the user lock callback and bump the nesting
// counter (the innermost lock records the lock type).
void SVM_Lock(void) {
    if (svm_lock_func.func != 0) {
        svm_lock_func.func(svm_lock_func.object);
        if (svm_lock_level == 0)
            svm_locking_type = 1;
        svm_lock_level++;
    }
}

// Unlock the server manager (checking the recorded lock type on the outermost
// unlock) and notify the user unlock callback.
void SVM_Unlock(void) {
    if (svm_unlock_func.func != 0) {
        svm_lock_level--;
        if (svm_lock_level == 0) {
            if (svm_locking_type != 1)
                SVM_CallErr("2103102:SVM:svm_unlock:lock type miss match.(type org=%d, type now=%d)", svm_locking_type, 1);
            svm_locking_type = 0;
        }
        svm_unlock_func.func(svm_unlock_func.object);
    }
}

// Report a formatted error message to the user error callback.
void SVM_CallErr(const char* fmt, ...) {
    va_list ap;
    memset(svmerr_msg, 0, sizeof(svmerr_msg));
    va_start(ap, fmt);
    CRICRW_Vsprintf(svmerr_msg, (void*)0x100, fmt, ap);
    if (svm_err_func.func != 0)
        svm_err_func.func(svm_err_func.object, svmerr_msg);
}

// Report one fixed error message to the user error callback (a NULL message is
// passed through as-is).
void SVM_CallErr1(const char* msg) {
    if (msg == 0) {
        svm_err_func.func(svm_err_func.object, 0);
    } else {
        CRICRW_Strncpy(svmerr_msg, (void*)0x100, msg, 0xFF);
        if (svm_err_func.func != 0)
            svm_err_func.func(svm_err_func.object, svmerr_msg);
    }
}

// Register a server callback (locking the manager around the update).
s32 SVM_SetCbSvrWithString(u32 svrId, SVM_SVRFN func, void* object, const char* name) {
    s32 ret;
    SVM_Lock();
    ret = svm_SetCbSvr(svrId, func, object, name);
    SVM_Unlock();
    return ret;
}

// Register a server callback.
s32 svm_SetCbSvr(u32 svrId, SVM_SVRFN func, void* object, const char* name) {
    s32 i;
    if (svrId > 7) {
        SVM_CallErr1("1071205:SVM_SetCbSvrId:illegal svtype");
        return -1;
    }
    for (i = 0; i < 6; i++) {
        SvmSvrEntry* ent = &svm_svr_ftbl[svrId][i];
        if (ent->func == 0) {
            ent->func = func;
            ent->object = object;
            if (name != 0)
                ent->name = name;
            else
                ent->name = "Unknown";
            break;
        }
    }
    if (i == 6) {
        SVM_CallErr1("1051001:SVM_SetCbSvr:too many server function");
        return -1;
    }
    return i;
}

// Unregister a server callback.
void SVM_DelCbSvr(u32 svrId, u32 slot) {
    SVM_Lock();
    if (slot > 5) {
        SVM_CallErr1("1051002:SVM_DelCbSvr:illegal id");
    } else if (svrId > 7) {
        SVM_CallErr1("1071206:SVM_SetCbSvrId:illegal svtype");
    } else {
        svm_svr_ftbl[svrId][slot].func = NULL;
        svm_svr_ftbl[svrId][slot].object = NULL;
        svm_svr_ftbl[svrId][slot].name = NULL;
    }
    SVM_Unlock();
}

// Register a server callback at an explicit slot (locking the manager).
void SVM_SetCbSvrIdWithString(u32 svrId, u32 slot, SVM_SVRFN func, void* object, const char* name) {
    SVM_Lock();
    svm_SetCbSvrId(svrId, slot, func, object, name);
    SVM_Unlock();
}

// Register a server callback at an explicit slot.
void svm_SetCbSvrId(u32 svrId, u32 slot, SVM_SVRFN func, void* object, const char* name) {
    SvmSvrEntry* ent;
    if (slot > 5) {
        SVM_CallErr1("1071201:SVM_SetCbSvrId:illegal id");
        return;
    }
    if (svrId > 7) {
        SVM_CallErr1("1071202:SVM_SetCbSvrId:illegal svtype");
        return;
    }
    ent = &svm_svr_ftbl[svrId][slot];
    if (ent->func != 0)
        SVM_CallErr1("2100801:SVM_SetCbSvrId:over write callback function.");
    ent->func = func;
    ent->object = object;
    if (name != 0)
        ent->name = name;
    else
        ent->name = "Unknown";
}

// Register a border callback.
void SVM_SetCbBdr(u32 idx, SVM_CBFN func, void* object) {
    SVM_Lock();
    svm_goto_border_func[idx].func = func;
    svm_goto_border_func[idx].object = object;
    SVM_Unlock();
}

// Run the border callback of the given border.
void SVM_GotoSvrBorder(u32 idx) {
    if (svm_goto_border_func[idx].func != 0)
        svm_goto_border_func[idx].func(svm_goto_border_func[idx].object);
}

// Register the user error callback.
void SVM_SetCbErr(SVM_ERRFN func, void* object) {
    SVM_Lock();
    svm_err_func.func = func;
    svm_err_func.object = object;
    SVM_Unlock();
}

// Register the user lock callback.
void SVM_SetCbLock(SVM_CBFN func, void* object) {
    svm_lock_func.func = func;
    svm_lock_func.object = object;
}

// Register the user unlock callback.
void SVM_SetCbUnlock(SVM_CBFN func, void* object) {
    svm_unlock_func.func = func;
    svm_unlock_func.object = object;
}

// Run every server callback of one server: each callback is bracketed by the
// server's "executing" flag, and the results are OR-ed together.
static s32 svm_ExecSvr(s32 svrId) {
    SvmSvrEntry* ent = &svm_svr_ftbl[svrId][0];
    s32 i;
    s32 result;
    result = 0;
    i = 0;
    for (; i < 6; i++, ent++) {
        SVM_SVRFN fn = ent->func;
        void* obj = ent->object;
        if (fn != 0) {
            svm_svr_exec_flag[svrId] = 1;
            result |= fn(obj);
            svm_svr_exec_flag[svrId] = 0;
        }
    }
    svm_exec_cnt[svrId]++;
    return result;
}

s32 SVM_ExecSvrVint(void) {
    return svm_ExecSvr(SVM_SVTYPE_VINT);
}

s32 SVM_ExecSvrUsrVsync(void) {
    return svm_ExecSvr(SVM_SVTYPE_USRVSYNC);
}

s32 SVM_ExecSvrVsync(void) {
    return svm_ExecSvr(SVM_SVTYPE_VSYNC);
}

s32 SVM_ExecSvrUhigh(void) {
    return svm_ExecSvr(SVM_SVTYPE_UHIGH);
}

s32 SVM_ExecSvrFs(void) {
    return svm_ExecSvr(SVM_SVTYPE_FS);
}

s32 SVM_ExecSvrMain(void) {
    return svm_ExecSvr(SVM_SVTYPE_MAIN);
}

s32 SVM_ExecSvrMwIdle(void) {
    return svm_ExecSvr(SVM_SVTYPE_MWIDLE);
}

s32 SVM_ExecSvrUsrIdle(void) {
    return svm_ExecSvr(SVM_SVTYPE_USRIDLE);
}

// Initialize the server manager (reference counted).
void SVM_Init(void) {
    s32 i;
    s32* cnt;

    if (svm_init_level == 0) {
        memset(svm_svr_exec_flag, 0, sizeof(svm_svr_exec_flag));
        memset(&svm_lock_func, 0, sizeof(svm_lock_func));
        memset(&svm_unlock_func, 0, sizeof(svm_unlock_func));
        memset(&svm_pre_waitv_func, 0, sizeof(svm_pre_waitv_func));
        memset(&svm_post_waitv_func, 0, sizeof(svm_post_waitv_func));
        cnt = svm_exec_cnt;
        for (i = 0; i < SVM_MAX_FUNC; i++)
            *cnt++ = 0;
        svm_tas_fptr = 0;
    }
    svm_init_level++;
}

// Shut the server manager down (reference counted).
void SVM_Finish(void) {
    s32 i;
    s32* cnt;

    svm_init_level--;
    if (svm_init_level == 0) {
    memset(svm_svr_exec_flag, 0, sizeof(svm_svr_exec_flag));
    memset(&svm_lock_func, 0, sizeof(svm_lock_func));
    memset(&svm_unlock_func, 0, sizeof(svm_unlock_func));
    memset(&svm_pre_waitv_func, 0, sizeof(svm_pre_waitv_func));
    memset(&svm_post_waitv_func, 0, sizeof(svm_post_waitv_func));
    cnt = svm_exec_cnt;
    for (i = 0; i < SVM_MAX_FUNC; i++)
        *cnt++ = 0;
    svm_tas_fptr = 0;
    memset(&svm_err_func, 0, sizeof(svm_err_func));
    }
}

// Atomically set a word to 1 and report whether it already was 1; uses the
// hardware hook when the platform installed one.
s32 SVM_TestAndSet(s32* flag) {
    s32 old;
    s32 result;
    if (svm_tas_fptr != 0) {
        result = svm_tas_fptr(flag);
    } else {
        SVM_Lock();
        old = *flag;
        *flag = 1;
        result = (old != 1);
        SVM_Unlock();
    }
    return result;
}

// Execute one server function by id. The public name comes from the two
// error strings. name-guess: the parameter list and checks below follow the
// same pattern as svm_SetCbSvrId / SVM_DelCbSvr.
void SVM_ExecSvrFuncId(u32 id, u32 svtype) {
    if (id > 7) {
        SVM_CallErr1("1071301:SVM_ExecSvrFuncId:illegal id");
        return;
    }
    if (svtype > 7) {
        SVM_CallErr1("1071302:SVM_ExecSvrFuncId:illegal svtype");
        return;
    }
    svm_ExecSvr((s32)id);
}

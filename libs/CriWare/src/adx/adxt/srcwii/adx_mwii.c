// The threads of the ADX library on the console.
// libs/CriWare/src/adx/adxt/srcwii/adx_mwii.c

#include <harness_catalog.h>
#include <revolution/OS.h>
#include <revolution/VI/vi.h>
#include "libs/CriWare/src/adx/adxt/adxm.h"
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"
#include "libs/CriWare/src/adx/svm/svm.h"

#define ADXM_STACK_SIZE_SAFE 0x1000
#define ADXM_STACK_SIZE      0x2000
#define ADXM_PRIO_MAIN_DFLT  16
#define ADXM_SPIN_MAX        200000000

/* The priorities in use: ADXM_TPRM with room for the threads this version
 * of the library can also make */
typedef struct ADXM_TPRM_EX {
    s32 prio_lock;     /* 0x00 */
    s32 prio_safe;     /* 0x04 */
    s32 field_0x08;    /* 0x08 */
    s32 prio_vsync;    /* 0x0C */
    s32 prio_fs;       /* 0x10 */
    s32 prio_main;     /* 0x14 */
    s32 prio_mwidle;   /* 0x18 */
    s32 field_0x1C[5]; /* 0x1C */
} ADXM_TPRM_EX;

typedef struct ADXM_SLEEP_CB {
    void (*func)(void* obj);
    void* obj;
} ADXM_SLEEP_CB;

const char adxwii_verstr[] = "\nADXWII Ver.1.05 Build:Oct 28 2009 21:11:25\n";
const char* const volatile adxwii_build = adxwii_verstr; // volatile-ok: CRI *_build banner pointer (see ahx_sjd.c)

s32 adxwii_exec_svr = 0;
s32 adxm_init_level = 0;
s32 adxm_init_ex = 0;
ADXM_TPRM_EX adxm_save_tprm = {0};
/* The volatile objects are shared by the threads. Without the qualifier, the
 * compiler reorders or drops accesses that retail has. */
volatile s32 adxm_lock_level = 0; // volatile-ok: adxm_unlock reads it again after the write
s32 adxm_goto_border_flag = 0;
volatile s32 adxm_safe_cnt = 0; // volatile-ok: adxm_safe_proc loads and stores it in every pass
s32 adxm_vsync_cnt = 0;
s32 adxm_fs_cnt = 0;
s32 adxm_mwidle_cnt = 0;
s32 adxm_usrvsync_cnt = 0;
s32 adxm_usridle_cnt = 0;
s32 adxm_mwidle_exec_flag = 0;
ADXM_SLEEP_CB adxm_mwidle_sleep_cb = {0};
volatile s32 adxm_set_prio = 0; // volatile-ok: shared by the threads, ADXM_SetupThrd keeps its stores in order
s32 adxm_cur_prio = 0;
OSThread adxm_safe_thread = {0};
volatile s32 adxm_mwidle_end = 0; // volatile-ok: shared by the threads, ADXM_SetupThrd keeps its stores in order
OSThread adxm_mwidle_thread = {0};
s32 adxm_usridle_end = 0;
OSThread adxm_usridle_thread = {0};
volatile s32 adxm_safe_act = 0; // volatile-ok: adxm_safe_proc reads it in every pass
volatile s32 adxm_safe_end = 0; // volatile-ok: shared by the threads, ADXM_SetupThrd keeps its stores in order
volatile s32 adxm_vsync_act = 0; // volatile-ok: shared by the threads, ADXM_SetupThrd keeps its stores in order
volatile s32 adxm_vsync_end = 0; // volatile-ok: shared by the threads, ADXM_SetupThrd keeps its stores in order
volatile s32 adxm_fs_act = 0; // volatile-ok: shared by the threads, ADXM_SetupThrd keeps its stores in order
volatile s32 adxm_fs_end = 0; // volatile-ok: shared by the threads, ADXM_SetupThrd keeps its stores in order
volatile s32 adxm_mwidle_act = 0; // volatile-ok: shared by the threads, ADXM_SetupThrd keeps its stores in order
s32 adxm_usrvsync_act = 0;
s32 adxm_usridle_act = 0;
u8 adxm_stack_safe[ADXM_STACK_SIZE_SAFE] = {0};
OSThread adxm_vsync_thread = {0};
u8 adxm_stack_vsync[ADXM_STACK_SIZE] = {0};
OSThread adxm_fs_thread = {0};
u8 adxm_stack_fs[ADXM_STACK_SIZE] = {0};
u8 adxm_stack_mwidle[ADXM_STACK_SIZE] = {0};
OSThread* adxm_main_thread = NULL;
s32 adxm_main_thread_def_prio = 0;
u8 adxm_stack_usrvsync[0x1000] = {0};
u8 adxm_stack_usridle[0x1000] = {0};
OSThread adxm_usrvsync_thread = {0};
s32 adxm_usrvsync_end = 0;
s32 adxm_wii_framework = 0;

void ADXM_WaitVsync(void) { VIWaitForRetrace(); }

s32 ADXM_ExecMain(void) { return ADXMNG_CallMainServerFunctions(); }

void ADXM_Lock(void) { SVM_Lock(); }

void ADXM_Unlock(void) { SVM_Unlock(); }

void adxm_lock(void* obj) {
    if (adxm_lock_level == 0) {
        BOOL irq;
        OSThread* thread;
        s32 prio;

        irq = OSDisableInterrupts();
        OSDisableScheduler();
        adxm_set_prio = 1;
        thread = OSGetCurrentThread();
        prio = OSGetThreadPriority(thread);
        OSSetThreadPriority(thread, adxm_save_tprm.prio_lock);
        adxm_cur_prio = prio;
        adxm_set_prio = 0;
        OSEnableScheduler();
        OSRestoreInterrupts(irq);
        OSResumeThread(&adxm_safe_thread);
    }
    adxm_lock_level++;
}

void adxm_unlock(void* obj) {
    adxm_lock_level--;
    if (adxm_lock_level == 0) {
        OSThread* thread = OSGetCurrentThread();
        OSSuspendThread(&adxm_safe_thread);
        OSSetThreadPriority(thread, adxm_cur_prio);
    }
}

// Raises the idle thread until it passes its border and clears the flag.
void adxm_goto_mwidle_border(void* obj) {
    s32 prio;
    s32 i;

    if (adxm_mwidle_end == 1)
        return;
    adxm_goto_border_flag = 1;
    prio = adxm_save_tprm.prio_mwidle;
    OSSetThreadPriority(&adxm_mwidle_thread, adxm_save_tprm.prio_lock);
    for (i = 0; i < ADXM_SPIN_MAX; i++) {
        OSResumeThread(&adxm_mwidle_thread);
        if (adxm_goto_border_flag == 0)
            break;
    }
    if (i == ADXM_SPIN_MAX)
        SVM_CallErr1("1060102: Internal Error: adxm_goto_mwidle_border");
    OSSetThreadPriority(&adxm_mwidle_thread, prio);
}

void adxm_safe_proc(void* arg) {
    while (adxm_safe_act == 1) {
        adxm_safe_cnt++;
    }
    adxm_safe_end = 1;
}

void adxm_vsync_proc(void* arg) {
    while (adxm_vsync_act == 1) {
        VIWaitForRetrace();
        adxm_vsync_cnt++;
        adxt_vsync_cnt++;
        SVM_ExecSvrVsync();
        if (adxm_mwidle_end == 0) {
            OSResumeThread(&adxm_mwidle_thread);
            if (adxm_mwidle_sleep_cb.func != NULL)
                adxm_mwidle_sleep_cb.func(adxm_mwidle_sleep_cb.obj);
        }
    }
    adxm_vsync_end = 1;
}

void adxm_fs_proc(void* arg) {
    while (adxm_fs_act == 1) {
        VIWaitForRetrace();
        adxm_fs_cnt++;
        SVM_ExecSvrFs();
    }
    adxm_fs_end = 1;
}

void adxm_mwidle_proc(void* arg) {
    s32 busy;

    while (adxm_mwidle_act == 1) {
        adxm_mwidle_cnt++;
        busy = SVM_ExecSvrMwIdle();
        if (busy != 0 && adxm_goto_border_flag != 1)
            continue;
        if (adxm_goto_border_flag == 1) {
            adxm_goto_border_flag = 0;
            OSSetThreadPriority(&adxm_mwidle_thread, adxm_save_tprm.prio_mwidle);
        }
        if (adxm_mwidle_sleep_cb.func != NULL)
            adxm_mwidle_sleep_cb.func(adxm_mwidle_sleep_cb.obj);
        if (busy == 0 && adxm_init_ex == 1)
            OSResumeThread(&adxm_usridle_thread);
        OSSuspendThread(&adxm_mwidle_thread);
    }
    adxm_mwidle_end = 1;
}

void ADXM_SetCbErr(void (*func)(void* obj, const char* msg), void* obj) { SVM_SetCbErr(func, obj); }

void adxm_create_base_thread(void) {
    OSCreateThread(&adxm_safe_thread, (OSThreadFunc)adxm_safe_proc, NULL,
                   adxm_stack_safe + sizeof(adxm_stack_safe), sizeof(adxm_stack_safe),
                   adxm_save_tprm.prio_safe, 1);
    OSCreateThread(&adxm_vsync_thread, (OSThreadFunc)adxm_vsync_proc, NULL,
                   adxm_stack_vsync + sizeof(adxm_stack_vsync), sizeof(adxm_stack_vsync),
                   adxm_save_tprm.prio_vsync, 1);
    OSCreateThread(&adxm_fs_thread, (OSThreadFunc)adxm_fs_proc, NULL,
                   adxm_stack_fs + sizeof(adxm_stack_fs), sizeof(adxm_stack_fs),
                   adxm_save_tprm.prio_fs, 1);
    OSCreateThread(&adxm_mwidle_thread, (OSThreadFunc)adxm_mwidle_proc, NULL,
                   adxm_stack_mwidle + sizeof(adxm_stack_mwidle), sizeof(adxm_stack_mwidle),
                   adxm_save_tprm.prio_mwidle, 1);
    adxm_main_thread = OSGetCurrentThread();
    if (adxm_save_tprm.prio_main != ADXM_PRIO_MAIN_DFLT) {
        BOOL irq;
        s32 prio;

        irq = OSDisableInterrupts();
        OSDisableScheduler();
        adxm_set_prio = 1;
        prio = OSGetThreadPriority(adxm_main_thread);
        /* bug-for-bug: sets the priority it just read, not prio_main */
        OSSetThreadPriority(adxm_main_thread, prio);
        adxm_main_thread_def_prio = prio;
        adxm_set_prio = 0;
        OSEnableScheduler();
        OSRestoreInterrupts(irq);
    }
}

void ADXM_SetupThrd(ADXM_TPRM* tprm) {
    adxwii_build;
    if (adxm_init_level == 0) {
        SVM_Init();
        SVM_SetCbLock(adxm_lock, NULL);
        SVM_SetCbUnlock(adxm_unlock, NULL);
        if (tprm == NULL) {
            adxm_save_tprm.prio_main = ADXM_PRIO_MAIN_DFLT;
            adxm_save_tprm.prio_lock = 1;
            adxm_save_tprm.prio_safe = 8;
            adxm_save_tprm.prio_vsync = 12;
            adxm_save_tprm.prio_fs = 14;
            adxm_save_tprm.prio_mwidle = 24;
        } else {
            adxm_save_tprm.prio_main = tprm->prio_main;
            adxm_save_tprm.prio_lock = tprm->prio_lock;
            adxm_save_tprm.prio_safe = tprm->prio_safe;
            adxm_save_tprm.prio_vsync = tprm->prio_vsync;
            adxm_save_tprm.prio_fs = tprm->prio_fs;
            adxm_save_tprm.prio_mwidle = tprm->prio_mwidle;
        }
        adxm_create_base_thread();
        adxm_fs_act = 1;
        adxm_mwidle_act = 1;
        adxm_vsync_act = 1;
        adxm_safe_act = 1;
        adxm_fs_end = 0;
        adxm_mwidle_end = 0;
        adxm_vsync_end = 0;
        adxm_safe_end = 0;
        adxm_set_prio = 0;
        OSResumeThread(&adxm_vsync_thread);
        OSResumeThread(&adxm_fs_thread);
        OSResumeThread(&adxm_mwidle_thread);
        SVM_SetCbBdr(SVM_SVTYPE_MWIDLE, adxm_goto_mwidle_border, NULL);
    }
    adxm_init_level++;
}

s32 ADXM_IsSetupThrd(void) { return adxm_init_level != 0; }

// The last call stops the threads.
void ADXM_ShutdownThrd(void) {
    if (--adxm_init_level != 0)
        return;
    adxm_mwidle_act = 0;
    OSSetThreadPriority(&adxm_mwidle_thread, 1);
    while (adxm_mwidle_end == 0)
        OSResumeThread(&adxm_mwidle_thread);
    OSCancelThread(&adxm_vsync_thread);
    OSCancelThread(&adxm_fs_thread);
    adxm_safe_act = 0;
    OSResumeThread(&adxm_safe_thread);
    while (adxm_safe_end == 0)
        OSResumeThread(&adxm_safe_thread);
    if (adxm_save_tprm.prio_main != ADXM_PRIO_MAIN_DFLT) {
        BOOL irq = OSDisableInterrupts();
        OSDisableScheduler();
        adxm_set_prio = 1;
        OSSetThreadPriority(adxm_main_thread, adxm_main_thread_def_prio);
        adxm_set_prio = 0;
        OSEnableScheduler();
        OSRestoreInterrupts(irq);
    }
    SVM_Finish();
}

s32 ADXM_SetupFramework(s32 framework, ADXM_TPRM* tprm) {
    s32 mode = 2;
    s32 ret = 1;

    if (framework == ADXM_FRAMEWORK_SINGLE_THREAD)
        mode = 1;
    ADXMNG_SetFramework(mode);
    adxm_wii_framework = framework;
    switch (framework) {
    case ADXM_FRAMEWORK_MULTI_THREAD:
    case ADXM_FRAMEWORK_WII:
        ADXM_SetupThrd(tprm);
        break;
    case ADXM_FRAMEWORK_SINGLE_THREAD:
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

s32 ADXM_ShutdownFramework(void) {
    s32 ret = 1;

    switch (adxm_wii_framework) {
    case ADXM_FRAMEWORK_MULTI_THREAD:
    case ADXM_FRAMEWORK_WII:
        ADXM_ShutdownThrd();
        break;
    case ADXM_FRAMEWORK_SINGLE_THREAD:
        break;
    default:
        ret = 0;
        break;
    }
    ADXMNG_SetFramework(-1);
    return ret;
}

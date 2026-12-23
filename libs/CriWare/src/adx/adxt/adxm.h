#ifndef CRIWARE_ADXM_H
#define CRIWARE_ADXM_H

#include <types.h>

/* ADXM: the threads of the middleware. ADXMNG: how the application runs it. */
enum {
    ADXM_FRAMEWORK_MULTI_THREAD = 0,
    ADXM_FRAMEWORK_SINGLE_THREAD = 1,
    ADXM_FRAMEWORK_WII = 2 /* name-guess: the value the game passes; same as 0 */
};

/* Priorities of the threads (ADXM_SetupThrd) */
typedef struct ADXM_TPRM {
    s32 prio_lock;   /* 0x00 of a thread inside ADXM_Lock */
    s32 prio_safe;   /* 0x04 */
    s32 prio_vsync;  /* 0x08 */
    s32 prio_fs;     /* 0x0C */
    s32 prio_main;   /* 0x10 */
    s32 prio_mwidle; /* 0x14 */
} ADXM_TPRM;

void ADXM_WaitVsync(void);
s32 ADXM_ExecMain(void);
void ADXM_Lock(void);
void ADXM_Unlock(void);
void ADXM_SetCbErr(void (*func)(void* obj, const char* msg), void* obj);
void ADXM_SetupThrd(ADXM_TPRM* tprm);
void ADXM_ShutdownThrd(void);
s32 ADXM_IsSetupThrd(void);
s32 ADXM_SetupFramework(s32 framework, ADXM_TPRM* tprm);
s32 ADXM_ShutdownFramework(void);

void ADXMNG_SetFramework(s32 framework);
s32 ADXMNG_CallMainServerFunctions(void);

#endif

#ifndef CRIWARE_ADXM_H
#define CRIWARE_ADXM_H

#include <types.h>
#include "libs/CriWare/include/criware/cri_adxt.h"

/* ADXM: the threads of the middleware. ADXMNG: how the application runs it. */
/* Priorities of the threads (ADXM_SetupThrd) */
struct ADXM_TPRM {
    s32 prio_lock;   /* 0x00 of a thread inside ADXM_Lock */
    s32 prio_safe;   /* 0x04 */
    s32 prio_vsync;  /* 0x08 */
    s32 prio_fs;     /* 0x0C */
    s32 prio_main;   /* 0x10 */
    s32 prio_mwidle; /* 0x14 */
};

void ADXM_WaitVsync(void);
void ADXM_Lock(void);
void ADXM_Unlock(void);
void ADXM_SetupThrd(ADXM_TPRM* tprm);
void ADXM_ShutdownThrd(void);
s32 ADXM_IsSetupThrd(void);

void ADXMNG_SetFramework(s32 framework);
s32 ADXMNG_CallMainServerFunctions(void);

#endif

#ifndef CRI_PUBLIC_ADXT_H
#define CRI_PUBLIC_ADXT_H

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ADXT: streamed ADX and AHX sound.  ADXM: how the application runs the
 * middleware. */

typedef struct ADXT ADXT;
typedef struct ADXM_TPRM ADXM_TPRM;

/* ADXT_GetStat() */
#define ADXT_STAT_STOP 0
#define ADXT_STAT_DECINFO 1    /* waiting for the header */
#define ADXT_STAT_PREP 2       /* filling the output buffer */
#define ADXT_STAT_PLAYING 3
#define ADXT_STAT_DECEND 4     /* all decoded, still sounding */
#define ADXT_STAT_PLAYEND 5
#define ADXT_STAT_ERROR 6

/* ADXM_SetupFramework() */
enum {
    ADXM_FRAMEWORK_MULTI_THREAD = 0,
    ADXM_FRAMEWORK_SINGLE_THREAD = 1,
    ADXM_FRAMEWORK_WII = 2 /* name-guess: the value the game passes; same as 0 */
};

void ADXT_Init(void);
void ADXT_Finish(void);
ADXT* ADXT_Create(s32 maxChan, void* work, s32 workSize);
void ADXT_Destroy(ADXT* adxt);
void ADXT_StartAfs(ADXT* adxt, s32 ptid, s32 flid);
void ADXT_StartFnameRange(ADXT* adxt, const char* fname);
void ADXT_Pause(ADXT* adxt, s32 sw);
s32 ADXT_GetStat(ADXT* adxt);
s32 ADXT_GetTimeReal(ADXT* adxt);
void ADXT_SetOutVol(ADXT* adxt, s32 vol);
void ADXT_SetOutPan(ADXT* adxt, s32 ch, s32 pan);
void ADXT_SetSvrFreq(ADXT* adxt, s32 freq);
void ADXT_SetDefSvrFreq(s32 freq);
void ADXT_AttachAhx(ADXT* adxt, void* work, s32 workSize);
void ADXT_DetachAhx(ADXT* adxt);

s32 ADXM_SetupFramework(s32 framework, ADXM_TPRM* tprm);
s32 ADXM_ShutdownFramework(void);
s32 ADXM_ExecMain(void);
void ADXM_SetCbErr(void (*func)(void* obj, const char* msg), void* obj);
void ADXWII_SetupDvdFs(int media);

#ifdef __cplusplus
}
#endif
#endif

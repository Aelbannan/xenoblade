#ifndef CRIWARE_LSC_H
#define CRIWARE_LSC_H

#include <types.h>
#include "libs/CriWare/src/adx/adxt/adx_stmc.h"
#include "libs/CriWare/src/adx/sj/sj.h"

/* LSC ("link stream controller"): plays the files entered into it one after
 * the other through one ADXSTM. */

#define LSC_MAX_OBJ 32
#define LSC_MAX_STM 16

/* LSC_OBJ.stat */
#define LSC_STAT_STOP 0
#define LSC_STAT_WAIT 1    /* started, nothing entered */
#define LSC_STAT_EXEC 2
#define LSC_STAT_ERR  3

/* LSC_STM.stat */
#define LSC_STM_STAT_WAIT 0
#define LSC_STM_STAT_READ 1
#define LSC_STM_STAT_END  2

/* One entered file */
typedef struct LSC_STM {
    s32 id;                /* 0x00 number of the entry, wraps at 0x7FFFFFFF */
    char* fname;           /* 0x04 */
    u32 sum;               /* 0x08 sum of the characters of fname when it was entered */
    void* dir;             /* 0x0c directory record, see ADXSTM_BindFileNw() */
    s32 ofst;              /* 0x10 first sector */
    s32 nsct;              /* 0x14 sectors, 0xFFFFF = all */
    s32 stat;              /* 0x18 LSC_STM_STAT_* */
    s32 rdSct;             /* 0x1c sectors read */
} LSC_STM;                 /* 0x20 */

typedef struct LSC_OBJ {
    s8 used;               /* 0x00 1 = handle in use */
    s8 stat;               /* 0x01 LSC_STAT_* */
    s8 rdFlag;             /* 0x02 1 = the ADXSTM has been started */
    s8 lpFlag;             /* 0x03 1 = enter a file again when it ends */
    s8 pause;              /* 0x04 */
    SJ sj;                 /* 0x08 stream joint the data goes to */
    void* field_0x0c;      /* 0x0c */
    s32 field_0x10;        /* 0x10 */
    s32 flowLimit;         /* 0x14 keep reading below this many bytes */
    s32 bufSiz;            /* 0x18 size of the stream joint */
    s32 wrIdx;             /* 0x1c stm[] entry the next file goes to */
    s32 rdIdx;             /* 0x20 stm[] entry in use */
    s32 numStm;            /* 0x24 files entered and not finished */
    ADXSTM* adxstm;        /* 0x28 */
    s32 nsct;              /* 0x2c sectors of the file in use */
    s32 field_0x30;        /* 0x30 */
    s32 field_0x34;        /* 0x34 */
    LSC_STM stm[LSC_MAX_STM]; /* 0x38 ring */
} LSC_OBJ;                 /* 0x238 */

typedef LSC_OBJ LSC;

extern LSC_OBJ lsc_obj[LSC_MAX_OBJ];

/* lsc.c */
LSC* LSC_Create(SJ sj);
void LSC_Destroy(LSC* lsc);
void LSC_SetStmHndl(LSC* lsc, ADXSTM* stm);
s32 LSC_EntryFname(LSC* lsc, char* fname);
s32 LSC_EntryFileRange(LSC* lsc, char* fname, void* dir, s32 ofst, s32 nsct);
void LSC_Start(LSC* lsc);
void LSC_Stop(LSC* lsc);
void LSC_Pause(LSC* lsc, s32 sw);
void LSC_ExecServer(void);
s32 LSC_GetStat(LSC* lsc);
s32 LSC_GetNumStm(LSC* lsc);
void LSC_SetFlowLimit(LSC* lsc, s32 min);
void LSC_CallStatFunc(void);
void LSC_SetLpFlg(LSC* lsc, s32 flg);

/* lsc_svr.c */
void lsc_ExecHndl(LSC* lsc);

/* lsc_err.c */
void LSC_EntryErrFunc(void (*func)(void* obj, const char* msg), void* obj);
void LSC_CallErrFunc_(const char* fmt, ...);

/* lsc_crs.c, the argument is the interrupt state on other targets */
void LSC_Enter(void);
void LSC_Leave(void);
void LSC_LockCrs(s32* crs);
void LSC_UnlockCrs(s32* crs);

/* lsc_ini.c */
void LSC_Init(void);
void LSC_Finish(void);

#endif

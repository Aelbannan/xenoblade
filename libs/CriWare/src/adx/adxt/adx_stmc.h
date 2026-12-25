#ifndef CRIWARE_ADX_STMC_H
#define CRIWARE_ADX_STMC_H

#include <types.h>
#include "libs/CriWare/src/adx/cvfs/cri_cvfs.h"
#include "libs/CriWare/src/adx/sj/sj.h"

/* ADXSTM.stat */
#define ADXSTM_STAT_STOP 1
#define ADXSTM_STAT_EXEC 2
#define ADXSTM_STAT_END  3
#define ADXSTM_STAT_ERR  4

/* One of the 40 file streams of adx_stmc.c.  Positions and sizes are in
 * 2048-byte sectors unless noted. */
typedef struct ADXSTM_OBJ {
    s8   used;             /* 0x00 1 = handle in use */
    s8   stat;             /* 0x01 ADXSTM_STAT_* */
    s8   rdFlag;           /* 0x02 1 = a read request is running */
    s8   rtim;             /* 0x03 1 = taken from the real-time handles */
    SJ   sj;               /* 0x04 stream joint the data goes to */
    CVFS_HNDL* fp;         /* 0x08 cvFs file handle */
    s32  ofst;             /* 0x0c first sector of the stream in the file */
    s64  fsize;            /* 0x10 stream length in bytes */
    s32  numSct;           /* 0x18 stream length */
    s32  maxBuf;           /* 0x1c largest chunk to fill, in bytes */
    s32  minBuf;           /* 0x20 keep reading while less than this is buffered, in bytes */
    s32  rdSct;            /* 0x24 sectors of the running request */
    SJCK ck;               /* 0x28 chunk the running request fills */
    s32  reqRdSct;         /* 0x30 largest read request */
    s32  eosSct;           /* 0x34 sector at which eosFunc is called */
    s32  rdByte;           /* 0x38 bytes read since the start */
    void (*eosFunc)(void* obj); /* 0x3c */
    void* eosObj;          /* 0x40 */
    s32  bufSize;          /* 0x44 size of the stream joint in bytes */
    s8   pause;            /* 0x48 */
    s8   openReq;          /* 0x49 */
    s8   closeReq;         /* 0x4a */
    s8   startReq;         /* 0x4b */
    s8   stopReq;          /* 0x4c */
    s8   opened;           /* 0x4d */
    s32  rtryCnt;          /* 0x50 failed reads in a row */
    const char* fname;     /* 0x54 */
    void* dir;             /* 0x58 directory record handed to cvFsOpen */
    s32  curSct;           /* 0x5c read position */
    s32  maxRdSct;         /* 0x60 sectors to read, 0xFFFFF = all */
    s32  field_0x64;       /* 0x64 */
} ADXSTM_OBJ;              /* 0x68 */

typedef ADXSTM_OBJ ADXSTM;

s32 ADXSTM_Init(void);
void ADXSTM_Finish(void);
void ADXSTMF_SetupHandleMember(ADXSTM* stm, CVFS_HNDL* fp, s32 ofst, s32 fsize, SJ sj);
ADXSTM* ADXSTM_Create(SJ sj, s32 prio);
void ADXSTM_Destroy(ADXSTM* stm);
void ADXSTM_BindFileNw(ADXSTM* stm, const char* fname, void* dir, s32 ofst, s64 fsize);
void ADXSTM_ReleaseFileNw(ADXSTM* stm);
void ADXSTM_ReleaseFile(ADXSTM* stm);
s32 ADXSTM_IsOpened(ADXSTM* stm);
s32 ADXSTM_IsOpenReq(ADXSTM* stm);
s32 ADXSTM_GetStat(ADXSTM* stm);
s32 ADXSTM_Seek(ADXSTM* stm, s32 sct);
s32 ADXSTM_Tell(ADXSTM* stm);
s32 ADXSTM_Start(ADXSTM* stm);
s32 ADXSTM_Start2(ADXSTM* stm, s32 nsct);
void ADXSTM_StopNw(ADXSTM* stm);
void ADXSTM_Stop(ADXSTM* stm);
void ADXSTM_EntryEosFunc(ADXSTM* stm, void (*func)(void* obj), void* obj);
void ADXSTM_SetEos(ADXSTM* stm, s32 sct);
void ADXSTM_ExecServer(void);
void ADXSTM_ExecFsSvr(void);
void ADXSTM_ExecFsIdle(void);
s32 ADXSTM_SetBufSize(ADXSTM* stm, s32 min, s32 max);
s32 ADXSTM_SetReqRdSize(ADXSTM* stm, s32 nsct);
s32 ADXSTM_GetFileLen(ADXSTM* stm);
s64 ADXSTM_GetFileLen64(ADXSTM* stm);
s32 ADXSTM_GetFileSct(ADXSTM* stm);
void ADXSTM_SetPause(ADXSTM* stm, s32 sw);
void ADXSTM_SetSj(ADXSTM* stm, SJ sj);
s32 ADXSTM_IsOpenedFile(ADXSTM* stm);

#endif

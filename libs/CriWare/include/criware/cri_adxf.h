#ifndef CRI_PUBLIC_ADXF_H
#define CRI_PUBLIC_ADXF_H

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ADXF: files and AFS archives ("partitions") */

typedef struct ADXF ADXF;
typedef struct ADXF_PTINFO ADXF_PTINFO;

/* ADXF_GetNumReqSct(), ADXF_GetPtStat(); ADXF.stat and adxf_ldptnw_last_stat */
#define ADXF_STAT_STOP      1
#define ADXF_STAT_READING   2
#define ADXF_STAT_READEND   3
#define ADXF_STAT_ERROR     4

/* ADXF_Seek() */
#define ADXF_SEEK_SET 0
#define ADXF_SEEK_CUR 1
#define ADXF_SEEK_END 2

s32 ADXF_LoadPartitionNw(s32 ptid, const char* fname, void* dir, ADXF_PTINFO* ptinfo);
s32 ADXF_GetPtStat(s32 ptid);
ADXF* ADXF_OpenNw(const char* fname, void* dir);
s32 ADXF_IsOpened(ADXF* adxf);
void ADXF_Close(ADXF* adxf);
s32 ADXF_ReadNw(ADXF* adxf, s32 nsct, void* buf);
s32 ADXF_Stop(ADXF* adxf);
s32 ADXF_Seek(ADXF* adxf, s32 pos, s32 type);
s32 ADXF_GetFsizeSct(ADXF* adxf);
s32 ADXF_GetFsizeByte(ADXF* adxf);
s32 ADXF_GetNumReqSct(ADXF* adxf); /* the state in spite of the name */

#ifdef __cplusplus
}
#endif
#endif

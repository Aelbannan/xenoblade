#ifndef CRI_CVFS_H
#define CRI_CVFS_H

#include <types.h>

/* cvFs: file access through the devices registered by name (cri_cvfs.c) */
typedef void (*CVFS_ERRFN)(void* obj, const char* msg, s32 level);
struct CVFS_IF;                /* entry points of a device */

void cvFsEntryErrFunc(CVFS_ERRFN func, void* obj);
void cvFsAddDev(const char* name, struct CVFS_IF* (*getIf)(void), void* arg); /* arg is not used */
void cvFsSetDefDev(const char* name);
void cvFsExecServer(void);
void* cvFsOpen(const char* fname, void* dir, s32 mode);
void cvFsClose(void* fp);
s32 cvFsSeek(void* fp, s32 ofst, s32 origin);
s32 cvFsTell(void* fp);
s32 cvFsReqRd(void* fp, s32 nsct, void* buf);
void cvFsStopTr(void* fp);
s32 cvFsGetStat(void* fp);
s32 cvFsGetFileSize(const char* fname);
s32 cvFsIsAvailableRetry(void* fp);

#endif

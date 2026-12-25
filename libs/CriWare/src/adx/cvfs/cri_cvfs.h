#ifndef CRI_CVFS_H
#define CRI_CVFS_H

#include <types.h>

/* cvFs: file access through the devices registered by name (cri_cvfs.c) */
typedef void (*CVFS_ERRFN)(void* obj, const char* msg, s32 level);

/* Entry points of a device, NULL where it has none. hndl is what its Open() returned. */
typedef struct CVFS_IF {
    void (*ExecServer)(void);                               /* 0x00 */
    void (*EntryErrFunc)(CVFS_ERRFN func, void* obj);       /* 0x04 */
    s32 (*GetFileSize)(const char* fname);                  /* 0x08 */
    void* field_0x0C;                                       /* 0x0C */
    void* (*Open)(const char* fname, void* dir, s32 mode);  /* 0x10 */
    void (*Close)(void* hndl);                              /* 0x14 */
    s32 (*Seek)(void* hndl, s32 ofst, s32 origin);          /* 0x18 */
    s32 (*Tell)(void* hndl);                                /* 0x1C */
    s32 (*ReqRd)(void* hndl, s32 nsct, void* buf);          /* 0x20 */
    void* ReqWr;                                            /* 0x24 not used */
    void (*StopTr)(void* hndl);                             /* 0x28 */
    s32 (*GetStat)(void* hndl);                             /* 0x2C */
    s32 (*GetSctLen)(void* hndl);                           /* 0x30 */
    void (*SetSctLen)(void* hndl, s32 sctlen);              /* 0x34 */
    s32 (*GetNumTr)(void* hndl);                            /* 0x38 */
    void* ChangeDir;                                        /* 0x3C not used */
    s32 (*IsExistFile)(const char* fname);                  /* 0x40 */
    void* field_0x44[7];                                    /* 0x44 */
    s32 (*OptFn1)(void* hndl, s32 op, void* p1, void* p2);  /* 0x60 */
    void* OptFn2;                                           /* 0x64 not used */
} CVFS_IF;                                                  /* 0x68 */

typedef CVFS_IF* (*CVFS_GETIFFN)(void);

/* An open file (cri_cvfs.c) */
typedef struct CVFS_HNDL CVFS_HNDL;

void cvFsEntryErrFunc(CVFS_ERRFN func, void* obj);
void cvFsAddDev(const char* name, CVFS_GETIFFN getIf, void* arg); /* arg is not used, the callers pass NULL */
void cvFsSetDefDev(const char* name);
void cvFsExecServer(void);
CVFS_HNDL* cvFsOpen(const char* fname, void* dir, s32 mode);
void cvFsClose(CVFS_HNDL* fp);
s32 cvFsSeek(CVFS_HNDL* fp, s32 ofst, s32 origin);
s32 cvFsTell(CVFS_HNDL* fp);
s32 cvFsReqRd(CVFS_HNDL* fp, s32 nsct, void* buf);
void cvFsStopTr(CVFS_HNDL* fp);
s32 cvFsGetStat(CVFS_HNDL* fp);
s32 cvFsGetFileSize(const char* fname);
s32 cvFsIsAvailableRetry(CVFS_HNDL* fp);

#endif

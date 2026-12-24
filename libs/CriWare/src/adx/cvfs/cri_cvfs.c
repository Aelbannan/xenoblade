// CriWare cvFs -- device independent file system front end (Wii).
//
// cvFs keeps a table of registered devices; every device supplies an I/F
// table (CVFS_IF) of function pointers that cvFs dispatches the API calls to.

#include <harness_catalog.h>
#include <string.h>

extern void CRICRW_Strcpy(char *dst, s32 maxlen, const char *src);
extern s32 CRICRW_Sprintf(char *buf, s32 size, const char *fmt, ...);

#define CVFS_MAX_DEV 32
#define CVFS_MAX_HNDL 40
#define CVFS_DEVNAME_LEN 12
#define CVFS_NAME_MAX 0x129

#define CVFS_OP_CHKNAME 0x64
#define CVFS_OP_RETRY 0x190

typedef void (*CVFS_ERRFN)(void *arg, const char *msg, s32 level);

// Device I/F table.  A device registers a function returning a pointer to one
// of these (see cvFsAddDev); the entries cvFs itself dispatches are named.
typedef struct {
    void (*ExecServer)(void);                              // +0x00
    void (*EntryErrFunc)(void *fn, void *arg);             // +0x04
    s32 (*GetFileSize)(const char *fname);                 // +0x08
    void *unk0C;                                           // +0x0C
    void *(*Open)(const char *fname, s32 size, s32 mode);  // +0x10
    void (*Close)(void *work);                             // +0x14
    s32 (*Seek)(void *work, s32 offset, s32 origin);       // +0x18
    s32 (*Tell)(void *work);                               // +0x1C
    s32 (*ReqRd)(void *work, s32 size, void *buf);         // +0x20
    void *unk24;                                           // +0x24
    void (*StopTr)(void *work);                            // +0x28
    s32 (*GetStat)(void *work);                            // +0x2C
    s32 (*GetSctLen)(void *work);                          // +0x30
    void (*SetSctLen)(void *work, s32 sctlen);             // +0x34
    s32 (*GetNumTr)(void *work);                           // +0x38
    void *unk3C;                                           // +0x3C
    s32 (*IsExistFile)(const char *fname);                 // +0x40
    void *unk44[7];                                        // +0x44 .. +0x5C
    s32 (*OptFn1)(void *work, s32 op, void *p1, void *p2); // +0x60
    void *unk64;                                           // +0x64
} CVFS_IF;

// One registered device: the I/F table plus the (upper case) device name.
typedef struct {
    CVFS_IF *ifn;                  // +0x00
    char name[CVFS_DEVNAME_LEN];   // +0x04
} CVFS_DEV;

// An open file: the device I/F table plus the device's own work pointer.
typedef struct {
    CVFS_IF *ifn;  // +0x00
    void *work;    // +0x04
} CVFS_HNDL;

typedef CVFS_IF *(*CVFS_GETIFFN)(void);

static CVFS_ERRFN cvfs_errfn = NULL;
static void *cvfs_errobj = NULL;
s32 cvfs_init_cnt = 0; // the game links nothing that uses it
static CVFS_HNDL cvfs_obj[CVFS_MAX_HNDL] = {{0}};
static CVFS_DEV cvfs_tbl[CVFS_MAX_DEV] = {{0}};
static char cvfs_defdev[CVFS_DEVNAME_LEN] = {0};
static char add_dev_tmp[CVFS_NAME_MAX] = {0};

#define CVFS_ERR(text)                                                       \
    do {                                                                     \
        if (cvfs_errfn != NULL)                                             \
            cvfs_errfn(cvfs_errobj, (text), 0);                         \
    } while (0)

void getDevName(char *dev, char *name, const char *fname);

// Upper-case a device name in place (a trailing terminator included).
static inline void cvfs_upper(char *name) {
    u32 len = strlen(name) + 1;
    u32 i;
    for (i = 0; i < len; i++) {
        if (name[i] >= 'a' && name[i] <= 'z') name[i] = name[i] - 0x20;
    }
}

// Look a device up by (already upper-cased) name.
static inline CVFS_IF *cvfs_findDev(const char *name) {
    s32 len = strlen(name);
    u32 i;
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(name, cvfs_tbl[i].name, len) == 0) return cvfs_tbl[i].ifn;
    }
    return NULL;
}

// Is `name` the name of a registered device?
static inline s32 cvfs_isDev(const char *name, s32 len) {
    s32 i;
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(name, cvfs_tbl[i].name, len) == 0) return 1;
    }
    return 0;
}

// Fall back to the default device name when the caller passed none.
static inline void cvfs_setDefDev(char *name) {
    s32 len = strlen(cvfs_defdev);
    if (cvfs_defdev[0] == 0) {
        name[0] = 0;
    } else {
        memcpy(name, cvfs_defdev, len + 1);
    }
}

// Does the device want its name in front of the file name?
static inline s32 cvfs_isNeedDevName(const char *dev) {
    CVFS_IF *ifn = cvfs_findDev(dev);

    if (ifn == NULL) return 0;
    if (ifn->OptFn1 != NULL) return ifn->OptFn1(NULL, CVFS_OP_CHKNAME, NULL, NULL);
    return 0;
}

// Rewrite `name` to the "device:file" form when the device asks for it. The
// default device stands in for a missing name.
static inline void cvfs_addDevName(char *dev, char *name) {
    if (dev == NULL) dev = cvfs_defdev;
    if (cvfs_isNeedDevName(dev) == 1) {
        CRICRW_Strcpy(add_dev_tmp, CVFS_NAME_MAX, name);
        CRICRW_Sprintf(name, CVFS_NAME_MAX, "%s:%s", dev, add_dev_tmp);
    }
}

// Resolve the device named in `dev`, falling back to the default device; the
// file name then starts over from the caller's string.
static inline CVFS_IF *cvfs_getIfn(char *devp, char *name, const char *fname) {
    char *dev = devp;
    CVFS_IF *ifn;

    if (dev[0] == 0) {
        cvfs_setDefDev(dev);
        if (dev[0] == 0) return NULL;
    }
    cvfs_addDevName(dev, name);
    ifn = cvfs_findDev(dev);
    if (ifn == NULL) {
        cvfs_setDefDev(dev);
        ifn = cvfs_findDev(dev);
        if (ifn == NULL) return NULL;
        CRICRW_Strcpy(name, CVFS_NAME_MAX, fname);
    }
    return ifn;
}

void cvFsCallUsrErrFn(void) {
    if (cvfs_errfn == NULL) return;
    ((void (*)(void *))cvfs_errfn)(cvfs_errobj);
}

static CVFS_IF *cvfs_regDev(const char *name, CVFS_GETIFFN getifn) {
    CVFS_IF *ifn = getifn();
    s32 i;
    if (cvfs_findDev(name) != NULL) {
        return ifn;
    }
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (cvfs_tbl[i].name[0] == 0) break;
    }
    if (i == CVFS_MAX_DEV) {
        return NULL;
    }
    cvfs_tbl[i].ifn = ifn;
    memcpy(cvfs_tbl[i].name, name, strlen(name) + 1);
    return ifn;
}

void cvFsAddDev(const char *name, CVFS_GETIFFN getifn) {
    CVFS_IF *ifn;

    if (name == NULL) {
        CVFS_ERR("cvFsAddDev #1:illegal device name");
        return;
    }
    if (getifn == NULL) {
        CVFS_ERR("cvFsAddDev #2:illegal I/F func name");
        return;
    }
    cvfs_upper((char *)name);
    ifn = cvfs_regDev(name, getifn);
    if (ifn == NULL) {
        CVFS_ERR("cvFsAddDev #3:can not add device");
        return;
    }
    if (ifn->EntryErrFunc != NULL) ifn->EntryErrFunc(cvFsCallUsrErrFn, NULL);
}

// name-guess: these public cvFs entry points are named by their error
// messages; their parameter lists and checks are inferred from the same
// API family. They are dead-stripped by the game link.
void cvFsDelDev(void *a0) {
    if (a0 == NULL) CVFS_ERR("cvFsDelDev #1:illegal device name");
}

void cvFsSetDefDev(const char *name) {
    s32 len;

    if (name == NULL) {
        CVFS_ERR("cvFsSetDefDev #1:illegal device name");
        return;
    }
    len = strlen(name);
    if (len == 0) {
        cvfs_defdev[0] = 0;
        return;
    }
    cvfs_upper((char *)name);
    if (cvfs_isDev(name, len) == 1) {
        memcpy(cvfs_defdev, name, len + 1);
    } else {
        CVFS_ERR("cvFsSetDefDev #2:unknown device name");
    }
}

static inline void cvfs_freeHndl(CVFS_HNDL *hndl) {
    hndl->work = NULL;
    hndl->ifn = NULL;
}

static inline CVFS_HNDL *cvfs_allocHndl(void) {
    s32 i;

    for (i = 0; i < CVFS_MAX_HNDL; i++) {
        if (cvfs_obj[i].work == NULL) break;
    }
    return (i == CVFS_MAX_HNDL) ? NULL : &cvfs_obj[i];
}

void *cvFsOpen(const char *fname, s32 size, s32 mode) {
    char dev[CVFS_NAME_MAX];
    char name[CVFS_NAME_MAX];
    CVFS_HNDL *hndl;

    if (fname == NULL) {
        CVFS_ERR("cvFsOpen #1:illegal file name");
        return NULL;
    }
    getDevName(dev, name, fname);
    if (name[0] == 0) {
        CVFS_ERR("cvFsOpen #1:illegal file name");
        return NULL;
    }
    hndl = cvfs_allocHndl();
    if (hndl == NULL) {
        CVFS_ERR("cvFsOpen #3:can not allocate handle");
        return NULL;
    }
    hndl->ifn = cvfs_getIfn(dev, name, fname);
    if (dev == NULL) {
        cvfs_freeHndl(hndl);
        CVFS_ERR("cvFsOpen #2:illegal device name");
        return NULL;
    }
    if (hndl->ifn == NULL) {
        cvfs_freeHndl(hndl);
        CVFS_ERR("cvFsOpen #4:device not found");
        return NULL;
    }
    if (hndl->ifn->Open != NULL) {
        hndl->work = hndl->ifn->Open(name, size, mode);
    } else {
        cvfs_freeHndl(hndl);
        CVFS_ERR("cvFsOpen #5:vtbl error");
        return NULL;
    }
    if (hndl->work == NULL) {
        cvfs_freeHndl(hndl);
        CVFS_ERR("cvFsOpen #6:can not open file");
        return NULL;
    }
    return hndl;
}

// Split "device:file" into its device and file parts.
void getDevName(char *dev, char *name, const char *fname) {
    s32 i;
    s32 j;

    if (fname == NULL) return;
    for (i = 0; i < CVFS_NAME_MAX; i++) {
        if (fname[i] == ':' || fname[i] == 0) break;
        dev[i] = fname[i];
    }
    if (fname[i] == 0) {
        dev[i] = 0;
        memcpy(name, dev, strlen(dev) + 1);
        dev[0] = 0;
        return;
    }
    dev[i] = 0;
    i++;
    if (i == 2) {
        i = 0;
        dev[0] = 0;
    }
    for (j = i; j < CVFS_NAME_MAX; j++) {
        if (fname[j] == 0) break;
        name[j - i] = fname[j];
    }
    name[j - i] = 0;
    cvfs_upper(dev);
}

void cvFsClose(void *hndl) {
    CVFS_HNDL *h = (CVFS_HNDL *)hndl;

    if (h == NULL) {
        CVFS_ERR("cvFsClose #1:handle error");
        return;
    }
    if (h->ifn->Close != NULL) {
        h->ifn->Close(h->work);
        h->work = NULL;
        h->ifn = NULL;
    } else {
        CVFS_ERR("cvFsClose #2:vtbl error");
    }
}

s32 cvFsTell(void *hndl) {
    CVFS_HNDL *h = (CVFS_HNDL *)hndl;
    s32 ret;

    if (h == NULL) {
        CVFS_ERR("cvFsTell #1:handle error");
        return 0;
    }
    if (h->ifn->Tell != NULL) {
        ret = h->ifn->Tell(h->work);
    } else {
        ret = 0;
        CVFS_ERR("cvFsTell #2:vtbl error");
    }
    return ret;
}

s32 cvFsSeek(void *hndl, s32 offset, s32 origin) {
    CVFS_HNDL *h = (CVFS_HNDL *)hndl;
    s32 ret;

    if (h == NULL) {
        CVFS_ERR("cvFsSeek #1:handle error");
        return 0;
    }
    if (h->ifn->Seek != NULL) {
        ret = h->ifn->Seek(h->work, offset, origin);
    } else {
        ret = 0;
        CVFS_ERR("cvFsSeek #2:vtbl error");
    }
    return ret;
}

s32 cvFsReqRd(void *hndl, s32 size, void *buf) {
    CVFS_HNDL *h = (CVFS_HNDL *)hndl;
    s32 ret;

    if (h == NULL) {
        CVFS_ERR("cvFsReqRd #1:handle error");
        return 0;
    }
    if (h->ifn->ReqRd != NULL) {
        ret = h->ifn->ReqRd(h->work, size, buf);
    } else {
        ret = 0;
        CVFS_ERR("cvFsReqRd #2:vtbl error");
    }
    return ret;
}

// name-guess: these public cvFs entry points are named by their error
// messages; their parameter lists and checks are inferred from the same
// API family. They are dead-stripped by the game link.
void cvFsReqWr(void *a0, void *a1) {
    if (a0 == NULL) CVFS_ERR("cvFsReqWr #1:handle error");
    if (a1 == NULL) CVFS_ERR("cvFsReqWr #2:vtbl error");
}

void cvFsStopTr(void *hndl) {
    CVFS_HNDL *h = (CVFS_HNDL *)hndl;

    if (h == NULL) {
        CVFS_ERR("cvFsStopTr #1:handle error");
        return;
    }
    if (h->ifn->StopTr != NULL) {
        h->ifn->StopTr(h->work);
        return;
    }
    CVFS_ERR("cvFsStopTr #2:vtbl error");
}

void cvFsExecServer(void) {
    s32 i;

    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (cvfs_tbl[i].ifn != NULL) {
            if (cvfs_tbl[i].ifn->ExecServer != NULL)
                cvfs_tbl[i].ifn->ExecServer();
        }
    }
}

s32 cvFsGetStat(void *hndl) {
    CVFS_HNDL *h = (CVFS_HNDL *)hndl;
    s32 ret = 3;

    if (h == NULL) {
        CVFS_ERR("cvFsGetStat #1:handle error");
        return 3;
    }
    if (h->ifn->GetStat != NULL) {
        ret = h->ifn->GetStat(h->work);
    } else {
        CVFS_ERR("cvFsGetStat #2:vtbl error");
    }
    return ret;
}

s32 cvFsGetFileSize(const char *fname) {
    char dev[CVFS_NAME_MAX];
    char name[CVFS_NAME_MAX];
    CVFS_IF *ifn;

    if (fname == NULL) {
        CVFS_ERR("cvFsGetFileSize #1:illegal file name");
        return 0;
    }
    getDevName(dev, name, fname);
    if (name[0] == 0) {
        CVFS_ERR("cvFsGetFileSize #1:illegal file name");
        return 0;
    }
    ifn = cvfs_getIfn(dev, name, fname);
    if (dev == NULL) {
        CVFS_ERR("cvFsGetFileSize #2:illegal device name");
    }
    if (ifn == NULL) {
        CVFS_ERR("cvFsGetFileSize #3:device not found");
    }
    if (ifn->GetFileSize != NULL) {
        return ifn->GetFileSize(name);
    } else {
        CVFS_ERR("cvFsGetFileSize #4:vtbl error");
        return 0;
    }
}

// name-guess: these public cvFs entry points are named by their error
// messages; their parameter lists and checks are inferred from the same
// API family. They are dead-stripped by the game link.
void cvFsGetFileSizeEx(void *a0, void *a1, void *a2, void *a3) {
    if (a0 == NULL) CVFS_ERR("cvFsGetFileSizeEx #1:illegal file name");
    if (a1 == NULL) CVFS_ERR("cvFsGetFileSizeEx #2:illegal device name");
    if (a2 == NULL) CVFS_ERR("cvFsGetFileSizeEx #3:device not found");
    if (a3 == NULL) CVFS_ERR("cvFsGetFileSizeEx #4:vtbl error");
}

void cvFsGetFileSizeByHndl(void *a0, void *a1) {
    if (a0 == NULL) CVFS_ERR("cvFsGetFileSizeByHndl #1:illegal file handle");
    if (a1 == NULL) CVFS_ERR("cvFsGetFileSizeByHndl #2:command not found");
}

void cvFsIsFileOpened(void *a0) {
    if (a0 == NULL) CVFS_ERR("cvFsIsFileOpened #1:illegal file handle");
}

void cvFsGetFreeSize(void *a0, void *a1) {
    if (a0 == NULL) CVFS_ERR("cvFsGetFreeSize #5:device not found");
    if (a1 == NULL) CVFS_ERR("cvFsGetFreeSize #6:vtbl error");
}

void cvFsGetSctLen(void *a0, void *a1) {
    if (a0 == NULL) CVFS_ERR("cvFsGetSctLen #1:handle error");
    if (a1 == NULL) CVFS_ERR("cvFsGetSctLen #2:vtbl error");
}

void cvFsSetSctLen(void *a0, void *a1) {
    if (a0 == NULL) CVFS_ERR("cvFsSetSctLen #3:handle error");
    if (a1 == NULL) CVFS_ERR("cvFsSetSctLen #4:vtbl error");
}

void cvFsGetNumTr(void *a0, void *a1) {
    if (a0 == NULL) CVFS_ERR("cvFsGetNumTr #1:handle error");
    if (a1 == NULL) CVFS_ERR("cvFsGetNumTr #2:vtbl error");
}

void cvFsChangeDir(void *a0, void *a1, void *a2, void *a3) {
    if (a0 == NULL) CVFS_ERR("cvFsChangeDir #1:illegal directory name");
    if (a1 == NULL) CVFS_ERR("cvFsChangeDir #2:illegal device name");
    if (a2 == NULL) CVFS_ERR("cvFsChangeDir #3:device not found");
    if (a3 == NULL) CVFS_ERR("cvFsChangeDir #4:vtbl error");
}

void cvFsIsExistFile(void *a0, void *a1, void *a2, void *a3) {
    if (a0 == NULL) CVFS_ERR("cvFsIsExistFile #1:illegal file name");
    if (a1 == NULL) CVFS_ERR("cvFsIsExistFile #2:illegal device name");
    if (a2 == NULL) CVFS_ERR("cvFsIsExistFile #3:device not found");
    if (a3 == NULL) CVFS_ERR("cvFsIsExistFile #4:vtbl error");
}

void cvFsGetMaxByteRate(void *a0, void *a1) {
    if (a0 == NULL) CVFS_ERR("cvFsGetMaxByteRate #1:handle error");
    if (a1 == NULL) CVFS_ERR("cvFsGetMaxByteRate #2:vtbl error");
}

void cvFsMakeDir(void *a0, void *a1, void *a2, void *a3) {
    if (a0 == NULL) CVFS_ERR("cvFsMakeDir #1:illegal directory name");
    if (a1 == NULL) CVFS_ERR("cvFsMakeDir #2:illegal device name");
    if (a2 == NULL) CVFS_ERR("cvFsMakeDir #3:device not found");
    if (a3 == NULL) CVFS_ERR("cvFsMakeDir #4:vtbl error");
}

void cvFsRemoveDir(void *a0, void *a1, void *a2, void *a3) {
    if (a0 == NULL) CVFS_ERR("cvFsRemoveDir #1:illegal directory name");
    if (a1 == NULL) CVFS_ERR("cvFsRemoveDir #2:illegal device name");
    if (a2 == NULL) CVFS_ERR("cvFsRemoveDir #3:device not found");
    if (a3 == NULL) CVFS_ERR("cvFsRemoveDir #4:vtbl error");
}

void cvFsDeleteFile(void *a0, void *a1, void *a2, void *a3) {
    if (a0 == NULL) CVFS_ERR("cvFsDeleteFile #1:illegal file name");
    if (a1 == NULL) CVFS_ERR("cvFsDeleteFile #2:illegal device name");
    if (a2 == NULL) CVFS_ERR("cvFsDeleteFile #3:device not found");
    if (a3 == NULL) CVFS_ERR("cvFsDeleteFile #4:vtbl error");
}

void cvFsGetDevName(void *a0) {
    if (a0 == NULL) CVFS_ERR("cvFsGetDevName #1:vtbl error");
}

void cvFsOptFn1(void *a0, void *a1) {
    if (a0 == NULL) CVFS_ERR("cvFsOptFn1 #1:handle error");
    if (a1 == NULL) CVFS_ERR("cvFsOptFn1 #2:vtbl error");
}

void cvFsOptFn2(void *a0, void *a1) {
    if (a0 == NULL) CVFS_ERR("cvFsOptFn2 #1:handle error");
    if (a1 == NULL) CVFS_ERR("cvFsOptFn2 #2:vtbl error");
}

void cvFsSetCurVolume(void *a0, void *a1, void *a2) {
    if (a0 == NULL) CVFS_ERR("cvFsSetCurVolume #1:illegal device name");
    if (a1 == NULL) CVFS_ERR("cvFsSetCurVolume #2:illegal image handle");
    if (a2 == NULL) CVFS_ERR("cvFsSetCurVolume #3:device not found");
}

void cvFsAddVolumeEx(void *a0, void *a1, void *a2, void *a3) {
    if (a0 == NULL) CVFS_ERR("cvFsAddVolumeEx #1:illegal device name");
    if (a1 == NULL) CVFS_ERR("cvFsAddVolumeEx #2:illegal volume name");
    if (a2 == NULL) CVFS_ERR("cvFsAddVolumeEx #3:illegal image handle");
    if (a3 == NULL) CVFS_ERR("cvFsAddVolumeEx #3:device not found");
}

void cvFsDelVolume(void *a0, void *a1, void *a2) {
    if (a0 == NULL) CVFS_ERR("cvFsDelVolume #1:illegal device name");
    if (a1 == NULL) CVFS_ERR("cvFsDelVolume #2:illegal volume name");
    if (a2 == NULL) CVFS_ERR("cvFsDelVolume #3:device not found");
}

void cvFsGetVolumeInfo(void *a0, void *a1, void *a2) {
    if (a0 == NULL) CVFS_ERR("cvFsGetVolumeInfo #1:illegal device name");
    if (a1 == NULL) CVFS_ERR("cvFsGetVolumeInfo #2:illegal volume name");
    if (a2 == NULL) CVFS_ERR("cvFsGetVolumeInfo #3:device not found");
}

void cvFsSetDefVol(void *a0, void *a1, void *a2) {
    if (a0 == NULL) CVFS_ERR("cvFsSetDefVol #1:illegal device name");
    if (a1 == NULL) CVFS_ERR("cvFsSetDefVol #2:illegal volume name");
    if (a2 == NULL) CVFS_ERR("cvFsSetDefVol #3:device not found");
}

void cvFsReqClose(void *a0) {
    if (a0 == NULL) CVFS_ERR("cvFsReqClose #1:illegal file handle");
}

void cvFsEntryErrFunc(CVFS_ERRFN fn, void *arg) {
    if (fn == NULL) {
        cvfs_errfn = NULL;
        cvfs_errobj = NULL;
    } else {
        cvfs_errfn = fn;
        cvfs_errobj = arg;
    }
}

s32 cvFsIsAvailableRetry(void *hndl) {
    CVFS_HNDL *h = (CVFS_HNDL *)hndl;

    if (h == NULL) {
        CVFS_ERR("cvFsIsAvailableRetry #1:illegal file handle");
        return 0;
    }
    if (h->ifn->OptFn1 != NULL)
        return h->ifn->OptFn1(h->work, CVFS_OP_RETRY, NULL, NULL);
    return 1;
}

// CriWare cvFs -- device independent file system front end (Wii).
//
// cvFs keeps a table of registered devices; every device supplies an I/F
// table (CVFS_IF) of function pointers that cvFs dispatches the API calls to.

#include <types.h>
#include <string.h>
#include "libs/CriWare/src/adx/cvfs/cri_cvfs.h"
#include "libs/CriWare/src/adx/std/cri_crw_std.h"

#define CVFS_MAX_DEV 32
#define CVFS_MAX_HNDL 40
#define CVFS_DEVNAME_LEN 12
#define CVFS_NAME_MAX 0x129

#define CVFS_OP_CHKNAME 0x64
#define CVFS_OP_RETRY 0x190

// One registered device: the I/F table plus the (upper case) device name.
typedef struct {
    CVFS_IF *ifn;                  // +0x00
    char name[CVFS_DEVNAME_LEN];   // +0x04
} CVFS_DEV;

// An open file: the device I/F table plus the device's own work pointer.
struct CVFS_HNDL {
    CVFS_IF *ifn;  // +0x00
    void *work;    // +0x04
};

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

CVFS_IF *addDevice(const char *name, CVFS_GETIFFN getifn);
void getDevName(char *dev, char *name, const char *fname);

// Upper-case a device name in place (a trailing terminator included).
static inline void cvfs_upper(const char *name) {
    char *p = (char *)name;
    u32 len = strlen(name);
    u32 i;
    for (i = 0; i < len + 1; i++) {
        if (p[i] >= 'a' && p[i] <= 'z') p[i] -= 0x20;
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

// The devices report their errors here.
void cvFsCallUsrErrFn(void *obj, const char *msg, s32 level) {
    if (cvfs_errfn == NULL) return;
    cvfs_errfn(cvfs_errobj, msg, level);
}

void cvFsAddDev(const char *name, CVFS_GETIFFN getifn, void *arg) {
    CVFS_IF *ifn;

    if (name == NULL) {
        CVFS_ERR("cvFsAddDev #1:illegal device name");
        return;
    }
    if (getifn == NULL) {
        CVFS_ERR("cvFsAddDev #2:illegal I/F func name");
        return;
    }
    ifn = addDevice(name, getifn);
    if (ifn == NULL) {
        CVFS_ERR("cvFsAddDev #3:can not add device");
        return;
    }
    if (ifn->EntryErrFunc != NULL) ifn->EntryErrFunc(cvFsCallUsrErrFn, NULL);
}

// Enter a device in the table under its upper-cased name, unless it is there already.
CVFS_IF *addDevice(const char *name, CVFS_GETIFFN getifn) {
    CVFS_IF *ifn;
    s32 i;

    cvfs_upper(name);
    ifn = getifn();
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

// name-guess: these public cvFs entry points are named by their error
// messages; their parameter lists and checks are inferred from the same
// API family. They are dead-stripped by the game link.
void cvFsDelDev(const char *devname) {
    if (devname == NULL) CVFS_ERR("cvFsDelDev #1:illegal device name");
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
    cvfs_upper(name);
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

CVFS_HNDL *cvFsOpen(const char *fname, void *dir, s32 mode) {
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
        hndl->work = hndl->ifn->Open(name, dir, mode);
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

void cvFsClose(CVFS_HNDL *hndl) {
    if (hndl == NULL) {
        CVFS_ERR("cvFsClose #1:handle error");
        return;
    }
    if (hndl->ifn->Close != NULL) {
        hndl->ifn->Close(hndl->work);
        hndl->work = NULL;
        hndl->ifn = NULL;
    } else {
        CVFS_ERR("cvFsClose #2:vtbl error");
    }
}

s32 cvFsTell(CVFS_HNDL *hndl) {
    s32 ret;

    if (hndl == NULL) {
        CVFS_ERR("cvFsTell #1:handle error");
        return 0;
    }
    if (hndl->ifn->Tell != NULL) {
        ret = hndl->ifn->Tell(hndl->work);
    } else {
        ret = 0;
        CVFS_ERR("cvFsTell #2:vtbl error");
    }
    return ret;
}

s32 cvFsSeek(CVFS_HNDL *hndl, s32 offset, s32 origin) {
    s32 ret;

    if (hndl == NULL) {
        CVFS_ERR("cvFsSeek #1:handle error");
        return 0;
    }
    if (hndl->ifn->Seek != NULL) {
        ret = hndl->ifn->Seek(hndl->work, offset, origin);
    } else {
        ret = 0;
        CVFS_ERR("cvFsSeek #2:vtbl error");
    }
    return ret;
}

s32 cvFsReqRd(CVFS_HNDL *hndl, s32 size, void *buf) {
    s32 ret;

    if (hndl == NULL) {
        CVFS_ERR("cvFsReqRd #1:handle error");
        return 0;
    }
    if (hndl->ifn->ReqRd != NULL) {
        ret = hndl->ifn->ReqRd(hndl->work, size, buf);
    } else {
        ret = 0;
        CVFS_ERR("cvFsReqRd #2:vtbl error");
    }
    return ret;
}

// name-guess: these public cvFs entry points are named by their error
// messages; their parameter lists and checks are inferred from the same
// API family. They are dead-stripped by the game link.
void cvFsReqWr(CVFS_HNDL *hndl, CVFS_IF *ifn) {
    if (hndl == NULL) CVFS_ERR("cvFsReqWr #1:handle error");
    if (ifn == NULL) CVFS_ERR("cvFsReqWr #2:vtbl error");
}

void cvFsStopTr(CVFS_HNDL *hndl) {
    if (hndl == NULL) {
        CVFS_ERR("cvFsStopTr #1:handle error");
        return;
    }
    if (hndl->ifn->StopTr != NULL) {
        hndl->ifn->StopTr(hndl->work);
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

s32 cvFsGetStat(CVFS_HNDL *hndl) {
    s32 ret = 3;

    if (hndl == NULL) {
        CVFS_ERR("cvFsGetStat #1:handle error");
        return 3;
    }
    if (hndl->ifn->GetStat != NULL) {
        ret = hndl->ifn->GetStat(hndl->work);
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
void cvFsGetFileSizeEx(const char *fname, const char *devname, void *dev, CVFS_IF *ifn) {
    if (fname == NULL) CVFS_ERR("cvFsGetFileSizeEx #1:illegal file name");
    if (devname == NULL) CVFS_ERR("cvFsGetFileSizeEx #2:illegal device name");
    if (dev == NULL) CVFS_ERR("cvFsGetFileSizeEx #3:device not found");
    if (ifn == NULL) CVFS_ERR("cvFsGetFileSizeEx #4:vtbl error");
}

void cvFsGetFileSizeByHndl(CVFS_HNDL *hndl, void *cmd) {
    if (hndl == NULL) CVFS_ERR("cvFsGetFileSizeByHndl #1:illegal file handle");
    if (cmd == NULL) CVFS_ERR("cvFsGetFileSizeByHndl #2:command not found");
}

void cvFsIsFileOpened(CVFS_HNDL *hndl) {
    if (hndl == NULL) CVFS_ERR("cvFsIsFileOpened #1:illegal file handle");
}

void cvFsGetFreeSize(void *dev, CVFS_IF *ifn) {
    if (dev == NULL) CVFS_ERR("cvFsGetFreeSize #5:device not found");
    if (ifn == NULL) CVFS_ERR("cvFsGetFreeSize #6:vtbl error");
}

void cvFsGetSctLen(CVFS_HNDL *hndl, CVFS_IF *ifn) {
    if (hndl == NULL) CVFS_ERR("cvFsGetSctLen #1:handle error");
    if (ifn == NULL) CVFS_ERR("cvFsGetSctLen #2:vtbl error");
}

void cvFsSetSctLen(CVFS_HNDL *hndl, CVFS_IF *ifn) {
    if (hndl == NULL) CVFS_ERR("cvFsSetSctLen #3:handle error");
    if (ifn == NULL) CVFS_ERR("cvFsSetSctLen #4:vtbl error");
}

void cvFsGetNumTr(CVFS_HNDL *hndl, CVFS_IF *ifn) {
    if (hndl == NULL) CVFS_ERR("cvFsGetNumTr #1:handle error");
    if (ifn == NULL) CVFS_ERR("cvFsGetNumTr #2:vtbl error");
}

void cvFsChangeDir(const char *dname, const char *devname, void *dev, CVFS_IF *ifn) {
    if (dname == NULL) CVFS_ERR("cvFsChangeDir #1:illegal directory name");
    if (devname == NULL) CVFS_ERR("cvFsChangeDir #2:illegal device name");
    if (dev == NULL) CVFS_ERR("cvFsChangeDir #3:device not found");
    if (ifn == NULL) CVFS_ERR("cvFsChangeDir #4:vtbl error");
}

void cvFsIsExistFile(const char *fname, const char *devname, void *dev, CVFS_IF *ifn) {
    if (fname == NULL) CVFS_ERR("cvFsIsExistFile #1:illegal file name");
    if (devname == NULL) CVFS_ERR("cvFsIsExistFile #2:illegal device name");
    if (dev == NULL) CVFS_ERR("cvFsIsExistFile #3:device not found");
    if (ifn == NULL) CVFS_ERR("cvFsIsExistFile #4:vtbl error");
}

void cvFsGetMaxByteRate(CVFS_HNDL *hndl, CVFS_IF *ifn) {
    if (hndl == NULL) CVFS_ERR("cvFsGetMaxByteRate #1:handle error");
    if (ifn == NULL) CVFS_ERR("cvFsGetMaxByteRate #2:vtbl error");
}

void cvFsMakeDir(const char *dname, const char *devname, void *dev, CVFS_IF *ifn) {
    if (dname == NULL) CVFS_ERR("cvFsMakeDir #1:illegal directory name");
    if (devname == NULL) CVFS_ERR("cvFsMakeDir #2:illegal device name");
    if (dev == NULL) CVFS_ERR("cvFsMakeDir #3:device not found");
    if (ifn == NULL) CVFS_ERR("cvFsMakeDir #4:vtbl error");
}

void cvFsRemoveDir(const char *dname, const char *devname, void *dev, CVFS_IF *ifn) {
    if (dname == NULL) CVFS_ERR("cvFsRemoveDir #1:illegal directory name");
    if (devname == NULL) CVFS_ERR("cvFsRemoveDir #2:illegal device name");
    if (dev == NULL) CVFS_ERR("cvFsRemoveDir #3:device not found");
    if (ifn == NULL) CVFS_ERR("cvFsRemoveDir #4:vtbl error");
}

void cvFsDeleteFile(const char *fname, const char *devname, void *dev, CVFS_IF *ifn) {
    if (fname == NULL) CVFS_ERR("cvFsDeleteFile #1:illegal file name");
    if (devname == NULL) CVFS_ERR("cvFsDeleteFile #2:illegal device name");
    if (dev == NULL) CVFS_ERR("cvFsDeleteFile #3:device not found");
    if (ifn == NULL) CVFS_ERR("cvFsDeleteFile #4:vtbl error");
}

void cvFsGetDevName(CVFS_IF *ifn) {
    if (ifn == NULL) CVFS_ERR("cvFsGetDevName #1:vtbl error");
}

void cvFsOptFn1(CVFS_HNDL *hndl, CVFS_IF *ifn) {
    if (hndl == NULL) CVFS_ERR("cvFsOptFn1 #1:handle error");
    if (ifn == NULL) CVFS_ERR("cvFsOptFn1 #2:vtbl error");
}

void cvFsOptFn2(CVFS_HNDL *hndl, CVFS_IF *ifn) {
    if (hndl == NULL) CVFS_ERR("cvFsOptFn2 #1:handle error");
    if (ifn == NULL) CVFS_ERR("cvFsOptFn2 #2:vtbl error");
}

void cvFsSetCurVolume(const char *devname, void *img, void *dev) {
    if (devname == NULL) CVFS_ERR("cvFsSetCurVolume #1:illegal device name");
    if (img == NULL) CVFS_ERR("cvFsSetCurVolume #2:illegal image handle");
    if (dev == NULL) CVFS_ERR("cvFsSetCurVolume #3:device not found");
}

void cvFsAddVolumeEx(const char *devname, const char *volname, void *img, void *dev) {
    if (devname == NULL) CVFS_ERR("cvFsAddVolumeEx #1:illegal device name");
    if (volname == NULL) CVFS_ERR("cvFsAddVolumeEx #2:illegal volume name");
    if (img == NULL) CVFS_ERR("cvFsAddVolumeEx #3:illegal image handle");
    if (dev == NULL) CVFS_ERR("cvFsAddVolumeEx #3:device not found");
}

void cvFsDelVolume(const char *devname, const char *volname, void *dev) {
    if (devname == NULL) CVFS_ERR("cvFsDelVolume #1:illegal device name");
    if (volname == NULL) CVFS_ERR("cvFsDelVolume #2:illegal volume name");
    if (dev == NULL) CVFS_ERR("cvFsDelVolume #3:device not found");
}

void cvFsGetVolumeInfo(const char *devname, const char *volname, void *dev) {
    if (devname == NULL) CVFS_ERR("cvFsGetVolumeInfo #1:illegal device name");
    if (volname == NULL) CVFS_ERR("cvFsGetVolumeInfo #2:illegal volume name");
    if (dev == NULL) CVFS_ERR("cvFsGetVolumeInfo #3:device not found");
}

void cvFsSetDefVol(const char *devname, const char *volname, void *dev) {
    if (devname == NULL) CVFS_ERR("cvFsSetDefVol #1:illegal device name");
    if (volname == NULL) CVFS_ERR("cvFsSetDefVol #2:illegal volume name");
    if (dev == NULL) CVFS_ERR("cvFsSetDefVol #3:device not found");
}

void cvFsReqClose(CVFS_HNDL *hndl) {
    if (hndl == NULL) CVFS_ERR("cvFsReqClose #1:illegal file handle");
}

void cvFsEntryErrFunc(CVFS_ERRFN fn, void *obj) {
    if (fn == NULL) {
        cvfs_errfn = NULL;
        cvfs_errobj = NULL;
    } else {
        cvfs_errfn = fn;
        cvfs_errobj = obj;
    }
}

s32 cvFsIsAvailableRetry(CVFS_HNDL *hndl) {
    if (hndl == NULL) {
        CVFS_ERR("cvFsIsAvailableRetry #1:illegal file handle");
        return 0;
    }
    if (hndl->ifn->OptFn1 != NULL)
        return hndl->ifn->OptFn1(hndl->work, CVFS_OP_RETRY, NULL, NULL);
    return 1;
}

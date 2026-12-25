// CriWare ADX GCI (GameCube/Wii DVD) device driver for cvFs.
//
// gcCiGetInterface() hands cvFs a table of device entry points (the GCI I/F);
// every open file gets a GciHndl out of the gcg_ci_obj.hndl[] pool and all transfers
// are driven through the DVD library.

#include <types.h>
#include <string.h>

#include <revolution/DVD.h>
#include <revolution/OS.h>
#include "libs/CriWare/src/adx/gcci/gcci.h"

#define GCI_MAX_HNDL 40
#define GCI_SCT_LEN 0x800
#define GCI_TIMEOUT_MS 2000

// Shared cvFs drive status.
typedef struct {
    s32 status;   // +0x00 last DVD command block status
    s8 flag;      // +0x04
    u8 pad05[3];  // +0x05
    s32 busy;     // +0x08 cancel in progress
} GciStatus;

// One open file (0x64 bytes).
typedef struct {
    s8 use;           // +0x00
    s8 unk01;         // +0x01
    s8 state;         // +0x02
    s8 unk03;         // +0x03
    s32 unk04;        // +0x04
    u8 *buf;          // +0x08
    s32 dvdStatus;    // +0x0C
    s32 sctLen;       // +0x10
    s32 fileSize;     // +0x14
    s32 numSct;       // +0x18
    s32 pos;          // +0x1C
    s32 transferred;  // +0x20
    s32 length;       // +0x24
    DVDFileInfo fi;   // +0x28
} GciHndl;

static u32 gcg_ci_build_ptr;         // +0x000
static CVFS_ERRFN gcg_ci_err_func; // +0x004
static void *gcg_ci_err_obj;     // +0x008
static GciStatus gcg_ci_debug; // +0x00C

// Open file pool and the path work area.
typedef struct {
    GciHndl hndl[GCI_MAX_HNDL]; // +0x000
} GCCI_WORK;

static GCCI_WORK gcg_ci_obj;

#define GCCI_ERR(text)                                                        \
    do {                                                                     \
        const char *msg = (text);                                  \
        if (gcg_ci_err_func != NULL) gcg_ci_err_func(gcg_ci_err_obj, msg, 0);              \
    } while (0)

#define GCCI_ERR_H(text, hndl)                                                \
    do {                                                                     \
        const char *msg = (text);                                  \
        if (gcg_ci_err_func != NULL)                                              \
            gcg_ci_err_func(gcg_ci_err_obj, msg, (s32)(u32)(hndl));                   \
    } while (0)

#define GCCI_TICKS_TO_MS(ticks)                                              \
    ((ticks) / ((OS_BUS_CLOCK_SPEED >> 2) / 1000))

void gcCiExecServer(void);
void gcCiEntryErrFunc(CVFS_ERRFN fn, void *obj);
s32 gcCiGetFileSize(const char *fname);
void *gcCiOpen(const char *fname, void *dir, s32 mode);
void gcCiClose(void *hn);
s32 gcCiSeek(void *hn, s32 offset, s32 origin);
s32 gcCiTell(void *hn);
s32 gcCiReqRd(void *hn, s32 size, void *buf);
void gcCiStopTr(void *hn);
s32 gcCiGetStat(void *hn);
s32 gcCiGetSctLen(void *hn);
void gcCiSetSctLen(void *hn, s32 sctlen);
s32 gcCiGetNumTr(void *hn);
s32 gcCiIsExistFile(const char *fname);
void gcCiExecHndl(GciHndl *hndl);
void gcci_rd_cbfn(s32 result, DVDFileInfo *info);

static CVFS_IF gcci_vtbl = {
    gcCiExecServer,
    gcCiEntryErrFunc,
    gcCiGetFileSize,
    NULL,
    gcCiOpen,
    gcCiClose,
    gcCiSeek,
    gcCiTell,
    gcCiReqRd,
    NULL,
    gcCiStopTr,
    gcCiGetStat,
    gcCiGetSctLen,
    gcCiSetSctLen,
    gcCiGetNumTr,
    NULL,
    gcCiIsExistFile,
    {NULL, NULL, NULL, NULL, NULL, NULL, NULL},
    NULL,
    NULL};

// Prefix the game path with the working directory and fix the separators.
static inline void gcci_makePath(char *buf, const char *fname) {
    u32 i;
    u32 len;

    strcpy(buf, gcg_ci_root_dir);
    strcat(buf, fname);
    len = strlen(buf);
    for (i = 0; i < len; i++) {
        if (buf[i] == '\\') buf[i] = '/';
    }
}

CVFS_IF *gcCiGetInterface(void) {
    volatile u32 t;

    t = gcg_ci_build_ptr;
    gcg_ci_build_ptr = t;
    memset(gcg_ci_root_dir, 0, GCCI_NAME_MAX);
    gcg_ci_err_func = NULL;
    gcg_ci_err_obj = NULL;
    memset(&gcg_ci_debug, 0, sizeof(GciStatus));
    return &gcci_vtbl;
}

void gcCiExecHndl(GciHndl *hndl) {
    s32 status;

    if (hndl->state != 2) return;

    status = DVDGetCommandBlockStatus(&hndl->fi.block);
    hndl->dvdStatus = status;
    gcg_ci_debug.status = status;

    switch (status) {
    case -1:
        hndl->state = 3;
        gcg_ci_debug.flag = 3;
        break;

    case 0: {
        s32 tr = hndl->length * hndl->sctLen;

        DCInvalidateRange(hndl->buf, tr);
        {
            s32 np = hndl->pos + hndl->length;
            s32 nt = np * hndl->sctLen;
            s32 fs = hndl->fileSize;

            hndl->transferred = tr;
            hndl->pos = np;
            if (nt > fs) {
                s32 over = nt - fs;
                u8 *dst = hndl->buf + tr - over;

                memset(dst, 0, over);
                DCStoreRange(dst, over);
            }
        }
        hndl->state = 1;
        gcg_ci_debug.flag = 1;
        break;
    }

    case 10: {
        s32 ts = DVDGetTransferredSize(&hndl->fi.block);
        s32 nsct;

        DCInvalidateRange(hndl->buf, ts);
        nsct = ts / hndl->sctLen;
        hndl->transferred = hndl->sctLen * nsct;
        hndl->pos += nsct;
        hndl->state = 0;
        gcg_ci_debug.flag = 0;
        break;
    }

    default:
        break;
    }
}

void gcCiExecServer(void) {
    s32 i;

    for (i = 0; i < GCI_MAX_HNDL; i++) {
        if (gcg_ci_obj.hndl[i].use == 1) gcCiExecHndl(&gcg_ci_obj.hndl[i]);
    }
}

void gcCiEntryErrFunc(CVFS_ERRFN fn, void *obj) {
    gcg_ci_err_func = fn;
    gcg_ci_err_obj = obj;
}

s32 gcCiGetFileSize(const char *fname) {
    DVDFileInfo fi;
    char buf[GCCI_NAME_MAX];
    s32 size;

    if (fname == NULL) {
        GCCI_ERR("E0092901:fname is null.(gcCiGetFileSize)");
        return 0;
    }
    gcci_makePath(buf, fname);
    if (!DVDOpen(buf, &fi)) {
        GCCI_ERR("E0040201:can't open a file.(gcCiGetFileSize)");
        return 0;
    }
    size = fi.size;
    if (size & 0x80000000) size = 0x7fffffff;
    if (!DVDClose(&fi)) {
        GCCI_ERR("E0040202:can't close a file.(gcCiGetFileSize)");
        return 0;
    }
    return size;
}

void *gcCiOpen(const char *fname, void *dir, s32 mode) {
    char buf[GCCI_NAME_MAX];
    s32 size;
    GciHndl *hndl;
    s32 i;
    GciHndl *p;

    if (fname == NULL) {
        GCCI_ERR("E0092908:fname is null.(gcCiOpen)");
        return NULL;
    }
    if (mode != 0) {
        GCCI_ERR("E0092909:rw is illigal.(gcCiOpen)");
        return NULL;
    }
    hndl = NULL;
    p = gcg_ci_obj.hndl;
    for (i = 0; i < GCI_MAX_HNDL; i++) {
        if (p->use == 0) {
            hndl = &gcg_ci_obj.hndl[i];
            break;
        }
        p++;
    }
    if (hndl == NULL) {
        GCCI_ERR("E0092910:not enough handle resource.(gcCiOpen)");
        return NULL;
    }
    gcci_makePath(buf, fname);
    if (!DVDOpen(buf, &hndl->fi)) {
        GCCI_ERR("E0092911:DVDOpen fail.(gcCiOpen)");
        memset(hndl, 0, sizeof(GciHndl));
        return NULL;
    }
    hndl->sctLen = GCI_SCT_LEN;
    size = hndl->fi.size;
    if (size & 0x80000000) size = 0x7fffffff;
    hndl->fileSize = size;
    hndl->numSct = (hndl->sctLen + hndl->fileSize - 1) / hndl->sctLen;
    hndl->pos = 0;
    hndl->buf = NULL;
    hndl->length = 0;
    hndl->transferred = 0;
    hndl->state = 0;
    hndl->use = 1;
    return hndl;
}

void gcCiClose(void *hn) {
    GciHndl *hndl = (GciHndl *)hn;

    if (hndl == NULL) return;
    gcCiStopTr(hndl);
    DVDClose(&hndl->fi);
    hndl->use = 0;
    memset(hndl, 0, sizeof(GciHndl));
}

s32 gcCiSeek(void *hn, s32 offset, s32 origin) {
    GciHndl *hndl = (GciHndl *)hn;
    s32 pos;
    s32 max;

    if (hndl == NULL) {
        GCCI_ERR("E0092912:handl is null.");
        return 0;
    }
    if (origin == 0) {
        hndl->pos = offset;
    } else if (origin == 2) {
        hndl->pos = hndl->numSct + offset;
    } else if (origin == 1) {
        hndl->pos = hndl->pos + offset;
    }
    max = hndl->numSct;
    pos = hndl->pos;
    if (pos < max) max = pos;
    pos = (max > 0) ? max : 0;
    hndl->pos = pos;
    return pos;
}

s32 gcCiTell(void *hn) {
    GciHndl *hndl = (GciHndl *)hn;

    if (hndl == NULL) {
        GCCI_ERR("E0092912:handl is null.");
        return 0;
    }
    return hndl->pos;
}

static s32 gcci_IsAnyBusy(void) {
    s32 i;
    for (i = 0; i < GCI_MAX_HNDL; i++) {
        if (gcg_ci_obj.hndl[i].use == 1 && gcg_ci_obj.hndl[i].state == 2) {
            return 1;
        }
    }
    return 0;
}

s32 gcCiReqRd(void *hn, s32 size, void *buf) {
    GciHndl *hndl = (GciHndl *)hn;
    s32 nsct;
    s32 offset;
    s32 length;
    s32 ret;

    if (hndl == NULL) {
        GCCI_ERR("E0092912:handl is null.");
        return 0;
    }
    if (size < 0) {
        GCCI_ERR_H("E0092913:nsct < 0.(gcCiReqRd)", hndl);
        return 0;
    }
    if (buf == NULL) {
        GCCI_ERR_H("E0092914:buf is null.(gcCiReqRd)", hndl);
        return 0;
    }
    if (((hndl->state == 1 || hndl->state == 0) ? 1 : 0) == 0) return 0;
    if (((hndl->dvdStatus == 0 || hndl->dvdStatus == 10) ? 1 : 0) == 0) return 0;
    if (gcci_IsAnyBusy()) return 0;
    if (size == 0) {
        hndl->state = 1;
        gcg_ci_debug.flag = 1;
        return 0;
    }
    hndl->transferred = 0;
    hndl->buf = buf;
    hndl->length = size;
    gcCiExecServer();
    offset = hndl->pos * hndl->sctLen;
    length = hndl->length * hndl->sctLen;
    if (offset + length > hndl->fileSize) {
        length = hndl->fileSize - offset;
        if (length < 0) {
            hndl->state = 1;
            gcg_ci_debug.flag = 1;
            return size;
        }
    }
    nsct = (length + 0x1f) & ~0x1f;
    DCInvalidateRange(buf, nsct);
    if (gcg_ci_rdmode == 0) {
        ret = DVDReadAsyncPrio(&hndl->fi, buf, nsct, offset, gcci_rd_cbfn, 2);
    } else {
        ret = DVDReadPrio(&hndl->fi, buf, nsct, offset, 2);
    }
    if (ret == 0) return 0;
    hndl->state = 2;
    gcg_ci_debug.flag = 2;
    return hndl->length;
}

static s32 gcci_ChkTimeout(u32 start) {
    u32 now = GCCI_TICKS_TO_MS(OSGetTick());
    u32 elapsed;
    s32 ret;
    if (now >= start) {
        elapsed = now - start;
    } else {
        elapsed = (0xFFFFFFFFu - start) + now;
    }
    ret = (elapsed > GCI_TIMEOUT_MS);
    return ret;
}

void gcCiStopTr(void *hn) {
    u32 start;
    GciHndl *hndl = (GciHndl *)hn;
    s32 rc;

    if (hndl == NULL) {
        GCCI_ERR("E0092912:handl is null.");
        return;
    }
    if ((u8)hndl->state <= 1) return;
    DVDGetCommandBlockStatus(&hndl->fi.block);
    DVDGetDriveStatus();
    gcg_ci_debug.busy = 1;
    rc = DVDCancel(&hndl->fi.block);
    gcg_ci_debug.busy = 0;
    if (rc < 0) {
        GCCI_ERR_H("E0092917:DVDCancel failed.", hndl);
        return;
    }
    start = GCCI_TICKS_TO_MS(OSGetTick());
    while (((hndl->dvdStatus == 0 || hndl->dvdStatus == 10) ? 1 : 0) == 0) {
        hndl->dvdStatus = DVDGetCommandBlockStatus(&hndl->fi.block);
        gcg_ci_debug.status = hndl->dvdStatus;
        if (gcci_ChkTimeout(start)) {
            GCCI_ERR_H("E0092918:DVDCancel time out.", hndl);
            break;
        }
    }
    hndl->state = 0;
    gcg_ci_debug.flag = 0;
    DVDGetCommandBlockStatus(&hndl->fi.block);
    DVDGetDriveStatus();
}

s32 gcCiGetStat(void *hn) {
    GciHndl *hndl = (GciHndl *)hn;

    if (hndl == NULL) {
        GCCI_ERR("E0092912:handl is null.");
        return 0;
    }
    return hndl->state;
}

s32 gcCiGetSctLen(void *hn) {
    GciHndl *hndl = (GciHndl *)hn;

    if (hndl == NULL) {
        GCCI_ERR("E0040301:handl is null.");
        return 0;
    }
    return hndl->sctLen;
}

void gcCiSetSctLen(void *hn, s32 sctlen) {
    GciHndl *hndl = (GciHndl *)hn;
    s32 ofs;

    if (hndl == NULL) {
        GCCI_ERR("E0040302:handl is null.");
        return;
    }
    if (hndl->sctLen % 32 != 0) {
        GCCI_ERR("E0040303:invalidate size.");
        return;
    }
    ofs = hndl->pos * hndl->sctLen;
    hndl->numSct = (hndl->fileSize + sctlen - 1) / sctlen;
    hndl->sctLen = sctlen;
    hndl->pos = ofs / sctlen;
    hndl->transferred = hndl->length * sctlen;
}

s32 gcCiGetNumTr(void *hn) {
    GciHndl *hndl = (GciHndl *)hn;

    if (hndl == NULL) {
        GCCI_ERR("E0092912:handl is null.");
        return 0;
    }
    return hndl->transferred;
}

s32 gcCiIsExistFile(const char *fname) {
    s32 entry = DVDConvertPathToEntrynum(fname);
    return (entry >= 0) ? 1 : 0;
}

void gcci_rd_cbfn(s32 result, DVDFileInfo *info) {}

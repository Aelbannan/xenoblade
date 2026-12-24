// cvFs device that reads from memory.
// libs/CriWare/src/adx/mfci/mfci.c

#include <types.h>
#include <stdlib.h>
#include <string.h>
#include "libs/CriWare/src/adx/svm/svm.h"
#include "libs/CriWare/src/adx/std/cri_crw_std.h"
#include "libs/CriWare/src/adx/mfci/mfci.h"

const char mfci_version_string[] = "\nMFCI/WII Ver.1.23 Build:Oct 28 2009 21:11:24\n";

const char* const volatile mfci_build = mfci_version_string; // volatile-ok: CRI *_build banner pointer (see ahx_sjd.c)

typedef struct MfCiFile {
    s8 flag;          // +0x00
    s8 status;        // +0x01
    u8 pad02[2];      // +0x02
    s32 sctsize;      // +0x04
    s32 fileSize;     // +0x08
    s32 totalSct;     // +0x0C
    s32 pos;          // +0x10
    s32 numTr;        // +0x14
    s32 trSize;       // +0x18
    char name[0x14];  // +0x1C
    s32 rdOff;        // +0x30
    s32 rdSize;       // +0x34
} MfCiFile;           // 0x38 bytes

void mfCiExecServer(void);
void mfCiEntryErrFunc(void (*func)(void* obj, const char* msg, int level), void* obj);
int mfCiGetFileSize(const char* name);
void* mfCiOpen(const char* path, void* dir, int mode);
void mfCiClose(MfCiFile* sct);
int mfCiSeek(MfCiFile* sct, int offset, int whence);
int mfCiTell(MfCiFile* sct);
int mfCiReqRd(void* hndl, int size, void* buf);
void mfCiStopTr(MfCiFile* sct);
int mfCiGetStat(MfCiFile* sct);
int mfCiGetSctLen(MfCiFile* sct);
void mfCiSetSctLen(MfCiFile* sct, int sctsize);
int mfCiGetNumTr(MfCiFile* sct);
int mfCiOptFn1(MfCiFile* sct, int op);

/* struct CVFS_IF */
void* mfci_vtbl[26] = {
    mfCiExecServer,
    mfCiEntryErrFunc,
    mfCiGetFileSize,
    NULL,
    mfCiOpen,
    mfCiClose,
    mfCiSeek,
    mfCiTell,
    mfCiReqRd,
    NULL,
    mfCiStopTr,
    mfCiGetStat,
    mfCiGetSctLen,
    mfCiSetSctLen,
    mfCiGetNumTr,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    mfCiOptFn1,
    NULL
};

void (*mfci_err_func)(void* obj, const char* msg, int level);
void* mfci_err_obj;
char mfci_err_str[0x12C];
MfCiFile mfci_obj[0x28];

struct CVFS_IF* mfCiGetInterface(void) {
    mfci_build;
    return (struct CVFS_IF*)mfci_vtbl;
}

int mfci_str_to_uint_ptr(const char* str, char** endptr, int base) {
    int value = 0;
    for (;;) {
        u8 c = (u8)*str;
        int d;
        if ((unsigned char)(c - '0') <= 9) {
            d = (s8)c - '0';
        } else if ((unsigned char)(c - 'a') <= 5) {
            d = (s8)c - 'a' + 10;
        } else if ((unsigned char)(c - 'A') <= 5) {
            d = (s8)c - 'A' + 10;
        } else {
            break;
        }
        value = value * base;
        value = value + d;
        str++;
    }
    *endptr = (char*)str;
    return value;
}

void mfCiExecServer(void) {}

void mfCiEntryErrFunc(void (*func)(void* obj, const char* msg, int level), void* obj) {
    mfci_err_func = func;
    mfci_err_obj = obj;
}

static void mfci_get_adr_size(const char* name, void** adr, int* size) {
    const char* p;
    if (strlen(name) >= 0x12) {
        CRICRW_Sprintf(mfci_err_str, 0x12C, "E01100308:length of '%s' is over %d bytes.(mfci_get_adr_size)", name, 0x12);
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, mfci_err_str, 0);
    }
    p = name;
    {
        void* a = (void*)mfci_str_to_uint_ptr(p, (char**)&p, 0x10);
        if (adr != NULL) *adr = a;
    }
    if (*p != 0) p++;
    if (size != NULL) {
        *size = (int)strtoul(p, (char**)&p, 0x10);
    }
}

int mfCiGetFileSize(const char* name) {
    int size;
    mfci_get_adr_size(name, NULL, &size);
    return size;
}

void* mfCiOpen(const char* path, void* dir, int mode) {
    MfCiFile* sct;
    int i;
    (void)dir;

    if (path == NULL) {
        const char* msg = "E01100301:fname is null.(mfCiOpen)";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return NULL;
    }
    if (mode != 0) {
        const char* msg = "E01100302:rw is illigal.(mfCiOpen)";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return NULL;
    }
    sct = NULL;
    {
        MfCiFile* p = mfci_obj;
        for (i = 0; i < 0x28; i++) {
            if (p->flag == 0) {
                sct = &mfci_obj[i];
                break;
            }
            p++;
        }
    }
    if (sct == NULL) {
        const char* msg = "E01100303:not enough handle resource.(mfCiOpen)";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return NULL;
    }
    CRICRW_Strcpy(sct->name, 0x12, path);
    sct->sctsize = 0x800;
    {
        int fsize;
        mfci_get_adr_size(sct->name, NULL, &fsize);
        sct->fileSize = fsize;
    }
    sct->totalSct = (sct->sctsize + sct->fileSize - 1) / sct->sctsize;
    sct->pos = 0;
    sct->trSize = 0;
    sct->numTr = 0;
    sct->status = 0;
    sct->flag = 1;
    return sct;
}

void mfCiClose(MfCiFile* sct) {
    if (sct == NULL) {
        return;
    }
    if (sct == NULL) {
        const char* msg = "E0092912:handl is null.";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
    } else {
        SVM_Lock();
        sct->status = 0;
        SVM_Unlock();
    }
    if (sct->flag == 1) {
        sct->flag = (s8)0;
        memset(sct, 0, 0x38);
    }
}

int mfCiSeek(MfCiFile* sct, int offset, int whence) {
    if (sct == NULL) {
        const char* msg = "E01100305:handl is null.";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return 0;
    }
    SVM_Lock();
    if (whence == 0) {
        sct->pos = offset;
    } else if (whence == 2) {
        sct->pos = sct->totalSct + offset;
    } else if (whence == 1) {
        sct->pos = sct->pos + offset;
    }
    {
        s32 p = sct->totalSct;
        s32 q = sct->pos;
        if (q < p) p = q;
        p = (p > 0) ? p : 0;
        sct->pos = p;
    }
    SVM_Unlock();
    return sct->pos;
}

int mfCiTell(MfCiFile* sct) {
    if (sct == NULL) {
        const char* msg = "E01100306:handl is null.";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return 0;
    }
    return sct->pos;
}

/* Step over the separator and read the hexadecimal size. */
static void mfciParseSizeTail(char** pp, unsigned long* outSize) {
    if (**pp != '\0') (*pp)++;
    if (outSize != NULL)
        *outSize = strtoul(*pp, pp, 0x10);
}

int mfCiReqRd(void* hndl, int size, void* buf) {
    MfCiFile* sct = (MfCiFile*)hndl;
    int size2;
    char* p;
    int parsed;
    int n;
    int sctsize;
    int rdSize;
    int rdOff;
    int avail;
    int n2;

    if (sct == NULL) {
        const char* msg = "E01100307:handl is null.";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return 0;
    }
    if (size < 0) {
        const char* msg = "E01100308:nsct < 0.(mfCiReqRd)";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, (u32)sct);
        return 0;
    }
    if (buf == NULL) {
        const char* msg = "E01100309:buf is null.(mfCiReqRd)";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, (u32)sct);
        return 0;
    }
    if (size == 0) {
        sct->status = 1;
        return 0;
    }
    if (sct->status == 2) {
        return 0;
    }
    SVM_Lock();
    /* clamp read to remaining sectors; retail keeps numTr=0 first */
    sct->numTr = 0;
    n = sct->totalSct - sct->pos;
    if (size < n) n = size;
    sctsize = sct->sctsize;
    rdSize = n * sctsize;
    sct->trSize = n;
    rdOff = sct->pos * sctsize;
    if (rdSize == 0) {
        sct->status = 1;
        SVM_Unlock();
        return 0;
    }
    sct->rdOff = rdOff;
    sct->rdSize = rdSize;
    sct->status = 2;
    if (strlen(sct->name) >= 0x12) {
        CRICRW_Sprintf(mfci_err_str, 0x12C, "E01100308:length of '%s' is over %d bytes.(mfci_get_adr_size)", sct->name, 0x12);
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, mfci_err_str, 0);
    }
    p = sct->name;
    parsed = mfci_str_to_uint_ptr(p, (char**)&p, 0x10);
    mfciParseSizeTail(&p, (unsigned long*)&size2);
    n2 = sct->rdSize;
    avail = size2 - sct->rdOff;
    if (n2 > avail) n2 = avail;
    SVM_Unlock();
    memcpy(buf, (u8*)parsed + sct->rdOff, n2);
    if (sct->rdSize - n2 > 0)
        memset((u8*)buf + n2, 0, sct->rdSize - n2);
    SVM_Lock();
    sct->numTr = sct->trSize * sct->sctsize;
    sct->pos = sct->pos + sct->trSize;
    sct->status = 1;
    SVM_Unlock();
    return sct->trSize;
}

void mfCiStopTr(MfCiFile* sct) {
    if (sct == NULL) {
        const char* msg = "E0092912:handl is null.";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return;
    }
    SVM_Lock();
    sct->status = 0;
    SVM_Unlock();
}

int mfCiGetStat(MfCiFile* sct) {
    if (sct == NULL) {
        const char* msg = "E0092912:handl is null.";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return 0;
    }
    return (s8)sct->status;
}

int mfCiGetSctLen(MfCiFile* sct) {
    if (sct == NULL) {
        const char* msg = "E0040301:handl is null.";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return 0;
    }
    return sct->sctsize;
}

void mfCiSetSctLen(MfCiFile* sct, int sctsize) {
    s32 ofs;
    if (sct == NULL) {
        const char* msg = "E0040302:handl is null.";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return;
    }
    /* convert the position from old to new sectors */
    ofs = sct->pos * sct->sctsize;
    sct->totalSct = (sctsize + sct->fileSize - 1) / sctsize;
    sct->sctsize = sctsize;
    sct->pos = ofs / sctsize;
    sct->numTr = sct->trSize * sctsize;
}

int mfCiGetNumTr(MfCiFile* sct) {
    if (sct == NULL) {
        const char* msg = "E0092912:handl is null.";
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, msg, 0);
        return 0;
    }
    return sct->numTr;
}

static inline int mfci_get_fsize(const char* fname) {
    int result;
    const char* p;
    if (strlen(fname) >= 0x12) {
        CRICRW_Sprintf(mfci_err_str, 0x12C, "E01100308:length of '%s' is over %d bytes.(mfci_get_adr_size)", fname, 0x12);
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, mfci_err_str, 0);
    }
    p = fname;
    mfci_str_to_uint_ptr(p, (char**)&p, 0x10);
    if (*p != 0) p++;
    if (&result != NULL) {
        result = (int)strtoul(p, (char**)&p, 0x10);
    }
    return result;
}

int mfCiOptFn1(MfCiFile* sct, int op) {

    if (sct == NULL) {
        return 0;
    }
    switch (op) {
    case 0x12C:
        return sct->fileSize;
    case 0x12D:
        return 0;
    case 0x12E:
        return sct->fileSize;
    case 0xC8:
        return 0;
    case 0xC9:
        if (sct == NULL) {
            const char* msg = "E0092912:handl is null.";
            if (mfci_err_func != NULL)
                mfci_err_func(mfci_err_obj, msg, 0);
            return 0;
        }
        return sct->numTr;
    case 0xCA:
        return 0;
    case 0xCB:
        return mfci_get_fsize((const char*)sct);
    case 0xCC:
        return 0;
    case 0xCD:
        return mfci_get_fsize((const char*)sct);
    case 0x12B:
        return 0;
    case 0x258:
        return 1;
    case 0x190:
        return 0;
    default:
        return -1;
    }
}

// dead-stripped: named by its error texts, which are the last ones of the unit.
int mfCiOpenEntry(int entry, int rw, void** out) {
    if ((unsigned int)entry > 0x20) {
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, "E1041001:invalid entry number.(mfCiOpenEntry)", 0);
        return 0;
    }
    if (rw != 0) {
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, "E1041002:rw is illigal.(mfCiOpenEntry)", 0);
        return 0;
    }
    if (out == NULL) {
        if (mfci_err_func != NULL)
            mfci_err_func(mfci_err_obj, "E1041002:not enough handle resource.(mfCiOpenEntry)", 0);
        return 0;
    }
    return 1;
}
